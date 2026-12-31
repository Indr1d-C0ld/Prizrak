# 17 — Progetto: obiettivi, statistiche, registri e telemetrie

Progetto del 24/12/2026, scritto sui file del commit `210944d` (motore 1.8.0). Copre le voci H11 (obiettivi e statistiche cumulative) e una parte di N1 (statistiche dal
nastro, volo interrotto) di `docs/09`, e prepara H4 (carriera). È un documento: non ha cambiato codice né dati. I numeri di riga valgono per quel commit.

**Come leggere le affermazioni.** **[L]** letta in un file del repo; **[C]** contata o calcolata qui; **[S]** stima; **[P]** proposta di progetto o di gioco. Le soglie degli
obiettivi sono tutte [P], da tarare volando. I nodi hanno lettere: numeri e versioni li assegna l'orchestratore.

## 0. In breve

1. **Il gioco misura già quasi tutto, ma dimentica tutto.** Un volo produce una traccia a 1 Hz, i rapporti di armi, contromisure, cannone e ricognizione, le prove e il
   giudizio. Finito il debriefing non resta che il nastro. Non esiste un profilo del pilota, né una statistica cumulativa, né un obiettivo [L].
2. **Nasce il libretto**: un file per pilota in `replay/libretti/`, dove si aggiunge una riga per sortita e non si riscrive mai niente (§2).
3. **Il volo non se ne accorge.** Il libretto si scrive in `ScenaMissione::fine_volo()`, dopo l'impronta e il giudizio. Impronta di «Porta aperta» **`6A78DFAAD2A08B30`**
   invariata, nessuna regola nuova, formato del nastro invariato.
4. **Un replay non conta due volte**: chi rivede non ha la cartella dove scrivere, e ogni riga ha una chiave unica (§2.4).
5. **Quattro sezioni in un quaderno**: libretto, statistiche, telemetria, obiettivi (§3). Tre ci sono dalla 1.14.0 (nodo 120), la telemetria dalla 1.15.0 (nodo 121).
6. **184 obiettivi** [C]: 42 serie in tre gradi e 58 singoli, 20 dei quali nascosti, in 11 categorie (§4). Nessuno premia il numero di distruzioni o di morti.
7. **Le icone sono spille smaltate da 48 × 48**, disegnate dal codice. I 100 soggetti sono disegnati (nodo 119, §5.4).
8. **La notifica arriva a terra**, come cartoncini sul tavolo del debriefing. In volo, di serie, niente (§5.5). Nel gioco dalla 1.14.0.
9. **Sei nodi** (§6). Il primo può andare subito, prima del resto della tela: da lì in poi ogni sortita è registrata. La bozza è al §7.
10. **Otto decisioni per l'utente** al §8: sei prese il 24/12/2026 (libretto subito, uno per nome, 184 obiettivi, notifica a terra, niente con le regole cambiate, 20 nascosti), una il 30/12/2026 (la 8: globali è la somma dei libretti di questo computer), una aperta (la 4).

![Foglio dei bozzetti delle spille](immagini/obiettivi/foglio_icone.png)

Tutte le immagini di questo documento sono **bozzetti, non istantanee del gioco**, con numeri simulati. Vengono da
[`tools/stile/bozzetti_obiettivi.py`](../tools/stile/bozzetti_obiettivi.py) e [`tools/stile/smalti.py`](../tools/stile/smalti.py).

---

## 1. Che cosa si misura già, e che cosa manca

### 1.1 Quello che c'è alla fine di un volo [L]

File in `engine/app/`.

| Che cosa | Dove | Contenuto |
|---|---|---|
| Traccia a 1 Hz | `missione.hpp`, `CampioneVolo`; `Missione::telemetria()` | tempo, posizione, suolo, velocità indicata, Mach, velocità verticale, carico, incidenza, rollio, beccheggio, prua, giri, postbruciatore, carburante; radar in traccia, illuminatori, contatti sulla Beryoza |
| Esposizione | `Missione::esposizione()`, `distanze()`, `traccia_tenuta_s()` | secondi per radar; nei compiti di misura, dove ogni radar ha visto |
| Cronologia | `Missione::cronologia()` | eventi col tempo. Sono **stringhe**: `eventi_volo.hpp` le classifica dal testo |
| Esito e giudizio | `Missione::esito()`, `fine()`, `voto()`; `giudizio.hpp`, `FattiVolo`, `Giudizio` | esito, fine, voto 1–5, penalità col nome della regola, coefficiente per la qualità dell'avversario |
| Prove | `VoloProva::prove()`, `Missione::negabilita()` | indizi per grado e per parte; negabilità da piena a crisi |
| Bombe e missili a terra | `Missione::scarti_impatti()`, `primari_distrutti()`; `VoloProva::impatti()` | distanza di ogni impatto dal primario più vicino |
| Cannone, aria-aria, contromisure | `VoloProva::rapporto_cannone()`, `rapporto_aria()`, `rapporto_cm()` | colpi, raffiche viste e sentite; lanci uno per uno; bengala, chaff, missili sedotti |
| Chi ha sparato a noi | `VoloProva::fuoco_nato()`, `fuoco_avversario()` | tempo, chi, arma, esito, distanza |
| Ricognizione | `giudizio_ricognizione()`, `fotogrammi_fkp()`, `strisce_rakurs()`, `righe_elint()`, `dichiarazioni()`, `LavoroTavolo` | valore per EEI, gradi dei fotogrammi, dichiarazioni in volo e la loro verità |
| Rifornimento | `VoloProva::cestello()`, `rifornimento_kg()`, `frasi_rifornimento()` | ogni tentativo con chiusura, traverso, scarto ed esito |
| Atterraggio e aereo | `contatto_ms()`, `contatto_m()`, `fermo()`, `danni()`, `gomma_a_terra()` | tocco, dove ci si è fermati, danni |
| Ordini in volo | `Missione::fatti_ordini()` | autentico o falso, risposta, che cosa ha fatto il pilota |
| Addestramento | `Esercizio::risultati()`, `voto()` | voto per fase e scarto peggiore |

### 1.2 Quello che si vede oggi [L]

- **Debriefing**, nove pagine (`scena_debriefing.cpp`, `NOMI_PAGINE`): SOMMARIO, EVENTI, PROFILO, TELEMETRIA, RADAR, PROVE, FOTO, FASCICOLO, VERBALE.
- **SOMMARIO** calcola dalla traccia durata, chilometri, quota media e minima sul suolo, secondi sotto 300 e 150 m, velocità massima, carico, secondi in traccia. Li mostra e li
  butta.
- **TELEMETRIA**: otto grafici (carico, incidenza, rollio, beccheggio, variometro, Mach, giri, carburante), con minimo, massimo e la riga dell'evento scelto.
- **Nastro** (`replay.hpp`): la testa tiene missione, seme, regole, carico, gradino, impronta finale, fine, esito e voto. Il lavoro del tavolo sta accanto, in un `.tav`.

### 1.3 Quello che manca

| Manca | Conseguenza |
|---|---|
| Un file che ricordi le sortite. `replay/teatro.txt` è lo stato della **guerra**: `carica_stato()` lo scarta a ogni cambio di versione (*dalla 1.16.1 non più*, D118), e `R` due volte lo azzera [L] | serve un file proprio |
| **Durate** che oggi sono solo istanti: `emette()`, `baie_aperte()`, `laser_acceso()`, `di_notte()`, `lux()`, `segue_suolo()`, motore acceso | serve chi li conta una volta al secondo (§2.2) |
| **Quale arma** ha fatto quale scarto: `impatti()` è una lista di punti senza nome [L] | senza un diario, niente statistica per arma |
| Numeri che ci sono ma **privati** in `Missione`: `quadro_sconosciuto_s_`, `battute_nascoste_`; `eclissi_` in `VoloProva` [L] | servono accessori |
| Un segno che il volo è stato **ripreso** da un replay: la testa del nastro non lo dice [L] | senza, il pezzo comune conterebbe due volte |
| Nella pagina TELEMETRIA: velocità indicata, radar nel tempo, confronto fra sortite, scala del tempo, esportazione (*ci sono dalla 1.15.0, nel quaderno*) | §3.4 |
| Il volo **chiuso con la finestra** non si salva (manuale 1, §15.1) [L] | §2.6 |

---

## 2. Dove si tengono i dati

### 2.1 Tre pezzi, un verso solo [P]

```
volo ──(legge)──▶ FattiSortita ──(una riga)──▶ libretto ──(ricalcola)──▶ statistiche, obiettivi
```

- **`FattiSortita`**: una struttura piatta coi campi del §4.2. Ogni campo ha un accessore solo da cui viene. Niente si legge dai testi degli eventi: cambiare una frase non deve
  cambiare un obiettivo.
- **Il libretto**: il file di testo del pilota in uso, una riga per sortita.
- **Statistiche e obiettivi** sono funzioni pure delle righe. Non si salvano totali: si ricalcolano all'apertura, e una statistica nuova vale anche per i voli passati.

### 2.2 Chi raccoglie, e quando

- **Alla fine**: in `ScenaMissione::fine_volo()`, dopo che `registro_.testa.voto` è scritto e **prima** di `chiudi_sortita()`. La riga si scrive dopo il salvataggio del nastro,
  perché ne porta il nome.
- **Durante il volo**, solo per le durate: una classe `ContaVolo` chiamata da `ScenaMissione::passo()` ogni 60 passi, con riferimenti `const` a `VoloProva` e `Missione`. Non
  estrae numeri casuali, non entra in `ScenaMissione::impronta()`, non scrive nel volo.
- **Dopo il tavolo**: `rigiudica()` cambia voto ed esito di una ricognizione. Si aggiunge una riga di rettifica, non si corregge la prima.

### 2.3 Il file

`replay/libretti/001.txt`, `002.txt`, …: **uno per pilota** (decisione 7). Testo UTF-8, **solo aggiunte**:

```
PRIZRAK LIBRETTO 1
N|nome=Falco
S|chiave=…|versione=1.9.0|missione=occhio_spento|gradino=guerra_limitata|durata_s=3012|…|nastro=occhio_spento_20261224_213000.prz
V|chiave=…|esito=1|voto=5|tavolo_chiuso=1
O|obiettivo=antenne_mute|grado=3|chiave=…|quando=…
```

| Riga | Quando | Regola |
|---|---|---|
| `N` | si scrive o si cambia il nome | vale l'ultima; senza nessuna, il libretto è senza nome |
| `S` | ogni volo finito | campi `nome=valore`. Un nome sconosciuto si conserva e si ignora |
| `V` | il tavolo ha cambiato il giudizio | vale l'ultima per quella chiave |
| `O` | un obiettivo preso | serve la data in cui è stato preso. Un obiettivo preso **non si toglie più**, neppure se una versione futura cambia la soglia |

- **La versione è del formato, non del gioco.** Il file non si butta mai a un cambio di versione.
- **Campo assente non è zero.** Una riga vecchia senza `segue_suolo_s` non conta per quell'obiettivo, né a favore né contro.
- **Un guasto costa al più una riga.** Un'ultima riga tronca si salta e lo si dice; il resto resta buono. Se il disco è pieno, il debriefing si apre lo stesso, come già per il
  nastro.
- **Peso**: circa 1,5 kB a sortita [S]. Mille sortite, 1,5 MB.
- **Restano sul computer di chi gioca.** Nessun invio, nessun nome vero richiesto.

**Un libretto per nome** [P]

- **Il nome sta dentro il file, non nel nome del file**: si può usare ogni carattere, e cambiare nome è una riga in più.
- **È facoltativo.** Il primo volo crea `001.txt` senza nome. Quando il nome arriva, le sortite già scritte restano sue.
- **Due libretti con lo stesso nome non esistono**: scriverne uno che c'è già, anche con altre maiuscole, apre quello. Il nome è di 24 caratteri al più, senza `|` né a capo.
- **Quello in uso** è scritto in `opzioni.txt` (`libretto=001`). Deve essere un campo di `Opzioni`, perché `Opzioni::scrivi()` riscrive il file con le sole chiavi che conosce [L]. Se il
  valore manca o il file non c'è, vale il numero più basso.
- **Si cambia solo a terra.** La riga di un volo va nel libretto che era in uso al decollo, e la rettifica del tavolo segue la sua chiave.
- **La chiave è unica fra tutti i libretti**: un volo appartiene a un pilota solo, e la somma «globale» (§3.5) non conta doppio.
- **La guerra resta una sola.** `teatro.txt` non sa di chi vola: due piloti combattono la stessa guerra, un volo a testa. Una guerra per pilota, se servirà, si decide con H4.

### 2.4 Replay e nastri: niente si conta due volte

| Caso | Che cosa succede | Perché |
|---|---|---|
| Rivedere un nastro | non scrive | `ScenaReplay` costruisce una `ScenaMissione` senza cartella, e `fine_volo()` esce a `cartella_replay_.empty()` [L] |
| Prove, istantanee, pilota di prova | non scrive | solo `main.cpp`, col gioco in finestra, chiama `salva_replay_in("replay")` [L] |
| Riprendere il volo da un replay | riga `S` con `ripreso=1`: ore a parte, niente obiettivi | `riprendi()` rimette la cartella [L]: lì si alza il segno. La visione lo chiama «addestramento» (§10.4) |
| Lo stesso volo due volte, anche in due libretti | la seconda riga si scarta | chiave = impronta finale + passi + seme + missione |
| Nastri di prima del libretto | niente, finché non si chiede l'importazione (§2.5) | |

**Il determinismo.** Lo stato del libretto non entra in `VoloProva`, in `Missione`, nella testa del nastro né in `impronta_dati`, che legge 14 cartelle fra cui non c'è `stile` e
non ci sarebbe `obiettivi` [L]. Un punto da non sbagliare: `ScenaMissione::impronta()` mescola il **numero** della fase. Una fase `libretto` va **in fondo** all'elenco
`Fase`, altrimenti sposta tutte le impronte.

### 2.5 L'importazione dei nastri vecchi [P]

Un comando rilegge i `.prz` della cartella, li rigioca senza disegnare e scrive le loro righe con `importato=1` nel libretto in uso. Regole:

- solo nastri **fedeli** fino all'impronta finale; gli altri si elencano e si saltano;
- le regole si giudicano con `RegoleVolo::avviso()` vuoto e non con `standard()`: un nastro vecchio ha spente le regole di compatibilità, che nessuno ha scelto [L];
- un volo ripreso non è segnato, ma si riconosce: stesso seme, stessa missione e primi passi identici a quelli di un altro nastro. Vale il più lungo, l'altro è «ripreso»;
- si lancia una volta, su richiesta: rigiocare tutto può durare molto (non misurato).

### 2.6 Il volo chiuso a metà

Oggi chiudere la finestra perde il volo [L]. Proposta: alla chiusura, se la fase è `volo`, si chiude come `interrotta` e si passa da `fine_volo()`. Nastro e riga si salvano, il
teatro va avanti come con «chiudi il volo» dalla pausa. È la parte di N1 che serve al libretto; camera libera e segnalibri restano fuori.

### 2.7 La telemetria di una sortita vecchia

**Fatto nella 1.15.0 (nodo 121).** Il formato, campo per campo, è nel manuale, volume 2, §E6.3.13.

La traccia non sta nel nastro: per rivederla bisogna rigiocarlo. Ogni volo lascia accanto al `.prz` un file `.tel`, come il `.tav`, coi 18 valori del campione in interi a 16 bit.

- **36 byte al secondo**, 2 per ognuno dei 18 valori, più eventi e tratti dei radar [C]. Il progetto diceva 33, contando un byte per i tre contatori: un formato solo per tutti i campi si legge e si controlla meglio, e la differenza è poca. «Porta aperta» fa 18 kB contro i 389 del nastro.
- **I campioni da soli non bastavano**: servono gli eventi coi loro istanti e, radar per radar, quando ci teneva. Il motore di quest'ultimo ha solo la somma dei secondi; i tratti si ricavano guardandola crescere, passo per passo, senza toccare la simulazione.
- Se il `.tel` manca si rigioca il nastro, ma **solo se chi gioca lo chiede**: costa circa mezzo minuto per otto minuti di volo, circa quattro minuti per tre quarti d'ora. Se manca anche il nastro, resta la riga del libretto.
- Il `.tel` è una copia comoda, mai una fonte: non serve a nessun obiettivo, e rifatto dal nastro è uguale byte per byte.

---

## 3. Le schermate

**Fatto nella 1.14.0 (nodo 120)** per le tre sezioni LIBRETTO, STATISTICHE e OBIETTIVI (§3.1–3.3, §3.5) e per la notifica (§5.5); la telemetria (§3.4) è venuta nella 1.15.0 (nodo 121). Le immagini
qui sotto restano i bozzetti: com'è nel gioco sta nel manuale, volume 1, §15.8–15.9. Dove il gioco si scosta dal progetto lo dice «Com'è nel gioco».

Un quaderno aperto sul tavolo di legno, con tre linguette. Si apre con **`L`** o dalla voce LIBRETTO sulla scheda degli ordini, e con `L` dal debriefing; `L` lo richiude e torna lì, `Esc`
torna indietro d'un passo. `L` in volo è il laser; su quei due fogli prima della 1.14.0 non faceva niente [L].

**Regole comuni** [P]

- 960 × 540, due pagine da 456 × 478, palette della carta, caratteri a 1×. Luce, ombre e retino di `docs/14` §4.
- **Al più due colori nei grafici**, rosso e blu matita: `#c42e28` e `#3250be` su `#eee8d5` passano tutti i controlli, anche per chi non distingue i colori [C]. Penna e verde
  no: non si usano come serie.
- Un asse solo per grafico. Il valore è scritto accanto alla barra, in inchiostro.
- Ogni numero porta a ciò da cui viene: `Invio` su una riga apre le sortite che la compongono.
- Si usa tutto con la sola tastiera. Niente resta nascosto dietro il mouse.
- **Un campo che la riga non dice non è zero**: si scrive «—», e nelle sortite di un numero si legge quante non lo registrano.

### 3.1 Libretto

![Bozzetto del libretto](immagini/obiettivi/libretto.png)

La riga TITOLARE apre l'elenco dei libretti: sceglierne uno, crearne uno, scrivere il nome. Alla prima apertura il nome si chiede, e si può lasciare vuoto.

A sinistra ore di volo per condizione, conti, durata e voto delle ultime venti sortite. A destra il registro: data, missione, durata, esito, voto, negabilità, tempo in traccia.
Segni in riga: `A` regole cambiate, `R` ripreso da un replay, `T` giudicato al tavolo, una stella se quel volo ha dato un obiettivo.

**Com'è nel gioco.** `Invio` su una sortita apre la sua **scheda**: ogni campo della riga, a gruppi, e gli obiettivi che ha dato; se il nastro c'è ancora, `R` lo rivede e alla fine si torna
lì. Le ore «in condizioni diverse» sono quelle che la riga registra: giorno, notte, oltre il confine, sotto i 300 e i 150 m, in traccia. I voli ripresi da un replay hanno due numeri a parte
e non entrano negli altri. Un volo col tavolo luminoso ancora da chiudere sta nel registro senza esito né voto: la verità non si anticipa.

### 3.2 Statistiche

![Bozzetto delle statistiche di armi e avversari](immagini/obiettivi/statistiche.png)

Tre fogli a due pagine, con un filtro (tutte, per gradino di conflitto, addestramento, regole cambiate):

| Foglio | A sinistra | A destra |
|---|---|---|
| **1 Volo e mezzo** | ore, chilometri, quote, velocità, carico, tocchi, prese dal cestello | le macchine del reparto (`StatoTeatro::Macchina`): stato, fatica, consumo della pelle; sortite e ore dalle righe |
| **2 Missioni** | per ogni ordine: voli, esito migliore, voto migliore, negabilità migliore, tempo | la missione scelta: tutte le prove, una colonna per volo |
| **3 Armi e avversari** | per arma: sganciate, a segno, scarto mediano e migliore; cannone; contromisure | per radar: secondi in traccia e il passaggio più vicino senza essere visti; chi ha sparato e com'è finita; che cosa sanno di noi |

**Le macchine non stanno nel libretto**: vengono dal teatro, che è uno solo per tutti i piloti di questo computer. Guardando il libretto di un altro sono le stesse, e il foglio lo dice;
cambiano le ore e le sortite, che vengono dai libretti scelti.

Con più di un libretto c'è un quarto foglio, **PILOTI**: gli stessi numeri uno accanto all'altro.

Le vittorie aeree e i mezzi distrutti **ci sono, ma in fondo e in piccolo**: il titolo della pagina è quanto ci hanno visto. I civili colpiti si scrivono sempre.

### 3.3 Obiettivi

![Bozzetto dell'elenco degli obiettivi](immagini/obiettivi/obiettivi.png)

Categorie a sinistra, spille al centro, scheda a destra con la spilla a 96, la condizione intera, i tre gradi e la sortita in cui è stato preso. Ordine di serie: prima i presi più
di recente e i più vicini. Un nascosto mostra la forma della categoria e «?».

**Com'è nel gioco.** Quattro modi di guardarli (tutti, presi, da prendere, i più vicini). Per uno non ancora preso la scheda dice perché l'ultimo volo valido non è bastato, condizione per
condizione, coi numeri di quel volo. Con TUTTI I LIBRETTI, quanti piloti ce l'hanno.

### 3.4 Telemetria di una sortita

![Bozzetto della telemetria](immagini/obiettivi/telemetria.png)

- **Fasce sovrapposte con lo stesso asse del tempo**: quota sul terreno, velocità, carico, strisce «in traccia». Un cursore le attraversa tutte e i numeri si leggono a destra.
- **`C` confronta** con un'altra sortita, in blu, allineata al decollo. Con due voli della stessa missione è la vera analisi dei voli.
- Altri fogli: assetto, motori, esposizione radar per radar.
- **`R`** porta il replay a quell'istante; **`E`** scrive un `.csv` accanto al nastro.
- La pagina TELEMETRIA del debriefing resta. Lo stesso disegno serve a entrambe, col volo appena finito al posto del file.

**Com'è nel gioco** (1.15.0, nodo 121; il disegno qui sopra è il bozzetto, coi numeri inventati):

- **Cinque fogli**: VOLO, ASSETTO, MOTORI, ESPOSIZIONE e ROTTA, la carta con la traccia volata, che nel progetto non c'era.
- **I grafici passano sopra la piega**, come nel bozzetto, ma su una strisciata di carta sola stesa sulle due pagine. Su una pagina sola il tempo avrebbe avuto metà dei punti.
- **L'allineamento si sceglie**: decollo, confine, primo sgancio, prima traccia, ritorno a terra. Solo fra i momenti che hanno tutte e due.
- **La seconda sortita è blu e tratteggiata**: il solo colore non basta a chi non lo distingue.
- **Una linguetta in più ha spostato due tasti**: il filtro è il `5` e l'ambito il `6`; erano `4` e `5`.
- **`C` è il carrello, `R` riparte, `E` chiude il volo**: a terra, nel quaderno, erano liberi [L].
- La sortita ancora al tavolo luminoso non ha telemetria finché il rapporto non è consegnato: il progetto non lo diceva.

### 3.5 Personali e globali

La visione (§10.3) chiede statistiche «personali e globali». Deciso dall'utente (30/12/2026): **personali** quelle di un libretto, **globali** la somma di tutti i libretti di questo computer. Niente
rete.

---

## 4. Il catalogo degli obiettivi

### 4.1 Le regole [P]

1. **Si premia come si vola**: non essere visti, non lasciare prove, portare a casa l'informazione, l'aereo e le armi. Mai un conto di aerei abbattuti, mezzi distrutti o morti.
2. **Valida** è una sortita di missione o veloce, con `regole_std` = sì e `ripreso` = no. **Riuscita** è una sortita valida con `esito` = riuscita, `aereo_perso` = no e `guerra` = no.
   Dove la condizione non dice altro, serve una sortita valida. Le missioni dell'editor danno ore e righe ma nessun obiettivo, tranne «Carta bianca»: con un ordine scritto da sé
   si prenderebbe tutto in un pomeriggio.
   *Corretto dal nodo 118*: una riuscita vuole anche `lampada` = no. Chi si ferma alla lampada rossa in testata pista obbedisce, e per il gioco la missione è riuscita: senza questa
   condizione serie intere («Mano ferma», «Nessuno chiede», «Contro i migliori») si prendevano senza staccare le ruote.
3. **Escalation e aereo perso cancellano**: quel volo non dà obiettivi. Unica eccezione, «A piedi». Escalation è `guerra` = sì, oppure uno scoppio fuori dalla zona o un sito protetto
   colpito in guerra limitata, dove è la guerra che si allarga (nodo 118); in guerra convenzionale quelle cose pesano sul voto.
4. **Le regole cambiate dalle opzioni** registrano ore e sortita ma non danno obiettivi, come già danno coefficiente 0 al voto [L].
5. **Le serie** hanno tre gradi: bronzo, argento, oro. Non si chiamano classi, per non confonderle con le classi di pilota di H4, e non portano nomi di decorazioni vere.
6. **I nascosti** sono quelli che rovinerebbero una sorpresa. Della categoria si vede il numero.
7. **Ogni obiettivo ha il suo testimone**: una prova automatica con dei fatti che lo fanno scattare e altri, vicini, che non bastano.
8. **Un campo assente non soddisfa niente**, nemmeno `= 0` (nodo 118): un volo senza una difesa davanti non è un volo «mai in traccia».

### 4.2 I campi

Tipo **A**: l'accessore c'è, si legge alla fine. **T**: si calcola da `Missione::telemetria()`. **O**: l'istante c'è, lo somma `ContaVolo`. **G**: serve un accessore o un diario nuovo.
**L**: si calcola dalle righe del libretto.

| Campo | Che cos'è | Da dove | Tipo |
|---|---|---|---|
| `genere` | missione, veloce, editor, esercizio, volo libero | `addestramento()`, `Esercizio::libero()`, nome del file | A |
| `missione` | il nome del file | `Intestazione::missione` | A |
| `gradino` | gradino di conflitto | `gradino_del_volo()` | A |
| `avversario` | qualità della NATO | `qualita_nato()` | A |
| `regole_std` | nessuna regola cambiata | `RegoleVolo::standard()` | A |
| `ripreso` | volo ripreso da un replay | lo segna `ScenaReplay::riprendi()` | G |
| `esito` | riuscita, parziale, fallita | `Missione::esito()` | A |
| `fine` | rientro, interrotta, … | `Missione::fine()` | A |
| `voto` | 1–5 | `Missione::voto()` | A |
| `negabilita` | piena … crisi | `Missione::negabilita()` | A |
| `guerra` | la crisi è precipitata | `Missione::guerra_scatenata()` | A |
| `aereo_perso` | abbattuto, schiantato, in acqua o lasciato col sedile | `Missione::aereo_perso()` | A |
| `ricerca` | che fine ha fatto il pilota | `esito_ricerca()` | A |
| `indizi_nato` | prove in mano all'occidente | `VoloProva::prove()`, righe non del Patto | A |
| `visti` | no, sospettati, tracciati, … | `visti_del_volo()` | A |
| `civili` | edifici civili colpiti | `civili_colpiti()` | A |
| `protetti` | siti protetti colpiti | `siti_protetti_colpiti()` | A |
| `non_assegnati` | bersagli fuori ordine | `FattiVolo::non_assegnati` | A |
| `scoppi_fuori` | scoppi fuori dalla zona | `FattiVolo::scoppi_fuori_zona` | A |
| `durata_s` | quanto è durato il volo | `Missione::tempo()` | A |
| `km` | strada percorsa | posizioni | T |
| `g_max` | carico massimo | `nz` | T |
| `g_min` | carico minimo | `nz` | T |
| `alto_s` | secondi sopra 7000 m | `z` | T |
| `basso_fila_s` | il tratto più lungo di fila sotto 150 m sul suolo, in aria | `z`, `suolo` | T |
| `oltre_s` | secondi a ovest del confine | posizioni e `a_est_del_confine()` | T |
| `ombra_bassa_s` | secondi oltre il confine, sotto 150 m, senza tracce | `suolo`, `tracce` | T |
| `traccia_s` | secondi con almeno un radar in traccia | `tracce` | T |
| `ultima_traccia_t` | l'ultimo di quei secondi | `tracce` | T |
| `illuminato_s` | secondi sotto un illuminatore | `illuminato` | T |
| `emesso_oltre_s` | secondi di emissione oltre il confine | `emette()` | O |
| `baie_s` | secondi a baie aperte | `baie_aperte()` | O |
| `laser_s` | secondi di laser | `laser_acceso()` | O |
| `notte_s` | secondi di notte | `di_notte()` | O |
| `buio_s` | secondi sotto 0,01 lux | `lux()` | O |
| `cella_s` | secondi dentro una cella temporalesca | `meteo()`, `cella_a()` | O |
| `segue_suolo_s` | secondi di SAU sul suolo | `segue_suolo()` | O |
| `uno_spento_s` | in volo con un motore solo | `motore_acceso()` | O |
| `spenti_s` | in volo coi due motori spenti | `motore_acceso()` | O |
| `mai_visto_m` | la distanza minima da un radar occidentale acceso che in tutto il volo non ha mai aperto una traccia | `difesa()`, `Radar::acceso()`, `Radar::traccia()` | O |
| `awacs_vicino_m` | la distanza minima da un E-3 in orbita | `awacs()` | O |
| `awacs_traccia_s` | secondi in traccia a un E-3 | `awacs_in_traccia()` | O |
| `scia_s` | secondi con la scia | `scia_s()` | A |
| `sconosciuto_s` | secondi di traccia ignota nel centro di controllo | `quadro_sconosciuto_s_` | G |
| `battute_nascoste` | battute con l'eco sotto un'altra | `battute_nascoste_` | G |
| `eclissi_s` | secondi di volo durante l'eclissi | `eclissi_` | G |
| `regime` | il tempo che fa | `meteo()`, `StatoMeteo::regime` | A |
| `nebbia` | nebbia nel teatro al rientro | `StatoMeteo::nebbia` | A |
| `contatto_ms` | velocità verticale al tocco | `contatto_ms()` | A |
| `contatto_m` | metri dopo la soglia; 0 senza la guida accesa | `contatto_m()` | A |
| `fermo` | Sosna, pista amica, altrove | `fermo()` | A |
| `pancia` | atterraggio sulla pancia, −1 se no | `pancia_classe()` | A |
| `gomme` | gomme a terra | `gomma_a_terra()` | A |
| `danni` | danni presi | `VoloProva::danni()` | A |
| `carburante_kg` | al rientro | `carburante_finale()` | A |
| `torre` | la torre ha visto il saluto | `torre_ha_visto()` | A |
| `punti_tutti` | tutti i punti della rotta passati | `passaggi()`, `rotta()` | A |
| `scarto_rotta_s` | lo scarto peggiore dai tempi previsti | `passaggi()`, `tempo_s` | A |
| `scarto_punto_s` | lo scarto migliore | `passaggi()`, `tempo_s` | A |
| `scarto_b_s` | lo scarto sul punto B | `passaggi()`, `tempo_s` | A |
| `fix` | correzioni della posizione | `fix_fatti()` | A |
| `primari` | primari distrutti | `primari_distrutti()` | A |
| `primari_tot` | primari dell'ordine | `primari_totali()` | A |
| `lasciate` | armi sganciate | `armi_lasciate()` | A |
| `imbarcate` | armi nelle baie al decollo | `carico_montato()` | A |
| `scarto_min_m` | l'impatto più vicino al primario | `scarti_impatti()` | A |
| `armi_a_segno` | i tipi d'arma andati a segno | un diario accanto a `impatti()`, fuori dall'impronta | G |
| `lanci_aria` | missili aria-aria lanciati | `rapporto_aria()` | A |
| `colpi` | proiettili sparati | `rapporto_cannone()`, `colpi` | A |
| `raffiche` | raffiche sparate | `rapporto_cannone()`, `raffiche` | A |
| `mezzi_cannone` | mezzi fermati col cannone | `mezzi_fuori_uso` | A |
| `raffiche_notate` | raffiche viste o sentite da terra | `raffiche_viste`, `raffiche_sentite` | A |
| `sedotti` | missili che hanno seguito un bengala | `rapporto_cm()`, `sedotti` | A |
| `agganci_rotti` | agganci rotti dal disturbatore | `rapporto_cm()`, `agganci_rotti` | A |
| `fuoco_subito` | quante volte ci hanno sparato | `fuoco_avversario()` | A |
| `ric_parte` | parte del valore pieno | `GiudizioRicognizione::parte` | A |
| `eei_coperti` | EEI con valore sopra zero | `RigaEei::valore` | A |
| `eei_tot` | EEI chiesti | `GiudizioRicognizione::righe` | A |
| `eei_smentiti` | EEI che correggono il fascicolo | `RigaEei::nuovo` | A |
| `esche_dette` | esche viste e dette esca | `RigaEei::esche_dette` | A |
| `tavolo_chiuso` | rapporto consegnato | `LavoroTavolo::chiuso` | A |
| `tavolo_solo` | senza chiamare l'interprete | `LavoroTavolo::interprete` | A |
| `dich_piene` | dichiarazioni giuste con tutti i criteri | `dichiarazioni()`, `criteri_n`, `criteri_tutti` | A |
| `dich_non_lui` | «non è lui», giusta | `Dichiarazione::non_e_lui` | A |
| `dich_lontana_m` | la più lontana delle piene | `DichiarazioneFasc::distanza_m` | A |
| `fkp_identificati` | fotogrammi che lasciano identificare | `fotogrammi_fkp()`, `LetturaFkp::identificato` | A |
| `pellicola` | fotogrammi rimasti | `pellicola_fkp()` | A |
| `strisce_buone` | strisce senza difetti | `StrisciaRakurs::buona()` | A |
| `ellissi_buone` | radar dentro un'ellisse di 10 km o meno | `analisi_elint()`, `AnalisiElint::dentro()` | A |
| `tentativi` | tentativi al cestello | `Cestello::tentativi()` | A |
| `prese` | agganci senza l'aiuto | `Cestello::storia()` | A |
| `kg_presi` | carburante ricevuto | `rifornimento_kg()` | A |
| `frasi_rif` | frasi dette alla cisterna | `frasi_rifornimento()` | A |
| `osservatori` | voli dei corridoi a portata di vista, a decollo e atterraggio | `copertura()`, `FattoCopertura::osservatori` | A |
| `accanto` | echi, emissioni e testimoni che ci mettono vicino all'incidente | `accanto()` | A |
| `scorta_notata` | entrati nella cella radar del volo seguito, o presi per una minaccia | `scorta()`, `t_cella`, `t_minaccia` | A |
| `ordini_eseguiti` | ordini autentici eseguiti | `fatti_ordini()`, `Condotta::eseguito` | A |
| `annullata` | missione annullata e obbedita | `Giudizio::annullata_obbedita` | A |
| `attesa_tenuta` | attesa ordinata e tenuta | `OrdineVolo::Forma::attesa` | A |
| `falso_ignorato` | richiamo falso ricevuto e non eseguito | `FattoOrdine::autentico` | A |
| `lampada` | fermati a terra dalla lampada della torre | `FattoOrdine::in_pista` | A |
| `risposta_s` | la risposta più pronta a un ordine | `risposta_dopo_s` | A |
| `osservati_tipo` | aerei riconosciuti a vista per tipo | `osservati()`, `livello` ≥ 2 | A |
| `intercettato` | un caccia si è affiancato | `verbale_segnali()` | A |
| `saluti` | dondolii a un aereo del Patto | `serie1_date()`, `genere` 2 | A |
| `es_n` | numero dell'esercizio | `DatiMissione::ordine` | A |
| `es_voto` | voto dell'esercizio | `Esercizio::voto()` | A |
| `es_fasi_5` | tutte le fasi con 5 | `Esercizio::risultati()` | A |
| `storia` | righe precedenti dello stesso libretto | il file del libretto in uso | L |

### 4.3 Il catalogo

**●** l'icona è già disegnata. Le condizioni valgono sul singolo volo; «in tutto» somma i voli del libretto.

**Dalla 1.10.0 il catalogo è in `data/obiettivi/`**, un file per categoria, e vale quello: le tabelle qui sotto sono allineate a quei file. **◆** segna le condizioni che il nodo 118 ha corretto,
perché con i campi veri del libretto erano impossibili o si prendevano senza cercarle; il perché sta nel commento del file e in §4.5.

#### Ombra — cerchio, smalto nero

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `antenne_mute` Antenne mute | riuscite con `oltre_s` ≥ 300 e `emesso_oltre_s` = 0 | 1 | 5 | 12 | parabola con la croce rossa |
| ● `sotto_il_crinale` Sotto il crinale | `ombra_bassa_s` in tutto, minuti | 10 | 45 | 120 | l'aereo dietro il monte, il fascio sopra |
| `mai_in_traccia` Mai in traccia | riuscite con `oltre_s` ≥ 300 e `traccia_s` = 0 | 1 | 5 | 15 | schermo PPI vuoto con una gomma da cancellare |
| `a_un_passo` A un passo | ◆ riuscita con `illuminato_s` = 0 e `mai_visto_m` entro, km | 30 | 15 | 8 | metro a nastro teso verso un'antenna |
| `porte_chiuse` Porte chiuse | ◆ riuscite con `lasciate` ≥ 2 e `baie_s` ≤ 5: tutto in una sola apertura | 1 | 5 | 12 | portelli di baia e un cronometro |

| Singolo | Condizione | Icona |
|---|---|---|
| ● `mai_stato_qui` Mai stato qui | riuscita in guerra fredda con `oltre_s` ≥ 300, `visti` = no e `negabilita` = piena | schermo radar senza il punto |
| `perduto_di_vista` Perduto di vista | riuscita con `traccia_s` ≥ 60 e nessuna traccia negli ultimi 10 minuti (`ultima_traccia_t`) | matita che si interrompe su una carta |
| `sotto_la_cupola` Sotto la cupola | ◆ riuscita con `awacs_vicino_m` ≤ 150 km e `awacs_traccia_s` ≤ 300 | il disco dell'E-3 visto da sotto |
| `cielo_pulito` Cielo pulito | ◆ `alto_s` ≥ 600, `quota_max_m` ≥ 8500 e `scia_s` = 0 | cielo blu con una scia tratteggiata |
| `traccia_ignota` Traccia ignota (nascosto) | ◆ riuscita con `sconosciuto_s` ≥ 300 e `negabilita` piena o con dubbi | bollino col «?» su un quadro di plexiglas |
| `altra_eco` Sotto un'altra eco (nascosto) | ◆ riuscita con `battute_nascoste` ≥ 10 | due echi sovrapposti |

#### Negabilità — scudo, smalto piombo

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `nessuno_chiede` Nessuno chiede | riuscite in guerra fredda o crisi con `negabilita` = piena | 1 | 5 | 15 | faldone sigillato in ceralacca |
| `mani_pulite` Mani pulite | riuscite con `lasciate` ≥ 1, `civili` = 0, `protetti` = 0 e `non_assegnati` = 0 | 5 | 15 | 40 | guanti di volo piegati |
| `dito_fuori` Dito fuori dal grilletto | riuscite con `fuoco_subito` ≥ 1, `lanci_aria` = 0 e `raffiche` = 0 | 1 | 5 | 12 | cloche con la sicura abbassata |

| Singolo | Condizione | Icona |
|---|---|---|
| ● `prima_pagina` Niente in prima pagina | riuscita in guerra fredda con `indizi_nato` ≥ 1 e `negabilita` = piena | giornale con la foto vuota |
| `nessuna_spiegazione` Nessuna spiegazione | riuscita di `non_essere_la_spiegazione` con `accanto` = 0 | timbro «causa ignota» |
| `nessuno_alla_porta` Nessuno alla porta | riuscita di `scorta_che_non_ce` con `scorta_notata` = no | due sagome, una tratteggiata |
| `settimana_tranquilla` Settimana tranquilla | ◆ sette missioni valide di fila con `negabilita` = piena e `fine` = rientro (`storia`) | calendario con sette segni |
| `senza_pubblico` Senza pubblico (nascosto) | ◆ riuscita in guerra fredda con `osservatori` = 0 a decollo e atterraggio, `traccia_s` = 0 e `fermo` = Sosna | binocolo coi tappi |

#### Ricognizione — quadrato stondato, smalto turchese

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `interprete` L'interprete | riuscite con `tavolo_chiuso` e `tavolo_solo` | 1 | 5 | 12 | lente sulla pellicola |
| ● `gomma_e_aria` Gomma e aria | `esche_dette` in tutto | 1 | 4 | 9 | lanciatore gonfiabile con la toppa |
| `detto_in_volo` Detto in volo | `dich_piene` in tutto | 1 | 5 | 15 | microfono e scheda dei criteri |
| `strisce_buone` Strisce buone | ◆ `strisce_buone` in tutto, in secondi di ripresa (due pezzi al secondo) | 10 | 45 | 120 | striscia panoramica srotolata |
| `orecchio_fino` Orecchio fino | `ellissi_buone` in tutto | 1 | 6 | 15 | cuffia ed ellisse sulla carta |
| `primo_piano` Primo piano | `fkp_identificati` in tutto | 5 | 25 | 75 | fotogramma cerchiato in rosso |

| Singolo | Condizione | Icona |
|---|---|---|
| ● `cinque_su_cinque` Cinque su cinque | `eei_tot` ≥ 5 e `eei_coperti` = `eei_tot` | lista spuntata |
| ● `fascicolo_smentito` Fascicolo smentito | riuscita con `eei_smentiti` ≥ 1 | cartella con la riga cancellata |
| `valore_pieno` Valore pieno | `ric_parte` ≥ 0,9 | busta con cinque bolli |
| `non_e_lui` Non è lui | `dich_non_lui` ≥ 1 | sagoma barrata |
| `ultimo_fotogramma` L'ultimo fotogramma (nascosto) | ◆ riuscita con `pellicola` = 0 e `fkp_identificati` ≥ 10 | coda di pellicola |
| `da_lontano` Da lontano (nascosto) | `dich_lontana_m` ≥ 12 km | cannocchiale |

#### Volo — tondo con le alette, smalto azzurro

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `passo_lieve` Passo lieve | tocchi con `contatto_ms` ≤ 1,0 e `fermo` su Sosna o pista amica | 5 | 15 | 30 | il carrello che tocca |
| ● `raso_terra` Raso terra | `basso_fila_s` in un volo solo, minuti | 3 | 8 | 15 | radioaltimetro in fondo scala |
| `mano_ferma` Mano ferma | riuscite con `g_max` ≤ 3 e `g_min` ≥ 0 | 1 | 5 | 15 | tazza piena sul cruscotto |
| `filo_del_suolo` Il filo del suolo | `segue_suolo_s` in tutto, minuti | 10 | 45 | 120 | profilo del terreno con la rotta parallela |

| Singolo | Condizione | Icona |
|---|---|---|
| `sul_numero` Sul numero | `contatto_m` fra 250 e 350, `fermo` = Sosna | soglia della pista |
| `un_motore` Zoppo ma a casa | `uno_spento_s` ≥ 120 e `fermo` = Sosna | due ugelli, uno freddo |
| `aliante` Aliante | `spenti_s` ≥ 30 e `fermo` su Sosna o pista amica | l'aereo con le ali di un aliante |
| ● `buonasera_torre` Buonasera, torre (nascosto) | `torre` = sì | l'aereo inclinato davanti alla torre |
| `sette_g` Sette (nascosto) | `g_max` ≥ 6,9 e `fermo` = Sosna | accelerometro a fondo scala |
| `sulla_pancia` Sulla pancia (nascosto) | `pancia` 0 o 1 e `fermo` = Sosna | aereo sulla schiuma |

#### Rotta — rombo, smalto verde

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `al_minuto` Al minuto | riuscite con `punti_tutti` e `scarto_rotta_s` ≤ 30 | 1 | 5 | 12 | orologio di bordo |
| ● `il_fix` Il punto giusto | `fix` in tutto | 3 | 15 | 40 | rosa dei venti |
| `carta_consumata` Carta consumata | `km` in tutto | 1000 | 5000 | 20 000 | carta piegata e riparata col nastro |

| Singolo | Condizione | Icona |
|---|---|---|
| `sull_attimo` Sull'attimo | riuscita con `scarto_b_s` ≤ 5 | lancetta sul rosso |
| `stima_cieca` Stima cieca | ◆ riuscita tutta di notte con `oltre_s` ≥ 300, `punti_tutti`, `fix` = 0 ed `emesso_oltre_s` = 0 | regolo e matita al buio |
| `dentro_le_righe` Dentro le righe | riuscita di `zona_stretta` con `lasciate` ≥ 1 e `scoppi_fuori` = 0 | zona tratteggiata sulla carta |
| `spaccato` Spaccato (nascosto) | `scarto_punto_s` < 0,5 | cronometro fermo sullo zero |

#### Armi — esagono, smalto lavagna

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `uno_basta` Uno basta | ◆ riuscite in guerra limitata o convenzionale con `primari` = `primari_tot`, `lasciate` fra 1 e `primari_tot`, `colpi` = 0 | 1 | 5 | 12 | una bomba sul punto laser |
| ● `tutto_a_casa` Tutto a casa | ◆ riuscite con `lasciate` ≥ 1, minore di `imbarcate`, e `fine` = rientro | 1 | 5 | 15 | arma col nastro rosso e il lucchetto |
| `nel_punto` Nel punto | ◆ riuscita con `armi_a_segno` tutte bombe non guidate, `lasciate` ≥ 1, `colpi` = 0 e `scarto_min_m` entro, m | 30 | 15 | 5 | compasso sul bersaglio |
| `ogni_chiave` Ogni chiave | tipi diversi in `armi_a_segno`, in tutto | 3 | 6 | 10 | mazzo di chiavi d'armeria |
| `fumo_e_stelle` Fumo e stelle | `sedotti` in tutto | 1 | 4 | 10 | bengala che attira un missile |

| Singolo | Condizione | Icona |
|---|---|---|
| `due_con_uno` Due con uno | ◆ riuscita in guerra limitata o convenzionale con `primari` maggiore di `lasciate`, `lasciate` ≥ 1 e `colpi` = 0 | un cratere, due sagome |
| `raffica_corta` Raffica corta | riuscita con `mezzi_cannone` ≥ 1 e `colpi` ≤ 30 | bossolo fumante |
| `lampo` Un lampo di laser | ◆ riuscita in guerra limitata o convenzionale con `primari` = `primari_tot`, `lasciate` ≥ 1 e `laser_s` fra 1 e 15 | punto rosso |
| `rumore_bianco` Rumore bianco | `agganci_rotti` ≥ 3 e `danni` = 0 | schermo pieno di neve |
| `sordina` Sordina (nascosto) | riuscita con `raffiche` ≥ 1 e `raffiche_notate` = 0 | canna con un panno |

#### Casa — ottagono, smalto miele

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `di_nuovo_a_casa` Di nuovo a casa | sortite con `fermo` = Sosna | 5 | 25 | 100 | il ricovero illuminato |
| ● `aggancio_pulito` Aggancio pulito | ◆ `prese` in tutto, esercizi compresi | 1 | 10 | 30 | la sonda nel cestello |
| `pieno_in_volo` Il pieno in volo | ◆ `kg_presi` in tutto, esercizi compresi | 5000 | 20 000 | 60 000 | pistola da rifornimento |
| `come_nuovo` Come nuovo | riuscite con `danni` = 0 e `fermo` = Sosna | 5 | 20 | 60 | chiave inglese appesa |

| Singolo | Condizione | Icona |
|---|---|---|
| ● `te_del_ritorno` Il tè del ritorno | riuscita tutta di notte (`notte_s` = `durata_s`), di almeno 45 minuti, con `traccia_s` = 0 e `fermo` = Sosna | bicchiere da tè nel portabicchiere |
| `al_primo_colpo` Al primo colpo | ◆ `tentativi` = 1 e `prese` = 1, anche in un esercizio | cestello col fiocco |
| `muto_al_tubo` Muto al tubo | ◆ `kg_presi` ≥ 1000 e `frasi_rif` = 0, anche in un esercizio | le luci dell'UPAZ e un microfono spento |
| `pista_non_sua` Ospiti | riuscita con `fermo` = pista amica | scaletta di un altro reggimento |
| `gocce` Gocce (nascosto) | `carburante_kg` ≤ 150 e `fermo` = Sosna | indicatore a zero |
| `a_piedi` A piedi (nascosto) | `ricerca` = recuperato o passato; vale anche con l'aereo perso | stivali infangati |
| `gomma_a_terra` Gomma a terra (nascosto) | `gomme` ≥ 1 e `fermo` = Sosna | pneumatico sgonfio |

#### Addestramento — stendardo, smalto blu

Qui la sortita è un esercizio, con `regole_std` = sì.

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `lavagna` Alla lavagna | `es_n` diversi con `es_voto` ≥ 3 | 3 | 10 | 18 | il circuito col gesso |
| ● `cinque_in_pagella` Cinque in pagella | `es_n` diversi con `es_voto` = 5 | 3 | 9 | 18 | il 5 rosso sul quaderno |
| `ore_di_scuola` Ore di scuola | `durata_s` in tutto fra esercizi e volo libero, ore | 2 | 8 | 20 | campanella |

| Singolo | Condizione | Icona |
|---|---|---|
| `senza_sbavature` Senza sbavature | `es_fasi_5` = sì, in un esercizio di almeno tre fasi | foglio senza cancellature |
| `ripetente` Ripetente | 5 in un esercizio dove si era preso 2 (`storia`) | un 2 corretto in 5 |
| `tre_scepka` Tutte le Scepka | `es_voto` ≥ 4 negli esercizi 16, 17 e 18 | tre anelli agganciati |
| `da_capo` Da capo (nascosto) | lo stesso `es_n` dieci volte (`storia`) | gesso consumato |

#### Ordini — rettangolo ad angoli tagliati, smalto avorio

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `ricevuto_eseguo` Ricevuto, eseguo | `ordini_eseguiti` in tutto | 1 | 5 | 12 | la lampada della torre |
| `pronta_risposta` Pronta risposta | `risposta_s` a un ordine autentico entro, s | 30 | 15 | 8 | tasto della radio premuto |

| Singolo | Condizione | Icona |
|---|---|---|
| `annullata` Annullata | ◆ `annullata` = sì, con `lasciate` = 0; non in `ospite_a_nohra` e `non_essere_la_spiegazione`, dove il richiamo arriva sempre | ordine barrato e firmato |
| `attesa` Aspettare | riuscita con `attesa_tenuta` = sì | il cerchio d'attesa sulla carta |
| ● `voce_sbagliata` La voce sbagliata (nascosto) | riuscita con `falso_ignorato` = sì | cuffie e punto di domanda |
| `luce_rossa` Luce rossa (nascosto) | `lampada` = sì, senza staccare | lampada rossa |

#### Mondo — bordo smerlato, smalto notte

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `luna_nuova` Luna nuova | `buio_s` in tutto, ore | 1 | 5 | 15 | luna nera sul crinale |
| `ogni_cielo` Ogni cielo | `regime` diversi con una riuscita, in tutto | 2 | 4 | 6 | barometro |
| `occhio_allenato` Occhio allenato | `osservati_tipo` in tutto | 10 | 40 | 100 | tavola delle sagome |

| Singolo | Condizione | Icona |
|---|---|---|
| ● `fra_i_temporali` Fra i temporali | riuscita con `regime` = `fronte_freddo` e `cella_s` = 0 | nuvola e fulmine |
| `nella_nebbia` Nella nebbia | `nebbia` = sì e `fermo` = Sosna | luci di pista sfocate |
| `dal_buio` Dal buio al giorno | ◆ riuscita con almeno un minuto di notte e almeno uno di giorno: a cavallo dell'alba o del tramonto | il Sole sul bordo dell'ala |
| `luna_rossa` Luna rossa (nascosto) | `eclissi_s` ≥ 60, anche fermi a terra | luna di rame |
| `in_ala` In ala (nascosto) | `intercettato` = sì, `fuoco_subito` = 0, `fermo` = Sosna | due sagome affiancate |
| `un_saluto` Un saluto (nascosto) | `saluti` ≥ 1 | ala che dondola |

#### Reparto — bordo raggiato, smalto rosso

| Serie | Condizione | Bronzo | Argento | Oro | Icona |
|---|---|---|---|---|---|
| ● `ore_di_volo` Ore di volo | `durata_s` delle missioni in tutto, ore | 10 | 50 | 200 | berretto dell'aviazione |
| ● `libretto_pieno` Libretto pieno | ◆ sortite valide con `fine` = rientro (`storia`) | 10 | 50 | 150 | il libretto |
| `tutti_gli_ordini` Tutti gli ordini | `missione` diverse riuscite, fra le 15 del gioco | 5 | 10 | 15 | pila di fogli timbrati |
| `contro_i_migliori` Contro i migliori | riuscite con `avversario` esperto o scelto | 1 | 5 | 15 | due elmetti a confronto |

| Singolo | Condizione | Icona |
|---|---|---|
| `quattro_gradini` Quattro gradini | una riuscita in ogni `gradino` (`storia`) | scala di quattro pioli |
| `cinque_di_fila` Cinque di fila | cinque missioni valide di fila con `voto` = 5 (`storia`) | cinque stelline in riga |
| `carta_bianca` Carta bianca | `genere` = editor, con `esito` = riuscita, `regole_std` = sì e `aereo_perso` = no | matita su foglio vuoto |
| `ordini_volanti` Ordini volanti | tre riuscite con `genere` = veloce | telescrivente |
| `porta_aperta` Porta aperta (nascosto) | riuscita di `porta_aperta` con `voto` = 5 | una porta socchiusa |

### 4.4 Il conto [C]

| Categoria | Serie | Singoli | di cui nascosti | Obiettivi |
|---|---|---|---|---|
| Ombra | 5 | 6 | 2 | 21 |
| Negabilità | 3 | 5 | 1 | 14 |
| Ricognizione | 6 | 6 | 2 | 24 |
| Volo | 4 | 6 | 3 | 18 |
| Rotta | 3 | 4 | 1 | 13 |
| Armi | 5 | 5 | 1 | 20 |
| Casa | 4 | 7 | 3 | 19 |
| Addestramento | 3 | 4 | 1 | 13 |
| Ordini | 2 | 4 | 2 | 10 |
| Mondo | 3 | 6 | 3 | 15 |
| Reparto | 4 | 5 | 1 | 17 |
| **Totale** | **42** | **58** | **20** | **184** |

Aether ne ha 964 in serie più 18 imprese, tutti da contatori che salgono [L]. Qui sono meno perché quasi tutti chiedono **come** si è volato. Il catalogo cresce coi sistemi: guasti,
traffico, lotti del mondo popolato e carriera porteranno i loro.

### 4.5 Che cosa ha corretto il nodo 118, e perché

Le condizioni del catalogo erano scritte prima che il libretto esistesse. Il nodo 118 le ha confrontate col codice che riempie ogni campo, coi fatti raccolti rigiocando i 100 nastri di
riferimento e con alcune prove apposta. Ha toccato solo quelle **impossibili** o **regalate**.

| Obiettivo | Prima | Dopo | Perché |
|---|---|---|---|
| tutte le «riuscite» | `esito` = riuscita | + `lampada` = no | fermarsi alla lampada rossa in testata pista è una riuscita senza volo |
| `a_un_passo` | `mai_visto_m` | + `illuminato_s` = 0 | in una batteria illuminata da un HPI, l'altro non apre mai una traccia: 317 m nel nastro della Rhön, con la batteria addosso |
| `porte_chiuse` | record 30/20/12 s di baie | riuscite 1/5/12 con almeno due armi in 5 s | i portelli si aprono e si chiudono da soli, 3–4 s a sgancio: 12 s erano regalati |
| `sotto_la_cupola` | nessun secondo in traccia | al più 300 s | girando sempre sotto l'orizzonte dell'E-3 il minimo misurato è 220 s; entrando nella RFG 439–543 |
| `cielo_pulito` | sopra 7000 m | + almeno 8500 m | la scia nasce fra 8100 e 9800 m secondo il tempo e la stagione: a 7100 non c'è mai |
| `traccia_ignota` | negabilità piena | piena o con dubbi | dopo 60 s la traccia ignota è essa stessa una prova, e la negabilità non può più essere piena |
| `altra_eco` | 3 battute | 10 | 4 battute si fanno senza cercarle in due missioni; 11 cercandole lungo l'aerovia |
| `settimana_tranquilla`, `libretto_pieno` | volo valido | + `fine` = rientro | decollo e «chiudi il volo» bastavano |
| `senza_pubblico` | `osservatori` = 0 | + nessuna traccia, fermi alla Sosna | il volo civile più vicino passa a 37,9 km e l'occhio arriva a 30: `osservatori` è sempre 0 |
| `stima_cieca` | di notte | + 300 s oltre il confine | un campo «oltre il confine» vale 0 anche per chi non ci va |
| `uno_basta`, `due_con_uno`, `lampo` | in ogni situazione | guerra limitata o convenzionale | nei fogli coi compiti i «primari» sono i tratti della rotta |
| `tutto_a_casa` | `lasciate` < `imbarcate` | + `lasciate` ≥ 1 | valeva per ogni missione senza bombe |
| `nel_punto` | 3/1,5/0,7 m con ogni arma | 30/15/5 m, solo bombe non guidate, senza cannone | una KAB col punto agganciato segna 0,000 m; con le bombe libere si sono misurati 40 e 10 m |
| `strisce_buone` | 3/15/40 strisce | 10/45/120 secondi | il campo conta un pezzo ogni mezzo secondo e per sensore: 40 erano 20 secondi, e un nastro ne ha 165. Una passata con AUTO dà 3 secondi, e le soglie sono le stesse 3, 15 e 40 passate |
| `ultimo_fotogramma` | `pellicola` = 0 | + `fkp_identificati` ≥ 10 | di serie il ФКП scatta da sé con la torretta fuori: in un quarto d'ora la pellicola finisce senza che nessuno la usi |
| i quattro del rifornimento | sortite valide | anche esercizi | la cisterna c'è solo negli esercizi 16, 17 e 18 |
| `annullata` | ogni missione | tranne due | lì il richiamo autentico arriva a ogni volo |
| `dal_buio` | `notte_s` < `durata_s` | almeno 60 s di notte e 60 di giorno | era vero per ogni volo di giorno. La riga non ha l'ora del decollo: alba e tramonto valgono uguale |
| `dito_fuori` | `fuoco_subito` ≥ 1 o `illuminato_s` ≥ 10 | solo `fuoco_subito` ≥ 1 | in guerra si è illuminati in 79 voli su 100: bastava non avere missili aria-aria (deciso dall'utente, 24/12/2026) |

**`voce_sbagliata`** resta com'è, ed è quasi irraggiungibile: il primo richiamo falso del calendario arriva a +55 giorni di guerra, circa 290 sortite. L'utente ha deciso di anticipare i richiami
falsi in una versione dopo (24/12/2026): cambia il mondo, quindi dietro una regola di `RegoleVolo` spenta per i nastri di prima.

Restano come proposte, perché rari o facili ma non impossibili né regalati: `prima_pagina`, `spaccato`, `muto_al_tubo`. `pista_non_sua` si può prendere solo in una ricognizione: nelle altre missioni fermarsi altrove non è una riuscita.

---

## 5. Le spille e la notifica

### 5.1 Che cosa sono

Spille smaltate, gli *znački* che un pilota di quegli anni poteva appuntare. Un oggetto riconoscibile, un metallo, uno smalto. Nessuna copia una decorazione vera.

| Elemento | Dice | Come |
|---|---|---|
| **Forma** | la categoria | undici forme diverse: si distinguono senza colore |
| **Metallo** | il grado | bronzo, argento, oro; i singoli in acciaio brunito col filo d'oro |
| **Smalto** | ancora la categoria | translucido, su raggi incisi |
| **Oggetto** | l'obiettivo | uno solo, contorno scuro, ombra di un gradino sullo smalto |

### 5.2 Misura e stati

- **48 × 48**. Si mostrano a 48 e a 96, mai a misure intermedie.
- **Presa**: a colori. **Non presa**: disegno a matita sul foglio, che si colora dal basso con i progressi. **Nascosta**: forma e «?».
- Lo stato a matita si calcola dalla spilla: non è un secondo disegno.

### 5.3 Tavolozza

- Palette della carta, con **44 voci nuove agli indici 164–207**: oro, argento e bronzo da 8 gradini; smalti rosso, blu, verde e notte da 5. Gli altri smalti riusano rampe che ci sono.
- In 22 immagini delle schermate a terra nessuno di quegli indici compare [C]. Rifatto dal nodo 119 (24/12/2026): letto
  nel codice, nessuna schermata a terra scrive quegli indici, e 9766 immagini coi colori di prima e di adesso sono uguali punto per punto.
- **In volo quei colori non esistono**: lì gli stessi indici sono le vernici della scena. A colori, le spille si vedono solo a terra.
- `stile` non entra in `impronta_dati`: cambiare la palette non tocca i nastri [L].

### 5.4 Come si producono

- **Dal codice**, come in Aether: uno script disegna l'oggetto con sagome e rampe, poi monta metallo, smalto, contorno e ombra. Stessa luce per tutte, e si rifanno in pochi secondi.
  Nessun generatore di immagini.
- **100 soggetti** [C], tutti disegnati e approvati dall'utente il 24/12/2026 (nodo 119, `tools/stile/smalti.py`). I gradi della stessa serie usano lo stesso soggetto con un altro metallo.
- Uscita: `data/stile/spille.bin`, un byte per pixel, scritto da `tools/stile/spille.py`, che ne descrive il formato. 184 spille e 11 forme nascoste fanno 455 kB [C].
- Controlli dello strumento: nessuna spilla mancante, nessuna uguale a un'altra, solo indici della palette, margine di un pixel, soggetto centrato.
- **Guardate una per una a 48**, non solo ingrandite. Se a grandezza vera non si capisce, si ridisegna.

### 5.5 La notifica

**Di serie arriva a terra.** Esito, voto, negabilità e rientro si sanno solo alla fine: un avviso in volo sarebbe spesso falso, e distrae nel momento sbagliato.

![Bozzetto della notifica sul tavolo](immagini/obiettivi/notifica.png)

- Al debriefing i cartoncini si posano sul legno, a destra: spilla, nome, condizione. Suono: un fruscio di carta, volume basso.
- Al più **tre**; se sono di più, l'ultimo dice «e altri 2». Non coprono il foglio e non chiedono un tasto. `L` apre il libretto su quella pagina.
  *Com'è nel gioco (1.14.0)*: il posto lasciato libero dal nodo 115 è uno, 136 × 120, e i cartoncini ci si danno il cambio ogni cinque secondi, uno sull'altro. Senza obiettivi nuovi, o con
  l'opzione CARTONCINI spenta, lì c'è il libretto chiuso, con una riga su quel volo.
- Una ricognizione li mostra **dopo il tavolo**, quando il giudizio è definitivo.
- La pausa ha una lastra in più: gli obiettivi ancora possibili in questo volo, i più vicini prima, calcolati dai fatti fino a quel momento.
- **Pausa e segno in volo usano solo ciò che il pilota può sapere** (`noto_in_volo`, `engine/app/segno_volo.cpp`): non il tempo in traccia, non l'esito, non la negabilità. Di una condizione che
  guarda uno di quei campi non si dice niente, nemmeno facendo sparire l'obiettivo; e il segno per quell'obiettivo non viene mai.

**Per chi lo vuole in volo**, un'opzione SEGNO IN VOLO, spenta di serie:

![Bozzetto del segno in volo](immagini/obiettivi/segno_in_volo.png)

- cartellino 146 × 26 in alto a destra, fuori da HUD e strumenti, 4 secondi, senza suono e senza colore. Dice «se finisce così», perché non è ancora preso;
- compare solo se da 10 secondi il pilota non ha davanti niente: contatti sulla Beryoza, spia PERICOLO, ПУСК, avvisi sull'HUD (`VoloProva::allarme_in_cabina`); e non sotto i 300 m sul suolo. Se no aspetta. Fra un cartellino
  e l'altro passano altri 10 secondi. *Cambiato il 30/12/2026, deciso dall'utente*: il progetto contava anche le tracce e gli illuminatori veri, e il segno, comparendo, avrebbe detto che nessuno ci seguiva;
- lo disegna `ScenaMissione::disegna()` sopra al volo, come l'avviso dei cartellini: non sta sul nastro e non tocca la simulazione. Col libretto in cabina (`V`) non c'entra: i suoi
  fogli sono azioni registrate [L].

---

## 6. Il piano dei nodi

| Nodo | Che cosa | Regola | File | Prove | Finito quando |
|---|---|---|---|---|---|
| **A — Il libretto** | `FattiSortita`, `ContaVolo`, i file, uno per nome, il volo chiuso a metà; `--libretto` stampa i conti, `--pilota` sceglie il libretto. Nessuna schermata | nessuna | nuovi `fatti_sortita.*`, `libretto.*`; `scena_missione.*`, `scena_tavolo.cpp`, `scena_replay.cpp`, `missione.hpp`, `volo_prova.*`, `opzioni.*`, `main.cpp` | §7 | si vola, si chiude, e la riga c'è; rivedere il nastro non ne aggiunge |
| **B — Gli obiettivi** (*fatto: nodo 118, 1.10.0*) | catalogo in `data/obiettivi/*.toml`, chi li valuta, righe `O`; `--obiettivi` li elenca | nessuna | nuovi `obiettivi.*`, `data/obiettivi/` | un testimone e un quasi per ognuno dei 184; un campo sconosciuto ferma il caricamento; ricalcolo uguale alla prima volta | ogni obiettivo è raggiungibile, o è tolto |
| **C — Le spille** | 73 soggetti da disegnare, palette, `spille.bin` | nessuna | `tools/stile/smalti.py`, `palette.py`, `data/stile/` | i controlli del §5.4; schermate a terra identiche nei colori a prima | l'utente guarda il foglio intero e approva |
| **D — Il quaderno** (*fatto: nodo 120, 1.14.0*) | libretto con la scelta del pilota, statistiche, obiettivi, cartoncini, opzione del segno in volo | nessuna | nuovo `scena_libretto.*`; `scena_missione.*`, `scena_debriefing.cpp`, `disposizioni.hpp`, `opzioni.*` | nessuna scritta fuori dal riquadro; libretto vuoto, con 1 riga e con 1000; tutto da tastiera; impronta con segno acceso e spento | dal debriefing si arriva a ogni numero, e da ogni numero alla sortita |
| **E — La telemetria** (*fatto: nodo 121, 1.15.0*) | grafici, confronto, `.tel`, `.csv` | nessuna | nuovi `grafici.*`, `telemetria_volo.*`, `foglio_telemetria.*`, `quaderno_telemetria.cpp`; `quaderno.*`, `scena_quaderno.cpp`, `scena_libretto.cpp`, `scena_debriefing.cpp`, `scena_replay.*` | `.tel` scritto e riletto entro il suo passo; stessi numeri dal `.tel` e dal nastro | due voli della stessa missione si confrontano senza replay |
| **F — I nastri vecchi** | importazione (§2.5) | nessuna | `libretto.*`, `main.cpp` | due importazioni di fila danno lo stesso file; un nastro infedele si salta e si dice | i nastri di riferimento entrano una volta sola |

**L'ordine.** A, poi B; C può procedere in parallelo a B, perché tocca solo strumenti e `data/stile`; poi D, E, F.

**Rispetto alla tela (`docs/14`).** A e B non disegnano niente: possono andare **prima del 113**. **A ci va, deciso dall'utente il 24/12/2026**: le
sortite volate prima di A non lasciano una riga. D e E vanno **dopo il 115**: usano il debriefing rifatto, e i cartoncini stanno nel posto che oggi è
cornice. Se l'utente li vuole prima, il quaderno è comunque un foglio nuovo, già a 960 × 540.

**Rispetto al mondo popolato (`docs/16`).** Nessuna dipendenza. A tocca `volo_prova.*` e `scena_replay.cpp` come la fondamenta A di `docs/16`: non insieme, in sequenza. Ogni lotto potrà
portare obiettivi suoi, come dati.

**Rispetto alla carriera (H4).** Gradi, classi e ordini **leggeranno il libretto**. Qui non si decide niente su di loro: le ore per classe sono ancora da ricercare (Q8).

**In ogni nodo**: impronta `6A78DFAAD2A08B30`; nastri di riferimento fedeli, rigiocati in serie; `tools/verifica_slice/verifica.sh`; manuale nei tre volumi; README con immagini. In D ed E
anche appendice A, mascherina e scheda dei comandi, per `L` e i tasti del quaderno.

---

## 7. Bozza di istruzioni per il primo nodo

Bozza. Le istruzioni definitive sono in `docs/07` §6, «Nodo 117 — Il libretto del pilota (1.9.0)».

#### Nodo NNN — Il libretto del pilota (1.X.0)

> *Preambolo comune*, con l'impronta di partenza **`6A78DFAAD2A08B30`** (28 776 passi, PARZIALE 3, 479,6 s) e i nastri di `prova_a_mano/nastri_riferimento/`.
>
> **Compito.** Ogni volo finito nel gioco in finestra lascia una riga nel libretto del pilota in uso, in `replay/libretti/` (`docs/17` §2). Nessuna schermata,
> nessun obiettivo, nessuna regola in `RegoleVolo`: la simulazione non cambia di un bit.
>
> **Decisioni da rispettare** (utente, 24/12/2026): il libretto si fa **subito, prima del nodo 113**; **un libretto per nome**, col nome facoltativo (`docs/17` §2.3). Le altre del §8 non
> servono a questo nodo: se una ti serve, vale la raccomandazione e lo scrivi nella consegna.
>
> **Da leggere:** `docs/17` §1, §2, §4.1, §4.2; `scena_missione.cpp` (`fine_volo`, `passo`, `impronta`, `carica_stato`, `salva_stato`); `scena_tavolo.cpp` (`rigiudica` e dove si salva il
> `.tav`); `scena_replay.cpp` (costruttore, `riprendi`); `giudizio.*`; `missione.hpp`; `main.cpp` attorno a `salva_replay_in`; `opzioni.cpp` (`leggi`, `scrivi`);
> `stato_teatro.cpp` per lo stile del testo.
>
> **Che cosa fare, in quest'ordine.**
>
> 0. **Primo passo, prima del codice.** Riferisci:
>    - a) per ogni campo del §4.2, l'accessore, l'unità e il valore quando il sistema non è a bordo o la missione non lo usa: zero o assente;
>    - b) se chiamare `raccogli_fatti`, `prove()` e `analisi_elint()` una volta in più è davvero senza effetti;
>    - c) che cosa succede oggi chiudendo la finestra in ogni fase, e se chiudere passando da `fine_volo()` cambia il teatro più di «chiudi il volo»;
>    - d) da dove prendere il nome dell'arma di ogni impatto senza entrare nell'impronta;
>    - e) quali strade scrivono nella cartella dei replay: elencale tutte.
>
>    Se un punto tocca impronta, nastri o formato, fermati e riferisci.
> 1. **`FattiSortita`** e la funzione che la riempie da oggetti `const`.
> 2. **`ContaVolo`**, una volta ogni 60 passi, fuori da `impronta()`. Si azzera a ogni decollo.
> 3. **Il file**: solo aggiunte, versione del formato, chiave unica, righe sconosciute conservate, ultima riga tronca saltata, disco pieno tollerato.
> 4. **Un libretto per nome**: file numerati, riga `N`, campo `libretto` in `Opzioni`. Senza schermate il nome si dà con **`--pilota "NOME"`**: se un libretto con quel nome c'è lo mette in
>    uso; se quello in uso non ha nome glielo dà; altrimenti ne crea uno.
> 5. **`ripreso`**, alzato da `ScenaReplay::riprendi()`.
> 6. **La rettifica** `V` quando il tavolo cambia il giudizio.
> 7. **Il volo chiuso a metà** si salva come `interrotta`.
> 8. **`--libretto`**: stampa le righe e i totali del libretto in uso e l'elenco degli altri; non apre la finestra.
> 9. **Prove** (`engine/test/prove_libretto_NNN.cpp`):
>    - «Porta aperta» con l'impronta invariata, con e senza raccolta;
>    - un volo scrive una riga; rivederlo, completarne l'analisi e fotografarlo ne scrivono zero; riprenderlo ne scrive una con `ripreso`;
>    - la stessa chiave non entra due volte, neppure in un altro libretto;
>    - due nomi, due file: ogni volo va nel suo; nome dato dopo i primi voli, cambiato, ripetuto con altre maiuscole, con accenti e cirillico, vuoto, troppo lungo, con `|`;
>    - `opzioni.txt` senza `libretto`, o con un numero che non c'è; salvare le opzioni non perde il libretto in uso;
>    - i campi della traccia coincidono con quelli del SOMMARIO;
>    - file vuoto, tronco, di un formato futuro, con campi ignoti, in sola lettura;
>    - una ricognizione: riga, tavolo, rettifica, totali;
>    - il file sopravvive a un cambio di versione e a «guerra nuova»;
>    - prove, istantanee e pilota di prova non creano il file.
> 10. **Misura** il costo di `ContaVolo` per passo e il tempo di lettura di mille righe.
> 11. **Versione e documenti**: `engine/CMakeLists.txt`; manuale 1 cap. 15 (il volo chiuso ora si salva) e il capitolo del libretto; manuale 2, formato del file; README.
>
> **Non fare:** schermate, obiettivi, `.tel`, importazione; cambiare il formato del nastro o `teatro.txt`; leggere i testi degli eventi; modifiche a `docs/07` §7 e a `docs/09`.
>
> **Filtro di sicurezza:** se ferma una risposta, quel pezzo si ferma e lo riferisci, senza riformularlo.
>
> **Consegna:** `nodo_NNN_consegna.md` con le risposte al passo 0, i file toccati, l'impronta, le misure, le scelte da guardare e che cosa non è provato; un libretto d'esempio con
> una missione, una ricognizione col tavolo, un esercizio, un volo ripreso e uno interrotto.

**Fine del nodo:** si vola, si chiude, la riga c'è; i nastri vecchi restano fedeli.

---

## 8. Decisioni per l'utente

Le decisioni **1, 2, 3, 5, 6 e 7 sono prese** (utente, 24/12/2026), e anche la **8** (utente, 30/12/2026), come raccomandato. Resta aperta la 4, che serve al nodo F.

| # | Domanda | Raccomandazione | Alternativa |
|---|---|---|---|
| 1 | **Quando si avvisa di un obiettivo?** — **DECISO** | **A terra**, coi cartoncini al debriefing. In volo solo con un'opzione, spenta di serie | il segno in volo acceso di serie |
| 2 | **Quanti, e con quali gradi?** — **DECISO** | **184**, che crescono coi sistemi; serie da tre gradi: bronzo, argento, oro | molti di più, come in Aether (quasi mille), con serie da quattro gradi su semplici contatori |
| 3 | **Con le regole cambiate si prendono?** — **DECISO** | **No**: si registrano ore e sortita, come già col coefficiente 0 del voto | sì, con un segno sulla spilla |
| 4 | **I nastri già volati entrano nel libretto?** | **Sì, su richiesta e una volta**, solo quelli fedeli. È l'ultimo nodo | si comincia da zero |
| 5 | **Quanti nascosti?** — **DECISO** | **20**: solo quelli che rovinerebbero una sorpresa, con categoria visibile | nessuno: tutto scritto |
| 6 | **Quando si comincia?** — **DECISO** | **Il libretto (A) subito, prima del nodo 113**; schermate dopo il 115 | tutto dopo la tela, perdendo le sortite volate intanto |
| 7 | **Il pilota ha un nome?** — **DECISO** | **Sì, facoltativo**, scritto da chi gioca alla prima apertura; un libretto per nome | un libretto solo, senza nome |
| 8 | **«Globali» che cosa vuol dire?** — **DECISO** | **La somma dei libretti di questo computer**, senza rete | confronto fra giocatori: servirebbe un servizio, oggi fuori dal progetto |

---

## 9. Che cosa non è verificato

- **Nessuna riga di motore è stata scritta o eseguita per questo studio.** Accessori e nomi sono letti nel codice; che ogni valore sia quello atteso alla fine del volo lo deve provare il
  nodo A.
- **Le soglie non sono tarate**: nessuna è stata confrontata con voli veri. Le più incerte sono `porte_chiuse`, `a_un_passo`, `nel_punto`, `lampo`, `da_lontano`, `gocce`.
- **Che ogni obiettivo si possa prendere** non è provato. In dubbio: `fra_i_temporali` e `ogni_cielo`, che dipendono dal tempo che la guerra genera; `luna_rossa`, legata alla sera del
  17 ottobre; `sotto_la_cupola`; `aliante`.
- **Le sei condizioni che si leggono dalla `storia`** dipendono dall'ordine delle righe: con l'importazione bisogna decidere se vale la data del nastro o quella d'importazione.
- **I nomi in cirillico** si salvano, ma non tutti si possono mostrare: in `gost_b7` e `gost_b10i` ci sono 17 maiuscole e nessuna minuscola, e mancano Щ, Ъ, Ь ed Ё [C]. *Risolto
  nella 1.14.0 (nodo 120)*: aggiunti i glifi, latini accentati e cirillici, maiuscoli e minuscoli; nel quaderno ogni nome valido si legge per intero.
- **Gli indici 164–207** sono liberi nelle 22 immagini guardate, non dimostrati liberi in tutto il codice.
- **Le istantanee a terra dopo la palette nuova**: i colori a schermo restano gli stessi, ma la tavolozza dentro i PNG cambia. Una prova che confronta i file byte per byte va adattata.
- **Tempi**: non misurati né il costo di `ContaVolo`, né la rilettura di un libretto lungo, né quanto dura importare i nastri.
- **I bozzetti** usano dati inventati e coerenti fra loro solo a occhio. La sezione statistiche mostra scarti e colpi a segno per arma che **allora il gioco non registrava** (il nodo 117 li ha aggiunti). Il debriefing sotto
  i cartoncini è l'istantanea vera di «Occhio della Rhön» a 640 × 480; col nodo 115 cambierà.
- **`gost_b7` non ha i glifi delle frecce né «½»** [C]: nei bozzetti le frecce sono scritte a parole.
- **La storia degli *znački*** come oggetto è di conoscenza comune, non viene da un dossier del progetto: se il manuale ne parla, serve una fonte.
