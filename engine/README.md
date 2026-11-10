# Motore di «Prizrak»

Motore di simulazione di volo in tempo reale (C++20 + SDL3 + CMake), con fisica a 6 gradi di libertà, fly-by-wire, resa software a 256 colori, determinismo bit-per-bit e sistema di replay.

Il progetto ricostruisce, a scopo di simulazione, intrattenimento e studio storico, il comportamento di un velivolo ipotetico e di sistemi di difesa aerea del periodo della Guerra Fredda (teatro del Fulda Gap, 1986), basandosi esclusivamente su dati storici pubblici, formule di dominio pubblico e modelli semplificati. Non contiene dati classificati, né modelli utilizzabili per progettazione reale di sistemi d’arma. Tutti i modelli balistici, di sensori e di effetti sono implementazioni software.

Stato al 3/11/2026: **nodo 7**.

Funzionalità implementate:
- modello di volo a 6 DoF con fly-by-wire e autopilota
- terreno reale di Fulda e resa 3D software
- sistemi di bordo (HUD, torretta stabilizzata, MFD)
- modelli di sensori e di catena di engagement (radar, firma, logica di scoperta)
- modelli balistici di munizioni guidate e non guidate (traiettorie, guida proporzionale, effetti sul terreno)
- cockpit completo, missione giocabile, replay deterministico

## Struttura

| Parte | Cartella | Contenuto | Dipende da |
|---|---|---|---|
| nucleo | `nucleo/` | orologio a passo fisso (1/60 s), generatore casuale deterministico, brandeggio della torretta da tutte le sorgenti (concept 02 §4.5), meccanica della torretta (limiti, velocità, accelerazione, campi), terreno (griglia di quote e classi del suolo, file di `tools/terreno`, o procedurale), **modello di volo** (`volo.hpp`), radar (`radar.hpp`), **modelli balistici** (`armi.hpp`) | toml++ |
| grafica | `grafica/` | tela 640×480 a 256 colori indicizzati, palette e colormap della guida di stile, caratteri FNT2, istantanee BMP, camera prospettica, **resa del terreno**, modelli a facce piatte, **effetti** (fuoco, fumo, scie), **cockpit** | nucleo |
| scene | `app/scena.hpp`, `banco_prova.*`, `volo_prova.*`, `volo_mfd.cpp`, `volo_rotta.cpp`, `volo_hud.cpp`, `difesa.*`, `missione.*`, `scena_missione.*`, `replay.*`, `scena_replay.*`, `vista_divina.cpp`, `pilota_prova.hpp` | la missione (briefing, volo, debriefing); il volo sul terreno di Fulda nel cockpit (F1–F3, F6–F9) e dalla vista esterna (F5): il Prizrak col modello di volo, HUD, torretta stabilizzata, modelli di munizioni; la difesa aerea simulata; il banco di prova della torretta (F11); il pilota di prova per istantanee e prove | grafica |
| piattaforma | `piattaforma/` | finestra SDL3 (nitida a multipli interi o sharp bilinear); **file dei comandi**; ingressi tradotti in azioni: tastiere per dispositivo, tasti per codice di scansione, mouse a sfera e a leva, gamepad, joystick | scene, SDL3, toml++ |
| app | `app/main.cpp` | l'eseguibile `prizrak` | tutto |
| prove | `test/` | doctest (140): orologio, casuale, brandeggio, torretta, palette, caratteri, tela, comandi, terreno, resa, ISA, volo, limitatori, autopilota, motori, torretta stabilizzata, radar (calibrazione, orizzonte, notch, M su N), catena d'ingaggio e Beryoza, scenario di Fulda, cockpit, modelli balistici (KAB-500L e MIM-23B come lo strumento, vulnerabilità), lancio dell'HAWK, perdita della guida, danni al sito, baie e laser, sgancio guidato sull'HPI, missione (dati, fasi, missione intera col pilota di prova), vista esterna, tasti e pagine degli MFD, ingrandimento, AUTO, nastro, eventi veri di SDL col driver dummy, determinismo, nastro e file del replay (anche rovinati), stesso volo rigiocato, salti, viste, ripresa del volo, bolle di scoperta | scene, piattaforma |

Il nucleo non conosce né la grafica né SDL. La simulazione avanza a passo fisso e il disegno usa lo stato
interpolato tra due passi: animazione fluida al ritmo dello schermo, risultato deterministico. Il replay registra
il comando di brandeggio quantizzato (`Brandeggio::quantizza`), non i dispositivi.

### Il modello di volo

È nel nucleo (`volo.hpp`, `volo.cpp`) e segue il dossier 09:
- **Corpo rigido:** assi corpo con quaternione, RK4 a sotto-passi di 1/120 s (due per passo), atmosfera ISA fino a
  20 km, posizione nel piano locale del terreno.
- **Aerodinamica:** coefficienti a somma di contributi (CL di Polhamus con il fattore di Mach, polare con K che cresce
  oltre CL 0,55 e K supersonico di Raymer, resistenza d'onda, Cm instabile in subsonico e stabile in supersonico,
  derivate laterali con la stabilità direzionale che cala ad alto α).
- **Motori:** due motori con dinamica dei giri, ritardo e salita del postbruciatore, lapse in quota e Mach, consumi
  di Mattingly; massa e inerzie seguono il carburante.
- **Fly-by-wire SDU-6S:**
  - beccheggio a comando di g con un anello interno sulla velocità di beccheggio;
  - integrale condizionato con anti-windup;
  - limitatore di α come tetto alla velocità di beccheggio;
  - guadagni che scalano con la pressione dinamica;
  - rollio a comando di velocità, smorzatore d'imbardata e coordinazione;
  - attuatori del primo ordine con velocità limitata.
- **Autopilota SAU-6S:** ritorno all'orizzonte e quota barometrica; la cloche lo scollega.
- **Dati:** in `data/aerei/prizrak/`. `aereo.toml` contiene aerodinamica, masse, motore e prestazioni attese; lo
  controlla `tools/volo/prestazioni.py`. `comandi_volo.toml` contiene leggi, guadagni e limiti.
- **Determinismo:** si compila con `-ffp-contract=off`, come chiede il dossier 09 §1.3.

La torretta nel volo è **stabilizzata sul terreno**: lasciato il comando, si aggancia il punto del terreno sulla linea
di mira e la torretta lo insegue mentre l'aereo vola e vira (sull'MFD «TV · STAB» e la distanza).

### I sensori e la difesa aerea simulata (nodo 4)

> I modelli di sensori e di catena di engagement qui descritti sono semplificazioni a scopo di simulazione di gioco, basate su formule di dominio pubblico e dati storici non classificati.


- **Radar** (`nucleo/radar.*`), modello comune del dossier 06 §1.9:
  - costante calibrata su una portata di riferimento, SNR ∝ σ/R⁴, Pd di Swerling 1 a ogni passaggio del fascio;
  - orizzonte e mascheramento del terreno con la Terra di raggio 4/3;
  - notch Doppler per i radar MTI, Doppler e CW;
  - traccia con la logica M su N;
  - estrazioni da un generatore a contatore (seme, radar, bersaglio, scansione), quindi deterministiche;
  - formule uguali a `tools/radar/` (README), che le verifica sui casi di prova del dossier.
- **Firma del Prizrak** (`data/aerei/prizrak/firma.toml`):
  - per banda, azimut ed elevazione (Catmull-Rom in azimut, interpolazione in dB e log f tra le bande);
  - picchi a ±48°, ±90° e ±132°;
  - configurazioni (torretta fuori, baie aperte).
- **Difesa della slice** (`app/difesa.*`, `data/scenari/slice_fulda.toml`):
  - siti (`data/siti/`) e modelli (`data/modelli/`) di una batteria I-HAWK PIP II e di un TPS-43E, posati sul terreno;
  - radar ai ruoli;
  - catena d'ingaggio dell'I-HAWK coi tempi del dossier 04: scoperta, valutazione, acquisizione dell'HPI, aggancio,
    pronta al lancio. I modelli di munizioni arrivano col nodo 5.
- **SPO-15 «Beryoza»** (`data/sensori/spo15.toml`):
  - banda 4,4–10 GHz;
  - potenza ricevuta dal lobo principale o dai lobi laterali, soglie per impulsi e per CW;
  - precisione d'azimut per settore;
  - spie, aggancio, scala di potenza e lettere.
- **Oggetti 3D:** a facce piatte nello z-buffer del terreno, con le parti mobili (antenne rotanti, brandeggio
  dell'HPI).
- **Torretta:** esce e rientra in 4 s (`T`), e fuori aumenta la firma. Stabilizzata su un punto, il servo ha
  l'anticipo della velocità della linea di mira (`Torretta::stabilizza`) e segue il punto anche dietro, oltre −90°.
- **Carta di controllo** (F3):
  - suolo e curve di livello;
  - portate a Pd 0,5 nell'aspetto attuale;
  - scia e punti di scoperta.

### I modelli balistici (nodo 5)

> I modelli balistici e di effetti qui descritti sono semplificazioni a scopo di simulazione di gioco, basate su formule di dominio pubblico e dati storici non classificati. Non rappresentano sistemi reali né contengono informazioni utilizzabili al di fuori del contesto di questo simulatore.


- **Ordigni** (`nucleo/armi.*`, dati in `data/armi/`, formato in `data/armi/FORMATO.md`):
  - punto materiale con resistenza dal Cd per Mach e l'ISA, spinta a fasi, massa che cala nella combustione;
  - navigazione proporzionale vettoriale con limite di g, cercatore con un cono attorno alla velocità;
  - Eulero semi-implicito a 240 Hz; spoletta di prossimità sul punto di massimo avvicinamento dentro il sotto-passo;
    impatto sul terreno;
  - `Balistica::impatto_balistico` per l'indice di sgancio;
  - formule uguali a `tools/armi/traiettorie.py` (README in `tools/armi/`), che controlla i dati sui casi dei dossier;
    le prove del motore rifanno due casi con gli stessi numeri (KAB in cabrata a 20°: 4,57 km in 20,46 s; MIM-23B
    a 40 km: 58,0 s, Mach 2,62).
- **Vulnerabilità** (`data/danni/`): tabelle di probabilità di distruzione e di danno per distanza, per il Prizrak
  contro la frammentazione e per ruolo per gli elementi del sito contro lo scoppio.
- **MIM-23B** (`app/difesa.*`):
  - a «pronta al lancio» un missile alla volta da un lanciatore della sezione dell'HPI assegnato, nella zona di lancio
    del file;
  - puntato al punto d'incontro stimato e guidato finché quell'HPI illumina il Prizrak;
  - lo scoppio dà l'esito sul Prizrak con un'estrazione deterministica: abbattuto o danno sull'Ekran;
  - il successivo 5 s dopo la fine del precedente; i lanciatori si girano verso il bersaglio.
- **Danni al sito** (`DifesaAerea::colpo`): un'estrazione per elemento e per colpo. Un radar fuori uso si spegne;
  l'HPI fuori uso non illumina e la sua sezione non ingaggia; un lanciatore fuori uso perde i missili; senza BCC la
  batteria non valuta. I relitti si disegnano schiacciati e anneriti.
- **Il Prizrak** (`app/volo_prova.*`):
  - baie (`B`, 2,5 s, configurazione «baie_aperte» della firma, maschera della torretta);
  - laser della torretta sul punto guardato (`L`, 40 s di calore, 60 s per smaltirli);
  - due KAB-500L (`Spazio`; con le baie chiuse le apre e le richiude), guidate sulla macchia;
  - indice di sgancio nell'HUD (impatto previsto, bersaglio, caduta, scarto, «SGANCIO»);
  - registro degli esiti.
- **Effetti** (`grafica/effetti.*`, `ResaTerreno::disegna_particelle`): particelle nel mondo nella rampa del fuoco
  (palla di fuoco, fumo, scie dei missili, fiamma, colonne dei relitti), dischi a retino Bayer letti contro lo
  z-buffer, con la foschia; deterministiche.

### Il cockpit (nodo 5)

`grafica/cockpit.*` disegna pannelli, strumenti, cornici e tasti delle viste del telaio (`data/cockpit/prizrak.toml`,
`docs/03_telaio_cockpit.md`) come nelle tavole 3, F7, F8 e F9; le prove (`test/prove_cockpit.cpp`) controllano le zone
contro il file e i pixel contro le tavole. `VoloProva::disegna` segue l'ordine di `cockpit.hpp`:
1. il mondo nella zona «mondo» della vista, con una camera sull'asse del corpo (`camera_corpo`): nella vista alta lo
   sguardo si abbassa perché l'asse cada al centro dell'HUD, nelle console guarda a 75° di lato e 25° in basso;
2. `Cockpit::disegna` con gli `StrumentiVolo` riempiti dal modello di volo e dai sistemi (`VoloProva::strumenti`);
3. le zone dinamiche (`Cockpit::zone_dinamiche`): l'HUD collimato con la camera del mondo, l'MFD sinistro sulla pagina
   CART (carta a fosforo verde), l'MFD destro o la vista sensore con l'immagine della torretta, SPO-15 e indicatore di
   firma come nella tavola 3, la carta di controllo.

Le viste si scelgono con `ComandiBanco::vista` (gli id del telaio); il mouse a sfera afferra l'immagine della torretta
dove la vista la mostra (`VoloProva::area_torretta`).

### La missione e la vista esterna (nodo 6)

- **Dati** (`data/missioni/porta_aperta.toml`): partenza, punti di rotta coi tempi previsti, obiettivi per ruolo su un
  sito (primari gli HPI, secondari PAR e CWAR), finestra, raggi dei punti e dell'uscita, testo dell'ordine coi
  segnaposto.
- **Svolgimento** (`app/missione.*`): punti passati con anticipo o ritardo, esposizione per radar (secondi con la
  traccia), scoperte e agganci, obiettivi distrutti, fine (rientro entro 3 km dall'ultimo punto dopo il bersaglio,
  abbattimento o schianto dopo 4 s, interruzione con `E`), esito, voto da 5 a 1, note del comandante, cronologia
  unita al registro della scena, distanza degli impatti dai primari.
- **Scena** (`app/scena_missione.*`): briefing e debriefing sul tavolo con la palette della carta
  (`data/stile/palette_carta.pal`, esportata da `tools/stile/palette.py`), come le tavole 7 e 11: ordine battuto a
  macchina col timbro, carta di lavoro dal terreno vero (suolo, curve ogni 40 m, reticolo, rotta e minacce a matita),
  foto di ricognizione resa dal motore e stampata a retino; nel debriefing la rotta prevista e volata, le scoperte,
  l'ultima immagine del registratore, l'analisi, il voto. `Invio` decolla e ricomincia.
- **Navigazione** nel volo: punti di rotta sull'HUD (cappelletto sul nastro della prua, sigla e distanza), sulla pagina
  CART e sulla carta; orologio di bordo all'ora della missione.
- **Vista esterna** (`F5`): il Prizrak (`data/modelli/prizrak.toml`, fatto da `tools/modelli/velivolo.py` dal modello
  delle tavole) con baie, torretta ed elevoni nella loro posizione, la KAB-500L e il MIM-23B in volo; inquadrature
  inseguimento, destra, davanti, sinistra, sopra, sotto, dietro l'arma in volo (i lati dopo il nodo 6). Le istanze dei modelli hanno ora anche beccheggio e rollio.
- **Torretta:** la linea di mira ha l'elevazione come asse esterno (avanti, sotto, dietro) e l'azimut ±35° dentro quel
  piano (concept 02 §2): copre i lati anche sotto l'aereo, senza il salto da avanti a dietro.
- **Pilota di prova** (`app/pilota_prova.hpp`): segue la rotta a quota sul terreno e fa la corsa d'attacco con la
  cabrata; dopo lo sgancio sale a 45° per tenere la macchia. Lo usano le istantanee e le prove, non il gioco.
- **Tattica:** la sequenza del concept 02 §5 prevedeva virata di 150° e laser in coda da bassi, oltre i −160° reali del brandeggio. Scelta del 4/11/2026: i limiti restano, dopo lo sgancio si sale verso il bersaglio (manuale, cap. 9 §9.5).

### Il replay (nodo 8)

- **Nastro** (`RegistroComandi`, `app/replay.*`): a ogni passo del volo i comandi puliti (assi analogici in `float`, esatti nel file)
  col brandeggio finale quantizzato, in memoria e nel file solo dove cambiano; un'impronta della scena ogni 600 passi. Il file `.prz`
  ha il formato in fondo a `replay.cpp`; il caricamento controlla tutto e rifiuta con la causa (è pensato per lo scambio: il nome
  della missione non può uscire da `data/missioni`).
- **Determinismo:** `ScenaMissione::decolla` rifà la missione uguale al primo decollo, interfaccia compresa (`azzera_interfaccia`), senza
  ricaricare i dati. Quanto il pilota di prova puntava a mano ora è un comando (`c.punta`).
- **Scena** (`ScenaReplay`): gira su una `ScenaMissione` viva e non salva stati. All'apertura analizza tutto il nastro (1,6 s per 425 s
  di volo, a pezzi da 10 ms per passo): linea temporale e controllo delle impronte. Indietro si rigioca da capo. `R` rientra in volo: la
  scena viva continua coi comandi veri e il suo nastro va avanti da lì.
- **Vista divina** (`app/vista_divina.cpp`): sfondo in cache finché la carta non si sposta di un pixel, bolle
  (`Radar::bolla`, 72 raggi: bisezione sulla SNR, limiti di elevazione, campioni e bisezione sul terreno; ogni raggio è un tratto da-a). Si rifanno a turno, 16 raggi a fotogramma e nessuno in pausa. Mentre il nastro corre, media su 60 fotogrammi con carico circa 11 su 24 thread: 1,9–4,7 ms, al peggio 16,5; il primo fotogramma dopo un salto rifà tutte le bolle (43–108 ms, di più in quota). `Radar::stima` è il calcolo del passaggio,
  ora separato dall'estrazione: `valuta` lo usa, l'impronta non è cambiata. Il disegno non tocca lo stato della simulazione.
- **Viste:** `VoloProva::disegna_osservando` mostra un'altra vista senza toccare quella del pilota, perché i clic del nastro valgono nella
  sua. `G` nel cockpit segue quella del pilota.
- **Cambia l'impronta del pilota di prova** rispetto al nodo 7 (`E546…` → `7BE8…`), solo per gli assi in `float`: stesso esito, stesso voto.
- **Non c'è ancora:** camera libera, camere sui mezzi, segnalibri, statistiche, codice partita. Il volo interrotto chiudendo il programma non
  si salva. Le prove passano senza schermo: `--replay` col driver `dummy` gira e i tasti arrivano dagli eventi di SDL; la prima prova a mano è del 4/11/2026.

### La notte (nodo 34, 0.34.0)

- **Cielo** (`sole.hpp`: `posizione_luna`, `lux_sole`, `lux_luna`; `imposta_sole`, `cambia_luce`, `data/scenari/luce.toml`): palette e foschia di giorno, crepuscolo e notte, già nella tavola 5. L'eclissi del 17/10/1986 è un dato. Sopra i 6° di Sole `il_` è quello di sempre: il pilota vola uguale.
- **Resa** (`Illuminazione`: `dinamiche`, `stelle`, `luna`, `livello_fumo`; `disegna_astri`, `disegna_luci`, `piu_luce`): astri dove il terreno non ha scritto; luci emissive fuori dalla colormap; luci dinamiche per vertice e per faccia, vuote di giorno.
- **Luci** (`prepara_luci`, `luci_della_scena`, `lampo`): città, piste, siti, colonne; `luci_a_terra` per le prove. In guerra oscurate, spente con `al_buio_`.
- **Torretta** (`canale_bl_`, `fattore_canale`, `campo_vista`): entra in `contrasto_a`. Solo a resa, BL con `il_` più forte e scintille; TV dal contrasto vero.
- **Canopy:** `disegna_mondo_dietro_vetro`, 75%, solo di notte. **Foto:** sempre di giorno (`fotografia`, `palette_giorno`).
- **Missioni:** cinque su sei di notte. Il pilota di prova vola «Porta aperta», di giorno: le altre a mano non le ha provate nessuno, e di notte serve il BL, che il pilota non sa scegliere.
- **Non ancora:** vedi il manuale, §12.1.3.

### Il vetro dell'HUD disegnato (correzione 0.78.1)

Chiude la voce I10 di `docs/09_catalogo_e_percorso.md` e la parte di D33 che riguarda la marca della guida d'atterraggio. **Solo disegno**: nessuna regola in `RegoleVolo`, niente che tocchi lo stato, vale anche rivedendo i nastri di prima. Consegna in `correzione_0781_consegna.md`, istantanee in `correzione_0781_istantanee/`. Manuale: volume 1, capitolo 2 (§2.3) e capitolo 3 (§3.5, §3.13), capitolo 7 (§7.8); volume 2, G (§G.3) e C7 (§C7.3); glossario («combinatore», «vetro dell'HUD»).

**Il vetro combinatore** (`grafica/src/cockpit.cpp`: `unita_hud`, `Cockpit::vetro_hud`, `Cockpit::telaio_vetro_hud`, `Pennello::tinta_rettangolo`). Fino alla 0.78.0 il «vetro» era il rettangolo invisibile che `disegna_hud` riceve (la zona `hud` di `data/cockpit/prizrak.toml`, 240 × 226 punti): la simbologia finiva a un bordo che non si vedeva, e i due fili che dall'unità di proiezione dovevano reggerlo cadevano nel frontale dentro la zona dinamica, che `Cockpit::disegna` salva e rimette, e non si vedevano. Ora la lastra è disegnata, sul modello degli HUD sovietici dell'epoca (ILS-31), e **coincide col campo di oggi punto per punto**: `Cockpit::vetro_hud(vista)` è la zona `hud`, la simbologia non si è spostata di un punto e il campo non è stato allargato né ristretto. Attorno, tutto **fuori** dal campo: il bordo alto libero della lastra (due righe: il filo e lo spessore del vetro, un punto più corto per parte, così gli angoli sono smussati senza entrare nel campo), i due montanti (una colonna per tutta l'altezza, due nei due terzi bassi), la traversa (due righe) e i due bracci fino agli angoli alti dell'unità di proiezione. Di mondo il telaio copre due righe sopra e due colonne per parte; traversa e bracci stanno davanti al muso, che è già scuro. Dentro, in `Cockpit::disegna_vetro`, la **tinta**: gli stessi sei punti su sedici del retino del parabrezza scendono di un altro gradino di luce (livello 22; il cielo un gradino verso lo zenit). Nessuna trama nuova dietro le scritte; l'alone delle scritte resta com'era. Niente riflessi sulla lastra. Con l'HUD spento o guasto (`Avionica::hud`) `disegna_hud` torna subito, come prima, e resta il vetro vuoto col suo telaio.

**Le altre viste.** Nella vista alta (`F2`) lo stesso telaio attorno alla sua zona `hud`, coi bracci più lunghi perché l'unità sta sul bordo del pannello abbassato. Guardando in basso (`F7`) la striscia di mondo sono le righe 118–180 del frontale: ci passano i due montanti, senza simbologia (`vetro_hud("basso")` è la lastra del frontale spostata con quelle righe). Dalle viste di fianco (`[`, `]`) e dalle console (`F8`, `F9`) **la lastra non si vede**: sta entro 13,4° dall'asse (telaio compreso) e quelle viste guardano a 90° e a 75° con 32° di campo per parte; `vetro_hud` lì è vuoto, e la prova lo misura. Nella vista esterna non c'è: `data/modelli/prizrak.toml` non ha né l'HUD né l'unità, e non si è aggiunto.

**Natura dei numeri.** Forma e misure del combinatore dell'ILS-31 non si sono trovate in fonte pubblica (due ricerche in rete il 10/11/2026, in russo e in inglese: solo descrizioni generali della SEI-31, nessun campo in gradi né misura del vetro). Tutto il disegno è **PROPOSTA DI GIOCO**: due punti di telaio per parte (`VETRO_MONTANTE`, `VETRO_BORDO_ALTO`, `VETRO_TRAVERSA`), lo smusso di un punto, la tinta (`VETRO_HUD_LUCE` 22, `VETRO_HUD_CIELO` 1, `VETRO_HUD_RETINO` 6). Il campo resta quello di prima: con la focale di 512 punti, ±13,2° di lato e ±12,4° in altezza. Il prospetto dell'abitacolo (`data/cockpit/prizrak.toml`) dà all'HUD 220 × 200 mm: da 47 cm fanno 26,4° × 24°, contro i 26,4° × 24,9° del campo; non si è toccato.

**D33.** *La marca della guida d'atterraggio* («ESTERNO», «INTERNO») stava a `gy + 48`, un punto sotto l'ultima riga d'avviso: le due scritte si coprivano. Ora si scrive per ultima, con le colonne degli angoli: resta dov'era finché il posto è libero, e se no scende di dieci punti alla volta (fino a quattro) finché non urta una scritta, una scala o il quadrato del cursore, che a riposo sta proprio lì sotto (`MARCA_GUIDA_DY`, `VoloProva::marca_guida()`). Una riga più giù, fissa, sarebbe finita sul cursore. *Orizzonte, fascia di ВС e cerchio di ОПТ* interrotti da un avviso lungo: **non toccati**, proposta nella consegna. Il fondo ripulito dietro le scritte è ciò che le tiene leggibili sopra i simboli; l'avviso dura quattro secondi e fra i due nastri non c'è un altro posto libero.

**Due cose misurate facendolo.** I numeri della scala di beccheggio si muovono col mondo e al bordo della lastra vengono tagliati dal ritaglio (un «30» può comparire a metà): è il comportamento di un simbolo collimato, non si è cambiato, e la prova li conta coi punti di fosforo fuori dal vetro (nessuno). Di notte il riflesso della cabina sul parabrezza usa i gradini bassi della rampa del fosforo (`blocco::HUD + 2`): la prova conta come simbologia solo i due verdi dell'HUD (`HUD + 6`, `HUD + 7`).

**Costo.** Misurato con una prova temporanea, alternando sette volte senza e col vetro: calotta, vetro e pannelli del cockpit frontale (`disegna_vetro` + `Cockpit::disegna`) da **1,58 a 1,72 ms** (+0,15 ms; con la tinta fatta dal riempimento a poligono erano 1,92, perciò `tinta_rettangolo` va riga per riga). Il fotogramma intero del frontale in ATT-ZEM sta fra 20 e 22 ms al minimo e fra 31 e 37 al mediano, senza e col vetro: la differenza è dentro il rumore. `--istantanea-volo`: 30,3–30,8 ms prima, 29,1–31,4 dopo; `--istantanea-debriefing`: 65,4 e 65,5 ms.

**Impronta del pilota di prova invariata: `B11DD66B7D36DB3C`**, 28.776 passi, PARZIALE, voto 3. **Nastri fedeli** (`--istantanea-replay … 90`): i 17 di `prova_a_mano/nastri_riferimento/`, `data/regia/porta_aperta.prz` e il nuovo `v0.78.1_pilota.prz` (28.775 passi sul nastro, 42 eventi). **Prove**: 588 casi (584 più quattro in `prove_aggancio.cpp`): la cornice racchiude il campo punto per punto, non ci entra e sopra la traversa copre solo il suo telaio, nel frontale, nella vista alta e guardando in basso, e di fianco la lastra è fuori campo; la tinta tocca solo i sei punti su sedici; ogni scritta, scala, numero della prua e il quadrato del cursore stanno nella lastra, il telaio resta intatto e fuori non c'è fosforo, in NAV, ATT-ZEM, ВПУ, СЕТКА, ПРГ e ATT-VOZ coi quattro modi vicini, col cursore nei quattro angoli, con e senza un avviso lungo; HUD guasto, vetro vuoto con la stessa sagoma, di giorno, al crepuscolo e di notte; la marca della guida e 136 avvisi insieme, a 4000 e a 1050 m dalla soglia, senza sovrapporsi (senza la correzione la prova fallisce 276 volte). Le prove di scritte e avvisi di prima sono verdi senza toccarne le soglie. `PRIZRAK_FOTO_0781=cartella` salva le istantanee.

### IRST e casco: i sensori passivi aria-aria (nodo 78, 0.78.0)

Piano in `docs/07_progetto_armi_e_balistica.md` §6 «Nodo 78» e `docs/08_progetto_puntamento_e_cannone.md` §3, §5.1–§5.3, §6.1, §7 e la riga 78 del §8. Manuale: volume 1, capitolo 9 (§9.14), capitoli 2 e 3, appendici A e B; volume 2, C4 (§C4.3.9, §C4.4.4), C5 (§C5.3.6), A1 (§A1.3.7–§A1.3.8); volume 3, capitolo 7; glossario. **Nessuna arma nuova**: i sensori trovano, designano e misurano. Tutto è al livello di gioco del piano 07 §2: soglie, campi e tempi dei dossier.

**La firma infrarossa degli aerei del mondo** (`data/sensori/firma_ir.toml`, `FirmeIR` in `app/irst.{hpp,cpp}`). Sei classi (caccia, attacco lento, grandi a getto, turboelica, elicotteri, leggeri) coi tipi di `data/traffico_aereo/*.toml` che vi appartengono; per classe il motore in W/sr per aspetto (coda, fianco, fronte) e regime (ridotto, militare, postbruciatore) e la pelle per aspetto a Mach 0,9, che cresce con la velocità come il corpo nero alla temperatura di parete del dossier 06 §5.1. `intensita(classe, aspetto, regime, mach)` va in linea retta fra gli aspetti e fra i regimi. Il regime si ricava dal volo, perché il mondo non ha manette (0,6 in crociera, 1 in salita, 0 in discesa; i caccia d'allarme 2 al decollo, 1 verso la traccia, 0,6 in scorta: STIMA, nel file). Tutti i numeri sono STIMA d'ordine di grandezza, tranne i due del caccia a regime militare, **tarati**: 1000 W/sr in coda e 37 di fronte, perché diano le portate dell'OLS-27.

**L'IRST** (`Irst`, `DatiIrst`; `data/sensori/irst.toml`), sul modello dell'**OLS-27**, un sistema solo (decisione dell'utente del 10/11/2026). Campo ±60° e −15…+60° [M]/[B]; scoperta per contrasto come il dossier 06 §5.3, `E = I·exp(−β·R)/R²` contro una soglia tarata sui **50 km in coda** [M] a 5000 m con 30 km di visibilità (condizioni STIMA): misurato 50,0 km in coda e **15,0 di fronte** [M]; con 5 km di visibilità a 500 m 20,0 e 9,0 km. Estinzione: molecolare che cala con la quota, foschia di Kruse a 4 µm dalla visibilità del meteo, pioggia 0,3–1/km sotto le nubi (`campo_pioggia_`), mediata su tre punti della linea di vista. Sotto l'orizzonte il fondo è terreno caldo e la soglia sale fino a 2,5 volte (STIMA). `Irst::vede` controlla nell'ordine campo, cellula, terreno (`Radar::linea_di_vista`), **nube sulla linea** (`VoloProva::nube_fra`: acceca a ogni distanza), Sole entro 4°, segnale. **La cellula**: misurata sul modello dell'aereo (`tools/stile/prizrak_modello.py`), con la testa del sensore sul dorso davanti al parabrezza (x 7,3 m, 0,15 m sopra la pelle: STIMA), il muso copre sotto −12,7° sull'asse e niente da 11° di lato in poi (`maschera_az_deg`, `maschera_el_deg`). **Scansione**: tre finestre [M] (120° × 75°, 60° × 10°, 20° × 5°) coi tempi di ciclo STIMA dalla velocità del KOLS (18, 1,5 e 1 s); la barra passa da sinistra a destra e ogni sorgente si guarda quando le passa sopra; al più dieci tracce (STIMA), con l'errore d'angolo di 5' [M] fisso per traccia dal seme; chi non si rivede va in MEMORIA e dopo 3 s (STIMA) sparisce. **Aggancio** (`chiedi_aggancio`): una direzione, un raggio e un tempo; vuole il segnale del 70% della portata [M] (2,04 volte la soglia); agganciata una traccia le altre si perdono, e si misura a ogni passo. Oltre **25°/s** [M] rispetto all'aereo, dietro una nube o fuori campo: MEMORIA; entro 3 s si riprende se sta entro 3° (STIMA), poi `EsitoIrst::perso`. **Telemetro laser**: la distanza solo fra 300 m e 3 km [M], ±10 m; altrimenti la traccia ha la direzione sola. **Falsi bersagli** (i numeri non si sono trovati: STIMA dichiarata): a fine giro, col Sole su, una traccia falsa dove sta il Sole se è entro 8° dalla finestra e non coperto, e `⌊1,5 · copertura · area guardata / area del campo + u⌋` falsi dalle nubi illuminate, ognuno in una direzione estratta e tenuto solo se quella linea trova una nube entro 60 km; durano un giro e non si agganciano. Il generatore è `nucleo/casuale.hpp` col seme `seme_sortita_ ^ 0x07801257`.

**Nel volo** (`app/volo_sensori.cpp`, `passo_sensori` subito dopo `cielo_passo`). La leva **IRST** della console destra (voce I1 del catalogo) accende il sensore; parte **spenta** (`cockpit.cpp`: la posizione iniziale passa da 1 a 0, come fu per LOCALIZZ.: fino alla 0.77 non la leggeva nessuno). Le sorgenti (`sorgenti_ir_aggiorna`) sono i voli del calendario in aria, i caccia decollati e gli E-3 delle orbite, gli stessi che vedono i radar, e si rifanno solo con l'IRST acceso o a un'interrogazione. **Modi di combattimento vicino** (`comando_modo_vicino`, tasto `` ` ``, bit 56): ВС, ОПТ, ШЛЕМ, Фи0, niente; con un modo l'HUD è in ATT-VOZ. **ВС**: la fascia di 3° da −10° a +50° [B], aggancio da solo dopo 1 s (segnale quattro volte la soglia) fino a 3 s (alla soglia), con la soglia per 1,2 (STIMA). **ОПТ**: il cerchio di 2,5° [B] sull'asse o sul cursore dell'HUD, `AGGANCIO`, 0,3 s (STIMA). **ШЛЕМ**: l'anello del casco, `AGGANCIO`, passaggio all'IRST in 0,75 s (STIMA; `passaggio(casco, irst, aria)`). **Фи0**: «ФИ0: NESSUN CERCATORE» (i missili aria-aria sono del nodo 81). **AGGANCIO in ATT-VOZ** (`comando_aggancio_aria`) è dei sensori d'aria e non va mai alla torretta; con un bersaglio agganciato lo lascia. `traccia_aria()` dà la `Traccia` della catena d'aggancio (sorgente IRST, genere aria, distanza misurata o assente) e `designato_aria()` il bersaglio d'aria designato: è accanto a `designato()`, che resta quello di terra, perché nessun'arma lo usa ancora (nodi 79 e 81).

**Il casco** (`AnelloCasco`; decisione 8, senza sguardo libero): l'anello è un azimut e un'elevazione dall'asse; entrando in ШЛЕМ e a ogni cambio di vista va al centro della vista fissa (`Cockpit::sguardo`), e il comando di brandeggio dei tasti lo sposta di 10° per campo ma non oltre **20°/s** [M], dentro **±60° e −15…+60°** [M] e dentro ±24° e ±14° dal centro della vista (PROPOSTA DI GIOCO); nelle viste di fianco sta sul limite dei 60°. Vale nelle viste di cabina (`F1`, `F2`, `[`, `]`), dove si disegna (`disegna_anello_casco`). Sul nastro il brandeggio che va al casco usa lo stesso **bit 55** del cursore: a chi va lo dice il modo, che il nastro rifà (`al_casco_`). Non designa a terra.

**HUD ATT-VOZ** (`disegna_aria`, solo lettura): le tracce come segni piccoli, il cursore (in ОПТ il cerchio), la fascia di ВС, il cerchio con quattro tacche sul bersaglio agganciato col punto quando il laser misura (lampeggia in memoria; fuori dal vetro una freccia), «D 2,45 Л» o «D 12 З» o «D --» sotto il nastro della quota; in alto a sinistra il modo e «IRST LARGA / ... / AGG / MEM 2». Nessuna scala nuova: le zone di lancio sono del nodo 81. **Lista aria e pagina ВОЗД.** (`lista_aria`, `pagina_aria`, `tasto_aria`; MFD sinistro: **RCS, di nuovo MET, di nuovo ВОЗД.**, il tasto diventa ВОЗ): le tracce dell'IRST e quelle dei quadri militari dell'est copiate ogni 10 s (STIMA; le «tracce da terra» in ricezione del dossier 02 §6.3), senza quella entro 3 km dalla propria posizione; una traccia di terra entro 3° da una dell'IRST è la stessa riga. Filtri TUTTI, CACCIA, GRANDI, ELICOTTERI, SCONOSCIUTI; tasti FIL, SET, SEL, AGG, FIN (con FIN: AZ−, AZ+, EL+, EL−). **Il tipo non c'è mai**: l'identità è `?`, `N` (ha risposto al Parol') o `P` (piano noto a terra), e la classe si riconosce con l'IRST agganciato entro 3 km per 2 s o a occhio di giorno entro 200 aperture alari (PROPOSTA DI GIOCO); quel che si sa vive con la traccia (`note_aria_`), non con l'aereo. Il carattere a fosforo ha due lettere in più, Ш e Ф (`tools/stile/glifi_fosforo.py`; cambia solo `fosforo_5x7.fnt`, 130 glifi).

**IFF Parol', interrogazione** (`comando_iff`, tasto `/`, bit 58; `data/sensori/iff_parol.toml`, `DatiIff`). Vuole l'IFF acceso. Risponde chi ha il Parol' (dossier 32 §7.3): un reparto sovietico (le nove basi sovietiche di `militari.toml`; Holzdorf, della NVA, no) con un tipo che lo monta (Su-24 [A]; MiG-23, MiG-27, Su-17, Mi-24, Mi-8, An-26 STIMA), entro 60° dall'asse e 80 km, a linea di vista (STIMA). Chi risponde prende la `N`; **chi non risponde resta ignoto**. **Emette**: per un secondo `iff_emette()` è vero, `emette()` lo conta e `DifesaAerea::iff` lo dà agli ascoltatori come un emettitore in più (1,532 GHz [M]; 500 W, 6 dBi, 60°: STIMA), ultimo nell'ordine di `ascolta`; alla quinta interrogazione sentita la stazione identifica «l'interrogatore IFF», e la batteria va in allerta come per il Relyef. Nel debriefing: l'evento «Interrogazione IFF n. …: emette», «Interrogazione IFF ascoltata: …» e la riga «IFF: n interrogazioni…» (`missione.cpp`); nelle prove la voce `elint:` col nome dell'apparato. IRST, casco e localizzatore non entrano in `emette()`; il telemetro laser nemmeno (33 §4.1).

**D30, l'avviso dell'HUD sopra una scala** (solo disegno, anche per i nastri di prima). Una riga d'avviso di 40 lettere era larga quanto il vetro e attraversava il nastro della quota. Ora l'avviso sta **fra i due nastri** (`NASTRO_VEL_X`, `NASTRO_QUOTA_DA_DESTRA`): 24 lettere per riga e fino a cinque righe (`AVVISO_LETTERE`, `AVVISO_RIGHE`), con l'ultima dov'era la riga di sempre e le altre che salgono; in ПРГ fra il nastro della velocità e la scala della distanza (20 lettere, sei righe). La frase della voce di bordo sale sopra il blocco. Le scale hanno il loro rettangolo (`scale_hud()`: i due nastri e la scala del ПРГ) e `scritta_libera` lo evita, così anche una colonna d'angolo molto lunga scavalca il nastro. Due cose trovate facendolo: i numeri dei nastri si fermano sei punti prima dei capi, così il nastro finisce dove finisce la sua linea; e il riquadro dell'obiettivo è quattro punti più giù (la sua prima riga stava sopra la fine del nastro della velocità). La scala di beccheggio si muove col mondo: le sue linee passano dietro le scritte e i suoi numeri non si scrivono dove ne coprirebbero una, come dalla 0.76.1 (`numeri_beccheggio_hud()` li dà alla prova). La fascia di ВС e il cerchio di ОПТ sono simboli, non scale: un avviso a più righe li interrompe per i suoi quattro secondi. **La prova degli avvisi** (`urti_hud` in `prove_aggancio.cpp`) ora controlla anche **scritta su scala**: nessuna scritta sui nastri, sulla scala del ПРГ né su un numero della scala di beccheggio, in ATT-ZEM, ВПУ, СЕТКА, ПРГ, NAV e ATT-VOZ coi quattro modi vicini (1980 HUD, 68 messaggi veri).

**Da sistemare passando.** D27: l'aiuto del selettore STAZ. diceva ancora «NON COLLEGATO … ARRIVA COL NODO 76»; ora dice che cosa fa. P7: le tabelle delle regole e del nastro di `A1_motore.md` (§A1.3.7–§A1.3.8) erano alla 0.73.0, ora alla 0.78.0 (`effetti_074`, `carico_075`, `aggancio_076`, `guidate_077`, `correzioni_0771`, `sensori_078`, il formato `PRZRPLY8`, i bit 53–59, i nastri di riferimento), e gli indici dei tre volumi dicono la versione giusta.

**Regola** `sensori_078`, spenta per i nastri < 0.78 (`ScenaReplay`) e fuori dal nastro. Spenta: `` ` `` e `/` scrivono «NON COLLEGATO» come alla 0.77, la leva IRST pure, dopo MET il tasto RCS torna alla firma, in ATT-VOZ `AGGANCIO` e il brandeggio vanno dove andavano. `passaggio` e `sensore_presente` hanno un parametro in più: senza, IRST e casco restano «NON COLLEGATO» come al nodo 76. **Nastro**: formato `PRZRPLY8` invariato; nessun bit nuovo (liberi restano 60–63).

**Impronta del pilota di prova invariata: `B11DD66B7D36DB3C`**, 28.776 passi, PARZIALE, voto 3: il pilota non accende l'IRST, non cambia modo e non interroga; con la leva spenta `passo_sensori` non guarda niente e non estrae niente. **Prove** (`prove_sensori.cpp`, 17 casi): la firma per classe, aspetto, regime e velocità; la portata in coda e di fronte con l'aria limpida e fosca e sotto la pioggia; nube, Sole, terreno caldo, muso e campo; la scansione, l'aggancio e il telemetro dentro e fuori portata; l'inseguimento oltre la velocità angolare, la memoria e la perdita; i falsi dal Sole e dalle nubi, dal seme; l'anello del casco ai suoi limiti e alla sua velocità; i passaggi, mai verso terra; ВС, ОПТ, ШЛЕМ e Фи0 in volo; l'IFF (risponde il MiG-23 sovietico, non il MiG-21 della NVA, l'F-15 né il Tu-154; restano ignoti); la lista coi filtri e la classe; l'interrogazione ascoltata dalla Wasserkuppe e nel registro, IRST casco e laser no; la regola spenta; due corse uguali bit per bit; la pagina ВОЗД. dentro l'MFD e l'HUD in ATT-VOZ senza sovrapposizioni; un nastro con `` ` ``, `/` e il brandeggio al casco rigiocato uguale. `PRIZRAK_FOTO_078=cartella` salva le istantanee. Cambiate: `prove_aggancio.cpp` (scritta su scala, ATT-VOZ e sei messaggi nuovi nella prova degli avvisi), `prove_replay.cpp` (i nastri finti spengono anche `sensori_078`).

### Il cursore nel vetro, gli avvisi a capo, i punti non scritti (correzione 0.77.1)

Chiude le voci D1, D2, D23, D24, D25 e P6 di `docs/09_catalogo_e_percorso.md`. Nessuna funzione nuova; consegna in `correzione_0771_consegna.md`.

**Il cursore dell'HUD** (D1). Scendeva a −18° (`CursoreHud::EL_MIN`, nodo 76) e il vetro finisce a −12,4°: sotto non si vedeva. Ora si ferma a **−11,5°** (`CursoreHud::EL_MIN_VETRO`, PROPOSTA DI GIOCO), lo stesso numero del bordo dei rombi del ПРГ (`PRG_EL_MIN_DEG`, che ora è definito da quello): cursore e rombi hanno gli stessi angoli in ogni modo. Si è cambiato il limite e non solo il disegno, perché un cursore disegnato sul bordo e in realtà più in basso avrebbe designato un punto diverso da quello che si vede. La posizione del cursore entra nella simulazione (voce sotto il cursore, designazione del punto a terra): **regola `correzioni_0771`**, spenta per i nastri < 0.77.1 (`ScenaReplay`) e fuori dal nastro. Nel disegno, a regola accesa, il quadrato resta tutto nel vetro anche negli angoli bassi, dove la proiezione lo portava un punto fuori (come i rombi). Negli angoli bassi le scritte fisse (M, G, manetta) lo coprono in parte.

**Gli avvisi lunghi** (D2). La riga d'avviso dell'HUD mostra ogni riga del registro per 4 s, centrata: oltre le 40 lettere usciva dai lati del vetro. I messaggi che possono passarle sono decine, e molti portano nomi presi dai dati (armi, elementi della difesa, fari, punti): invece di accorciarli uno per uno, la riga **va a capo** (`righe_avviso` in `testo.hpp`, `VoloProva::righe_avviso_hud`): fra due parole, senza «·» appesi, fino a tre righe, poi «…»; con due o più righe il blocco sale di una riga. Il registro, l'Ekran e il debriefing tengono il testo intero, che non cambia: nessun messaggio è stato riscritto. Due difetti trovati facendolo, corretti perché sono lo stesso (la riga d'avviso non si leggeva): **in ПРГ** un avviso oltre le 19 lettere copriva la scala della distanza del nodo 77; ora sta a sinistra della scala (28 lettere per riga, fino a quattro righe; `PRG_SCALA_DA_DESTRA`); e **il carattere a fosforo non aveva il «·»**, che sull'HUD usciva «?» in ogni «SGANCIO … · QUOTA …»: aggiunti «·» e «…» (`tools/stile/glifi_fosforo.py`; cambia solo `fosforo_5x7.fnt`, 128 glifi). «SGANCIO: SOLO LA KAB-500L, LE ALTRE ARMI NON SONO COLLEGATE» resta: a regole accese non esce più, ma lo scrivono i nastri della 0.75. Solo disegno, anche per i nastri di prima.

**Misure** (D24). Rimisurate con `prove_guidate.cpp`, che ora le stampa tutte: Kh-29T e L a 250 m/s da 1000 m, picco **438 e 442 m/s** (i commenti dei file dicevano 437 e 443). Kh-58: i commenti e il README mescolavano due misure. **Col profilo del gioco**: 40 km da 200 m in 107 s con picco **590 m/s**; 70 km da 5 km in 173 s con picco **669**; 70 km da 10 km in 134 s con picco 735. **In volo livellato senza profilo** (la misura di controllo): 566, **699**, 772. Il «670» del file era la prima, il «699» del README la seconda; il «780 da 10 km» non torna con nessuna delle due. STIMA tarata, misurata: `kh58.toml`, `kh29t.toml`, `kh29l.toml`, questa pagina e il manuale dicono gli stessi numeri.

**Documenti.** Il pannello di LOCALIZZ. è sulla **console destra, `F9`** (`data/cockpit/prizrak.toml`, vista `console_d`): sbagliava la consegna del nodo 77 (`F7`), il manuale ora dice il tasto (D23). Scritto nel manuale ciò che nessun documento diceva (D25): due KAB-500Kr per baia principale e una per le altre guidate; la KAB-500Kr non ha finestra, vale il ПР (1,5–9 km dal punto, 500–5000 m, 30°, M 1,2); ПР è un consenso e non un blocco; la spoletta МГН/ЗАМ non si sceglie per le guidate; «ПРГ: AGGANCIO LASCIATO» quando un radar era agganciato, «ПРГ: NESSUN RADAR SOTTO IL CURSORE» quando non ce n'era; C− scende e C+ sale, in tondo; l'editor non scrive `[carico]`, e una missione che lo aveva lo perde al salvataggio. Il manuale visto e non toccato (P6): `E1_danni.md` (ODAB e incendiarie si sganciano armate dalla 0.76: verificato con uno sgancio di ZB-500Sh e di ODAB-500P), `A1_motore.md` (impronta e storia), `A_tasti.md` (intestazione, `Spazio`, AGGANCIO, `F4`), `15_replay.md`.

**Impronta del pilota di prova invariata: `B11DD66B7D36DB3C`**, 28.776 passi, PARZIALE, voto 3, 479,6 s: il pilota non porta il cursore sotto −11,5°. **Nastri fedeli** (`--istantanea-replay … 90`): i 15 di `prova_a_mano/nastri_riferimento/`, `data/regia/porta_aperta.prz` e il nuovo `v0.77.1_pilota.prz`. **Prove**: 567 casi (564 più tre in `prove_aggancio.cpp`): il cursore nei quattro angoli e in basso al centro, in ATT-ZEM e in ПРГ, a regola accesa (tutto nel vetro) e spenta (esce sotto); `righe_avviso` per ogni lunghezza e forma di parole; 62 messaggi veri coi valori più lunghi e una scritta per ogni lunghezza fino a 130, in ATT-ZEM, ВПУ, СЕТКА, ПРГ e NAV (1152 HUD): ogni riga nel vetro, nessuna sopra un'altra scritta, i veri interi, ogni lettera nel carattere. `PRIZRAK_FOTO_0771=cartella` salva le istantanee.

### Le guidate aria-superficie (nodo 77, 0.77.0)

Piano in `docs/07_progetto_armi_e_balistica.md` §6 «Nodo 77» e `docs/08_progetto_puntamento_e_cannone.md` §3.7, §5.2, §6.1, §7 e la riga 77 del §8. Il lotto: Kh-29T e KAB-500Kr (TV), KAB-1500L (laser, bomba), Kh-58 (antiradar); la Kh-29L (laser, missile) è scritta e provata ma **fuori dal carico** per decisione dell'utente del 9/11/2026 (sotto); niente armi a comando. Cercatori, guida e memoria sono soglie e tempi dei dossier, al livello di gioco del piano 07 §2. Il manuale lo aggiorna la sessione dopo: l'elenco di ciò che cambia per chi gioca è nella consegna (`nodo_77_consegna.md`). Il nodo è stato scritto in due sessioni: la prima si è fermata mentre tarava le prove dei cercatori TV, la seconda l'ha ripreso e chiuso.

**Le regole senza stato** (`app/guidate.{hpp,cpp}`, perché si provino da sole): `famiglia(DatiArma)` (TV; laser dopo lo sgancio, le KAB; laser prima del lancio, la Kh-29L, da `aggancio = "prima"`; antiradar). `vede_tv(arma, VistaTv, prima_del_lancio)` col motivo come lo scrive la pagina, nell'ordine in cui il pilota li sistema: BAIA CHIUSA, SERVE IL PUNTO, FUORI DALLA BAIA, CARDANO, LUCE, PORTATA, NUBE, FUMO, CONTRASTO. Soglie: luce ≥ 50 lux [A]/[M] (`luce_min_lux`), contrasto ≥ 0,2 la T e 0,15 la Kr [M], cardano dal file (30° la T, STIMA sulla L; 40° la Kr [M]), portata d'aggancio 16 km la Kr con 10 km di visibilità [M] e 12 km la T (la massima di lancio [A]/[M]), in proporzione alla visibilità sotto i 10 km (STIMA), fumo e polvere oltre il 40% del campo (Kr [M]; lo stesso per la T, STIMA), aggancio in 1,5 s (STIMA, 33 §6). Campo per l'immagine: 2,8° × 2,1° la T [A]/[M], 3,2° in diagonale la Kr [M]. **La baia** (`vista_dalla_baia`, decisione 13 del progetto 08): la linea dalla testa dell'arma deve uscire dall'apertura; l'arma sta a metà dell'altezza della baia (STIMA) e a poppa (PROPOSTA DI GIOCO). Con le misure di `baie.toml` (5,0 × 1,6 × 0,95 m, STIMA [B]) la Kh-29 (3,9 m) vede da **23,4° sotto l'asse** in avanti, la Kr (3,05 m) da 13,7°, di lato da 30,7°: è la misura che il progetto chiedeva al posto dei «±25° attorno a 45°». Codici laser K1–K5 [M], di serie K2; `vede_codice`. Sottobande A, A', B, C; `massima_kh58_m` (40 km da 200 m, 70 km da 5 km [M], lineare in mezzo; sopra resta 70, STIMA: i 100 km da 10 km il missile del gioco non li fa); `punto_al_buio` (oltre la memoria 2,5° più l'1% del volato al buio, STIMA del 08 §3.7.3); il profilo della Kh-58 (salita a 20°, picchiata quando il radar è 27° sotto la rotta: il profilo [A], gli angoli STIMA tarati sulle portate).

**Il localizzatore** (`app/localizzatore.{hpp,cpp}`, `data/sensori/localizzatore.toml`): FINZIONE dichiarata sul modello della Fantasmagoriya (dossier 03 §8.3, 02 §7, 29 §5.5). Sente i radar accesi della difesa davanti, entro ±30° [B] e da +10° a −47° [M], a linea di vista, nella sottobanda accesa, con la potenza che arriva come la Beryoza (lobo principale per i radar che girano e per l'illuminatore che guarda il Prizrak, se no i lobi laterali; sensibilità −65 dBm e 10 dBi, STIMA [B]). Errore di direzione 2,5° (STIMA), uno per radar e fisso per la sortita, dal seme (`seme_sortita_ ^ 0x077010CA`, splitmix). Il tipo dalla libreria della Beryoza: riconosce l'onda continua dell'HAWK (Х), il resto «?». La distanza non la misura: quella della voce della lista entro 300 m dal radar (STIMA), con l'errore della lista; se no dopo 10 s e 3° di rilievo cambiato, col 15% d'errore (STIMA). Chi tace sparisce subito. Dieci volte al secondo. Le quattro sottobande del PRGS-58 [M] hanno confini non pubblicati: PROPOSTA DI GIOCO, 1,2–3,5–6–8,5–11 GHz; nel teatro A prende i radar di scoperta in S e L, C l'HAWK (CWAR e HPI, 10 GHz); il PAR (0,5–1 GHz) è fuori da tutte. **Non emette**: `VoloProva::emette()` e gli ascoltatori non lo conoscono.

**Nel volo** (`app/volo_guidate.cpp`, `passo_guidate` dentro `passo_armi`, prima che le armi avanzino). **TV**: sulla pagina ARMA il terzo tasto è **AGG** (`comando_agg_arma`): passa il punto della torretta al cercatore dell'arma scelta, o lo spegne. `passo_cercatore`: finché cerca prende il punto dalla torretta (che lo deve tenere in PUNTO; la Kr anche in AREA), poi lo tiene da sé e segue il mezzo in marcia; CERCA, AGGANCIA (1,5 s di fila), AGGANCIATO; se una condizione cade torna a cercare («CERCATORE … PERSO (motivo)», voce «AGGANCIO PERSO»). A baie aperte la torretta in avanti è mascherata (concept 02 §2): il gesto è torretta in PUNTO, AGG, baie aperte, e il cercatore prende il punto dalla memoria degli 8 s della torretta. **ПР** (`calcola_pr_guidata`): cercatore agganciato, distanza fra minima e massima di lancio, quota nei limiti del file, e i limiti di sgancio dalla baia (inclinazione ≤ 30°, M ≤ 1,2: 29 §13.5). **Lancio** (`lancio_guidata`, `lancio_passo`): `Spazio` con la stazione su una guidata; negato, col motivo nel registro, senza armamento, a carrello compresso, fuori quota, a cercatore non agganciato (il lancio su coordinate non esisteva), senza radar agganciato o con la testa che non copre la banda. L'arma parte dall'eiettore come le bombe (4 m/s; la spinta dell'AKU-58 non è pubblicata, STIMA) con la velocità al suolo dell'aereo; l'antiradar apre le baie da sé e le richiude, TV e laser le hanno già aperte e le chiude il pilota. **Dopo il lancio** (`riferimento_guida`, uno per arma in `guide_`, che vive finché l'arma vola): la TV segue il suo punto e lo perde con fumo, nube, luce sotto la soglia o fuori dal cardano («BERSAGLIO PERSO (motivo), VA DRITTA»; dopo l'aggancio il contrasto non si rifà, PROPOSTA DI GIOCO); la Kr sotto i 100 m dal punto non corregge più [M]; la Kh-29T da 0,8 s [A]/[M] punta per 1,5 s l'8% della distanza più in alto (la salita programmata: durata e altezza STIMA). Le laser vedono la macchia solo col loro codice. La Kh-58 sente il suo radar se è acceso, nella banda della testa ed entro 50° dalla rotta (STIMA); se tace, memoria: vola sull'ultima posizione, e se torna entro i 15 s [M]/[A] lo riprende; oltre va sull'ultimo punto con l'errore, e non riprende più. La spoletta di prossimità scoppia come l'urto. **Motore del nucleo** (`nucleo/armi`): `guida_cercatore` (tv, antiradar) guida col riferimento che dà chi lancia, con la stessa legge di navigazione proporzionale; niente altro di nuovo.

**Laser.** La **KAB-1500L** è una `bomba_laser()` come la KAB-500L: stessa strada (`kab_scelta`, consenso con `simula_sgancio` e il cono più stretto, indice, AUTO a T−12), con la sua finestra e la sua quota (1000–8000 m); una per baia principale, dal 1987 (STIMA dichiarata, registro del piano 07). **Finestra misurata** dalla prima sessione col criterio della KAB-500L (`kab1500l.toml`): sganci veri a 800 km/h da 9 quote fra 1000 e 6000 m, bersaglio spostato ogni 125 m lungo la rotta e ogni 100 m di lato, laser dallo sgancio e a T−12, tenuto ciò che cade entro 5 m nei due modi: caduta 14,1–36,3 s, corto da −2125 a −2625 m, lungo 1125–1500 m, di lato 1200–2100 m; da 8000 m (43 s) nessuno sgancio va, perché il laser dura 40 s. La seconda sessione non l'ha rimisurata: ha la prova dello sgancio al consenso (0 m dal punto). **Codici**: per arma al carico (`CaricoBaia::codice`, del nodo 75), per il laser in volo dalla pagina LASER con **C−** e **C+** (`codice_laser_`, K2 alla partenza); la pagina nuova (`pagina_laser_077`) scrive il codice del laser e, per ogni baia con un'arma laser, il suo, con OK o NO. Codice diverso: l'arma non vede la macchia e cade balistica.

**La Kh-29L è fuori dal carico** (decisione dell'utente del 9/11/2026). Il cercatore aggancia la macchia prima del lancio, dalla baia aperta; ma a baie aperte la torretta è mascherata in avanti fino a −35° entro ±20° d'azimut (concept 02 §2, `mascherata()`), e il cercatore vede entro 30° dall'asse [A] e, dalla baia, da 23,4° in giù. Le due zone si sfiorano solo nell'angolo, appena fuori dai 20° di lato: col proprio laser il Prizrak non la porta all'aggancio. **Misurato** per altezza dell'asse dell'arma sopra le porte (prove temporanee, griglia a 0,25°): a 0,54 m (l'AKU-58 di 0,22 m al soffitto) vede da 26,1° e non c'è fascia; a 0,475 m (oggi, metà baia, STIMA) 23,4° e 0,25 gradi quadri; a 0,43 m 4 gradi quadri; a **0,39 m**, il più basso che ci sta con le ali di 1,10 m a X (alte 0,78 m), 19,5° e 10 gradi quadri (20–24° di lato, 18–22,5° sotto l'asse); 0,30 m non ci sta. A 0,39 m in volo: ПР per 2,2 s da 2000 m e 1,0 s da 1000 m sulla traccia giusta; dritti dopo il lancio la torretta arriva al limite (34°, −35°) dopo 16 s e il missile manca di 335–408 m; chiudendo le baie e virando sul bersaglio cade sulla macchia. Servirebbe un eiettore abbassato di 15 cm, inventato, per un'arma da esperti: l'utente l'ha tolta, come Kh-25 e Kh-23. **Nel motore**: `fuori_dal_carico` in `kh29l.toml` (`DatiArma::fuori_dal_carico`, `FORMATO.md`); `armi_per_baia` non la offre e la schermata non la propone; dati, modello e guida restano, `verifica` accetta ancora un carico che la porta (i nastri 0.75–0.76 che la gettano si rivedono) e le prove la montano a mano. La guida dopo il lancio è provata con un lancio forzato (`prova_lancio_guidata`). La baia e la Kh-29T restano come sono.

**Antiradar in cabina.** Il selettore **LOCALIZZ.** del pannello GUERRA ELETTRONICA (SP, 1, 2, 1+2; di serie spento) accende una o tutte e due le sottobande montate a terra. Con la Kh-58 sulla stazione l'HUD passa in **ПРГ** (`ModoHud::prg`, `disegna_prg`): un rombo per radar sentito con «Х» o «?», il cursore dell'HUD (il brandeggio va al cursore anche con la TV accesa), AGGANCIO sul rombo (`emettitore_`; senza rombo lascia l'aggancio), il quadrato sul radar agganciato, la scala 0–80 km con la massima di lancio (tacca lunga) e la distanza stimata (triangolo), fra la scala di beccheggio e il nastro della quota, col suo rettangolo fra le scritte dell'HUD perché niente le finisca sopra; in alto a sinistra «ПРГ Kh-58 ×n» e «LOC …». Il localizzatore sente fino a −47° ma il vetro dell'HUD finisce 12,4° sotto l'asse: un radar più in basso (da 5000 m, tutto ciò che è entro una ventina di km) sta sul bordo, a −11,5° (`PRG_EL_MIN_DEG`, PROPOSTA DI GIOCO), e il cursore lo prende lì (`emettitori_hud` dà gli stessi angoli del disegno). ПР vuole la testa che copre la banda, la distanza stimata e dentro minima (10 km, STIMA) e massima. Un radar che tace prima del lancio: «ПРГ: IL RADAR TACE, AGGANCIO PERSO». **Il gancio per l'IA**: `DifesaAerea::accendi_radar(indice, si)`; un radar fuori uso resta spento. Chi decide di spegnere è il nodo 82. **Registro**: i lanci del Prizrak («LANCIO Kh-58 N. 1 · …», «LANCIO NEGATO: …») nella linea del tempo del replay sono armi, non minacce come «LANCIO MIM-23B DA …» (`scena_replay.cpp`, `tipo_di`), e un lancio negato non fa il rumore del lancio (`annota`).

**Velocità dei missili** (punto 4; tabelle STIMA tarate, tutte scritte nei file con la misura in `prove_guidate.cpp`). **Kh-29T e L**: la resistenza comune del dossier 29 §2 per 1,2 dimezzata; col PRD-280 [M] (22,8 kN per 6,2 s, circa 220 m/s di Δv) lanciate a 250 m/s da 1000 m arrivano a **438 m/s la T e 442 la L** (Mach 1,3), contro i 450 m/s della T [B]. I 600–720 m/s [B] non si raggiungono con quel motore: servirebbero più di 350 m/s di Δv. **Kh-58**: la tabella per 0,45, tarata sulle portate [M] col profilo del gioco: **40 km da 200 m in 107 s** (a 4 m dal punto), 70 km da 5 km in 173 s; picco su quei due voli 590 e **669 m/s**, 735 da 10 km (in volo livellato senza profilo, la misura di controllo: 566, **699** e 772; rimisurati alla 0.77.1), dentro i 1195 m/s [M], che col motore [A] non si raggiungono (Δv al più 627 m/s). I 100 km da 10 km [M] nemmeno: la batteria di 200 s finisce prima. Le tabelle di prima restano in `cd_prima_della_077` (sotto).

**Firma ed emissioni** (punto 5, 08 §6.1). La baia aperta per l'aggancio è la firma delle baie aperte che c'è, per tutto il tempo: l'aggancio non sopravvive alla baia chiusa. Il missile in volo: fiamma finché il motore spinge e scia per tre secondi dopo (effetti); una volta al secondo `DifesaAerea::osserva_missile` lo fa guardare da chi sta nelle batterie con la legge di Andrews del Prizrak: di giorno 30 m² di fumo (STIMA [B]) finché il motore spinge e per 10 s dopo (STIMA), di notte la fiamma come il postbruciatore; entro 60 km (STIMA), a linea di vista e senza nubi in mezzo; chi lo vede mette la batteria in allerta. Per i radar ogni missile è un'**eco nuova** di 0,1 m² (STIMA [B], dossier 06 §4), identità 900 + numero (`missili_nel_cielo`): entra nel cielo del calendario, e **dove il cielo non c'è** (guerra aperta, traffico spento) il Prizrak e i suoi missili passano lo stesso alla difesa. Nella prova il CWAR apre la traccia sulla Kh-58 quando è 357 m sopra la quota di lancio. **Non fatto**: l'eco e l'avvistamento non entrano ancora nella catena delle prove (06 §3.4, 08 §6.2) né nel debriefing; nessuna IA reagisce al missile oltre l'allerta (nodo 82).

**Carico** (`carico.*`, `scena_carico.cpp`). Codici e teste erano già nel formato del nodo 75 (`B1=kh58,1,K2,C`). In più `localizzatore=A',B`, le due sottobande montate a terra: si scrive solo se non sono quelle di serie (A e C), così il testo dei carichi di prima resta uguale e il formato del nastro non cambia (`PRZRPLY8`). `verifica` vuole due sottobande diverse fra le quattro. La schermata ha una riga in più, la ventiduesima: LOCALIZZATORE · SOTTOBANDE «1: A · 2: C», che gira fra le dodici coppie; sta nel foglio (l'ultima riga a 377 punti, i totali da 398, i bottoni a 448). La riga c'è sempre: fuori dai nastri la regola è accesa, e un nastro di prima non passa dalla schermata; a regola spenta è grigia.

**Regola** `guidate_077`, spenta per i nastri < 0.77 (`ScenaReplay`) e fuori dal nastro. Spenta: come la 0.76 (missili e TV «NON ANCORA COLLEGATA», la KAB-1500L pure, C− e C+ tenui e fermi, la pagina LASER di prima, LOCALIZZ. non collegato, niente ПРГ, nessun missile nel cielo né guardato). **Dati cambiati e nastri di prima**: le Kh-29 e la Kh-58 fino alla 0.76 si potevano solo gettare inerti, e una copia inerte cade con la resistenza dell'arma; perciò i file tengono la tabella di allora in `cd_prima_della_077` (`DatiArma::cd_076`, `FORMATO.md`) e a regola spenta il getto usa quella (`inerti_076_`). Il selettore LOCALIZZ. parte da 0 invece che da 1: a regola spenta non lo legge nessuno.

**Impronta del pilota di prova invariata: `B11DD66B7D36DB3C`**, 28.776 passi, rientro, PARZIALE, voto 3, 479,6 s: il pilota usa la KAB-500L, che passa per `bomba_laser()` e riceve la macchia col suo codice K2, uguale a quello del laser. **Nastri fedeli**, rigiocati con `--istantanea-replay … 90`: i 14 file di `prova_a_mano/nastri_riferimento/` (`v0.72.6_finestra.prz` in due letture), `data/regia/porta_aperta.prz` e il nuovo `v0.77.0_pilota.prz` (28.775 passi sul nastro, 42 eventi).

**Prove** (`prove_guidate.cpp`, 16 casi): famiglie e velocità tarate; `vede_tv` motivo per motivo e la geometria della baia; la Kh-29T da AGG. ARMA all'impatto (baia chiusa, lancio negato, aggancio, ПР, 0 m dal punto); di notte niente aggancio; il fumo dopo il lancio (persa a 3 s, cade a 1442 m) e la Kr cieca negli ultimi 100 m (1,2 m); una nube dopo il lancio per la T e per la Kr (2063 e 844 m) e due corse uguali bit per bit, con e senza nube; la Kh-29L col codice sbagliato, la baia e la zona mascherata; la Kh-29L dopo un lancio forzato (sulla macchia a 0 m; col laser in K4 a 2721 m; col laser spento a 7 s a 98 m); la KAB-1500L col codice giusto (0 m), sbagliato (1396 m) e col laser spento un secondo dopo l'accensione (1302 m); il localizzatore da solo; la Kh-58 sul CWAR acceso (4 m, e l'eco sui radar), spento 10 s e ripreso (4 m), spento per sempre (memoria finita, 182 m), testa B senza la banda (niente ПР, niente lancio), radar che tace prima del lancio, due corse uguali; il cursore dell'HUD sul rombo del CWAR in ПРГ, AGGANCIO che lo prende e poi lo lascia; la regola spenta; firma ed emissioni (baia, localizzatore, `osserva_missile` di giorno, di notte, dietro una nube, lontano); le sottobande nel carico; la pagina LASER e la TV del cercatore dentro l'MFD e l'HUD in ПРГ senza scritte sovrapposte. `PRIZRAK_FOTO_GUIDATE=cartella` salva le istantanee della consegna. Cambiate: `prove_carico.cpp` (22 righe, con la riga del localizzatore; la Kh-29L non offerta, ma valida in un carico), `prove_mfd.cpp` (C− ora è un tasto vivo; il tenue di riferimento è TEL), `prove_replay.cpp` (i nastri finti spengono anche `guidate_077`).

### Le scritte dell'HUD che si coprivano (correzione 0.76.1)

Solo disegno (`app/volo_hud.cpp`): in ATT-ZEM «ATT-ZEM KAB-500L ×1» copriva i numeri della prua. Le scritte fisse si scrivono prima e ne resta il rettangolo (`scritte_hud`); la fascia della prua (`fascia_prue_hud`, 109 × 30 punti, ±15° per parte, prima a sinistra 20°) è vietata, e le colonne in alto a sinistra e a destra si scrivono per ultime, ogni riga dieci punti più giù finché non urta niente; alla fine il fondo dietro le scritte si pulisce, così le linee della scala di beccheggio non le attraversano, e i numeri della scala saltano dove coprirebbero una scritta (il «-10» su VY). Spostate: la guida d'atterraggio a sinistra di dieci punti più su (la terza riga copriva M), la sorgente della distanza (Л, В, С) sopra VY invece che sulla sua riga, la richiesta d'autenticazione sotto la fascia. La prova disegna l'HUD in ogni modo, coi nomi d'arma più lunghi, a quattro prue e a regola accesa e spenta (385 HUD): nessuna scritta nella fascia né in un'altra. Impronta del pilota invariata (B11DD66B7D36DB3C).

### Aggancio e puntamento (nodo 76, 0.76.0)

Piano in `docs/07_progetto_armi_e_balistica.md` §6 «Nodo 76» e `docs/08_progetto_puntamento_e_cannone.md` §3, §5, §7 e la riga 76 del §8, con le decisioni del §10. Volume 1, capitolo 7 (§7.8), capitolo 9 (§9.10–§9.12), capitolo 2, appendice A; volume 2, D1.3.5, D1.6 e D2.3.2; glossario.

**La catena d'aggancio** (`app/aggancio.{hpp,cpp}`): `Traccia` (sorgente, genere, stato CERCA/INSEGUE/AGGANCIATO/MEMORIA/PERSO, posizione e velocità stimate, errore, distanza misurata, stimata o assente, qualità, età); `traccia_torretta(LetturaTorretta)` la ricava dallo stato della torretta, **senza comandarla**: LIBERA e ASSERV. cercano, AREA e PUNTO sono agganciati, la memoria degli 8 s è MEMORIA, dentro o guasta è PERSO. `Designato` (uno solo: la torretta agganciata o asservita, o la voce o il punto scelti dall'HUD a torretta dentro; `VoloProva::designato`). `passaggio(da, a, genere)` dà possibilità, tempo (STIMA del 08 §3.5) e causa: solo fra sensori dello stesso genere e presenti; nel nodo 76 ci sono torretta, lista e HUD. `CursoreHud` (±12°, +6…−18°, 10° per campo, PROPOSTA), `voce_sotto_cursore` (2°). `VentoMisurato` (Doppler meno anemometro e prua, quattro coefficienti d'errore per sortita dal seme dell'avionica, `seme_sortita_ ^ 0x0760A66C`; STIMA [B]: 0,3%, 0,15°, 0,5%, 0,1° o 1° a stima, τ 10 s). `quota_sicurezza_m` (110·∛W, STIMA sui 570 m [M] della FAB-500). `VoceBordo` (coda per priorità, 16, 6 s fra due ripetizioni).

**Nel volo** (`app/volo_puntamento.cpp`, `passo_puntamento`, chiamato prima dello sportello e del brandeggio). **Cursore**: in vista frontale e ATT-ZEM (`cursore_attivo`) il brandeggio che viene da tasti, cappello o levetta (`da_tasti_brandeggio`, non dal mouse) muove il cursore e la torretta riceve un comando nullo; dal nastro lo dice il **bit 55** (`cursore_hud`, scritto da `ScenaMissione` con `brandeggio_al_cursore()`), perché il nastro tiene il brandeggio già fuso. La voce sotto il cursore (`voci_hud`: i sei rombi filtrati entro 40 km e lo scelto, come li disegna l'HUD) diventa la scelta e porta la FOTO sull'MFD destro, se non c'è la TV agganciata. **AGGANCIO** in quel modo: su un rombo e torretta fuori, `asservi_a_scelto` e poi, arrivata la torretta (0,3°) o dopo 4 s, `comando_aggancio` (area) e 0,6 s dopo di nuovo (punto: oltre il doppio tocco); torretta dentro o guasta, `designato_hud_` con l'errore della lista; senza rombo, il tasto di sempre (a torretta dentro il punto del terreno sotto il cursore, 10 m + 1%). **Stazione**: il selettore `staz` del pannello F7 (prima non collegato) e ARMA della pagina; `arma_scelta` è l'arma della stazione o della prossima non vuota (B1, B2, L), così la seconda KAB segue la prima; `kab_scelta` decide se vale la strada della 0.75. **Modi** dell'HUD (`modo_hud`): NAV, ATT-ZEM, ATT-VOZ, ВПУ (primo scatto), СЕТКА. **Selettori** (pagina ARMA, `etichette_arma_076`, `pagina_arma_076`): stazione, baie, quante (1, 2, 4, tutte, una ogni 0,1 s), МГН/ЗАМ (copia dei dati a `ritardo` 0,08 s), ВЗРЫВ/НЕВЗРЫВ (la copia inerte del getto), modo del cannone, ВПУ (10 s), ВОЗД.–ЗЕМЛЯ. **Grilletto** (`grilletto`, `primo_scatto`, bit 53 e 54, tenuti): il primo istante del grilletto è il primo scatto; in AUTO lo sportello si apre al primo scatto e si richiude 2 s dopo (`sportello_auto_s_`); il grilletto dice perché non spara (armamento, carrello compresso, ВПУ, sportello) o «TIRO DEL CANNONE: NON COLLEGATO». Modo vicino e IFF (bit 56 e 58) dicono «NON COLLEGATO»; la griglia (57) accende СЕТКА. Armamento bloccato a carrello compresso per ogni sgancio.

**Sgancio armato delle bombe libere e frenate** (`sgancio_libero`, `serie_passo`): con la stazione su una `bomba` o `frenata`, `Spazio` apre le baie se servono e lascia la serie dalla baia della stazione (fra le laterali da quella che ne ha di più), con l'eiettore della KAB e la **velocità al suolo** dell'aereo; le bombe volano e scoppiano nel ciclo delle bombe di sempre (`scoppio_ordigno` del nodo 74), l'aereo si alleggerisce a ogni bomba (`applica_carico`). Missili e guidate TV: «NON ANCORA COLLEGATA». **Indice** (`arma_indice`): la bomba scelta, con `impatto_balistico` nell'aria del calcolatore (`ambito_misurato`: temperatura del giorno, vento misurato uguale a ogni altezza) e la velocità al suolo creduta. **Consenso** (`calcola_consenso_libera`): dritti alla velocità al suolo creduta per l'attesa delle baie, poi la caduta; ПР entro 15 m lungo la rotta e 30 m di lato dal designato (PROPOSTA), dieci volte al secondo e a ogni passo sotto i 300 m. **ПР** (`pr_`, stato del passo): il consenso della KAB (`situazione_attacco().sgancio == pronto`) o quello della libera, con l'armamento e in volo. **ОТВ**: una bomba libera, prima o dopo lo sgancio, sotto la quota di sicurezza dalle sue schegge e vicina al punto. **La KAB-500L** con la regola accesa: la previsione (`simula_sgancio`) vola con l'integratore della 0.73 nell'aria del calcolatore, e l'aereo e la bomba vi si spostano col vento misurato; la bomba vera parte con la velocità al suolo vera (fino alla 0.75 con quella nell'aria). **Voce**: «LANCIO CONSENTITO» al primo ПР, «AGGANCIO PERSO» quando la memoria finisce da sola; in `suoni` il cicalino e `voce_<frase>`, che non c'è: la frase si legge sull'HUD.

**Disegno** (`disegna_puntamento`, solo lettura): il cursore, la marca della bomba libera con la linea al designato, ПР lampeggiante e ОТВ (nel carattere grande, «ПP» e «OTB»), la sorgente della distanza (Л, В, С), il riquadro del ВПУ coi colpi in quarti, la griglia in millesimi, la frase della voce. In alto a sinistra il modo e l'arma della stazione. Il carattere a fosforo ha dieci lettere cirilliche in più (П, У, Ч, Б, З, Д, Л, Г, Ы, Ж: `tools/stile/glifi_fosforo.py`, solo `fosforo_5x7.fnt` cambia), e `Carattere` scrive con la sorella latina le cirilliche che non ha (А, В, Е, К, М, Н, О, Р, С, Т, У, Х).

**La pagina ARMA dentro l'MFD** (difetto della 0.75.0, segnalato dall'orchestratore): la riga delle laterali della pagina di prima stava a y 84 e coi 7 punti del carattere a fosforo usciva sotto i 90 della pagina, tagliata a metà; ora a 83. La pagina nuova ha righe corte (NAS., BER TOR, SERIE 4) e `conta_fuori_pagina` conta, solo per il disegno, le righe che escono dai 128 × 90: la prova le vuole a zero con ogni arma delle principali a pieno, le laterali piene, le quattro stazioni e tutte le scelte, a regola accesa e spenta (1120 pagine).

**«Porta aperta» col vento** (`[meteo] vento_dal_076` della missione, `VoloProva::usa_meteo(regime, vento_076)`): dalla 0.76 il regime fissato `tavola5` vi soffia col suo vento medio (4 m/s a 6 m, da ovest, che sale con la quota), come dice il briefing; gli esercizi 1, 2 e 5, sullo stesso regime, restano fermi. È quello che chiedeva il piano: il consenso col vento misurato lo permette (sotto).

**Tasti nuovi** (`data/comandi/comandi.toml`, `comandi.cpp`, catalogo delle azioni, gruppo ARMI): `Left Alt` grilletto, `Left Ctrl` primo scatto, `` ` `` modo vicino, `\` griglia, `/` IFF (08 §5.5). In `Ingressi`: a grilletto tenuto oltre 0,3 s `Alt+tasto` non vale; prima vince la combinazione e il grilletto si lascia. Appendice A, mascherina (la riga in fondo), scheda dei comandi delle opzioni (dal catalogo).

**Nastro**: il formato resta `PRZRPLY8`; i bit 53–58 (`B_GRILLETTO`, `B_PRIMO_SCATTO`, `B_CURSORE`, `B_VICINO`, `B_GRIGLIA`, `B_IFF`) entrano in `B_TUTTI`. **Regola** `aggancio_076`, spenta per i nastri < 0.76 (`ScenaReplay`) e fuori dal nastro: spenta, NAV e ATT, la pagina ARMA della 0.75, STAZ. non collegato, sportello AUTO chiuso, solo la KAB-500L con la previsione senza vento, la bomba con la velocità nell'aria, «Porta aperta» ferma.

**Impronta del pilota di prova.** Con la regola accesa e «Porta aperta» ancora ferma è **invariata, `44FBA7ECE91E8C71`**, 33.203 passi, PARZIALE 3: il consenso della KAB arriva allo stesso passo (cambia solo lo scarto scritto allo sgancio, +145 m invece di +143, perché l'indice conosce il vento misurato, che qui è solo l'errore degli apparati). **Col vento in «Porta aperta»: `B11DD66B7D36DB3C`, 28.776 passi, rientro, PARZIALE, voto 3, 479,6 s.** Lo sgancio è a 223 m con scarto +12 m e la KAB cade a 0 m dal punto; il primo MIM-23B parte da A1 ma l'HPI A è distrutto prima che arrivi, la sezione B illumina e non lancia, quindi niente schegge al motore 1 e il rientro è più corto. I nastri di prima volano fermi. **Nastri fedeli**, rigiocati con `--istantanea-replay … 90`: tutti quelli di `prova_a_mano/nastri_riferimento/`, `data/regia/porta_aperta.prz`, il pilota della 0.75.0 (aggiunto all'insieme) e quello della 0.76.0. **Prove** (`prove_aggancio.cpp`, 17, con la pagina ARMA dentro l'MFD): la torretta letta nei suoi stati; i passaggi coerenti e no con la causa; la voce sotto il cursore e il cursore nel campo; il vento misurato (errore, seme, senza inerziale, senza Doppler); la voce in coda; la KAB-500L con la regola spenta e accesa, allo stesso passo e a meno di 12 m; il carico senza KAB con la regola spenta; la FAB-500 M-62 al ПР (40 m a cielo fermo; senza designato niente ПР), col vento in coda (19 m); la serie di quattro con tre bombe e НЕВЗРЫВ; la FAB-500ShN frenata da 200 m (10 m, niente ОТВ); due corse uguali; l'aggancio dall'HUD con la torretta fuori e dentro, con la FOTO; il mouse e le altre viste; lo sportello in AUTO e il grilletto; i bit nuovi del nastro e un nastro col cursore rigiocato uguale. Cambiate: `prove_carico.cpp` (il carico senza KAB a regola spenta), `prove_comandi.cpp` (le sorgenti del brandeggio a regola spenta), `prove_mfd.cpp` (gli aiuti «non ancora» sono quattro), `prove_replay.cpp` (i nastri finti spengono anche `aggancio_076`), `prove_effetti.cpp` (i danni veri del MIM-23B a 11 m volano anche senza il vento della 0.76: col vento la sezione B non lancia).

### Il carico, le baie e l'interfaccia al decollo (nodo 75, 0.75.0)

Piano in `docs/07_progetto_armi_e_balistica.md` §6 «Nodo 75» e `docs/08_progetto_puntamento_e_cannone.md` §4.3 e §7; dati dai dossier 29 §12–§14 e 21 §10. Volume 1, capitolo 9 (§9.1, §9.2.1, §9.9), capitolo 2 e appendice A; volume 2, capitolo B2 (§B2.3.7–B2.3.9).

**Il carico** (`app/carico.{hpp,cpp}`, `data/aerei/prizrak/baie.toml`). Quattro baie interne: B1 e B2 principali (x 12,6 m dal muso, y ∓0,85, 1600 kg), L1 e L2 laterali (x 8,5, y ∓1,4, 200 kg); B1 e L1 a sinistra. `Armeria` legge da `data/armi` le armi con `per_baia` (B: principali, L: laterali, il numero è il tetto per ingombro del dossier 29 §13.2) e ne prende la data di servizio; `massimo_in_baia` taglia anche per peso, con gli adattatori (120 kg per missile su eiettore, 34 kg di trapezio per laterale, 60 kg di trave multipla oltre tre bombe: STIMA del 29 §13.1). **Lotto per data**: un'arma c'è dal giorno di `data_servizio` (anno solo: dal primo gennaio) rispetto a `data` della missione (`data_da_testo`; illeggibile: 17 ottobre 1986); il cannone dal 14/4/1984. `CaricoMissione`: per baia l'arma e quante, o il serbatoio, il codice laser (K1–K5, di serie K2) e la testa della Kh-58 (bande A, A', B, C); colpi (0, 50, 100, 150) e nastro (misto, alto esplosivo, perforante, traccianti). Codici, teste e nastro sono **solo dati** per i nodi 77 e 79. `verifica` dà la causa di ciò che non va (arma sconosciuta, baia sbagliata, troppe, data, codice, testa, colpi, nastro); col nastro non guarda la data. **Consigliato di serie** (`carico_consigliato`, `[consigliato]` di `baie.toml`): una KAB-500L per principale, un R-73 per laterale, 150 colpi, nastro misto, togliendo quel che alla data non c'è; una missione può dire il suo con `[carico]` (righe sopra quelle di serie), se è valido alla data. Nessuna missione del gioco lo fa.

**Nel volo** (`VoloProva::applica_carico`, `carico_carburante`, `getto_passo`; `Aereo::carico_missione`, `aggiorna_masse`; `ContributoAero::dy_cg`). La massa del carico è quella vera: le armi rimaste per baia più gli adattatori montati, il serbatoio di baia, le cartucce nella cassetta (x 9,5, y −0,5, STIMA). **Inerzie**: le tabelle di `aereo.toml` sono dell'aereo col carico di riferimento (il consigliato pieno, 1470,8 kg: 2 × 534 + 2 × (105 + 34) + 150 × 0,832); si leggono alla massa che l'aereo avrebbe con quello e si sommano le differenze del carico come masse puntiformi. **Baricentro**: `dx = (S_x − S_x,rif)/m` nel beccheggio, come quello del carburante, e `dy = (S_y − S_y,rif)/m` nel rollio, `ΔCl = CL·dy/b`, solo se non è zero. Col riferimento valgono zero esatto. Una KAB-500L che parte dalla B1 dà dy +2,1 cm a 21 650 kg (dossier 29 §13.6). Lo sgancio armato resta quello di oggi, **solo della KAB-500L** (`kab_in_carico`): parte dalla prima baia che ne ha una, B1 poi B2, e l'aereo si alleggerisce subito; con altre armi a bordo e nessuna KAB, «SGANCIO: SOLO LA KAB-500L». Lo sgancio armato delle armi nuove, con mira e consenso, è del nodo 76. **Serbatoio di baia** (21 §10.2): 150 + 1450 kg, solo nelle principali; dopo il passo dei motori e prima di `SistemiAereo::passo`, rimette nell'aereo quel che i motori hanno preso dai serbatoi aperti, finché ne ha (in proporzione se sono due): si consuma per primo, i cinque serbatoi dei sistemi non cambiano. **Getto d'emergenza** (29 §14.2): `Alt+B` o due clic sul pulsante GETTO del pannello F7, due volte in 2 s; negato con le ruote a terra; apre le baie, lascia le armi di tutte e quattro una ogni 0,15 s (`GETTO_INTERVALLO_S`, la serie dello Yak-38 come PROPOSTA DI GIOCO) a coppie una per lato, richiude un secondo dopo l'ultima. Le armi gettate volano con la balistica della 0.73 con una copia dei dati «на невзрыв» (`inerti_`: bomba senza motore, freno né guida, spoletta che non si arma) e toccano inerti: «A TERRA, INERTE». Il serbatoio resta. La pagina ARMA dice la KAB rimasta, le baie piene, le laterali e il carburante di baia (SB).

**La schermata** (`app/scena_carico.cpp`, `ScenaMissione::Fase::carico`, in coda all'enum: l'impronta della scena in volo non cambia). Dal briefing col cartellino CARICO E INTERFACCIA sopra l'ordine, o il tasto 0 (`mfd_tasto_10`); `Invio` decolla, `Esc` torna al briefing. Ventuno righe: per baia l'arma (vuota, serbatoio, le armi del lotto alla data), quante (col peso contro il massimo), il codice o la testa; colpi e nastro; le sette dell'interfaccia. Frecce su e giù per la riga, a sinistra e a destra per il valore, un'azione per pressione; il clic a sinistra o a destra della metà di una riga, come la partita veloce. In fondo il carico, la massa al decollo e lo spostamento del baricentro in % di c̄ e in cm. Il carico consigliato si rifà a ogni missione nuova (`prepara_missione`); l'interfaccia resta quella scelta.

**L'interfaccia al decollo** (`InterfacciaDecollo`, `VoloProva::azzera_interfaccia(const InterfacciaDecollo&)`): pagine dei due MFD, MFD attivo, scala della carta (10–80 km), minacce sulla carta, goniometro, vista. Di serie è quella di sempre, quindi `azzera_interfaccia({})` fa quello che faceva.

**Il nastro `PRZRPLY8`** (`replay.cpp`): dopo il file della missione, il carico e l'interfaccia in testo (righe chiave=valore, varint + byte ciascuno, al più 4096 byte), e il bit 59 del passo per il getto (53–58 restano ai nodi 76–81, docs/08 §7). `ScenaReplay` controlla il carico contro armi e baie (non contro la data) e lo rifiuta con la causa; decolla con carico e interfaccia del nastro (`ScenaMissione::imposta_decollo`). I «7» e prima non hanno carico: si rivedono con la regola spenta. **Regola** `carico_075`, spenta per i nastri < 0.75 e fuori dal nastro: spenta, il carico fisso di 1391 kg di `aereo.toml`, due KAB-500L, nessun baricentro né inerzia del carico, l'interfaccia di serie, il GETTO non collegato. **Tasto nuovo** `Alt+B` (`getto`, gruppo ARMI): appendice A, mascherina (riga in fondo, come `Alt+M`), scheda dei comandi delle opzioni (dal catalogo).

**Il pilota di prova** (`app/pilota_prova.hpp`, scelta dell'orchestratore dell'8/11/2026: si ritocca il pilota, non la fisica). Col carico vero, e senza ritocco, il pilota si schiantava a 247,7 s: 14.862 passi, FALLITA, voto 1, impronta `6D067A34676FE4C4`, con `danni` 0 come con 1. Fino allo sgancio il volo è quasi quello di prima: il carico vero pesa 80 kg in più dei 1391 fissi (KAB di 534 kg dal nodo 73, i trapezi degli R-73, le cartucce a 0,832 kg), e lo sgancio cade con scarto +143 m invece di +240; la KAB fa lo stesso (0 m dal punto). Dopo lo sgancio **l'aereo è 534 kg più leggero**, come deve, e torna dai 4 km più veloce. Coi 50° d'inclinazione la richiamata della legge di navigazione non bastava più. Misurato togliendo una cosa alla volta, con una variabile d'ambiente poi tolta: senza lo spostamento laterale del baricentro lo stesso schianto; senza il calo di massa allo sgancio PARZIALE 3. **Il cambio, unico**: dopo lo sgancio (`dopo_ ≥ 0`), con la traiettoria in picchiata oltre 10°, l'inclinazione voluta si ferma a ±20° invece di ±50°; il resto della legge non cambia. Provati e scartati: un limite di picchiata a −10° e il terreno guardato per 12 s di volo (il primo fa abbattere dal secondo MIM-23B, il secondo non evita lo schianto). Il nodo 74 fa volare il pilota con `danni = 1` e non tocca la sua legge: i due cambi stanno in righe diverse. **Impronta del risultato unito coi nodi 74 e 75: `44FBA7ECE91E8C71`, 33.203 passi, rientro, PARZIALE, voto 3, 553,4 s** (col `danni = 1` del 74). Le misure di prima dell'unione: senza ritocco, schianto (`6D067A34676FE4C4`, 14.862 passi, FALLITA 1); col ritocco e `danni` 0, abbattuto dal secondo MIM-23B (`CE3089332D5A7A26`, 14.822 passi, FALLITA 1). La prova dei danni veri del nodo 74 (`prove_effetti.cpp`, il MIM-23B a 11 m) vola col carico fisso della 0.74 (`carico_075` spenta), perché col carico vero lo stesso missile scoppia a 13 m e non tocca il motore 2: l'ingaggio resta quello, con le stesse verifiche. I nastri non portano il pilota ma i suoi comandi: quelli di prima non cambiano.

**Timbro dell'esercizio 14** (difetto della 0.73.1): il protocollo dice 01.07.86, e dalla 0.75 `DatiMissione::carica` scrive la data in fondo al protocollo («… gg.mm.86») dal campo `data`, se si legge, come fa `quando()` per le sortite di guerra. Solo testo del briefing. `data/addestramento` non entra in `impronta_dati`: nessun nastro di riferimento cambia impronta dei dati.

**Nastri fedeli**, rigiocati con `--istantanea-replay … 90`: tutti i 13 di `prova_a_mano/nastri_riferimento/` (regia 0.67.0; pilota 0.66.0, 0.69.0, 0.72.6, 0.73.0, 0.73.1; `v0.72.6_finestra.prz` in due letture; i tre voli di pace della 0.72.6 e i due della 0.73.1) e `data/regia/porta_aperta.prz`; il pilota nuovo della 0.75.0 rigiocato è fedele. **Prove** (`prove_carico.cpp`): date e lotto per data (1983, 1984, 1986, 1987) e armi fuori lotto; quante per baia per ingombro e per peso e le cause dei rifiuti; il testo del carico e dell'interfaccia che torna uguale; masse, inerzie e baricentro col consigliato e dopo una KAB dalla B1; la regola spenta col carico fisso; un carico senza KAB; il serbatoio che si consuma per primo; il getto con due pressioni, inerte, il serbatoio che resta, negato a terra; due corse uguali; la schermata col mouse e le frecce, l'interfaccia e il decollo; il nastro nuovo rigiocato, un carico rovinato rifiutato; il nastro della regia con la regola spenta; il protocollo dell'esercizio 14 dalla data. In `prove_replay.cpp` i nastri finti «0.72.6» spengono anche `carico_075`.

### Effetti e danno unificati (nodo 74, 0.74.0)

Piano in `docs/07_progetto_armi_e_balistica.md` §6 «Nodo 74»; leggi dal dossier 16 §2, componenti, incendi e THOR dal 31, TNT della KAB dal 29 §5.6. Volume 2, capitolo E1. Regola `effetti_074` in `RegoleVolo`, spenta per i nastri < 0.74 da `ScenaReplay`, non scritta sul nastro: spenta, tutto va come alla 0.73.

**Le leggi** (`nucleo/testate.{hpp,cpp}`, funzioni pure): Fisher, Gurney per il cilindro, Mott (`mott_ma`) e le sue masse **per quantili** (`quantili_mott`: 16 classi di posti di uguale ampiezza logaritmica, nessun numero casuale), rallentamento delle schegge con l'aria della quota, THOR del 1961 per sei metalli (`thor_v50`, `thor_residua`, `thor_spessore_mm`; schegge naturali × 1,25), spessore equivalente in acciaio (`fattore_acciaio`), Sachs, la nube del combustibile-aria (`nube_combustibile`, `pressione_combustibile_kpa`: 1800 kPa dentro, poi lo scoppio che parte dal bordo), Rothermel ridotto coi modelli di Anderson (`velocita_fuoco_m_min`), la lognormale delle cotture e la Poisson rovesciata col quantile della normale di Acklam. `Testata::di` legge `[testata]` (chiavi nuove `re`, `gurney_km_s`, `parete_mm`; senza `re` la RE si ricava da `massa_esplosivo_kg`, così W_aria resta quello della 0.73 per tutte le armi salvo la KAB).

**Componenti** (`app/danno_componenti.{hpp,cpp}`, `data/danni/sagome.toml`): una sagoma ha pelle, area, componenti con parte, protezione, P(k|h), effetto. `schegge_su` conta i colpi attesi per componente: fascia di ±15° col 65% delle schegge, piegata dalla velocità relativa, ingombro angolare del bersaglio, THOR sulla pelle e sulla protezione, 79 J. `Sagome::applica` conta i colpi con la Poisson rovesciata e li applica uno alla volta (sano → danneggiato → perso, P doppia se già danneggiato), con l'innesco del carburante (31 §4.2) e le munizioni (65% incendio o scoppio). Ogni estrazione è `uniforme_danno(seme, oggetto, canale, n)`. `DanniCorpi::valuta` mette insieme soffio (o nube) e schegge per un corpo; `diametro_cratere_profondo` il cratere del 16 §6.1 dalla profondità di Young.

**Nel volo** (`app/volo_effetti.cpp`, nuovo; ganci in `volo_prova.cpp`, `volo_danni.cpp`, `difesa.cpp`, `colonne.cpp`): `scoppio_ordigno` per ogni arma arrivata (oggi la KAB); `DifesaAerea::colpo(const ScoppioSchegge&, …)` sugli elementi coi loro stati; `Colonne::colpo(…, Sagome)`; `colpo_mondo(…, const Scoppio074*)` coi componenti dei corpi in `componenti_mondo_`, lo scoppio confinato dentro un corpo (soglie a un terzo, STIMA), l'hangar perforato, il traffico; `colpo_incendiario` (striscia di 30 × 115 m per 200 kg); fronte dei campi con Rothermel (`velocita_fronte`, `data/danni/fuoco.toml`); secondarie col processo unico (`ProcessoSecondario`, `aggiungi_secondario`: il prossimo evento dal tempo del precedente e da un u per oggetto e numero d'evento). Il MIM-23B sul Prizrak: sagoma `prizrak`, colpi ai sistemi (`colpi_prizrak`), alla struttura, al pilota; barre continue entro il loro anello. `effetto_scoppio` è solo disegno: suolo, aria, acqua, nube, incendiaria.

**KAB-500L** (`kab500l.toml`): C 180 kg, involucro 180, RE 1,1, Composizione B, parete 15 mm, STIMA [B] con M/C = 1 (16 §2.2) → **W_aria 145 kg** (prima 159, che resta per i nastri di prima), W_cratere 198: il cratere al contatto resta 4,7 m. MIM-23B: `esplosivo_kg` 36, `involucro_kg` 38 (le ipotesi [B] già scritte), `parete_mm` 9 (CALCOLO): circa 6400 schegge da 6 g a 2150 m/s.

**Taratura del Prizrak.** Con la fisica sola il MIM-23B manda sul Prizrak a 15 m, nella fascia, circa 90 colpi che passano la pelle; la 0.73 ne dava 4 (`colpi_numero`) e il dossier 06 §7.5 vuole r_50 di 10–15 m [B]. `efficacia = 0,047` nella sagoma riporta a 4 i sistemi colpiti attesi a 15 m nella fascia (prova `prove_effetti.cpp`). È una PROPOSTA DI GIOCO, scritta come tale. A 1, la fisica sola, il MIM-23B rovinerebbe il Prizrak quasi sempre fino a 30–40 m.

**Impronta del pilota di prova cambiata: CFDB6DAE5E08FE1B**, **30.544 passi** (8 min 29,0 s), esito **PARZIALE, voto 3** (prima E31E14DB4DDD1603, 26.521 passi, stesso esito). **Dal nodo 74 il pilota di prova vola con `danni = 1`, «non ti abbattono»** (`PilotaProva::regole`, usato da `--istantanea-debriefing` e dalle prove che lo fanno volare; decisione dell'utente dell'8/11/2026). Perché: la KAB fa lo stesso lavoro sull'HPI A e sul generatore A, in più rompe il PAR (a 53 m) e danneggia il CWAR e i lanciatori A1, A3 e B3. Il primo MIM-23B scoppia ancora a 11 m: alla 0.73 il Prizrak ne usciva illeso per un'estrazione fortunata (p_danno a 11 m 0,95), ora le schegge prendono il motore 1, che brucia, il motore 2 e il serbatoio T1, e bloccano il flap sinistro; il fuoco arriva all'idraulica 1 e dopo 60 s il motore 1 esplode. Coi danni veri il volo finisce lì (FALLITA, voto 1, 16.892 passi: è la prova `prove_effetti.cpp` «i danni veri»); con «non ti abbattono» il pilota torna su un motore, 67 s più tardi, oltre U alle 11:28:29. Un motore esploso, dal nodo 74, resta esploso (`SistemiAereo::esplosione_una_volta`): fino alla 0.73 esplodeva di nuovo a ogni passo, cosa che si vedeva solo con «non ti abbattono». Il nastro del pilota nuovo si rigioca fedele in una lettura. **Nastri fedeli**, rigiocati con `--istantanea-replay … 90`: i 12 di `prova_a_mano/nastri_riferimento/` (pilota 0.66.0, 0.69.0, 0.72.6, 0.73.0, 0.73.1; regia 0.67.0; finestra 0.72.6 in due letture; pace 0.72.6 ×3 e 0.73.1 ×2) e `data/regia/porta_aperta.prz`. Prove adattate: «notte, nodo 35» e «SAU: la rotta segue» volano dieci minuti senza pilota sopra la batteria e ora le schegge del MIM-23B le fermano: volano con `danni = 2`, perché provano il cielo e il SAU; «d'estate il bosco fa un fronte» (nodo 42) prova il fronte della 0.73 e ora gira con la regola spenta: con Rothermel la lettiera di conifere fa 0,5 m/min. Prove: `prove_effetti.cpp` (15 casi, più il volo coi danni veri: leggi contro il 16 e il 31, testate dei file, sagome, taratura del Prizrak, cratere, batteria colpita da KAB e ODAB, mondo con fuoco e secondarie deterministici e la regola spenta, Rothermel nei prati).

### Il meteo, i radar rotti e l'impronta dei dati (correzione 0.73.1)

Difetti trovati scrivendo il volume 2 del manuale (capitoli E2–E6 e G). **Regime fisso** (`Meteo::fisso(regime, giorno, ora)`, `VoloProva::aggiorna_cielo`): i valori restano quelli di metà vita e di mezzogiorno (niente nebbia della notte), ma l'orologio va. Le nubi si spostano e `aggiungi_celle` dà le celle del regime con la stagione della data. Fino alla 0.73.0 `fisso` fermava il tempo a 0: nubi immobili e nessuna cella, anche in FRONTE FREDDO, TEMPORALI e nell'esercizio 14. Il 17 ottobre la stagione lascia il 12% delle celle: il fronte freddo a metà vita ne fa 1,8 l'ora in tutto il teatro, e alle 15 non ce n'è nessuna entro 60 km dalla zona dell'esercizio 14. **Esercizio 14 d'estate** (decisione dell'utente dell'8/11/2026): la regola del tempo non cambia e l'esercizio non ha celle sue. Vola il 1° luglio, il primo giorno di luglio in cui il modello dà almeno una cella viva (vita > 0,1) nei 45 km della zona per tutti i sei minuti delle fasi, dalle 15:00 alle 15:06, campionati ogni 30 s. Fra luglio e agosto ce ne sono 17 così. Il campo `data` dei file, fino alla 0.73.0 solo testo (si volava sempre il 17 ottobre), si legge in `DatiMissione::giorno_foglio`; `ScenaMissione::nuova` lo usa per gli esercizi (`data_del_foglio_`), per il cielo, la carta del giorno e la data del debriefing. Le missioni restano al giorno del teatro. **Moto delle nubi** (`Meteo::stato`, `StratoNube::scarto_y`, `ResaTerreno::disegna_nubi`): ogni strato va col vento di `StatoMeteo::vento_a` a metà della sua altezza sul suolo, verso dove soffia. Prima andava a tre volte il vento al suolo e sempre verso ovest (`scarto_x = −3·v·t` letto come `x − scarto_x`; il commento diceva «verso est»). Conta per la simulazione, perché le nubi coprono torretta, laser e occhi a terra (`nube_fra`). Con `vento_medio = false` le nubi stanno ferme come l'aria. I filamenti dei cirri restano stirati lungo x (solo disegno). **Radar rotti** (`DifesaAerea::aggiorna_centro`, `catena`, `dove_mira`): un radar fuori uso (`metti_fuori_uso` lo spegne, `Radar::passo` esce subito) teneva le tracce che aveva quando si è rotto. `traccia_senza_risposta` e `senza_risposta_vicina` non guardano `acceso()`, quindi un PAR, un CWAR o un TPS-43E distrutto mentre vedeva il Prizrak teneva il centro «informato» e la batteria «scoperta» per sempre. Ora non contano più. Quadri (`QuadroRadar`) e Beryoza guardavano già `acceso()`. Tutto questo sta sotto la regola `correzioni_0731`, spenta per i nastri < 0.73.1 e fuori dal nastro come `correzioni_0727`; la difesa la riceve a ogni passo (`DifesaAerea::correzioni_0731`).

**Fuori dalla regola, solo disegno o testo.** La previsione del briefing (`Meteo::previsione`) dà la base dello strato più basso (НГО, dossier 07 §3.8), non quella del primo strato del file, che nel prefrontale è lo strato alto. La nebbia delle valli non entra né nella base né negli ottavi: con la sola nebbia dice «sereno, … nebbia nelle valli» invece di «4/8 di nubi, base 0 m». L'alone dell'HUD (`volo_hud.cpp`, `alone_palette_`) si rifà quando la palette cambia (giorno, crepuscolo, notte e le mescolanze del crepuscolo); prima restava quello del primo fotogramma.

**Impronta dei dati** (`impronta_dati(cartella, &fino_0730)`, `ScenaMissione::impronta_dati_0730`): conta anche `mondo`, `carta` e `traffico_aereo`, che decidono urti, strade, voli civili e militari. Le tre cartelle vengono dopo le undici di prima, nello stesso ordine, quindi l'impronta di allora è quella a metà strada e si calcola nella stessa lettura. Per un nastro < 0.73.1 `ScenaReplay` confronta l'impronta scritta con quella di allora, e un nastro di prima sugli stessi dati non dice ALTRI DATI. L'impronta dei dati non entra nell'impronta della scena: i controlli dei nastri non cambiano. `traffico_aereo` non era nell'elenco della correzione, ma decide la simulazione come le altre due (`militari.toml` ha i SAM, `rete.toml` i voli).

**Impronta del pilota di prova invariata: E31E14DB4DDD1603**, 26.521 passi, stesso esito (PARZIALE, voto 3). «Porta aperta» vola sul regime fisso della tavola 5, che non ha strati né celle; nessun radar di scoperta si rompe; ed è una missione di guerra, con le armi NATO già libere, quindi il lato della bomba non conta. **Nastri fedeli**, rigiocati con `--istantanea-replay … 90`: tutto `prova_a_mano/nastri_riferimento/` (la regia 0.67.0; il pilota 0.66.0, 0.69.0, 0.72.6 e 0.73.0; `v0.72.6_finestra.prz` col passo di allora, in due letture; i tre voli di pace della 0.72.6 col teatro acceso); `data/regia/porta_aperta.prz`; il pilota della 0.73.1. Prove: `prove_addestramento.cpp` (l'esercizio 14 il 1° luglio, e almeno una cella viva nella zona ogni 10 s delle fasi), `prove_prove.cpp` (tre bombe su un confine vero: a Erfurt, 55,6 km nella RDT, niente; a Geisa, 4,6 km dalla linea, l'allerta e non le armi; a Fulda, 17 km a ovest, le armi; su un HPI le armi anche col lato dell'est; con la regola spenta le armi per Erfurt), `prove_missione.cpp` (celle e valori del regime fisso; il campo delle nubi, che dopo un'ora è lo stesso portato dal vento di metà strato; la regola spenta; la previsione nel prefrontale e con la sola nebbia), `prove_armi_scena.cpp` (radar di scoperta distrutti con la traccia: il centro dimentica con la regola, non senza), `prove_replay.cpp` (l'impronta nuova e quella di allora; un nastro 0.73.0 coi dati di allora non è ALTRI DATI).

**La bomba nella RDT** (decisione dell'utente dell'8/11/2026; `DifesaAerea::colpo`, `dopo_colpo`, `LatoColpo`, `ConfineInterno`, `VoloProva::lato_colpo`). In pace le batterie NATO lanciano solo dopo che una bomba è caduta (`armi_libere`, `colpita_da_`, dossier 23 §8.1). Fino alla 0.73.0 bastava una bomba qualunque, anche nella RDT, dove la NATO non vede e non sente. Ora le armi si liberano se la bomba scoppia a ovest del confine interno o se rompe o danneggia un elemento NATO. Nella RDT, entro **10 km** dalla linea (`SENTITA_DAL_CONFINE_M`, PROPOSTA DI GIOCO: gli osservatori del confine, come gli OP dell'11° ACR, sentono lo scoppio e di notte lo vedono, senza sapere di chi è), accende soltanto l'allerta, come l'ascoltatore e gli occhi. Più lontano non cambia niente. Il confine è la `[confine] linea` di `traffico_aereo/rete.toml`, chiusa verso est come in `CalendarioAereo::a_est`; `ConfineInterno` la legge da sola al primo scoppio, perché il calendario non c'è in guerra aperta né col traffico spento. Senza il file ogni bomba conta come a ovest, cioè come prima. Sotto `correzioni_0731`.

### La balistica comune (nodo 73, 0.73.0)

Piano in `docs/07_progetto_armi_e_balistica.md` §6 «Nodo 73»; dati dal dossier 29, meteo sulle traiettorie dal 31 §7.3, Young dal 16 §2.9. Volume 2, capitoli D1 e D2.

**Formato per famiglie** (`data/armi/FORMATO.md`, `DatiArma::carica`): `tipo` bomba, frenata, bomba_guidata, missile, proietto; identità e ingombro del dossier 29 §2 (`famiglia`, `data_servizio` con `anno_servizio`, `apertura_m`, `ripiegabile`, `lanciatore`, `attacchi_mm`, `per_baia`), `cd_motore_acceso`, `ritardo_accensione_s`, `[frenata]` (area, Cd, apertura nel tempo, leader, `p_mancata`), `[spoletta]` (impatto, ritardo, prossimità, quota; armamento in secondi o metri, autodistruzione, modi), `[penetrazione] naso_n`, `v0_m_s` e `tracciante_s` dei proietti, masse vere della testata. Guide nuove (`ir`, `tv`, `antiradar`, `banderuola`, `comando_vista`, `comando_sar`) e voci `aggancio`, `distanza_aggancio_m`, `luce_min_lux`, `inseguimento_deg_s`, `memoria_s`, `emette`, `illuminatore`, `operatore`, `[[stadi]]`: lette e controllate, senza comportamento (`guida_attiva` vale solo per sar, laser e comando). Testi e numeri sbagliati fermano il caricamento con la chiave; `famiglia = "cassetta"` si rifiuta (registro del 07 §7). `[prima_della_073]` tiene i valori della 0.72 (`carica(percorso, true)`).

**Integrazione** (`Balistica::avanza(…, const Ambito&)`): RK4 a 1/120 s su posizione e velocità; resistenza per Mach e freno lungo l'aria relativa, col vento dell'`Ambiente` per altezza sul suolo; aria con la pressione dell'ISA e la temperatura del meteo; aria e vento presi all'inizio di ogni sotto-passo per i quattro stadi. La guida è la legge della 0.72. Il primo contatto si cerca sul segmento del sotto-passo: prossimità (come prima), suolo per bisezione, corpi del mondo (`Ostacoli`, in volo `VoloProva::OstacoliMondo` su `Popolamento::urto_corpo`, le scatole di `dentro_un_corpo` con la faccia toccata), spoletta a quota o leader. `contatto`: inerte prima dell'armamento; a impatto sul punto; a ritardo fermo nel punto dove scatta (`Ordigno::fermo`, `t_scoppio`, `profondita`, `dentro`), col percorso di Young (`young_percorso`, `s_young_suolo` per cella), lo strato del tetto o della parete e poi il pavimento, l'acqua fino al fondo. Autodistruzione in aria (`EsitoOrdigno::autodistrutto`). `impatto_balistico(…, Ambito)`: la previsione con RK4 a 1/30 s, senza corpi; 0,38 ms per una caduta di 26 s, contro 0,81 dell'Eulero della 0.72. **Proietti** (`Proietti`): vettore compatto in ordine di sparo, compattato senza cambiare l'ordine; i colpi arrivati in `ColpoProietto` con punto, superficie, velocità e tempo dello scoppio.

**Nel volo** (`passo_armi`, `prepara_ambiente_armi`, `OstacoliMondo::primo`, `DifesaAerea::balistica`): una volta al secondo l'aria delle armi dal meteo (temperatura media del giorno per quota, vento medio a 16 altezze; calma con la regola `vento` spenta); le KAB volano con `ambito_armi(true, true)`; indice di sgancio e conto all'impatto con `ambito_armi(false, false)`, la stessa aria **senza vento**; i MIM-23B col motore comune, senza corpi. **Eiettore** a 4 m/s (`EIETTORE_073_M_S`, `eiettore_m_s()`; dossier 29 §13.4), anche nella simulazione dello sgancio del consenso. **KAB-500L** di 534 kg (dossier 29 §1 [A]), testata 360 kg; TNT equivalente 159 kg fino al nodo 74 (registro). Strati dei corpi, S dei suoli, acqua: STIMA [B], nel capitolo D2.

**Il consenso non è riscritto.** Vola ancora la previsione della 0.72 (Eulero a 1/60 s, ISA) con l'eiettore nuovo, e non conosce il vento. Per conoscerlo servirebbe il vento alla quota di sgancio come lo misurano Doppler e inerziale (dossier 07 §7.4), dato alla simulazione dello sgancio e all'indice; è il punto fermato il 5/11/2026 e lo decide l'orchestratore. Le prove del consenso (`prove_hud.cpp`) passano con la balistica nuova: i 5 sganci veri di «dentro la finestra» entro 5 m. «Porta aperta» non ha vento medio.

**Finestra della KAB-500L**: rimisurata con sganci veri come dice `kab500l.toml` (`prove_hud.cpp`, «misura della finestra», con `PRIZRAK_MISURA_FINESTRA=quota,modo[,072[,da,a]]`): 5940 sganci veri con la balistica nuova (6 quote da 1000 a 4800 m sopra il punto, 11 scarti di lato ogni 200 m, 45 lungo la rotta ogni 125 m da −4500 a +1000, laser dallo sgancio e a T−12) e 2970 con quella della 0.72 (regola spenta) a 1000, 2520 e 4800 m. Tenendo ciò che cade entro 5 m con tutti e due i modi, al centro e di lato: 0.73 / 0.72 a 1000 m (caduta 14,2 / 14,0 s) corto −2750 / −2750, laterale 600 / 600, 121 / 122 buoni; a 2520 m (23,1 / 22,9 s) −3250 / −3250, 1600 / 1600, 273 / 275; a 4800 m (32,6 / 32,4 s) −2250 / −2250, 2000 / 2000, 255 / 258; lungo sempre +1000, il bordo della griglia. Le altre quote nuove: 1760 m (19,1 s) −3000, 1200; 3280 m (26,5 s) −3000, 2000; 4040 m (29,7 s) −2625, 2000. **La finestra non cambia sopra il passo della griglia**: la tabella resta quella del nodo 15, più prudente di questo criterio (a 14 s dice −2000 e 750, il criterio −2750 e 600: era arrotondata a mano, e il criterio di allora non è scritto); `[prima_della_073]` tiene solo la massa. La misura è stata girata in due tempi: le righe di lato più alte a 2520–4800 m col codice finale, le altre con quello di prima dell'ultimo ritocco (aria e vento presi una volta per sotto-passo invece che a ogni stadio, previsione a 1/30 s), che sposta la caduta di centimetri. Il pilota di prova non legge la tabella: sgancia al consenso.

**Regola** `balistica_073`, spenta per i nastri < 0.73 e fuori dal nastro come `correzioni_072`: spenta, `Balistica::avanza(…, const Terreno&)` della 0.72 (il codice è lo stesso, riga per riga), eiettore a 6 m/s, KAB da `[prima_della_073]`, `dentro_un_corpo` dopo il passo. **Impronta del pilota di prova nuova: E31E14DB4DDD1603**, 26.521 passi (erano 26.515), stesso esito (PARZIALE, voto 3): l'eiettore a 4 m/s, i 534 kg, RK4 e l'aria del giorno cambiano di poco la caduta (sgancio con scarto +240 m invece di +175, bomba a 0 m dal punto invece di 1), quindi l'impatto e la salita del pilota dopo lo sgancio, e il rientro oltre il punto U arriva 6 passi dopo. **Nastri di riferimento.** I nastri n54, n67, n70 e n70c dei controlli di prima **non esistono più**: stavano negli scratchpad di sessioni vecchie, cancellati. Da questo nodo i controlli usano l'insieme fisso di `prova_a_mano/nastri_riferimento/` (fuori da git, con un `LEGGIMI.txt` che dice per ogni nastro versione, binario, strada, passi e impronta): la regia di «Porta aperta» (0.67.0); il pilota di prova registrato coi binari di `prova_a_mano` della 0.66.0 e della 0.69.0 e con un binario della 0.72.6 compilato dal tag; tre voli di pace della 0.72.6 col teatro acceso, cioè traffico civile, calendario militare con l'E-3 e torre («Lauda», «Colonna di Hersfeld», «Occhio spento», 15 minuti dalla Sosna: il pilota di prova non arriva al bersaglio); il pilota della 0.73.0. Rigiocati con questo nodo, sono tutti fedeli. C'è anche `v0.72.6_finestra.prz` della correzione 0.72.7, che diventa fedele solo con quella correzione (non è in questo ramo).

**Prove** (`prove_balistica.cpp`): file del lotto e controlli del formato; KAB-500L con RK4 contro lo strumento (al decimillesimo) e guidata nel CEP; MIM-23B con RK4 contro la 0.72; frenata contro libera (dossier 17 §2.3); deriva col vento contro la regola del ritardo, densità d'estate e d'inverno, tempo caratteristico; OFZ a 1, 2 e 3 km, taratura del dossier 29 §3.2 e deriva; raffica di 300 colpi in ordine; Young sui casi del dossier 16; tetto, acqua, ritardi, inerte; quota col leader, prossimità, autodistruzione; due corse uguali bit per bit; il nastro della regia fedele con la regola spenta. `prove_armi.cpp` resta la prova della 0.72 (KAB con `carica(…, true)`). `tools/armi/traiettorie.py`, sezione 6, rifà la 0.73. `Terreno::piatto` prende il tipo di suolo, per l'acqua delle prove.

**Dati** (`data/armi`, uno per arma, dal dossier 29 §15 e dai dossier 30 §3.4 e §5.7; ogni valore con fonte e confidenza o STIMA nel commento): 44 file nuovi, più `kab500l.toml` (534 kg, `[prima_della_073]`) e `mim23b.toml` (famiglia e data). Proietti: OFZ, OFZT, BR e BT del GSh-301 (v0 870 m/s PROPOSTA del dossier, 860 il BT); M56A3 e M53 dell'M61, M246 del Vulcan (autodistruzione a 1800 m). Aria-aria: R-60M, R-73, R-13M, R-27R (fuori R-27T e R-24). Guidate: KAB-500Kr, KAB-1500L, Kh-29L, Kh-29T, Kh-58 (l'antiradar rimasta, sull'AKU-58). Uso generale: FAB-100, OFAB-100-120, FAB-250 M-54 e M-62, OFAB-250-270, FAB-250TS, FAB-500 M-54, M-62, T e TS, FAB-1500 M-54. Frenate: FAB-500Sh, ShN, ShL, OFAB-250ShN e ShL. Antipista: BetAB-500, BetAB-500ShP (PROPOSTA DI GIOCO). Incendiarie e combustibile-aria: ZAB-250-200, ZAB-500Sh, ZAB-500V, FZAB-500, ZB-500Sh, ShM e GD, ODAB-500P. Speciali: SAB-250-200, FOTAB-100-80. Fuori: cassette e dispensatori; KAB-1500TK; Kh-25ML, MR e MP, Kh-27PS e Kh-23, tolte dalle baie dall'utente l'8/11 perché la rotaia APU-68 vorrebbe un trapezio inventato (con loro escono tutte le armi a comando del Prizrak); Kh-23M (senza data), M55 (non nel dossier), PGU-28 (non in Europa nel 1986). Controlli dello script del lotto: tempi caratteristici delle FAB entro 0,01 s dal dossier 29 §6.2; SAB-250-200 21,87 s contro 21,9 veri; discesa della ShN 46,9 m/s (dossier 47), della OFAB-250ShN 44,8 (45); OFZ al livello del mare 476 m/s in 2,93 s a 2000 m. **Da tarare con la guida (nodi 77–78):** con la resistenza comune del dossier 29 §2 e le spinte dei forum, i missili restano sotto le velocità dichiarate (R-27R Mach 2,5 contro 4,5, Kh-58 Mach 1,65 contro 1195 m/s, Kh-29 Mach 1,27); è scritto nei file. **Da decidere** (orchestratore): le date STIMA (KAB-1500L 1987, FAB M-54 e M-62 1954 e 1962, molte del capitolo Bazalt a 1980, i proietti dell'M61 1975); la BetAB-500ShP, che col punto materiale non si raddrizza a 60° (servirebbero lo sgancio del paracadute e una spinta lungo un asse proprio); la ZAB-500Sh fatta bomba libera; l'ODAB-500P a dispersione all'urto; `p_mancata` a 0 dappertutto.

### Il passo della finestra, l'SPO-15 e la firma sui bordi (correzione 0.72.7)

Tre difetti trovati scrivendo il volume 2 del manuale. **Passo** (`nucleo/orologio.hpp`, `app/scena_missione.cpp`, `app/scena_replay.*`): l'orologio conta ancora in microsecondi interi, ma `Orologio::passo()` restituisce il passo esatto. Fino alla 0.72.6 restituiva 16 667 µs (0,016667 s), e la finestra dava quello alla simulazione, mentre prove, regia e pilota di prova davano 1/60. Un nastro registrato giocando tornava quindi solo in finestra, e uno del pilota solo senza. Dalla 0.72.7 ogni strada va a 1/60 esatto. Il nastro non scrive il passo, perché lo dice la versione. Per un nastro < 0.72.7 lo decide l'analisi del replay: lo rigioca a 1/60 e, se un controllo o l'impronta finale non torna, spegne la regola `passo_esatto` (`PASSO_FINESTRA_FINO_0726`, calcolato come allora) e ricomincia (`ScenaReplay::riprova_passo`). Se non torna nessuno dei due passi, rivede il nastro a 1/60 e lo dichiara divergente, come prima. Chi guarda vede solo la barra dell'analisi, che non torna indietro (`letto_`). Il passo scelto e le letture li dice `--istantanea-replay` (`passo_nastro`, `tentativi`). **SPO-15** (`Contatto::genere`): il tipo del radar viene dai suoi dati anche per i radar che si muovono (caccia, SAM, E-3), che hanno `radar = −1`. Prima, con un caccia come minaccia principale, disegno e strumenti leggevano `radar()[−1]`. Ora un caccia accende SCO. È solo disegno e suono. **Firma** (`FirmaRadar::sigma_banda`, `prima_riga`): per ogni configurazione vale la prima riga che contiene la direzione, estremi inclusi, come in `tools/radar/modello.py` e come dice `firma.toml`. Prima, sul bordo fra due righe, se ne applicavano due: a 30° esatti con le baie aperte ×550 invece di ×10. Non restano buchi, nemmeno a 180° e a ±90°. Regola `correzioni_0727`, spenta per i nastri < 0.72.7 e fuori dal nastro come `correzioni_072`; `passo_esatto` per i nastri di prima la decide il replay. **Impronta del pilota invariata (104F47F961AB2EEA)**, 26.515 passi, stesso esito: il pilota andava già a 1/60, e la firma sui bordi non cambia il suo volo. Lo stesso volo col passo della finestra di allora dà 49B27DFDB89A8891. **Nastri fedeli:** del pilota della 0.72.7 e della 0.72.6 (1/60, una lettura); della 0.72.6 col passo della finestra (16 667 µs, due letture: `prova_a_mano/nastri_riferimento/v0.72.6_finestra.prz`, fatto col `main.cpp` di allora e il solo passo cambiato); «Porta aperta» della regia (0.67); del pilota coi binari di `prova_a_mano/v0.66.0`…`v0.69.0`. I nastri n54, n67, n70 e n70c non esistono più. Prove: `prove_replay.cpp` (stesso passo in finestra e in regia; un nastro nuovo fedele per le due strade in una lettura; i nastri di prima a 1/60 e a 16 667 µs, anche sotto i 10 s; uno che non torna con nessuno dei due), `prove_nucleo.cpp` (l'orologio), `prove_grafica.cpp` e `prove_militari.cpp` (il caccia come minaccia principale), `prove_radar.cpp` (la firma sui bordi).

### I difetti trovati rileggendo il manuale (correzione 0.72.6)

Cinque difetti segnalati dalla rilettura della 0.72.1, che cambiano la simulazione. **Luci viste dai civili** (`VoloProva::cielo_incontri`): di notte contano anche le luci di navigazione, le forti come di giorno (0,7), le deboli come la formazione (0,5); prima solo la formazione. **Radar degli F-4** (`data/radar/apq120.toml`, `awg12.toml`, STIMA da fonti secondarie): gli F-4F di Neuburg e Wittmund hanno l'APQ-120 a impulsi, senza vista in basso (come l'RP-21), i Phantom FGR.2 di Wildenrath l'AWG-12 Doppler; in `militari.toml` la chiave `radar_fino_alla_0_72_5` tiene l'APG-63 di prima (`SitoAllarme::radar_prima`, `ReazioneAerea::carica(…, radar_veri)`). **Deriva** (`Avionica::semina`): il seme dell'avionica viene da punto e ora di partenza, numero della sortita e macchina, in `riparti`; prima era 1986 sempre. **RSBN** in `VoloProva::emette`, finché è la fonte del FIX: lo conta la misura `emissioni` degli esercizi. **Prove** (`Ascoltatore::cosa`): la stazione che identifica scrive che cosa ha sentito, radar meteo, Relyef, radioaltimetro, Doppler o RSBN, nell'ordine in cui si controllano. Regola `correzioni_072`, spenta per i nastri < 0.72.6 e fuori dal nastro come `comandi_cabina`; il testo delle prove non è dietro la regola, perché è solo testo. Impronta del pilota invariata (104F47F961AB2EEA): nel suo volo non ci sono guasti e gli F-4 di Neuburg non cambiano l'esito; nastri n54, n67, n70, n70c, «Porta aperta» della regia e uno nuovo della 0.72.6 fedeli. Prove: `prove_militari.cpp` (i radar), `prove_missione.cpp` (deriva e RSBN), `prove_voli_vivi.cpp` (le luci di notte), `prove_rotta.cpp` (che cosa ha sentito).

### Il capitolo 14 e l'appendice B (correzione 0.72.5)

Solo manuale, nessun cambio al codice del gioco. **Capitolo 14** (`docs/manuale/1_uso/14_editor.md`): partita veloce, editor e scambio spostati dal capitolo 12 (§12.5.1–12.5.3, che ora rimanda qui), più il codice `R-` cifra per cifra (`ParametriRapida::codice`), il file di una missione chiave per chiave come lo legge `DatiMissione::carica` (obiettivi per ruolo, posto, colonna, luogo, punto), le partite che tornano uguali e la differenza col codice di missione del briefing; in fondo quel che della visione §10.8 non c'è (editor a strati, eventi, pacchetti, codice partita per le missioni a mano). **Appendice B** (`B_sigle.md`): ogni sigla di pannelli, MFD, HUD e SPO-15, con che cosa vuol dire, dove si legge e il capitolo; i tasti pagina per pagina restano nell'appendice A. Rimandi aggiornati nei capitoli 2, 11, 12, 13, 15 e nell'appendice A (fuori dai backtick che `prove_comandi.cpp` legge).

### I comandi del cockpit collegati (correzione 0.72.4)

**POT.RID** (`VoloProva::radar_meteo_ridotto`): la leva fa in ogni modo del radar meteo quel che RID fa sul meteo, 3 kW invece di 9, sia per chi ascolta (`DifesaAerea::radar_meteo`) sia per l'eco; la pagina scrive `POT.RID`. **REG.** (`registratore_acceso`): giù ferma il nastro, che il tasto della pagina REG non riaccende, e niente immagine della torretta per il debriefing, nemmeno quella disegnata a parte; il pulsante SEGNA ora mette davvero un segno sul nastro. **NAV/ATT/RIT** (`rientro_base`, `punto_guida`): il punto verso cui vanno HUD, righe del pannello, pagine NAV e SAU, indicatore del punto e SAU in ROTTA; in RIT è la Sosna (`pista_sosna`), e a 3 km il SAU passa in CIR attorno alla base (`RIT_ARRIVO_M`, PROPOSTA DI GIOCO). Il passaggio dei punti, il FIX e la circuitazione restano sul piano. ATT è come NAV. **SEQ.** (`SistemiAereo::sequenza_manuale`): la leva sui motori e il selettore sulle pompe si muovono insieme; MAN vuota i serbatoi aperti uno alla volta, T0 per primo, e `dx_baricentro` arretra (ordine PROPOSTA DI GIOCO). La spia **BARIC.** ora legge `dx_baricentro`, spenta oltre 15 cm (STIMA). **Volume SPO-15**: in `VoloProva::suoni`, fuori dalla simulazione, `spo_scoperta` per ogni radar che entra nell'elenco della Beryoza e `spo_aggancio` ogni mezzo secondo mentre si è agganciati, col guadagno della manopola; i due toni sono sintetici (`tools/suoni/prepara.py`, `data/suoni/CREDITI.md`). Il **compensatore** dice che non serve. Restano scollegati STAZ., GETTO, PROGR., DISTURBO, LOCALIZZ., IFF PERICOLO e IRST. Regola `comandi_cabina`, spenta per i nastri < 0.72.4 e fuori dal nastro come `awacs`: i nastri di prima restano fedeli (n54, n67, n70, n70c, «Porta aperta» della regia). Di partenza POT.RID è giù e il calcolatore in NAV (prima ATT; solo disegno). Impronta invariata (104F47F961AB2EEA). Prove: `prove_pannelli.cpp`, `prove_rotta.cpp` (il rientro in RIT), `prove_danno.cpp` (i due suoni).

### Il disegno più svelto (correzione 0.72.3)

Misure prima di tutto (cronometri provvisori per fase, poi tolti): il cockpit costa 0,2 ms, non 23 come diceva una nota vecchia; il tempo va nel mondo (terreno, modelli del mondo popolato, istanze) e nella seconda passata per l'immagine della TV. **Istanze** (`ResaTerreno::disegna_istanze`): i triangoli si preparano a blocchi di istanze in parallelo (`triangoli_istanze`, ogni blocco nella sua lista, poi in fila nell'ordine di sempre) e si rasterizzano a fasce di righe (`rasterizza_triangoli`): ogni pixel si calcola da solo e l'ordine dei triangoli è lo stesso, quindi l'immagine è identica. **Squadra** (`grafica/squadra.hpp`): una squadra di thread fissa al posto dei venti `jthread` aperti a ogni fascia e a ogni elenco; se è occupata, il lavoro si fa sul posto. Provato e lasciato: dividere o stringere le fasce del terreno, che costano soprattutto per il giro dei blocchi e non per le righe (il lavoro triplica). Undici istantanee (cockpit di giorno e di notte su campagna, Erfurt e Francoforte, vista alta, esterna, carta, cumuli, strato, sopra le nubi) identiche al pixel prima e dopo; a confronto alternato, con la macchina carica (load 25): 50,6 → 39,2 ms su Erfurt, 56,3 → 46,4 su Francoforte, 33,3 → 28,5 in vista esterna. Impronta invariata.

### L'interfaccia, ritocchi (correzione 0.72.2)

**Registratore:** `VoloProva::disegna` è ora un involucro di `disegna_vista`; se la torretta non è stata disegnata in quel fotogramma (`torretta_disegnata_`) e c'è una bomba in volo, la disegna su una tela a parte solo per il registratore, così il debriefing ha l'immagine anche dalla vista alta, esterna o con un'altra pagina. Solo disegno: impronta invariata. **Briefing:** un esercizio che misura qualcosa rispetto all'E-3 allarga la carta alle orbite in volo a quella tensione (`VoloProva::orbite_awacs_a`). Verificati e lasciati: l'alone dell'HUD si legge già contro il cielo chiaro (bordo uniforme dalla 0.23); l'interfaccia di serie a ogni decollo resta, perché tiene uguali i nastri. Prova: `prove_missione.cpp`, il registratore in vista esterna.

### Il manuale al passo col gioco (correzione 0.72.1)

Volume 1: capitoli nuovi 1 (introduzione), 4 (navigazione), 5 (firma e stealth), 10 (il nemico), 11 (meteo, notte e Luna); capitoli 2, 3, 6–9, 12, 15 e appendice A rivisti frase per frase contro il codice; indice, glossario e stato del manuale alla 0.72. Nel gioco: i cartellini superati di ossigeno, pressurizzazione, IFF e volume dell'SPO-15 (`volo_comandi.cpp`); l'esercizio 6 rifatto, perché senza guasti l'inerziale non deriva e il FIX per sorvolo col SAU in ROTTA veniva rifiutato: ora l'istruttore spegne il Doppler (`guasto = "doppler"`, `VoloProva::guasto_esercizio`) e il FIX si fa con la torretta sul comando dell'8ª armata a Nohra, la voce di confidenza A. Simulazione e impronta invariate.

### L'E-3 e gli esercizi di tutto il gioco (nodo 72, 0.72.0)

**L'E-3** (`app/awacs.hpp`, `app/volo_awacs.cpp`, `data/radar/apy2.toml`, `data/sensori/awacs.toml`): un `Radar` per ogni E-3 in orbita, spostato a ogni passo con `posiziona`. In pace sta sull'E-3 del calendario (tipo `E3`, missione AWACS), acceso sopra i 7000 m; dall'allerta in su e in guerra le orbite di `awacs.toml` (`OrbitaAwacs::posa`: un ippodromo percorso di continuo, dipende solo dall'ora), che ci sono anche quando la guerra chiude il calendario. APY-2 in PDNES: banda S, 6 giri/min, 400 km su 5 m², Doppler a impulsi con notch di 15 m/s sulla velocità del bersaglio rispetto al suolo; contro il Prizrak a 205 km dà σ 0,069 m² di fronte (Pd 0,06), 0,97 di sbieco (0,78), 16,7 al traverso nel notch: i numeri del dossier 06 §9.3. La traccia va al quadro NATO (`quadri_passo`, Link 11: i caccia) e al centro della difesa (`DifesaAerea::radar_aerei`, che in `aggiorna_centro` conta la traccia del Prizrak: le batterie). Sulle carte F3 e del briefing le orbite note (`orbite_awacs`); nel debriefing l'esposizione e la cronologia. Regola `awacs`, spenta per i nastri < 0.72 e fuori dal nastro come `carrello_lungo`: i nastri di prima restano fedeli. **Impronta del pilota di prova nuova: 104F47F961AB2EEA**, stessi 26.515 passi, stesso esito: «Porta aperta» è di guerra, e i due E-3 di guerra lo tengono in traccia. **Esercizi** 6–15 in `data/addestramento` (i primi cinque rinominati `es01`…`es05`): il giudice ha le fini `fix`, `ark`, `sau`, `torretta`, `aggancio`, `identificato`, `impatto`, le misure a secondi accumulati (`traccia_awacs`, `in_traccia`, `emissioni`, `fuori_sau`, `fuori_corridoio`, `configurazione`), `aspetto_awacs`, `dbz`, `errore_nav` e `scarto_bomba` a fine fase (legge solo dove la bomba è scoppiata), e `guasto` all'inizio della fase, che la scena fa con `VoloProva::guasto_esercizio` dal passo dopo (sul nastro come tutto il resto: viene dal file). `VoloProva::fix_fatti`, `emette`. Il foglio stringe le righe oltre sette e si scorre con le frecce. **Esc** sulla partita veloce, l'editor e l'addestramento torna agli ordini (`ingrandita`). Prove: `prove_awacs.cpp`, `prove_addestramento.cpp`.

### L'addestramento e il volo libero (nodo 71, 0.71.0)

`app/esercizio.{hpp,cpp}`: `DatiEsercizio` (la sezione `[esercizio]` di un file di missione: numero, classe, zona, fasi) e `Esercizio`, il giudice. Ogni `FaseEsercizio` ha un compito, una `Fine` (in_aria, quota, sulla_pista, virata, durata, punto, korobochka, finale_km, contatto, fermo) e le `MisuraEsercizio` con le tre soglie del 5, del 4 e del 3: per le misure continue lo scarto peggiore dopo `dopo_s`, escluse l'uscita dalle virate, la richiamata e il finale sotto il marker interno; contatto, punto di contatto e tempo al punto quando la fase si chiude. La korobochka e le letture di sentiero e direzione vengono da una `GuidaAtterraggio` sulla pista della Sosna (`VoloProva::pista_sosna`), con gli stessi punti della guida dell'HUD. Voto: un 2 fa 2; se no la media, 5 da 4,5 senza elementi sotto il 4, 4 da 3,5, se no 3; non finito, fuori zona o aereo perso: 2 (PROPOSTA DI GIOCO). `Missione` lo fa avanzare nel passo, mette in cronologia le fasi chiuse, rientra a esercizio compiuto, e ne prende voto, esito e note; `DatiMissione::carica` legge e controlla la sezione, `in_toml` la riscrive. **Scena** (`app/scena_addestramento.cpp`): `Fase::addestramento`, dal bottone in cima agli ordini o da `A` (`asservire`, che lì non faceva niente); gli esercizi di `data/addestramento` e il volo libero, scritto da `scrivi_volo_libero` in `replay/addestramento`. In `nuova()` un esercizio vola col teatro vuoto e in pace (anche per la carta del giorno), e `fine_volo` non chiude la sortita: il teatro non cambia. La striscia del compito sopra il cruscotto è solo disegno. Il debriefing ha la scheda delle fasi al posto di bombe e obiettivi. **Calendario:** `VoloProva::prepara_calendario` ora si rifà anche quando cambia il regime fissato (`regime_calendario_`): prima, dopo «Porta aperta» (cielo fisso) un volo col tempo del teatro teneva gli aeroporti sotto i minimi di prima, e il nastro non tornava. I nastri di prima restano fedeli e l'impronta del pilota di prova non cambia (9627A97E61C7E08A). Prove: `prove_addestramento.cpp` (`PRIZRAK_FOTO_ADDESTRAMENTO=cartella` salva le pagine).

### Le nubi (0.70.0)

`resa_terreno.cpp`: `genere_di` sceglie cumulo, strato o cirro da quota, spessore e copertura; con `Illuminazione::nubi_piene` spento (OPZIONI, GRAFICA, DETTAGLIO DELLE NUBI) i cumuli tornano strati. **Cumuli:** un campo di altezze per tessere da 64×64 celle di 60 m (`CacheNubi`, creata in `disegna` prima delle bande, col suo mutex), attraversato a blocchi di 2×2 pixel a passi di 400 m (5–28) più 3 bisezioni; normale dal campo, base scura, cima al Sole. **Strati:** onde a due scale, più scuri da sotto dove `pioggia_mm` dice che piove. **Cirri:** fili anisotropi, densità al massimo 0,75, fuori dallo z-buffer. **Temporali:** `Illuminazione::torri`, una per cella viva da `prepara_tempo`, nel punto e con la forza della cella di `StatoMeteo`; fusto, incudine sopra il 86% spinta dal vento in quota, cilindro di 3,4 R più 4 bisezioni. **Pioggia:** `disegna_pioggia`, blocchi 4×4, otto campioni di `StatoMeteo::pioggia_a` sotto la base: lo stesso campo da cui il radar meteo prende `dbz_a`. La simulazione legge solo `StratoNube::densita`, che non cambia: impronta e nastri restano. `prove_grafica.cpp`: la torre si vede davanti e non con la cella alle spalle, il velo solo dove piove (`PRIZRAK_FOTO_NUBI=cartella` salva le immagini). `--nubi base,cima,ottavi,scala` impone gli strati.

### Ruote, pancia e oggetti a terra (0.70.0)

**Carrello:** `configurazione.toml` `z_m = 2.33` (era 2,0: 4,6 m da fermo come il dossier 01 §7.3); `VoloProva::gamba_m`, `RegoleVolo::carrello_lungo` spento per i nastri < 0.70 (non va sul nastro), `Aereo::inizia_a_terra(..., baricentro_m)`, l'effetto suolo dall'altezza delle ruote vera. **Disegno:** `BARICENTRO_SUL_VENTRE_M = 1.4` (era 1,5; pancia e coda del modello sui punti di `ContattoSuolo::scafo`), `Istanza::corse` (metri verso l'alto per parte, dopo la rotazione), calcolate in `angoli_prizrak` da `fondo_gamba` del modello, `gamba_m` e quanto la ruota della fisica entra nel suolo. **Oggetti a terra:** `ResaTerreno::quota_disegnata` rifà il passo del blocco e i due triangoli di `disegna_banda`; `ResaTerreno::posata`, in `disegna_istanze` e `disegna_ombre`, per ogni istanza entro 0,5 m dal suolo che non sia velivolo o arma: i mezzi (veicolo, mezzo, lanciatore, radar, generatore, posto_comando) alla media dei quattro angoli dell'impronta (`Modello::impronta`) e inclinati, le strutture e i relitti all'angolo più basso. Impronta del pilota di prova invariata: parte in volo. Prove: `prove_suolo.cpp` (la ruota del modello entro 15 cm da quella della fisica; il pilota dell'atterraggio ora richiama sull'assetto), `prove_terreno.cpp`.

### L'editor cresce (0.70.0)

`scena_editor.cpp`: righe BERSAGLIO (`bersagli_teatro` in `missione_rapida.cpp`, gli stessi della partita veloce, a ovest di `CalendarioAereo::a_est`; B sul bersaglio, PI 13 km prima, il punto 2 dell'ordine da `righe_compito`, che va a capo fra le parole anche nella partita veloce), DIFESE, TENSIONE (`DatiMissione::tensione_minima`, chiave `[forze] tensione`; in `prepara_missione` lo stato del volo prende il massimo, va sul nastro in `testa.stato` anche a teatro vuoto, e dopo il volo al teatro si toglie l'aggiunta), METEO (`Meteo::nomi_regimi`, `fisso`), TURBOLENZA, il foglio TESTO DELL'ORDINE (`passo_testo`, `disegna_testo`: `Ingressi::scrittura` accende l'input di testo di SDL, i tasti non fanno azioni; segnaposto mostrati fra `<` e `>`), COPIA e INCOLLA (`ServiziIngressi::negli_appunti`, `dagli_appunti`), `importa_missione` (prova in un file provvisorio, poi il nome), `Scena::file_ricevuto` da `SDL_EVENT_DROP_FILE`. Il file prende il nome della missione (`per_file`, mai `rapida_`). `in_toml` ora scrive anche il punto di misura (`[obiettivi] punto`), che si perdeva. **Nastro `PRZRPLY7`:** dopo le regole il file della missione, per quelle che non sono in `data/missioni`; `ScenaReplay` lo scrive in `replay/missioni/dai_nastri` e lo usa; i `6` si leggono senza. `prove_editor.cpp`.

### Partita veloce ed editor (nodo 64, 0.69.0)

`app/missione_rapida.{hpp,cpp}`: `ParametriRapida` (tipo, ora, pace o guerra, partenza, difese, seme) e il suo codice `R-…`; `genera_rapida` sceglie il bersaglio fra quelli veri del teatro (siti di `slice_fulda`, colonne NATO, siti militari del catalogo), passa il confine da `traffico_aereo/rete.toml` e scrive un file di missione come gli altri. `app/scena_editor.cpp`: le pagine `Fase::rapida` e `Fase::editor` degli ordini; `DatiMissione::in_toml` riscrive un file che `carica` rilegge uguale. Si salva in `replay/missioni`, mai in `data/missioni`; `ScenaReplay` cerca anche lì e rigenera una partita veloce dal codice. `prove_editor.cpp`.

### La regia: intro e video (nodo 64 bis, 0.68.0)

`app/regia.{hpp,cpp}`: un elenco di inquadrature da `data/regia/*.toml` (volo messo dove serve, missione col pilota di prova, nastro, opzioni, cartello), con dissolvenze a retino, testo a macchina e bande da cinema. `ScenaIntro` la gira dal vivo all'avvio, saltabile (`EventiFotogramma::qualcosa`); `--senza-intro` per chi lavora. `--regia <toml> <video> <tempi> [k]` la registra a 30 fotogrammi al secondo dentro ffmpeg, coi comandi collegati alla pagina delle opzioni (0.68.1); `tools/video/monta.py` fa il 16:9 a 1920×1080, i riquadri ASS e la musica. Il nastro delle inquadrature di missione è `data/regia/porta_aperta.prz` (0.67.0). `prove_regia.cpp` costruisce ogni inquadratura.

### Musica e voci della radio (nodo 63, 0.67.0)

**Musica:** spartiti in `tools/musica/brani.py`, sintesi in `tools/musica/rendi.py` (controlla tonalità e battute, misura picco e giunta dell'anello), wav in `data/musica/mt32` e `data/musica/sb`, 32 kHz stereo, 61 MB. `Miscelatore::musica` con dissolvenza di 2,5 s, fuori dal volume degli effetti; `Scena::brano`; `Audio::carica_musica` carica solo la scheda scelta. `Alt+M`: `ALT_PIU` nei tasti, la prima combinazione del file dei comandi. **Voci:** `tools/voci/frasario.py` (italiano della striscia → inglese, tedesco, russo), `tools/voci/genera.py` con Piper 1.8.0 da `tools/deps/piper_pkg` e le voci in `tools/deps/piper_voci` (fuori dal repository); `data/voci/*.vox` a 11 025 Hz, 44 MB, licenze in `data/voci/CREDITI.md`. `app/voci_radio.hpp`: il pezzo più lungo, le cifre una per una; `CanaleRadio::lingua`. Su un giorno di radio (8691 frasi) le copre tutte. Né musica né voci entrano nella simulazione.

### Piste, luci, ammaraggio, ricerca (nodo 66, 0.66.0)

**Piste:** `tools/terreno/spianate.py`, tutte e 43; `Terreno::spiana`, la retta migliore lungo l'asse entro l'1%, in piano di traverso, con `dal = 66`. Solo la Sosna è senza `dal`: `Terreno::carica(..., tutte_le_piste = false)` dà il terreno di allora a chi rivede un nastro di prima (`VoloProva::usa_terreno_di_allora`, due teatri in memoria solo in quel caso). Impronta di riferimento da qui: **544F89B58F72AB35**, stessi 25.479 passi. **Luci:** `prepara_luci`, solo aspetto, la Sosna si accende con la guida entro 40 km. **Ammaraggio:** `acqua_primo_contatto`, `acqua_passo`, `mu_scafo` 1,8 sull'acqua, regola `ammaraggio` spenta per i nastri di prima. 18 t a 270 km/h e 1,9 m/s: 160 m, dossier 24 §P2 100–200 m. **Ricerca:** `app/ricerca.hpp`, pura, dalla tabella del dossier 24 §P6, STIMA; `esito_ricerca`, `StatoTeatro::ricerche`. L'elicottero che gira sul posto è solo da vedere: non è nei radar.

### L'immagine (nodo 65, 0.65.0)

`grafica/immagine.hpp`, dopo la tela e prima dello schermo: non tocca la tela, quindi né simulazione né impronta né nastri. Bordi lisci: per ogni tratto fra due righe (o colonne) di pixel, se ai capi il confine continua un pixel più su o più giù, la linea vera passa a metà del gradino, e si ridisegna a k volte (`bordi_orizzontali`, `bordi_verticali`). Un angolo di rettangolo non continua: resta netto. I colori di confronto sono quelli veri (`diverso_`, soglia 18 sulla somma dei canali), il retino è escluso (`segna_retino`): il Bayer 4×4 è legato allo schermo, quindi ogni suo pixel è uguale a quelli a 4 pixel di distanza nei due versi, e un gradino no (0.66.1; prima sfuggivano i livelli che fanno diagonali, con croci e rombi nei boschi). Provato sui 16 livelli e al confine fra due livelli; su un'istantanea vera, nelle zone a retino restano toccati 1453 pixel su 78.154, agli orli, prima 12.343. Scarto del confine dalla linea vera, in pixel della tela, pixel nudi contro lisci: pendenza 0,05 da 0,29 a 0,01; 0,21 da 0,29 a 0,05; 0,53 da 0,32 a 0,14; 1,07 da 0,39 a 0,25; 2,61 da 0,31 a 0,08. Vicino ai 45° guadagna meno. Sulla tela: composito, neve, persistenza, bagliore. A k volte: tremolio, convergenza, righe, maschera, vetro curvo e vignetta. Lavoro diviso per righe su un massimo di 5 fili. `--filtra dentro.bmp fuori.bmp k tubo [nudi]` passa un'istantanea e dice quanto costa; `prove_immagine.cpp`.

### La carta da stampare (0.65.0)

`tools/carta/stampa.py` scrive `extra/carta`: A0 a 1:500 000, sei A3 da unire, un A3 unico, 40 s. Fondo a 10 pixel al millimetro dai `.ter`, come `foglio_carta.cpp` ma con l'ombra continua; rete, segni e scritte a vettori, coi tratti di `luoghi.cpp` e `glifi_gost.py`. Legge solo: non entra nel gioco.

### Il suono (nodo 62, 0.62.0)

`tools/suoni/prepara.py pre_assets/suoni_originali data/suoni`, dagli originali di Freesound (nel progetto, non nel repository) a 24 bit lavorati a virgola: tratto uniforme e incrocio per gli anelli, livelli, licenza riletta dalla pagina, suoni sintetici nostri, `CREDITI.md`. `Miscelatore`: stereo a 44,1 kHz, su un flusso SDL suo accanto a quello a 22 kHz di Morse e radio; `EventoSuono` con `pan` e `ovattato`; limitatore a fine mescola. `VoloProva::suono_a`: gain col rapporto, ritardo a 340 m/s, cabina. `mondo_che_si_sente` una volta al secondo. Tutto fuori dalla simulazione: impronta invariata.

### Atterraggio, pancia ed eiezione (nodi 60 e 61, 0.60.0 e 0.61.0)

Dossier 25 §E, §P3, §P6 e 24 §P. `app/guida_atterraggio.hpp` (geometria, marker, finestra del PRMG, korobochka); HUD in `volo_hud.cpp`. `Missione` finisce a `VoloProva::fermo()` con `atterra`, regola `fine_al_punto`. Calore dei freni, tappo e gomme in `ruote_passo`, paracadute in `paracadute_passo`. `ContattoSuolo::scafo`, sette punti per la pancia, `pancia_primo_contatto` con le classi. `Luoghi::suolo_pista` e `su_strada`: le ruote sui tratti delle piste e sulle strade; spianata solo la Sosna (`tools/terreno/spianate.py`). `app/eiezione.hpp`: due stadi, timer, vela, tabella delle lesioni; modelli `sedile_eiettabile`, `vela_eiezione`, `pista_riga` scritti a mano come il generatore (`costruisci.py` non va lanciato). Impronta e nastri vecchi invariati.

### Il corpo del pilota (0.59.1)

Dossier 28 §5. `app/fisiologia.hpp`: g con ritardo e fatica, dose di ipossia, svenimento. `VoloProva::corpo_passo`: cabina, bombola, testa, adattamento al buio, visiera che si appanna. Regola `fisiologia` (0 vero, 1 solo la vista, 2 spento; 2 per i nastri prima della 0.59.1). Svenuto, `passo` scarta i comandi; ipossico, `cloche_lx_` ritarda: quelli sono simulazione. Il resto è disegno: `filtro_vista`, `vista_stretta`, `graffi_vetro`, `visiera_appannata_disegna`. Le leve `misto` e `pressur` ora contano. Prove in `test/prove_corpo.cpp`.

### A terra e il casco (nodo 59, 0.59.0)

Dossier 25 §P3, §C3 e dossier 28. `Aereo::contatto(ContattoSuolo)`: molla, smorzatore, rotolamento, freno e sterzo per gamba, calcolati in `derivate` con la velocità della ruota. Attivo solo con una gamba bloccata e sotto i 12 m (`VoloProva::ruote_passo`): in volo e sui nastri vecchi non conta. Sulle ruote il comando di volo è diretto, e in beccheggio chiede un rateo. `contatto_ruote` traduce carrello, pedaliera e freni. `Terreno::spiana` da `data/terreno/fulda/spianate.toml`, prima di sigillare: l'impronta `544F89B58F72AB35` non cambia. Regole `partenza_in_volo` (nell'opzione) e `ruote` (solo per i nastri prima della 0.59, come `partenza_in_volo`). `ScenaMissione::applica_partenza` sposta tempi e finestra se si parte dalla base. Comandi `visiera` (fuori dal nastro), `freni`, `freno_fermo` (bit 47–48). `VoloProva::filtro_vista` scrive `pal_viso_`: visiera e Sole sono solo disegno. Istantanee: `--a-terra`, `--visiera`, `--foglio n`. Prove in `test/prove_suolo.cpp`.

### Motori, serbatoi, pezzi e suoni (0.58.1)

Dossier 27. `SistemiAereo`: `stadi` in `DatiSistemi`, regola `motori_stadi` (i nastri prima della 0.58.1 la spengono). Olio con `h_grippo` e un `u_grippo` per motore, pompaggi (`Aereo::motore_pompaggio`), `ingerisci`, ariete, autosigillante, fuoco al serbatoio con esplosione, `dx_baricentro`. Colpi con `hash01`, non `estrai`, così non dipendono dall'ordine. Zone: `fusoliera`, `coda`; `Struttura::ore_riparazione`, `dopo_il_volo`, `riprendi`: l'ottavo campo della riga `A|`. `Configurazione`: `cricca` per gamba. `VoloProva::lascia_pezzo`, `detriti_passo` (fuori dalla balistica: una caduta col suo v finale), `fumo_passo`; modello `data/modelli/detrito.toml`. Suoni: `app/miscelatore.hpp`, `piattaforma/src/miscelatore.cpp`, `Audio::carica_suoni`, `data/suoni/` con `CREDITI.md`; nascono in `VoloProva::annota`, `suoni_passo`, `usa_comando_pannello`. Fuori dall'impronta.

### La struttura e il danno a stadi (nodo 58, 0.58.0)

Dossier 27. `nucleo/struttura.*`, dati in `data/aerei/prizrak/struttura.toml`: sei zone, carico contro resistenza, stadi, cricche con R = 1/√(1+a/a_r), flutter che segue la rigidezza, temperatura, Miner sui punti di svolta. Ogni processo ha un solo numero, `hash01(zona, canale, n)`; H cresce, e l'evento scatta a −ln u: niente estrazioni per passo. `aggiungi_a` scrive in `ContributoAero` (fattori `f_cnb`, `f_cnr`, `f_cndr`, `f_clda`, `f_clp`, `dm`, `dx_cg`). Tutto sano: non cambia un bit. Collegata in `VoloProva::struttura_passo`, `struttura_colpi`, `struttura_regole`; `angoli_prizrak` decide che cosa si vede: ali, derive, elevoni e flap sono parti `nascosta` che ricevono un angolo finché ci sono. `StatoTeatro::Macchina::fatica` (settimo campo della riga `A|`). Regole: `struttura`, `resistenza_struttura`, `fatica`, `velocita_cricche`, `margine_flutter`. I nastri prima della 0.58 si rivedono con `struttura = 2`. Corretti: `Aereo::chiudi_carburante` (chi chiude un serbatoio non si alleggerisce), capacità dei serbatoi, limite di g con la massa. `--rompi <zona>` per le istantanee.

### La base e l'autenticazione (nodo 57, 0.57.0)

Dossier 26. Base: voce `Oggetto «Sosna»` in `data/luoghi/luoghi.toml`, `BASE_LAT`/`BASE_LON` in `scena_missione.cpp`; allora si partiva ancora in aria (il decollo dalla Sosna è del nodo 59). `app/autenticazione.*`: `CartaDelGiorno` (codice di missione per sortita, gruppo, griglia), `Autenticazione` (richiesta, secondo codice, respinto, riconosciuto). In `volo_radio.cpp`: `auth_passo`, `auth_lampo`, `in_corridoio`, `carica_vie_sicure` (`data/aerei/prizrak/corridoi.toml`), `disegna_autenticazione`, `disegna_blocco`, `clic_blocco`. `auth_rigore`, `auth_messaggio`, `auth_rollio`; `ReazioneAerea::caccia_patto_vicino`, `richiama_prizrak`. In `reazione_sospetti` il Prizrak esce dalla lista dell'est se non è respinto: fino alla 0.56 l'est lo trattava da sconosciuto. Le ruote sono in `posizioni_`, `aut_1`…`aut_4`. Il blocco è sul nastro (`B_BLOCCO`) perché ne prende i clic; la scheda comandi e la mascherina seguono da sole il catalogo.

### Flap, aerofreno e carrello in volo (nodo 56, 0.56.0)

`nucleo/configurazione.*` (dati `data/aerei/prizrak/configurazione.toml`, dossier 25 §P): stati per flap, pannello e tre gambe; `ContributoAero` per `Aereo::contributo`. Forze in posizione vera: da lì i momenti. Tutto dentro: `passo` esce subito, contributo zero, `impronta` 0: il volo resta bit per bit quello di prima. Leve in `VoloProva::passo_configurazione`, `configurazione_colpi`, `firma_configurazione`. Nastro: `B_CARRELLO`…`B_CARR_EM`, stessa magia. Firma: `aerofreno_1`…`3` a gradini d'apertura, `flap` in `genera_firma.py`. Modello: parti `gamba_*`, `portello_*`, `vano_*`, `flap_int_*`, `flap_est_*` (sempre visibili), `aerofreno`, `aerofreno_vano`, disegnate rientrate e con `nascosta = true`: ad angolo zero non si disegnano, così non entrano nell'ingombro (`Modello::Parte::nascosta`). I flap si vedono come elevoni più giù. Per le istantanee: `--configura <km/h>`, `--inquadratura <n>`. Da `tools/modelli/velivolo.py`, ma **a mano il blocco `[corpo]`**: non si lancia `costruisci.py`.

### Pace, guerra e goniometro (nodo 55, 0.55.0)

- **La guerra è uno stato del mondo:** `StatoTeatro::guerra_aperta` (riga `G|` da quando `sortite > 0`; un teatro scritto prima non ce l'ha e vale guerra, così i nastri vecchi restano fedeli). La mettono `VoloProva::chiudi_sortita`, se la missione è di guerra o la tensione arriva a `TENSIONE_GUERRA`. Sostituisce `sortite > 0` in luci, `traffico_ora`, `prepara_calendario`, `faro_in_guerra`. `DatiMissione::guerra_nel_foglio`; `guerra` è quello o lo stato del mondo.
- **Armi ferme:** `DifesaAerea::armi_ferme`, `armi_libere`: la catena lavora, `lancia` non parte fino a `colpo` più il ritardo dell'allerta. Niente balistica né guida toccate. Lo imposta solo `ScenaMissione::nuova`: un `VoloProva` da solo tira come prima.
- **Fallimento:** `Missione::prove_finali(n, guerra_scatenata)`: voto 1. Soglie: `nome_tensione`, `TENSIONE_GUERRA`.
- **Goniometro:** `VoloProva::rilevamento_radio`, `disegna_goniometro` (`app/volo_radio.cpp`), `EtereRadio::antenna_migliore`, `SentitaRadio::errore_gradi`. Fuori dall'impronta, come tutto l'ascolto. Costanti `GON_*` e `VISTA_*`: stime.
- **Figurine:** `ScenaMissione::figurine_del_volo`, una per passo, dentro il passo della scena, così valgono anche senza schermo. `--missione <nome>` per le istantanee.

### Il debriefing a pagine e la linea del tempo (nodo 54, 0.54.0)

`app/scena_debriefing.cpp`: `pagina_sommario`, `pagina_eventi`, `pagina_profilo`, `pagina_telemetria`, `pagina_radar`, `pagina_prove`, `disegna_linea_tempo`. Gli strumenti del tavolo stanno in `app/tavolo.hpp`. `app/eventi_volo.hpp`: `classifica_evento` (genere, gravità, figurina: una regola sola), `disegna_tacche` (l'idea di `quadro::fascia_tempo` del progetto 688), `disegna_icona`. `Missione::telemetria`: un campione al secondo, fuori dall'impronta. `VoloProva::fotografia_aereo`: la scena di un evento, stampata in `tinta::FOTO`. Nel replay `disegna_figurina_evento`, in grigi. Per le pagine: `--istantanea-debriefing f.bmp --debriefing-pagina 1 --debriefing-evento 4`.

### Le prove, e il resto dei militari (nodo 54, 0.54.0)

- **`RegistroProve`** (`app/prove.*`): indizi con grado (la scala del dossier 23 §4.8), chi li ha, una chiave che vale una volta. Il prefisso della chiave è la fonte: due fonti correlano. `valori`: i quattro valori, separati. `giudica`: la sequenza nei giorni, deterministica. `VoloProva::prove_passo` a 1 Hz; `VoloProva::prove` aggiunge rottame e frammenti; `esito_prove`, `chiudi_sortita`: tensione, serie e notizie in `StatoTeatro`, sul nastro. Nessun effetto sull'impronta.
- **Debriefing:** le prove hanno una pagina loro (sotto). Voto: `penalita_prove`, solo con `guerra = false` nel file della missione: dal nodo 55 tutte tranne `porta_aperta`.
- **Tensione** in `ReazioneAerea`: da 1 tracce buone dopo 1 minuto e allarme a metà; da 2 anche l'ordine a metà.
- **`militari.toml`:** `TANGO`, `FLUSH`, campo `radio` per missione (`zona`, canale, vuoto), `guasti`; `abort_militare` (2% delle sortite, imprevisti compresi).
- **SAM** (`[[sam]]`, `SitoSam`, `ReazioneAerea::passo_sam`): radar di tiro vero (`1s91`, `1s32`), lancio con l'ordine, esito senza traiettoria. **Non c'è balistica per il vincolo su guida e sgancio.**
- **Avvicinamenti:** una traccia a meno di 5 km dentro il confine non fa partire nessuno: `avvicinamenti()`.
- **Parol':** `iff_modo`; `codice_est` del Prizrak e un piano «PROPRIO» col codice del giorno.
- **Prove:** `test/prove_prove.cpp`, e in `prove_militari.cpp` Tango, flush, abort, SAM, Parol'.
- **Non ancora:** missioni di pace e cielo aperto dopo la prima sortita (nodo 55). Uomo vivo (nodo 56). SAM non colpibili, missile senza traiettoria.

### I militari in pace e chi si alza (nodo 53, 0.53.0)

- **Calendario** (`data/traffico_aereo/militari.toml`, `genera_militari`, `prepara_militare`): tipi, basi, missioni (`area`, `confine`, `orbita`, `trasferta`) dal §3.17 del dossier 23. Regola `r_traffico_militare`. Reparti a giorni (`turno`), orari d'inverno, pausa di mezzogiorno, formazioni col gregario sullo stesso piano. Il suolo si segue un punto ogni 1,5 km (500 m per gli elicotteri).
- **Identità:** Patto risponde solo agli interrogatori sovietici e per la batteria occidentale è `annunciato`. NATO codici OAT 7500–7577. Chi passa dalla RDT ha ora `noto_est`.
- **`ReazioneAerea`** (`app/caccia.*`): `sospetti` a 1 Hz dai quadri (traccia sconosciuta, viva da 3 minuti, sopra i 25 m/s); ordine, scelta del sito, coppia. `passo` a 60 Hz: decollo, vettore sulla traccia, radar vero (`Radar::posiziona`), occhi, scorta. Il Patto: permesso, razzi, raffica, fuoco. Il fuoco è un esito (`P_COLPO`): **nessuna balistica**. Regola `r_caccia`.
- **Beryoza:** `DifesaAerea::radar_mobili`: la stessa fisica, `Contatto::radar == -1`.
- **Radio:** `EtereRadio::parla`, `militare_passo`. Canali `GCI_NATO`, `GCI_PATTO`, `VOYEVODA`; quelli con `scheda = false` non sono nell'R-862.
- **Nastro:** `PRZRPLY6`. I `5` si rivedono senza militari e restano fedeli (provato con un nastro della 0.52).
- **Impronta del pilota:** `544F89B58F72AB35`, 25.479 passi. Senza dati del traffico sempre `21310ECDE2A25405`.
- **Prove:** `test/prove_militari.cpp`: Bitburg, MiG-23 1989, Piper 1983, eco falso, corridoio, un'ora di pace. Per vedere un caccia: `--istantanea-volo f.bmp 900 --da lat,lon,quota,prua --ora 11 --radio 19 --regola r_firma=1000 --vista esterna`.
- **Correzione:** i generatori non cadono più con la manetta al minimo. `n2` è la frazione fra minimo e massimale, e sotto 0,10 si perdeva la corrente: a 9000 m, dove in equilibrio si sta al minimo, e con la manetta tirata a qualsiasi quota. C'era dal nodo 29. L'ha trovato la sessione dei post in un'immagine.
- **Non ancora:** conseguenze (nodo 54), esercizi Tango, flush, SAM sovietici. Weapons hold NATO anche in «Porta aperta» se il cielo è aperto: si riallinea nel nodo 55.

### La radio (nodo 52, 0.52.0)

`app/radio.{hpp,cpp}`: `EtereRadio`. Canali in `data/traffico_aereo/radio.toml` (i 20 della scheda dell'R-862, più il soccorso), una coda per canale con priorità e scadenza. Ogni frase nasce da una pietra miliare del piano (`volo_passo`) o da una decisione (`deviazione`, `traffico`, `rapporto`, `appello`): **nessuna frase senza evento**. `Trasmissione` porta l'evento e il valore detto, e `prove_radio.cpp` li confronta col piano. Read-back, ripetizioni, nominativo scambiato, correzioni e doppie coi tassi del dossier 23 §5.9. Gli ordini (`ordini()`) cambiano il piano quando l'equipaggio ha ripetuto.

Ricezione: `collegamento`, il raggio contro il terreno con la Terra curva, lama di Fresnel più una perdita per il tratto coperto; meno di 6 dB voce piena, fino a 20 sporca, oltre niente. L'ascolto è in `app/volo_radio.cpp`: sintonia dal pannello, 5 volte al secondo. Il suono in `app/sintesi_radio.hpp`, senza SDL. La radio non entra nell'impronta, ma gli ordini sì: il volo vira qualche secondo dopo la decisione. Per vedere la striscia: `--istantanea-volo f.bmp 30 --da lat,lon,quota,prua --ora 9 --radio 8`.

### I limiti del nodo 51, chiusi nella 0.52

- **Voli vivi** (`app/voli_vivi.*`). Il livello attivo, sotto i 40 km dal Prizrak: cinematica con rollio e velocità limitati, che insegue il piano a 6–20 s davanti. Il livello pieno, sotto gli 8 km, fino a 4: `Aereo` con `dati_per` (carico alare 550 kg/m², T/W 0,3, polare da trasporto: STIME) e il SAU in rotta. Si entra dalla posizione in cui si è, si esce a più di 50 km se si è a meno di 500 m dal piano. A terra e sul finale restano attivi o sul piano. `evita`: chi ti vede vira, poi rientra (`VoloProva::cielo_incontri`). Prove: `test/prove_voli_vivi.cpp`.
- **Caduta** (`VoloCalendario::cade`): resistenza, avvitamento, 90 m/s; transponder muto; al suolo `caduti_passo`: scoppio da 1,5 t (STIMA), fuoco, `colpo_mondo`. I voli dopo della stessa coda non ci sono più. La radio chiama chi è sparito.
- **Volo a vuoto** (`genera_giorno`): dopo un dirottamento, nominativo 9xxx, genere trasferimento, parte dopo lo scalo quando la destinazione riapre al contatto.
- **Nebbia locale** (`nebbia_locale` in `meteo.*`): rumore a 60 km, nuovo ogni giorno, più l'altezza del suolo. Solo per `sotto_minimi` e per l'ATIS: la resa ha ancora uno stato solo.
- **Piazzali** (`tratti_piazzale`, modelli `piazzale_tratto` e `raccordo_tratto`): fila di piazzole a 700 m di lato, raccordo a 560, testata, punto d'attesa; all'arrivo uscita oltre metà pista. 40 piazzole ai grandi, 12 agli altri. La corsa sta dentro la pista (`corsa_m`). FRA, NUE, LEJ, ERF, KSF allineati al catalogo dei luoghi. `t_al_punto`, `t_via`, `indice_finale()`.
- **Impronta del pilota:** `242DC677BDC6BAD8`, 25.479 passi. Senza traffico sempre `21310ECDE2A25405`. I nastri `5` fatti col traffico prima di qui possono non essere più fedeli.
- **Non ancora:** la nebbia locale non si vede; il cemento non spiana il terreno; il pieno usa dati stimati.

### Fasi, imprevisti, separazioni, urto e scia (nodo 51, 0.51.0)

Il piano di volo diventa vero da piazzola a piazzola, e a volte va storto (dossier 23 §1.2, §4.1, §6.11–6.12, §8.4). Sempre tutto nel calendario: un volo resta senza stato.

- **Fasi** (`prepara_volo`): piazzola, rullaggio a 10 m/s fino al punto d'attesa, attesa, testata, corsa di 1500 m, salita. Ai grandi 5–10 minuti, ai piccoli 2–4. All'arrivo finale a 3°, contatto, corsa, rullaggio. `t_stacco`, `t_contatto`, `terra_testa`, `terra_coda`. Le piazzole sono una fila per coda (`piazzola`, STIMA: i dati non hanno i piazzali), e l'aereo resta lì fino al volo dopo (`fermo_fino`, spento, solo da vedere).
- **Pista** (`prenota`): a Francoforte un decollo ogni 75 s e un arrivo ogni 90 s, altrove 150 s (STIMA). Chi non ha il posto aspetta al punto d'attesa o in pila.
- **Pila** (`VoloCalendario::attendi`): circuito da 4 minuti a quota fissa, sulla discesa. A Francoforte 0 minuti al 70%, 5–10 al 25%, 15–30 al 5% (§1.2, STIMA), più la fila.
- **Imprevisti** (`[imprevisti]` in `rete.toml`, tassi del §4.1, ordini di grandezza moderni): non operato, guasto a terra (+30–120 min), rientro, motore spento (l'aereo resta fermo), medico (all'alternato), uccello (ispezione all'arrivo), radio persa (niente cambia), riattaccata (`riattacca`, +10–15 min). `chiudi_su` porta un volo da dov'è a un aeroporto. Chi ha un'emergenza mette 7700. Regola `imprevisti`: ×1 di serie, fino a ×100, perché i veri sono rari: 8 su 585 voli il giorno di prova.
- **Nebbia** (`SottoMinimi`, dal meteo del giorno, RVR 550 m): chi arriva gira 10–30 minuti e va all'alternato. Di lì la coda riparte: la catena si rifà da sola. Dalla 0.52 torna a vuoto.
- **Separazioni:** `separa_livelli` nel calendario: in crociera, 5 NM e 1000 ft (2000 sopra FL290): il secondo sale di due livelli, se la salita resta sotto gli 8°. Il corridoio resta al controllore. In volo `Controllore::passo` guarda salite e discese: 18 km, 300 m, chiude in 2 minuti: il secondo vira.
- **Il ritardo arriva al volo dopo:** `CalendarioAereo::devia` sposta il volo successivo della coda se lo scalo non basta.
- **Urto** (`VoloProva::cielo_incontri`): geometria, nessun dado: semiapertura sua più la nostra, 10 m in quota. Volo e missione finiscono. Rispetta la regola degli schianti. Sotto 300 m è un quasi incontro: chi vola ti vede col 70% di giorno, col 10% di notte a luci spente (STIMA), e lo dice al controllore.
- **Scia:** due vortici per ogni volo entro 60 km, con Γ = W/(ρV·π/4·b), per 170 s, a 2 m/s in discesa fino a 275 m sotto. Il Prizrak sente l'aria (`Aereo::scia`) e la differenza fra le due semiali, che dà il rollio. Formula a strisce, STIMA. In prova 4,8° in 3 s a 80 m sotto un aereo di linea, col fly-by-wire che corregge.
- **Impronta del pilota:** da `57150A3D8045AE5F` a `F5ACF45433836DBB`, stessi 25.479 passi. Senza traffico `21310ECDE2A25405`.
- **Non ancora:** qualche separazione persa resta: 2 campioni su 33 000 in un giorno di prova. Il volo civile colpito non cade: sparisce con l'esplosione. Niente meteo per aeroporto: il teatro ha un tempo solo. Niente radar meteo nella Beryoza (§6.13).
- **Prove:** `test/prove_fasi_volo.cpp`.

### Chi guarda il quadro (nodo 50, 0.50.0)

Il primo agente del progetto, e quel che gli serve per sbagliare (`docs/06_progetto_mondo_vivo.md` §3.3, dossier 23 §1.8, §6.3, §6.7, dossier 13 §5). I nodi da qui scalano di uno: le fasi attive sono il 51.

- **`Controllore`** (`app/controllore.*`), una volta al secondo per centro. Il civile: meno di 35 s di traccia non la guarda; poi 0,5–0,1 al minuto secondo le tracce attorno (entro 100 km, 3–12), 1,2 se è un jet e ha rotte a 30 km. Se ci fa caso: chi ha entro 25 km e gli viene incontro lo avvisa col 35% e lo sposta di 30° per 3 minuti; chiama i militari col 30% se sono in sala (feriali, 06:45–tramonto; dato del 1972), col 10% se no, e la chiamata arriva dopo 2–10 minuti. Il militare guarda quando il confronto è finito, e passa al settore. Tutto STIMA del §6.7. Non sa chi c'è dietro.
- **Deviazioni** (`VoloCalendario::devia`): il volo vira, torna sul piano e arriva più tardi; il disegno e i radar lo vedono dov'è. Dal nodo 51 il ritardo arriva al volo dopo. Il calendario si rifà al volo seguente.
- **Chi riceve la chiamata:** a ovest `DifesaAerea::allerta_da_fuori`, cioè allerta senza sapere dove. A est, per ora, un fatto.
- **Echi falsi** (`Radar::passo_falsi`, `falsi_per_ora`, di serie 4 l'ora per radar, STIMA): nascono da soli, durano 30–180 s, si muovono a 15–50 m/s, escono al 70% per giro, fanno traccia. Id negativo. Solo col traffico.
- **La catena d'ingaggio con un eco falso:** sceglie la traccia più vicina, valuta **quella** (`Batteria::valutata`; un'altra si rivaluta da capo), punta l'illuminatore di là. Dietro non c'è niente, quindi non aggancia e non lancia, e nel frattempo l'HPI è occupato. L'aggancio vale solo se guarda proprio il Prizrak. Guida e balistica non cambiano.
- **Scambi di traccia** (`QuadroRadar`): due tracce entro 1,5 km: chi non risponde finisce sotto l'etichetta dell'altro, col 10% al secondo, sparisce e poi riapre come traccia nuova; fra due con codice le etichette si scambiano, col 2% al secondo, e tornano giuste al confronto dopo 60 s. Nessun dato: STIMA.
- **Transponder guasti** (`transponder_guasto`, 0,5% dei voli, STIMA): non rispondono; annunciati, quindi `annunciato` li toglie da chi non risponde per la difesa; si riconoscono per posizione, entro 15 km dal piano. Un Prizrak vicino a uno di loro può prenderne il nome.
- **Est:** tre centri in `rete.toml`: Francoforte, Cottbus (ACC RDT, AVIA-B), ZGS Fürstenwalde (P-37, P-18, P-19: `data/radar/`). Posizioni STIMA, salvo Inselsberg e Brocken. `interrogatore = "sovietico"`: gli occidentali non rispondono, Tu e Il sì (`risponde_est`). L'est conosce solo i piani di chi vola di là (`noto_est`) e li riconosce per posizione.
- **Il confine** (`CalendarioAereo::a_est`, semplificato da `tools/mondo/militare.json`): chi non risponde è `sconosciuta` dalla parte nostra, `oltre` dall'altra.
- **I metrici** vedono il Prizrak molto meglio: la firma a 0,15 GHz c'è già. ZGS lo vede prima di tutti, in «Porta aperta» dal primo minuto. Nessuno reagisce: la decisione sui «nostri» del progetto §8 resta aperta.
- **Impronta del pilota:** da `254FA3ED5B1DB2E4` a `57150A3D8045AE5F`, stessi 25.479 passi. Senza i dati del traffico torna `21310ECDE2A25405`.
- **Attenzione:** il pilota di riferimento è una sola estrazione. Prima della `valutata`, un eco falso vicino alla batteria lo abbatteva: era un difetto, e l'ho corretto. Ma resta vero che un eco falso può cambiare l'esito.
- **Non ancora:** un solo controllore per centro, senza settori né stanchezza. Le frasi non si sentono: radio al nodo 52. Il settore e il QRA non ricevono il passaggio: nodo 53. Niente radar sul Baltico e oltre il bordo est. Niente SAM dell'est. Illuminatori che si agganciano al bersaglio sbagliato: dopo il nodo 53.
- **Prove:** `test/prove_controllore.cpp`.

### Tracce e quadro radar (nodo 49, 0.49.0)

Il cielo entra nella simulazione: ogni radar ha davanti tutti i voli, e nasce un quadro per centro (`docs/06_progetto_mondo_vivo.md` §3.3, dossier 23 §6.5–6.7, §6.14).

- **`Radar`** (`nucleo/radar.*`): più bersagli con la loro firma (`BersaglioRadar::firma`, costante per tipo, §6.6). `codice` e `modo_c`: chi ha il transponder risponde entro `ssr_km`, con Pd 0,98 (STIMA), senza notch. `con_storia = false` per il traffico, per non tenere 20 000 passaggi a testa.
- **La cella** (`Radar::chi_copre`): solo per chi non risponde. Dentro fascio e `risoluzione_m` (e `fascio_el` per i 3D, e 10 m/s di Doppler per i `pd` e `cw`, che non guardano la distanza), se l'altro è più forte l'eco non esce, salvo il 7,5% di «ghost» (§6.14). `Passaggio::nascosto_da`, `Radar::nascoste`.
- **Tracce:** `Radar::tracce` dà di ogni traccia aperta l'ultima battuta con un quarto di cella d'errore e la velocità dalle battute. L'id c'è solo per debriefing, replay e prove.
- **`QuadroRadar`** (`app/quadro_radar.*`), una volta al secondo: fonde per vicinanza, 6 km e stesso codice; il militare decide in 60–180 s, il civile subito; con codice e piano entro 60 km ha il nome, 7000 è VFR, il resto è ignoto. Due: il centro della difesa (i radar `par`, `cwar`, `tps43e`) e Francoforte (radar civili di `rete.toml`, `data/radar/grs_3100.toml`, STIMA C1: primario sullo schermo).
- **La catena d'ingaggio** legge `traccia_senza_risposta`, non più l'id: oggi fra chi non risponde c'è solo il Prizrak. Dal nodo 50 sceglie il più vicino al radar. Illuminatore e missili restano sull'id: sono cambiati solo i dati di ingresso, non guida e balistica.
- **Calendario:** `codice_ssr`, `sigma_m2`, `modo_c`. La coda ora continua oltre la mezzanotte (`flotta` passa da un giorno all'altro).
- **Nastro:** `PRZRPLY5`. I `3` e i `4` si rivedono senza traffico, com'erano stati volati: il lettore aggiunge `r_traffico_aereo=0`.
- **Costo misurato:** 200 aerei e 10 radar sul terreno vero, 309 µs per passo, l'1,9% dei 16,7 ms. In volo vero al momento sono 20–30 aerei.
- **Impronta del pilota:** da `21310ECDE2A25405` a `254FA3ED5B1DB2E4`, stessi 25.479 passi. È dichiarato: la difesa ora ha nel suo stato anche le tracce dei voli, e ci sono i due quadri. Lo stesso pilota senza i dati del traffico torna `21310ECDE2A25405`.
- **Corretto sul nodo 48:** il disegno e la simulazione usano lo stesso calendario, caricato al primo passo.
- **Non ancora:** quel che manca è passato al nodo 50. Illuminatori non confusi dall'eco vicina: un Hawk che si aggancia all'aereo sbagliato è la richiesta dell'utente sugli errori (progetto §3.3), dopo il nodo 53.
- **Prove:** `test/prove_quadro_radar.cpp`.

### Il calendario e i voli sul piano (nodo 48, 0.48.0)

Il primo dei nodi del mondo vivo (`docs/06_progetto_mondo_vivo.md` §7, dossier 23). Lo strato più basso: nel cielo c'è il traffico civile del 1986, secondo un orario.

- **Dati** (`data/traffico_aereo/rete.toml`): 19 tipi con le prestazioni del dossier 23 §2.8, aeroporti, punti delle aerovie, servizi. Orari veri del 1983 dove ci sono; altrove `quanti` e il profilo orario, STIMA tarata sul §2.6.
- **Calendario** (`app/traffico_aereo.*`): `CalendarioAereo::genera(giorno, seme, scala)` costruisce il giorno da seme, con la coda di ieri e l'inizio di domani. Non è sul nastro: si rifà uguale. Assegna le code per compagnia e tipo: l'arrivo di una tratta è la partenza della seguente, il ritardo si propaga e lo scalo ne assorbe una parte.
- **Voli sul piano:** nessuno stato, dove sta un volo è una funzione dell'ora (`VoloCalendario::posa`), su pochi segmenti: corsa, salita, crociera, discesa, finale a 3°, corsa. `posa_liscia` trasforma gli angoli delle aerovie in virate, solo per il disegno.
- **Disegno** (`VoloProva::voli_nel_cielo`, da `mondo_modelli`): modello del tipo se misura almeno 3 punti sullo schermo, puntino se no, luci di notte. Il calendario e i modelli si caricano al primo disegno che li vuole.
- **Non tocca la simulazione:** l'impronta resta `21310ECDE2A25405`. La regola `traffico_aereo` è sul nastro come le altre, ma per ora cambia solo quel che si vede. Dal nodo 49 non è più così.
- **Corretto:** in `VoloProva::traffico_ora` il giorno della settimana era indietro di uno (sabato e domenica sbagliati per le strade). Il 17 ottobre è venerdì, quindi la missione non cambia.
- **Riga di comando:** `prizrak --calendario-aereo <giorno> [ora]` stampa il giorno, o chi è in volo a quell'ora e dove.
- **Limiti:** non rullano, non hanno sinistri. Radar: nodo 49. Collisioni, radio, militari: nodi 51–53. Se chi è fuori teatro arriva da «X_NORD» e simili, è un ingresso già in quota e non un aeroporto.
- **Prove:** `test/prove_traffico_aereo.cpp`.

### Le opzioni estese (nodo 47, 0.47.0)

- **`app/regole.*`:** `RegoleVolo` (cambia la simulazione: di serie quella vera, `standard()`, `differenze()`) e `OpzioniGrafica` (solo il disegno). Sette schede: generale, grafica, volo, mondo, torretta, tasti, joystick.
- **Regole:** `VoloProva::imposta_regole` da `ScenaMissione::nuova`, cioè al decollo. Hook: `Aereo::regole_fisica` (spinta, resistenza come Δ di CD0, consumo, `nz_max`, `alfa_max`), danni e schianti nel ciclo eventi, `regole_.firma` su `moltiplica_sigma`, vento, celle, ghiaccio, appannamento e scie in `passo_tempo`, `DifesaAerea::fattore_allerta`, traffico in `traffico_ora`, fuoco e strade in `volo_danni`.
- **Nastro:** `PRZRPLY4`, con le regole in testa dopo lo stato; i `3` si leggono ancora, come regole vere. `ScenaReplay` le impone al suo volo. Vuote: vere.
- **Grafica:** `ResaTerreno::pixel_per_cella`, `Popolamento::dettaglio` (soglie e tetti del livello di dettaglio; è di tutti i voli, come il mondo), ombre, riflessi, pioggia, riga degli F/S. `Finestra::imposta`: scala, schermo intero, vsync, gamma sulla tavolozza. `Audio::livello`, altezza del Morse.
- **Con «non ti abbattono»** la scena ignora l'evento `abbattuto`: la difesa non ne tiene conto e continua a sparare.
- **Non ancora:** bombe, guida e sgancio (blocco); limiti della torretta; radar; difficoltà e regole di partita (nodo 57).
- **Impronta del pilota:** invariata, `21310ECDE2A25405`. **Le regole sono provate da prove automatiche; finestra, schermo intero, vsync, gamma e audio solo compilati: da vedere a mano.**

### Pausa, tasti, TCA e mascherina (nodo 46, 0.46.0)

- **Pausa** (`ScenaMissione::in_pausa_`, `comandi_pausa`, `disegna_pausa`): niente passi, niente nastro. In volo `ingrandita()` è sempre vero, così Esc non chiude più il programma; si esce con `chiede_uscita()`. Le opzioni tornano da dove sono state aperte (`torna_da_opzioni_`).
- **`app/comandi_dati.*`:** i dati dei comandi, il catalogo delle azioni e `ServiziIngressi` passano nella libreria senza SDL, perché la pagina li cambia; `piattaforma/comandi.cpp` tiene quel che vuole i nomi di SDL (`carica`, `predefiniti`, `scrivi`). In `main` l'implementazione vera, nelle prove una finta.
- **Schede** (`PaginaOpzioni`): generale, torretta, tasti e pulsanti, joystick. **Cattura** (`Ingressi::cattura`): i tasti non fanno azioni e il primo arriva alla pagina; pulsanti e assi li guarda la pagina confrontandoli con lo stato iniziale, così chi era già premuto (il 17 del TCA) non conta.
- **Copie:** `replay/comandi.toml` si scrive a ogni cambiamento e `main` lo preferisce a quello di serie; `replay/profili/*.toml` a mano. Stesso formato, `Comandi::scrivi`.
- **Assi di volo:** zona morta e curva per dispositivo (`zona_cloche`, `curva_cloche`, `zona_pedaliera`, `curva_pedaliera`), `inverti_rollio`. La leva comanda solo quando si muove (`manetta_ultima_`).
- **TCA** (`data/comandi/comandi.toml`, blocco `T.A320`): assi, versi e numeri letti dal dispositivo dell'utente, un comando alla volta e in ordine: gruppo sinistro della base 10–12 e 15–13, destro 6–4 e 7–9, indice 16 con la leva tutta indietro. Letti da `/dev/input/js0`, non da SDL, che però dà gli stessi conti (`prizrak --diagnostica-ingressi`). Impugnatura registrata una seconda volta, coi nomi dell'utente: grilletto 0, nero sopra il grilletto 1, nero in testa a sinistra 2, rosso in testa a destra 3. **Zona e curva sono stime; provato solo il profilo, non il volo con lo stick. Selettore della base e mano non noti.**
- **`SAU fuori`:** azione nuova `autopilota_fuori`, sul nastro (`B_SAU_FUORI`).
- **Mascherina** (`app/mascherina.*`): tre fogli A4 in PDF scritto a mano (font di base, WinAnsi) e SVG del primo. Si rifà da `comandi_cambiati`; `prizrak --mascherina <cartella>`.
- **Non ancora:** gamepad e tastiere dedicate dalle opzioni; i cartellini e l'HUD citano i tasti di serie («COME B», «R PER RIPARTIRE»), anche se li cambi; una copia personale vecchia non prende da sola i tasti delle azioni nuove; la scheda joystick modifica solo il primo collegato. `--replay` non legge le opzioni.
- **Impronta del pilota:** invariata, `21310ECDE2A25405`. **Prove automatiche con un dispositivo finto e immagini da banco: non provato a mano, in finestra, col TCA.**

### La pagina delle opzioni (nodo 45, 0.45.0)

- **`app/opzioni.*`:** `Opzioni` (`leggi`, `scrivi` su `replay/opzioni.txt`: un file sbagliato non ferma niente) e `PaginaOpzioni` (le voci, i clic, la prova del comando). Il disegno è `ScenaMissione::disegna_opzioni`, `Fase::opzioni`. Di serie: i predefiniti e `data/comandi/comandi.toml`.
- **Solo quel che ha già un effetto:** cartellini e loro attesa, uscita (`Finestra`, anche `F10`), volume del Morse (`Audio::livello`), le regolazioni del brandeggio. Le prende `main` da `Scena::opzioni()` a ogni fotogramma; `VoloProva::regolazioni_brandeggio` e `Ingressi::regolazioni`.
- **Prova del comando:** un `Brandeggio` con le regolazioni di adesso; la curva viene dalla stessa legge. `area_sfera` è il riquadro.
- **Niente sul nastro:** `aiuti` e `opzioni` escono da `RegistroComandi::puliti`, e il nastro tiene il comando di brandeggio già fatto.
- **Tolta la cornice al passaggio** della 0.44.0, per scelta dell'utente: troppo invasiva. Restano i cartellini e il lampo del clic. `--comandi` la disegna ancora, per le istantanee. `--istantanea-opzioni` fotografa la pagina.
- **Limiti:** tasti e pausa: nodo 46. Difficoltà e regole verranno con la partita veloce.
- **Impronta del pilota:** invariata, `21310ECDE2A25405`. **Provato con prove automatiche e un'immagine da banco, non a mano.**

### Tutto il cockpit col mouse (nodo 44, 0.44.0)

- **Tabella unica** (`Cockpit::elementi`, `comando_sotto`): ogni strumento e comando di ogni vista, coi rettangoli relativi alla zona. Tipo: strumento, pulsante, leva, rotante. `prizrak --istantanea-volo … --comandi` ne disegna le cornici. I tasti sulle impugnature si muovono con le manette: vogliono gli `StrumentiVolo`.
- **Azioni e testi** (`app/volo_comandi.cpp`): `usa_comando_pannello`, `aiuto_comando`, `lettura`. Il clic è sul nastro. La lettura usa quel che segna lo strumento, guasto compreso, e resta 6 s.
- **Posizioni** (`posizioni_`, `StrumentiVolo::posizione`): chi non ha uno stato nel simulatore la tiene qui; non entra nell'impronta. Chi ce l'ha la legge da lì.
- **Sistemi nuovi, piccoli:** `Avionica::interruttore_batteria` (staccata, niente comandi se mancano i generatori); `SistemiAereo::pompa` (il serbatoio T0–T3 non arriva ai motori, poi torna; chi perde resta chiuso); `rm_imposta`, il selettore del radar meteo; la manopola della temperatura sull'appannamento (STIMA); il cronometro; carrello a 8 s con le spie, senza effetto sul volo (STIMA); contatori di chaff e bengala senza effetto sui missili. Il pannello radar ora ha i modi veri del radar meteo, non più ARIA, TER, MAP.
- **Display veri:** navigazione (punto, distanza, tempo, con che cosa si naviga: la deriva vera non si mostra), radio, IFF, tensione, nastro, laser.
- **Non collegati, e lo dicono:** STAZ., GETTO, PARAC., FRENO AER., SEQ., PROGR., DISTURBO, LOCALIZZ., volume SPO-15, radio, IFF, POT.RID, NAV/ATT/RIT, IRST, MISTO, PRESSUR., REG., compensatore. STAZ. e GETTO aspettano il blocco su carico e sgancio. Il grilletto è solo un altro modo di dare il comando `sgancio`: il codice dello sgancio non è toccato.
- **Cartellini** (`aiuto_comando`, `funzione_strumento` con `lettura`, `aiuto_pannello` su `Cockpit::pannello_sotto`): funzione, valore e capitolo del manuale su comandi, quadranti e pannelli. Non sul mondo, sull'HUD, sulla carta e dentro gli schermi. Spenti (tasto `I`, opzioni), il puntatore passato alla scena non è mai fermo. Non è sul nastro.
- **Non sono comandi:** l'HUD e il mondo.
- **Impronta del pilota:** invariata, `21310ECDE2A25405`. **Provato con prove automatiche e immagini da banco, non a mano.**

### I crateri nel suolo (correzione 0.43.1)

Dossier 16 §6.1 e §6.6: il suolo della simulazione è griglia più timbri.

- **Timbri** (`Terreno::timbra`, `rilievo`, `profilo`): `quota()` è ora griglia più crateri, per tutti i suoi lettori: collisioni, bombe, Relyef, mezzi. `Balistica` non è stata cambiata: legge il suolo che c'è. Griglia spaziale da 64 m, somma in ordine di creazione, limite a 1,2 volte il cratere più fondo. Forma: parabola fino a R, profonda D/4; labbro 0,08·D; coltre `(R/r)³` fino a 3R. PROPOSTA del dossier. Centro a 10 cm e diametro al cm, come il teatro li salva: il suolo è lo stesso dopo una sortita.
- **Copie:** la griglia è in una parte condivisa (`Griglia`); ogni `VoloProva` ha la sua copia di `Terreno` coi suoi timbri. `Luoghi` e `Popolamento` restano sul terreno del teatro: gli oggetti non sprofondano.
- **Linea di vista** (`Radar::linea_di_vista`): la griglia col solo passo da 67 m (`quota_griglia`), poi ogni timbro attraversato con un passo di D/16. I crateri costano solo quando sono sulla linea.
- **Disegno:** `ResaTerreno::disegna_conche` segue il raggio di ogni pixel fin dentro la parabola, dove nello z-buffer c'è la maglia: luce per normale, ombra della parete, fondo annerito, z scritta. Il labbro è un modello per cratere con le quote vere (`labbro`), sulla maglia come è disegnata (`quota_maglia`); si disegna da 4 pixel di diametro. I labbri vicini si rifanno quando una buca nuova li tocca.
- **Non ancora:** case, strade, siti e relitti non seguono la buca. Il tipo di superficie di piste e strade non cambia (§6.6, punto 7): per le strade ci sono le interruzioni, per le piste serve l'atterraggio. Conche sovrapposte si disegnano una per una, non come la somma che usa la simulazione. Niente ombra del labbro all'esterno. **Mai guardato in una missione volata**; provato con le prove e con immagini da banco.
- **Impronta del pilota:** invariata, `21310ECDE2A25405`.

### I limiti del danno (nodo 43, 0.43.0)

I limiti lasciati dal nodo 42. Dossier 16 §2.5, §2.7, §5.1, §5.2, §5.5, §5.9, §6.1.

- **La bomba sui tetti** (`Popolamento::dentro_un_corpo`, ciclo delle bombe in `VoloProva`): sotto i 250 m sul suolo, se è dentro un corpo con dei muri, scoppia lì. `Balistica`, sgancio e guida non sono toccati: è il mondo che si accorge. Oltre 3 m dal suolo niente cratere. **Non provato con una bomba in volo:** solo la domanda e `colpo_mondo` (il blocco su carico e sgancio resta).
- **Schermo** (`Schermo`, `schermato`, `VoloProva::raccogli_schermi`): corpi con muri alti almeno 2 m e terrapieni dei siti, sul segmento scoppio–bersaglio: soglie ×2 (pressione ÷2), schegge ×0,1. Segmento contro un cilindro: niente diffrazione.
- **Sagoma** (`sagoma_di`): `V^(2/3)` invece di `2·largo·alto`, per tutti: un camion da 35 m³ fa i 10 m² del §2.7, e l'ingombro di un'antenna non conta. Con l'ingombro una bomba spegneva la batteria.
- **Siti e colonne** (`DifesaAerea::colpo` e `Colonne::colpo` con `W_kg`, `DanniCorpi`, schermi): come il mondo. La tabella `data/danni` dice solo se quell'arma li tocca; il vecchio `colpo` resta per le prove. In `corpi.toml`: `schegge` su lanciatori e generatori, classe per i posti comando, e `categoria = "struttura"` per i rinforzati (il Lynx HAS.2 era un hangar).
- **Crollo in sequenza** (`in_caduta_`, `Popolamento::Cadute`): `1,5·sqrt(2H/g)`, da 0,8 a 10 s; `resta` da 1 a 0,12 col quadrato del tempo; polvere e cumulo alla fine. STIMA sul §5.1. Chi viene da una sortita prima è già giù.
- **Strade** (`interrompi_strada`, `Colonne::interrompi`, `StatoTeatro::strade_interrotte`, righe `I|`): buca entro 5 m, o crollato da 50 t col bordo sulla strada. Ferma la colonna entro 40 m, toglie il traffico entro 90 m. Otto ore di genio: STIMA sul §5.5. Niente deviazioni.
- **Rilievo** (`aggiungi_cratere`, `labbro`, `labbri_`): conca e labbro solo disegnati. Dalla 0.43.1 sono nel suolo.
- **Fronte di fuoco** (`celle_fuoco_`, `celle_arse_`, `passo_fuoco_campi`): ogni 30 s, verso le 4 celle, con la velocità del §5.9 e il vento; quanto è secco dipende dal giorno. STIMA. Le celle arse restano in `StatoTeatro::crateri` col diametro negativo. In 15 minuti di conifere (prova, senza spegnimento): 9 celle a luglio, 5 a ottobre, 1 con la pioggia.
- **HAS** (`danno_hangar`): colpi sull'arco sommati in unità da 90 kg, cioè la bomba da 226 kg del requisito. Oltre: scoppio interno, getto dalle porte. STIMA: niente Young né spolette. Bunker, igloo e casematte seguono le soglie della classe. Il contenuto non è tracciato.
- **Impronta del pilota:** da `5ADB2C01DDD0865A` a `21310ECDE2A25405`, stessi 25.479 passi, stesso esito e voto; ora la bomba toglie anche altri pezzi della batteria secondo schegge e pressione.

### Il danno avanzato (nodo 42, 0.42.0)

`app/volo_danni.cpp` e `colpo_mondo`, dati in `data/danni/corpi.toml`; dossier 16.

- **Crateri** (`diametro_cratere`, §6.1): dal terreno; segni sul suolo a retino (`ResaTerreno::disegna_segni`, §8.5), che restano (`StatoTeatro::crateri`). Fino a 400.
- **Aspetti:** lieve, grave, crollato (`Istanza::luce`, `resta`); cumuli generati per grandezza dal volume del corpo.
- **Schegge** (`p_schegge`, §2.7): densità per la distanza, sulla sagoma esposta. Una su quattro ferma: STIMA.
- **Fuoco** (§5.9): ogni dieci secondi passa ai vicini entro 30 m, secondo vento e pioggia, fino a 64 fuochi. Chi ha densità bassa alla fine crolla. STIMA.
- **Scoppi secondari** (`[[cottura]]`, §5.9): per parole nel nome; i grossi rifanno `colpo_mondo`, quindi a catena. I corazzati delle colonne cuociono. STIMA.
- **Soccorsi** (dossier 14 §2.6): autopompa e ambulanza dopo 3–5 minuti; sono siti protetti.
- **Limiti:** tolti dal nodo 43.

### Traffico e mezzi (nodo 41, 0.41.0)

- **Traffico** (`Popolamento::veicoli_del_pezzo`, `data/mondo/traffico.toml`): una legge del tempo lungo ogni linea, senza stato: ogni mezzo è una posizione `k · passo ± v · t` sul suo verso. Si calcola solo per i pezzi vicini; sempre uguale, e non entra nell'impronta finché non viene colpito.
- **Quanti** (`VoloProva::traffico_ora`): l'andamento orario del dossier 14 §2.4, il giorno della settimana e la situazione del §2.7, tutti STIMA. Tipi diversi nella RDT (`mondo.bin`, genere col 16, dal poligono del confine).
- **Mezzi fermi** (`mezzi_fermi` in `tools/mondo/genera.py`): trattori, aerei sui piazzali secondo l'uso del catalogo, mezzi nelle basi. STIMA di tipo.
- **Danni:** `colpo_mondo` colpisce anche chi passa; relitti che restano, conteggio dei civili. Non passano alla sortita dopo.
- **Rigenerare `mondo.bin` sposta i numeri dei corpi:** i danni di una partita salvata con la 0.38–0.40 finiscono su corpi diversi.
- **Non ancora:** mezzi di soccorso, code, deviazioni per un ponte rotto, traffico militare fuori dalle colonne. I voli civili vengono col nodo 48.

### Colonne che guardano, manopole e il resto del tempo (nodo 40, 0.40.0)

- **Colonne** (`DifesaAerea::osserva_colonne`): Andrews dalla testa di ogni colonna NATO, un terzo del β e 60 s in più sull'allerta. STIMA.
- **Manopole** (`luci_nav_`, `luci_formazione_`, `uv_`): col clic sul pannello LUCI. Le luci di bordo si vedono da terra di notte; l'ultravioletto spento nasconde gli strumenti, alto costa all'occhio.
- **Pioggia** (`snr_nella_pioggia`): l'eco di volume del dossier 06 §3.1, oltre all'attenuazione; lavorazione Doppler da 20 a 30 dB e cella di risoluzione: STIMA.
- **Grandine**: nei nuclei da 53 dBZ, sotto i due terzi della cima, un colpo al rivestimento ogni mezzo minuto. STIMA.
- **Appannamento** (`vetro_appannato`, dossier 07 §7.5): la pelle insegue l'aria con 90 s, e se è sotto la rugiada il vetro si bagna. Toglie luce anche alla torretta. STIMA.
- **Ghiaccio:** toglie spinta (`Aereo::fattore_spinta`) e ritarda l'anemometro (`pitot_ghiacciato`). STIMA.
- **Avionica:** controllata. La pagina STAT, poi AVI, mostra già tutti gli apparati con stato e interruttore, e le schegge li colpiscono: aggiunto il radar meteo col nodo 39. Niente da rifare.
- **Dossier 06 §6.1:** corretto il calcolo del caso da 20 kW: ~1070 e ~60 km invece di ~700 e ~40.

### Vento, celle, ghiaccio, scie e radar meteo (nodo 39, 0.39.0)

- **Vento** (`StatoMeteo::vento_a`, `Aereo::vento`): lo stato dell'aereo resta rispetto all'aria e la posizione ci aggiunge il vento, che cresce con la quota. Il SAU guarda la rotta sul terreno. Il cielo `tavola5` di «Porta aperta» ha `vento_medio = false`: su quell'aria è tarato il consenso allo sgancio, che il vento non lo sa, e l'impronta del pilota resta `5ADB2C01DDD0865A`. Nelle altre missioni il vento c'è. Dalla 0.76 anche in «Porta aperta» (nodo 76, `vento_dal_076`).
- **Celle** (`CellaMeteo`, `Meteo::aggiungi_celle`): dalla fine del regime e dalla stagione, col seme dell'ora. Turbolenza, pioggia, ostacolo per la vista, cumulonembo disegnato, lampi. Riflettività con Marshall-Palmer.
- **Ghiaccio** (`volo_tempo.cpp`): dossier 07 §3.6, col riscaldamento cinetico; solo resistenza.
- **Scie** (`scia_si_forma`): Schmidt-Appleman con le formule del dossier 07 §4.1, provate sulla sua tabella. Da terra si vedono col modello di Andrews (`DifesaAerea::scia`).
- **Pioggia sui radar** (`CampoPioggia`): ITU-R P.838 nel bilancio dei radar nemici.
- **Foschia sul laser** (`estinzione_laser_km`): legge di Kim, soglia del 2% STIMA.
- **Radar meteo** (`volo_radar_meteo.cpp`, `data/sensori/radar_meteo.toml`, dossier 22): apparato nuovo dell'avionica, che si rompe e ha l'interruttore; pagina MET; emette verso gli ascoltatori con il fascio che spazza. Prove: vede la cella, e la cella dietro resta nell'ombra.
- **Limiti:** le bombe non sentono il vento e il consenso non lo conosce: si sistema col lavoro su carico e sgancio, per il blocco che resta. I valori in dBZ sono stime.

### Il mondo si rompe (nodo 38, 0.38.0)

Lo scoppio di una bomba ora agisce anche su abitati, oggetti e basi (`VoloProva::colpo_mondo`, `app/danni_mondo.*`, `data/danni/corpi.toml`, manuale §12.1.5). La bomba resta quella di prima: traiettoria, guida e punto d'impatto non sono stati toccati.

- **Pressione:** Kingery-Bulmash nella forma di Swisdak (`sovrappressione_kpa`, dossier 16 §2.4), provata sulla tabella del dossier. Conta la carica della testata, 159 kg di TNT per la KAB-500L.
- **Classe:** dal nome, dalla categoria, dalla densità (massa su volume), dalla massa e dalla forma del corpo: muratura, cemento armato, leggero, snello, rinforzato, massiccio, piatto, mezzi, aerei. Le soglie della muratura vengono dalle distanze di Jarrett (dossier 16 §2.6); le altre dal dossier 16 §2.6 e §5.1 o da stima.
- **Volume:** il raggio della sfera con lo stesso volume dice quanta parte del corpo la bomba raggiunge. Una casa viene giù tutta, un grattacielo perde un angolo, una diga o un cumulo non si muovono. I colpi si sommano. Tralicci e antenne cadono interi.
- **Massa:** dice quanto viene giù, e quanto a lungo brucia ciò che crolla.
- **Conseguenze:** stati lieve, grave, crollato; polvere e fuochi per i dodici più pesanti di ogni colpo; quel che è crollato non si urta più, ma il Relyef lo vede ancora; il conto di civili e siti protetti nel registro; gli edifici restano rotti fra le sortite (`StatoTeatro::corpi`, sul nastro), perché in guerra non li ricostruisce nessuno.
- **Voto** (`Missione::penalita_civili`, correzione 0.38.1, scelta dell'utente): i danni civili e ai siti protetti di questo volo tolgono da 1 a 3 punti, senza scendere sotto 1, e il comandante lo scrive nel debriefing. Soglie: PROPOSTA DI GIOCO, manuale §12.5.
- **Non ancora:** laser e torretta attraversano gli edifici: sono della guida, e il blocco sul carico resta. Il resto dei limiti di allora è stato tolto dai nodi 42 e 43.

### Il mondo di tutto il teatro (nodo 37, 0.37.0)

Tutti i 360 × 367 km sono popolati (`tools/mondo/genera.py`, `data/mondo/`, `grafica/popolamento.*`, manuale §12.1.5). Il motore disegna a blocchi, e le case delle città le genera quando servono con un seme per cella.

- **Celle abitate:** 1.179.100, dal suolo del terreno e dalle classi CORINE 1990, con la direzione della strada vicina. Le ricette per classe sono in `data/mondo/ricette.toml`.
- **Oggetti:** circa 340.000 punti: case dei paesi fuori da CORINE, fattorie, chiese, castelli, ciminiere, stazioni e altro da OSM; 20.291 tralicci lungo le linee a 220 e 380 kV; 59.193 elementi del confine interno; le basi (`tools/mondo/militare.json`); 126 oggetti con nome e posizione (`tools/mondo/singoli.json`).
- **Strade:** autostrade, statali e ferrovie filtrate al 1986 e secondarie di OSM come sono oggi, sul terreno.
- **Ostacoli:** 46.000 circa, tutto ciò che è alto 25 m o più (`data/mondo/ostacoli.bin`), con una griglia in `Luoghi`. Ci si sbatte contro, e il Relyef li vede. L'impronta del pilota è rimasta `5ADB2C01DDD0865A`.
- **Dettaglio:** quattro livelli scelti dai pixel che l'oggetto copre, con un tetto per fotogramma: modello pieno, le 36 facce più grandi, una scatola col tetto (o le 12 più grandi, se il modello non riempie il suo ingombro), macchiolina. Sopra una città costa 12–17 ms in più a fotogramma: a Fulda da circa 28 a 40 ms, a Francoforte da circa 23 a 40 ms, cockpit compreso, su 60 fotogrammi di un solo volo e con la macchina carica. Le facce di spalle dei modelli chiusi non si disegnano più (`Modello::chiuso`).
- **Non ancora:** niente traffico, niente mezzi in giro; i danni sono arrivati col nodo 38. Le case hanno 4–5 edifici per ettaro contro gli 8–20 veri, per il costo di disegno. Lato RDT stessi modelli di case: i dossier non hanno i tipi edilizi della RDT. I modelli dei ponti e dei viadotti hanno lunghezza fissa.

### Ogni corpo ha massa e volume (nodo 37, 0.37.0)

I 1200 modelli di `data/modelli` hanno il blocco `[corpo]` (`tools/modelli/corpi.py`, `tools/modelli/masse/`, `Modello::massa_kg` e `volume_m3`), per il modello di danno che verrà: per ora nessuna scena li usa, e la simulazione non cambia.

- **Volume:** dalla geometria, somma dei solidi e divisione per materiale. Dove i solidi si compenetrano conta due volte; dove un pezzo è disegnato ad aste il volume è solo quello delle aste. Il materiale è quello del disegno, non sempre la sostanza: `crema` può essere un muro o un serbatoio.
- **Massa:** 399 da una fonte, 801 stimate, e il blocco dice quale. Velivoli a vuoto con la massima al decollo a parte; navi al dislocamento, sottomarini in superficie; mezzi in ordine di marcia; edifici dalla densità apparente per classe costruttiva, tarata dove si poteva (Eurotower, Rheinturm, Heidelstein). Una prova controlla che nessun modello ne sia privo.
- **Limiti:** un modello che rappresenta più tipi ha la massa del tipo principale. Serbatoi e silos sono a vuoto. Piattaforme, dighe e gallerie comprendono parti che il modello non mostra o il massiccio attorno. I 164 complessi sommano per materiale: valgono come ordine di grandezza.

### Strutture, edifici e mezzi da lavoro uno per uno (correzione 0.36.5)

Il censimento riuniva più cose in una riga. Ora ci sono 496 voci in più, con un modello proprio: 240 strutture civili (139 in Europa centrale, 101 negli altri teatri), 114 militari NATO e Iran, 63 di URSS, RDT e Patto, 24 neutrali, 55 mezzi da lavoro civili e militari. In tutto 1151 voci, 1111 file in `data/modelli/unita`, 142.503 facce. Le voci composte restano e raffigurano il sito intero.

- **Misure:** 158 voci hanno una fonte, 338 sono stimate (`stima` nel record). Spesso la fonte dice che la cosa esiste e dà solo alcune misure: il record dice quali.
- **Disegno:** `tools/stile/raster3d.py` saltava i triangoli con un ingombro fra 257 e 512 pixel, e nei fogli sparivano i corpi degli oggetti grandi. Corretto; fogli e tavole dei modelli rigenerati. I fogli oltre le 90 voci si dividono in pagine.
- **Colore:** nuovo materiale `arancio`, per spazzaneve, spargisale, compattatore, sghiacciatore e per le voci 507 e 516, come dice il dossier 19.
- **Il motore non li mette ancora nel teatro:** una prova li carica tutti, ma nessuna scena li usa.

### Sportello sulla pelle, punti da trascinare e legenda (correzione 0.36.4)

- **Sportello del cannone:** era sospeso a 1,01 m dalla pelle, perché la superficie era misurata sul file centrato e il pezzo scritto nelle coordinate del generatore: ora è a 1,8 cm. Aperto girava verso l'interno e spariva nella fusoliera: ora l'asse è invertito e si apre verso fuori. La prova misura la distanza dalla pelle senza contare il foro, che si muove con lo sportello, e controlla il verso.
- **Punti di rotta trascinabili** (`ClicSchermo::Tipo::trascina` e `rilascia`, `trascina_piano`, `rilascia_piano`): col sinistro tenuto, sulla carta del briefing, su `F3` e sulla pagina PIAN. Sono sul nastro. Il clic da solo fa quello di prima.
- **Briefing:** la legenda di `F3` è sempre sul cartoncino, con lo stesso codice (`disegna_legenda_carta`). Il tasto ora si chiama FILTRI. La foto è più piccola, e un clic la ingrandisce. Corretta la scritta del meteo che si sovrapponeva a quella del reticolo: col tempo del teatro la previsione sta ora nel punto Meteo dell'ordine. Nel cartoncino i simboli hanno un passo di 13 pixel e non si toccano più con le scritte; «PERCORSO SAU» è più corta perché usciva dal bordo.

### Le 655 unità del censimento (correzione 0.36.4)

Tutte le voci del censimento (nemiche, alleate, civili, neutrali) hanno un modello: 615 file nuovi in `data/modelli/unita` e 40 voci che usano un modello che c'era già; 71.910 facce in tutto. I fogli sono in `tavole/unita`, uno per categoria e genere (22). Generatori, forme e misure: `tools/modelli/unita/`.

- **Misure:** 263 voci dai dossier, 228 da pagine lette in rete, 124 stimate (i record lo dichiarano in `stima`). Confidenza: A 22, M 365, B 228; le altre 40 sono i modelli esistenti.
- **Sono raffigurazioni parametriche per famiglia,** non modelli da disegni: misure d'ingombro giuste per quanto documentate, dettagli solo dove la voce li chiede. Più voci possono coprire altri tipi (`rappresenta`).
- **Il motore non li mette ancora nel teatro:** una prova li carica tutti, ma nessuna scena li usa. Popolare il teatro è un lavoro a parte.

### Cannone, blocchi BKF e munizioni (correzione 0.36.3)

Modelli di GSh-301, blocco BKF (misure stimate dal KMGU-2), ZAB-250-200, SAB-250-200 e FOTAB-100-80; tavola delle cartucce in `tavole/modelli/munizioni_30x165.png`. FOTAB-250 e AGITAB-500-300 restano fuori: si trovano solo le masse. Raffigurazioni: il cannone non spara.

### I modelli di tutto il lotto (correzione 0.36.2)

`tools/modelli/armi_modelli.py` copre ora il lotto del dossier 21 §10.1 dove ci sono le misure: FAB-100 e FAB-1500, frenate, antipista, incendiarie, ODAB-500P, bombe guidate, missili aria-terra e aria-aria. Una prova carica tutti i modelli e controlla che stiano nella loro baia. Più armi condividono un guscio: FAB-500T con la M-62, FAB-500Sh e ShL con la ShN, OFAB-250ShL con la ShN, le ZB-500 fra loro, Kh-23 con la Kh-23M, KAB-1500L-F e -Pr con la KAB-1500L. Fuori per mancanza di misure: ZAB-250-200, SAB-250-200, FOTAB, AGITAB; fuori per ora: blocchi BKF e GSh-301. Sono raffigurazioni: forme stimate, nessuna arma nuova usabile.

### Serbatoio, modelli delle armi e sportello (correzione 0.36.1)

- **Sportello del cannone** (`sportello_modo_`, `sportello_`, configurazione `sportello_cannone`, bit `B_SPORTELLO`): selettore CHIUSO, AUTO, APERTO sul pannello ARMAMENTO e col tasto `U`; è sul nastro perché la firma decide la scoperta. Sulla spalla sinistra, volata a 7,5 m dal muso, sopra e dietro il bordo della presa: firma ×4 di fronte e da sopra. Modello con la sua parte mobile e il foro. **Il tiro non c'è:** AUTO per ora resta chiuso.
- **Modelli** (`tools/modelli/armi_modelli.py`): 8 bombe, 3 cassette, il serbatoio di baia. Sono raffigurazioni, non armi usabili. **Baie** a 1,6 m in modello e dossier, centri a ±0,85 m.
- **Serbatoio di baia:** scelta di progetto, nei dossier 03 e 21 e nella visione. Non è ancora nel motore: arriverà col carico.

### Il tempo e gli occhi (nodo 36, 0.36.0)

I limiti lasciati dal nodo 35. Provato con le prove automatiche e con immagini da banco; impronta del pilota invariata. **Nessuna missione col tempo vero è stata volata per intero.**

- **Meteo** (`meteo.hpp`, `meteo.cpp`, `data/scenari/meteo.toml`): regimi a successione deterministica sull'anno, dal seme del file; stato funzione solo di giorno e ora. `usa_meteo`: vuoto il generatore, un nome il regime fisso. Senza scena il volo resta su `tavola5`, come «Porta aperta». Riscontro su un anno: basse 50% (ERA5 47%), sereno 9% (15%), pioggia 21% (15%), nebbia 6% (7%): sereno e pioggia restano fuori. Taratura solo sulle durate; i mesi diversi da ottobre non sono tarati.
- **Nubi** (`StratoNube`, `disegna_nubi`): rumore fisso a quantili, così la frazione coperta è la copertura. Chi simula e chi disegna leggono lo stesso campo. Scrivono nello z-buffer e coprono stelle, terreno e modelli. Costo misurato: 9–14 ms a fotogramma, come col sereno.
- **Sulla simulazione** (`nube_fra`, `nube_mira_`): nube sulla mira = memoria, nessuna macchia, niente nome. Luce, visibilità e bilancio termico (`Clima::copertura`) dallo stato. **Non toccati:** balistica e guida delle armi; il vento non entra lì.
- **Vista** (`DifesaAerea::osserva`): Andrews con la soglia di contrasto del dossier 07 §5.3, una volta al secondo, per batteria. Dà allerta e punto come i due ascoltatori (`avvistato_`). Nel volo del pilota arriva alle 11:23:03, dopo i radar: per questo l'impronta non si muove.
- **Tubo del BL** (`bruciature_`, `abbaglio_fine_s_`): solo immagine, calcolata nel disegno. **Polarità** (`ir_nero_caldo_`). **Manopola ROSSA** (`luce_rossa_`, `comando_sotto`): col clic è sul nastro, con `J` no.

**Da sapere.** Il generatore non è stato scelto per dare un bel 17 ottobre: il seme è quello del file, e quel giorno viene sereno. Il tempo rende più difficili le altre cinque missioni in modo non provato da nessun volo.

### La notte, seconda parte (nodo 35, 0.35.0)

Sei cose lasciate aperte dal nodo 34. Provato con le prove automatiche (228, tutte passate; impronta del pilota invariata) e con immagini prese da un banco. **Nessuna missione notturna volata per intero.**

- **Il cielo in volo** (`aggiorna_cielo`, `passo_notte`): si ricalcola ogni 10 s di simulazione, nel passo e non nel disegno, perché la luce decide il contrasto della torretta: il nastro lo rifà uguale. Di giorno, sopra i 50 lux, il fattore del canale resta 1 e l'impronta non si muove.
- **La taratura** (`livello_per_lux`, `[taratura]` in `luce.toml`): la legge di Ward, *A Contrast-Based Scalefactor for Luminance Display*, Graphics Gems IV (1994). Il motore misura la luminanza del terreno per ogni livello dalla palette (`y_livello_`) e inverte: niente più livelli scelti a occhio. Luna piena da 7 a circa 4. Il crepuscolo è limitato dal livello del giorno senza Sole. Il testo del capitolo di Ward non l'ho letto: la formula viene da una sua implementazione citata, e le costanti non sono riscontrate sull'originale.
- **Le ombre** (`ResaTerreno::in_ombra`, `disegna_ombre`): del rilievo per vertice, col raggio verso la sorgente, calcolate quando servono e ricalcolate quando la sorgente si sposta di un quarto di grado; dei modelli a retino, senza scrivere nello z-buffer.
- **Tramonto** (`Illuminazione::rosso`, `sole_disco`, `Palette::mescola`). **Riflessi** (`riflessi_tettuccio`). **Carta di notte e lampada** (`carta_al_buio`, azione `luce_cabina`, gli otto colori `RISERVATI` diventano la rampa rossa; non tocca la simulazione e il nastro non la tiene).
- **Il termico** (`termico.hpp`, `disegna_termico`, `contrasto_termico`, `[termico]`): il bilancio del dossier 07 §6.2, quattro giorni a passi di un minuto per sette materiali. Contro la tavola §6.6 sta entro 1–3 K, col crossover corazza/erba alle 06:40 invece delle 06:20. La scena si ridisegna con la temperatura al posto dell'indice (`ResaTermica`), poi 96 × 64. Il canale ha il suo bit nel nastro (`B_CANALE`): i nastri vecchi si leggono ancora.
- **Il riconoscimento** (`portata_riconosce`): TV come prima di giorno, BL coi moltiplicatori del dossier 07 §5.4, IR coi criteri di Johnson.
- **I bengala** (`allarme_bengala`, `lux_a`): il proiettile M485. La luce è fisica nel punto guardato: candele sul quadrato della distanza per il coseno. Estrazione dal numero del passo, solo di notte. Le immagini usano `LuceDinamica`, col livello dato dalla stessa legge.

Trovato con le immagini e corretto: il rosso copriva l'HUD, la legenda della carta restava accesa, il rumore del termico copriva la scena, e bunker e terrapieni risultavano caldi come i generatori. Trovato rileggendo: la scena passa al volo i comandi ripuliti per il nastro, e il tasto della lampada non sarebbe arrivato; ora lo tratta la scena, con una prova.

**Da sapere.** Le temperature valgono a cielo sereno, finché il meteo non c'è. Il pilota di prova non sceglie i canali: l'uso vero di BL e IR in una missione non è provato. La difesa non usa la vista, quindi i bengala aiutano solo noi. La notte più scura rende il volo fuori dalla torretta difficile: va giudicata su uno schermo vero.

### I fari degli altri e il Morse (nodo 33, 0.33.0)

- **Fari loro** (`nemico`, `faro_in_guerra`, `scarto_falso`, `[guerra]` in `fari.toml`): tre radio e il radiofaro di Francoforte, quest'ultimo del 1958/59. Dalla seconda sortita tacciono o mentono, deterministico. STIMA.
- **Morse** (`morse.hpp`, `tono_morse`): fuori dalla simulazione e dall'impronta. **`Audio`** (`piattaforma/audio.*`): il primo suono del gioco, un tono; senza dispositivo tace. Ascoltato dall'utente alla prova: le prove automatiche controllano solo i tempi.
- **Fari riscontrati:** `mil-airfields.de` è parcheggiato (404 e pagina di Sedo): i dati si leggono dall'Internet Archive. Merseburg era sbagliato (398 e 810, un dato del «1970?»: ora 614 e 297), Köthen torna, gli RSBN sono sei. La scheda mostra i sei più vicini.

### I fari e le frequenze (nodo 32, 0.32.0)

- **Fari** (`data/sensori/fari.toml`, `carica_fari`, `Faro`, dossier 02 §6.1.1): dalle pagine della Military Airfield Directory. Non del 1986: ogni voce ha il suo anno. Rivisti col nodo 33 sulle pagine vere. LOM e LMM sull'asse della pista.
- **Sintonia** (`ark_khz_`, `rsbn_canale_`, `radio_campo_`, `faro_ark`, `faro_rsbn`): pagina NAV, RAD. Il FIX da ARK ha due tempi (`PrimoArk`).
- **Correzione:** `azzera_interfaccia` non azzerava pagina AVI e radio dei nodi 29–31: un replay rigiocato poteva divergere.
- **Non ancora:** fari NATO, Morse; provato solo con le prove automatiche.

### Radio, Doppler e bussola (nodo 31, 0.31.0)

- **Radio** (`fari_`, `rsbn_riceve`, `ark_rilevamento`, `pagina_radio`, `fonte_fix_`): fari sugli aeroporti del Patto, che tacciono se cade la torre. ARK passivo, 300 km; RSBN a linea di vista e trasmette (`data/sensori/rsbn.toml`) solo come fonte scelta. Dati del dossier 02 §6.1, il resto STIMA.
- **Doppler** (`doppler`, `data/sensori/doppler.toml`): acceso e sentibile; `nav_a_stima` quando l'inerziale è fuori. Il volo del pilota non cambia.
- **Bussola** e **Relyef**: `bussola_letta`, `bussola_deg`; senza radioaltimetro il Relyef non si accende e si spegne.
- **Non ancora:** elenco vero dei fari del 1986, frequenze; provato solo con le prove automatiche.

### FIX, interruttori e lancette (nodo 30, 0.30.0)

- **FIX** (`fix_navigazione`, tasto 5 di NAV): torretta su una voce della lista, o sorvolo del prossimo punto. `Avionica::correggi`; oltre `correzione_max_km` si rifiuta. La deriva riparte da lì.
- **Interruttori** (`Avionica::interruttore`, `inserito`, pagina AVI, `avi_scelto_`): dallo SPO-15 in giù. `allineamento_perso` è distinto dal guasto: l'inerziale spento o senza corrente deriva, ma in officina non ci va.
- **Radioaltimetro che emette** (`data/sensori/radioaltimetro.toml`, formato del Relyef, `DifesaAerea::radioaltimetro`): potenza e antenna STIMA. Il volo del pilota non cambia.
- **Lancette** (`pitot`, `statica`, `giroscopio`, `accelerometro`; `velocita_letta` e simili; `kpp_becc_deg`): da sane restituiscono il vero, esatto. Le stesse prese per HUD e SAU.
- **Non ancora:** RSBN e ARK; provato solo con le prove automatiche.

### L'avionica come sistema (nodo 29, 0.29.0)

- **`Avionica`** (`avionica.*`, `[avionica]` in `data/danni/prizrak.toml`): generatori, bus, batteria e nove apparati, sano → a tratti → spento (dossier 16 §4.2). Estrazione propria: un colpo di scheggia non cambia i danni di `SistemiAereo`. Impronta 0 finché è integra.
- **Effetti** (`effetti_avionica`, `funziona`): SAU e Relyef si spengono, HUD e MFD vuoti, niente indice né asservimento senza calcolatore, ago RV a zero. `errore_nav_*` entra in CART, `F3`, HUD e `sau_rotta`. Senza batteria, cloche ferma.
- **Pagina** `pagina_avionica`, tasto 7 di STAT. **Officina:** `avionica_h` in `riparazioni.toml`.
- **Sospeso:** carico di missione e cannone sono in uno stash git: una risposta sul codice di sgancio e guida è stata bloccata da un filtro di sicurezza. La 0.29.0 ha ancora le sole KAB-500L.
- **Non ancora:** riallineamento dell'inerziale su un punto noto; apparati spegnibili a mano; provato solo con le prove automatiche.

### Il teatro risponde (nodo 28, 0.28.0)

- **Ora e Sole** (`sole.hpp`, `DatiMissione::quando`, `imposta_sole`, `StatoTeatro::orologio_h`): formule di Spencer; l'ordine si riscrive coi segnaposto (`righe_modello`). Senza notte si parte col Sole a 10° o più: `chiudi_sortita` fa passare il tempo. Il Sole della scena ora è vero anche per le missioni fuori guerra: prima era fisso a 205° e 30° (tavola 5).
- **Flotta** (`StatoTeatro::Macchina`, `macchina_pronta`, `SistemiAereo::imposta_sigma_residua`): 4 macchine; persa, in officina o col rappezzo. Finite, la scheda si ferma.
- **Rete** (`tools/carta/rete_elettrica.py`, `data/carta/rete_elettrica.toml`, `Luoghi::nodi_rete`, `aggiorna_rete`): grafo con 140 sottostazioni e 196 linee da OSM, senza legami RFT-RDT. Ogni sottostazione è una voce del catalogo con pianta. Sostituisce la regola di distanza del nodo 27.
- **Squadre e ricambi** (`StatoTeatro::avanza`, `gruppo_ricambi`, `squadre_vive_`): lavoro a passi di 15 minuti, in ordine di urgenza. `ripara_h` ora è lavoro, non attesa. La scheda stima i tempi su una copia dello stato.
- **Ponti** (`ponti_sulle_colonne` in `tools/luoghi/costruisci.py`, `Colonne::blocca`, `bloccata`, `ore_perse`): incrocio fra strade delle colonne e fiumi grandi, 9 voci.
- **Batterie** (`posto_piano`, `Spostamento`, `scarto_noto`, `scarto_radar_`, `centri_catalogo`): si spostano in `chiudi_sortita`; `DifesaAerea` riceve gli spostamenti, carta, `F3` e lista sottraggono quel che l'intelligence non sa.
- **Dati:** tutto STIMA, in `data/danni/riparazioni.toml`. Stessa versione o `teatro.txt` si ignora.
- **Non ancora:** luci e notte; provato solo con le prove automatiche.

### Le strutture si rompono (nodo 27, 0.27.0)

- **Danni** (`colpo_strutture`, `genere_struttura`, `luoghi_vivi_`, `data/danni/strutture.toml`): ogni volo ha la sua copia delle istanze del catalogo, con un relitto a testa; `Luoghi::proprieta` dice modello e voce. Generi: edificio (Jarrett, dossier 16 §2.6), leggero, serbatoio, rinforzato (dossier 15 §3.2), torre; reattori e piste non si rompono. **Tutto STIMA.** Le conseguenze sono nel punto «Stato del teatro» qui sotto.
- **Lauda** (`centro_mcc`, `bunker_mcc`, `antenna_ponte`): cinque elementi nel mondo; via il bunker o tutte le antenne il centro si spegne (`centro_.attivo`). Posizione: la città, pianta STIMA.
- **Missioni:** Lauda; Waldheide ora chiede un ricovero (`luogo`, `strutture`), col punto B sul ricovero sud.
- **Stato del teatro** (`stato_teatro.*`, `chiudi_sortita`, `applica_stato`, `data/danni/riparazioni.toml`): solo dalla scheda degli ordini (`ordini_` non vuoto), quindi prove e pilota partono da un teatro intatto. Perdite con ora e tempo di riparazione, ritardi delle colonne, ore di guerra. Si salva in `replay/teatro.txt`, con la versione in testa: gli indici del catalogo valgono solo per quella. Sta nel nastro (`testa.stato`, magia `PRZRPLY3`): i vecchi nastri si rifiutano. `ScenaMissione::imposta_stato` lo applica; il replay non lo aggiorna perché non ha `ordini_`.
- **Conseguenze:** `DifesaAerea::segna_distrutto` (da `metti_fuori_uso`, lo stesso del colpo), `Colonne::segna_distrutto`, `ferma`, `ritarda`, `imposta_ritardo`, `testa`. Obiettivi: `Missione` e `strutture_fuori_uso` non contano quel che era già nello stato; `aggiorna_ordini` blocca gli ordini già fatti.
- **Rete, depositi, fumo:** `aggiorna_rete`, `citta_al_buio` (la sala macchine, raggio 40 km: gancio per la notte); `depositi_fuori_uso`, `senza_carburante`; `fuochi_` chiama `Effetti::colonna` ogni 2 s entro 40 km, solo a vista. Allarme: `colpo` su un elemento apre `in_allerta` per tutte le batterie (`allerta_ritardo_s_`, `allerta_durata_s_`); il ritardo non è solo coerenza: senza, il pilota di prova cade subito dopo la prima bomba.
- **Impronta del pilota:** da `6629B53109D248BE` a `5ADB2C01DDD0865A`, stessi 25.479 passi ed esito: il suo calcolo passa da tutti gli elementi della difesa, e ce ne sono cinque in più. Il volo è lo stesso; i nastri vecchi non tornano.
- **Non ancora:** non provato a mano.

### La scelta della missione (nodo 26, 0.26.0)

- **Scheda degli ordini** (`Fase::scelta`, `apri_scelta`, `scegli_ordine`, `prepara_missione`): legge `data/missioni/*.toml`, in ordine di numero; solo l'avvio interattivo la apre: le prove e `--istantanea-debriefing` restano su Porta aperta, impronta invariata.
- **Obiettivi** (`DatiMissione`): `posto` (un altro sito), `colonna` con `mezzi`, `[obiettivi.punto]` con raggio. `nome_primari` per il debriefing, `carta` per il titolo, `sommario`, `difficolta`.
- **Quattro missioni:** Cintura nord, Occhio spento, Colonna di Hersfeld, Waldheide, tutte con `altri_siti`. **Proposta di gioco.**
- **`PilotaProva`:** bersaglio anche una colonna (la tiene a vista) o il punto B. **Misurato**, sulle quote 60–800 m, una sola tattica: vedi manuale §12.1.1. Voto pieno solo Occhio spento, a 300 m.
- **Difetti trovati:** la tabella del camion restava al 10% a qualunque distanza (`mezzi.toml`); il TPS-43E non aveva danni (`sito_ihawk.toml`).
- **Non ancora:** SAM sovietici e RDT vivi: aspettano gli aerei NATO. Non provato a mano.

### Il centro di controllo (nodo 25, 0.25.0)

- **Centro** (`DifesaAerea::Centro`, `aggiorna_centro`, `[centro]` dello scenario): MCC di Lauda (dossier 04 §4.1 [M]). PAR, CWAR e TPS-43E riportano: sa dopo 20 s, ordina alla più vicina a tiro con 30 s di ritardo (valori medi della STIMA del dossier 04 §6.4), dimentica dopo 30 s senza tracce. Il punto ESM arriva a lui, senza altro ritardo. Le batterie senza ordine rinunciano, salvo autodifesa entro 15 km (STIMA) o un missile da guidare. Non è un oggetto nel mondo e non si colpisce ancora.
- **L'impronta del pilota cambia:** da `94BFBC936D9BF817` a `6629B53109D248BE`, stessi 25.479 passi, esito parziale, voto 3: l'ordine arriva alla batteria della missione. I nastri vecchi divergono.
- **Misurato col teatro acceso (`altri_siti`):** il pilota di prova cade a 228–230 s, a 200, 120, 80 e 60 m, con 4 missili lanciati invece di 5–7; col rientro spostato lontano da Schweinfurt a 212 s, a 200 e 100 m. Una sola tattica, quella del pilota: non dice che è impossibile. **In «Porta aperta» resta spento:** missioni apposta col prossimo nodo.
- **Vista divina:** il pannello scrive che cosa sa il centro.

### Le colonne in marcia (nodo 24, 0.24.0)

- **Colonne** (`colonne.*`, `tools/mezzi/colonne.py`, `data/scenari/colonne_fulda.toml`): otto, 114 mezzi. La posizione è una legge del tempo lungo la strada, finché una bomba entro 400 m non le ferma ai lati (12 m, STIMA). Percorsi col cammino minimo sulla rete OSM intera (autostrade, statali, secondarie), 21–78 km. **Destinazioni, composizione e orari: PROPOSTA DI GIOCO.**
- **`impronta()` vale 0 finché nessuna è colpita:** non entrano nella simulazione del volo, quindi l'impronta del pilota resta `94BFBC936D9BF817`.
- **Modelli:** `carro_m1`, `carro_t72`, `cingolato_m2`, `cingolato_m113`, `cingolato_bmp`, `camion_ural`, misure dei dossier 12 e 13, forme STIMA. **Danni** (`data/danni/mezzi.toml`): tutto STIMA.
- **Inseguimento:** `prova_punto` guarda anche i mezzi; `aggiorna_inseguimento` porta il punto col mezzo; `simula_sgancio` lo fa avanzare alla sua velocità; contrasto 0,5 su strada; soglia del consenso 15 m invece di 5, perché la previsione stima la bomba indietro di 10–15 m sulla macchia in moto. **Misurato:** 108 prove da 1500 a 3500 m e da 7 a 12 km, punto preso 60 volte (oltre i 10 km il contrasto non basta), 60 sganci sul primo consenso: 58 mezzi fuori uso, entro 5 m, mediana 2,4 m; 2 oltre 20 m, peggiore 47 m. Quei 2 non li ho indagati: forse una svolta della strada. La previsione sbaglia per eccesso, quindi con cautela.
- **Lista e carte:** una voce per colonna, FILTRO_COLONNE, dov'era al briefing: la lista non si aggiorna. Bandierina e freccia (`disegna_colonne`) su briefing e `F3`. Statali su `FoglioCarta`, in `data/carta/rete.toml`.
- **HUD** (`alone_`): bordo uguale ovunque, richiesta dell'utente.
- **Correzioni dai controlli della sessione dei post:**
  - **Prima luce di SGANCIO** (`CONSENSO_MARGINE_M`, `arretra_m`): vale se va bene anche premendo 200 m prima. Sonda `primo.cpp`, 144 sganci per modo alla prima luce, area, 12 punti: laser col tasto, laser dopo, T−12: da 55, 45, 18 falsi (fino a 308 m) a 12, 12, 12 (fino a 17 m), tutti sul punto (−35000, 22000), terreno uniforme, deriva dell'area. Impronta invariata.
  - **Lauda:** `laser_fino` conta il calore mentre le baie si aprono.
  - **Modelli dei siti** (regressione del nodo 21): `pianta` di nuovo nel catalogo, e `istanze_luoghi` la toglie da accesi.
  - **Autostrade:** filtro del 1986 rifatto, dossier 20 §5. **Font:** `ª` in tutti. **Matita sulla `F3`:** bordo e numero. **HUD:** memoria che si conta; `SGANCIO` più in basso. **Manuale:** §7.3.1, §7.3.2.
  - Griglie del manuale rimisurate dalla sessione dei post su v0.21.0: identiche. Dopo il margine ho rifatto solo la griglia col SUO: da 800 a 3000 m 38, 358, 344, 344, 351 consensi caduti, peggiore 0,9 m. Le altre no: il margine può solo togliere consensi al bordo corto, quindi i loro conteggi possono essere un po' più alti del vero.
- **Non ancora:** chi spara dalle colonne (Stinger, Gepard, 12,7 mm), reazioni oltre il fermarsi, il traffico civile, esito della missione.

### Il targeting vero (nodo 23, 0.23.0)

- **Inseguimento** (`Insegue`, `prova_punto`, `aggiorna_inseguimento`, `corregge_punto`, `volo_bersagli.cpp`): area poi punto, due tocchi sganciano. Il punto cerca l'istanza vera più vicina nella finestra di `0,1 × campo × distanza`, vuole 6 righe su 400 e contrasto `C0(suolo) × exp(−3,912 d / 45 km)` ≥ 0,2 (dossier 02 §1.2; il resto è STIMA). Si calcola dal suolo, non dall'immagine. L'area scivola se `trama_a` è sotto 0,1, al più 0,5 mrad/s. Memoria 8 s (concept 02 §3), poi asservita.
- **Chiude «identificazione senza guardare»:** il nome viene solo dal punto, quindi dall'oggetto trovato, non dal raggio della voce. Le voci senza sito nel mondo non hanno oggetti, quindi nome non ne danno.
- **`punta_torretta_su`** (pilota di prova, misure): `banco_fermo_`, nessun oggetto e memoria che non scade. Per questo l'impronta non cambia: **il pilota non usa l'inseguimento**, che è provato solo dalle prove nuove.
- **Foto** (`pagina_foto`, FOTO): render una volta per voce, in ambra. **Punti segnati** (`segna_punto`, `Annotazione::Genere::punto`): nelle annotazioni, in lista con FILTRO_SEGNATI. **HUD:** rombi sui sei più vicini se c'è un filtro; `bersaglio_*`, `segna_punto` nel nastro, bit 33–36.
- **Bordo dei tratti** (`alone_`): scurisce verso un verde cupo, 45% accanto e 18% in diagonale, uguale dappertutto, per un solo stile (richiesta dell'utente dopo la 0.23.0, dove scuriva solo sul chiaro). Non è la luce vera: è per leggere.
- **Non ancora:** bersagli mobili (servono i mezzi), bersagli finti, fumo, nubi, canali BL e IR, sparizione del bersaglio distrutto dall'oggetto.

### La carta di lavoro (nodo 22, 0.22.0)

- **Fondo** (`ScenaMissione::prepara_foglio`, `foglio_`): ogni pixel riassume le celle che copre, fino a 9 × 9; soglie dell'acqua e degli abitati che salgono da lontano; da ×2 in giù un filtro toglie i pixel isolati; il rilievo è lisciato due volte, perché il GLO-90 comprende le chiome; sfumo a retino da nord-ovest; curve ridotte alla quinta dove sono troppo fitte; quote delle cime. **Si rifà solo se cambiano vista o filtri del fondo:** 30–70 ms a macchina occupata, a teatro intero 47–71; dopo, tutta la schermata 1–1,5 ms. Trascinando a ×1 si sente.
- **Rete** (`tools/carta/rete.py`, `data/carta/rete.toml`, `LineaCarta`): da OpenStreetMap, ODbL. 399 linee di autostrade, 5536 di ferrovie, 332 di fiumi, 737 KB. Il filtro del 1986 è nel programma: linee veloci via, autostrade per numero **a memoria**, A66, A44, A14 tagliate. Dossier 20 §5. Si legge in `Luoghi::carica`; non entra in simulazione.
- **Ritocchi dopo la prima prova:** ferrovie intere da ×2, con la tacca solo al massimo ingrandimento; alone delle scritte più largo.
- **Segni** (`disegna_simbolo`, `traccia_segno`, `Luogo::segno`): dedotti da nome e uso in `tools/luoghi/costruisci.py`, con un alone. Ogni forma ha la sua confidenza nel dossier 20 §3; **molte sono STIMA**. Li usa anche la `F3`.
- **Scritte** (`scrivi_chiaro`, `NomiSullaCarta`): bordo color carta; prima i segni e la rotta occupano il posto, poi i nomi dal più importante, su quattro lati; toponimi e quote se c'è spazio.
- **Legenda e filtri** (`disegna_legenda`, `Filtro`, `filtri_`): 16 righe, clic. Non è salvata fra le sessioni, e non è nel nastro come stato: il clic c'è, ma non tocca il volo.
- **Palette:** `T_PRATO` e seguenti, da 157 a 163, in `palette_carta.pal`.
- **Lo stesso fondo sulla `F3`** (`FoglioCarta`, `foglio_carta.*`): con le tinte più vicine della palette di giorno (`tinte_da`). Foglio con 48 pixel di margine per lato, che scorre: seguendo l'aereo non si rifà a ogni passo.
- **Annotazioni** (`Annotazione`, `VoloProva::annota`, `disegna_annotazioni`, `BOTTONE_MATITA`): croce, cerchio, triangolo, tratto, numerate, nel briefing; visibili anche su `F3`, CART e PIAN. Non entrano in simulazione, né nel nastro come stato: nel replay non ci sono.
- **Fuori da questo nodo:** statali, testo delle annotazioni, annotare in volo (con i punti segnati del prossimo blocco), il fascicolo del bersaglio.

### I siti del teatro e la RDT (nodo 21, 0.21.0)

- **Più batterie** (`DifesaAerea::Batteria`, `catena`, `ElementoSito::batteria`, `posto`): stato, tempi e HPI assegnato sono per batteria; un missile alla volta per batteria; le sezioni restano dentro la batteria. Non si passano bersagli: il centro di controllo non c'è ancora. Il punto dei due ascoltatori vale per la batteria 0.
- **`[[siti_teatro]]`** dello scenario: Wildflecken, Schweinfurt, Kitzingen, Flechtdorf, e il TPS-43E di Mehlingen, in tutto 22 radar contro 5. Si caricano solo con `altri_siti = true` nella missione (`DifesaAerea(…, altri_siti)`, `VoloProva::imposta_altri_siti`). Dörrnwasserlos no, documentata fino al 1985; i Patriot no, mancano dati e modelli. Il nostro lato non spara.
- **`ingaggio_max_m = 60000`** (`[catena_ihawk]`, STIMA): oltre, niente illuminatore e quello assegnato molla. Senza, Flechtdorf illuminava a 140 km.
- **Viste:** i primari, gli scarti e la foto contano solo gli elementi col `posto` vuoto; la carta del briefing si apre sulla missione e ha un anello per batteria; debriefing: i cinque radar più a lungo in traccia; replay: i cinque radar più vicini nel pannello (`radar_nel_pannello`), le strisce solo di chi ha una Pd.
- **Catalogo:** 48 basi, 20 SAM, con la RDT: Distretto militare III e reparti (`F_NVA`), 51ª brigata contraerea e i suoi FRA (`F_LSK`), Seeberg con pianta `s75` e i modelli `rampa_s75`, `cabina_fan_song`. Fazione `patto`, con «RDT» nell'uso. Il lato amico è inerte.
- **Segno meno a fosforo** (`tools/stile/glifi_fosforo.py`; difetto di 0.20.0 segnalato dalla sessione dei post): il font non aveva U+2212, e l'HUD scriveva LUN ?779, E?20.
- **Consenso col SUO** (`simula_sgancio`, `suolo_previsto`; richiesta dell'utente): col SAU sul suolo la previsione vola il profilo del Relyef ogni mezzo secondo, solo terreno, con `sau_k_suolo`, i carichi del regime e la velocità tenuta, e tiene un margine del 5% sulla velocità della torretta. Inoltre `calcola_consenso` nega se la previsione perde la linea di mira: lì smetteva di guidare, mentre la macchia vera cammina con la bomba dietro. **Misurato, consensi, tutti entro 0,9 m:** 800 m 38, 1000 m 364, 1500 m 348, 2000 m 348, 3000 m 353; 300 e 600 m nessuno (prima, a 600 m, 68 falsi su 70, fino a 412 m). Senza il margine, a 800 m, 14 su 66 fino a 26 m; con 0,8 a 1000 m si perdeva il 90% dei consensi. **Livellato senza SUO**, da 600 a 1200 m: 732 consensi, 687 con impatto, 14 oltre 5 m e sono tutti le schegge di un Hawk che bloccano la baia aperta, peggiore 2151 m; gli altri entro 0,84 m. Griglia in cabrata invariata: 288, 0; 288, 5, 80 m; 288, 72, 1229 m. L'impronta del pilota non cambia.
- **Misurato:** con `altri_siti` il pilota di prova è abbattuto dopo il primo sgancio, a qualunque quota provata (60, 80, 120, 200 m): esito FALLITA, voto 1, entro 5 minuti. Senza, il volo è identico al nodo 20: impronta `94BFBC936D9BF817`. **Per questo in «Porta aperta» è spento:** la scelta è dell'utente. Costo del passo col pilota: da 0,049 a 0,059 ms, disegno invariato.

### Targeting e HUD (nodo 20, 0.20.0)

- **Lista** (`volo_bersagli.cpp`, `lista_bersagli`, `pagina_bersagli`, pagina BERS): elementi della difesa e catalogo, senza le città. Errore per confidenza, deterministico per nome, 30, 150 e 500 m al massimo, STIMA.
- **Asservimento** (`asservi_a_scelto`, `asservito_`): la torretta segue il punto della lista, ma `punto_` resta vuoto, quindi niente obiettivo e niente consenso. Il brandeggio lo interrompe.
- **Identificazione** (`aggiorna_identificazione`, due volte al secondo): la voce più piccola il cui raggio contiene il punto agganciato, se la distanza è sotto `6 km × dimensione / 2,5 m / campo in gradi`, massimo 45 km. Grandezze e raggi sono STIME. Controlla la lista, non l'immagine: non c'è un modello di contrasto, né la scoperta in più stadi del concept. Di notte vale come di giorno, finché non c'è il volo notturno.
- **Tempi:** disegno medio 12,1 ms contro 12,0 della 0.19.0, a macchina scarica: l'alone non costa in modo misurabile.
- **HUD** (`disegna_hud`): strato a parte, poi sopra il mondo con l'alone: per ogni colore della palette il più vicino alla sua mescolanza col verde, 30% accanto al tratto, 10% in diagonale, tabella calcolata una volta. Font a fosforo; cerchio per il vettore velocità, W per l'asse, denti sulla scala di beccheggio, arco di inclinazione, riquadro agli angoli col nome, tacche per l'aggancio. **Non controllato:** a schermo su un monitor vero e di notte.

### Il catalogo dei luoghi, secondo lotto: basi, radar, SAM (nodo 19, 0.19.0)

- **Torretta libera** (`comando_aggancio`, `stabilizza_torretta`; segnalato provando a mano): lasciato il comando non si aggancia più da sola al terreno, cosa che la faceva girare fino al limite mentre l'aereo avanzava. Resta ferma rispetto all'aereo. Aggancio esplicito: `F4`, `Keypad 5`, INS sulla pagina TV, A sul gamepad; nastro col bit `B_AGGANCIO`, a 64 bit. I nastri vecchi non si rifanno uguali: lì la torretta si agganciava da sola.
- **Carte CART e PIAN spostabili** (`sposta_carta`, `centra_carta`, `carta_off_`, `piano_mosso_`; segnalato provando a mano): SPO, le quattro direzioni, FIN, CEN; destro tenuto su entrambe, a ogni scala, dentro il teatro per PIAN.
- **La RDT** (decisione dell'utente del 5/11/2026): il nostro lato comprende sovietici e RDT; non ha ancora voci, le aggiunge il prossimo lotto.

- **Catalogo:** 39 basi e reparti, 9 radar e posti d'ascolto, 13 SAM, con fazione, confidenza e fonte. In tutto 249 voci: 8 a confidenza A, 193 M, 48 B. Fonti nuove: `usarmygermany.com` per le batterie HAWK e Patriot USA, `en.wikipedia` per V Corpo, VII Corpo e 8ª armata della Guardia (ordine di battaglia del 1988, che la pagina stessa avverte essere discusso), `coldwardecoded` come fonte debole.
- **Regola della posizione:** di un reparto noto solo per la sua città non si mette niente nel mondo, solo il simbolo sulla carta. Hanno modelli i siti di cui si conosce il posto, o per cui la STIMA è dichiarata: Point Alpha, Wüschheim, Waldheide, Eichhof, Wildflecken, Wasserkuppe, Brocken, cinque batterie HAWK.
- **Solo forze sovietiche a est, per ora:** in questo lotto la RDT non ha voci. L'esclusione del 30/10/2026 (dossier 13 §3.4) è superata dalla decisione del 5/11/2026 per la RDT; per gli altri alleati resta.
- **Sono inerti:** i radar e i SAM del catalogo non vedono e non sparano. Vivi restano solo la batteria di Reiterswiesen e il TPS-43E della slice.
- **Lacune dichiarate:** coordinate dei Nike tedeschi, dei radar sovietici e delle batterie contraeree sovietiche (i reggimenti stanno nelle loro città); il 1986 preciso di alcune batterie, documentate fino al 1985 o dal 1987.

### Il catalogo dei luoghi, primo lotto (nodo 18, 0.18.0)

- **Catalogo** (`tools/luoghi/`, `data/luoghi/luoghi.toml`; `Luoghi`, `app/luoghi.*`): 100 città, 54 aeroporti, 34 centrali, con fazione, confidenza e fonte. 3 voci a confidenza A, 154 M, 31 B. Ogni aeroporto sta su un poligono CORINE 124 del 1990, salvo Nohra, che è B; le città stanno a meno di 2 km da un abitato CORINE; 5 centrali restano oltre 2,5 km da un'area industriale e sono da rivedere. Tutti e nove i riquadri hanno luoghi.
- **Carte:** F3 e briefing, con nomi secondo la scala e senza sovrapposizioni (`NomiSullaCarta`). Su PIAN e CART non ancora.
- **Nel mondo:** 505 modelli, fra torri, ciminiere, reattori, sale macchine, tratti di pista, torri di controllo e hangar (`tools/modelli/luoghi_modelli.py`). Altezze di Grafenrheinfeld, Biblis, Würgassen e Staudinger dal dossier 19; il resto delle piante è STIMA.
- **Ostacoli:** 111, ciò che supera i 25 m. L'urto è uno schianto (`Luoghi::urta`), e il Relyef li vede (`Luoghi::cima`). **Misurato:** contro Staudinger a 120 m ci si schianta; col Relyef a 200 m si passa a 474 m sul suolo in regolazione dura, 466 in morbida.
- **Nelle impronte:** `impronta_dati` comprende `data/luoghi`, perché gli ostacoli decidono il volo.
- **Pilota di prova:** impronta invariata, `94BFBC936D9BF817`, 25.479 passi: sulla sua rotta non c'è nulla da urtare. 172 prove. Disegno senza differenze misurabili, circa 43 ms a fotogramma contro 43, con la macchina carica.
- **Non c'è ancora:** le popolazioni, le luci di notte, i pennacchi di vapore, il danno alle centrali e il loro ruolo di bersaglio, e le basi come bersagli con i loro elementi: sono i lotti dopo.

### Il teatro 3×3 (nodo 17, 0.17.0)

- **Terreno** (`tools/terreno/`, `data/terreno/fulda/`): 4000 × 4078 celle, 360 × 367 km, stessi centro e cella. Il riquadro di partenza è identico al tag v0.16.0 (la verifica lo confronta cella per cella). `quote.ter` 33 MB e `suolo.ter` 16 MB, in git. Quote da −29 m (miniere a cielo aperto, che nel GLO-90 sono quelle del 2011–2015) a 1138 m (Brocken).
- **Riquadri nuovi vuoti:** niente basi, radar né bersagli; si popolano a lotti.
- **Scene condivise** (`teatro`, `volo_prova.cpp`; `ResaTerreno::Precalcolo`): il terreno e le normali si caricano una volta per cartella di dati. Una scena: 1,4 s la prima, 40 ms le altre. Tutte le prove: 3,6 minuti su una macchina carica.
- **Resa:** i blocchi si scorrono solo entro la portata della foschia, con la stessa immagine. Misurato con la macchina carica (carico 40): 37 ms contro 34 a fotogramma, passo compreso. Memoria 303 MB contro 51.
- **Carta:** sei livelli, da 833 a 26 m per pixel; curve e reticolo vanno con la scala.
- **Impronta** del pilota di prova: `94BFBC936D9BF817`, 25.479 passi, esito parziale, voto 3. Cambia anche se le celle sono identiche, perché l'origine della griglia entra nei calcoli di `quota` con arrotondamenti diversi: una differenza di un passo. **Nastri:** quelli vecchi non si rifanno uguali, e il replay dice che i dati sono diversi.
- **Non c'è ancora:** l'errore della proiezione ai bordi nord e sud, circa 3,5% in est-ovest, resta com'è. I fiumi che entrano da fuori sono sottostimati ai bordi.

### Consenso per simulazione, ippodromo, tenuta sul suolo, pagina danni (nodo 16, 0.16.0)

- **Consenso** (`simula_sgancio`, `calcola_consenso`, `app/volo_hud.cpp`): lo sgancio di adesso simulato con `Balistica::avanza`, sottopasso 1/60 s invece di 1/240, due volte: laser dallo sgancio e a T−12. Cloche lasciata: 1 g, salita che si incurva, velocità che cala. Margini: 2° sul cono del cercatore, T−12 più tardi di 0,25 s, 5 m dal punto, niente sotto 120 m/s. Tiene conto dei 40 s di laser, della torretta, delle baie e della linea di mira radente. In `passo_armi` dieci volte al secondo, e subito se cambia il punto; non è nell'impronta, ma è deterministico perché il pilota legge lo stesso valore allo stesso passo. Sostituisce `torretta_regge()`. La tabella `[finestra]` resta per la barra di ARMA e per i consigli dell'HUD.
- **Perché:** su 4860 sganci veri in cabrata, il consenso a tabella era falso 66 volte su 274 lasciando la cloche, fino a 1,2 km. Una tabella avrebbe dovuto dipendere da velocità, salita, caduta e lato insieme. Ogni margine viene da un buco trovato: il cono da una macchia vista a malapena, i 40 s da consensi a bassa velocità caduti a 4 km, il limite di velocità da consensi sotto i 430 km/h caduti a 2 km.
- **Misurato** (manuale §9.5): volo diritto 2304 consensi, 5 oltre 5 m, peggiore 6,6 m; velocità da 430 a 1030 km/h 3854, 12, 67 m; cabrata lasciando la cloche 288, 5, 80 m; salendo a 45° 288, 0; tornando livellati 288, 72, 1229 m. (Griglie di 0.19–0.20, misurate dalla sessione dei post; dopo il nodo 21 rifatta solo quella in cabrata.) Il difetto AUTO a T−12 che ha trovato la sessione dei post (consensi caduti fino a 432 m) ora dice «attendi» fino a −2300. **Costo:** 0,18 ms in più a passo, punte di 2,1 ms a macchina carica.
- **Torretta** (`LimitiTorretta`): azimut ±35°, i limiti reali della Kaira. Col punto fuori dal brandeggio l'elevazione resta dov'è: prima, con il punto di lato, percorreva tutta la corsa a 15°/s. **Geometria:** il ventre in virata guarda fuori dal cerchio, quindi in cerchio serve almeno cot²(A/2)·v²/g di quota, oltre 30 km a ±35°. **Provati ±90° e tornati indietro:** su 32 voli in ippodromo, ognuno con torrette in parallelo a 35, 45, 60, 75 e 90°, sulla gamba che passa sul punto i secondi per giro sono uguali a tutti i limiti, da 200 a 7000 m (37 s a 300 m, 51 a 1000, 70 a 3000, a 890 km/h); il limite pesa solo col punto di lato alla gamba.
- **Quota in cerchio:** il tasto VER diventa il selettore RAG, QUO, VER, e + e − agiscono su quello.
- **Ippodromo** (`Ippodromo`, `aggiorna_ippodromo`, `volo_rotta.cpp`): CIR gira fra cerchio, ippodromo e spento. Il punto sta a metà della gamba d'andata, sulla rotta che portava a lui. Usa le leggi del modo ROTTA sulle gambe e del cerchio in curva, quindi tiene la quota impostata. Non parte se esce dalla zona. **Misurato:** 600 s, sorvolo a 1 m al primo passaggio e poi a 60–90 m (232 m a 930 km/h), quota entro 6 m, sul punto il 93% del tempo sulla gamba entro 9 km. **Sulle carte:** `tracciato_sau` dà il giro chiuso, o il cerchio, e `disegna_tracciato_sau` lo disegna a tratti contati in pixel su CART, PIAN e F3; PIAN lo fa entrare nella scala. In curva il modo è il cerchio, ma il disegno resta il giro intero. **Misurato:** a raggio 6 km l'aereo sta entro 242 m dal disegno; a raggio 2 km, a 690 km/h, esce di 2,8 km in curva. **Non c'è ancora:** una guardia in volo: il limite è nel controllo all'inserimento, con la velocità di quel momento: accelerando molto dopo, il raggio cresce e il controllo non si rifà.
- **Suolo** (`comando_suolo`, `aggiorna_suolo`, `volo_rotta.cpp`; `Aereo::sau_traiettoria`): il tasto SAU, premuto sulla sua pagina, accende il Relyef e gira fra morbida, dura e spento. Lungo la traiettoria di adesso, anche in curva, prende la salita più ripida che serve per ogni punto del profilo davanti e la passa al SAU al posto della quota. Regole dal dossier 09 §3.3: 200 m in automatico, 100 a direttore (V sull'HUD a SAU spento), cabrata automatica sotto metà del minimo. Il dossier vuole che la cloche non lo scolleghi: scelta dell'utente, lo scollega, lasciando il direttore. **Proposta di gioco:** tiene la velocità di quando si inserisce, finché non si tocca la manetta; il dossier non ha una manetta automatica. **STIME:** portata, angoli, carichi, minimi col vento. **Misurato:** 972 voli sui tre punti più ripidi provati, quattro venti, due regolazioni: mai a terra da sé, tutti gli schianti dalle schegge di un Hawk (controllato rilanciandoli col registro); minima 195 m da 200 in dura, velocità entro il 2,5% in calma e il 7% col vento a 23 m/s.
- **Turbolenza** (`Turbolenza`, `nucleo/volo.hpp`): Dryden MIL-F-8785C dal vento a 6 m della missione, deterministica, solo lineare. u in primo ordine, v e w nella forma del dossier 07 §3.5, con guadagno σ·√τ. **Misurato:** su 400.000 campioni σ entro il 3%. Sopra i 600 m la σ dei 300 m, STIMA, perché la tabella della norma non è nel dossier. Con `w20 = 0` il codice non cambia nulla, nemmeno l'impronta. **Non c'è ancora:** il vento medio, le raffiche di rotazione.
- **Alberi:** nessun lavoro. Le quote GLO-90 sono un modello di superficie con le chiome (dossier 08 §1.1): SAU, radioaltimetro e schianto vedono già la cima del bosco. Li avevo elencati fra i mancanti sbagliando.
- **Chi sente il Relyef** (`DatiRelyef`, `Ascoltatore`, `DifesaAerea::ascolta`; `data/sensori/relyef.toml`, `[[ascolto]]` e `[allerta_esm]` dello scenario): la formula a una via del dossier 06 §6.1, con la linea di vista, una volta al secondo. Identificato, allerta dopo 20 s; due ascoltatori fanno il punto e la batteria punta l'HPI senza scoperta. **Tutto STIMA:** banda, potenza e lobi del Relyef e gli ESM NATO sono lacune dei dossier. **Misurato:** verso ovest, in 336 s da 1000 m 3 missili contro nessuno senza ascoltatori; da 300 e 600 m la batteria cerca e non aggancia; sulla rotta di «Porta aperta» non si sente. **Non c'è ancora:** toglie niente al voto; il Relyef non si guasta.
- **Pagina danni** (`prepara_sagoma`, `pagina_danni`): la pagina STAT parte dalla sagoma, dal modello visto dall'alto, con le zone di motori, idraulica, serbatoi, baie, torretta e rivestimento. Tenue, a retino, piena, lampeggiante. ELE passa all'elenco coi valori. Fosforo solo, perché gli MFD sono monocromatici. Condotti, serbatoi e impianti sono una PROPOSTA di disegno. **Non c'è:** l'avionica, che non è un sistema simulato.
- **Impronta** del pilota di prova: `1C735B63B76A986B`, 25.480 passi, con la turbolenza del vento di 4 m/s di «Porta aperta» (senza vento e a ±35° `5BD5A22BD559F8C5`, 25.481; a ±90° `2044F297814B10BD`: quella l'ho controllata rimettendo ±90° col resto uguale). Esito parziale, voto 3. 170 prove. Provato con prove, sganci veri e istantanee, non ancora a mano.
- **Correzioni alla 0.15.x:** la frase sui nastri era troppo forte: un nastro del pilota 0.15.0 che esce di circa 1 km è fedele sulla 0.15.1, e la sessione dei post non è riuscita a produrne uno che diverga. I nastri vecchi con la 0.16.0 non li ho provati.

### I montanti della calotta (0.15.2)

- **`disegna_calotta`:** i due fili obliqui diventano fasce (`montante`): `NERI + 1`, bordo `SUKHOI + 5` dalla parte della cabina, una striscia riempita e non una linea, per essere simmetrico, 8 px in basso e 3 in alto, calate fino al bordo alto dello schermo. Lo spessore è in pixel, perché il modello ha solo le facce: disegno di gioco, non misura.
- **Tinta del vetro** (`Pennello::tinta`, `disegna_vetro(t, vista, &luce)`): dentro ogni pannello i pixel della matrice di Bayer passano a un livello di luce più basso (davanti 22, di lato 20, dietro 18), con la matrice specchiata sull'asse. Il cielo la tabella di luce non lo tocca: lì si sale di 1, 2 o 3 gradini nella sua rampa. Il primo tentativo, puntini scuri, sporcava cielo e HUD. Solo disegno: impronta invariata. Senza tabella di luce resta il telaio, come nelle prove.
- Provato con prove e istantanee, non ancora a mano.

### I due difetti del bordo e le baie (0.15.1)

- **Suolo oltre il bordo** (`Terreno::allarga`): la griglia caricata ha `MARGINE_CELLE` = 64 celle in più per lato, quasi 6 km: campi, con una rampa dalla quota del bordo al piano `quota_oltre()`, che `quota()` continua oltre. Schianto, radar, bomba e resa usano tutti questo suolo. 64 è un multiplo dei blocchi della resa, che dentro i dati non si spostano. `ovest()`, `est()`, `nord()`, `sud()` restano i bordi dei dati; le carte calcolano l'origine da `x(0)`. Provato: dentro i dati ogni cella è identica a `carica(…, 0)`; 288 inquadrature a 60 m dal suolo oltre il bordo, senza cielo sotto l'orizzonte.
- **SAU e limite** (`verso_rientro`, `aggiorna_rotta_sau`): calcola le due virate a inclinazione piena fino alla prua verso il centro, e quando l'ultima sta per perdere il margine vira da quella parte. Ha spazio di nuovo, riprende. Se per lo stesso punto rientra una seconda volta, annota «TROPPO VICINO AL LIMITE» e passa in quota. **Misurato su 120 piani accettati dal gioco, vicino ai quattro lati:** nessuno oltre il limite, il peggiore a 659 m; prima 33 su 60 fuori, fino a 23 km a manetta piena. A manetta base tutti e 40 finiti. **Limite:** a manetta 0,8 e 1 (oltre 1100 km/h, raggio di virata 13 km) il SAU spesso passa in quota, o gira a lungo senza prendere i punti stretti: resta dentro, ma il piano non si completa. Solo il modo ROTTA è protetto.
- **Baie** (`passo_armi`): lo sgancio a baie chiuse non le richiudeva più, difetto presente dal nodo 5. Il secondo scadeva mentre si aprivano. Lo ha trovato la sessione dei post.
- **La velocità nella finestra** (`DatiArma::Finestra::limiti`, `velocita_m_s = 222`): sotto gli 800 km/h al suolo, con k = v/222, corto·k³, lungo·k², laterale·k; sopra non si allarga. Usata dall'HUD e dalla pagina ARMA. Senza, su 6000 sganci a velocità tenuta 449 consensi su 2776 cadevano oltre 5 m, fino a 6 km (680 km/h: 59 su 470). Gli esponenti vengono da quei dati; **verificati su una griglia nuova:** 9120 sganci, velocità da 240 a 1030 km/h, altre quote, altri scarti, due altri punti: 2760 consensi, il peggiore a 1 m. Griglia normale rifatta: 1992 consensi, il peggiore a 2,8 m. Misure del motore, in volo diritto.
- **Trovato e non corretto:** in cabrata la finestra non è misurata. Il consenso dura 0,35 s a manetta piena, e OLTRE può essere falso: da 500 m, cerchio 2,7 km oltre il bersaglio, la bomba cade a 0,2 m.
- **Impronta** del pilota di prova: `103DE8D784660134`, 25.483 passi, stesso esito e voto; il pilota passa sopra la rampa. 151 prove. Provato con prove e istantanee, non ancora a mano.

### La finestra di SGANCIO sulla bomba vera (nodo 15, 0.15.0)

- **Resistenza indotta della KAB** (`finezza_max = 2`, `Balistica::avanza`, anche in `tools/armi/traiettorie.py`): polare parabolica, Cd = Cd0 + k·Cl². È una **STIMA**: per una bomba senza ali non ci sono dati pubblici. Senza, la guida annullava la gravità gratis e da 1000 m la bomba planava per 8 km.
- **Eiettore nel cerchio** (`passo_armi`): la previsione ora parte dai 1,5 m e dai 6 m/s della bomba vera. **Scoperta:** senza, il cerchio stava circa da 100 a 127 m oltre la bomba, e un ±50 m non poteva essere vero. Ora la bomba cade da 2 a 5 m oltre il cerchio: circa un fotogramma di volo.
- **`[finestra]`** in `kab500l.toml`, `DatiArma::Finestra`, per tempo di caduta: `corto`, `lungo`, `laterale`, `balistico`. **Misure del motore, non dati storici:** 5940 sganci veri in volo diritto, da 1000 a 4800 m sopra il punto (−35000, 22000), lontano dalla difesa, scarti ogni 125 m lungo la rotta e 11 di lato, laser dallo sgancio o a T−12, tenendo ciò che cade entro 5 m in tutti i casi. Sull'HUD vero: 2006 consensi, il peggiore a 2,8 m. Sotto i 14 s i valori sono prudenti. Oltre la griglia (cabrata, altre velocità) non è misurata.
- **`situazione_attacco()`**: tolto `SCARTO_GUIDA_M`. Di lato il corto perde fino al 20%, il lungo cala con 1 − (lato/laterale)²: la prima misura, con la radice e un cerchio sbagliato di 110 m, lasciava consensi caduti a 1,5 km, perché a T−12 il cercatore non vede una macchia troppo di lato. Col laser in raffreddamento, ±`balistico`.
- **`torretta_regge()`**, `Sgancio::torretta`, «TORRETTA NON TIENE: CABRA»: in volo diritto da qui, dentro il brandeggio e sotto i 15°/s negli ultimi 12 s. Sola lettura.
- **Pagina ARMA:** `dmin = portata − lungo(caduta)`, `dmax = portata − corto(caduta)`, invece di ±0,25 km.
- **Pilota di prova** (scelta dell'utente): sgancia al consenso dell'HUD invece che con lo scarto a zero, a 265 m e con scarto +592 m; la bomba cade a 0,1 m, stesso esito e voto. Una prova in `prove_missione.cpp` chiede sgancio sotto i 600 m e su pronto.
- **Limite noto, primo lavoro aperto sull'HUD:** in cabrata `torretta_regge` è prudente, perché suppone che si smetta di tirare: a manetta piena il consenso dura 0,35 s. Il pilota lo coglie perché guarda a ogni passo, un giocatore a mano può non farcela. Sganciando prima, a 229 m su `torretta`, la bomba cade a 1,1 m. Allargarlo chiede sganci veri in cabrata, compreso chi smette di tirare, che oggi non sono misurati.
- **Impronta** del pilota di prova: `F9FD5B531FD129D2`, 25.484 passi (prima della finestra `941CF9FADD46451B`, 25.480; prima della nuova fisica `8C4496D0C03C20DA`, 25.477). Stesso esito e voto. **I nastri vecchi non sono più fedeli:** sono cambiati i dati dell'arma e il volo della bomba. Provato con prove, sganci veri e istantanee, non ancora a mano.

### La carta del teatro, il limite della zona, il quadrante (nodo 14, 0.14.0)

- **`VistaCarta`** (`app/vista_carta.hpp`, senza dipendenze dal volo): un riquadro dello schermo sempre coperto dalla zona dei dati, quattro livelli, il centro limitato e su un multiplo del pixel. La usano `F3` (`carta_`) e il briefing (`vista_briefing_`); il debriefing se ne fa una con `adatta`.
- **`F3`**: zona `carta` 432×440 e `carta_lato` 208×440 nel telaio. Il fondo (`disegna_fondo_carta`) è un foglio che si rifà solo quando la carta si sposta; prima si ricalcolava a ogni disegno. Rotella, trascinamento e clic passano da `comandi_interfaccia` e stanno sul nastro. Chi guarda il replay vede sempre il teatro intero.
- **Limite** (`distanza_limite`, `avvisi_limite`, `FineMissione::fuori_zona`): 5 km oltre il bordo dei dati, avviso a 10 km da lì. **Scoperta:** col limite sul bordo il pilota di prova finiva fuori zona (esce di 1,0 km per 27 s virando dopo l'attacco) e il punto 3 è a 8,9 km dal bordo: da qui il margine. La quota della simulazione oltre il bordo restava quella bloccata all'ultima cella, per non cambiare il volo, e il piano disegnato non coincideva: corretto nella 0.15.1.
- **Resa** (`ResaTerreno::disegna_oltre`): dove il terreno non ha scritto niente, sotto l'orizzonte e prima che la foschia copra tutto, un piano di campi. Altrove i pixel non cambiano.
- **Quadrante** (`Cockpit::QUADRANTE_PUNTO`, `StrumentiVolo::punto`): l'Ekran si accorcia da 250 a 186 px; il suo messaggio più lungo, «RIVESTIMENTO DANNEGGIATO», ci entra di misura.
- **Impronta** del pilota di prova invariata, `8C4496D0C03C20DA`; ha una riga in più nel registro, «VICINI AL LIMITE DELLA ZONA». Un nastro vecchio con clic sulla `F3` o che esce oltre il limite non è più fedele: i clic valevano altri punti. `--carta <tacche>,<x>,<y>` per le istantanee. Provato con prove e istantanee, non ancora a mano.

### Calotta, viste laterali, comandi cliccabili (nodo 13, 0.13.0)

- **Calotta** (`Cockpit::disegna_vetro`, `[calotta]` in `data/cockpit/prizrak.toml`): i vertici del tettuccio del modello proiettati dall'occhio del pilota; una prova controlla che coincidano col modello. Si disegna sopra il mondo e prima di `disegna()`, perché nella zona dell'HUD si veda. Via l'arco e i montanti della tavola 3.
- **Viste** `fianco_s`, `fianco_d` (`[`, `]`, lo stesso tasto torna a F1), sguardo per vista nel telaio (`Cockpit::sguardo`, `sguardo = [destra, giu]`). F8 e F9 restano le viste della strumentazione; la loro striscia guarda 2° in basso invece di 25°, così c'è l'orizzonte. Niente sguardo libero: scelta dell'utente.
- **Comandi** (`Cockpit::comando_sotto`, `usa_comando_pannello`, `aiuto_comando`): INSER. ARM. (`armamento_`, nuovo: disinserito, sgancio negato), BAIE, FUOCO 1 e 2, MOT 1 e 2, manette, FERMO PC, LAS, AP. Il clic è già sul nastro.
- **SAU, punti saltati** (`punto_dentro_virata`, `rotta_diritta_`): tolta la regola che segnava passato un punto mai volato (`punto_mancato_sau`, nodo 11). Un punto dentro il cerchio di virata ora si raggiunge: dritti finché ne è fuori, poi si torna. **Misurato:** un punto a 3 km di lato da 2500 m a 850 km/h si passa dopo 168 s. Passato vuol dire entro `raggio_punto_m` (2 km in missione), non sorvolato. **Limite:** il metodo si regge su quel raggio largo: con 500 m, che nel gioco non usa nessuno, in molte posizioni l'aereo può girare per sempre.
- **Impronta** invariata. Provato con prove e istantanee, non ancora a mano.

### L'HUD (nodo 12, 0.12.0)

- **`app/volo_hud.cpp`**, staccato da `volo_prova.cpp`: solo lettura, l'impronta del pilota di prova non cambia (`8C4496D0C03C20DA`). `corpo_a_mondo` e `verso_torretta` passano in `volo_prova.hpp`, `minuti_secondi` in `testo.hpp`.
- **`situazione_attacco()`**: il modo ATT (torretta fuori e sana), distanza, rilevamento, sorvolo, scarti, tempo allo sgancio e lo stato in `Sgancio`. `scarto_laterale()` accanto a `scarto_sgancio()`, che resta com'è perché la usa il pilota di prova. «SGANCIO» si accende col cerchio di ±250 m (`SCARTO_GUIDA_M`), non più con il solo scarto lungo la rotta. Il cerchio è una regola di gioco: misurato col laser, a 1 km di lato la bomba cade entro 1 m da 2000–4000 m, a 274 m da 1000 m, e da 700 m in giù manca di 60–450 m anche con scarto zero. Superato dal nodo 15.
- **Disegno** (tavola 3, concept 02 §4.1): nastri di velocità e quota, marca della quota impostata, quadrato o freccia verso la linea di mira, riquadro dei dati, rombo e cappelletto sul nastro della prua, triangolo sul punto di rotta, ritardo sul piano, stato dei sistemi in alto a sinistra. Indice di sgancio spento in NAV a baie chiuse.
- **Misurato:** In volo diritto da 2000 m sul terreno, 14 km: previsti 39,2 s allo sgancio, passati 41,6 s, perché con la manetta di partenza l'aereo rallenta da 234 a 223 m/s; cinque secondi prima, 4,98 previsti e 5,3 passati.
- **Non applicato:** i 120 simboli dell'ILS-31 (qui circa 160 caratteri con tutto acceso, contati a mano su un'immagine); la distanza passiva senza laser. Provato con prove e istantanee, non ancora a mano.

### La pagina SAU (nodo 11, 0.11.0)

- **`ModoSau::rotta`** (`nucleo/volo`, `Aereo::sau_rotta`): dritti al punto con inclinazione da errore di rotta, fino a `rollio_rotta`; quota impostata (`quota_impostata`), che resta passando fra rotta, cerchio e quota; salite morbide (il termine di quota limitato a ±1 g).
- **Rotta** (`app/volo_rotta.cpp`): `aggiorna_rotta_sau` passa il prossimo punto a ogni passo; finiti i punti, quota e ali livellate. Un punto dentro il cerchio di virata conta come passato solo se ci si è sopra: vedi il nodo 13.
- **Pulsanti degli MFD:** di nuovo lisci, dopo la prova del nodo 9: la funzione sta nella legenda sullo schermo, come sui veri MFD.
- **Pagina SAU** sull'MFD sinistro, al posto di PUL: ROT, CIR, QUO (in cerchio VER), Q+ e Q- (in cerchio R+ e R-). Tolti `O`, INS e i tasti del cerchio da NAV. `--sau` per le istantanee.
- **Misurato:** da 2500 m su quattro punti a zig-zag: quota entro 4 m, inclinazione 40°, punti in ordine. In missione, dalla partenza: punti 1, PI e B entro 7 s dall'ora prevista; poi, a quota costante sopra la batteria, abbattuto.

### I sistemi e i danni (nodo 10, 0.10.0)

- **Due motori** (`nucleo/volo`): ognuno coi suoi giri, postbruciatore, spinta e stato; spento va in autorotazione al 15–25% e frena (`q·0,4 m²`, grippato il doppio), la spinta diversa dà imbardata a 1,1 m dall'asse. Da sani il volo è quello di prima
  al bit: l'impronta del pilota di prova non cambia. Un minuto con un motore spento, in quota: β 0,3°, prua 2° fuori.
- **Sistemi** (`app/sistemi.*`, `[sistemi]` di `data/danni/prizrak.toml`, tutto stima): lo scoppio che non abbatte estrae colpi, per sistema coi loro pesi. Fuoco (a 20 s l'idraulica, a 60 s l'esplosione), estintore (0,9 da spento, 0,3 da acceso),
  riaccensione (15 s, 0,8), idraulica con perdita (`Aereo::impianti_idraulici`: metà velocità, poi comandi fermi), serbatoi con perdita e isolamento (`perdi_carburante`), firma (`BersaglioRadar::moltiplica_sigma`, vale anche per le bolle), torretta, baia. Estrazioni da un
  contatore: non dipendono dal disegno.
- **Pagina STAT** (`pagina_stato`, tasti MOT, EST, ISOL; `S`). Strumenti veri (`StrumentiVolo::giri`, `idraulica_bar`, `serbatoi_kg`, `fuoco_motore`). `--guasti fuoco1,idr2,…` per le istantanee.
- **Carta del teatro** sotto la pagina PIAN: rifatta solo se la scala cambia. **Zoom e pan** (`griglia_piano`, `Scena::area_carta`): + e − fino a 16×, destro tenuto per trascinare; `c.carta_dx`, `c.carta_dy` vanno sul nastro, perché da loro dipende dove cade un clic.
- **Pieno schermo** (`disegna_mfd_pieno`): il terzo livello non cambia più vista: è quell'MFD, con la sua pagina e i suoi tasti. `F3` e `F6` si raggiungono solo coi loro tasti. Dalla 0.10.0 si ingrandisce solo con la rotella.

### Il computer di bordo (nodo 9, 0.9.0)

- **Piano di volo** (`app/volo_rotta.cpp`, `PuntoPiano` in `scena.hpp`): la rotta di `VoloProva` si cambia con `clic_piano` (su un punto lo sceglie, altrove sposta il
  punto scelto o ne mette uno nuovo sul tratto più vicino), `inserisci_col_tasto`, `togli_punto`, `diretto_al_selezionato`. B, l'ultimo punto e i punti passati non si
  toccano; i tempi si rifanno da lì in poi alla velocità media del piano; al massimo 24 punti. Ogni punto ha un `id` stabile, e `Missione` ricorda i passaggi per id.
- **Sul nastro:** in volo si passa solo da clic e tasti, già sul nastro; il piano del briefing va nell'intestazione (formato `PRZRPLY2`). L'impronta conta rotta e prossimo
  punto: un piano alterato si denuncia. Dall'Invio si riparte puliti: quel che si fa sul tavolo non resta nel registro del volo.
- **Pagina PIAN:** la carta del tragitto (griglia `PIANO_W`×`PIANO_H`, riscalata con la rotta, `griglia_piano`), o l'elenco col secondo PIAN. Le legende in basso dipendono dalla
  pagina (`tasti_mfd`).
- **Circuitazione** (`ModoSau::circuito` in `nucleo/volo`): rotta voluta sulla tangente, piegata di `atan(1,5·(d−r)/r)` fuori raggio; inclinazione di virata coordinata più
  `k_rotta` per l'errore di rotta, fino a `rollio_max` (`[sau]` di `comandi_volo.toml`); il raggio non scende sotto quello volabile a 0,9 del limite. Quota come `SAU QUOTA`.
  Misurato da 2500 m sul terreno, a 6 km di raggio: 4 minuti entro ±5%, quota entro pochi metri, inclinazione 40°.
- **Limite trovato:** in circuitazione il punto sta lungo l'ala interna, a circa 70° di lato: oltre i ±35° di azimut la torretta lo perde. I limiti restano quelli reali della Kaira (scelta del 4/11/2026); una prova lo fissa.

### Aiuti e torretta (0.8.4)

- **Aiuti** (`Scena::puntatore`, `VoloProva::aiuto`): col puntatore fermo su un tasto d'MFD per mezzo secondo, un cartellino dice che cosa fa e come
  si preme. Il puntatore non è un comando: non passa dalla simulazione e non va sul nastro. `tasto_sotto` è lo stesso controllo del clic, anche nella
  finestra a 2× e a pieno schermo. `--puntatore x,y` lo mostra nelle istantanee.
- **Torretta** (`VoloProva::guarda_avanti`): appena uscita, e con SERV o `A`, resta avanti e 20° in basso rispetto alla fusoliera (`LimitiTorretta::el_riposo`, scelta di gioco, dentro la zona coperta dalle
  baie aperte) senza agganciare il terreno; il primo comando le lascia il passo. 
- **Documento dei tasti:** `docs/manuale/1_uso/A_tasti.md`; una prova fallisce se un tasto del file comandi non è lì.

### Le versioni

`0.NODO.CORREZIONE`, da `project(... VERSION ...)` in `CMakeLists.txt` (0.8.1: la bolla rispetta i limiti di elevazione, sopra e sotto il radar; 0.8.2: rotella per l'ingrandimento; 0.8.3: col mouse a sfera la mira va dove va il mouse; 0.8.4: la torretta esce guardando avanti, aiuti sui tasti degli MFD, appendice A completa e controllata da una prova); `1.0.0` quando è completa la fetta verticale (visione §16). La versione si
legge con `prizrak --versione`, nel titolo della finestra e nell'intestazione dei file di replay.

### Le pagine degli MFD e l'ingrandimento (nodo 7)

- **Comandi** (`ComandiBanco`, `ClicSchermo` in `app/scena.hpp`): clic e rotella, tasti dell'MFD attivo (`1`…`0`), `M`, Esc passano
  come comandi di un passo, un clic per passo. Il replay li registra come gli altri ingressi. Il programma esce con
  Esc solo se la scena non ha una zona ingrandita (`Scena::ingrandita`).
- **Tasti** (`Cockpit::tasto_mfd`, `tasto_fascia`, `VoloProva::comandi_interfaccia` in `app/volo_mfd.cpp`): pagine e livelli
  sono stato dell'interfaccia e non toccano l'impronta; un tasto che agisce sui sistemi diventa il comando del passo
  (`c.laser`, `c.baie`, `c.campo_ciclo`, `c.asservire`). Le etichette con lo stato vanno al cockpit in `StrumentiVolo::tasti_mfd`;
  senza, restano quelle fisse della tavola 3, che le prove confrontano ancora.
- **Pagine** (`app/volo_mfd.cpp`): a destra ARMA, LASER e REG come la tavola C2, a sinistra NAV, PIAN e RCS. Si disegnano su
  una tela da 128×90 (`pagina_tela_`) e si copiano nell'MFD, o ×4 a pieno schermo. TV e CART restano le loro funzioni, che
  disegnano direttamente: la TV è renderizzata alla risoluzione della vista.
- **Ingrandimento** (`VoloProva::ingrandisci`, `disegna_ingrandimento`): a 2× si raddoppiano i pixel già disegnati, quindi vale
  per ogni zona senza che la zona lo sappia. I clic dentro la finestra si riportano alla zona originale e seguono la stessa
  strada. A pieno schermo l'MFD occupa tutto, senza cambiare vista (dalla 0.10.0). I livelli sono in `[ingrandimento]` del telaio.
- **Sistemi nuovi:** AUTO del laser (T−12 s, spento alla caduta dell'ultima bomba), tempo all'impatto stimato ogni 6 passi,
  nastro da 20 minuti coi segni (registra i segni, non ancora il filmato), ore di passaggio dei punti di rotta, cono della
  linea di mira e scala 10–80 km sulla pagina CART.
- **Tasti tenui:** BL e IR (TV è brillante: è il canale scelto), CON, INS, POS, SAL, AGG, C-, C+, TEL, RIAV, ORA, PUL sono disegnati ma non fanno
  niente: arriveranno con i canali, l'inseguimento, la salva, i codici, il replay e il radar di bordo.
- **Limite:** il registratore prende l'immagine per il debriefing solo mentre è disegnata (né con F2 né con l'MFD su un'altra
  pagina).
- **Tempi:** nella corsa d'attacco di `--attacco`, media su 60 fotogrammi: cockpit frontale 9,9 ms, con l'MFD destro a 2× 10,3 ms.
  Le altre pagine dell'MFD destro non rendono il mondo una seconda volta: costano meno della TV.

### La resa del terreno

È il «Gouraud a retino con texture leggera» della tavola 5, portato da `tools/stile/raster3d.py` e
`tavola5_terreno.py`.
- **Triangoli e z-buffer:** triangoli della griglia, z-buffer, attributi corretti in prospettiva.
- **Colore di ogni pixel:**
  - la classe del suolo letta con uno scarto di mezza cella, così i bordi sono irregolari e non quadrati;
  - la grana dei campi (70 × 220 m) e delle chiome (30 m);
  - luce e foschia dalle colormap a 32 e 16 livelli col retino Bayer 4×4.
- **Cielo:** a fasce secondo l'elevazione, anche col rollio.
- **Dettaglio e crepe:** blocchi da 32 celle; il passo cresce con la distanza finché una cella resta sotto 10 pixel. «Gonne» verticali ai bordi dei blocchi coprono le crepe tra passi diversi.
- **Volo basso:** il ritaglio sul piano vicino (1 m) permette di volare bassi senza buchi.
- **Parallelismo:** la vista si divide in fasce orizzontali disegnate in parallelo; ogni fascia ha il suo frustum e scarta da sola i blocchi che non la toccano.

Con l'aereo inclinato oltre 45° le fasce diventano verticali. Tempi sul banco (Xeon E5-2696 v2, 24 thread), nodo 4:
il volo, cioè vista dal muso 640×236 con l'HUD più torretta 256×192, si disegna in 12–18 ms secondo l'assetto, con
25 000–50 000 triangoli. Nodo 6, a 500 m sul terreno, media su 60 fotogrammi con la macchina carica (carico medio
circa 8 su 24 thread): cockpit frontale 23 ms, vista alta 16, sensore 15, vista esterna 14. Il cockpit si ridisegna
tutto a ogni fotogramma: tenerne in memoria le parti ferme è il primo risparmio possibile.

## Compilazione (senza sudo)

Niente è installato nel sistema; tutto sta in `tools/deps/` (fuori da git):
- **CMake 3.31.6** in `tools/deps/cmake`, **Ninja** in `tools/deps/ninja`. Sono copiati dal venv di melchior-688; in
  alternativa si installano con `pip install cmake==3.31.6 ninja==1.11.1.4` in un venv e si copiano i binari;
- **SDL3 3.2.10** dai pacchetti Debian estratti:
  1. `apt-get download libsdl3-0=3.2.10+ds-1 libsdl3-dev=3.2.10+ds-1 libsndio7.0` in `tools/deps/deb`;
  2. `dpkg -x <pacchetto> tools/deps/sysroot` per ciascun pacchetto;
- **doctest 2.4.11** e **toml++ 3.4.0** (header singoli, licenza MIT) in `terzi/`.

```bash
engine/costruisci.sh
```

Configura, compila e lancia le prove; `--pulito` riparte da zero.

## Uso

```bash
engine/build/prizrak
```

Si apre sul briefing della missione «Porta aperta» (senza il suo file, sul volo libero); `Invio` decolla. In volo
F1–F3 e F6–F9 scelgono le viste del cockpit, F5 la vista esterna, `E` chiude la missione; F11 passa al banco di prova
della torretta e un tasto di vista torna alla missione. Dal debriefing `R` rivede il volo; il nastro si salva in `replay/`
e si riapre con `--replay` (versione: `--versione`). Senza finestra:

```bash
engine/build/prizrak --istantanea istantanee/banco.bmp
```

```bash
engine/build/prizrak --istantanea-volo istantanee/volo.bmp 20
```

Il calendario dei voli del 17 ottobre 1986, e chi è in volo alle 11 e dove (nodo 48):

```bash
engine/build/prizrak --calendario-aereo 290 11
```

```bash
engine/build/prizrak --da 50.1635,10.0742,120,45 --istantanea-volo istantanee/batteria.bmp 6
```

```bash
engine/build/prizrak --da 50.180508,10.022447,1000,90 --attacco --vista sensore --istantanea-volo istantanee/kab.bmp 25
```

```bash
engine/build/prizrak --istantanea-debriefing istantanee/debriefing.bmp
```

```bash
engine/build/prizrak --istantanea-missione istantanee/pagine.bmp 180 --pagine 1,2 --zona mfd_d
```

Un volo col pilota di prova salvato su nastro, e il replay all'istante scelto (vista divina, o `--vista`; `--segui` per la carta che segue l'aereo):

```bash
engine/build/prizrak --istantanea-debriefing istantanee/debriefing.bmp --salva-replay istantanee/volo.prz
```

```bash
engine/build/prizrak --istantanea-replay istantanee/replay.bmp istantanee/volo.prz 90
```

- La prima forma fa tre secondi di brandeggio sul banco, poi salva l'istantanea.
- La seconda simula i secondi indicati di volo (una virata a destra con una tirata e la torretta spostata e lasciata),
  salva l'istantanea e misura il tempo medio di disegno su 60 fotogrammi.
- Con `--da` si parte da latitudine, longitudine, metri sul terreno e prua, dritti, con la torretta sul primo oggetto
  della difesa.
- `--vista` sceglie la vista del cockpit (frontale, alta, carta, sensore, basso, console_s, console_d) o
  l'inquadratura esterna: esterna, poi esterna1 … esterna5 per destra, davanti, sinistra, sopra e sotto; esterna6 è l'arma in volo, e senza armi torna all'inseguimento.
- `--pagine <s>,<d>`: le pagine degli MFD, da 0 a 3: a sinistra CART, NAV, PIAN, RCS, a destra TV, ARMA, LASER, REG.
  `--zona <id>[,livello]`: la zona ingrandita (`mfd_d`, `volo`, `motori`, …), livello 2 o 3.
- `--istantanea-missione <file> [s]`: la missione; senza secondi il briefing, altrimenti s secondi di volo col pilota
  di prova (o il debriefing, se finisce prima). `--istantanea-debriefing <file>`: tutta la missione, poi il debriefing.
  Stampano esito, voto e cronologia.
- `--attacco` (con `--da`): SAU in quota, torretta sull'HPI della sezione A, laser e baie a 5 s, sgancio di una KAB
  quando l'indice arriva sul bersaglio, baie chiuse un secondo dopo; stampa il registro della missione. La partenza
  dell'esempio è 5,5 km a ovest dell'HPI, a 1000 m: la bomba cade a 0 m dal punto dopo 15 s.

### Comandi

Si cambiano in `data/comandi/comandi.toml`, commentato. Sono letti per codice di scansione con i nomi di SDL3, quindi
valgono con num lock acceso o spento e con qualunque disposizione della tastiera. Ci sono anche:
- le tastiere dedicate, riconosciute da una parte del nome: il tastierino USB come pannello della torretta, se il
  sistema lo distingue;
- gli assi, il cappello e i pulsanti dei joystick, per nome del dispositivo;
- le levette e i pulsanti dei gamepad;
- le regolazioni del brandeggio.

Se il file manca valgono i predefiniti, uguali al file; un file sbagliato ferma il programma e dice la riga e il nome
sbagliato.

| Predefinito | Effetto |
|---|---|
| frecce; `,` `.`; `=` `-`; `Tab` | volo: cloche (↑ spinge), pedaliera, manetta, postbruciatore |
| `H`, `Q`, `R` | autopilota: ritorno all'orizzonte, quota barometrica; ripartire dopo lo schianto |
| tastierino `8` `2` `4` `6`, diagonali `7` `9` `1` `3` | brandeggio: tocco = passo di 1/16 di campo, tenuto = velocità in rampa |
| tastierino `+` / `−`, tastiera `Z` | campo più stretto / più largo; `Z` in ciclo |
| tastierino `0`, Maiuscolo | lento (× 0,25) |
| tastierino `.`, tastiera `A` | asservire |
| tastierino `5`, `/`, `*`; `K` | aggancio, canale, scatto: per ora solo mostrati in diagnostica |
| `T`; `B`; `L` o `Invio` del tastierino; `Spazio` | torretta fuori o dentro; baie; laser acceso o spento; sgancio |
| `Alt` e `Ctrl` sinistri, tenuti; `` ` ``; `\`; `/` | grilletto del cannone e primo scatto (0.76: ВПУ e sportello in AUTO; il tiro col nodo 79); combattimento vicino e IFF (non collegati); la griglia dell'HUD |
| mouse: sinistro tenuto sull'immagine della torretta | a sfera: la linea di mira va dove va il mouse (`inverti_mouse`: si trascina il terreno) |
| mouse: destro tenuto | a leva: lo scarto dal punto di pressione è la deflessione |
| gamepad | levetta sinistra = cloche, destra = torretta; grilletti = pedaliera; croce su e giù = manetta, a sinistra e a destra = campo; dorsale destro = postbruciatore, sinistro = lento; Back orizzonte, Start quota; Y asservire, A aggancio, B laser, X scatto; pressione della levetta sinistra = baie, della destra = sgancio |
| joystick | assi 0 e 1 = cloche; pedaliera, manetta e brandeggio si assegnano nel file (`asse_pedaliera`, `asse_manetta`, `asse_x`, `asse_y`) leggendo l'indice nella diagnostica del banco; cappello = come il tastierino |
| F1, F2, F3, F6, F7, F8, F9 | viste del cockpit: frontale, alta, carta (rotella e destro la muovono), sensore, pannello completo, console sinistra e destra |
| F5 | vista esterna; di nuovo, in ciclo: destra, davanti, sinistra, sopra, sotto e, se ne vola una, dietro l'arma |
| F4 | nel replay: la vista divina (i tasti del replay sono nel manuale, cap. 15) |
| `Invio` / `E` | decollo dal briefing e nuova missione dal debriefing / fine della missione in volo |
| `1`…`5`, `6`…`0`; `M` | tasti dell'MFD attivo in alto e in basso; passa all'altro MFD |
| mouse: sinistro su un tasto d'MFD; rotella avanti su una zona; rotella indietro | preme il tasto; ingrandisce la zona, ed è l'unico modo; torna di un livello |
| F11 / F10 / F12 / Esc | banco di prova / uscita nitida o sharp bilinear / istantanea in `istantanee/` / indietro di un livello d'ingrandimento, se no esce |

La diagnostica del banco (F11) dice quante tastiere vede il sistema e da quale è arrivato l'ultimo tasto del
tastierino, mostra i valori di tutti gli assi dei joystick e l'ultimo comando con il dispositivo che l'ha dato.

## Dati

| File | Formato | Da |
|---|---|---|
| `data/stile/palette_<variante>.pal` | 768 byte RGB a 8 bit | `tools/stile/esporta_motore.py` |
| `data/stile/luce.cmap`, `nebbia_<variante>.cmap` | livelli × 256 byte (luce 32, nebbia 16) | idem |
| `data/stile/caratteri/<nome>.fnt` | `FNT2` (formato in `tools/stile/esporta_motore.py`) | idem |
| `data/comandi/comandi.toml` | TOML commentato | a mano |
| `data/aerei/prizrak/aereo.toml` | aerodinamica, masse, motore, prestazioni attese | dossier 09, tarato con `tools/volo/prestazioni.py` |
| `data/aerei/prizrak/comandi_volo.toml` | leggi del fly-by-wire e del SAU | dossier 09 §3, tarato sulle prove del motore |
| `data/sensori/localizzatore.toml` | il localizzatore (FINZIONE): campo, errore, sensibilità, sottobande (nodo 77) | dossier 02 §7, 03 §8.3, 29 §5.5, 33 §2.6 |
| `data/sensori/irst.toml` | l'IRST sul modello dell'OLS-27: campo, finestre, portate, aria, inseguimento, laser, falsi, modi vicini, casco (nodo 78) | dossier 33 §3.2–§3.4, 02 §2, 06 §5 |
| `data/sensori/firma_ir.toml` | la firma infrarossa degli aerei del mondo per classe, aspetto, regime e velocità (nodo 78) | dossier 06 §5.1, §5.3 |
| `data/sensori/iff_parol.toml` | l'interrogatore IFF Parol': emissione, portata, chi risponde (nodo 78) | dossier 32 §7, 02 §6.2, 33 §4.1 |
| `data/aerei/prizrak/baie.toml` | le quattro baie, adattatori, serbatoio di baia, cartucce, scelte e carico consigliato (nodo 75) | dossier 29 §13, 21 §10 |
| `data/aerei/prizrak/firma.toml`, `data/radar/*.toml`, `data/sensori/spo15.toml` | firma, radar, avvisatore (formato in `data/radar/FORMATO.md`) | `tools/radar/` (93 prove sui casi del dossier 06) |
| `data/modelli/*.toml`, `data/siti/*.toml` | modelli a facce piatte (difesa, Prizrak, KAB-500L, MIM-23B) e piante dei siti (formato in `data/modelli/FORMATO.md`) | `tools/modelli/` |
| `data/carta/rete.toml` | autostrade, ferrovie, grandi fiumi, da OpenStreetMap, ODbL | `tools/carta/rete.py` |
| `data/scenari/slice_fulda.toml` | siti, altri siti del teatro, radar ai ruoli, tempi della catena, lanci | a mano, dossier 04 e 08 |
| `data/armi/*.toml`, `data/danni/*.toml` | armi e vulnerabilità (formato in `data/armi/FORMATO.md`) | `tools/armi/` (47 prove sui casi dei dossier 04, 16 e 17) |
| `data/missioni/*.toml` | missioni: partenza, rotta, obiettivi, ordine (commentato nel file) | a mano, dossier 08 §4.9 |
| `data/stile/palette_carta.pal` | la palette del tavolo di briefing e debriefing | `tools/stile/esporta_motore.py` |
| `data/terreno/fulda/quote.ter`, `suolo.ter`, `terreno.toml` | `TER1` e `SUO1` (formato in `tools/terreno/README.md`), griglia 1334 × 1360 da 90 m | `tools/terreno/costruisci_fulda.py` |
