# Prizrak: il manuale

Il manuale di Prizrak è un compendio: chi gioca deve trovarci qualunque informazione sulla simulazione, da come si
estrae la torretta alla formula che decide se un radar NATO ti vede. È diviso in tre volumi, in italiano.

| Volume | Cartella | Per chi | Contenuto |
|---|---|---|---|
| **1. Manuale d'uso** | `1_uso/` | chi gioca | il cockpit, il volo, i sensori, le armi, le procedure, capitolo per capitolo come si usano in missione |
| **2. Riferimento tecnico** | `2_riferimento/` | chi vuole capire | ogni modello della simulazione: formule, parametri, fonti, confidenza, limiti |
| **3. Storia e unità** | `3_storia/` | chi vuole sapere | i giochi MicroProse a cui rendiamo omaggio, la stealth e Ufimtsev, l'aviazione del fronte, la difesa aerea NATO, i teatri, ogni unità e arma |

Accanto c'è il glossario delle sigle (`glossario.md`), comune ai tre volumi.

## Regole comuni

- **Sempre aggiornato.** Ogni funzione che entra nel gioco entra anche nel manuale nello stesso lavoro; ogni funzione
  che cambia cambia anche qui. Un capitolo che descrive qualcosa che il gioco non fa ancora lo dice.
- **Stati di una funzione**: *nel gioco*, *in arrivo* (decisa e in lavorazione), *concept* (studiata, non ancora
  decisa nei dettagli). Ogni sezione dice il suo stato; prima del motore quasi tutto è *concept*.
- **Lingua e termini**: italiano, con le sigle spiegate alla prima occorrenza e raccolte nel glossario. Un termine
  nuovo va nel glossario prima di usarlo. I nomi russi in traslitterazione, col cirillico alla prima occorrenza.
- **Fonti**: i dossier di `docs/ricerca/` restano le fonti con la loro confidenza [A], [M], [B]. Il volume 2 ne riporta
  la confidenza; i volumi 1 e 3 citano il dossier quando serve.
- **STIMA**: ogni valore scelto per il gioco dove le fonti tacciono si dice STIMA.
- **Tabelle di dati**: non si copiano a mano. Quando esisterà il motore, uno script le genererà dai file di `data/`
  fra i segni `<!-- generato: NOME -->` e `<!-- fine: NOME -->`.
- **Tasti**: ogni tasto nuovo o cambiato va nell'appendice A del volume 1.
- **Figure**: in `figure/`, condivise fra i volumi: tavole della guida di stile, schermate del gioco, foto storiche
  solo a licenza libera, con i crediti.
- **Omaggio, non copia**: del manuale di F-19 e F-117A si può parlare e si possono citare frasi brevissime; non se ne
  copiano testi, figure o tabelle.

## Stato al 10/11/2026

Il gioco è alla versione **0.82.1** (correzione della 0.82.0: i missili dei caccia NATO ritarati sulle fonti lette in rete, volume 2 §E4.9.3, e i caccia provati dentro il volo vero; nessun tasto nuovo). La 0.82.0 (nodo 82, armi e reazione NATO: lo schema d'ingaggio pace / allerta / guerra, che è una PROPOSTA DI GIOCO dichiarata; i caccia con AIM-9, AIM-7, Sky Flash e cannone, l'avvisatore radar e la reazione al missile visto; Nike Hercules e Patriot; il corto raggio e le armi di reparto; i radar che tacciono contro la Kh-58; il debriefing che dice chi ha sparato e con quale permesso: volume 1 capitolo 10, §10.11, capitolo 5, §5.10, capitolo 12, §12.5; volume 2 capitolo E4, §E4.9; volume 3 capitolo 5; nessun tasto nuovo; prima il nodo 81, i missili aria-aria: R-27R dall'eiettore AKU-470, R-73 e R-60M dal trapezio a rotaia delle baie laterali, che è finzione dichiarata; il cercatore che aggancia prima del lancio da IRST, radar, casco e asse; le zone di lancio misurate col missile del gioco, ПР e ОТВ; l'aereo colpito che cade o resta danneggiato; il designato unico e il radar stabilizzato; l'R-13M fuori dal carico: capitolo 9, §9.17, volume 2 capitolo D3, volume 3 capitolo 7; prima la correzione 0.80.1: l'HUD riordinato in zone fisse, col centro libero, capitolo 3, §3.5; i comandi sull'unità dell'HUD, capitolo 2, §2.3; le colonne della pagina RCS; prima il nodo 80, il radar aria-aria sul modello dell'N010: PUL, ОБЗ, СНП, РНП, settori e potenza ridotta, emissione ascoltata, distanza al cannone, IFF PERICOLO: capitolo 9, §9.16, volume 2 §C1.3.11 e §C5.3.6, volume 3 capitolo 7; prima il nodo 79, il cannone GSh-301: raffiche nei tre modi, calore e pause, mira, sportello, rinculo, firma e prove; prima il nodo 78, sensori passivi aria-aria: IRST sul modello dell'OLS-27, modi di combattimento vicino, casco, lista aria, interrogazione IFF; gli avvisi dell'HUD fra i due nastri; con la correzione 0.78.1 il vetro dell'HUD disegnato).

Volume 1: scritti i capitoli 1–7, 9–15 e le appendici A e B; il capitolo 8 è il concept della ricognizione, con quel che di esso
è già nel gioco; il 14 raccoglie partita veloce, editor, file di missione e scambio. Aggiornati alla 0.77.0 i capitoli delle armi
e della torretta (9 e 7), e alla 0.78.0 il capitolo delle armi coi sensori d'aria (§9.14), le appendici e il glossario, e alla 0.78.1 la cabina e l'HUD col vetro disegnato (2, §2.3, e 3, §3.5) e le due voci del glossario, e alla 0.79.0 il cannone (§9.15), il grilletto unico nell'appendice A e nel capitolo 2, la mira nel capitolo 3; gli altri sono alla 0.72, con le frasi
superate dai nodi 73–77 corrette. Ogni capitolo dice in fondo che cosa non c'è ancora, e l'indice del volume dice a che versione è.

Volume 2: scritti A1–C7, E2–E6 e G, confrontati col codice della 0.72.6; **D1** (balistica, con le guidate della 0.77) e **D2**
(spolette, impatto e penetrazione) dalla 0.73.0; **E1** (danni) dalla 0.74.0; in **C4** e **C5** la firma infrarossa degli aerei, l'IRST, il casco e l'IFF che emette (0.78.0); in **A1** le tabelle del nastro e delle regole alla 0.79.0; in **D1** il cannone e i suoi proietti (§D1.3.9) e in **E1** i loro effetti (0.79.0); in **G** il vetro dell'HUD e in **C7** la marca della guida d'atterraggio (0.78.1). **D3** (aria-aria) è scritto alla 0.81.0; **D4** (contromisure) alla 0.83.0, col disturbatore in **C5** e i bengala in **C4**; in **E4** il Patriot col motore della fonte (0.83.0).

Volume 1 alla 0.83.0: il capitolo 10, §10.12 (le contromisure), il tasto nuovo nell'appendice A. Alla 0.83.1: il capitolo 2, §2.9.1 (come si leggono le scritte dei pannelli, che cosa è cambiato di posto) e l'appendice B (le sigle dei pannelli cambiate, in fondo); nel volume 2, **A1**, la regola `pannelli_0831`.

Volume 3: tutti i capitoli scritti; il capitolo 7 (unità e armi) è aggiornato alla 0.83.0 (le contromisure dell'epoca), il capitolo 5 (la difesa aerea NATO) alla 0.82.0, coi reparti e le armi del 1986 e le regole d'ingaggio in pace.

**Alla 0.84.0, 11/11/2026** (nodo 84, difese e armi amiche: i reparti sovietici e della RDT del 1986 con le armi a traiettoria vera, la catena del servizio di pace con Wünsdorf, che è una PROPOSTA DI GIOCO dichiarata, il piano della sortita che protegge il Prizrak e il fuoco amico come rischio; nessun tasto nuovo e nessuna spia nuova): volume 1, capitolo 10, **§10.13** (nuovo) con §10.7, §10.8 e §10.10 aggiornati, e capitolo 12, §12.1.1 e §12.5 (la riga del fuoco amico nel debriefing); volume 2, capitolo E4, **§E4.10** (nuovo) con note nei §E4.2 e §E4.3.8, e A1, §A1.3.8 (la regola `patto_084`); volume 3, capitolo 5, sezione nuova «Dall'altra parte: la difesa aerea del Patto davanti a Fulda nel 1986», e capitolo 7, §7.3 (gli stati); il glossario e i tre indici.

**Alla 0.84.1, 12/11/2026** (correzione: i segnali d'intercettazione al posto del «rollio d'ala», per i caccia delle due parti; dossier 37): volume 1, capitolo 12, §12.1.1 riscritto («Se vi intercettano»: la tavola, come si risponde coi comandi che ci sono, che cosa provoca ogni risposta col Patto e con la NATO, il caso inverso, la torre) e §12.5 (la pagina VERBALE del debriefing); capitolo 10, §10.3, §10.7 e §10.13; capitolo 11; appendice A (nessun tasto nuovo) e **appendice C nuova**, la scheda dei segnali da tenere accanto. Volume 2, capitolo E4, **§E4.11 nuovo** (i gesti, il visto e capito, la sequenza, tutte le STIME dichiarate), C4 e A1 (la regola `segnali_0841`). Volume 3, capitolo 9, **sezione nuova** sui segnali (la carta del 1986, la legge della RDT del 1982, i casi, che cosa nel gioco è proposta); capitoli 5 e 7. Glossario e indici.

**Alla 0.84.3, 18/11/2026** (correzione: la radio di soccorso sul pannello): volume 1, capitolo 12, §12.1.1 (la leva SOCCORSO a tre posizioni, il tasto 5 delle manette che parla su 121,5 solo e sempre con la leva su TRASM, MAYDAY in ogni altro caso, la frase pronta in cabina, il segnale riconosciuto su due righe corte) e §12.1.5 (la scheda); capitolo 2, §2.8 (il pannello RADIO e le regole delle scritte); capitolo 11 (una riga); **appendice A** (nessun tasto nuovo: la leva e il tasto 5 cambiati), appendice B (ASC, TRASM, GUARDIA), **appendice C** (come si dice, che cosa mostra il vetro); volume 2, §E4.11.10 (due paragrafi nuovi) e A1 (la regola `radio_0843`); glossario e indici.

**Alla 0.86.0, 24/11/2026** (nodo 86: il voto e le regole nostre per gradino): volume 1, capitolo 12, §12.1.7 nuovo (la tabella del voto per situazione, il passaggio di gradino, la zona delle operazioni, il carico di serie, il coefficiente della sortita), §12.1.1, §12.1.6, §12.3, §12.5 (che cosa scrive il comandante, e in che ordine), §12.6; capitolo 9, §9.9 (il carico di serie per situazione e l'avviso); capitolo 14 (`zona` e `zona_testo` nel file); appendice B (le due scritte nuove); indice. Volume 2: E5, §E5.3.11 nuovo (fatti, penalità, prove che contano, zona, passaggio, coefficiente, carico, che cosa non si giudica ancora), §E5.2, §E5.4 (i numeri, tutti PROPOSTA DI GIOCO), §E5.6, §E5.7; A1 (regola `voto_086`); indice. Glossario: zona delle operazioni, regola violata, passaggio di gradino, coefficiente della sortita, carico della notte; aggiornate guerra limitata e foglio 2 dell'ordine. Volume 3: niente (la guerra limitata era già dichiarata inventata al capitolo 6; la zona lo è nel volume 1 e nel glossario). Appendice A, mascherina e scheda comandi: niente, nessun comando nuovo.

**Alla 0.85.0, 19/11/2026** (nodo 85: il gradino di conflitto; con due aggiunte, i caccia che decollavano più volte per la stessa traccia e gli avvisi dell'HUD su righe corte): volume 1, capitolo 12, §12.1.6 nuovo (la situazione, il filtro, che cosa cambia in volo, le regole di ogni notte), §12.1.1, §12.3 (il foglio 2 dell'ordine), §12.5 e §12.6; capitolo 14, §14.1–§14.3 (la riga SITUAZIONE, il codice a quattro lettere, `[conflitto]`); capitolo 3, §3.5 e capitolo 9, §9.13.7 (gli avvisi corti); appendice A (frecce e clic sulla scheda, clic sull'ordine), appendice B (le abbreviazioni degli avvisi), appendice C; volume 2, capitolo E5, §E5.3.10 nuovo e casi di prova; capitolo A1 (regole `conflitto_085` e `caccia_0850`, formato `PRZRPLY9`); capitolo E4, §E4.9.1 e §E4.9.4 («una pratica, una coppia»); capitolo E6 (i formati 8 e 9); volume 3, capitolo 1 («Il tributo: scegliere il conflitto») e capitolo 6 («La guerra limitata: non c'è stata»); glossario e indici.

**Alla 0.84.2, 18/11/2026** (correzione: i segnali d'intercettazione, ciò che mancava): volume 1, capitolo 12, §12.1.1 (il dondolio più severo, le luci più comode, la riga in cabina, la radio su 121,5, chi segue senza rispondere, i circuiti a ippodromo, la serie 1 fatta dal Prizrak); capitolo 10, §10.3 («l'esito è un esito» corretto: dalla 0.84 chi spara, spara davvero; la notte riportata a radar, firma e visibilità; gli elicotteri del Patto fuori da 121,5); capitolo 11 (che cosa è cambiato di notte a luci spente); appendice A (nessun tasto nuovo: il tasto 5 delle manette fa una cosa in più) e appendice C riscritta (le frasi per radio, ciò che la cabina mostra, la serie 1 fatta da voi). Volume 2, capitolo E4, **§E4.11.10 nuovo** e i limiti del §E4.11.8 aggiornati; A1 (la regola `segnali_0842`). Volume 3, capitolo 9: corretto il KAL 007 (l'articolo 3 bis è del 1984 ma entra in vigore nel 1998). Glossario e indici.

Gli indici dei volumi elencano tutti i capitoli previsti con le loro
fonti.
