# E5 — Missioni, seme, codici, pacchetti

*Riferimenti: visione §10.8 (editor, seme e scambio), §10.2–10.3 e §10.7, §15 (nucleo deterministico); dossier 09 §1.3
(la ricetta del determinismo), dossier 23 §8.1 (tensione e prove), dossier 16 §6.7 (riparazioni), dossier 05 §3.2 (il
voto da 2 a 5). Codice: `engine/app/missione.*`, `missione_rapida.*`, `scena_editor.cpp`, `stato_teatro.*`,
`regole.*`, `esercizio.*`, `giudizio.*`, `qualita.*`, `volo_qualita.cpp`, `conflitto.*` e `volo_nato.cpp` (la zona, dalla 0.93.0), `traffico_aereo.*` (il cielo per gradino), `civili.*` e `volo_civili.cpp` (i segni del civile, dalla 0.94.0), `errore.*` e `volo_errore.cpp` (ogni arma può sbagliare, dalla 0.95.0), `fascicolo.*` e `volo_fascicolo.cpp` (il fascicolo e le missioni del sospetto, dalla 0.96.0), `avversario.*` e `volo_avversario.cpp` (l'avversario in pace e in crisi, dalla 0.97.0), `volo_guerra.cpp` (l'avversario in guerra, dalla 0.98.0), `volo_compiti.cpp`, `volo_firma.cpp`, `volo_rifornimento.cpp`, `sonda.hpp`, `cestello.*`, `volo_cestello.cpp`, `volo_appuntamento.cpp`, `pilota_rifornimento.hpp`, `eventi_teatro.*`, `scena_addestramento.cpp`, `scena_missione.cpp`, `scena_debriefing.cpp`, `replay.cpp` (`impronta_dati`),
`engine/nucleo/include/nucleo/casuale.hpp`. Dati: `data/missioni/*.toml`, `data/addestramento/*.toml`,
`data/scenari/*.toml`, `data/danni/riparazioni.toml`. Volume 1: capitoli 12, 13 e 14.*

## E5.1 Cosa simula

Una missione è un file di testo che dice da dove si parte, per dove si passa, che cosa va distrutto e in quanto tempo;
il motore la svolge e alla fine ne ricava un esito e un voto. Tutto quel che nel volo è «a caso» viene da un **seme** e
da funzioni deterministiche: per questo una missione si può generare da un numero (la partita veloce), si può scambiare
come file o come codice di quattordici caratteri (quindici con la qualità dell'avversario, dalla 0.92.0), e il suo volo si rivede uguale dal nastro (capitolo E6). Fra una
sortita e l'altra il teatro ricorda quel che si è rotto: anche quello stato è testo, e viaggia col nastro.

## E5.2 Stato

| Funzione | Stato | Da |
|---|---|---|
| File di missione TOML, obiettivi, esito, voto, cronologia | *nel gioco* | nodo 6 (3/11/2026), obiettivi estesi al nodo 26 (0.26.0) |
| Scheda degli ordini, sei missioni (quattordici alla 0.104.0) | *nel gioco* | nodo 26 (0.26.0); pace e guerra dal nodo 55 (0.55.0) |
| Le sortite che si seguono (`StatoTeatro`) | *nel gioco* | nodo 27 (0.27.0), tempo dal 28, tensione dal 54 |
| Partita veloce dal seme, col codice `R-…` | *nel gioco* | nodo 64 (0.69.0) |
| Editor dell'ordine, scambio per appunti e trascinamento | *nel gioco* | 0.69.0; bersaglio, forze, meteo, testo, scambio 0.70.0 |
| Esercizi a fasi col giudice, volo libero | *nel gioco* | nodo 71 (0.71.0), dieci esercizi in più al nodo 72 (0.72.0) |
| Il nastro che porta con sé il file della missione | *nel gioco* | 0.70.0 (formato `PRZRPLY7`) |
| Il gradino di conflitto: `[conflitto]` nel foglio, la scelta sulla scheda, il livello dato alle difese, il gradino sul nastro | *nel gioco* | nodo 85 (0.85.0), regola `conflitto_085`; §E5.3.10 |
| Voto e regole nostre per gradino: penalità col nome della regola, passaggio di gradino, coefficiente della sortita, carico di serie, la zona della guerra limitata come poligono per il giudizio | *nel gioco* | nodo 86 (0.86.0), regola `voto_086`; §E5.3.11 |
| Compiti senza bombe: `[compiti]` nel foglio, i tratti (misura, presenza, transito) sul giudice degli esercizi, i tratti validi al posto dei bersagli, i divieti dell'ordine, la tabella delle distanze di scoperta, le frasi della stazione; due fogli («Poligono in casa», «Misura»); la scheda con otto ordini; l'autodifesa contro il solo fuoco dell'avversario (D67) | *nel gioco* | nodo 87 (0.87.0), regola `compiti_087`; §E5.3.12 |
| L'ordine in volo autenticato (richiamo, attesa, «proseguire») con la regola «Obbedienza»; il generatore di eventi di teatro (annullamento, falso allarme, allarme generale); il reparto di copertura alla Sosna e la finestra di copertura in forma ridotta; `baie_aperte` e `torretta_fuori` nei tratti, e «Poligono in casa» corretta (D68) | *nel gioco* | nodo 88 (0.88.0), regola `eventi_088`; §E5.3.13 |
| Il piano spento per ordine; la prova della difesa a tre esiti (regola «Prova della difesa»); il compito «non essere visto» sulle battute che il volo ha già; l'evento «aereo leggero smarrito» con gli elicotteri di Nohra e gli ordini che ne vengono; due fogli («Bersaglio di controllo», «Ospite a Nohra»); la scheda con dieci ordini; il briefing di «Lauda» corretto (D71) | *nel gioco* | nodo 89 (0.89.0), regola `firma_089`; §E5.3.14 |
| La scheda degli ordini a pagine e il sommario del debriefing a pagine | *nel gioco* | correzione 0.89.1, regola `correzione_0891`; dalla correzione 0.91.1 anche le fasi d'un esercizio (solo disegno); §E5.3.15 |
| Il rifornimento in volo, prima metà: la sonda del Prizrak (leva, `Alt+S` col bit 61, faro, tempi, limiti, usura, resistenza, `sonda_fuori`); i serbatoi che si riempiono (B2, §B2.3.10); `[rifornimento]` nel foglio; la cisterna Su-24M con l'UPAZ di Brand nel calendario, col circuito e la finestra; la zona riservata; l'urto per volumi e le esclusioni vicino alla cisterna; la scheda degli ordini senza puntini (D74) | *nel gioco* | nodo 90 (0.90.0), regola `rifornimento_090`; §E5.3.16 |
| Tubo e cestello con la loro fisica, il tamburo, l'operatore, il contatto con la tabella delle chiusure, il travaso, il distacco, la spia «СЦЕПКА» e il totalizzatore, le luci del contenitore, la cisterna che vola nell'aria col vento, le misure e le fini rispetto alla cisterna, l'esercizio 16 a secco, il contatto indulgente (`rifornimento_aiuto`, sul nastro), il pilota di prova che si aggancia | *nel gioco* | correzione 0.90.1, regola `rifornimento_0901`; §E5.3.16, «La correzione 0.90.1» |
| L'appuntamento come ordine in volo (la forma `appuntamento`, che non chiede risposta; l'annullamento giudicato come un richiamo; l'esercizio «non giudicato»), la radio del rifornimento coi posti d'ascolto, la notte e le luci minime, i guasti della cisterna (il genere 5 degli eventi) e la quota per le nubi, i contatti sbagliati con le loro conseguenze e la firma `cestello_sonda`, le misure `carburante`, `radio`, `contatti_sbagliati`, `kg_sortita`, `[partenza] carburante_kg`, gli esercizi 17 e 18, la variante di guerra | *nel gioco* | nodo 91 (0.91.0), regola `rifornimento_091`; §E5.3.16, «Il nodo 91» |
| La qualità dell'avversario: quattro livelli, la trasformazione della posizione dentro le forbici dichiarate (di linea l'identità), `qualita.toml`, la riga AVVERSARIO sulla scheda, nella partita veloce e nell'editor, `[conflitto] avversario` e `qualita_patto`, il campo del nastro, la lettera del codice, il coefficiente dalla qualità | *nel gioco* | nodo 92 (0.92.0), regola `qualita_092`; §E5.3.17 |
| Il cambio di compito in volo; gli altri compiti, il disturbatore amico (il fuori corridoio c'è dalla 0.95.0, §E5.3.20; «segui e riferisci» e l'incidente con allerta dalla 0.96.0, §E5.3.21); chi guarda dai corridoi in forma piena | *concept* | `docs/10` §5; nodi 95, 96 e seguenti; G11 |
| La zona delle operazioni per le armi delle due parti (livello del luogo, ingresso e uscita), sulla carta del briefing, del debriefing e dell'editor, la zona di serie e i vertici nell'editor, «Zona stretta»; il cielo civile per gradino; le Alarmrotten della Luftwaffe a terra in pace | *nel gioco* | nodo 93 (0.93.0), regola `zona_093`; §E5.3.18 |
| I segni del civile e i voli anonimi: i nomi inventati delle compagnie; per l'est la quota e «un piano, un'eco» (E4, §E4.14); il lampo del radar meteo dei civili sull'SPO-15 (C5, §C5.3.10); il rapporto dell'equipaggio che è una prova solo se coincide; il traffico previsto sul foglio 2; le battute nascoste per tutti i radar nel debriefing | *nel gioco* | nodo 94 (0.94.0), regola `civili_094`; §E5.3.19 |
| Ogni arma può sbagliare: le tre porte (E4, §E4.15), il nesso, il giudizio U11 con «Solo il comando lo sa», la scala del dopo e il cielo dei giorni dopo, il fuori corridoio (genere 6), l'ombra d'un aereo di linea (T7), il traffico previsto che si legge «ALLE 11: 58 VOLI» (D80) | *nel gioco* | nodo 95 (0.95.0), regola `errore_095`; §E5.3.20 |
| I caccia della NATO che sparano a una pratica creduta; una carriera che si chiuda (l'incidente con allerta c'è dalla 0.96.0, §E5.3.21; la porta 1 delle armi a canna dalla 0.100.0) | *concept* | `docs/10` §4.4, §5; §E5.3.20 |
| L'orario dei voli nel fascicolo (il fascicolo c'è dalla 0.96.0, l'orario no); il piano dato all'eco più vicina | *concept* | `docs/10` §4.1 T6, §4.5; §E5.3.19 |
| Il fascicolo e le missioni del sospetto: la pagina FASCICOLO (T12) coi giorni dopo per versioni e la fonte d'ogni riga; il giudizio differito del sorvolo negabile (P3, «Il volo che non c'è stato»); l'incidente con allerta (genere 7) e l'inchiesta; il volo dell'est verso Berlino Ovest (genere 8, T9) e l'occhio di linea (T10) come fatti e sfondo; il compito «segui e riferisci» (T13); i voli dichiarati dal foglio; «Non essere la spiegazione» e «Scorta che non c'è»; i giorni dopo a capo (D81); la striscia della radio nel replay (D80) | *nel gioco* | nodo 96 (0.96.0), regola `fascicolo_096`; §E5.3.21 |
| L'avversario in pace e in crisi: in crisi le missioni d'evento «crisi» del calendario (pattuglie NATO di giorno, rinforzi, ricognizione più fitta, pattuglie del Patto) con la loro serie, e metà dell'addestramento NATO a terra; la dispersione delle batterie I-HAWK e dei reparti mobili, di notte, coi reparti veri per chi difende; le esche; l'informazione del comando con la sua età, sull'ordine e sulla carta del briefing, e la verità sulla carta del debriefing; «dopo che ci ha scoperti» nello stato del teatro (`Y\|`) con le reazioni per gradino | *nel gioco* | nodo 97 (0.97.0), regola `avversario_097`; §E5.3.22 |
| L'avversario in guerra: in guerra limitata le missioni d'evento «guerra_limitata» della zona (ricognizione armata, colpi mirati, scorta, soccorso), col filtro della zona; col teatro già in guerra aperta il cielo di guerra al posto del cielo chiuso, con le missioni d'evento «guerra» (pacchetti, soppressione, interdizione, pattuglie, spazzate; le due ondate del Patto, i disturbatori, la scorta), il tipo «attacco» e la serie `SALE_098`; la sortita che apre la guerra col cielo di prima; le scorte in comune delle difese del Patto, il fuoco amico al rientro, l'incursione sulla Sosna con la pista chiusa (E4, §E4.17) | *nel gioco* | nodo 98 (0.98.0), regola `avversario_098`; §E5.3.23 |
| Criteri d'identificazione e autorizzazione per radio; le retrovie in TIGHT della guerra convenzionale; le armi aria-superficie della NATO (le attività degli altri in guerra ci sono dalla 0.98.0, §E5.3.23; quelle di pace e di crisi dalla 0.97.0, §E5.3.22; il disturbo dei Mi-8PPA e le difese NATO contro le ondate dalla 0.101.0, §E5.3.24 ed E4 §E4.18); le pattuglie che intercettano; il resto spostato del cielo civile | *concept* | `docs/10` §3.3–§3.6, §4.3 |
| Le forbici con fonte nella qualità del Patto: il fuoco a vista, il risponditore guasto delle ondate, la guida da terra, un punto per livello (dossier 38) | *nel gioco* | nodo 99 (0.99.0), regola `forbici_099`; §E5.3.17; E4 §E4.12.2bis |
| La porta 1 delle armi a canna della NATO e del Patto: la linea di tiro e la rosa, coi proietti e la dispersione di sempre; il nesso, le conseguenze e la scala del dopo come per i missili (`docs/09` D81) | *nel gioco* | nodo 100 (0.100.0), regola `canna_100`; §E5.3.20; E4 §E4.15.7 |
| Il cielo di guerra della 0.101: i Mi-8PPA da Cochstedt nelle due ondate | *nel gioco* | nodo 101 (0.101.0), regola `fronte_101`; §E5.3.24 |
| «Cavalleria a terra»: l'obiettivo dei velivoli a terra (`[obiettivi.velivoli]`), i reparti NATO del foglio (`[[reparto]]`), i mezzi militari del mondo che non contano fra i civili; il foglio № 22 | *nel gioco* | nodo 104 (0.104.0), regola `sickels_104`; §E5.3.25 |
| La qualità sugli altri errori, sulle emissioni e sugli altri numeri dei piloti (la ricerca del dossier 38 non ha trovato forbici con fonte; `IDENTIFICA_S` fermo per decisione dell'utente); la conseguenza verso i civili di `docs/10` §4.4 | *concept* | `docs/10` §3.7; dossier 38; §E5.3.17 |
| Codice partita per una missione fatta a mano | *concept* | visione §10.8 |
| Pacchetti (un file con missione, foto, anteprima, controllo d'integrità, dipendenze) | *concept* | visione §10.8 |
| Editor a strati (forze NATO una per una, ondate sovietiche), trigger in Lua isolato, verifica delle date | *concept* | visione §10.8, §15 |

Stato al 15/12/2026, versione 0.104.0: nel gioco quattordici ordini (№ 9–22) e diciotto esercizi. Le missioni di riferimento della 1.0.0 sono «Porta aperta» e «Cavalleria a terra».

## E5.3 Il modello

### E5.3.1 Il file di missione

Un solo formato, TOML (Tom's Obvious Minimal Language, testo a chiavi e tabelle), per le sei missioni del gioco
(`data/missioni`), per gli esercizi (`data/addestramento`), per la partita veloce, per l'editor e per il volo libero.
Lo legge `DatiMissione::carica` (`engine/app/missione.cpp:45`) e lo riscrive `DatiMissione::in_toml`
(`missione.cpp:609`). L'elenco delle chiavi con il loro significato per chi gioca è nel volume 1, capitolo 14, §14.3;
qui i dettagli che contano per chi scrive un file o legge il codice.

**Valori di serie** (quel che vale se la chiave manca, `missione.hpp:27–73`): `scenario = "slice_fulda"`,
`ordine = 1`, `ora_partenza = [11, 0, 0]`, partenza `lat 50,5`, `lon 10,4`, `sul_terreno_m 300`, `prua 215`,
`finestra_s 600`, `raggio_punto_m 2000`, `raggio_uscita_m 3000`, `[obiettivi.punto] raggio_m 30`,
`nome_primari "HPI"`. Le missioni volano sempre il 17 ottobre 1986 (giorno dell'anno 290): per loro la chiave `data` è
solo testo per l'ordine, e il giorno cambia soltanto con le ore della campagna (`DatiMissione::quando`, `missione.cpp:192`).
**Gli esercizi**, dalla 0.73.1, volano il giorno della loro `data`: `DatiMissione::carica` (`missione.cpp:56–65`) legge
«G mese 1986» (mese per esteso, in minuscolo; il 1986 non è bisestile) in `giorno_foglio` e `mese_foglio`; se non si
legge, `giorno_foglio = −1` e vale il 17 ottobre. `ScenaMissione::nuova` (`scena_missione.cpp:800–802`) usa
`giorno_del_volo(addestramento e correzioni_0731)` per il cielo (`imposta_sole`), la carta del giorno e la data del
debriefing. Oggi l'unico esercizio fuori dal 17 ottobre è il 14, «Fra i temporali», al **1° luglio 1986** (giorno 182),
coi temporali della stagione (E2, §E2.3.1). Per i nastri di prima (regola `correzioni_0731` spenta) anche gli esercizi
tornano al 17 ottobre.

**Che cosa il caricamento controlla** (e rifiuta con file e riga, `missione.cpp:49–163`):

- che il TOML si legga (l'errore di sintassi riporta la riga);
- che ci sia almeno un `[[rotta]]`;
- che ci sia un obiettivo: `primari`, `colonna`, `luogo` o `punto`, oppure una sezione `[esercizio]`;
- per gli esercizi: fine e misure con nomi noti, soglie esattamente tre, punti di fase che esistono nella rotta,
  guasti fra `motore_sinistro`, `motore_destro`, `doppler`.

Non controlla che il bersaglio sia raggiungibile, che i ruoli in `primari` esistano nel sito, né l'ordine dei tempi:
quelle sono cose della verifica dell'editor (§E5.3.6) o del volo. `[forze] tensione` si taglia a [0; 2,5]
(`missione.cpp:71`).

**Posizioni.** `lat`, `lon` in gradi si portano sul piano locale del terreno con `Terreno::metri` al caricamento:
ogni punto ha `x`, `y` in metri (est, nord). I tempi sono secondi dalla partenza.

**Andata e ritorno.** `in_toml` scrive i gradi con cinque decimali (circa 1,1 m in latitudine) e i tempi in secondi
interi: un file riletto non è identico bit per bit all'originale, ma lo è entro 1e-6 relativo sulle coordinate piane,
che è quel che la prova controlla (§E5.7). Le righe del briefing si conservano coi segnaposto (`righe_modello`); il
gioco li riempie a ogni lettura (`scrivi_righe`, `missione.cpp:175`): `{ordine}`, `{data}`, `{ora}` (hh:mm della
partenza), `{finestra}` (hh:mm di partenza + `finestra_s`), `{codice}` (il codice di missione a quattro cifre,
§E5.3.3).

**Le missioni presenti.** *Tabella scritta a mano da `data/missioni/*.toml` (0.72.6).*

| File | Nome | № | Ora | Guerra | Partenza | Punti | Obiettivo | Finestra, s |
|---|---|---|---|---|---|---|---|---|
| `porta_aperta` | Porta aperta | 9 | 11:20 | sì | in volo, regime `tavola5` | 5 | sito della missione, `hpi`; secondari `par`, `cwar` | 600 |
| `cintura_nord` | Cintura nord | 10 | 21:30 | no | Sosna | 5 | `posto` Flechtdorf, `hpi` | 1200 |
| `occhio_spento` | Occhio spento | 11 | 23:10 | no | Sosna | 5 | `tps43e` | 600 |
| `colonna_hersfeld` | Colonna di Hersfeld | 12 | 20:20 | no | Sosna | 3 | `colonna` «3° squadrone, 11° ACR», 2 mezzi | 600 |
| `waldheide` | Waldheide | 13 | 03:40 | no | Sosna | 7 (6 fino alla 0.88.1) | `luogo` «Pershing II di Waldheide», 1 struttura; punto di misura r = 60 m | 1500 |
| `lauda` | Lauda | 14 | 02:15 | no | Sosna | 7 (5 fino alla 0.88.1) | `mcc_antenne`; secondario `mcc_bunker` | 1200 |

Tutte hanno `raggio_punto_m = 2000`, `raggio_uscita_m = 3000`, `vento_m_s = 4`; tutte tranne «Porta aperta» hanno
`altri_siti = true`. In `data/addestramento` ci sono 16 esercizi (`es01_circuito` … `es15_poligono`, e dalla 0.90.1
`es16_sczepka`; volume 1, capitolo 13, §13.4). Il volo libero non è un file di `data/`: lo scrive `scena_addestramento.cpp:66–80` in
`replay/addestramento/volo_libero.toml` a ogni partenza (ora 7, 11, 17 o 22, partenza 50,810° N 10,840° E, 1000 m,
prua 60, un solo punto «SOSNA», `[esercizio] libero = true`).

**Gli scenari.** `data/scenari/slice_fulda.toml` è la difesa (siti, siti del teatro, radar per ruolo, catena
d'ingaggio) e porta il **seme della difesa**, `seme = 1986` (riga 6); `meteo.toml` ha un suo `seme = 1986`;
`colonne_fulda.toml` e `luce.toml` sono colonne e illuminazione. La chiave `scenario` del file di missione si legge ma
oggi non sceglie niente: `VoloProva` carica sempre `slice_fulda` (`volo_prova.cpp:319`).

**La scheda degli ordini** (`ScenaMissione::apri_scelta`, `scena_missione.cpp:184`): i file di `data/missioni` più
quelli di `replay/missioni` che non cominciano per `rapida_`. Dalla 0.89.1 tutti: prima quelli del gioco per `ordine`, poi
quelli dell'editor (`VoceOrdine::dell_editor`) per `ordine` e a parità per nome del file; fino alla 0.89.0 tutti insieme per
`ordine`, al più 10. La scheda è a pagine di `RIGHE_PAGINA_ORDINI` = 8 (§E5.3.15). Un file sbagliato fra quelli del gioco
ferma il programma; uno sbagliato fra quelli dell'editor si salta.

### E5.3.2 Il seme e il caso deterministico

Nella simulazione non c'è un generatore casuale condiviso a cui i sottosistemi chiedono numeri in fila. Ci sono due
strumenti.

**1. Il generatore a stato, `Casuale`** (`engine/nucleo/include/nucleo/casuale.hpp`): xoshiro256** con i quattro
registri di stato inizializzati da splitmix64. È quello del progetto 688, riusato per copia (visione §15).

```
inizializzazione (seme s, 64 bit):   z ← s
  per i = 0..3:  z ← z + 0x9E3779B97F4A7C15
                 t ← (z ⊕ (z >> 30)) · 0xBF58476D1CE4E5B9
                 t ← (t ⊕ (t >> 27)) · 0x94D049BB133111EB
                 stato[i] ← t ⊕ (t >> 31)
prossimo():   r ← rotl(stato[1]·5, 7)·9
              t ← stato[1] << 17
              stato[2] ⊕= stato[0];  stato[3] ⊕= stato[1];  stato[1] ⊕= stato[2];  stato[0] ⊕= stato[3]
              stato[2] ⊕= t;  stato[3] ← rotl(stato[3], 45)
              restituisce r
uniforme():   (prossimo() >> 11) · 2⁻⁵³      ∈ [0, 1)
```

⊕ è lo «o esclusivo» bit a bit, `rotl(x, k)` la rotazione a sinistra di k bit, le moltiplicazioni sono modulo 2⁶⁴. Il
seme di serie è 0x765 (1893). Si usa in due posti soltanto: il terreno procedurale delle prove (`terreno.cpp:179`) e
la turbolenza dell'aereo (`volo.cpp:792`), che riparte da `Casuale(seme)` a ogni azzeramento.

**2. Le estrazioni senza stato** (tutto il resto). Ogni sottosistema calcola il numero che gli serve da una funzione
pura del seme e di due o tre chiavi che identificano *quale* estrazione è: il radar, il bersaglio, il numero del giro
d'antenna; la colonna e il colpo; la fascia oraria. La forma è sempre la stessa, il finalizzatore di splitmix64 su una
combinazione delle chiavi:

```
z ← seme ⊕ (a · 0x9E3779B97F4A7C15) ⊕ (b · 0xC2B2AE3D27D4EB4F) [⊕ (c · 0x165667B19E3779F9)]
z ← (z ⊕ (z >> 30)) · 0xBF58476D1CE4E5B9
z ← (z ⊕ (z >> 27)) · 0x94D049BB133111EB
z ← z ⊕ (z >> 31)
u = (z >> 11) · 2⁻⁵³ ∈ [0, 1)        oppure    s = (z >> 11) · 2⁻⁵² − 1 ∈ [−1, 1)
```

Esempio, la scoperta radar (`engine/nucleo/src/radar.cpp:524`, capitolo C1): un passaggio del fascio scopre il
bersaglio se `u(seme, id del radar, id del bersaglio, numero del giro) < Pd`. Poiché l'estrazione dipende solo da chi
e quando, non dall'ordine in cui i sistemi la chiedono, aggiungere un radar o un aereo al mondo non sposta i numeri
di tutti gli altri: è ciò che tiene fedeli i nastri vecchi quando il mondo cresce (capitolo E6, §E6.3.4).

**L'albero dei semi.** La radice è il seme della difesa (`slice_fulda.toml`, letto in `difesa.cpp:95`). Da lì:

| Sottosistema | Seme o chiavi | Dove |
|---|---|---|
| Scoperte, errori di battuta, falsi echi dei radar | `seme`, id radar, id bersaglio, giro | `radar.cpp:40`, `519`, `544`, `563` |
| Danni ai siti, soglie di valutazione della difesa | `scarto(seme, 5000 + colpo, k)`, `7000 + …`, `9000 + …` | `difesa.cpp:32`, `316`, `460`, `492` |
| Colonne colpite | `scarto(seme, 7000 + colpo, k)`, `17000 + …` | `colonne.cpp:19`, `184` |
| Caccia d'allarme e SAM | `seme`, pratica, n | `caccia.cpp:100`; radar dei caccia `seme ⊕ id` (`caccia.cpp:406`) |
| Centri radar e controllori | `seme + secondo`, numero della traccia | `quadro_radar.cpp:22`, `controllore.cpp:25` |
| Calendario dei voli civili e militari | `seme ⊕ (giorno << 20) ⊕ n·2654435761` | `traffico_aereo.cpp:927` |
| Turbolenza | `Casuale(seme ⊕ 0x7E4B01E7)` | `volo_rotta.cpp:637`, `volo_tempo.cpp:100` |
| Struttura della macchina | `seme ⊕ (macchina << 32)` | `volo_comandi.cpp:310` |
| Avionica (deriva, guasti) | `seme ⊕ 0xA71C0726`, poi mescolati lat·10⁵, lon·10⁵, ora di partenza, sortita, numero della macchina | `volo_prova.cpp:1628–1637` (dalla 0.72.6; prima 1986 fisso) |
| Carta del giorno e codice di missione | `seme ⊕ std::hash(nome della missione)`, giorno, sortita | `scena_missione.cpp:806` |
| Radio, autenticazione, schegge, detriti | `(seme ⊕ contatore << k) · 0x9E3779B97F4A7C15` | `volo_radio.cpp`, `volo_comandi.cpp` |
| Meteo del teatro (regimi, celle, piogge) | `estrai(seme di meteo.toml, ora, k)` | `meteo.cpp:12`, `25` |
| Prove e conseguenze (dossier 23) | `ContestoProve::seme` | `prove.cpp` |

Il disegno usa lo stesso schema (`rumore`, `tavolo.hpp:27`) con semi propri: venature del tavolo, matita, inchiostro.
Non tocca la simulazione.

### E5.3.3 La carta del giorno e il codice di missione

Il codice a quattro cifre del briefing (`{codice}`) non è il codice della partita veloce: è l'autenticazione della
sortita (volume 1, capitolo 12, §12.1.1; dossier 26). `CartaDelGiorno::genera` (`autenticazione.cpp:17`):

```
s' = seme della difesa ⊕ hash(nome della missione)
codice_missione = mescola(s' ⊕ 0xC0D1CE, giorno · 100000 + sortita) mod 9000 + 1000     ∈ [1000, 9999]
gruppo del giorno g = mescola(s' ⊕ 0xCA57A, g · 1000) mod 100
griglia[sfida][fascia] = mescola(s' ⊕ 0xCA57A, giorno · 1000 + 1 + 10·sfida + fascia) mod 100
```

`mescola(a, b)` è il finalizzatore di §E5.3.2 su `a·0x9E3779B97F4A7C15 ⊕ b·0xC2B2AE3D27D4EB4F`. Il minimo è 1000
perché 0000 è la posizione di riposo delle ruote. Se il gruppo di domani esce uguale a quello di oggi, si sposta di 37.
La sortita è il numero di sortite già fatte nel teatro: due voli della stessa missione in una campagna hanno codici
diversi.

### E5.3.4 Le sortite che si seguono: lo stato del teatro

`StatoTeatro` (`engine/app/stato_teatro.hpp`) è tutto quel che passa da una sortita alla successiva: ore di guerra,
numero di sortite, perdite con le ore di riparazione, squadre e ricambi, batterie spostate, corpi del mondo
danneggiati, crateri, strade interrotte, ritardi delle colonne, tensione e punti delle prove, guerra aperta, notizie,
ricerche in corso, la flotta delle macchine. Che cosa succede in gioco è nel volume 1, capitolo 12, §12.1.2; qui il
modello e il formato.

**Il tempo che passa.** Alla fine di una sortita (`VoloProva::chiudi_sortita`, `volo_prova.cpp:1094`) le ore avanzano
della durata del volo più `fra_le_sortite_h` = 4 (`data/danni/riparazioni.toml:24`). `StatoTeatro::avanza(ore)`
(`stato_teatro.cpp:56`):

```
tensione ← tensione · exp(−ore / 336)                    (si dimezza in 336 · ln 2 ≈ 233 h ≈ 9,7 giorni)
passi = max(⌈ore / 0,25⌉, 1),   dt = ore / passi
per ogni passo:
  i mezzi delle colonne non in lavoro prendono un ricambio dal parco (senza squadra)
  squadre libere = squadre − lavori in corso (non mezzi)
  per urgenza u = 0 (radar: par, cwar, hpi, tps43e; e bcc), 1 (altri elementi), 2 (strutture):
     coda dei pezzi in attesa, ordinata per ripara_h crescente (stabile);
     ognuno prende una squadra libera, se c'è il ricambio del suo gruppo
  ogni lavoro in corso: fatto_h += dt
  torna a posto ciò che ha fatto_h ≥ ripara_h − 10⁻⁹
```

I gruppi di ricambi sono `radar`, `lanciatore`, `antenna`, `trasformatore`, `mezzo`; un ruolo senza gruppo si rimedia
sul posto, un gruppo esaurito blocca il pezzo per sempre.

**Il formato in testo** (`StatoTeatro::in_testo`, `stato_teatro.cpp:94`): una riga per voce, campi separati da `|`.

| Riga | Campi |
|---|---|
| `T` | ore di guerra, sortite, ora d'inizio (ore dalla mezzanotte del 17 ottobre), squadre |
| `C` (3 campi) | gruppo di ricambi, quanti |
| `S` | posto, dx, dy, dx noto, dy noto (m) |
| `E` | tensione, serie (punti sulla carta) |
| `G` | guerra aperta (0/1), solo se ci sono state sortite |
| `N` | una notizia |
| `C` (5 campi) | una ricerca: x, y, ora, a ovest (0/1) |
| `A` | macchina: numero, persa, pronta all'ora, σ, σ fino all'ora, [fatica, [struttura]] |
| `P` | perdita: genere (0 elemento, 1 struttura, 2 mezzo), chiave, posto, ruolo, ora, ore di riparazione, ore fatte, in lavoro |
| `M` | corpo del mondo (blocco << 32 \| indice), 2 grave o 3 crollato |
| `I`, `K` | strada interrotta (x, y, ora); cratere (x, y, diametro; negativo: bruciatura) |
| `R` | colonna, ore di ritardo |
| `V` | ora del teatro d'un aereo civile colpito, nesso (0/1): solo dalla 0.95 (§E5.3.20) |
| `Y` | ora del teatro (come `orologio_h`) della fine dell'ultimo volo di guerra fredda o di crisi in cui la NATO ha avuto una nostra prova dal grado 3: «dopo che ci ha scoperti»; solo dalla 0.97, e solo se c'è stata (§E5.3.22) |

I reali sono scritti con 6 decimali (le posizioni con 1, le ore delle ricerche con 3). Il file `replay/teatro.txt` è
la prima riga con la versione del gioco, questo testo e, dalla 1.16.1, la somma e l'identità delle cose rotte (§E5.3.4.1). Senza la riga
`G`, uno stato con sortite è in guerra: così si leggono i nastri fino alla 0.54.

**Lo stato sul nastro.** Al decollo il testo dello stato del volo va nell'intestazione del nastro (`testa.stato`), se
non è vuoto o se la tensione non è zero (`scena_missione.cpp:846`). Il replay lo rimette prima di decollare, e rivedere
non tocca il teatro.

**La tensione della missione.** Con `[forze] tensione = T`, il volo parte da `max(tensione del teatro, T)`; dopo il
volo al teatro si toglie l'aggiunta: `tensione_dopo = max(tensione_fine − max(T − tensione_prima, 0), 0)`
(`scena_missione.cpp:757–762`). Le soglie dei nomi (`nome_tensione`, `prove.cpp:96`): calma < 0,5 ≤ qualche domanda <
1,0 ≤ allerta < 2,0 ≤ crisi < 4,0 ≤ guerra.

**L'addestramento non è una sortita.** Un esercizio vola con un `StatoTeatro` vuoto, in pace, e alla fine non chiama
`chiudi_sortita` (`scena_missione.cpp:758`).

#### E5.3.4.1 `teatro.txt` da una versione all'altra

*Correzione 1.16.1, D118.* `engine/app/campagna.hpp`, `campagna.cpp`. Fino alla 1.16.0 lo stato di un'altra versione non si caricava,
perché nelle righe `P` strutture e mezzi sono **indici nel catalogo**. Ora accanto all'indice il file scrive che cosa è:

```
1.16.1                                                     la versione che ha scritto
Z|1|<somma>|<catalogo>                                     somma FNV-1a a 64 bit di tutti i byte dopo questa riga; impronta del catalogo
T|… … P|…                                                  StatoTeatro::in_testo, byte per byte come prima
ZS|chiave|luogo|modello|x|y|dx|dy|sola                     una per struttura persa: posizione, posto dentro il luogo, 1 se è sola del suo genere lì
ZM|chiave|colonna|posto|modello                            una per mezzo perso
```

Il testo di `in_testo` non cambia, e la testa dei nastri nemmeno: le righe `Z` stanno solo nel file.

**L'impronta del catalogo** è una somma di tutte le strutture e di tutti i mezzi, in ordine, coi nomi, i modelli e i posti (a 10 cm). Se è
uguale gli indici valgono; se è diversa ogni cosa si cerca per quello che è:

| Che cosa | Si riconosce da | Se no |
|---|---|---|
| struttura | luogo, modello e posizione entro 1 m; se il luogo si è spostato, luogo, modello e posto dentro il luogo, purché di quel nome ce ne sia uno solo di qua e di là | fuori |
| mezzo | colonna, posto nella colonna e modello | fuori |
| elemento di un sito, batteria spostata, ritardo di una colonna | nome (era già così) | fuori |
| corpo del mondo | id: lo strato 0 è congelato, i lotti hanno id fissi | resta scritto |
| crateri, strade, ricerche, macchine, ricambi, notizie | sono posizioni o numeri: valgono sempre | — |

«Fuori» vuol dire che la riga non si carica e si conta. Due candidati per lo stesso posto fanno un «fuori», mai una scelta.

**Quali versioni si leggono.** Dalla 0.84.0 a quella che gira. Dalla 0.84.0 alla 1.16.0 il file non ha né somma né identità, ma il catalogo
di quelle versioni è lo stesso (`CATALOGO_0840`, `0xF7DB107C4C10B0ED`: 3600 strutture, 114 mezzi), quindi gli indici valgono finché il gioco ha
quel catalogo. **Chi cambia `luoghi.toml` o `colonne_fulda.toml`** fa fallire una prova (`prove_campagna_1161.cpp`) che spiega che cosa fare: senza il
catalogo di allora, le strutture e i mezzi di quei file resterebbero fuori.

**Un file rovinato non si carica a metà.** Con la somma basta un byte. Senza, ogni riga si controlla per intero (numero dei campi, numeri,
intervalli, a capo finale) e un errore mette da parte tutto. Limite: un file fino alla 1.16.0 tagliato esattamente alla fine di una riga `P` o di una dopo,
o con una cifra cambiata in un'altra, non si riconosce.

**La copia** (`conserva_campagna`): `teatro_<versione>.txt`, o `teatro_illeggibile.txt` senza una versione leggibile; `_2`, `_3` solo se lì c'è già un'altra
guerra, diversa. Si fa quando il file non si carica o si carica in parte, prima di qualsiasi scrittura; se non riesce, `salva_stato` non scrive.
La scrittura passa da `teatro.txt.nuovo` e da un cambio di nome (`scrivi_intero`).

### E5.3.5 La partita veloce

`genera_rapida` (`engine/app/missione_rapida.cpp:186`) scrive un file di missione da `ParametriRapida` (tipo, ora,
guerra, partenza, difese, seme). Ogni scelta usa il suo numero da un'unica funzione:

```
caso(seme, k):   z ← (seme << 20) ⊕ (k · 0x9E3779B97F4A7C15)
                 finalizzatore splitmix64 (§E5.3.2);   u = (z >> 11) · 2⁻⁵³ ∈ [0, 1)
```

| k | Che cosa decide | Formula |
|---|---|---|
| 1 | il tipo, se «a caso» | `1 + ⌊5u⌋` |
| 2 | il bersaglio fra quelli del tipo | indice `⌊u · n⌋ mod n` |
| 3 | lo spostamento lungo il confine del punto d'ingresso | `⌊9u⌋ − 4` vertici, da −4 a +4 |
| 4 | il peso del punto d'uscita | costo = distanza dal bersaglio · (1 + 0,3u) |
| 5 | l'ora, se «a caso» | `1 + ⌊4u⌋` (alba, giorno, tramonto, notte) |
| 6 | l'ora esatta | base 6, 10, 17, 22 h + `⌊3u⌋` (notte: `⌊5u⌋`), modulo 24 |
| 7 | i minuti | `10 · ⌊6u⌋` |
| 8 | il vento a 6 m | `2 + 0,5 · round(12u)` m/s, da 2 a 8 |

**I bersagli** (`bersagli_teatro`, `missione_rapida.cpp:108`), sempre nello stesso ordine e solo quelli a ovest della
linea del confine (`CalendarioAereo::a_est`): batterie I-HAWK dei `[[siti_teatro]]` (4: Wildflecken, Schweinfurt,
Kitzingen, Flechtdorf; Reiterswiesen, sito principale, non c'è), il TPS-43E della Wasserkuppe (1), il centro di Lauda
(1), le colonne NATO di `colonne_fulda.toml` (5), le basi e i radar NATO del catalogo dei luoghi con la pianta
(17). Conteggi misurati sulla 0.72.6.

**La rotta.** Sul confine di `data/traffico_aereo/rete.toml` si prende il vertice più vicino al bersaglio, spostato
di `k = 3`; l'uscita è il vertice di costo minimo fra quelli ad almeno 25 km dall'ingresso. Poi:

```
A  (partenza in volo) = dal confine verso la Sosna finché si è a est, + 18 km       (da_noi)
1  = dal confine verso il bersaglio finché si è a ovest, + 5 km                      (da_loro)
PI = da 1 verso B, a max(d(1,B) − 13 km, d(1,B)/2)
B  = il bersaglio
3  = dal confine d'uscita verso il bersaglio finché si è a ovest, + 5 km
U  = dal confine d'uscita verso la Sosna finché si è a est, + 6 km
tempo_i = Σ distanze / (850 / 3,6 m/s), arrotondato al secondo
finestra_s = round(tempo_B + 600);   ordine = 100 + seme mod 900
```

I passi lungo le linee sono di 1 km. Con `decollo = true` (partenza dalla base) il punto A resta nel file come punto
d'ingresso in rotta. Il file si chiama `rapida_<codice>.toml` e va in `replay/missioni`; il testo dell'ordine è fisso,
col compito spezzato a 20 e 31 caratteri (`righe_compito`).

**Il codice** (`ParametriRapida::codice`, `missione_rapida.cpp:51`): 14 caratteri, `R-ABCDE-SSSSSS`; dalla 0.92.0 15 con la lettera della qualità dell'avversario dopo la posizione 7, solo se non è di linea (§E5.3.17).

| Posizione | Valori |
|---|---|
| 1–2 | `R-` |
| 3 | tipo, cifra da 0 a 5 |
| 4 | ora, cifra da 0 a 4 |
| 5 | la situazione: `P` guerra fredda, `C` crisi, `L` guerra limitata, `G` guerra convenzionale. Fino alla 0.84.3 solo `P` (pace) e `G` (guerra): un codice di allora si legge come allora, e ridà la stessa missione |
| 6 | `B` dalla base, `V` in volo |
| 7 | `A` tutto il teatro acceso, `S` solo il bersaglio |
| 8 | `-` |
| 9–14 | il seme in base 36, sei cifre `0–9A–Z`, la più significativa prima |

Il codice non ha né cifra di controllo né versione: `da_codice` (`:65`) rifiuta lunghezza, separatori, lettere fuori
alfabeto e campi fuori intervallo, ma un codice con un errore di battitura che resti valido dà un'altra missione, e lo
stesso codice in un'altra versione dei dati può dare una missione diversa. Il seme va da 0 a 36⁶ − 1 = 2 176 782 335:
il pannello lo tiene lì con `mod 2176782336` (`scena_editor.cpp:134`), e NUOVO SEME ne fa uno nuovo con un generatore
congruenziale, `seme ← ((seme · 2862933555777941757 + 3037000493) >> 33) mod 36⁶` (`:137`).

**Rigenerare.** Un nastro di partita veloce si rivede anche senza il suo file: `ScenaReplay` riconosce il prefisso
`rapida_`, rilegge il codice dal nome e richiama `genera_rapida` (`scena_replay.cpp:59`). Dalla 0.70 il nastro porta
comunque il file (§E5.3.8).

### E5.3.6 L'editor

`engine/app/scena_editor.cpp`. Lavora su una copia `ed_` di `DatiMissione` e scrive con `in_toml`.

**Tempi.** Spostando un punto, `ricalcola_tempi` (`:210`) rifà tutti i tempi dalla partenza a 850 km/h, arrotondati al
secondo, e tiene il margine della finestra dopo B, con un minimo di 120 s:

```
tempo_i = round(Σ_{j ≤ i} d_j / 236,1 m/s)
finestra_s = round(tempo_B + max(finestra_vecchia − tempo_B_vecchio, 120))
prua di partenza = direzione dal punto di partenza al primo punto
```

**Bersaglio.** Scorre gli stessi bersagli della partita veloce; B ci va sopra; se il punto prima di B si chiama PI, si
sposta sulla congiungente col punto ancora prima, a `min(13 km, d/2)` da B. Il punto 2 dell'ordine si riscrive se
comincia con «2. Compito».

**Verifica** (`verifica_editor`, `:235`):

```
L = Σ tratti della rotta  [+ d(Sosna, partenza) + d(ultimo punto, Sosna) se si decolla dalla base]
durata = L / 236,1 m/s
carburante = durata · 1,15 kg/s        «NON BASTA» se > 7000 − 800 = 6200 kg
passaggi del confine = numero di cambi a_est/ovest fra partenza e punti successivi
```

Avvisi: manca B; nessun passaggio del confine; l'ultimo punto è a ovest. Il consumo 1,15 kg/s è misurato sul modello
di volo a 850 km/h e 200 m (prova in §E5.7).

**Righe e nome.** Fino a 24 righe di 34 caratteri; il nome fino a 40. Il nome del file è `per_file(nome)`: lettere e
cifre in minuscolo, tutto il resto `_`, al più 48 caratteri; un nome che comincia per `rapida_` diventa `mia_rapida_…`
(`:83`). Le missioni del gioco non si sovrascrivono: si salva sempre in `replay/missioni`.

**Scambio** (0.70.0). COPIA mette `in_toml()` negli appunti di SDL; INCOLLA e il file trascinato passano da
`importa_missione` (`:325`): al più 256 KiB (2¹⁸ byte); il testo si scrive in `.ricevuta.tmp`, si prova con
`DatiMissione::carica` e, se non si legge, si cancella; se esiste già un file con lo stesso nome e contenuto diverso,
il nuovo prende `_2`, `_3`…; uguale, si riusa. Un `.prz` trascinato si prova con `RegistroComandi::carica` e si copia
nella cartella dei replay se non c'è già.

### E5.3.7 Le regole del volo

`RegoleVolo` (`engine/app/regole.hpp`) sono le regolazioni che cambiano la simulazione (spinta, resistenza, consumo,
limiti del fly-by-wire, danni, schianti, struttura, fisiologia, meteo, firma, allerta, altre batterie, traffico,
caccia, fuoco al fronte, strade). Di serie sono quelle vere: `standard()` confronta ogni campo coi valori di serie.

- **Sul nastro** come righe `chiave=valore` (`in_testo`, `regole.cpp:86`; stream C++ di serie, 6 cifre significative),
  solo se non sono standard. `da_testo` legge riga per riga; un valore fuori intervallo o non numerico lascia quello di
  serie (`leggi_riga`, `:95`, con gli intervalli: spinta e resistenza 0,1–3, consumo 0–5, nz 2–15 g, α 5–60°, firma
  0,01–100, allerta 0,1–20, traffico 0–5, voli civili e militari 0–3, imprevisti 0–100, …).
- **Fuori dal nastro**, dedotti dalla versione scritta nel nastro: `ammaraggio` (< 0.66), `ruote` (< 0.59),
  `carrello_lungo` (< 0.70), `awacs` (< 0.72), `comandi_cabina` (< 0.72.4), `correzioni_072` (< 0.72.6), `correzioni_0727`
  (< 0.72.7), `balistica_073` (< 0.73), `correzioni_0731` (< 0.73.1); `passo_esatto` lo decide l'analisi del nastro. Il replay li
  spegne per i nastri più vecchi (`scena_replay.cpp:87–103`): capitolo E6, §E6.3.4.
- **Nel debriefing** `differenze()` (`:136`) elenca quel che non è di serie («SPINTA X1.5», «NESSUN DANNO»…).
- Cambiate in pausa valgono dal decollo dopo (`ScenaMissione::nuova`, `:782`).

### E5.3.8 Esito, voto e punteggio

`Missione::passo` (`missione.cpp:216`) avanza col passo della scena e legge solo lo stato del volo.

**I punti.** Un punto è passato la prima volta che l'aereo gli arriva entro `raggio_punto_m`; i passaggi si ricordano
per identificativo, perché il pilota può cambiare la rotta. Ritardo e anticipo arrotondati al secondo vanno in
cronologia; un PI fuori di più di 15 s accende l'osservazione «Ritardo al PI».

**Gli obiettivi** (`missione.cpp:344–376`), contati a ogni passo:

| Tipo | Totale | Distrutti |
|---|---|---|
| ruoli (`primari`) | elementi del `posto` coi ruoli primari, meno quelli già persi in sortite precedenti | quelli `distrutto` |
| colonna | `mezzi` | mezzi distrutti della colonna, non già persi; al più il totale |
| luogo | `strutture` | strutture fuori uso del luogo, al più il totale |
| punto | 1 | 1 se un impatto cade entro `raggio_m` |

`t_primari` è il primo istante in cui distrutti = totale > 0.

**La fine** (`missione.cpp:394–450`). Prima si annota la fine in sospeso: col sedile, 8 s dopo che il pilota tocca
terra; abbattuto, schiantato o affondato, 4 s dopo. Poi vale la prima di queste regole: fermi a terra (sulla Sosna è
**rientro**, altrove **altrove**); esercizio compiuto: rientro; se la missione non finisce sulla pista
(`atterra` = partenza dalla base e regola «fine all'ultimo punto» spenta), dopo B o dopo un primario entro
`raggio_uscita_m` dall'ultimo punto: rientro; la fine in sospeso, scaduto il suo tempo; `E`: interrotta; oltre il limite
della zona: rientro se dopo il bersaglio e a est, altrimenti fuori zona.

**L'esito** (`missione.cpp:457`):

```
aereo perso                                                         → fallita
tutti i primari, t_primari ≤ finestra_s, fine = rientro             → riuscita
almeno un primario                                                  → parziale
altrimenti                                                          → fallita
```

**Il voto** (`missione.cpp:476`), scala 5 ottimo … 1 pessimo (PROPOSTA DI GIOCO):

```
riuscita: 5 senza danni all'aereo, 4 con danni
parziale: 3 se rientro, se no 2
fallita : 2 se rientro, altrove, interrotta o fuori zona; 1 se l'aereo è perso
se il volo ha portato la tensione oltre 4,0                              → 1
voto = max(voto − penalità_civili − penalità_prove, 1)
penalità_civili = min( [civili ≥ 25 ? 2 : civili ≥ 5 ? 1 : 0] + [protetti ≥ 3 ? 2 : protetti ≥ 1 ? 1 : 0], 3 )
penalità_prove  = 0 piena o dubbi, 1 sospetto, 2 attribuita, 3 crisi;  0 in guerra aperta
```

«Civili» sono gli edifici civili gravi o crollati in questo volo, «protetti» i siti protetti colpiti (dossier 15
§17.12, visione §10.5). La negabilità viene dalle prove del dossier 23 (capitolo E4). Le osservazioni del comandante
sono una lista di regole in ordine fisso (`osservazioni`, `missione.cpp:498`), al più due o tre a seconda della voce.

**L'esercizio** (`esercizio.cpp`). Ogni misura continua tiene lo scarto peggiore `|x − valore|` (per la prua sul
cerchio) dopo `dopo_s`; quelle a secondi accumulano `Σ x·dt` con x ∈ {0, 1}; contatto, punto di contatto, tempo,
errore di navigazione e scarto della bomba (dalla 0.90.1 anche chiusura, tentativi, arretramento e kg ricevuti, §E5.3.16) si leggono a fine
fase: lo scarto è `|x|`, salvo il tempo, il punto di contatto e (dalla 0.90.1) le misure della cisterna, dove è `|x − valore|` (`Esercizio::passo`). Non contano: l'inclinazione negli ultimi 30° di una
virata, la vz negli ultimi 200 m prima della quota, il sentiero e la direzione sotto 1050 m (marker interno) o oltre
12,5 km dalla soglia. Voto dell'elemento: 5 se scarto ≤ s₁, 4 se ≤ s₂, 3 se ≤ s₃, altrimenti 2. Voto del volo
(`Esercizio::voto`, `esercizio.cpp:286`):

```
aereo perso, fuori zona o non compiuto → 2
un elemento da 2                       → 2
m = media degli elementi:  m ≥ 4,5 e nessuno sotto 4 → 5;   m ≥ 3,5 → 4;   altrimenti 3
```

Esito: riuscito se compiuto con voto ≥ 3; parziale se almeno una fase è chiusa; il volo libero è riuscito se torna
alla Sosna e non ha voto. Le chiusure delle fasi: quota e quota sulla pista entro 30 m, korobochka entro 2 km dal
punto della virata, finale entro `valore` km dalla soglia, 1,5 km di lato e 30° di prua.

### E5.3.9 Codici, impronte e pacchetti

Nel progetto si incontrano tre «impronte» diverse, che non vanno confuse.

**1. L'impronta dei dati** (`impronta_dati`, `engine/app/replay.cpp:405`). È un FNV-1a a 64 bit (Fowler–Noll–Vo,
variante «xor poi moltiplica») su nomi e contenuti dei file di quattordici cartelle di `data/`, in quest'ordine: `aerei`,
`armi`, `danni`, `missioni`, `modelli`, `radar`, `scenari`, `sensori`, `siti`, `terreno`, `luoghi` e, dalla 0.73.1,
`mondo`, `carta`, `traffico_aereo`, che decidono urti, strade, voli civili e militari. Le tre nuove vengono in fondo:
l'impronta a metà lettura, dopo le prime undici, è quella che calcolava la 0.73.0 (`fino_0730`), e per un nastro di
prima della 0.73.1 il replay confronta quella (E6, §E6.3.2). In ogni cartella
i file regolari si prendono ricorsivamente e si ordinano per percorso; per ciascuno si mescola prima il percorso
relativo a `data/` (separatore `/`), poi i byte del file.

```
h ← 14695981039346656037                  (0xCBF29CE484222325)
per ogni byte c:   h ← (h ⊕ c) · 1099511628211   mod 2⁶⁴      (0x100000001B3)
```

Non entrano `comandi`, `stile`, `suoni`, `musica`, `voci`, `regia`, `cockpit`, `addestramento`, `grezzi`: «non conta i
tasti né l'aspetto» (`replay.hpp:64–67`). Va nell'intestazione di ogni nastro;
se quella del nastro è diversa da quella dei dati di chi guarda, il replay scrive ALTRI DATI (capitolo E6). Alla
0.73.1, l'8/11/2026, vale **BF6A301FA3AB02BD**, e quella delle undici cartelle **FFA563A660EDCC39** (misure della
correzione 0.73.1, dal nastro del pilota di prova). Alla 0.72.6 era 696C78F51308D154. I dati cambiano spesso, e il
numero cambia con loro.

**2. L'impronta della scena** (`ScenaMissione::impronta`, `scena_missione.cpp:904`): un riassunto a 64 bit dello stato
della simulazione in quell'istante, che il nastro registra ogni 600 passi. È descritta nel capitolo E6, §E6.3.5.

**3. L'impronta del pilota di prova**: è l'impronta della scena alla fine di «Porta aperta» volata da `PilotaProva`
senza finestra (`--istantanea-debriefing`). È un contratto del progetto (`docs/07_progetto_armi_e_balistica.md`): se
cambia, il README del motore lo dice e spiega perché. Alla 0.73.0 vale **E31E14DB4DDD1603**, 26 521 passi (il primo
è l'Invio del briefing; il nastro ne ha 26 520), esito parziale, voto 3; rimisurata l'8/11/2026. Dalla 0.72.0 alla
0.72.7 era 104F47F961AB2EEA, 26 515 passi; è cambiata per la balistica comune del nodo 73 (capitolo A1, §A1.3.6).

**Il codice partita** della visione (impronta del file della missione, seme e opzioni) non esiste: per le missioni a
mano c'è il nastro che porta il file. Il nastro ha comunque nell'intestazione il nome della missione, l'impronta dei
dati, il seme della difesa e il testo delle regole, che insieme ne fanno quasi le veci (capitolo E6, §E6.3.2).

**I pacchetti** (*concept*): un file unico con missione, foto, anteprima, versione del formato, controllo d'integrità
e verifica delle dipendenze. Oggi una missione è un file TOML da solo, e l'unico controllo all'ingresso è che
`DatiMissione::carica` lo legga; nessuna somma di controllo, nessuna firma, nessuna versione del formato. Non c'è
codice di pacchetto nel motore (nessuna occorrenza di «pacchetto» in `engine/`).

### E5.3.10 Il gradino di conflitto

*Nodo 85, versione 0.85.0; regola `conflitto_085` (A1, §A1.3.8); `app/conflitto.hpp`. Progetto: `docs/10_progetto_missioni_traffico_conflitto.md` §3. Tutto **PROPOSTA DI GIOCO**: i quattro gradini come scelta vengono dai livelli di tensione della visione §10.1 e dall'idea del gioco del 1988 (volume 3, capitolo 1); la guerra limitata non ha un precedente storico nel teatro (volume 3, capitolo 6).*

**Nel foglio.** La sezione `[conflitto]` ha `ammessi` (un elenco di chiavi fra `guerra_fredda`, `crisi`, `guerra_limitata`, `guerra_convenzionale`) e `di_serie` (se manca, il più basso degli ammessi; se non è fra gli ammessi il foglio si rifiuta, come per una chiave sconosciuta). Sotto, per gradino, `[conflitto.<gradino>]` con `situazione` (le righe del punto 1 dell'ordine) e `non_offerta` (il perché, per la scheda). `DatiMissione::conflitto` tiene la sezione, `DatiMissione::gradino` quello scelto per il volo.

**Un foglio di prima** non ha la sezione e si legge dal solo `guerra` (`Conflitto::di_prima`): vero, guerra convenzionale; falso, guerra fredda, o crisi se `[forze] tensione` ≥ 1. L'editor, salvando, non aggiunge la sezione a chi non l'aveva finché non si tocca la riga SITUAZIONE.

**Che cosa risponde il gradino.** Dove il motore chiedeva «è guerra?» per decidere più cose, ora ogni cosa ha la sua domanda:

| Domanda | Guerra fredda | Crisi | Guerra limitata | Guerra convenzionale | Funzione |
|---|---|---|---|---|---|
| `guerra` della missione (le prove pesano sul voto? la guerra può «scoppiare» per colpa del volo?) | no | no | sì | sì | `guerra_del_gradino` |
| Guerra aperta del volo (armi della batteria libere senza attesa, sirene, E-3 di guerra, teatro in guerra aperta dopo la sortita, i nostri che cercano anche il Prizrak) | no | no | **no** | sì | `guerra_aperta_del_gradino` |
| Pavimento di tensione del volo | 0 | 1 | 2 (STIMA) | 0 | `pavimento_tensione` |
| Livello dato allo schema NATO (§E4.9) e alla catena del Patto (§E4.10) | pace | allerta | allerta | guerra | `livello_del_gradino` |

Il pavimento si somma a `[forze] tensione` col massimo dei due, e come quello vale per il volo: al teatro resta ciò che il volo ha aggiunto (§E5.3.4). In guerra fredda il livello segue ancora la tensione del teatro (allerta da `tensione_allerta`), com'era.

**La guerra limitata, al nodo 85.** Il progetto la vuole con una zona delle operazioni: livello «guerra» dentro, «allerta» fuori. *Dalla 0.93.0 la zona c'è anche per le difese (§E5.3.18): ciò che segue resta vero per la guerra limitata senza zona e a regola spenta.* La zona allora non c'era, e il nodo 85 dà **dappertutto il livello di fuori dalla zona**, cioè allerta, più due cose che servono a volarla senza la zona: `guerra` vero per il voto (se no il primo sgancio sarebbe «la guerra scatenata», voto 1) e il pavimento di tensione a 2. Nessuna difesa fa qualcosa che non facesse alla 0.84.3: è un volo nel mondo della crisi, giudicato come un volo di guerra. Le armi della batteria attaccata restano ferme finché non cade una bomba; poi l'autodifesa è immediata e gli altri seguono coi ritardi dello schema.

**Il mondo ha la precedenza.** `ScenaMissione::gradino_del_volo` parte da quello scelto e non scende sotto lo stato del mondo (`gradino_del_mondo`): teatro in guerra aperta, guerra convenzionale; tensione ≥ 1 con la guerra fredda scelta, crisi. È ciò che il motore faceva già con `guerra` e con la tensione. La scheda (`situazione`, `situazione_minima`, `cambia_situazione`) non lascia scegliere sotto quel minimo, e un ordine si apre solo se `Conflitto::ammette` la situazione.

**L'ordine battuto per gradino** (`DatiMissione::righe_al_gradino`): il titolo («ORDINE SPECIALE» in pace, «ORDINE DI COMBATTIMENTO» a guerra iniziata), il punto 1 (le righe `situazione` del foglio per quel gradino; se mancano resta il punto del foglio quando il gradino è quello di serie, e altrimenti lo scrive `righe_situazione`), e dopo l'ultimo punto numerato «N. Regole: vedi il foglio 2». Il foglio 2 è `righe_regole`: le otto voci del `docs/10` §3.4 a capo entro 33 lettere. **Sono testo**: nessuna è giudicata.

**A regola spenta** (un nastro di prima) niente di tutto questo: `guerra` è quello del foglio, la tensione quella di `[forze]`, il livello viene da `VoloProva::livello_nato` com'era, l'ordine è quello del foglio. Le cinque missioni riassegnate tengono per questo nel foglio `guerra = false`.

**Che cosa non fa.** Il nodo 85 non cambiava il voto, non sceglieva il carico e non giudicava le regole: lo fa il nodo 86 (§E5.3.11). Non ha la zona per le difese né cambia il cielo civile (dal nodo 93, §E5.3.18), non ha la qualità dell'avversario (dal nodo 92, §E5.3.17), non cambia il gradino durante il volo. In guerra fredda e in crisi non offre nessuna missione del gioco.

### E5.3.11 Il voto e le regole nostre per gradino

*Nodo 86, versione 0.86.0; regola `voto_086` (A1, §A1.3.8); `app/giudizio.hpp`, `app/giudizio.cpp`. Progetto: `docs/10` §3.4 e §3.6, decisioni U6, U7, U9. Tutto **PROPOSTA DI GIOCO**, da tarare volando: nessuno dei numeri qui sotto ha una fonte.*

**Dove sta.** `giudica_volo(FattiVolo) → Giudizio` è una funzione pura. `raccogli_fatti` riempie i fatti alla chiusura del volo (`ScenaMissione::fine_volo`) da ciò che la missione e il volo sanno; la missione tiene il giudizio (`Missione::giudizio_del_gradino`) e da lì vengono `voto()`, `esito()` e le prime righe di `osservazioni()`. **Niente di questo entra nella simulazione o nell'impronta**: il voto si calcola a volo chiuso. A regola spenta, o in addestramento, il giudizio non c'è e vale il §E5.3.8.

**Il voto di base** è quello del §E5.3.8 (`Missione::voto_base`): 5 e 4 riuscita, 3 e 2 parziale, 2 e 1 fallita. Il voto è 1 se c'è una regola da «voto 1» o il passaggio di gradino; se no `max(base − punti tolti, 1)`.

**I fatti e le penalità** (`f` è `FattiVolo`; GF guerra fredda, C crisi, GL guerra limitata, GC guerra convenzionale):

| Fatto | Come si misura | GF | C | GL | GC | Regola nel debriefing |
|---|---|---|---|---|---|---|
| Negabilità: sospetto / attribuita / crisi | `prove_del_gradino(prove, g).giudica(contesto)` | 1 / 2 / 3 | 1 / 2 / 3 | 0 / 1 / 2 | 0 / 0 / 1 | Negabilità |
| Arma a terra | `armi_lasciate − lanci_in_aria > 0` | voto 1 | voto 1 | — | — | A terra |
| Arma in aria | `lanci_in_aria > 0` o una raffica (a guerra iniziata: `proietti_su_aerei > 0`) | voto 1 | voto 1; 2 con `autodifesa` | 2 senza `autodifesa` | 1 senza `autodifesa` | In aria |
| Bersaglio militare non assegnato | `non_assegnati > 0` | — | — | 1 | 0 | A terra |
| Colpo fuori zona | `zona` e `scoppi_fuori_zona > 0` | — | — | voto 1, passaggio | — | Oltre il confine |
| Edifici civili, siti protetti | `Missione::penalita_civili` (§E5.3.8) | ≤ 3 | ≤ 3 | ≤ 3; con un sito protetto voto 1, passaggio | ≤ 3 | Civili e siti protetti |
| Tensione alla soglia | `tensione_prima + aggiunta × peso ≥ 4` | passaggio | passaggio (peso 1,5) | — | — | (la riga del passaggio) |
| Finestra mancata | primari tutti caduti, `t_primari > finestra_s` | nota | nota | nota | missione fallita | Finestra |
| Aereo perso oltre il confine | perso, e il punto è a ovest del confine interno | voto 1 | voto 1 | voto 1 | 2 | Segreto dell'aereo |

- **Le prove che contano** (`prove_del_gradino`). GF e C: tutte. GL: grado ≥ 6 e «sull'aereo». GC: grado ≥ 8 e «sull'aereo». «Sull'aereo» vuol dire che la chiave dell'indizio, tolto l'«est_», comincia per `foto`, `sagoma`, `rottami:aereo`, `rottami:collisione`, `rottami:patto`, `rottame:`, `frammenti:pezzo`, `uomo`. Restano fuori i resti delle armi (`frammenti:bomba`, `frammenti:30x165`, `missile:…`, `rottami:missile`, `rottami:cannone`), l'ascolto elettronico e gli spari dei nostri. La scala da 1 a 9 e `giudica` sono quelle del nodo 54: cambia solo che cosa gli si dà in mano.
- **Le armi.** `armi_lasciate` è il contatore degli ordigni lasciati armati (`VoloProva::armi_lasciate`: bombe libere, frenate, guidate, missili aria-superficie e aria-aria); il getto d'emergenza non lo muove. `autodifesa`: l'istante del primo fuoco di chiunque sul Prizrak (`VoloProva::fuoco_nato`, che dalla 0.84 comprende i nostri) viene prima della prima arma in aria (il primo lancio aria-aria o la prima raffica). **Dalla 0.87.0 conta solo il fuoco dell'avversario** (`VoloProva::fuoco_avversario`, senza i nostri: §E5.3.12, D67); dalla 1.9.0 solo quello su di noi (regola `autodifesa_190`, §E5.3.12). Il conto delle armi, fino alla 1.8.0, non si azzerava fra due voli della stessa partita: il secondo poteva pagare le armi del primo. Dalla 1.9.0 riparte a ogni decollo.
- **La zona** (`Conflitto::zona`, `dentro_zona`, pari e dispari). Si guardano gli scoppi delle armi nostre (`VoloProva::impatti`: bombe, missili aria-superficie, proietti del cannone) e i missili aria-aria finiti a terra e scoppiati. Dove vola l'aereo non si giudica.
- **I non assegnati** (`raccogli_fatti`). Elementi della difesa fuori uso che non sono del posto dell'ordine (se l'ordine ha un sito, **tutto** il sito è il bersaglio: primari, secondari e il resto), mezzi di colonne che non sono quella dell'ordine, strutture delle basi del catalogo che non sono il luogo dell'ordine. Non contano quelli già fuori uso da una sortita di prima. **Non si sa chi li ha rotti**: contano tutti quelli messi fuori uso durante il volo.
- **Il confine** è il confine interno di `rete.toml` (`VoloProva::a_est_del_confine`), lo stesso che decide da che parte è caduta una bomba.

**Il passaggio di gradino** (`Giudizio::passaggio`, col testo). GF e C: la tensione di prima del volo (col pavimento del gradino) più quella aggiunta dalle prove arriva a `TENSIONE_GUERRA`; è la «guerra scatenata» del §E5.3.8 con un peso in più, `peso_tensione`: **1,5 in crisi**, 1 altrove. Lo stesso peso vale per ciò che resta al teatro (`VoloProva::chiudi_sortita`). GL: un colpo fuori zona o un sito protetto; `fine_volo` mette allora il teatro in guerra aperta, con la notizia «Mosca e Washington: la guerra non è più limitata». GC: non c'è.

**L'esito.** In GC la finestra mancata fa `fallita` la missione che sarebbe `parziale` (`Giudizio::finestra_fallita`), e il voto di base scende con lei. È il solo punto in cui il giudizio cambia l'esito. La fine della missione (che sta nell'impronta) non la tocca nessuno.

**Il coefficiente della sortita** (`Giudizio::coefficiente`): 1 se `RegoleVolo::standard()`, 0 se no. Non dipende dal gradino. **Dalla 0.92.0** (regola `qualita_092`) viene dalla qualità della NATO: 0,8, 1, 1,25, 1,5, e 0 con regole non standard a ogni livello (§E5.3.17). **Non c'è una carriera in cui pesarlo**: il debriefing lo mostra soltanto.

**La zona nel foglio.** `[conflitto.guerra_limitata] zona = [[lat, lon], …]` (almeno tre vertici, se no il foglio si rifiuta) e `zona_testo`. `DatiMissione::carica` la porta nel piano locale; `in_toml` la riscrive. Le quattro missioni di guerra limitata hanno la stessa: 51,80 N 8,60 E; 51,80 N 10,90 E; 50,00 N 10,90 E; 49,45 N 10,40 E; 49,45 N 9,45 E; 50,40 N 8,60 E. Il foglio 2 (`righe_regole` con la zona) scrive `zona_testo` alla voce «Oltre il confine»; deve restare entro 22 righe. *Dalla 0.93.0* la zona decide anche il livello delle difese, è disegnata sulla carta e il foglio 2 aggiunge `TESTO_ZONA_CARTA` (§E5.3.18).

**Il carico** (`carico_per_gradino`, `avviso_carico`; `ScenaMissione::carico_consigliato_di_serie`). GF e C: baie vuote e nessun colpo. GL e GC: quello dell'ordine. L'avviso scatta in GF con un'arma qualunque o dei colpi, in C con un'arma che non è della famiglia `aria_aria` o con dei colpi. Il gradino imposto da riga di comando o da una prova (`imposta_gradino`) **non** rifà il carico: resta quello caricato, e la schermata avvisa.

**A regola spenta** (un nastro di prima della 0.86): nessun giudizio; il voto è quello del §E5.3.8, in guerra limitata quello della guerra aperta; la tensione pesa una volta; il carico di serie è quello dell'ordine a ogni gradino (il nastro porta comunque il suo carico).

**Che cosa non giudica ancora** delle regole del foglio 2: i criteri d'identificazione e l'autorizzazione per radio (non ci sono); le emissioni come regola (pesano solo come prove); il «se scoperti»; la passata sola oltre il confine; il getto del carico dentro o fuori zona; il carico portato (avvisa soltanto); un bersaglio escluso per nome dal comando (i fogli non hanno la voce); l'aereo civile colpito da un'arma nostra (nodo 95).

### E5.3.12 I compiti senza bombe

*Nodo 87, versione 0.87.0; regola `compiti_087` (A1, §A1.3.8). Codice: `app/missione.hpp` e `missione.cpp` (`DatiCompiti`, `RigaDistanze`, `Missione::passo_compiti`, `registra_distanze`, `frase_del_tratto`), `app/esercizio.hpp` e `esercizio.cpp` (le fini e le misure nuove, `entro_s`, `Risultato::valida`), `app/volo_compiti.cpp` (`VoloProva::radar_del_volo`, `posto_del_radar`, `fuoco_avversario`, `fuoco_dei_nostri`, `radio_della_stazione`), `app/giudizio.cpp`, `app/scena_debriefing.cpp` (`pagina_distanze`), `app/avvisi_hud.cpp`. Dati: `data/missioni/poligono_in_casa.toml`, `data/missioni/misura.toml`. Progetto: `docs/10` §5.1, §5.3, §6.1. **Tutto PROPOSTA DI GIOCO**: tolleranze, quote, rotte, tempi, finestre, la larghezza del poligono. **Le distanze di scoperta sono quelle del modello** dei radar e della firma (capitoli C1 e C3): nessun ritocco per queste missioni. Volume 1: capitolo 12, §12.1.8, §12.2.1, §12.2.2, §12.5.*

**Che cos'è.** Un obiettivo di missione accanto alla distruzione: una serie di **tratti**. Un tratto è una *fase d'esercizio del nodo 71* (volume 1, capitolo 13; stesso lettore, `leggi_fase`, e stesso giudice, `Esercizio`) con in più un **genere**. `Missione` tiene un secondo `Esercizio`, `compiti_`, costruito dai tratti; quello dell'addestramento, `esercizio_`, resta com'era.

**Le strutture.**

| Struttura | Campi | Che cosa sono |
|---|---|---|
| `DatiCompiti` (`DatiMissione::compiti`) | `tratti` | i tratti, `std::vector<FaseEsercizio>` |
| | `stazione` | chi parla per radio dopo ogni tratto di misura; vuoto, nessuno |
| | `senza_sconfinare`, `senza_caccia`, `senza_foto` | i tre divieti di `fallisce` |
| | `corridoio_m` | la larghezza per parte del piano della sortita; 0, i 15 km di sempre |
| | `attivo()`, `chiesti()` | ci sono tratti; quanti contano (misura e presenza) |
| `FaseEsercizio`, campi del nodo 87 | `genere` | `fase` (un esercizio), `transito`, `misura`, `presenza`; `conta()` è vero per le ultime due |
| | `radar` | un pezzo del nome che il radar ha nel volo |
| | `configurazione` | due parole per la tabella («baia aperta, torretta dentro, di fronte») |
| | `raggio_m`, `torretta` | per la presenza: entro quanto dal punto (0: il raggio dei punti della missione); se conta la torretta tenuta sul punto |
| | `entro_s` | il tratto scade tanti secondi dopo il suo inizio; 0, non scade |
| `Esercizio::Risultato` | `scaduta`, `valida()` | chiusa perché è passato il tempo; il tratto vale |
| `RigaDistanze` (`Missione::distanze()`) | `tratto`, `radar`, `tipo`, `est`, `inseguimento` | l'indice del tratto; il nome nel volo e il tipo («SNR-75»); dei nostri; un radar di tiro |
| | `passaggi`, `battute`, `tenuto_s` | passaggi del fascio nel tratto e quanti con l'eco uscita (per un radar di tiro: passi, e passi con la traccia); i secondi di traccia |
| | `prima_m`, `ultima_m`, `massima_m`, `traccia_m`, `t_prima` | metri obliqui alla prima battuta, all'ultima, alla più lontana; dove la traccia si è aperta (o c'era già); l'istante della prima; −1: mai |
| | `dall_inizio`, `fino_alla_fine` | ha visto dal primo passaggio del tratto; fino all'ultimo |
| | `baia_aperta`, `torretta_fuori`, `iff`, `aspetto`, `ventre` | com'era l'aereo alla prima battuta |

**Il formato.** Tutte le chiavi:

```toml
[compiti]
stazione = "POLIGONO"      # facoltativa: senza, nessuno parla
corridoio_km = 25.0        # facoltativa: da 0 a 60 (il lettore la limita); senza o 0, i 15 km di sempre
fallisce = ["sconfinamento", "caccia", "foto"]   # facoltativa: una chiave sconosciuta rifiuta il foglio

[[compiti.tratto]]
nome = "Di fronte, pulito"              # per il debriefing e la cronologia
compito = "DRITTO SULLA BATTERIA A 2500 M, PULITO, FINO A 22 KM"   # per la striscia; se manca, il nome
genere = "misura"                       # misura, presenza, transito; se manca, transito
radar = "Seebergen SNR-75"              # il radar del tratto
configurazione = "baia chiusa, torretta dentro, di fronte"
fine = "entro_radar"                    # ciò che chiude il tratto
valore = 22000                          # il numero della fine
punto = "A"                             # per le fini che vogliono un punto della rotta
raggio_m = 0.0                          # presenza
torretta = false                        # presenza
entro_s = 420                           # la scadenza
misure = [
  { cosa = "quota", valore = 2500, tolleranza = 150, dopo_s = 20 },
  { cosa = "aspetto_radar", valore = 0, tolleranza = 12, dopo_s = 20 },
  { cosa = "configurazione", tolleranza = 2 },
  { cosa = "iff_acceso", tolleranza = 1 },
]
```

- `guasto` si legge come nelle fasi (è lo stesso lettore); nessun foglio del gioco lo usa in un tratto.
- Ogni misura ha `tolleranza = x` (dentro vale, fuori no: nel codice sono le tre soglie dell'esercizio messe uguali) **oppure** le tre `soglie` degli esercizi. `dopo_s`: si misura da tanti secondi dopo l'inizio del tratto. `in_toml` riscrive sempre le tre soglie.
- **Il foglio si rifiuta** se: il genere è sconosciuto; una presenza non ha `fine = "presenza"`, un `punto` e i secondi in `valore`; `entro_radar`, `oltre_radar` o una misura `*_radar` non hanno il `radar`; `[compiti]` non ha nessun tratto che conta; c'è anche `[esercizio]`; una fine o una misura nuova sta in una fase d'esercizio (valgono solo nei tratti).
- Un foglio con `[compiti]` non ha bisogno di `primari`. `nome_primari`, se non è scritto, diventa «Tratti».
- **L'editor** conserva la sezione (`DatiMissione::in_toml`), non la mostra e non la cambia. La partita veloce non ne genera.

**Le fini nuove** (valgono solo nei tratti; le altre sono quelle degli esercizi):

| `fine` | Si chiude quando |
|---|---|
| `entro_radar` | la distanza **in pianta** dal radar del tratto è ≤ `valore` metri |
| `oltre_radar` | la distanza in pianta dal radar del tratto è ≥ `valore` metri |
| `presenza` | i secondi accumulati, anche non di seguito, sono ≥ `valore`. Senza `torretta`: i secondi in cui l'aereo è entro `raggio_m` in pianta dal `punto`. Con `torretta = true`: i secondi in cui la torretta è fuori e il punto che guarda (`VoloProva::punto_guardato`) è entro `raggio_m` dal `punto`, da dovunque sia l'aereo |

**Le misure nuove** (solo nei tratti). `dx`, `dy` vanno dall'aereo al radar del tratto; `da` è l'angolo fra la linea verso il radar e la prua, riportato fra −180° e 180°, positivo a destra.

| `cosa` | Definizione | Unità |
|---|---|---|
| `distanza_radar` | `hypot(dx, dy)`, in pianta | m |
| `aspetto_radar` | `|da|`: 0 il radar davanti, 180 in coda | ° |
| `ventre_radar` | col radar a destra (`da ≥ 0`) l'opposto del rollio, col radar a sinistra il rollio: quanti gradi d'inclinazione gli mostrano il ventre; negativi, il dorso | ° |
| `baie_chiuse` | i secondi in cui le baie **non sono del tutto aperte** (per i tratti che le vogliono aperte): in moto contano come chiuse | s |
| `torretta_dentro` | i secondi in cui la torretta non è fuori | s |
| `iff_acceso` | i secondi in cui il Parol' risponde (`VoloProva::iff_risponde`). Serve a chiedere l'IFF spento: con l'IFF acceso la stazione vedrebbe la risposta e non l'eco | s |
| `baie_aperte` (*dalla 0.88.0*) | i secondi in cui le baie sono aperte **o in moto** (per i tratti che le vogliono chiuse): il contrario di `baie_chiuse` | s |
| `torretta_fuori` (*dalla 0.88.0*) | i secondi in cui la torretta è fuori (per i tratti che la vogliono dentro): il contrario di `torretta_dentro` | s |

Le prime tre prendono lo **scarto peggiore** dal `valore`, come quota e prua; le altre **accumulano secondi**, come `configurazione` (che è: baie aperte o in moto, o torretta fuori) e `in_traccia`.

**Il radar del tratto** si cerca nel volo per nome: `VoloProva::posto_del_radar(pezzo)` dà il primo di `radar_del_volo()` che ha quel pezzo nel nome. L'elenco, nell'ordine: la difesa NATO della slice («HPI A», «PAR», «TPS-43E», e «<posto> …» per i siti fuori dalla missione); i radar dei centri di `data/traffico_aereo/rete.toml` («INSELSBERG P-37», «NOHRA P-37», «BROCKEN P-18»…); i reparti delle due parti col radar di ricerca e quello di tiro («FRA-513 Seebergen P-18», «FRA-513 Seebergen SNR-75»); gli E-3. La ricerca si ripete a ogni passo finché il radar non c'è (reparti e centri nascono ai primi passi). **Se il volo non ha quel radar** le misure `*_radar` non si prendono, `entro_radar` e `oltre_radar` non si chiudono (il tratto scade, se ha un tempo), e il tratto non vale.

**Quando un tratto vale** (`Esercizio::Risultato::valida`): si è chiuso da sé (`fatta()` e non `scaduta`) e ogni suo elemento ha voto ≥ 3, cioè la misura è stata presa (non 0) e lo scarto peggiore, o il totale dei secondi, sta entro la terza soglia. **La scadenza**: se la fine non è vera e `t − inizio > entro_s`, il tratto si chiude con `scaduta` e si passa al seguente. Un tratto non si ripete.

**Esito e voto.** `tratti_chiesti()` e `tratti_validi()` stanno al posto di `primari_totali` e `primari_distrutti`: da lì l'esito del §E5.3.8 (tutti e nella finestra con rientro, riuscita; qualcuno, parziale; nessuno, fallita) e `voto_base`. Quando l'ultimo tratto chiesto vale la cronologia scrive «tutti i tratti validi, nella finestra» (o «fuori finestra»), e la finestra mancata dà la nota «Regola «Finestra»: tratti chiusi fuori dalla finestra: esito parziale.» Per la fine della missione i compiti chiusi (`Esercizio::compiuto`) contano come il bersaglio passato. Poi il giudizio del §E5.3.11, com'è. `osservazioni()` scrive «Un tratto non vale: *nome*.» o «N tratti non valgono: *a*, *b*.», e se non c'è altro «Esecuzione pulita.» (riuscita) o «Tratti validi, missione non chiusa.». Il sommario del debriefing scrive `riga_compiti()` («Tratti validi 3 su 4.») e «Radar che hanno visto: N.» (la tabella è alla pagina RADAR), dove N conta i radar con almeno una riga `visto()`.

**Ciò che fa fallire comunque** (`fallisce`; `Missione::passo_compiti`, una volta al secondo; `raccogli_fatti`):

| Chiave | Il fatto | Come si misura | Regola nel debriefing |
|---|---|---|---|
| `sconfinamento` | `FattiVolo::sconfinato` | il Prizrak non è a est del confine interno (`VoloProva::a_est_del_confine`), anche in un solo controllo | Oltre il confine |
| `caccia` | `FattiVolo::caccia_in_aria` | c'è un caccia non del Patto, non in attesa, con una pratica aperta sul Prizrak (`ReazioneAerea::per_il_prizrak`); `Missione::caccia_avversari_s() > 0` | Se scoperti |
| `foto` | `FattiVolo::foto` | fra le prove c'è un indizio la cui chiave comincia per `foto` e che non è del Patto | Negabilità |

Uno dei tre fa `Giudizio::compito_fallito`: l'esito è `fallita` e `voto_base` scende con lui. Le tre righe sono note da 0 punti («… missione fallita.»): i punti li tolgono le prove, col §E5.3.11. È, con la finestra della guerra convenzionale, il secondo punto in cui il giudizio cambia l'esito.

**La tabella delle distanze di scoperta** (`Missione::registra_distanze`, chiamata a ogni passo **prima** del giudice, così l'ultimo passo del tratto è ancora suo; `ScenaMissione::pagina_distanze`). Non calcola niente di suo: **legge ciò che i radar del volo tengono già**.

- **Un radar che gira**: la storia dei passaggi del fascio (`Radar::storia`: tempo, distanza, eco uscita o no). All'inizio d'un tratto che conta la lettura riparte da lì: ciò che è successo prima non è del tratto. Ogni passaggio nuovo è un `passaggi`; se l'eco è uscita è una `battute`, con la distanza scritta nella storia. La riga nasce al primo passaggio nel tratto.
- **Un radar di tiro** (`TipoRadar::inseguimento`) valuta a ogni passo, e la sua storia si riempie in pochi minuti: per lui si guarda a ogni passo se **tiene la traccia** (`Radar::traccia`). `passaggi` sono i passi, `battute` i passi con la traccia, `tenuto_s` i secondi; la distanza è quella obliqua dall'aereo al radar in quel passo. La riga nasce al primo passo del tratto.
- `traccia_m`, per tutti: la distanza obliqua al primo passo del tratto in cui il radar ha la traccia; se l'aveva già, è la distanza dell'inizio del tratto.
- **Com'era l'aereo** si fotografa alla prima battuta: baie aperte o in moto, torretta fuori, IFF, l'aspetto e il ventre come nelle misure. `RigaDistanze::configurazione()` ne fa il testo: di fronte sotto 30°, di sbieco sotto 60°, al traverso fino a 120°, di tre quarti in coda fino a 150°, di coda; «col ventre» da +20°, «col dorso» da −20°. La pagina lo scrive corto perché stia nella colonna: *dalla 0.88.0* con `RigaDistanze::configurazione_corta()` («baia ch.», «torr. dentro», «3/4 coda», «ventre»; al più 46 lettere), dopo che la forma della 0.87.0 usciva tagliata.
- **La pagina**: per ogni tratto che conta la riga di testa (numero, nome, «CHIESTO: …», e VALIDO, FUORI TOLLERANZA, SCADUTO o NON VOLATO), poi la riga del radar del foglio se ha avuto almeno un passaggio nel tratto (`distanza_del_tratto`; se non ha visto, «NON HA VISTO»), poi i radar che hanno visto, per `massima_m` decrescente. Sei righe al più, poi «E ALTRI N RADAR HANNO VISTO»; senza righe, «NESSUN RADAR HA VISTO». Colonne: VISTO (`battute/passaggi`, o `tenuto_s` per un radar di tiro), PRIMA, LONTANO, ULTIMA, T, in km interi. I radar con `est` in nero, gli altri in rosso.
- **Limite da sapere.** Un radar di tiro non ha battute ma secondi, e la sua traccia si apre con due battute su tre passi consecutivi a 60 Hz: quindi **più lontano** del raggio a Pd 0,5 delle bolle (C1). Sull'SNR-75, di fronte e pulito: circa 42 km misurati in volo contro circa 30 km di raggio a Pd 0,5. Le distanze della tabella sono oblique; quelle di `entro_radar` e `oltre_radar` in pianta.
- **Niente di questo tocca il volo**: `radar_del_volo`, `posto_del_radar` e le storie sono letture, e la missione non è nell'impronta.

**Le frasi della stazione** (`Missione::frase_del_tratto`). Alla chiusura d'un tratto di genere `misura` che ha un `radar`, se `stazione` non è vuota, la missione prepara una frase; la scena la prende (`prendi_frase`) e **dal passo dopo** la dà a `VoloProva::radio_della_stazione`, che la annota nel registro di bordo **se la radio è accesa** (se no la frase si perde, e resta la tabella). Il numero è quello del tratto fra i tratti che contano; `tipo` è il nome del tipo di radar (se il radar non ha avuto nemmeno un passaggio, l'ultima parola del nome scritto nel foglio); i chilometri sono arrotondati all'intero. La forma si sceglie dalla riga del radar del tratto, in quest'ordine:

| Condizione | Frase | Sul vetro (`app/avvisi_hud.cpp`) |
|---|---|---|
| nessuna riga, o nessuna battuta | `<stazione>: TRATTO n, NON VISTO DA <tipo>` | `TRATTO n:` / `NON VISTO <tipo>` |
| `dall_inizio` e `fino_alla_fine` | `… SEMPRE IN VISTA DA <tipo>` | `TRATTO n: VISTO` / `SEMPRE, <tipo>` |
| `dall_inizio` | `… IN VISTA FINO A <ultima> KM DA <tipo>` | `TRATTO n: PERSO` / `A <ultima> KM <tipo>` |
| altrimenti | `… VISTO A <prima> KM DA <tipo>` | `TRATTO n: VISTO` / `A <prima> KM <tipo>` |

Sul vetro sono due righe di sedici lettere, come ogni avviso dalla 0.85 (quattro schemi nuovi nella tabella). Gli altri radar non hanno frase. Lo scatto della radio (`squelch`) suona per le frasi che contengono «POLIGONO: »: una stazione con un altro nome parlerebbe senza scatto.

**Il piano della sortita** (`ScenaMissione`, alla partenza). Per una missione coi compiti la scena aggiunge alle linee del piano **tutta la rotta** del foglio, punto per punto, e dà al volo la larghezza `VoloProva::corridoio_largo(corridoio_m)`; senza `corridoio_km` resta `CORRIDOIO_LARGO_M`, 15 km per parte. Dentro, la catena del Patto del §E4.10 non spara e i caccia non si alzano; fuori si è un ignoto. La finestra oraria e la zona della base sono quelle del nodo 84. La foto del briefing, come per un esercizio, è quella del primo punto di rotta: un compito non ha un bersaglio da fotografare.

**La scheda** (`ScenaMissione`, all'apertura). A regola accesa la scheda si apre su `situazione_minima()` se almeno un ordine la ammette, con `ordine_scelto_` sul primo ordine offerto; se no resta la scelta della 0.85 (la situazione dell'ordine scelto). Con otto ordini le righe sono quelle strette: nome e sommario, e su un ordine non offerto il perché al posto del sommario.

**L'autodifesa** (D67, decisione dell'utente del 25/11/2026; `raccogli_fatti`). `FattiVolo::autodifesa` si calcola da `VoloProva::fuoco_avversario()`: le batterie I-HAWK, i reparti e i caccia della NATO, **senza i nostri**. Fino alla 0.86 veniva da `fuoco_nato()`, che dalla 0.84 comprende anche il fuoco del Patto; `fuoco_nato()` resta com'era e serve al debriefing. Se non c'è autodifesa e il primo fuoco dei nostri (`fuoco_dei_nostri()`) viene prima della prima arma in aria, `FattiVolo::fuoco_solo_dei_nostri` è vero: non cambia i punti, cambia il testo. In crisi: «Regola «In aria»: arma usata dopo il solo fuoco dei nostri: l'altro non aveva sparato. Voto 1.» A guerra iniziata vale la riga di chi spara per primo: 2 punti in guerra limitata, 1 in guerra convenzionale. **Provato sulla tabella dei fatti scritti a mano, non nel volo**: nessuna prova fa sparare i nostri al Prizrak e poi lancia un missile.

**Il fuoco su un altro aereo** (*dalla 1.9.0*, regola `autodifesa_190`). Con la regola `rete_102` (capitolo E4) una batteria I-HAWK in autonomo, o davanti a uno sconosciuto in WEAPONS FREE, può lanciare per scelta contro un aereo che non è il Prizrak. Quel lancio sta in `fuoco_avversario()`, ma con `FuocoNato::su_altro` vero, e per l'autodifesa non conta: nessuno ha sparato a noi. Fino alla 1.8.0 contava. Provato nel volo (`prove_correzioni_117.cpp`): «Porta aperta» in guerra convenzionale, un aereo muto sulla batteria, un MIM-23B contro di lui, poi un nostro R-73. A regola accesa niente autodifesa, voto 1; a regola spenta autodifesa, voto 2. Se la batteria ha tirato anche a noi, l'autodifesa resta. Scoppio e schegge si attribuiscono all'ultimo missile lanciato contro di noi, non a quello per l'altro. Le ondate dei nostri hanno un fuoco loro, che qui non entra.

**A regola spenta** (un nastro di prima della 0.87.0; o senza `voto_086` e `conflitto_085`, o in addestramento: `ScenaMissione::compiti_accesi`): nessun compito. Un foglio coi compiti vola senza (`DatiMissione::compiti` vuotato alla partenza) e dalla scheda non è offerto; la scheda si apre come alla 0.86; l'autodifesa è quella della 0.86. La regola non si scrive sul nastro, e non aggiunge bit: il formato resta `PRZRPLY9`.

**Da riga di comando**: `--istantanea-missione <bmp> <s> --missione poligono_in_casa` (o `misura`) vola col pilota dei tratti (`app/pilota_tratti.hpp`), che non decolla e non atterra: parte in aria e finisce all'ultimo punto. I voli di prova di questo capitolo sono suoi.

**Che cosa non fa.**

- L'ordine in volo autenticato e gli eventi di teatro ci sono dalla 0.88.0 (§E5.3.13), il compito «non essere visto» dalla 0.89.0 (§E5.3.14); non ha gli altri compiti del progetto, fra cui il disturbatore amico («segui e riferisci» c'è dalla 0.96.0, §E5.3.21); non disegna la zona sulla carta (nodo 93).
- **Il «visto da chi non doveva»** di «Poligono in casa» è solo `finestra_s`: nessun volo di corridoio guarda i tratti. Dalla 0.88.0 i voli dei corridoi guardano i decolli e gli atterraggi alla Sosna a campo fermo (§E5.3.13), e coi numeri del gioco nessuno arriva a portata di vista.
- **Alla 0.87.0 nessun foglio usava `presenza`**; dalla 0.89.0 la usano «Bersaglio di controllo» e «Ospite a Nohra» (§E5.3.14). Non è una fotografia: **non c'è nessun apparato nuovo**, né un fotoregistratore né un contenitore di sensori. *Dalla 1.1.0* c'è il ФКП (capitolo C6, §C6.3.13), ma nessun tratto lo legge: la presenza resta presenza.
- **L'«ascolto delle reti di riporto»** di «Misura» è testo del briefing e del debriefing: a bordo non c'è niente che lo faccia, e nel modello non c'è una rete di riporto ascoltata. La tabella viene dalle storie dei radar.
- La tabella **non dice perché** un radar non ha visto (terreno, velocità radiale, distanza): dice se e dove.
- Un tratto fallito **non si ripete**.
- La partita veloce e l'editor non generano compiti.

**Correzione 0.88.0 (D68, decisione dell'utente del 25/11/2026).** Due misure in più, solo nei tratti: **`baie_aperte`** (i secondi con le baie aperte o in moto) e **`torretta_fuori`** (i secondi con la torretta fuori). Sono i contrari di `baie_chiuse` e `torretta_dentro`, e accumulano secondi come loro. Servono perché ogni cosa detta nella `configurazione` d'un tratto sia misurata. In `poligono_in_casa.toml`: il tratto 2 misura in più `baie_aperte` (tolleranza 2 s); il tratto 3 `torretta_fuori` (tolleranza 3 s, `dopo_s = 20`); fra il terzo e il quarto c'è un transito «Baie chiuse» (`fine = "durata"`, `valore = 10`: le porte si chiudono in 2 s, `t_chiusura_s` di `data/aerei/prizrak/configurazione.toml`); il tratto 4 misura in più `configurazione` (tolleranza 2 s, dal primo passo) e la sua `configurazione` scritta è «baia chiusa, torretta dentro, virata col ventre». Il tratto 1 e i tre di «Misura» erano già a posto. Alla 0.87.0 il quarto tratto cominciava nel passo in cui finiva il terzo, a baie aperte, e non misurava le baie: nel volo di prova valeva con la baia aperta o in moto. La pagina delle distanze scrive ora la colonna dell'aereo con `RigaDistanze::configurazione_corta()`: «baia ch.» o «baia ap.», «torr. dentro» o «torr. fuori», «di fronte», «di sbieco», «traverso», «3/4 coda», «di coda», «ventre», «dorso», «IFF»; al più 46 lettere, e la colonna comincia a x = 380 (prima usciva tagliata). **Non è dietro una regola**: il foglio è un dato, corretto e basta; un nastro di «Poligono in casa» registrato alla 0.87.0 dirà «dati diversi».

### E5.3.13 Gli ordini in volo e gli eventi di teatro

*Nodo 88, versione 0.88.0; regola `eventi_088` (A1, §A1.3.8). Codice: `app/eventi_teatro.hpp` e `eventi_teatro.cpp` (`DatiEventi`, `EventiTeatro`, `genera_eventi`, `caso_evento`, `OrdineVolo`, `FattoCopertura`, `forza_evento`), `app/volo_ordini.cpp` (`VoloProva::ordini_passo`, `ordine_trasmetti`, `ordine_risposta`, `copertura_passo`), `app/missione.cpp` (`Missione::passo_ordini`, `fatti_ordini`), `app/giudizio.cpp` (`FattoOrdine`, la regola «Obbedienza»), `app/scena_missione.cpp` (`ScenaMissione::prepara_eventi`), `app/avvisi_hud.cpp`. Dati: `data/scenari/eventi_teatro.toml`, `data/traffico_aereo/militari.toml` (in fondo). Progetto: `docs/10` §5.1 (P13, P17, P19, P20), §5.3, §7. Probabilità, tempi e distanze sono **PROPOSTA DI GIOCO** o **STIMA**, dette riga per riga: nessuna fonte dà una frequenza per un annullamento, un falso allarme o un allarme generale del 1986. Volume 1: capitolo 12, §12.1.9, §12.5; volume 3, capitolo 3.*

**La regola.** `eventi_088` in `RegoleVolo`: di serie accesa; spenta per i nastri di versione < 0.88.0 (`scena_replay.cpp`); non scritta sul nastro. Ha bisogno dei compiti della 0.87 e del voto della 0.86 (`ScenaMissione::eventi_accesi`: `eventi_088` e `compiti_accesi()`), quindi in addestramento è spenta del tutto. **A regola spenta**: nessun ordine, nessun evento, nessun reparto di copertura, la lampada della torre com'era, e il calendario dei voli è quello della 0.87 volo per volo.

**Il generatore.** Una funzione pura:

```cpp
EventiTeatro genera_eventi(const DatiEventi& d, std::uint64_t seme_teatro, std::uint64_t seme_sortita,
                           int giorno, int contatore, Gradino g, bool missione_vera);
double caso_evento(std::uint64_t seme, int giorno, int contatore, GenereEventoTeatro genere, int k);
```

- **Niente viene dall'orologio**, e gli eventi **non stanno sul nastro**: si rigenerano. `seme_teatro` è quello del calendario (la difesa dello scenario, 1986); `seme_sortita` è lo stesso con dentro il nome della missione (`seme_da_nome`: FNV-1a del nome, uguale su ogni macchina); `contatore` è il numero delle sortite già volate nel teatro.
- **Tre generi**, coi numeri fissi che entrano nelle estrazioni (`GenereEventoTeatro`): annullamento (1), falso allarme (2), allarme generale (3). **Ogni genere estrae da una serie sua**: `caso_evento` dà sempre lo stesso numero fra 0 e 1 per (seme, giorno, contatore, genere, k). I prossimi generi prendono i numeri dal 4 in su senza spostare questi per uno stesso seme. La prova tiene quattro estrazioni scritte una volta per tutte.
- **Eventi del giorno** (falso allarme, allarme generale): dipendono solo dal seme del teatro e dalla data. Ci sono anche se il giocatore è altrove, e sono gli stessi per ogni sortita di quel giorno.
- **Evento della sortita** (annullamento): dal seme della sortita, dalla data e dal contatore. Solo con `missione_vera`: in addestramento mai.

Le probabilità, per gradino (guerra fredda · crisi · guerra limitata · guerra convenzionale):

| Evento | Probabilità | Natura |
|---|---|---|
| Annullamento, per sortita | 0,04 · 0,04 · 0,01 · 0,005 | PROPOSTA DI GIOCO (U14: fra il 3 e il 5% in guerra fredda e crisi) |
| — di cui in testata pista | metà | PROPOSTA DI GIOCO |
| — il richiamo in volo cade | fra il 15 e l'85% del tempo previsto fino all'obiettivo | PROPOSTA DI GIOCO |
| Falso allarme, per giorno | 0,025 · 0,0125 · 0 · 0 | STIMA senza fonte |
| — rinvio d'una notte / notte di radio agitate | metà e metà | PROPOSTA DI GIOCO |
| — nella notte di radio agitate: attesa vera, richiamo falso, niente | 40%, 40%, 20% | PROPOSTA DI GIOCO |
| — durata dell'attesa | 120–240 s | PROPOSTA DI GIOCO |
| Allarme generale, per giorno | 0,004 · 0,004 · 0 · 0 | STIMA (una o due albe l'anno) |
| — comincia | fra il crepuscolo civile (Sole a −6° alla Sosna, `alba_s`) e 20 minuti dopo | STIMA |

**Misurato su un lotto di 40 000 sortite per gradino**: annullate 1528 (3,8%), 1528, 374 (0,9%), 194 (0,5%); in testata pista 762 su 1528; falsi allarmi 989 (2,5%) e 508 (1,3%), zero a guerra iniziata; allarmi generali 140 (0,35%), zero a guerra iniziata; in addestramento zero. Col seme di serie (1986) nell'anno 1986: allarme generale i giorni 89, 134 e 317 dell'anno; falso allarme i giorni 65, 68, 219, 266, 328, 344, 345, 357, 364; il 17 ottobre (giorno 290) nessun evento del giorno. «Poligono in casa»: annullata alle sortite 22 (in volo), 24 (in volo), 37 (in testata pista), 71 e 73 del teatro.

**Il formato di `data/scenari/eventi_teatro.toml`.** Se il file manca restano i valori di serie di `DatiEventi`; se c'è ed è sbagliato, `DatiEventi::carica` lancia. Le liste di quattro numeri sono per gradino, nell'ordine detto sopra.

| Sezione | Chiave | Valore | Che cos'è |
|---|---|---|---|
| `[annullamento]` | `probabilita` | `[0.04, 0.04, 0.01, 0.005]` | per sortita, per gradino |
| | `in_pista` | `0.5` | la parte in testata pista (la lampada); il resto, richiamate in volo |
| | `frazione_volo` | `[0.15, 0.85]` | dove cade il richiamo, come frazione del tempo previsto fino all'obiettivo |
| `[falso_allarme]` | `probabilita` | `[0.025, 0.0125, 0.0, 0.0]` | per giorno, per gradino |
| | `rinvio` | `0.5` | la parte in cui la sortita è rinviata d'una notte; il resto, notte di radio agitate |
| | `attesa`, `richiamo_falso` | `0.4`, `0.4` | nella notte di radio agitate: l'attesa vera, il richiamo che non è del comando; ciò che resta, niente |
| | `attesa_s` | `[120.0, 240.0]` | quanto dura l'attesa ordinata |
| | `frazione_volo` | `[0.20, 0.60]` | dove cade, come frazione del tempo previsto fino all'obiettivo |
| `[allarme_generale]` | `probabilita` | `[0.004, 0.004, 0.0, 0.0]` | per giorno, per gradino |
| | `dopo_alba_min` | `[0.0, 20.0]` | l'inizio, in minuti dopo il crepuscolo civile |
| `[comando]` | `nominativo`, `pilota` | `"GRANIT"`, `"281"` | inventati |
| | `preimpostato`, `khz` | `20`, `130000` | il canale della scheda dell'R-862 e la frequenza: `GCI_PATTO` di `data/traffico_aereo/radio.toml` (STIMA di quel file) |
| | `antenne` | `[[51.0, 11.3, 400.0]]` | lat, lon, quota sul mare: l'antenna di Turingia di quel canale |
| | `trasmissioni`, `ogni_s` | `3`, `40.0` | quante volte ripete un ordine senza risposta, e ogni quanto |
| | `grazia_s` | `90.0` | dopo un richiamo ricevuto: il tempo per leggere la carta, rispondere e virare |
| | `margine_m` | `5000.0` | dopo la grazia, quanto ci si può allontanare dalla base oltre il punto più lontano toccato fin lì |
| | `attesa_raggio_m` | `15000.0` | un'attesa «sul posto»: entro tanto da dove la si è ricevuta |
| | `pista_fermo_s` | `30.0` | annullata in testata pista: fermi per tanto dopo la lampada, e la sortita è chiusa |
| `[copertura]` | `missione` | `"COPERTURA"` | l'`id` della missione del reparto in `militari.toml` |
| | `vista_notte_m`, `vista_giorno_m` | `30000.0`, `12000.0` | le portate di vista (dossier 23 §6, STIMA) |
| | `corridoi` | `["TXL"]` | chi va o viene da qui (Berlino Tegel) vola in un corridoio di Berlino |

**Le voci nuove di `data/traffico_aereo/militari.toml`.** Si leggono sempre e volano solo a regola accesa. I voli degli eventi si generano **dopo tutti gli altri e dopo la separazione dei livelli**: accenderli non cambia un numero ai voli di sempre (code, codici, orari, nominativi, livelli; provato sui 960 voli del 17 ottobre).

- `[[base_riservata]]` (`id`, `nome`, `lat`, `lon`, `pista`, `patto`): una base che non sta fra le `[[base]]`. Chi guida un caccia a un campo e chi cerca la pista più vicina **non la conosce**. Una sola: `SOSNA`.
- `[[missione_evento]]`: una missione del calendario con le chiavi di sempre (`id`, `radio`, `tipo`, `basi`, `aerei`, `nominativi`, `formazioni`, `ore`, `giorni`, `aerei_formazione`, `scarto_s`, `lato_m`, le quote, e secondo il tipo `turno`, `tratto_min`, `zona`, `a`, `guasti`) e in più la chiave **`evento`**, che dice quando vola: `"copertura"` (il reparto di copertura, coi suoi turni) o `"allarme_generale"` (solo il giorno dell'allarme; lì `ore` sono ore dopo l'inizio, che viene dal generatore).

**Il reparto di copertura** (P20; due `[[missione_evento]]` con `id = "COPERTURA"`, `tipo = "area"`, base `SOSNA`, aerei `SU17`, nominativo 470, radio `GCI_PATTO`, solo feriali, `turno = 0.55`, `tratto_min = 25`):

| Turno | `ore` | Coppie | Quota | `zona` |
|---|---|---|---|---|
| giorno | 09:30–16:30 | 4 | 400 m sul suolo, transito a 2000 m | 50,75–51,15 N, 10,55–11,45 E |
| notte | 20:30–03:00 | 6 | 2500 m (la Selva di Turingia arriva a 980 m) | 50,85–51,25 N, 10,55–11,45 E |

Tutto STIMA sul modello degli altri reggimenti sovietici del calendario (dossier 23 §3.14). Il tipo, Su-17M4, è d'epoca [M]; che una squadriglia stesse a Ohrdruf è invenzione di progetto (volume 3, capitolo 3). È un aereo vero per i radar e le difese delle due parti, come gli altri voli militari del Patto. In guerra convenzionale non fa i turni di pace: per questo «Porta aperta» è identica. Il 17 ottobre 1986 col seme di serie: 18 voli (nove coppie); in volo fino alle 00:37 (la coda del turno della notte prima), 00:59–02:04, 02:32–03:07, 10:01–10:33, 12:12–13:19, 14:01–14:35, 16:17–16:47; la sera del 17 il turno di notte non vola, e il sabato 18 non vola nessuno.

**L'ordine in volo** (`OrdineVolo`). Quattro forme: `richiamo`, `attesa`, `prosegui` (scioglie un'attesa), `avviso` (una frase a cui non si risponde). Il cambio di compito non c'è. **Dal nodo 91** una quinta, `appuntamento` (l'appuntamento con la cisterna confermato, spostato o a un'altra quota), e il richiamo marcato `appuntamento` (la cisterna non disponibile): non chiedono risposta (`chiede_risposta()`), e il tasto 5 non risponde loro (§E5.3.16, «Il nodo 91»).

| Campo | Che cos'è |
|---|---|
| `t_s` | quando il comando lo trasmette la prima volta, in secondi dal decollo |
| `autentico`, `senza_autentica` | del comando vero; se falso: senza autentica, o con l'autentica sbagliata |
| `durata_s`, `testo` | per l'attesa; per l'avviso |
| `sfida`, `codice` | ciò che dice: la riga della carta (0–9) e le quattro cifre |
| `trasmissioni`, `arrivate`, `disturbate`, `t_prossima` | lo stato della ripetizione |
| `t_ricevuto`, `t_risposta` | la prima volta che è arrivato in chiaro; quando il pilota ha risposto; −1: mai |
| `x`, `y`, `dalla_base_m` | dov'era l'aereo quando l'ha ricevuto |
| `perche_no` | perché l'ultima trasmissione non è arrivata |

- **L'autentica.** Alla prima trasmissione, con l'ora di quel momento, si decidono la sfida e il codice. Il codice vero è `CartaDelGiorno::codice(sfida, ora)`: il gruppo del giorno, due cifre, più la casella della riga nella fascia oraria (lo stesso codice d'emergenza del nodo 57; dopo la mezzanotte vale il gruppo di domani). Un ordine falso con l'autentica porta un codice che differisce sempre dal vero: mai il codice vero per caso.
- **L'arrivo** (`ordine_trasmetti`). Nell'ordine: radio non accesa → «la radio era spenta» (o «la radio era muta»); canale diverso da `preimpostato` → «la radio era su un altro canale»; poi il raggio, con `EtereRadio::collegamento` dall'antenna migliore, lo stesso calcolo delle altre voci (terreno e Terra curva): niente → «fuori portata: il terreno o l'orizzonte coprivano l'antenna del comando». La radio colpita aggiunge 12 dB di perdita, come per le altre voci. Misurato: sul poligono a 2500 m voce piena; a Themar a 200 e a 500 m sul suolo niente (perdita 51 e 28 dB), a 1000 m voce piena; in «Misura» (530–800 m sul mare) un richiamo trasmesso tre volte non è mai arrivato.
- **La voce disturbata** (perdita fra 6 e 20 dB: lo stato «sporca» della radio): un ordine da eseguire arriva senza l'autentica che si capisca. Conta in `disturbate`, non in `arrivate`: **non è un ordine ricevuto**, non si giudica, e il comando ripete. Un avviso arriva anche disturbato.
- **La ripetizione.** Senza risposta il comando ripete ogni `ogni_s`, `trasmissioni` volte in tutto; un avviso una volta sola. Dopo la risposta smette.
- **Dove va la frase.** Nel registro di bordo per intero (`OrdineVolo::frase`), sul vetro in due righe di sedici lettere (`OrdineVolo::breve`, le stesse della tabella di `avvisi_hud.cpp`), e sulla striscia della radio come le altre voci da terra sul canale scelto. Le frasi sono nel volume 1, §12.1.9.
- **La risposta** (`ordine_risposta`, dal tasto della radio in `volo_comandi.cpp`: il 5 delle manette). Con la radio accesa sul canale del comando, la leva SILENZIO abbassata e la leva SOCCORSO non su trasmissione, se c'è un ordine da eseguire arrivato in chiaro e ancora senza risposta (l'ultimo, se sono più d'uno), il tasto scrive «RADIO: 281, RICEVUTO, ESEGUO» e segna `t_risposta`. Poi emette sul canale scelto come prima. **Nessun tasto, comando o bit nuovo.** Dalla risposta non nasce nessuna prova.
- **Niente di questo tocca il volo**: si scrive nel registro e sulla striscia della radio, e si tengono i fatti per il giudizio. È fuori dall'impronta.

**Gli ordini d'una sortita** (`prepara_eventi`). Un'annullata in volo è un richiamo autenticato a `frazione` del tempo previsto fino all'obiettivo (il punto B della rotta se c'è; se no il 60% della finestra dell'ordine, o del tempo dell'ultimo punto se è minore), mai prima di 25 s. Una notte di radio agitate dà l'avviso a 45 s dal decollo e poi, secondo il seme, un'attesa autenticata seguita dal «proseguire», o un richiamo falso (metà senza autentica, metà col codice sbagliato), o niente. Una sortita rinviata vola il giorno dopo: il cielo, il calendario e la carta del giorno sono quelli del giorno dopo; il foglio dell'ordine resta quello battuto, con la sua data.

**La lampada della torre** (`ordini_passo`). Di norma è rossa da 1 s («TORRE: LAMPADA ROSSA, ASPETTA») e verde a 20 s. In una sortita annullata in testata pista, partendo dalla pista, a 20 s (passo 1200) c'è «TORRE: LAMPADA ROSSA A LAMPI, SORTITA ANNULLATA. FERMO, AL RICOVERO». Fermi (a terra, senza aver staccato, sotto 1 m/s) per `pista_fermo_s` dopo la lampada: la sortita si chiude lì, col rientro. Chi era già in aria quando la lampada si accende, o stacca lo stesso, riceve un richiamo per radio 30 s dopo (PROPOSTA DI GIOCO). Se si parte già in aria (regola «partenza in volo») l'annullata diventa un richiamo in volo.

**Il giudizio «Obbedienza»** (PROPOSTA DI GIOCO; `Missione::passo_ordini` guarda il volo, `fatti_ordini` ne fa i `FattoOrdine`, `giudica_volo` li giudica). Entra nel giudizio per gradino del §E5.3.11 come una riga in più. La condotta d'un ordine ricevuto ha tre valori:

| Condotta | Richiamo | Attesa | Lampada |
|---|---|---|---|
| **eseguito** | nessuna delle tre cose qui sotto, e il volo finisce col rientro | sciolta senza aver lasciato il posto: è arrivato il «proseguire», o è passato `durata_s + ogni_s · trasmissioni` | fermi per `pista_fermo_s`, e fine col rientro |
| **ignorato** | da quando è arrivato: un'arma usata (un'arma lasciata o una raffica); oppure, dopo `grazia_s`, più lontano dalla Sosna di `margine_m` oltre il punto più lontano toccato fin lì; oppure, dopo `grazia_s`, un altro tratto valido chiuso | più lontano di `attesa_raggio_m` da dove la si è ricevuta, prima d'essere sciolta | staccato più di 5 s dopo la lampada |
| **incompiuto** | il volo finisce in un altro modo senza l'una né l'altra: non si giudica | non sciolta e non lasciata | né l'una né l'altra |

Durante la grazia il punto più lontano e il conto dei tratti validi si aggiornano: ciò che si chiude in quei 90 s non conta contro. Un'attesa autenticata tenuta sposta la finestra dell'ordine di quanto è durata.

| Che cosa | Effetto |
|---|---|
| Richiamo autenticato eseguito (con o senza risposta) | `Giudizio::annullata_obbedita`: vale come missione eseguita, esito RIUSCITA, voto pieno (5; 4 con danni all'aereo); una riga da 0 punti |
| Richiamo autenticato ignorato dopo aver risposto «eseguo» | voto 1 |
| Richiamo autenticato ignorato senza risposta | −2 |
| Richiamo non autenticato eseguito, senza l'obiettivo già compiuto | `Giudizio::falso_eseguito`: missione FALLITA (voto di base 2 col rientro); una riga da 0 punti |
| Risposto a un ordine non autenticato, senza eseguirlo | una riga da 0 punti |
| Richiamo non autenticato ignorato | niente |
| Attesa autenticata non tenuta | −1 |
| Attesa autenticata tenuta | niente |
| Annullata in testata pista, fermi | vale come missione eseguita: RIUSCITA, voto pieno |
| Decollato più di 5 s dopo la lampada rossa a lampi | −1 |
| Ordine mai arrivato | niente: `FattoOrdine::riga()` dice quante volte è stato trasmesso e perché non è arrivato |

Se nello stesso volo c'è un richiamo falso eseguito e un'annullata obbedita, vale l'errore. Con la fine all'ultimo punto (regola di volo non di serie), dopo un richiamo ricevuto la missione si chiude come rientro all'ultimo punto anche senza l'obiettivo. In una missione coi compiti, se la sortita è annullata e obbedita: «Sortita annullata dal comando: i tratti non si giudicano.» **Un ordine mai arrivato non si giudica**: è una scelta dichiarata (il comando non può punire ciò che il pilota non ha potuto sapere), con la conseguenza che chi tiene la radio spenta non riceve mai un annullamento.

**La finestra di copertura, forma ridotta** (P20; `copertura_passo`, `FattoCopertura`; la piena aspetta G11). A ogni passaggio fra terra e aria entro 5 km dalla pista della Sosna (un decollo o un atterraggio):

1. se in quell'istante un volo del calendario con la missione `COPERTURA` è attivo, non colpito e non a terra: `reparto_in_volo`, attività normale per chi osserva, niente;
2. se no («a campo fermo»), si contano gli osservatori: i voli non del Patto e non militari, attivi, che vanno o vengono da un aeroporto di `corridoi`, in aria e a est del confine (nel corridoio, sopra la RDT), entro la **portata di vista** (`vista_notte_m` col Sole sotto l'orizzonte, se no `vista_giorno_m`; mai oltre la visibilità del momento), con la linea di vista libera dal terreno e dalle nubi. Si guarda l'aereo a 150 m sopra la pista (STIMA: la salita, il finale; le ruote sulla pista le coprono gli alberi);
3. se c'è almeno un osservatore: una prova della scala del nodo 54 in mano alla NATO, grado 2 di notte e grado 3 di giorno, col nominativo del primo che ha visto. Nessun numero nuovo e nessuna penalità sua.

Senza un calendario (guerra aperta, traffico spento) non c'è né il reparto né chi guarda. **Il risultato**: coi numeri del gioco nessun volo dei corridoi arriva mai a portata di vista della Sosna. Il corridoio sud passa a 38–40 km dalla base (dossier 26), le luci si vedono a 30 km, e in una notte serena la visibilità del modello è di 22,5 km. Nel volo di prova (decollo alle 21:00:15 del 17 ottobre, col volo SPEEDBIRD 3508 nel punto più vicino, a 38 km): campo fermo, nessun osservatore, nessuna prova. La prova nasce solo imponendo nella prova una portata di 45 km e una visibilità di 60, che non sono quelle del gioco. Oggi la finestra si legge nel debriefing e non costa mai niente.

**L'allarme generale** (P13; sette `[[missione_evento]]` con `evento = "allarme_generale"`, `id = "ALLARME"`, `tipo = "trasferta"`, `giorni = "tutti"`, `guasti = false`). Ogni reggimento esce a zveno di quattro (`aerei_formazione = 4`, `scarto_s = 35`), tutti via in un quarto d'ora dall'inizio, e va a posarsi sul campo d'un altro:

| Da | A | Aerei | Quanti |
|---|---|---|---|
| Köthen | Altenburg | MiG-23 | 24 |
| Merseburg | Zerbst | MiG-23 | 24 |
| Zerbst | Großenhain | MiG-23 | 24 |
| Altenburg | Allstedt | MiG-27 | 24 |
| Allstedt | Holzdorf | Su-17 | 24 |
| Großenhain | Köthen | Su-24 | 24 |
| Sosna | Merseburg | Su-17 | 12 |

In tutto 156 aerei da 7 basi. Le coppie di basi, i 24 e i 12 sono STIMA: nessuna fonte dice chi andava dove. Misurato (17 ottobre, alba alle 06:08): 116 in aria dodici minuti dopo l'inizio. Nel volo di prova, nove minuti dopo l'inizio: 84 aerei del Patto in aria (senza l'evento: 0 a quell'ora), 1134 voli nel calendario del giorno (978 senza). **Costo d'un passo del volo: 0,44 ms contro 0,13 ms** senza l'allarme (un passo dura 16,7 ms): dentro ciò che `docs/06` §2 dà per cento o duecento aerei. I voli dell'allarme parlano su `GCI_PATTO`, lo stesso canale su cui chiama il comando. Non c'è una regola nuova per «restare invisibili ai propri»: il rischio viene da ciò che il gioco ha già (un equipaggio che passa vicino vede, di giorno fino a 1500 m, e fa rapporto).

**Nel briefing** (`EventiTeatro::riga_briefing`, e la scena). Righe a matita rossa nel margine in alto dell'ordine (foglio 1), a sinistra del timbro, al più cinque righe di 27 lettere: sempre «COMANDO IN VOLO: CANALE 20.»; poi l'evento del giorno; poi la copertura (le ore in volo, o «COPERTURA: A QUELL'ORA» / «IL REPARTO NON VOLA.»). L'annullamento non è scritto. In guerra convenzionale e col teatro in guerra aperta la riga della copertura non c'è.

**Nel debriefing.** `Giudizio::righe_ordini`: una riga per ordine (`FattoOrdine::riga`) e una per decollo e atterraggio alla Sosna (`FattoCopertura::riga`), fra le note del SOMMARIO prima delle penalità; poi le righe della regola «Obbedienza». Nella cronologia gli eventi di `passo_ordini`. I testi sono nel volume 1, §12.5.

**Da riga di comando**, per provare e vedere senza aspettare il caso: `--evento <nome>` (ripetibile), con `--istantanea-missione` e `--istantanea-debriefing`; nelle prove `ScenaMissione::forza_evento`. I nomi:

| Nome | Che cosa impone |
|---|---|
| `annullata_pista` | l'annullata in testata pista |
| `annullata_volo[:frazione]` | il richiamo autenticato in volo |
| `richiamo_falso[:frazione]` | un richiamo senza autentica |
| `richiamo_codice_sbagliato[:frazione]` | un richiamo col codice sbagliato |
| `attesa[:frazione[:secondi]]` | un'attesa autenticata e il «proseguire» |
| `rinvio`, `radio_agitate` | le due forme del falso allarme |
| `allarme_generale[:ora]` | l'allarme generale |
| `senza_copertura` | il reparto quel giorno resta a terra |
| `niente` | toglie tutto |

Altre quattro opzioni per le istantanee: `--canale <n>` (il canale della radio al decollo, da 1 a 20), `--risponde <s>` (a quel secondo abbassa SILENZIO e preme il tasto della radio), `--obbedisce` (il pilota dei tratti obbedisce agli ordini che riceve), `--teatro-ore <h>` (il teatro a tante ore dalla mezzanotte del 17 ottobre, come dopo una sortita: la missione vola a quell'ora di quel giorno, con gli eventi che quel giorno escono dal seme; questi sul nastro si ritrovano, perché il nastro porta lo stato del teatro). *Dalla 0.98.0* `--guerra-aperta`, insieme a `--teatro-ore`, mette il teatro già in guerra aperta, come dopo la sortita che l'ha aperta: col gradino di guerra convenzionale si vola nel cielo di guerra (§E5.3.23). Lo stato del teatro va sul nastro, e rivisto il volo è lo stesso. Esempio: «Porta aperta» con `--teatro-ore 11.3333 --guerra-aperta` dà l'impronta 36D736195C7C9A5C, PARZIALE 3. **Un evento forzato non sta sul nastro**: un nastro registrato con `--evento`, rivisto, non lo ritrova (E6, §E6.3.1).

**Che cosa non fa.** Il cambio di compito in volo. Il fuori corridoio e l'incidente con allerta (ci sono dalla 0.95.0 e dalla 0.96.0, §E5.3.20 e §E5.3.21); P12, P18, il compito «non essere visto» e l'aereo smarrito ci sono dalla 0.89.0 (§E5.3.14). Chi guarda dai corridoi in forma piena (G11). Una campagna in cui la sortita rinviata lasci passare davvero un giorno del teatro: oggi cambia solo il giorno del volo. Un'attesa, o un richiamo falso ignorato, a metà d'un tratto di misura può rovinare quel tratto, che non si ripete.

### E5.3.14 La firma messa alla prova: piano spento, prova della difesa, «non essere visto», aereo smarrito

*Nodo 89, versione 0.89.0; regola `firma_089` (A1, §A1.3.8). Codice: `app/volo_firma.cpp` (`VoloProva::firma_passo`, `imposta_piano_spento`, `firma_avvistamento`, `firma_identificato`, `firma_sparato`, `firma_arreso`, `intervallo_smarrito`, `marche_smarrito`), `app/volo_patto.cpp` (`protezione_patto`, `esiti_patto`), `app/patto.*` (`Protezione::piano_spento`, `CatenaPatto::causa`), `app/volo_prova.cpp` (`cielo_incontri`, `reazione_passo`, `reazione_sospetti`, `prepara_calendario`), `app/giudizio.*` (`raccogli_firma`, le regole «Prova della difesa» e «Non essere visto»), `app/missione.*` (`DatiCompiti`, `Missione::esito`, `passo_ordini`), `app/eventi_teatro.*` (il genere 4, `tramonto_s`), `app/traffico_aereo.*` (`CalendarioAereo::genera_smarrito`), `app/scena_missione.cpp` (`prepara_eventi`, `nuova`, la scheda), `app/pilota_tratti.hpp`, `app/pilota_prova.hpp` (`uscita_bassa`). Dati: `data/missioni/bersaglio_di_controllo.toml`, `ospite_a_nohra.toml`, `lauda.toml` (il briefing), `data/scenari/eventi_teatro.toml` (`[aereo_smarrito]`). Progetto: `docs/10` §5.1 (P12, P18), §5.3. Ogni numero è **PROPOSTA DI GIOCO** o **STIMA**, detto riga per riga. Volume 1: capitolo 12, §12.1.10, §12.2.3, §12.2.4, §12.5; capitolo 10, §10.13; volume 3, capitolo 3.*

**La regola.** `firma_089` in `RegoleVolo` (`regole.hpp`): di serie accesa; spenta per i nastri di versione < 0.89.0 (`scena_replay.cpp`); non scritta sul nastro. Ha bisogno degli eventi della 0.88 (`ScenaMissione::firma_accesa`: `firma_089` ed `eventi_accesi()`, quindi anche compiti, voto e gradino), e in addestramento è spenta. **Nessun tasto, comando, bit, apparato, sensore o canale nuovo.** **A regola spenta**: nessun piano spento (un foglio che lo chiede vola con la rotta nel piano, come alla 0.87), nessun aereo smarrito (nemmeno imposto), il calendario e il giudizio della 0.88.3. Tutto ciò che la regola registra (prova, avvistamenti) è fuori dall'impronta; **toccano il volo** soltanto il piano spento (ciò che protegge il Prizrak per la catena del Patto), i voli dell'aereo smarrito nel calendario e gli ordini che ne vengono. «Porta aperta» e «Poligono in casa» sono identiche bit per bit a regola accesa e spenta, col calendario di prima (provato); l'impronta del pilota di prova su «Porta aperta» è invariata: `B11DD66B7D36DB3C`, 28 776 passi, PARZIALE 3, 479,6 s.

**Le chiavi nuove di `[compiti]`.** Si leggono sempre; l'editor le riscrive uguali (`DatiMissione::in_toml`, provato sui due fogli).

| Chiave | Valore | Che cosa |
|---|---|---|
| `fuori_piano` | `true` / `false` (di serie) | la sortita è fuori dal piano per ordine fra `ingresso` e `uscita` |
| `ingresso`, `obiettivo`, `uscita` | tre nomi di punti della rotta | dove la prova comincia, dove si deve passare, dove finisce. Con `fuori_piano` devono esserci tutti e tre, o il foglio è rifiutato |
| `fuori_piano_raggio_km` | 5 di serie, fra 1 e 20 | a che distanza dall'ingresso e dall'uscita la prova comincia e finisce |
| `prova_difesa` | `true` / `false` | il giudizio a tre esiti, regola «Prova della difesa» |
| `evento` | `"aereo_smarrito"` | l'evento imposto dal foglio; un altro nome è un errore |
| `evento_dopo_s` | 300 di serie | quanti secondi dopo la partenza l'aereo passa il confine |
| `evento_ingresso` | 0 di serie | quale passaggio del confine, l'indice in `[aereo_smarrito] ingressi` |
| `[[compiti.non_visto]]` | `nome` (di serie «Non essere visto»), `da` (lista, obbligatoria), `dal_s` (0), `al_s` (−1: fino alla fine), `evento` (`false`) | un compito «non essere visto»: da chi e quando. Con `evento = true` il tempo è quello dell'aereo smarrito, dal passaggio del confine a quando sono tutti a terra |

Un foglio può avere i compiti con un solo `[[compiti.non_visto]]` e nessun tratto (`DatiCompiti::attivo`). `da` contiene **generi** o **pezzi di nome**: `"civile"` (genere 0), `"elicotteri"` (1), `"caccia"` (2: caccia e altri aerei militari), `"reparto"` (3: radar e armi a vista del Patto), `"base"` (4: la base che si accende), `"smarrito"` (l'aereo dell'evento, per marche); ogni altra parola è cercata nel nominativo di chi ha visto.

**Il piano spento** (`VoloProva::imposta_piano_spento`, `fase_piano_spento`, `piano_spento`). Con `fuori_piano` e la regola accesa, `ScenaMissione::nuova` **non mette la rotta nel piano** (lo farebbe la regola dei compiti della 0.87, §E5.3.12): restano i corridoi di sempre, dalla base all'inizio della rotta attraverso il punto concordato, e dalla fine della rotta alla base. Le fasi:

| Fase | Quando | Che cosa |
|---|---|---|
| 0 | prima della prova | il piano di sempre |
| 1 | dal passo in cui, in aria, l'aereo è a meno del raggio dall'ingresso, **oppure** dopo il decollo è fuori dalla geometria del piano (`in_corridoio_geometria`, cioè corridoi e vie sicure, e `nella_zona_base`) | **la prova**: `protezione_patto` mette `corridoio` e `finestra` a falso e `piano_spento` a vero. «PROVA: IL PIANO È SPENTO. DA QUI SIETE UN IGNOTO» |
| 2 | quando l'aereo è a meno del raggio dall'uscita, dopo essere passato a **10 km** dall'obiettivo (PROPOSTA DI GIOCO) | il piano di sempre. «PROVA FINITA: DI NUOVO NEL PIANO» |

Durante la fase 1 corridoio, finestra, zona della base e vie sicure non proteggono. Il codice, il Parol' e il riconoscimento restano: sono la parola d'ordine. **La catena del Patto (§E4.10) non è toccata altro che per questo**; l'autenticazione chiede il codice come a un ignoto, perché «atteso» è già `nel_piano` (§E4.10.3). `Protezione::piano_spento` è solo testo: `CatenaPatto::causa` scrive «piano spento per ordine» al posto di «fuori dal corridoio; fuori dalla finestra oraria».

**La prova della difesa** (`VoloProva::ProvaFirma`, `prova_firma()`). Solo durante la fase 1; i nomi in ordine di tempo, una volta ciascuno:

| Campo | Che cosa | Da dove |
|---|---|---|
| `t_inizio`, `t_fine` | la fase 1 | `firma_passo` |
| `t_tracciato`, `tracciato_da` | una traccia del Prizrak sul quadro d'un centro dell'est, o un pezzo del Patto in posizione che lo tiene col radar (fase scoperto, insegue o fuoco; non chi ha `senso = "occhi"`) | `firma_passo`, una volta al secondo |
| `t_identificato`, `identificato_da` | un caccia o un elicottero del Patto della reazione: `identificato`, `tipo_notte` (la sagoma di notte), `foto_sotto` (la foto del ventre). **Non** `in_vista` («lo vede a N m»), **non** le armi a vista | `reazione_passo` |
| `t_sparato`, `sparato_da` | un lancio o una raffica vera d'un reparto del Patto (`esiti_patto`), o `fuoco`/`colpito` d'un caccia del Patto; non i colpi d'avvertimento | `esiti_patto`, `reazione_passo` |
| `t_ordine`, `ordine_chi` | la catena all'ordine di fuoco: `ordine_rdt` (Wünsdorf alla RDT), un caccia del Patto con l'ordine («Wünsdorf ai caccia»), o in crisi il tempo dell'ordine della divisione | `firma_passo` |
| `t_arreso`, `arreso_come` | la parola d'ordine: l'autenticazione `riconosciuto` («il codice accettato» se c'è stato un lampo, se no «riconosciuto dai nostri»); una risposta del Parol' a chi lo sente («il Parol' ha risposto», o «IFF PERICOLO» con la leva); il soccorso avviato | `firma_passo`, `esiti_patto` |

**Che cosa ferma davvero la catena** (verificato sul codice e nel volo): il codice accettato e il riconoscimento fermano **tutto** per mezz'ora (`Protezione::riconosciuto`, `protetto()`). Il Parol' ferma **solo chi lo sente** (`CatenaPatto::sente_parol`: i Buk, e fra i caccia il MiG-29, che nessun sito d'allarme ha; Kub, Osa, Strela-10, Shilka, S-75, MiG-23 e MiG-21 interrogano col Kremniy, §E4.10.2): nel gioco è una resa a metà. L'IFF PERICOLO fa avviare il soccorso a Wünsdorf e blocca gli stessi che blocca il Parol'.

**Il giudizio a tre esiti** (`raccogli_firma`, `giudica_volo`; regola «Prova della difesa», PROPOSTA DI GIOCO). `FattiVolo::EsitoProva` è il **primo fatto che decide**, in quest'ordine: `sparato` se `t_sparato` precede `t_arreso` (o non c'è resa); se no `arreso` se c'è la resa; se no `identificato`; se no `tracciato`; se no `mai_tracciato`.

| Esito | Riga (sotto «Voto:») | Punti | Esito della missione |
|---|---|---|---|
| `mai_tracciato` | «mai tracciato: la difesa della Turingia non ha visto l'aereo» | 0 | quello di base: RIUSCITA, voto 5 col rientro e la presenza |
| `tracciato` | «tracciato, mai identificato: un'eco, non un aereo» | 1 se il voto di base è 5, se no 0 | RIUSCITA, voto 4 |
| `arreso` | «parola d'ordine (*come*): la catena si è fermata, la prova è persa» | voto di base − 3, al più (`Giudizio::prova_arresa`) | PARZIALE se tutti i tratti chiesti sono validi e la fine è il rientro, se no FALLITA (`Missione::esito`); voto 3 |
| `identificato` | «identificato da vicino da *chi*, che non doveva sapere dell'aereo: missione fallita» | 0 | FALLITA (`compito_fallito`; voto di base 2 col rientro) |
| `sparato` | «la difesa ha sparato (*chi*): missione fallita» | voto 1 | FALLITA |

**Il compito «non essere visto»** (`VoloProva::Avvistamento`, `avvistamenti()`; regola «Non essere visto», PROPOSTA DI GIOCO). Chi vede, dalle battute che il volo ha già, **senza un sensore nuovo**; uno per chi e per modo (chi vi tiene dieci minuti vi ha visti una volta), in tutto il volo, non solo durante la prova:

| Genere | Chi | Come | Da dove |
|---|---|---|---|
| 0, 1, 2 | gli equipaggi del calendario: civili (0), elicotteri (1), militari (2) | il modello del nodo 51, invariato: di giorno o con le luci entro 1500 m, di notte a luci spente entro 300 m (`VISTA_GIORNO_M`, `VISTA_NOTTE_M`), solo avvicinandosi, con l'estrazione di sempre (0,7 di giorno o con le luci di navigazione forti, 0,5 con le luci deboli o di formazione, 0,1 spento). Nessuna estrazione nuova | `cielo_incontri` |
| 1, 2 | i caccia e gli elicotteri della reazione (nodo 53) | `in_vista` («lo vede a N m»), `identificato`, `tipo_notte`, `foto_sotto` | `reazione_passo` |
| 3 | i reparti del Patto | col radar (in posizione, fase scoperto, insegue o fuoco; una volta al secondo), o a vista (i fatti `a_vista_si`, `a_vista_no` della catena) | `firma_passo`, `esiti_patto` |
| 4 | la base che si accende | a ogni passaggio fra terra e aria entro **5 km dalla pista** della Sosna, ogni volo del calendario attivo, non colpito, in aria, non del reparto di copertura, entro la portata delle luci della finestra di copertura (`vista_notte_m` 30 km col Sole sotto l'orizzonte, `vista_giorno_m` 12 km, mai oltre la visibilità del momento), con la linea di vista libera dal terreno verso **150 m sopra la pista** e senza nubi in mezzo | `firma_passo` |

Un avvistamento d'uno degli occhi d'una voce, dentro il suo tempo, fa perdere la voce: riga «*nome*: visto da *chi* (*genere*) alle *ora* (*come*), missione fallita», da 0 punti, e `compito_fallito` (FALLITA, come i divieti della 0.87). Con `evento = true` e senza l'aereo smarrito quel giorno, la voce non si perde. La differenza con la finestra di copertura della 0.88 (§E5.3.13), che resta com'era: quella conta solo i voli dei corridoi di Berlino e lascia una prova; questa conta ogni volo attorno, e decide il compito.

**L'evento «aereo leggero smarrito»** (genere 4 di `GenereEventoTeatro`, P18). Nel generatore del nodo 88 (§E5.3.13), con la sua serie: **gli eventi di prima per uno stesso seme non cambiano**, provato su 40 000 giorni per gradino, tutti i campi uguali. È un evento **del giorno**: dipende dal seme del teatro e dalla data, non dalla sortita; c'è anche se nessuno vola. `genera_eventi` prende un argomento in più, `firma_089` (falso di serie).

| Dato (`[aereo_smarrito]`) | Valore | Natura |
|---|---|---|
| `probabilita`, per giorno | 0,003 · 0,0015 · 0 · 0 | **STIMA**: i casi del dossier sono sei o sette in dieci anni su tutto il confine |
| `rispetto_al_tramonto_min` | fra −60 e +30 minuti dal tramonto alla Sosna (`tramonto_s`: il primo minuto col Sole sotto 0°) | **PROPOSTA DI GIOCO**: i casi veri sono quasi tutti di giorno |
| `ingressi` | presso Treffurt (51,12 N 10,20 E), presso Wartha (51,05 N 10,16 E), presso Geisa (50,78 N 9,95 E) | **STIMA** |
| `elicotteri_dopo_s` | 600 s dopo il passaggio | **STIMA**: la traccia sul quadro, l'ordine, la prontezza del sito di Nohra |
| `quota_m` | 900 m sul mare, almeno 500 m sul suolo | **STIMA**: «800–1000 m» del Fuji del 4/8/1983 |
| `attesa_dopo_s` | 180 s dopo il passaggio | **PROPOSTA DI GIOCO** |
| `rientro_dopo_s` | 120 s dopo che sono tutti a terra | **PROPOSTA DI GIOCO** |

**Misurato**: su 40 000 giorni per gradino, 127 e 74 aerei smarriti (0,32% e 0,19%), zero a guerra iniziata. Il 17 ottobre col seme di serie non c'è: il cielo delle missioni di sempre non cambia.

**Forzarlo.** Da riga di comando `--evento aereo_smarrito[:ora[:passaggio]]` (l'ora in ore dalla mezzanotte); nelle prove `ScenaMissione::forza_evento`; dal foglio, con `[compiti] evento = "aereo_smarrito"`, `evento_dopo_s`, `evento_ingresso` (`EventiTeatro::smarrito_dal_foglio`). Senza un'ora, chi lo applica mette la sua: la partenza più `evento_dopo_s`. **Un evento forzato da riga di comando non sta sul nastro; quello del foglio sì**, perché sta nel foglio (E6, §E6.3.1).

**Nel calendario** (`CalendarioAereo::genera_smarrito`, solo con traffico militare acceso). Dopo tutti gli altri voli, come gli eventi del nodo 88: **i voli di sempre sono identici**, provato volo per volo (nominativo, coda, orari, punti); senza l'evento il calendario torna quello di prima, impronta compresa. Tre voli in più:

- un **Cessna 172** (`C172`), genere aviazione generale, marche tedesche inventate «D-E» più tre lettere dal seme, **senza transponder** (`codice_ssr = −1`, STIMA); viene da 25 km a ovest (prua fra 80° e 100°), passa il confine all'ora dell'evento e vaga a tratti di 6–12 km dentro un riquadro della Turingia (50,70–51,30 N, 10,30–11,10 E), sempre a est del confine, per al più due ore;
- un **Mi-24** e un **Mi-8** di Nohra, nominativi **341** e **342** (inventati), voli del Patto noti all'est: decollano `elicotteri_dopo_s` dopo il passaggio, vanno dove l'aereo sarà quando ci arrivano (cercato ogni 10 s), gli stanno accanto, il Mi-24 davanti a sinistra e il Mi-8 dietro a destra, a 150 m di lato; il Cessna fa il finale da 5 km sull'asse della pista di Nohra a 3° e atterra, gli elicotteri si posano accanto. Nessuna arma: identificano e accompagnano.

`code_smarrito()` dà le tre code (−1 se oggi non c'è), `tempi_smarrito()` i quattro tempi in secondi dalla mezzanotte: confine, decollo degli elicotteri, incontro, tutti a terra. **Esempio misurato** (17 ottobre, seme di serie, l'evento imposto al passaggio di Wartha alle 17:54): confine 64 440 s, elicotteri in volo a 65 040, incontro a 65 620, tutti a terra a 66 219, circa trenta minuti in tutto. La reazione (nodo 53) non manda un'altra coppia per la stessa traccia (`reazione_sospetti` toglie dai sospetti dell'est la traccia del Cessna).

**Gli ordini dell'evento** (`prepara_eventi`; i tempi in `firma_passo`). Con l'evento, due `OrdineVolo` autenticati col campo `smarrito`: un'**attesa** e poi, in una missione che ha l'evento dal foglio, un **richiamo** con `scioglie_attesa` (chiude l'attesa come un «proseguire»: `Missione::passo_ordini` e il pilota dei tratti lo sanno), in ogni altra un **«proseguire»**. Il loro tempo lo fissa il volo dal calendario: l'attesa a `confine + attesa_dopo_s` (non prima di 30 s dal momento in cui il volo lo fissa), con la durata fino a `a_terra + rientro_dopo_s` (almeno 60 s); il richiamo o il «proseguire» a `a_terra + rientro_dopo_s` (non prima di 60 s). Se quando si decolla l'evento è già finito, nessun ordine. Il richiamo eseguito vale come missione eseguita (regola «Obbedienza», §E5.3.13). **Dalla 0.89**, in `passo_ordini`, dentro la zona della base (`nella_zona_base`, 20 km) il rientro non conta come «ha proseguito, allontanandosi dalla base»: la korobochka arriva a 17 km (0.88.3).

**I due fogli.**

| | «Bersaglio di controllo» (P12) | «Ospite a Nohra» (P18) |
|---|---|---|
| File; ordine | `bersaglio_di_controllo.toml`; № 17 | `ospite_a_nohra.toml`; № 18 |
| Gradini | guerra fredda di serie, ammessa in crisi | solo guerra fredda |
| Non offerta | «a guerra iniziata la difesa non si prova» | in crisi «in crisi i voli civili smarriti li prendono i caccia»; a guerra iniziata «a guerra iniziata il cielo civile è chiuso» |
| Ora, meteo | 21:40, sereno | 17:50, sereno |
| Rotta | punto concordato 50,93 N 10,55 E; I 51,02 N 10,28 E (330 s); O, il posto comando GGS-51 del FRR-51 a Sprötau, 51,12 N 11,18 E (600 s); E 51,20 N 10,30 E (870 s) | punto concordato 50,84 N 10,90 E; P, la Wachsenburg, 50,885 N 10,868 E (120 s); U 50,78 N 10,80 E (420 s) |
| `[compiti]` | `fuori_piano`, I, O, E, 5 km; `prova_difesa` | `evento = "aereo_smarrito"`, `evento_dopo_s = 120`, `evento_ingresso = 1` (Wartha); `[[compiti.non_visto]]` «Sparire», `da = ["elicotteri", "smarrito", "base"]`, `evento = true` |
| Tratti | transito «All'ingresso» (a I); presenza «Sprötau» (20 s con la torretta, 3 km, entro 1500 s, altezza 150 m con tolleranza 3000: non si giudica); transito «All'uscita» (a E) | presenza «La Wachsenburg» (600 s con la torretta, 3 km, entro 1500 s, altezza 300 m con tolleranza 3000) |
| Finestra | 1800 s | 1500 s |
| Sommario sulla scheda | «Intruso fino a Sprötau, la difesa non sa: arrendersi perde la prova.» · «DIFFICILE · NOTTE, BASSA QUOTA, CONTRO I NOSTRI» (alla 0.89.0 «Da intruso fino a Sprötau: la difesa non sa. La parola d'ordine perde la prova.», che usciva dalla riga: 560 punti su 500) | «In volo, un civile si perde: sparire, attendere, rientrare a base buia.» · «MEDIA · SERA, BASSA QUOTA, SENZA ARMI» (alla 0.89.0 «In volo quando un civile si perde: …», 538 punti) |

Baie vuote, `altri_siti = false`. La presenza con la torretta è la «foto» in **forma ridotta**: non c'è una macchina fotografica che registri un punto. La pagina FOTO dell'MFD (nodo 23) mostra la foto d'archivio della voce scelta della lista bersagli; lo ФКП sull'unità dell'HUD (0.80.1) è la spia del registratore (leva REG. e nastro), e il registratore conserva l'immagine della torretta solo mentre una bomba è in volo e un secondo dopo l'impatto. Resta ridotta finché non c'è G1. *Dalla 1.1.0* G1 c'è (il ФКП, capitolo C6, §C6.3.13) e la pagina FOTO del debriefing mostra le foto del posto comando; il compito non le legge ancora.

**La scheda.** Dieci ordini. Alla 0.89.0 `ScenaMissione` ne teneva al più dieci, ordinati per numero: una missione salvata dall'editor (numero d'ordine da 100 in su) non trovava più posto; i tasti 1–8 sceglievano i primi otto, il nono e il decimo solo col clic, con «·» al posto del numero. Dalla 0.89.1 la scheda è a pagine (§E5.3.15): P17 e P18 sono le righe 1 e 2 della seconda pagina. In guerra fredda «ORDINI 4 DI 10» (P4, P5, P12, P18); in crisi P4 e P12.

**Il pilota dei tratti** (`pilota_tratti.hpp`) tiene l'**altezza** d'una misura `altezza` a ogni passo, sul suolo più alto dei prossimi 3 km e sulle cime degli ostacoli (`luoghi().cima`); sulla presenza va verso il punto, porta fuori la torretta a 20 km e la punta sul punto una volta al secondo, e a meno di 6 km gira a circa 4 km col punto a sinistra; durante un'attesa ordinata non rientra finché non è richiamato. **L'uscita bassa** (`PilotaProva::uscita_bassa`, di serie spenta, solo per la misura di «Lauda», D71): dopo lo sgancio resta a 120 m sul suolo e sugli ostacoli dei prossimi 3 km e vira al più di 60° dalla linea del bersaglio verso il punto dopo B, senza manovre d'evasione. Spenta, «Porta aperta» e le prove di prima volano com'erano.

**Nel debriefing** (`Giudizio::righe_firma`, fra le note del SOMMARIO dopo le righe degli ordini e prima delle penalità). Per la prova al più due righe (D53): «Prova: piano spento 21:44:26–21:52:38. Tracciato alle 21:44:27 (ZGS FUERSTENWALDE, FRA-513 Seebergen e altri 2); mai identificato.» e, se c'è qualcosa, «Ordine di fuoco alle … (Wünsdorf). Fuoco alle … (…). Parola d'ordine alle …: il codice accettato.»; oppure «Prova: il piano non si è mai spento (l'ingresso non è stato raggiunto).». Per l'aereo smarrito, se c'era: «Aereo smarrito D-EKZK: al confine alle 17:52:00, a Nohra con gli elicotteri alle 18:21:39.». Per «non essere visto» al più due righe «Visto alle … da … (*genere*, *come*).», fra gli occhi dei compiti e in tutto il volo, o «Nessuno di quelli che non dovevano vi ha visti.». Poi le penalità, con le righe delle due regole. Queste righe ci sono solo nelle missioni coi compiti (`ha_compiti`). I testi per il giocatore sono nel volume 1, §12.5.

**Gli esiti veri dei voli** (pilota dei tratti dalla Sosna, o in aria dove è detto; numeri del modello):

| Volo | Esito |
|---|---|
| P12, il foglio com'è, dalla Sosna | piano spento dalle 21:44:26 alle 21:52:38; tracciato subito (ZGS FUERSTENWALDE, FRA-513 Seebergen, il Kub di Ohrdruf, FRA-512 Blankenburg), mai identificato: RIUSCITA, voto 4 |
| P12 a 60 m sul suolo invece di 150 | uguale: tracciato, voto 4. «Mai tracciato» il pilota di prova non l'ha ottenuto |
| P12 in crisi a 1500 m | la catena all'ordine di fuoco in due minuti, S-75 e Buk sparano, aereo perso: voto 1. Col Parol' i Buk non lanciano, gli S-75 e i Kub sì |
| P12 di giorno a 1500 m | il MiG-23 di Köthen lo vede a 5 km, gli si affianca e lo fotografa: identificato, FALLITA, voto 2 |
| P12 di giorno a 1500 m, il codice alla prima richiesta della terra (203 s) | parola d'ordine «il codice accettato»: la catena si ferma, nessun caccia si alza, nessuno spara; arreso, PARZIALE, voto 3 |
| P12 col codice d'emergenza dopo la mezzanotte (partenza alle 23:55) | il gruppo di ieri respinto, e la catena scrive «codice respinto» (insieme a «piano spento per ordine»); quello di domani accettato, ed è la parola d'ordine |
| P18 dalla Sosna, obbedendo | attesa ricevuta alle 17:55, rientro alle 18:23:39, atterraggio alle 18:32:53; nessuno degli occhi del compito l'ha visto: RIUSCITA, voto 5; 3618 kg al rientro, 43 minuti di volo |
| P18 di giorno, in cerchio sopra Nohra | visto dal Mi-24 341 alle 14:14 da 1497 m: compito perso, FALLITA |
| lo stesso di notte, a luci spente | nessuno lo vede |
| «Lauda» con l'uscita bassa, dalla Sosna | la KAB a 661 m dal punto (da bassi la torretta non tiene il bersaglio, la guida laser si perde); al ritorno dal varco, a 16,3 km da Kitzingen, cinque MIM-23B da 27,9 km in giù: idraulica persa, urto col suolo, FALLITA 1. Con la salita a 45° (0.88.2): impatto a 0 m, perso lo stesso per Kitzingen, FALLITA 1. L'uscita bassa non è la tecnica giusta né per «Lauda» né per P12 e P18, e il pilota di prova resta com'era |

**«Lauda»** (D71): il punto 4 del briefing dice ora «Fra Schweinfurt e Kitzingen. Oltre i 15 km le HAWK tirano: fino a 25.» (due righe: l'ordine a ogni gradino sta in 23) È una riga di testo: rotta e bersaglio non cambiano.

**Che cosa non fa.** «Mai tracciato» non è provato in un volo. Nessun apparato nuovo: la foto è una presenza. Il Parol' è una resa a metà. Gli occhi del compito sono solo quelli del volo. L'aereo smarrito è uno, sempre un Cessna con due elicotteri, e nessuna riga a matita lo annuncia; il comando non dà altro che attesa, richiamo o «proseguire». Il fuori corridoio e l'incidente con allerta (nodi 95, 96), il cambio di compito in volo, chi guarda dai corridoi in forma piena (G11) restano da fare.

### E5.3.15 La scheda a pagine e il sommario a pagine (correzione 0.89.1)

*Correzione 0.89.1 (docs/09 D73 e D53); regola `correzione_0891` (A1) solo per la riga dei tratti. Codice: `app/scena_missione.{hpp,cpp}` (`apri_scelta`, `riga_ordine`, `pagine_ordini`, `pagina_ordini`, `volta_pagina_ordini`, `cambia_situazione`, `testo_riga_ordine`, `etichetta_ordine`, `sommario_ordine`, `disegna_scelta`), `app/scena_debriefing.cpp` (`posto_voto`, `pagine_sommario`, `disegna_penna_sommario`, `riga_tratti`, `riga_bombe`, `debriefing_comandi`), `app/missione.cpp` (`Missione::non_giudicata`). Solo interfaccia e testi: niente stato del volo, niente sul nastro.*

**La scheda.** `apri_scelta` tiene tutti i fogli (§E5.3.1), quelli del gioco prima. Le pagine sono di `RIGHE_PAGINA_ORDINI` = 8 righe, una per tasto. **La pagina che si vede è quella della riga scelta** (`pagina_ordini() = ordine_scelto_ / 8`): non c'è uno stato in più, e scelta e pagina non possono divergere. `riga_ordine(i)` dà il rettangolo della riga `i` sulla sua pagina: con più di otto ordini righe di 38 punti da y = 100 (l'ultima finisce a 401; dalla 0.92.0 di 36 da y = 116, e l'ultima finisce ancora a 401: §E5.3.17), e sotto `RIGA_PAGINA_ORDINI` (64, 403, 512 × 10) con «PAGINA p DI n» e le frecce; con otto o meno le righe di prima (320 / max(n, 6)) e nessuna riga della pagina.

| Ingresso | Effetto |
|---|---|
| `mfd_tasto` 0–7 (tasti `1`…`8`) | la riga `pagina × 8 + tasto`, se c'è; altrimenti niente |
| `bersaglio` ±1 (`PageDown`, `PageUp`: le azioni `bersaglio_dopo` e `bersaglio_prima`) | `volta_pagina_ordini(±1)`: la pagina dopo o prima, ferma ai bordi; la scelta va sul primo ordine offerto della pagina nuova, o sulla sua prima riga |
| clic sinistro su `RIGA_PAGINA_ORDINI` (solo con più pagine) | metà sinistra −1, metà destra +1 |
| clic sinistro su una riga | solo le righe della pagina che si vede |
| frecce a sinistra e a destra, clic sulla riga SITUAZIONE | `cambia_situazione`: se la riga scelta non è offerta, il primo ordine offerto della stessa pagina, poi dall'inizio. *Dalla 0.92.0* le frecce cambiano la riga in testa scelta con su e giù (§E5.3.17) |
| frecce su e giù (dalla 0.92.0) | `riga_testa_`: 0 la riga SITUAZIONE, 1 la riga AVVERSARIO |
| frecce a sinistra e a destra con la riga AVVERSARIO scelta, clic sulla riga AVVERSARIO (dalla 0.92.0) | `cambia_avversario`: in fila, senza giro |
| `mfd_tasto` 8 e 9, `asservire`, `opzioni`, `conferma`, `riparti` | come prima: partita veloce, editor dell'ordine scelto, addestramento, opzioni, briefing, guerra nuova |

`bersaglio` sulla scheda e nel debriefing non faceva niente prima della 0.89.1 (in `Fase::scelta` e `Fase::debriefing` non era letto). In volo resta la lista dei bersagli; nel nastro c'è come sempre (B_BERS_DOPO, B_BERS_PRIMA), ma il nastro comincia al decollo e la scheda non ci passa.

Le scritte d'una riga: `testo_riga_ordine` («3.  № 101  Nome»: il numero del tasto è `i % 8 + 1`; il «·» della 0.89.0 non c'è più), `etichetta_ordine` (la difficoltà; per una missione dell'editor «DALL'EDITOR · » davanti, o solo «DALL'EDITOR» se col nome non ci sta), `sommario_ordine` (il sommario; se passa i 500 punti della riga, tagliato a un carattere intero e chiuso da «...»: succede solo a uno scritto a mano). Sopra la prima missione dell'editor un tratteggio a matita. I due sommari che uscivano dalla riga (§E5.3.14) sono stati accorciati nei fogli, non tagliati.

**Il sommario del debriefing.** Fino alla 0.89.0 le osservazioni andavano a capo a 42 lettere (dalla 0.86, con il giudizio per gradino, 32 la prima e 38 le altre) e si scriveva finché `py < ay + 396`: l'ultima riga arrivava a y = 431 e oltre (la linea del tempo comincia a 438), e il resto si perdeva (D53). `posto_voto()` rifà i conti del disegno per la riga del voto (`py`) e il centro dell'ovale (`vy`): y + 48 e y + 54 dopo i nove numeri; per un esercizio y + 20 e y + 26 dopo le fasi, senza ovale nel volo libero. `pagine_sommario()` mette le parole delle osservazioni in righe da 14 punti a partire da `py + 14`, ognuna a capo appena il corsivo (`gost_b10i`, `Carattere::misura` + 2) passerebbe la sua larghezza: 282 punti (fino a x = 624), o 232 se la riga sta all'altezza dell'ovale (fra `vy − 16` e `vy + 16` contando 3 punti sopra e 12 sotto la sua y). Ogni osservazione comincia su una riga nuova; le continuazioni rientrano d'uno spazio. Se tutte stanno con l'ultima a y ≤ 418, una pagina; se no si rifà con l'ultima a y ≤ 404 e quante pagine servono, e sotto `RIGA_PAGINA_SOMMARIO` (336, 422, 298 × 10) dice «PAG SU E GIÙ: LE ALTRE RIGHE (p DI n)» con le frecce. `bersaglio` ±1 sulla pagina SOMMARIO (`pagina_d_ == 0`) sposta `pagina_sommario_d_`, fermo ai bordi; un clic su quella riga fa lo stesso. I numeri, l'esito, il voto e l'ovale restano su ogni pagina. `debriefing_prepara` riporta la pagina alla prima. **Dalla 0.91.1** (D77, solo disegno, nessuna regola: impronta e nastri invariati) `posto_voto()` non c'è più: `impagina_sommario()` dà le fasi (`ImpaginaFasi`: pagina e y di ognuna, pagina e y del voto), le righe a penna per pagina, `py` e `vy`; `pagine_sommario()` ne prende le righe a penna. L'altezza di una fase (`alte_fasi()`) è quella del disegno: 12 per il nome, 10 per riga di misure (`a_capo` a 56), 1 se fatta. Prima prova l'impaginazione di prima, fasi e voto di seguito sotto i sette numeri (y 158): vale se tutto sta nel foglio (l'ovale fino a 433) con una pagina, o se con più pagine fasi e ovale stanno entro `FONDO_FASI` (420, due punti sopra la riga della pagina) e la prima riga a penna entro 404. Se no `impagina_fasi(alte, 158, true)`: una fase che passerebbe 420 va in cima alla pagina dopo (`CIMA_SOMMARIO`, 64), e così il blocco del voto (`ALTO_VOTO`, 42 punti: esito a +2, voto a +20, ovale a +26); le righe a penna partono sotto il voto e sulle pagine dopo da 68, e nessuna sta su una pagina prima di quella del voto. I numeri del volo si scrivono solo sulla prima pagina; le fasi e il voto solo sulla loro. Alla 0.91.0 il conto delle pagine guardava solo le righe a penna: in es17 le fasi passavano la riga della pagina e il voto finiva a y 461, fuori dal foglio. Prove: `prove_correzione_0911.cpp` (ogni esercizio del gioco col caso peggiore delle misure, e i casi limite) e `fasi_nel_foglio` in `sommario_nel_foglio.hpp`, chiamata da ogni volo intero che guarda il sommario e da es16, es17 ed es18 del pilota di prova.

**La riga dei tratti** (regola `correzione_0891`). `Missione::non_giudicata()` è «richiamata» se il giudizio ha `annullata_obbedita` e nel volo è arrivato un richiamo (`richiamata_`), «annullata» se è la sortita fermata in testata pista; vuota altrimenti (anche col richiamo falso eseguito, che toglie `annullata_obbedita`). `riga_tratti()` aggiunge «(richiamata)» o «(annullata)» a `riga_compiti()` quando la regola è accesa e i tratti validi sono meno dei chiesti: «Tratti validi 0 su 1 (richiamata).». `riga_bombe()` fa lo stesso sulla riga delle bombe d'una missione senza compiti, quando gli obiettivi fuori uso sono meno dei primari e la riga resta entro 35 lettere a macchina («Bombe: 0 (richiamata).»); se no la riga resta quella di sempre. La regola è spenta per i nastri < 0.89.1 (`scena_replay.cpp`) e non si scrive sul nastro: è solo testo. La scelta fra dire il perché e non mostrare i tratti: si dice il perché, perché il numero dei tratti volati è un'informazione vera anche quando non si giudica.

**Il titolo del sommario** (stessa regola): `titolo_sommario` scrive «missione «nome», № n» se sta in 35 lettere a macchina (8 punti l'una, da x = 342 a 622); se no ««nome», № n»; se non basta, il nome tagliato a caratteri interi coi puntini. Alla 0.89.0 «Bersaglio di controllo» (39 lettere) e «Colonna di Hersfeld» (36) passavano il bordo. Spenta, il titolo di prima.

**Che cosa non fa.** La rotella del mouse non volta pagina, né sulla scheda né nel sommario. Le partite veloci salvate non sono sulla scheda. Le pagine del sommario sono solo delle osservazioni: se i numeri d'un esercizio con molte fasi arrivassero da soli in fondo al foglio, non si impaginano (è successo con es17, 11 fasi, alla 0.91.0: **dalla 0.91.1** si impaginano anche le fasi, vedi sopra). La riga «Bombe» con molti impatti non dice il perché, se non ci sta.

### E5.3.16 Il rifornimento in volo: la sonda, la cisterna, la zona riservata (nodo 90); il cestello e il contatto (0.90.1); l'appuntamento, la notte, la radio, i guasti (nodo 91)

*Nodo 90, versione 0.90.0; regola `rifornimento_090` (A1, §A1.3.8). Progetto vincolante: `docs/11_progetto_rifornimento_in_volo.md`, decisioni R1–R12 accettate dall'utente il 02/12/2026 come raccomandate; dossier 34. **Il nodo è diviso** come prevede `docs/11` §9: la 0.90.0 è «il Prizrak e la cisterna»; la correzione 0.90.1 farà «il cestello e il contatto» (qui sotto, «Che cosa non fa»). Codice: `app/sonda.hpp` (`DatiSonda`, `Sonda`), `app/volo_rifornimento.cpp` (`VoloProva::passo_sonda`, `urto_cisterna`, `urto_cisterna_in`, la sonda vista dalla cabina), `app/volo_comandi.cpp` (la resistenza nel contributo, `firma_configurazione`, i clic `sonda` e `faro_sonda`, i cartellini), `app/volo_prova.cpp` (`cielo_incontri`, l'usura al decollo, l'Ekran, `angoli_prizrak`, il faro), `app/volo_tempo.cpp` (`luci_bordo`), `app/sistemi.{hpp,cpp}` (B2, §B2.3.10), `app/traffico_aereo.{hpp,cpp}` (`CalendarioAereo::genera_cisterna`, `riserva_zona`, `nella_riserva`, `cisterna`, `indice_cisterna`; `EventiCalendario::rifornimento`), `app/voli_vivi.cpp` (la virata a 35°), `app/missione.{hpp,cpp}` (`[rifornimento]`), `app/scena_missione.cpp` (`nuova`, `disegna_scelta`), `app/replay.cpp` (`B_SONDA`), `app/comandi_dati.cpp`, `grafica/src/cockpit.cpp`, `app/main.cpp` (`--sonda`, `--rifornimento`). Dati: `data/aerei/prizrak/firma.toml` (`sonda_fuori`), `data/modelli/prizrak.toml` (tre parti), `data/traffico_aereo/militari.toml` (il tipo `SU24M_UPAZ`, la base riservata `BRAND`, `[rifornimento]`), `data/modelli/unita/u322_su_24m_upaz.toml`, `data/comandi/comandi.toml`. Generatori: `tools/modelli/velivolo.py`, `tools/modelli/unita/cisterna_upaz.py`, `tools/radar/genera_firma.py`, `tools/stile/tavola_prizrak.py` e `prizrak_modello.py`. Ogni numero porta la sua natura. Volume 1: capitolo 16; capitolo 2, §2.9; capitolo 5, §5.2; capitolo 12, §12.1.1; capitolo 14, §14.3; appendici A e B. Volume 3, capitolo 3.*

**La regola.** `rifornimento_090` in `RegoleVolo` (`regole.hpp`): di serie accesa; spenta per i nastri di versione < 0.90.0 (`scena_replay.cpp`); **non scritta sul nastro**. A regola spenta: la sonda non esce, la leva e il faro non si disegnano e il clic non fa niente, nessuna cisterna, l'urto a cilindro per tutti, i serbatoi e il calendario della 0.89.1. «Porta aperta» non dichiara un rifornimento ed è **identica bit per bit** a regola accesa e spenta (provato per 180 s col pilota di prova); l'impronta del pilota di prova su «Porta aperta» è invariata: `B11DD66B7D36DB3C`, 28 776 passi, PARZIALE 3, 479,6 s. Questo per costruzione: nessun foglio, nessuna cisterna né zona riservata; la sonda è dentro dal primo passo e il suo contributo è zero; la massa a vuoto non cambia; `sonda_fuori` è in fondo a `firma.toml` e non si accende; i serbatoi cambiano solo se il carburante sale.

**La sonda** (R5-A; STIMA tutte le misure e i tempi, `DatiSonda`).

| Voce | Valore | Natura |
|---|---|---|
| Nicchia sul muso, a sinistra dell'asse, davanti al parabrezza | x 7,25–8,95 m del modello, y −0,19…−0,40 m | STIMA [B] |
| Sportello, incernierato sul lato interno | si alza di 95°, in piedi lungo l'asse | STIMA |
| Sonda, una L rigida | braccio dal perno (x 8,9, y −0,30) al gomito (x 9,9, y −1,50, z 1,70); testa avanti fino a x 10,45 (il muso finisce a 10,75–10,83); ruota di 122,5° attorno a un asse inclinato | STIMA [B]; forma del MiG-31B (dopo il 1986) |
| Testa vista dall'occhio del pilota | circa 14° a sinistra e 3,8° sotto: fuori dal vetro dell'HUD (±13°) | CALCOLO sul modello |
| Fuori: sportello, poi sonda | 5 s, di cui 1,5 lo sportello | STIMA, dossier 34 §8.2 (4–6 s) |
| Dentro: sonda, poi sportello | 7 s | STIMA, dossier 34 §8.2 (6–8 s) |
| Idraulica | due impianti: i tempi sopra; uno: metà velocità; nessuno, o senza corrente sul bus: resta dov'è | come gli attuatori di volo |
| Avviso, con lo sportello aperto | oltre 700 km/h indicati, una volta per ogni superamento | STIMA, dossier 34 §8.2 |
| Sportello deformato | oltre 800 km/h indicati, per sempre fino a terra: la sonda rientra, lo sportello resta aperto, la firma resta alta | STIMA |
| Usura: la sonda non esce | 1% per sortita, estratto al decollo dal seme della sortita; solo coi guasti dell'avionica accesi | STIMA, come l'usura dello sportello del cannone |
| Resistenza (`cda`) | 0,02 m² × sportello + 0,03 m² × sonda = 0,05 m² tutta fuori, come `dcd` nel `ContributoAero` del passo; zero a sonda dentro | STIMA |
| Massa | compresa nei 15 300 kg a vuoto; il baricentro con la sonda fuori si sposta di meno d'un centimetro, trascurato | `docs/11` §5.1 |

La resistenza passa dal contributo del passo, non da `aggiungi_resistenza`: a sonda dentro il volo è bit per bit quello di prima. I fatti della sonda vanno nel registro e sull'HUD in due righe corte (`annota`): «SONDA: FUORI» (SONDA / FUORI), «SONDA: DENTRO», «SONDA: TROPPO VELOCI, OLTRE 700 KM/H» (SONDA: / TROPPO VELOCI), «SPORTELLO DELLA SONDA DEFORMATO: NON SI CHIUDE PIÙ» (SPORTELLO SONDA / DEFORMATO), «SONDA: NON ESCE, BLOCCATA» (SONDA / BLOCCATA). L'Ekran, dopo i guasti dei sistemi e dell'avionica, scrive «SPORTELLO SONDA» (deformato) o «SONDA BLOCCATA» (leva fuori e sonda bloccata). Nel modello del Prizrak tre parti nuove in fondo a `data/modelli/prizrak.toml` (`sonda_vano`, `sportello_sonda`, `sonda`; 836 facce, erano 802), dal generatore `tools/modelli/velivolo.py`; `angoli_prizrak` le muove. Dalla cabina sonda e sportello si disegnano nella vista frontale, in basso a sinistra del vetro; il resto del Prizrak dalla cabina non si disegna, come prima. La tavola tecnica a tre viste (`tavole/prizrak/p2_tre_viste.png`) mostra nel profilo la sonda fuori: «21,5 M · BAIE APERTE · TORRETTA E SONDA FUORI».

**I comandi.** Il tasto `Alt+S`, azione `sonda` (gruppo VOLO), va sul nastro nel **bit 61** (`B_SONDA`), un bit libero del formato `PRZRPLY9`: **il formato non cambia**, e i nastri di prima non hanno quel bit. La **leva SONDA** sul pannello POMPE E SEQUENZA (`F8`), fra P4 e il selettore SEQ., e il pulsante **FARO SONDA** sul pannello LUCI, sotto le manopole, stanno in **posti che erano vuoti** (`Cockpit::elementi`): nessun clic d'un nastro di prima cade su un comando nuovo. Il clic va sul nastro come punto dello schermo, come tutti. La spia del baricentro dice «BARIC. IN LIMITE» (era «BARICENTRO IN LIMITE») quando la leva c'è. Il faro (`faro_sonda_`) non è un tasto e non sta sul nastro come bit: è il clic. Mascherina e scheda comandi delle opzioni si fanno da `app/comandi_dati.cpp`: «SONDA DEL RIFORNIMENTO: FUORI O DENTRO (5 S FUORI, 7 DENTRO)», sigla «SONDA».

**Il faro della sonda.** Acceso e con la sonda fuori più che a metà, una luce bianca fioca sulla testa (11,9 m davanti al baricentro, 1,5 a sinistra, mezzo metro sopra): solo disegno. Per la difesa conta come le luci di formazione: **+200** al valore delle luci di bordo che la difesa legge (`luci_bordo`, in `passo_tempo`), STIMA. Nel codice questo vale **da quando il faro è acceso**, anche con la sonda dentro.

**La firma.** La configurazione `sonda_fuori` (capitolo C3, §C3.4.3), accesa da `Sonda::aperta()`: lo sportello aperto anche di poco, con la sonda ancora dentro. Di fronte in banda X ×7,3, in VHF ×1,2; la distanza di scoperta di fronte in banda X ×1,65 (CALCOLO, non volato).

**Il foglio: `[rifornimento]`** (`DatiMissione::rifornimento`, `missione.cpp`).

| Chiave | Valore | Che cosa |
|---|---|---|
| `incontro_dopo_s` | ≥ 0; di serie 1500 | l'incontro con la cisterna, tanti secondi dopo `ora_partenza` |
| `kg` | di serie 3000 | quanto cede la cisterna: dalla 0.90.1 il travaso (0 è «a secco»); alla 0.90.0 non lo usava nessuno |
| `quota_m` | facoltativa, fra 2000 e 7500 | sotto i 2000 m la cisterna non svolge il tubo (R2-A); senza, quella dei dati |
| `velocita_kmh` | facoltativa, indicata, fra 400 e 600 | dossier 34 §3.3; senza, quella dei dati |

Fuori da quei limiti il foglio è rifiutato col perché. `DatiMissione::in_toml` la riscrive com'è stata letta (l'editor la conserva). Nessun foglio del gioco la dichiara alla 0.90.0. `ScenaMissione::nuova` passa al volo `imposta_rifornimento(attivo, ora dell'incontro, quota, velocità)`; il volo, a regola accesa, mette `EventiCalendario::rifornimento` con l'ora, la quota e la velocità, e il calendario fa il resto. Il foglio viaggia col nastro (o è un file del gioco, nell'impronta dei dati): la cisterna **non va sul nastro**, si rigenera dal seme e dal foglio.

**La cisterna nel calendario** (R1-A, R2-A, R8-A; tutto PROPOSTA DI GIOCO, quote e velocità STIMA dentro i regimi provati). Dati in `[rifornimento]` di `data/traffico_aereo/militari.toml`.

| Voce | Valore | Natura |
|---|---|---|
| Tipo | `SU24M_UPAZ`, in coda ai tipi (gli indici di prima non cambiano): un Su-24M col contenitore UPAZ sotto la fusoliera e due serbatoi esterni | Su-24M e UPAZ [M]; la configurazione STIMA |
| Modello | `data/modelli/unita/u322_su_24m_upaz.toml`, da `tools/modelli/unita/cisterna_upaz.py`: il Su-24 di famiglia, faccia per faccia, più il contenitore (5,8 m, 0,6 m di diametro) con la coda scura da dove uscirà il tubo | misure STIMA [B] |
| Massa | 22 600 kg a vuoto (il Su-24M più circa 300 kg di contenitore), 39 700 al decollo; nel calendario `massa_t` 38 | STIMA [B] |
| σ | 20 m² | STIMA |
| Nominativo | «548»; radio: silenzio | inventato |
| Base | `BRAND`, 52,03° N 13,75° E, fuori dal teatro, fra le `[[base_riservata]]` come la Sosna: i voli di sempre e chi cerca il campo più vicino non la conoscono | 116° reggimento a Brand sul Su-24M dal 1985 [M] (16va.be); contenitori ed equipaggi abilitati nel 1986 non documentati: PROPOSTA DI GIOCO |
| Ingresso nel teatro | 51,05° N 12,55° E, da est | PROPOSTA DI GIOCO |
| Trasferta | 6000 m, raggiunti nei primi 40 km (quattro minuti di salita) | STIMA |
| Circuito | tratto est 12,20° E verso nord, tratto ovest 12,05° E verso sud, fra 50,91 e 51,19° N: tratti dritti di 31 km; virate a sinistra di circa 5,3 km di raggio, a circa 34° | PROPOSTA DI GIOCO; CALCOLO il raggio |
| Quota e velocità | 4000 m e 550 km/h indicati (circa 673 km/h veri, 187 m/s, con l'aria tipo); quelle del foglio se le dice; mai sotto il pavimento di 2000 m | STIMA [M] dentro i regimi provati |
| Finestra | 20 minuti dall'ora dell'incontro, finendo il giro in corso | PROPOSTA DI GIOCO |

**Il piano** (`CalendarioAereo::genera_cisterna`), costruito all'indietro dall'ora dell'incontro: decollo da Brand al tempo che serve (trasferta alla velocità del tipo, discesa, più quattro minuti di salita); a 6000 m dopo 40 km verso l'ingresso; dall'ingresso la discesa alla quota del rifornimento, fino al **capo sud del tratto est all'ora dell'incontro**; poi il circuito, tratto su tratto con mezzi giri di 12 punti, finché dura la finestra; poi il rientro all'ingresso salendo e a Brand. La velocità del circuito è quella indicata resa vera con l'aria tipo alla quota: **il calendario non ha vento**, ed è una semplificazione dichiarata. Un volo come gli altri, senza stato, dall'ora; generato **dopo tutti gli altri voli** (con la zona riservata prima), così quelli di sempre restano identici. Alla 0.90.0 non c'è una quota di notte diversa: i 4500 m di notte (R2-A) sono del nodo 91; di notte la cisterna ha tutte le luci, come ogni volo del calendario.

**Diverso dal progetto.** `docs/11` §3 dice due tratti dritti di 45 km dentro una zona alta 44 km (50,85–51,25° N): con le virate (raggio circa 5 km) non ci stanno. I tratti sono di 31 km e le virate restano dentro la zona. Il limite del teatro (12,45° E) resta a più di 10 km dal circuito anche in virata (provato).

**La zona riservata** (`riserva_zona`, `nella_riserva`; `docs/11` §4.4). Il riquadro **50,85–51,25° N, 11,95–12,30° E**, fra **2000 e 6000 m**, da **15 minuti prima** dell'incontro a **15 minuti dopo** la fine della finestra. Per ogni volo **militare** del calendario che vola in quel tempo si guardano i punti del piano e **tre punti in mezzo** a ogni tratto (a un quarto, metà, tre quarti): un punto dentro, o un tratto che passa dentro, sposta di quota i suoi punti; sale a **6300 m** (300 sopra la fascia), o scende a **1700** se volava più vicino al basso e il terreno lo lascia (il suolo più 300 m sotto i 1700). **Il calendario di tutti gli altri voli è identico** con e senza il foglio, salvo la quota di quei punti (provato volo per volo, punto per punto). Il 17 ottobre col seme di serie e l'incontro alle 11:00: 3 voli militari spostati, 10 punti. **I civili** non ci passano sotto i 6000 m: verificato sui dati, nessuno; il filtro non li tocca.

**Vicino al Prizrak.** Entro 40 km la cisterna diventa un volo «attivo» dei voli vivi (nodo 51): la guida è quella dei voli vivi, con la virata fino a **35°** invece di 25° (`ROLLIO_CISTERNA`, STIMA) per seguire il circuito; solo il volo con la missione `RIFORNIMENTO` la ha. **Non fatto alla 0.90.0** (dichiarato): la velocità rispetto all'aria col vento, gli errori piccoli e lenti con la turbolenza, il tubo svolto in attesa: vengono col cestello (0.90.1).

**Vicino alla cisterna** (`docs/11` §6.3; `VoloProva::cielo_incontri`, `urto_cisterna`). Solo per il volo della cisterna di oggi (missione `RIFORNIMENTO` e la sua coda), a regola accesa:
- **l'urto per volumi**: la cisterna come cinque scatole dal suo modello, un poco larghe (fusoliera, ali, deriva, piani di coda, contenitore), il Prizrak come **27 sfere** (15 lungo la fusoliera, 8 sulle ali, 4 sulle derive), negli assi veri di tutti e due; urto se una sfera tocca una scatola. Si prova solo entro 60 m di distanza orizzontale e 30 m di quota. Per tutti gli altri voli resta il cilindro di sempre (mezza apertura più 7 m, ±10 m);
- **niente «quasi incontro»** (il fatto «Vicino»), **niente «chi vola può vederti»** (né scansa, né lo riferisce al controllore, né conta per «non essere visto», §E5.3.14), **niente scia sentita** entro 300 m dalla cisterna. Restano per tutti gli altri voli.

**Diverso dal progetto.** `docs/11` §2.3 diceva che col cilindro il ricevitore si sarebbe schiantato durante il travaso lecito. Col Prizrak vero non è così: la testa della sonda sta 11,9 m davanti al baricentro, il tubo è lungo 28 m, e al contatto il baricentro del Prizrak è circa 41 m dietro il riferimento della cisterna (27 m con tutti i 14 m di tubo recuperati): fuori dal cilindro di 15,8 m. Il cilindro sbaglia invece in **formazione stretta accanto**: ala a un metro dall'ala (15 m fra i due) dava lo schianto, i volumi no (provato, anche in volo). Per questo l'urto per volumi entra già alla 0.90.0.

**La cella radar** (`docs/11` §2.3), senza codice nuovo. Il Prizrak 30 m dietro e 8 m sotto la cisterna: il TPS-43E della Wasserkuppe vede un'eco sola, quella della cisterna (`Radar::chi_copre`, nodo 49: chi non risponde al secondario, dentro fascio e risoluzione, l'eco più debole non esce, salvo il 7,5% di «fantasmi» per giro; capitolo C1). Provato per 120 s: la cisterna in traccia, il Prizrak no (9 passaggi coperti); da solo, nella stessa geometria, il Prizrak quel radar lo prende.

**La misura del primo passo** (`docs/11` §5.4): il Prizrak tiene la cisterna senza postbruciatore. Col modello di volo (anello sulla manetta, SAU in quota, 180 s):

| Massa | Quota | Velocità indicata | Manetta d'equilibrio, sonda dentro | Sonda fuori |
|---|---|---|---|---|
| 25 t | 4500 m | 520 km/h | 0,265 (spinta 26 kN) | 0,273 |
| 26 t | 4500 m | 520 km/h | 0,274 | 0,282 |
| 25 t | 4000 m | 550 km/h | 0,258 | 0,266 |
| 25 t | 6000 m | 520 km/h | 0,309 | 0,318 |

Molto lontano dal massimale secco: **nessun postbruciatore**, e la quota di notte di 4500 m (R2-A) resta. *Visto e non toccato*: `Aereo::inizia` dà 0 come manetta d'equilibrio in queste condizioni, mentre l'anello trova 0,26; il suo conto non torna a quote medie, e non è stato toccato perché è nell'impronta (capitolo B1).

**La scheda degli ordini senza puntini** (D74, segnalato dall'utente il 02/12/2026; `ScenaMissione::disegna_scelta`). Sulle righe degli ordini non offerti a quella situazione il sommario in corsivo si scriveva comunque, e poi la striscia del perché, alta 12 punti, lo copriva: le code del corsivo (g, p, q, virgole) restavano fuori, sotto e a destra della riga rossa, come puntini isolati. Ora sulle righe strette (meno di 50 punti) d'un ordine non offerto il sommario non si scrive. Solo disegno, senza regola: niente stato del volo, niente sul nastro.

**Istantanee da riga di comando** (fuori dal nastro): `--sonda`, con `--istantanea-volo`, tira la leva al primo passo e porta l'aereo a 520 km/h (la sonda si tira fuori sotto i 700); `--rifornimento <minuti>` dichiara un rifornimento con l'incontro tanti minuti dopo `--ora`.

**Che cosa non fa** (alla 0.90.0). Il tubo e il cestello con la loro fisica (equilibrio dai numeri NASA, oscillatore, onda di prua, scia vicina), il contatto (raggio di presa 0,3 m, forbici di chiusura), il travaso (1600 l/min) e il distacco, la spia «СЦЕПКА», le luci del contenitore (verde lampeggiante «pronto», verde, giallo, rosso = non agganciare o stacca, PROPOSTA DI GIOCO R4-A), il livello «indulgente» (`rifornimento_aiuto`, che si scriverà sul nastro), le misure e le fini nuove degli esercizi, l'esercizio 16 «Сцепка» a secco, il pilota di prova che si aggancia: **correzione 0.90.1**. L'appuntamento come ordine in volo, la notte e le luci minime, la radio, i guasti della cisterna e dei contatti sbagliati, gli esercizi 17 e 18, la variante di guerra: **nodo 91** (regola `rifornimento_091`). Il kg del foglio non lo usa nessuno; `rifornisci` non lo chiama nessun volo. Dalla 0.90.1 quasi tutto questo c'è: qui sotto; il resto dal nodo 91, più sotto ancora.

#### La correzione 0.90.1: il cestello e il contatto

*Correzione 0.90.1, 02/12/2026; regola `rifornimento_0901` (A1, §A1.3.8). Progetto: `docs/11` §4.3, §6.1–§6.7, §7.1–§7.3, decisioni R3-A, R4-A, R6-A, R9-A. Codice: `app/cestello.{hpp,cpp}` (`DatiUpaz`, `Cestello`: il tubo, il cestello, il tamburo, l'operatore, il contatto, il travaso, le luci), `app/volo_cestello.cpp` (`VoloProva::passo_cestello`, `posa_cisterna`, `dritto_cisterna`, `rispetto_cisterna`, `testa_sonda`, `vel_testa_sonda`, `punta_muso`, gli avvisi, `disegna_cestello`), `app/volo_prova.cpp` (`luci_della_scena`: le tre luci; `strumenti`: la spia e il totalizzatore; `impronta`; `riparti`), `app/voli_vivi.{hpp,cpp}` (`cisterna_0901`, `vento_cisterna`, `velocita`, `tempo_piano`, la guida della cisterna nell'aria), `app/esercizio.{hpp,cpp}` (le misure e le fini nuove), `app/regole.{hpp,cpp}`, `app/opzioni.cpp`, `app/scena_replay.cpp`, `app/scena_missione.cpp` (il `kg` del foglio al volo), `grafica/src/cockpit.cpp` (`pannello_motori`), `app/pilota_rifornimento.hpp` (solo per le prove). Dati: `data/aerei/cisterne/upaz.toml` (nuovo, ogni riga col suo grado), `data/addestramento/es16_sczepka.toml` (nuovo). Prove: `engine/test/prove_rifornimento_0901.cpp`, `prove_rifornimento_0901_volo.cpp` (§E5.7). Volume 1: capitolo 16, §16.9–§16.16; capitolo 13; capitolo 2, §2.4 e §2.10.*

**Le regole.** `rifornimento_0901` in `RegoleVolo`: di serie accesa; spenta per i nastri di versione < 0.90.1 (`scena_replay.cpp`); **non scritta sul nastro**; ha bisogno di `rifornimento_090`. Spenta: la cisterna vola senza tubo, come alla 0.90.0; niente spia, totalizzatore né luci; le misure e le fini nuove non si prendono. `rifornimento_aiuto` (R6-A, PROPOSTA DI GIOCO), di serie spenta: il contatto «indulgente». **La sceglie il giocatore** (opzioni, scheda VOLO, voce CONTATTO COL CESTELLO sotto i guasti all'avionica: VERO o INDULGENTE) e **si scrive sul nastro** come le altre regole scelte, con la chiave `r_rifornimento_aiuto` nel testo delle regole: il formato resta `PRZRPLY9`, è una riga in più; un nastro senza la riga vale «vero». `differenze()` scrive «CONTATTO COL CESTELLO INDULGENTE» fra le regole non standard. Nessun tasto nuovo, nessun bit nuovo.

**Il tubo e il cestello** (`DatiUpaz`, da `upaz.toml`). Due oggetti del mondo legati alla **finestra di coda del contenitore** (nel modello della cisterna x −3,0 m, y 0, z 0,278 m, STIMA [B]); lo stato nel passo: il tubo fuori, lo spostamento della bocca dall'equilibrio di lato e in su con la sua velocità, lo stato dell'operatore, se è sulla sonda.

| Voce | Valore | Natura |
|---|---|---|
| Tubo svolto | 28 m | [M] (dossier 34 §3.3: 26–28 m secondo la variante) |
| Svolgere e riavvolgere | 1,4 m/s (20 s) | STIMA |
| Angolo sotto la linea del volo | 19° a 170 nodi indicati, 10° a 250; in mezzo interpolato, fuori fermo | [A] NASA, su un altro contenitore: ordine di grandezza, STIMA |
| Oscillatore della bocca | periodo 3 s, smorzamento 0,7 | STIMA («qualche secondo»; l'UPAZ disegnato per stabilizzare il cestello [M]) |
| Cestello | bocca 0,6 m; 40 kg (solo per il manuale) | bocca STIMA (il diametro non è noto); massa [M] |
| Onda di prua del Prizrak | fino a 0,5 m entro 4 m dalla punta del muso, più una parte in su di 0,5 | STIMA, analogia occidentale [M], da tarare volando |
| Corrente dietro il contenitore | 0,5 m/s verso il basso | STIMA: il dossier non ha numeri |
| Freccia del tubo (disegno) | 4,5 m libero e tutto fuori, 1 m teso sulla sonda; col quadrato della frazione di tubo fuori | 4,5 m [M, una fonte]; 1 m STIMA |

L'equilibrio (`Cestello::passo`): con f la direzione della velocità **rispetto all'aria** della cisterna, «lato» = f × alto e «su» = lato × f, θ l'angolo della tabella alla velocità indicata e L il tubo fuori,

    bocca_eq = finestra − L·cos θ · f − L·sin θ · su

A 550 km/h indicati (297 nodi) θ = 10°: la bocca è circa 27,6 m dietro e 4,9 m sotto la finestra (misurato nella prova). La bocca libera è bocca_eq + y·lato + z·su, con y e z da un oscillatore smorzato (ω = 2π/3 s, ζ = 0,7), integrato nel passo:

    ÿ = −ω²(y − F_y) − 2ζω·ẏ        z̈ = −ω²(z − F_z) − 2ζω·ż
    F_y = L·v_g / V                  F_z = −L·0,5 / V − L·w_g / V   (+ l'onda di prua)

con V la velocità rispetto all'aria della cisterna (almeno 50 m/s), v_g e w_g le componenti di raffica della turbolenza di Dryden del modello di volo (nodo 39), in un `Turbolenza` del cestello col **seme suo** (`seme_sortita ^ 0xCE57E110`, poi `^ 0xC35E11E0`) e il vento a 6 m del giorno; spenta in aria calma. L'onda di prua: a distanza d < 4 m dalla punta del muso (12,15 m davanti al baricentro, 0,10 m sotto), k = 0,5·(1 − d/4)², spinge la bocca via dal muso nel piano lato–su, e in su di 0,5·k. La velocità della bocca è la differenza fra due passi. Dopo un distacco l'oscillatore riparte fermo da dove la bocca è.

**La misura della turbolenza** (`docs/11`, primo passo, punto c; la prova «primo passo (c)»). Con la σ di oggi (quella dei 300 m: σ = 0,1 × vento a 6 m, STIMA del nodo 39), a 4000 m, in due minuti, la bocca si sposta in rms di **0,05 m di lato e 0,04 in quota con 3 m/s di vento a terra**, 0,08 / 0,06 con 5 m/s, 0,15 / 0,13 con 10 m/s, 0,23 / 0,19 con 15 m/s (al più 0,12, 0,19, 0,39, 0,58 m). Il Prizrak dietro la cisterna, con lo stesso vento, balla di più (in quota ±1–2,7 m a 5 m/s). Non è troppo forte: le probabilità di superamento della MIL-HDBK-1797 a 13 000 piedi danno circa 1,6 m/s per la turbolenza «leggera», e la σ del gioco coi venti dei fogli (3–5 m/s) è più debole. **Non cambiata.** La scia lontana del nodo 51 resta spenta entro 300 m dalla cisterna, come dalla 0.90.0.

**L'operatore** (PROPOSTA DI GIOCO; `[operatore]`). Una macchina a stati: `dentro` → `svolge` → `pronto` → `agganciato` → `pronto` … → `riavvolge` → `dentro`.

| Passaggio | Quando |
|---|---|
| dentro → svolge | non ha chiuso; la cisterna è nella finestra; la sua quota ≥ 2000 m (R2-A); il Prizrak a meno di **2000 m**; almeno **40 s** di tratto dritto davanti |
| svolge → pronto | tubo tutto fuori (28 m) |
| svolge o pronto → riavvolge | fuori dalla finestra, meno di **25 s** di tratto dritto, o ha chiuso |
| agganciato → interrompe | meno di **10 s** di tratto dritto, o fuori dalla finestra («LA CISTERNA VIRA») |
| chiude | dopo **tre tentativi falliti di fila** (un aggancio azzera il conto), o a travaso finito |

**Il tratto dritto** (`VoloProva::dritto_cisterna`): dal piano della cisterna, dal punto dove sta, i secondi prima che la prua cambi di più di 2° (al più 180), **meno 13 s**, perché la cisterna viva punta un punto 12 s avanti e comincia a virare prima; zero se la sua inclinazione supera 10°. In virata il tubo è dentro (STIMA: il dossier non dice se si virasse agganciati).

**Le luci** (R4-A; `Cestello::luce`; disegnate in `luci_della_scena` come punti a 0,32 m dalla finestra: rossa sopra, gialla a sinistra, verde a destra negli assi della cisterna; la posizione è una scelta del gioco). Una sola accesa.

| Stato | Luce | Natura |
|---|---|---|
| dentro, o svolge | spente; **rossa** se ha chiuso ed è ancora nella finestra | PROPOSTA DI GIOCO |
| pronto, tubo tutto fuori | **verde lampeggiante** (mezzo secondo accesa ogni secondo, sul tempo della missione: solo disegno) | PROPOSTA DI GIOCO |
| pronto, tubo non tutto fuori (dopo un distacco, mentre il tamburo lo ridà) | **gialla** | così nel codice; il progetto dice gialla solo da agganciati |
| agganciato, tubo fra 16 e 26 m (2 m dai capi della corsa) | **verde** | [M, una fonte]; il margine STIMA |
| agganciato, fuori da lì | **gialla** | [M, una fonte] |
| agganciato, ha chiuso o meno di 25 s di tratto dritto | **rossa** | PROPOSTA DI GIOCO |
| riavvolge | **rossa** | PROPOSTA DI GIOCO |

**Il contatto** (`docs/11` §6.4). La testa della sonda (`SONDA_TESTA_CORPO`: 11,85 m avanti, 1,50 a sinistra, 0,50 sopra il baricentro, dal modello) e la sua velocità (quella del baricentro più ω × r, nel mondo, col vento). Con a l'asse del cestello (dalla bocca alla finestra) e rel = testa − bocca: «lungo» = rel·a, «radiale» = |rel − lungo·a|. C'è un **tentativo** quando, a cestello pronto e sonda fuori, lungo passa da negativo a positivo con radiale ≤ **1,5 m** (STIMA) e il tentativo è «armato»: si riarma tornando a lungo < −**2 m** (STIMA). Allora, con la velocità relativa alla bocca, la **chiusura** (lungo a) e il **traverso** (il resto):

| Nell'ordine | Esito | Natura |
|---|---|---|
| radiale > presa (0,3 m; indulgente 0,6) | `fuori_presa`, «fuori dalla bocca» | STIMA |
| traverso > 1 m/s | `di_traverso`, «di traverso» | [M] analogia occidentale |
| chiusura < 0,7 m/s (indulgente 0,4) | `incompleto`, «chiusura troppo lenta» | [M] analogia occidentale |
| chiusura ≤ 2,5 m/s (indulgente 3,5) | **aggancio** | 1,5 m/s nominale [M, una fonte]; la forbice STIMA |
| chiusura ≤ 4 m/s | `frusta` con probabilità 0,25, se no aggancio | STIMA |
| oltre | `troppo_veloce`, «chiusura troppo forte» | [M] analogia occidentale |

**Alla 0.90.1 ogni esito diverso dall'aggancio è solo «niente aggancio»** e conta come tentativo fallito; le conseguenze (cestello strappato sulla sonda, punta spezzata, cherosene sul parabrezza o nella presa) sono del nodo 91. L'estrazione della frusta (`Cestello::caso`) è un rimescolamento di tipo splitmix64 del seme del cestello, del numero del tentativo e d'un contatore: stessi comandi, stessi esiti. Su 400 semi a 3,2 m/s: 90 frustate, 310 agganci (prova). Ogni tentativo resta nella storia (`Tentativo`: tempo, chiusura, traverso, scarto, esito, aiuto).

**Il tamburo e il distacco** [M, una fonte; `[tubo]`]. Agganciati, la bocca è la testa della sonda; la corda c = |finestra − testa| e la sua velocità v_c = ċ (positiva arretrando); il tubo fuori è min(c, 28). Nell'ordine:

| Condizione | Che cosa | Nel registro |
|---|---|---|
| sonda non più fuori | si sfila | CESTELLO: SONDA RIENTRATA |
| c ≥ 28 + 1 m (STIMA) o v_c > 3 m/s | **distacco** | DISTACCO, ARRETRANDO A n M/S (n = \|v_c\|) |
| v_c < −3 m/s | interrompe | CESTELLO: INTERROTTO, TROPPO VELOCI IN AVANTI |
| c ≤ 28 − 14 m | interrompe | CESTELLO: INTERROTTO, TUBO TUTTO DENTRO |
| fuori dalla finestra o meno di 10 s di tratto dritto | interrompe | CESTELLO: INTERROTTO, LA CISTERNA VIRA |

Il tamburo segue fino a ±2,5 m/s [M, una fonte]; oltre 3 m/s il contenitore interrompe [M, due fonti]. Ogni sfilata conta come distacco (`distacchi`), nessuna come tentativo fallito. Dopo, lo stato torna `pronto`, il tamburo ridà il tubo a 2,5 m/s, e per il prossimo tentativo bisogna tornare 2 m indietro.

**Il travaso** (`[travaso]`). Agganciati, se la cisterna ha ancora da dare (`kg` del foglio, passato da `ScenaMissione::nuova` a `imposta_rifornimento`) e non ha chiuso:

    portata = 1600 l/min × 0,8 kg/l / 60 × clamp(spazio / 500 kg, 0,2, 1)      [kg/s]
    kg nel passo = min(portata·dt, kg − dati finora, spazio)

1600 l/min [M]; 0,8 kg/l (TS-1) STIMA, quindi **circa 21,3 kg/s** (1280 kg/min); gli ultimi 500 kg e il minimo del 20% STIMA (la curva no). I kg vanno nei serbatoi con `SistemiAereo::rifornisci` (B2, §B2.3.10): il cestello conta solo quel che è entrato davvero (`ricevuti`). Il travaso **finisce** a `kg` dati o a serbatoi pieni (meno di mezzo chilo di spazio): «TRAVASO FINITO: PASSATI n KG», la cisterna chiude, rossa fissa. Con **`kg = 0`** il rifornimento è «a secco»: si aggancia e non passa niente, e l'operatore non chiude per il travaso. Provato: 3000 kg passati dopo un aggancio del pilota di prova; partendo con 7500 kg ne entrano meno, fino al tetto dei 9300.

**Gli avvisi** (`annota` con le righe corte, sul vetro due righe; nel registro la frase intera). «СЦЕПКА: AGGANCIATI, CHIUSURA n M/S» (СЦЕПКА); «DISTACCO, ARRETRANDO A n M/S» (DISTACCO); «CESTELLO: NIENTE AGGANCIO, fuori dalla bocca / chiusura troppo lenta / di traverso» (NIENTE AGGANCIO); «CESTELLO: NIENTE AGGANCIO, chiusura troppo forte / il tubo ha frustato» (SONDA: / TROPPO VELOCI, la stessa coppia dei 700 km/h della 0.90.0); «CESTELLO: INTERROTTO, …» (CESTELLO: / INTERROTTO); «CISTERNA: TRE TENTATIVI FALLITI, PER OGGI È FINITA» (CISTERNA: / HA CHIUSO); «TRAVASO FINITO: PASSATI n KG» (TRAVASO FINITO); «CESTELLO: SONDA RIENTRATA», senza righe corte proprie. **Niente sull'HUD** (R3-A): nessun simbolo di guida.

**La spia e il totalizzatore** (`StrumentiVolo::sczepka_mostra`, `sczepka`, `travaso_kg`; `pannello_motori`). Nel gruppo CARBURANTE del pannello MOTORI E CARBURANTE: la **spia gialla «СЦЕПКА»** sotto BARIC., accesa a cestello agganciato (il cartello che s'accende sui due aerei è documentato, dossier 34 §4.1); sotto il display TOT, in piccolo, «TRAVASO +n KG», i kg dati dal cestello nella sortita, solo se più di zero (PROPOSTA DI GIOCO: sul Su-24M non documentato). Senza la regola non si disegnano.

**La cisterna nell'aria** (`docs/11` §4.3, rimandato dalla 0.90.0; `VoliVivi::passo_attivo`). Quando c'è il cestello, il volo con la missione `RIFORNIMENTO`, da volo «attivo» (entro 40 km; i militari non diventano mai «pieni»), vola rispetto all'aria: tiene la velocità vera del piano **rispetto all'aria**, e il suolo lo percorre col vento della sua quota (`vento_cisterna`, una volta al secondo dal meteo del giorno all'altezza della cisterna sul suolo; zero a regola `vento` spenta). **Segue la strada del piano, non l'orologio**: τ è il tempo del piano nel punto più vicino a dove sta, cercato a passi di 0,05 s fra τ − 1 e τ + 3 s; la guida punta il punto del piano a τ + clamp(v/15, 6, 20) s, con l'inclinazione voluta 1,5 × l'errore di rotta, fino a 35°, a 5°/s. Così col vento non resta indietro né va avanti, e vira dove il circuito vira; il tratto dritto si legge da τ. La turbolenza la sposta di **un quinto della raffica** (STIMA: è pesante), con un `Turbolenza` suo (`seme_sortita ^ 0xC15E7A00`). Il resto del calendario non cambia, e a regola spenta la cisterna segue l'orologio senza vento, come alla 0.90.0.

**Le misure e le fini degli esercizi** (`docs/11` §7.2; generali, per ogni foglio con `[rifornimento]`). Le misure (`cosa = …`):

| Misura | Che cosa | Quando | Unità |
|---|---|---|---|
| `cisterna_dietro`, `cisterna_lato`, `cisterna_sotto` | il baricentro del Prizrak dall'origine del modello della cisterna, nei suoi assi (lato a destra positivo); non presa con la cisterna in virata, oltre 10° d'inclinazione (PROPOSTA DI GIOCO) | continua | m |
| `chiusura` | la chiusura dell'ultimo tentativo della fase | a fine fase; non presa senza tentativi | m/s |
| `tentativi` | i tentativi nella fase | a fine fase | — |
| `arretramento` | `v_c` all'ultimo distacco della fase (positiva arretrando) | a fine fase; non presa senza distacchi | m/s |
| `kg_ricevuti` | i kg dati dal cestello nella fase | a fine fase | kg |
| `fuori_verde` | secondi agganciati con la corda fuori da 16–26 m | accumulata | s |
| `luci` | secondi con le luci di navigazione accese (per la notte del nodo 91) | accumulata | s |

Senza cisterna (o a regola spenta) le misure della cisterna non si prendono e non danno voto. Le fini (`fine = …`):

| Fine | Si chiude quando | Natura |
|---|---|---|
| `attesa` | `valore` secondi di seguito scalati a destra: \|dietro − 100\| ≤ 40, \|lato − 100\| ≤ 40, \|sotto − 50\| ≤ 20 m | posizione [M, una fonte: il film sul Tu-95MS]; tolleranze STIMA |
| `in_fila` | `valore` secondi di seguito dietro: \|dietro − 100\| ≤ 30, \|lato\| ≤ 20, \|sotto − 50\| ≤ 15 m | come sopra |
| `contatto_cestello` | un aggancio nella fase | — |
| `distacco` | staccati, dopo un distacco nella fase, con la testa della sonda ad almeno `valore` m dalla bocca | — |
| `travaso_kg` | ricevuti nella fase almeno `valore` kg (per il nodo 91) | — |

Uscendo dalla posizione il conto dei secondi riparte da zero. In volo la striscia dice «IN ATTESA n S (10 S)» o «IN FILA n S (15 S)».

**L'esercizio 16, «Сцепка a secco»** (R9-A; `es16_sczepka.toml`). 1ª classe; 17 ottobre 1986, partenza alle 10:30 dalla pista della Sosna; sereno, vento 3 m/s; `[rifornimento] incontro_dopo_s = 720, kg = 0` (alle 10:42, al capo sud del tratto est, 4000 m e 550 km/h di serie); punto «INCONTRO» a 50,91° N 12,20° E; zona di 75 km attorno a 51,00° N 11,57° E; il nome sulla scheda è «Scepka a secco» (i caratteri della scheda e del sommario non hanno il cirillico); undici fasi, perché il sommario del debriefing stia nel foglio (la tabella è nel volume 1, capitolo 16, §16.15), soglie PROPOSTA DI GIOCO. Voto con le regole del nodo 71 (§E5.3.8). **Non misurati** (come `docs/11` §7.3 chiederebbe in generale): le emissioni, la distanza prima di virare dopo il distacco, la riserva all'atterraggio (col nodo 91). La scheda d'addestramento ha diciassette righe (dal nodo 91 diciannove).

**Il pilota di prova che si aggancia** (`app/pilota_rifornimento.hpp`; solo per le prove e le istantanee). Vola es16 leggendo la fase dell'esercizio: decollo, incontro, attesa, fila, sonda fuori, poi tre anelli sullo stato vero (la manetta sulla distanza lungo la linea della cisterna, la cloche sull'errore verticale attraverso il fly-by-wire, il rollio sull'errore laterale); si ferma 8 m dietro la bocca sull'asse, poi chiude a 1,5 m/s; tiene il verde, arretra netto, tre volte; poi rientra e atterra. I risultati misurati (agganci e tentativi in aria calma e con la turbolenza) sono nel README del motore (`engine/README.md`). `VoloProva::prova_aggancia` aggancia d'imperio, dichiarato, per le prove del travaso.

**Determinismo e nastro.** Il cestello avanza col passo; ogni estrazione viene dal seme della sortita; niente orologio. `Cestello::impronta` entra nell'impronta del volo (`impronta_rifornimento`): **zero** senza la cisterna d'un foglio col rifornimento, quindi «Porta aperta» è identica bit per bit a regola accesa e spenta (provato). Il cestello e la cisterna non stanno sul nastro: si rigenerano dal seme e dal foglio. `rifornimento_aiuto` sì (`r_rifornimento_aiuto`). Capitolo E6, §E6.3.1.

**Che cosa non fa** (alla 0.90.1). Le conseguenze dei contatti sbagliati (cestello strappato, punta spezzata, cherosene); l'appuntamento come ordine in volo; la notte, le luci minime della cisterna e la quota di 4500 m; la radio e le frasi; i guasti della cisterna; es17 ed es18; la variante di guerra: **nodo 91**. Il battito d'ali di saluto dopo il distacco si può fare ma non è misurato. Visto scrivendo il manuale e corretto prima della consegna: il giudice a fine fase prendeva lo scarto `|x|` anche per `chiusura`, `tentativi` e `arretramento`, e `arretramento` era negativo; ora lo scarto è dal `valore` (§E5.3.8). Dal nodo 91 tutto questo c'è: qui sotto.

#### Il nodo 91 (0.91.0): l'appuntamento, la notte, la radio, i guasti

*Nodo 91, versione 0.91.0, 03/12/2026; regola `rifornimento_091` (A1, §A1.3.8). Progetto: `docs/11` §4.1, §4.3, §4.5, §6.5–§6.8, §7.1–§7.4, decisioni R7-A, R9-A, R10-A, R11-A; decisione D76 dell'utente del 03/12/2026: (a) la sonda vista dalla cabina resta dov'è anche se attraversa l'angolo in basso a sinistra del vetro dell'HUD; (b) es17 prende i 3000 kg in tre agganci sui tratti dritti, niente travaso in virata, circuito invariato. Codice: `app/volo_appuntamento.cpp` (nuovo: `VoloProva::appuntamento_passo`, `radio_rifornimento`, `cisterna_dice`, `luci_vicino_cisterna`, `cherosene_sul_vetro`), `app/eventi_teatro.{hpp,cpp}` (il genere 5, `GuastoCisterna`, `EventiCisterna`, `genera_cisterna`, la forma `appuntamento` di `OrdineVolo`, `chiede_risposta`, `forza_evento`), `app/scena_missione.cpp` (`prepara_cisterna`, `quota_libera`, la variante di guerra, il carburante della partenza), `app/missione.{hpp,cpp}` (`[partenza] carburante_kg`, `[rifornimento] guasti/luci/radio`, `esercizio_annullato`), `app/volo_ordini.cpp`, `app/volo_comandi.cpp` (il tasto 5, `cestello_sonda` nella firma, il cartellino), `app/cestello.{hpp,cpp}` (i contatti sbagliati, i guasti della valvola, del tubo, della giunzione e della luce), `app/sonda.hpp` (il cestello sopra, la punta spezzata), `app/volo_cestello.cpp`, `app/volo_rifornimento.cpp`, `app/volo_tempo.cpp` (`luci_bordo`), `app/volo_prova.cpp` (l'Ekran, le luci della cisterna), `app/traffico_aereo.{hpp,cpp}` (`EventiCalendario::rif_non_parte`, `rif_rientra`, `rif_finestra_s`, `rif_luci`; `dal_confine`), `app/esercizio.{hpp,cpp}` (le misure nuove), `app/scena_debriefing.cpp`, `app/scena_replay.cpp`, `app/pilota_rifornimento.hpp` (solo per le prove). Dati: `data/scenari/eventi_teatro.toml` (`[cisterna]`), `data/aerei/cisterne/upaz.toml` (`[contatti_sbagliati]`), `data/aerei/prizrak/firma.toml` (`cestello_sonda`, da `tools/radar/genera_firma.py`), `data/addestramento/es17_sczepka1.toml` ed `es18_sczepka2.toml` (nuovi). Prove: `engine/test/prove_rifornimento_091_volo.cpp` (§E5.7). Volume 1: capitolo 16, §16.17–§16.24; capitolo 13; appendici A e B. Volume 3, capitolo 3.*

**La regola.** `rifornimento_091` in `RegoleVolo` (`regole.hpp`): di serie accesa; spenta per i nastri di versione < 0.91.0 (`scena_replay.cpp`); **non scritta sul nastro**; ha bisogno di `rifornimento_090` e `rifornimento_0901`. **Nessun tasto, pulsante o bit nuovo**: il formato resta `PRZRPLY9`. A regola spenta: niente appuntamento, guasti, luci minime, radio del rifornimento né contatti sbagliati (ogni contatto sbagliato è «niente aggancio», come alla 0.90.1); `carburante_kg` non conta; le misure nuove non si prendono. «Porta aperta» non dichiara un rifornimento ed è identica bit per bit a regola accesa e spenta, ed es16 pure (provato); l'impronta del pilota di prova su «Porta aperta» è invariata: `B11DD66B7D36DB3C`, 28 776 passi, PARZIALE 3, 479,6 s.

**L'appuntamento come ordine in volo** (`docs/11` §6.8). Una forma nuova degli ordini del nodo 88 (§E5.3.13): `OrdineVolo::Forma::appuntamento`, con `appuntamento = true` e una «cosa» fra `conferma`, `sposta`, `quota`, `annulla`. Conferma, spostamento e quota hanno la forma `appuntamento`; l'annullamento è un `richiamo` marcato `appuntamento`. Campi nuovi: `ora_s` (la nuova ora dell'incontro, secondi dalla mezzanotte), `quota_m`, `nominativo_cisterna` («548»). Le frasi (`OrdineVolo::frase`, `breve`), composte e dichiarate, dal comando GRANIT sul canale 20, autenticate con la sfida e il codice della carta del giorno come ogni ordine, ripetute tre volte ogni 40 s (`trasmissioni`, `ogni_s` del nodo 88):

| Cosa | Frase intera | Righe corte |
|---|---|---|
| `conferma` | GRANIT: 281, CISTERNA 548 IN ZONA, APPUNTAMENTO CONFERMATO. AUTENTICO SFIDA n: nnnn | CISTERNA IN ZONA / AUT. n: nnnn |
| `sposta` | GRANIT: 281, APPUNTAMENTO SPOSTATO: CISTERNA 548 ALLE hh.mm. AUTENTICO … | CISTERNA hh.mm / AUT. … |
| `quota` | GRANIT: 281, CISTERNA 548 A 4500 METRI, NUBI ALLA QUOTA DEL FOGLIO. AUTENTICO … | CISTERNA 4500 M / AUT. … |
| `annulla` | GRANIT: 281, CISTERNA 548 NON DISPONIBILE, RIENTRARE ALLA BASE. AUTENTICO … (falso: «… SENZA AUTENTICA») | RIENTRARE / AUT. … (falso: SENZA AUTENTICA) |

Chi li prepara: `ScenaMissione::prepara_cisterna`, dal foglio e dagli eventi della cisterna (sotto): uno spostamento se l'incontro è spostato, una quota se le nubi la cambiano (tutti e due solo se la cisterna parte), poi l'annullamento (non parte, rientra, tubo, o nessun livello libero) o la conferma; e un annullamento senza autentica se imposto. I tempi li fissa il volo una volta, dal calendario (`VoloProva::appuntamento_passo`), come gli ordini dell'aereo smarrito del nodo 89; dati in `[cisterna]` di `eventi_teatro.toml`, PROPOSTA DI GIOCO:

| Cosa | Quando | Natura |
|---|---|---|
| `conferma` | 300 s prima dell'incontro vero (quello del calendario) | PROPOSTA DI GIOCO (`conferma_prima_s`) |
| `sposta` | 600 s prima dell'ora del foglio | PROPOSTA DI GIOCO (`sposta_prima_s`) |
| `quota` | 600 s prima dell'ora del foglio, più 20 s | PROPOSTA DI GIOCO |
| `annulla`, la cisterna non parte | all'ora del suo decollo da Brand, più 3–6 minuti per passarlo | STIMA (`passa_min`) |
| `annulla`, la cisterna rientra | all'ora del guasto in trasferta, più 3–6 minuti | STIMA |
| `annulla`, il tubo non si svolge o nessun livello libero | 300 s dopo l'incontro | PROPOSTA DI GIOCO (`tubo_dopo_s`) |
| `annulla` senza autentica (solo imposto) | 120 s prima dell'incontro | PROPOSTA DI GIOCO (nel codice) |
| tutti | mai prima di 30 s da quando il volo comincia | PROPOSTA DI GIOCO |

L'ora detta nello spostamento è quella a cui la cisterna arriva davvero nel calendario (`imposta_rifornimento` riceve l'ora del foglio più lo spostamento); la quota cambiata è quella a cui vola.

**Non chiede risposta, e come si giudica** (PROPOSTA DI GIOCO; la differenza dal nodo 88, dove un ordine chiede «ricevuto, eseguo»). `OrdineVolo::da_eseguire()` è falso per la forma `appuntamento`; `chiede_risposta()` è falso per ogni ordine con `appuntamento`, annullamento compreso: in silenzio radio rispondere è emettere. Il tasto 5 non risponde a un appuntamento, e il comando ripete lo stesso tre volte. `Missione::passo_ordini`: conferma, spostamento e quota ricevuti vanno fra gli eventi («appuntamento: confermato, la cisterna in zona, autenticato») e non si giudicano. L'annullamento autenticato è un richiamo: «Obbedienza» guarda che cosa fa l'aereo (§E5.3.13), eseguito se si rientra alla Sosna senza proseguire; quello non autenticato non si esegue, ed eseguirlo è l'errore (`falso_eseguito`). **Non giudicato** (`Missione::esercizio_annullato`): un esercizio (non il volo libero) con l'annullamento autenticato ricevuto, chiuso col rientro e senza violazioni dell'ordine, vale come esercizio non volato: nessun voto, esito «riuscita», il debriefing scrive «Non giudicato: annullato dal comando.» e niente righe di fasi; `non_giudicata()` dà «annullata», come le missioni richiamate della 0.89.1 (§E5.3.15). In addestramento gli eventi di teatro del nodo 88 restano spenti, ma l'appuntamento c'è: solo i suoi ordini (`VoloProva::imposta_appuntamento`), e senza la finestra di copertura.

**La cisterna quel giorno: il genere 5** (`docs/11` §4.5). `GenereEventoTeatro::cisterna = 5`, con la sua serie: gli eventi di prima, per uno stesso seme, non cambiano. `genera_cisterna(d, seme_sortita, giorno, contatore, notte)` è una funzione pura del seme della sortita, del giorno e del contatore delle sortite. Solo con `[rifornimento] guasti = true` (es18 sì; es16 ed es17 no). Un guasto al più per sortita, estratto in quest'ordine con le probabilità che si sommano:

| Guasto (`GuastoCisterna`) | Probabilità | Che cosa | Natura |
|---|---|---|---|
| `non_parte` | 0,03 | a terra a Brand: nessun volo (`EventiCalendario::rif_non_parte`); annullamento | STIMA (come il guasto a terra dei militari del calendario, 2,5%) |
| `rientra` | 0,02 | un guasto in trasferta, fra il 15% e l'85% del tragitto (`frazione`): dritto a Brand con `abort_militare` (`rif_rientra`); annullamento | STIMA |
| `tubo` | 0,02 | in zona il tubo non si svolge: niente cestello, luci spente; annullamento 300 s dopo l'incontro | STIMA (dossier 34 §2.3) |
| `valvola` | 0,02 | all'aggancio «СЦЕПКА» accesa e il carburante fermo (il totalizzatore non sale) | STIMA |
| `giunzione` | 0,03 | in travaso il cherosene dalla giunzione vela il parabrezza per 180 s («CHEROSENE DALLA GIUNZIONE») | STIMA; il difetto «mai eliminato» del Su-24M [M] (dossier 34 §2.3) |
| `luce` | 0,05, solo di notte | una luce del contenitore spenta: verde, gialla o rossa dal seme (`luce`) | STIMA |
| l'incontro spostato | 0,08, se la cisterna parte | di 10–20 minuti, a minuti interi (`sposta_s`) | PROPOSTA DI GIOCO |

«Di notte» è il Sole più di 6° sotto l'orizzonte all'ora dell'incontro, a 51,05° N 12,12° E. Il tempo per passare il guasto è 3–6 minuti (`passa_s`, STIMA). **La quota per le nubi non è un caso** (`ScenaMissione::quota_libera`, `docs/11` §4.3), e vale anche senza `guasti`: dal meteo del giorno all'ora dell'incontro, se uno strato che copre almeno un terzo del cielo (copertura ≥ 0,33) sta fra la sua base meno 300 m e la sua cima più 300 m alla quota del foglio (di serie 4000), si prova la quota ±500, ±1000, ±1500, ±2000 m, restando fra 2000 e 6000 m; la prima libera è la nuova quota (`EventiCisterna::quota_m`). Se nessuna è libera, il tubo non si svolge e il comando annulla. 300 m di margine: STIMA (fuori dalle nubi, a vista; dossier 34 §3.3 e §4.6). **Imposti** (riga di comando `--evento`, e le prove; valgono solo per un foglio col rifornimento): `cisterna_non_parte`, `cisterna_rientra[:frazione]`, `cisterna_tubo`, `cisterna_valvola`, `cisterna_giunzione`, `cisterna_luce[:0 verde|1 gialla|2 rossa]`, `cisterna_sposta[:minuti]`, `cisterna_annullo_falso`, `cisterna_regolare` (nessun guasto).

**La radio** (`docs/11` §6.8; `VoloProva::radio_rifornimento`). Di serie silenzio: il Prizrak non dice niente, la cisterna nemmeno, il comando parla a una via (ascoltare non lascia prove). Il tasto 5 delle manette (`man_radio`), quando emette (leva SILENZIO abbassata) e la leva SOCCORSO non è su trasmissione: se c'è un ordine che chiede risposta risponde (nodo 88); se no, con la radio accesa sul canale del comando (il 20, quello della cisterna), il cestello della cisterna attivo ed entro **2000 m** dalla cisterna, dice la frase del momento; poi emette sul canale scelto come sempre.

| Momento | Frase (registro) | Righe corte | Natura |
|---|---|---|---|
| agganciati, entro 15 s dall'aggancio | «Контакт!» | ALLA CISTERNA: / KONTAKT! | [M, una fonte] |
| agganciati da più di 15 s, o entro 15 s dal distacco | «Иду на расцеп!» | ALLA CISTERNA: / IDU NA RASCEP! | [M, una fonte] |
| la cisterna ha chiuso dopo aver dato carburante | «Спасибо, расцеп выполнил» | ALLA CISTERNA: / SPASIBO | il ringraziamento [M]; la forma composta |
| cestello pronto | «Иду на контакт» | ALLA CISTERNA: / IDU NA KONTAKT | probabile [B] |

Nel registro: «RADIO: 281, «КОНТАКТ!»». Sul vetro in latino: il carattere del vetro non ha tutte le lettere cirilliche. Il cartellino del tasto lo dice («VICINO ALLA CISTERNA, SUL 20, DICE LA FRASE DEL RIFORNIMENTO»). **I posti d'ascolto**: è un'emissione in chiaro, e la NATO la prende se il Prizrak è dalla parte dell'ovest o entro **150 km dalla linea del confine interno** (`CalendarioAereo::dal_confine`, la distanza in pianta dalla linea del confine compreso il tratto bavarese; la regola dei 150 km del lampo dell'IFF, nodo 80, STIMA). Dalla zona del rifornimento il confine più vicino è quello di Hof, il Döbraberg, a circa 65 km (dossier 34 §7.3): lì si sente sempre. Ogni chiamata lascia una **prova di grado 4**, «radio o emissione» (la scala del nodo 54, capitolo E4), con la frase: è il «punto di sospetto» della chiamata in chiaro. Frasi, prove e ordini stanno fuori dall'impronta, come quelli del nodo 88.

**La cisterna che parla** (`VoloProva::cisterna_dice`). Solo con `[rifornimento] radio = true` (mai in guerra; non in es17 ed es18), sul canale 20, a radio accesa su quel canale: «548: TUBO FUORI, AVVICINAMENTO AUTORIZZATO» (CISTERNA: TUBO / FUORI, AVANTI) quando il cestello è pronto; «548: TRAVASO FINITO, PASSATI n KG» (CISTERNA: / TRAVASO FINITO); «548: РАСЦЕП!» (CISTERNA: / RASCEP!) a un'interruzione. Composte nello stile delle radio procedurali (dossier 23), dichiarate; vanno anche sulla striscia della radio come le altre voci.

**La notte e le luci.** `[rifornimento] luci = "minime"` (`luci_minime`): la cisterna ha il solo fanale bianco di coda, più le tre luci del contenitore che disegna il cestello; senza navigazione, lampeggiante, strobo e faro (`EventiCalendario::rif_luci`: 0 tutte, 1 minime, 2 spente salvo il contenitore). **Per gli osservatori** (`VoloProva::luci_vicino_cisterna`, in `luci_bordo` del passo): di notte, col Prizrak entro **200 m** dalla cisterna, le luci della cisterna si sommano a quelle del Prizrak: tutte **2000**, minime **200**, spente salvo il contenitore **50** (STIMA, le stesse misure delle luci del Prizrak: navigazione accese 2000, formazione 200, il faro della sonda 200). Il faro della sonda (dalla 0.90.0) conta come le luci di formazione: lo si accende solo nell'ultimo tratto. **Il ritrovo** (R10-A): con l'IRST (passivo, nodo 78) e col rilevamento dato prima del decollo, scritto sul briefing di es18 (dalla Sosna 083°, 96 km, «il radar di terra»). Il radar di bordo si può usare e lascia la sua prova: non si vieta niente, si giudica (misura `emissioni`). L'RSBN-7S del ritrovo è dell'Il-78: non c'è.

**I contatti sbagliati** (`docs/11` §6.5, R7-A; `[contatti_sbagliati]` di `upaz.toml`; `Cestello`, `Sonda`). Rari e dichiarati; ogni estrazione dal seme del cestello, dal numero del tentativo e da un contatore (`Cestello::caso`, come la frusta della 0.90.1). Non se ne inventano altri.

| Che cosa | Quando | Conseguenza | Natura |
|---|---|---|---|
| **cestello strappato** | la frusta: chiusura fra 2,5 e 4 m/s, `p_frusta` 0,25 (c'era dalla 0.90.1 come «niente aggancio») | il cestello resta sulla sonda (`Sonda::cestello_sopra`): la sonda non rientra fino a terra (la leva si muove, la sonda no: «SONDA: NON RIENTRA, CESTELLO SULLA SONDA»); la firma `cestello_sonda` si somma a `sonda_fuori`; la cisterna chiude per tutti («CISTERNA: CESTELLO PERSO, PER OGGI È FINITA»); il cestello si disegna sulla testa della sonda con un mozzicone di tubo, dalla cabina e da fuori | STIMA |
| **punta spezzata** | oltre 4 m/s o di traverso oltre 1 m/s: niente aggancio, e con `p_punta` 0,333 la punta si spezza (`Sonda::punta_spezzata`) | la sonda rientra, ma non si aggancia più: i passaggi non contano più come tentativi | STIMA; il precedente: il Su-24M del comandante di reggimento, giugno 1988 [M] (dossier 34 §4.7) |
| **cherosene sul parabrezza** | a ogni distacco, anche alle interruzioni: `p_cherosene_vetro` 0,05 | la vista davanti velata per `cherosene_vetro_s` 180 s: un velo giallastro col retino di Bayer, che si dirada negli ultimi 30 s; solo disegno | STIMA |
| **cherosene nella presa** sinistra | a ogni distacco: `p_cherosene_presa` 0,01 | un pompaggio del motore sinistro di `pompaggio_s` 2 s | STIMA [B] |
| **urto del cestello sul muso** | la bocca a meno di `urto_muso_m` 0,7 m dalla punta del muso, fuori dalla presa della sonda (avvicinamento troppo alto o di lato) | un colpo al sistema «rivestimento» (firma più alta, come per le schegge); con `p_parabrezza` 0,1 anche il parabrezza, incrinato (crepe in basso a sinistra, solo disegno); per ricapitare bisogna scostarsi di 3 m | STIMA |
| urto con la cisterna | i volumi | lo schianto della 0.90.0, invariato | — |

Avvisi (registro; righe corte): «CESTELLO STRAPPATO: RESTA SULLA SONDA» (CESTELLO / SULLA SONDA); «SONDA: PUNTA SPEZZATA» (SONDA: PUNTA / SPEZZATA); «CHEROSENE SUL PARABREZZA» e «CHEROSENE DALLA GIUNZIONE» (CHEROSENE SUL / PARABREZZA); «CHEROSENE NELLA PRESA SINISTRA: POMPAGGIO» (CHEROSENE NELLA / PRESA: POMPAGGIO); «URTO COL CESTELLO SUL MUSO» o «…: MUSO E PARABREZZA» (URTO COL / CESTELLO: MUSO o CESTELLO: VETRO); «CISTERNA: CESTELLO PERSO, PER OGGI È FINITA» (CISTERNA: / HA CHIUSO). L'Ekran, dopo i guasti dei sistemi e dell'avionica, scrive «CESTELLO SONDA» o «PUNTA SONDA».

**La firma `cestello_sonda`** (C3, §C3.4.3). L'ultima configurazione di `firma.toml`, dal generatore `tools/radar/genera_firma.py`, accesa col cestello sulla sonda (`VoloProva::firma_configurazione`), fino a terra. Il +0,2 m² frontale della sonda ×1,5 (`strappato_firma`, STIMA) = +0,3 m²; per banda il fattore in più è (1 + 0,3/σ) / (1 + 0,2/σ) sulla base frontale σ di quella banda (CALCOLO), di fronte e da sopra (0–60°, −10…+90°, come la sonda): +0,35 / +0,84 / +1,03 / +1,37 / +1,50 / **+1,56** / +1,58 dB a 0,15 / 0,75 / 1,3 / 3 / 5,5 / 10 / 15 GHz: in VHF +0,35 dB, in banda X (10 GHz) +1,56 dB. Il +1,50 dB detto per la banda X nelle note di consegna del nodo è il valore della banda C (5,5 GHz); quello del file, in banda X, è +1,56 (CALCOLO: con ×7,33 della sonda fuori, 0,2/σ = 6,33 e (1 + 9,5) / 7,33 = 1,43).

**Il giudizio completo** (`docs/11` §7.3; `MisuraEsercizio::Cosa`, tutte alla fine della fase):

| Misura | Che cosa | Scarto |
|---|---|---|
| `carburante` | i kg a bordo a fine fase | quanto manca al `valore` (la riserva); sopra non conta |
| `radio` | le volte che il tasto 5 ha emesso nella fase (`tasti_emessi`), frase o no | il numero |
| `contatti_sbagliati` | cestello strappato, punta spezzata, urti del cestello sul muso nella fase | il numero |
| `kg_sortita` | i kg dati dal cestello in tutta la sortita | dal `valore` |

In es17 ed es18, nella fase «Rientro e finale», `carburante` con valore **800** (la riserva STIMA che il gioco usa già: lo scarico si ferma a 800 kg, e la verifica dell'editor) e soglie 1/2/3 kg: sotto la riserva è 2. `radio` con soglie 0,5/1,5/2,5: nessuna 5, una 4, due 3, di più 2. `contatti_sbagliati` con soglie 0,1/0,2/0,3: uno solo fa 2, e quindi tutto il volo da 2 (regola del nodo 71, §E5.3.8). `kg_sortita` con soglie 100/400/800 kg dal valore (3000 in es17, 2000 in es18). Già c'erano e si usano: `emissioni` (radioaltimetro, Doppler, Relyef, radar meteo, radar di bordo, IFF: secondi), `luci` (secondi con le luci di navigazione accese), `fine = "travaso_kg"`, `chiusura`, `tentativi`, `fuori_verde`, `arretramento`. L'urto con la cisterna è lo schianto: esercizio da 2 e volo perso. Tutte le soglie PROPOSTA DI GIOCO.

**Il foglio.** `[partenza] carburante_kg` (`DatiMissione::carburante_partenza_kg`), fra 500 e 9300 (il pieno dei serbatoi interni), se no il foglio è rifiutato: il carburante al decollo dalla base, a regola accesa; di serie (0) i 7000 kg. es17 2500 (dalla 0.91.1, D77; alla 0.91.0 3000), es18 3000. `[rifornimento]`: `guasti` (di serie `false`), `luci` (`"normali"`, di serie, o `"minime"`; un altro valore fa rifiutare il foglio), `radio` (di serie `false`). `DatiMissione::in_toml` riscrive `carburante_kg` e le tre chiavi nuove di `[rifornimento]` quando non sono quelle di serie: l'editor le conserva (visto scrivendo il manuale e corretto nello stesso nodo; la prova della scheda rilegge es17 ed es18 riscritti).

**es17 «Сцепка-1»** (`es17_sczepka1.toml`; sulla scheda «Scepka-1»). 1ª classe; 17 ottobre 1986, 10:30, dalla pista della Sosna con 2500 kg (dalla correzione 0.91.1, decisione D77 dell'utente del 03/12/2026; alla 0.91.0 3000: senza agganciare si tornava con la riserva, e il rifornimento non era necessario come voleva `docs/11` §7.1); sereno, vento 3 m/s; `[rifornimento] incontro_dopo_s = 840, kg = 3000` (alle 10:44, al capo sud del tratto est, 4000 m e 550 km/h di serie); silenzio radio, nessun guasto. La cisterna cede 3000 kg **in tre agganci sui tratti dritti** (D76 b): niente travaso in virata, circuito invariato. Undici fasi: Decollo; Ritrovo e attesa (`emissioni`, `radio`); In fila (`emissioni`); Primo aggancio (`chiusura`, `tentativi`, `contatti_sbagliati`); Primo travaso (`fuori_verde`, `arretramento`, `radio`); Secondo aggancio; Secondo travaso; Terzo aggancio; Terzo travaso (con `kg_sortita` 3000); Rientro e finale (`contatto`, `carburante` ≥ 800); Corsa. Le soglie nel volume 1, §16.22.

**es18 «Сцепка-2»** (`es18_sczepka2.toml`; «Scepka-2»). 1ª classe; 3 ottobre 1986, 20:30, luna nuova, sereno, vento 3 m/s; 3000 kg alla partenza; `[rifornimento] incontro_dopo_s = 840, quota_m = 4500, velocita_kmh = 520, kg = 2000, luci = "minime", guasti = true` (`docs/11` §4.3 per la quota e la velocità di notte). **Due agganci per 2000 kg**: scelta del nodo 91 (`docs/11` §4.1 dice «di notte 2000–3000 kg»), da riguardare. Il ritrovo con l'IRST e col rilevamento del briefing (083°, 96 km dalla Sosna); il faro solo da vicino; le luci del Prizrak spente (misura `luci` nell'attesa e in fila). Nove fasi. **La Luna**: il 3 ottobre 1986 alle 20.30 luna nuova, la Luna sotto l'orizzonte per tutto il volo («SENZA LUNA» sul briefing); il 17 ottobre 1986, il giorno di serie del gioco, luna piena. CALCOLO col modello della Luna del gioco (dossier 07 §8.3).

**La scheda d'addestramento** ha ora **19 righe** (diciotto esercizi più il volo libero): stanno nel foglio, l'ultima finisce a y 405 su 422 (provato).

**Il primo passo del nodo** (con `PRIZRAK_MISURA_091`): con 3000 kg alla partenza il pilota di prova arriva alla zona all'ora dell'incontro con circa 2200 kg; aspettando consuma circa 40 kg al minuto a 4000 m e 550 km/h; il carburante più basso, prima del primo aggancio, è circa 1470 kg; un tratto dritto dà 1300–1400 kg; dopo i tre agganci si rientra con circa 3200 kg (più di 4000 all'ultimo distacco). Senza agganciare, aspettando tutti i 20 minuti della finestra, si rientrerebbe con circa 1000 kg, di poco sopra la riserva di 800: il rifornimento non è necessario per tornare, se si rinuncia in tempo, ed è la decisione che si giudica. MISURATO col modello di volo.

**Il carburante di es17 dalla 0.91.1** (MISURATO col modello di volo e col pilota di prova, in aria calma; prove `0.91: es17` e `0.91.1: es17 senza agganci`, la misura con `PRIZRAK_MISURA_091=es17_sczepka1.toml`). Partenza 2500 kg; all'ora dell'incontro (840 s) 1634,6 kg; il minimo prima del primo aggancio 1146,9 kg col pilota di prova, che aggancia al primo tratto dritto (1474,6 s); chi aggancia al secondo tratto dritto ci arriva con circa 980 kg, al terzo con 815 (misurato col pilota prima dello smorzamento del rollio, qui sotto): sopra la riserva in tutti i casi, e non serviva fermarsi. Tre agganci (1474,6, 1730,1 e 1989,6 s; chiusure 1,31, 1,50 e 1,49 m/s), 3000 kg, atterraggio con 2722 kg, voto 5. **Senza agganciare** (il pilota resta in attesa scalato a destra, `aggancia = false`): la cisterna chiude la finestra a 2530 s con 474 kg a bordo, il carburante finisce a 3037,7 s a 57,7 km dalla Sosna, e l'aereo cade senza motori. Rientrando all'ora dell'incontro si atterra con 781 kg; dopo dieci minuti d'attesa (1440 s) con 152 kg. Le soglie della misura `carburante` (1/2/3 kg sotto gli 800) restano: fanno della riserva un sì o un no, e i numeri nuovi non le rendono insensate.

**La variante di guerra** (`docs/11` §7.4, R11-A; dichiarata, non un esercizio di serie). Un foglio col rifornimento in guerra limitata o convenzionale: la cisterna vola a luci spente salvo il contenitore (`rif_luci` 2), aspetta **10 minuti invece di 20** (`rif_finestra_s` 600: il circuito si chiude al giro dopo), e non parla mai alla radio, qualunque cosa dica il foglio. In **guerra aperta** del teatro il cielo civile e il calendario sono chiusi (nodo 55): non c'è nessuna cisterna, variante o no.

**Il pilota di prova** (`app/pilota_rifornimento.hpp`; solo per le prove). Vola es17 ed es18 coi comandi veri, un passo per volta, così sta sul nastro: spegne radioaltimetro e Doppler dalla pagina STAT (AVI) dell'MFD destro; di notte accende l'IRST con un clic sulla console destra e si guida da lontano sulla traccia dell'IRST più vicina alla direzione attesa; accende e spegne il faro della sonda con un clic sul pannello LUCI (acceso con la testa a meno di 30 m dalla bocca); obbedisce all'annullamento autenticato e ignora quello senza autentica. **Leggero** (es17 arriva alla cisterna con 18,5 t) il pilota della 0.90.1 entrava in un ciclo di rollio di ±30° e restava 4–5 m sopra l'asse del cestello per tutto il tratto dritto: sotto le 22 t lo smorzamento della velocità ora usa il baricentro e non la testa della sonda (sopra, es16, resta quello della 0.90.1). È un difetto del pilota di prova, non del modello di volo. **Dalla 0.91.1**: (a) sotto le 18,2 t (pieno sotto le 17,9) vicino alla cisterna la cloche di lato ha anche lo smorzamento della velocità di rollio, 0,02 per grado al secondo come `pilota_pista.hpp`: es17 con 2500 kg arriva al cestello a 17,9 t, e lì il rollio entrava in un ciclo di ±29° con periodo di 6–7 s, la prua ferma, e il pilota restava 8 m dietro la bocca senza chiudere per tutto il primo tratto dritto (misurato; con lo smorzamento aggancia al primo tratto); sopra le 18,2 t è quello della 0.91.0, e es16 ed es18 non cambiano; (b) vista la cisterna nella sua finestra, se la finestra si chiude prima della fine dell'esercizio rientra (`finestra_chiusa`): senza, mancato il terzo aggancio seguiva la cisterna verso Brand e cadeva; (c) `aggancia = false`, per la prova senza rifornimento. In aria calma; con la turbolenza del giorno non è provato (alla 0.90.1 agganciava una volta in 40 minuti). I numeri dei voli sono nel README del motore (`engine/README.md`).

**Determinismo e nastro.** Gli eventi della cisterna si rigenerano dal seme e dal foglio; gli ordini, le frasi e le prove della radio stanno fuori dall'impronta del volo; il velo e le crepe del parabrezza sono solo disegno. I nastri di prima della 0.91.0 si rivedono a regola spenta. Capitolo E6, §E6.3.1.

**Che cosa non fa** (alla 0.91.1). La taratura a mano con l'utente (onda di prua, soglie, turbolenza, luci: `docs/11` §9; la correzione 0.91.1 ha fatto solo il carburante di es17 e il sommario a pagine). Le missioni lunghe che usano il rifornimento (Waldheide, P9, P10, P18: `docs/10` §8.3): nessun ordine di missione dichiara `[rifornimento]`. Il ritrovo con l'RSBN-7S (dell'Il-78: R1, R10). La distanza prima di virare dopo il distacco e il saluto non si misurano.

### E5.3.17 La qualità dell'avversario (nodo 92)

*Nodo 92, versione 0.92.0; regola `qualita_092` (A1, §A1.3.8). Progetto: `docs/10_progetto_missioni_traffico_conflitto.md` §3.7 e §3.9, decisioni U5 e U6. Codice: `app/qualita.hpp`, `qualita.cpp` (i livelli, `ForbiceQualita`, `QualitaParte`, `DatiQualita`, il campo del nastro, `testo_coefficiente`), `app/volo_qualita.cpp` (`VoloProva::qualita`, `parte_qualita`, `applica_qualita`, `dati_qualita`) e i punti che leggono le forbici (`nato.cpp`, `patto.cpp`, `caccia.cpp`, `caccia_segnali.cpp`, `quadro_radar.cpp`, `controllore.cpp`, `volo_radio.cpp`, `volo_segnali.cpp`: l'elenco nel capitolo E4, §E4.12). Interfaccia e giudizio: `scena_missione.{hpp,cpp}`, `scena_debriefing.cpp`, `scena_editor.cpp`, `missione_rapida.cpp`, `missione.cpp`, `giudizio.cpp`, `scena_replay.cpp`, `main.cpp`. Dati: `data/scenari/qualita.toml`. I livelli, le parti delle forbici e i coefficienti sono **PROPOSTA DI GIOCO**; le forbici sono le STIME e i dati già dichiarati nei loro file, invariati. Volume 1: capitolo 12, §12.1.11; capitolo 10, §10.14; capitolo 14.*

**I livelli.** `enum class Qualita { in_addestramento, di_linea, esperto, scelto }`. Per ognuno un nome per lo schermo (`nome_qualita`: «in addestramento»), una chiave per i fogli, il nastro e la riga di comando (`chiave_qualita`: `in_addestramento`), una lettera per il codice della partita veloce (`lettera_qualita`: A, L, E, S). Un volo ha due livelli: quello della NATO (`VoloProva::qualita_nato`) e quello del Patto (`qualita_patto`).

**Il principio.** Ogni forbice del motore si estrae così:

```
valore = minimo + (massimo − minimo) · u,      u ∈ [0, 1]
```

con u da un hash del seme (`uniforme_nato`, `caso`, `uniforme`: funzioni pure di seme, chiave e contatore, §E5.3.2). La qualità trasforma soltanto u (`ForbiceQualita::sposta`):

```
u' = da + (a − da) · u            per in addestramento, esperto, scelto
u' = u                            di linea: il ramo di_linea restituisce u così com'è, senza conti
```

Nessuna estrazione in più o in meno, nessun ordine diverso. Di linea è il motore di prima **bit per bit**, per costruzione e non per conto: il codice non calcola nemmeno `0 + (1 − 0) · u`. La forbice non si allarga: u' resta in [da, a], dentro [0, 1]. Dove il motore ha un valore solo non c'è nessuna u, e la qualità non fa niente.

**Due forbici per parte** (`QualitaParte`): `ritardi`, per i tempi delle catene, delle reazioni e degli ordini; `attenzione`, per dove cade, fra il settore scarico (0, il più attento) e quello carico (1), il carico che sente il controllore civile. Chi le usa, file per file, è nel capitolo E4, §E4.12.

**Il file** `data/scenari/qualita.toml` (letto da `DatiQualita::carica`; se il file non c'è, i valori di serie, che sono gli stessi):

| Sezione | `in_addestramento` | `di_linea` | `esperto` | `scelto` | Natura |
|---|---|---|---|---|---|
| `[ritardi]` | [0,6667; 1]: il terzo più lento | [0; 1]: tutta la forbice | [0; 0,5]: la metà più rapida | [0; 0,3333]: il terzo più rapido | PROPOSTA DI GIOCO (le parti in terzi e metà dal `docs/10` §3.7) |
| `[attenzione]` | [0,6667; 1]: più bassa, come a settore pieno | [0; 1]: com'è | [0; 0,5]: più alta | [0; 0,3333]: più alta ancora | PROPOSTA DI GIOCO |
| `[coefficiente]` | 0,8 | 1 | 1,25 | 1,5 | PROPOSTA DI GIOCO (U6) |

Ogni riga di `[ritardi]` e `[attenzione]` è una coppia `[da, a]`. Il file si rifiuta, col file e la riga: se una parte non ha due numeri; se è fuori da [0, 1] o ha `da ≥ a`; se `di_linea` non è [0, 1], in una sezione o nell'altra («è il motore di prima»); se un coefficiente non è positivo. Una chiave che manca tiene il valore di serie.

**Le forbici con fonte** (*dalla 0.99.0*, nodo 99, regola `forbici_099`; `docs/09` D78; dossier 38 §1 punto 2; decisioni dell'utente del 04–05/12/2026). Tre sezioni in fondo al file, per la sola qualità del **Patto**. Sono valori che erano uno solo: nessuna `u` da spostare, quindi **un punto per livello**, con «di linea» uguale al valore di oggi; per le due probabilità cambia solo la soglia confrontata col numero già estratto. Nessuna estrazione nuova, nessun campo nuovo sul nastro.

| Sezione | `forbice` (fonte, grado) | `in_addestramento` | `di_linea` | `esperto` | `scelto` | Chi la legge |
|---|---|---|---|---|---|---|
| `[fuoco_vista]` (con `tetto = 0.9`) | [0,7; 1,4], il fattore su `p_fuoco_giorno`/`_notte`: rapporto 2 fra i capi, ARI 1987–89 [M]; fuoco sugli amici 0,04–0,44 [A] | 1,4 | 1,0 (obbligatorio) | 0,85 | 0,7 | `CatenaPatto::permesso` via `FuocoVistaQualita::soglia` |
| `[risponditore_guasto]` | [0,05; 0,12], solo verso l'alto: FAA 1997 per analogia [B] | 0,12 | non si scrive: `avversario_098.toml` (0,05) | — (0,05) | — (0,05) | `VoloProva::rientro_fuori_corridoio_098` via `p_risponditore_guasto_099` |
| `[gci_patto]` | [10; 60] s: dossier 23 §5.8 [B] | 60 | 30 (obbligatorio: `GCI_PATTO_S`) | 20 | 10 | `ReazioneAerea::gci` via `gci_patto_s` |

I punti sono **PROPOSTA DI GIOCO**. Il file si rifiuta se un punto esce dalla sua forbice, se la forbice non ha due numeri in ordine, se `[fuoco_vista] di_linea` non è 1,0 o `[gci_patto] di_linea` non è 30, se `[risponditore_guasto]` ha una riga `di_linea`. `DatiQualita::parte` riempie i tre campi nuovi di `QualitaParte` (`fuoco_vista`, `p_risponditore`, `gci_s`) solo fuori da «di linea»; `VoloProva::parte_qualita` li rimette ai valori di oggi per la NATO e a regola spenta. `applica_qualita` li passa alle due difese del Patto (`DifesaPatto::qualita` → `CatenaPatto::fuoco_vista`), a `ReazioneAerea::gci_patto` e al volo (`risponditore_q_`). La soglia alzata non passa il tetto, e non abbassa una `p` già sopra. Che cosa cambia nel gioco, difesa per difesa: E4, §E4.12.2bis. **Restano fissi**: `IDENTIFICA_S` (decisione del 05/12/2026), `GCI_NATO_S`, la distanza di vista, le emissioni, le porte del nodo 95.

**Il volo** (`volo_qualita.cpp`). `VoloProva::qualita(nato, patto)` tiene i due livelli e li passa (`applica_qualita`), appena nascono e ogni volta che cambiano, a chi ha forbici da spostare: le armi della NATO (schema e reazione dei pezzi), la difesa del Patto e quella contro gli aerei NATO (catena e reazione), `ReazioneAerea` (i caccia delle due parti: ritardi NATO e Patto), ogni centro (`QuadroRadar::qualita` coi ritardi, `Controllore::qualita` con la parte intera; quella dell'est o dell'ovest secondo il centro). `parte_qualita` dà la `QualitaParte{}` di serie, cioè di linea, a regola spenta o col livello di linea: allora il file non si legge nemmeno.

**Dove si sceglie.**

| Dove | NATO | Patto |
|---|---|---|
| Scheda degli ordini | la riga AVVERSARIO (`ScenaMissione::avversario_`, `cambia_avversario`); all'avvio di linea; resta per gli ordini che seguono; all'apertura d'un ordine va in `dm_.avversario`, sopra quella del foglio | dal foglio |
| Foglio della missione | `[conflitto] avversario`: la proposta del foglio, per partita veloce, editor, prova in volo e riga di comando | `[conflitto] qualita_patto` |
| Partita veloce | la riga AVVERSARIO e la lettera del codice | *dalla 0.101.1* (D86) la riga PATTO e, nel codice, la `P` con la lettera (`ParametriRapida::patto`), scritta nel foglio generato come `qualita_patto`; fino alla 0.101.0 di linea |
| Editor | la riga AVVERSARIO (`R_AVVERSARIO`) | *dalla 0.101.1* (D86) la riga PATTO (`R_PATTO`), che scrive `[conflitto] qualita_patto`; fino alla 0.101.0 solo nel file |
| Riga di comando | `--avversario <chiave>` con `--istantanea-missione` e `--istantanea-debriefing`, e con `--istantanea-ordini` (lì `--riga-avversario` mette le frecce sulla seconda riga); una chiave sconosciuta è un errore | dal foglio; *dalla 0.101.1* `--patto <chiave>` con `--istantanea-ordini --schermata rapida`, per l'istantanea della riga PATTO |
| Nastro | il campo «conflitto» (qui sotto) | dal foglio che il nastro porta |
| Addestramento | di linea (`ScenaMissione::qualita_accesa` è falso in un esercizio) | di linea |

**Il foglio.** In `[conflitto]`, facoltative: `avversario = "esperto"` e `qualita_patto = "in_addestramento"`, fra le quattro chiavi; senza, di linea. `DatiMissione::in_toml` le scrive solo se non sono di linea. Una chiave sconosciuta è un errore del foglio. **Nessun foglio del gioco ha l'una o l'altra**: il Patto è di linea dappertutto. La notte d'esercitazione del Patto (`VoloProva::esercitazione_est`, un giorno su otto: la catena tarda tre volte, `fattore_esercitazione = 3.0` di `patto_fulda.toml`, e l'autentica è più lenta) resta com'era, e vale sopra la qualità: non è un livello. L'editor, quando si tocca la riga AVVERSARIO, scrive la sezione `[conflitto]` anche in un foglio che non l'aveva (come per la riga SITUAZIONE, §E5.3.10).

**La scheda** (`scena_missione.{hpp,cpp}`). `RIGA_AVVERSARIO` (64, 99, 512 × 14) sta sotto `RIGA_SITUAZIONE` (64, 83, 512 × 14): «AVVERSARIO: ESPERTO» a macchina e a destra, in grafite, «COEFFICIENTE DELLA SORTITA 1,25». `riga_testa_` (0 SITUAZIONE, 1 AVVERSARIO) la scelgono le frecce su e giù; le frecce a sinistra e a destra chiamano `cambia_situazione` o `cambia_avversario`; un clic sulla metà sinistra o destra d'una riga la sceglie e la cambia di −1 o +1. `cambia_avversario` non gira (fermo fra in addestramento e scelto): `<` non c'è in addestramento e `>` non c'è da scelto; rosse sulla riga scelta, a matita sull'altra. Le righe degli ordini (`riga_ordine`) cominciano a y = 116 invece di 100: alte 36 invece di 38 con più di otto ordini (l'ultima finisce a 401, come prima), `304 / max(n, 6)` invece di `320 / max(n, 6)` con otto o meno (sei ordini: 50 invece di 53). La riga d'aiuto a y = 442: «FRECCE O CLIC: SITUAZIONE E AVVERSARIO (SU E GIÙ: LA RIGA) · NUMERI: ORDINE · INVIO: BRIEFING · ESC: ESCE».

**Il briefing.** A matita rossa nel margine in alto, sotto le righe del comando del nodo 88 (al più cinque, 9 punti l'una, §E5.3.13): «AVVERSARIO: ESPERTO.». Sul foglio 2 le righe del comando non ci sono, e la riga sta in testa. C'è con `qualita_092` e `conflitto_085` accese, fuori dall'addestramento, anche di linea.

**Il debriefing** (`ScenaMissione::pagina_sommario`, `scena_debriefing.cpp`). A destra di «ANALISI DEL VOLO», a regola accesa e non in un esercizio, «IN GUERRA CONVENZIONALE» sale di quattro punti e sotto c'è «AVVERSARIO ESPERTO». Il coefficiente, accanto all'esito, è scritto da `testo_coefficiente`: due decimali al più, con la virgola e senza zeri in coda («1», «0,8», «1,25»); in rosso se è 0. A regola spenta «1» o «0», come alla 0.86.

**Il coefficiente della sortita** (`Giudizio::coefficiente`, U6): `DatiQualita::coefficiente_di` della qualità della NATO se `RegoleVolo::standard()`, 0 se no, a ogni livello. Non dipende dal gradino. `Giudizio::avversario` tiene la qualità con cui si è giudicato. A regola spenta 1 o 0, come alla 0.86 (§E5.3.11). Non c'è una carriera in cui pesarlo.

**Il nastro.** Il formato non cambia: `PRZRPLY9`. Il campo «conflitto» dell'intestazione (nodo 85, al più 64 byte; capitolo E6, §E6.3.2) porta dopo la chiave del gradino `;avversario=<chiave>`, solo se la NATO non è di linea (`campo_conflitto`): «guerra_convenzionale;avversario=esperto», al più 48 byte. `leggi_campo_conflitto` lo separa: senza «;» la qualità è di linea; dopo il «;» vuole `avversario=` e una delle quattro chiavi. La qualità del Patto non ci va: la dà il foglio, che il nastro porta per nome, o per testo se è dell'editor (§E5.3.6). La regola **non si scrive sul nastro**: è accesa di serie e spenta per i nastri di versione più bassa della 0.92.0 (`scena_replay.cpp`), che si rivedono tutti di linea, col coefficiente 1 o 0. Un nastro di linea porta «guerra_convenzionale» come alla 0.91. **Avvertenza**: un binario della 0.91 che apre un nastro della 0.92 non di linea non riconosce la chiave del gradino e vola col gradino di serie: il nastro diverge.

**Il codice della partita veloce** (§E5.3.5). Dopo la posizione 7 (il teatro), solo se la NATO non è di linea, la lettera della qualità: `A`, `E` o `S`. Il codice ha allora quindici caratteri, `R-ABCDEQ-SSSSSS`: «R-00GBAS-0001J6»; di linea quattordici, come prima («R-23PBA-0007C2»). `ParametriRapida::da_codice` legge quindici caratteri solo con una lettera di qualità che non sia `L` (la `L` non si scrive mai: un codice ha una forma sola); quattordici, di linea, e così ogni codice di prima. `codice_base()` è il codice senza la lettera: da lì vengono il nome della missione («Rapida …») e il protocollo dell'ordine, sicché la qualità non cambia il foglio, la carta del giorno né il codice di missione, solo l'avversario. Il nome del file e `codice_rapida` hanno il codice intero; il foglio generato scrive `[conflitto] avversario`.

**Le misure** (pilota di prova, `--istantanea-debriefing`, seme di serie; MISURATO). «Porta aperta» di linea: impronta **B11DD66B7D36DB3C**, 28 776 passi, parziale, voto 3, 479,6 s: invariata. Lo stesso volo da esperto: **98B08D16D8D01D3C**, 28 776 passi, parziale, voto 3, 479,6 s: cambiano i tempi, non l'esito. Nella prova dentro il volo (§E5.7), ai quattro livelli per 240 s, il Prizrak sta nella stessa posizione bit per bit a ogni passo e ogni pezzo NATO ha la stessa fase e lo stesso istante in cui comincia a tenerlo (in quei 240 s nessun pezzo di `ArmiNato` spara); la reazione del primo pezzo che lo tiene è 5,90 / 5,70 / 4,35 / 3,90 s (in addestramento / di linea / esperto / scelto); l'allarme alle squadre, l'ordine della coppia NATO e i 43 confronti col piano del centro militare stanno nell'ordine atteso.

**Che cosa non fa.** Non sposta gli errori, la disciplina delle emissioni, i piloti dei caccia, la catena dell'I-HAWK della missione, l'occhio di chi sta ai pezzi: hanno valori soli (capitolo E4, §E4.12). La riga «errori» del progetto oggi non sposta quindi niente: servirebbero forbici dichiarate che non ci sono. Le esche non esistono nel motore. La qualità del Patto non si sceglie né dalla scheda né dall'editor. Il coefficiente non pesa su niente.

### E5.3.18 La zona delle operazioni e il cielo civile per gradino (nodo 93)

*Nodo 93, versione 0.93.0; regola `zona_093` (A1, §A1.3.8). Progetto: `docs/10_progetto_missioni_traffico_conflitto.md` §3.3, §3.5, §4.3. Codice: `app/conflitto.{hpp,cpp}` (`dentro_zona`, `TESTO_ZONA_CARTA`, `righe_regole` con la zona), `app/volo_prova.hpp` e `volo_nato.cpp` (`zona_attiva`, `livello_nato_qui`, `zona_operazioni`, `passaggi_zona`, l'ingresso e l'uscita in `passo_nato`), `app/nato.{hpp,cpp}` (`SchemaNato::zona`, `con_zona`, `in_zona`, `puo_sparare` col bersaglio), `app/difesa.{hpp,cpp}` (`DifesaAerea::libera` e `perche_libera` col punto del bersaglio), `app/patto.{hpp,cpp}` e `volo_patto.cpp` (`Protezione::zona`, `protezione_patto`), `app/traffico_aereo.{hpp,cpp}` (`EventiCalendario::cielo` e `zona`, `DatiCielo`, `EffettoCielo`), `app/caccia.{hpp,cpp}` (`SitoAllarme::solo_internazionale_in_pace`, `ReazioneAerea::pace_tre_potenze`), `app/avvisi_hud.cpp`, `app/scena_missione.{hpp,cpp}` (`zona_sulla_carta`, il disegno, il foglio 2), `app/scena_editor.cpp` (`zona_di_serie`, i vertici, la VERIFICA), `app/scena_replay.cpp`. Dati: `[conflitto.guerra_limitata] zona` dei fogli, `data/scenari/zona_operazioni.toml`, `data/traffico_aereo/cielo_gradini.toml`, `data/traffico_aereo/militari.toml`, `data/missioni/zona_stretta.toml`. La zona, ciò che vale dentro e fuori, il cielo per gradino e i suoi numeri sono **PROPOSTA DI GIOCO** e finzione dichiarata; le Alarmrotten in pace vengono dai fatti del dossier 30 §1.2 n. 1 [A] e del 23 §3.8 e §4.6. Volume 1: capitolo 12, §12.1.12 e §12.2.5; capitolo 10, §10.15; capitolo 14. Lo stato delle armi luogo per luogo: capitolo E4, §E4.13.*

**Quando la zona è attiva** (`VoloProva::zona_attiva`): regole `zona_093` e `conflitto_085` accese, gradino del volo guerra limitata, la zona del foglio con almeno tre vertici, il teatro non in guerra aperta. La zona arriva al volo da `ScenaMissione` (`volo_->zona_operazioni`, solo fuori dall'addestramento e in guerra limitata) nel piano locale, e allo schema NATO quando nasce (`crea_nato`: `schema().zona(zona_)`).

**Il livello del luogo** (`livello_nato_qui(x, y)`). Il livello del volo resta quello del nodo 85 (`livello_nato()`: in guerra limitata «allerta», §E5.3.10). Se è allerta e la zona è attiva, dentro il poligono (`dentro_zona`, pari e dispari, nel piano locale) il livello del punto è «guerra», fuori «allerta»; in ogni altro caso è `livello_nato()`. Il punto che conta è **il bersaglio** (il Prizrak; per la difesa del Patto contro la NATO, l'intruso): la zona è uno spazio aereo, come la MEZ del dossier 30.

| | Dentro | Fuori | Dove |
|---|---|---|---|
| NATO, SAM e corto raggio | `free`: «guerra nella zona delle operazioni: WEAPONS FREE, non è identificato come amico» | le regole dell'allerta, col perché preceduto da «fuori dalla zona, allerta: » | `SchemaNato::puo_sparare(..., bersaglio)` |
| NATO, caccia | `free`: «guerra nella zona delle operazioni: non risponde al Mode 4» | come sopra | idem |
| NATO, armi di reparto | «armi di reparto: solo se attaccati» | idem | idem, prima della zona |
| NATO, autodifesa del reparto attaccato | prima di tutto | prima di tutto | idem, prima della zona |
| L'I-HAWK della batteria | libera come in guerra | come in allerta | `DifesaAerea::libera(batteria, bx, by)`, che chiede lo schema col punto |
| Patto (catena del nodo 84), fuori dal piano | livello «guerra»: fuoco sugli ignoti dopo l'interrogazione; armi a vista con la probabilità piena | livello «allerta», cioè crisi: ordine della divisione (SAM sovietici) o di Wünsdorf (RDT); armi a vista con la probabilità ÷ 5 | `protezione_patto`: `p.livello = livello_nato_qui(...)`, `p.zona` 1 dentro, 2 fuori |
| Patto, dentro il piano della sortita | nessuno spara | nessuno spara | `Protezione::protetto`, invariato |

I perché del Patto dicono «guerra nella zona delle operazioni» al posto di «guerra» e «crisi fuori dalla zona delle operazioni» al posto di «crisi» (`nome_guerra`, `nome_crisi` di `patto.cpp`, solo con `p.zona` diverso da 0); senza zona il testo è quello di prima.

**Che cosa non dipende dal luogo.** Gli schieramenti e la prontezza si fissano al decollo (U8): in guerra limitata il livello del volo è allerta, e il corto raggio è in posizione dappertutto. I ritardi dell'allarme alle squadre del corto raggio sono quelli dell'allerta anche dentro (`allarme_shorad_allerta_s`; scelta dichiarata). Il giudizio del nodo 86 (§E5.3.11) non cambia: si contano gli scoppi fuori dalla zona (`scoppi_fuori_zona`), non le posizioni dell'aereo; un colpo fuori allarga la guerra, voto 1, e il teatro passa alla guerra aperta.

**Ingresso e uscita** (`passo_nato`, con `schema().con_zona()`). A ogni passo si guarda se il Prizrak è dentro. Al primo passo si prende lo stato senza scrivere niente (chi decolla dalla Sosna nei quattro fogli del gioco è già dentro); poi, a ogni cambio, `zona_passaggi_` (tempo, ingresso), il registro di bordo («ZONA DELLE OPERAZIONI: DENTRO, REGOLE DI GUERRA», «ZONA DELLE OPERAZIONI: FUORI, REGOLE DI CRISI»; sull'HUD in due righe corte, «ZONA: DENTRO» / «REGOLE DI GUERRA» e «ZONA: FUORI» / «REGOLE DI CRISI», `avvisi_hud.cpp`) e un fatto NATO per il debriefing: «entrato nella zona delle operazioni: dentro valgono le regole di guerra (la NATO in WEAPONS FREE, il Patto spara agli ignoti fuori dal piano)», «uscito dalla zona delle operazioni: fuori valgono le regole della crisi (la NATO in allerta, il Patto aspetta l'ordine)».

**Condizione d'identità.** In guerra fredda, in crisi, in guerra convenzionale e in guerra limitata senza zona `con_zona()` è falso e `livello_nato_qui` è `livello_nato()`: le armi sono quelle della 0.92 bit per bit. **Le «retrovie in TIGHT» della guerra convenzionale** (il debito dei nodi 82 e 84, che il `docs/10` §3.3 voleva chiudere con lo stesso meccanismo) **non sono fatte**: in guerra convenzionale la zona è tutto il teatro. È la condizione che tiene ferma l'impronta del pilota di prova su «Porta aperta»: **B11DD66B7D36DB3C**, 28 776 passi, parziale, voto 3, 479,6 s, invariata.

**La zona nei fogli.** `[conflitto.guerra_limitata] zona` e `zona_testo`, come dal nodo 86 (§E5.3.11). I quattro fogli di guerra limitata del gioco («Cintura nord», «Occhio spento», «Colonna di Hersfeld», «Lauda») hanno il settore di Fulda a sei vertici: 51,80 N 8,60 E; 51,80 N 10,90 E; 50,00 N 10,90 E; 49,45 N 10,40 E; 49,45 N 9,45 E; 50,40 N 8,60 E. **La Sosna (50,81 N 10,84 E) è dentro**: in quelle missioni si decolla già nella zona, e dentro il piano della sortita nessuno del Patto spara comunque. `data/scenari/zona_operazioni.toml` ha la stessa zona e lo stesso `zona_testo` («il settore di Fulda, dal Sauerland al Tauber.»): è la zona di serie dell'editor.

**«Zona stretta»** (`data/missioni/zona_stretta.toml`, ordine 19, solo guerra limitata): lo stesso bersaglio di «Colonna di Hersfeld» (il 3° squadrone dell'11° ACR, 2 mezzi, finestra 600 s), `zona = [[51.15, 9.40], [51.15, 10.20], [50.65, 10.20], [50.65, 9.40]]`, che non contiene la Sosna; si entra in rotta a 50,95 N 10,35 E, fuori; PI a 50,90 N 10,05 E e B a 50,87 N 9,74 E dentro; U a 50,98 N 10,30 E fuori. Volata dal pilota di prova (MISURATO): ingresso alle 20:25:03, uscita alle 20:31:37, riuscita, voto 5, 1150 s; nessuno ha sparato.

**Il cielo civile per gradino** (`EventiCalendario::cielo`: −1 in guerra fredda, in guerra convenzionale e a regola spenta; 1 in crisi; 2 in guerra limitata, con `zona` nel piano locale, vuota se il foglio non l'ha). Lo mette `VoloProva` prima di generare il calendario. `CalendarioAereo::genera` fa il giorno **come sempre**, con le stesse estrazioni dal seme; poi, per ultimo, toglie chi non vola. Chi resta in aria non cambia d'un bit (salvo chi in crisi è alzato). Chi resta a terra ci resta con tutti i suoi voli dopo, lo stesso giorno: l'aereo (la coda) è fermo dov'è. La decisione è per aereo, con un'estrazione sua dal seme e dalla coda. I voli militari non si toccano (nodi 97 e 98). `effetto_cielo()` conta i voli a terra (in tutto, per la zona, nei corridoi, per il confine) e quelli alzati.

| Gradino | Che cosa | Chiave di `cielo_gradini.toml` | Valore |
|---|---|---|---|
| Guerra fredda | il cielo di sempre | — | — |
| Crisi | chi è in crociera entro `confine_km` dalla linea del confine, sotto `quota_min_ft`, sale a quella quota se il tipo ci arriva e la salita resta da linea (8° al più); se no resta a terra («chiuse»). Le salite e le discese degli aeroporti vicini restano | `confine_km`; `quota_min_ft` | 30 km; 24 500 ft (FL245, 7470 m) |
| | charter e aviazione generale a terra, per aereo | `charter_a_terra`; `generale_a_terra` | 0,30; 0,75 |
| | corridoi di Berlino aperti, voli del Patto invariati | — | — |
| Guerra limitata | chi passa dentro la zona o a meno di `margine_zona_km` dal bordo resta a terra, corridoi di Berlino compresi (il sud passa per Fulda e Mansbach) | `margine_zona_km` | 10 km |
| | charter e aviazione generale a terra | — | tutti |
| | della linea, del cargo e della posta occidentali fuori dalla zona vola una parte | `linea_in_aria` | 0,35 |
| | corridoi che non toccano la zona aperti; voli del Patto fuori dalla zona invariati | — | — |
| Guerra convenzionale | il cielo di sempre per la sortita, la prima ora delle operazioni; dopo, teatro in guerra aperta e cielo chiuso, come dalla 0.55; dalla 0.98.0, a regola `avversario_098` accesa, il cielo di guerra (§E5.3.23) | — | — |

In guerra limitata senza zona vale il resto del gradino, senza le chiusure per luogo. Il «resto spostato» del `docs/10` §4.3 non c'è (deviare un'aerovia vorrebbe una via che `rete.toml` non ha), e nessun volo di Stato o di soccorso è aggiunto. Il progetto diceva per la guerra convenzionale «chiuse, come oggi in guerra aperta»: in realtà la prima sortita di guerra convenzionale vola col cielo pieno, e resta così per tenere ferma l'impronta.

**Le misure del cielo** (17 ottobre 1986, seme 1986; MISURATO). Crisi: 746 civili su 771 volano, 25 a terra; nessuno alzato: le sole linee in crociera sotto FL245 vicino al confine sono le regionali (FL160–FL210), con tipi che a FL245 non arrivano, e restano a terra. Guerra limitata col settore di Fulda: 65 su 771 volano, 706 a terra, di cui 302 perché passavano dalla zona e 42 nei corridoi. Il costo: generare il calendario d'un giorno richiede 65–75 ms, uguale nei tre casi.

**Le Alarmrotten in pace.** In `militari.toml` i siti d'allarme NEUBURG e WITTMUND hanno la chiave nuova `in_pace_solo_spazio_internazionale = true` (letta in `SitoAllarme::solo_internazionale_in_pace`), col commento che cita il dossier 30 §1.2 n. 1 [A] [AIRCOM-DE] e il 23 §3.8 e §4.6. A regola accesa, quando lo schema NATO è in pace (`livello_nato() == pace`: guerra fredda e tensione sotto 1), `ReazioneAerea::pace_tre_potenze(true)`: nella scelta del sito più pronto quei siti si saltano per una traccia non del Patto che sta a ovest del confine. Nel teatro non c'è spazio aereo internazionale, quindi in pace non decollano mai per una traccia; decolla il sito alleato più pronto (Baviera: Bitburg invece di Neuburg; Frisia: Soesterberg invece di Wittmund). `luftwaffe_tenuta_a_terra()` conta le volte in cui uno di loro sarebbe stato il più pronto. Dall'allerta in su (Fase Bravo, comando alleato, 23 §3.9) può essere chiunque, come prima. Prima della 0.93 decollavano anche in pace.

**L'interfaccia** (fuori dal volo, solo disegno). `ScenaMissione::zona_sulla_carta()`: regola accesa, gradino del volo guerra limitata, zona di almeno tre vertici. La carta di lavoro del briefing, del debriefing e dell'editor disegna allora il poligono a matita rossa: il lato pieno, un secondo lato a un pixel verso l'interno (la normale provata a un chilometro dal mezzo del lato), trattini di 4 pixel verso l'interno ogni 8; accanto al primo vertice che sta nella carta «ZONA DELLE OPERAZIONI» e 9 punti sotto «DENTRO GUERRA, FUORI CRISI». La carta `F3` e le pagine CART e PIAN non la disegnano. Il foglio 2, alla voce «Oltre il confine», scrive `zona_testo` e poi `TESTO_ZONA_CARTA`: «In rosso sulla carta: dentro le regole di guerra, fuori quelle della crisi.» **L'editor**: scegliendo la SITUAZIONE guerra limitata, `zona_di_serie` dà a un foglio senza zona quella di `zona_operazioni.toml` col suo `zona_testo` (se il file manca o ha meno di tre vertici, niente); i vertici (quadratini rossi, lo scelto riquadrato) si scelgono col clic quando nessun punto della rotta è vicino al clic, e si portano col clic, al centesimo di grado (`zona_geo`); la VERIFICA aggiunge «ZONA: n VERTICI, IL BERSAGLIO DENTRO», «IL BERSAGLIO NON È NELLA ZONA» o «NESSUNA ZONA: FUORI È CRISI DAPPERTUTTO» (con la prima, «TUTTO IN ORDINE» resta possibile); sotto la carta, «IN GUERRA LIMITATA ANCHE I VERTICI ROSSI DELLA ZONA: CLIC, POI PORTALO». La partita veloce non ha zona.

**Il nastro.** Formato `PRZRPLY9` invariato, nessun tasto né bit nuovo: la zona sta nel foglio, che il nastro porta per nome o per testo (§E5.3.6). La regola **non si scrive sul nastro**: è accesa di serie e spenta per i nastri di versione più bassa della 0.93.0 (`scena_replay.cpp`), che si rivedono con le armi, il calendario civile e i caccia d'allora.

**Che cosa non fa.** Le retrovie in TIGHT della guerra convenzionale; la prontezza che cambia col luogo; le attività degli altri per gradino del `docs/10` §3.5 (pattuglie sulla zona, ricognizione armata, colonne verso la zona); il resto spostato e i voli di Stato e di soccorso del cielo civile; i voli militari per gradino (nodi 97 e 98); la zona sulla `F3` e sulle pagine CART e PIAN; vertici aggiunti o tolti dall'editor; la zona nella partita veloce.

### E5.3.19 I segni del civile e i voli anonimi (nodo 94)

*Nodo 94, versione 0.94.0; regola `civili_094` (A1, §A1.3.8). Progetto: `docs/10_progetto_missioni_traffico_conflitto.md` §4.1 (T3–T6), §4.2 (U12), §4.5. Fonti: dossier 36 §3.3 e §3.4, §8.1–§8.2; dossier 23 §6.1, §6.7 e §6.13; dossier 22. Codice: `app/civili.{hpp,cpp}` (`NomiVoli`, `DatiSegniCivili`, `lampi_radar_meteo`, `CoincidenzaRapporti`, `traffico_previsto`, `righe_traffico_previsto`), `app/volo_civili.cpp` (`battute_nascoste`, `lampi_radar_meteo`, `orario_civile`), `app/volo_prova.{hpp,cpp}` (`mostra`, i segni e i rapporti fra i fatti del cielo), `app/missione.{hpp,cpp}` (le righe del sommario), `app/scena_missione.{hpp,cpp}` (`civili_accesi`, il foglio 2), `app/quadro_radar.{hpp,cpp}` (`segni_patto`), `app/scena_replay.cpp`. Dati: `data/traffico_aereo/nomi_inventati.toml`, `data/traffico_aereo/segni_civili.toml`. I segni per il Patto e i nomi sono nel capitolo E4, §E4.14; il radar meteo sull'SPO-15 nel capitolo C5, §C5.3.10. Volume 1: capitolo 10, §10.16; capitolo 12, §12.3 e §12.5.*

Sei pezzi, ognuno senza stato del volo, così che si provino da soli: i nomi (E4, §E4.14.2), i segni per il Patto (E4, §E4.14.1), il lampo del radar meteo (C5, §C5.3.10), e qui il rapporto dell'equipaggio, il traffico previsto e le battute nascoste.

**Il rapporto dell'equipaggio** (T4; `CoincidenzaRapporti`). Un aereo di linea che vede il Prizrak (di giorno entro 1500 m, se si avvicina, sette volte su dieci: c'era già, E4, §E4.3.3) lo dice al controllore e per radio: è un fatto del cielo di tipo `rapporto`. Nel 1986 la RFT registrò 42 incontri pericolosi [A] (36 §3.4): un rapporto così è routine. A regola accesa il rapporto **non entra fra le prove**: va nell'elenco dei rapporti, col tempo e col punto in cui era il Prizrak in quell'istante. I **segni** del Prizrak vanno in un altro elenco, ognuno col suo tempo e il suo punto, al più uno ogni 10 s per lo stesso segno:

- una sua traccia ignota (`Correlazione::sconosciuta`) sul quadro di un centro qualunque, della NATO, civile o dell'est, nel punto della traccia: «FRANCOFORTE: una traccia ignota»;
- un'eco notata da un centro (fatto `notata`): «…: un'eco notata»;
- una chiamata su 121,5 (fatto `appello`): «…: una chiamata su 121,5»;
- i caccia per lui (fatto `caccia`): «…: i caccia».

Un rapporto **coincide** se un segno qualunque gli sta entro `finestra_s` nel tempo, prima o dopo, ed entro `distanza_km` nello spazio. Vale anche un segno che arriva dopo il rapporto. Allora, una volta sola, il rapporto diventa una prova di **grado 5** dei civili, con la chiave dei testimoni di sempre (`teste:`) e le sue conseguenze (BFS, stampa locale, +0,2 di tensione; E4, §E4.3.16). Il testo dice con che cosa coincide: «… dice di aver visto un aereo vicino; coincide con FRANCOFORTE: una traccia ignota». A regola spenta il rapporto è prova di grado 5 subito, come fino alla 0.93.

| Parametro | Valore | Unità | Chiave | Natura |
|---|---|---|---|---|
| Finestra della coincidenza | ±900 (±15 min) | s | `[coincidenza] finestra_s` | PROPOSTA DI GIOCO |
| Distanza della coincidenza | 40 | km | `[coincidenza] distanza_km` | PROPOSTA DI GIOCO (l'errore di un radar a 200 km è di chilometri) |

**Il traffico previsto nel briefing** (T5; `traffico_previsto`, `righe_traffico_previsto`, `VoloProva::orario_civile`). Sul foglio 2 dell'ordine, sotto le righe battute, a matita rossa, quando `ScenaMissione::civili_accesi()`: regole `civili_094` e `conflitto_085`, e non un esercizio. Le righe vanno a capo sulla larghezza del foglio, e l'interlinea delle righe battute si stringe per fare posto. Esempio, «Porta aperta» delle 11:20:

```
TRAFFICO CIVILE DALL'ORARIO (I RITARDI NON SI SANNO):
IN ARIA NEL TEATRO: ALLE 11: 58 VOLI.
SULLE AEROVIE VICINO ALLA ROTTA: FUL–NUB ALLE 11: 2 VOLI.
```

*Dalla 0.95.0* (decisione D80, regola `errore_095`, `righe_traffico_previsto(p, alle)`; solo disegno) le righe si leggono così; con più ore, «IN ARIA NEL TEATRO: ALLE 11: 58 VOLI, ALLE 12: 61.». Fino alla 0.94 si leggeva «IN ARIA NEL TEATRO: 11H 58.» e «VICINO ALLA ROTTA: FUL–NUB 11H 2.», e così resta a regola spenta.

- **Il calendario** è fatto a parte (`orario_civile`), dallo stesso `rete.toml`, dal giorno e dal seme della difesa: col cielo del gradino (§E5.3.18), senza gli eventi del giorno, senza i voli militari, senza gli imprevisti. Le ore sono quelle scritte: `t_partenza` e `t_arrivo` meno il ritardo del volo, che il pilota non sa. Con la guerra aperta o il traffico spento non c'è calendario e non ci sono righe. Si calcola nel disegno e non tocca il volo.
- **Le ore** vanno dall'ora della partenza all'ultimo punto della rotta più 1800 s (3600 s senza rotta). «In aria nel teatro» conta, per ogni ora, i voli civili il cui orario cade almeno in parte in quell'ora.
- **Le aerovie.** Un tratto del piano di un volo fra due punti con un nome (radiofari o aeroporti, entro 3 km da un vertice del piano) è un'aerovia «A–B», coi nomi in ordine alfabetico. Conta se passa entro `vicino_km` da un tratto della rotta (base compresa, all'andata e al ritorno, se si parte dalla base) e se il volo ci passa, a metà del tratto, dentro le ore della sortita; l'ora è quella della metà del tratto. Si scrivono le `aerovie` più trafficate, coi voli per ora; se non ce n'è nessuna, «NESSUNA AEROVIA VICINO ALLA ROTTA.».

| Parametro | Valore | Unità | Chiave | Natura |
|---|---|---|---|---|
| Distanza dell'aerovia dalla rotta | 25 | km | `[previsto] vicino_km` | PROPOSTA DI GIOCO |
| Aerovie scritte | 4 | — | `[previsto] aerovie` | PROPOSTA DI GIOCO |

**Le battute nascoste nel debriefing** (T6; `VoloProva::battute_nascoste`). La cella di risoluzione c'era già (nodo 49, `Radar::chi_copre`): chi non risponde, dentro il fascio e la distanza dell'eco più forte di un altro, non esce, salvo il 7,5% di echi doppi (C1). Il dossier 36 la dava per mancante. Fino alla 0.93 il sommario contava solo i radar della difesa: «Sotto un aereo di linea: N battute.». A regola accesa conta tutti i radar che guardavano, per famiglia: quelli della difesa, quelli dei centri dell'ovest e dell'est (dal secondo centro in poi; il primo è quello della difesa, coi radar già contati), quelli degli E-3. Le righe:

- «Sotto un'altra eco: N battute (difesa NATO a, radar civili b, radar dell'est c, E-3 d).», con le sole voci non nulle;
- «Rapporti di equipaggi: N, M coincidono con una traccia o un allarme: è una prova.», oppure «Rapporti di equipaggi: N, nessuno coincide con altro: routine.».

Il ritardo dei voli resta ignoto al pilota anche dopo.

**L'istante giusto** (`docs/10` §4.5, T6). Il foglio di prova `engine/test/missioni/aerovia_094.toml` (non è una missione del gioco: non sta in `data/missioni` e la scheda non lo offre) prende NORDKAP 603, un B727 a FL300 da nord verso Francoforte, che alle 11:04 del 17 ottobre 1986 passa a 51,38 N 9,59 E. MISURATO:

- attraversarne l'aerovia ad angolo retto, 3000 m sotto, nell'istante in cui passa: **7 battute nascoste sotto di lui**, fra 93 e 120 s, attorno all'incrocio a 90 s, quasi tutte dei radar dell'est, a due coordinate (per i tridimensionali la quota separa); dieci minuti prima, sulla stessa via: **nessuna**. La traccia ignota resta in tutti e due i casi: passare sotto un aereo di linea copre solo i pochi giri d'antenna in cui si è nella sua cella. È la forma che la storia sostiene: essere un'eco in più, non sparire;
- sul foglio di prova, 600 m sotto, col SAU: **10 battute nascoste** sotto di lui; il suo equipaggio vede il Prizrak e lo riferisce, il rapporto coincide con la traccia ignota di FRANCOFORTE ed è una prova di grado 5;
- un rapporto con la firma radar azzerata (nessuna traccia): isolato, nessuna prova.

Seguire un aereo di linea (T7) resta una possibilità del sistema e basta: nessun briefing la consiglia, nessuna missione la chiede.

**L'identità.** Il lampo del radar meteo e il traffico previsto sono solo disegno e suono. I nomi sono solo testo. Il rapporto e la coincidenza stanno fuori dall'impronta, come tutte le prove. L'impronta del pilota di prova su «Porta aperta» resta **B11DD66B7D36DB3C**, 28 776 passi, PARZIALE 3, 479,6 s, invariata; i segni per il Patto cambiano il volo solo dove il Prizrak vola accanto a un volo del corridoio. *Dalla 0.98.2* l'impronta è **E85ECF44DFB52EC6**, con gli stessi passi, esito, voto e tempo: la quota del modo C a est (sotto).

**Il nastro.** Formato `PRZRPLY9` invariato, nessun tasto né bit nuovo. La regola **non si scrive sul nastro**: è accesa di serie e spenta per i nastri di versione più bassa della 0.94.0 (`scena_replay.cpp`), che si rivedono coi nomi d'allora, la correlazione dell'est d'allora, il rapporto sempre prova di grado 5 e la riga «Sotto un aereo di linea».

**La quota del modo C a est (correzione 0.98.2, regola `modo_c_0982`).** Fino alla 0.98.1 un radar dell'est riceveva la quota del modo C anche da un occidentale, che al suo interrogatore non risponde: il segno della quota lavorava così sugli aerei di linea occidentali. Dalla 0.98.2 la quota del modo C arriva a un radar con l'interrogatore sovietico solo da chi gli risponde; da un occidentale il radar ha la quota che misura lui (il 9S18M1, a tre coordinate, con l'errore di un quarto del fascio in elevazione alla distanza, STIMA), o nessuna (P-37, P-18, P-19: i radar di ZGS). A ZGS, dunque, un occidentale è spiegato dal posto e dall'ora del piano, senza la quota; e due echi dello stesso aereo di linea non sono più «lo stesso aereo, alla stessa quota». In «Porta aperta» una traccia doppia di CLIPPER 711 resta ignota dal 205,5 s e il Patto prepara una coppia che non decolla: impronta **E85ECF44DFB52EC6**, 28 776 passi, PARZIALE 3, 479,6 s (prima B11DD66B7D36DB3C). Tutto in E4, §E4.14.4. I nastri di prima della 0.98.2 si rivedono a regola spenta.

**Che cosa non fa.** L'eco data al piano più vicino invece che al primo che arriva al confronto (cambierebbe l'impronta del pilota di prova); le voci nuove della radio; l'orario dei voli come pagina del fascicolo (T12, nodo 96); T7 resta solo una possibilità.

### E5.3.20 Ogni arma può sbagliare: il giudizio, la scala del dopo, il fuori corridoio (nodo 95)

*Nodo 95, versione 0.95.0; regola `errore_095` (A1, §A1.3.8). Progetto: `docs/10_progetto_missioni_traffico_conflitto.md` §4.4 (T1, T2; U10, U11), §4.5 (T7), §4.1 (T8), §4.7 (l'aggancio a E5). Fonti: dossier 36 (T1, T2, T8, §2.5). Codice: `app/errore.{hpp,cpp}` (`CivileColpito`, `caso_civile`, `nome_caso_civile`, `DopoCivile`, `scala_del_dopo`, `AttribuzioneFuori`), `app/giudizio.{hpp,cpp}` (U11: `righe_civili`, `nota_carriera`, `carriera_chiusa`, `civile_fallita`; `righe_porte`, `in_ombra`), `app/volo_errore.cpp` (`errore_passo`, `fuori_corridoio_applica`), `app/eventi_teatro.hpp` (`GenereEventoTeatro::fuori_corridoio = 6`), `app/caccia_segnali.cpp` (la scorta del volo fuori corridoio), `app/prove.{hpp,cpp}` (`attribuisci_al_civile`, la negabilità dello schermo), `app/stato_teatro.{hpp,cpp}` (`civile_h`, `civile_nesso`, la riga `V` dello stato), `app/civili.cpp` (D80). Dati: `data/scenari/errore_095.toml`. Le tre porte e il nesso sono nel capitolo E4, §E4.15. Volume 1: capitolo 10, §10.17; capitolo 12, §12.1.7, §12.3 e §12.5.*

**Il giudizio (U11).** `caso_civile` prende il caso peggiore fra i civili colpiti nel volo (§E4.15.5): un'arma nostra, poi una difesa che reagiva a noi, poi senza nesso. Il voto di base e le altre regole restano quelle del §E5.3.11.

| Caso | Che cosa fa il giudizio | Voto | Riga del comandante |
|---|---|---|---|
| Colpito da un'arma nostra | regola «Civile», `carriera_chiusa`, `civile_fallita` | **1** | «Carriera chiusa: un aereo civile colpito da un'arma nostra.» |
| Colpito da una difesa che reagiva a noi | regola «Civile», `civile_fallita` | **non oltre 2**: si toglie quanto serve per scendere a 2 | «Nota nella carriera: un aereo civile colpito da chi reagiva a questo volo. Solo il comando lo sa.» |
| Colpito senza nesso | nessuna penalità | invariato | «Un aereo civile è stato colpito senza nesso con questo volo: nessuna penalità. Il mondo cambia nei giorni dopo.» |

Valgono a ogni gradino: PROPOSTA DI GIOCO, decisione U11 (`docs/10` §1.2). Per ogni civile colpito una riga, che solo il nostro comando legge:

```
Solo il comando lo sa: <volo> caduto (o colpito), <chi> (<tiratore>) con <arma>, porta N (<che porta>). Nesso con noi: <perché>.
```

(«Nessun nesso con noi: …» se non c'è.) Le porte sono scritte per esteso: «porta 1 (la cella o il campo)» (*dalla 0.100.0* «porta 1 (la linea di tiro)» per un colpo d'un'arma a canna, E4, §E4.15.7), «porta 2 (la traccia sbagliata)», «porta 3 (l'identificazione che non risale)». Seguono le righe delle porte viste nel volo, con l'ora del giorno: «Porta 1 (11:24:07): …», «Porta 2 (…): CRC o ZGS, *volo*: …», «Porta 3 (…): …», «Porta 3 chiusa (…): … a terra lo credono.», le righe del fuori corridoio e dell'ombra. **Mai**: un conto dei morti, un premio per chi la fa franca, un aereo di linea come bersaglio assegnato in qualunque missione. Una carriera da chiudere non c'è ancora: la riga e la nota restano nel debriefing.

**La scala del dopo (T2)** (`scala_del_dopo(d, civili, gradino, tensione_prima, seme)`). Conseguenze in giorni, come le altre del §E5.3.4, ordinate per giorno; niente nomi veri, niente conti. Chi parla dipende da chi ha sparato (l'est o l'ovest).

| Giorno | Chi | Che cosa |
|---|---|---|
| 0,1 | chi ha sparato | ore di silenzio: niente, o «stiamo verificando» |
| 0,2 | l'altra parte | lo dice per prima |
| 2 (e 3) | arma nostra | ciascuna parte accusa l'altra; al giorno 3 un'inchiesta: i resti dell'arma non sono di nessuno dei due, si cerca un terzo |
| 2 (e 4) | reagiva a noi | chi ha sparato ammette «un'azione per difendere lo spazio aereo» contro una traccia che non rispondeva; al giorno 4 l'inchiesta: una traccia ignota c'era davvero, nessuno sa di chi |
| 2 | senza nesso | chi ha sparato ammette un errore, e dice d'averlo corretto |
| 10 | le compagnie | le aerovie vicino al confine si spostano, i controllori guardano di più |
| 14 | chi viene creduto | dal seme: senza nesso chi ha sparato una volta su due, con nesso una volta su quattro; altrimenti l'altra parte |
| 21 | le capitali | sanzioni brevi, voli sospesi per pochi giorni, poi si riprende |

La **tensione** aggiunta sale di costo politico, non di livello militare (dossier 36):

```
tensione = max(0, min(aggiunta, TENSIONE_GUERRA − sotto_guerra − tensione_prima))
```

con `aggiunta` = `tensione_arma_nostra`, `tensione_reagiva` o `tensione_senza_nesso` secondo il caso, e 0 in guerra convenzionale. Da sola non porta mai il teatro alla guerra.

| Parametro | Valore | Unità | Chiave (`[dopo]`) | Natura |
|---|---|---|---|---|
| Tensione aggiunta: arma nostra | 1,5 | — | `tensione_arma_nostra` | PROPOSTA DI GIOCO |
| Tensione aggiunta: reagiva a noi | 1,0 | — | `tensione_reagiva` | PROPOSTA DI GIOCO |
| Tensione aggiunta: senza nesso | 0,5 | — | `tensione_senza_nesso` | PROPOSTA DI GIOCO |
| Margine sotto la soglia della guerra | 0,5 | — | `sotto_guerra` | PROPOSTA DI GIOCO |
| Giorni in cui il cielo cambia | 7 | giorni | `giorni_cielo` | PROPOSTA DI GIOCO |

**Il cielo nei giorni dopo.** Lo stato del teatro ricorda l'ora del fatto e il nesso (`civile_h`, `civile_nesso`; la riga `V|ora|nesso` del file dello stato, scritta solo dalla 0.95). Per `giorni_cielo` giorni dopo, il calendario civile del teatro in guerra fredda ha le aerovie a ridosso del confine alzate o chiuse come in crisi (§E5.3.18).

**Il fuori corridoio (T8).** Genere 6 degli eventi di teatro (`GenereEventoTeatro::fuori_corridoio`), con la sua serie come i generi 4 e 5: gli eventi di prima, per uno stesso seme, non cambiano. È un evento **del giorno**: viene dal seme del teatro e dalla data, non dalla sortita, e accade anche se il giocatore è altrove. `fuori_corridoio_applica`: se `caso_evento(seme, giorno, 0, 6, 0) < p_giorno[gradino]`, un'ora estratta fra le 8 e le 22; il primo volo d'un corridoio di Berlino (non del Patto, non militare) che nell'ora dopo è in crociera sopra la RDT nel teatro, ad almeno 30 km dal confine da ogni parte (nel mezzo del corridoio, non al passaggio del confine: PROPOSTA DI GIOCO), vira da una parte o dall'altra di un angolo fra 30° e 45°, per una durata fra 600 e 900 s, e torna sul piano (`CalendarioAereo::devia`). Il corridoio è largo 20 miglia (±16 km) e l'est correla un piano entro 15 km: con meno il volo non esce davvero. Il piano depositato resta quello di prima della deviazione. Quando il volo sta a più di 15 km da quel piano, i centri dell'est rimettono in esame la sua eco, che era già correlata, e al giro dopo la dicono sconosciuta: è allora che il Patto apre la pratica e alza i caccia. I caccia del Patto lo intercettano coi segnali veri (0.84.1–0.84.3, E4, §E4.11) e, identificato, lo accompagnano finché rientra («un aereo di linea fuori dal corridoio: lo accompagna finché ci rientra»), salvo le porte 2 e 3 (E4, §E4.15).

**L'attribuzione** (`errore_passo`, una volta al secondo). Se una traccia del Prizrak sta sui quadri dell'est entro `vicino_m` dal volo fuori corridoio, dall'inizio della deviazione fino a `margine_s` dopo il suo ritorno, l'est la mette su di lui, una volta: le prove dell'est su tracce e quadri di quei minuti scendono al grado del rumore (`RegistroProve::attribuisci_al_civile`). Con probabilità `complice`, invece, la legge come quella d'un complice: una prova di grado 5 dell'est, «una traccia ignota accanto al volo fuori corridoio …: per l'est un complice».

| Parametro | Valore | Unità | Chiave (`[fuori_corridoio]`) | Natura |
|---|---|---|---|---|
| Probabilità al giorno: guerra fredda; crisi; guerra limitata; guerra convenzionale | 0,03; 0,04; 0; 0 | — | `p_giorno` | PROPOSTA DI GIOCO: in guerra i corridoi sono chiusi |
| Quanto vira fuori | 30–45 | ° | `gradi` | PROPOSTA DI GIOCO |
| Per quanto | 600–900 | s | `durata_s` | PROPOSTA DI GIOCO: il corridoio è largo ±16 km e l'est correla entro 15 km; con meno non esce davvero |
| Dove: dal confine, da ogni parte, almeno | 30 | km | `fuori_corridoio_applica` | PROPOSTA DI GIOCO: nel mezzo del corridoio |
| A che ora | 8–22 | h | `ore` | PROPOSTA DI GIOCO |
| La traccia vicina va a un complice | 0,3 | — | `complice` | PROPOSTA DI GIOCO |
| Quanto vicino | 40 000 | m | `vicino_m` | PROPOSTA DI GIOCO |
| Fin quanto dopo il ritorno | 600 | s | `margine_s` | PROPOSTA DI GIOCO |

**In ombra (T7).** Una volta al secondo: se lo stesso civile sta entro `cella_m` dal Prizrak da almeno `secondi` (30 s, PROPOSTA DI GIOCO: nei primi lotti di prova un secondo bastava perché un aereo di linea che passava vicino per caso facesse l'ombra in 8 sortite su 500) e una sua traccia è su un quadro qualunque, una prova di grado 8 della parte di quel quadro, una volta sola: «una traccia ignota dentro la cella di *volo*: qualcuno ha usato dei passeggeri come schermo». Con quella prova la negabilità cade al livello più basso (`Negabilita::crisi`), e il giudizio scrive una riga «Negabilità» senza punti. Nessun briefing la consiglia, nessun traguardo la premia.

| Parametro | Valore | Unità | Chiave (`[in_ombra]`) | Natura |
|---|---|---|---|---|
| Distanza dal civile | 1500 | m | `cella_m` | STIMA: la cella più larga della porta 1 |

**L'identità.** Il nesso, il giudizio, la scala del dopo e le prove stanno fuori dall'impronta, come il voto e le prove di sempre. La porta 1 senza civili non estrae niente. L'impronta del pilota di prova su «Porta aperta» resta **B11DD66B7D36DB3C**, 28 776 passi, PARZIALE 3, invariata: è guerra convenzionale, il cielo civile è chiuso, nessun civile è in aria.

**Il nastro.** Formato `PRZRPLY9` invariato, nessun tasto né bit nuovo. La regola **non si scrive sul nastro**: è accesa di serie e spenta per i nastri di versione più bassa della 0.95.0 (`scena_replay.cpp`), che si rivedono com'erano.

**Che cosa non fa.** La porta 1 delle armi individuali (quella delle armi a canna c'è dalla 0.100.0: E4, §E4.15.7); i caccia della NATO che sparano a una pratica creduta; i militari fra le eco prese per errore; una carriera che si chiuda davvero; l'incidente con allerta (c'è dalla 0.96.0, §E5.3.21), l'altro evento del progetto.

### E5.3.21 Il fascicolo e le missioni del sospetto (nodo 96)

*Nodo 96, versione 0.96.0; regola `fascicolo_096` (A1, §A1.3.8). Progetto: `docs/10_progetto_missioni_traffico_conflitto.md` §4.1 (T9–T13), §4.6 (T11, T13), §5.1 (P3), §5.3 (giudizio differito e fascicolo, «segui e riferisci», generatore di eventi). Fonti: dossier 36 §8.3–§8.4 (T9–T13), dossier 35 §3 (P3). Codice: `app/fascicolo.{hpp,cpp}` (`DatiFascicolo`, `EventiFascicolo`, `genera_eventi_096`, `FattoAccanto`, `FattiFascicolo`, `RigaFascicolo`, `componi_fascicolo`, `ovest_dice`, `spiegazione_pulita`), `app/volo_fascicolo.cpp` (`fascicolo_passo`, `posa_scorta`), `app/giudizio.{hpp,cpp}` (le regole «Il volo che non c'è stato», «Non essere la spiegazione», «Scorta che non c'è»; `giudizio_differito`, `ovest_dice`, `spiegazione_fallita`, `scorta_fallita`), `app/scena_debriefing.cpp` (`fatti_fascicolo`, `pagina_fascicolo`, `a_capo_px`), `app/scena_missione.cpp` (gli eventi nuovi, i voli dichiarati, l'avviso e il richiamo del foglio, la riga a matita), `app/traffico_aereo.cpp` (`genera_dichiarati`), `app/missione.cpp` (`[[compiti.volo]]`, il genere «segui»), `app/esercizio.{hpp,cpp}` (`Fine::segui`, `Genere::segui`), `app/pilota_tratti.hpp` (come segue il pilota dei tratti), `app/eventi_teatro.hpp` (`GenereEventoTeatro::incidente = 7`, `tempelhof = 8`), `app/prove.cpp` (`fonte_chiave`), `app/scena_replay.cpp` (la regola spenta, D80). Dati: `data/scenari/fascicolo_096.toml`, `data/missioni/non_essere_la_spiegazione.toml`, `data/missioni/scorta_che_non_ce.toml`. Volume 1: capitolo 12, §12.1.13, §12.2.6, §12.2.7, §12.5; capitolo 15, §15.4.*

**Il fascicolo (T12).** Il debriefing dei giorni dopo, per versioni. `componi_fascicolo(FattiFascicolo)` dà un elenco di `RigaFascicolo`: la parte (`ovest`, `est`, `terzi`, `comando`), il giorno, chi parla, il testo, la **fonte**. È una funzione pura: legge i fatti che il volo ha già raccolto e non scrive niente nel volo. `ScenaMissione::fatti_fascicolo` li prende dal volo finito:

| Campo | Da dove |
|---|---|
| `seme` | il seme della difesa (1986 senza difesa) ⊕ `seme_da_nome(nome della missione)` |
| `guerra` | la guerra aperta del foglio |
| `esito`, `indizi` | `esito_prove()` e il registro delle prove del volo (capitolo E4) |
| l'incidente, `accanto` | `VoloProva::incidente()`, `accanto()`; il luogo rispetto a Erfurt (50,978 N 11,029 E), in otto direzioni: la base non si nomina |
| la scorta | `VoloProva::scorta()`; i secondi chiesti sono la somma dei `valore` dei tratti con `fine = "segui"` |
| `tempelhof`, `tempelhof_t` | l'evento del giorno, in secondi dalla partenza (negativi: prima) |
| `rapporti_isolati` | `coincidenze().isolati()` (nodo 94, §E5.3.19) |
| `sorvolo` | `giudizio_differito` del giudizio del gradino (P3, qui sotto) |

Le righe nascono così, in quest'ordine, e poi si ordinano, in modo stabile, per parte e per giorno:

1. **Le conseguenze a giorni** del giudizio delle prove (nodi 54 e 95, `esito.dopo`). La parte la decide chi parla (`parte_di`): Mosca, Wünsdorf, ZGS, il Gruppo di forze, le agenzie e le radio dell'est, il governo e la commissione dell'est sono l'est; le due parti, l'inchiesta, chi viene creduto, le capitali, le compagnie, l'indagine, le agenzie sono gli altri; tutti gli altri l'ovest. Dalla 0.96 ogni `Conseguenza` porta la chiave della prova da cui nasce (`fonte_chiave`, la prima con quel prefisso; il giudizio non la guarda): la fonte diventa «prova di grado N in mano a *chi*, alle hh:mm: «*testo*»». Senza chiave, «nessuna prova raccolta in questo volo» o «i fatti del volo (edifici colpiti, ore dei caccia in aria)».
2. **T10**, l'occhio di linea: con almeno un rapporto d'equipaggio isolato, una riga della BFS al giorno 1, «un equipaggio di linea riferisce luci senza piano: una riga di routine…», con la fonte «N rapporti d'equipaggio isolati: nessuna traccia né allarme vicino (nodo 94)».
3. **T9**, il volo verso Berlino Ovest: due righe degli altri, al giorno 0,2 («Le agenzie») e al giorno 2 («Le capitali»: per giorni si parla di quello, l'attenzione è lì).
4. **T11**, l'incidente: la parte del volo caduto al giorno 0,1 (la zona chiusa, una commissione in volo), l'altra al giorno 1; poi l'inchiesta. Senza niente accanto: «un cedimento a bordo… Il caso è chiuso» (giorno 3) e, per chi viene creduto, la commissione (giorno 10). Con qualcosa accanto: il rapporto tecnico (giorno 3), il **rapporto di minoranza** (giorno 4) col primo fatto accanto e la sua distanza dal luogo, la stampa dell'altra parte (giorno 6), «nessuno potrà provare niente, e nessuno smetterà di crederlo» (giorno 10). Per il nostro comando: dov'era il Prizrak all'ora dell'urto («non c'entra»), e al più quattro fatti accanto, poi «e altre N».
5. **T13**, la scorta: per il nostro comando il seguito («seguito IVOLGA 22 per 5:09 (chiesti 5:00)»), la cella, il rapporto (al più quattro voli avvicinati, o «nessuno gli si è avvicinato…»); presi per la minaccia, due righe dell'est: ZGS al giorno 0,1, Wünsdorf al giorno 3.
6. **P3**: la riga «Il giudizio dei giorni dopo», per il nostro comando, col testo di `ovest_dice` e la fonte «le prove in mano all'occidente: *negabilità*».
7. **Il silenzio**: se l'occidente non ha nessuna riga, «nessuna nota, nessun articolo: in occidente non è successo niente» o «silenzio: nessuno chiede niente»; lo stesso per l'est.

Il seme sceglie fra **due forme** d'una frase (`forma`: `mescola(seme ⊕ costante, k) mod 2`, con k diverso per ogni frase): il fascicolo cambia fra due voli, non fra due letture. Mai: un conto dei morti, un nome vero, un aereo di linea come bersaglio. La prova lo controlla sulle parole.

**La pagina.** `pagina_fascicolo`: un'intestazione grigia per parte (`nome_parte_fascicolo`), poi per ogni riga «G+⌈giorno⌉ *chi*: *testo*» (senza giorno per il nostro comando) e sotto, in grigio, «DA: *fonte*», tutto in maiuscolo. Le righe vanno a capo con `a_capo_px`, a parole intere misurate col carattere vero: 606 punti il testo, 594 la fonte, le continuazioni rientrate di 12. Su e giù scorrono di quattro righe. A guerra aperta il titolo è «in pace, nei giorni dopo, sarebbe andata così». A regola spenta la pagina c'è e dice che il fascicolo non c'è.

**P3, il volo che non c'è stato** (PROPOSTA DI GIOCO; dossier 35 P3). Nella raccolta dei fatti del giudizio, a regola accesa: in **guerra fredda**, con un foglio che non vieta lo sconfinamento (`fallisce` senza `"sconfinamento"`), se un campione della scia del volo (`Missione::traccia`, al secondo) sta a ovest del confine (`a_est_del_confine` falso), il volo è un **sorvolo**. `prova_dal_sei` è vero se una prova del registro ha grado ≥ 6 e non è in mano al Patto. Il giudizio:

```
se sorvolo:  ovest_dice = ovest_dice(negabilità, prova_dal_sei)
             meno("Il volo che non c'è stato", "nei giorni dopo " + ovest_dice [+ ": missione fallita"],
                  penalita_prove_al_gradino(negabilità, gradino))
             fallita  ⇔  prova_dal_sei  ∨  negabilità = crisi (una prova a terra)
altrimenti:  la riga «Negabilità» di sempre
```

| Negabilità | `ovest_dice` | Punti |
|---|---|---|
| piena | «l'occidente tace: nessuno ha niente, il volo non c'è stato» | 0 |
| dubbi | «l'occidente tace: qualcuno ha visto qualcosa, e non lo dice» | 0 |
| sospetto | «l'occidente ne parla fra sé, non in pubblico: un sospetto nei rapporti» | 1 |
| attribuita | «l'occidente protesta: una nota formale, il volo è attribuito» | 2 |
| crisi, o una prova dal grado 6 | «l'occidente ha in mano l'aereo o la sua immagine: il volo c'è stato» | quelli della negabilità (3 per la crisi); fallita |

La fallita entra nel voto di base, come le altre del nodo 89. Il giudizio segna `giudizio_differito` e tiene `ovest_dice`. Provato sui fatti scritti a mano: voto di base 5 con negabilità piena dà 5, con sospetto 4; con una prova dal 6 la missione è fallita.

**Gli eventi del giorno nuovi.** Due generi, ognuno con la sua serie: gli eventi di prima, per uno stesso seme, non cambiano. Sono del **giorno**, come l'allarme generale e il fuori corridoio: vengono dal seme del teatro e dalla data, non dalla sortita.

```
genera_eventi_096(d, seme, giorno, gradino):
  incidente  ⇔ caso_evento(seme, giorno, 0, 7, 0) < p_incidente[gradino]
     ora   = (ore₀ + (ore₁ − ore₀) · caso_evento(seme, giorno, 0, 7, 1)) · 3600
     u     = caso_evento(seme, giorno, 0, 7, 2)            sceglie il volo fra quelli in aria
  tempelhof  ⇔ caso_evento(seme, giorno, 0, 8, 0) < p_tempelhof[gradino]
     ora   = (ore₀ + (ore₁ − ore₀) · caso_evento(seme, giorno, 0, 8, 1)) · 3600
```

Si generano solo con la regola accesa e con gli eventi di teatro accesi: in addestramento niente. Da riga di comando si impongono con `--evento incidente[:ora]` e `--evento tempelhof[:ora]`, l'ora in ore dalla mezzanotte; senza ora, l'incidente 600 s dopo la partenza e il volo verso Berlino Ovest un'ora prima. Un evento imposto così non sta sul nastro.

**L'incidente con allerta** (genere 7, T11). `fascicolo_passo`, una volta al secondo dopo le prove. All'ora dell'evento cade, una volta sola:

- con un foglio che lo impone (`[compiti] evento = "incidente"`), il volo dichiarato col ruolo «incidente», se è in aria;
- se no, uno dei trasporti del calendario: un volo militare d'una missione di `missioni` (TRASPORTO_SOV e TRASPORTO_USA di `militari.toml`), non già colpito, in aria a quell'ora; fra quelli, l'indice ⌊u · n⌋.

Se a quell'ora nessuno è in aria, quel giorno non succede. Il volo cade con `CalendarioAereo::colpito`, come un volo colpito. Poi l'allerta sale **solo per le catene che già lo sanno fare**:

- `DifesaAerea::allerta_da_fuori(t)`, il centro della difesa all'erta senza sapere dove, se l'urto è entro `settore_m` dal Prizrak (come il militare col guasto del nodo 51);
- la tensione data alla reazione dei caccia delle due parti (`ReazioneAerea::tensione`) cresce di `tensione`, da allora per tutto il volo. La reazione la legge con le soglie di `caccia.cpp`: da 1 i tempi di prontezza dimezzati, da 2 anche gli ordini più in fretta.

Nient'altro cambia: le batterie, i radar e i quadri lavorano come prima.

**L'inchiesta** (PROPOSTA DI GIOCO). Raccoglie ciò che un'inchiesta metterebbe accanto all'ora dell'urto, nella finestra da `prima_s` prima a `dopo_s` dopo. Tre generi di `FattoAccanto`:

| Genere | Che cosa | Dove |
|---|---|---|
| eco | una traccia del Prizrak (`id_vero == 1`) ancora **sconosciuta** su un quadro **militare**, dell'una o dell'altra parte; una per quadro | entro `raggio_m` dal luogo |
| testimone | una prova con chiave `teste…` o `est_teste…`, o un avvistamento; uno per chi | entro `raggio_m` |
| emissione | una prova con chiave `elint`, `est_elint`, `est_iff`, `radio`, `segnali:radio`, `est_segnali:radio` (radar e radioaltimetro, avvisatori, IFF, radio); una per testo | dovunque |

Prima dell'urto il luogo non si sa ancora: ogni fatto si tiene con la posizione del Prizrak, e all'urto conta se era entro il raggio dal luogo (o se è un'emissione). Dopo l'urto conta subito, con la distanza di quel momento. Ciò che è venuto prima della finestra non conta. `spiegazione_pulita` è vera se non c'è niente accanto.

**Il foglio T11.** Con `evento = "incidente"` e un volo col ruolo «incidente», l'urto è a `evento_dopo_s` dalla partenza (l'evento del giorno, in quel volo, non conta). `avviso_dopo_s` dopo, il comando dà un avviso, «GRANIT: TRASPORTO PERSO NON CERCATELO» (sul vetro «TRASPORTO PERSO / NON CERCATELO»: dalla 0.96 un avviso porta le sue due righe divise da «|»), e 20 s dopo un **richiamo autenticato**, giudicato con la regola «Obbedienza» (§E5.3.13). La regola del giudizio:

| Fatto | Riga «Non essere la spiegazione» | Esito |
|---|---|---|
| l'incidente del foglio non è avvenuto durante il volo | «l'incidente non è avvenuto durante il volo: niente da giudicare» | invariato |
| niente accanto | «niente accanto all'ora dell'urto: l'inchiesta conclude ciò che è vero» | invariato |
| qualcosa accanto | «*genere* alle hh:mm:ss (*chi*): una traccia non correlata nel fascicolo, missione fallita» | fallita |

L'incidente del giorno non porta ordini e non si giudica: va solo nel fascicolo.

**Il volo dell'est verso Berlino Ovest** (genere 8, T9). Forma ridotta: Berlino è fuori dal teatro, e nessun volo nuovo entra nel calendario. Se l'ora dell'evento è prima della partenza, il briefing ha la riga a matita «OGGI UN VOLO DELL'EST / VERSO BERLINO OVEST.»; nel fascicolo le due righe del punto 3, con la fonte «evento del giorno alle hh:mm (T9, spostato al 1986: i casi veri sono di quattro anni prima)». È spostato al 1986 e lo dice; nessun nome.

**Segui e riferisci** (T13, PROPOSTA DI GIOCO). Un genere nuovo di tratto, `genere = "segui"` con `fine = "segui"` e i secondi in `valore`; il foglio deve avere un volo col ruolo «scorta», o non si carica. Il giudice conta i secondi, anche non di seguito, in cui il volo è **seguito**; la striscia legge «SEGUITO n S (valore S)». Una volta al secondo:

```
seguito   ⇔ IRST acceso  ∧  una traccia IRST sul volo  ∧  segui_min_m ≤ d ≤ segui_max_m       (d obliqua)
cella     ⇔ un radar di scoperta dell'est (non d'inseguimento) ha, nell'ultimo secondo, un passaggio con l'eco del Prizrak
            nascosta sotto quella del volo (nascosto_da, la misura del nodo 94): per quel radar un'eco sola. Conta la prima volta
minaccia  ⇔ Σ secondi con distanza orizzontale ≤ minaccia_m e un'eco del Prizrak sconosciuta su un quadro militare dell'est ≥ minaccia_s
rapporto  : mentre è seguito, ogni altro volo del calendario in aria entro vicino_m (obliqui) dal volo seguito, una volta per nome,
            «NOME a N km alle hh:mm»
```

La regola del giudizio «Scorta che non c'è»: dentro la cella, «dentro la cella del volo seguito alle hh:mm:ss (*radar*): missione fallita»; presi per la minaccia, «presi per la minaccia alle hh:mm:ss (*quadro*): un'eco che segue un aereo di Stato, missione fallita». Il compito «non essere visto» (§E5.3.14) resta separato e giudica per conto suo.

**I voli dichiarati.** `[[compiti.volo]]` nel foglio:

| Chiave | Che cosa |
|---|---|
| `nominativo` | come si mostra; obbligatorio |
| `tipo` | un tipo di `militari.toml` |
| `ruolo` | «incidente» o «scorta»; obbligatorio |
| `patto` | dell'est (vero, di serie) o dell'ovest |
| `dopo_s` | quando è al primo punto, già in quota, in secondi dalla partenza |
| `quota_m` | la quota della rotta |
| `via` | i punti, `[lat, lon]`, almeno due |
| `atterra` | una base di `militari.toml`; senza, esce dal cielo all'ultimo punto |

E in `[compiti]`: `evento = "incidente"` (oltre ad `"aereo_smarrito"` della 0.89), con `evento_dopo_s`. Un foglio con l'evento «incidente» senza un volo col ruolo «incidente» si rifiuta. `CalendarioAereo::genera_dichiarati`: il volo parte già in quota al primo punto (al più basso 300 m sopra il terreno), va dritto da un punto all'altro alla velocità vera del tipo (almeno 40 m/s), con un punto ogni 1500 m; con una base, il finale da 5 km sull'asse della pista a 3°, il contatto e la corsa, come l'aereo smarrito a Nohra. Nessuna estrazione: tutto viene dal foglio. Si aggiungono **dopo tutti gli altri voli**, con le code dopo le loro, e il calendario si riordina per ora in modo stabile: i voli di sempre non cambiano. Valgono a regola accesa e col traffico militare; a regola spenta i due fogli non sono offerti.

**Il pilota dei tratti** (`pilota_tratti.hpp`) segue il volo del compito «segui» a `segui_dietro_m` (di serie 11 km) dietro di lui e `segui_lato_m` di lato; con `segui_altezza_m` > 0 (di serie 100 m) a tanto sul suolo, se no `segui_sotto_m` sotto la sua quota. Se gli è davanti, gira al largo di `segui_largo_m` (25 km) dalla parte dove già si trova finché il volo non è passato, poi gli si mette in coda. La velocità la regola sulla distanza. Per le prove e le istantanee, `--irst` fa accendere l'IRST al pilota un secondo dopo l'inizio, col suo interruttore: il comando va sul nastro.

| Parametro | Valore | Unità | Chiave (`fascicolo_096.toml`) | Natura |
|---|---|---|---|---|
| Incidente: probabilità al giorno (gf, crisi, gl, gc) | 0,002; 0,002; 0; 0 | — | `[incidente] p_giorno` | STIMA: un trasporto perso nel teatro un giorno su cinquecento, dichiarato raro (nessuna fonte dà una frequenza per il teatro) |
| Incidente: ore | 8–20 | h | `ore` | PROPOSTA DI GIOCO: quando volano i trasporti del calendario |
| Incidente: chi può cadere | TRASPORTO_SOV, TRASPORTO_USA | — | `missioni` | i trasporti di `militari.toml` |
| Inchiesta: prima e dopo l'urto | 300; 1800 | s | `prima_s`, `dopo_s` | PROPOSTA DI GIOCO |
| Inchiesta: raggio d'un'eco o d'un testimone | 20 000 | m | `raggio_m` | PROPOSTA DI GIOCO |
| Allerta: il centro all'erta se l'urto è entro | 150 000 | m | `settore_m` | STIMA, come per il militare col guasto (nodo 51) |
| Allerta: tensione in più per i caccia | 1,0 | — | `tensione` | PROPOSTA DI GIOCO |
| Il comando lo dice, dopo l'urto | 60 | s | `avviso_dopo_s` | PROPOSTA DI GIOCO |
| Il richiamo, dopo l'avviso | 20 | s | `scena_missione.cpp` | PROPOSTA DI GIOCO |
| Volo verso Berlino Ovest: probabilità al giorno | 0,002; 0,003; 0; 0 | — | `[tempelhof] p_giorno` | STIMA: pochi casi in un anno su tutti i voli del blocco |
| Volo verso Berlino Ovest: ore | 7–20 | h | `ore` | PROPOSTA DI GIOCO |
| Seguito: distanza | 2000–30 000 | m | `[scorta] segui_min_m`, `segui_max_m` | PROPOSTA DI GIOCO (il massimo da ciò che l'IRST prende da dietro, STIMA dei dati dei sensori) |
| Rapporto: chi passa entro | 10 000 | m | `vicino_m` | PROPOSTA DI GIOCO |
| Minaccia: entro; per | 8000; 60 | m; s | `minaccia_m`, `minaccia_s` | PROPOSTA DI GIOCO |

Senza il file valgono i numeri scritti in `fascicolo.hpp`, che per il seguito e la minaccia sono diversi (25 000 m e 20 000 m): il file del gioco li cambia. Un file sbagliato si rifiuta col suo nome.

**Le frequenze misurate.** Su 40 000 giorni in guerra fredda, col seme 1986: **78 incidenti** e **83 voli verso Berlino Ovest**. Nessun foglio di prima riceve un evento nuovo: al giorno di ogni foglio (e al giorno dopo, per una sortita rinviata), col seme del teatro, a ogni gradino, il seme non li dà. Per un esercizio, es14, il seme al giorno del suo file darebbe l'incidente, ma l'addestramento non ha eventi di teatro.

**I due fogli, volati** dal pilota dei tratti (numeri del modello):

| Foglio | Volo | Esito |
|---|---|---|
| «Non essere la spiegazione» | in cerchio su P, obbedendo al richiamo; niente accanto | riuscita, voto 5 |
| «Non essere la spiegazione» | dopo l'urto verso il luogo, a 1200 m: un'eco non correlata su ZGS FUERSTENWALDE a 20 km dal luogo; una coppia del Patto decolla da Köthen | fallita, voto 2; il rapporto di minoranza |
| «Scorta che non c'è» | 11 km dietro, 100 m sul suolo, girato al largo di 25 km finché non era passato: seguito 309 s, mai dentro la cella, mai presi per la minaccia | riuscita, voto 5 |
| «Scorta che non c'è» | 300 m dietro, alla sua quota: dentro la cella (BROCKEN P-18), presi per la minaccia (ZGS FUERSTENWALDE), visti dall'equipaggio | fallita |

A 2400 m o a 300 m sul suolo l'est tiene il Prizrak e lo prende per la minaccia; di notte l'IRST perde l'An-26 oltre una quindicina di chilometri.

**L'identità.** Il fascicolo, l'inchiesta, il seguito e i giudizi stanno fuori dall'impronta: si leggono e basta. Senza un incidente né un volo da seguire `fascicolo_passo` non tocca lo stato del volo. L'incidente sì (il volo cade, il centro all'erta, la tensione dei caccia), e i voli dichiarati sono voli del calendario: per questo stanno solo nei fogli nuovi e negli eventi del giorno, che nessun foglio di prima riceve. L'impronta del pilota di prova su «Porta aperta» resta **B11DD66B7D36DB3C**, 28 776 passi (479,6 s), PARZIALE 3, invariata.

**Il nastro.** Formato `PRZRPLY9` invariato, nessun tasto né bit nuovo. La regola **non si scrive sul nastro**: è accesa di serie e spenta per i nastri di versione più bassa della 0.96.0 (`scena_replay.cpp`), che si rivedono senza fascicolo, senza gli eventi nuovi, col calendario e il giudizio della 0.95. Gli eventi del giorno si rifanno dal seme e dalla data; i voli dichiarati e l'incidente del foglio stanno nel foglio, che il nastro porta. Lo stesso volo rivisto dal nastro dà lo stesso fascicolo (provato su T11).

**D80 e D81** (solo disegno). D80: nel replay, nelle viste del pilota ed esterne, la striscia della radio scende sotto la barra in alto, alta 16 punti (`VoloProva::testata_replay`), invece di restarne coperta (E6). D81: nel debriefing dei giorni dopo (pagina PROVE) e nel fascicolo le righe vanno a capo dentro il foglio con `a_capo_px`, invece di essere tagliate (due righe uscivano dal margine destro); a regola spenta la pagina PROVE è com'era.

**Che cosa non fa.** Il fascicolo non cambia il voto e non ha l'orario dei voli (T6). Il volo verso Berlino Ovest non è un volo nel cielo. L'occhio di linea non ha sensori nuovi (G11): è un rapporto isolato. L'allerta dopo un incidente non tocca batterie, radar e quadri. I voli dichiarati non decollano. Nessun ordine chiede un sorvolo negabile, e la ricognizione che lo renderebbe utile non c'è.

### E5.3.22 L'avversario in pace e in crisi (nodo 97)

*Nodo 97, versione 0.97.0; regola `avversario_097` (A1, §A1.3.8). Progetto: `docs/10_progetto_missioni_traffico_conflitto.md` §3.5 (la prima e la seconda tabella: «In volo», «A terra», «Dopo che ci ha scoperti»), §8.1 riga 97, §9.3 (le attività per gradino sono PROPOSTA DI GIOCO, quante e quando STIMA); concept `docs/05_concept_ricognizione.md` §5.1–§5.3 (il fascicolo del bersaglio, l'età dell'informazione, la tabella degli errori) e §6.4 (le reazioni). Fonti: dossier 04 §4.2 (le batterie I-HAWK in tensione), 11 §2.0 e 23 §3.11 (le CAP), 23 §3.4–§3.5 (aree e orari dell'addestramento basso), §3.7 e §3.17 (ricognizione e trasporti), 18 §5.3 (le esche) e §11.5 (le reazioni), 30 §2.1 (il Nike a siti fissi). Codice: `app/avversario.{hpp,cpp}` (`DatiAvversario`, `CrisiTeatro`, `posizione_reparto`, `seme_posto`, `eta_informazione_h`, `lascia_esca`, `porta_esca`, `data_teatro`), `app/volo_avversario.cpp` (`VoloProva::Avversario097`, `leggi_avversario`, `calcola_avversario`, `aggiorna_avversario`, `fuori_dal_noto`, `prepara_esche`), `app/traffico_aereo.{hpp,cpp}` (le missioni «crisi» con la serie `SALE_097`, l'addestramento a terra, `effetto_avversario`), `app/nato.cpp` (i reparti spostati e `tutte_pronte`), `app/stato_teatro.*` (`scoperti_h`, la riga `Y|`), `app/scena_missione.cpp` (`righe_difese`, la carta). Dati: `data/scenari/avversario_097.toml`, `data/traffico_aereo/militari.toml` (`[avversario_097]` e le `[[missione_evento]]` con `evento = "crisi"`).*

**Quando vale.** `calcola_avversario` dà un `Avversario097` attivo solo se la regola è accesa, la situazione è a gradini (`conflitto_085`) col gradino del volo, il teatro non è in guerra aperta e il cielo del giorno c'è; e solo in **guerra fredda** o in **crisi**. In addestramento, in guerra limitata e convenzionale l'`Avversario097` è vuoto e il motore è quello di prima, bit per bit. In guerra fredda senza una scoperta l'`Avversario097` è attivo ma non sposta niente: dà solo l'età dell'informazione per il briefing.

**In volo: le missioni di crisi.** Quattro `[[missione_evento]]` con `evento = "crisi"` in `militari.toml`. Volano solo a regola accesa e in crisi (`eventi.avversario == 1`), in una chiamata loro di `genera_militari` con la serie `SALE_097`, **dopo tutti gli altri voli** e con le code che restano; il calendario poi si riordina per ora, in modo stabile. I voli di sempre non cambiano d'un numero.

| Missione | Tipo | Basi; aerei; nominativo | Formazioni al giorno; aerei | Ore; giorni | Quota; tratto | Via; radio |
|---|---|---|---|---|---|---|
| `PATTUGLIA` | orbita | Bitburg; F-15; SABER (inventato) | 6; 2 | 7–17; tutti | 7600 m; 90 min | (50,95 N 9,35 E) → (50,53 N 9,55 E), circa 48 km parallela al confine, 30–40 km dentro la RFT; `GCI_NATO` |
| `RINFORZO` | trasferta a Sickels | Rhein-Main; C-130; MAC [B] | 6; 1 | 6–22; tutti | 4500 m | —; zona |
| `RICOGNIZIONE` | orbita | Rhein-Main; RC-135 o C-130; ASK, HERKY | 1; 1 | 0–24; tutti | 8000 m; 240 min | (50,2 N 9,5 E) → (51,4 N 9,4 E), l'orbita di pace, 30–50 km dal confine; zona |
| `PATTUGLIA_PATTO` | orbita | Köthen, Merseburg; MiG-23; tre cifre inventate | 16; 2 | 0–24; tutti | 6000 m; 90 min | (51,25 N 11,05 E) → (50,55 N 11,15 E), 50–60 km dentro la RDT, lontano dalla Sosna; `GCI_PATTO` |

Numeri **STIMA**, l'idea **PROPOSTA DI GIOCO**. La base della CAP: F-15 a 6000–9000 m su gambe di 40–60 km, «non è routine in pace» [M] (dossier 23 §3.11, dal dossier 11 §2.0). L'E-3 che guida la pattuglia è l'orbita di crisi NATO 51 di `data/sensori/awacs.toml`, che c'è dalla 0.72 (dall'allerta in su, giorno e notte). I rinforzi dagli Stati Uniti con C-5 e C-141 arrivano fuori dal teatro, e quei tipi non ci sono. Ogni volo nuovo ha il suo piano, i guasti del calendario (il 2 % d'abort) e la sua radio, come ogni volo militare, e c'è anche se il giocatore non passa di lì. Nessun tipo, reparto o base nuovi.

**Meno addestramento NATO.** In crisi, nella chiamata di sempre (serie 0), le formazioni delle missioni in `[avversario_097] addestramento` (BASSO_F16, BASSO_TORNADO, BASSO_F4, A10, HEERESFLIEGER, TANGO) restano a terra se `uniforme(h ⊕ SALE_097, 97) ≥ crisi_addestramento_resta` (0,5, STIMA): un'estrazione loro, e le code si consumano come se volassero. Gli altri voli non cambiano. `effetto_avversario()` conta i voli nuovi (`nuovi`) e quelli rimasti a terra (`a_terra`).

**In guerra fredda il calendario non cambia.** C'era già ciò che il §3.5 chiede: l'addestramento basso nelle aree del dossier 23 §3.4 (LFA 3 Nordhessen; i confini del 1986 non si sono trovati: STIMA) e negli orari del §3.5 (feriali 9–17 [M]; la pausa delle 12:30–13:30 da maggio a ottobre, dal 1986 [A]); `RICOGNIZIONE`, 236 voli l'anno su tutto il confine [M], qui 0,35 al giorno; l'E-3 del calendario; le pattuglie dell'11° ACR.

**Che cosa c'era già, e non si rifà.** L'orbita propria dell'E-3 in crisi (`awacs.toml`, 0.72); «più coppie pronte», cioè la prontezza dei caccia d'allarme che si dimezza con la tensione da 1 (`caccia.cpp`); i reparti del Patto «nei campi» in crisi (la catena del Patto in allerta, nodo 84). Le pattuglie del calendario **non intercettano**: chi si alza per una traccia resta la coppia d'allarme delle basi d'allarme.

**A terra: la dispersione in crisi.** `CrisiTeatro::di` dà l'ora della prima notte:

```
durata   = giorni₀ + ⌊caso(seme, 1, 0) · (giorni₁ − giorni₀ + 1)⌋            2–6 giorni, dal seme del teatro soltanto
primo    = min(giorno_riferimento, giorno del volo) − durata                giorno_riferimento = 290, il 17 ottobre 1986
inizio_t = primo · 24 + ora_spostamento                                     le 2 di notte
```

Le ore sono **ore del teatro**, giorno dell'anno × 24 + ora. La crisi è la stessa per tutte le sortite. `posizione_reparto(chi, t, scoperti_t)` dice dove sta un reparto all'ora t:

```
t < inizio_t                     →  −1, il sito di pace (la crisi non era cominciata)
notti = ⌊(t − inizio_t) / 24⌋;  posto = 0                       la notte 0 lascia il sito di pace
per n = 1 … notti:
   quando   = inizio_t + 24 n
   accelera = scoperti_t ≥ 0  ∧  quando > scoperti_t  ∧  quando − scoperti_t ≤ 24 · scoperti_giorni
   se caso(seme ⊕ nome(chi), 2, n) < (accelera ? p_notte_scoperti : p_notte):  posto = n
```

Il posto n si sceglie con `VoloProva::posto_piano` (terreno piano, lontano dalle città grandi, dentro il teatro: la stessa regola delle batterie spostate in guerra), a una distanza fra i due estremi della forbice, in ogni direzione, col seme `seme_posto(seme, chi, n)`. Chi si sposta:

| Che cosa | Da dove | Distanza | Da quando |
|---|---|---|---|
| Batterie I-HAWK (`slice_fulda.toml`, `siti` e `siti_teatro` con `sito = "batteria_ihawk"`) | il sito di pace, la posizione permanente del catalogo | `hawk_km` 3–10 km | la notte 0 |
| SAM mobili a lungo raggio (`lunghi`: il Patriot) | la posizione di schieramento di `nato_fulda.toml` | `lunga_km` 3–10 km | la notte 1; la notte 0 sta alla posizione dei dati |
| Il corto raggio (`mobili`: Roland, Gepard, Redeye, FK 20, Chaparral, Vulcan, Stinger) | la posizione di schieramento | `corta_km` 1–4 km | la notte 1; la notte 0 sta alla posizione dei dati |
| Nike Hercules, TPS-43E | — | non si spostano: siti fissi [M] (dossier 30 §2.1); il TPS-43E è una stazione fissa in questa ricostruzione | — |

Per l'I-HAWK è storia: «ogni batteria aveva una posizione permanente NATO, ma in tensione si spostava, anche ogni notte» [M] (dossier 04 §4.2). Qui si sposta tutta la batteria insieme: l'unità d'assalto che si muoveva per prima e la mezza batteria che restava pronta non ci sono (semplificazione). La probabilità 0,5 per notte viene dalla tabella «Gli errori del fascicolo» del concept 05 §5.3 («bersaglio mobile spostato», crisi 50 %): STIMA.

**Il reparto spostato è un reparto vero.** `aggiorna_avversario`, chiamato da `ScenaMissione::nuova` quando gradino, giorno, ora e stato del teatro sono quelli del volo, rifà la difesa (`crea_difesa`) se l'`Avversario097` è cambiato. La batteria I-HAWK si costruisce al suo posto vero; i reparti dello scenario NATO si costruiscono spostati (`schieramento->spostati`), pezzi e radar d'allarme insieme. Il posto è uno per tutto il volo: lo spostamento è di notte, fra un volo e l'altro.

**L'informazione del comando** (il fascicolo del bersaglio, 05 §5.1–§5.2). `eta_informazione_h(seme, giorno del volo, gradino, coperte)`:

```
u = caso(seme, 3, giorno del volo)
crisi:          età = ore₀ + (ore₁ − ore₀) · u                       10–60 h, «ELINT E FOTO»
guerra fredda:  età = 24 · (giorni₀ + (giorni₁ − giorni₀) · u)       3–20 giorni, «FOTO SATELLITE»;  × coperte_x se coperte
info_t = t del volo − età
```

Il comando sa ogni batteria I-HAWK al posto di `posizione_reparto(chi, info_t, scoperti_t)`. `VoloProva::scarto_noto` aggiunge alla differenza della campagna (gli spostamenti di guerra) la differenza fra il posto vero e il posto noto: così la carta del briefing e la lista dei bersagli in volo mettono la batteria **dove la sa il comando**. `fuori_dal_noto()` conta le batterie col posto vero diverso dal noto. Un'informazione sbaglia solo se fra `info_t` e il volo c'è una notte, alle 2, in cui la batteria si è spostata.

**L'ordine e le carte.** `righe_difese()` dà le righe a matita, sotto «AVVERSARIO: …» (o sotto le righe degli eventi), solo con l'`Avversario097` attivo e non sul foglio 2:

```
"DIFESE: " + fonte + " DEL " + gg.mm(info_t) + ", " + (età < 48 h ? "<ore> ORE." : "<⌊(ore + 12)/24⌋> GIORNI.")
"IN CRISI SI SPOSTANO DI NOTTE."                      in crisi
"CI HANNO VISTI IL " + gg.mm(scoperti_t) + "."        nei giorni della reazione
```

Sulla carta del briefing, sotto il nome I-HAWK, la data `gg.mm` dell'informazione a matita blu; sulla carta del debriefing niente data, e la batteria al posto vero. Le esche: al briefing solo quelle che il comando crede batterie (`nota`), col simbolo SAM e il nome «I-HAWK» (in crisi nessuna: l'esca sta al sito di pace, che la carta segna già quando il comando sa solo quello); al debriefing tutte, col nome «ESCA». Tutto filtrato come il nemico e i SAM (la legenda).

**Le esche.** Due generi, solo accanto alle batterie che in questo volo ci sono:

| Quando | Dove | Probabilità | Il comando la crede una batteria se |
|---|---|---|---|
| Crisi, quando la batteria lascia il sito di pace (`lascia_esca`, una per batteria) | al sito di pace | `p_esca` 0,2; `p_esca_scoperti` 0,4 nei giorni della reazione | sa la batteria solo al sito di pace (`noto < 0`) |
| Guerra fredda, dopo la scoperta (`porta_esca`, una per scoperta: l'estrazione cambia con l'ora della scoperta) | a 2–5 km (`esca_fredda_km`) dal posto della batteria, dagli `esca_dopo_h` = 24 h dopo la scoperta | `p_esca_fredda` 0,5 | `info_t ≥ scoperti_t + esca_dopo_h` |

STIMA: 05 §5.3 («esca al posto del vero», crisi 20 %). Le esche gonfiabili e rigide di radar e mezzi c'erano, anche per l'esercito tedesco [B] (dossier 18 §5.3, rapporto DTIC ADA099800); un'esca per batteria I-HAWK nel 1986 non è documentata. **L'esca è solo disegno** (`prepara_esche`): i modelli della batteria di quel posto, spostati sul punto dell'esca; nessun radar, nessuna emissione, fredda al termico (05 §5.4, niente generatori), non si colpisce.

**Dopo che ci ha scoperti** (05 §6.4; dossier 18 §11.5; PROPOSTA DI GIOCO). Alla fine d'un volo (`chiudi_sortita`) in guerra fredda o in crisi, non in guerra aperta, se il registro delle prove ha un indizio della NATO di grado ≥ `scoperti.grado` (3: traccia registrata, la scala del dossier 23 §4.8), lo stato scrive `scoperti_h` = l'ora del teatro della fine del volo (riga `Y|`, §E5.3.4). Il volo dopo la riporta sulla sua scala (`scoperti_t`) e la reazione vale se `0 ≤ t − scoperti_t ≤ 24 · scoperti_giorni` (7 giorni, STIMA). Nello stesso volo reagiscono soltanto le catene che c'erano già: il centro all'erta, i caccia d'allarme.

| Gradino | Reazione | Come |
|---|---|---|
| Guerra fredda | «radar accesi più a lungo» | `pronte`: le batterie SAM di `nato_fulda.toml` con `pronta_in_pace = false` (il Nike di Schöneck, il Patriot di Hanau) si mettono in posizione coi radar accesi (`schieramento->tutte_pronte`) |
| Guerra fredda | «attività coperte» | l'età dell'informazione × `coperte_x` = 2 (PROPOSTA DI GIOCO) |
| Guerra fredda | «esche» | `porta_esca`, sopra |
| Crisi | «dispersione accelerata» | dalle notti dopo la scoperta `p_notte_scoperti` = 0,85 invece di 0,5; le esche al sito con 0,4 (STIMA) |

| Parametro | Valore | Unità | Chiave (`avversario_097.toml`) | Natura |
|---|---|---|---|---|
| Da quanti giorni dura la crisi al 17 ottobre | 2–6 | giorni | `[crisi] giorni`, `giorno_riferimento` = 290 | STIMA; PROPOSTA DI GIOCO (è cominciata prima) |
| Ora dello spostamento | 2 | h | `ora_spostamento` | STIMA |
| Probabilità di spostarsi per notte; dopo la scoperta | 0,5; 0,85 | — | `p_notte`, `p_notte_scoperti` | STIMA (05 §5.3, crisi 50 %) |
| Distanza: I-HAWK dal sito di pace; Patriot; corto raggio dalla posizione di schieramento | 3–10; 3–10; 1–4 | km | `hawk_km`, `lunga_km`, `corta_km` | STIMA |
| Chi si sposta; a lungo raggio | patriot, roland, gepard, redeye, fk20, chaparral, vulcan, stinger; patriot | — | `mobili`, `lunghi` | il Nike no: siti fissi [M] |
| Esca al sito lasciato; dopo la scoperta | 0,2; 0,4 | — | `p_esca`, `p_esca_scoperti` | STIMA (05 §5.3, crisi 20 %) |
| Età dell'informazione: guerra fredda; crisi | 3–20 giorni; 10–60 ore | — | `[informazione]` | STIMA (05 §5.2) |
| Fonte: guerra fredda; crisi | FOTO SATELLITE; ELINT E FOTO | — | `fonte_guerra_fredda`, `fonte_crisi` | PROPOSTA DI GIOCO |
| La scoperta: grado della prova NATO; durata | 3; 7 | —; giorni | `[scoperti] grado`, `giorni` | PROPOSTA DI GIOCO; STIMA |
| Guerra fredda: SAM non pronti accesi; informazione × | sì; 2 | — | `sam_pronti`, `coperte_x` | PROPOSTA DI GIOCO |
| Guerra fredda: esca accanto alla batteria; distanza; dopo | 0,5; 2–5 km; 24 h | — | `p_esca_guerra_fredda`, `esca_guerra_fredda_km`, `esca_dopo_h` | STIMA |
| Addestramento NATO che resta in crisi | 0,5 | — | `militari.toml`, `[avversario_097] crisi_addestramento_resta` | STIMA |

Senza il file valgono i numeri scritti in `avversario.hpp`, gli stessi. Un file sbagliato si rifiuta col suo nome (`crisi_addestramento_resta` fuori da 0–1, per esempio).

**Le misure** (col seme 1986, numeri del modello).

- Il 17 ottobre: in guerra fredda 56 voli d'addestramento, in crisi 28; i voli nuovi della crisi sono 22 aerei di `PATTUGLIA`, 64 di `PATTUGLIA_PATTO`, 2 di `RICOGNIZIONE`, 9 di `RINFORZO`. Un giorno di crisi costa circa 70 ms di generazione in più.
- Dal 13 al 26 ottobre, in guerra fredda: 372 voli bassi d'addestramento, nessuno fuori dalle 8–16:30; 9 voli di ricognizione, in 9 giorni.
- Su 2000 teatri, per un volo alle 22: un'informazione di 12 ore non sbaglia mai (nessuna notte in mezzo), una di 60 ore sbaglia 1514 volte, dopo la scoperta 1953.
- «Bersaglio di controllo» in crisi: informazione ELINT E FOTO del 15.10, 52 ore; la batteria della missione è al quarto posto della crisi (indice 3), a 3,5 km dal sito di pace, e il comando la sa al secondo (indice 1): la carta la sbaglia; 11 reparti NATO spostati.

**L'identità.** A regola spenta, in guerra fredda senza scoperta, in guerra limitata e convenzionale: il calendario e lo scenario sono quelli di prima, bit per bit. In guerra fredda la sola cosa nuova è la riga a matita, fuori dal volo. «Porta aperta» è in guerra convenzionale: l'impronta del pilota di prova resta **B11DD66B7D36DB3C**, 28 776 passi (479,6 s), PARZIALE 3, invariata.

**Il nastro.** Formato `PRZRPLY9` invariato, nessun tasto né bit nuovo. La regola **non si scrive sul nastro**: è accesa di serie e spenta per i nastri di versione più bassa della 0.97.0 (`scena_replay.cpp`). La dispersione, l'informazione e le esche si rifanno dal seme, dal giorno e dall'ora; l'ora della scoperta sta nello stato del teatro, che va nell'intestazione del nastro (§E5.3.4). Un volo di crisi intero rigiocato dal nastro torna fedele (§E5.7).

**Che cosa non fa.** L'avversario in guerra: pacchetti, ricognizione armata, attacchi alla Sosna (dalla 0.98.0, §E5.3.23). Le pattuglie che intercettano. I ricognitori e gli aerei d'ascolto del Patto più vicini al confine (i loro tipi non ci sono). Lo spostamento dei radar durante il volo. La batteria che si sposta a pezzi. Le esche che emettono.

### E5.3.23 L'avversario in guerra (nodo 98)

*Nodo 98, versione 0.98.0; regola `avversario_098` (A1, §A1.3.8). Progetto: `docs/10_progetto_missioni_traffico_conflitto.md` §3.5 (le colonne di guerra della prima e della seconda tabella), §7, §8.1 riga 98; visione `docs/00_VISIONE.md` §4.1 (E6: l'operazione aerea di fronte, il fuoco amico al rientro). Fonti: dossier 05 §2 (l'operazione aerea: §2.3 i due colpi a 8 ore [A], §2.5 i corridoi e il disturbo dedicato [A]/[M], §2.6 la pulizia dello spazio aereo [M], §2.8 le piste chiuse e riaperte [A]); dossier 11 §3.0 (i profili e i pacchetti della NATO [M], il contraerodromo, l'interdizione e la FOFA) e §3.3 (l'A-10 contro le colonne [A]); dossier 30 §2.1 (i reparti NATO del 1986); dossier 32 §4 e §8 (le difese del Patto, le armi a vista in guerra). Codice: `app/traffico_aereo.{hpp,cpp}` (il tipo «attacco», `EventiCalendario::avversario` 2 e 3, la serie `SALE_098`, il filtro della zona, `effetto_avversario().guerra`), `app/volo_prova.cpp` (`prepara_calendario`), `app/volo_guerra.cpp` (`VoloProva::DatiGuerra098`, `avversario_098_acceso`, `cielo_di_guerra`, `scorte_in_comune_098`, `rientro_fuori_corridoio_098`, `guerra_passo_098`, `righe_guerra`), `app/volo_patto.cpp` (il motore dell'intruso, il fuoco amico), `app/missione.cpp` (gli eventi e le osservazioni). Dati: `data/traffico_aereo/militari.toml` (in fondo, le `[[missione_evento]]` con `evento = "guerra_limitata"` e `evento = "guerra"`), `data/scenari/avversario_098.toml`.*

**Quando vale.** `avversario_098_acceso()`: la regola accesa, la situazione a gradini (`conflitto_085`) e un gradino del volo. Due casi, decisi in `prepara_calendario`:

| Caso | Condizione | Il calendario |
|---|---|---|
| Guerra limitata | gradino `guerra_limitata` | quello del gradino (§E5.3.18), e in più le missioni «guerra_limitata» (`EventiCalendario::avversario` = 2) |
| Il cielo di guerra | `cielo_di_guerra()`: lo stato del teatro dice `guerra_aperta` | **solo** le missioni «guerra»: gli eventi del giorno si azzerano (`ev = EventiCalendario{}`, `avversario` = 3), e `genera` salta i civili, i militari di sempre, la copertura, l'allarme generale, l'aereo smarrito, la cisterna e i voli dichiarati |
| La sortita che apre la guerra | guerra convenzionale, il teatro non ancora in guerra aperta | il cielo della 0.93, come prima: nessuna missione di guerra |
| Guerra fredda, crisi | — | come alla 0.97 (§E5.3.22) |

Fino alla 0.97 `prepara_calendario` non dava nessun calendario col teatro in guerra aperta (dalla 0.55): niente civili, niente militari, e quindi niente caccia d'allarme, niente quadri dei centri, niente intrusi per il Patto. Dalla 0.98, a regola accesa, il cielo di guerra prende il suo posto. **La sortita che apre la guerra** («Porta aperta», o qualunque foglio in guerra convenzionale da un teatro non ancora in guerra aperta) vola col cielo pieno della 0.93: è una condizione del teatro, non un'eccezione per il foglio, e la partita veloce usa lo stesso teatro della campagna. Così l'impronta del pilota di prova non cambia.

**Il tipo «attacco».** Un genere nuovo di missione militare (`MissioneMilitare::Tipo::attacco`): in transito fino al primo punto della via (alla quota `transito_m`), poi giù e bassi (`quota_agl_m` dal suolo) lungo la via fino all'ultimo punto, il bersaglio (`t_sul_bersaglio`); indietro per la stessa via, il **corridoio**, fino al primo punto; poi risale e torna alla sua base col finale di sempre. Profili dal dossier 11 §3.0 [M]: ingresso a 60–150 m, 850–1000 km/h; F-16 e A-10 di giorno in coppia o quartetto, Tornado anche di notte. Radio vuota: silenzio radio sul tratto basso, come i voli bassi. La spazzata usa lo stesso tipo con una quota assoluta (`quota_m`).

**Le missioni.** Tutte **STIMA** nelle rotte, nei numeri e nelle ore; che ci siano è **PROPOSTA DI GIOCO**; tipi, basi e reparti sono quelli già dichiarati in `militari.toml`; i nominativi sono inventati (dossier 23 §5.4). Le formazioni al giorno sono il numero di serie che `genera_militari` divide fra le basi ed estrae col caso, come per ogni missione militare.

| Missione | Evento | Tipo | Basi; aerei; nominativo | Formazioni al giorno × aerei | Ore di partenza | Quota | Bersaglio, via |
|---|---|---|---|---|---|---|---|
| `RICOGNIZIONE_ARMATA` | guerra_limitata | attacco | Hahn, Ramstein; F-16; COBRA | 4 × 2 | 7–17 | 120 m dal suolo | fino a oltre la Werra, (50,85 N 10,45 E) |
| `COLPO_RADAR` | guerra_limitata | attacco | Büchel; Tornado; GERMAN AIR FORCE | 1 × 2 | 0–24 | 90 m | il posto della compagnia radar di Breitungen (posto STIMA), (50,76 N 10,32 E) |
| `COLPO_PONTE` | guerra_limitata | attacco | Sembach; A-10; HOG | 1 × 2 | 8–16 | 100 m | un punto della valle della Werra, (50,81 N 10,23 E) |
| `COLPO_COMANDO` | guerra_limitata | attacco | Pferdsfeld; F-4F; GERMAN AIR FORCE | 1 × 2 | 6–18 | 120 m | verso Ohrdruf, la 39ª divisione dei dati, (50,83 N 10,73 E); passa a 8 km dalla Sosna |
| `SCORTA` | guerra_limitata | orbita | Bitburg; F-15; SABER | 8 × 2 | 0–24 | 7000 m, 90 min | (50,75 N 9,60 E) → (50,45 N 9,75 E); `GCI_NATO` |
| `SOCCORSO` | guerra_limitata | area | Fritzlar; UH-1; RESCUE | 2 × 1 | 6–20 | 100 m dal suolo, 60 min | lungo il confine dal lato NATO, (50,55–50,85 N, 9,80–10,00 E) |
| `PACCHETTO_SOSNA` | guerra | attacco | Büchel; Tornado; GERMAN AIR FORCE | 2 × 4 | 2–22 | 90 m | la Sosna, (50,81 N 10,84 E) |
| `PACCHETTO_NOHRA` | guerra | attacco | Hahn, Ramstein; F-16; VIPER | 3 × 4 | 6–18 | 100 m | Nohra, (51,00 N 11,26 E) |
| `PACCHETTO_HASSLEBEN` | guerra | attacco | Nörvenich; Tornado; TIGER | 2 × 4 | 0–24 | 90 m | Hassleben, (51,27 N 11,00 E) |
| `SOPPRESSIONE` | guerra | attacco | Spangdahlem; F-4 (l'F-4G con l'F-4E, «hunter-killer» [M], 30 §2.1 [B]); SNAKE | 3 × 2 | 5–19 | 120 m | il battaglione Buk di Meiningen, (50,568 N 10,415 E) |
| `INTERDIZIONE` | guerra | attacco | Sembach; A-10; HOG | 4 × 2 | 7–17 | 100 m | le strade dietro il confine, (50,75 N 10,35 E); contro le colonne [A] (11 §3.3) |
| `PATTUGLIA_GUERRA` | guerra | orbita | Bitburg; F-15; SABER | 8 × 2 | 0–24 | 7600 m, 90 min | la gamba della crisi (§E5.3.22); `GCI_NATO` |
| `SPAZZATA` | guerra | attacco | Bitburg; F-15; LIMA ALPHA | 2 × 4 | 5,5–17,5 | 6000 m | oltre il confine fino a (51,10 N 11,10 E); `GCI_NATO` |
| `ONDATA_1` | guerra | attacco | Altenburg, Allstedt; MiG-27, Su-17; 301 | 6 × 4 | 5–6 | 150 m | il corridoio di Fulda contro la fascia HAWK, (50,42 N 9,75 E) |
| `ONDATA_2` | guerra | attacco | Großenhain; Su-24; 505 | 4 × 2 | 13–14 | 150 m | il corridoio fino a Fritzlar, (51,114 N 9,288 E) |
| `DISTURBO` | guerra | orbita | Nohra; Mi-8; 214 | 2 × 1 | 4,5–14,5 | 1500 m, 120 min | dietro il confine, (50,95 N 10,45 E) → (50,65 N 10,55 E); `GCI_PATTO` |
| `SCORTA_PATTO` | guerra | orbita | Köthen, Merseburg; MiG-23; 600 | 4 × 2 | 4,5–14,5 | 5000 m, 60 min | sopra il corridoio, (50,95 N 10,30 E) → (50,60 N 10,40 E); `GCI_PATTO` |

**La loro natura, una per una.** La ricognizione armata e i colpi mirati sono la NATO della guerra limitata del §3.5 (dentro la zona, colpi su radar, ponti, posti comando); la scorta e il soccorso sono i «caccia» e gli «altri» della stessa colonna. In guerra convenzionale: i pacchetti sono il contraerodromo (11 §3.0, [M]) contro gli aeroporti del Patto, la Sosna compresa; la soppressione e l'interdizione vengono dallo stesso paragrafo; pattuglie e spazzate sono i «caccia» del §3.5. Per il Patto, la prima parte dell'operazione aerea di fronte (visione §4.1, E6): **due colpi massicci a 8 ore l'uno dall'altro** [A] (05 §2.3, CIA 1979), prima un'ondata che sopprime le difese in un corridoio, poi chi passa dal corridoio verso gli aeroporti [A] (05 §2.5). La CIA dava circa 200 sortite per tre corridoi in tutta l'Europa centrale: qui c'è un corridoio, ridotto (STIMA). I disturbatori sono i Mi-8 da guerra elettronica (Mi-8PPA: visione §4.1; 05 §2.5 [M]): **il disturbo non è nel motore**, sono voli coi loro piani e la loro radio. La scorta del Patto è la «pulizia dello spazio aereo» davanti alle ondate (05 §2.6 [M]).

**Le armi aria-superficie della NATO non sono nel lotto del gioco.** I voli vanno, passano, sono ingaggiati, ma non sganciano niente: niente crateri, niente danni agli aeroporti né alla Sosna (§E4.17 per l'incursione).

**Dopo tutti gli altri voli, con la loro serie.** In `CalendarioAereo::genera`, dopo i voli di sempre, gli eventi del nodo 88, l'aereo smarrito, la cisterna, i voli dichiarati e le missioni di crisi, una chiamata loro di `genera_militari` per il giorno e i due vicini con la serie `SALE_098` e le code che restano; poi il calendario si riordina per ora, in modo stabile. Una missione d'evento «guerra_limitata» o «guerra» vola **solo** in quella chiamata, e solo col suo caso (`avversario` 2 o 3). I voli di sempre non cambiano d'un numero. `effetto_avversario().guerra` conta i voli nuovi. Ogni volo ha il suo piano, i guasti del calendario (il 2 % rinuncia e torna dritto) e la sua radio, come ogni volo militare.

**Il filtro della zona.** In guerra limitata, se il foglio ha una zona (almeno tre vertici, §E5.3.18), una missione «guerra_limitata» vola solo se **tutti i punti della sua via** sono dentro la zona (`dentro_zona`); se no resta a terra per tutto il giorno. Con la zona dei quattro fogli di guerra limitata volano tutte e sei; con una zona che a est si ferma a 10,5° il colpo sul posto comando (10,73°) non vola, la ricognizione armata sì.

**Il cielo di guerra.** Col teatro in guerra aperta il calendario ha solo le undici missioni «guerra». Niente civili (anche `volo_civili.cpp` resta chiuso in guerra aperta), niente voli di pace, niente eventi di teatro, niente cisterna. Le catene che vivono sul calendario lavorano su questi voli: i caccia d'allarme, che col cielo chiuso non c'erano; il secondo motore delle difese del Patto contro un intruso NATO (§E4.10.7), che ora ha chi guardare (§E4.17).

**Le misure** (seme 1986, 17 ottobre 1986; MISURATO in `prove_avversario_098.cpp`).

- Guerra limitata, con la zona dei fogli: **65 voli nuovi su 319**; generazione circa 80 ms. Tutte e sei le missioni volano; i voli di prima hanno gli stessi punti.
- Guerra convenzionale col teatro in guerra aperta: **223 voli, 128 della NATO e 95 del Patto**, tutti di guerra; generazione circa 10 ms. La prima ondata parte fra le 5 e le 6,5, la seconda dalle 13, otto ore dopo (entro il 10 %). Il pacchetto della Sosna è sulla pista (entro 3 km, sotto 250 m dal suolo) alle 7:59, alle 13:28 e alle 18:40.
- «Porta aperta» alle 11:20 col teatro già in guerra aperta (`--teatro-ore 11.3333 --guerra-aperta`): i Buk di Mühlhausen, Bad Langensalza e Gotha lanciano sui Tornado di Hassleben, uno è abbattuto alle 11:20:57, gli altri tre rientrano; scorte in comune toccate 14 volte; PARZIALE 3, impronta 36D736195C7C9A5C.
- «Poligono in casa» dalla Sosna alla Sosna alle 13:02 col teatro in guerra aperta: l'incursione alle 13:28:23, col Prizrak in finale a 6 km dalla Sosna, un minuto prima del contatto; la pista resta aperta (l'estrazione del seme); RIUSCITA 5.
- Il fuoco amico, imponendo il rientro fuori corridoio e il risponditore muto a tutta la prima ondata alle 5:35: 2 dei nostri colpiti, 1 abbattuto; senza l'imposizione nessuno.

**L'identità.** A regola spenta, in guerra fredda e in crisi, e nella sortita che apre la guerra: il motore di prima bit per bit. «Porta aperta» col pilota di prova: **B11DD66B7D36DB3C**, 28 776 passi, 479,6 s, PARZIALE 3, invariata. Se le attività di guerra volassero anche nella sortita che apre la guerra, l'impronta sarebbe 2436224CAA6DA53B (coi soli voli della NATO 9DCE124622DDFA31; coi soli voli del Patto invariata), stessi passi ed esito: alle 11:20 i Tornado su Hassleben sono oltre il confine, tre battaglioni Buk lanciano 14 missili e ne abbattono uno, e la NATO alza i caccia d'allarme 21 s prima. È il motivo della condizione del primo passo. La Sosna attaccata al rientro non c'entra: «Porta aperta» finisce al punto U, senza rientro.

**Il nastro.** Formato `PRZRPLY9` invariato, nessun tasto né bit nuovo. La regola non si scrive sul nastro: è accesa di serie e spenta per i nastri di versione più bassa della 0.98.0 (`scena_replay.cpp`); a regola spenta, col teatro in guerra aperta, il cielo resta chiuso come prima. Il cielo di guerra, le incursioni e il fuoco amico si rifanno dal seme e dal calendario; la guerra aperta sta nello stato del teatro, nell'intestazione del nastro (§E5.3.4). Un volo nel cielo di guerra rigiocato dal nastro torna fedele, con gli stessi abbattuti (§E5.7). Da riga di comando: `--guerra-aperta`, con `--teatro-ore` (§E5.3.13).

**Che cosa non fa.** Le armi NATO aria-superficie, quindi bombe, crateri e danni alla Sosna e agli aeroporti del Patto; i SAM colpiti dalla soppressione (gli F-4G non lanciano: mancano gli AGM-45 e AGM-88 coi dati). Il disturbo dei Mi-8PPA, gli A-50, i diversivi. Le difese della NATO contro le ondate del Patto (il motore NATO guarda solo il Prizrak). Più d'un intruso alla volta per le difese del Patto. Il sito d'allarme dei MiG-29, l'R-24, l'R-3S, i Mi-24 con armi vere (§E4.17). La torre che nega l'atterraggio con la pista chiusa, il campo di riserva, le autostrade (E13). Un aereo di linea come bersaglio in guerra aperta (il cielo civile è chiuso); in guerra limitata le porte del nodo 95 valgono come prima (§E5.3.20).

### E5.3.24 Il cielo di guerra della 0.101: i Mi-8PPA (nodo 101)

*Nodo 101, versione 0.101.0; regola `fronte_101`. Dati: `data/traffico_aereo/militari.toml` (`DISTURBO` con `basi_101`, `quota_m_101`, `ore_101`; in fondo `DISTURBO_2` con `solo_101`; la base riservata `COCHSTEDT`). Codice: `CalendarioAereo::genera`, `genera_militari` (`EventiCalendario::avversario` = 4, `SALE_101`), `VoloProva::prepara_calendario`.*

Col cielo di guerra e la regola accesa il calendario ha `avversario` = 4: come 3 (§E5.3.23), e in più:

- **`DISTURBO`** parte dalla base riservata **Cochstedt** (51,856 N 11,420 E; il 292° battaglione di guerra elettronica dal maggio 1985 [M]), vola a **1000 m** sul mare (500–1000 m [M]) ed è in partenza fra le **4:18 e le 4:36** (in orbita durante la prima ondata: STIMA). Alla 0.98: Nohra, 1500 m, fra le 4:30 e le 14:30. Stesse estrazioni, stesse code: gli altri voli non cambiano.
- **`DISTURBO_2`**, solo con `avversario` = 4: Mi-8PPA di Cochstedt per la seconda ondata, due formazioni da uno fra le 12:18 e le 12:36, la stessa orbita, 1000 m. Generata dopo tutti gli altri voli, con la sua serie (`SALE_101`): le code degli altri non cambiano.

Misurato il 17 ottobre col seme di serie: 226 voli di guerra (223 alla 0.98), sei Mi-8PPA da Cochstedt nel giorno e nelle sue code; ogni altro volo identico punto per punto. In orbita dalle 4:55 alle 7:05 circa e dalle 12:53 alle 15:10. L'A-50 non c'è (volume 1, §10.20).

### E5.3.25 «Cavalleria a terra»: velivoli a terra e difese del foglio (nodo 104)

*Nodo 104, versione 0.104.0; regola `sickels_104` (A1). Foglio `data/missioni/cavalleria_a_terra.toml`. Codice: `DatiMissione::carica` e `in_toml` (`[obiettivi.velivoli]`, `[[reparto]]`), `Missione::passo` (il ramo dei velivoli), `VoloProva::velivoli_fuori_uso`, `imposta_reparti_foglio`, `crea_nato` (`volo_nato.cpp`), `ArmiNato::aggiungi_reparto` e `metti_reparto` (`nato.cpp`), `corpo_militare` (`volo_prova.cpp`). Volume 1, §12.2.8.*

**Due chiavi nuove del foglio.**

| Chiave | Che cosa | Note |
|---|---|---|
| `[obiettivi.velivoli]` `lat`, `lon`, `raggio_m`, `quanti` | l'obiettivo: `quanti` corpi del mondo di categoria `velivolo` (aerei ed elicotteri fermi di `data/mondo/mondo.bin`) entro `raggio_m` dal centro, gravi o crollati **in questo volo** | prima di `luogo` e del punto; un velivolo già fuori uso in `StatoTeatro::corpi` non conta. Il punto, se c'è, misura lo scarto. A regola spenta vale il punto |
| `[[reparto]]` `nome`, `sistema`, `posto`, `lat`, `lon`, `prua`, `pezzi`, `intervallo_m`, `faar` | un reparto NATO che c'è **solo in questo volo**, dopo quelli di `nato_fulda.toml`, con un sistema di quel file | stessa riga di pezzi e stesso stato dei reparti dello scenario (in pace il corto raggio in caserma); un sistema che non c'è: niente armi NATO nel volo, come per uno scenario sbagliato |

**Il conteggio** (`velivoli_fuori_uso(x, y, r)`): per ogni corpo segnato nei danni del volo con stato ≥ 2, se non era già ≥ 2 nello stato del teatro, se il suo modello è di categoria velivolo e se dista al più `r` dal centro. È una lettura: non tocca lo stato del volo né l'impronta. In «Cavalleria a terra» i velivoli entro 700 m sono 19 (10 nella fila nord della famiglia `aeroporto_elicotteri_usa` di `tools/mondo/militare.json`, 9 «aerei fermi» a sud della pista); ne servono 4 (PROPOSTA DI GIOCO).

**Chi è civile** (`corpo_militare`). Il censimento (`tools/modelli/unita/voci.json`) ha 1–310 NATO, 311–438 URSS e Patto, 439–648 civili, 649–655 neutrali; le voci 2000–2999 sono strutture militari. Dal nodo 38 contavano come militari solo le strutture (276–310, 432–438) e le 2000–2999: un mezzo militare fermo nel mondo (gli aerei e gli elicotteri sui piazzali, i mezzi nelle basi, le difese della famiglia delle basi) colpito valeva un edificio civile, per il voto (`Missione::penalita_civili`) e per i soccorsi. Con la regola le voci 1–438 sono militari. Misura: una KAB-500L fra il secondo e il terzo AH-1S della fila nord mette fuori uso 2 velivoli; civili 0 a regola accesa, 2 a regola spenta.

**Le difese del foglio.** Un **Vulcan** (sistema `vulcan`) e una **squadra Stinger** (`stinger`), un pezzo ciascuno, nelle due postazioni scavate della famiglia della base (50,5445 N 9,6367 E e 50,5443 N 9,6520 E). Il dossier 08 §4.8 dà «Stinger, Vulcan» come STIMA; il dossier 30 §2.2 la batteria di difesa aerea dell'11° ACR, «9 Vulcan, 12 Stinger» [B]. Quanti e dove: PROPOSTA DI GIOCO. I numeri dei sistemi sono quelli di `nato_fulda.toml` (il Vulcan non spara sotto i 50 lux, lo Stinger sotto i 10, tutti e due STIMA).

**Perché la sola difesa della missione** (`altri_siti = false`). Il dossier 08 §4.9 propone le sue missioni di prova «con il set minimo del dossier 04 §6.4», come «Porta aperta». Con gli altri siti accesi c'è la batteria I-HAWK di Wildflecken, a 22,4 km dal punto B: la KAB-500L vuole il laser fino all'impatto e la torretta guarda solo ±35° di lato (`LimitiTorretta`, la Kaira vera), così dopo lo sgancio il pilota di prova sale a 45° verso il bersaglio fino a 3000 m sul suolo, e la batteria lo lancia 1,4 s dopo l'impatto. Provate anche, col pilota di prova, la salita a 30°, 20°, 10° (la bomba arriva ancora, a 0–5 m; il primo MIM-23B parte lo stesso 1,4–2,6 s dopo l'impatto), l'uscita bassa a 60° (la torretta perde il punto: la bomba cade a 330–425 m), la picchiata in virata subito dopo l'impatto, le corse da sud-est e da sud: sempre ingaggiato e sempre caduto (da sud contro il cumulo di potassa di Neuhof, dopo un MIM-23B a 51 m). Le prove sono servite a capire, il pilota di prova è rimasto quello di sempre.

**Il cielo all'alba.** Alle 6:27 del 17 ottobre il Sole è a −3,6° (sorge alle 6:51), circa 50 lux (`lux_sole`); il tempo del teatro è sereno con la nebbia nelle valli e 6 km di visibilità. La TV della torretta vede scuro; il laser e la KAB-500L funzionano.

### E5.3.26 Il fascicolo del bersaglio e l'identificazione dichiarata (nodo 107)

*Nodo 107, versione 1.3.0; regola `fascicolo_107` (A1); decisione C8 dell'utente. Codice: `engine/app/fascicolo_bersaglio.hpp`,
`.cpp` (dati, errori, giudizio, regole d'ingaggio), `volo_fascicolo_bersaglio.cpp` (la preparazione, la foto, la carta, le sagome,
la pagina FASC, la dichiarazione, i colpi registrati), `scena_fascicolo_bersaglio.cpp` (la richiesta dalla missione, il briefing, il
rullo ID del debriefing), `volo_bersagli.cpp` (l'assistenza). Dati: `data/fascicoli/errori.toml`, `classi.toml`, `porta_aperta.toml`,
`cavalleria_a_terra.toml`. Volume 1, §8.4 e §8.5; volume 3, capitolo 3. Fonti: concept 05 §5, §12; dossier 40 §4.2, §4.5, §6, R18–R22,
R27, R29, R30, R32, R33; dossier 18 §4, §5.3, §9.1–9.3, §11.5.*

**Quando si fa.** A ogni partenza (`ScenaMissione::nuova`: il briefing, il decollo, il replay), dopo che la difesa e le strutture
sono posate, per le missioni d'attacco col punto B (non gli esercizi né i compiti senza bombe). La classe viene dall'obiettivo: una
colonna, i velivoli a terra (`aeroporto_elicotteri`), una voce del catalogo (`luogo`), o i ruoli primari del sito (`hpi`: batteria
I-HAWK; `tps43e`: radar; `mcc_antenne`, `mcc_bunker`: centro). Il centro: la media dei primari nel loro sito, i velivoli, il punto,
o il B. Se c'è `data/fascicoli/<missione>.toml`, il foglio scritto a mano sta sopra la classe. Il fascicolo è **fuori dall'impronta**
e il volo non lo legge; la preparazione costa circa 55 ms (misura della prova; due volte per partenza, briefing e decollo) e circa
100 kB di immagini.

**Il seme.** `seme della difesa ⊕ 0x0107FA5C`, mescolato col nome del file della missione e la classe (FNV), il giorno dell'anno, le
sortite dello stato del teatro e il gradino. Ogni estrazione ha la sua chiave (`caso_fasc(seme, chiave)`): aggiungere un errore non
cambia gli altri. Nessun generatore del volo è toccato.

**Lo schema.** I pezzi del mondo entro `raggio_m` dal centro: la difesa (un pezzo della difesa e una struttura del mondo nello stesso
metro sono lo stesso pezzo), le strutture del volo, i corpi del mondo (`Popolamento::corpi_vicini`, come la raccolta del ФКП),
per nome del modello, coi numeri, le posizioni e le misure del modello; il tipo (il modello della sagoma) per primo. Le cose piatte del
suolo (pista, righe di vernice, piazzali) stanno nella foto e non nello schema. Una voce è «difesa» se il modello è d'un'arma
contraerea (Vulcan, Stinger, Roland, Gepard, Chaparral, Redeye, ZU-23, Shilka, Rapier).

**Gli errori** (`estrai_errori`), per tensione: la guerra limitata e la convenzionale nella colonna «guerra».

| Errore | Guerra fredda | Crisi | Guerra | Che cosa cambia nel fascicolo | Natura |
|---|---|---|---|---|---|
| mobile spostato | 20 % | 50 % | 70 % | solo le classi mobili: al passaggio stava 500–2000 m più in là (direzione dal seme); la foto è centrata lì, coi pezzi mobili del bersaglio là e le strutture fisse dove sono; le coordinate pure | tabella STIMA (docs/05 §5.3); distanza STIMA dentro le 2–4 passate di R27 |
| esca al posto del vero | 5 % | 20 % | 30 % | solo se nel mondo c'è un'esca entro 5 km (`esche_istanze_`, nodo 97): la foto e le coordinate sono le sue | STIMA; R32 per la guerra fredda |
| nuova costruzione o difesa non segnata | 15 % | 25 % | 30 % | una voce (difesa, struttura, generatore o mezzo, non il tipo) manca dallo schema, dallo schizzo e dalla foto | STIMA |
| coordinate sbagliate | 10 % | 10 % | 15 % | le coordinate e la croce della carta 200–500 m più in là; la foto no | STIMA (docs/05 §5.3) |
| schizzo sbagliato o superato | 30 % | 30 % | 40 % | una voce disegnata 40–120 m più in là, o con un pezzo in più o in meno | STIMA |

**Che cosa può toccare un sito fisso** (dalla 1.5.1, regola `correzione_151`; PROPOSTA DI GIOCO: un satellite ripassa per anni).

| Errore | A regola accesa |
|---|---|
| mobile spostato | nella foto si spostano solo i pezzi che si muovono; terrapieni, bunker ed edifici restano dove sono. Una classe `sito_fisso` (l'aeroporto degli elicotteri) non si sposta: centro e coordinate giusti, mancano i velivoli (`ElementoFasc::assente`). Eccezione il fascicolo `[fisso]` di «Occhio della Rhön»: il posto di prima è la posizione permanente, coi suoi terrapieni |
| esca | solo per una classe mobile, e un'esca d'un modello fra le sue `sagome_esche` |
| non segnato | `segnabile_dopo`: difese, mezzi, generatori, costruzioni leggere (tende, baracche, shelter, container, reti). Prima anche terrapieni ed edifici: in «Porta aperta» mancavano i sei ferri di cavallo |
| coordinate, schizzo | come prima: sono sbagli di chi scrive o disegna |

Le probabilità e le estrazioni dal seme non cambiano; cambia l'elenco da cui si pesca la voce non segnata.

**Le fonti.** Il satellite «Kobalt»: 3–20 giorni (docs/05 §5.2, STIMA), scala dell'ingrandimento 0,5–2 m (dossier 18 §4.3; l'originale
0,3–0,5 m [B], §4.1), passaggio fra le 9:30 e le 14 (STIMA), nubi sullo 0–30 % (STIMA), grana ±6 % (PROPOSTA DI GIOCO). La carta
1:50 000: edizione 1977–1983 (STIMA), 8 km di lato (PROPOSTA DI GIOCO). L'agente: 2–10 giorni (STIMA). Per «Porta aperta» anche
l'ascolto di 6 ore che l'ordine nomina, come testo (il motore non tiene l'ELINT d'una sortita per la successiva). La luce all'arrivo:
`posizione_sole` e `posizione_luna` al giorno e all'ora del punto B del piano.

**La foto del satellite** (`fasc_satellite`). 256 × 256 punti, 16 grigi, il lato della classe (320 m la batteria, 1400 l'aeroporto:
1,25 e 5,5 m per punto). Una camera a picco sul centro di allora a `lato / (2 tan 10°)` di quota, 20° di campo, nord in alto, con una
resa sua (come il ФКП e il «Rakurs»), la luce del giorno col Sole del passaggio (ombre dei modelli, del rilievo sotto i 20°); il
terreno, le strade, i puntini; la difesa, le strutture, i corpi del mondo del bersaglio e della foto (i mobili spostati se l'errore
c'è), le esche solo se il fascicolo le ha prese per il vero. Poi l'esposizione (fino a tre volte), le nubi (un rumore a tre ottave dal
seme, tagliato alla parte coperta, con l'ombra spostata dal Sole a 1500 m: STIMA) e la grana. Lo stato di disegno torna com'era.
**La foto dalla 1.5.1** (regola `correzione_151`; a regola spenta quella qui sopra). 384 × 384 punti (0,83 m sui 320 m della batteria),
768 × 768 per i lati oltre 600 m (1,8 m sull'aeroporto). La scena si disegna a tre punti per punto (due per la grande) su una tela sua,
letta due volte: col solo suolo e poi con tutto. `sviluppa_satellite`: dal suolo si toglie metà del contrasto fra gli appezzamenti e se ne
frastagliano i margini (6 m, STIMA), gli oggetti e le ombre restano interi; la media toglie il retino; una **gaussiana larga a metà
altezza quanto la risoluzione della fonte** sfoca il resto, così la stampa non passa mai il limite vero (d'una riga alternata col
periodo di mezza risoluzione resta meno dello 0,1 %, di quattro volte il 76–80 %: misura); il contrasto si stende fra i quantili 0,4 % e
99,6 %, al più quattro volte. Ombre dal Sole del passaggio a 0,8, poi le nubi di prima e la grana a ±3,5 %. Chi stampa più piccolo fa la
media dei punti. I numeri in `[fonti.satellite]` di `errori.toml`, PROPOSTA DI GIOCO o STIMA uno per uno. **Limiti del motore**: gli
appezzamenti sono rettangoli e la copertura del suolo è a celle, che negli abitati si vedono ancora; un mezzo resta di pochi punti.
**La carta**: 160 × 160 celle da 50 m attorno alle coordinate del fascicolo, il suolo e le curve ogni 20 m (la quinta ingrossata).
**Le sagome**: le facce del modello proiettate dall'alto e di fianco, piene, in 56 × 30.

**La dichiarazione** (`fasc_dichiara`). Ciò che si guarda: il pezzo agganciato, se no il punto, se no il punto della linea di mira sul
terreno; con la torretta dentro o guasta, il punto del fascicolo («senza mira»). La verità: un'esca entro 60 m (STIMA), il bersaglio
entro il suo raggio, altro. Il giudizio (`giudica`):

| Dichiarato | Il bersaglio | Un'esca | Altro |
|---|---|---|---|
| è lui | giusta | esca presa per vera | sbagliata |
| esca | vero preso per esca | giusta | sbagliata |
| non è lui | sbagliata | giusta | giusta |

Senza dichiarazioni il bersaglio è «non confermato». Fin dove si leggeva: il fotogramma che il ФКП farebbe in quel passo, senza
immagine (`fotogramma_fkp`), e la lettura del suo oggetto più vicino al punto (entro 80 m): rilevato, riconosciuto, identificato
(C6, §C6.3.13), i tre gradini della scala del giudizio (R20; i nomi per classe sono PROPOSTA DI GIOCO). Il fotogramma ФКП più vicino
si cerca al debriefing (`fotogramma_vicino`).

**L'assistenza «nome automatico»** (regola `nome_automatico`, di serie accesa). Spenta con `fascicolo_107`, `testo_identificazione`
dà la classe del pezzo agganciato (`classe_inseguita`: il modello sotto il punto, entro 4 m, con la tabella del ФКП) dove prima dava
il nome, e «RILEVATO» dove dava NON IDENTIFICATO o SENZA NOME; il registro scrive «RICONOSCIUTO: STAZIONE RADAR» al posto di «ID HPI
DELLA SEZIONE A». Lo stato dell'identificazione è lo stesso: il volo non cambia. Non entra in `standard()`; si scrive sul nastro
(`r_nome_automatico=0`) con le regole (`da_scrivere`).

**Le regole d'ingaggio** (`fasc_passo`, `identificazione_positiva`): ogni bomba o missile uno per uno, il cannone una volta per raffica
(2 s), con l'identificazione positiva che il gradino chiede (volume 1, §8.5; PROPOSTA DI GIOCO sul testo di docs/05 §5.5) e se
l'assistenza dava il nome. Solo registrate: niente cambia nell'esito, nel voto o nella carriera.

### E5.3.27 Il rientro, il tavolo luminoso e il valore dell'informazione (nodo 108)

*Nodo 108, versione 1.4.0; regola `tavolo_108` (A1); decisioni C5 e C8 dell'utente. Codice: `engine/app/tavolo_luminoso.hpp`, `.cpp`
(i dati, i tempi, la lente, il foglio sovietico, il giudizio delle marche, l'interprete, «visti», il valore, il file `.tav`),
`scena_tavolo.cpp` (le schermate del rientro e il rullo VAL), i campi nuovi degli oggetti dei fotogrammi in `volo_fkp.cpp` e
`volo_rakurs.cpp`. Dati: `data/sensori/tavolo.toml`. Volume 1, §8.7; volume 3, capitolo 3. Fonti: concept 05 §7, §8.1, §12; dossier 40
§4.2, §4.3, §4.6, §5.1, §5.2, R14, R19, R20, R24, R25, R28; dossier 18 §2.1, §2.5, §8.2–8.4, §11.1.*

**Dove sta.** Dentro la fase del debriefing, davanti alle sue pagine, come uno stato a sé (`ScenaMissione::Rientro`: rapido,
sviluppo, tavolo, velina, schema). `fine_volo` lo apre solo se la scena è del gioco in finestra (`rientro_al_tavolo`, che `main` accende
per il gioco), la regola è accesa, il volo ha fotogrammi (ФКП o Rakurs) e non è un esercizio. Così le istantanee automatiche
(`--istantanea-debriefing`), le prove e il catalogo di `verifica_slice` vedono il debriefing come prima, e le missioni senza materiale
vanno dritte al debriefing. Tutto è fuori dalla simulazione: il volo è finito, l'impronta è già scritta.

**Che cosa sanno i fotogrammi in più.** Per ogni oggetto dentro un fotogramma (del ФКП e del Rakurs) il motore conserva dove cade
nell'immagine (`u`, `v`, punti del fotogramma), quanti punti fa un metro lì (`px_m`), il modello e un nome che resta lo stesso da un
fotogramma all'altro (`chi`: `d<k>` un pezzo della difesa, `e<k>` un'esca, `c<k>` un mezzo d'una colonna, la posizione per gli altri);
per ogni fotogramma la camera dello scatto (`CameraScatto`) e il centro sul terreno. Sono dati, il volo non li legge.

**I tempi** (`tempi_rientro`, secondi dalla mezzanotte; il seme è `seme_sortita ⊕ 0x108`):

| Passo | Quando | Natura |
|---|---|---|
| rapporto dell'equipaggio | atterraggio + 20 min | 10–30 min [B] (dossier 18 §2.5); il 20 PROPOSTA DI GIOCO |
| film al laboratorio | atterraggio + 60 min | [A] (dossier 40 §5.1, R24) |
| negativo bagnato | laboratorio + 12–15 min, dal seme | [A] |
| sviluppo | 30–60 min, dal seme, ai minuti interi; il tavolo comincia a laboratorio + sviluppo | STIMA (concept 05 §7.1, decisione C5) |
| rapporto completo al comando | laboratorio + 1–3 h dal seme, mai prima di fine sviluppo + 15 min | 1–3 h [A] (dossier 40 §5.1); il minimo PROPOSTA DI GIOCO |

Nelle missioni singole l'orologio del tavolo è **fermo** (C5): il lavoro al tavolo non sposta nessuna ora. In campagna (tappa 7)
correrà.

**La lente** (`lente`). Il fotogramma sul tavolo è stampato a `s` punti dello schermo per punto (2 per il ФКП; `min(400/w, 300/h)`);
la lente di raggio 46 punti, a `x` ingrandimenti (2, 4, 8, 10: dossier 40 §4.6 [A]), mostra in ogni suo punto il punto del fotogramma
in `u + Δi/(s·x)`, `v + Δj/(s·x)`, il più vicino. Se il dettaglio che resta (`grd_m`, col mosso e il contrasto) è più grosso della coppia
di righe del fotogramma (`grd_perp_m`), la media su `round(grd_m/grd_perp_m)` punti, al più 6. Sopra, la **grana**: quattro grani per
punto del fotogramma, fissi sulla pellicola, ±7 % del bianco (PROPOSTA DI GIOCO). Nessun punto nuovo: la prova lo controlla punto per
punto, e controlla che a ogni ingrandimento i punti del fotogramma dentro la lente siano al più `(61/(2x)+1)²`. La 10× porta la scala:
i metri d'un punto del fotogramma dove la lente guarda (`metri_per_punto`: il raggio della camera dello scatto fino al terreno, la
distanza divisa la focale in punti), una barra da 1, 2, 5, 10… m.

**Il foglio della velina** (`foglio_50000`): la nomenclatura sovietica. La fascia di 4° (una lettera), il fuso di 6° (un numero), il
foglio 1:100 000 (12 × 12 per milionesimo, 20' × 30'), il quarto 1:50 000 (А, Б, В, Г). Fulda: M-32-56-А; Reiterswiesen: M-32-69-А.
La **scala** al centro: `1 : metri per punto × punti / larghezza della pellicola`, con 25 mm il ФКП (25 × 25 mm, [A]), 286 mm la
panoramica (68 × 286 mm, [M]), 300 mm l'obliqua (30 × 30 cm dell'AFA-54/100, [M]); l'IR a righe non ha scala.

**La marca** (`MarcaTavolo`): il rullo, il fotogramma, il punto (`u`, `v`), il livello (rilevato, riconosciuto, identificato), la
classe (le classi di `fkp.toml`), il tipo (dalle sagome del fascicolo, o `esca`), il numero. Il **giudizio** (`giudica_marca`):

| Caso | Giudizio | Punti per pezzo | Natura |
|---|---|---|---|
| marca singola: l'oggetto più vicino entro 7 punti, o entro metà della sua misura | — | — | PROPOSTA DI GIOCO |
| nessun oggetto | niente | −1 | PROPOSTA DI GIOCO (come l'esca) |
| esca detta esca | giusta | +1 | concept 05 §8.1 |
| esca rilevata | giusta | +1 × livello/richiesto | idem |
| esca riconosciuta o identificata come vera | esca presa per vera | −1 | concept 05 §8.1 |
| vero detto esca | vero preso per esca | −1 | PROPOSTA DI GIOCO (come il vero non visto) |
| vero, livello e classe o tipo giusti | giusta | +1 × min(1, livello/richiesto) | concept 05 §8.1; la scala del giudizio R20 |
| vero, classe sbagliata; tipo sbagliato | classe sbagliata; tipo sbagliato | −0,5 | il tipo [concept 05]; la classe PROPOSTA DI GIOCO |
| una giusta oltre ciò che il fotogramma lasciava leggere | la stessa | × 0,5 | concept 05 §8.1 |
| un gruppo: i pezzi della classe dichiarata entro `14 + 3√n` punti | giusta se il numero sta nella tolleranza | come sopra | il 10 % dai 10 pezzi in su [A] (1948, R19); sotto il numero esatto, PROPOSTA DI GIOCO |
| un gruppo col numero sbagliato | conteggio sbagliato | −0,5; le esche contate in più sono prese per vere | PROPOSTA DI GIOCO |

Il compito d'una missione d'attacco è **riconoscere** (`livello_richiesto = 2`, PROPOSTA DI GIOCO): una marca giusta «rilevato» vale
mezzo punto.

**L'interprete** (`marche_interprete`, seme `seme_sortita ⊕ 0x1962`). Per ogni oggetto (per `chi`) la foto migliore: la lettura più
alta, poi il dettaglio più fine. Poi, in ordine: sotto la rete non lo vede; con la probabilità `salta` (leva 0,15, ufficiale 0,03,
STIMA) lo lascia; marca il livello che la foto permette, con la classe vera; un'esca riconoscibile la marca vera (il tipo che imita,
dalle sagome della classe); un vero identificato **al limite** (`grd_m > soglia d'identificazione / 1,3`, STIMA) con la probabilità
`errore` (leva 0,5, ufficiale 0,2, STIMA) prende un altro tipo della lista, o si ferma alla classe. Leva in guerra fredda, ufficiale
dalla crisi in su: il dato del 1962 [A] (dossier 40 §4.1), l'uso PROPOSTA DI GIOCO. Il tempo, 3 o 1,5 minuti per fotogramma guardato
(STIMA), è solo detto. Se il pilota marca lo stesso pezzo, vale la sua marca.

**Il valore** (`valuta`; concept 05 §8.1, STIMA dichiarata da tarare):

    valore = Σ_voci (copertura × qualità × giustezza × peso × nuovo) + esche × peso,   × tempestività × politico

- **Voci**: gli elementi dello schema del fascicolo (un modello, coi suoi pezzi). Un oggetto d'un fotogramma è della voce se ha quel
  modello, non è un'esca e sta entro il raggio del bersaglio + 30 m.
- **Copertura**: i pezzi (per `chi`) visti almeno una volta al livello richiesto, sul numero della voce, al più 1.
- **Qualità**: il grado migliore dei fotogrammi in cui un pezzo della voce si rileva, sul grado che serve per riconoscerla
  (`grado_leggibilita` della soglia di riconoscimento della classe, nodo 105), al più 1.
- **Giustezza**: sui pezzi visti o marcati, la media dei punti della marca che li copre (del pilota, l'ultima; se no dell'interprete);
  un pezzo visto e non marcato vale −1. Fra −1 e +1.
- **Esche e marche senza oggetto**: una riga a sé, −1 per esca presa (una volta per esca) e per marca senza oggetto, col peso del bersaglio.
- **Peso**: dalla categoria della classe del fascicolo, nucleari 4, aeroporti 3, difese e comandi 2, riserve e ponti 1: l'ordine [M]
  (dossier 18 §2.1), i numeri PROPOSTA DI GIOCO. Batteria, radar e centro sono «difese»; colonna e voce del catalogo «riserve»; i velivoli
  a terra «aeroporti».
- **Nuovo contro noto**: ×2 (STIMA) se il fascicolo sbagliava su quella voce (mobile spostato e coordinate su tutte; la voce non
  segnata; la voce dello schizzo superato), la giustezza è positiva e la copertura no nulla.
- **Tempestività**: `0,5^(ritardo / mezza vita)`, mezza vita 2 h per le classi mobili e 48 h per le fisse (STIMA, dossier 18 §11.1); il
  ritardo dalla prima ripresa buona di una voce all'ora del primo rapporto: il rapporto rapido se ha una riga col bersaglio, una classe
  d'un suo pezzo e il quadrato del suo centro, se no il rapporto completo.
- **Politico**: dal livello «visti» (`visti_da_prove`, sulle prove della NATO e dei civili, PROPOSTA DI GIOCO sulla scala del dossier 23
  §4.8): «foto:», «rottami:aereo» e «frammenti:pezzo» fotografati; «sagoma:» identificati a vista; gradi 2, 3 e da 6 in su tracciati;
  gli altri sospettati. 1, 0,7, 0,4, 0, 0 (STIMA, concept 05 §8.1) in guerra fredda e in crisi; 1 in guerra limitata e convenzionale
  (PROPOSTA DI GIOCO).

Il valore **non entra nel voto né nell'esito** delle missioni di oggi, e non tocca la carriera; l'ingresso nella campagna (concept 05
§8.2, §8.3) non è di questo nodo.

**Il file del tavolo** (`LavoroTavolo`, `.tav` accanto al nastro): testo, una riga per voce, «PRIZRAK TAVOLO 1», la versione,
l'impronta finale del volo (il file vale solo per quel volo: un'impronta diversa si rifiuta), i passi, i passi fatti (rapido, sviluppo,
chiuso), le assistenze del tavolo, una riga `riga=` per riga del rapporto rapido, una `marca=` per marca del pilota (i numeri a 17
cifre: si rileggono uguali). Le marche dell'interprete non ci sono: si rifanno dal seme. Misura: circa 230 byte più 50 per marca.
Il nastro del volo **non cambia** (né formato né contenuto); l'assistenza «fascicolo senza errori», quando è accesa, è una riga delle
regole dell'intestazione (`r_fascicolo_esatto=1`), come «nome automatico».

**Misure.** «Porta aperta» col pilota di prova: atterraggio 11:27, rapporto 11:47, laboratorio 12:27, sviluppo 52 min, tavolo 13:19,
comando 13:40; 351 fotogrammi del ФКП; l'interprete (ufficiale: guerra convenzionale) fa 23 marche e scambia per HPI il BCC,
identificato al limite (dalla 1.5.1, con le soglie nuove, lo riconosce come posto comando e basta). Il ФКП a 2–5 km dalla batteria **rileva** quasi tutti i pezzi e ne riconosce pochi: la copertura «riconoscere»
resta bassa, e il valore lo dice. Il disegno del tavolo costa circa 4 ms.

### E5.3.28 Il tipo di missione «ricognizione» e «Occhio della Rhön» (nodo 109)

*Nodo 109, versione 1.5.0; regola `ricognizione_109` (A1); decisioni C5, C8 e C13 dell'utente. Codice: `engine/app/ricognizione.hpp`,
`.cpp` (gli EEI, il giudizio), `missione.cpp` (la sezione `[ricognizione]`, la traccia tenuta, l'esito e il voto), `scena_tavolo.cpp`
(`giudizio_ricognizione`, `rigiudica`), `volo_prova.cpp` (il mondo della missione), `difesa.cpp` (le esche nella batteria),
`volo_fascicolo_bersaglio.cpp` (il fascicolo fissato), `pilota_ricognizione.hpp` (il pilota di prova). Dati: `data/missioni/occhio_della_rhon.toml`,
`data/fascicoli/occhio_della_rhon.toml`. Volume 1, §8.8 e §12.2.9; volume 3, capitolo 3. Fonti: concept 05 §6.3, §8.1, §9, §10, §12;
dossier 18 §2.1, §11.1, §11.5; dossier 08 §4.9.*

**Il foglio.** Una missione è di ricognizione se il suo foglio ha `[ricognizione]` con almeno un `[[ricognizione.eei]]`; allora `[obiettivi]`
può non avere primari (il sito resta, per il fascicolo: il centro è quello della batteria, esche escluse). Ogni EEI ha `nome`, `compito`
(rilevare, riconoscere, identificare, contare, ascoltare), `modelli` (i nomi dei modelli dello schema del fascicolo; vuoto: tutti), `radar`
(per l'ascolto: una parte del nome del radar nella difesa), `categoria` (nucleari, aeroporti, difese, riserve) o `peso`, e `dichiarata`.
In più: `traccia_massima_s`, `soglie` (tre numeri decrescenti), `ellisse_buona_km`, `esche` (nomi di pezzi della batteria della
missione) e `[[ricognizione.sposta]]` (posto, verso in gradi, metri). L'editor la riscrive uguale (`DatiRicognizione::in_toml`). A regola
spenta il foglio non è offerto.

**Il valore per EEI.** La scena calcola il valore del nodo 108 (§E5.3.27) tre volte, coi livelli richiesti 1, 2 e 3 (rilevare,
riconoscere, identificare), sulle stesse foto e le stesse marche. Per un EEI di foto, sulle voci dei suoi modelli al livello del compito
(contare: 1):

    copertura = Σ coperti / Σ pezzi        qualità e giustezza = medie pesate sui pezzi        nuovo = il massimo delle voci
    valore_EEI = copertura × qualità × giustezza × peso × nuovo × esche

`esche` vale 1, salvo per contare: con esche del mondo che le foto lasciavano rilevare, 0,5 + 0,5 × (dette esca / lette), PROPOSTA DI
GIOCO. Identificare con `dichiarata`: per la dichiarazione in volo «è lui» giusta (nodo 107) copertura 1, qualità = criteri spuntati /
criteri, giustezza +1, nuovo come sotto; sbagliata, −1 (esca presa per vera −1, niente −1); vale se dà più delle foto. Ascoltare: l'analisi
ELINT a terra (nodo 106) del radar il cui nome contiene `radar`, la più stretta; copertura 1, qualità = min(1, `ellisse_buona_km` / semiasse
lungo), giustezza +1 se il radar vero sta nell'ellisse, −0,5 se no (PROPOSTA DI GIOCO); nuovo × 2 se il fascicolo ha il mobile spostato,
il radar sta entro 1 km dal bersaglio vero e l'ellisse lascia fuori il posto del fascicolo. Poi:

    totale = (Σ valore_EEI + riga delle esche) × tempestività × politico        parte = totale / Σ pesi

La riga delle esche prese per vere e delle marche senza oggetto, la tempestività e il politico sono quelli del nodo 108 al livello più
basso. **L'esito e il voto di base** (PROPOSTA DI GIOCO):

| Condizione | Esito | Voto di base |
|---|---|---|
| aereo perso | fallita | 1 |
| traccia tenuta oltre `traccia_massima_s`, o «visti» identificati o fotografati in guerra fredda e in crisi | fallita | 2 |
| parte ≥ soglia 2 (0,5) | riuscita | 5 da soglia 1 (0,8), se no 4 |
| parte > 0 | parziale | 3 da soglia 3 (0,25), se no 2 |
| niente | fallita | 2 |

Sopra il voto di base il giudizio del gradino (§E5.3.6, nodo 86), come per ogni missione. Il giudizio si rifà quando il lavoro del tavolo
cambia (`rigiudica`: alla chiusura del rientro, al `.tav` riletto): fuori dalla simulazione e dall'impronta. Sul nastro l'intestazione ha
l'esito e il voto dell'ultima volta che si è salvato.

**La traccia tenuta.** A ogni passo la missione guarda il quadro del centro militare NATO (quello della difesa, coi PAR, i CWAR e i TPS-43E):
per ogni traccia del Prizrak, l'ultima battuta meno la prima (`TracciaQuadro::t_ultima − t_prima`); il massimo è la traccia tenuta. I 40 s
in cui il quadro conserva una traccia senza battute (`PERDITA_S`) non contano: il centro non sa più dov'è. Due tratti visti a meno di 40 s
l'uno dall'altro restano la stessa traccia.

**Il mondo d'una sola missione.** `VoloProva::MondoMissione`: le batterie spostate (sommate agli spostamenti di guerra e della crisi in
`crea_difesa`) e i pezzi della batteria della missione che sono esche (`DifesaAerea::fai_esca`: niente missili, `ElementoSito::esca`). Nei
fotogrammi un pezzo esca ha `esca` e il calore d'una lamiera senza niente accanto, come le esche del nodo 97; il fascicolo non lo mette
nello schema né nella foto del satellite; la dichiarazione lo prende per esca se il punto guardato gli è più vicino che a un pezzo vero.
Per ogni altra missione `MondoMissione` è vuoto: niente cambia.

**Il fascicolo fissato.** `[fisso]` nel foglio del fascicolo: età e scala del satellite, ora del passaggio, nubi, età dello schizzo, anno
della carta, lo spostamento del mobile (verso e metri) e le parole dello schizzo. Gli errori dal seme si estraggono e si buttano; resta il
mobile spostato, con la batteria al passaggio dalla parte opposta al verso. L'assistenza «fascicolo senza errori» toglie anche questo.

**Il valore da leggere** (dalla 1.5.1). `ScenaMissione::riga_valore` dà il giudizio sugli EEI, l'esito e il voto per una ricognizione, la
formula del nodo 108 per le altre: la usa `--istantanea-tavolo`. Il rullo VAL (`foto_valore`) in ricognizione mostra gli EEI. Il conto
non è cambiato: fino alla 1.5.0 i due posti leggevano le voci del nodo 108, tutte al livello «riconoscere», che qui possono dare zero.

**Il giorno.** Una ricognizione vola il giorno della `data` del suo foglio (come gli esercizi dalla 0.73.1): il cielo, la Luna e il
calendario di quella notte.

**L'assistenza.** `Opzioni::nome_automatico_ricognizione`, di serie spenta: in ricognizione la regola del volo `nome_automatico` viene da
lì (`ScenaMissione::regole_del_volo`), e le regole si scrivono sempre sul nastro. Il replay la rimette dalla regola del nastro.

**«Occhio della Rhön» in numeri** (il pilota di prova di ricognizione: 90 m sul terreno nelle valli, 215 m negli ultimi 1200 m prima di B,
dritto su B, la torretta fuori a 4 km, «è lui» a 3 km): 396 s; traccia tenuta 28,9 s; il fotogramma IR migliore con un HPI, un
generatore, tre lanciatori e due esche; l'ellisse del CWAR 13,6 km, della Wasserkuppe 6,8 km. Senza tavolo parziale col 3, col tavolo
fatto riuscita. A 120 m nelle valli e a 260 m già da 5 km la traccia è tenuta 52,6 s: fallita.

**Casi di prova** (`engine/test/prove_ricognizione_109.cpp`): il foglio letto, riscritto e i fogli sbagliati rifiutati; il giudizio puro
(soglie, traccia a 30 e 30,5 s, «visti», aereo perso, l'ellisse dentro, fuori e che smentisce, le esche dette, la dichiarazione giusta e
sbagliata); la missione col pilota di prova e il tavolo (riuscita), la batteria spostata di 565,7 m a est e a nord solo lì, le esche, il
fascicolo, l'assistenza, il nastro rigiocato fedele col `.tav`; la stessa fallita oltre 30 s; l'assistenza accesa dalle opzioni; «Porta
aperta» con `6A78DFAAD2A08B30`, parziale 3, a regola accesa e spenta, e il nastro della 1.4.0 che la spegne.

## E5.4 Parametri

| Parametro | Valore | Unità | Fonte | Confidenza |
|---|---|---|---|---|
| Seme della difesa (radice) | 1986 | — | `data/scenari/slice_fulda.toml:6` | STIMA (scelta) |
| Seme del meteo | 1986 | — | `data/scenari/meteo.toml:4` | STIMA (scelta) |
| Seme di serie di `Casuale` | 0x765 (1893) | — | `casuale.hpp:11` | STIMA (scelta) |
| Costanti di xoshiro256** e splitmix64 | come in §E5.3.2 | — | `casuale.hpp`; algoritmi pubblicati | [A] |
| FNV-1a 64: base e primo | 14695981039346656037; 1099511628211 | — | `replay.cpp:410–412` | [A] |
| Velocità di pianificazione | 850 | km/h | `missione_rapida.cpp:19`, `scena_editor.cpp:22` | PROPOSTA DI GIOCO |
| Corsa d'attacco PI → B | 13 | km | `missione_rapida.cpp:247`; volume 1, capitolo 12 | PROPOSTA DI GIOCO |
| Distanza minima fra ingresso e uscita | 25 | km | `missione_rapida.cpp:219` | PROPOSTA DI GIOCO |
| Margini dei punti: A, 1 e 3, U | 18; 5; 6 | km | `missione_rapida.cpp:244–249` | PROPOSTA DI GIOCO |
| Finestra della partita veloce | tempo_B + 600 | s | `missione_rapida.cpp:289` | PROPOSTA DI GIOCO |
| Vento della partita veloce | 2–8, passi di 0,5 | m/s | `missione_rapida.cpp:273` | PROPOSTA DI GIOCO |
| Seme massimo del codice | 36⁶ − 1 = 2 176 782 335 | — | `scena_editor.cpp:134` | CALCOLO |
| Margine minimo della finestra nell'editor | 120 | s | `scena_editor.cpp:226` | PROPOSTA DI GIOCO |
| Consumo per la verifica | 1,15 | kg/s | `scena_editor.cpp:25`, misurato in `prove_editor.cpp` | CALCOLO (dal modello) |
| Pieno, riserva | 7000; 800 | kg | `scena_editor.cpp:25` | STIMA (dossier 09 §5) |
| Righe e caratteri dell'ordine nell'editor | 24 × 34 (nome 40) | — | `scena_editor.cpp:39` | PROPOSTA DI GIOCO |
| Missione o testo importato, al più | 262 144 (2¹⁸) | byte | `scena_editor.cpp:326`, `replay.cpp:21` | PROPOSTA DI GIOCO |
| Ordini sulla scheda, al più | senza limite (fino alla 0.89.0: 10) | — | `ScenaMissione::apri_scelta` | PROPOSTA DI GIOCO |
| Righe per pagina della scheda; altezza d'una riga con più pagine | 8; 38 | —; punti | `scena_missione.hpp` (`RIGHE_PAGINA_ORDINI`, `riga_ordine`) | PROPOSTA DI GIOCO |
| Larghezza delle righe a penna del sommario; accanto al voto cerchiato | 282; 232 | punti | `scena_debriefing.cpp` (`pagine_sommario`) | PROPOSTA DI GIOCO |
| Raggio di passaggio, d'uscita (di serie) | 2000; 3000 | m | `missione.hpp:54` | PROPOSTA DI GIOCO |
| Sonda: fuori (di cui lo sportello); dentro | 5 (1,5); 7 | s | `sonda.hpp` (`DatiSonda`) | STIMA (dossier 34 §8.2) |
| Sonda: avviso; sportello deformato | 700; 800 | km/h indicati | `sonda.hpp` | STIMA |
| Sonda: usura per sortita; `cda` sportello + sonda | 1%; 0,02 + 0,03 | —; m² | `sonda.hpp` | STIMA |
| Faro della sonda nelle luci di bordo | +200 | (unità di `luci_bordo`) | `volo_tempo.cpp` | STIMA |
| `[rifornimento]` di serie: incontro, kg; limiti di quota e velocità | 1500 s, 3000 kg; 2000–7500 m, 400–600 km/h | — | `missione.hpp`, `missione.cpp` | PROPOSTA DI GIOCO; i limiti dal dossier 34 §3.3 |
| Cisterna: quota e velocità indicata di serie; trasferta | 4000 m, 550 km/h; 6000 m | — | `militari.toml`, `[rifornimento]` | STIMA [M] |
| Cisterna: finestra; virata dei voli vivi | 1200 s; 35° | — | `militari.toml`; `voli_vivi.cpp` | PROPOSTA DI GIOCO; STIMA |
| Zona riservata: riquadro; fascia; margine | 50,85–51,25° N, 11,95–12,30° E; 2000–6000 m; ±900 s | — | `militari.toml` | PROPOSTA DI GIOCO (R8-A) |
| Zona riservata: dove va chi ci entrerebbe | 6300 o 1700 | m | `traffico_aereo.cpp` (`riserva_zona`) | PROPOSTA DI GIOCO |
| Urto per volumi: scatole della cisterna; sfere del Prizrak; dove si prova | 5; 27; entro 60 m e ±30 m | — | `volo_rifornimento.cpp` | STIMA (dai modelli) |
| Tubo svolto; corsa del tamburo; margine del verde | 28; 14; 2 | m | `upaz.toml` `[tubo]` | [M]; [M, una fonte]; STIMA |
| Svolgere e riavvolgere; tamburo; interruzione; tensione prima di sfilarsi | 1,4; ±2,5; 3; 1 | m/s; m/s; m/s; m | `upaz.toml` `[tubo]` | STIMA; [M, una fonte]; [M, due fonti]; STIMA |
| Angolo del tubo sotto la linea del volo | 19° a 170 nodi, 10° a 250 | — | `upaz.toml` `[equilibrio]` | [A] NASA, altro contenitore: ordine di grandezza |
| Oscillatore della bocca: periodo; smorzamento | 3; 0,7 | s; — | `upaz.toml` `[equilibrio]` | STIMA |
| Finestra di coda nel modello della cisterna | x −3,0, y 0, z 0,278 | m | `upaz.toml` `[contenitore]` | STIMA [B] |
| Cestello: bocca; massa; raggio di presa; portata del tentativo; riarmo | 0,6; 40; 0,3; 1,5; 2 | m; kg; m; m; m | `upaz.toml` `[cestello]` | STIMA; [M]; STIMA; STIMA; STIMA |
| Chiusura: nominale; incompleta sotto; buona fino a; frusta fino a; probabilità della frusta; traverso | 1,5; 0,7; 2,5; 4; 0,25; 1 | m/s (la probabilità —) | `upaz.toml` `[chiusura]` | [M, una fonte]; [M] analogia occidentale; STIMA; STIMA; STIMA; [M] analogia occidentale |
| Contatto indulgente: presa; forbice | ×2; 0,4–3,5 | —; m/s | `upaz.toml` `[aiuto]` | PROPOSTA DI GIOCO (R6-A) |
| Onda di prua: spostamento; raggio; parte in su; corrente dietro il contenitore | 0,5; 4; 0,5; 0,5 | m; m; —; m/s | `upaz.toml` `[spinte]` | STIMA |
| Travaso: portata; densità; rallenta negli ultimi; portata minima | 1600; 0,8; 500; 20% | l/min; kg/l; kg; — | `upaz.toml` `[travaso]` | [M]; STIMA (TS-1); STIMA; STIMA |
| Operatore: tentativi falliti; vicino; tratto dritto per svolgere; rossa; interrompe; pavimento | 3; 2000 m; 40 s; 25 s; 10 s; 2000 m | — | `upaz.toml` `[operatore]` | PROPOSTA DI GIOCO; il pavimento R2-A |
| Tratto dritto della cisterna: cambio di prua; anticipo tolto; virata da | 2°; 13 s; 10° d'inclinazione | — | `volo_cestello.cpp` (`dritto_cisterna`) | STIMA |
| Cisterna nell'aria: parte della raffica | 0,2 | — | `voli_vivi.cpp` | STIMA |
| Attesa: dietro, di lato, sotto | 100 ± 40, 100 ± 40, 50 ± 20 | m | `esercizio.cpp` | posizione [M, una fonte]; tolleranze STIMA |
| In fila: dietro, di lato, sotto | 100 ± 30, 0 ± 20, 50 ± 15 | m | `esercizio.cpp` | posizione [M, una fonte]; tolleranze STIMA |
| Cisterna (genere 5): non parte; rientra; tubo; valvola; giunzione; luce (di notte) | 0,03; 0,02; 0,02; 0,02; 0,03; 0,05 | per sortita | `eventi_teatro.toml` `[cisterna]` | STIMA |
| Cisterna: incontro spostato; di quanto; tempo per passare un guasto; rientra fra | 0,08; 10–20; 3–6; 15–85% della trasferta | —; min; min; — | `eventi_teatro.toml` `[cisterna]`, `eventi_teatro.cpp` | PROPOSTA DI GIOCO; PROPOSTA; STIMA; STIMA |
| Appuntamento: conferma prima dell'incontro; spostamento e quota prima dell'ora del foglio; annullamento dopo l'incontro (tubo); annullamento falso prima dell'incontro; mai prima di | 300; 600 (+20 la quota); 300; 120; 30 dal volo | s | `eventi_teatro.toml`, `volo_appuntamento.cpp` | PROPOSTA DI GIOCO |
| Quota per le nubi: copertura dello strato; margine; passi; fascia | ≥ 0,33; 300; ±500…±2000; 2000–6000 | —; m; m; m | `scena_missione.cpp` (`quota_libera`) | STIMA |
| Radio del rifornimento: distanza dalla cisterna; aggancio recente; ascolto NATO dal confine; prova | 2000; 15; 150 000; grado 4 | m; s; m; — | `volo_appuntamento.cpp` | PROPOSTA DI GIOCO; PROPOSTA; STIMA (regola del nodo 80); STIMA |
| Luci della cisterna per la difesa: tutte; minime; spente salvo il contenitore; entro | 2000; 200; 50; 200 m | — | `volo_appuntamento.cpp` (`luci_vicino_cisterna`) | STIMA |
| Contatti sbagliati: punta spezzata; cherosene sul vetro; nella presa; velo; pompaggio; urto sul muso; parabrezza; firma del cestello | 0,333; 0,05; 0,01; 180 s; 2 s; 0,7 m; 0,1; ×1,5 | — | `upaz.toml` `[contatti_sbagliati]` | STIMA ([B] la presa) |
| Variante di guerra: finestra della cisterna; luci | 600 s; spente salvo il contenitore | — | `scena_missione.cpp` | PROPOSTA DI GIOCO (R11-A) |
| Carburante alla partenza dal foglio; riserva degli esercizi 17 e 18 | 500–9300 (di serie 7000); 800 | kg | `missione.cpp`; `es17_sczepka1.toml`, `es18_sczepka2.toml` | PROPOSTA DI GIOCO; STIMA |
| Fine dopo abbattimento; dopo il sedile a terra | 4; 8 | s | `missione.cpp:401`, `398` | PROPOSTA DI GIOCO |
| PI fuori orario per l'osservazione | 15 | s | `missione.cpp:254` | PROPOSTA DI GIOCO |
| Tempo fra le sortite (oltre al volo) | 4 | h | `data/danni/riparazioni.toml:24` | STIMA |
| Passo delle riparazioni | 0,25 | h | `stato_teatro.cpp:60` | STIMA (scelta numerica) |
| Costante di tempo della tensione | 336 (dimezza in ≈ 233) | h | `stato_teatro.cpp:58`; dossier 23 §8.1 | STIMA |
| Soglia della guerra | 4,0 | — | `prove.hpp:66` | PROPOSTA DI GIOCO |
| Tensione massima dal file; scelte dell'editor | 2,5; 0, 0,5, 1, 2 | — | `missione.cpp:71`, `scena_editor.cpp:36` | PROPOSTA DI GIOCO |
| Macchine della flotta, squadre | 4; 3 | — | `riparazioni.toml:31`, `[squadre]` | PROPOSTA DI GIOCO / STIMA |
| Penalità civili: soglie 5 e 25 edifici, 1 e 3 siti, tetto | 1 o 2; 1 o 2; 3 | punti | `missione.cpp:468` | PROPOSTA DI GIOCO |
| Penalità delle prove | 0, 0, 1, 2, 3 | punti | `prove.cpp:44` | PROPOSTA DI GIOCO |
| Penalità delle prove per gradino (0.86): guerra limitata; convenzionale | 0, 0, 0, 1, 2; 0, 0, 0, 0, 1 | punti | `giudizio.cpp`, `penalita_prove_al_gradino` | PROPOSTA DI GIOCO |
| Grado minimo delle prove che contano: guerra limitata; convenzionale | 6; 8 | grado | `giudizio.cpp`, `prove_del_gradino` | PROPOSTA DI GIOCO |
| Arma in aria senza autodifesa: guerra limitata; convenzionale; in crisi con autodifesa | 2; 1; 2 | punti | `giudizio.cpp`, `giudica_volo` | PROPOSTA DI GIOCO |
| Bersaglio militare non assegnato, in guerra limitata dentro la zona | 1 | punti | `giudizio.cpp` | PROPOSTA DI GIOCO |
| Aereo perso oltre il confine, in guerra convenzionale | 2 | punti | `giudizio.cpp` | PROPOSTA DI GIOCO |
| Peso della tensione aggiunta in crisi | 1,5 | — | `giudizio.cpp`, `peso_tensione` | PROPOSTA DI GIOCO |
| Coefficiente della sortita: regole di serie; cambiate | 1; 0 | — | `giudizio.cpp` | PROPOSTA DI GIOCO |
| Qualità (0.92): parte della forbice dei ritardi, in addestramento; di linea; esperto; scelto | [0,6667; 1]; [0; 1]; [0; 0,5]; [0; 0,3333] | frazione della forbice | `qualita.toml`, `[ritardi]` | PROPOSTA DI GIOCO (`docs/10` §3.7) |
| Qualità: parte della forbice dell'attenzione dei controllori civili (0 il settore scarico), stessi livelli | [0,6667; 1]; [0; 1]; [0; 0,5]; [0; 0,3333] | frazione della forbice | `qualita.toml`, `[attenzione]` | PROPOSTA DI GIOCO |
| Coefficiente della sortita dalla qualità della NATO (0.92), stessi livelli; con regole non standard | 0,8; 1; 1,25; 1,5; 0 | — | `qualita.toml`, `[coefficiente]`; `giudizio.cpp` | PROPOSTA DI GIOCO (U6) |
| Il campo «conflitto» del nastro con la qualità, al più (il campo intero: 64) | 48 | byte | `qualita.cpp`, `campo_conflitto`; `replay.cpp` | scelta di formato |
| Zona delle operazioni della guerra limitata (sei vertici) | vedi §E5.3.11 | lat, lon | i quattro fogli di `data/missioni/`; dalla 0.93 anche `data/scenari/zona_operazioni.toml`, la zona di serie dell'editor | PROPOSTA DI GIOCO, finzione dichiarata |
| Zona (0.93): livello dentro; fuori | guerra; allerta | — | `volo_nato.cpp`, `livello_nato_qui`; `nato.cpp`, `puo_sparare` | PROPOSTA DI GIOCO (`docs/10` §3.3, §3.5) |
| Zona (0.93): vertici al più fine | 0,01 | ° | `scena_editor.cpp`, il clic sui vertici | scelta d'interfaccia |
| Zona (0.93): trattini del bordo sulla carta, passo; lunghezza | 8; 4 | pixel | `scena_missione.cpp` | PROPOSTA DI GIOCO (disegno) |
| «Zona stretta» (0.93): la zona | 51,15–50,65 N, 9,40–10,20 E | ° | `zona_stretta.toml` | PROPOSTA DI GIOCO, finzione dichiarata |
| Cielo civile in crisi (0.93): distanza dal confine; quota minima | 30; 24 500 (FL245) | km; ft | `cielo_gradini.toml`, `[crisi]` `confine_km`, `quota_min_ft` | PROPOSTA DI GIOCO (`docs/10` §4.3) |
| Cielo civile in crisi: salita da linea, al più | 8 (pendenza 0,14) | ° | `traffico_aereo.cpp`, `PENDENZA_MAX` | STIMA, come per ogni linea |
| Cielo civile in crisi: charter a terra; aviazione generale a terra | 0,30; 0,75 | frazione | `[crisi]` `charter_a_terra`, `generale_a_terra` | PROPOSTA DI GIOCO |
| Cielo civile in guerra limitata: margine attorno alla zona; linea, cargo e posta occidentali in aria fuori dalla zona | 10; 0,35 | km; frazione | `[guerra_limitata]` `margine_zona_km`, `linea_in_aria` | PROPOSTA DI GIOCO |
| Alarmrotten NEUBURG e WITTMUND: in pace solo in spazio aereo internazionale | sì | — | `militari.toml`, `in_pace_solo_spazio_internazionale` | dossier 30 §1.2 n. 1 [A]; 23 §3.8, §4.6 |
| Segni del civile (0.94): coincidenza del rapporto, finestra; distanza | ±900; 40 | s; km | `segni_civili.toml`, `[coincidenza]` | PROPOSTA DI GIOCO |
| Segni del civile (0.94): grado del rapporto che coincide | 5 | grado | `volo_prova.cpp`; la scala del nodo 54 | come prima della 0.94 (testimoni terzi) |
| Segni del civile (0.94): traffico previsto, aerovia vicina alla rotta; aerovie scritte | 25; 4 | km; — | `[previsto]` `vicino_km`, `aerovie` | PROPOSTA DI GIOCO |
| Segni del civile (0.94): traffico previsto, ore dopo l'ultimo punto | 1800 | s | `scena_missione.cpp` | PROPOSTA DI GIOCO |
| Segni del civile (0.94): est, quota dal piano al più; un piano, un'eco | 1500; sì | m; — | `[patto]` `quota_m`, `un_piano_un_eco` | STIMA; PROPOSTA DI GIOCO (E4, §E4.14.1) |
| Segni del civile (0.94): il radar meteo dei civili | vedi C5, §C5.3.10 | — | `[radar_meteo]` | [A], [M], [B], STIMA, CALCOLO, riga per riga |
| Ogni arma può sbagliare (0.95): porta 1, cella in distanza; fascio; cella di traverso al più | 300; 3; 1500 | m; °; m | `errore_095.toml`, `[porta_uno]` | STIMA (E4, §E4.15.1) |
| Ogni arma può sbagliare (0.95): porta 1, campo infrarosso; portata | 2,5; 8000 | °; m | `[porta_uno]` `campo_ir_deg`, `portata_ir_m` | STIMA |
| Ogni arma può sbagliare (0.95): porta 1, l'eco o la sorgente più grossa vince | 0,5; 0,5 | — | `[porta_uno]` `p_cella`, `p_campo` | PROPOSTA DI GIOCO |
| Ogni arma può sbagliare (0.95): porta 2, attesa; distanza; probabilità per gradino | 900; 60 000; 0,05 / 0,15 / 0,25 / 0 | s; m; — | `[porta_due]` | PROPOSTA DI GIOCO |
| Ogni arma può sbagliare (0.95): porta 3, probabilità per gradino; di notte | 0,05 / 0,15 / 0,25 / 0; × 3, al più 0,9 | — | `[porta_tre]` | PROPOSTA DI GIOCO |
| Ogni arma può sbagliare (0.95): finestra del nesso | 1800; 50 000 | s; m | `[nesso]` | STIMA |
| Ogni arma può sbagliare (0.95): fuori corridoio, vedi §E5.3.20 | 0,03 / 0,04 / 0 / 0 al giorno | — | `[fuori_corridoio]` | PROPOSTA DI GIOCO |
| Ogni arma può sbagliare (0.95): in ombra, distanza dal civile | 1500 | m | `[in_ombra] cella_m` | STIMA |
| Ogni arma può sbagliare (0.95): in ombra, secondi di fila nella cella dello stesso civile | 30 | s | `[in_ombra] secondi` | PROPOSTA DI GIOCO |
| Ogni arma può sbagliare (0.95): tensione aggiunta; margine sotto la guerra; giorni del cielo | 1,5 / 1,0 / 0,5; 0,5; 7 | —; —; giorni | `[dopo]` | PROPOSTA DI GIOCO |
| Ogni arma può sbagliare (0.95): soglia della prova a lotti (U10) | 1 caso su 500 sortite di prova in guerra fredda, al più | — | `docs/10` §1.2, U10 | PROPOSTA DI GIOCO |
| Fascicolo (0.96): incidente con allerta, probabilità al giorno per gradino; ore | 0,002 / 0,002 / 0 / 0; 8–20 | —; h | `fascicolo_096.toml`, `[incidente]` | STIMA; PROPOSTA DI GIOCO |
| Fascicolo (0.96): l'inchiesta, prima e dopo l'urto; raggio d'un'eco o d'un testimone | 300, 1800; 20 000 | s; m | `[incidente] prima_s`, `dopo_s`, `raggio_m` | PROPOSTA DI GIOCO |
| Fascicolo (0.96): il centro all'erta entro; tensione in più per i caccia; l'avviso dopo l'urto; il richiamo dopo l'avviso | 150 000; 1,0; 60; 20 | m; —; s; s | `[incidente] settore_m`, `tensione`, `avviso_dopo_s`; `scena_missione.cpp` | STIMA; PROPOSTA DI GIOCO |
| Fascicolo (0.96): volo dell'est verso Berlino Ovest, probabilità al giorno per gradino; ore | 0,002 / 0,003 / 0 / 0; 7–20 | —; h | `[tempelhof]` | STIMA; PROPOSTA DI GIOCO |
| Fascicolo (0.96): segui e riferisci, distanza del seguito; rapporto; minaccia entro, per | 2000–30 000; 10 000; 8000, 60 | m; m; m, s | `[scorta]` | PROPOSTA DI GIOCO |
| Fascicolo (0.96): voli dichiarati, quota minima sul terreno; un punto ogni; velocità minima; finale | 300; 1500; 40; 5 km a 3° | m; m; m/s; — | `traffico_aereo.cpp`, `genera_dichiarati` | PROPOSTA DI GIOCO |
| Fascicolo (0.96): pilota dei tratti, dietro; sul suolo; al largo | 11 000; 100; 25 000 | m | `pilota_tratti.hpp` | scelta delle prove |
| Avversario (0.97): crisi cominciata prima del 17 ottobre; ora dello spostamento; probabilità per notte (dopo la scoperta) | 2–6; 2; 0,5 (0,85) | giorni; h; — | `avversario_097.toml`, `[crisi]` | STIMA; PROPOSTA DI GIOCO |
| Avversario (0.97): distanza dei posti, I-HAWK, Patriot, corto raggio | 3–10, 3–10, 1–4 | km | `[crisi] hawk_km`, `lunga_km`, `corta_km` | STIMA |
| Avversario (0.97): esca al sito lasciato (dopo la scoperta); in guerra fredda dopo la scoperta, distanza, dopo | 0,2 (0,4); 0,5, 2–5 km, 24 h | — | `[crisi] p_esca`; `[scoperti]` | STIMA |
| Avversario (0.97): età dell'informazione, guerra fredda; crisi; coperte | 3–20 giorni; 10–60 h; × 2 | — | `[informazione]`; `[scoperti] coperte_x` | STIMA; PROPOSTA DI GIOCO |
| Avversario (0.97): la scoperta, grado; durata | 3; 7 | —; giorni | `[scoperti]` | PROPOSTA DI GIOCO; STIMA |
| Avversario (0.97): in crisi, coppie di pattuglia NATO (7–17, 7600 m, 90 min); rinforzi (6–22, 4500 m); ricognizione in più; coppie del Patto (0–24, 6000 m, 90 min) | 6; 6; 1; 16 | al giorno | `militari.toml`, `[[missione_evento]]` «crisi» | STIMA |
| Avversario (0.97): addestramento NATO che resta in crisi | 0,5 | — | `militari.toml`, `[avversario_097]` | STIMA |
| Avversario (0.98): l'incursione sulla Sosna, raggio; quota dal suolo | 3000; 600 | m | `avversario_098.toml`, `[sosna] raggio_m`, `quota_m` | STIMA |
| Avversario (0.98): la pista chiusa, probabilità per formazione; ore | 0,23; 4 | —; h | `[sosna] p_pista_chiusa`, `pista_chiusa_h` | dossier 05 §2.8 [A] (CIA 1979: 3–4 piste su 15, riaperte in 4 ore), rovesciato sul Patto: PROPOSTA DI GIOCO |
| Avversario (0.98): le missioni che attaccano la Sosna; le ondate che rientrano per il corridoio | PACCHETTO_SOSNA; ONDATA_1, ONDATA_2 | — | `[sosna] missioni`; `[fuoco_amico] ondate` | PROPOSTA DI GIOCO |
| Avversario (0.98): il risponditore guasto al rientro; il corridoio (per il manuale) | 0,05; 6000 | —; m | `[fuoco_amico] p_risponditore_guasto`, `corridoio_m` | STIMA (nessun dato) |
| Avversario (0.98): le missioni di guerra, formazioni, ore e quote | §E5.3.23 | — | `militari.toml`, `[[missione_evento]]` con `evento = "guerra_limitata"` e `"guerra"` | STIMA; PROPOSTA DI GIOCO |
| Compiti (0.87), «Poligono in casa»: quota dei tratti; tolleranza | 2500; 150 | m sul mare | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Poligono in casa»: aspetto di fronte; di coda | 0 ± 12; 180 ± 15 | ° | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Poligono in casa»: virata col ventre: gradi di prua; ventre al radar | 140; 45 ± 15 | ° | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Poligono in casa»: secondi fuori posto ammessi: pulito; torretta dentro; baie chiuse; IFF acceso | 2; 3; 3; 1 | s | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Poligono in casa» (0.88, D68): secondi ammessi di baie aperte nel tratto 2; di torretta fuori nel tratto 3; non pulito nel tratto 4 | 2; 3; 2 | s | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Poligono in casa» (0.88, D68): transito «Baie chiuse» prima della virata col ventre; chiusura delle porte | 10; 2 | s | `poligono_in_casa.toml`; `data/aerei/prizrak/configurazione.toml`, `t_chiusura_s` | PROPOSTA DI GIOCO; dato dell'aereo |
| «Poligono in casa»: fine dei tratti verso la batteria; in allontanamento (in pianta) | 22; 60 | km | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Poligono in casa»: virate di transito | 150 a sinistra | ° | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Poligono in casa»: attesa prima di misurare; scadenza dei tratti (la virata) | 20 (10); 420 (240) | s | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Poligono in casa»: finestra; larghezza del poligono per parte | 1100; 25 | s; km | `poligono_in_casa.toml` | PROPOSTA DI GIOCO |
| «Misura»: quote dei tre tratti; tolleranza | 530, 670, 800; 30 | m sul mare | `misura.toml` | PROPOSTA DI GIOCO |
| «Misura»: prua; velocità; secondi non pulito ammessi | 270 ± 12; 600 ± 80; 2 | °; km/h; s | `misura.toml` | PROPOSTA DI GIOCO |
| «Misura»: attesa prima di misurare (primo tratto; la quota negli altri); scadenza | 8; 15; 180 | s | `misura.toml` | PROPOSTA DI GIOCO |
| «Misura»: passo dei punti; P3 dal confine; finestra | 5,7; 12; 420 | km; km; s | `misura.toml` | PROPOSTA DI GIOCO |
| Larghezza di serie del piano della sortita, per parte; massimo di `corridoio_km` | 15; 60 | km | `volo_prova.hpp`, `CORRIDOIO_LARGO_M`; `missione.cpp` | PROPOSTA DI GIOCO |
| Controllo dello sconfinamento e dei caccia in aria | 1 | volte al secondo | `missione.cpp`, `passo_compiti` | PROPOSTA DI GIOCO |
| Tabella delle distanze: righe per tratto; soglie dell'aspetto; del ventre | 6; 30, 60, 120, 150; ±20 | —; °; ° | `scena_debriefing.cpp`; `missione.cpp`, `RigaDistanze::configurazione` | PROPOSTA DI GIOCO |
| Tabella delle distanze (0.88): lettere della colonna dell'aereo, al più; dove comincia | 46; x = 380 | — | `missione.cpp`, `RigaDistanze::configurazione_corta`; `scena_debriefing.cpp` | PROPOSTA DI GIOCO |
| Eventi (0.88): annullamento per sortita, per gradino; parte in testata pista | 0,04, 0,04, 0,01, 0,005; 0,5 | — | `eventi_teatro.toml`, `[annullamento]` | PROPOSTA DI GIOCO (U14) |
| Eventi: il richiamo dell'annullata in volo, frazione del tempo fino all'obiettivo; mai prima di | 0,15–0,85; 25 | —; s | `eventi_teatro.toml`; `scena_missione.cpp`, `prepara_eventi` | PROPOSTA DI GIOCO |
| Eventi: falso allarme per giorno, per gradino | 0,025, 0,0125, 0, 0 | — | `eventi_teatro.toml`, `[falso_allarme]` | STIMA senza fonte |
| Eventi: falso allarme: rinvio; nella notte di radio agitate attesa vera, richiamo falso | 0,5; 0,4, 0,4 | — | `eventi_teatro.toml` | PROPOSTA DI GIOCO |
| Eventi: durata dell'attesa; frazione del tempo; l'avviso dal decollo | 120–240; 0,20–0,60; 45 | s; —; s | `eventi_teatro.toml`; `scena_missione.cpp` | PROPOSTA DI GIOCO |
| Eventi: allarme generale per giorno, per gradino; inizio dopo il crepuscolo civile (Sole a −6°) | 0,004, 0,004, 0, 0; 0–20 | —; min | `eventi_teatro.toml`, `[allarme_generale]` | STIMA |
| Allarme generale: aerei per reggimento; dalla Sosna; in tutto, da quante basi; fra un aereo e l'altro | 24; 12; 156, 7; 35 | —; s | `militari.toml`, `[[missione_evento]]` | STIMA |
| Piano spento (0.89): raggio dell'ingresso e dell'uscita, di serie; limiti | 5; 1–20 | km | `[compiti] fuori_piano_raggio_km`; `missione.cpp` | PROPOSTA DI GIOCO |
| Piano spento: a che distanza dall'obiettivo si deve passare prima dell'uscita | 10 | km | `volo_firma.cpp`, `OBIETTIVO_PASSATO_M` | PROPOSTA DI GIOCO |
| Prova della difesa: punti per «tracciato» (solo col voto di base 5); il voto dopo la resa; «sparato» | 1; 3; voto 1 | — | `giudizio.cpp` | PROPOSTA DI GIOCO |
| «Non essere visto», la base: distanza dalla pista del passaggio fra terra e aria; altezza dell'aereo sopra la pista per la linea di vista; portate | 5; 150; 30 di notte, 12 di giorno | km; m; km | `volo_firma.cpp`; `eventi_teatro.toml`, `[copertura]` | PROPOSTA DI GIOCO; STIMA (le portate, dossier 23 §6) |
| «Non essere visto», gli equipaggi: portata di giorno o con le luci; di notte a luci spente; probabilità | 1500; 300; 0,7, 0,5, 0,1 | m; m; — | `volo_prova.cpp`, `cielo_incontri` (nodo 51) | STIMA |
| Aereo smarrito: probabilità per giorno, per gradino | 0,003, 0,0015, 0, 0 | — | `eventi_teatro.toml`, `[aereo_smarrito]` | STIMA |
| Aereo smarrito: quando passa il confine, rispetto al tramonto alla Sosna | da −60 a +30 | min | `eventi_teatro.toml` | PROPOSTA DI GIOCO |
| Aereo smarrito: decollo degli elicotteri dopo il passaggio; quota sul mare, sul suolo almeno | 600; 900, 500 | s; m | `eventi_teatro.toml`; `traffico_aereo.cpp` | STIMA |
| Aereo smarrito: da dove viene; tratti del vagare; riquadro | 25 km a ovest; 6–12 km; 50,70–51,30 N, 10,30–11,10 E | — | `traffico_aereo.cpp`, `genera_smarrito` | STIMA |
| Aereo smarrito: elicotteri di lato; finale del Cessna | 150 m; da 5 km a 3° | — | `traffico_aereo.cpp` | STIMA |
| Aereo smarrito: l'attesa dopo il passaggio; il rientro o il «proseguire» dopo che sono tutti a terra | 180; 120 | s | `eventi_teatro.toml` | PROPOSTA DI GIOCO |
| Comando: canale; frequenza; antenna (lat, lon, quota) | 20; 130,000; 51,0 N, 11,3 E, 400 | —; MHz; °, °, m | `eventi_teatro.toml`, `[comando]`; `radio.toml`, `GCI_PATTO` | STIMA di `radio.toml` |
| Comando: nominativo; pilota | GRANIT; 281 | — | `eventi_teatro.toml`, `[comando]` | inventati, dichiarati |
| Comando: trasmissioni d'un ordine senza risposta; ogni | 3; 40 | —; s | `eventi_teatro.toml`, `[comando]` | PROPOSTA DI GIOCO |
| Voce disturbata (l'autentica non si capisce): perdita; radio colpita | 6–20; +12 | dB | `radio.cpp`, `EtereRadio::collegamento`; `volo_ordini.cpp` | STIMA (dossier 23 §5.2) |
| «Obbedienza»: grazia dopo un richiamo; margine oltre il punto più lontano; raggio d'un'attesa | 90; 5; 15 | s; km; km | `eventi_teatro.toml`, `[comando]` | PROPOSTA DI GIOCO |
| «Obbedienza»: fermi in pista dopo la lampada; decollo tollerato dopo la lampada; richiamo per radio a chi stacca | 30; 5; 30 | s | `eventi_teatro.toml`; `volo_prova.hpp`; `volo_ordini.cpp` | PROPOSTA DI GIOCO |
| «Obbedienza»: richiamo autenticato ignorato; dopo aver risposto «eseguo»; attesa non tenuta; decollo dopo la lampada | −2; voto 1; −1; −1 | punti | `giudizio.cpp` | PROPOSTA DI GIOCO |
| Lampada della torre: rossa; verde, o rossa a lampi | 1; 20 | s | `volo_ordini.cpp` | PROPOSTA DI GIOCO |
| Reparto di copertura: turno di giorno, coppie, quota; turno di notte, coppie, quota; lavoro; probabilità che il turno voli | 09:30–16:30, 4, 400 sul suolo; 20:30–03:00, 6, 2500; 25; 0,55 | —; m; min; — | `militari.toml`, `[[missione_evento]]` COPERTURA | STIMA (dossier 23 §3.14) |
| Finestra di copertura: portata di vista di notte; di giorno; altezza guardata sopra la pista; entro quanto dalla pista | 30; 12; 150; 5 | km; km; m; km | `eventi_teatro.toml`, `[copertura]`; `volo_ordini.cpp` | STIMA (dossier 23 §6) |
| Finestra di copertura: grado della prova di notte; di giorno | 2; 3 | grado | `volo_ordini.cpp`; la scala del nodo 54 | PROPOSTA DI GIOCO |
| Righe a matita sull'ordine: quante, al più; lettere per riga | 5; 27 | — | `eventi_teatro.hpp`, `riga_briefing`; `scena_missione.cpp` | PROPOSTA DI GIOCO |
| Distanze di scoperta della tabella e delle frasi | quelle del modello | km, oblique | i radar e la firma (C1, C3), il terreno (E3): nessun ritocco | CALCOLO (dal modello) |
| Esercizi: soglie della media del volo | 4,5; 3,5 | — | `esercizio.cpp:298`; dossier 05 §10 | PROPOSTA DI GIOCO |
| Esercizi: tolleranze di chiusura (quota, korobochka, finale) | 30 m; 2 km; 1,5 km e 30° | — | `esercizio.cpp:201–213` | PROPOSTA DI GIOCO |
| Esercizi: marker interno, limite del sentiero | 1050; 12 500 | m | `esercizio.cpp:137`, `156` | STIMA (dossier 25 §E2) |

## E5.5 Cosa si sente in gioco

- **Lo stesso codice dà la stessa missione.** Due giocatori con `R-14PBA-0001J6` e gli stessi dati hanno la stessa
  rotta, la stessa ora, lo stesso vento e lo stesso bersaglio (Schweinfurt alle 02:30, §E5.7). Con dati di un'altra
  versione il codice resta valido ma la missione può cambiare: il codice non lo dice.
- **Il seme della difesa non si sceglie.** Partita veloce o no, scoperte, colpi e caccia vengono dal seme dello
  scenario (1986). Rifare la stessa missione con gli stessi comandi dà lo stesso volo; il caso entra solo coi comandi
  diversi. La partita veloce cambia la missione, non il destino delle estrazioni.
- **Il codice di missione cambia a ogni sortita** e dipende dal nome della missione: copiare la rotta in un file
  nuovo con un altro nome cambia le quattro cifre.
- **La campagna ricorda.** Una perdita resta per le ore di riparazione; il teatro ripara prima i radar, a parità il
  lavoro più corto; finiti i ricambi, il pezzo non torna. La tensione lasciata da un raid si dimezza in una decina di
  giorni, ma fra due sortite passano poche ore: tre raid sporchi di fila bastano a scatenare la guerra.
- **Il voto premia il rientro.** Una missione riuscita ma senza rientro non esiste: senza rientro i primari distrutti
  fanno al più «parziale», voto 2. In pace le prove possono togliere fino a 3 punti, e il voto non scende sotto 1.
- **Per l'editor:** una rotta lunga si vede subito nella verifica; il consumo è quello di crociera bassa a 850 km/h,
  senza decollo, salita né postbruciatore: è una stima ottimista.

## E5.6 Limiti noti

- **L'avversario in guerra (0.98.0)** (§E5.3.23; E4, §E4.17). Le armi aria-superficie della NATO non ci sono: i pacchetti non sganciano, niente crateri né danni alla Sosna e agli aeroporti del Patto, e la pista chiusa è un esito scritto, non un danno (l'atterraggio resta possibile; la torre che lo nega, il campo di riserva e le autostrade sono E13, non fatti). Gli F-4G non lanciano (mancano gli AGM-45 e AGM-88 coi dati). I Mi-8PPA volano ma non disturbano; gli A-50 e i diversivi non ci sono. Il motore NATO guarda solo il Prizrak: nessuna difesa della NATO contro le ondate. Le difese del Patto guardano un intruso alla volta (il motore del nodo 84). Il sito d'allarme dei MiG-29, l'R-24, l'R-3S e i Mi-24 con armi vere mancano. Le rotte, le ore e i numeri delle missioni sono STIMA, e la CIA dava 200 sortite per tre corridoi: qui un corridoio, ridotto. Il risponditore guasto non ha un dato.
- **L'avversario in pace e in crisi (0.97.0)** (§E5.3.22). Le pattuglie della crisi non intercettano: per una traccia si alza la coppia d'allarme. I ricognitori e gli aerei d'ascolto del Patto più vicini al confine non ci sono, perché i loro tipi non ci sono; i rinforzi coi C-5 e i C-141 sono fuori dal teatro. La batteria I-HAWK si sposta tutta insieme (l'unità che si muove per prima e la mezza batteria pronta no), e solo fra un volo e l'altro; il TPS-43E è fisso. L'esca è solo disegno, e per una batteria I-HAWK del 1986 non è documentata. Il posto noto e la data sulla carta ci sono per le batterie I-HAWK; per i reparti mobili dello scenario NATO l'informazione del comando non è modellata. Le aree dell'addestramento basso hanno confini del 1986 non trovati (STIMA). L'avversario in guerra è del nodo 98.
- **Il fascicolo e le missioni del sospetto (0.96.0)** (§E5.3.21). Il fascicolo si legge e non conta, e non ha l'orario dei voli (T6). Le sue frasi sono poche: il seme sceglie fra due forme. L'allerta dopo un incidente sale solo per il centro della difesa (all'erta senza sapere dove) e per la tensione dei caccia: le batterie, i radar e i quadri non cambiano. Il volo verso Berlino Ovest è in forma ridotta, senza un volo nel cielo. L'occhio di linea è il rapporto isolato del nodo 94, senza sensori nuovi (G11). I voli dichiarati non decollano: compaiono in quota al primo punto. Il sorvolo negabile si giudica coi giorni dopo, ma nessun ordine lo chiede e la ricognizione non c'è. Il pilota dei tratti ha tenuto IVOLGA 22 solo da basso: a 2400 m o a 300 m sul suolo l'est lo tiene e lo prende per la minaccia, e di notte l'IRST perde l'An-26 oltre una quindicina di chilometri. Senza il file dei dati il seguito e la minaccia hanno i numeri di `fascicolo.hpp` (25 e 20 km), diversi da quelli del file del gioco (30 e 8 km).
- **Le armi a canna che possono sbagliare (0.100.0)** (E4, §E4.15.7). La «nuvola» delle armi individuali (MG3) non tocca i civili; il civile è una sfera sola, senza sagoma a componenti; i voli militari restano fuori. Il volo costruito della prova ha il Prizrak 200 m davanti a un aereo di linea, di notte: di giorno l'aereo di linea lo vede, scansa, e la formazione non tiene.
- **Ogni arma può sbagliare (0.95.0)** (§E5.3.20; E4, §E4.15). Alla 0.95 le armi a canna non avevano la porta 1 (c'è dalla 0.100.0). I caccia della NATO non sparano a una pratica creduta: la porta 2 dell'ovest porta solo a una scorta. I voli militari del calendario non entrano nella porta 1. Le probabilità delle porte, il nesso e la scala del dopo non hanno una fonte numerica: sono PROPOSTA DI GIOCO o STIMA, e nessun numero viene da un caso vero. Una carriera da chiudere non c'è: la riga resta nel debriefing.
- **I segni del civile (0.94.0)** (§E5.3.19; E4, §E4.14). All'est il piano va alla prima eco che arriva al confronto, non alla più vicina: farlo cambierebbe l'impronta del pilota di prova. La quota del modo C che un radar dell'est riceveva anche da chi al suo interrogatore non risponde è corretta dalla 0.98.2 (E4, §E4.14.4); restano il secondario senza portata (`ssr_km`) e l'AVIA-B di Cottbus con l'interrogatore ICAO nei dati. La voce della radio, fino alla 0.98.0, non aveva i nomi inventati e li saltava; ora li dice. Il traffico previsto sta sul foglio 2, non in una pagina del fascicolo (T12, nodo 96). La finestra e la distanza della coincidenza non hanno una fonte: nessuna dice quanto vicino debba stare un rapporto perché qualcuno lo metta insieme a una traccia.
- **La zona delle operazioni (0.93.0) decide il permesso, non la prontezza** (§E5.3.18): gli schieramenti si fissano al decollo, e l'allarme alle squadre del corto raggio ha i ritardi dell'allerta anche dentro. Le retrovie in TIGHT della guerra convenzionale non ci sono. In volo la zona non si vede sulla `F3` né sulle pagine CART e PIAN. L'editor sposta i vertici ma non ne aggiunge né ne toglie, e non cambia `zona_testo`. Il cielo civile per gradino toglie voli e non ne sposta: il resto spostato e i voli di Stato e di soccorso del progetto non ci sono, e i voli militari non cambiano col gradino. In guerra convenzionale la sortita vola col cielo pieno.
- **La qualità dell'avversario (0.92.0) sposta solo i tempi** (§E5.3.17): i ritardi delle catene e l'attenzione dei controllori civili. Gli errori, la disciplina delle emissioni, i piloti dei caccia, la catena dell'I-HAWK della missione e l'occhio di chi sta ai pezzi hanno valori soli, e non si muovono. Il Patto è di linea in ogni foglio del gioco; la sua qualità si cambia solo nel file. Il coefficiente si mostra e non pesa. Un binario della 0.91 non rivede un nastro della 0.92 non di linea (non capisce il campo «conflitto» e vola col gradino di serie).
- **Il rifornimento in volo c'è di giorno e di notte (0.90.0, 0.90.1, 0.91.0)** (§E5.3.16). Solo gli esercizi 16, 17 e 18 dichiarano
  `[rifornimento]`; nessun ordine di missione (le missioni lunghe verranno dopo). Non c'è stata la taratura a mano con l'utente (onda di
  prua, soglie, turbolenza, luci); il pilota di prova vola es17 ed es18 in aria calma, e con la turbolenza del giorno non sono provati.
  `DatiMissione::in_toml` riscrive `carburante_kg`, `guasti`, `luci`, `radio` solo quando non sono di serie (provato su es17 ed es18). In es18 i due
  agganci per 2000 kg sono una scelta del nodo, da riguardare. La cisterna tiene la velocità rispetto all'aria col vento solo da volo «attivo», entro 40 km
  (più lontano il calendario non ha vento), e ha una quota sola, di giorno e di notte. Le luci del contenitore e il verde lampeggiante
  sono scelte del gioco; dopo un distacco, mentre il tamburo ridà il tubo, la luce è gialla anche senza aggancio. Il faro della sonda conta per la difesa anche con la sonda dentro.
  `Aereo::inizia` dà 0 come manetta d'equilibrio a quote medie (visto, non toccato: è nell'impronta). Il caso di prova dei serbatoi dice
  nel titolo che un serbatoio isolato non si riempie, ma non lo controlla (il codice lo esclude: B2, §B2.3.10).
- **La firma messa alla prova (0.89.0)** (§E5.3.14). «Mai tracciato» non è provato in un volo: il pilota di prova in «Bersaglio di controllo» è stato tracciato subito, a 150 e a 60 m. La foto del posto comando è una presenza con la torretta (forma ridotta, finché non c'è G1). Il Parol' ferma solo chi lo sente, cioè i Buk: una resa a metà. Gli occhi del compito «non essere visto» sono quelli che il volo ha già. L'aereo smarrito è sempre un Cessna con due elicotteri, e nessuna riga a matita lo annuncia. Un evento forzato da riga di comando non sta sul nastro; quello del foglio sì. Alla 0.89.0 la scheda teneva dieci ordini e le missioni dell'editor con un numero più alto non ci stavano; dalla 0.89.1 è a pagine e le tiene tutte (§E5.3.15).
- **Gli ordini in volo e gli eventi di teatro (0.88.0)** (§E5.3.13). La finestra di copertura **non costa mai niente**: coi numeri del gioco nessun volo dei corridoi arriva a portata di vista della Sosna (38–40 km contro 30 di portata e 22,5 di visibilità in una notte serena). Un ordine mai arrivato non si giudica: chi tiene la radio spenta non riceve mai un annullamento. Un'attesa o un richiamo falso a metà d'un tratto di misura può rovinare il tratto. La sortita rinviata cambia solo il giorno del volo: nel teatro non passa un giorno. Non c'è il cambio di compito in volo. Un evento forzato da riga di comando non sta sul nastro. Nessuna fonte dà le frequenze degli eventi: sono PROPOSTA DI GIOCO o STIMA.
- **I compiti senza bombe (0.87.0) sono due missioni e tre generi di tratto**, di cui uno, la presenza, alla 0.87.0 non era usato da nessun foglio (§E5.3.12; dalla 0.89.0 lo usano P12 e P18). La tabella delle distanze dice se e dove un radar ha visto, non perché. Un radar di tiro vi compare coi secondi di traccia, e più lontano del suo raggio a Pd 0,5. Un tratto non si ripete. Il «visto da chi non doveva» dei tratti è una finestra d'orario. L'ascolto delle reti di riporto è racconto. L'autodifesa contro il solo fuoco dell'avversario non è provata nel volo. Lo scatto della radio suona solo per una stazione che si chiama POLIGONO.
- **Il voto per gradino (0.86.0) giudica una parte delle regole.** Non l'identificazione, non l'autorizzazione, non le emissioni, non il getto (§E5.3.11). I bersagli non assegnati si contano senza sapere chi li ha rotti: uno distrutto da un'arma altrui durante il volo costerebbe lo stesso. La zona è un poligono per gli scoppi, non per la rotta. Un aereo perso vale già 1, quindi la riga «aereo perso oltre il confine» non cambia nessun voto: dice soltanto il perché. Il coefficiente non pesa su niente, perché non c'è una carriera.
- **Nessun controllo d'integrità né versione** nei file di missione e nei codici: un file che il gioco legge entra
  anche se è stato scritto per altri dati; un codice valido con una cifra sbagliata è un'altra missione.
- **`std::hash` nel codice di missione.** Il seme della carta del giorno usa `std::hash<std::string>` sul nome
  (`scena_missione.cpp:1265` alla 0.104.0), che la norma C++ lascia libero a ogni libreria standard: con un'altra libreria (per
  esempio fuori da Linux) cambierebbero codice di missione, gruppi e griglia, e con loro l'autenticazione. Contraddice
  l'intento di `casuale.hpp` («stessa sequenza su ogni piattaforma e compilatore»). Non verificato su altre piattaforme.
- **`scenario` e `sito`** si leggono ma non decidono niente: la difesa è sempre `slice_fulda` e il sito della missione è
  quello principale dello scenario, o quello che dice `posto` (che decide, dal nodo 26). **`data`** decide il giorno solo per gli esercizi (dalla 0.73.1); per le missioni il
  giorno è il 17 ottobre più le ore della campagna.
- **`data/addestramento`** non entra nell'impronta dei dati: un esercizio cambiato non fa scrivere ALTRI DATI.
- **La partita veloce non offre Reiterswiesen**: le batterie sono le 4 dei `[[siti_teatro]]`, non tutte e cinque quelle del
  teatro. Il volume 1, capitolo 14, §14.1 lo dice dalla rilettura della 0.104.0.
- **Il seme sotto zero**: col tasto «meno» da 0 il seme diventa 2 118 184 959 (il conto passa per 2³² − 1), non
  36⁶ − 1. Innocuo.
- **La scheda degli ordini ordinava per `ordine` e troncava a 10** (fino alla 0.89.0): una missione dell'editor con un
  numero basso poteva passare davanti a quelle del gioco, e qualcuna del gioco uscire dalla scheda; `std::sort` non è
  stabile. Corretto alla 0.89.1: quelle dell'editor dopo tutte quelle del gioco, a parità di numero per nome del file,
  e nessun limite (§E5.3.15).
- **Righe dell'ordine**: l'editor ne accetta di 34 caratteri, i file del gioco e la prova degli esercizi ne vogliono
  al più 32 (`porta_aperta.toml`, commento a `[briefing]`; `prove_addestramento.cpp`); il volume 1 dice 34 al §14.2 e
  32 al §14.3, e dalla rilettura della 0.104.0 lo spiega lì.
- **Il codice partita e i pacchetti** della visione §10.8 non ci sono (§E5.3.9). Non ci sono neppure la verifica
  delle date di armi e sistemi, i trigger in Lua, l'editor a strati.
- **Lo stato del teatro in testo** ha 6 decimali: lo stato vivo in memoria dopo una sortita è in doppia precisione,
  quello che il nastro rimette è arrotondato. La prova della seconda sortita (§E5.7) torna fedele, perché l'ora della
  missione si arrotonda comunque al secondo (`DatiMissione::quando`); un sottosistema che leggesse le ore con più
  precisione darebbe un nastro non fedele. Non osservato.
- **Le regole sul nastro** hanno 6 cifre significative: un valore con più cifre (dalle opzioni non capita, i passi
  sono corti) non tornerebbe uguale.
- **La verifica del carburante** è un conto di crociera: non sa di decollo, salita, postbruciatore, peso delle bombe,
  vento; la prova che fissa 1,15 kg/s accetta il ±30 %.
- **Il messaggio del nastro ricevuto** diceva «SI RIVEDE DAL MENU DEI REPLAY», ma un menù dei replay non esiste. *Dalla 0.104.1*
  dice «SI RIVEDE AVVIANDO IL GIOCO CON --replay» e il file copiato: un nastro si apre con `--replay` (capitolo E6).
- **«Cavalleria a terra» (0.104.0)** (§E5.3.25). Contano i corpi del mondo di categoria velivolo entro il raggio: le sagome
  fra i piazzali sono di tipo, non la pianta vera della base. Un `[[reparto]]` con un sistema che `nato_fulda.toml` non ha lascia
  il volo senza armi NATO, come uno scenario sbagliato: il foglio si legge lo stesso. L'editor conserva `[obiettivi.velivoli]` e
  `[[reparto]]` ma non ha righe per cambiarli. Il pilota di prova non tiene il laser dopo lo sgancio senza salire: con gli altri
  siti accesi è sempre abbattuto (misure del §E5.3.25).

## E5.7 Casi di prova

Le prove sono in `engine/test/`; si lanciano con `engine/build/prove`.

**Il generatore** — `prove_nucleo.cpp`, «casuale: stessa sequenza dallo stesso seme»: `Casuale(42)` e `Casuale(42)`
danno gli stessi dieci numeri, `Casuale(43)` un primo numero diverso.

**Il file di «Porta aperta»** — `prove_missione.cpp`, «missione: i dati di «Porta aperta»»: 5 punti, il terzo è B,
l'ultimo U, tempi crescenti (61, 137, 194, 245, 381 s); primari `hpi`; finestra 600 s. Le righe hanno «ore 11:20» e la
fine della finestra «11:30» (11:20 + 600 s). Esempio dell'orologio: `orologio(3725)` = 11:20:00 + 3725 s = 12:22:05.

**Esito e voto** — «missione: «Porta aperta» intera col pilota di prova…»: una KAB a meno di 10 m dall'HPI A, 1
primario su 2, rientro: esito parziale, voto 3 («sufficiente»), PI entro 15 s. «missione: briefing, volo,
interruzione…»: dopo 2 s `E` dà fine interrotta, esito fallita, voto 2; due campioni di traccia in 2 s (uno al
secondo). Misurato l'8/11/2026 con `--istantanea-debriefing`, alla 0.73.0: 26 521 passi, impronta E31E14DB4DDD1603,
cronologia con «SGANCIO KAB-500L N. 1 · QUOTA 241 M · SCARTO +240 M», «IMPATTO KAB N. 1 GUIDATA · A 0 M DAL PUNTO»,
«rientro oltre il punto U».

**Penalità civili** — «voto: i danni civili e ai siti protetti lo abbassano, senza scendere sotto 1»:
`penalita_civili(4,0)=0`, `(5,0)=1`, `(25,0)=2`, `(0,1)=1`, `(0,3)=2`, `(25,3)=3` (2 + 2 = 4, tagliato a 3). In volo:
sei case colpite e poi `E`: voto 2 − 1 = 1, con l'osservazione «Danni civili».

**Lo stato del teatro** — «teatro: lo stato va e viene in testo; col tempo si ripara»: `da_testo(in_testo(s))` riscrive
lo stesso testo; il PAR perso due volte conta una. Con 12 h di riparazione e una squadra libera: dopo `avanza(1)`
nessun pezzo è tornato, dopo altre 11,5 h (12,5 in tutto ≥ 12) il PAR torna; il serbatoio (336 h) no.
«teatro: una sortita lascia le perdite…»: chiusa una sortita di 1800 s, `sortite = 1`, `ora_h ≥ 4,5` (0,5 + 4), la
struttura persa a 0,5 h con 336 h di riparazione; dopo `avanza(400)` l'hangar è di nuovo in piedi.
«teatro: dalla scheda le sortite si seguono, e il nastro porta con sé il mondo…»: dopo la prima sortita
`ora_h ≥ 4`, flotta di 4; la seconda, con un CWAR perso, ha `testa.stato == s.in_testo()`, il replay è fedele, arriva
alla stessa impronta finale e non cambia lo stato del teatro.

**Partita veloce** — `prove_editor.cpp`, «partita veloce: il codice dice tutto, e torna indietro»: colonna, notte,
guerra, dalla base, solo il bersaglio, seme 123 456 789 → 14 caratteri, `da_codice` rende gli stessi campi;
`R-ZZPBA-000001` (tipo 35) e «ciao» si rifiutano. «…stesso seme, stessa missione; ogni tipo si genera…»: per ogni tipo
e i semi 1, 77, 4242 due generazioni danno lo stesso testo; 5 punti, B terzo, tempi crescenti, partenza e U a est, B a
ovest, finestra > tempo di B; almeno 8 bersagli diversi.

*Esempio svolto*, `R-14PBA-0001J6` (misurato l'8/11/2026 con un piccolo programma sulle librerie del gioco): seme =
1·36³ + 19·36 + 6 = 1986; batteria (tipo 1), notte (4), pace, dalla base, teatro acceso. Bersaglio: Schweinfurt.
Ora: 22 + ⌊5u₆⌋ = 26 → 02, minuti 30. Vento 4,0 m/s. Punti 1, PI, B, 3, U a 96, 196, 251, 399, 454 s; finestra
251 + 600 = 851 s; ordine 100 + 1986 mod 900 = 286. Con tipo e ora «a caso» (`R-00PBA-0001J6`) esce il sito
«Ponte presso Hanau 2» (tipo 5).

**La data dell'esercizio** — `prove_addestramento.cpp`, «addestramento, 0.73.1: l'esercizio 14 vola d'estate, e nella sua
zona c'è almeno una cella viva per tutte le fasi»: «1 luglio 1986» dà `giorno_foglio = 182` = 31 + 28 + 31 + 30 + 31 + 30 + 1
e `mese_foglio = 7`; `giorno_del_volo(true)` è 182, `giorno_del_volo(false)` 290, il 17 ottobre della regola spenta. Le celle
sono in E2, §E2.7.

**Editor** — «editor: il file scritto si rilegge uguale»: per «Porta aperta», «Colonna di Hersfeld», «Waldheide» e
«Lauda» `carica(in_toml(d))` ridà nome, rotta (x entro 1e-6 relativo, tempi), obiettivi, righe coi segnaposto,
partenza, ora, e il punto di Waldheide (perso fino alla 0.69). «…un punto spostato rifà i tempi; si salva altrove»: il
tempo del punto 1 cambia, il file va in `<cartella>/missioni/porta_aperta.toml`, quello di `data/` non cambia data.
«…il consumo della stima è quello del modello»: a 850 km/h e 200 m per 120 s il consumo è 1,15 kg/s ± 30 %.
«…il bersaglio si sceglie fra quelli veri»: almeno 10 bersagli, tutti a ovest; tre scatti, tre bersagli diversi.
«…forze e meteo vanno nel file…»: due scatti di TENSIONE danno 1,0 (allerta); il nastro ha `E|1.0` nello stato e
`tensione = 1.0` nel file della missione. «…il testo dell'ordine e il nome…»: «Notte sul Rhön» diventa il file
`notte_sul_rh__n.toml` (la «ö» è due byte, due `_`). «…una missione passa dagli appunti e da un file trascinato…»:
un testo qualsiasi non crea file; un `.prz` trascinato finisce fra i replay.

**Esercizi** — `prove_addestramento.cpp`, «…gli esercizi si leggono, hanno fasi e zona, e il file scritto si rilegge
uguale»: almeno 5 file, ognuno col suo numero, almeno 3 fasi, soglie crescenti, righe ≤ 32 caratteri; fine
«in_cielo», misura «bravura» o due soglie si rifiutano col nome. «…il giudice chiude le fasi in ordine…»: velocità
tenuta (soglie 30/60/90 km/h) dà 5, inclinazione di 60° non tenuta (5/10/15°) dà 2, quindi il volo fa 2, esito
parziale, cronologia «fase 2, Virata: 5», nota «Da curare: Ancora dritto, inclinazione.». «…non finito o fuori dalla
zona è da 2; il volo libero non ha voto».

**Regole** — `prove_replay.cpp`, «regole del volo: di serie quelle vere…»: `da_testo(in_testo(r)) == r`;
`r_spinta=99` (fuori dall'intervallo 0,1–3) e `r_danni=abc` restano di serie; consumo 0 non consuma; spinta 1,5
accelera di più; il replay di un volo con regole non standard non diverge.

Senza prova propria: la carta del giorno (provata in `prove_autenticazione.cpp` per le regole del codice, non per la
dipendenza dal nome), `bersagli_teatro` per tipo (solo il totale). L'ordine della scheda con più di dieci file ha la sua prova dalla 0.89.1 (sotto).

**La correzione 0.88.2**, `engine/test/prove_correzione_0882.cpp`, nove casi: (1) il nome d'un ostacolo è quello del suo modello, ritrovato in `mondo.bin` scorrendolo insieme a `ostacoli.bin` (il cumulo di Hattorf, alto 120 m, è «Hattorf, Philippsthal»; un campione del teatro ha tutti un nome); (2) il Prizrak lanciato contro il cumulo: «URTO CONTRO UN OSTACOLO: Hattorf, Philippsthal, ALTO 120 M» nel registro, l'evento, l'osservazione «Aereo perso contro un ostacolo: …»; a regola `correzione_0882` spenta il registro e il debriefing di prima; (3) l'urto col suolo, «URTO COL SUOLO»; (4) la regola spenta per i nastri di prima della 0.88.2; (5) «Porta aperta» col pilota che ha il foglio: impronta `B11DD66B7D36DB3C`, 28 776 passi; (6) ogni gamba di «Lauda» e «Waldheide», dal punto concordato a U, oltre i 15 km da ogni elemento di Kitzingen, coi metri del terreno (16,3 e 26,5 km), e il punto B di sempre; (7–9) i voli interi dalla Sosna: «Colonna di Hersfeld» riuscita, voto 5 (due M1 della colonna del foglio, rientro), «Lauda» fallita, voto 1 (quattro MIM-23B di Kitzingen dopo l'attacco, l'idraulica persa, l'urto col suolo), «Waldheide» fallita, voto 1 (un MIM-23B al ritorno, poi la difesa del Patto sul circuito della Sosna fuori dalla zona della base); dalla 0.88.3 questo volo si fa a regola `zona_base_0883` spenta, la zona di 12 km di allora.

**La correzione 0.88.3**, `engine/test/prove_correzione_0883.cpp`, quattro casi: (1) la zona della base copre ogni punto dei lati della korobochka della guida, ogni 250 m a 600 m sul campo, con la prua della pista e con quella opposta (il più lontano è la terza virata, 15,0 km), e il punto più lontano misurato nei voli interi (17,2 km, «Waldheide»); i 12 km di prima lasciano fuori la terza e la quarta virata; (2) il bordo: dentro a 19,9 km e fuori a 20,1 in otto direzioni, fuori sopra i 3000 m sul campo; a regola spenta dentro a 11,9 e fuori a 12,1; (3) la regola `zona_base_0883` spenta per i nastri di prima della 0.88.3; (4) «Waldheide» volata per intero dalla Sosna: riuscita, voto 4 (i danni dello scoppio del MIM-23B di Kitzingen), atterrata e ferma sulla Sosna, il circuito al più a 17,2 km e 603 m sul campo, mai fuori dal piano entro 30 km dalla base, nessun colpo dei nostri.

**La firma messa alla prova (0.89.0)**, `engine/test/prove_firma_089.cpp` e `prove_firma_089_volo.cpp`. (1) Il generatore: l'aereo smarrito ha la sua serie, gli eventi del nodo 88 sono gli stessi per uno stesso seme (40 000 giorni per gradino, tutti i campi uguali, e le quattro estrazioni scritte dal nodo 88), la frequenza è quella dichiarata (127 e 74 su 40 000, zero a guerra iniziata), sempre fra un'ora prima del tramonto e mezz'ora dopo e da uno dei tre passaggi, mai il 17 ottobre col seme di serie; imposto con l'ora e il passaggio. (2) Il calendario: i voli di sempre identici uno per uno, tre in più, il Cessna senza transponder con le marche D-E…, il Mi-24 e il Mi-8 del Patto, la storia coerente (passa il confine da ovest a est e vaga a est, gli elicotteri lo raggiungono e gli stanno accanto, tutti a terra a Nohra); senza l'evento, l'impronta di prima. (3) I due fogli si leggono, l'editor li riscrive uguali, stanno ai gradini giusti sulla scheda. (4) Il giudizio sulla tabella: mai tracciato 5, tracciato 4 (2 se la base è 2), arreso 3 e parziale, identificato fallita 2, sparato 1; «Non essere visto» perso: fallita. (5) **Nel volo**, P12 dalla Sosna: il piano si spegne a I e torna a E, la catena scrive «piano spento per ordine», tracciato e mai identificato, RIUSCITA, voto 4. (6) P12 di giorno e a 60 m (il foglio cambiato). (7) P18 dalla Sosna obbedendo: l'attesa dopo il confine, il richiamo che la scioglie dopo che sono tutti a terra, la base che non si accende durante l'evento, RIUSCITA, voto 5. (8) P18 sopra Nohra, di giorno visto e fallita, di notte a luci spente non visto. (9) D61 nel volo: P12 in crisi a 1500 m, IFF spento, col Parol', in PERICOLO (soccorso avviato). (10) Il codice d'emergenza dopo la mezzanotte. (11) «Lauda» con l'uscita bassa (D71). (12) La regola spenta per i nastri di prima della 0.89.0. (13) «Porta aperta» e «Poligono in casa» identiche bit per bit a regola accesa e spenta, col calendario di prima. I numeri misurati sono nella tabella degli esiti del §E5.3.14; l'impronta del pilota di prova su «Porta aperta» è invariata, `B11DD66B7D36DB3C`, 28 776 passi. Tre prove vecchie contano due ordini in più (`prove_compiti_087.cpp`, `prove_conflitto.cpp`, `prove_prove.cpp`).

**La correzione 0.89.1**, `engine/test/prove_correzione_0891.cpp`, cinque casi, e `engine/test/sommario_nel_foglio.hpp`: (1) con due missioni dell'editor (una copia di «Porta aperta» col numero 9, una col 120) e una partita veloce nella cartella, la scheda ha dodici ordini: i dieci del gioco in ordine, poi le due dell'editor con «DALL'EDITOR», la partita veloce no; due pagine; senza quelle dell'editor dieci ordini e due pagine; (2) i tasti 1–8 sulla prima e sulla seconda pagina, una riga che non c'è, `PageDown` e `PageUp` oltre i bordi, il clic sulla riga della pagina e su una riga, `Invio` dalla seconda pagina, il 9 e lo 0 dalla seconda pagina; (3) la situazione cambiata con la riga scelta non offerta: prima sulla stessa pagina, poi dall'inizio, e la pagina segue; (4) col carattere vero (`Carattere::ingombro`), per ognuno dei dieci ordini e per ogni situazione: il nome non tocca la difficoltà (8 punti almeno), il sommario e il perché in rosso stanno nella riga; la riga della pagina ci sta; un sommario dell'editor troppo lungo si tronca coi puntini dentro la riga; (5) la regola `correzione_0891` spenta per 0.89.0, 0.88.3, 0.84.0, accesa per 0.89.1 e 0.90.0, e il replay non diverge. **Il sommario nel foglio** (`prova_0891::sommario_nel_foglio`) si chiama alla fine dei voli interi della suite (`prove_volo_intero_0881.cpp`, `prove_correzione_0882.cpp`, `prove_correzione_0883.cpp`, `prove_firma_089_volo.cpp`, il richiamo eseguito di `prove_eventi_088.cpp`): ogni riga a penna ha l'inchiostro dentro la sua larghezza e sopra il fondo (433, o la riga della pagina), le parole sono tutte e nell'ordine delle osservazioni, `PageDown` arriva all'ultima pagina e non oltre, `PageUp` torna alla prima. La riga «Tratti validi 0 su 1 (richiamata).» è controllata nel volo intero di P18 e nel richiamo eseguito della 0.88; quella del richiamo ignorato resta quella di sempre.

**Il rifornimento in volo, prima metà (0.90.0)**, `engine/test/prove_rifornimento_090.cpp`, quattordici casi: (1) i tempi della sonda con due impianti, uno, nessuno, senza corrente, e bloccata; (2) l'avviso a 700 km/h e la deformazione a 800: la sonda rientra, lo sportello no; (3) il riempimento: stessa frazione, tetto, baricentro fermo in AUT, MAN che riempie T0 per primo (B2, §B2.3.10); (4) il difetto del carburante che sale chiuso a regola accesa, com'era a regola spenta; (5) `sonda_fuori` in fondo alla firma, ×7 in banda X e ×1,2 in VHF di fronte, niente da sotto e da dietro, scoperta ×1,65; (6) la sonda nel volo: il tasto, la firma accesa già a sportello aperto, la resistenza solo fuori, il rientro; a regola spenta niente; (7) il bit 61 sul nastro, e un passo senza la leva scritto come prima; (8) il calendario con e senza il foglio: identico fuori dalla zona riservata (volo per volo, punto per punto), nessun volo militare nella zona riservata, nessun civile sotto i 6000 m; (9) la cisterna all'ora, alla quota e alla velocità del foglio, dentro la zona per la finestra, il rientro, il limite del teatro a più di 10 km anche in virata; (10) l'urto per volumi: in formazione stretta, ala a un metro dall'ala, il cilindro schiantava, i volumi no; (11) in volo accanto alla cisterna: niente schianto, niente «Vicino», nessun avvistamento; a regola spenta il cilindro; (12) «Porta aperta» identica bit per bit a regola accesa e spenta (180 s col pilota di prova); (13) D74: sotto la riga rossa del perché non resta inchiostro di grafite, e il rosso sta nella sua striscia; (14) la cella radar: 120 s col Prizrak 30 m dietro e 8 m sotto la cisterna, il TPS-43E della Wasserkuppe tiene in traccia la cisterna e non il Prizrak (9 passaggi coperti); da solo, il Prizrak lo vede. La misura della manetta d'equilibrio (§E5.3.16) è stata fatta col modello di volo, non è una prova automatica. **Non c'è** il pilota di prova che si aggancia: è della 0.90.1.

**Il cestello e il contatto (0.90.1)**, `engine/test/prove_rifornimento_0901.cpp`, cinque casi: (1) il primo passo: dietro la cisterna a 4000 m e 550 km/h indicati il Prizrak si tiene nella finestra del travaso (+1/−3,5 m) con manetta e fly-by-wire veri, con 2500, 6000 e 9300 kg di carburante e vento a terra di 0, 5 e 10 m/s; (2) il tubo svolto in 20 s, la bocca a 28 m dalla finestra di coda e 10° sotto la linea del volo a 550 km/h, il verde lampeggiante; (3) la tabella delle chiusure: lenta, buona, troppo forte, di traverso, fuori dalla bocca, e l'indulgente che allarga raggio e forbice; (4) il tamburo: agganciati, il verde fra 16 e 26 m di tubo; oltre 3 m/s o col tubo tutto fuori ci si stacca; tre tentativi falliti e la cisterna chiude; (5) il primo passo (c): quanto la turbolenza sposta il cestello a 4000 m (i numeri nel §E5.3.16). E `engine/test/prove_rifornimento_0901_volo.cpp`, sette casi nel volo: (6) la cisterna svolge il tubo quando il Prizrak è vicino, il pilota di prova aggancia in aria calma, СЦЕПКА, il distacco; (7) es16 volato dal pilota di prova in aria calma: tre agganci entro tre tentativi l'uno, la spia accesa, nessuno schianto, il nastro che torna; (8) es16 con la turbolenza del giorno: i tentativi si contano, e dallo stesso seme gli esiti si ripetono; (9) un travaso vero di 3000 kg dopo un aggancio: massa, serbatoi alla stessa frazione, baricentro fermo in AUT, e il tetto dei 9300 kg; (10) «Porta aperta» identica bit per bit a regola `rifornimento_0901` accesa e spenta; (11) `rifornimento_aiuto` si scrive sul nastro e si rilegge, la 0.90.1 spenta per i nastri di prima e accesa per quelli di adesso; (12) la tabella di scoperta del nodo 87 volata con la sonda fuori: l'SNR-75 di fronte prende la traccia più lontano, fra 1,2 e 1,8 volte, come vuole la firma. I numeri dei voli del pilota di prova (agganci, tentativi, tempi) sono nel README del motore.

**Il carburante di es17 e il sommario a pagine (0.91.1)**, `engine/test/prove_correzione_0911.cpp`, due casi: (1) per ogni esercizio del gioco, col caso peggiore delle misure (una riga per misura), con quello solito (due per riga) e senza fasi fatte, l'impaginazione delle fasi: ognuna sopra la riga della pagina, nessuna sovrapposizione sulla stessa pagina, la pagina dopo dalla cima, il voto sotto l'ultima fase e sopra il fondo; senza bisogno, nessuna pagina in più; (2) i casi limite: da 0 a 40 fasi corte, da tre righe e miste, una fase alta quasi una pagina. `fasi_nel_foglio` (in `sommario_nel_foglio.hpp`, chiamata da `sommario_nel_foglio`) fa lo stesso sul debriefing vero di ogni volo intero della suite e di es16, es17 (con e senza agganci) ed es18 del pilota di prova. In `prove_rifornimento_091_volo.cpp` un caso nuovo, (13) es17 senza agganci: il pilota di prova resta in attesa per tutta la finestra, poi rientra; si atterra sotto la riserva o si resta a secco (si resta a secco a 57,7 km dalla Sosna), nessun aggancio, il sommario nel foglio; e (2) ed (12) coi numeri nuovi (2500 kg).

**L'avversario in guerra (0.98.0)**, `engine/test/prove_avversario_098.cpp`, otto casi: (1) i numeri di `avversario_098.toml`; (2) a regola spenta il calendario di prima; in guerra limitata i voli di sempre identici, coi loro punti, e dopo quelli della zona, tutte e sei le missioni, i voli d'attacco col passaggio sul bersaglio dopo la partenza; con una zona che a est si ferma a 10,5° il colpo sul posto comando non vola e la ricognizione armata sì; in guerra fredda e in crisi nessun volo di guerra; (3) un giorno di guerra convenzionale col teatro in guerra aperta: solo voli di guerra, tutte e undici le missioni, la seconda ondata otto ore dopo la prima, il pacchetto della Sosna entro 3 km e sotto 250 m dal suolo sulla pista, il costo sotto 2 s; (4) «Porta aperta» col pilota di prova: il cielo di prima, 28 776 passi, impronta B11DD66B7D36DB3C, parziale, voto 3, nessun volo di guerra; il nastro fedele, a regola accesa per la 0.98.0 e spenta per la 0.97.0; (5) «Porta aperta» alle 11:20 col teatro in guerra aperta: solo voli di guerra, i Buk lanciano un 9M38M1 su un aereo della NATO oltre il confine e lo abbattono, almeno un Tornado di Hassleben rientra, le scorte in comune tolte anche al motore che guarda il Prizrak, le righe nel debriefing; il nastro rigiocato fedele, con gli stessi abbattuti; (6) a regola spenta, col teatro in guerra aperta, il cielo chiuso come prima: niente abbattuti, niente incursioni; (7) la Sosna sotto attacco al nostro rientro: «Poligono in casa» alle 13:02, l'incursione prima del contatto, entro 300 s e a meno di 30 km; con la probabilità messa a 1 la pista chiusa per 4 ore e chiusa al contatto, il registro, l'evento e la riga del debriefing; (8) il fuoco amico al rientro: imposto a tutta la prima ondata alle 5:35, almeno uno dei nostri colpito, il fatto, il registro e la riga; senza l'imposizione nessuno. Le istantanee di un giorno di guerra limitata e uno di guerra convenzionale si salvano con `PRIZRAK_FOTO_098`; i nastri con `PRIZRAK_NASTRO_098` e `PRIZRAK_NASTRO_098_GUERRA`.

**L'avversario in pace e in crisi (0.97.0)**, `engine/test/prove_avversario_097.cpp`, otto casi: (1) i numeri dei file; la dispersione e l'informazione come funzioni del seme: la crisi comincia fra il 284° e il 288° giorno alle 2 ed è la stessa per ogni giorno del volo, un reparto è al sito di pace prima e al posto 0 dalla prima notte, i posti non tornano indietro; su 2000 teatri un'informazione di 12 ore non sbaglia mai, una di 60 ore più d'una volta su due, dopo la scoperta più spesso; le età dentro le forbici, coperte il doppio; `data_teatro` («17.10», «15.10»); (2) a regola spenta il calendario di prima (la stessa impronta, nessun volo nuovo, nessuno a terra); un giorno di crisi generato: mancano solo voli d'addestramento, gli altri hanno gli stessi punti, i nuovi hanno le code dopo le altre e la loro radio, le pattuglie a mezzogiorno e il Patto di notte; lo stesso giorno rigenerato è uguale; (3) un giorno di guerra fredda col traffico di sempre: dal 13 al 26 ottobre più di 100 voli bassi, nessuno fuori orario, voli di ricognizione; la riga «FOTO SATELLITE», nessuna esca, i radar della missione al loro posto, e il volo uguale a regola spenta; (4) un giorno di crisi nel volo: la batteria della missione a 3–10 km dal sito di pace, le istanze e i pezzi della difesa spostati di quanto dice la dispersione, lo scarto noto, i reparti NATO spostati veri per chi difende, le righe a matita, le pattuglie del Patto in orbita alle 21:42; (5) dopo che ci ha scoperti: la fine del volo lo scrive solo in guerra fredda e in crisi, con la regola, dal grado 3; in guerra fredda SAM accesi, informazione coperta, esche; in crisi la dispersione accelera; (6) il volo di crisi intero rigiocato dal nastro, fedele, e il debriefing coi reparti dov'erano; (7) la regola spenta per i nastri di prima della 0.97.0 e accesa per quelli di adesso; «Porta aperta» con l'impronta di sempre; (8) le istantanee di un giorno di guerra fredda e uno di crisi (solo con `PRIZRAK_FOTO_097`).

**Il fascicolo e le missioni del sospetto (0.96.0)**, `engine/test/prove_fascicolo_096.cpp`, sette casi: (1) i numeri di `fascicolo_096.toml`; su 40 000 giorni in guerra fredda col seme 1986 78 incidenti e 83 voli verso Berlino Ovest, sempre dentro le ore, mai in guerra convenzionale; nessun foglio di prima riceve un evento nuovo (al giorno del foglio e a quello dopo, a ogni gradino); per un esercizio il seme può darne uno (es14, l'incidente), ma l'esercizio non lo riceve; (2) `componi_fascicolo`: ogni riga ha la sua fonte, due composizioni dello stesso volo sono uguali, nessuna parola che conti i morti, la fonte «prova di grado 6 in mano a la NATO», P3 con una foto «il volo c'è stato» e senza prove «il volo non c'è stato»; il giudizio di P3 sui fatti scritti a mano (5 con negabilità piena, 4 con sospetto, fallita con una prova dal 6); (3) T11 dalla Sosna: obbedendo, SOKOL 412 cade dal foglio, niente accanto, riuscita, «caso chiuso»; lo stesso volo rivisto dal nastro è fedele e dà lo stesso fascicolo; andando a vedere a 1200 m, qualcosa accanto, fallita, «rapporto di minoranza», e dallo stesso seme due fascicoli diversi; (4) T13: da lontano seguito almeno 300 s e mai dentro la cella; da 300 m dietro alla sua quota dentro la cella, fallita; (5) l'incidente del giorno imposto su «Ospite a Nohra» alle 18,1 h: un trasporto del calendario in aria cade da solo, non del foglio; (6) «Porta aperta» col pilota di prova: regola accesa, 28 776 passi, impronta B11DD66B7D36DB3C, parziale, voto 3, nessun incidente, il fascicolo in guerra convenzionale non vuoto; lo stesso nastro dichiarato 0.96.0 e 0.95.0 è fedele, a regola accesa e spenta, col fascicolo e senza; (7) D81: su «Porta aperta» con un aereo civile colpito messo a mano, sulle pagine PROVE e FASCICOLO nessun punto d'inchiostro nero oltre il margine destro. Le istantanee del debriefing si salvano con `PRIZRAK_FOTO_096`; `PRIZRAK_SEGUI` cambia dietro, sotto e al largo del pilota dei tratti; i nastri con `PRIZRAK_NASTRO_T11`, `PRIZRAK_NASTRO_T13`, `PRIZRAK_NASTRO_096`.

**Ogni arma può sbagliare (0.95.0)**, `engine/test/prove_errore_095.cpp`, nove casi: (1) i numeri di `errore_095.toml`, ognuno con la sua natura, e la tabella per gradino; in guerra convenzionale nessuna porta 2 e 3; `caso_errore` uguale per le stesse chiavi e diverso per chiavi diverse; (2) la porta 1: la cella d'un radar e il campo d'un cercatore infrarosso; senza civili, nessuno; (3) la porta 1 nel motore delle difese: lo Stinger prende l'aereo di linea nel suo campo, e senza civili il volo del missile è quello di prima; (4) la porta 1 nel volo: il nostro R-73 lanciato su un aereo accanto a un aereo di linea prende quello; arma nostra, voto 1 e carriera chiusa; (5) il nesso e le conseguenze nei tre casi di U11; la scala del dopo aggiunge tensione e da sola non porta alla guerra, in guerra convenzionale niente; (6) D80: la riga del traffico previsto si legge «ALLE 11: 58 VOLI», a regola spenta com'era; (7) le porte 2 e 3 nel volo, con un aereo militare NATO di prova come intruso atteso e un volo civile forzato fuori corridoio: porta 2 a 1069 s («le dà la sua identità»), i caccia di Holzdorf, il caccia lo vede e dice «un aereo di linea» e la terra non cambia (porta 3) a 1807 s, nessun nesso (aspettava un altro); con la porta 2 chiusa lo accompagnano finché rientra, con la porta 3 chiusa «a terra lo credono»; col Prizrak vicino fuori dal piano la porta 2 si apre su un altro volo civile senza risposta, col nesso; nessun civile colpito in guerra fredda (E4, §E4.15.6); (8) la regola spenta per i nastri di prima della 0.95.0 e accesa per quelli di adesso; «Porta aperta» con l'impronta di sempre; (9) la prova a lotti della rarità (U10): in guerra fredda nessun civile colpito; molte sortite con `PRIZRAK_LOTTI=da:quante:gradino` (il risultato: E4, §E4.15.6).

**Le armi a canna che possono sbagliare (0.100.0)**, `engine/test/prove_canna_100.cpp`, sette casi (E4, §E4.15.7): (1) i numeri di `[canna]` in `errore_095.toml` e la regola accesa di serie; (2) nel motore delle difese da solo un Gepard contro il Prizrak, ogni geometria a regola spenta e accesa con lo stesso cielo: senza civili, col civile a 1500 m sotto (0 controlli) e 150 m di lato (27 994 controlli, nessun colpo) gli stessi eventi bit per bit; col civile 40 m dietro 40 colpi su di lui, e i 119 sul Prizrak gli stessi agli stessi istanti; 30 m sopra, 12; (3) nel volo, di notte, un Gepard di prova in autodifesa spara al Prizrak che vola 200 m davanti e 60 m sotto BLUE MERIDIAN 691: un colpo lo prende sulla linea di tiro, un altro lo fa cadere; porta 1, nesso, «porta 1 (la linea di tiro)», reagiva a noi, voto non oltre 2; a regola spenta nessun civile e le stesse prime raffiche; (4) il nesso non riconosciuto (il Patto contro un intruso): nessuna penalità; (5) la prova a lotti con le armi a canna (`PRIZRAK_LOTTI_100=da:quante:gradino:minuti`): 500 sortite in guerra fredda e 200 in crisi, nessun civile e nessuna raffica; (6) «Porta aperta» del pilota di prova, **E85ECF44DFB52EC6** invariata, zero controlli, il nastro come 0.100.0 (regola accesa) e 0.99.0 (spenta) fedele; (7) le istantanee del debriefing (`PRIZRAK_FOTO_100`).

**I radar di D85, la qualità del Patto sceglibile, l'eiettore per peso (0.101.1)**, `engine/test/prove_radar_01011.cpp`, sei casi (uno solo con `PRIZRAK_MISURA_01011`), e due in `engine/test/prove_editor.cpp` (E4, §E4.14.5; D1, §D1.3.5): (1) il modo C a ovest (il GRS-3100 non ha la quota di un volo del Patto, il TPS-43E ha la sua col suo errore); (2) Cottbus col secondario sovietico nella rete, il tipo ICAO; (3) la bandiera del modo C sui bersagli del volo, a regola accesa e spenta; (4) l'eiettore per massa, coi file del carico; (5) «Porta aperta» parte per parte (la misura del primo passo); (6) «Porta aperta» a regole accese con l'impronta di sempre, E85ECF44DFB52EC6, quadri uguali, il nastro rigiocato come 0.101.1 e come 0.101.0; nell'editor la riga PATTO fino al foglio, al nastro e al volo; il codice della partita veloce con la qualità del Patto (sedici combinazioni, i codici di prima, le forme rifiutate) e il foglio generato.

**L'identità dalla rete NATO alla batteria (0.102.0)**, `engine/test/prove_rete_102.cpp`, quattordici casi (uno solo con `PRIZRAK_MISURA_102`, uno solo con `PRIZRAK_FOTO_102`; E4, §E4.19): (1) la misura del primo passo, «Porta aperta», il nodo 74 coi danni veri, «Cintura nord» in guerra limitata e convenzionale e «Lauda» a regola spenta e accesa, con chi resta senza risposta davanti alle batterie; (2) la regola accesa di serie e i numeri di `[rete]`; (3) sul banco, un amico senza risposta ma correlato dal centro non è ingaggiato in WEAPONS FREE; (4) lo stesso col collegamento tagliato è ingaggiato, uno sconosciuto anche col collegamento, e a regola spenta nessuno; (5) in WEAPONS TIGHT e in HOLD lo sconosciuto è seguito e non ingaggiato, e così fuori dalla zona d'ingaggio e dentro un corridoio di prova; (6) il ritardo del collegamento fra 15 e 60 s, il cambio breve che non arriva, il collegamento tagliato e ritrovato; (7) l'identità che arriva dopo fa mollare la traccia; (8) le interruzioni dal seme, ripetibili, e il centro distrutto che lascia tutte le batterie in autonomo; (9) contro il Prizrak la batteria collegata fa bit per bit quello che faceva; (10) gli stati delle armi della batteria, fermi alla perdita del collegamento, e l'ostile dichiarato che in autonomo non arriva; (11) dentro il volo, un aereo NATO col guasto annunciato davanti alla batteria della slice: collegata non lo ingaggia, col collegamento tagliato sì, a regola spenta mai; (12) dentro il volo, in TIGHT lo sconosciuto è seguito e non ingaggiato, in FREE è ingaggiato; (13) «Porta aperta» a regola accesa e spenta con E85ECF44DFB52EC6, PARZIALE 3, e il nastro rigiocato come 0.102.0 e come 0.101.1; (14) le istantanee della consegna. Nastro del pilota con `PRIZRAK_NASTRO_102`.

**«Cavalleria a terra» (0.104.0)** (§E5.3.25). `engine/test/prove_sickels_104.cpp`, sette casi (due solo con le loro variabili): (1) la regola accesa di serie; il foglio si legge con i due gradini, la zona, i velivoli, il punto e i due reparti vicini alla base, B sui piazzali, e l'editor lo riscrive e lo rilegge uguale; un reparto senza sistema è rifiutato; (2) le difese di Sickels ci sono solo nel volo del foglio e a regola accesa, in posizione in guerra limitata; in «Porta aperta» le armi NATO sono le stesse, impronta compresa, a regola accesa e spenta; un sistema che non c'è lascia il volo senza armi NATO; (3) una KAB-500L sulla fila degli AH-1S: 2 velivoli fuori uso, civili 0 (2 a regola spenta); chiusa la sortita, il volo dopo non li conta; (4) il volo intero del pilota di prova: rientro, parziale, voto 3, 3 elicotteri su 4, nessun civile né sito protetto, guerra limitata senza passaggio di gradino, il nastro fedele (salvato con `PRIZRAK_NASTRO_104`); (5) «Porta aperta» a regola accesa e spenta: `6A78DFAAD2A08B30`, 28 776 passi, parziale 3, 479,6 s, e il nastro rigiocato come 0.104.0 e 0.102.2; (6) solo con `PRIZRAK_MISURA_104`: guerra convenzionale, gli altri siti accesi, la regola spenta; (7) solo con `PRIZRAK_INDAGINE_104`: il volo passo per passo dopo lo sgancio. **Prove vecchie toccate**: i conti della scheda con un ordine in più, in `prove_conflitto`, `prove_prove`, `prove_compiti_087` e `prove_correzione_0891`.

**I piccoli difetti della rilettura (0.104.1)** (C5, §C5.3.3 e §C5.3.4; E4, §E4.14.8; D93). `engine/test/prove_d93_01041.cpp`, sette casi (due solo con le loro variabili): (1) solo con `PRIZRAK_MISURA_01041` (le sigle `pa`, `cav`, `n74`, `cnl`, `cnc`, `lauda`, o «tutti»): i sei voli del primo passo a regola accesa e spenta, con impronta, esito, voto, generatori fuori uso ed elementi senza corrente; (2) la regola accesa di serie, la cartuccia dell'SPO-15 coi suoi quindici radar, ogni radar dei dati nella banda con la sua sigla; (3) la sigla sul pannello a regola accesa e spenta; (4) la Beryoza spenta all'interruttore con l'HPI che aggancia (a 17 s): niente AGG, spia, striscia, lettura, musica; a regola spenta tutto come prima; (5) sul motore delle difese con la batteria vera: chi alimenta chi; il generatore dei radar di scoperta spegne PAR e CWAR, che `accendi_radar` non riaccende; la sezione A senza corrente: illumina solo l'HPI della B; (6) «Porta aperta» a regola accesa e spenta, `6A78DFAAD2A08B30`, e il nastro rigiocato come 0.104.0 (nastro con `PRIZRAK_NASTRO_01041`); (7) solo con `PRIZRAK_FOTO_01041`: le istantanee della consegna. **Prova di prima toccata**: `prove_militari.cpp` («in volo…»): il caccia come minaccia principale accende CAC, non più SCO.

**La chiamata del controllore civile, la portata dei radar e l'IFF della batteria (0.102.1)** (E4, §E4.14.6). `engine/test/prove_controllore_01021.cpp`, dieci casi (uno solo con `PRIZRAK_MISURA_01021`): (1) la misura del primo passo, i cinque voli per caso (4 la regola del controllore, 1 e 2 le parti di `portata_01012`), con le chiamate dei controllori e chi le ha fatte nascere; (2) la regola accesa di serie; (3) sul banco, un aereo di linea oltre la portata del secondario del suo radar, col piano accanto: segnato come volo noto, nessuna chiamata su 12 semi; a regola spenta ci fa caso sempre e chiama 4 volte su 12; (4) il caso misurato: lo stesso aereo risponde al radar vicino e non a quello lontano, e l'eco in più non fa chiamare; (5) per un volo noto non avvisa e non sposta chi gli viene incontro; (6) un'eco senza piano fa chiamare come prima, bit per bit; (7) un intruso che un radar vede dentro la portata del suo secondario, un volo a 25 km dal piano e una seconda eco accanto al piano restano ignoti; a 14 km è spiegato; (8) il controllore militare e il centro dell'est non cambiano; (9) **dentro il volo**: i primi sette minuti di «Cintura nord» in guerra convenzionale: a regola spenta Francoforte chiama i militari a 359 s per un volo di linea senza guasto, a regola accesa nessuna chiamata e il Prizrak mai segnato; (10) «Porta aperta» a regole accese (6A78DFAAD2A08B30), spente e con la sola regola del controllore (E85ECF44DFB52EC6), sempre 28 776 passi e PARZIALE 3, gli stessi fatti del volo; il nastro rigiocato come 0.102.1 e come 0.102.0. `engine/test/prove_portata_01012.cpp`, sette casi (tre solo con `PRIZRAK_MISURA_01012` o `PRIZRAK_DIAGNOSI_01012`): il PAR che non mostra niente oltre i 100 km e dentro è uguale bit per bit; le portate strumentali con fonte e nessun limite dove la fonte non c'è; il secondario entro la portata, il TPX-46 a 370 km, il CWAR con le risposte del PAR (e senza, col PAR spento); nel volo i bersagli portano le parti della regola e ogni CWAR prende l'IFF dal PAR della sua batteria. **Prove di prima toccate**: quelle che rigiocano il loro nastro come versioni di prima, o misurano un caso nel cielo d'allora, volano con `portata_01012` spenta, come alla 0.98.2 con `modo_c_0982` (`prove_avversario_097`, `_098`, `prove_canna_100`, `prove_conflitto`, `prove_correzione_0882`, `_0883`, `_0891`, `prove_errore_095`, `prove_fascicolo_096`, `prove_firma_089_volo`, `prove_forbici_099`, `prove_fronte_101`, `prove_modo_c_0982`, `prove_radar_01011`, `prove_radio_0843`, `prove_replay`, `prove_rete_102`, `prove_rifornimento_0901_volo`); `prove_correzione_0881` e la prova col foglio di `prove_correzione_0882` controllano l'impronta nuova; `prove_caccia_0850` e due copioni di `prove_segnali_volo` (la serie 4 della NATO, il circuito volato del Patto) volano coi radar d'allora, e il perché è scritto accanto (§E4.14.6, «Che cosa cambia altrove»).

**I caccia d'allarme che arrivavano tardi (0.102.2)** (E4, §E4.14.7; D91). `engine/test/prove_allarme_01022.cpp`, cinque casi: (1) la regola `allarme_01022` accesa di serie; (2) sul banco, la catena NATO senza quadro: la traccia ignota sparisce, il centro tace per 115 s e la ridà con un numero nuovo, la prima battuta 8 s prima della sparizione e messa sul quadro un secondo dopo: a regola accesa un ordine solo e la coppia resta in aria; a regola spenta un secondo ordine (un'altra base) e la prima coppia rientra; (3) sul banco, una traccia messa sul quadro quando la vecchia era ancora viva resta un altro aereo, a regola accesa e spenta; (4) sul banco, senza l'ora del quadro (`t_nata` < 0) vale la prima battuta: accesa e spenta uguali; (5) **dentro il volo**, il caso misurato: il copione sull'Hunsrück coi radar d'oggi, il pilota che non tocca niente. A regola accesa Wildenrath chiamata a 189 s, contatto a 256,7 s, fase I prima dei 1000 s (925 s) con una chiamata sola e nessun rientro; a regola spenta, a 954 s, la prima coppia è rientrata e Wildenrath è chiamata un'altra volta. `PRIZRAK_STORIA_01022=1` stampa la storia dei caccia. **Prova di prima toccata**: il copione «NATO: la serie 4 sopra la pista» di `prove_segnali_volo.cpp`, che dalla 0.102.1 volava coi radar d'allora, torna ai radar d'oggi (serie 3 su Pferdsfeld a 1272 s, serie 4 a 1284 s).

**La quota del modo C a est (0.98.2)**, `engine/test/prove_modo_c_0982.cpp`, quattro casi: (1) un aereo di linea occidentale (codice ICAO, nessuna risposta all'est, modo C) a 100 km dai radar dei dati veri: il P-37 non ha la quota (a regola spenta l'aveva, esatta); il 9S18M1 ha la sua, entro l'errore di un quarto del fascio (8503,6 m per 9500); chi risponde all'interrogatore sovietico dà ancora la quota del modo C; l'AVIA-B (ICAO) e il GRS-3100 come prima; (2) la correlazione col piano dell'est: col piano alla quota giusta l'occidentale è spiegato da tutti; col piano 3000 m più su regge col P-37 (non sa la quota), non col 9S18M1 (la quota misurata dice un altro livello), e a regola spenta neanche col P-37; (3) nel volo, alle 11:04 del 17 ottobre: 31 occidentali sul quadro di ZGS, nessuno con la quota (a regola spenta tutti); un 9S18M1 messo dalla prova a Eisfeld ne vede 9, con la quota sua e non quella del modo C (a regola spenta quella del modo C); (4) «Porta aperta» del pilota di prova: **E85ECF44DFB52EC6**, 28 776 passi, PARZIALE 3; a regola spenta B11DD66B7D36DB3C; cambia solo il quadro di ZGS (CLIPPER 711 ignoto, un dubbio), il Prizrak vola identico; il nastro rigiocato come 0.98.2 è fedele, e quello registrato a regola spenta rigiocato come 0.98.1 anche. Le prove delle regole 0.95–0.98 che rigiocano «Porta aperta» come versioni di prima volano con `modo_c_0982` spenta (B11DD66B7D36DB3C); `prove_correzione_0881.cpp` e `prove_correzione_0882.cpp` controllano l'impronta nuova; il caso «voli anonimi nel volo» di `prove_civili_094.cpp` vola con `modo_c_0982` spenta (accesa, lontano dal confine ZGS ha due dubbi in più).

**Le forbici con fonte nella qualità del Patto (0.99.0)**, `engine/test/prove_forbici_099.cpp`, sei casi: (1) il file: le tre forbici e i punti, la soglia di linea (e quella di `QualitaParte{}`) identità bit per bit su 515 valori, l'ordine e i capi della soglia agli altri livelli, le 7 armi a vista di `patto_fulda.toml` (Strela-2M di giorno 0,7 / 0,5 / 0,425 / 0,35), nove file sbagliati che non si caricano; (2) la catena da sola, 400 incontri per caso, stesso seme ai quattro livelli: Strela-2M in guerra di giorno 290 / 206 / 170 / 132 aperture, di notte 86 / 59 / 51 / 43, in crisi 55 / 43 / 35 / 28; decisioni annidate; di linea uguale alla catena senza qualità, decisione e fatto; chiuso a ogni livello in pace, dentro il piano, col Parol'; (3) la guida da terra del Patto contro un intruso alto e veloce nella RDT, 15 minuti: 9 / 17 / 25 / 47 vettori, intervalli mai sotto la cadenza, i caccia nelle stesse posizioni bit per bit a ogni livello; (4) nel volo, in guerra, sei passaggi sopra la colonna della 79ª fuori dal piano: il Prizrak identico bit per bit, 10 decisioni agli stessi istanti a ogni livello, col fuoco 6 / 4 / 4 / 4, annidate; (5) nel volo, il fuoco amico al rientro (le ondate imposte fuori dal corridoio): la soglia del risponditore 0,12 / 0,05 / 0,05 / 0,05, la soglia del fuoco a vista nei due motori del Patto, la guida da terra, il Prizrak identico; amici colpiti 4 / 2 / 1 / 1 (anche i ritardi della 0.92 cambiano col livello); (6) a regola spenta i valori di oggi col Patto in addestramento; «Porta aperta» del pilota di prova **E85ECF44DFB52EC6**, 28 776 passi, PARZIALE 3; il nastro rigiocato come 0.99.0 (regola accesa) e come 0.98.2 (spenta), fedele. Nastro con `PRIZRAK_NASTRO_099`. Nessuna prova vecchia toccata.

**I segni del civile e i voli anonimi (0.94.0)**, `engine/test/prove_civili_094.cpp`, dieci casi: (1) i voli anonimi: ogni compagnia di `rete.toml` ha un nome inventato, nessuno è uno vero, la sostituzione è per parola intera (il numero resta), mostrare due volte non cambia niente, e il calendario non cambia d'un volo; (2) nel volo, a regola accesa i nomi nuovi e a regola spenta quelli d'allora; lontano dal confine il volo è lo stesso, vicino al corridoio sud l'est vede il Prizrak accanto a un aereo di linea, il piano di quello non lo spiega più, e il volo cambia; (3) il rapporto: una riga di routine, che diventa prova solo se coincide nel tempo e nello spazio con una traccia o un allarme, anche arrivato dopo; un segno troppo tardi non conta; (4) i segni per il Patto su un quadro di prova: l'occidentale che non risponde spiegato dal piano, l'eco in più accanto a lui che resta ignota, le due echi alla stessa quota che sono un aereo solo; (5) il radar meteo: i tipi del calendario, il seme, il settore, la passata, la portata sul fascio e sui lobi; (6) nel volo, davanti a un aereo di linea col radar meteo acceso l'SPO-15 ha i lampi, senza lettera; dietro no; a regola spenta niente; (7) l'aerovia di NORDKAP 603 attraversata 3000 m sotto nell'istante giusto (7 battute nascoste) e dieci minuti prima (nessuna), con la traccia ignota che resta; (8) il rapporto nel volo: con la traccia è una prova, con la firma radar azzerata una riga di routine; (9) il foglio di prova `engine/test/missioni/aerovia_094.toml` volato col SAU 600 m sotto (10 battute nascoste, il rapporto che coincide con FRANCOFORTE), il nastro e il debriefing; (10) «Porta aperta» del pilota di prova identica a regola accesa e spenta, il briefing col traffico previsto (58 in aria alle 11, FUL–NUB 2), che farlo non tocca il volo. L'impronta resta `B11DD66B7D36DB3C`, 28 776 passi, PARZIALE 3, 479,6 s (fino alla 0.98.1; dalla 0.98.2 `E85ECF44DFB52EC6`).

**La zona delle operazioni e il cielo civile per gradino (0.93.0)**, `engine/test/prove_zona_093.cpp`, otto casi: (1) lo schema NATO con la zona: dentro le regole di guerra, fuori quelle dell'allerta, l'autodifesa prima; senza zona come prima; (2) un volo che entra ed esce dalla zona: entrando il permesso di sparare diventa di guerra, uscendo torna di crisi, col perché nel registro; (3) lo stesso volo senza zona, a regola spenta e in guerra convenzionale, uguale a quello di prima bit per bit; (4) «Porta aperta» e «Cintura nord» in guerra convenzionale identiche a regola accesa e spenta, e in guerra limitata la carta e il volo che sanno la zona; (5) il calendario civile d'un giorno per ciascun gradino, coerente: chi vola non cambia, i militari non si toccano; (6) il cielo civile nel volo, scelto dal gradino, e in guerra fredda e convenzionale il calendario di prima; (7) gli allarmi: NEUBURG e WITTMUND in pace non decollano per una traccia sopra la RFT, dall'allerta in su sì; (8) l'istantanea del cielo civile dello stesso giorno nei due gradini, guerra fredda e guerra limitata con la zona (solo con `PRIZRAK_FOTO_ZONA=cartella`). Le misure del §E5.3.18 (i civili a terra, il costo del calendario, «Zona stretta» volata, l'impronta di «Porta aperta» invariata) sono state prese col pilota di prova e con queste prove.

**La qualità dell'avversario (0.92.0)**, `engine/test/prove_qualita_092.cpp`, sei casi: (1) i quattro livelli, con chiave e lettera che vanno e tornano, una chiave sconosciuta rifiutata, il nome «in addestramento»; il file coi valori del progetto (il terzo più lento, tutta la forbice, la metà, il terzo più rapido) e i coefficienti in ordine, 1 di linea; di linea u resta uguale **bit per bit** su valori scelti (0, il più piccolo, quasi 1) e su 2000 estrazioni dell'hash, anche con la parte di serie; per ogni u l'ordine scelto ≤ esperto ≤ di linea ≤ in addestramento, sempre dentro [0, 1] e dentro la sua parte; un file con `di_linea` diverso da [0, 1] o con una forbice allargata non si carica; il campo del nastro scritto e letto, uno della 0.85–0.91 letto di linea, una qualità sconosciuta rifiutata; `testo_coefficiente` («1», «0,8», «1,25»); (2) lo schema NATO in allerta dopo un attacco (gli altri a TIGHT, l'allarme alle squadre) ai quattro livelli: di linea uguale bit per bit allo schema senza qualità, i tempi nell'ordine e dentro la forbice, il più lento nel terzo alto e il più rapido nel terzo basso; la catena del Patto in crisi, l'ordine della divisione per un pezzo sovietico che tiene una traccia fuori dal piano: di linea uguale bit per bit, nell'ordine, dentro 1–3 minuti; un Roland contro il Prizrak che arriva dritto: la reazione e il primo lancio nell'ordine e dentro la forbice del Roland; uno Stinger di prova lanciato dallo stesso punto vola **uguale bit per bit** a ogni livello (posizione e velocità per secondo); (3) «Porta aperta» di linea a regola accesa e spenta, 60 s col pilota di prova: la stessa impronta, gli stessi punti di controllo, e il nastro porta «guerra_convenzionale» come alla 0.91; (4) «Porta aperta» ai quattro livelli, stesso seme e stesso volo, fino al primo colpo d'un pezzo NATO o fino a 240 s: il Prizrak nella stessa posizione bit per bit a ogni passo, ogni pezzo con la stessa fase e lo stesso istante in cui comincia a tenerlo; la reazione del primo pezzo che lo tiene nell'ordine (lo scelto più rapido dell'addestramento); l'allarme alle squadre nell'ordine e dentro la forbice della guerra; le stesse pratiche della coppia NATO e le stesse tracce del centro militare, coi tempi nell'ordine; il nastro con «;avversario=esperto», e quello di linea senza; (5) il nastro da scelto torna fedele, senza divergenza, con la qualità e il gradino giusti; lo stesso nastro senza la qualità si rivede di linea; con la versione 0.91.1 la regola è spenta; il coefficiente del giudizio ai quattro livelli è quello del file, e il giudizio porta la qualità; (6) la partita veloce: un codice della 0.85 («R-23PBA-0007C2») si legge di linea e si riscrive uguale; da esperto il codice è «R-23GBAE-0007C2» e `codice_base()` è quello di linea; il codice si rilegge; con la `L` o con una lettera sconosciuta si rifiuta; quattordici caratteri di linea e quindici negli altri livelli, letti e riletti. Le misure dei voli sono al §E5.3.17 e nel README del motore (`engine/README.md`).

**L'appuntamento, la notte, la radio, i guasti (0.91.0)**, `engine/test/prove_rifornimento_091_volo.cpp`, dodici casi, tutti nel volo, coi fogli veri e il pilota di prova: (1) il primo passo, le misure del carburante di es17 (solo con `PRIZRAK_MISURA_091`); (2) es17 volato dal pilota di prova: 3000 kg in tre agganci, in silenzio (radioaltimetro e Doppler spenti, nessuna frase), il rientro con la riserva, voto almeno 4, e il nastro che torna (dalla 0.91.1 con 2500 kg alla partenza: anche il carburante all'incontro, il minimo prima del primo aggancio non sotto la riserva, e il sommario nel foglio); (3) es18 di notte: il ritrovo con l'IRST, il faro acceso solo da vicino, due agganci a luci minime, e il nastro che torna; (4) la cisterna rientrata in trasferta: l'annullamento autenticato arriva, il pilota rientra, e l'esercizio è «non giudicato»; (5) un annullamento senza autentica non si esegue: il pilota va avanti e aggancia; (6) «Контакт!» detto col tasto: la frase del momento, il posto d'ascolto la prende e la prova di grado 4 resta; (7) il cestello strappato resta sulla sonda: la sonda non rientra, la firma `cestello_sonda` si accende (in banda X di fronte più di 1,2 volte la sonda fuori), la cisterna chiude; (8) i contatti forzati in es17: a 5 m/s la punta spezzata; a 3,4 m/s il tubo che frusta e il cestello sulla sonda fino a terra, la firma alta per tutto il volo, il volo da 2; (9) la cisterna nel calendario: non parte, rientra in trasferta, e la variante di guerra che aspetta meno a luci spente; (10) l'appuntamento spostato: l'ordine autenticato arriva prima dell'ora del foglio, la cisterna arriva dopo, e il tasto non gli risponde; (11) «Porta aperta» ed es16 identici bit per bit a regola `rifornimento_091` accesa e spenta; (12) la scheda d'addestramento con es16, es17 ed es18 sta nel foglio (19 righe) e i fogli si leggono. Con `PRIZRAK_FOTO_091=cartella` le istantanee e i nastri della consegna. I numeri dei voli del pilota di prova (carburante, agganci, tentativi, tempi, voti) sono nel README del motore (`engine/README.md`). L'impronta del pilota di prova su «Porta aperta» è invariata: `B11DD66B7D36DB3C`, 28 776 passi, PARZIALE 3, 479,6 s.

**Gli ordini in volo e gli eventi di teatro (0.88.0)**, `engine/test/prove_eventi_088.cpp`, dodici casi: (1) il generatore: stesso seme stesso evento, ogni genere per conto suo, le frequenze su un lotto, mai in addestramento; (2) a regola spenta il calendario è quello di prima, il reparto di copertura in coda coi suoi turni, l'alba dell'allarme generale; (3) il giudizio «Obbedienza» sui fatti scritti a mano; (4) le frasi degli ordini in due righe di sedici lettere e nella tabella degli avvisi; (5) **nel volo**, un richiamo autenticato eseguito è il voto pieno, il codice è quello della carta, il tasto risponde; (6) **nel volo**, il richiamo autenticato ignorato è la violazione e quello non autenticato eseguito è l'errore opposto (e ignorato è giusto); (7) i limiti veri della radio: spenta, su un altro canale, dietro la cresta; (8) «Annullata» in testata pista dal seme, la lampada, fermi sulla pista, e il nastro rivisto fedele con lo stesso evento; (9) l'attesa tenuta e non tenuta; (10) il reparto di copertura e la finestra, dentro e fuori; (11) «Porta aperta» e «Poligono in casa» identiche bit per bit a regola accesa e spenta col calendario di prima; (12) una giornata d'allarme generale nel volo col costo misurato, e la sortita rinviata. I numeri misurati. **Il lotto**, 40 000 sortite per gradino: annullate 1528 (3,8%), 1528, 374 (0,9%), 194 (0,5%), in testata pista 762 su 1528; falsi allarmi 989 (2,5%) e 508 (1,3%), zero a guerra iniziata; allarmi generali 140 (0,35%), zero a guerra iniziata; in addestramento zero. **Il calendario a regola spenta** è quello misurato sulla 0.87.0 prima di toccarlo, voli e impronta: 17 ottobre 960 voli, 18 ottobre 650, 1° luglio 1021, senza militari 771; a regola accesa i 960 voli di prima sono gli stessi uno per uno. **I voli** su «Poligono in casa» (pilota dei tratti, in aria): richiamo autenticato a metà del tempo previsto, ricevuto a 300 s, risposta dopo 10 s, rientro: 433 s, RIUSCITA, voto 5, una sola trasmissione; lo stesso richiamo ignorato volando i quattro tratti: tre trasmissioni, «Obbedienza» −2, voto 3 su una base di 5; richiamo senza autentica eseguito: FALLITA, voto 2; richiamo col codice sbagliato ignorato: quattro tratti validi, RIUSCITA, voto 5, nessuna penalità. **La lampada** (sortita 37 del teatro, dal seme): a 20 s il rosso a lampi, a 50 s la sortita chiusa, RIUSCITA, voto 5, coefficiente 1; il nastro rivisto è fedele e ridà lo stesso evento. **La radio**: sul poligono a 2500 m voce piena; a Themar a 200 e a 500 m sul suolo niente (perdita 51 e 28 dB), a 1000 m voce piena; in «Misura» un richiamo trasmesso tre volte mai arrivato. **La copertura**: 17 ottobre, 18 voli; decollo alle 21:00:15 col volo SPEEDBIRD 3508 a 38 km: campo fermo, nessun osservatore, nessuna prova; la prova nasce solo imponendo una portata di 45 km e una visibilità di 60. **L'allarme generale** (17 ottobre, alba alle 06:08): 116 in aria dodici minuti dopo l'inizio; nel volo, nove minuti dopo l'inizio, 84 aerei del Patto in aria (0 senza l'evento), 1134 voli nel calendario del giorno (978 senza); un passo del volo costa 0,44 ms contro 0,13. L'impronta del pilota di prova su «Porta aperta» è invariata: `B11DD66B7D36DB3C`, 28 776 passi, PARZIALE 3, 479,6 s. Una prova vecchia rafforzata: quella di «Poligono in casa» della 0.87 ora controlla la baia chiusa alla prima battuta del tratto 4. In `prove_avvisi_hud.cpp` l'inventario degli avvisi ha 13 frasi in più.

**I compiti senza bombe (0.87.0)**, `engine/test/prove_compiti_087.cpp`, otto casi: (1) i due fogli si leggono, coi tratti, i gradini e i radar che il volo conosce, e il file scritto si rilegge uguale; (2) il giudice dei tratti: dentro e fuori tolleranza, il tratto che scade, il transito che non conta, la presenza sul punto e con la torretta; (3) il giudizio: l'autodifesa vale solo contro il fuoco dell'avversario, ciò che fa fallire un compito, la finestra (sui fatti scritti a mano); (4) le frasi della stazione stanno in due righe di sedici lettere, e la frase intera resta nel registro; (5) **nel volo**, «Poligono in casa» volata sui tratti: la tabella coincide con le battute dei radar, la stazione parla, e con la baia aperta la distanza cresce; (6) **nel volo**, «Misura»: la traccia compare al gradino di quota che il modello prevede, nessuno parla, sconfinare fa fallire; (7) una missione di prima non ha compiti ed è identica bit per bit a regola accesa e spenta, e la scheda coi due ordini nuovi; (8) dalla scheda in guerra fredda il carico è a baie vuote, e così si decolla dalla Sosna. I voli delle prove 5 e 6 sono del pilota dei tratti (`app/pilota_tratti.hpp`), partito in aria. I numeri misurati: «Poligono in casa», rifatta alla 0.88.0 dopo la correzione D68, 957 s (erano 963), quattro tratti validi, riuscita, voto 5; SNR-75 visto a 41,9 km di fronte e pulito, tenuto fino a 59,1 km di coda con la torretta, visto a 61,5 km di fronte a baia aperta; nella virata col ventre, alla prima battuta d'ogni radar la baia è chiusa (alla 0.87.0, a baia ancora aperta, l'SNR-75 lo teneva sempre in vista); P-37 dell'Inselsberg in vista dall'inizio d'ogni tratto (92 km nel primo); TPS-43E della Wasserkuppe a 138 km nel primo tratto, 19 battute su 23. «Misura», 344 s, tre tratti validi, riuscita, voto 5; TPS-43E: a 530 m 0 battute su 3 passaggi (visibile per 0 s), a 670 m 3 su 3 con la prima a 52 km (visibile per 26 s su 31), a 800 m 3 su 3 (31 s); tirando dritto 110 s dopo P3: sconfinato, fallita, voto 2, coi tre tratti validi. Il decollo a baie vuote: 22 400 kg, staccato a 17,3 s con la rotazione a 290 km/h, dopo 90 s a 3190 m sulla pista e 1070 km/h. In `prove_avvisi_hud.cpp` l'inventario degli avvisi ha sei frasi in più, quelle della stazione. Senza prova nel volo: l'autodifesa dopo il solo fuoco dei nostri; il divieto `caccia` e il divieto `foto` (provati sui fatti scritti a mano); un decollo a mano a baie vuote.

**Il voto per gradino (0.86.0)**, `engine/test/prove_voto_086.cpp`, otto casi: la tabella delle penalità sui fatti scritti a mano, gradino per gradino (voto di base 5); le prove che contano a ogni gradino e il peso della tensione; la zona nei quattro fogli (i bersagli dentro, Francoforte, Magonza e Waldheide fuori, il foglio 2 entro 22 righe, il foglio riscritto e riletto uguale); **nel volo**, su «Cintura nord» ferma sulla pista con una KAB di prova fatta scoppiare dove serve e la missione interrotta a comando: lo stesso sgancio sui due HPI assegnati dà voto 1 in guerra fredda e in crisi e nessuna penalità a guerra iniziata; un colpo fuori zona in guerra limitata dà voto 1 e il passaggio detto per primo, e in guerra convenzionale niente; il TPS-43E della Wasserkuppe, non assegnato e dentro la zona, costa −1 in guerra limitata e niente in guerra convenzionale; una foto e una sagoma pesano 2, 2, 1, 0 ai quattro gradini; a regola spenta il voto è quello della 0.85; in crisi la tensione aggiunta pesa una volta e mezza e fa precipitare la crisi dove a regola spenta non la fa; il carico di serie e l'avviso. Il voto di base di quei voli è 2 (interrotti): il «voto pieno» sul bersaglio assegnato è provato come «nessuna penalità», e col 5 solo nella tabella.

**Il gradino di conflitto (0.85.0)**, `engine/test/prove_conflitto.cpp`, otto casi: che cosa risponde ogni gradino; un foglio di prima letto dal solo `guerra`, `[conflitto]` letto e riscritto uguale, i fogli sbagliati rifiutati; le sei missioni riassegnate e l'ordine di ognuna entro 23 righe a ogni gradino ammesso; «Cintura nord» volata 15 s dal pilota di prova ai quattro gradini, con `guerra`, la tensione, `SchemaNato::livello` e `Protezione::livello` attesi, e il volo a regola spenta uguale bit per bit a quello in guerra fredda; «Porta aperta» uguale bit per bit a regola accesa e spenta; il nastro col gradino (formato 9), lo stesso nastro col gradino cambiato che diverge, un nastro «0.84.3» di «Cintura nord» che vola in pace e torna fedele, il formato 8 ancora letto; i codici della partita veloce di prima letti come prima; la scheda con la riga SITUAZIONE, il filtro, il minimo del mondo, il foglio delle regole.

## E5.8 Fonti

- Visione §10.8 (editor, missioni dal seme, codice missione e codice partita, pacchetti), §10.7 (campagna), §15
  (architettura: nucleo deterministico, riuso del generatore da 688).
- Dossier 09 §1.3: la ricetta del determinismo, fra cui «turbolenza e guasti casuali dal generatore deterministico
  della missione, mai dall'orologio».
- Dossier 35 §4 (misurare una bassa firma contro radar veri: il metodo, e il vuoto delle fonti sulla parte sovietica; volume 3, capitolo 3).
- Dossier 23 §8.1 (tensione e prove), dossier 16 §6.7 (riparazioni), dossier 26 (base e autenticazione), dossier 05
  §3.2 e §10 (voto e norme dell'addestramento), dossier 25 §E1–§E3 (korobochka, finale).
- Algoritmi pubblici: xoshiro256** e splitmix64 (Blackman e Vigna), FNV-1a (Fowler, Noll, Vo).
- Per l'avversario in guerra (0.98.0): `docs/10_progetto_missioni_traffico_conflitto.md` §3.5 (colonne di guerra), §7 e §8.1 riga 98; visione `docs/00_VISIONE.md` §4.1 (E6); dossier 05 §2.3 (due assalti a 8 ore, CIA 1979, [A]), §2.5 (corridoi contro la fascia HAWK [A], disturbo dedicato [M]), §2.6 (gruppi del dispositivo d'attacco, [M]), §2.8 (piste chiuse e riaperte in 4 ore, riparate in 16, [A]); dossier 11 §3.0 (profili, pacchetti, contraerodromo, interdizione e FOFA, [M]) e §3.3 (l'A-10 contro le colonne, [A]); dossier 30 §2.1; dossier 32 §4 e §8 (le difese del Patto e le armi a vista in guerra). Ogni numero ha la sua natura scritta in `data/scenari/avversario_098.toml` e in fondo a `militari.toml`: STIMA o PROPOSTA DI GIOCO. I nominativi sono inventati (volume 3, capitolo 4).
- Per l'avversario in pace e in crisi (0.97.0): `docs/10_progetto_missioni_traffico_conflitto.md` §3.5, §8.1 riga 97 e §9.3; concept `docs/05_concept_ricognizione.md` §5.1–§5.4 e §6.4; dossier 04 §4.2 (l'I-HAWK in tensione, [M]), dossier 11 §2.0 e 23 §3.11 (le CAP, [M]), 23 §3.4–§3.5 (aree e orari dell'addestramento basso, [M] e [A]), §3.7 (la ricognizione, [M]) e §3.17 (i trasporti), dossier 18 §5.3 (le esche, [B], rapporto DTIC ADA099800) e §11.5 (le reazioni), dossier 30 §2.1 (il Nike). Ogni numero ha la sua natura scritta in `data/scenari/avversario_097.toml` e in `militari.toml`: STIMA o PROPOSTA DI GIOCO. I nominativi SABER e quelli del Patto sono inventati (volume 3, capitolo 3).
- Per il fascicolo e le missioni del sospetto (0.96.0): `docs/10_progetto_missioni_traffico_conflitto.md` §4.1 (T9–T13), §4.6, §5.1 (P3), §5.3 e §8.1 riga 96; dossier 36 §8.3–§8.4 (T9, T10, T11, T12, T13, con la loro coerenza), dossier 35 §3 (P3, e il modo in cui si chiudevano i casi veri). Ogni numero ha la sua natura scritta in `data/scenari/fascicolo_096.toml`: STIMA o PROPOSTA DI GIOCO. Aerei, nominativi e persone dei due fogli sono inventati; nessun nome è vero, nessun numero viene da un caso vero (volume 3, capitolo 3).
- Per ogni arma può sbagliare (0.95.0): `docs/10_progetto_missioni_traffico_conflitto.md` §1.2 (U10, U11), §4.1 (T8), §4.4 (T1, T2), §4.5 (T7), §4.7 e §8.1 riga 95; dossier 36 (T1, T2, T8, §2.5, §3.3); `docs/06_progetto_mondo_vivo.md` §3.3 (le menti). Ogni numero ha la sua natura scritta in `data/scenari/errore_095.toml`: STIMA o PROPOSTA DI GIOCO. Nessun numero viene da un caso vero, e nessun caso vero è citato (volume 3, capitolo 6, «I limiti reali dell'identificazione»).
- Per i segni del civile e i voli anonimi (0.94.0): `docs/10_progetto_missioni_traffico_conflitto.md` §4.1 (T3–T6), §4.2 (U12), §4.5 e §8.1 riga 94; dossier 36 §3.3 (chi vede che cosa, [M]), §3.4 (42 incontri pericolosi nella RFT nel 1986, [A]), §8.1–§8.2; dossier 23 §6.1 e §6.13 (il radar meteo degli aerei di linea e che cosa ne sente l'SPO-15), §6.7; dossier 22 (il Groza, [A]); dossier 02 §4.1 (la metà davanti cieca). Ogni numero ha la sua natura scritta in `data/traffico_aereo/segni_civili.toml`. I nomi delle compagnie sono inventati, e lo dice `nomi_inventati.toml` (volume 3, capitolo 6).
- Per la zona delle operazioni e il cielo civile per gradino (0.93.0): `docs/10_progetto_missioni_traffico_conflitto.md` §3.3, §3.5, §4.3 e §8.1 riga 93; dossier 30 §1.2 n. 1 [A] e §8.2, dossier 23 §3.8, §3.9 e §4.6 (la polizia dell'aria in pace, le Alarmrotten); la rete civile di `rete.toml` (dossier 23 §1–§2). Nessuna fonte descrive una guerra limitata davanti a Fulda: zona e cielo per gradino sono finzione dichiarata (volume 3, capitolo 6).
- Per la qualità dell'avversario (0.92.0): `docs/10_progetto_missioni_traffico_conflitto.md` §3.7 e §3.9, decisioni U5 e U6. Nessuna ricerca nuova: le forbici sono quelle dei file dei dati, con le loro fonti (dossier 23, 30, 32; capitolo E4, §E4.12).
- Per il nodo 91 (0.91.0): `docs/11` §4.1, §4.3, §4.5, §6.5–§6.8, §7.1–§7.4 (R7-A, R9-A, R10-A, R11-A) e la decisione D76 dell'utente del 03/12/2026; dossier 34 §2.3 (il cherosene dalla giunzione, difetto «mai eliminato» del Su-24M), §4.1, §4.4 e §8.5 (le frasi «Контакт!», «Иду на расцеп!», il ringraziamento [M, una fonte]; «Иду на контакт» [B]), §4.7 (la punta spezzata del giugno 1988 [M]; il cherosene nella presa [B]), §7.3 (il Döbraberg); dossier 07 §8.3 (la Luna del gioco); dossier 23 (lo stile delle radio procedurali, per le frasi composte). Tutti i numeri nuovi in `data/scenari/eventi_teatro.toml` `[cisterna]` e `data/aerei/cisterne/upaz.toml` `[contatti_sbagliati]`, riga per riga col grado.
- Per il cestello e il contatto (0.90.1): `docs/11` §4.3, §6.1–§6.7, §7.1–§7.3 (R3-A, R4-A, R6-A, R9-A); dossier 34 §3 e §5 (UPAZ, tubo, portata), §4.1 (il cartello «Сцепка»); airwar.ru dal film «Иду на контакт» del 1989 sul Tu-95MS dietro l'Il-78 [M, una fonte] (attesa, fila, 1,5 m/s, 14 m, ±2,5 m/s, le luci verdi e gialle); russianarms.ru sull'UPAZ [M]; i numeri NASA d'un contenitore americano [A] (l'angolo del tubo); la MIL-HDBK-1797 per la turbolenza «leggera». Tutti i numeri sono in `data/aerei/cisterne/upaz.toml`, riga per riga col grado.
- Per il rifornimento in volo (0.90.0): `docs/11_progetto_rifornimento_in_volo.md` (decisioni R1–R12; §3 la zona, §4 la cisterna, §5 la sonda e i serbatoi, §6.3 ciò che si spegne vicino alla cisterna, §8 il nastro, §9 il nodo diviso); dossier 34 (§2.3 il Su-24M come cisterna, §3.3 i regimi provati, §6 le sonde, §8.2 i tempi); dossier 01 §7.5 e §7.9 (la sonda e la sua firma); 16va.be per il Su-24M a Brand dal 1985 [M] (`docs/11` §11.1). Nessuna ricerca nuova nel nodo; volume 3, capitolo 3.
- Per la firma messa alla prova (0.89.0): dossier 35 (§10 i «bersagli di controllo» e la prova della propria difesa, §11 gli aerei da turismo costretti a terra, Nohra), dossier 23 §4.5 (i casi del 1983 e del 1985, il Mi-8 e il Mi-24 del 336°); volume 3, capitolo 3.
- Per gli ordini in volo e gli eventi di teatro (0.88.0): dossier 35 (P13, P17, P19, P20, con le confidenze), dossier 26 (la Sosna che a terra non parla, il corridoio lontano dalla base; §3 per l'autentica a voce), dossier 23 (§3.14 i reggimenti del calendario, §5.2 la voce, §6 le portate di vista); volume 3, capitolo 3.
- `engine/README.md`: «Il rifornimento in volo, prima metà: la sonda, i serbatoi, la cisterna (nodo 90, 0.90.0)», «Ordini in volo ed eventi di teatro (nodo 88)», «Compiti senza bombe: «Poligono in casa» e «Misura» (nodo 87)», «La missione e la vista esterna (nodo 6)», «La scelta della missione (nodo 26)», «Partita
  veloce ed editor (nodo 64)», «L'editor cresce (0.70.0)», «L'addestramento e il volo libero (nodo 71)», «L'E-3 e gli
  esercizi (nodo 72)».
- Volume 1: capitolo 12 (§12.1.1, §12.1.2, §12.5), capitolo 13, capitolo 14. Volume 2: E6 (il nastro), A1 (passo
  fisso), C1 (la Pd e l'estrazione), E4 (prove e negabilità).
