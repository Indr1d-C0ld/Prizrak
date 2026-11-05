# Capitolo 12 — Missioni

*Stato: nel gioco la missione di prova «Porta aperta» con briefing, rotta, obiettivi, esito e debriefing (nodo 6 del
motore, 3/11/2026); concept il resto: livelli di tensione, pianificatore, regole d'ingaggio, carriera (visione §10).
Riferimenti: dossier 08 §4.9 (le missioni di prova), visione §10.2–10.3, tavole 7 e 11; il file della missione è
`data/missioni/porta_aperta.toml`.*

## 12.1 Come si svolge una missione

1. **Briefing**, sul tavolo: l'ordine di combattimento battuto a macchina, la carta di lavoro, la foto di
   ricognizione. `Invio` decolla.
2. **Volo**, nel cockpit (capitolo 2): la rotta è sull'HUD, sulla pagina CART e sulla carta (`F3`).
3. **Fine**, in uno di quattro modi:
   - **rientro**: arrivate a 3 km dall'ultimo punto di rotta dopo aver passato il bersaglio (o dopo averlo colpito);
   - **abbattuti** o **a terra**: quattro secondi dopo, per vedere com'è andata;
   - **interruzione**: `E` chiude la missione dove siete.
4. **Debriefing**, sul tavolo: com'è andata e il voto. `Invio` prepara la missione da capo.

In missione `R` non riparte: un aereo perso è una missione fallita, e lo dice il debriefing.

## 12.1.1 Gli ordini

*Nodo 26 del motore, versione 0.26.0.* All'avvio una scheda elenca gli ordini: clic o tasto del numero per scegliere, **Invio** per il briefing. Finita una missione, si torna qui. Tutte sono **proposte di gioco**: rotte, tempi e obiettivi non sono storici, i siti sì per quanto li conosciamo.

| № | Missione | Obiettivo | Teatro |
|---|---|---|---|
| 9 | Porta aperta | i due HPI di Reiterswiesen | solo la difesa della missione |
| 10 | Cintura nord | i due HPI della batteria belga di Flechtdorf; largo a nord, oltre il radar della Wasserkuppe | tutto acceso |
| 11 | Occhio spento | il TPS-43E della Wasserkuppe, con Wildflecken a 13 km | tutto acceso |
| 12 | Colonna di Hersfeld | 2 mezzi del 3° squadrone dell'11° ACR, che intanto si muove | tutto acceso |
| 13 | Waldheide | una bomba entro 60 m dal sito dei Pershing II, in fondo al teatro | tutto acceso |

Col teatro acceso ci sono anche il centro di controllo e le batterie vicine (capitolo 6, §6.3). Sulla Waldheide il sito non si rompe, perché strutture e ricoveri non hanno ancora danni: conta dove cade la bomba.

**Quanto sono difficili, onestamente.** Le ho provate col pilota di prova, che vola una tattica sola, a varie quote, e non è un giudizio definitivo:
- **Occhio spento:** riuscita, voto 5, a 300 m; ho rimisurato solo questa quota dopo aver dato al TPS-43E la sua tabella di danni, che mancava.
- **Cintura nord:** primo HPI colpito; poi il pilota si schianta tornando basso. Con la rotta diritta invece veniva abbattuto prima: il TPS-43E lo vedeva e il centro mandava Flechtdorf. Di qui la rotta larga.
- **Colonna di Hersfeld:** a 500 e 800 m rientra con un mezzo su due, voto 3. Il pilota sgancia una bomba sola.
- **Waldheide:** a 60 m la bomba arriva sul sito, poi il pilota si schianta al rientro. Più in alto viene abbattuto a metà strada.

Il voto pieno è venuto solo da Occhio spento, una volta. Il pilota non corregge, non cambia rotta e non si difende: un voto basso suo non dice che la missione è impossibile, e uno alto non dice che è facile a mano.

## 12.2 «Porta aperta»

*Prima ora della guerra convenzionale, 17 ottobre 1986, ore 11:20.* La batteria I-HAWK di Reiterswiesen copre il
varco della prima ondata del reggimento. Dovete distruggerne i due **HPI**, gli illuminatori: senza di loro i suoi
missili non si guidano. Avete **due KAB-500L** e il laser della torretta. La posizione della batteria è «vecchia di 6
ore»; nel gioco, per ora, è quella vera.

**Le batterie vicine.** Nel 1986 Reiterswiesen non era sola: Schweinfurt è a 15 km, Wildflecken a 30, Kitzingen a 48. Il motore le sa far combattere, ognuna per sé, ma in questa missione **sono spente**, come il TPS-43E di Mehlingen e la batteria belga di Flechtdorf: accese, abbattono il pilota di prova poco dopo il primo sgancio, a qualunque quota provata. Si accendono nel file della missione con `altri_siti = true`, per chi vuole provarci (capitolo 6, §6.3).

| Punto | Che cosa | Previsto |
|---|---|---|
| partenza | sopra la Turingia, 300 m sul terreno, prua 215° | 11:20:00 |
| 1 | il confine, bassi | 11:21:01 |
| PI | punto iniziale: da qui la corsa d'attacco, 13 km | 11:22:17 |
| B | la batteria | 11:23:14 |
| 3 | uscita verso est | 11:24:05 |
| U | di nuovo oltre il confine: fine | 11:26:21 |

- **Obiettivi primari:** i due HPI, entro le **11:30** (la finestra di 10 minuti prima dell'ondata). **Secondari:**
  PAR e CWAR.
- **Un punto è passato** quando ci arrivate entro 2 km.
- **Due HPI e due bombe.** Gli HPI sono 120 m l'uno dall'altro: una bomba ne mette fuori uso uno e lascia l'altro
  (capitolo 9 §9.6). Il laser illumina un punto alla volta, quindi per tutti e due servono due passaggi, o un secondo
  sgancio dopo il primo impatto.

## 12.3 Il briefing

- **L'ordine** dice situazione, compito, armi, rotta, emissioni e meteo, con il timbro «SEGRETISSIMO» (nelle
  lettere ispirate al cirillico) e la firma del comandante.
- **La carta di lavoro** è fatta dal terreno vero, come una carta dello Stato Maggiore: boschi verdi col bordo puntinato, acqua, abitati, curve di livello con la quinta più grossa, uno sfumo a retino da nord-ovest, le quote delle cime, i nomi di monti e fiumi, autostrade, statali, ferrovie, reticolo ogni 10 km e gradi sulla cornice. A matita rossa la rotta, i punti e il bersaglio (la croce); a matita blu le minacce, con l'anello di 20 km dell'I-HAWK. Si apre sulla zona della missione; la **rotella** ingrandisce fino a ×32 e riduce fino al teatro, il **destro tenuto** la sposta, e le curve passano da 500 m a 200, 100, 40 e 20 secondo la scala. Sotto la carta trovate le curve e la scala di adesso. Non esce dalla zona dei dati. Da lontano si semplifica, come farebbe un cartografo: restano i fiumi grandi, e le ferrovie compaiono da ×2.
- **I segni e la legenda.** *Nodo 22 del motore, versione 0.22.0.* Il nemico è blu e i nostri rossi, come nelle carte sovietiche; la nostra contraerea e i nostri missili sono neri, i civili pure. Il tasto **LEGENDA E FILTRI** sul cartoncino apre la legenda, al posto della foto: ogni riga è un clic che accende o spegne quel genere di segni, un lato o una parte del fondo. Un clic altrove sul foglio la chiude. I filtri valgono per la carta di questa schermata e del debriefing, non per la `F3`.

| Segno | È |
|---|---|
| Quadratino | città: pieno le maggiori, vuoto le altre, piccolo le minori |
| Aeroplanino | aeroporto; da vicino anche la pista in scala |
| Fabbrica con ciminiera e saetta | centrale; cerchio col centro pieno, atomica |
| Bandierina su un'asta | comando o reparto: triangolo battaglione, rettangolo reggimento, obliquo brigata, coda di rondine divisione, due righe verticali corpo, due orizzontali armata; la più piccola, senza grado noto |
| Missile con alette | missili a terra |
| Cerchio con una riga, quadrato con la croce, triangolo | deposito, poligono, posto d'osservazione |
| Semicerchio su un'asta | radar; il palo con la saetta è un posto d'ascolto |
| Freccia in su con due barre | SAM; con una bandierina, un comando contraereo |

  Non ho trovato un manuale sovietico degli anni '80 coi segni di aeroporti, SAM e radar: alcune forme vengono dalle carte topografiche sovietiche del 1958, altre dalla simbologia russa di oggi, altre sono nostre. Il dossier 20 dice quali, segno per segno. Anche la rete è ricostruita: OpenStreetMap di oggi, togliendo ciò che si sa più recente del 1986; il filtro delle autostrade è da verificare e alcune linee possono esserci a torto o mancare. 
- **La matita.** Il tasto **MATITA** sul cartoncino gira fra spenta, croce, cerchio, triangolo e tratto. Con la matita in mano il clic sulla carta scrive un segno numerato, a matita magenta, e la rotta resta dov'è; il tratto vuole due clic; un tocco su un segno lo cancella. Restano in volo, sulla `F3` e sulle pagine CART e PIAN, e non contano per il volo. Non si può scrivere del testo, e in volo per ora si guardano soltanto. Nel replay non ci sono.
- **Le colonne.** *Nodo 24.* Otto colonne sono in marcia verso il confine, da una parte e dall'altra: 114 mezzi fra carri, cingolati e camion. Sulla carta c'è una bandierina dove stavano al briefing e una freccia sui primi 15 km di strada, e lì restano, perché è quel che si sapeva; nel mondo intanto vanno. Reparti e città di partenza vengono dal catalogo; destinazioni, composizione e orari sono **proposta di gioco**, e i modelli sono semplici. Colpirne una la ferma ai lati della strada; colpire la nostra è scritto come FUOCO AMICO, senza altre conseguenze per ora. Non sparano e non vedono ancora, e l'esito della missione non ne tiene conto.
- **La foto di ricognizione** è il sito visto dall'alto e di sbieco, stampato a retino in grigi.

## 12.3.1 Cambiare il piano di volo

*Nodo 9 del motore, versione 0.9.0 (4/11/2026).* La rotta dell'ordine è una proposta: sulla **carta di lavoro** del briefing potete cambiarla.

- **Clic su un punto:** lo sceglie, cerchiato. Di nuovo: lo lascia.
- **Clic altrove, con un punto scelto:** lo sposta lì.
- **Clic altrove, senza punto scelto:** un punto nuovo (W1, W2…) sul tratto più vicino.
- **`Canc`:** toglie il punto scelto. **`R`:** torna al piano dell'ordine.

**B** (il bersaglio) e **U** (l'uscita) restano dove sono: sono l'ordine, non il piano. I tempi previsti dei punti dopo quello cambiato si rifanno alla
velocità media del piano. La finestra sul bersaglio invece non cambia: un giro largo si paga. Il piano che avete scelto resta anche per
la missione successiva, finché non premete `R`.

## 12.4 In volo

La stessa cosa si fa in volo dalla **pagina PIAN** dell'MFD sinistro, che è la carta di tutto il tragitto: sotto, il teatro in fosforo tenue (boschi a retino, acqua, abitati, curve ogni 200 m); sopra, la rotta, i punti, il prossimo pieno, quello
scelto cerchiato, i radar accesi con la portata a Pd 0,5 nell'aspetto di adesso (senza terreno: le bolle vere sono nel replay), l'aereo.

| Gesto | Che cosa fa |
|---|---|
| Clic su un punto, o SEL | lo sceglie; sotto compaiono la distanza e l'ora prevista |
| Clic altrove | sposta il punto scelto, o senza punto scelto ne mette uno nuovo sul tratto ancora da volare più vicino |
| + e − | avvicinano e allontanano la carta, fino a 16 volte; − fino in fondo torna a tutto il tragitto |
| Destro tenuto e trascinato | sposta la carta, quando è ingrandita |
| TOG, `Canc` | toglie il punto scelto |
| DIR | da qui diretti al punto scelto; quelli saltati restano non passati |
| PIAN di nuovo | l'elenco degli orari previsti e veri |

L'autopilota può seguire il piano da solo: pagina SAU, tasto ROTTA (capitolo 3, §3.4.1). Un punto già passato non si tocca, B e U nemmeno. Lo stesso clic vale con la pagina a 2× e a pieno schermo, e sulla carta a pieno schermo (`F3`), a 250 m per
pixel. Senza zoom la carta si riscala quando la rotta cambia, e tutto il tragitto ci sta sempre. Ogni modifica finisce nel registro della missione e nel
replay: chi rivede il volo la vede accadere.


- **HUD:** sotto il nastro della prua un cappelletto segna la direzione del prossimo punto; a destra «PR B 12,4»: il
  punto e la distanza in km.
- **MFD sinistro:** CART, la rotta coi punti, il prossimo pieno; NAV, il prossimo punto, l'arrivo stimato e lo scarto
  dal previsto; PIAN, la carta del tragitto o l'elenco con le ore previste e quelle vere (capitolo 2, §2.3.1).
- **Carta (`F3`):** la rotta a inchiostro rosso coi punti, oltre a radar, cerchi di scoperta e registro; rotella e destro la muovono
  (capitolo 6, §6.7).
- **Quadrante del punto**, sulla palpebra, accanto all'Ekran: il prossimo punto e lo scarto sul piano. `PI +00:12` vuol dire che, alla
  velocità al suolo di adesso, arrivereste al PI 12 secondi dopo il previsto; `-` è in anticipo. Più di 30 secondi, e la scritta si accende di più.
  `--:--` se non c'è un'ora prevista, `FINE` a rotta finita, vuoto senza rotta. Il puntatore fermo sopra lo spiega. Lo scarto è lo stesso
  della pagina NAV, ma si vede senza cambiare pagina.
- **Orologio di bordo:** l'ora della missione (nel pannello completo, `F7`).

## 12.4.1 Il limite della zona

Il terreno del teatro è un riquadro di dati veri di 360 × 367 km, da 48,95 a 52,25° N e da 7,35 a 12,45° E: quello di partenza al centro, identico, e otto uguali attorno. La zona delle operazioni finisce **5 km oltre quel bordo**: il margine c'è perché una virata larga non chiuda la missione.

- **A 10 km dal limite**, cioè 5 km dentro i dati: «VICINI AL LIMITE DELLA ZONA» nel registro, «LIMITE ZONA: PRUA 090» sull'Ekran, con la prua
  verso il centro del teatro, «LIMITE ZONA» a intermittenza sull'HUD e la spia ATTENZIONE. Un guasto ha la precedenza sull'Ekran.
- **Fra il bordo e il limite** sotto di voi non c'è più il terreno vero, ma campi senza paesi, boschi e radar: una rampa di quasi 6 km dalla quota del bordo a un piano alla quota media del bordo, circa 323 m, che continua oltre. Quello che vedete è il suolo che tocca l'aereo, che vede il radar e su cui cade la bomba. La rampa e il piano sono una regola di gioco, non terreno vero: dove il bordo è alto o basso, la rampa sale o scende fino a 620 m.
- **Al limite** la missione finisce e si va al debriefing: «uscito dalla zona delle operazioni», esito secondo quel che avete distrutto, voto 2.
- **A est, dopo il bersaglio,** è la vostra parte del confine: conta come rientro.

Un punto di rotta nuovo o spostato deve stare almeno 2 km dentro i dati: più vicino si rifiuta, col messaggio nel registro. Il limite è una regola di gioco: un aereo vero non
ha un bordo del mondo.

## 12.5 Il debriefing

Sul tavolo, come la tavola 11:
- **la carta** con la rotta prevista (rossa, tratteggiata), quella volata (a penna), i punti in cui un radar vi ha
  scoperti (cerchietti blu) e gli impatti delle bombe;
- **l'ultima immagine del registratore**: la torretta mentre la bomba era in volo o appena caduta, con l'ora;
- **l'analisi battuta a macchina**:
  - la cronologia: punti passati con l'anticipo o il ritardo, sganci, impatti, elementi fuori uso, missili, rientro.
    Se non ci sta tutta, si tolgono prima le perdite di traccia, poi scoperte e agganci (che hanno le loro barre), i
    danni lievi, i lanci;
  - l'**esposizione**: per ogni radar, i secondi in cui ha avuto la vostra traccia;
  - le bombe e la distanza di ogni impatto dall'HPI più vicino; quanti HPI e quanti radar sono fuori uso; il
    carburante al rientro; l'esito;
- **il voto** a penna e cerchiato, con al più due note del comandante.

| Esito | Quando |
|---|---|
| **Riuscita** | tutti gli HPI fuori uso entro la finestra, e rientro |
| **Parziale** | almeno un HPI fuori uso, ma non tutti (o fuori finestra, o senza rientro) |
| **Fallita** | nessun HPI, oppure aereo perso |

| Voto | Quando (PROPOSTA DI GIOCO) |
|---|---|
| 5 ottimo | riuscita senza danni |
| 4 buono | riuscita con danni |
| 3 sufficiente | parziale, rientrati |
| 2 insufficiente | parziale senza rientro, o rientrati senza colpire, o interrotta |
| 1 pessimo | aereo perso |

## 12.6 Che cosa non c'è ancora

- Una sola missione; niente scelta, seme, editor, carriera.
- La posizione della batteria non è spostata rispetto al briefing; niente fascicolo del bersaglio (capitolo 8).
- Il voto non tiene conto di esposizione, emissioni e precisione, che il debriefing mostra soltanto.
- Il pianificatore del dossier: niente rischio di scoperta per tratto, niente quote di scia, niente quote per punto.
- Il registratore conserva solo l'ultima immagine, e la prende solo se l'immagine della torretta è sullo schermo: nella
  vista alta o con l'MFD destro su un'altra pagina non si aggiorna. Per rivedere il volo c'è il replay: `R` dal debriefing
  (capitolo 15).
- Ogni decollo riparte dalla stessa interfaccia: vista dal muso, pagine CART e TV, carta a 40 km.
