# Capitolo 1 — Introduzione

*Stato: nel gioco alla versione 0.104.0 (15/12/2026). Riferimenti: la visione del progetto (`docs/00_VISIONE.md` §1–3), il
dossier 01 (la stealth sovietica e il Prizrak), il dossier 26 (la base).*

## 1.1 Che cos'è Prizrak

Prizrak è un simulatore di volo **originale** nel genere degli attacchi stealth notturni, nato come omaggio a *F-19 Stealth
Fighter* (1988) e *F-117A Stealth Fighter 2.0* (1991). Non ne è un rifacimento: aereo, mondo, testi, grafica e musica sono
nostri.

La differenza di fondo: **si gioca dal lato sovietico.** Sei un pilota dell'aviazione del fronte (VVS) su un aereo stealth
che non è mai esistito, il **T-6S «Prizrak»** («spettro»; per la NATO, se lo conoscesse, «Fathom»). È un'ucronia
credibile: la teoria che ha reso possibile la stealth è sovietica, di Pyotr Ufimtsev (1962), ma in URSS servì ai missili e
non agli aerei (dossier 01 §1; volume 3, capitolo 2). Qui l'URSS la riprende in mano.

Il tempo è la **Guerra fredda**, il 17 ottobre 1986 e i giorni dopo. Le missioni sono da negare: basso profilo, notte,
foto, colpi mirati. **L'escalation è il fallimento**: se per colpa tua salta tutto, la missione è perduta anche se il
bersaglio è distrutto. C'è anche la guerra aperta, ma è il caso che si spera di non vedere.

## 1.2 L'aereo in due parole

- **Poco visibile, ma non invisibile.** Di fronte, a un radar in banda X, mostra circa 0,03 m² (dossier 06 §9); di fianco
  e con le baie aperte molto di più. La firma dipende dall'aspetto, dalla banda del radar e da quello che hai aperto (capitolo 5).
- **Silenzioso solo se lo vuoi tu.** Radioaltimetro, Doppler, Relyef, radar meteo, radio: tutto quello che emette si
  può ascoltare (capitoli 5 e 6).
- **La torretta** sotto la fusoliera guarda, riconosce, fotografa e designa col laser (capitoli 7 e 8). Le armi stanno
  nelle baie interne (capitolo 9).
- **A casa sua**: l'Oggetto «Sosna», una pista di 2,6 km nel poligono sovietico di Ohrdruf, in Turingia, a 48 km dal
  confine. Il poligono è vero; la base è invenzione di progetto (dossier 26).

## 1.3 Il teatro

Il **varco di Fulda** e quel che gli sta attorno: 360 × 367 km fra Assia, Baviera, Turingia e Sassonia, col confine
interno tedesco in mezzo. Il terreno è quello vero; città, aeroporti, centrali, basi, radar e batterie vengono da un
catalogo con le fonti, voce per voce (capitolo 12, §12.1.5).

Il mondo **vive anche senza di te**: il traffico civile coi suoi orari, i militari delle due parti che volano i loro
addestramenti, i radar che guardano e i centri che confrontano le tracce coi piani di volo, il tempo che cambia, il Sole
e la Luna veri. Chi ti vede non lo dice: lo capisci da come reagisce (capitolo 10).

## 1.4 Come si gioca

1. **L'intro**, che un tasto qualsiasi salta.
2. **La scheda degli ordini**: le missioni del gioco e quelle dell'editor. In cima, **PARTITA VELOCE** (`9`),
   **ADDESTRAMENTO** (`A`) ed **EDITOR DELL'ORDINE** (`0`); in fondo, **OPZIONI** (`O`). Capitolo 12.
3. **Il briefing**, sul tavolo: l'ordine battuto a macchina, la carta di lavoro su cui cambiare il piano, la foto.
   `Invio` va in cabina.
4. **Il volo**, di solito dalla pista della Sosna (capitolo 3). `P` o `Esc` mettono in pausa; `E` chiude il volo.
5. **Il debriefing**: com'è andata, il voto, le pagine dell'analisi. `R` rivede il volo nel **replay** (capitolo 15).

Le sortite si seguono: quel che si rompe resta rotto, le ore passano, la tensione sale (capitolo 12, §12.1.2).
L'**addestramento** e il **volo libero** invece non contano: si vola in pace e il teatro non cambia (capitolo 13).

## 1.5 Il primo volo

Una strada per cominciare, dalla più facile:

1. **Addestramento, esercizio 1, «Il circuito»** (capitolo 13): decollo, quattro virate e atterraggio sulla Sosna, di
   giorno e col bel tempo. La striscia sopra il cruscotto dice che cosa fare e come lo stai facendo. Il tasto `;` accende la guida
   d'atterraggio.
2. **Esercizi 2 e 6**: il pilotaggio e la navigazione col SAU, l'autopilota (capitolo 3, §3.4).
3. **Il volo libero**, per guardarsi attorno: dove vuoi, quanto vuoi, senza voto.
4. **Gli esercizi 9, 10 e 11**: il silenzio, la torretta, l'E-3. Sono quello che serve in missione.
5. **«Porta aperta»**, la prima missione: una batteria I-HAWK da accecare nella prima ora di una guerra (capitolo 12,
   §12.2).

Per volare servono pochi tasti: le **frecce** sono la cloche, `=` e `-` la manetta (sulla tastiera italiana i tasti `ì` e
`'`), `Tab` il postbruciatore, `H` e `Q` l'autopilota che tiene l'orizzonte e la quota. `F1` è il cockpit, `F3` la carta,
`F5` la vista esterna. Tutti gli altri sono nell'**appendice A**, e il tasto `I` accende i cartellini che dicono a che
cosa serve ogni comando sotto il puntatore.

## 1.6 Come si legge questo manuale

Il manuale ha tre volumi: questo, d'uso; il secondo, di riferimento tecnico, con le formule e i parametri; il terzo,
di storia e unità. Le sigle sono nel **glossario**, comune ai tre; i tasti nell'**appendice A**.

- **Che cosa c'è e che cosa no.** Ogni capitolo dice in testa a quale versione del gioco corrisponde, e alla fine
  **che cosa non c'è ancora**. Le parti segnate *concept* sono studiate ma non ancora nel gioco.
- **Da dove vengono i numeri.** Le fonti sono i dossier di ricerca (`docs/ricerca/`), con la loro confidenza: **[A]** un
  dato solido, **[M]** probabile, **[B]** incerto. Quando le fonti tacciono, il valore scelto per il gioco è una **STIMA**;
  una scelta di gioco senza pretesa storica è una **PROPOSTA DI GIOCO**; un numero ricavato con un conto è un **CALCOLO**.
- **Le versioni.** Le funzioni nuove portano la versione in cui sono entrate, come «*versione 0.72.0*»: il numero in
  mezzo è il nodo del motore.
