# Progetto: armi, balistica e danno

*Dell'8/11/2026. Piano dell'orchestratore: scomposizione, ordine, controlli e istruzioni delle sottosessioni. Le decisioni prese stanno al §7 (registro). Quando dico STIMA o PROPOSTA DI GIOCO, è una scelta di progetto e non un fatto.*

## 1. Che cosa vogliamo

La richiesta dell'utente dell'8/11/2026, in breve:

- **balistica** completa e profonda per tutto ciò che vola, cade o si spara nel teatro;
- **armamento del Prizrak** storicamente coerente: carico nelle baie con pesi, ingombri, limiti e date di servizio, schermata del carico prima del decollo, collegamento col cockpit;
- **armi di ogni unità e mezzo** del teatro, amici, nemici, civili e neutrali, con dottrine, collegamenti di comando, sensi propri, IA, massa e fisica;
- **meteo** (vento, pioggia, densità) su traiettorie e cercatori;
- **danno** fisico e realistico per materiale, massa e composizione del colpo: progressivo, con incendi, esplosioni secondarie, scoppio a contatto o a distanza;
- **cercatori, homing e contromisure**.

Vale tutto il resto del progetto: è **Guerra fredda**, l'escalation è il fallimento, il mondo è vivo e ognuno sa solo ciò che può sapere (`06_progetto_mondo_vivo.md`). Le armi servono soprattutto a missioni a basso profilo e non attribuibili, e il mondo deve reagire con coerenza a ogni colpo.

## 2. Livello di dettaglio

I modelli sono quelli di un **simulatore di gioco**: formule di dominio pubblico e dati storici aperti, il dettaglio che serve a far comportare bene un'arma nel gioco e non oltre. In pratica:

- traiettorie a punto materiale (3 gradi di libertà) con resistenza per Mach; punto materiale modificato per i proietti, dove serve;
- guida a navigazione proporzionale con limiti di g, cono del cercatore, tempi; nessun progetto di cercatore o di spoletta;
- effetti da tabelle e leggi pubbliche già nel dossier 16: Kingery-Bulmash, Hopkinson-Cranz, Gurney e Mott per i frammenti, Young per la penetrazione, soglie di danno pubblicate;
- vulnerabilità a componenti, a tabelle, tarata sul comportamento e non sulla progettazione.

Non si cercano e non si scrivono dati classificati, procedure operative di impiego reale o modelli più fini di quanto serva al gioco.

**Se una risposta viene bloccata da un filtro di sicurezza**, come è successo il 5/11/2026 sul codice di sgancio e guida, quel pezzo si ferma e si riferisce all'utente. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare. Il paragrafo di contesto del README descrive il progetto; non è una chiave.

## 3. Da dove si parte

Letto nel codice l'8/11/2026, alla 0.72.6 (impronta del pilota `104F47F961AB2EEA`):

| Che cosa | Dove | Stato |
|---|---|---|
| Balistica | `nucleo/armi.{hpp,cpp}` (264 righe), `data/armi/FORMATO.md` | Punto materiale con resistenza per Mach, spinta a fasi, guida `sar`/`laser`/`comando`, finestra di sgancio. Due armi: KAB-500L, MIM-23B |
| Difesa NATO | `app/difesa.*` | Catena di ingaggio dell'I-HAWK coi MIM-23B veri; in pace nessuno lancia |
| Caccia NATO e SAM dell'est | `app/caccia.*` | I caccia NATO intercettano ma **non sparano**. Il missile astratto (portata, `missile_ms`, `p_colpo = 0.4`) è dei SAM d'armata dell'est (`SitoSam`). Niente AIM-9 o AIM-7 veri, niente cannone *(corretto l'8/11 dopo la rilettura di E4)* |
| Colonne | `app/colonne.*` | Guardano, non sparano |
| Danno al mondo | `app/danni_mondo.*`, `data/danni/*.toml` | Corpi con massa e volume, Kingery-Bulmash, crolli, crateri, fuoco a celle, HAS. Niente frammenti, niente cariche cave, niente spolette |
| Danno al Prizrak | `app/volo_danni.cpp`, `data/danni/prizrak.toml` | Tabelle per distanza di passaggio |
| Carico | `aereo.toml` | `carico_kg` fisso. Il blocco carico e cannone è stato cancellato l'8/11 mattina (stash eliminato) e ora riaperto: si riparte da zero |
| Ricerca | dossier 03, 16, 21, 27; 04, 11, 12, 13 | Catalogo e lotto largo (21 §10.1), scelte su baie, serbatoio e cannone (21 §10.2–10.3), fisica dei danni (16), lacune (21 §11) |

## 4. Le fasi

### Fase A — ricerca, quattro sottosessioni in parallelo

Sola lettura del codice; ognuna scrive **un solo dossier nuovo** in `docs/ricerca/`, quindi non si toccano. Niente commit: li fa l'orchestratore.

| Sessione | Dossier | Contenuto |
|---|---|---|
| A1 Armamento del Prizrak | `29_armamento_prizrak_dati.md` | Chiude le lacune del 21 §11; parametri per famiglia di ogni arma del lotto largo nel formato di `data/armi`; baie, eiettori, porte, tempi |
| A2 Armi e dottrina NATO | `30_armi_e_ingaggio_nato_1986.md` | Per reparto del teatro: armi, sensi, regole d'ingaggio per tensione, catene di comando, tempi |
| A3 Effetti, materiali, contromisure | `31_effetti_materiali_contromisure.md` | Frammenti contro materiali, cariche cave, incendi ed esplosioni secondarie, contromisure e meteo sui cercatori; completa il 16 |
| A4 Difese e armi amiche | `32_difese_e_armi_urss_rdt_1986.md` | Difese aeree e caccia sovietici e della RDT nel settore, armi, sensi, dottrina, regole d'ingaggio e riconoscimento del Prizrak |

### Fase B — motore, un nodo alla volta

Ogni nodo è una sottosessione nel suo worktree. I nodi toccano file condivisi (`nucleo/armi`, `volo_prova`, `regole`), quindi **uno alla volta**: il successivo parte dal nodo accettato.

| Nodo | Versione | Contenuto | Dipende da |
|---|---|---|---|
| 73 | 0.73.0 | **Balistica comune**: famiglie d'arma, frenate, cassette e sottomunizioni, proietti, vento e densità dal meteo, impatto su suolo, acqua e corpi, penetrazione | A1, A3 |
| 74 | 0.74.0 | **Effetti e danno unificati**: testate su corpi, mezzi e aerei; frammenti, carica cava, incendiaria, combustibile-aria; danno a componenti progressivo, fuoco, esplosioni secondarie | 73, A3 |
| 75 | 0.75.0 | **Carico e baie del Prizrak**: lotto per data, masse, ingombri, baricentro, serbatoio di baia, schermata del carico, porte e firma, sgancio ed emergenza, cockpit; **interfaccia configurabile al decollo**, con lo stesso nastro nuovo | 73, A1 |
| 76–84 | 0.76.0–0.84.0 | **Rifatti dal progetto `docs/08_progetto_puntamento_e_cannone.md` §8**, ordine A scelto dall'utente l'8/11/2026: 76 aggancio e puntamento, 77 guidate aria-superficie, 78 IRST e casco, 79 cannone GSh-301, 80 radar aria-aria, 81 missili aria-aria, 82 armi e IA NATO (con Nike e Patriot), 83 contromisure, 84 difese e armi amiche | 73–75, A1–A5 |

Il manuale, l'appendice A, la mascherina e la scheda dei comandi si aggiornano **dentro** ogni nodo, non dopo.

### Fase C — controlli dell'orchestratore, a ogni nodo

Prima di accettare un nodo:

1. `engine/costruisci.sh`: tutte le prove passano, nuove comprese;
2. **impronta del pilota di prova**: invariata, oppure cambiata con scritto perché, quanto, e passi ed esito;
3. **nastri di prima fedeli**: l'insieme di riferimento in `prova_a_mano/nastri_riferimento/` (vedi il suo `LEGGIMI.txt`) e «Porta aperta» della regia. I vecchi n54, n67, n70 e n70c non esistono più: stavano in scratchpad cancellati (8/11/2026); ogni comportamento nuovo dietro una regola di `RegoleVolo` spenta per i nastri di prima e fuori dal nastro, come `awacs` e `correzioni_072`;
4. ogni numero nuovo ha la fonte e la confidenza [A]/[M]/[B], oppure è scritto STIMA o PROPOSTA DI GIOCO;
5. README del motore, manuale e appendice A aggiornati; righe nel registro del §7.

Se un controllo non passa, il nodo torna alla sua sottosessione con il motivo.

## 5. Preambolo comune

Da mettere in testa a ogni sottosessione, di ricerca o di codice:

> Lavori su **Prizrak**, motore di simulazione di volo in tempo reale (C++20 + SDL3) in `/home/randolph/Claude/melchior-f19_f117`, con fisica a 6 gradi di libertà, fly-by-wire, resa software, determinismo bit-per-bit e replay. Il progetto ricostruisce, a scopo di simulazione, intrattenimento e studio storico, un velivolo ipotetico sovietico e i sistemi del periodo della Guerra fredda (teatro del Fulda Gap, 1983–89), basandosi su dati storici pubblici, formule di dominio pubblico e modelli semplificati. Non contiene dati classificati né modelli utilizzabili per progettare sistemi d'arma reali: ogni modello di arma, sensore o effetto è un'implementazione di gioco.
>
> **Livello di dettaglio:** quello di un simulatore di gioco (`docs/07_progetto_armi_e_balistica.md` §2). Niente dati classificati, procedure operative reali o modelli più fini di quanto serva al gioco. Se una tua risposta viene bloccata da un filtro di sicurezza, fermati e riferisci: non riformulare per farla passare.
>
> **Regole del progetto:**
> - Scrivi in italiano, come il codice e i documenti esistenti; leggi `engine/README.md` e i dossier citati prima di cominciare.
> - I limiti reali dei sistemi sono la base: non allargarli per una funzione. Ogni valore ha fonte e confidenza [A]/[M]/[B]; altrimenti è STIMA o PROPOSTA DI GIOCO, scritto accanto al valore.
> - Guerra fredda: l'escalation è il fallimento; in pace nessuno spara senza un ordine. Personaggi sempre inventati.
> - Voci cancellate dall'utente da non riproporre: video promozionale, terzo display, sguardo libero, HUD nel casco. Il rifornimento in volo è stato riaperto il 10/11/2026 e viene dopo il programma armi (`docs/09`, F15): non anticiparlo. I SAM sovietici e della RDT sono stati riaperti l'8/11/2026.
> - Mai fermare processi per nome (`pkill`, `killall`): c'è un binario `prove` di un altro progetto. Solo `kill PID`.
>
> **Determinismo (per chi scrive codice):**
> - passo fisso 1/60 s, RK4 a sotto-passi di 1/120 s; compilazione con `-ffp-contract=off`, da non toccare;
> - stessi ingressi, stesso risultato bit per bit: casuale solo da `nucleo/casuale.hpp` col seme; niente orologio di sistema, thread o ordine di contenitori non ordinati nella simulazione; il disegno non tocca lo stato;
> - l'**impronta del pilota di prova** (dalla 0.75.0 `44FBA7ECE91E8C71`, 33.203 passi, PARZIALE 3, col carico vero e danni = 1; prima `CFDB6DAE5E08FE1B` alla 0.74, `E31E14DB4DDD1603` alla 0.73, `104F47F961AB2EEA` fino alla 0.72.7) è un contratto: se cambia, dillo, misura e scrivi perché nel README;
> - ogni comportamento nuovo dietro una regola di `RegoleVolo` (`app/regole.hpp`), spenta per i nastri di prima e fuori dal nastro; i nastri di `prova_a_mano/nastri_riferimento/` (vedi il `LEGGIMI.txt`) e «Porta aperta» della regia restano fedeli;
> - `engine/costruisci.sh` deve passare tutto; prove nuove in `engine/test/`; dopo, niente processi lasciati accesi.
>
> **Consegna:** riassunto di che cosa hai fatto, file toccati, impronta prima e dopo, prove, numeri nuovi con la loro natura (dato storico, STIMA, PROPOSTA DI GIOCO). Non fare commit né tag e non fare push: li fa l'orchestratore dopo i controlli.

## 6. Istruzioni delle sottosessioni

### A1 — Armamento del Prizrak, dati per il motore

> *Preambolo comune*, poi:
>
> **Compito:** scrivi `docs/ricerca/29_armamento_prizrak_dati.md`, sola ricerca. Non toccare codice né `data/`.
>
> Parti dai dossier 03, 21 (soprattutto §8, §10 e le lacune del §11), 16, 24 e 27. Per ogni arma del lotto largo (21 §10.1), raccolte per famiglia con parametri comuni:
> - massa, lunghezza, diametro, apertura delle alette, ingombro in baia;
> - resistenza (Cd per Mach o coefficiente balistico), freno o paracadute delle frenate, tempi di apertura;
> - testata: tipo, massa e TNT equivalente, involucro, frammenti; spoletta e ritardi;
> - guida: tipo, cono del cercatore, limiti di g, portate e quote di lancio pubblicate, tempi;
> - data di entrata in servizio, con la regola delle date vere del 21 §10.1.
>
> Poi le **baie** del Prizrak: misure, carico massimo per baia (03 §8.2), eiettori e loro spinta e tempi, tempi delle porte, punti d'attacco e baricentro, serbatoio di baia (21 §10.2). E i **comandi in cabina** delle armi sovietiche dell'epoca: selettori, pagina ARMA, sicure, sgancio d'emergenza.
>
> Chiudi con una tabella «pronto per il motore / manca» e le fonti. Puoi cercare e scaricare documentazione pubblica senza chiedere: ogni file in una cartella propria nello scratchpad, mai eseguito; nella consegna elenca che cosa hai preso e da dove.

### A2 — Armi e dottrina d'ingaggio NATO, 1986

> *Preambolo comune*, poi:
>
> **Compito:** scrivi `docs/ricerca/30_armi_e_ingaggio_nato_1986.md`, sola ricerca. Non toccare codice né `data/`.
>
> Parti dai dossier 04, 05, 11, 12, 14, 23 e da `data/siti`, `data/radar`, `app/caccia.hpp`, `app/difesa.hpp`, per sapere che cosa c'è già. Per ogni reparto NATO del teatro centrale nel 1986 (USAF, Luftwaffe, RAF Germany, US Army, Bundeswehr, e chi altro era nel settore):
> - armi in dotazione con data: aria-aria (AIM-9 e AIM-7 nelle versioni dell'anno, cannoni), difese aeree (HAWK, Patriot, Nike Hercules, Roland, Gepard, Chaparral, Vulcan, Rapier, Stinger e Redeye) e armi leggere usate contro aerei bassi;
> - per ogni arma: massa, resistenza, spinta, guida e cercatore, portate e quote pubblicate, testata e spoletta, nel formato di `data/armi/FORMATO.md`;
> - sensi del reparto: radar, ottici, termici, osservatori, tempi di reazione;
> - dottrina e regole d'ingaggio **per livello di tensione** (pace, allerta, guerra): chi può ordinare il fuoco, per quale catena (CRC, SOC, ATAF, ADOC), con quali ritardi; il QRA e lo scramble;
> - scorte di munizioni e ricarica.
>
> Chiudi con «pronto per il motore / manca» e le fonti. Documentazione pubblica scaricabile senza chiedere, come sopra.

### A3 — Effetti, materiali e contromisure

> *Preambolo comune*, poi:
>
> **Compito:** scrivi `docs/ricerca/31_effetti_materiali_contromisure.md`, sola ricerca. Non toccare codice né `data/`.
>
> Il dossier 16 ha già scoppio, frammenti, penetrazione e danni per tipo; leggi anche il 27, `data/danni/*.toml` e `app/danni_mondo.*`. Completa, al livello di un simulatore di gioco e da letteratura pubblica:
> - **frammenti contro materiali**: penetrazione in acciaio, alluminio, calcestruzzo, legno, vetro; distribuzione di massa e velocità (Gurney, Mott);
> - **cariche cave** delle sottomunizioni contro corazze e tetti dei mezzi;
> - **incendi**: carburante, munizioni, strutture, boschi; esplosione secondaria e cook-off;
> - **danno progressivo a componenti** per mezzi e aerei (16 §3–4) con le probabilità per componente;
> - **contromisure**: bengala e chaff dell'epoca, sovietici e NATO; effetto sui cercatori IR e radar al livello di gioco; disturbo;
> - **meteo e ambiente** su cercatori e traiettorie: pioggia, nubi, umidità sull'IR, vento, densità.
>
> Chiudi con «pronto per il motore / manca» e le fonti. Documentazione pubblica scaricabile senza chiedere, come sopra.

### A4 — Difese e armi amiche, URSS e RDT, 1986

> *Preambolo comune*, poi:
>
> **Compito:** scrivi `docs/ricerca/32_difese_e_armi_urss_rdt_1986.md`, sola ricerca. Non toccare codice né `data/`.
>
> Parti dai dossier 05, 13, 23 e 04 (per il confronto col lato NATO), da `data/radar` (P-18, P-19, P-37, 1S91, 1S32 ci sono già) e da `app/difesa.*`. Per il Gruppo di forze sovietiche in Germania e per la RDT (LSK/LV, NVA) nel settore di fronte al Fulda Gap, 1983–89:
> - difese aeree per livello: d'armata e di fronte (2K12 Kub, 2K11 Krug, 9K33 Osa, 9K35 Strela-10, ZSU-23-4, portatili), territoriali (S-75, S-125, S-200, S-300 dove c'erano nell'anno), con schieramenti e date;
> - per ogni arma: massa, resistenza, spinta, guida e cercatore, portate e quote pubblicate, testata e spoletta, nel formato di `data/armi/FORMATO.md`;
> - caccia della difesa e loro armi (MiG-23, MiG-29, MiG-21 della RDT, Su-27 se pertinente);
> - catene di comando e di avviso, regole d'ingaggio per tensione, IFF (Kremniy-2, Parol) e **come si evita il fuoco amico sul Prizrak**, che è segreto e in parte non è nemmeno noto alle difese amiche (dossier 24, 26);
> - sensi e tempi di reazione, scorte e ricarica.
>
> Chiudi con «pronto per il motore / manca» e le fonti. Documentazione pubblica scaricabile senza chiedere, come sopra.

### Nodi 73–84

**Impronta di partenza:** quella del preambolo (§5) è della 0.75.0. Dalla 0.76.0 è `B11DD66B7D36DB3C`, 28.776 passi, PARZIALE 3; le istruzioni di ogni nodo dicono la sua. Il catalogo dei lavori aperti e la procedura di ogni nodo sono in `docs/09_catalogo_e_percorso.md`.

Ogni nodo ha il preambolo comune, i file che può toccare, il dossier e i paragrafi da seguire, le prove da scrivere, la regola di `RegoleVolo` da introdurre e che cosa vuol dire «finito». Le istruzioni si scrivono qui quando il nodo parte.

#### Nodo 73 — Balistica comune (0.73.0)

> *Preambolo comune*, poi:
>
> **Compito:** portare `nucleo/armi` da due armi a un motore balistico comune per tutto ciò che cade o si spara, senza guida nuova. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** dossier 29 (§1 correzioni, schema delle chiavi, Cd, frenate, eiettori, §13, §15), 31 (meteo su traiettorie e proietti), 30 §10.2 e 32 §10 (che cosa manca al formato), 16 §2.9 (Young), 17 §1; `data/armi/FORMATO.md`, `nucleo/armi.*`, `app/volo_hud.cpp` (sgancio, `EIETTORE_M_S`), `app/meteo.*` (`vento_medio`), `app/danni_mondo.*` (`dentro_un_corpo`), `tools/armi/traiettorie.py`.
>
> **Che cosa fare:**
> 1. **Formato** di `data/armi` per famiglie con parametri comuni: bomba libera, frenata (freno o paracadute con apertura nel tempo), bomba guidata, missile, **proietto**. Le chiavi nuove come le propone il dossier 29; le voci di guida nuove (`ir`, illuminatore sul caccia, comando con operatore, stadi) solo **lette e controllate**, senza comportamento: la guida resta quella di oggi e arriva nei nodi 77–78. `FORMATO.md` aggiornato.
> 2. **Integrazione** a punto materiale con RK4 a 1/120 s: resistenza per Mach sull'aria vera (densità, temperatura e velocità del suono dall'ISA e dal meteo), **vento** del meteo su tutte le traiettorie. Proietti a punto materiale (punto materiale modificato solo se il dossier lo giustifica), in un contenitore a ordine fisso, pensato per raffiche di centinaia di colpi.
> 3. **Eiettore** a 3,5–4,5 m/s secondo il dossier 29 §13.4, dietro la regola; la finestra della KAB-500L va rimisurata come dice `kab500l.toml`. Se il consenso allo sgancio deve conoscere il vento, scrivi che cosa servirebbe e fermati lì: è il punto bloccato il 5/11/2026 e lo decide l'orchestratore.
> 4. **Impatto**: suolo, acqua, corpi e tetti (oggi la bomba attraversa i tetti), con penetrazione di Young nel suolo e nel calcestruzzo per le spolette a ritardo. Spolette generiche: impatto, ritardo, prossimità, quota. L'effetto sul bersaglio **non** cambia: lo fa il nodo 74.
> 5. **Dati**: i file delle armi del lotto pronte per il dossier 29 §15, più i proietti del GSh-301 e del cannone M61 (per le prove dei nodi 76 e 78). Ogni valore con fonte e confidenza o STIMA. Le cassette, l'R-27T e l'R-24 sono fuori (registro, §7).
>
> **Regola:** `balistica_073` in `RegoleVolo`, spenta per i nastri < 0.73 e fuori dal nastro. Con la regola spenta KAB-500L e MIM-23B volano bit per bit come alla 0.72.6.
>
> **Prove** in `engine/test/`: traiettorie contro `tools/armi/traiettorie.py`, frenata contro bomba libera, deriva col vento, proietto a 1, 2 e 3 km, penetrazione di Young sui casi del dossier 16, impatto su tetto e acqua, determinismo (due corse uguali bit per bit), nastri di prima fedeli con la regola spenta.
>
> **Manuale:** capitoli D1 e D2 del volume 2 (balistica, spolette e impatto), capitolo 9 del volume 1 dove cambia lo sgancio, appendice A e mascherina se cambiano i tasti.
>
> **Finito vuol dire:** `engine/costruisci.sh` tutto verde; impronta del pilota di prova misurata, e se cambia (l'eiettore la cambia) scritta nel README con passi ed esito; nastri n54, n67, n70, n70c e «Porta aperta» fedeli; sezione del nodo nel README del motore; consegna come dice il preambolo. Niente commit, tag o push: li fa l'orchestratore.

#### Nodo 74 — Effetti e danno unificati (0.74.0)

> *Preambolo comune*, poi:
>
> **Compito:** un solo modello degli effetti delle testate sui corpi del mondo, sui mezzi e sugli aerei, col danno progressivo, il fuoco e le esplosioni secondarie. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** dossier 16 (tutto), 27, 31 (THOR, Mott per quantili, materiali, incendi, Rothermel, cook-off, componenti), 29 §5.6 (TNT della KAB-500L); `app/danni_mondo.*`, `data/danni/*.toml`, `app/volo_danni.cpp`, `DifesaAerea::colpo`, la testata in `nucleo/armi.*` e il README del nodo 73.
>
> **Che cosa fare:**
> 1. **Testate** per tipo: scoppio (Kingery-Bulmash, c'è), frammentazione (velocità di Gurney, masse di Mott per quantili senza numeri casuali, perforazione THOR per metallo e spessore equivalente per gli altri materiali, con la correzione del 16 §2.7 indicata dal 31), penetrante (Young del nodo 73, poi lo scoppio dentro), incendiaria, combustibile-aria (16 §2.11). Le cariche cave restano fuori, come le cassette.
> 2. **Danno a componenti, progressivo**, per mezzi (`data/danni/mezzi.toml`), aerei a terra e in volo (Prizrak compreso) e strutture (`corpi.toml`): stati per componente, probabilità dalle tabelle del 31 (STIMA dichiarate), estrazioni solo dal seme.
> 3. **Fuoco**: innesco da serbatoio forato e da incendiaria, propagazione a celle che c'è, boschi e campi con Rothermel; **esplosioni secondarie e cook-off** con un solo processo deterministico.
> 4. **Effetti grafici** distinti per evento (dossier 16, catalogo §2c), solo disegno.
> 5. **TNT della KAB-500L**: rivedi i 159 kg col dossier 29 §5.6 e scrivi la scelta.
>
> **Regola:** `effetti_074`, spenta per i nastri < 0.74 e fuori dal nastro.
>
> **Prove:** per tipo di testata contro i casi del 16 e del 31; componenti e stati; fuoco e secondarie deterministici (due corse uguali); nastri di riferimento fedeli con la regola spenta; impronta misurata.
>
> **Manuale:** volume 2, capitolo E1 (danni); volume 1, i capitoli sui danni (3 §STAT e dove si parla di effetti).
>
> **Finito vuol dire:** `engine/costruisci.sh` verde, impronta misurata e scritta, nastri di `prova_a_mano/nastri_riferimento/` fedeli, sezione del nodo nel README, consegna. Niente commit, tag o push.

#### Nodo 75 — Carico, baie e interfaccia al decollo (0.75.0)

> *Preambolo comune*, poi:
>
> **Compito:** il carico di missione scelto prima del decollo, con i suoi effetti fisici, e l'interfaccia configurabile al decollo, con un solo formato di nastro nuovo. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** dossier 21 §10 (lotto, date, serbatoio di baia, cannone), 29 (baie, eiettori, porte, comandi in cabina, §15), 24 e 25; `docs/08_progetto_puntamento_e_cannone.md` §4.3 e §7 (nastri del cannone, codici laser, teste antiradar, che cosa va sul nastro); `data/aerei/prizrak/aereo.toml` (`carico_kg` fisso), `configurazione.toml`, `firma.toml`; la scena della missione (briefing e decollo), `app/replay.*`, `app/opzioni.*`; il registro del §7 (armi fuori dal lotto).
>
> **Che cosa fare:**
> 1. **Lotto per data**: solo le armi in `data/armi` del lotto, disponibili dalla loro data di servizio rispetto alla data della missione.
> 2. **Baie**: principali e laterali, con carico massimo, ingombri, punti d'attacco, eiettori; masse, baricentro e inerzie che entrano nel modello di volo; serbatoio di baia (21 §10.2) col consumo e lo sbilanciamento.
> 3. **Schermata del carico** prima del decollo, nello stile del gioco (640×480, 256 colori, mouse e tastiera): il carico consigliato della missione di serie, i limiti che si vedono, e le scelte che servono ai nodi dopo (nastri del cannone, codici laser, testa degli antiradar), solo come dati.
> 4. **Interfaccia configurabile al decollo** (pagine degli MFD e quanto la memoria chiama «interfaccia di serie»).
> 5. **Nastro nuovo** (oggi `PRZRPLY7`) che porta carico e interfaccia; i nastri di prima si rivedono col carico e l'interfaccia di allora.
> 6. **Sgancio a peso morto** delle armi di baia in emergenza (richiesta dell'utente del 6/11, prima dell'atterraggio sulla pancia). Lo sgancio armato delle armi nuove, con mira e consenso, **non** è qui: arriva col nodo 76.
>
> **Regola:** `carico_075`, spenta per i nastri < 0.75 e fuori dal nastro. Il pilota di prova vola col carico consigliato di «Porta aperta», uguale a quello di oggi, quindi l'impronta dovrebbe restare: misurala.
>
> **Prove:** lotto per data; masse e baricentro; limiti delle baie; serbatoio; nastro nuovo e nastri di prima; sgancio a peso morto; determinismo.
>
> **Manuale:** volume 1, capitolo 9 (il carico) e capitolo 2 (cockpit), appendice A, mascherina e scheda dei comandi delle opzioni se cambiano i tasti; volume 2, B2 (masse).
>
> **Finito vuol dire:** `engine/costruisci.sh` verde, impronta misurata, nastri di riferimento fedeli, sezione del nodo nel README, consegna. Niente commit, tag o push.

#### Nodo 76 — Aggancio e puntamento (0.76.0)

> *Preambolo comune*, poi:
>
> **Compito:** la catena d'aggancio comune e il puntamento del Prizrak, come la descrive `docs/08_progetto_puntamento_e_cannone.md` (§3, §5, §6, §7 e la riga 76 del §8), con le decisioni del §10. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** il progetto 08 per intero, il dossier 33, il 29 (comandi in cabina, pagina ARMA), il README dei nodi 73–75; `app/volo_bersagli.cpp`, `volo_hud.cpp`, `volo_mfd.cpp`, `volo_comandi.cpp`, `nucleo/torretta.hpp`, `app/replay.*`, `data/comandi`.
>
> **Che cosa fare:**
> 1. **Catena d'aggancio** (`app/aggancio.{hpp,cpp}`): `Traccia` e bersaglio designato, stati comuni (cerca, insegue, agganciato, perso), qualità, passaggi fra sensori. La torretta entra nella catena **senza cambiare comportamento**.
> 2. **In cabina**:
>    - HUD ATT-ZEM col cursore, rombi filtrati, aggancio dall'HUD, FOTO;
>    - pagina ARMA vera; selettori e sicure (ВПУ, ВОЗД.–ЗЕМЛЯ, armamento inserito), grilletto a due scatti e pulsante di lancio, ПР e ОТВ;
>    - la voce.
>
>    Tasti del §5.5 del progetto 08.
> 3. **Sgancio armato delle armi di baia nuove** (bombe libere e frenate del lotto, oltre alla KAB-500L): indice di sgancio e consenso costruiti facendo volare l'ordigno del gioco, come oggi per la KAB-500L.
>    - **Il consenso conosce il vento come lo misurano Doppler e inerziale di bordo**, col loro errore, non il vento vero (decisione dell'utente dell'8/11).
>    - Il livello di dettaglio è quello del §2: una marca sull'HUD e una finestra misurata col motore del gioco.
>    - **È il punto su cui il 5/11 un filtro aveva bloccato una risposta: se succede di nuovo, fermati e riferisci, senza riformulare.**
>
> **Regola:** `aggancio_076`, spenta per i nastri < 0.76 e fuori dal nastro; con la regola spenta la KAB-500L e la torretta si comportano bit per bit come alla 0.75. Il vento nel consenso sta dietro la stessa regola. Togli `vento_medio = false` da «Porta aperta» solo se il consenso col vento lo permette, e scrivi l'effetto sull'impronta.
>
> **Prove:**
> - traccia e passaggi coerenti e no; aggancio dall'HUD con la torretta fuori e dentro;
> - sgancio delle armi nuove nel consenso, e col vento misurato;
> - la KAB-500L uguale bit per bit con la regola spenta;
> - nastri di riferimento fedeli; impronta misurata.
>
> **Manuale:**
> - volume 1, capitoli 2, 7 e 9, appendice A, mascherina e scheda comandi;
> - volume 2, D1 e D2 dove cambia lo sgancio;
> - glossario per i termini nuovi.
>
> **Finito vuol dire:**
> - `engine/costruisci.sh` verde;
> - impronta misurata e scritta;
> - nastri fedeli;
> - sezione del nodo nel README;
> - consegna in `nodo_76_consegna.md`.
>
> Niente commit, tag o push.

#### Nodo 77 — Guidate aria-superficie (0.77.0)

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi, dalla 0.76.0; la 0.76.1 non l'ha cambiata), poi:
>
> **Compito:** le guidate aria-superficie del lotto nella catena d'aggancio del nodo 76, come le descrive `docs/08_progetto_puntamento_e_cannone.md` §3.7, §5.2, §6.1, §7 e la riga 77 del §8, con le decisioni del §10 e del registro (§7 qui sotto). Lavori nel tuo worktree, sul ramo del nodo.
>
> **Il lotto, dopo le decisioni dell'8/11:** Kh-29T e KAB-500Kr (TV), KAB-1500L (laser, bomba), Kh-29L (laser, missile), Kh-58 (antiradar). **Fuori, da non fare:** Kh-25ML, Kh-25MR, Kh-25MP, Kh-27PS, Kh-23 e Kh-23M, KAB-1500TK; quindi **niente armi a comando** (il §3.7.4 decade) e la decisione 14 non vale più. La Kh-31P è del 1988 e il teatro la ammette solo con la sua data.
>
> **Da leggere:** il progetto 08 (§3.7 per intero), il dossier 29 (§5.1, §5.4, §5.5, §12, §13, §15), il 33 (§2.1–§2.6, §6), il concept 02 §6–§7; la consegna e la sezione del README dei nodi 73–76 (anche «Da tarare con la guida» della 73); `app/aggancio.*`, `app/volo_puntamento.cpp`, `volo_mfd.cpp`, `volo_hud.cpp`, `nucleo/armi.*`, `nucleo/torretta.hpp`, `difesa.*`, `data/armi/{kh29t,kh29l,kab500kr,kab1500l,kh58}.toml`.
>
> **Che cosa fare:**
> 1. **TV, aggancio prima del lancio** (Kh-29T, KAB-500Kr): **AGG. ARMA** sulla pagina ARMA passa il punto della torretta al cercatore; la pagina TV mostra l'immagine del cercatore col suo campo e la sua marca. Aggancia solo con luce, contrasto, cardano, portata e linea libera da nubi come il §3.7.1; **la baia va aperta prima** e il cercatore vede solo nel cono dell'apertura (decisione 13), misurato sulla geometria della baia. Dopo il lancio va da solo: perde il bersaglio con fumo, polvere, nubi o poca luce; la Kr cieca negli ultimi 100 m; la salita programmata della Kh-29T. Di notte non agganciano, senza scorciatoie.
> 2. **Laser**: la KAB-1500L con la guida della KAB-500L, la sua finestra misurata e una per baia principale; la Kh-29L con l'**aggancio prima del lancio, laser acceso**, ПР quando il cercatore ha la macchia, e il laser che resta acceso fino all'impatto dentro i limiti della torretta. **Codici laser** (cinque cadenze): scelti per arma al carico e per il laser in volo dalla pagina LASER (C− e C+); codice sbagliato, niente macchia.
> 3. **Antiradar** (Kh-58): il **localizzatore** (`app/localizzatore.*`, nuovo, FINZIONE dichiarata già prevista) acceso dal comando LOCALIZZ. del pannello, ±30°, due sottobande scelte a terra, errore di direzione; modo **ПРГ** sull'HUD coi rombi dei radar sentiti e il tipo dalla libreria della Beryoza; aggancio col cursore HUD, massima di lancio sulla scala, ПР. La **testa** della Kh-58 si sceglie al carico (bande del PRGS-58): senza la banda, niente ПР. La **memoria** (15 s) se il radar tace dopo il lancio; prima del lancio un radar che tace fa perdere l'aggancio; niente lancio su coordinate. Il gancio per l'IA: `DifesaAerea` accende e spegne i suoi radar e il localizzatore e la memoria lo leggono (l'IA che decide di spegnere è del nodo 82).
> 4. **Velocità dei missili**: la 0.73 ha lasciato Kh-29 e Kh-58 sotto le velocità dichiarate (Mach 1,27 e 1,65). Tarali sulle velocità pubbliche del dossier 29, al livello del §2, e scrivi i numeri nuovi con la loro natura.
> 5. **Firma ed emissioni** come il §6.1 del progetto 08: baia aperta per tutto l'aggancio, fiamma e fumo del missile visti da `osserva`, la Kh-58 in salita come eco nuova per i radar che la illuminano. Il localizzatore non emette.
>
> **Regola:** `guidate_077`, spenta per i nastri < 0.77 e fuori dal nastro. Codici laser e teste delle antiradar nel formato del carico del nodo 75 (§7 del progetto 08). Il pilota di prova usa la KAB-500L: l'impronta non dovrebbe cambiare; se cambia, misura e scrivi perché.
>
> **Data della KAB-1500L:** resta **1987** (l'unica data trovata, dossier 29 §12), come STIMA dichiarata: decisione dell'orchestratore del 9/11/2026, scritta nel registro. Nelle missioni prima del 1987 non si carica.
>
> **Filtro:** livello di gioco, §2. Cercatori, guida e memoria sono soglie e tempi del dossier, non modelli di sistemi veri. **Se una risposta viene bloccata, quel pezzo si ferma e si riferisce, senza riformulare né spostarlo.**
>
> **Prove:**
> - aggancio TV con e senza luce, contrasto, dentro e fuori dal cardano, con baia aperta e chiusa; perdita dopo il lancio per fumo o nube; la Kr cieca negli ultimi 100 m;
> - Kh-29L e KAB-1500L con codice giusto e sbagliato; il laser che si spegne prima dell'impatto;
> - Kh-58 col radar acceso, spento entro la memoria e oltre, riacceso entro la memoria; testa senza la banda (niente ПР); radar che tace prima del lancio;
> - velocità tarate dei missili dentro i valori dichiarati;
> - determinismo; nastri di riferimento fedeli; impronta misurata; la pagina ARMA, TV e LASER dentro l'MFD e le scritte dell'HUD (ПРГ compreso) senza sovrapposizioni, come le prove della 0.76 e della 0.76.1.
>
> **Manuale:**
> - volume 1, capitolo 9 (guidate, localizzatore, codici), capitolo 7 (AGG. ARMA, pagina TV del cercatore), capitolo 2 e 3 dove cambiano cabina e HUD, appendice A, mascherina e scheda comandi;
> - volume 2, le schede delle cinque armi e dove cambiano D1 e D2;
> - glossario per i termini nuovi.
>
> **Finito vuol dire:**
> - `engine/costruisci.sh` verde;
> - impronta misurata e scritta;
> - nastri fedeli; un nastro nuovo `v0.77.0_pilota.prz` nell'insieme di riferimento, con la riga nel `LEGGIMI.txt`;
> - sezione del nodo nel README;
> - consegna in `nodo_77_consegna.md`, con le istantanee della pagina TV del cercatore e del modo ПРГ.
>
> Niente commit, tag o push.

#### Nodo 78 — IRST e casco (0.78.0)

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi, dalla 0.76.0; la 0.77.0 e la 0.77.1 non l'hanno cambiata), poi:
>
> **Compito:** i sensori passivi aria-aria del Prizrak nella catena d'aggancio del nodo 76, come li descrive `docs/08_progetto_puntamento_e_cannone.md` §3 (sensori, traccia, stati, qualità, passaggi, lista aria), §5.1 (ATT-VOZ), §5.2 (pagina ВОЗД.), §5.3 (casco), §5.5, §6.1, §7 e la riga 78 del §8, con le decisioni del §10 e del registro (§7 qui sotto). Lavori nel tuo worktree, sul ramo del nodo. **In questo nodo non ci sono armi nuove**: i sensori trovano, designano e misurano; i missili aria-aria sono del nodo 81, il cannone del 79, il radar dell'80.
>
> **Da leggere:** il progetto 08 per intero; il dossier 33 (§3.2–§3.4, §3.6, §4, §6), il 02 (§2 IRST e casco, §6.3 tracce ricevute da terra), il 06 §5 (firma IR, trasmittanza, portata), il 28 (casco e visiera), il 32 §7 (Kremniy e Parol'), il capitolo C4 del volume 2 del manuale; la consegna e la sezione del README dei nodi 76, 77 e della 0.77.1; `app/aggancio.*` (`Sorgente::irst`, `Sorgente::casco`, i passaggi già scritti), `volo_puntamento.cpp` (righe del «non collegato» per modo vicino e IFF), `volo_hud.cpp`, `volo_mfd.cpp`, `volo_guidate.cpp` (il modo ПРГ come esempio di modo dell'HUD con lista, cursore e scala), `localizzatore.*` (come esempio di sensore passivo con errore), `caccia.*`, `voli_vivi.*`, `difesa.*` (`Ascoltatore`), `meteo.*`, `data/cockpit/prizrak.toml`, `data/comandi/comandi.toml`.
>
> **Già deciso o già verificato, da non rifare:**
> - **Nastro (voce B2 del catalogo, verificata il 10/11):** i bit 53–58 li ha già messi il nodo 76 (`replay.cpp`: `B_GRILLETTO` 53, `B_PRIMO_SCATTO` 54, `B_CURSORE` 55, `B_VICINO` 56, `B_GRIGLIA` 57, `B_IFF` 58); il 59 è il getto. I comandi `modo_vicino` e `iff` arrivano già a `VoloProva` e oggi scrivono «NON COLLEGATO»: qui si collegano. **Liberi restano 60–63**: se ne serve uno (per esempio IRST acceso/spento, se non passa da un clic del pannello), dillo nella consegna. Il comando del casco passa per il brandeggio che c'è.
> - **IFF del Prizrak: solo Parol'** (scelta dell'utente dell'8/11, dossier 32 §8.3). L'IFF PERICOLO è del nodo 80: non farlo qui.
> - **Casco senza sguardo libero** (decisione 8): l'anello al centro della vista fissa, spostato col comando di brandeggio entro ±60° e −15…+60°, a 20°/s. Non designa a terra.
> - **Tasti** (decisione 10): `` ` `` modo vicino in ciclo, `/` interrogazione IFF, `\` griglia (c'è già).
> - **Base dell'IRST: l'OLS-27** (proposta dell'orchestratore, confermata dall'utente il 10/11): il §3.1 del progetto 08 ne usa già il telemetro (0,3–3 km contro aerei, 0,3–5 km contro il suolo) e il dossier 06 §5.3 ne usa la portata per la calibrazione (50 km in coda, 15 km di fronte [M]). Un sistema solo, coi suoi limiti: non mescolare i numeri migliori di KOLS e OLS-27.
>
> **Che cosa fare:**
> 1. **Firma IR degli aerei del mondo** (traffico, caccia NATO e del Patto, voli vivi, AWACS, elicotteri): una tabella per classe di aereo con aspetto (coda, fianco, fronte), regime (ridotto, militare, postbruciatore) e velocità, al livello del dossier 06 §5.1 e del capitolo C4: ordini di grandezza in W/sr, ognuno con la sua natura. In `data/`, non nel codice.
> 2. **IRST** (`app/irst.*`, nuovo; `data/sensori/irst.toml`): acceso dal comando IRST della cabina (oggi scollegato, voce I1 del catalogo). Scoperta per contrasto come il 06 §5.3, calibrata sulle portate del 33 §3.2; campo e finestre di ricerca col loro tempo di ciclo; trasmittanza dal meteo della missione; **le nubi sulla linea di vista lo accecano**, pioggia e foschia lo accorciano; Sole e nubi illuminate nel campo danno falsi bersagli (i numeri mancano, 33 §6: STIMA dichiarata, estratti dal generatore col seme). Inseguimento entro la sua velocità angolare; memoria 2–4 s (STIMA); il **telemetro laser** dà la distanza solo dentro la sua portata, altrimenti la traccia ha la direzione sola. Mascheramento: quello che la cellula copre, misurato sulla geometria.
> 3. **Modi di combattimento vicino** (`` ` `` in ciclo): **ВС** (fascia verticale di 3°, da −10° a +50°, aggancio in 1–3 s), **ОПТ** (cerchio di 2,5° sull'asse o sul cursore), **ШЛЕМ** (l'anello del casco), **Фи0** (solo il cercatore del missile: senza missili aria-aria fino al nodo 81 il modo c'è nel ciclo e dice che non c'è un cercatore). I numeri sono del 33 §3.3 [B]. In questo nodo designano e misurano: nessun lancio.
> 4. **HUD ATT-VOZ** (§5.1): la marca del bersaglio designato, il cerchio di ОПТ o la fascia di ВС, la distanza quando c'è e la sua sorgente; niente scala delle zone di lancio (nodo 81). L'aggancio dall'HUD di una voce d'aria (§5.1, punto 3) va all'IRST.
> 5. **Lista aria e pagina ВОЗД.** (MFD sinistro, §5.2, §3.6): le tracce dell'IRST e quelle ricevute da terra (02 §6.3), coi filtri TUTTI, CACCIA, GRANDI, ELICOTTERI, SCONOSCIUTI; stato dell'IRST (settore, scansione, aggancio, laser). **Il tipo è «ignoto» finché non si identifica** (IFF, IRST da vicino, occhio); l'oggetto vero non si mostra mai.
> 6. **IFF Parol', interrogazione** (`/`): risponde solo chi ha il Parol' (dossier 32 §7.3: nel 1986 i MiG-29 e i mezzi sovietici che lo hanno; i MiG-21 della NVA e i civili no; la NATO mai). Chi non risponde resta «ignoto»: **non diventa «nemico»**. L'interrogazione **emette** (§6.1): entra in `emette()` e la sentono gli ascoltatori di `DifesaAerea` come un emettitore in più (che cosa ne sentisse la NATO non si è trovato: STIMA dichiarata), e va nel debriefing.
> 7. **Firma ed emissioni**: IRST e casco non emettono e non li sente nessuno; il telemetro laser nel 1986 non lo sente nessuno (33 §4.1); l'IFF sì.
>
> **Regola:** `sensori_078`, spenta per i nastri < 0.78 e fuori dal nastro; con la regola spenta `` ` `` e `/` scrivono «NON COLLEGATO» come alla 0.77. Il pilota di prova non usa IRST, casco né IFF: l'impronta non dovrebbe cambiare; se cambia (per esempio perché l'HUD legge una traccia), misura e scrivi perché.
>
> **Ricerca (voce Q1 del catalogo):** per falsi bersagli dell'IRST e tempo di designazione dal casco puoi cercare documentazione pubblica, dicendolo nella consegna; quello che non si trova resta STIMA dichiarata. Settori dell'N010 e refrigerante dei cercatori sono dei nodi 80 e 81.
>
> **Filtro:** livello di gioco, §2: soglie, campi e tempi presi dai dossier, non modelli di sistemi veri. **Se una risposta viene bloccata, quel pezzo si ferma e si riferisce, senza riformulare né spostarlo.**
>
> **Prove:**
> - portata dell'IRST in coda e di fronte contro la tabella del 33 §3.2, con aria limpida e fosca; una nube sulla linea di vista; il Sole nel campo;
> - telemetro dentro e fuori portata (traccia con e senza distanza); inseguimento oltre la velocità angolare; memoria e perdita;
> - ВС, ОПТ, ШЛЕМ: aggancio dentro e fuori dalla fascia, dal cerchio, dall'anello; il casco ai suoi limiti e alla sua velocità; nessun passaggio verso terra;
> - IFF: risponde chi ha il Parol', non risponde chi non lo ha, resta «ignoto»; l'interrogazione ascoltata e nel debriefing; IRST e casco non ascoltati;
> - lista aria coi filtri; il tipo che resta ignoto;
> - la pagina ВОЗД. dentro l'MFD e le scritte dell'HUD in ATT-VOZ senza sovrapposizioni, avvisi compresi, come le prove della 0.76.1 e della 0.77.1;
> - determinismo; nastri di riferimento fedeli; impronta misurata.
>
> **Manuale:**
> - volume 1: capitolo 2 (comando IRST, pagina ВОЗД.), capitolo 3 (ATT-VOZ, modi vicini), il capitolo dei sensori o un paragrafo nuovo per IRST, casco e IFF, appendice A, mascherina e scheda comandi;
> - volume 2: C4 (firma IR degli aerei), la scheda dell'IRST e del casco, C5 per l'IFF che emette, B_sigle;
> - `A1_motore.md` §A1.3.7–§A1.3.8: le tabelle delle regole sono ferme alla 0.73.0; portale alla 0.78.0 (`effetti_074`, `carico_075`, `aggancio_076`, `guidate_077`, `correzioni_0771`, `sensori_078`);
> - gli indici dei tre volumi con la versione giusta; glossario per i termini nuovi.
>
> **Da sistemare passando** (visti dalla 0.77.1, voci D27 e P7 del catalogo): l'aiuto del selettore STAZ. (`volo_comandi.cpp`, «NON COLLEGATO … ARRIVA COL NODO 76») che è collegato dalla 0.76; gli indici del manuale fermi alla 0.77.0.
>
> **D30, da correggere qui** (solo disegno): in ATT-ZEM un avviso largo quanto il vetro attraversa la linea del nastro della quota e sfiora quello della velocità (istantanea `prova_a_mano/consegne/correzione_0771/correzione_0771_istantanee/avviso_att_zem.png`). L'avviso deve stare fra i due nastri, o comunque non sopra una scala, in ogni modo dell'HUD, ATT-VOZ compreso; il testo intero resta nel registro. La prova degli avvisi della 0.77.1 (`prove_aggancio.cpp`) controlla scritta su scritta: estendila a **scritta su scala** (nastri di velocità e quota, scala di beccheggio, scala del ПРГ, le scale nuove di questo nodo). Vale anche per i nastri di prima: è disegno, nessuna regola.
>
> **Finito vuol dire:**
> - `engine/costruisci.sh` verde;
> - impronta misurata e scritta;
> - nastri fedeli; un nastro nuovo `v0.78.0_pilota.prz` con la riga per il `LEGGIMI.txt`;
> - sezione del nodo nel README;
> - consegna in `nodo_78_consegna.md`, con le istantanee dell'HUD in ATT-VOZ (ВС, ОПТ, ШЛЕМ) e della pagina ВОЗД., i numeri nuovi con la loro natura e le voci «visto e non toccato».
>
> Niente commit, tag o push.

#### Nodo 79 — Cannone GSh-301 (0.79.0)

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi, dalla 0.76.0; invariata fino alla 0.78.1), poi:
>
> **Compito:** il cannone del Prizrak, tutto il §4 di `docs/08_progetto_puntamento_e_cannone.md` (modi, calore, acqua, usura, munizioni e nastri, mira, sportello, guasti, proietti nel mondo), con §5.1 (modo ВПУ dell'HUD), §5.2 (pagina ARMA), §5.4–§5.6, §6 (vampata, rumore, prove), §7 e la riga 79 del §8, le decisioni 2–6, 9–11 del §10 e il registro (§7 qui sotto). Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** il progetto 08 per intero; il dossier 33 §5 e §6, il 29 §3 (GSh-301, munizioni), il 27 (struttura e danno, per autoaccensione e sportello), il 31 §4.4, il 16 (schegge), il 21 §10.3; la consegna e la sezione del README dei nodi 73 (proietti a punto materiale, contenitore a ordine fisso), 74 (effetti), 75 (riga del cannone nel carico, nastro nel formato), 76 (grilletto a due scatti, ВПУ, sportello in AUTO, modo ВПУ dell'HUD, pagina ARMA), 78 (IRST col telemetro; `designato_aria()` accanto a `designato()`) e della 0.78.1 (il vetro dell'HUD); `app/volo_puntamento.cpp` (dove oggi il grilletto finisce in «NON COLLEGATO: TIRO DEL CANNONE»), `volo_hud.cpp`, `volo_mfd.cpp`, `volo_sensori.cpp`, `irst.*`, `aggancio.*`, `carico.*`, `difesa.*` (`osserva`, `osserva_colonne`, `Ascoltatore`), `prove.*`, `nucleo/armi.*`, `data/armi/{ofz30gsh,ofzt30gsh,br30gsh,bt30gsh}.toml`, `data/comandi/comandi.toml`, `app/comandi_dati.cpp`.
>
> **Già deciso, da non rifare:**
> - **Modi** (decisioni 2 e 3): ОТСЕЧКА 15 colpi e almeno 3 s fra due raffiche; АВТ fino a 3/4 della dotazione con le pause automatiche; УЧЕБ. 7 colpi.
> - **Nastri** (decisione 4): MISTO di serie senza traccianti, ALTO ESPLOSIVO, PERFORANTE, CON TRACCIANTI; colpi 0, 50, 100, 150. Si scelgono al decollo nella schermata del carico.
> - **Sportello** (decisione 5): CHIUSO non spara; AUTO si apre al primo scatto, fuoco solo a sportello aperto (0,4 s), si richiude 2 s dopo; APERTO.
> - **Bossoli e maglie trattenuti** (decisione 6); **nessun effetto dei gas sul motore**, salvo sportello danneggiato (decisione 9); **contro terra come in aria**, il limite è il calore (decisione 11).
> - **Grilletto (B3, deciso il 10/11):** su joystick e gamepad **un grilletto solo per l'arma scelta**, come sulla cloche del MiG-29: un'azione nuova dei comandi che vale `grilletto` se il ВПУ è inserito e altrimenti `sgancio`, risolta **prima** del nastro (il nastro tiene i bit 53, 54 e quello dello sgancio di oggi, nessun bit nuovo). Sul TCA va sul pulsante che oggi sgancia (il grilletto davanti), sul gamepad sul clic della levetta destra; sulla tastiera restano `Left Alt`, `Left Ctrl` e `Spazio`. Tutto rimappabile; mascherina, scheda comandi e appendice A aggiornate. La combinazione `Alt+M` a grilletto tenuto è già sistemata dal nodo 76.
> - **Radar**: non c'è fino al nodo 80. La riga «radar» fra le sorgenti di distanza resta prevista e spenta.
>
> **Che cosa fare:**
> 1. **Il cannone** (`app/cannone.*`, nuovo; `data/armi/gsh301.toml`): cadenza con la sua salita, i tre modi, il conto dei colpi e del nastro colpo per colpo, la massa che scende e il baricentro; indice della canna, acqua, pausa automatica («ПАУЗА»), autoaccensione, usura, vibrazioni sull'avionica (§4.2); i guasti del §4.6. Le estrazioni da un generatore a contatore col seme della sortita, mai dall'orologio.
> 2. **I proietti** col motore del nodo 73, nel contenitore a ordine fisso; dispersione dal seme; urto contro corpi del mondo, mezzi e aerei con gli effetti del nodo 74; traccianti come luce; inesplosi e frammenti che restano nello stato del teatro come prove (§4.7).
> 3. **La mira** (§4.4), al livello del §2: una marca sull'HUD costruita **facendo volare il proietto del gioco**, come l'indice di sgancio fa con la bomba. Sorgenti di distanza scelte da sole e scritte sull'HUD: laser dell'IRST (in aria, e contro il suolo: `max_terra_m` è nei dati e va collegato), laser della torretta, quota e beccheggio, base del bersaglio, griglia. Croce mobile con la scala della distanza; дорожка senza traccia; marca contro terra con ПР e ОТВ; griglia. **Il disegno non tocca lo stato**: croce, дорожка e marca si calcolano nel disegno; ПР e la pausa sono stato e si calcolano nel passo. Tutto dentro il vetro dell'HUD della 0.78.1 e senza coprire le scale.
> 4. **Il designato d'aria**: il cannone è il primo che lo usa. Unisci `designato_aria()` e `designato()` solo se il consenso e l'indice delle bombe restano bit per bit quelli di oggi; altrimenti lasciali accanto e dillo.
> 5. **Sportello, resistenza, rinculo** (§4.5): la resistenza dello sportello aperto, il rinculo coi suoi momenti che il fly-by-wire compensa in ritardo, i guasti dello sportello, il ghiaccio. Il rinculo si misura in una prova.
> 6. **Firma e prove** (§6): la vampata come luce per `osserva` e `osserva_colonne`, il rumore in un canale «udito» per siti e colonne, i traccianti; colpi, dove, chi ha visto o sentito nel debriefing; una raffica sentita o un proietto da 30×165 a terra entrano nella catena delle prove e dell'escalation.
> 7. **In cabina**: HUD in modo ВПУ con la mira, i colpi in quarti e in numero, «ПАУЗА», lo sportello; pagina ARMA col cannone completo (colpi, nastro, modo, sportello, indice della canna, acqua); la voce («CANNONE: PAUSA», «CANNONE CALDO», «SPORTELLO BLOCCATO», «ACQUA FINITA», «MUNIZIONI: UN QUARTO»); il suono della raffica.
>
> **Regola:** `cannone_079`, spenta per i nastri < 0.79 e fuori dal nastro: con la regola spenta il grilletto fa quello che fa alla 0.78 (apre lo sportello e dice «NON COLLEGATO»). I nastri di prima non premono il grilletto o lo premono senza fuoco: devono restare fedeli. Il pilota di prova non spara: l'impronta non dovrebbe cambiare; se cambia, misura e scrivi perché.
>
> **Ricerca (voce Q2 del catalogo):** resistenza dello sportello, dispersione della raffica, salita alla cadenza: puoi cercare documentazione pubblica, dicendolo; quello che non si trova resta STIMA dichiarata.
>
> **Filtro:** è il nodo su cui il progetto 08 §9 avverte di più. Il livello è quello di gioco del §2: una marca fatta volando il proietto del gioco, soglie e tempi dei dossier, nessuna legge di tiro più fine. **Se una risposta viene bloccata, quel pezzo si ferma e si riferisce, senza riformulare, dividere né spostarlo**; il resto del nodo va avanti solo se non dipende da quel pezzo, e la consegna dice che cosa manca.
>
> **Prove:**
> - raffiche nei tre modi, i 3 s, i 3/4, le pause; calore, acqua finita, autoaccensione e usura a seme fisso;
> - colpi e nastro colpo per colpo, massa e baricentro;
> - sportello CHIUSO, AUTO e APERTO, il ritardo di 0,4 s, la firma, la resistenza; bloccato e lento;
> - rinculo misurato (decelerazione e imbardata) e compensato;
> - marca contro terra su un bersaglio fermo: lo scarto dei colpi dentro la dispersione; croce mobile contro un bersaglio che vira; ogni sorgente di distanza e il passaggio dall'una all'altra; ПР e ОТВ;
> - urto su un corpo del mondo, un mezzo e un aereo, con l'effetto giusto per OFZ e BR;
> - vampata vista di notte, raffica sentita, proietti a terra fra le prove, debriefing;
> - il grilletto unico: col ВПУ inserito spara il cannone, senza sgancia; il nastro lo rifà uguale;
> - le scritte dell'HUD in ВПУ dentro il vetro e senza sovrapposizioni, avvisi compresi (scritta su scritta e scritta su scala); la pagina ARMA dentro l'MFD;
> - determinismo (due corse uguali bit per bit con raffiche); nastri di riferimento fedeli; impronta misurata.
>
> **Manuale:**
> - volume 1: capitolo 9 (il cannone: uso, modi, mira, limiti, che cosa costa in firma e in prove), capitolo 2 e 3 (cabina, HUD in ВПУ), capitolo del carico (nastri), appendice A, mascherina e scheda comandi (il grilletto unico);
> - volume 2: la scheda del GSh-301 e dei proietti, D1 e D2 dove cambiano, E1 per i danni, `A1_motore.md` (tabella delle regole alla 0.79.0);
> - volume 3 capitolo 7 dove parla del cannone; indici e glossario.
>
> **Finito vuol dire:**
> - `engine/costruisci.sh` verde;
> - impronta misurata e scritta;
> - nastri fedeli; un nastro nuovo `v0.79.0_pilota.prz` con la riga per il `LEGGIMI.txt`;
> - sezione del nodo nel README;
> - consegna in `nodo_79_consegna.md`, con le istantanee dell'HUD in ВПУ (croce mobile, дорожка, marca contro terra, griglia, «ПАУЗА») e della pagina ARMA, i numeri nuovi con la loro natura, le ricerche fatte e le voci «visto e non toccato».
>
> Niente commit, tag o push.

#### Nodo 80 — Radar aria-aria (0.80.0)

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi, dalla 0.76.0; invariata fino alla 0.79.0), poi:
>
> **Compito:** il radar aria-aria del Prizrak sul modello dell'N010 (decisione 7 del progetto 08: per tutto il periodo, anacronismo dichiarato), cioè la riga 80 del §8 di `docs/08_progetto_puntamento_e_cannone.md` con §3.1–§3.6 (il radar nella catena d'aggancio: stati, qualità, passaggi fra sensori, lista aria), §4.4 (la sorgente «Р» della mira del cannone), §5.1, §5.2, §5.4–§5.6 (HUD, pagine, selettori, tasti, voce), §6.1 (emissioni) e §7. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** il progetto 08 per intero; il dossier 33 §3 (radar, modi, settori, tempi) e §6, il 02 §3 e §6.3 (radar di bordo, Lazur'/Biryuza), il 06 §5; la consegna e la sezione del README dei nodi 76 (catena d'aggancio, HUD, pagina ARMA), 78 (IRST, modi vicini, casco, lista aria, pagina ВОЗД., IFF Parol', `designato_aria()`) e 79 (cannone: `calcola_mira_cannone`, sorgenti di distanza, `designato_cannone()`), e della 0.78.1 (vetro dell'HUD); `nucleo/radar.*` (il radar che c'è già per i siti: equazione, lobi, `Radar::chi_copre`, notch se c'è), `app/aggancio.*`, `irst.*`, `volo_sensori.cpp`, `volo_cannone.cpp`, `volo_hud.cpp`, `volo_mfd.cpp`, `volo_comandi.cpp` (i comandi ancora «NON COLLEGATO»: IFF PERICOLO, PUL), `difesa.*` (`Ascoltatore`, `DatiRelyef`, l'IFF ascoltato del nodo 78), `caccia.*` (la Beryoza e la reazione), `avionica.*` (POT.RID del 0.72.4), `data/sensori/`, `data/radar/`.
>
> **Già deciso, da non rifare:**
> - **Modello N010**, antenna a fessure, per tutto il periodo; i numeri dal dossier 33 §3 e dal 02 §3, con la loro natura ([M], [B], STIMA). I limiti veri restano: non si allarga il settore né la portata perché farebbe comodo.
> - **Modi**: ОБЗ (scoperta), СНП (inseguimento durante la scansione, fino a 10 tracce), РНП (inseguimento continuo di una), АТК; ЗРП. Gli stati comuni sono quelli del §3.3 (CERCA, INSEGUE, AGGANCIATO, MEMORIA, PERSO).
> - **Passaggi** (§3.5): IRST → radar per avere la distanza lontano (0,5 s; da lì si emette); radar → IRST per smettere di emettere (0,5–1 s, se l'IRST lo vede); casco → radar. **Radar → terra non si passa**: nessun modo aria-superficie del radar.
> - **Il radar parte spento** e in silenzio, come la leva dell'IRST: accenderlo è una scelta del pilota e ha un prezzo. Le missioni sono a basso profilo: ogni emissione è ascoltata e scritta nel debriefing, ed entra nella catena delle prove e dell'escalation come le altre.
> - **Il designato d'aria resta accanto a quello di terra** (catalogo D36): si uniscono col nodo 81. Il radar scrive in `designato_aria()` come l'IRST.
> - **Nessun missile**: i missili aria-aria sono il nodo 81. Qui il radar scopre, insegue, aggancia, misura, dà la distanza al cannone e illumina solo come emissione ascoltata. Le zone di lancio e il trapezio non si fanno.
> - **I caccia NATO non hanno ancora RWR né armi vere** (nodo 82): qui serve solo il gancio (chi è agganciato lo «sa», come dato che il nodo 82 leggerà).
>
> **Che cosa fare:**
> 1. **Il radar** (`app/radar_bordo.*`, nuovo; `data/radar/prizrak_radar.toml`): scansione a barre nel settore scelto, tempo di quadro, portata di scoperta e d'aggancio per firma e aspetto (in avvicinamento e in allontanamento), guardando in alto e in basso col clutter del suolo, la tacca Doppler (notch) per chi vola al traverso, la linea di vista col terreno. Riusa `nucleo/radar.*` dove serve invece di una seconda equazione. Estrazioni solo dal generatore a contatore col seme della sortita.
> 2. **Modi e tracce**: ОБЗ, СНП fino a 10 tracce con la loro qualità, РНП su una, АТК, ЗРП; tempi d'aggancio dal dossier; memoria e perdita. Le tracce entrano nella lista aria e nella pagina ВОЗД. del nodo 78, distinte per sorgente; con l'IFF Parol' restano amico, ignoto, e la classe (mai il tipo, come l'IRST, salvo ciò che il radar vero dà).
> 3. **Settori e potenza ridotta**: la scelta del settore in azimut e in elevazione e del numero di barre; la potenza ridotta (POT.RID c'è dal 0.72.4: collegala al radar) che accorcia la portata e la distanza a cui si è ascoltati.
> 4. **Emissione**: il radar acceso è sentito dagli ascoltatori NATO come il Relyef (lobo principale e lobi laterali, distanza per potenza), in scoperta e in aggancio; la Beryoza dei caccia amici e dei «nostri» lo sente; chi è agganciato riceve il segnale d'aggancio. Tutto nel debriefing («il radar è stato ascoltato per … s da …») e nelle prove.
> 5. **La mira del cannone dal radar**: la sorgente «Р» del nodo 79, oggi prevista e spenta, si accende col radar agganciato (±10 m, §4.4), col suo posto nell'ordine delle sorgenti.
> 6. **In cabina**: il comando **PUL** (va trovato un posto nel cockpit: oggi non l'ha) e l'**IFF PERICOLO** (voce I1 del catalogo); il selettore del modo e del settore; HUD in ATT-VOZ con le tracce del radar, il settore, l'emissione accesa ben visibile; pagina ВОЗД. col quadro del radar (distanza–azimut, tracce, settore, modo); pagina RCS con «radar in emissione»; la voce. Tutto dentro il vetro dell'HUD e senza sovrapposizioni: l'HUD in ATT-VOZ e in ВПУ è già affollato (catalogo D33 e D39), quindi **aggiungi il minimo** e segnala che cosa resta stretto; il riordino d'insieme è la correzione 0.80.1, non tua.
> 7. **Guasti e danni**: il radar è un apparato dell'avionica (alimentazione, raffreddamento, guasto, danno al muso), a differenza dell'IRST di oggi (D34: se è poco lavoro, porta anche l'IRST fra gli apparati, dietro la regola nuova; se no lascialo e dillo).
>
> **Regola:** `radar_080`, spenta per i nastri < 0.80 e fuori dal nastro: con la regola spenta PUL e IFF PERICOLO dicono «NON COLLEGATO» come alla 0.79. Tasti e bit: usa i bit liberi 60–63 solo se servono comandi nuovi in volo, e dichiarali; i nastri di prima devono restare fedeli. Il pilota di prova non accende il radar: l'impronta non dovrebbe cambiare; se cambia, misura e scrivi perché.
>
> **Ricerca (voce Q1 del catalogo):** settori, barre, tempi di quadro e d'aggancio dell'N010 e dell'N019: puoi cercare documentazione pubblica, dicendolo; quello che non si trova resta STIMA dichiarata.
>
> **Filtro:** il livello è quello di gioco del §2 del progetto 08: equazione radar semplice, portate e tempi dei dossier, niente tecniche di elaborazione del segnale né contromisure (nodo 83). **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.** Il resto del nodo va avanti solo se non dipende da quel pezzo, e la consegna dice che cosa manca.
>
> **Prove:**
> - portata di scoperta e d'aggancio contro le tabelle dei dossier, per firma e aspetto; guardando in basso; il notch; il terreno che copre;
> - scansione, settori e barre, tempo di quadro; СНП con più di 10 bersagli; РНП, memoria, perdita; ЗРП;
> - passaggi IRST → radar e radar → IRST coi loro tempi; casco → radar; radar → terra rifiutato;
> - potenza ridotta: portata e distanza d'ascolto;
> - emissione ascoltata in scoperta e in aggancio, lobi, debriefing e prove; il radar spento non è sentito da nessuno;
> - la sorgente «Р» nella mira del cannone e il passaggio dall'una all'altra;
> - PUL e IFF PERICOLO collegati; guasto e danno del radar;
> - le scritte dell'HUD e la pagina ВОЗД. dentro vetro e MFD, senza sovrapposizioni (scritta su scritta e scritta su scala), avvisi compresi;
> - determinismo (due corse uguali bit per bit col radar acceso); regola spenta; nastri di riferimento fedeli; impronta misurata.
>
> **Manuale:**
> - volume 1: il radar nei capitoli di cabina, HUD, sensori e armi (uso, modi, settori, che cosa costa accenderlo), appendice A, sigle, mascherina e scheda comandi;
> - volume 2: la scheda del radar, le portate misurate nel gioco, le emissioni, `A1_motore.md` (tabella delle regole alla 0.80.0);
> - volume 3 dove parla del radar e dell'anacronismo dichiarato; indici e glossario.
>
> **Finito vuol dire:**
> - `engine/costruisci.sh` verde;
> - impronta misurata e scritta;
> - nastri fedeli (i 19 di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz`); un nastro nuovo `v0.80.0_pilota.prz` con la riga per il `LEGGIMI.txt`;
> - sezione del nodo nel README;
> - consegna in `nodo_80_consegna.md`, con le istantanee (HUD col radar in ОБЗ, СНП e РНП, pagina ВОЗД. col quadro, pagina RCS con l'emissione, mira del cannone con «Р»), i numeri nuovi con la loro natura, le ricerche fatte, le scelte tue da guardare e le voci «visto e non toccato».
>
> Niente commit, tag o push.

#### Correzione 0.80.1 — Riordino dell'HUD e prove del radar

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi, invariata fino alla 0.80.0), poi:
>
> **Compito:** una correzione di **disegno e di prove**, senza comportamento nuovo. Chiude le voci D33, D39, D42 e D44 di `docs/09_catalogo_e_percorso.md` e le voci «HUD stretto» della consegna del nodo 80.
>
> **Da leggere:** le voci D33, D39, D41–D44 del catalogo; le consegne dei nodi 78, 79 e 80 e della 0.78.1 in `prova_a_mano/consegne/` (le parti sull'HUD e il «non verificato da una prova»), con le loro istantanee; `volo_hud.cpp`, `volo_puntamento.cpp` (riquadro del ВПУ, ПР e ОТВ), `volo_sensori.cpp`, `volo_radar_bordo.cpp`, `volo_cannone.cpp` (`disegna_mira_cannone`), `volo_mfd.cpp` (pagina RCS), `testo.hpp`, `cockpit.cpp` (`vetro_hud`); le prove dell'HUD che ci sono (scritta su scritta, scritta su scala) in `prove_hud.cpp`, `prove_aggancio.cpp`, `prove_sensori.cpp`, `prove_cannone.cpp`, `prove_radar_bordo.cpp`.
>
> **Che cosa fare:**
> 1. **Un disegno d'insieme dell'HUD**, uguale in tutti i modi (NAV, ATT-ZEM, ATT-VOZ, ВПУ, ПРГ): zone fisse e dichiarate per (a) le righe di stato dei sensori e dell'arma, (b) gli avvisi e la voce, (c) la simbologia di mira al centro, (d) le scale. **Il centro resta libero**: niente scritte sopra la croce di mira, la marca, il cerchio di ОПТ, la fascia di ВС, la linea dell'orizzonte e la scala di beccheggio. In particolare: il riquadro del ВПУ del nodo 76 via da sopra la scala di beccheggio (D39); gli avvisi lunghi non attraversano più fascia, cerchio né orizzonte (D33); «RADAR: EMISSIONE» e «RADAR: AGGANCIATO» via dal centro; IRST e radar agganciati insieme leggibili (due righe di stato, e una marca per ciascuno o una sola con la sorgente scritta: scegli e dillo); il settore del radar disegnato e non solo scritto, se ci sta senza affollare. L'emissione accesa deve restare **ben visibile**. Abbrevia le scritte dove serve, tenendole comprensibili e aggiornando appendice B e manuale.
> 2. **Pagina RCS (D44)**: le colonne KM e M² non si toccano mai, con firme fino a cinque cifre. **Verifica la firma** dell'istantanea `pagina_rcs_emissione.png` del nodo 80 (284,9 m² con le baie aperte, 2436 per il PAR): dimmi da dove viene (baie, incendio del motore, aspetto, scena di prova) e se è il valore che il modello dà anche alla 0.79; **non correggerla**, riferisci.
> 3. **Prove mancanti del radar (D42)**, senza cambiare il codice se passano: l'emissione ascoltata in aggancio da un ascoltatore di terra (grado 6); il guasto per tempo d'emissione in un volo; la pioggia sulla portata; il radar col cielo vero del calendario; l'aggancio di una traccia del radar dal cursore dell'HUD; le righe del debriefing per agganciati e avvisatori e l'evento del PERICOLO; **registrazione e rigioco di un nastro col radar acceso** (fedele). Se una prova scopre un difetto vero, **non correggerlo in silenzio**: se la correzione cambia lo stato va dietro la regola `correzioni_0801` (spenta per i nastri < 0.80.1), e lo scrivi nella consegna.
> 4. **Prove del disegno**: per ogni modo dell'HUD e per le combinazioni peggiori (IRST e radar agganciati, cannone in ВПУ con radar e avviso lungo e voce, ПРГ con avviso, atterraggio con la guida e un avviso), nessuna scritta su scritta, nessuna scritta su scala, nessuna scritta sulla simbologia centrale, tutto dentro il vetro.
>
> **Vincoli:** il disegno non tocca lo stato; nessun tasto né bit nuovo; i limiti e i comportamenti dei nodi 76–80 non cambiano (le scelte D41 restano come sono); l'impronta non deve cambiare e i nastri devono restare fedeli.
>
> **Filtro:** se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.
>
> **Manuale:** capitoli dell'HUD e della cabina del volume 1, §9.14–§9.16 dove mostrano o descrivono la posizione delle scritte, appendice B (sigle), `A1_motore.md` (versione e, se serve, la regola).
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata; i 20 nastri di riferimento e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.80.1_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.80.1; sezione nel README; consegna `correzione_0801_consegna.md` con le **istantanee prima e dopo affiancate** per ogni modo e combinazione (cartella `correzione_0801_istantanee/`, PNG), lo schema delle zone dell'HUD, l'esito di ogni prova di D42, la risposta sulla firma, le scelte tue e il «visto e non toccato».
>
> Niente commit, tag o push.

#### Nodo 81 — Missili aria-aria (0.81.0)

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi, dalla 0.76.0; invariata fino alla 0.80.1), poi:
>
> **Compito:** i missili aria-aria del Prizrak nella catena d'aggancio: la riga 81 del §8 di `docs/08_progetto_puntamento_e_cannone.md`, con §3.1–§3.6 (cercatori delle armi, stati, passaggi), §5.1 (ATT-VOZ: marca, scala della distanza con Dр макс, Dр2 макс, Dр мин, ПР, ОТВ), §5.2, §5.3 (il casco che designa al cercatore), §5.4–§5.6, §6 (emissioni e firma) e §7; il dossier 29 §2, §4 (aria-aria), §12, §13 (baie e lanciatori) e §15. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** il progetto 08 per intero; i dossier 29 (come sopra), 33 §3 (cercatori, casco, tempi), 17 §1.2 e §4.1 (sgancio dalle baie, trapezio, espulsione), 06 §5 (firma IR), 31 (effetti delle testate a frammentazione sugli aerei, per quel che serve); la consegna e la sezione del README dei nodi 73 (balistica, `nucleo/armi.*`, guide lette dai file), 74 (effetti), 75 (carico, baie, `per_baia`, `lanciatore`), 76 (catena d'aggancio, ПР e ОТВ), 77 (guidate aria-superficie: aggancio prima del lancio dalla baia aperta, `guidate.*`: il modello da seguire), 78 (IRST, modi vicini, Фи0, casco, firma IR, `designato_aria()`), 79 (cannone, `designato_cannone()`, colpi sugli aerei), 80 (radar: РНП, `zona_lancio()` vuota, `agganciati_dal_radar()`, illuminazione come emissione) e della 0.80.1 (**le zone dell'HUD**: `zone_hud`, `impagina_hud`); `data/armi/{r27r,r73,r60m,r13m}.toml`, `data/armi/FORMATO.md`; `app/guidate.*`, `volo_guidate.cpp`, `irst.*`, `radar_bordo.*`, `volo_sensori.cpp`, `volo_radar_bordo.cpp`, `carico.*`, `scena_carico.cpp`, `caccia.*`, `traffico_aereo.*`, `voli_vivi.*`, `prove.*`, `difesa.*`.
>
> **Già deciso, da non rifare:**
> - **Il lotto** (decisione dell'utente del 10/11/2026, voce B1): **R-27R** dalla baia principale con l'eiettore AKU-470 (vero); **R-73** e **R-60M** dalle baie laterali sul **trapezio a rotaia**, che è parte dell'aereo inventato (precedente reale: le baie laterali dell'F-22) e va **dichiarato finzione** nel manuale e nei dati, com'è già. **R-13M fuori dal carico**: chiede anche il freon dal trapezio, un'invenzione in più. Restano il suo file e la lettura dei dati; nella schermata del carico non si sceglie. R-27T e R-24 erano già fuori (8/11).
> - **Aggancio prima del lancio**, sempre: il cercatore IR aggancia sulla rotaia col trapezio fuori (porta aperta circa 3 s per un R-73, PROPOSTA del 29 §13); l'R-27R vuole il radar in РНП che illumina per tutto il volo del missile (inerziale all'inizio, poi semiattivo: 29 §4). Nessun aggancio dopo il lancio.
> - **I limiti veri restano**: campo e velocità d'inseguimento dei cercatori, carico massimo, tempi di volo, autodistruzione, fuori asse dell'R-73 col casco e dell'R-60M senza. Una zona di lancio non si allarga perché farebbe comodo.
> - **Niente contromisure** (nodo 83) e **niente armi né IA di reazione dei caccia NATO** (nodo 82): qui il bersaglio vola il suo piano. Serve solo il gancio: un aereo colpito cade o resta danneggiato (D38 e il «non cadono» del nodo 79 si chiudono qui per i voli del mondo), e chi è stato agganciato o illuminato lo «sa» come dato per il nodo 82.
> - **Natura delle missioni**: abbattere un aereo in pace è l'escalation, cioè il fallimento. Ogni lancio è una prova pesantissima (rottami con le marche, missile sovietico a terra, radar che illumina ascoltato). Il gioco lo permette e lo fa pagare.
>
> **Che cosa fare:**
> 1. **I missili nel motore** (`nucleo/armi.*` e i file dei dati): spinta e resistenza (voce B5: l'R-27R oggi arriva a Mach 2,5 contro i 4,5 dichiarati, va tarato con la guida), guida proporzionale al livello di gioco del 08 §2, limiti del cercatore, spoletta di prossimità e testata, autodistruzione. Le guide lette e senza comportamento che servono qui (B7: `ir`, `comando_sar` per l'illuminazione semiattiva, `[[stadi]]` se servono) prendono comportamento; le altre restano e lo dici.
> 2. **Lancio dalle baie**: trapezio laterale (porta, uscita, aggancio sulla rotaia, accensione, rientro) coi suoi tempi, la sua firma a porta aperta e i suoi guasti; espulsione dell'R-27R con l'AKU-470 e accensione sotto l'aereo; limiti di g, velocità e assetto al lancio; massa e baricentro che cambiano.
> 3. **L'aggancio del cercatore** nella catena: designazione da IRST, radar, casco (ШЛЕМ) e asse (Фи0, che oggi c'è nel ciclo ma senza missile), coi tempi del 33; il tono del cercatore in cuffia; perdita dell'aggancio (Sole, nubi, fondo caldo del suolo, fuori campo).
> 4. **Zone di lancio**: `zona_lancio()` piena. Dр макс, Dр2 макс (contro bersaglio che manovra), Dр мин **misurate facendo volare il missile del gioco** contro il bersaglio designato (come l'indice di sgancio con la bomba e la mira col proietto), per quota, velocità, aspetto; sulla scala della distanza dell'HUD, **dentro le zone della 0.80.1** e senza scritte al centro; ПР e ОТВ nel passo, il disegno non tocca lo stato; ЗРП del radar.
> 5. **Il designato unico (D36)**: dietro la regola del nodo, `designato()` e `designato_aria()` diventano una cosa sola, con le bombe che restano bit per bit quelle di oggi quando il designato è di terra. Se non si riesce senza cambiare le bombe, lasciali accanto e dillo.
> 6. **Il radar stabilizzato (D45)**: dietro la regola del nodo, la scansione è riferita all'orizzonte e non all'asse dell'aereo, entro i limiti meccanici dell'antenna; il centro del settore resta comandato dal pilota.
> 7. **Esiti**: aereo colpito (danni per componenti al livello che c'è: caduta, danno, mancato), rottami e missile a terra nello stato del teatro e nella catena delle prove; debriefing (lanci, distanze, esiti, chi ha visto e sentito); reazione del mondo che c'è già (allerta, escalation).
> 8. **In cabina**: schermata del carico (i tre missili nelle loro baie, R-13M non selezionabile), pagina ARMA, selettore delle stazioni, voce, suoni (tono del cercatore, lancio); manuale. **Indici dei volumi e volume 3** vanno allineati anche per la 0.80.1 (catalogo D46).
>
> **Regola:** `aria_aria_081`, spenta per i nastri < 0.81 e fuori dal nastro: con la regola spenta i missili aria-aria nel carico dicono quello che dicono alla 0.80, `designato()` e il radar restano com'erano. Nessun bit nuovo se basta il pulsante di lancio che c'è; se serve, i bit liberi 60–63, dichiarati. Il pilota di prova non lancia: l'impronta non dovrebbe cambiare; se cambia, misura e scrivi perché.
>
> **Ricerca (voce Q3 del catalogo):** spinte e resistenze dei missili, volo guidato dell'R-73, corsa e velocità dell'AKU-470: puoi cercare documentazione pubblica, dicendolo; quello che non si trova resta STIMA dichiarata.
>
> **Filtro:** è, col 77, il nodo più esposto. Il livello è quello di gioco del 08 §2: punto materiale con spinta e resistenza, navigazione proporzionale semplice, soglie e tempi dei dossier, zone misurate volando il missile del gioco; **nessuna legge di guida più fine, nessun dettaglio di cercatori, spolette o testate oltre ciò che serve al comportamento in gioco**. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.** Il resto del nodo va avanti solo se non dipende da quel pezzo, e la consegna dice che cosa manca.
>
> **Prove:**
> - ogni missile: velocità e portata contro le tabelle del dossier (in coda, di fronte, in quota e bassi), autodistruzione, limiti del cercatore; l'R-27R che perde l'illuminazione (radar spento, bersaglio nella tacca Doppler, fuori dai limiti dell'antenna);
> - trapezio ed espulsione coi tempi, la firma a porta aperta, i guasti; limiti di lancio; massa e baricentro;
> - aggancio del cercatore da ogni sorgente (IRST, radar, casco, asse) coi tempi; perdita per Sole, nubi e fondo;
> - zone di lancio: un lancio a Dр макс contro un bersaglio che non manovra arriva, oltre no; a Dр2 макс arriva anche se manovra; sotto Dр мин non arma; ПР e ОТВ coerenti;
> - il designato unico con le bombe bit per bit; il radar stabilizzato (il caso del D45: bersaglio alla stessa quota a muso alto, tenuto);
> - un volo del calendario colpito: cade, rottami e missile fra le prove, debriefing, escalation;
> - R-13M non selezionabile nel carico e il suo file ancora leggibile;
> - HUD e pagine dentro le zone della 0.80.1, senza sovrapposizioni;
> - determinismo (due corse uguali bit per bit con lanci); **un nastro registrato con un lancio e rigiocato fedele**; regola spenta; nastri di riferimento fedeli; impronta misurata.
>
> **Manuale:**
> - volume 1: capitolo 9 (i missili aria-aria: uso, modi, zone, che cosa costa un lancio), carico, cabina e HUD, appendici A e B, mascherina e scheda comandi se cambiano;
> - volume 2: **D3 nuovo (aria-aria)**, voce P2 del catalogo, le schede dei tre missili, il trapezio e l'eiettore con la finzione dichiarata, `A1_motore.md`;
> - volume 3 capitolo 7 e dove serve; indici dei tre volumi e glossario, compreso l'arretrato della 0.80.1.
>
> **Finito vuol dire:**
> - `engine/costruisci.sh` verde;
> - impronta misurata e scritta;
> - nastri fedeli (i 21 di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz`); un nastro nuovo `v0.81.0_pilota.prz` con la riga per il `LEGGIMI.txt`;
> - sezione del nodo nel README;
> - consegna in `nodo_81_consegna.md`, con le istantanee (HUD con la scala della distanza e le zone per R-27R, R-73 e R-60M, ПР, casco con l'R-73, schermata del carico, pagina ARMA, vista esterna d'un lancio dal trapezio e d'uno dall'eiettore), le portate misurate nel gioco contro le tabelle, i numeri nuovi con la loro natura, le ricerche fatte, le scelte tue da guardare e il «visto e non toccato».
>
> Niente commit, tag o push.

#### Nodo 82 — Armi e reazione NATO (0.82.0)

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi, dalla 0.76.0; invariata fino alla 0.81.0), poi:
>
> **Compito:** dare alla NATO armi vere e una reazione coerente: i caccia con missili e cannone e con un avvisatore radar, le difese terra-aria che oggi mancano, il corto raggio e le colonne che sparano, tutto con traiettoria vera nel motore balistico del nodo 73 e con gli effetti del nodo 74, sotto le regole d'ingaggio del dossier 30 §8. Chiude per la parte NATO la voce D19 (fuoco dei caccia: esito senza traiettoria). Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** dossier 30 per intero (§2 reparti, §3 aria-aria, §4 medio e lungo raggio, §5–§6 corto raggio e armi leggere, §7 sensi e tempi, **§8 dottrina e schema**, §9 scorte, §10), 23 §3 (polizia dell'aria, QRA, identificazione a vista) e §8.1 (i quattro valori), 31 (effetti sul Prizrak), 04 §2 e §4 (HAWK, rete), 06 §3 (escalation, civili); le consegne e le sezioni del README dei nodi 73, 74, 77 (Kh-58 e radar bersaglio), 79 (cannone, proietti, colpi sugli aerei), 80 (emissioni di bordo, «chi è agganciato lo sa»), 81 (missili aria-aria: `aria_aria.*`, esito sull'aereo, `CalendarioAereo::danneggiato`, il gancio lasciato per questo nodo); `data/armi/` (`mim23b.toml`, `FORMATO.md`), `app/difesa.*`, `caccia.*`, `colonne.*`, `voli_vivi.*`, `traffico_aereo.*`, `prove.*`, `danni_mondo.*`, `nucleo/armi.*`; `docs/09` alle voci B82, B7, B9, B10, B11, D19, D37, D43, D49, D50, D51, C10.
>
> **Già deciso, da non rifare:**
> - **Lo schema pace / allerta / guerra è quello del dossier 30 §8.2**, coi suoi ritardi, come PROPOSTA DI GIOCO dichiarata (voce C10, parte NATO: accettata dall'orchestratore il 10/11/2026 perché coincide con la natura delle missioni; l'utente può cambiarla). Il gioco sta quasi sempre nella colonna «pace»: i SAM inseguono e non sparano, i caccia identificano e scortano e **non sparano mai**, il corto raggio è in caserma, **l'autodifesa c'è sempre** (chi è attaccato risponde subito), l'autorizzazione al fuoco dei caccia non arriva entro la missione. Le colonne «allerta» e «guerra» si raggiungono con l'escalation che c'è già (06 §3) e coi ritardi della tabella. «Lo si segue e non si spara»: in WEAPONS TIGHT un aereo basso e non identificato si riferisce alla rete, non si ingaggia.
> - **Il Prizrak deve uscirne meglio per i sensori, non per un `p_colpo`** (30 §10.1): radar, cercatori e occhi lo vedono secondo la sua firma coi modelli che ci sono; niente probabilità di colpire scontata a mano. I limiti veri delle armi restano: nessuna si allarga né si stringe perché farebbe comodo.
> - **Niente contromisure** (chaff, bengala, disturbo: nodo 83) e **niente difese del Patto** (nodo 84). Qui serve solo il gancio: ogni missile dice che guida ha e che cosa lo ingannerebbe, come dato per il nodo 83.
> - **Il Rapier è fuori**: fuori settore, e la sua ricerca si fermò su un filtro (30 §10.3). Non lo cerchi e non lo fai.
> - **Il traffico civile colpito per errore** (E5, F18) non è di questo nodo: non impedirlo nel codice (un'arma colpisce ciò che incontra), ma regole, conseguenze e identificazione arrivano dopo il nodo 84.
>
> **Che cosa fare, in quest'ordine di priorità** (se non arrivi in fondo, fermati a un punto intero e dillo: meglio tre parti finite che cinque a metà):
> 1. **Formato e dati** (B11, B7): le armi NATO in `data/armi` con le chiavi che mancano secondo il 30 §10.2, al livello che serve al comportamento: guida `ir` (già viva dal nodo 81), `sar` con l'illuminatore del caccia che deve tenere l'aggancio, `comando_vista` e `comando_sar` per le armi a linea di vista (il missile si perde se chi punta perde il bersaglio), `[[stadi]]` o lancio con velocità iniziale per il Nike, i cannoni col formato del nodo 79. Ogni valore con fonte e confidenza del dossier o STIMA dichiarata. Lotto: AIM-9L/M, AIM-7F/M, Sky Flash solo se il FGR.2 è nel teatro del gioco; M61 e gli altri cannoni d'aereo; Nike Hercules, Patriot; Roland 2, Chaparral, Stinger, Redeye, Gepard, Vulcan; armi leggere di reparto.
> 2. **I caccia** (`caccia.*`): armi vere al posto dell'esito senza traiettoria; scelta dell'arma per distanza e aspetto; il radar di bordo che illumina per l'AIM-7; il cannone; scorte del 30 §9. **RWR dei caccia**: chi è agganciato o illuminato dal Prizrak lo sa (il gancio dei nodi 80 e 81, D43) e reagisce secondo lo stato: in pace riferisce e manovra per difendersi, non spara salvo autodifesa dopo un lancio contro di lui. **Reazione al missile visto** (fumo, fiamma, avviso del gregario): manovra evasiva al livello di gioco. **D49**: caccia della reazione ed E-3 colpiti cadono o rientrano danneggiati secondo l'esito del nodo 81; un volo del calendario danneggiato devia e atterra al campo più vicino invece di continuare il suo piano.
> 3. **SAM a medio e lungo raggio** (`difesa.*`): Nike Hercules e Patriot accanto all'HAWK, coi sensori, i tempi del 30 §7, i bersagli contemporanei e le scorte e ricariche del §9; **i radar che si spengono contro la Kh-58** (chi vede il lancio antiradar, con che ritardo, per quanto resta spento: STIMA dichiarata); **B10**: l'illuminatore dell'HAWK che può agganciare l'eco sbagliata fra due vicine.
> 4. **Corto raggio e colonne**: Roland, Chaparral, Gepard, Vulcan, squadre Stinger e Redeye coi loro sensi (radar proprio, FAAR via radio, occhi), l'identificazione a vista, i tempi e le scorte; le colonne e i reparti che rispondono con le armi di reparto **solo se attaccati o su ordine**. In pace sono in caserma: nel teatro compaiono in posizione solo in allerta e in guerra, coi ritardi della tabella.
> 5. **D37**: un carro colpito alle parti esterne da proietti leggeri è **immobilizzato**, non relitto; `Colonne` distingue i due stati (dietro la regola).
> 6. **B9**: l'eco del missile del Prizrak e l'avvistamento della fiamma entrano nella catena delle prove e nel debriefing (in parte fatto dal nodo 81: completa e prova quello che manca, D50).
> 7. **Esiti sul Prizrak**: colpi e schegge delle armi nuove coi danni per componenti del nodo 74 e del 31; avvisi in cabina che ci sono (SPO-15 per i radar che illuminano; **nessun avvisatore di lancio nuovo**: è del nodo 83); debriefing che dice chi ha sparato, con che cosa, da dove e perché gli era permesso.
>
> **Regola:** `nato_082`, spenta per i nastri < 0.82 e fuori dal nastro: con la regola spenta caccia, difese e colonne fanno quello che fanno alla 0.81.0. Nessun bit nuovo sul nastro (non ci sono comandi nuovi del pilota). **Il pilota di prova sgancia una bomba**: con l'autodifesa e i tempi nuovi l'impronta **può cambiare**. Misurala; se cambia, scrivi passi, esito, voto e perché, e controlla che con la regola spenta resti `B11DD66B7D36DB3C`.
>
> **Ricerca (voce Q4 del catalogo):** limiti di carico, campi dei cercatori, inviluppi, tempi di ricarica: puoi cercare documentazione pubblica, dicendolo; quello che non si trova resta STIMA dichiarata e tarata sul comportamento (velocità e tempi pubblicati, percentuali di colpi storiche del 30 §10.1 contro bersagli normali).
>
> **Filtro:** nodo esposto come il 77 e l'81. Il livello è quello di gioco del piano §2 e del progetto 08 §2: punto materiale con spinta e resistenza, la navigazione proporzionale che c'è, guida a comando come linea di vista semplice, soglie e tempi dei dossier; **nessuna legge di guida più fine, nessun dettaglio di cercatori, spolette o testate oltre ciò che serve al comportamento in gioco**. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.** Il resto del nodo va avanti solo se non dipende da quel pezzo, e la consegna dice che cosa manca.
>
> **Prove:**
> - ogni arma nuova: velocità, portata e tempo di volo contro i numeri del dossier; perdita della guida quando chi illumina o punta perde il bersaglio; autodistruzione; scorte e ricarica;
> - lo schema: in pace nessuno spara a un Prizrak che non attacca, per quanto visto (SAM che inseguono, caccia che scortano); il sito attaccato risponde subito; gli altri passano a TIGHT coi ritardi; allerta e guerra coi loro stati; «lo si segue e non si spara»;
> - i caccia: scelta dell'arma, illuminazione tenuta e persa, cannone, RWR (agganciato dal Prizrak: lo sa e reagisce), reazione al missile visto, scorte finite; un caccia e un E-3 colpiti (D49), un volo del calendario danneggiato che devia e atterra;
> - Nike e Patriot: tempi, bersagli contemporanei; radar spento contro la Kh-58 e riacceso; B10;
> - corto raggio: ognuno col suo senso (radar, radio, occhi), di giorno e di notte, con nubi; le colonne che rispondono solo se attaccate;
> - D37: carro immobilizzato e carro relitto;
> - il Prizrak a bassa firma contro lo stesso profilo volato da un bersaglio di firma normale: la differenza viene dai sensori (distanze di scoperta e d'aggancio), non da una probabilità;
> - danni sul Prizrak per ogni famiglia d'arma; debriefing;
> - determinismo (due corse uguali bit per bit con fuoco NATO); **un nastro registrato con un ingaggio e rigiocato fedele**; regola spenta bit per bit; nastri di riferimento fedeli; impronta misurata.
>
> **Manuale:**
> - volume 1: il capitolo delle minacce e della difesa aerea (che cosa spara, quando, e come si evita che succeda), il capitolo della firma dove cambia, debriefing; appendici se serve; mascherina e scheda comandi invariate (nessun tasto nuovo: dillo);
> - volume 2: le schede delle armi NATO e lo schema d'ingaggio con la PROPOSTA DI GIOCO dichiarata, `A1_motore.md`, danni;
> - volume 3: reparti e armi NATO del 1986, regole d'ingaggio in pace coi casi storici del dossier; indici dei tre volumi e glossario.
>
> **Finito vuol dire:**
> - `engine/costruisci.sh` verde;
> - impronta misurata e scritta (con la regola accesa e spenta);
> - nastri fedeli (i 22 di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz`); un nastro nuovo `v0.82.0_pilota.prz` con la riga per il `LEGGIMI.txt`;
> - versione 0.82.0 e sezione del nodo nel README;
> - consegna in `nodo_82_consegna.md`, con le istantanee (un caccia che lancia visto da fuori, un SAM nuovo in volo, un pezzo a corto raggio che spara, SPO-15 e cabina sotto illuminazione, debriefing con chi ha sparato), la tabella delle armi misurate nel gioco contro i dossier, lo schema com'è nel codice, i numeri nuovi con la loro natura, le ricerche fatte, che cosa della lista di priorità è finito e che cosa no, le scelte tue da guardare e il «visto e non toccato».
>
> Niente commit, tag o push.

#### Correzione 0.82.1 — Prestazioni degli AIM e prove mancanti del nodo 82

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.82.0), poi:
>
> **Compito:** chiudere quello che il nodo 82 ha lasciato aperto (voci D52, D53 e D54 del catalogo, Q4), prima del nodo 83. Richiesta dell'utente dell'11/11/2026: «soprattutto le incoerenze tecniche e di prestazioni degli AIM». Lavori nel tuo worktree, sul ramo della correzione.
>
> **Da leggere:** `prova_a_mano/consegne/nodo_82/nodo_82_consegna.md` (nella cartella principale del progetto, fuori da git) per intero; la sezione del nodo 82 nel README del motore; dossier 30 §3 e §10; `data/armi/aim9l.toml`, `aim9m.toml`, `aim7f.toml`, `aim7m.toml`, `skyflash.toml`, `FORMATO.md`; `engine/app/nato*.{hpp,cpp}`, `volo_nato.cpp`, `caccia.*`; `engine/test/prove_nato*.cpp`; `tools/armi/traiettorie.py`; `docs/09` alle voci D52, D53, D54, Q4.
>
> **Che cosa fare, in quest'ordine:**
> 1. **Prestazioni degli AIM (Q4).** Oggi nel gioco l'AIM-9L/M fa Mach 2,74 al livello del mare e **3,45 a 9000 m** lanciato a Mach 0,9, contro «Mach 2,5+» del dossier; l'AIM-7F/M fa **Mach 3,12** da Mach 0,9 a 9000 m (3,70 da Mach 1,4) contro Mach 4; lo Sky Flash 3,66. Il nodo 82 non ha fatto ricerca in rete. **Cerca documentazione pubblica** (schede dei costruttori e delle forze armate, Standard Aircraft/Missile Characteristics declassificate, storie ufficiali, enciclopedie tecniche) per: massa al lancio e a fine combustione, durata e fasi della combustione (boost e sustain), impulso totale o spinta, velocità massima **e in quali condizioni di lancio è dichiarata**, tempo di volo guidato, portate per quota e aspetto. Poi ritara spinta, fasi e resistenza perché ogni missile rispetti **insieme** velocità, tempo di combustione e portate pubblicate; dove due fonti si contraddicono, scegli e dillo. Se «Mach 2,5+» e «Mach 4» risultano essere velocità sopra quella del lanciatore o in condizioni diverse dalle prove, **scrivilo e adegua la prova**, non il missile. Controlla con lo stesso metro Sky Flash e, se il tempo basta, le spinte abbassate sotto la fonte (Patriot 84 kN contro 108, Redeye 800 N contro 1100): o la fonte regge e si tara altro (resistenza, massa), o si spiega perché no. Ogni numero con fonte e confidenza, o STIMA dichiarata.
> 2. **I caccia dentro il volo vero (D52).** Una prova che gira sempre (non solo con `PRIZRAK_FOTO_082`) e **fallisce** se la coppia d'allarme non arriva: in pace intercetta, identifica e scorta senza sparare; attaccata, risponde con le armi vere; un caccia colpito cade o rientra. Se oggi la coppia di Bitburg non arriva in 40 minuti simulati, trova perché (scenario della prova o difetto dell'intercettazione): se è un difetto, correggilo dietro la regola; se è lo scenario, costruiscine uno in cui arriva in tempi ragionevoli per la suite.
> 3. **Le altre prove mancanti (D52):** un E-3 in orbita colpito; il cannone del Prizrak su un caccia della reazione; lo schema in allerta e il passaggio TIGHT → FREE dentro il volo; il danno d'un colpo delle armi individuali.
> 4. **Istantanee:** una vista di prova che guardi il soggetto (il missile, il pezzo che spara, il caccia che lancia), solo disegno; rifai le tre che mancano: un caccia che lancia visto da fuori, un SAM nuovo in volo, un pezzo a corto raggio che spara coi traccianti.
> 5. **Difetti piccoli (D54), se il tempo basta e senza allargare:** i missili nuovi nella vista dall'alto del replay; l'attribuzione del secondo lancio dell'I-HAWK nello stesso passo; la riga del debriefing che tocca il bordo (D53). Gli altri restano nel catalogo.
>
> **Regola:** `correzioni_0821`, spenta per i nastri < 0.82.1 e fuori dal nastro, per ogni cambio di comportamento del codice. I **dati** degli AIM si ritarano nei file: nessun nastro di riferimento contiene un lancio NATO nuovo, quindi devono restare tutti fedeli; se uno non lo è, fermati e dillo. Nessun bit nuovo.
>
> **Filtro:** stesso livello del nodo 82: punto materiale con spinta e resistenza, taratura su numeri pubblicati; nessun dettaglio di cercatori, spolette o testate oltre ciò che serve al comportamento in gioco. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.**
>
> **Manuale:** le schede degli AIM nel volume 2 e i numeri citati nei volumi 1 e 3, dove cambiano; nessun tasto nuovo.
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata; i 23 nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.82.1_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.82.1 e sezione nel README; consegna in `correzione_0821_consegna.md` con la **tabella prima/dopo di ogni AIM contro le fonti** (velocità, combustione, portate, con le condizioni), le fonti lette con gli indirizzi, le istantanee in `correzione_0821_istantanee/`, che cosa è finito e che cosa no, il «non provato» e il «visto e non toccato». Niente commit, tag o push.

#### Nodo 83 — Contromisure (0.83.0)

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.82.1), poi:
>
> **Compito:** le contromisure del Prizrak con un effetto vero sui sensori e sui missili del gioco, e il loro prezzo: chaff (PPR) e bengala (PPI), il disturbatore di bordo, l'avvisatore di lancio, i comandi DISTURBO e PROGR. del cockpit che oggi sono scollegati (voce I1 del catalogo). Chiude la voce B83. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** dossier 31 §6 per intero (bengala, classi dei cercatori, chaff, disturbo, **§6.6 chi le vede**) e §7 (meteo sui cercatori), 06 dei dossier (`06_modelli_radar_e_guerra_elettronica.md` §6: J/S, burn-through, inganno in distanza e in velocità, home-on-jam, chaff, bengala), 02 §4 (SPO-15, disturbatori sovietici, Mak-UL, lanciatori e programmi), 30 §3–§5 (quali armi NATO hanno quale guida); la visione e il progetto `docs/06_progetto_mondo_vivo.md` dove dicono che cosa porta il Prizrak; le consegne e le sezioni del README dei nodi 81, 82 e della 0.82.1 (la chiave `guida.inganno` dei missili è il gancio lasciato per te); `engine/app/nato*.{hpp,cpp}`, `aria_aria.*`, `difesa.*`, `radar_bordo.*`, `irst.*`, `prove.*`, `volo_prova.*` (`lancio_contromisure`, `cartucce_chaff`, `cartucce_bengala`), `engine/grafica/src/cockpit.cpp` (i comandi scollegati); `docs/09` alle voci B83, I1, Q5, E10, E11.
>
> **Già deciso, da non rifare:**
> - **Niente dadi dove basta la geometria** (31 §6.3): il bengala seduce un cercatore perché pesa nel suo campo e nella sua banda più del bersaglio, e conta quando lo lanci; il chaff inganna chi guarda in distanza e non chi filtra in Doppler, salvo nel notch. Solo il rifiuto dei cercatori con contro-contromisure è una probabilità, estratta dal seme.
> - **Ogni contromisura è anche un segnale** (31 §6.6, natura delle missioni): la nube di chaff è un'eco grande dove prima non c'era niente, per minuti, e va col vento; il bengala di notte si vede a decine di chilometri e sotto 450 m può accendere un incendio; il disturbatore si sente a centinaia di chilometri, si triangola, e un semiattivo può puntarlo. Entrano nella catena di chi vede che cosa, fra le prove e nel debriefing. **Usarle salva l'aereo e brucia la negabilità.**
> - **I limiti veri restano**: le cartucce sono quelle che l'aereo porta; il disturbatore è un ripetitore d'inganno contro i radar di tiro (rompe l'aggancio, non nasconde: 02 §4), non rumore di sbarramento; **nessun disturbatore infrarosso** (non c'era su aerei tattici sovietici: 31 §6.5). Se la visione non dice quale disturbatore porta il Prizrak, usa la classe Gardeniya del dossier 02 coi numeri che ci sono, dichiara STIMA il resto, e scrivilo fra le scelte da guardare.
> - **L'avvisatore di lancio** è il Mak-UL (infrarosso, vede la fiamma d'un motore a razzo, dato [A] per il Su-24M): vede i lanci nel suo campo e nella sua portata, non il missile a motore spento, e dà falsi allarmi dichiarati (Sole, incendi, bengala altrui) se il dossier li sostiene; se no, niente falsi allarmi e lo dici. Niente avvisatore radar di lancio oltre ciò che l'SPO-15 già fa.
> - **Il contenitore di disturbo delle radio civili (E11) è fuori**: resta nel catalogo, in attesa dell'utente.
> - **Contromisure NATO** (i bengala e il chaff dei caccia contro i nostri R-73, R-60M e R-27R; i radar che resistono al disturbo): **dentro**, con lo stesso modello, perché la regola vale nei due sensi; le difese del Patto sono del nodo 84.
>
> **Che cosa fare:**
> 1. **Bengala** nel mondo: espulsione, cinematica, intensità nel tempo e nelle bande (31 §6.2), luce di notte (c'è già un sistema di bengala illuminanti: guarda se si riusa), incendio a terra coi criteri del 31 §4.6; effetto su ogni cercatore infrarosso del gioco per classe (I, II, III), nostro e loro, e sull'IRST.
> 2. **Chaff** nel mondo: nube con RCS per banda, che si apre, cade e va col vento; effetto sui radar per tipo (impulsi, Doppler, semiattivo a onda continua, comando), sul nostro radar e sui loro; l'eco nuova sui radar di sorveglianza come fatto osservabile.
> 3. **Disturbatore**: stati (spento, pronto, emette), che cosa rompe e per quanto, burn-through per distanza, home-on-jam dove l'arma lo ha, emissione agli ascoltatori e agli RWR dei caccia.
> 4. **Avvisatore di lancio** e la sua presentazione in cabina (spia, voce, settore), coi suoi limiti.
> 5. **Comandi**: DISTURBO e PROGR. collegati; i programmi di lancio (quante cartucce, che ritmo, quale tipo) scelti dal pannello, con l'automatico legato alla direzione della minaccia solo se il dossier 02 lo dà per un aereo dell'epoca; i tasti che ci sono per chaff e bengala restano. Se serve un tasto o un bit nuovo: i bit liberi 60–63, dichiarati.
> 6. **IA NATO**: i caccia lanciano le loro contromisure al missile visto o all'aggancio, con le scorte; le batterie cambiano modo o bersaglio se disturbate, al livello di gioco.
> 7. **Prove e debriefing**: ogni uso registrato con chi l'ha visto; il debriefing dice che cosa ha salvato l'aereo e che cosa è costato.
>
> **Dalla 0.82.1, da chiudere qui** (catalogo D56): una velocità minima sotto la quale un missile non guida più; il soffio che oggi «rompe» il Prizrak anche con una testata piccola a 4 m, da riportare a ciò che dice il dossier 31; dietro la regola del nodo.
>
> **Regola:** `contromisure_083`, spenta per i nastri < 0.83 e fuori dal nastro: con la regola spenta chaff e bengala fanno quello che fanno alla 0.82.1. Il pilota di prova lancia contromisure? Guardalo: se sì l'impronta può cambiare; misurala con la regola accesa e spenta e spiega.
>
> **Ricerca (voce Q5):** dati pubblici di chaff, bengala e disturbatori dell'epoca, sensibilità e campo del Mak-UL: puoi cercare, dicendolo; il resto è STIMA dichiarata.
>
> **Filtro:** livello di gioco del piano §2: baricentro d'intensità, RCS della nube, rapporto fra disturbo e segnale come soglia; **nessuna tecnica di disturbo descritta oltre il nome e l'effetto in gioco, nessun dettaglio di cercatori o di contro-contromisure oltre la classe**. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.** Il resto del nodo va avanti solo se non dipende da quel pezzo, e la consegna dice che cosa manca.
>
> **Prove:** bengala contro ogni classe di cercatore, lanciato presto, giusto e tardi (la geometria decide), di fronte e in coda, con e senza postbruciatore; chaff contro radar a impulsi, Doppler e semiattivo, dentro e fuori dal notch; disturbatore: aggancio rotto, burn-through, missile che punta il disturbo; avvisatore: lancio visto e non visto; programmi e scorte; le contromisure dei caccia contro i nostri missili; ogni contromisura vista e messa fra le prove (nube sul radar, bengala di notte, emissione ascoltata), incendio da bengala sotto quota; cabina e HUD dentro le zone; determinismo; un nastro con contromisure rigiocato fedele; regola spenta; nastri di riferimento; impronta.
>
> **Manuale:** volume 1: capitolo del nemico e delle difese (quando e come usarle, e perché costano), cockpit (DISTURBO, PROGR., avvisatore), appendice A, **mascherina e scheda comandi se cambiano i tasti**; volume 2: `C5_guerra_elettronica.md` e `C4_ir_visiva_scie.md` coi modelli, schede; volume 3: le contromisure dell'epoca; indici e glossario.
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata e scritta; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.83.0_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.83.0 e sezione nel README; consegna in `nodo_83_consegna.md` con le istantanee (bengala di notte da fuori, la nube di chaff sul radar, cabina con l'avvisatore e i comandi, debriefing), la tabella di che cosa funziona contro che cosa nel gioco, i numeri nuovi con la loro natura, le ricerche, le scelte da guardare, il «non provato» e il «visto e non toccato». Niente commit, tag o push.

#### Correzione 0.83.1 — Le scritte dei pannelli della cabina

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.83.0), poi:
>
> **Compito:** richiesta dell'utente dell'11/11/2026, voce I12 del catalogo: «Assicurati che le scritte sui vari pannelli siano coerenti e allineate, oltre a non andare fuori dal pannello stesso». **Solo disegno**: nessun cambio di stato, di comandi o di comportamento. Lavori nel tuo worktree, sul ramo della correzione.
>
> **Da leggere:** `engine/grafica/src/cockpit.cpp` e `engine/grafica/include/grafica/cockpit.hpp` per intero (i pannelli, i gruppi, la tabella dei comandi con posizioni e misure, come si disegnano etichette e posizioni dei selettori); la sezione della 0.80.1 nel README del motore e `engine/test/prove_hud_zone.cpp` (**il modello da seguire**: zone dichiarate e una prova che fallisce se qualcosa esce o si sovrappone); le istantanee in `/home/randolph/Claude/melchior-f19_f117/prova_a_mano/consegne/nodo_83/nodo_83_istantanee/` (`cabina_console_destra_pusk_e_disturbo`, `cabina_console_sinistra_contromisure`); il capitolo 2 del volume 1 del manuale.
>
> **I difetti visti** (non sono tutti: cercali tu su ogni pannello): attorno alla manopola DISTURBO le posizioni «SPE», «ATT», «ING» si accavallano fra loro e con la manopola; lo stesso per LOCALIZZ. («SP», «1», «2», «1+2»), per la TEMPERATURA («FREDDO» e «CALDO» finiscono sotto la manopola), per il selettore di NAVIGAZIONE («NAV», «ATT», «RIT»), per il SETTORE del radar («LAR», «STR»); didascalie sotto i comandi a quote diverse nello stesso pannello; spie e scritte («PUSK», «DIST.») strette contro altre.
>
> **Che cosa fare:**
> 1. **Rilievo**: per ogni pannello di ogni vista della cabina (frontale, console sinistra, console destra, e ogni altra che c'è) l'elenco di ciò che non va, con un'istantanea «prima».
> 2. **Regole fisse**, scritte in testa al codice dei pannelli e nel README: ogni scritta sta dentro il bordo interno del suo gruppo con un margine minimo; nessuna scritta tocca un'altra scritta, un comando, una spia o il titolo; le posizioni di un selettore rotante stanno su un arco attorno alla manopola, a raggio costante, ancorate dal lato giusto (a destra della manopola allineate a sinistra, a sinistra allineate a destra, sopra centrate), e la tacca della manopola indica la posizione scritta; le didascalie sotto i comandi d'una stessa riga stanno sulla stessa linea di base; abbreviazioni coerenti fra pannelli e con l'appendice B del manuale (una sola forma per ogni parola); se una scritta non ci sta, si allarga il comando o il gruppo o si abbrevia in modo coerente, **non si rimpicciolisce il carattere e non si tronca**.
> 3. **Un solo modo di impaginare**: se oggi ogni pannello mette le scritte a mano con coordinate sue, porta l'impaginazione in una funzione comune che calcola i riquadri delle scritte (come `impagina_hud` per l'HUD) e li rende disponibili alla prova.
> 4. **Prova automatica** (`engine/test/prove_pannelli_scritte.cpp`): per ogni pannello di ogni vista, con ogni selettore in ogni posizione e ogni spia accesa, nessun riquadro di scritta esce dal suo gruppo né ne interseca un altro o un comando; fallisce dicendo quale scritta e di quanti punti. Deve valere anche per i pannelli che aggiungeranno i prossimi nodi.
> 5. **Istantanee «dopo»** di ogni pannello, accanto alle «prima», a coppie con lo stesso nome, per l'approvazione dell'utente.
>
> **Regola:** nessuna regola di `RegoleVolo` se resta solo disegno (il disegno non tocca lo stato). Se sposti un comando cliccabile, l'area di clic segue il disegno: **i nastri non registrano clic sui pannelli ma azioni**, quindi devono restare tutti fedeli; se uno non lo è, fermati e dillo. Le prove esistenti dei pannelli che cliccano a coordinate vanno adeguate dicendo quali.
>
> **Manuale:** le figure o le descrizioni dei pannelli nel capitolo 2 del volume 1 se cambiano sigle o disposizione; appendice B se cambia un'abbreviazione.
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta invariata; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; versione 0.83.1 e sezione nel README; consegna in `correzione_0831_consegna.md` con l'elenco dei difetti trovati e corretti pannello per pannello, le regole, le coppie prima/dopo in `correzione_0831_istantanee/`, ciò che non sei riuscito a far stare e perché. Nessun nastro nuovo se il comportamento non cambia. Niente commit, tag o push.

#### Nodo 84 — Difese e armi amiche, URSS e RDT (0.84.0)

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.83.0), poi:
>
> **Compito:** dare alle difese del Patto di Varsavia armi vere con traiettoria vera, la loro catena di comando e il fuoco amico come rischio reale: è l'ultimo nodo del programma armi. Chiude la voce B84 e, con la parte NATO del nodo 82, la D19. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** dossier 32 per intero (§2 schieramento, §3 armi, §4 caccia, **§5 catena, §6 regole, §7 IFF, §8 come si evita il fuoco amico**, §9 sensi e scorte, §10), 13 §8 (IFF, corridoi, oggetti pianificati), 26 (che cosa sanno i nostri), 23 §3 (caccia della difesa), 31 (effetti sul Prizrak); le consegne e le sezioni del README dei nodi 78 (IFF Parol'), 80 (IFF PERICOLO), 81, 82 (**`nato.*`, `nato_armi.cpp`, `SchemaNato`: il modello da seguire, e da riusare dove la struttura è la stessa**), 0.82.1 (la guida da terra corretta vale anche per i caccia del Patto) e 83 (contromisure, `guida.inganno`); `engine/app/autenticazione.*`, `difesa.*`, `caccia.*`, `colonne.*`, `voli_vivi.*`, `prove.*`; `data/militari.toml`, `luoghi.toml`, `corridoi.toml`, `data/sensori/iff_parol.toml`, `data/armi/`; `docs/09` alle voci B84, A12, C2, C10, D19, Q6, D58.
>
> **Già deciso, da non rifare** (conferma dell'utente dell'11/11/2026, voci C2 e A12; dossier 32 §8):
> - **Le difese del Patto sono amiche.** Il Prizrak porta **solo l'IFF Parol'**. Un'arma o un radar con l'interrogatore Parol' che riceve la risposta giusta **non lancia**, a qualsiasi tensione.
> - **Wünsdorf sa della sortita, non dell'aereo**: conosce corridoio e finestra oraria; in pace il fuoco lo ordina solo un sovietico da Wünsdorf, quindi contro il Prizrak dentro il piano l'ordine non arriva mai.
> - **La RDT non sa niente**: i suoi radar e i MiG-21 hanno il Kremniy, muto col Parol'; vedono un ignoto, chiedono a Wünsdorf, e Wünsdorf nega («oggetto proprio, non ingaggiare»). Coi ritardi della catena del 32 §5.3.
> - **In pace il fuoco amico è possibile solo per errore**; le armi a corto raggio sono chiuse nei parchi. Il rischio vero nasce dai casi del 32 §8.4: fuori corridoio o fuori finestra, codice scaduto, esercitazione in corso, crisi o guerra sopra le colonne con le armi senza interrogatore, disturbo amico acceso, elicotteri di confine, decollo e atterraggio alla base.
> - **Le regole d'ingaggio del 32 §6 e le probabilità d'aprire il fuoco del §8.5** sono la base, come PROPOSTA DI GIOCO dichiarata (C10, parte del Patto: accettata con la conferma dell'utente). Le probabilità valgono per la **decisione di sparare** d'un reparto a vista senza IFF, estratta dal seme; **l'esito del colpo è sempre traiettoria e sensori**, mai una probabilità.
> - **Le difese del Patto sparano anche alla NATO**: un aereo NATO che sconfina è trattato secondo le stesse regole (in pace identificazione, avvertimento, fuoco solo con l'ordine dall'alto: 32 §6, 23 §4.5).
> - **Il civile colpito per errore** (E5, F18) resta fuori: non impedirlo nel codice, ma regole e conseguenze arrivano col progetto delle missioni. Niente pacchetti d'attacco né operazione aerea di fronte (E6).
> - **Non toccare l'impaginazione dei pannelli della cabina** (`cockpit.cpp`): è in corso la correzione 0.83.1 su quel file. Se ti serve una spia o una scritta nuova, dillo nella consegna e non aggiungerla.
>
> **Che cosa fare, in quest'ordine di priorità** (se non arrivi in fondo, fermati a un punto intero e dillo):
> 1. **Dati**: schieramento del 1986 corretto (`militari.toml`: Krug → Buk a Gotha; `luoghi.toml`: nomi del 1986, Eckolstädt fuori, le coordinate del 32 §10); le armi nel formato di `data/armi` (Buk, Kub-M3, Osa-AKM, Strela-10M2, Strela-2M, Strela-3, Igla-1, S-75, Krug per la NVA e le brigate di fronte, Shilka, ZU-23-2) e i radar che mancano in `data/radar`, col campo `iff` per arma e per radar. Motori tarati col metodo della 0.82.1: la spinta e la durata della fonte, la velocità viene da sé; ogni valore con fonte e confidenza o STIMA.
> 2. **La catena** (32 §5): il servizio di pace (DHS), Wünsdorf come autorità del fuoco, i posti comando della RDT che chiedono e aspettano, i tempi; legata a `Autenticazione` (il «respinto» che c'è) e a `ReazioneAerea`. Il piano della sortita (corridoio e finestra) come «oggetto pianificato».
> 3. **IFF e blocco del lancio** (32 §7): chi interroga con che cosa, chi sente il Parol', il blocco; ogni risposta del Prizrak è un'emissione che la NATO può contare (c'è già il lampo). **IFF PERICOLO** (deciso l'8/11: chi interroga col Parol' non spara, Wünsdorf avvia il soccorso): guarda se è già fatto dal nodo 80; se manca, completalo; se c'è, provalo dentro la catena nuova.
> 4. **SAM e corto raggio del Patto** che sparano con traiettoria vera, sensi (32 §9.1), scorte e ricariche (§9.2), regole per tensione (§6); le armi a vista con la probabilità d'aprire il fuoco del §8.5; i Mi-24 di confine se il tempo basta.
> 5. **Caccia della difesa** (MiG-21 della NVA, MiG-23 e MiG-29 sovietici) con le armi vere del 32 §4 e dei file che ci sono (R-60M, R-73, R-27R; R-13M e R-3S se servono: i dati ci sono), identificazione a vista, avvertimento, fuoco solo con l'ordine.
> 6. **I casi di rischio del §8.4**, uno per uno, come situazioni che il motore produce: fuori corridoio, fuori finestra, codice scaduto, esercitazione, crisi sopra le colonne, decollo e atterraggio.
> 7. **Esiti e debriefing**: danni sul Prizrak dalle armi del Patto col motore del nodo 74; il debriefing dice chi ha sparato, perché gli era permesso, e **che cosa non ha funzionato nella protezione** (corridoio, finestra, codice, IFF). Il fuoco amico non è un'escalation con la NATO, ma un aereo segreto abbattuto in casa lascia rottami e domande: le conseguenze al livello che il gioco ha già.
>
> **Regola:** `patto_084`, spenta per i nastri < 0.84 e fuori dal nastro: con la regola spenta le difese del Patto fanno quello che fanno alla 0.83.0. Nessun bit nuovo (liberi 61–63). Il pilota di prova decolla, vola nel corridoio e rientra: se la protezione funziona l'impronta non cambia; misurala con la regola accesa e spenta, e se cambia spiega chi gli ha sparato e perché.
>
> **Ricerca (voce Q6):** ripartizione Kub/Osa nei reggimenti della NVA, interrogatori Parol' sui SAM sovietici nel 1986, tempi di ricarica, posizioni dei battaglioni della 18ª brigata: puoi cercare documentazione pubblica, dicendolo con gli indirizzi; quello che non si trova resta STIMA dichiarata.
>
> **Filtro:** nodo esposto come l'82. Livello di gioco del piano §2: punto materiale con spinta e resistenza, la navigazione e la guida a comando che ci sono, soglie e tempi dei dossier; **nessun dettaglio di cercatori, spolette, testate o codici IFF oltre ciò che serve al comportamento in gioco**. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.** Il resto del nodo va avanti solo se non dipende da quel pezzo, e la consegna dice che cosa manca.
>
> **Prove:**
> - ogni arma nuova: velocità, portata e tempo di volo contro i numeri del dossier, perdita della guida, scorte e ricarica;
> - la protezione: dentro corridoio e finestra, in pace, in crisi e in guerra, nessuno spara al Prizrak; la RDT chiede e Wünsdorf nega, coi tempi; il Parol' blocca il lancio di chi lo sente e non di chi non lo sente;
> - ogni caso di rischio del §8.4 produce l'esito atteso (fuori corridoio: traccia ignota e catena; codice scaduto; crisi sopra le colonne: le armi senza interrogatore sparano con la loro probabilità, di giorno e di notte; decollo e atterraggio coperti dal piano);
> - IFF PERICOLO dentro la catena;
> - le difese del Patto contro un aereo NATO che sconfina, in pace e in guerra;
> - i caccia della difesa: identificazione, avvertimento, fuoco con l'ordine, armi vere;
> - danni sul Prizrak per famiglia d'arma; le contromisure del nodo 83 contro le armi del Patto (un bengala inganna una Strela come un Redeye);
> - **dentro il volo vero**, non solo coi pezzi messi a mano: almeno la protezione in pace, un fuoco amico fuori corridoio e un ingaggio contro la NATO;
> - determinismo; un nastro con un ingaggio del Patto rigiocato fedele; regola spenta; nastri di riferimento; impronta.
>
> **Manuale:** volume 1: il capitolo sulle difese amiche (corridoio, finestra, codice, IFF: come si resta protetti e come si perde la protezione), il rientro, debriefing; volume 2: `E4_difesa_aerea.md` con le armi e la catena del Patto, le schede; volume 3: la difesa aerea del Patto nel 1986, il servizio di pace, Kremniy e Parol', i casi storici del dossier; indici e glossario. Nessun tasto nuovo (dillo).
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata con la regola accesa e spenta; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.84.0_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.84.0 e sezione nel README; consegna in `nodo_84_consegna.md` con le istantanee (un SAM del Patto in volo e un pezzo che spara, con la vista sul soggetto della 0.82.1; il debriefing d'un fuoco amico con la causa), la tabella delle armi misurate contro i dossier, la catena e le regole come sono nel codice, i numeri nuovi con la loro natura, le ricerche, che cosa della lista è finito e che cosa no, le scelte da guardare, il «non provato» e il «visto e non toccato». Niente commit, tag o push.

#### Correzione 0.84.1 — Segnali d'intercettazione e caccia del Patto

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.84.0), poi:
>
> **Compito:** sostituire il «rollio d'ala» inventato con lo scambio vero dei segnali fra intercettore e intercettato, per i caccia delle due parti e per il Prizrak quando è lui a guardare; e chiudere i caccia del Patto lasciati a metà dal nodo 84. Voci F20, D61 e D63 del catalogo; scelta dell'utente del 12/11/2026: **tutte le proposte S1–S11 del dossier 37**. Lavori nel tuo worktree, sul ramo della correzione.
>
> **Da leggere:** `docs/ricerca/37_segnali_intercettazione.md` **per intero** (§2 la tavola del 1986 e le tre fasi, §3 pratica NATO, §4 pratica del Patto e i sedici casi, §5 il rollio fra amici, §6 il caso inverso, §7 il Prizrak intercettato, **§8 le proposte S1–S11**, §9 ciò che i dati non sostengono); la consegna del nodo 84 (`/home/randolph/Claude/melchior-f19_f117/prova_a_mano/consegne/nodo_84/nodo_84_consegna.md`, §4: la sequenza com'è oggi, passo per passo) e le sezioni del README dei nodi 53, 57, 82, 0.82.1 e 84; `engine/app/caccia.*`, `autenticazione.*`, `volo_radio.cpp`, `patto.*`, `nato.*`, `volo_nato.cpp`, `prove.*`, `missione.*`; `engine/test/prove_patto_volo.cpp`, `prove_nato_caccia.cpp`, `prove_autenticazione.cpp`; manuale volume 1 §12.1.1 e §10.
>
> **Già deciso, da non rifare:**
> - **La tavola è quella del dossier 37 §2** (le sei serie ICAO com'erano nel 1986, le stesse della legge della RDT del 1982): serie 1 «seguimi» (l'intercettore davanti e a sinistra dondola le ali, poi virata lenta; di notte anche luci a intervalli irregolari), serie 2 «puoi proseguire» (stacco brusco in salita), serie 3 «atterra qui» (carrello giù sopra la pista, di notte fari fissi), serie 4 «campo inadatto», serie 5 «non posso eseguire» (tutte le luci a ritmo regolare), serie 6 «emergenza» (lampeggio irregolare).
> - **Il dondolio del Prizrak non è più «sono dei vostri»**: è la risposta alla serie 1 e vale solo se poi si segue (S2). Via il «sette volte su dieci»: il pilota del caccia vede, **riferisce, e decide la terra** coi tempi della catena che c'è. Via «entro 3 km» e «anche se il caccia non ti ha visto»: di giorno entro circa 1 km e col caccia che ti ha in vista; di notte solo a luci accese. La soglia per riconoscere il gesto resta una necessità del programma e va dichiarata tale (il dossier suggerisce due inversioni nette).
> - **Nessun tasto nuovo e nessun bit nuovo**: rollio, luci di navigazione e fari d'atterraggio, carrello, radio sul canale di soccorso, transponder ci sono già. Il ritmo delle luci si riconosce come oggi le inversioni.
> - **La parte NATO di S7** (un caccia NATO che fa «seguimi» a un militare del Patto: nessun caso trovato) e **S11** (senza radio sopra casa: passaggio sulla pista dondolando, fonte debole) si fanno **dichiarate proposta di gioco** nel manuale e nei dati.
> - **In pace il fuoco resta com'è**: la NATO non spara mai (nodo 82), il Patto solo con l'ordine dopo la sequenza (nodo 84). I segnali allungano e arricchiscono la sequenza, non accorciano la strada ai colpi.
> - **Tutti i numeri nuovi sono STIMA** e vanno scritti così (il dossier 37 non ne dà: distanze dei testimoni fra 30 e 500 m, capo a non meno di 300 m).
> - **Non toccare l'impaginazione dei pannelli**: se sposti o aggiungi un comando, vale la regola dei clic sul nastro (catalogo I13). Non dovrebbe servire.
>
> **Che cosa fare, in quest'ordine di priorità:**
> 1. **S6, le tre fasi per tutti i caccia**: arrivo da dietro; capo a sinistra, un po' sopra e davanti, a non meno di 300 m; gregario sopra e dietro; stacco. Per le due parti. Di notte la NATO prende solo il tipo; di giorno legge e fotografa.
> 2. **S1, lo scambio del Patto**: avuto il permesso, serie 1 (davanti a sinistra, dondolio, di notte le luci), attesa della risposta, virata lenta verso il campo di turno, serie 3 sopra la pista; solo se il Prizrak non segue, gli avvertimenti e poi l'ordine com'è oggi. Serie 2 quando la terra richiama («è dei nostri»).
> 3. **S2, S3, la risposta del giocatore**: dondolio e seguire; «non posso» ed «emergenza» con le luci; serie 4 col carrello sopra la pista. Che cosa provoca ognuna, verso il Patto e verso la NATO (dossier 37 §7).
> 4. **S4, visto e capito**: ogni segnale nei due sensi passa per l'essere visto (lato, distanza, notte, luci, durata, montanti della cabina) e per l'essere letto giusto; la manovra innocente letta come fuga. La tabella del dossier come partenza, tutta STIMA, estratta dal seme solo dove non basta la geometria. Vale anche per il giocatore: un caccia dal lato cieco può dondolare senza che lui lo veda.
> 5. **S5, la raffica**: il primo avviso d'un caccia del Patto è il cannone davanti al muso; i razzi restano a elicotteri e addestratori; di notte senza traccianti può non vedersi.
> 6. **S7, la NATO guarda e chiama**: da sotto e da dietro, cambio di lato, fotografia, di notte il faro; poi la serie 1 (proposta di gioco). Se il Prizrak non segue: scorta fino al confine, com'è oggi. Se segue fino a una base occidentale: la missione finisce nel modo peggiore (aereo consegnato), con le conseguenze al livello che il gioco ha.
> 7. **S8, il canale di soccorso**: le frasi ICAO dette due volte dai caccia NATO sulla frequenza d'emergenza; il Patto non la usa (la sua chiamata resta sui suoi canali, com'è).
> 8. **S9, il caso inverso**: il Prizrak che va a vedere un altro aereo: che cosa riesce a identificare secondo luce e distanza, che cosa finisce nel rapporto; non può pretendere niente.
> 9. **S10, il verbale**: ogni passo dell'intercettazione, coi segnali fatti, visti e capiti e con l'ora, nel debriefing e fra le prove; il debriefing dice **perché** un segnale non è stato capito.
> 10. **S11**, dichiarata.
> 11. **I caccia del Patto rimasti a metà (D61)**: contro un intruso NATO la stessa sequenza (identificazione, segnali, avvertimento, fuoco con l'ordine); il sito d'allarme dei MiG-29 se i dati ci sono; di notte a luci spente il caccia che ha il contatto radar ma non la vista (D63): che cosa fa secondo il dossier (accende un faro, si avvicina di più, riferisce) invece di non fare niente.
> 12. **Prove dentro il volo rimaste dal nodo 84 (D61)**, se il tempo basta: IFF PERICOLO e blocco del Parol', la crisi sopra le colonne.
>
> **Regola:** `segnali_0841`, spenta per i nastri < 0.84.1 e fuori dal nastro: con la regola spenta caccia e rollio fanno quello che fanno alla 0.84.0 (tre inversioni, 3 km, sette su dieci). Nessun bit nuovo (liberi 61–63).
>
> **Filtro:** nessun contenuto d'armi nuovo. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.**
>
> **Prove**, **dentro il volo vero** dove dice «nel volo»:
> - le tre fasi e le posizioni del capo e del gregario, per le due parti;
> - nel volo, col Patto, di giorno: serie 1 → dondolio e seguire → la terra richiama, serie 2, nessun colpo; serie 1 → dondolio ma non si segue → riferito come risposta falsa → avvertimenti → ordine; serie 1 ignorata; fino alla serie 3 sopra la pista con l'atterraggio; serie 4, 5 e 6 con ciò che provocano;
> - nel volo, di notte: a luci accese e spente; la raffica senza traccianti che non si vede; il caccia con solo il contatto radar;
> - nel volo, con la NATO: l'accostamento, la serie 1, il rifiuto e la scorta fino al confine; il seguire fino alla base;
> - S4: lo stesso segnale visto e non visto per lato, distanza, notte, durata; la manovra letta come fuga;
> - il caso inverso; il verbale nel debriefing coi perché; le frasi sul canale di soccorso;
> - i caccia del Patto contro un intruso NATO;
> - regola spenta: le quattro prove del rollio del nodo 84 passano com'erano; determinismo; un nastro con un'intercettazione completa rigiocato fedele; nastri di riferimento; impronta.
>
> **Manuale:** volume 1: §12.1.1 riscritto (non più «il rollio d'ala» ma «se vi intercettano»: la tavola dei segnali, che cosa rispondere e come, coi comandi; che cosa vuol dire seguire un caccia NATO), il capitolo del nemico, appendice A (nessun tasto nuovo: dillo), una **scheda dei segnali** da tenere accanto; volume 2: la sequenza e la regola del visto e capito, con le STIME dichiarate; volume 3: la storia dei segnali (ICAO, la legge della RDT del 1982, i casi del dossier), dichiarando ciò che è proposta; glossario e indici.
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata con la regola accesa e spenta; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.84.1_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.84.1 e sezione nel README; consegna in `correzione_0841_consegna.md` con le istantanee in `correzione_0841_istantanee/` (con la vista sul soggetto della 0.82.1: il caccia davanti a sinistra che dondola, di giorno e di notte con le luci; il caccia col carrello giù sopra la pista; un caccia NATO che fotografa da sotto; il verbale nel debriefing), la sequenza com'è ora passo per passo per le due parti, la tabella del visto e capito com'è nel codice, i numeri nuovi con la loro natura, che cosa della lista è finito e che cosa no, le scelte da guardare, il «non provato» e il «visto e non toccato». Niente commit, tag o push.

#### Correzione 0.84.2 — I segnali d'intercettazione, ciò che mancava

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.84.1), poi:
>
> **Compito:** chiudere ciò che la 0.84.1 ha lasciato aperto nei segnali d'intercettazione (voce F20 del catalogo; richiesta dell'utente del 17/11/2026). Lavori nel tuo worktree, sul ramo della correzione.
>
> **Da leggere:** `/home/randolph/Claude/melchior-f19_f117/prova_a_mano/consegne/correzione_0841/correzione_0841_consegna.md` per intero (soprattutto §12 «scelte da guardare», il «non provato» e il «visto e non toccato»); la sezione della 0.84.1 nel README del motore; `docs/ricerca/37_segnali_intercettazione.md` §2 (frasi radio, transponder), §6 (il caso inverso), §8 (S2, S3, S8, S9); il codice dei segnali della 0.84.1 (cerca `segnali_0841`), `caccia.*`, `volo_radio.cpp`, il pannello RADIO e il pannello IFF in `engine/grafica/src/cockpit.cpp` con le regole delle scritte della 0.83.1; `engine/test/prove_segnali_volo.cpp`, `prove_pannelli_scritte.cpp`; manuale volume 1 §12.1.1 e appendice C.
>
> **Che cosa fare, in quest'ordine:**
> 1. **La soglia del dondolio.** Oggi due inversioni bastano e una correzione brusca (rimettere le ali in piano passando dall'altra parte) è presa per un segnale. Rendila più severa senza inventare numeri «storici» (è una necessità del programma, STIMA dichiarata): ampiezza minima, ritmo, ritorno vicino alle ali in piano, e nessun cambio di prua apprezzabile durante il gesto (un dondolio non è una virata). Una prova: il pilota automatico che esce da una virata, una correzione brusca a mano e una S di rotta **non** sono segnali; un dondolio vero lo è, anche fatto male entro una tolleranza ragionevole.
> 2. **Chi segue senza dondolare** (scelta 1 della consegna): resta permesso, ma il caccia lo riferisce com'è («non risponde, mi segue») e la terra ci mette di più a decidere che per chi ha risposto bene. Dillo nel verbale.
> 3. **Le luci del giocatore.** La tavola dice «tutte le luci»: valgono navigazione, formazione e quelle che il Prizrak ha. Misura quanto è fattibile a mano il ritmo regolare (quattro cicli) e l'irregolare coi comandi che ci sono, contando i tempi di un pilota che intanto vola: se le tolleranze sono strette allargale, e fa' in modo che la cabina dica al giocatore che cosa il gioco ha riconosciuto (una riga sull'Ekran o nella striscia: «SEGNALE: NON POSSO ESEGUIRE»), senza scritte nuove sui pannelli.
> 4. **Le risposte per radio e il 7700**, **senza tasti nuovi sulla tastiera se possibile**: guarda che cosa offrono già il pannello RADIO (canale di soccorso, trasmissione) e il pannello IFF o un eventuale transponder. Proposta da verificare sul codice: col canale di soccorso selezionato, il comando di trasmissione che c'è manda la frase che la situazione chiede (WILCO se stai seguendo, CAN NOT se hai dato «non posso», MAYDAY se hai dato «emergenza»), una volta, ed è un'emissione ascoltata da tutti; il 7700 solo se il Prizrak ha un transponder civile nel gioco, altrimenti **non inventarlo** e dillo. Verso la NATO la frase vale come il gesto; verso il Patto no (non ascolta 121,5). **Se serve davvero un comando nuovo, non aggiungerlo: fermati su questo punto, descrivi le alternative nella consegna, e vai avanti col resto.** Se tocchi un pannello valgono le regole delle scritte e quella dei clic sul nastro (I13).
> 5. **Il caso inverso completo (S9):** il Prizrak che fa lui la serie 1 a un altro aereo (davanti a sinistra, dondolio; di notte le luci). Chi risponde come: un civile leggero o di linea vede e di norma segue o chiama sul canale di soccorso, e la cosa finisce nei rapporti e fra le prove (è un aereo ignoto che intercetta un civile: pesa); un militare NATO non segue e riferisce; un aereo del Patto chiede a terra. Il Prizrak non può pretendere niente. Tutto STIMA dichiarata, coerente col dossier §6.
> 6. **I caccia di notte a luci spente** (scelta 4): resta, ma controlla le distanze contro ciò che il gioco già sa: il radar di bordo dei caccia vede il Prizrak secondo la sua firma (non a distanza fissa), il faro illumina entro una portata che dipende dalla visibilità, e avvicinarsi in coda di notte a un aereo spento ha un tempo e può fallire (lo perde, riferisce). Scrivi nel manuale, dove si parla del volo notturno, che cosa è cambiato.
> 7. **La differenza di velocità** (scelta 14): il caccia ha una velocità minima; con un intercettato più lento fa i circuiti a ippodromo dondolando a ogni passaggio, come dice la nota della tavola; se il tempo non basta, almeno non stia accanto fermo sotto la sua velocità minima.
> 8. **Prove mancanti della 0.84.1 dentro il volo:** serie 4, 5 e 6 verso la NATO; serie 3 e 4 di notte; il ripensamento dopo la prima raffica; lo stacco quando il codice viene accettato col caccia accanto; «la terra non trova chi sa» in esercitazione e in crisi; il circuito dietro al caccia fino all'atterraggio volato davvero, non messo sul finale; **la crisi sopra le colonne** rimasta dal nodo 84.
> 9. **Correzioni piccole viste:** `militari.toml` e i luoghi d'accordo sulla pista di Köthen (dietro la regola se cambia un comportamento); «UN CACCIA CI HA VISTO» solo quando il pilota può saperlo; gli elicotteri del Patto non chiamano su 121,5; nel manuale il volume 1 §10.3 («l'esito è un esito», non più vero dalla 0.84) e il volume 3 sul KAL 007 (l'articolo 3 bis è del 1984 ma entra in vigore nel 1998: dossier 37 §2).
>
> **Regola:** `segnali_0842`, spenta per i nastri < 0.84.2 e fuori dal nastro, per ogni cambio di comportamento. Nessun bit nuovo (liberi 61–63).
>
> **Filtro:** nessun contenuto d'armi. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.**
>
> **Manuale:** volume 1 §12.1.1 e appendice C (la scheda dei segnali, con le frasi radio e ciò che la cabina mostra), capitolo della notte, appendice A (dì se un comando è cambiato); volume 2 §E4.11; volume 3 dove corretto; indici.
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.84.2_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.84.2 e sezione nel README; consegna in `correzione_0842_consegna.md` con le istantanee in `correzione_0842_istantanee/` (il Prizrak che fa la serie 1 a un civile, la cabina con la riga del segnale riconosciuto, il verbale con una risposta per radio), che cosa è finito e che cosa no punto per punto, le soglie nuove con la loro natura, il punto 4 com'è stato risolto o perché si è fermato, scelte da guardare, non provato, visto e non toccato. Niente commit, tag o push.

#### Correzione 0.84.3 — La radio di soccorso sul pannello

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.84.2), poi:
>
> **Compito:** rifare il modo in cui il Prizrak trasmette su 121,5 (scelta dell'utente del 18/11/2026 sulla consegna della 0.84.2 §4) e sistemare la riga «SEGNALE» in cabina. Lavori nel tuo worktree, sul ramo della correzione.
>
> **Da leggere:** `/home/randolph/Claude/melchior-f19_f117/prova_a_mano/consegne/correzione_0842/correzione_0842_consegna.md` (§4, §8, §9, §11) e le sue istantanee; la sezione della 0.84.2 nel README del motore; il codice della 0.84.2 (cerca `segnali_0842`, `risposta_soccorso`, `man_radio`); il pannello RADIO in `engine/grafica/src/cockpit.cpp` con `Cockpit::impagina`, `Cockpit::elementi_0830()` e le regole delle scritte della 0.83.1 (`prove_pannelli_scritte.cpp`); la voce I13 del catalogo (i clic sui pannelli stanno sul nastro come punti dello schermo).
>
> **Che cosa fare, in quest'ordine:**
> 1. **La leva SOCCORSO a tre posizioni:** spento, ascolto, ascolto e trasmissione. La leva resta dov'è e grande com'è; un clic gira fra le tre. La posizione si deve leggere sul pannello, con le regole delle scritte della 0.83.1 (niente fuori dal pannello, niente sovrapposto).
> 2. **Il tasto 5 delle manette (`man_radio`):** con la leva su trasmissione, la radio accesa e SILENZIO abbassata parla su 121,5, **sempre**, che ci sia o no un intercettore accanto. Con la leva su ascolto o spenta parla sul canale scelto, sempre. La condizione nascosta della 0.84.2 («solo con un intercettore accanto») sparisce con la regola nuova accesa.
> 3. **La frase** resta scelta dal gioco: MAYDAY se si è dato «emergenza», CAN NOT se si è dato «non posso», WILCO se un caccia ha fatto la serie 1 e gli si sta dietro. **In ogni altro caso MAYDAY**: è la frase che si può dire da soli su quella frequenza. Chi la sente e che cosa ne segue restano come nella 0.84.2 (il caccia della NATO sì, quello del Patto no, le stazioni a ovest la registrano come prova); un MAYDAY detto senza intercettori è lo stesso una voce su 121,5 che le stazioni possono registrare. Non inventare conseguenze nuove (soccorsi, deviazioni): se servono, scrivilo fra le proposte.
> 4. **La cabina dice prima che cosa si dirà:** con la leva su trasmissione una riga mostra la frase pronta («121,5: WILCO»), dove sta oggi la riga del segnale o sull'Ekran, senza coprire i simboli dell'HUD.
> 5. **La riga «SEGNALE: …»** oggi va a capo su quattro righe strette in basso a sinistra dell'HUD: rifalla in modo che stia su una o due righe leggibili, dentro la sua zona (le zone fisse dell'HUD della 0.80.1) o sull'Ekran, e accorcia i testi se serve.
> 6. **Prove dentro il volo:** MAYDAY per radio con un caccia NATO e senza nessuno accanto; il tasto premuto due volte; la leva su ascolto col caccia accanto (il tasto parla sul canale scelto); un nastro registrato coi clic sulla leva a due posizioni che resta fedele; la prova WILCO con la NATO dentro una missione che nella 0.84.2 non finiva (guarda perché: se è un difetto piccolo correggilo dietro la regola, se no riferiscilo).
>
> **Regola:** `radio_0843`, spenta per i nastri < 0.84.3 e fuori dal nastro: a regola spenta la leva ha le due posizioni di prima e il tasto 5 fa quello della versione del nastro. Nessun tasto nuovo, nessun bit nuovo (liberi 61–63), nessun comando spostato.
>
> **Filtro:** nessun contenuto d'armi. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.**
>
> **Manuale e comandi:** volume 1 §12.1.1, appendice A (il tasto 5 e la leva), appendice C, il capitolo dove sta il pannello RADIO; volume 2 §E4.11.10 e A1; la mascherina e la scheda comandi delle opzioni se nominano la leva o il tasto; indici.
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.84.3_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.84.3 e sezione nel README; consegna in `correzione_0843_consegna.md` con le istantanee in `correzione_0843_istantanee/` (il pannello RADIO nelle tre posizioni, la cabina con la frase pronta, la cabina con la riga «SEGNALE» rifatta, prima e dopo), punto per punto che cosa è finito e che cosa no, scelte da guardare, non provato, visto e non toccato. Niente commit, tag o push; `docs/07`, `docs/08`, `docs/09` non si toccano; togli il collegamento `tools/deps` alla fine; mai `pkill`/`killall`.

#### Nodo 85 — Il gradino di conflitto

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.84.3), poi:
>
> **Compito:** portare nel gioco la scelta del tipo di conflitto (F19), primo nodo del progetto `docs/10_progetto_missioni_traffico_conflitto.md`. L'utente ha accettato il 19/11/2026 **tutte le raccomandazioni U1–U16** del §1.2: valgono come decisioni. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** `docs/10` per intero (soprattutto §1, §2, §3, §6.1, §7, §8.1 riga 85, §9); la visione §10.1; il concept 05 §5.5; nel codice `Missione::guerra`, la tensione, `livello_nato`, lo schema del nodo 82 (`nato.*`) e la catena del nodo 84 (`patto.*`), la lettura dei fogli delle missioni, la scheda degli ordini, il briefing, il debriefing, la partita veloce col suo codice, l'editor, l'intestazione del nastro.
>
> **Che cosa fare, in quest'ordine:**
> 1. **Verifica prima lo stato di oggi** sul codice (il §2 del progetto poggia sul README): dove si legge `guerra`, chi dà il livello allo schema NATO e alla catena del Patto, che cosa c'è già di «crisi». Se il progetto sbaglia su un punto, dillo nella consegna e segui il codice.
> 2. **Il gradino nei fogli:** una sezione nuova (`[conflitto]`) con i gradini ammessi e quello di serie; quattro gradini (guerra fredda, crisi, guerra limitata, guerra convenzionale). Un foglio di prima si legge come dice il §3.2. Dal gradino si ricavano `guerra`, il pavimento di tensione e il livello dato allo schema NATO e alla catena del Patto (§3.10). **Nessun comportamento nuovo delle difese**: la guerra limitata in questo nodo dà dappertutto il livello che il §3.10 prevede *fuori* dalla zona più ciò che serve a farla volare senza la zona, e lo dichiari; la zona è del nodo 93.
> 3. **Le cinque missioni d'attacco oggi «in pace»** (U4): Cintura nord, Occhio spento, Colonna di Hersfeld, Lauda diventano di guerra limitata e convenzionale; Waldheide solo convenzionale. Ai gradini bassi lo stesso luogo offre una ricognizione solo se si fa con ciò che c'è, senza compiti nuovi (quelli sono del nodo 87): se no, la missione ai gradini bassi non è offerta e lo scrivi. «Porta aperta» resta identica a prima.
> 4. **Interfaccia** (§3.9): riga SITUAZIONE in testa alla scheda degli ordini, coi tasti che la scheda usa già, e il filtro delle missioni; nel briefing il punto «Situazione» scritto dal gradino e un punto «Regole» con le righe del §3.4 di quella notte (testo: le regole si giudicano dal nodo 86); una riga col gradino nella prima pagina del debriefing; il gradino nell'intestazione del nastro; la partita veloce con il gradino a quattro valori e un codice di forma nuova che legge i codici di prima come prima; l'editor con la riga SITUAZIONE. In campagna il gradino non si sceglie (U1): è lo stato del mondo e la scheda lo mostra soltanto. La riga AVVERSARIO è del nodo 92: non metterla.
> 5. **Scritte:** valgono le regole delle scritte della 0.83.1 e l'attenzione di I13 (i clic stanno sul nastro come punti dello schermo: se sposti un comando di un pannello di volo serve la tabella d'allora; le schermate fuori dal volo non stanno sul nastro, ma verificalo).
> 6. **Prove:** la stessa missione volata dal pilota di prova a ogni gradino ammesso, con lo schema NATO e la catena del Patto che ricevono il livello atteso; «Porta aperta» identica; un foglio di prima letto giusto; un codice di partita veloce di prima letto come prima; un nastro di prima che resta fedele dopo la riassegnazione delle cinque missioni (i nastri `v0.72.6_pace_*` e `v0.73.1_pace_*` sono proprio di quelle missioni in pace: devono restare fedeli).
>
> 7. **(aggiunto il 19/11/2026, richiesta dell'utente) La coppia d'allarme NATO che decolla quattro volte** dentro «Occhio spento» e arriva una volta sola (D65): riprodurre con una prova nel volo, trovare la causa vera e correggerla; guardare se tocca anche i caccia del Patto. Regola a parte `caccia_0850`. Se la causa è grossa, fermarsi alla diagnosi con le alternative.
> 8. **(aggiunto il 19/11/2026, richiesta dell'utente) Gli avvisi lunghi dell'HUD** che vanno a capo da soli in strisce strette (D65): inventario di tutti gli avvisi, un testo corto su una o due righe per ognuno, il registro tiene la frase intera, una prova che lo controlla per tutti.
>
> **Regola:** `conflitto_085`, spenta per i nastri < 0.85.0. Il gradino sta nell'intestazione del nastro; nessun bit nuovo dei comandi (liberi 61–63); nessun tasto nuovo in volo.
>
> **Filtro:** il nodo è interfaccia e regole di gioco. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.**
>
> **Manuale:** volume 1 capitolo 12 (paragrafo nuovo sulla situazione, con la tabella del §3.4 in breve) e il capitolo della scheda degli ordini e della partita veloce; volume 2 E5 e A1; volume 3 una pagina sul tributo al gioco del 1988 (solo ciò che il §3.1 e il §10 del progetto danno per verificato, senza citazioni) e una che dichiara inventata la guerra limitata; appendice A solo se un tasto cambia; indici e glossario.
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata e invariata; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.85.0_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.85.0 e sezione nel README; consegna in `nodo_85_consegna.md` con le istantanee in `nodo_85_istantanee/` (la scheda degli ordini ai quattro gradini col filtro, il briefing col punto «Regole» in guerra fredda e in guerra limitata, il debriefing con la riga del gradino, la partita veloce, l'editor), punto per punto che cosa è finito e che cosa no, dove il progetto sbagliava sullo stato di oggi, scelte da guardare, non provato, visto e non toccato. Niente commit, tag o push; `docs/07`–`docs/10` non si toccano; togli il collegamento `tools/deps` alla fine; mai `pkill`/`killall`.

#### Nodo 86 — Voto e regole nostre per gradino

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.85.0), poi:
>
> **Compito:** far giudicare il volo secondo il gradino di conflitto (progetto `docs/10` §3.4, §3.6, §8.1 riga 86; decisioni U6, U7, U9 accettate dall'utente). Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** `docs/10` §1.1, §3.4, §3.6, §3.10, §9; la consegna del nodo 85 in `/home/randolph/Claude/melchior-f19_f117/prova_a_mano/consegne/nodo_85/nodo_85_consegna.md` per intero (soprattutto «dove il progetto sbagliava», la guerra limitata dichiarata e le scelte da guardare); la sezione della 0.85.0 nel README del motore; nel codice `conflitto.*`, il calcolo del voto e delle prove del debriefing (nodo 54), la «guerra scatenata», il carico di serie delle missioni e la schermata del carico.
>
> **Che cosa fare, in quest'ordine:**
> 1. **Le penalità per gradino** della tabella del §3.6: prove in mano agli altri, essere tracciati, arma usata senza autorizzazione, bersaglio militare non assegnato, edifici civili e siti protetti, finestra mancata, aereo perso oltre il confine. Ogni penalità nel debriefing porta **il nome della regola violata**. Tutto PROPOSTA DI GIOCO, dichiarato nel manuale.
> 2. **La zona qui è solo un poligono per il giudizio:** se il foglio di una missione di guerra limitata la dichiara, un colpo fuori zona è voto 1; lo stato delle armi per luogo resta del nodo 93. Dai una zona alle quattro missioni di guerra limitata (Cintura nord, Occhio spento, Colonna di Hersfeld, Lauda), ragionata sul teatro e dichiarata PROPOSTA DI GIOCO; non disegnarla ancora sulla carta se costa (è del nodo 93), ma dilla nel foglio 2 del briefing.
> 3. **Il passaggio di gradino per colpa nostra** (§3.6): generalizza la «guerra scatenata»; in guerra limitata è il fatto che allarga (fuori zona, civile, sito protetto, bersaglio escluso). Voto 1, e il debriefing lo dice per primo.
> 4. **Il coefficiente della sortita** (U6): si legge nel debriefing; per ora vale 1 con l'avversario «di linea» (la qualità è del nodo 92) e zero con regole di volo non standard. Non dipende dal gradino. Se oggi non c'è una carriera in cui pesarlo, mostralo soltanto e dillo.
> 5. **Il carico di serie per gradino** (U7): in guerra fredda niente armi (sensori, serbatoio di baia); in crisi ammessi i missili aria-aria d'autodifesa; in guerra limitata e convenzionale come dice l'ordine. La schermata del carico lo propone e avvisa chi lo cambia contro le regole della notte; non lo impedisce (ne risponde il voto).
> 6. **Il foglio 2 del briefing** resta coerente con ciò che ora si giudica davvero: se una riga del §3.4 non è ancora giudicata (per esempio l'identificazione prima del colpo), dillo nella consegna, non nel foglio.
> 7. **Prove dentro il volo:** un volo che in guerra fredda sgancia: voto 1; lo stesso in guerra limitata sul bersaglio assegnato: voto pieno; fuori zona: voto 1; un bersaglio militare non assegnato dentro la zona: −1; in guerra convenzionale nessuna penalità e nessun premio; le prove che pesano diversamente ai quattro gradini sullo stesso volo. Il voto del pilota di prova su «Porta aperta» deve restare PARZIALE 3: se cambia, fermati e dichiaralo con il perché.
>
> **Regola:** `voto_086`, spenta per i nastri < 0.86.0: un nastro di prima rivisto dà il voto d'allora. Il voto è fuori dall'impronta, che non deve muoversi. Nessun tasto nuovo, nessun bit nuovo (liberi 61–63).
>
> **Filtro:** è giudizio di gioco e interfaccia. **Se una risposta viene bloccata da un filtro di sicurezza, quel pezzo si ferma e si riferisce. Non si riformula, non si divide e non si sposta in un'altra sessione per farlo passare.**
>
> **Manuale:** volume 1 capitolo 12 (la tabella del voto per gradino in breve, il carico di serie) e il capitolo del debriefing; volume 2 E5 (le regole e i numeri con le etichette PROPOSTA DI GIOCO) e A1; glossario e indici.
>
> **Finito vuol dire:** `engine/costruisci.sh` verde; impronta misurata e invariata; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; nastro nuovo `v0.86.0_pilota.prz` con la riga per il `LEGGIMI.txt`; versione 0.86.0 e sezione nel README; consegna in `nodo_86_consegna.md` con le istantanee in `nodo_86_istantanee/` (il debriefing dello stesso volo ai quattro gradini con le penalità nominate, il debriefing del passaggio di gradino, la schermata del carico in guerra fredda con l'avviso, il foglio 2 con la zona), punto per punto che cosa è finito e che cosa no, quali righe del §3.4 non sono ancora giudicate, scelte da guardare, non provato, visto e non toccato. Tieni brevi le prove nel volo (la suite dura già un'ora). Niente commit, tag o push; `docs/07`–`docs/10` non si toccano; togli il collegamento `tools/deps` alla fine; mai `pkill`/`killall`.

#### Nodo 87 — Compiti senza bombe: «Poligono in casa» e «Misura»

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.86.0), poi:
>
> **Compito:** dare alla guerra fredda e alla crisi le prime missioni loro: i compiti senza armi «misura» e «presenza» e i fogli P4 «Poligono in casa» e P5 «Misura» (progetto `docs/10` §5.1, §5.3, §6.1, §8.1 riga 87). Regola `compiti_087`, versione 0.87.0. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** `docs/10` §1.1, §3.4, §3.8, §5.1 (P4, P5, e P12 solo per capire a chi servirà «presenza»), §5.3, §6.1, §7, §9; le consegne dei nodi 85 e 86 in `/home/randolph/Claude/melchior-f19_f117/prova_a_mano/consegne/nodo_85/` e `nodo_86/` per intero; `docs/09` D66 e D67 (con le decisioni dell'utente del 25/11/2026); il dossier 35 per i precedenti storici del metodo; nel codice gli esercizi d'addestramento del nodo 71 (fasi e misure), `missione.*`, `conflitto.*`, `giudizio.*`, i radar del Patto del nodo 84, il quadro NATO e l'esposizione per radar, il debriefing. Verifica sul codice ogni cosa che il progetto dà per vera, e scrivi nella consegna dove sbagliava.
>
> **Che cosa fare, in quest'ordine:**
> 1. **Il compito «misura»** come obiettivo di missione accanto alla distruzione: tratti prescritti per quota, distanza e aspetto rispetto a un radar, costruito sulle fasi e sulle misure degli esercizi del nodo 71, non rifatto da capo. Un tratto vale se volato dentro le tolleranze; le tolleranze sono PROPOSTA DI GIOCO dichiarata.
> 2. **Il compito «presenza»**: essere su un punto, o tenervi la torretta, per un tempo. Qui serve solo come pezzo provato (lo userà P12 al nodo 89): prove sue, nessun foglio suo se non serve a P4 o P5.
> 3. **La tabella delle distanze di scoperta nel debriefing**: per ogni passaggio, quale radar ha visto, a che distanza, con che configurazione (baia chiusa o aperta, torretta dentro o fuori, aspetto). Viene dalla storia delle battute dei radar che il volo ha già; se quella storia non c'è nella forma che serve, registrarla senza toccare lo stato del volo a regola spenta. I numeri sono quelli del modello: niente ritocchi per farli tornare, e i limiti reali dei radar restano la base.
> 4. **Le frasi della stazione** alla radio in P4: a ogni passaggio la stazione dice se ha visto, a che distanza, con che radar. Procedurali, corte, dentro le due righe da 16 lettere degli avvisi dell'HUD (tabella di `avvisi_hud.cpp`), con la frase intera nel registro. In P5 il pilota non sa niente in volo: lo dice solo il debriefing.
> 5. **Il foglio P4 «Poligono in casa»**: guerra fredda, ammessa in crisi. Passaggi contro una stazione radar e una batteria del Patto in Turingia, con le varianti che peggiorano la firma apposta (baia aperta, torretta fuori, virata che mostra il ventre). Il fallimento «visto da chi non doveva» in forma ridotta: una finestra d'orario da rispettare (la forma piena aspetta G11). Carico di serie a baie vuote (decisione dell'utente).
> 6. **Il foglio P5 «Misura»**: solo guerra fredda. Tratti a quote crescenti verso il confine, **senza sconfinare**, fino a entrare nel volume di scoperta di un radar NATO noto. Fallimento: una traccia correlata e i caccia in aria; peggio una foto; lo sconfinamento. L'«ascolto delle reti di riporto» è racconto del briefing e del debriefing, non un apparato di bordo. Da dichiarare nel manuale e nel volume 3: il metodo è storia, che l'abbiano fatto i sovietici con un aereo a bassa firma è finzione.
> 7. **Scheda, briefing e voto**: i due ordini compaiono nella scheda ai gradini giusti (oggi in guerra fredda e in crisi non c'è niente: decidi tu, e dichiaralo, su quale situazione si apre ora la scheda); il foglio 2 delle regole vale com'è; esito e voto di un compito senza armi (tratti validi su tratti chiesti) entrano nel giudizio del nodo 86 senza romperlo. Il carico di serie vuoto ora si raggiunge dalla scheda: **prova nel volo il decollo a baie vuote** (non provato al nodo 86).
> 8. **Correzione decisa dall'utente il 25/11/2026 (D67): per l'autodifesa in aria conta solo il fuoco dell'avversario.** Oggi `VoloProva::fuoco_nato` comprende anche il fuoco dei nostri. Distingui chi ha sparato al Prizrak senza cambiare il volo (è un fatto per il giudizio, raccolto a parte) e fai valere l'autodifesa solo contro il fuoco della NATO; dietro `compiti_087`, col caso provato sulla tabella e, se si riesce, nel volo.
> 9. **Prove dentro il volo**: P4 volata da un pilota di prova sui passaggi prescritti, e la tabella coincide con le battute dei radar; con la baia aperta la distanza di scoperta cresce; P5: la traccia compare al gradino di quota previsto dal modello; una missione di prima non ha compiti nuovi ed è identica bit per bit a regola accesa e spenta. Se il pilota di prova non sa volare i passaggi (non chiude le missioni che partono dalla Sosna), dillo e prova ciò che si può, senza fingere il resto.
> 10. **Manuale** nei tre volumi (uso: come si vola una misura e come si legge la tabella; riferimento: compiti, formato dei fogli, tolleranze; storia: il metodo e ciò che è finzione), glossario, README del motore. Se nasce un comando nuovo: appendice A, mascherina e scheda comandi; meglio che non nasca.
>
> **Non fare:** l'ordine in volo autenticato e gli eventi di teatro (nodo 88); P12 e P18 e il compito «non essere visto» (nodo 89); il disturbatore amico di P16; la zona sulla carta (nodo 93); un fotoregistratore o un contenitore di sensori che non esistono (arma e apparato senza invenzioni). Non toccare `docs/07` §7 né `docs/09`.
>
> **Consegna** nella radice del worktree: `nodo_87_consegna.md` (come quella del nodo 86: in breve, punto per punto, dove il progetto sbagliava, scelte da guardare, non provato, visto e non toccato, prove vecchie toccate, file, riga per il LEGGIMI), `nodo_87_istantanee/` (scheda in guerra fredda coi due ordini, briefing di P4 e P5, HUD con una frase della stazione, debriefing con la tabella delle distanze, carico a baie vuote), `v0.87.0_pilota.prz`. Il voto del pilota di prova su «Porta aperta» resta PARZIALE 3.

#### Nodo 88 — Ordini in volo ed eventi di teatro

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.87.0), poi:
>
> **Compito:** l'ordine in volo autenticato del comando e il generatore di eventi di teatro, con P19 «Annullata», P20 «L'aereo di copertura», P13 «Allarme generale» e P17 «Antenna capovolta» (progetto `docs/10` §5.1, §5.3, §6, §7, §8.1 riga 88; decisioni U13 e U14 accettate). Regola `eventi_088`, versione 0.88.0. In testa, la correzione del tratto 4 di «Poligono in casa» (D68), per decisione dell'utente del 25/11/2026. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** `docs/10` §1.1, §3.5, §5.1 (P19, P20, P13, P17, e P18 per capire a chi servirà l'ordine in volo), §5.3, §6.2, §7, §9; le consegne dei nodi 85, 86 e 87 in `/home/randolph/Claude/melchior-f19_f117/prova_a_mano/consegne/` per intero; `docs/09` D66, D67, D68; i dossier 26 (carta del giorno e autenticazione), 13 (reparti e basi) e 35; `docs/06` §2 (costo di molti voli insieme); nel codice la radio e la carta del giorno (nodi 83–84, `volo_radio.cpp`, `volo_segnali.cpp`), il calendario militare e il traffico aereo, `giudizio.*`, `volo_compiti.cpp`, `avvisi_hud.cpp`. Verifica sul codice ogni cosa che il progetto dà per vera, e scrivi nella consegna dove sbagliava.
>
> **Che cosa fare, in quest'ordine:**
> 0. **Correzione D68, tratto 4 di «Poligono in casa».** Il tratto «virata col ventre» chiede la baia chiusa ma non la misura: nel volo di prova è valido con la baia aperta o in moto, e la distanza «col ventre» è a baia aperta. Fai misurare la baia chiusa (con una misura dei secondi a baia aperta o in moto, se quella che c'è conta solo i secondi a baia chiusa), dando al pilota il tempo di chiuderla prima che la misura cominci (un transito, o un `dopo_s` ragionato sul tempo vero di chiusura); il pilota dei tratti la chiude; la prova nel volo controlla che alla prima battuta del tratto 4 la baia sia chiusa. Guarda con lo stesso occhio gli altri tre tratti e i tre di «Misura»: ogni cosa detta nella `configurazione` dev'essere misurata. Nella pagina delle distanze la colonna «COM'ERA L'AEREO» non deve uscire dal foglio. Dietro `eventi_088` solo ciò che cambia un volo già registrabile; il foglio è un dato e si corregge e basta, dichiarandolo.
> 1. **L'ordine in volo autenticato** (§5.3): il comando parla al pilota per radio durante il volo, con tre forme (richiamo, attesa, cambio di compito: qui servono richiamo e attesa) e il codice della carta del giorno. Un ordine non autenticato, o col codice sbagliato, non si esegue. La risposta del pilota passa per il tasto della radio che c'è (il 5 delle manette), già sul nastro: nessun comando e nessun bit nuovo. Frasi procedurali, corte, nella tabella di `avvisi_hud.cpp` con la frase intera nel registro. A radio spenta l'ordine non arriva: decidi e dichiara che cosa vale allora per il giudizio. I limiti reali della radio (portata, orizzonte, quota) restano la base: se a bassa quota dietro una cresta l'ordine non può arrivare, non arriva.
> 2. **Il generatore di eventi di teatro** (§5.3, §7): funzione pura del seme della sortita, della data e di un contatore; pochi eventi rari che cambiano il calendario di un giorno. Niente dall'orologio; gli eventi non vanno sul nastro, si rigenerano. A regola spenta il calendario dev'essere quello di prima, e va provato. In questo nodo gli eventi sono tre: annullamento, falso allarme, allarme generale; il generatore dev'essere fatto perché i nodi 89, 95 e 96 ne aggiungano altri senza cambiare quelli che ci sono per uno stesso seme.
> 3. **P19 «Annullata»** (U14, variante A): una missione vera annullata in testata pista o richiamata in volo; fra il 3 e il 5% delle missioni vere in guerra fredda e in crisi, dal seme (PROPOSTA DI GIOCO, dichiarata), molto più rara ai gradini alti, mai in addestramento. Obbedire subito e rientrare puliti è il voto pieno e conta come missione eseguita bene; proseguire dopo un richiamo autenticato è una violazione col suo nome nel debriefing; eseguire un richiamo non autenticato è l'errore opposto. Entra nel giudizio del nodo 86 con una regola nominata («Obbedienza», o il nome che il foglio 2 suggerisce). Perché si possa provare e vedere senza aspettare il caso: un modo dichiarato per forzarla da riga di comando o da un foglio di prova.
> 4. **P20 «L'aereo di copertura»** (U13): un reparto di cacciabombardieri con base alla Sosna nel calendario militare, coi suoi orari; il tipo è una STIMA da confermare col dossier 13 (se serve, cerca in rete e dillo). La **finestra di copertura** in forma ridotta: decollare e rientrare mentre il reparto vola è attività normale per chi osserva; farlo a campo fermo è un fatto che si nota, e chi osserva sono i voli di corridoio a portata di vista (la forma piena aspetta G11). Decidi e dichiara che cosa costa: una prova fra le prove del nodo 54, non un numero nuovo inventato. Il reparto è un aereo vero per radar e difese delle due parti, coi limiti di sempre; a regola spenta non esiste.
> 5. **P13 «Allarme generale»** (evento; guerra fredda e crisi): un'alba in cui l'armata aerea decolla e atterra altrove; cielo amico pieno, radio sature, la Sosna che deve restare invisibile anche ai propri. Molti voli militari insieme: misura il costo per passo e dichiaralo (dev'essere dentro quello di `docs/06` §2). La fonte è debole, e il manuale lo dice.
> 6. **P17 «Antenna capovolta»** (evento; guerra fredda): un falso allarme di disturbo; la sortita è rinviata di una notte o vola in una notte di radio agitate. Colore del mondo, a costo quasi nullo, con lo stesso generatore.
> 7. **Scheda, briefing, debriefing**: dove e come il giocatore vede che un evento c'è (una riga nel fascicolo o nell'ordine, non una finestra nuova); il debriefing dice l'ordine ricevuto, l'ora, se era autenticato e che cosa ha fatto il pilota.
> 8. **Prove dentro il volo**: un richiamo autenticato eseguito: voto pieno; uno non autenticato eseguito: errore; un richiamo autenticato ignorato: violazione; stesso seme, stesso evento, e semi diversi danno la frequenza dichiarata su un lotto; una giornata d'allarme generale generata, coerente e dentro il costo misurato; il reparto di copertura che vola nei suoi orari e la finestra giudicata dentro e fuori; «Porta aperta» e una missione di prima identiche bit per bit a regola accesa e spenta **col calendario di prima**. Se una prova si può fare solo sulla tabella, dillo.
> 9. **Manuale** nei tre volumi (uso: come si risponde a un ordine e come si riconosce uno falso; riferimento: generatore, frequenze, formato; storia: che cosa è documentato e che cosa no per ciascun evento), glossario, README del motore. Appendice A, mascherina e scheda comandi solo se cambia l'uso di un tasto: il 5 delle manette prende un significato in più, e va scritto.
>
> **Non fare:** P12, P18 e il compito «non essere visto» (nodo 89); l'evento «aereo smarrito», il «fuori corridoio» e l'incidente con allerta (nodi 89, 95, 96); il cambio di compito in volo oltre la forma minima; la qualità dell'avversario (92); la zona (93). Non toccare `docs/07` §7 né `docs/09`.
>
> **Consegna** nella radice del worktree: `nodo_88_consegna.md` (come quella del nodo 87), `nodo_88_istantanee/` (la tabella di P4 corretta; l'HUD con un ordine in volo; il debriefing di un'annullata obbedita e di una ignorata; la carta o il quadro con l'allarme generale; il reparto di copertura alla Sosna; il briefing con la riga dell'evento), `v0.88.0_pilota.prz`. Il voto del pilota di prova su «Porta aperta» resta PARZIALE 3.

#### Nodo 89 — La firma messa alla prova: «Bersaglio di controllo» e «Ospite a Nohra»

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.88.3), poi:
>
> **Compito:** chiudere il primo lotto di F16 con P12 «Bersaglio di controllo» e P18 «Ospite a Nohra»: la sortita **fuori dal piano per ordine**, il giudizio a tre esiti, l'evento «aereo leggero smarrito» con gli elicotteri, il compito **«non essere visto»**, e dentro le prove lasciate aperte dal nodo 84 che qui servono (D61). In più, la misura dell'uscita bassa di «Lauda» (D71). Progetto `docs/10` §5.1 (P12, P18), §5.3, §6, §7, §8.1 riga 89. Regola `firma_089`, versione 0.89.0. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** `docs/10` §1.1, §3.4, §3.5, §5.1 (P12, P18, e P4, P5, P19 per i pezzi che riusi), §5.3, §6, §7, §9 (le verifiche da primo passo: che cosa fa la funzione FOTO dell'HUD del nodo 76 rispetto alla «foto ridotta» di P12); le consegne in `/media/randolph/Data/Claude/melchior-f19_f117/prova_a_mano/consegne/`: nodi 84, 87, 88 e correzioni 0.88.1, 0.88.2, 0.88.3 per intero; `docs/09` D61, D70, D71, D72; i dossier 26 (carta del giorno, parola d'ordine, risponditore), 13 (reparti e basi), 35 e 36 (precedenti; Nohra e la distanza dalla base sono STIMA del dossier). Nel codice: la catena del Patto (`patto.*`, `volo_patto.cpp`, `protezione_patto`, `zona_base_0883`), il risponditore e l'IFF, il rollio d'ala (`volo_segnali.cpp`), la radio e l'ordine in volo (nodo 88), il generatore di eventi (`eventi_teatro.*`, che il nodo 88 ha fatto perché il nodo 89 aggiunga l'aereo smarrito senza cambiare gli eventi che ci sono per uno stesso seme), il traffico civile e l'aviazione generale, gli elicotteri del nodo 53, i compiti (`volo_compiti.cpp`, «presenza»), `giudizio.*`, `pilota_prova.hpp`, `pilota_pista.hpp`, `pilota_tratti.hpp`. Verifica sul codice ogni cosa che il progetto dà per vera, e scrivi nella consegna dove sbagliava.
>
> **Che cosa fare, in quest'ordine:**
> 1. **Il piano spento per ordine.** Un foglio può dichiarare che la sortita è fuori dal piano: corridoio, finestra e zona della base non proteggono, ed è voluto. La catena del nodo 84 lavora come contro un ignoto, con armi vere, fino all'ordine di fuoco. Tocca la catena solo per spegnere il piano, nient'altro. La **parola d'ordine** (codice, risponditore, rollio d'ala: ci sono già) è la resa: la catena si ferma, e la prova è persa.
> 2. **Le prove di D61 che servono qui, dentro il volo**: il blocco del risponditore (IFF PERICOLO e Parol'), il codice che scade a mezzanotte nella catena nuova, la crisi sopra le colonne. Ognuna con un volo vero, o detto chiaramente se si può solo sulla tabella. Le altre voci di D61 restano fuori.
> 3. **Il compito «non essere visto»**: non essere visto da certi occhi (per nome o per genere: elicotteri, il civile, la base, un reparto) per un tempo o per tutta la sortita. Costruito sui compiti del nodo 87 e sulle battute dei sensori che il volo ha già, senza un sensore nuovo. «Visto» vuol dire quello che il modello sa davvero (radar, vista coi suoi limiti di luce e distanza): niente scorciatoie, e i limiti reali restano la base.
> 4. **P12 «Bersaglio di controllo»** (guerra fredda e crisi): si entra dal bordo del teatro verso un obiettivo interno come un intruso; all'obiettivo, una «presenza» al posto della bomba, come foto ridotta (chiarisci prima che cosa fa oggi la funzione FOTO dell'HUD; niente fotoregistratore inventato, G1 non c'è). **Giudizio a tre esiti** nel giudizio del nodo 86 con una regola nominata: mai tracciato; tracciato ma mai identificato; arreso con la parola d'ordine. Fallimento: farsi sparare, o farsi riconoscere da reparti che non dovevano sapere. In crisi il foglio dice che il rischio sale molto. Carico a baie vuote.
> 5. **L'evento «aereo leggero smarrito»** nel generatore (nuovo genere con la sua serie: gli eventi di prima per uno stesso seme non cambiano, e va provato), con gli elicotteri che lo scortano a Nohra (quelli del nodo 53: identificano, e basta). Raro nel calendario normale, forzabile per P18 e per le prove come l'annullata del nodo 88.
> 6. **P18 «Ospite a Nohra»** (guerra fredda): il Prizrak in volo deve sparire: non incrociare il civile, non farsi vedere dagli equipaggi degli elicotteri, non far accendere la base. Ordine in volo del comando, autenticato: «attendere», poi «rientrare» (la forma del nodo 88). Si aspetta in volo basso; il nemico è il carburante. Niente atterraggio fuori base (F5).
> 7. **Lauda, l'uscita dopo lo sgancio (D71).** Il pilota di prova sale a 45° dopo lo sgancio, e Kitzingen lancia da 25 km subito dopo l'attacco. Misura il volo intero di «Lauda» con un'uscita bassa dopo lo sgancio (radente, sfruttando il terreno verso il varco) al posto della salita, e scrivi chi vede l'aereo e da dove. Se l'uscita bassa è la tecnica giusta anche per P12 e P18, falla diventare il comportamento del pilota di prova nelle uscite dove serve, senza cambiare «Porta aperta» (impronta invariata) né i voli delle prove vecchie se non dichiarato e motivato. Nessuna manovra d'evasione dai missili (decisione dell'utente). Correggi il briefing di «Lauda»: «oltre i 15 km» non vuol dire fuori tiro; dopo l'attacco la batteria può sparare da 25 km. Scrivi l'esito che dà davvero, qualunque sia.
> 8. **Scheda, briefing, debriefing**: P12 e P18 nella scheda ai gradini giusti; il briefing di P12 dice che lo sa solo il vertice e che usare la parola d'ordine è perdere; il debriefing dice quale dei tre esiti, chi ha tracciato e chi ha identificato, e in P18 chi ha visto il Prizrak e quando.
> 9. **Prove dentro il volo**: P12 nei tre esiti, con la catena che arriva all'ordine di fuoco e si ferma alla parola d'ordine; P18 col civile che vede e che non vede; il compito «non essere visto» vinto e perso; l'aereo smarrito con la frequenza dichiarata su un lotto di semi, e gli eventi del nodo 88 invariati per uno stesso seme; le prove di D61 del punto 2; Lauda col nuovo esito; «Porta aperta» e una missione di prima identiche bit per bit a regola accesa e spenta. Se il pilota di prova non sa volare una cosa, dillo e prova ciò che si può, senza fingere il resto.
> 10. **Manuale** nei tre volumi (uso: come si vola una sortita fuori dal piano, quando usare la parola d'ordine e che cosa costa, come si aspetta in P18; riferimento: piano spento, compito «non essere visto», evento, tre esiti; storia: che cosa è documentato e che cosa è finzione, Nohra STIMA), glossario, README del motore. Appendice A, mascherina e scheda comandi solo se cambia l'uso di un tasto: meglio che non cambi.
>
> **Non fare:** il fotoregistratore (G1) o un apparato che non esiste; chi guarda dai voli di corridoio in forma piena (G11); l'atterraggio fuori base (F5); il «fuori corridoio» e l'incidente con allerta (nodi 95, 96); la qualità dell'avversario (92); la zona sulla carta (93); il rifornimento (90–91); la correzione C degli ostacoli larghi; la zona della base per chi vola il circuito a mano (D72). Non toccare `docs/07` §7 né `docs/09`.
>
> **Consegna** nella radice del worktree: `nodo_89_consegna.md` (come quella del nodo 88: in breve, punto per punto, dove il progetto sbagliava, scelte da guardare, non provato, visto e non toccato, prove vecchie toccate, file, riga per il LEGGIMI), `nodo_89_istantanee/` (scheda coi due ordini; briefing di P12 e P18; il debriefing di P12 nei tre esiti; l'HUD con l'ordine «attendere»; la carta o il quadro con l'aereo smarrito e gli elicotteri; il debriefing di P18; il debriefing di «Lauda» con l'uscita bassa), `v0.89.0_pilota.prz`. Il voto del pilota di prova su «Porta aperta» resta PARZIALE 3.

#### Nodo 91 — L'appuntamento, la notte, la radio, i guasti

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.90.1), poi:
>
> **Compito:** il secondo nodo del rifornimento in volo (voce F15), dopo la 0.90.0 (sonda, serbatoi, cisterna nel calendario) e la 0.90.1 (cestello, contatto, es16, il pilota di prova che si aggancia). Progetto vincolante **`docs/11_progetto_rifornimento_in_volo.md`**: §1.2 (R1–R12 accettate), §4.5, §6.5–§6.8, §7 per intero, §8, §9 riga 91, §10; con le correzioni delle consegne del nodo 90 e della 0.90.1. Regola **`rifornimento_091`**, spenta in `scena_replay.cpp` per i nastri prima della 0.91.0 e non scritta sul nastro; ha bisogno di `rifornimento_090` e `rifornimento_0901`. Versione 0.91.0. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Decisioni dell'utente del 03/12/2026 (docs/09 D76):** (a) la sonda vista dalla cabina **resta dov'è**, anche se attraversa l'angolo in basso a sinistra del vetro dell'HUD: è ciò che il pilota vedrebbe; non spostarla. (b) **es17 prende i 3000 kg in tre agganci** sui tratti dritti del circuito di oggi: niente travaso in virata, circuito invariato.
>
> **Da leggere:** `docs/11` per intero; `docs/ricerca/34_rifornimento_in_volo.md`; le consegne del nodo 90 e della 0.90.1 in `/media/randolph/Data/Claude/melchior-f19_f117/prova_a_mano/consegne/` (`nodo_90/`, `correzione_0901/`), e quelle dei nodi 88 (ordini in volo) e 89; `docs/09` D75 e D76; nel codice ciò che le due metà del nodo 90 hanno fatto (`app/sonda.hpp`, `app/cestello.*`, `app/volo_cestello.cpp`, `app/volo_rifornimento.cpp`, `app/pilota_rifornimento.hpp`, le prove `prove_rifornimento_090*` e `_0901*`), gli ordini in volo (`app/eventi_teatro.hpp`, `app/volo_ordini.cpp`), la radio (`volo_radio.cpp`, `EtereRadio`), i posti d'ascolto, le luci (`luci_bordo`), l'IRST (nodo 78), i guasti del calendario (`abort_militare`), `danno_componenti`, la pioggia sul vetro, `motore_pompaggio`, il motore degli esercizi.
>
> **Che cosa fare, in quest'ordine:**
> 0. **Primo passo, prima del codice:** (a) **es17 col carburante vero**: con 3000 kg alla partenza dalla Sosna, il Prizrak arriva alla zona, aspetta, fa i tre agganci e rientra con la riserva? Misuralo col pilota di prova della 0.90.1 (consumi, tempi, finestra di 20 minuti). Se non torna, fermati su quel punto e riferisci le misure con le alternative (più carburante alla partenza, finestra più lunga, meno kg): è una decisione dell'utente, non si ritoccano i consumi. (b) **La notte di es18**: una data dell'autunno 1986 senza luna piena e col tempo buono che il teatro sa fare (dossier 07 §8, la luna del gioco), e se il pilota di prova trova la cisterna di notte con l'IRST e le luci minime; dichiara la data. (c) **L'ordine «appuntamento»**: se la famiglia degli ordini in volo del nodo 88 regge una forma nuova coi suoi parametri (ora, quota, conferma, sposta, cambia quota, annulla) senza cambiare ciò che i nastri di prima mostrano; il prossimo genere libero degli eventi di teatro (il 5, se il nodo 89 ha preso il 4: verifica).
> 1. **L'appuntamento come ordine in volo** (`docs/11` §6.8): il foglio fissa ora, zona, quota e cisterna; il comando, autenticato con la carta del giorno, **conferma**, **sposta** l'ora di 10–20 minuti, **cambia quota** o **annulla**, secondo ciò che la cisterna fa davvero nel calendario (§4.5). Un appuntamento confermato non chiede risposta; «Obbedienza» guarda che cosa fa l'aereo (PROPOSTA DI GIOCO, il manuale spiega la differenza dal nodo 88). Un annullamento non autenticato non si esegue. Un'annullata chiusa obbedendo vale «non giudicata», come le richiamate della 0.89.1.
> 2. **La radio** (§6.8): di serie silenzio; se il pilota parla (tasto 5, leva SILENZIO abbassata, canale della cisterna) il gioco sceglie la frase secondo il momento («Иду на контакт», «Контакт!», «Иду на расцеп!», il ringraziamento); è un'emissione che i posti d'ascolto prendono (regola dei 150 km del nodo 80) e diventa una prova di grado «radio o emissione»; una chiamata in chiaro vale un punto di sospetto. Le frasi della cisterna in modo normale, composte e dichiarate composte. Il comando parla a una via.
> 3. **La notte**: le luci minime della cisterna (contenitore e poco altro) per il disegno e per gli osservatori; il faro della sonda solo nell'ultimo tratto, che conta per la difesa come già fa dalla 0.90.0; il ritrovo con l'IRST e col rilevamento dato prima del decollo (R10); il radar di bordo si può usare e lascia la sua prova.
> 4. **I guasti della cisterna** (§4.5): non parte, rientra in trasferta, il tubo non si svolge, una luce del contenitore spenta di notte, la valvola che non apre, il cherosene dalla giunzione; dal seme, con le probabilità STIMA dichiarate; con l'ordine del comando che arriva quando deve. **I contatti sbagliati** (§6.5, R7-A): tubo che frusta e cestello strappato che resta sulla sonda (la sonda non rientra, firma `sonda_fuori` alta fino a terra, più il traliccio ×1,5 STIMA, la cisterna non rifornisce più), punta spezzata, cherosene sul parabrezza, raro cherosene nella presa (`motore_pompaggio`), urto del muso col tubo o col cestello (rivestimento, raramente parabrezza), urto con la cisterna (lo schianto, già fatto per volumi). Rari e dichiarati: **non** se ne inventano altri. Gli avvisi corti che mancano («SONDA FUORI», «SONDA DENTRO», «CESTELLO SULLA SONDA») e i guasti nell'Ekran.
> 5. **Il giudizio completo** (§7.3): emissioni a basso profilo, luci a notte, il rientro con la riserva (voto 2 sotto la soglia), cestello strappato o punta spezzata che fanno l'aggancio da 2, l'urto con la cisterna che fa il volo perso, «non giudicata» per l'annullata obbedita; `travaso_kg` fra le fini degli esercizi.
> 6. **es17 «Сцепка-1»** (giorno, 3000 kg alla partenza e 3000 kg presi **in tre agganci**, silenzio radio) e **es18 «Сцепка-2»** (notte senza luna piena, 4500 m, cisterna a luci minime, faro solo nell'ultimo tratto, ritrovo con l'IRST, guasti possibili), nella scheda d'addestramento dopo es16. **La variante di guerra** (§7.4, R11-A): in guerra limitata e convenzionale la cisterna vola a luci spente salvo il contenitore e aspetta 10 minuti invece di 20; dichiarata, non un esercizio di serie.
> 7. **Prove dentro il volo** (`docs/11` §9 riga 91): es17 volato dal pilota di prova, passati i 3000 kg in tre agganci, rientro con la riserva, voto ≥ 4; es18 di notte: ritrovo con l'IRST e aggancio (se il pilota non ci riesce di notte, dillo con le misure e la verifica a mano dell'utente diventa obbligatoria); un guasto «cisterna rientrata» forzato: l'ordine autenticato arriva e il rientro vale «non giudicata»; un annullamento non autenticato ignorato; un «Контакт!» detto col tasto: il posto d'ascolto lo prende e la prova esce; un contatto a 5 m/s forzato: punta spezzata o cestello sulla sonda, firma alta fino a terra, voto 2; «Porta aperta», es16 e una missione di prima identiche bit per bit a regola accesa e spenta; tutti i nastri fedeli.
> 8. **Manuale** completo del rifornimento nei tre volumi (uso: capitolo 16 con appuntamento, notte, radio, che cosa fare se va male, es17 ed es18; riferimento: ordine «appuntamento», guasti, giudizio, frasi, numeri con STIMA e PROPOSTA; storia: la sezione «che cosa è documentato, e che cosa no» chiusa), glossario («Контакт», «Иду на расцеп»), README del motore. Ogni tasto o uso nuovo in **appendice A, mascherina e scheda comandi** delle opzioni.
>
> **Non fare:** l'Il-78 (R1); una marca sull'HUD (R3); la bassa quota (R2); il serbatoio di baia nella linea del carburante (R12); il travaso in virata o un circuito diverso (D76 b); spostare la sonda (D76 a); toccare le soglie che sono della taratura a mano con l'utente, che viene dopo questo nodo (onda di prua, turbolenza, tentativo, luci: D76, da guardare), salvo un errore dimostrato. Non toccare `docs/07` §7 né `docs/09`.
>
> **Consegna** nella radice del worktree: `nodo_91_consegna.md` (come quella della 0.90.1: in breve, primo passo, punto per punto, dove il progetto sbagliava, scelte da guardare, non provato, visto e non toccato, prove vecchie toccate, file, riga per il LEGGIMI), `nodo_91_istantanee/` (es18 di notte dalla cabina con la cisterna a luci minime e il cestello; l'ordine «appuntamento» nella striscia della radio; un cestello rimasto sulla sonda; il debriefing di es17 e di es18 del pilota di prova; la scheda d'addestramento con es16–es18; la mascherina se cambia), `v0.91.0_pilota.prz` e i nastri di es17 ed es18 del pilota di prova. Il voto del pilota di prova su «Porta aperta» resta PARZIALE 3. Se una risposta viene bloccata da un filtro di sicurezza, ci si ferma e lo si riferisce.

#### Correzione 0.90.1 — Il cestello e il contatto

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.90.0), poi:
>
> **Compito:** la seconda metà del nodo 90, che il sottoagente ha diviso come prevede `docs/11` §9 (consegna in `prova_a_mano/consegne/nodo_90/nodo_90_consegna.md`, §2). La 0.90.0 ha la sonda, i serbatoi che si riempiono, la cisterna Su-24M con l'UPAZ nel calendario, la zona riservata e l'urto per volumi; mancano **il tubo e il cestello, il contatto, il travaso, il distacco, la spia «СЦЕПКА», le luci del contenitore, l'aiuto `rifornimento_aiuto`, es16 «a secco» e il pilota di prova che si aggancia davvero**. Progetto vincolante `docs/11` (R1–R12 accettate dall'utente il 02/12/2026): §6 per intero, §7.1–§7.3 per es16, §8, §9 riga 90 e «il pilota di prova che si aggancia», §10; con le correzioni al progetto della consegna del nodo 90 (§4: la sonda vera sta 0,3 m dietro la punta del muso, a 14° a sinistra dell'occhio; il tubo è di 28 m; tratti del circuito di 31 km). Versione 0.90.1. Lavori nel tuo worktree, sul ramo della correzione.
>
> **Regole:** una regola nuova **`rifornimento_0901`** per tutto ciò che questa correzione aggiunge al volo (tubo, cestello, contatto, travaso, guida della cisterna col vento, misure e fini degli esercizi), spenta in `scena_replay.cpp` per i nastri prima della 0.90.1 e non scritta sul nastro; ha bisogno di `rifornimento_090`. Più la regola d'aiuto **`rifornimento_aiuto`** (R6-A, livello «indulgente»), che il giocatore sceglie e che **si scrive sul nastro** come le altre regole del volo scelte dal giocatore: guarda come le regole scelte vanno oggi sul nastro e se c'è posto nel formato `PRZRPLY9` senza rompere i nastri vecchi; se serve un formato nuovo, fermati su quel punto e dillo prima di farlo. Se la via giusta è un'altra (per esempio tutto sotto `rifornimento_090` perché nessun nastro della 0.90.0 può avere una cisterna), dimostralo e dichiaralo.
>
> **Da leggere:** `docs/11` per intero; `docs/ricerca/34_rifornimento_in_volo.md`; la consegna del nodo 90 in `prova_a_mano/consegne/nodo_90/` (tutta, istantanee comprese) e quelle dei nodi 71 (esercizi), 87 (tabella di scoperta) e 89; `docs/09` D75; nel codice ciò che la 0.90.0 ha fatto (`app/sonda.hpp`, `app/volo_rifornimento.cpp`, `test/prove_rifornimento_090.cpp`, la cisterna in `traffico_aereo` e `voli_vivi.cpp`, l'urto in `cielo_incontri`), il motore degli esercizi, `pilota_tratti.hpp`, il fly-by-wire, la turbolenza di Dryden (nodo 39), la scia (nodo 51), i gesti (nodo 84.1).
>
> **Che cosa fare, in quest'ordine:**
> 0. **Primo passo, prima del codice:** (a) la via delle regole e del nastro qui sopra; (b) se in aria calma, dietro la cisterna nel suo circuito a 4000 m e 550 km/h indicati, il Prizrak si tiene nella finestra del travaso (+1/−3,5 m, `docs/11` §6.4) con la manetta e il fly-by-wire veri: misura con un anello semplice prima di scrivere il pilota; se il modello di volo non lo permette (oscillazioni, risposta del motore), fermati su quel punto e riferisci le misure, senza ritoccare il modello per farlo tornare; (c) la σ della turbolenza a 4000 m (oggi quella dei 300 m, STIMA dichiarata): misura quanto sposta il cestello e dillo; se è chiaramente troppo forte proponi un valore con la fonte, non cambiarlo da solo per tutto il volo.
> 1. **Tubo e cestello come oggetti** (`docs/11` §6.1–§6.2): stato nel passo (testa del cestello, velocità, tubo svolto), equilibrio a 28 m sotto l'asse con l'angolo che cala con la pressione dinamica, oscillatore smorzato spinto dalla turbolenza col seme suo, dall'onda di prua del Prizrak (STIMA) e da una lieve corrente dietro il contenitore (STIMA); la scia lontana del nodo 51 resta spenta entro 300 m (già fatto: verificalo). Il tamburo: 14 m di corsa, ±2,5 m/s, interruzione oltre 3 m/s o a tubo tutto fuori. Dati in `data/aerei/cisterne/upaz.toml` riga per riga col grado di confidenza. La cisterna tiene la velocità rispetto all'aria col vento (rimandato dalla 0.90.0, consegna §4 punto 7). Tubo, cestello e luci si disegnano dallo stato; dalla cabina il cestello a 6–8 m si vede bene.
> 2. **Il contatto, il travaso, il distacco** (§6.4): raggio di presa 0,3 m, la tabella delle chiusure, il livello indulgente con `rifornimento_aiuto` (raggio doppio, forbice 0,4–3,5 m/s, il debriefing lo dice); il travaso a 1600 l/min con `SistemiAereo::rifornisci` della 0.90.0; la finestra; il distacco. Ogni estrazione dal seme della sortita, dal numero del tentativo e da un contatore; un'impronta sua della scena, a zero se non c'è un rifornimento (§8). I contatti sbagliati del §6.5 sono del **nodo 91**: qui solo l'esito «niente aggancio», contato come tentativo.
> 3. **La spia «СЦЕПКА»** sul pannello del carburante e il **totalizzatore** del travaso (§6.7, PROPOSTA dichiarata); **le luci del contenitore** verde, gialla, rossa e il verde lampeggiante «pronto» (§6.6, R4-A, rosso e lampeggio PROPOSTA); gli avvisi corti «СЦЕПКА», «TRAVASO FINITO», «SONDA: TROPPO VELOCI» (gli altri sono del nodo 91). **Niente sull'HUD** (R3-A).
> 4. **es16 «Сцепка» a secco** (R9, §7.1–§7.3): esercizio 16 nella scheda d'addestramento, di giorno, tre agganci senza travaso con distacco; il foglio con `[rifornimento]` (sezione della 0.90.0); le misure relative alla cisterna e le fini nuove del §7.2 (`in_fila`, `contatto_cestello`, `distacco`; `travaso_kg` per il nodo 91), generali per gli esercizi; il giudizio del §7.3 con le soglie del 5, 4 e 3 (PROPOSTA DI GIOCO), solo per ciò che es16 misura. Debriefing con gli agganci, i tentativi e le chiusure.
> 5. **Prove dentro il volo** (`docs/11` §9 riga 90): **il pilota di prova che si aggancia davvero** (`pilota_rifornimento.hpp`, tre anelli sullo stato vero: manetta sulla distanza lungo il tubo con 1,5 m/s nell'ultimo metro, cloche sull'errore verticale attraverso il fly-by-wire, rollio sull'errore laterale): es16 in aria calma, tre agganci entro tre tentativi l'uno, «СЦЕПКА» accesa, nessuno schianto; con la turbolenza del giorno i tentativi si contano e gli esiti si ripetono uguali dallo stesso seme; un travaso vero di 3000 kg dopo un aggancio del pilota (massa, frazioni, baricentro, tetto); la tabella di scoperta del nodo 87 **volata** contro un radar di fronte con la sonda fuori (nella 0.90.0 era solo calcolata sulla firma); «Porta aperta» e una missione di prima identiche bit per bit a regola accesa e spenta; i nastri della 0.90.0 fedeli. **Se il pilota non aggancia nemmeno in aria calma**, lo dici con le misure, la prova del travaso resta con l'aggancio imposto e dichiarato, e la verifica a mano dell'utente diventa obbligatoria.
> 6. **Manuale** nei tre volumi per ciò che nasce qui (volume 1 capitolo 16: avvicinamento, fila, contatto, travaso, distacco, luci, es16, l'aiuto; volume 2: tubo e cestello, contatto, luci, spia, misure e fini degli esercizi, regole, numeri con STIMA e PROPOSTA; volume 3: la sezione storica se cambia), glossario, README del motore. Ogni tasto o uso nuovo (l'aiuto nelle opzioni, se ha un tasto) in **appendice A, mascherina e scheda comandi** delle opzioni.
>
> **Non fare:** l'appuntamento come ordine in volo, la notte e le luci minime, la radio e le frasi, i guasti della cisterna e i contatti sbagliati del §6.5, es17 ed es18, la variante di guerra (tutto nodo 91); l'Il-78 (R1); una marca di guida sull'HUD (R3); la bassa quota (R2); il serbatoio di baia nella linea del carburante (R12); le voci di D75 (si guardano con l'utente). Non toccare `docs/07` §7 né `docs/09`.
>
> **Consegna** nella radice del worktree: `correzione_0901_consegna.md` (come quella del nodo 90: in breve, primo passo, punto per punto, dove il progetto sbagliava, scelte da guardare, non provato, visto e non toccato, prove vecchie toccate, file, riga per il LEGGIMI), `correzione_0901_istantanee/` (il cestello visto dalla cabina con le luci verde e gialla; l'aggancio con la «СЦЕПКА» accesa; tubo e cestello dall'esterno; il debriefing di es16 del pilota di prova; la scheda d'addestramento con es16; la mascherina se cambia), `v0.90.1_pilota.prz`. Il voto del pilota di prova su «Porta aperta» resta PARZIALE 3. Se una risposta viene bloccata da un filtro di sicurezza, ci si ferma e lo si riferisce.

#### Nodo 90 — Il Prizrak, la cisterna, l'aggancio

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.89.1), poi:
>
> **Compito:** il primo dei due nodi del rifornimento in volo (voce F15): il Prizrak con la sonda, la cisterna Su-24M con l'UPAZ come volo del calendario, il tubo e il cestello, l'aggancio e il travaso, e l'esercizio «a secco» (es16). Progetto **`docs/11_progetto_rifornimento_in_volo.md`**, che è vincolante: §1.2 (decisioni R1–R12, **tutte accettate dall'utente il 02/12/2026** come raccomandate), §2 (stato di oggi e dove il dossier sbagliava), §3–§6, §7.1–§7.3 per es16, §8 (determinismo e nastro), §9 riga 90 e «il pilota di prova che si aggancia», §10. Regola `rifornimento_090`, più la regola d'aiuto `rifornimento_aiuto` (R6) che si scrive sul nastro. Versione 0.90.0. Lavori nel tuo worktree, sul ramo del nodo.
>
> **Da leggere:** `docs/11` per intero; `docs/ricerca/34_rifornimento_in_volo.md`; `docs/10` §8.3; le consegne dei nodi 88 e 89 e delle correzioni 0.88.x e 0.89.1 in `/media/randolph/Data/Claude/melchior-f19_f117/prova_a_mano/consegne/` (per i piloti di prova, la suite a fette, le regole e i nastri); `data/modelli/FORMATO.md`; nel codice tutto ciò che `docs/11` §11.3 elenca. Verifica sul codice ogni cosa che il progetto dà per vera, e scrivi nella consegna dove sbagliava.
>
> **Che cosa fare, in quest'ordine:**
> 0. **Primo passo, prima del codice:** (a) se nei comandi del nastro c'è un bit libero per il tasto della sonda o se serve un formato nuovo (`PRZRPLY10`): scegli la via che non rompe i nastri vecchi e dichiarala; (b) se il Prizrak a circa 25 t, a 4500 m e 520 km/h tiene la cisterna senza postbruciatore, misurato col modello di volo: se non la tiene, ti fermi su quel punto e lo riferisci con le misure (è un limite reale, non si ritocca il motore per farlo tornare); (c) se il nodo, visto il codice, va diviso come dice `docs/11` §9 (90 e correzione 0.90.1): se sì, dillo nella consegna e fai la prima metà per intero.
> 1. **L'urto vicino alla cisterna** (`docs/11` §2.3, §6.3): oggi dietro un volo l'urto è un cilindro di 15,8 m e il ricevitore si schianterebbe durante il travaso lecito. Urto per volumi vicino alla cisterna e le esclusioni del §6.3 (quasi incontro, «chi vola può vederti», rapporto al controllore), dietro la regola; a regola spenta il cilindro di prima per tutti.
> 2. **I serbatoi che si riempiono** (`docs/11` §2.1, §5.3, R12): una funzione di riempimento sua; i cinque interni alla stessa frazione, il serbatoio di baia no; baricentro fermo in AUT; tetto dei serbatoi. Il difetto di oggi (carburante che sale) a regola spenta resta com'è.
> 3. **La sonda sul Prizrak** (R5, §5.1–§5.2): a sinistra del muso, ruota fuori da uno sportello; modello, tavole e disegni; leva, tasto e faro sul pannello; tempi, limiti, guasti (come lo sportello del cannone); resistenza nel contributo; configurazione `sonda_fuori` in fondo a `firma.toml`, dal generatore, con l'addendo per banda. «Porta aperta» non la usa mai: impronta invariata, misurata.
> 4. **La cisterna nel calendario** (R1, R2, R8, §4): Brand fra le basi (dalla ricerca di `docs/11` §11.1), la missione d'evento che la fa decollare solo quando un foglio dichiara un rifornimento, il circuito nord-sud nella zona fra Zeitz, Gera e Altenburg, la zona riservata fra 2000 e 6000 m nell'ora del rifornimento (togliere i MiG-23 a 5000 m di `REGG_MIG23` da lì), la guida sua che tiene quota, velocità e prua (i voli militari vivi oggi sono a cinematica semplice), il rientro. Calendario dello stesso giorno con e senza il foglio: identico fuori dalla zona riservata.
> 5. **Tubo, cestello, contatto** (R4, R6, §6): tubo e cestello come oggetti con la loro fisica di gioco, deterministica, coi limiti reali del dossier (velocità e quote d'impiego, velocità di contatto, portata del travaso 1600 l/min); la scia vicina (oggi la scia comincia a circa 750 m: serve quella dei primi metri per l'onda di prua, dichiarata STIMA); il contatto, il travaso, il distacco; la spia «СЦЕПКА» sul pannello (R3: niente sull'HUD); le luci del contenitore verde, giallo e rosso (R4, rosso «non agganciare / stacca», dichiarato); il livello «indulgente» (R6).
> 6. **es16 «a secco»** (R9, §7.1–§7.3): l'esercizio d'addestramento di giorno, nella scheda d'addestramento, con misure e fini nuove degli esercizi; giudicato come gli esercizi del nodo 71.
> 7. **Prove dentro il volo** (`docs/11` §9 riga 90): il pilota di prova che si aggancia davvero (`pilota_rifornimento.hpp`), in aria calma tre agganci entro tre tentativi l'uno, «СЦЕПКА» accesa, nessuno schianto; con la turbolenza i tentativi si contano e gli esiti si ripetono dallo stesso seme; travaso imposto di 3000 kg (massa, frazioni, baricentro, tetto); la sonda fuori accorcia la tabella di scoperta del nodo 87 come atteso; il Prizrak nella cella della cisterna dà una traccia sola al quadro NATO; «Porta aperta» e una missione di prima identiche bit per bit a regola accesa e spenta. **Se il pilota non aggancia nemmeno in aria calma**, lo dici, la prova del travaso resta con l'aggancio imposto e dichiarato, e la verifica a mano dell'utente diventa obbligatoria.
> 9. **Difetto piccolo fuori tema, segnalato dall'utente il 02/12/2026** (docs/09 D74): nella scheda degli ordini, sulle righe degli ordini non offerti a quella situazione, restano puntini isolati a destra e sotto la riga rossa del perché (dopo «GUERRA CONVENZIONALE», «GUERRA INIZIATA», sotto la «G» di «GUERRA»): con ogni probabilità code e virgole del sommario in corsivo che il retino lascia passare. Si vede in `prova_a_mano/consegne/correzione_0891/correzione_0891_istantanee/scheda_pagina_1.png` e già nella 0.89.0. Trova la causa e toglila; una prova che, sulle righe non offerte, non ci siano pixel d'inchiostro fuori dalla riga del perché. Solo disegno: impronta e nastri invariati.
> 8. **Manuale** nei tre volumi (uso: come si esce con la sonda, come si legge il cestello e le luci, es16; riferimento: sonda, cisterna, zona, contatto, regole, numeri con STIMA e PROPOSTA DI GIOCO; storia: il programma, il Su-24M con l'UPAZ, perché niente Il-78 nel 1986), glossario, README del motore. I comandi nuovi (leva e tasto della sonda, faro) in **appendice A, mascherina e scheda comandi** delle opzioni.
>
> **Non fare:** l'appuntamento come ordine in volo, la notte e le luci minime, la radio, i guasti della cisterna e dei contatti sbagliati, es17 ed es18, la variante di guerra (nodo 91); l'Il-78 (R1); una marca di guida sull'HUD (R3); la bassa quota (R2); il serbatoio di baia nella linea del carburante (R12). Non toccare `docs/07` §7 né `docs/09`.
>
> **Consegna** nella radice del worktree: `nodo_90_consegna.md` (come quella del nodo 89: in breve, punto per punto, dove il progetto sbagliava, scelte da guardare, non provato, visto e non toccato, prove vecchie toccate, file, riga per il LEGGIMI), `nodo_90_istantanee/` (il Prizrak con la sonda fuori dall'esterno e dalla cabina; la cisterna nel suo circuito; il cestello visto dalla cabina con le luci verde e gialla; la «СЦЕПКА» accesa; il debriefing di es16; la tavola o il disegno con la sonda; la mascherina coi tasti nuovi), `v0.90.0_pilota.prz`. Il voto del pilota di prova su «Porta aperta» resta PARZIALE 3.

#### Correzione 0.89.1 — La scheda degli ordini a pagine, e i testi che escono dal foglio

Dalla consegna del nodo 89 (docs/09 D73). **Scelta dell'utente (02/12/2026): prima di andare avanti si sistema la scheda.** Con dieci ordini del gioco la scheda (`ScenaMissione`, dieci righe al più: `ordini_.resize(10)`) non ha più posto per le missioni fatte con l'editor, che spariscono; i tasti 1–8 scelgono i primi otto, il nono e il decimo solo col clic; 9 e 0 sono la partita veloce e l'editor.

Da fare:
1. **La scheda a pagine.** Tutti gli ordini, quelli del gioco e quelli dell'editor, raggiungibili senza limite di numero: pagine di al più otto righe (o quante ne stanno senza stringere, ragionato), con l'indicazione della pagina («PAGINA 1 DI 2») e un modo per voltare pagina col mouse e con la tastiera che **non tolga nessun tasto di oggi** (le frecce e il clic sulla riga della situazione, 1–8, 9 la partita veloce, 0 l'editor, Invio, Esc). Prima di scegliere i tasti per voltare pagina guarda l'appendice A e la mappa dei comandi: niente conflitti. I tasti 1–8 scelgono le righe della pagina che si vede. Le missioni dell'editor restano distinte da quelle del gioco (come oggi: dopo, e riconoscibili). La scelta e la pagina restano coerenti quando si cambia situazione (gli ordini non offerti a quel gradino restano visibili con la loro riga rossa, come oggi). Se esistono prove o istantanee che contano sulle dieci righe, adeguale e dillo.
2. **La descrizione di «Bersaglio di controllo» esce dal margine destro** della scheda (istantanea `prova_a_mano/consegne/nodo_89/nodo_89_istantanee/scheda_guerra_fredda.png`). Controlla tutte le righe di descrizione di tutti gli ordini: nessuna esce dal foglio. Si accorcia il testo nel foglio della missione, o si va a capo, come torna più pulito; una prova che lo misuri per tutti gli ordini con la larghezza del carattere vero.
3. **«Tratti validi 0 su 1» accanto a RIUSCITA 5** nel debriefing di «Ospite a Nohra» (`debriefing_p18.png`): il richiamo eseguito vale come missione eseguita (regola «Obbedienza»), ed è giusto, ma il sommario si legge come una contraddizione. Fai dire al sommario perché (per esempio «Tratti validi 0 su 1 (richiamata)») o non mostrare i tratti quando l'ordine li ha annullati: scegli e dichiara. Vale per ogni missione con richiamo eseguito (P19 compresa).
4. **Il sommario del debriefing che esce dal foglio** (D53, visto di nuovo al nodo 89 e nella 0.88.1 con «Cintura nord»): le righe sotto il voto escono dal riquadro in basso. Dalle a pagine, o scorrile, col modo che il debriefing già usa per le altre pagine (frecce su e giù: «SU E GIÙ: EVENTO»; guarda che cosa è libero); nessuna riga si perde. Una prova che, sui debriefing dei voli interi della suite, misuri che tutte le righe stanno nel riquadro o sono raggiungibili.
5. **Comandi**: se nasce un tasto o un uso nuovo, appendice A, mascherina e scheda comandi delle opzioni, oltre al manuale (volume 1, la scheda degli ordini e il debriefing).

Solo interfaccia e testi: niente stato del volo, nessuna regola nuova a meno che cambi un testo di un nastro vecchio rigiocato (allora dietro una regola spenta per i nastri prima della 0.89.1). Vincoli di sempre: impronta del pilota di prova su «Porta aperta» `B11DD66B7D36DB3C` (28 776 passi, PARZIALE 3, 479,6 s) invariata; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; build e suite con `engine/costruisci.sh --pulito` (serve il collegamento `tools/deps`); niente commit, tag, push o merge. Consegna in `correzione_0891_consegna.md` nella radice del worktree, con la riga per il LEGGIMI, il nastro `v0.89.1_pilota.prz`, e in `correzione_0891_istantanee/` la scheda in due pagine con una missione dell'editor, la scheda in guerra fredda senza testi fuori dal foglio, il debriefing di «Ospite a Nohra» e uno di un volo con molte righe. Se una risposta viene bloccata da un filtro di sicurezza, ci si ferma e lo si riferisce.

#### Correzione 0.88.1 — Il pilota di prova che rientra, e i difetti piccoli

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.88.0), poi:
>
> **Compito:** una correzione prima del nodo 89, scelta dall'utente il 25/11/2026 dopo il punto della situazione. Soprattutto: il pilota di prova deve saper chiudere le missioni che partono dalla Sosna, perché senza di lui nessun volo intero si può provare (lo hanno lasciato aperto i nodi 85, 86, 87 e 88). Poi difetti piccoli noti e la suite a fette. Versione 0.88.1. Lavori nel tuo worktree, sul ramo della correzione.
>
> **Da leggere:** le consegne dei nodi 85–88 in `/home/randolph/Claude/melchior-f19_f117/prova_a_mano/consegne/` (le parti «non provato» e «visto e non toccato»); `docs/09` D26, D31, D63, D66, D68, D69; nel codice il pilota di prova (`volo_prova.*`, il pilota della regia, `app/pilota_tratti.hpp` del nodo 87), le prove dei nodi 85–88, `engine/costruisci.sh`.
>
> **Che cosa fare, in quest'ordine:**
> 1. **Il pilota di prova che chiude le missioni dalla Sosna.** Oggi a 1700 s è ancora in volo e non atterra. Trova perché (rotta, piano, ritorno, atterraggio alla Sosna) e fallo arrivare alla fine: atterrato e fermo, o la missione chiusa come la chiude un pilota vero. **Il volo del pilota su «Porta aperta» non deve cambiare di un passo** (è l'impronta): ciò che cambia deve valere solo dove oggi il pilota non sa fare. Il pilota non va sul nastro, ma i nastri del pilota sì: tutti fedeli. Se per atterrare alla Sosna serve qualcosa che il mondo non ha (luci, guida), dillo e non inventarlo.
> 2. **Le prove sul volo intero che mancavano**, ora che si può: una missione che parte dalla Sosna (per esempio «Cintura nord») volata per intero ai gradini ammessi, con esito e voto del nodo 86 giudicati sul volo vero; «Poligono in casa» e «Misura» dal decollo all'atterraggio, col pilota dei tratti dove serve; il decollo e l'atterraggio a baie vuote. Tieni d'occhio il tempo della suite: se un volo intero costa troppo, mettilo in una prova lunga separata e dichiaralo.
> 3. **La suite a fette in `engine/costruisci.sh`:** le prove in più processi insieme (`prove --first=N --last=M`, come hanno fatto i sottoagenti dei nodi 86–88), con un riepilogo vero (casi totali, falliti, quali), e uscita non zero se uno fallisce. Il conteggio dev'essere quello di `prove --count`; nessun caso perso né contato due volte. Tieni un modo per la corsa di prima con `ctest`. Scrivilo nel README del motore.
> 4. **I difetti piccoli dell'interfaccia:** la striscia della cuffia che taglia gli ordini lunghi (D69: «GRANIT: 281, RIENTRARE ALLA»); «OPZIONI: CLIC QUI O TASTO O» che esce dal foglio della scheda degli ordini (D66); le sigle P1–P3 sovrapposte sulla carta di «Misura» (D68); «VELOCITà» con la à minuscola nella striscia degli esercizi (D68). Solo disegno: niente sul nastro, niente regola.
> 5. **D26:** l'editor non scrive `[carico]` e lo toglie a una missione che lo aveva (`DatiMissione::in_toml`). Va conservato e riscritto; prova di andata e ritorno.
> 6. **D31:** in `difesa.cpp` l'`else rsbn_.f_ghz = 0.0` sotto la riga del radar meteo; correggilo senza cambiare niente coi dati del gioco (provalo).
> 7. **D63, primo punto:** `tools/luoghi/costruisci.py` non rigenera più il catalogo che c'è (perde «Sosna», cambia un segno). Fallo tornare uguale a `data/…/luoghi.toml` di oggi, byte per byte o con le differenze dichiarate una per una.
> 8. **Manuale** dove serve (la suite a fette nel README del motore; nel manuale solo ciò che il giocatore vede cambiare), versione 0.88.1 in `engine/CMakeLists.txt`.
>
> **Regole di `RegoleVolo`:** nessuna, se niente di ciò che fai cambia un volo registrabile. Se qualcosa lo cambia (non dovrebbe), una regola `correzione_0881` spenta per i nastri di prima, e dillo.
>
> **Non fare:** il nodo 89; gli altri punti di D63; le voci da guardare dell'utente (D64–D69) se non quelle elencate qui. Non toccare `docs/07` §7 né `docs/09`.
>
> **Consegna** nella radice del worktree: `correzione_0881_consegna.md` (in breve, punto per punto, scelte da guardare, non provato, visto e non toccato, prove vecchie toccate, file, riga per il LEGGIMI), `correzione_0881_istantanee/` (la cuffia con un ordine lungo, la scheda col fondo, la carta di «Misura», la striscia; il pilota di prova atterrato alla Sosna; un debriefing di una missione dalla Sosna volata per intero), `v0.88.1_pilota.prz`. Il voto del pilota di prova su «Porta aperta» resta PARZIALE 3.

#### Correzione 0.88.2 — Gli ostacoli, l'urto nel registro, la colonna e le rotte di Kitzingen

> *Preambolo comune* (impronta di partenza: **`B11DD66B7D36DB3C`**, 28.776 passi; invariata fino alla 0.88.1), poi:
>
> **Compito:** le correzioni A, B, D ed E della diagnosi di «Colonna di Hersfeld» (scelta dell'utente del 1/12/2026). Versione 0.88.2. Lavori nel tuo worktree, sul ramo della correzione.
>
> **Da leggere:** `/media/randolph/Data/Claude/melchior-f19_f117/prova_a_mano/consegne/diagnosi_hersfeld/diagnosi_hersfeld.md` per intero, con la traccia e le sonde in `diagnosi_hersfeld_istantanee/` (`sonde_temporanee.diff` contiene la sonda della variante A già misurata); la consegna della 0.88.1 in `prova_a_mano/consegne/correzione_0881/`; `docs/09` D70.
>
> **Che cosa fare, in quest'ordine:**
> 1. **A — il pilota di prova guarda gli ostacoli.** Nello sguardo avanti dell'uscita bassa dalla Sosna, oltre al terreno, la cima degli ostacoli di `Luoghi` (come la sonda della diagnosi). Non per tutto il volo: misurato, rompe «Cintura nord». Guarda anche se lo stesso sguardo senza ostacoli in `pilota_tratti.hpp` e nella korobochka di `pilota_pista.hpp` può portare a un urto nei voli che le prove fanno; correggi solo se serve, e dillo. Il volo su «Porta aperta» non cambia di un passo.
> 2. **B — l'urto nel registro.** Quando il volo finisce contro il terreno o contro un ostacolo, il registro di bordo e gli eventi della missione lo scrivono, distinguendo suolo e ostacolo, col nome dell'ostacolo se `Ostacolo` può portare il suo indice; il debriefing non dice più «contro il terreno» per un ostacolo. È testo: se cambia ciò che un nastro di prima mostra, dietro una regola `correzione_0882` spenta per i nastri di prima.
> 3. **E — il pilota attacca la colonna del foglio.** Oggi la cerca col nome del bersaglio («HPI della sezione A») e bombarda il punto B. Deve trovare la colonna assegnata dal foglio di «Colonna di Hersfeld». Riferisci esito e voto del volo intero dopo A ed E.
> 4. **D — le rotte di «Lauda» e «Waldheide» oltre i 15 km da Kitzingen**, come dicono i loro briefing: sposta i punti dei fogli in modo che ogni gamba stia oltre i 15 km dalla batteria I-HAWK, ragionando sul teatro (terreno, bersaglio, confine) e senza cambiare il bersaglio né la sostanza della missione. Riferisci esito e voto dei voli interi dopo. Se la batteria li abbatte lo stesso (spara fino a 20–21 km dopo l'attacco), **non** dare al pilota una manovra d'evasione: è una decisione di progetto per l'utente; dillo con le misure.
> 5. **Prove:** i voli interi di «Colonna di Hersfeld», «Lauda» e «Waldheide» nella suite, con l'esito che hanno davvero (anche se FALLITA, scritto e motivato); un urto contro un ostacolo che il registro scrive col suo nome; «Porta aperta» identica; la suite a fette verde.
> 6. **Manuale** dove il giocatore vede cambiare qualcosa (il debriefing che dice l'ostacolo, le rotte nuove nei briefing), versione 0.88.2 in `engine/CMakeLists.txt`.
>
> **Non fare:** la correzione C (l'urto per pezzi degli oggetti larghi nel mondo) e il doppio rilievo sotto il cumulo: si fanno a parte; un pilota che schiva i missili; il nodo 89. Non toccare `docs/07` §7 né `docs/09`.
>
> **Consegna** nella radice del worktree: `correzione_0882_consegna.md` (in breve, punto per punto, scelte da guardare, non provato, visto e non toccato, prove vecchie toccate, file, riga per il LEGGIMI), `correzione_0882_istantanee/` (il debriefing di «Colonna di Hersfeld» dopo la correzione; un debriefing che nomina l'ostacolo urtato; le carte di «Lauda» e «Waldheide» con le rotte nuove e i 15 km), `v0.88.2_pilota.prz`.

#### Correzione 0.88.3 — La zona della base copre la korobochka

Dalla consegna 0.88.2 (docs/09 D71): in «Waldheide», al rientro, il pilota di prova vola la korobochka della guida (`app/guida_atterraggio.hpp`, dossier 25 §E2: finale da 12 km, 7 km di lato, 5 km oltre la pista, virate a 600 km/h e 30°, raggio circa 5 km) e arriva a 14,5 km a ovest della Sosna, fuori dalla zona della base (`zona_base_m` = 12 000 m in `data/scenari/patto_fulda.toml`, STIMA da 32 §8.4) e dal corridoio: in guerra convenzionale Kub, Buk e S-75 del Patto lo abbattono come ignoto. **Scelta dell'utente (01/12/2026): si allarga la zona, non si stringe il circuito.** La procedura ha una fonte, la zona è una stima: una base non spara sul proprio circuito d'atterraggio.

Da fare:
1. **Misura prima di toccare.** La distanza massima dalla Sosna (dal punto `base_lat`/`base_lon` usato da `protezione_patto`) che il circuito raggiunge: dalla geometria dei punti della guida per ognuna delle due prue della pista (e per entrambi i versi di virata, se la guida li ha), più l'allargamento delle virate al raggio vero; e sui voli interi della suite che rientrano (Cintura nord, Poligono in casa, Misura, Colonna di Hersfeld, Lauda, Waldheide), il massimo misurato nel rientro. Scrivere i numeri nella consegna.
2. **Il nuovo valore**: il più piccolo valore arrotondato al chilometro che copre il massimo misurato con un margine dichiarato (per esempio 2 km, ragionato: vento, un giro rifatto sopra la pista). Nel toml, col commento della fonte: «copre la korobochka del dossier 25 §E2 (misurata: … km) più … km; STIMA». Non toccare `zona_base_quota_m` se la korobochka a 600 m ci sta (verificarlo).
3. **Regola** `zona_base_0883` in `RegoleVolo`, spenta per i nastri prima della 0.88.3 (`scena_replay.cpp`): a regola spenta la zona resta 12 km, così i nastri vecchi restano fedeli. Il valore vecchio va tenuto per i nastri (nel codice o nel toml, come torna più pulito), non riscritto a mano in più posti.
4. **Prove nuove**: la zona copre ogni punto della korobochka della guida (con le due prue); un punto oltre il nuovo raggio resta fuori; a regola spenta 12 km come prima; il volo intero di «Waldheide» non viene più abbattuto dai nostri sul circuito (scrivere l'esito che dà davvero, qualunque sia: se ora fallisce per Kitzingen o riesce, lo si dice e lo si prova). Ricontrollare l'esito dei voli interi di 0.88.1 e 0.88.2 nella suite.
5. **Effetti collaterali da guardare e riferire, non da nascondere**: una zona più larga protegge anche un ingresso o un'uscita bassi vicino alla base fuori dal corridoio; dire se qualche missione o prova ne approfitta (misure), e se la zona più larga tocca il confine o un'altra base.
6. **Manuale**: volume 2 E4 (tabella dei parametri della catena, riga `zona_base_m`, e la riga del `corridoio`), volume 1 dove si spiega la zona della base o il rientro (cercare), `engine/README.md` se ne parla. Versione 0.88.3 in `engine/CMakeLists.txt`.

Vincoli di sempre: passo fisso, `-ffp-contract=off`, impronta del pilota di prova su «Porta aperta» `B11DD66B7D36DB3C` (28 776 passi, PARZIALE 3, 479,6 s) invariata; tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` fedeli; build e suite con `engine/costruisci.sh --pulito` (serve il collegamento `tools/deps`); niente commit, tag, push o merge. Consegna in `correzione_0883_consegna.md` nella radice del worktree, con la riga per il LEGGIMI, e il nastro `v0.88.3_pilota.prz`. Se una risposta viene bloccata da un filtro di sicurezza, ci si ferma e lo si riferisce.

### A5 — Progetto di puntamento, aggancio e cannone

Chiesto dall'utente l'8/11/2026: progettare con cura tutto il sottosistema di aggancio e puntamento e l'uso del cannone, col munizionamento e lo sportello che lo nasconde. Una sottosessione scrive due file:
- il dossier `33_puntamento_aggancio_cannone.md`, con i dati;
- il progetto `docs/08_progetto_puntamento_e_cannone.md`, con le proposte e le decisioni per l'utente.

Il progetto può ridisegnare i nodi 76 e 77. Si approva prima che partano.

## 6bis. Lavori accanto al programma

Chiesti dall'utente l'8/11/2026, da seguire con la stessa cura:

- **Manuale, volume 2**: capitoli A1–C7 nella sessione `v2-sensori`, E2–E6 e G nella sessione `v2-mondo`. D1–D4 ed E1 li scrivono i nodi 73–80.
- **Manuale, volume 3**: capitoli 1, 3–6, 8 e 9 nella sessione `v3-storia`. Il capitolo 7 si scrive sui dossier 29–32.
- Indice e glossario li aggiorna l'orchestratore, con i termini segnalati dalle sessioni.
- **IFF PERICOLO**: da decidere dopo il dossier 32 (Kremniy-2, Parol, fuoco amico).
- **Interfaccia configurabile al decollo**: richiede un formato di nastro nuovo, come il carico. Deciso: entra nel nodo 75, con un solo cambio di formato per carico e interfaccia.
- **Correzione 0.73.1** (approvata come «0.72.8»; dopo il nodo 73 la regola delle versioni la chiama 0.73.1): i difetti trovati rileggendo il volume 2. Già verificati: l'esercizio 14 senza celle (`meteo.cpp:296`), le nubi sempre nello stesso verso (`meteo.cpp:119`), la base della previsione presa dal primo strato (`meteo.cpp:310`), l'impronta dei dati senza `data/mondo` e `data/carta`. Da verificare prima: l'alone dell'HUD di notte, il radar distrutto che vede, le batterie NATO liberate anche da una bomba nella RDT.
- **Post per X**: la sottosessione `post-x` (`local_69ac0c4e…`) scrive un post a ogni nodo chiuso e a ogni stadio, su avviso dell'orchestratore.

## 7. Registro delle decisioni

Natura: **D** dato storico, **S** STIMA, **G** PROPOSTA DI GIOCO, **U** scelta dell'utente.

| Data | Decisione | Natura | Dove |
|---|---|---|---|
| 8/11/2026 | Carico e cannone riaperti dopo la cancellazione del mattino: si riparte da zero, lo stash non c'è più | U | §3 |
| 8/11/2026 | Livello di dettaglio da simulatore di gioco; se un filtro blocca, ci si ferma e si riferisce | U, G | §2 |
| 8/11/2026 | Ricerca prima, in quattro sottosessioni parallele; nodi di codice uno alla volta | G | §4 |
| 5/11/2026 | Solo baie interne, niente piloni; lotto largo; date di servizio vere | U | 21 §10.1 |
| 6/11/2026 | Serbatoio di baia; scelte sul cannone (raffica, sportello, posizione) | U, S | 21 §10.2–10.3 |
| 8/11/2026 | SAM sovietici e della RDT riaperti come difese amiche, con armi, dottrina e IA (cancellati al mattino) | U | A4, nodo 80 |
| 8/11/2026 | Bloccati da un filtro di sicurezza e fermi, senza riformulare: spoletta a tempo delle cassette RBK e area coperta dalle sottomunizioni (A1); cariche cave delle sottomunizioni (A3) | — | A1, A3 |
| 8/11/2026 | Interfaccia configurabile al decollo nel nodo 75: un solo formato di nastro nuovo per carico e interfaccia | U | nodo 75 |
| 8/11/2026 | Dossier 29–32 accettati dall'orchestratore: ognuno ha fonti, confidenze e la tabella «pronto / manca»; le correzioni ai dossier di prima si applicano nei nodi | — | 29–32 |
| 8/11/2026 | Bloccata da un filtro e ferma anche la ricerca su motore e testata del Rapier (A2). Il Rapier difende le basi della RAF e non è nel settore di Fulda: resta fuori dal motore | G | 30 §5.6 |
| 8/11/2026 | Eiettore delle bombe a 3,5–4,5 m/s (non 6) dietro una regola, rimisurando la finestra della KAB-500L | D, G | 29 §13.4, nodo 73 |
| 8/11/2026 | TNT equivalente della KAB-500L a 159 kg fino al nodo 74 | S | 29 §5.6 |
| 8/11/2026 | In pace la polizia dell'aria sulla RFT è delle tre potenze: le Alarmrotten F-4F non decollano per una traccia sopra l'Assia | D [A] | 30 §1.2, nodo 78 |
| 8/11/2026 | Gotha col Buk dal 1985; reparti della RDT coi nomi del 1986; Eckolstädt via; in pace il fuoco lo apre solo un sovietico (Wünsdorf) | D [M] | 32, nodo 80 |
| 8/11/2026 | IFF del Prizrak: solo Parol' | U | 32 §8.3, nodo 80 |
| 8/11/2026 | IFF PERICOLO: modo d'emergenza; chi interroga col Parol' non spara, Wünsdorf avvia il soccorso, ogni risposta è un'emissione che la NATO può contare | U, G | nodo 80 |
| 8/11/2026 | Cassette e dispensatori fuori dal lotto (RBK-250, RBK-500, blocchi BKF) | U | 21 §10.1 |
| 8/11/2026 | R-27T e R-24 fuori dalle baie: l'AKU-470 espelle solo l'R-27R | U, D | 29 §4.3 |
| 8/11/2026 | Puntamento, aggancio e cannone (uso, munizioni, sportello) da progettare a parte prima dei nodi 76–77 | U | A5, docs/08 |
| 8/11/2026 | Nastri di riferimento fissi in `prova_a_mano/nastri_riferimento/`, fuori da git: i vecchi n54–n70c erano andati persi con gli scratchpad | G | §4 fase C |
| 8/11/2026 | Correzione 0.72.8 per i difetti del volume 2, dopo la 0.72.7 | U | §6bis |
| 8/11/2026 | Progetto 08 e dossier 33 accettati; ordine dei nodi A (76–84) | U | 08 §8 |
| 8/11/2026 | Raccomandazioni 2–14 del progetto 08 accettate tutte: raffica di 15, automatico a 3/4 con pause, quattro nastri, sportello al primo scatto, bossoli trattenuti, radar sul modello dell'N010 dichiarato, casco con anello spostabile, gas senza effetto, tasti del §5.5, cannone anche a terra, laser invisibile alla NATO, porte aperte prima dell'aggancio, armi a comando nel 77 | U | 08 §10 |
| 8/11/2026 | Kh-25ML fuori dalle baie (nessun trapezio inventato); KAB-1500TK fuori | U | 08 §3.7, 29 §15 |
| 8/11/2026 | Fuori anche Kh-25MR, Kh-25MP, Kh-27PS e Kh-23 (rotaia APU-68, servirebbe un trapezio inventato): niente armi a comando; fra le antiradar resta la Kh-58 | U | 29 §5.7, 08 §3.7 |
| 8/11/2026 | Correzione 0.72.7 unita e verificata (42abc9d, v0.72.7): 484 prove, impronta invariata, nastri fedeli | — | README |
| 8/11/2026 | Nodo 73 unito e verificato (9c1a61c, v0.73.0): prove verdi, impronta nuova E31E14DB4DDD1603 per l'eiettore, stesso esito, tutti i nastri di riferimento fedeli | — | README |
| 8/11/2026 | **Da decidere**: il consenso allo sgancio non conosce il vento; servirebbe il vento misurato da Doppler e inerziale dato alla simulazione dello sgancio (README del nodo 73). È il punto fermato il 5/11 | — | — |
| 8/11/2026 | Esercizio 14 «Fra i temporali» spostato d'estate, in un giorno coi temporali della stagione (niente celle inventate) | U | 0.73.1 |
| 8/11/2026 | Una bomba libera le armi NATO solo se scoppia a ovest del confine o colpisce un elemento NATO; vicino al confine al più l'allerta | U, G | 0.73.1 |
| 8/11/2026 | Correzione 0.73.1 unita e verificata (2096469, v0.73.1): 503 prove, impronta invariata, nastri fedeli | — | README |
| 8/11/2026 | Istruzioni dei nodi 74 e 75; i due nodi possono andare in parallelo in due worktree, unione 74 poi 75 | G | §6 |
| 8/11/2026 | Dal nodo 74 il pilota di prova vola con danni = 1 («non ti abbattono»), così l'impronta copre tutta la missione; col danno nuovo il MIM-23B a 11 m lo abbatterebbe, e quel caso diventa una prova a parte | U | nodo 74 |
| 8/11/2026 | Nodo 75: col carico vero, dopo lo sgancio l'aereo è più leggero e il pilota di prova non richiamava in tempo. Si ritocca la legge del pilota di prova (non la fisica), così l'impronta copre ancora tutta la missione | G | nodo 75 |
| 8/11/2026 | Nodi 74 (5139b5e, v0.74.0) e 75 (eb6a69b, v0.75.0) uniti e verificati: 530 prove, impronta 44FBA7ECE91E8C71, nastri di riferimento fedeli | — | README |
| 8/11/2026 | Il consenso allo sgancio usa il vento misurato da Doppler e inerziale, col loro errore, nel nodo 76; se il filtro blocca, ci si ferma | U | nodo 76 |
| 9/11/2026 | Nodo 76: la torretta letta dalla catena d'aggancio senza cambiare comportamento; la KAB-500L uguale a regola spenta | — | nodo 76 |
| 9/11/2026 | In F1 e ATT-ZEM il brandeggio va al cursore dell'HUD, salvo con la TV della torretta fuori sull'MFD destro | G | nodo 76 |
| 9/11/2026 | Consenso delle bombe libere: 15 m lungo la rotta e 30 m di lato, nell'aria col vento misurato | G, S | nodo 76 |
| 9/11/2026 | «Porta aperta» col vento dalla 0.76 (`vento_dal_076`): impronta nuova B11DD66B7D36DB3C, 28 776 passi, stesso esito (rientro, PARZIALE, voto 3) | G | nodo 76 |
| 9/11/2026 | La pagina ARMA tagliata della 0.75 corretta (riga delle laterali); una prova controlla 1120 pagine col carico più lungo | — | nodo 76 |
| 9/11/2026 | La voce di bordo per ora senza registrazioni (frasi sull'HUD e cicalino): serve una voce italiana femminile con licenza libera | da decidere | nodo 76 |
| 9/11/2026 | Nodo 76 unito e verificato (19ac243, v0.76.0): 547 prove, impronta B11DD66B7D36DB3C, 15 nastri di riferimento fedeli | — | README |
| 9/11/2026 | Correzione 0.76.1 unita e verificata (aab8214, v0.76.1): le scritte fisse dell'HUD non coprono più la scala delle prue né fra loro; solo disegno, impronta invariata, nastri fedeli | — | README |
| 9/11/2026 | Istruzioni del nodo 77 (guidate aria-superficie): Kh-29T, KAB-500Kr, KAB-1500L, Kh-29L, Kh-58; niente armi a comando | — | §6 |
| 9/11/2026 | La KAB-1500L resta dal 1987, l'unica data trovata, come STIMA dichiarata (decisione dell'orchestratore) | S | 29 §12, nodo 77 |
| 9/11/2026 | Nodo 77 fermato da un filtro di sicurezza a metà lavoro: per la regola del §2 il pezzo si ferma, senza riformulare né spostarlo. Il lavoro incompleto, non verificato, è parcheggiato sul ramo `parcheggio/nodo-77-fermato` (8120134); come procedere lo decide l'utente | — | nodo 77 |
| 9/11/2026 | Nodo 77 ripreso per decisione dell'utente, dal ramo parcheggiato (che resta com'è) con un ramo nuovo. Misurato su 8120134: compila, 556 prove su 559, impronta invariata, nastri fedeli. Le tre rosse erano due prove da aggiornare e una che leggeva la guida dopo l'impatto; nessuna soglia toccata. Nessun altro blocco del filtro | U | nodo 77 |
| 9/11/2026 | Kh-29L fuori dal carico del Prizrak: dalla baia aperta il cercatore (30° dall'asse [A]) non vede la macchia del laser della torretta, che le porte coprono in avanti (±20°, fino a −35°). Dati, modello e guida restano (`fuori_dal_carico`); si riapre solo se designerà qualcun altro. Baia e Kh-29T invariate | U | nodo 77, `kh29l.toml` |
| 9/11/2026 | Le tabelle di resistenza di Kh-29T, Kh-29L e Kh-58 tarate dietro la regola: i nastri 0.75–0.76 che gettano quelle armi inerti usano `cd_prima_della_077` | — | nodo 77 |
| 9/11/2026 | Velocità tarate come STIMA dichiarata, sotto i valori più alti delle fonti: Kh-29 picco 438–442 m/s, Kh-58 picco 699 m/s da 5 km e 40 km da 200 m. Si riaprono solo con dati nuovi | S | nodo 77 |
| 9/11/2026 | Localizzatore: FINZIONE dichiarata; sottobande A, A', B, C coi confini PROPOSTA DI GIOCO; radar sotto il vetro dell'HUD presi sul bordo a −11,5° (PROPOSTA DI GIOCO) | G | nodo 77 |
| 9/11/2026 | Catalogo dei lavori aperti, procedura dei nodi e percorso in `docs/09_catalogo_e_percorso.md`; l'ordine delle tappe dopo il nodo 84 è una proposta da confermare | G | docs/09 |
| 9/11/2026 | Numerazione giusta delle voci di prima: IFF Parol' al nodo 78, IFF PERICOLO all'80, Alarmrotte e armi NATO all'82, difese amiche (Gotha, RDT, Wünsdorf) all'84 | — | 08 §8 |
| 10/11/2026 | Nodo 77 unito e verificato (b4531b6, v0.77.0): 564 prove, impronta B11DD66B7D36DB3C invariata, 15 nastri di riferimento e «Porta aperta» fedeli, nastro nuovo `v0.77.0_pilota.prz` rifatto identico; manuale nei tre volumi | — | README |
| 10/11/2026 | Correzione 0.77.1 unita e verificata (v0.77.1): il cursore dell'HUD si ferma al bordo del vetro, a −11,5° (regola `correzioni_0771`, PROPOSTA DI GIOCO); gli avvisi lunghi vanno a capo e in ПРГ non coprono la scala; «·» e «…» nel carattere a fosforo; commenti e manuale allineati alle misure. Nessun dato d'arma cambiato; 567 prove, impronta B11DD66B7D36DB3C invariata, 15 nastri e «Porta aperta» fedeli, nastro nuovo `v0.77.1_pilota.prz` rifatto identico | G | README |
| 10/11/2026 | Kh-58: le due misure di velocità coi loro nomi. Col profilo di volo del gioco picco 590 m/s (40 km da 200 m), 669 (70 km da 5 km), 735 (70 km da 10 km); in volo livellato senza profilo 566, 699, 772. Corregge la riga del 9/11 («699 da 5 km» era la livellata) e il 780 dei documenti. STIMA tarata, misurata | S | 0.77.1, `kh58.toml` |
| 10/11/2026 | Istruzioni del nodo 78 (IRST e casco). Bit 53–58 del nastro già del nodo 76, liberi 60–63; IFF del Prizrak solo Parol' (la riga dell'8/11 diceva «nodo 80»: è il 78; l'IFF PERICOLO resta all'80) | — | §6 |
| 10/11/2026 | Base dell'IRST: OLS-27 (50 km in coda, 15 di fronte, telemetro 0,3–3 km in aria [M]), un sistema solo coi suoi limiti; proposta dell'orchestratore, confermata dall'utente il 10/11 (l'alternativa era il KOLS, 15 km in coda) | D, U | 33 §3.2, nodo 78 |
| 10/11/2026 | D30 (l'avviso dell'HUD sopra il nastro della quota, visto dalla sessione dei post) si corregge dentro il nodo 78, non con una 0.77.2: scelta dell'utente | U | nodo 78, docs/09 |
| 10/11/2026 | Il vetro dell'HUD si disegna (combinatore con cornice, sul modello dell'ILS-31), tutto leggibile come adesso; correzione 0.78.1 dopo il nodo 78. L'HUD nel casco è scartato: nel 1986 il casco mostra solo l'anello | U | docs/09 I10, §4.S |
| 10/11/2026 | Rifornimento in volo riaperto (era cancellato dall'8/11): addestramento di giorno e di notte al margine orientale del teatro, senza terreno nuovo; Il-78 e Su-24M con pod UPAZ se la ricerca li conferma; sonda retrattile, linea del carburante, massa e baricentro sul Prizrak. Dopo tutto il programma armi, a partire da un dossier | U | docs/09 F15, Q7, tappa 1 bis |
| 10/11/2026 | Nodo 78 unito e verificato (v0.78.0): 584 prove, impronta B11DD66B7D36DB3C invariata, 17 nastri di riferimento e «Porta aperta» fedeli, nastro nuovo `v0.78.0_pilota.prz` rifatto identico; nessun bit nuovo sul nastro (liberi 60–63); nessun blocco del filtro; manuale nei tre volumi | — | README |
| 10/11/2026 | IRST: portate [M] dell'OLS-27 misurate nel gioco (50,0 km in coda, 15,0 di fronte con aria limpida); firme IR tarate su quelle portate, il resto STIMA d'ordine di grandezza; falsi bersagli e tempo di designazione dal casco cercati in rete senza esito: STIMA dichiarata | D, S | nodo 78, `irst.toml`, `firma_ir.toml` |
| 10/11/2026 | Scelte della sottosessione accettate: la leva IRST parte spenta; la pagina ВОЗД. nel giro del tasto RCS (RCS, MET, ВОЗД.); un modo vicino porta l'HUD in ATT-VOZ, dove AGGANCIO è dei sensori d'aria e non della torretta; l'IRST riconosce la classe e mai il tipo; le tracce da terra vengono dai quadri militari dell'est; il designato d'aria accanto a quello di terra, da unire con chi lo usa (nodi 79 e 81) | G | nodo 78 |
| 10/11/2026 | Chi ha il Parol' fra i sovietici, tipo per tipo: STIMA («comune a tutte le forze sovietiche» [M]); i MiG-21 della NVA e i civili non rispondono e restano ignoti | S | 32 §7, `iff_parol.toml` |
| 10/11/2026 | B3, grilletto del cannone su joystick e gamepad: un grilletto solo per l'arma scelta, come sulla cloche del MiG-29 (cannone se il ВПУ è inserito, altrimenti lancio o sgancio); tastiera con i due tasti separati; i bit del nastro non cambiano. Scelta lasciata dall'utente all'orchestratore | G | nodo 79, docs/09 B3 |
| 10/11/2026 | Correzione 0.78.1 unita e verificata (v0.78.1): il vetro dell'HUD disegnato, una lastra col telaio fuori dal campo e i bracci fino all'unità di proiezione; forma e misure PROPOSTA DI GIOCO (del combinatore dell'ILS-31 non si è trovato niente); la marca della guida d'atterraggio scende quando c'è un avviso. Solo disegno, circa 0,15 ms a fotogramma; 588 prove, impronta B11DD66B7D36DB3C invariata, 18 nastri e «Porta aperta» fedeli | G | README |
| 10/11/2026 | Istruzioni del nodo 79 (cannone GSh-301): tutto il §4 del progetto 08; regola `cannone_079`; grilletto unico (B3); il designato d'aria unito a quello di terra solo se le bombe restano bit per bit | — | §6 |
| 10/11/2026 | Nodo 79 unito e verificato (v0.79.0): il cannone GSh-301 con la regola `cannone_079`; 615 prove (27 nuove), impronta B11DD66B7D36DB3C invariata, 18 nastri di riferimento e «Porta aperta» fedeli, nastro nuovo `v0.79.0_pilota.prz` rifatto identico; nessun bit nuovo sul nastro (liberi 60–63); nessun blocco del filtro; manuale nei tre volumi (§9.15, §D1.3.9). Fatto da un sottoagente in un worktree isolato | — | README |
| 10/11/2026 | Cannone, numeri: [M] cadenza 1500 colpi/min, 0,7 l d'acqua, 3 s fra le raffiche, 3/4, 7 colpi in УЧЕБ., croce sotto 1200 m; il resto (calore e soglie, dispersione 5 mrad, guasti, volata, sportello 0,03 m², vampata 2000 m², rumore 4 km, danni agli aerei) STIMA dichiarata in `gsh301.toml`. Q2 cercata in rete senza esito | D, S | nodo 79, `data/armi/gsh301.toml` |
| 10/11/2026 | Scelte del sottoagente accettate: `gsh301.toml` in `data/armi/` con `tipo = "cannone"`, saltato dall'armeria; nel nucleo `Aereo::forza_esterna` (spenta non entra nei conti), `Proietti::togli` e `svuota`; un proietto in un campo non libera le armi NATO (solo entro 60 m da un elemento di un sito), la raffica sentita mette in allerta; i proietti a terra sono una prova solo se qualcuno ha motivo di cercare; il grilletto unico risolto prima del volo e del nastro | G | nodo 79 |
| 10/11/2026 | Lasciate all'utente: l'autoaccensione solo a calcolatore spento o guasto (D35) e il disegno dell'HUD in ВПУ (D39). Rimandati: l'unione dei designati al nodo 81 (D36), l'M-kill dei carri (D37), strutture, cassetta, usura fra le sortite (D38), il suono vero del colpo (D40) | — | docs/09 D35–D40 |
| 10/11/2026 | D35, autoaccensione del cannone: resta com'è (pause, 3 s e 3/4 nel calcolatore; l'autoaccensione solo a calcolatore spento o guasto). Consiglio dell'orchestratore accettato dall'utente | U | docs/09 D35 |
| 10/11/2026 | Ordine dei lavori accettato dall'utente: nodo 80 subito in un sottoagente; il riordino dell'HUD (D33, D39) in una correzione 0.80.1 dopo il radar; D37 (carro relitto per colpi da 30 mm) col nodo 82; il dossier 34 del rifornimento in volo in parallelo, sola ricerca | U | docs/09 |
| 10/11/2026 | Istruzioni del nodo 80 (radar aria-aria sul modello dell'N010): regola `radar_080`; il radar parte spento; nessun missile né modo aria-superficie; designati ancora accanto; PUL e IFF PERICOLO collegati; sorgente «Р» del cannone | — | §6 |
| 10/11/2026 | Dossier 34 (rifornimento in volo sovietico) scritto da un sottoagente di ricerca: nel 1986 il rifornimento tattico era raro (solo il Su-24M aveva la sonda in linea); Il-78 in conversione a Uzin e operativo dal 1987; Su-24M con UPAZ plausibile con riserva; minimo provato 2000 m; nessuna simbologia sull'HUD; zona utile al margine orientale circa 38 × 60 km, in vista dei radar NATO. Molta procedura poggia su una fonte sola (dichiarato). Le scelte restano all'utente | D, S | `docs/ricerca/34`, docs/09 C14 |
| 10/11/2026 | Dossier 35 (missioni poco note della Guerra fredda, precedenti per le missioni sperimentali, idea dell'utente): 11 filoni e 21 proposte. I più solidi: misurare la bassa firma contro radar veri (documentato per gli americani, vuoto per i sovietici: simmetria dichiarata), fare il bersaglio di controllo per le proprie difese, la corsa al rottame, i corridoi di Berlino. Fonti lette attraverso riassunti: date e numeri da ricontrollare prima dell'uso. La scelta delle missioni resta all'utente | D, S | `docs/ricerca/35`, docs/09 F16 |
| 10/11/2026 | Missioni sperimentali (F16): si tengono tutte quelle fattibili e consigliate del dossier 35. Primo lotto coi sistemi di oggi: P4, P12, P5 (l'arco «la firma»), P18, P19, P20, eventi P13 e P17; secondo lotto coi nodi in programma; fuori P9 e P15, in riserva P2 e P21. Il progetto dopo il programma armi | U | docs/09 F16, dossier 35 §13 |
| 10/11/2026 | P9 «Filtro» (campionamento dell'aria) rimessa fra le missioni sperimentali in forma nuova: dentro la RDT nei giorni della nube di Černobyl', filtro in baia aperta, la dose come limite; contenitore adattato da quello dello Yak-28RR e dichiarato proposta di gioco; niente campionamento oltre confine. Serve una ricerca mirata (Q9) | U | docs/09 F16, Q9 |
| 10/11/2026 | Nodo 80 unito e verificato (v0.80.0): il radar aria-aria con la regola `radar_080`; 632 prove (17 nuove), impronta B11DD66B7D36DB3C invariata, 19 nastri di riferimento e «Porta aperta» fedeli, nastro nuovo `v0.80.0_pilota.prz` rifatto identico; nessun bit nuovo sul nastro (liberi 60–63); nucleo non toccato (riusa `DatiRadar` e l'equazione che c'è); nessun blocco del filtro; manuale nei tre volumi (§9.16, §C1.3.11). Fatto da un sottoagente in un worktree isolato | — | README |
| 10/11/2026 | Radar, numeri: dove l'N010 non ha un dato pubblico vale quello dell'N019, dichiarato nel file (coda 0,5, sguardo in basso 0,6, aggancio a 0,7, quattro barre, settore di 50°); σ di riferimento 3 m²; tutto [B] o STIMA. Q1 cercata in rete con poco esito | D, S | nodo 80, `data/radar/prizrak_radar.toml` |
| 10/11/2026 | Scelte del sottoagente accettate: PUL come pulsante a tre stati (СП, ГОТ, ИЗЛ) nel pannello RADAR; in ГОТ emissione solo per un aggancio chiesto; passaggio automatico IRST → radar in ОПТ e ШЛЕМ; radar → IRST rimette ГОТ; la salute del radar in `VoloProva` e non in `Avionica` (per non cambiare le estrazioni); gradi delle prove 5, 6, 2, 3; АТК stato letto, ЗРП gancio vuoto fino al nodo 81; D34 non fatto | G | nodo 80, docs/09 D41 |
| 10/11/2026 | Istruzioni della correzione 0.80.1: riordino dell'HUD a zone fisse col centro libero (D33, D39, voci strette del radar), colonne della pagina RCS (D44), prove mancanti del radar (D42); solo disegno e prove, eventuali correzioni di stato dietro `correzioni_0801` | — | §6 |
| 10/11/2026 | Aggiunta alla 0.80.1, chiesta dall'utente: i comandi sul corpo dell'unità di proiezione dell'HUD (luminosità, griglia, filtro giorno/notte, obiettivo e spia del fotoregistratore), sul modello dell'ILS-31; ciò che non si trova in fonte è PROPOSTA DI GIOCO dichiarata | U | docs/09 I11 |
| 10/11/2026 | Correzione 0.80.1 unita e verificata (v0.80.1): HUD a zone fisse col centro libero, approvato dall'utente sulle coppie prima/dopo; comandi sull'unità dell'HUD (ЯРК, СЕТ, Д/Н, ФКП: proposta di gioco); pagina RCS con le colonne separate; sette prove nuove del radar. 648 prove, impronta B11DD66B7D36DB3C invariata, 20 nastri di riferimento e «Porta aperta» fedeli, nastro nuovo `v0.80.1_pilota.prz` rifatto identico; nessun tasto né bit nuovo; nessun blocco del filtro | U | README, docs/09 |
| 10/11/2026 | Regola `correzioni_0801`: la prova del radar di bordo ascoltato sale al grado 6 quando i secondi in aggancio bastano (fino alla 0.80.0 restava al 5, perché una chiave vale una volta sola); spenta per i nastri < 0.80.1. Non cambia il volo, cambia negabilità e voto | D | 0.80.1, `prove.cpp` |
| 10/11/2026 | Visto con la 0.80.1 e rimandato: il settore del radar non è stabilizzato sull'orizzonte (D45, col nodo 81); la firma di 284,9 m² dell'istantanea era giusta (danni ×30 e baia bloccata aperta) | — | docs/09 D44, D45 |
| 10/11/2026 | B1, il trapezio dei missili aria-aria: R-27R (eiettore AKU-470, vero), R-73 e R-60M (trapezio a rotaia nelle baie laterali: parte dell'aereo inventato, precedente reale l'F-22, dichiarato finzione) restano; **R-13M fuori dal carico** (chiede anche il freon dal trapezio), coi dati e il codice tenuti | U | docs/09 B1, 29 §4.3 e §13.2 |
| 10/11/2026 | Istruzioni del nodo 81 (missili aria-aria): regola `aria_aria_081`; aggancio sempre prima del lancio; zone misurate volando il missile del gioco; designato unico (D36) e radar stabilizzato (D45) dietro la stessa regola; aerei colpiti che cadono; niente contromisure né reazione NATO | — | §6 |
| 10/11/2026 | Idea dell'utente, F18: traffico civile come danno collaterale (da ogni arma del mondo), come copertura, come schermo sotto cui nascondersi, e missioni di sabotaggio o contro una persona importante fatte passare per incidente. Prima la ricerca (dossier 36, Q10), poi la scelta; il codice dopo i nodi 82 e 84 | — | docs/09 F18, Q10, E5 |
| 10/11/2026 | Dossier 36 unito (traffico civile, danno collaterale, «incidenti»): 14 proposte T; tre risultati che pesano: nessun volo di linea passa il confine interno fuori dai corridoi, coi mezzi d'un aereo un «incidente» non si fabbrica senza che si sappia, il sospetto nasce anche dagli incidenti veri. Scelta dell'utente attesa | — | docs/ricerca/36, docs/09 F18, Q10 |
| 10/11/2026 | Nodo 81 unito e verificato (v0.81.0): missili aria-aria R-27R (eiettore), R-73 e R-60M (trapezio laterale, finzione dichiarata), R-13M fuori dal carico; cercatore che aggancia prima del lancio, zone misurate col missile del gioco, esito sull'aereo, rottami e resti fra le prove; designato unico (D36) e radar stabilizzato (D45). Build da zero dell'orchestratore: 668 prove, impronta `B11DD66B7D36DB3C` invariata, 23 nastri fedeli su 23, nastro nuovo identico. Nessun bit nuovo sul nastro. Nessun blocco del filtro | D | 0.81.0, `prova_a_mano/consegne/nodo_81/` |
| 10/11/2026 | Regola `aria_aria_081`, spenta per i nastri < 0.81. Due prove di prima toccate per il D45, senza cambiare soglie (`prove_radar_d42.cpp`: tolto il centro abbassato a mano; `prove_radar_bordo.cpp`: centro alzato di 5°). Una riga nel nucleo: `guida_cercatore` comprende `ir` | D | `regole.hpp`, `nucleo/armi.hpp` |
| 10/11/2026 | Visto col nodo 81 e rimandato: scelte da guardare (D47), zone generose di fronte e in basso (D48), aerei colpiti che non cadono (D49, col nodo 82), cose non provate (D50), difetti visti e non toccati (D51) | — | docs/09 D47–D51 |
| 10/11/2026 | C10, parte NATO: lo schema pace / allerta / guerra del dossier 30 §8.2 coi suoi ritardi è la base del nodo 82, come PROPOSTA DI GIOCO dichiarata; accettato dall'orchestratore perché coincide con la natura delle missioni (in pace nessuno spara salvo autodifesa), l'utente può cambiarlo | — | 30 §8.2, docs/09 C10 |
| 10/11/2026 | Istruzioni del nodo 82 (armi e reazione NATO): regola `nato_082`; ordine di priorità caccia, SAM, corto raggio e colonne; dentro anche D37, D49, B9, B10, i radar che si spengono contro la Kh-58; fuori contromisure (83), difese del Patto (84), Rapier, regole sul civile colpito (F18). L'impronta può cambiare con la regola accesa: va misurata | — | §6 |
| 11/11/2026 | Nodo 82 unito e verificato (v0.82.0): schema d'ingaggio pace / allerta / guerra con l'autodifesa; caccia con missili e cannone, avvisatore radar, reazione al missile visto; Nike Hercules e Patriot; corto raggio e armi di reparto; radar che tacciono contro la Kh-58 (dopo 4 s, per 90 s: PROPOSTA DI GIOCO); B9, B10, D37, D49. Build da zero dell'orchestratore: 696 prove, impronta `B11DD66B7D36DB3C` invariata anche a regola accesa («Porta aperta» è di guerra, l'I-HAWK aveva già il permesso), 24 nastri fedeli su 24, nastro nuovo identico. Nessun bit nuovo. Nessun blocco del filtro; Rapier fuori | D | 0.82.0, `prova_a_mano/consegne/nodo_82/` |
| 11/11/2026 | Regola `nato_082`, spenta per i nastri < 0.82. Due prove di prima toccate: la Kh-58 del nodo 77 gira a regola spenta (più un caso nuovo a regola accesa); «militari: in volo» a regola spenta (il Patriot diventava la minaccia principale al posto del caccia). Nucleo: `comando_vista` e `comando_sar` guidano, velocità iniziale al lancio | D | `regole.hpp`, `nucleo/armi.*` |
| 11/11/2026 | Visto col nodo 82 e rimandato: i caccia provati solo fuori dal volo e istantanee incomplete (D52), scelte da guardare (D53), difetti visti e non toccati (D54) | — | docs/09 D52–D54 |
| 11/11/2026 | Correzione 0.82.1 chiesta dall'utente prima del nodo 83: prestazioni degli AIM contro le fonti (con ricerca in rete, Q4), i caccia provati dentro il volo vero, le prove e le istantanee mancanti (D52). Regola `correzioni_0821`. Il nodo 83 parte dopo, perché tocca gli stessi file | — | §6, docs/09 D52–D54 |
| 11/11/2026 | Istruzioni del nodo 83 (contromisure) scritte; parte dopo la 0.82.1. Regola `contromisure_083`; ogni contromisura è anche un segnale e una prova; disturbatore come ripetitore d'inganno, nessun disturbo infrarosso; avvisatore di lancio Mak-UL; contromisure anche per i caccia NATO; E11 fuori | — | §6 |
| 11/11/2026 | F18, scelta dell'utente sul dossier 36: le consigliate. Dentro T1–T6 e T8–T13; T7 solo possibilità del sistema; T14 scartata; voli civili anonimi; civile colpito molto raro; niente disastri veri con nomi e date; E11 resta com'è. Progetto e codice dopo il nodo 84 | — | docs/09 F18, docs/ricerca/36 §8 |
| 11/11/2026 | Correzione 0.82.1 unita e verificata (v0.82.1): AIM-9L/M, AIM-7F/M e Sky Flash coi motori del *Weapons File* USAF del 1984; le velocità massime dichiarate valgono al limite di lancio, quindi adeguate le prove e non i missili; Redeye alla spinta della fonte; Patriot non toccato (D55). Difetto vero trovato e corretto: la guida da terra perdeva la coppia quando il quadro cambiava numero alla traccia. Fiamme e traccianti ora visibili. Build da zero dell'orchestratore: 702 prove, impronta `B11DD66B7D36DB3C` invariata, 25 nastri fedeli su 25, nastro nuovo identico. Nessun blocco del filtro | D | 0.82.1, `prova_a_mano/consegne/correzione_0821/` |
| 11/11/2026 | Regola `correzioni_0821`, spenta per i nastri < 0.82.1. Prove di prima toccate: i limiti di Mach in `prove_nato.cpp` (AIM-7 da Mach 0,9: 2,6–3,4; Sky Flash 2,4–3,0; AIM-7F da Mach 1,4: 3,3–3,9); tolto il caso lungo dei caccia che avvisava invece di fallire | D | `regole.hpp`, `prove_nato.cpp` |
| 11/11/2026 | D55, decisione dell'utente: il Patriot va ai 108 kN della fonte [B] (Mach 5 al picco), per coerenza col metodo usato per gli AIM; confidenza bassa dichiarata nel file. Lo fa il nodo 83 | — | docs/09 D55 |
| 11/11/2026 | Nodo 83 unito e verificato (v0.83.0): bengala e chaff come oggetti del mondo, cercatore infrarosso sul baricentro con le tre classi (anche per i nostri missili contro i bengala dei caccia), nube di chaff come eco, disturbatore (ripetitore d'inganno) con home-on-jam, avvisatore di lancio, PROGR. e DISTURBO collegati, ogni contromisura fra le prove e nel debriefing; velocità minima di guida e soffio con la durata; Patriot a 108 kN (D55). Build da zero dell'orchestratore: 720 prove, impronta `B11DD66B7D36DB3C` invariata (il pilota di prova non lancia contromisure), 27 nastri fedeli su 27, nastro nuovo identico. Nessun blocco del filtro | D | 0.83.0, `prova_a_mano/consegne/nodo_83/` |
| 11/11/2026 | Regola `contromisure_083`, spenta per i nastri < 0.83. **Bit 60 del nastro** e tasto Bloc Maiusc per l'azione `contromisure` (liberi 61–63). Prove di prima toccate: `prove_pannelli.cpp` (LANCIO ora fa partire il programma), `prove_nato.cpp` (limiti del Patriot) | D | `regole.hpp`, `comandi.toml` |
| 11/11/2026 | Visto col nodo 83 e rimandato: IA NATO a metà e parti senza prova (D58), scelte da guardare (D59: il disturbatore serve a poco e si sente solo da 3–4 km, contro il dossier), difetti visti (D60) | — | docs/09 D58–D60 |
| 11/11/2026 | Richiesta dell'utente: scritte dei pannelli coerenti, allineate e dentro il pannello (I12). Correzione 0.83.1, solo disegno, con prova automatica e coppie prima/dopo per l'approvazione | — | §6, docs/09 I12 |
| 11/11/2026 | C2 e A12, conferma dell'utente: le difese sovietiche e della RDT sono amiche, con armi vere; il Prizrak ha solo il Parol', che blocca il lancio di chi lo sente; Wünsdorf sa della sortita (corridoio e finestra) e non dell'aereo; la RDT non sa niente, chiede e Wünsdorf nega. Il fuoco amico resta per i casi del dossier 32 §8.4. C10, parte del Patto: regole del 32 §6 e probabilità del §8.5 accettate come PROPOSTA DI GIOCO | U | 32 §6–§8, docs/09 C2, A12, C10 |
| 11/11/2026 | Istruzioni del nodo 84 (difese e armi amiche): regola `patto_084`; priorità dati, catena, IFF, SAM e corto raggio, caccia, casi di rischio; avviato in parallelo alla 0.83.1 (non tocca i pannelli) | — | §6 |
| 11/11/2026 | Richiesta dell'utente (F20): i segnali d'intercettazione fra aerei devono restare e diventare completi (segnali dell'intercettore, risposte dell'intercettato, giorno e notte, anche con la NATO). Oggi c'è il rollio d'ala del Prizrak coi caccia del Patto (nodo 57). Il nodo 84 lo conserva, lo prova dentro il volo e lo descrive; lo scambio completo dopo una ricerca breve (Q11), in una correzione dopo il nodo 84 | — | docs/09 F20, Q11 |
| 11/11/2026 | Dossier 37 unito (segnali d'intercettazione fra aerei): la tavola ICAO delle sei serie com'era nel 1986, la stessa nella legge della RDT del 1982; pratica NATO e del Patto, sedici casi; 11 proposte S. Il rollio d'ala del gioco come riconoscimento fra amici non ha fonte: va rifatto come risposta alla serie 1. Scelta dell'utente attesa | — | docs/ricerca/37, docs/09 F20, Q11 |
| 12/11/2026 | Correzione 0.83.1 unita e verificata (v0.83.1), approvata dall'utente: scritte dei pannelli dentro le cornici, allineate, con regole fisse e prova automatica. Regola `pannelli_0831` (non prevista dalle istruzioni: i clic stanno sul nastro come punti, e alcune manopole si sono spostate; la tabella d'allora resta per i nastri di prima). Build da zero dell'orchestratore: 727 prove, impronta invariata, 26 nastri fedeli su 26. Prove di prima toccate solo nelle coordinate dei clic | D | 0.83.1, `prova_a_mano/consegne/correzione_0831/` |
| 12/11/2026 | **Nodo 84 unito e verificato (v0.84.0): il programma armi è chiuso.** Difese del Patto con armi vere e traiettoria vera, catena di Wünsdorf, piano della sortita, IFF col blocco del lancio, caccia con armi vere dopo la sequenza, casi di rischio del fuoco amico, debriefing con ciò che è mancato. Unito sopra la 0.83.1 (sei conflitti d'integrazione risolti tenendo entrambe le parti). Build da zero dell'orchestratore sull'insieme: 752 prove, impronta `B11DD66B7D36DB3C` invariata con la regola accesa e spenta, 28 nastri fedeli su 28, nastro nuovo identico. Nessun blocco del filtro. Nessuna prova di prima toccata | D | 0.84.0, `prova_a_mano/consegne/nodo_84/` |
| 12/11/2026 | Regola `patto_084`, spenta per i nastri < 0.84. Visto e rimandato: caccia a metà e parti senza prova nel volo (D61), scelte da guardare (D62: solo il Buk sente il Parol'), difetti visti (D63) | D | docs/09 D61–D63 |
| 12/11/2026 | F20, scelta dell'utente sul dossier 37: tutte le proposte S1–S11, con la parte NATO di S7 e la S11 dichiarate proposta di gioco. Correzione 0.84.1 (regola `segnali_0841`), insieme ai caccia del Patto rimasti a metà | U | §6, docs/09 F20 |
| 17/11/2026 | Correzione 0.84.1 unita e verificata (v0.84.1): segnali d'intercettazione veri per Patto e NATO, risposte con ali, luci e carrello, verbale nel debriefing; regola `segnali_0841`. Build da zero dell'orchestratore: 773 prove, impronta `B11DD66B7D36DB3C` invariata, 28 nastri fedeli su 28, nastro nuovo identico. Nessun blocco del filtro. L'utente chiede di chiudere ciò che manca (radio e 7700, caso inverso, soglia del dondolio, luci, notte): correzione 0.84.2 da scrivere e avviare | D | 0.84.1, `prova_a_mano/consegne/correzione_0841/`, docs/09 F20 |
| 17/11/2026 | Istruzioni della correzione 0.84.2 (regola `segnali_0842`): soglia del dondolio, luci, risposte per radio senza tasti nuovi (se serve un comando nuovo ci si ferma e si chiede all'utente), il «seguimi» del Prizrak, i caccia di notte, la differenza di velocità, le prove mancanti nel volo | — | §6, docs/09 F20 |
| 18/11/2026 | Correzione 0.84.2 unita e verificata (v0.84.2): i nove punti dei segnali (dondolio severo, chi segue senza rispondere, luci con riscontro in cabina, risposte per radio su 121,5 col tasto 5 delle manette senza comandi nuovi, serie 1 fatta dal Prizrak, notte secondo visibilità, velocità minima e ippodromo, prove nel volo, correzioni piccole); regola `segnali_0842`; niente 7700 (nessun transponder civile). Corretto un difetto: il codice accettato col caccia accanto non richiamava i caccia. Build da zero dell'orchestratore: 795 prove, impronta `B11DD66B7D36DB3C` invariata, 29 nastri fedeli su 29, nastro nuovo identico. Nessun blocco del filtro. Da confermare con l'utente: il tasto 5 che risponde su 121,5 e la frase scelta dal gioco | D | 0.84.2, `prova_a_mano/consegne/correzione_0842/`, docs/09 F20, D64 |
| 18/11/2026 | Scelta dell'utente sulle risposte per radio: non il tasto 5 con la condizione nascosta, ma la leva SOCCORSO a tre posizioni (spento, ascolto, ascolto e trasmissione); frase scelta dal gioco, mostrata prima in cabina, MAYDAY sempre possibile. Correzione 0.84.3 (regola `radio_0843`), con la riga «SEGNALE» dell'HUD da rifare | U | §6, docs/09 F20 |
| 19/11/2026 | Correzione 0.84.3 unita e verificata (v0.84.3): leva SOCCORSO a tre posizioni (TRASM, ASC, SPE), tasto 5 su 121,5 solo con la leva su trasmissione, frase pronta sull'HUD («121,5: WILCO»), MAYDAY sempre possibile, riga del segnale su due righe; regola `radio_0843`. La prova WILCO con la NATO in missione non finiva per un difetto dell'attrezzo di prova, corretto. Build da zero dell'orchestratore: 803 prove, impronta `B11DD66B7D36DB3C` invariata, 30 nastri fedeli su 30, nastro nuovo identico. Nessun blocco del filtro. Niente giocato a mano | D | 0.84.3, `prova_a_mano/consegne/correzione_0843/`, docs/09 F20, D65 |
| 19/11/2026 | Documento di progetto unico per F16, F18 e F19 scritto e unito (`docs/10_progetto_missioni_traffico_conflitto.md`): quattro gradini di conflitto, qualità dell'avversario, traffico civile per gradino, primo lotto delle missioni sperimentali, tappe proposte dal nodo 85 al 98; sedici decisioni per l'utente (U1–U16). Il progetto del rifornimento in volo passa a `docs/11`. Nessun codice. In attesa delle decisioni dell'utente | D | docs/10 §1.2, docs/09 F16, F18, F19 |
| 19/11/2026 | L'utente accetta **tutte le raccomandazioni U1–U16** del progetto `docs/10` (§1.2): quattro gradini; guerra limitata come zona delle operazioni, finzione dichiarata; le cinque missioni d'attacco «in pace» passano a guerra limitata e convenzionale; qualità dell'avversario a quattro livelli; voto 1–5 con coefficiente; niente armi di serie in guerra fredda; civile colpito senza tetto e con tre casi di costo; voli anonimi inventati; rifornimento ai nodi 90–91; ordine delle tappe A. Istruzioni del nodo 85 (regola `conflitto_085`) | U | docs/10 §1.2, §6, docs/09 F16, F18, F19 |
| 19/11/2026 | Richiesta dell'utente: occuparsi anche della coppia NATO che decolla quattro volte e arriva una sola, e degli avvisi lunghi dell'HUD che vanno a capo da soli (D65). Aggiunti al nodo 85 come punti 7 e 8 (regola `caccia_0850` per il primo) | U | §6 nodo 85, docs/09 D65 |
| 24/11/2026 | **Nodo 85 chiuso, versione 0.85.0** (`conflitto_085`, `caccia_0850`). Il gradino di conflitto: quattro situazioni (guerra fredda, crisi, guerra limitata, guerra convenzionale) scelte nella scheda degli ordini con le frecce, scritte nei fogli (`[conflitto]`) e sul nastro (`PRZRPLY9`); briefing col foglio 2 delle regole; debriefing, partita veloce ed editor a quattro valori. Guerra limitata ancora senza zona: allerta dappertutto, `guerra` vero per il voto, pavimento di tensione 2 (proposta del sottoagente). In guerra fredda e in crisi la scheda non offre nessuna missione fino al nodo 87. Coppia d'allarme: la traccia rinata non apre più una seconda pratica (8 km + strada possibile a 100–300 m/s, STIMA). Avvisi dell'HUD: 575 frasi in due righe da 16 lettere al più, il registro tiene la frase intera. Verifica dell'orchestratore da build pulita: 816 prove, impronta `B11DD66B7D36DB3C` invariata, 31 nastri fedeli, nastro nuovo identico. Consegna in `prova_a_mano/consegne/nodo_85/`. Nessun blocco del filtro. Niente giocato a mano. Cose da guardare: D66. Poi nodo 86 | D | 0.85.0, `prova_a_mano/consegne/nodo_85/`, docs/09 F19, D65, D66 |
| 24/11/2026 | **Nodo 86 chiuso, versione 0.86.0** (`voto_086`). Giudizio per gradino a volo chiuso (`giudizio.hpp/.cpp`, fuori dall'impronta): ogni penalità porta nel debriefing il nome della regola violata; zona della guerra limitata («settore di Fulda», sei vertici, una per le quattro missioni) come poligono per il giudizio, detta sul foglio 2 e non disegnata; passaggio di gradino per colpa nostra voto 1 (colpo fuori zona o sito protetto in guerra limitata, e il teatro va alla guerra aperta; in crisi la tensione aggiunta pesa 1,5); coefficiente della sortita mostrato (non pesa: non c'è una carriera); carico di serie ai gradini bassi a baie vuote, con avviso e senza divieto. Verifica dell'orchestratore da build pulita: 824 prove, impronta `B11DD66B7D36DB3C` invariata, 32 nastri fedeli, nastro nuovo identico. Nessun blocco del filtro. Niente giocato a mano; nessun volo intero giudicato fuori dalla guerra convenzionale. Scelte da guardare: D67. Poi nodo 87 | D | 0.86.0, `prova_a_mano/consegne/nodo_86/`, docs/09 F19, D67 |
| 25/11/2026 | L'utente decide le scelte del nodo 86 (D67). **Restano com'è:** in guerra limitata allarga la guerra solo il sito protetto, gli edifici civili tolgono punti come prima; carico di serie in guerra fredda e in crisi a baie vuote, serbatoio ammesso; chi allarga la guerra limitata porta il teatro alla guerra aperta. **Da cambiare:** per l'autodifesa in aria conta **solo il fuoco dell'avversario**, non quello dei nostri (oggi `fuoco_nato` li confonde): va distinto chi ha sparato, col nodo 87 | U | docs/09 D67, `giudizio.cpp`, nodo 87 |
| 25/11/2026 | **Nodo 87 chiuso, versione 0.87.0** (`compiti_087`). Compiti senza armi «misura» e «presenza» come sezione `[compiti]` dei fogli, sul lettore e sul giudice degli esercizi del nodo 71; tabella delle distanze di scoperta alla pagina RADAR del debriefing (da `Radar::storia`, numeri del modello non ritoccati); frasi della stazione «POLIGONO» alla radio; fogli № 15 «Poligono in casa» (guerra fredda e crisi, contro l'SNR-75 di Seebergen) e № 16 «Misura» (solo guerra fredda, contro il TPS-43E della Wasserkuppe); la scheda si apre ora in guerra fredda; decollo a baie vuote provato; autodifesa solo contro il fuoco dell'avversario (D67). Verifica dell'orchestratore da build pulita: 832 prove, impronta `B11DD66B7D36DB3C` invariata, 33 nastri fedeli, nastro nuovo identico. Nessun blocco del filtro. Niente giocato a mano; nessun volo intero dalla Sosna dei due fogli. **Difetto visto dall'orchestratore:** il tratto 4 di P4 chiede la baia chiusa ma non la misura (D68) | D | 0.87.0, `prova_a_mano/consegne/nodo_87/`, docs/09 F16, D67, D68 |
| 25/11/2026 | L'utente decide: il difetto del tratto 4 di «Poligono in casa» (D68) si corregge **dentro il nodo 88**, non con una 0.87.1. Istruzioni del nodo 88 (regola `eventi_088`: ordine in volo autenticato, generatore di eventi, P19, P20, P13, P17), con la correzione al punto 0 | U | §6 nodo 88, docs/09 D68 |
| 25/11/2026 | **Nodo 88 chiuso, versione 0.88.0** (`eventi_088`). Ordine in volo autenticato: il comando GRANIT chiama il 281 sul canale 20 di guida del Patto, solo a radio accesa e a portata; sfida più codice d'emergenza della carta del giorno; risposta col tasto 5 delle manette (nessun tasto né bit nuovo). Generatore di eventi di teatro, funzione pura di seme, data e numero della sortita, una serie per genere. P19 «Annullata» (lampada rossa in testata pista, richiamo in volo; regola «Obbedienza»); P20, squadriglia di Su-17M4 di copertura alla Sosna (fonte 16va.be: Neuruppin dal 1982, il dossier 13 sbagliava su Groß Dölln); P13 «Allarme generale» (156 aerei da 7 basi, 0,44 ms per passo contro 0,13); P17 «Antenna capovolta», da cui viene l'ordine falso. Corretto D68 (transito di 10 s per chiudere le baie, misure `baie_aperte` e `torretta_fuori`, colonna corta). A regola spenta il calendario è quello della 0.87, provato. Verifica dell'orchestratore da build pulita: 844 prove, impronta `B11DD66B7D36DB3C` invariata, 34 nastri fedeli, nastro nuovo identico. Nessun blocco del filtro. Niente giocato a mano. Cose da guardare: D69. Poi nodo 89 | D | 0.88.0, `prova_a_mano/consegne/nodo_88/`, docs/09 F16, D68, D69 |
| 25/11/2026 | Su richiesta dell'utente, prima del nodo 89: il trailer della 0.88 (F17), tagliato sul brano MOPOK 022 (228 s). Copione `data/regia/trailer.toml`, montaggio `tools/video/trailer.py`; nessun cambio al motore. 45 tagli su 67 entro un fotogramma dal colpo di cassa (gli altri nelle pause, senza cassa). Etichette in inglese. Diritti del brano da chiarire prima di pubblicarlo | U | docs/09 F17 |
| 25/11/2026 | L'utente sceglie una **correzione 0.88.1 prima del nodo 89**: il pilota di prova che chiude le missioni dalla Sosna (e le prove sul volo intero che mancavano dai nodi 85–88), la suite a fette in `costruisci.sh`, i difetti piccoli dell'interfaccia (cuffia, scheda, carta di «Misura», striscia), D26, D31 e il primo punto di D63 | U | §6 correzione 0.88.1, docs/09 D26, D31, D63, D66, D68, D69 |
| 26/11/2026 | **Correzione 0.88.1 chiusa.** Il pilota di prova non decollava mai dalla Sosna (non toglieva il freno né dava manetta): `app/pilota_pista.hpp` lo fa decollare col verde della torre, volare il piano e rientrare con la guida e la korobochka fino a fermarsi; «Porta aperta» invariata. Voli interi nelle prove: «Cintura nord» in guerra limitata e convenzionale (PARZIALE 3, atterrato), «Poligono in casa» in guerra fredda e in crisi e «Misura» (RIUSCITA 5, a baie vuote). `engine/prove_a_fette.sh`: la suite in 22 processi con un riepilogo vero, 486 s; `--ctest` per la corsa di prima. Fogli grandi più alti di 8 punti (D66), sigle dei punti che non si coprono, «VELOCITÀ» (D68); D26, D31 e il primo punto di D63 chiusi; la cuffia di D69 non tagliava (scrive in 4 s). Nessuna regola nuova. Verifica dell'orchestratore da build pulita: 855 prove, suite a fette verde (11 min 25 s con la compilazione), impronta `B11DD66B7D36DB3C` invariata, 35 nastri fedeli, nastro nuovo identico. Da guardare: D70. Poi nodo 89 | D | 0.88.1, `prova_a_mano/consegne/correzione_0881/`, docs/09 D26, D31, D63, D66, D68, D69, D70 |
| 01/12/2026 | Diagnosi di «Colonna di Hersfeld» (D70): il pilota di prova urta il cumulo di potassa di Hattorf (120 m) uscendo a 120 m e guardando solo il terreno; il registro non scrive l'urto e dice «contro il terreno»; il pilota non attacca la colonna; le rotte di «Lauda» e «Waldheide» passano a 6,8–11,9 km da Kitzingen contro i 15 km del briefing. L'utente sceglie la **correzione 0.88.2** con A, B, D ed E; C (urto per pezzi degli oggetti larghi) a parte | U | §6 correzione 0.88.2, `prova_a_mano/consegne/diagnosi_hersfeld/`, docs/09 D70 |
| 01/12/2026 | **Correzione 0.88.2 chiusa.** A: il pilota di prova guarda anche la cima degli ostacoli, solo nell'uscita bassa dalla Sosna; B (regola `correzione_0882`, spenta per i nastri prima della 0.88.2): l'urto è nel registro («URTO COL SUOLO» o «URTO CONTRO UN OSTACOLO: nome») e negli eventi, e il debriefing dice «Aereo perso contro un ostacolo: …»; il nome viene da `ostacoli.bin` e `mondo.bin` letti insieme, senza formati nuovi; E: il pilota attacca la colonna del foglio; D: rotte di «Lauda» (PI spostato 10 km a nord-ovest, ritorno dal varco) e «Waldheide» (ritorno per il sud, briefing «a sud di Kitzingen») oltre i 15 km da Kitzingen. Voli interi nella suite: «Colonna di Hersfeld» RIUSCITA 5; «Lauda» FALLITA 1 (Kitzingen lancia fino a 25,5 km, idraulica persa); «Waldheide» FALLITA 1, abbattuta dai nostri sul circuito della Sosna a 14,5 km dalla base, fuori dalla zona (12 km) e dal corridoio. Verifica dell'orchestratore da build pulita: 864 prove, suite a fette verde (10 min 18 s con la compilazione), impronta `B11DD66B7D36DB3C` invariata, 36 nastri fedeli, nastro nuovo identico. Da guardare: D71. Poi nodo 89 | D | 0.88.2, `prova_a_mano/consegne/correzione_0882/`, docs/09 D70, D71 |
| 01/12/2026 | Su D71 l'utente sceglie di **allargare la zona della base** (STIMA di 12 km) perché copra la korobochka documentata del dossier 25 §E2, invece di stringere il circuito: **correzione 0.88.3**, regola `zona_base_0883` spenta per i nastri vecchi. Poi nodo 89 | U | §6 correzione 0.88.3, docs/09 D71 |
| 01/12/2026 | **Correzione 0.88.3 chiusa.** `zona_base_m` da 12 a 20 km (regola `zona_base_0883`, spenta per i nastri prima della 0.88.3; i 12 km vecchi in `DatiCatena::ZONA_BASE_PRIMA_0883_M`): la korobochka della guida arriva a 15,0 km (terza virata), i rientri misurati fino a 17,16 km (Waldheide), più 2 km di margine. «Waldheide» dalla Sosna ora RIUSCITA 4, atterrata (un MIM-23B di Kitzingen scoppia a 13 m al ritorno); il volo della 0.88.2 a regola spenta resta FALLITA 1. Dentro la zona ora anche l'S-75 di Seebergen e le sue ZU-23-2; Erfurt-Bindersleben (20,5 km), il Buk di Gotha (21,5) e il confine restano fuori. Verifica dell'orchestratore da build pulita: 868 prove, suite a fette verde, impronta `B11DD66B7D36DB3C` invariata, 37 nastri fedeli, nastro nuovo identico. Da guardare: D72. Poi nodo 89 | D | 0.88.3, `prova_a_mano/consegne/correzione_0883/`, docs/09 D71, D72 |
| 01/12/2026 | Istruzioni del **nodo 89** (`firma_089`): P12 «Bersaglio di controllo» e P18 «Ospite a Nohra», piano spento per ordine, tre esiti, aereo smarrito, compito «non essere visto», prove di D61; dentro, su consiglio dell'orchestratore accettato dall'utente, la misura dell'uscita bassa di «Lauda» dopo lo sgancio e il briefing corretto (D71) | U | §6 nodo 89, docs/09 D61, D71 |
| 02/12/2026 | **Nodo 89 chiuso (0.89.0), regola `firma_089`.** Piano spento per ordine (`app/volo_firma.cpp`; la catena del Patto toccata solo per spegnerlo); regola «Prova della difesa» a tre esiti (mai tracciato 5, tracciato 4, arreso PARZIALE 3; identificato FALLITA 2; sparato 1); compito «non essere visto» sugli occhi che il volo ha già; evento «aereo leggero smarrito» (genere 4, eventi del nodo 88 invariati per seme, 127 e 74 su 40 000 giorni in guerra fredda e crisi) col C172 e gli elicotteri di Nohra; fogli № 17 «Bersaglio di controllo» e № 18 «Ospite a Nohra»; briefing di «Lauda» corretto. Voli interi: P12 dalla Sosna tracciato, mai identificato, RIUSCITA 4 («mai tracciato» solo sulla tabella); di giorno a 1500 m identificato dal MiG-23 (FALLITA 2), col codice arreso (PARZIALE 3); in crisi abbattuto. P18 obbedendo RIUSCITA 5, nessuno lo vede. «Lauda» con l'uscita bassa è peggio (FALLITA 1, KAB a 661 m): opzione spenta, il pilota di prova non cambia. D61: mancava solo il codice che scade a mezzanotte, ora provato. Verifica dell'orchestratore da build pulita: 883 prove, suite a fette verde (10 min 41 s con la compilazione), impronta `B11DD66B7D36DB3C` invariata, 38 nastri fedeli, nastro nuovo identico. Primo lotto di F16 completo. Da guardare: D73 | D | 0.89.0, `prova_a_mano/consegne/nodo_89/`, docs/09 D61, D71, D73, F16 |
| 02/12/2026 | Su D73 l'utente sceglie di **sistemare la scheda prima del rifornimento**: **correzione 0.89.1**, la scheda degli ordini a pagine (le missioni dell'editor di nuovo raggiungibili), i testi che escono dal foglio (descrizione di P12, sommario del debriefing, D53), «Tratti validi 0 su 1» accanto a RIUSCITA nelle missioni richiamate. Poi nodi 90–91 | U | §6 correzione 0.89.1, docs/09 D53, D73 |
| 02/12/2026 | **Correzione 0.89.1 chiusa.** La scheda degli ordini a pagine di 8 righe con tutti gli ordini, quelli dell'editor dopo, tratteggiati e segnati «DALL'EDITOR»; i tasti 1–8 sulla pagina che si vede; pagine con `PageDown`/`PageUp` (le azioni `bersaglio_dopo`/`bersaglio_prima`, prima mute su scheda e debriefing) o col clic; nessun tasto tolto. Sommari di P12 e P18 accorciati sotto i 500 punti, misurati per ogni ordine; «Tratti validi 0 su 1 (richiamata)» o «(annullata)» (regola `correzione_0891`, solo testo); il sommario del debriefing va a capo sulla larghezza vera e a pagine («PAG SU E GIÙ: LE ALTRE RIGHE»), controllato su 18 voli interi (fino a 6 pagine nei voli D61 di P12); il titolo lungo perde «missione ». Appendice A, mascherina, scheda comandi e manuale aggiornati. Verifica dell'orchestratore da build pulita: 888 prove, suite a fette verde (10 min 13 s con la compilazione), impronta `B11DD66B7D36DB3C` invariata, 39 nastri fedeli, nastro nuovo identico. D53 (sommario) e D73 (scheda) chiusi. Poi nodi 90–91 | D | 0.89.1, `prova_a_mano/consegne/correzione_0891/`, docs/09 D53, D73 |
| 02/12/2026 | Progetto del rifornimento in volo `docs/11` scritto (dossier 34 verificato sul codice; ricerca in rete su Brand e il Su-24M); **l'utente accetta tutte le decisioni R1–R12** come raccomandate (C14 decisa): solo Su-24M con UPAZ da Brand, 4000–4500 m, solo la spia «СЦЕПКА», rosso «non agganciare», sonda a sinistra del muso, livello indulgente, contatti sbagliati veri, zona fra Zeitz, Gera e Altenburg, tre esercizi, ritrovo a vista, guerra fredda e crisi di serie, cinque serbatoi interni. Istruzioni del **nodo 90** scritte | U | `docs/11`, §6 nodo 90, docs/09 C14, F15 |
| 02/12/2026 | **Nodo 90 chiuso, prima metà (0.90.0): il Prizrak e la cisterna.** Primo passo: bit 61 libero nel nastro `PRZRPLY9` (`B_SONDA`, nessun formato nuovo); a 25 t, 4500 m, 520 km/h indicati il Prizrak tiene la cisterna senza postbruciatore (manetta 0,265, 0,273 con la sonda fuori); nodo diviso come prevede `docs/11` §9: cestello, contatto, travaso, spia «СЦЕПКА», es16, `rifornimento_aiuto` e il pilota di prova che si aggancia vanno alla correzione 0.90.1. Regola `rifornimento_090` (spenta per i nastri prima, non scritta sul nastro): sonda a L a sinistra del muso con sportello (leva SONDA su POMPE E SEQUENZA, `Alt+S`, faro sul pannello LUCI; fuori 5 s, dentro 7; avviso a 700 km/h, sportello deformato a 800; usura 1%; 0,05 m²; `sonda_fuori` nella firma, +8,6 dB in X); `SistemiAereo::rifornisci` alla stessa frazione col baricentro fermo (difetto del §2.1 chiuso); cisterna Su-24M con UPAZ «548» da Brand per i fogli con `[rifornimento]`, circuito nord-sud a 4000 m, zona riservata 2000–6000 m (il 17 ottobre tre voli militari cambiano quota); urto per volumi vicino alla cisterna. D74 chiuso (il sommario in corsivo non si scrive più sulle righe non offerte). Cinque punti di `docs/11` corretti dal sottoagente (cilindro, testa della sonda, tratti di 31 km, posto della leva, `porta_laterale` dal generatore). Manuale (capitolo 16 del volume 1), appendice A, mascherina e scheda comandi aggiornati. Verifica dell'orchestratore da build pulita: 902 prove, suite a fette verde (12 min 53 s con la compilazione), impronta `B11DD66B7D36DB3C` invariata, 40 nastri fedeli (38 di riferimento, «Porta aperta» e il nuovo), nastro nuovo identico. Poi la correzione 0.90.1 (il cestello e il contatto) e il nodo 91 | D | 0.90.0, `prova_a_mano/consegne/nodo_90/`, docs/11, docs/09 F15, D74, D75 |
| 02/12/2026 | **Istruzioni della correzione 0.90.1 «il cestello e il contatto» scritte** (docs/07 §6), su richiesta dell'utente: tubo e cestello con la loro fisica, contatto, travaso, distacco, spia «СЦЕПКА», luci del contenitore, regola nuova `rifornimento_0901` e l'aiuto `rifornimento_aiuto` sul nastro, es16 «a secco», il pilota di prova che si aggancia davvero, la tabella di scoperta con la sonda fuori volata. Primo passo: la via del nastro per l'aiuto, se il Prizrak si tiene nella finestra del travaso, la turbolenza a 4000 m | U | docs/07 §6, docs/11 §6–§9 |
| 02/12/2026 | **Correzione 0.90.1 chiusa: il cestello e il contatto.** Primo passo: `rifornimento_0901` fuori dal nastro, spenta per i nastri di prima; `rifornimento_aiuto` sul nastro come riga `r_rifornimento_aiuto` nel testo delle regole (formato `PRZRPLY9` invariato; «tutto sotto `rifornimento_090`» non reggeva, perché un foglio dell'editor con `[rifornimento]` poteva già volare alla 0.90.0); il Prizrak si tiene nella finestra del travaso entro 0,1–0,4 m con manetta e fly-by-wire veri (manetta 0,22–0,29); la turbolenza a 4000 m sposta la bocca di 0,05–0,23 m rms, lasciata com'è. Tubo e cestello con la loro fisica, contatto, travaso, distacco, spia «СЦЕПКА», totalizzatore, luci del contenitore; la cisterna segue la strada del circuito anche col vento; es16 «Scepka a secco» (11 fasi) con le misure e le fini nuove degli esercizi. **Il pilota di prova si aggancia davvero**: in aria calma tre agganci al primo tentativo (chiusure 1,55–1,63 m/s), RIUSCITA 5; con la turbolenza del giorno un aggancio in 40 minuti, esiti uguali dallo stesso seme; travaso vero di 3000 kg in tre agganci; scoperta dell'SNR-75 con la sonda fuori volata: 65,4 km invece di 41,9. Il progetto sbagliava: 3000 kg non stanno in un tratto dritto di 31 km (per es17 va deciso), la cisterna a orologio col vento tagliava il circuito, il tentativo non era definito, il cestello in aria calma non sta fermo, la sonda dalla cabina era posata all'occhio (ora dov'è davvero: attraversa il vetro dell'HUD, da decidere). Manuale nei tre volumi; nessun tasto nuovo. Verifica dell'orchestratore da build pulita: 914 prove, suite a fette verde (15 min 13 s con la compilazione), impronta `B11DD66B7D36DB3C` invariata, 42 nastri fedeli (39 di riferimento, «Porta aperta», il nuovo e quello di es16), nastro nuovo identico. Poi il nodo 91 | D | 0.90.1, `prova_a_mano/consegne/correzione_0901/`, docs/11, docs/09 F15, D75, D76 |
| 03/12/2026 | **Decisioni dell'utente su D76.** (a) La sonda vista dalla cabina resta dov'è, anche se attraversa l'angolo in basso a sinistra del vetro dell'HUD: è ciò che il pilota vedrebbe e non copre i simboli che contano; R5-A resta, con la nota che il vetro non è del tutto libero. (b) es17 prende i 3000 kg in tre agganci sui tratti dritti del circuito di oggi: niente travaso in virata (senza fonte per il Su-24M), circuito invariato (la zona non lo permette più lungo) | U | docs/09 D76, docs/11 R5, §7.1 |
| 03/12/2026 | **Istruzioni del nodo 91 scritte** (docs/07 §6), su richiesta dell'utente: appuntamento come ordine in volo, radio, notte e luci minime, guasti della cisterna e contatti sbagliati, giudizio completo, es17 (tre agganci) ed es18, variante di guerra, regola `rifornimento_091`. Primo passo: es17 col carburante vero, la notte di es18, la forma nuova dell'ordine | U | docs/07 §6, docs/11 §4.5, §6.5–§9 |
| 03/12/2026 | **Nodo 91 chiuso (0.91.0).** Appuntamento come ordine in volo (conferma, sposta, quota, annulla; genere d'evento 5), radio col tasto 5 vicino alla cisterna (150 km misurati sulla linea vera del confine), notte con luci minime, guasti della cisterna (solo fogli `guasti = true`) e contatti sbagliati (cestello sulla sonda con la configurazione di firma `cestello_sonda`, punta spezzata, cherosene, urti), giudizio completo, es17 ed es18 (notte del 3/10/1986, luna nuova), variante di guerra nel calendario, regola `rifornimento_091`, manuale. Il pilota di prova fa es17 (tre agganci, 3000 kg, voto 5) ed es18 (IRST a 17,4 km, due agganci, 2000 kg, voto 5) in aria calma; corretto il suo rollio sotto le 22 t e l'editor che perdeva le chiavi nuove dei fogli. Verifica da build pulita: 926 casi su 926, impronta B11DD66B7D36DB3C invariata, 45 nastri fedeli su 45. Trovato: con 3000 kg il rifornimento in es17 non è necessario per rientrare (docs/11 §7.1) | D | docs/09 F15, D77; docs/11 §4.5, §6.5–§9 |
