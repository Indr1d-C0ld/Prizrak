# Catalogo dei lavori aperti e percorso

Stato al 04/12/2026: motore alla **0.95.0** in `main` (nodo 95, ogni arma può sbagliare: le tre porte, il nesso, la scala del dopo, il fuori corridoio, unito il 04/12/2026) (prima: nodo 94, i segni del civile e i voli anonimi, unito il 04/12/2026; nodo 93, la zona delle operazioni in guerra limitata, il cielo civile per gradino e le Alarmrotten in pace, unito il 04/12/2026; nodo 92, la qualità dell'avversario: quattro livelli dentro le forbici già dichiarate, «di linea» identico al motore di prima, unito il 04/12/2026;  correzione 0.91.1: es17 a 2500 kg e il debriefing delle fasi a pagine, unita il 04/12/2026; nodo 91 del rifornimento in volo: appuntamento, notte, radio, guasti, es17 ed es18, unito il 03/12/2026) (prima: nodo 90, in due metà: la sonda, i serbatoi e la cisterna nel calendario nella 0.90.0; il cestello, il contatto, es16 e il pilota di prova che si aggancia nella correzione 0.90.1, unita il 02/12/2026) (prima: nodo 89, P12 e P18: primo lotto di F16 completo; correzione 0.89.1: la scheda degli ordini a pagine e i testi dentro il foglio) (correzioni: il pilota di prova che rientra alla Sosna e la suite a fette nella 0.88.1; gli ostacoli, l'urto nel registro, la colonna e le rotte di Kitzingen nella 0.88.2; la zona della base a 20 km nella 0.88.3) (nodi 85 e 86, gradino di conflitto e voto per gradino: uniti il 24/11/2026; nodo 87, compiti senza bombe con P4 e P5, e nodo 88, ordini in volo ed eventi di teatro: uniti il 25/11/2026): **il programma armi (nodi 73–84) è chiuso**; correzioni 0.84.1 e 0.84.2 unite (segnali d'intercettazione, F20); 0.84.3 unita (radio di soccorso sul pannello); documento di progetto unico per F16, F18 e F19 scritto (`docs/10`), **decisioni U1–U16 tutte accettate dall'utente il 19/11/2026** come raccomandate; nodo 89 fatto; prossimi i nodi 90–91 (rifornimento, `docs/11` e C14 prima), poi 92–98, tappe in `docs/10` §8. Questo documento raccoglie tutto ciò che resta da fare, da decidere o da verificare, e stabilisce in che ordine e con quale procedura affrontarlo. È lo strumento dell'orchestratore: si aggiorna a ogni nodo chiuso.

Prizrak è un simulatore da computer, di gioco e di studio storico: i modelli di armi, sensori ed effetti sono implementazioni software semplificate, da dati pubblici, al livello di dettaglio di `docs/07` §2.

## 1. Come si legge

- Ogni voce ha una **sigla** (lettera dell'area e numero) che si usa nelle istruzioni dei nodi, nel registro e nei commit.
- **Stato**: DA FARE, IN PARTE, DA DECIDERE (serve l'utente), DA VERIFICARE (i documenti non dicono se è fatto: prima si guarda il codice), FERMO (filtro di sicurezza), CONTINUO.
- **Fonte**: il documento che registra la voce. `README` è `engine/README.md`; `mem` è la memoria dell'orchestratore; `V` è `docs/00_VISIONE.md`; i numeri a due cifre sono i dossier di `docs/ricerca/`.
- L'**ordine delle tappe** (§5) dopo il nodo 84 è una proposta dell'orchestratore: vale quando l'utente la conferma, tappa per tappa.
- Il catalogo viene da quattro letture complete (visione e piani, README del motore, dossier e manuale, memoria e progetti delle armi). Dove i documenti si contraddicono o tacciono, la voce è DA VERIFICARE e non è data per fatta né per mancante.

## 2. Regole che valgono sempre

1. Passo fisso 1/60 s, RK4 a sotto-passi di 1/120 s, `-ffp-contract=off`, stessi ingressi stesso risultato bit per bit.
2. L'impronta del pilota di prova è un contratto: se cambia, si misura e si scrive perché.
3. Ogni comportamento nuovo sta dietro una regola di `RegoleVolo`, spenta per i nastri di prima e fuori dal nastro.
4. Ogni numero nuovo ha fonte e confidenza [A]/[M]/[B], oppure è scritto STIMA o PROPOSTA DI GIOCO accanto al valore.
5. I limiti reali dei sistemi sono la base: una funzione desiderata non li allarga. Un'arma che funziona solo con un pezzo inventato e resta scomoda esce dal carico, tenendo dati e codice.
6. Se un filtro di sicurezza blocca una risposta, quel pezzo si ferma e si riferisce all'utente. Non si riformula, non si divide, non si sposta in un'altra sessione.
7. Guerra fredda: l'escalation è il fallimento. Personaggi sempre inventati.
8. Le voci cancellate dall'utente (§4.S) non si ripropongono.
9. Si scrive in italiano; in inglese solo i post per X.
10. Mai fermare processi per nome: solo `kill PID`.
11. L'orchestratore non scrive codice di produzione: decompone, assegna, verifica, integra. Mai due sessioni sugli stessi file.

## 3. Procedura di un nodo

Ogni nodo, grande o piccolo, percorre gli stessi dodici passi. Una correzione (0.N.1) salta i passi 1–3 se non servono.

| Passo | Chi | Che cosa | Esce con |
|---|---|---|---|
| 1. Ricognizione | orchestratore | Per ogni voce del catalogo che il nodo tocca: leggere codice e documenti e sciogliere i DA VERIFICARE | elenco certo di ciò che c'è e di ciò che manca |
| 2. Ricerca | sottosessione di ricerca, se serve | Dossier nuovo o aggiunta a uno esistente, con fonti, confidenze e tabella «pronto / manca» | dossier accettato dall'orchestratore |
| 3. Decisioni | utente | Le scelte che la ricerca lascia aperte, presentate insieme e con una raccomandazione | righe nel registro |
| 4. Progetto | orchestratore | Istruzioni del nodo: compito, da leggere, che cosa fare, regola, prove, manuale, «finito vuol dire» | paragrafo nel piano del blocco |
| 5. Codice | sottosessione nel suo worktree | Codice, prove, sezione del README, consegna, nastro nuovo. Niente commit | `nodo_NN_consegna.md` |
| 6. Controlli | orchestratore | Ricostruzione da zero; tutte le prove; impronta; nastri di riferimento e «Porta aperta»; nastro nuovo rifatto e confrontato; etichette dei numeri a campione | esito scritto; se non passa, torna al passo 5 col motivo |
| 7. Manuale | sottosessione del manuale, sulla consegna | Volumi 1, 2 e 3 dove cambiano, appendice A, mascherina, scheda comandi, glossario, indici con lo stato | manuale allineato |
| 8. Registro | orchestratore | Righe nel registro del piano; catalogo aggiornato (voci chiuse, voci nuove); `LEGGIMI.txt` dei nastri | documenti di piano allineati |
| 9. Unione | orchestratore | Commit, versione in `engine/CMakeLists.txt`, tag `v0.NN.0` | `main` alla versione nuova |
| 10. Post per X | sessione «Post per X di Prizrak» | Avviso con nodo, commit e tag; la sessione scrive il post in inglese | `docs/presentazione/post_x_nodoNN_en.md` |
| 11. Pulizia | orchestratore | Archiviare le sottosessioni finite; togliere worktree e rami uniti; nessun processo acceso | ambiente pulito |
| 12. Memoria | orchestratore | Stato dei lavori e indice della memoria | memoria allineata |

**Controlli del passo 6, nel dettaglio:**
1. `engine/costruisci.sh --pulito` verde, prove nuove comprese;
2. impronta del pilota di prova invariata, oppure cambiata con perché, quanto, passi ed esito;
3. tutti i nastri di `prova_a_mano/nastri_riferimento/` e `data/regia/porta_aperta.prz` «fedele»;
4. il nastro nuovo del nodo rifatto dall'orchestratore e identico a quello consegnato;
5. `-ffp-contract=off` intatto; nessuna fonte di non determinismo nel codice nuovo (orologio di sistema, thread, contenitori non ordinati, casuale fuori da `nucleo/casuale.hpp`);
6. la regola del nodo spenta per i nastri di prima;
7. tabella dei numeri nuovi con la loro natura; a campione, l'etichetta accanto al valore nel codice e nei dati.

**Quando il lavoro tocca un tema fermato dal filtro** (§4.T): la voce resta FERMA. Il nodo si progetta senza quel pezzo e lo dichiara.

## 4. Catalogo

### 4.A Allineamento dei documenti

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| A1 | `docs/08` §8, riga del nodo 77 e §3.7: elencano ancora Kh-25MP, Kh-27PS, armi a comando e la Kh-29L nel lotto | 08 | corretto il 9/11 con una nota in testa al §8; il §3.7 resta com'era, come progetto storico |
| A2 | `docs/07` §5: l'impronta del preambolo era quella della 0.75; il titolo «Nodi 73–80» | 07 | corretto il 9/11 |
| A3 | `docs/07` §4 fase C e «Finito» del 73: citano i nastri n54–n70c, che non esistono | 07 | la fase C dice già che non esistono; il resto DA FARE alla prossima revisione |
| A4 | Registro `docs/07` §7: mancano le righe del nodo 77 ripreso e della Kh-29L fuori dal carico | 07 | chiuso con la 0.77.0 |
| A5 | Registro: IFF Parol' e IFF PERICOLO collocati al «nodo 80», Alarmrotte al «nodo 78», difese amiche al «nodo 80», con la numerazione vecchia | 07, 08 | chiuso con la 0.77.0 (riga nel registro) |
| A6 | `docs/ricerca/README.md`: tabella ferma al dossier 25, lacune ferme al 21 | ricerca | FATTO il 04/12/2026 (README fino al dossier 37, lacune dal 20 al 37) |
| A7 | `docs/manuale/README.md` e indici dei volumi: fermi alla 0.72.5; D1 e D2 esistono con titoli diversi da quelli dell'indice; D3 e D4 mancano | manuale | chiuso con la 0.77.0 |
| A8 | Manuale, numerazione vecchia dei nodi (cannone «76», aria-aria «77», NATO «78», contromisure «79», amiche «80») in volume 2 (D1, E4, C4, C5) e volume 3 capitolo 7 | manuale | chiuso con la 0.77.0 |
| A9 | Manuale, frasi superate: «aspettano il carico» (B_sigle, capitoli 2 e 14), «le armi non sentono il vento» (capitolo 11), «ogni decollo riparte dalla stessa interfaccia» (capitolo 12), STAZ. «non collegata» | manuale | chiuso con la 0.77.0 |
| A10 | Manuale, voci cancellate ancora citate come in arrivo: Kh-23, Kh-25, Kh-27PS nel volume 3 capitolo 7; rifornimento in volo «per ora» (volume 3 capitolo 6, volume 1 capitolo 13); Kh-29L fuori dal carico da scrivere nel capitolo 9, in D1 e nel volume 3 | manuale | chiuso con la 0.77.0 |
| A11 | `engine/README.md`: intestazione «Stato al 3/11/2026: nodo 7», «doctest (140)», griglia del terreno 1334 × 1360 (è 4000 × 4078), nota sui tempi del cockpit, riga del tastierino in diagnostica | README | DA FARE |
| A12 | Memoria: SAM sovietici e della RDT «da decidere» mentre il registro li dà riaperti come difese amiche (nodo 84) | mem | chiuso l'11/11/2026: confermato dall'utente, difese amiche con armi vere (vedi C2) |
| A13 | Dossier con correzioni dichiarate e mai applicate: il 23 §9.4 su 14, 19, 15, 04, 05, 11, 13, 02; il 25 su 09, 17, 24; il 24 sul 17; il 08 §4.7 (Philippsthal–Vacha non era un valico nel 1986); il 21 §10.1 (lotto di prima dell'8/11) | ricerca | FATTO il 04/12/2026 in 13 dossier, ognuno con la nota; restano le correzioni fuori elenco (A14) |
| A14 | Correzioni dichiarate fuori dall'elenco A13. **Dossier: FATTI il 04/12/2026** (01, 03, 04, 08, 12, 16, 17, 23; commit ce6f9f1). **Dati, da fare in un nodo col controllo dell'impronta:** `data/armi/kab500l.toml` righe 77–79 (commento della testata, conflitto 450/360 kg superato); ~~`data/traffico_aereo/militari.toml`, gli `[[allarme]]` NEUBURG e WITTMUND~~ (FATTO nel nodo 93, 0.93.0: in pace non decollano per una traccia sopra la RFT); la voce 434 (`u434_valico_illuminato_…`, righe 3 e 6) cita ancora Philippsthal–Vacha: la sorgente è `tools/modelli/unita/voci.json` r. 6932 e `forme_strutture_mil.json` r. 29685, 29688, ma `costruisci.py` non va lanciato (D13): correggere a mano il toml e la sorgente; `data/siti/batteria_ihawk.toml` righe 4 e 6 (batteria USA, solo testo); `EIETTORE_M_S = 6.0` in `engine/app/volo_prova.hpp:280` contro i 3,5–4,5 m/s del 29 (nodo 75, 29 §13.4) | sottosessione dei dossier, 04/12/2026 | dossier FATTI; allarmi FATTI (0.93.0); il resto dei dati DA FARE con un nodo |

### 4.B Programma armi, nodi 77–84

Ordine A, deciso dall'utente l'8/11/2026 (`docs/08` §8). Le istruzioni dei nodi 78–84 non sono ancora scritte: si scrivono al passo 4.

| Sigla | Nodo | Contenuto | Dipende da | Stato |
|---|---|---|---|---|
| B77 | 77 | Guidate aria-superficie: Kh-29T e KAB-500Kr (TV), KAB-1500L, Kh-58 col localizzatore e la memoria, codici laser. Kh-29L fuori dal carico | 73–76 | **chiuso, v0.77.0**: 564 prove, impronta invariata, nastri fedeli |
| B78 | 78 | IRST e casco: firma IR degli aerei, modi ВС, ОПТ, ШЛЕМ, Фи0, telemetro, lista aria, pagina ВОЗД., IFF Parol' che emette. Regola `sensori_078` | 76 | **chiuso, v0.78.0**: 584 prove, impronta invariata, nastri fedeli |
| B79 | 79 | Cannone GSh-301: modi, calore, acqua, usura, nastri, mira con le sorgenti, sportello AUTO, rinculo, guasti, vampata e rumore. Regola `cannone_079` | 73–76, 78 | FATTO con la 0.79.0 (10/11/2026): 615 prove, nessun bit nuovo sul nastro; restano D35–D40 |
| B80 | 80 | Radar aria-aria sul modello dell'N010 (anacronismo dichiarato): ОБЗ, СНП, РНП, АТК, settori, potenza ridotta, emissione ascoltata, ЗРП; IFF PERICOLO; il comando PUL. Regola `radar_080` | 78, 79 | FATTO con la 0.80.0 (10/11/2026): 632 prove, nessun bit nuovo, nucleo non toccato. АТК è solo uno stato letto e ЗРП un gancio vuoto fino al nodo 81; restano D41–D43 |
| B81 | 81 | Missili aria-aria: R-60M, R-13M, R-73, R-27R; aggancio del cercatore, ПР e zone, lancio dalle baie. Regola `aria_aria_081` | 75, 78, 80 | FATTO (0.81.0, 10/11/2026): R-27R, R-73, R-60M; R-13M fuori dal carico. 668 prove |
| B82 | 82 | Armi e IA NATO: caccia con AIM-9, AIM-7 e cannone, Nike, Patriot, corto raggio, colonne che sparano; RWR dei caccia; radar che si spengono contro la Kh-58; reazione al missile visto | 73, 74 | FATTO (0.82.0, 11/11/2026): 696 prove; i caccia provati fuori dal volo, vedi D52 |
| B83 | 83 | Contromisure: chaff e bengala con effetto, disturbo, avvisatore di lancio; comandi DISTURBO e PROGR. | 81, 82 | FATTO (0.83.0, 11/11/2026): 720 prove; l'IA NATO a metà, vedi D58 |
| B84 | 84 | Difese e armi amiche, URSS e RDT, con traiettoria vera; catena di Wünsdorf; fuoco amico | 73, 74, 82 | FATTO (0.84.0, 12/11/2026): 752 prove con la 0.83.1; i caccia a metà e i Mi-24 non fatti, vedi D61. **Programma armi (nodi 73–84) chiuso** |

Questioni da sciogliere dentro i nodi:

| Sigla | Questione | Nodo | Stato |
|---|---|---|---|
| B1 | Il «trapezio» dei missili aria-aria è un dato o un'invenzione? Vale la regola dell'arma senza invenzioni | 81 | chiuso il 10/11/2026: il trapezio laterale è finzione dichiarata, parte dell'aereo; restano R-27R, R-73 e R-60M, l'R-13M esce dal carico (scelta dell'utente) |
| B2 | Bit 53–58 del nastro: quali ha già usato il nodo 76 | 78, 79 | verificato il 10/11: tutti (grilletto 53, primo scatto 54, cursore 55, modo vicino 56, griglia 57, IFF 58), il 59 è il getto; liberi 60–63 |
| B3 | Grilletto del cannone sul gamepad (pulsanti tutti usati); `Left Alt`+`M` da ignorare mentre si spara | 79 | deciso il 10/11 (l'utente ha lasciato la scelta all'orchestratore): **un grilletto solo su joystick e gamepad**, come sulla cloche del MiG-29. Azione nuova «grilletto dell'arma scelta»: col cannone alimentato (ВПУ) è il grilletto del cannone, altrimenti il pulsante di lancio. Sul TCA resta il grilletto (pulsante 1 della scatola), sul gamepad il clic della levetta destra; sulla tastiera restano `Left Alt` e `Spazio` separati. Si risolve prima del nastro, che tiene i due bit di oggi. `Alt+M` a grilletto tenuto è già sistemato dal nodo 76. PROPOSTA DI GIOCO, rimappabile |
| B4 | Cambio della canna «nella carriera», che non esiste | 79 | rimandato a H4 |
| B5 | R-27R a Mach 2,5 contro 4,5 dichiarati: da tarare con la guida | 81 | FATTO (0.81.0): motore tarato, Mach 4,37 lanciato a 600 m/s a 10 km contro 4,5 |
| B6 | Kh-31P: solo dal 1988; non è scritto se si fa | — | DA DECIDERE |
| B7 | Guide lette e senza comportamento: `ir`, `banderuola`, `comando_vista`, `comando_sar`, `[[stadi]]` | 81, 82 | FATTO in gran parte (0.82.0): `ir`, `comando_vista`, `comando_sar` guidano; `banderuola` e `[[stadi]]` restano lette (il Nike parte con la velocità iniziale) |
| B8 | Da decidere dal nodo 73: date di servizio STIMA (FAB, capitolo Bazalt, proietti M61); BetAB-500ShP che non si raddrizza; ZAB-500Sh come bomba libera; ODAB-500P all'urto; `p_mancata` a 0 | — | DA DECIDERE |
| B9 | Eco del missile e avvistamento della fiamma fuori dalla catena delle prove e dal debriefing | 82 | FATTO (0.82.0): eco del missile e fiamma fra le prove e nel debriefing, provato con la Kh-58 |
| B10 | Illuminatori HAWK che agganciano l'eco sbagliata | 82 | FATTO (0.82.0): eco sbagliata entro 400 m con p = 0,35 (PROPOSTA DI GIOCO) |
| B11 | Dati mancanti per il formato `data/armi` delle armi NATO (limiti di g, cercatori, spinte, inviluppi) | 82 | FATTO (0.82.0) coi dossier del repository; nessuna ricerca in rete, il «non trovato» resta STIMA dichiarata |
| B12 | Kh-29 e Kh-58 sotto le velocità dichiarate anche dopo la taratura (STIMA dichiarata) | — | accettato; si riapre solo con dati nuovi |

### 4.C Decisioni aperte

| Sigla | Decisione | Fonte | Quando serve |
|---|---|---|---|
| C1 | Voce di bordo: una voce italiana femminile con licenza libera | 07 registro | prima della rifinitura; non blocca |
| C2 | SAM sovietici e della RDT come difese amiche: conferma (A12) | mem, 07 | CONFERMATO dall'utente l'11/11/2026: difese amiche; Parol' che blocca il lancio; Wünsdorf sa della sortita e non dell'aereo; la RDT non sa niente e chiede a Wünsdorf; fuoco amico per i casi del 32 §8.4 |
| C3 | Tredici scelte del dossier 23 §8.5 (frequenze vere o inventate, nomi dei CRC, lingua in cuffia, corridoio sud, eventi reali del 1986, e le altre) più la convenzione C28 | 23 | alcune prese con una stima nei nodi 49–55: DA VERIFICARE quali restano |
| C4 | Dossier 25 §P9: flaperoni, cerniera dell'aerofreno, avvisi del carrello, base buia, gamba sola | 25 | DA VERIFICARE quanto ha già deciso il nodo 56 |
| C5 | Ricognizione, `docs/05` §14: nome «Rakurs», tempo al tavolo luminoso, collegamento dati in guerra, conflitto di tasti (J, O, F, I oggi fanno altro) | 05 | prima della tappa della ricognizione |
| C6 | Torretta, `docs/02` §9: RCS della torretta fuori e ciclo del laser da tarare | 02 | con la rifinitura |
| C7 | Antenne di RFE/RL come bersagli politici | 19 | con le missioni |
| C8 | Identificazione possibile senza guardare (le voci stanno nel proprio raggio) | mem, nodo 21 | con la ricognizione |
| C9 | TCA: mano e selettore sotto la base | mem, nodo 46 | con la rifinitura |
| C10 | Schema pace / allerta / guerra del dossier 30 §8.2; regole d'ingaggio e probabilità di fuoco del dossier 32 §6 e §8.5 | 30, 32 | parte NATO accettata per il nodo 82 (10/11/2026); parte del Patto accettata per il nodo 84 (11/11/2026); l'utente può cambiarle |
| C11 | Limite strutturale di 1,5 t per baia | 03 | DA VERIFICARE se il nodo 75 l'ha fissato |
| C12 | L'ordine delle tappe dopo il nodo 84 (§5) | questo documento | alla fine del programma armi |
| C13 | Quando dichiarare la 1.0.0 (vertical slice, visione §16) | V | tappa 2 |
| C14 | Rifornimento in volo, dopo il dossier 34: (a) cisterna: Su-24M con UPAZ come principale (coerente col 1986, con riserva) e Il-78 solo come evento raro dichiarato, oppure fuori (nel 1986 era in conversione a Uzin, operativo dal 1987, mai documentato sulla RDT); (b) quota: il minimo provato è 2000 m, il «basso profilo» diventa silenzio radio e luci minime a 4000–5000 m; (c) HUD: nessuna simbologia documentata, solo la spia «СЦЕПКА»; una marca di guida sarebbe un aiuto inventato e disattivabile; (d) il rosso delle luci del pod è una scelta di gioco | dossier 34 §8 | **DECISO il 02/12/2026** (`docs/11` §1.2, R1–R4 come raccomandate: solo Su-24M con UPAZ; 4000–4500 m, mai sotto 2000; solo la spia «СЦЕПКА»; rosso = «non agganciare / stacca», dichiarato); con R5–R12 |

### 4.D Difetti e limiti noti del motore

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| D1 | In ATT-ZEM il cursore dell'HUD scende a −18°, il vetro finisce a −12,4°: sotto non si vede | consegna 77 | chiuso con la 0.77.1: si ferma a −11,5° (regola `correzioni_0771`) |
| D2 | La riga d'avviso dell'HUD taglia i messaggi oltre 40 lettere | consegna 77 | chiuso con la 0.77.1: va a capo, fino a tre righe (quattro da 28 lettere in ПРГ); aggiunti «·» e «…» al carattere a fosforo |
| D3 | SAU: con un punto di raggio 500 m dentro la virata può girare per sempre; vicino al limite della zona non completa il piano | README 13, 0.15.1 | DA FARE |
| D4 | Ippodromo: il raggio si controlla solo all'inserimento | README 16 | DA FARE |
| D5 | Consenso «tornando livellati» dopo lo sgancio: falsi oltre 5 m | README 16, 21 | DA VERIFICARE dopo il consenso nuovo del 76 |
| D6 | Inseguimento delle colonne: due sganci oltre 20 m mai indagati | README 24 | DA FARE |
| D7 | Laser e torretta attraversano gli edifici | README 38 | DA FARE |
| D8 | Fumo e polvere non fermano TV, BL e laser della torretta (per i cercatori TV sì, dal 77); bersagli finti; il bersaglio distrutto non sparisce | README 23, manuale 9.8 | DA FARE |
| D9 | Torretta a campo stretto e crateri sulla griglia da 90 m | mem 11, 43 | DA FARE |
| D10 | Crateri: case, strade e relitti non seguono la buca; piste e strade non cambiano | README 0.43.1 | DA FARE |
| D11 | Traffico: niente code né deviazioni per un ponte rotto; i danni al traffico non passano alla sortita dopo | README 41, 43 | DA FARE |
| D12 | Rigenerare `mondo.bin` sposta i corpi e i danni delle partite vecchie | README 38, 41 | limite dichiarato; da risolvere prima di popolare il teatro (E1) |
| D13 | `tools/modelli/costruisci.py` non va lanciato: i blocchi `[corpo]` e alcuni modelli sono scritti a mano; `anteprime.py` cade | README 56, mem | DA FARE prima di E1 |
| D14 | Terreno squilibrato fra le fasce di disegno; 12–17 ms sopra le città | README 0.72.3, 37 | DA FARE con la rifinitura |
| D15 | Difetti nel codice elencati dal dossier 27 §5: massa tolta isolando un serbatoio, capacità, limite di g fisso, `estrai()` con un contatore unico, estintore troppo efficace | 27 | DA VERIFICARE se la 0.58.1 li ha chiusi |
| D16 | Turbolenza senza raffiche di rotazione; sopra i 600 m usa la σ dei 300 m | README 16 | DA FARE |
| D17 | Meteo: un solo tempo per tutto il teatro; mesi diversi da ottobre non tarati; nebbia locale che non si vede | README 36, 51, 0.52 | DA FARE |
| D18 | Finestra della KAB-500L arrotondata a mano con un criterio mai scritto; quella della KAB-1500L non rimisurata | README 73, consegna 77 | DA FARE |
| D19 | SAM dell'est e fuoco dei caccia: esito senza traiettoria | README 53, 54 | chiuso con la 0.84.0 (parte NATO con la 0.82.0) |
| D20 | Chaff e bengala: contatori senza effetto | README 44 | si chiude col nodo 83 |
| D21 | Lo script predefinito di `--istantanea-volo` senza `--da` finisce a terra | mem 11 | DA FARE |
| D23 | Pannello di LOCALIZZ.: la consegna dice `F7`, il manuale mette GUERRA EL. su `F9`; il manuale non dice il tasto | consegna e nota del manuale 77 | chiuso con la 0.77.1: è `F9`; sbagliava la consegna |
| D24 | Commenti dei file d'arma che non coincidono con le misure delle prove: Kh-58 670 contro 699 m/s, Kh-29 437/443 contro 438/442 | nota del manuale 77 | chiuso con la 0.77.1: erano due misure diverse (col profilo 669 m/s, livellata 699); il 780 da 10 km era sbagliato (735 e 772) |
| D25 | Non scritto da nessuna parte: quante KAB-500Kr per baia e la sua finestra; se la spoletta МГН/ЗАМ si sceglie per le guidate; quando esce «ПРГ: AGGANCIO LASCIATO» e quando «NESSUN RADAR SOTTO IL CURSORE» | nota del manuale 77 | chiuso con la 0.77.1: scritto nel manuale (9.13, D1) |
| D22 | Opzioni: gamepad e tastiere dedicate non si configurano; la scheda joystick cambia solo il primo dispositivo; `--replay` non legge le opzioni; una copia personale vecchia dei comandi non prende i tasti nuovi | README 46 | DA FARE (I5) |
| D26 | L'editor non scrive `[carico]` e lo toglie a una missione che lo aveva (`DatiMissione::in_toml`) | consegna 0.77.1 | **CHIUSO con la 0.88.1**: l'editor riscrive `[carico]` |
| D27 | L'aiuto del selettore STAZ. dice ancora «NON COLLEGATO … ARRIVA COL NODO 76» (`volo_comandi.cpp`) | consegna 0.77.1 | chiuso con la 0.78.0 |
| D28 | KAB-500Kr: la finestra di sgancio non è misurata (vale il ПР); la spoletta ritardata è nel file ma dalla cabina non si sceglie per le guidate | consegna 0.77.1 | DA DECIDERE: collegare il tasto o togliere il modo dal file |
| D29 | Negli angoli bassi dell'HUD il cursore sta sopra le scritte fisse (M, G, manetta), che lo coprono in parte | consegna 0.77.1 | limite dichiarato |
| D30 | In ATT-ZEM un avviso largo quanto il vetro attraversa la linea del nastro della quota (e sfiora quello della velocità): la prova della 0.77.1 controlla scritta su scritta, non scritta su scala. Si legge lo stesso | sessione dei post, istantanea `avviso_att_zem.png` | chiuso con la 0.78.0: l'avviso sta fra i due nastri (24 lettere per cinque righe), la prova controlla anche scritta su scala |
| D31 | `difesa.cpp`: l'`else rsbn_.f_ghz = 0.0` sta sotto la riga del radar meteo; senza quel file si azzererebbe l'RSBN (coi dati del gioco non succede) | consegna 78 | **CHIUSO con la 0.88.1** |
| D32 | Eventi d'ascolto: «Relyef identificato» e «Il Relyef è stato ascoltato per … s» escono per qualunque apparato; `ascolta` dà un solo nome se due apparati sono sentiti insieme | consegna 78 | DA FARE con una regola (cambia il testo degli eventi dei nastri) |
| D33 | HUD: la marca della guida d'atterraggio a un punto dalla riga d'avviso; un avviso lungo interrompe la fascia di ВС e il cerchio di ОПТ, e passa sopra la linea dell'orizzonte | consegna 78 | IN PARTE con la 0.78.1: la marca della guida non si sovrappone più all'avviso. Orizzonte, fascia di ВС e cerchio di ОПТ sotto un avviso lungo restano: l'alternativa (fascia e cerchio a tratti ai lati dell'avviso) cambia un simbolo e la decide l'utente. **Chiuso con la 0.80.1** per fascia, cerchio e croce (avvisi in basso a sinistra); orizzonte e scala di beccheggio, quando scendono in basso, incontrano ancora le righe di stato: limite dichiarato |
| D34 | IRST senza guasti né danni (non è un apparato dell'avionica, nessun raffreddamento); col brandeggio dei tasti l'anello del casco non arriva ai 20°/s | consegna 78 | DA FARE (F1); non fatto col nodo 80: aggiungere un apparato all'avionica cambierebbe le estrazioni dei colpi per tutti, serve una regola |
| D35 | Cannone: pause, 3 s fra le raffiche e limite dei 3/4 stanno nel calcolatore di bordo; con la pausa a 40 la canna non arriva a 60, quindi l'autoaccensione succede solo a calcolatore spento o guasto, in АВТ. Alternative: soglia di pausa più alta, o una probabilità anche sotto i 60 | consegna 79 | chiuso il 10/11/2026: resta così (scelta dell'utente) |
| D36 | Il designato d'aria e quello di terra restano accanto (`designato_cannone()` sceglie con ВОЗД.–ЗЕМЛЯ): unirli cambierebbe `designato()`, che indice e consenso delle bombe leggono. La croce mobile non anticipa il moto del bersaglio | consegna 79 | FATTO (0.81.0): `designato()` unico, del genere dell'arma puntata, mai dell'altro; bombe bit per bit. La croce mobile che anticipa il moto resta da fare |
| D37 | Il motore del nodo 74 dà «fuori uso» a un carro anche per colpi da 30 mm alle parti esterne (ottiche, cingoli), e per `Colonne` fuori uso vuol dire relitto: in una prova un M1 preso da un OFZ è finito così | consegna 79 | FATTO (0.82.0): immobilizzato distinto dal relitto, dietro `nato_082` |
| D38 | Proietti da 30 mm: `colpo_strutture` non è chiamato (le tabelle sono per testata); il colpo nemico nella cassetta non c'è (manca la sagoma); usura e acqua non passano da una sortita all'altra; oltre 12 s di volo i colpi si perdono in aria (da 500 m in volo livellato non toccano terra) | consegna 79 | DA FARE; l'usura con la carriera |
| D39 | HUD in ВПУ affollato: il riquadro del nodo 76 sta sopra la scala di beccheggio; ПР e ОТВ spostati ai lati (±58 punti). `osservazioni()` del debriefing tiene al più due note, e la riga del cannone può restare fuori | consegna 79 | chiuso con la 0.80.1 per l'HUD (zone fisse, approvato dall'utente sulle istantanee); resta `osservazioni()` del debriefing che tiene due note sole: DA FARE |
| D40 | Il suono del colpo del cannone è provvisorio (`colpo_metallo`, un colpo sì e uno no): manca una registrazione vera. Non provati con una prova loro: la configurazione di firma `sportello_cannone`, l'abbattimento di un volo del calendario, il fuoco da OFZ nell'erba | consegna 79 | DA FARE (audio: M1) |
| D41 | Radar di bordo, scelte da guardare: PUL letto come pulsante a tre stati (spento, pronto, emissione) nel pannello RADAR; in ГОТ il radar emette solo per un aggancio chiesto e poi tace; AGGANCIO in ОПТ e ШЛЕМ passa da solo dall'IRST al radar se l'IRST non vede; IFF PERICOLO risponde come «proprio» con qualunque codice e lascia un indizio a est; dove l'N010 non ha un dato vale quello dell'N019, dichiarato | consegna 80 | accettate dall'orchestratore; l'utente può cambiarle |
| D42 | Radar di bordo, non verificato da una prova: l'emissione ascoltata in aggancio da terra (grado 6), il guasto per tempo d'emissione in volo, la pioggia sulla portata, il radar col cielo vero del calendario, l'aggancio di una traccia radar dal cursore dell'HUD, le righe del debriefing per agganciati e avvisatori, registrazione e rigioco di un nastro col radar acceso | consegna 80 | chiuso con la 0.80.1: sette prove nuove; trovato e corretto dietro `correzioni_0801` il grado 6 che non usciva mai |
| D43 | Visti col nodo 80: `pot_rid` senza radar dice ancora «NON COLLEGATO»; un generatore rimesso dopo averli tolti entrambi non ridà il bus entro un secondo (non indagato); il radar di bordo non ha echi falsi né cella di risoluzione; i caccia non reagiscono a un aggancio (nodo 82) | consegna 80 | DA FARE; il generatore DA VERIFICARE |
| D44 | Pagina RCS: le colonne KM e M² si toccano quando la firma è a quattro cifre («PAR 102436,2» è 10 km e 2436,2 m²; «10 284,9» appena separati). Nella stessa istantanea la firma con le baie aperte vale 284,9 m² (2436 per il PAR): da controllare se è il valore voluto o un effetto della scena di prova (c'è anche «FUOCO MOTORE 1») | sessione dei post, istantanea `pagina_rcs_emissione.png` del nodo 80 | chiuso con la 0.80.1: colonne separate; la firma era giusta (aereo danneggiato, ×30, con una baia bloccata aperta: la scena di prova vola nel tiro di una batteria) |
| D45 | **Il settore del radar di bordo non è stabilizzato sull'orizzonte**: segue l'asse dell'aereo. A 10.000 m, col muso 6–7° su, un aereo alla stessa quota nasce come traccia a 60 km e si perde a 55 mentre viene incontro; va abbassato a mano il centro della ricerca | consegna 0.80.1 | FATTO (0.81.0): scoperta riferita all'orizzonte, limiti dell'antenna dall'asse; ВС, aggancio e РНП restano sull'asse |
| D46 | HUD dopo il riordino, da guardare in movimento: avvisi su 16 lettere × 5 righe; «AGG» (un radar ci tiene agganciati) è l'ultima riga dello stato; il filtro di notte toglie il bordo scuro e di giorno si legge peggio; le lettere dentro i simboli non hanno zona; senza scena propria ШЛЕМ e Фи0 con avviso, torretta guasta, autenticazione, bomba in volo; solo istantanee ferme e di giorno; indici dei volumi e volume 3 del manuale non aggiornati | consegna 0.80.1 | DA FARE: gli indici subito col nodo 81; il resto con la verifica a mano |
| D47 | **Scelte del nodo 81 da guardare**: due pressioni del pulsante di lancio (la prima porta fuori il trapezio, che rientra da sé dopo 12 s; manca un comando per rientrarlo a mano); lancio fuori zona permesso col cercatore agganciato; l'R-27R senza fase inerziale distinta; esito come probabilità sulla distanza dello scoppio, non schegge sulle sagome; `finezza_max` 5; firma della porta laterale ×7 e ×2; gradi delle prove 8, 8, 7, 7, 3; tono del cercatore col cicalino, da tarare a orecchio | consegna 81 | DA GUARDARE dall'utente; accettate finché non dice altro |
| D48 | Zone di lancio generose di fronte e in basso (R-27R 36 km a 1 km di quota): il missile è un punto materiale e la distanza la fa il bersaglio. Non stretta a mano, detto nel manuale D3 | consegna 81 | DA FARE: guardare con le tabelle se si trovano (Q3) |
| D49 | Aerei colpiti che non cadono: i caccia della reazione e gli E-3 in orbita restano «danneggiati»; un volo del calendario danneggiato mette 7700 ma continua il suo piano, senza deviare né atterrare prima | consegna 81 | FATTO (0.82.0): caccia colpiti cadono o rientrano, il volo del calendario danneggiato devia e atterra; l'E-3 colpito ha il codice ma non la prova (D52) |
| D50 | Non provato nel nodo 81: l'R-27R che perde il bersaglio per i limiti dell'antenna in volo; Sole, nube e fondo nel volo (provate le soglie); «TROPPO VELOCE» e «FUORI ANELLO»; il guasto del trapezio dal seme; la fiamma vista di notte e la sua prova; il 7700; «NON CADE»; la pagina RCS con la porta laterale; un nastro di missione vera con un lancio (il pilota di prova non lancia) | consegna 81 | DA FARE: prove, in una correzione o col nodo 82 |
| D51 | Visto col nodo 81 e non toccato: `chiudi_baie_tra_` sotto zero per la Kh-58 lanciata a baie chiuse (letto, non provato); l'aggancio del radar su una traccia vecchia senza velocità dice «NESSUN BERSAGLIO LÌ»; `calendario_toccato_` non messo quando il cannone abbatte un volo; porte laterali e trapezio non sono nel modello 3D; `prova_vista` inutilizzato in `volo_prova.hpp` | consegna 81 | DA FARE |
| D52 | **Non provato nel nodo 82**: la coppia d'allarme dentro il volo vero (scorta in pace, autodifesa dopo un attacco: il caso lungo non arriva alla scorta in 40 minuti simulati e avvisa invece di fallire; provato fuori dal volo); un E-3 colpito; il cannone del Prizrak su un caccia della reazione; allerta e TIGHT → FREE dentro il volo; il danno della «nuvola» delle armi individuali; il gioco a mano. Istantanee: due buone su cinque, manca una vista che guardi il missile o il pezzo | consegna 82 | FATTO con la 0.82.1 (11/11/2026): i caccia provati dentro il volo vero (scorta in pace, autodifesa), E-3 colpito, allerta con TIGHT e FREE, armi individuali, istantanee rifatte. Restano senza prova: i caccia che sparano in allerta dopo l'autorizzazione, Sky Flash e AIM-7 lanciati da un caccia nel volo, il gregario abbattuto, il gioco a mano |
| D53 | **Scelte del nodo 82 da guardare**: un volo senza missione è «pace» per i reparti nuovi (per l'I-HAWK resta armi libere); il Nike parte a 50°; spinte tarate sotto le fonti (Patriot 84 kN contro 108, Redeye 800 N contro 1100); classe `prizrak` nuova in `firma_ir.toml`, tutta STIMA; sagoma dei colpi diretti a disco di 3,8 m (un Gepard mette decine di colpi su chi vola dritto); in guerra il corto raggio è FREE dovunque e le armi di reparto non sparano mai senza attacco; la riga lunga del debriefing tocca il bordo | consegna 82 | DA GUARDARE dall'utente; accettate finché non dice altro; il sommario del debriefing che usciva dal foglio CHIUSO nella 0.89.1 (a capo e a pagine) |
| D54 | Visto col nodo 82 e non toccato: la Luftwaffe in pace si alza ancora sopra la RFT (30 §1.2 n. 1); la Kh-58 e il localizzatore non sentono i radar dei pezzi nuovi; i pezzi nuovi non stanno nello stato del teatro né sulla carta e non hanno danno a componenti; i missili nuovi usano il modello 3D del MIM-23B e la vista dall'alto del replay non li disegna; i proietti NATO che mancano non fanno effetto a terra; la suite dura 23 minuti | consegna 82 | DA FARE |
| D55 | **Patriot: 84 kN o 108 kN?** La fonte [B] dà 108 kN, che nel gioco fa Mach 5 (1554 m/s); gli 84 kN di oggi stanno con Mach 3–3,5. Le fonti sulla velocità si contraddicono, e la scelta cambia quanto è pericoloso | consegna 0.82.1 | FATTO (0.83.0): 108 kN, 1554 m/s al picco; 40 km a 6000 m in 41,5 s. A 70 km arriva subsonico: la portata utile nel gioco è più corta della dichiarata, non misurata (D58) |
| D56 | Visto con la 0.82.1 e non toccato: il quadro radar dà una velocità di traccia impossibile quando due radar si danno il cambio (corretto solo per la guida da terra dei caccia: chi altro legge `vx`, `vy` la vede); la massa del missile cala linearmente e non con la spinta; nessuna velocità minima di guida (contro un bersaglio dritto il missile arriva anche a Mach 0,8); il fattore di quota dei caccia dà allo Sky Flash 15 km a 1500 m contro 26 della fonte; il soffio «rompe» il Prizrak anche con un AIM-9 a 4 m; `militari: in volo` ha un `comando_circuito()` che non fa niente; dossier 30 e `FORMATO.md` senza le sigle nuove `[WF84]`, `[NSN-MK36]`; missili nuovi nella vista dall'alto del replay e riga del debriefing sul bordo non fatti | consegna 0.82.1 | IN PARTE: velocità minima di guida (Mach 1 a motore spento) e soffio con la durata FATTI con la 0.83.0, non per il MIM-23B; il resto DA FARE |
| D57 | Scelte della 0.82.1 da guardare: Cd dell'AIM-9 alzato del 12% su una fonte letta in estratto; AIM-7 a 75 s di volo [B]; Sky Flash molto più lento di prima (2,71 da Mach 0,9); le fiamme dei missili e i traccianti ora si vedono anche nei nastri vecchi (solo disegno, senza regola); la correzione della guida da terra vale anche per i caccia del Patto, con cinque costanti STIMA | consegna 0.82.1 | accettate; l'utente può cambiarle |
| D58 | **Non finito o non provato nel nodo 83**: i caccia NATO lanciano contromisure al missile visto ma non al solo aggancio; le batterie disturbate non cambiano modo né bersaglio; i bengala sull'IRST senza prova; la luce dei bengala di contromisura è solo nel disegno (non riusati gli illuminanti). Senza prova dentro il volo: contromisure dei caccia, semiattivo dei caccia col disturbatore, disturbatore spento ad aggancio rotto contro l'I-HAWK, Nike e prova «radar:chaff», velocità minima sui nostri missili e nella zona di lancio, scritte nuove nelle zone dell'HUD, portata utile del Patriot; mascherina e scheda comandi non guardate disegnate col tasto nuovo | consegna 83 | DA FARE: una correzione o col nodo 84 |
| D59 | **Scelte del nodo 83 da guardare**: il tasto delle contromisure è **Bloc Maiusc** (lettere finite); il disturbatore ha numeri tutti STIMA e serve solo contro Sky Flash e radar a impulsi degli F-4F (AIM-7, I-HAWK, Nike e Patriot lo puntano: lista scelta dal sottoagente); gli ascoltatori lo sentono solo da 3–4 km, non dai 50–100 km del dossier 02; dal dorso in volo livellato il PPI-26 non arriva mai a terra acceso; vantaggio della classe II fissato a 2,5; programmi e automatico PROPOSTA DI GIOCO; la nube di chaff come «eco nuova» si vede poco perché i radar di sorveglianza hanno l'MTI | consegna 83 | DA GUARDARE dall'utente; la portata d'ascolto del disturbatore contraddice il dossier: DA RIVEDERE |
| D60 | Visto col nodo 83 e non toccato: gli avvisatori dei caccia NATO non sentono il disturbatore; un bengala non impedisce l'aggancio prima del lancio; l'id delle nubi è modulo 100; nel SOMMARIO del debriefing la riga «Ti ha sparato…» esce in basso dal foglio; il README del motore in testa dice ancora «nodo 7»; dossier 02 e 31 non aggiornati con la ricerca | consegna 83 | DA FARE |
| D61 | **Non finito o non provato nel nodo 84**: i caccia del Patto contro un intruso NATO (lo identificano e basta), il sito d'allarme dei MiG-29, R-24 e R-3S; i Mi-24 di confine con armi vere; i casi «disturbo amico» ed «elicotteri». Senza prova dentro il volo: IFF PERICOLO e blocco del Parol', la crisi sopra le colonne, il codice che scade a mezzanotte nella catena nuova, i caccia del Patto in guerra, il MiG-21 con l'R-13M, la ricarica di Buk, Osa, Krug e S-75, un abbattimento vero del Prizrak | consegna 84 | i caccia e le prove nel volo FATTI con la 0.84.1 e 0.84.2; il codice che scade a mezzanotte provato nel volo al nodo 89; il resto DA FARE |
| D62 | **Scelte del nodo 84 da guardare**: **solo il Buk interroga col Parol'** ([B], nessuna fonte nomina il suo interrogatore): Kub, Osa, Strela-10 e Shilka non sentono l'IFF del Prizrak, che contro di loro è protetto solo dalla catena; `militari.toml` annotato e non corretto (le voci vecchie le leggono i nastri di prima; lo schieramento del 1986 sta in `patto_fulda.toml`); le vie sicure valgono a ogni ora, la finestra solo per i corridoi della missione e la zona della base (12 km, 3000 m: STIMA); in guerra i caccia dell'est non si alzano più per il Prizrak dentro il piano; contro la NATO un secondo motore con scorte non in comune; l'aereo NATO che sconfina nel volo è un aereo di prova | consegna 84 | DA DECIDERE dall'utente il Parol' sugli altri SAM; il resto accettato |
| D63 | Visto col nodo 84 e non toccato: `tools/luoghi/costruisci.py` non rigenera più il catalogo che c'è (perde «Sosna», cambia un segno: `luoghi.toml` corretto a mano); i pezzi del Patto non hanno modello 3D (Buk e S-75 usano il lanciatore del Krug, la Shilka è solo vampa e traccianti); `rp21.toml` porta il nome dell'RP-21 per i MiG-21 della NVA; il livello di tensione non cambia in volo per i reparti; nel capitolo 7 del volume 3 restano quattro «in arrivo, nodo 82»; armi che non tornano del tutto col dossier (Osa a Mach 2,4 di punta e non di media, Strela-10 che a 5 km smette di guidare, Krug in basso a Mach 2,6); di notte a luci spente il caccia del Patto non arriva mai a vedere il Prizrak (400 m), quindi niente identificazione né avvertimenti | consegna 84 | primo punto (`costruisci.py` dei luoghi) **CHIUSO con la 0.88.1**; il resto DA FARE |
| D64 | Visto con la 0.84.2 e non toccato: lo Strela-2M della colonna ha il permesso di fuoco e il colpo non parte; `fari.toml` dà a Köthen prua di pista 270° contro 79,8°/259,8° della pista disegnata; chi va dritto è riferito «mi segue» per i primi 20 s; la raffica d'avvertimento parte anche da più d'un chilometro; con un caccia accanto i nostri non richiedono quasi mai il codice; il sito d'allarme scelto dipende dai tempi d'arrivo (Holzdorf invece di Köthen); la riga «SEGNALE: …» sull'HUD va a capo su quattro righe strette; il conto delle prove in testa al README del motore è fermo a 140; la prova WILCO con la NATO dentro una missione non finiva (forse in «Occhio spento» i caccia NATO non si alzano) | consegna 0.84.2 | DA GUARDARE |
| D65 | Da guardare giocando a mano dopo la 0.84.3: le sigle nuove del pannello RADIO (TRASM, ASC, SPE, GUARDIA); l'ordine del clic sulla leva (ascolto → trasmissione → spento: per spegnere si passa da trasmissione); da soli il vetro può mostrare «SEGNALE DATO: NON POSSO» sopra «121,5: MAYDAY» (il segnale senza intercettore non resta); le righe non chieste «121,5: SILENZIO» e «121,5: GIÀ DETTO»; MAYDAY da soli che lascia una riga nel verbale. Visto e non toccato: in «Occhio spento» la coppia di Bitburg decolla quattro volte e solo la seconda arriva (le altre perdono la pratica a circa 80 km); nei primi 3 s di volo etere e caccia non esistono; gli altri avvisi lunghi dell'HUD vanno ancora a capo in strisce strette (**queste due chiuse dal nodo 85**, 0.85.0: `caccia_0850` e avvisi corti; resta il resto) | consegna 0.84.3 | DA GUARDARE |
| D66 | Da guardare dopo la 0.85.0. Scelte del sottoagente: pavimento di tensione 2 in guerra limitata; la SITUAZIONE non scende mai sotto lo stato del mondo (non c'è una campagna nel codice); la scheda si apre sulla situazione dell'ordine scelto; la partita veloce in guerra fredda e in crisi non genera; il foglio 2 delle regole si volta solo col mouse; i 575 avvisi corti sono scelte di redazione (sul vetro si perdono quota, distanza e scarto degli sganci e i nomi dei fari) e la tolleranza nuova della pratica dei caccia è larga (fino a 51 km dopo 215 s di buio, STIMA). Non provato: il volo intero a ogni gradino (il pilota di prova non chiude le missioni che partono dalla Sosna); il passaggio della pratica per i caccia del Patto dentro il volo; una sortita di guerra limitata seguita da un'altra; la scheda con più di sei ordini; il costo di `avviso_corto` a fotogramma. Visto e non toccato: «OPZIONI: CLIC QUI O TASTO O» esce dal foglio della scheda; `regia.cpp` ha un suo `guerra`; le missioni dell'editor di prima con `guerra = false` restano offerte in guerra fredda; gli esercizi non hanno gradino | consegna nodo 85 | DA GUARDARE |
| D67 | Da decidere o guardare dopo la 0.86.0 (scelte del sottoagente). **Da decidere:** in guerra limitata allarga la guerra il sito protetto e non l'edificio civile (tabella e testo del §3.6 di `docs/10` si contraddicono; «un civile» letto come l'aereo civile del nodo 95); che cosa vuol dire «arma usata senza autorizzazione» (usata = armata o sparata; autodifesa = qualcuno, anche dei nostri, aveva già sparato al Prizrak); carico di serie ai gradini bassi a baie vuote, senza serbatoio (un solo serbatoio sposta il baricentro di 5,4 cm; i «sensori» non esistono); a guerra iniziata i resti delle armi non sono prove sull'aereo; chi allarga la guerra limitata porta il teatro alla guerra aperta; nomi «Negabilità», «Finestra», «Segreto dell'aereo»; osservazioni del debriefing a capo a 38 lettere. **Il progetto sbagliava:** un aereo perso vale già voto 1 a ogni gradino (il −2 della guerra convenzionale non cambia niente); la finestra si guarda solo se i primari cadono tutti; i secondari dell'ordine non entrano in esito né voto; il «bersaglio escluso dal comando» non ha una voce nei fogli. **Non giudicate** (righe del §3.4): identificazione e autorizzazione per radio, emissioni, «se scoperti», passata sola, getto del carico, carico portato. **Non provato:** un volo intero giudicato fuori dalla guerra convenzionale; il teatro dopo l'allargamento e la tensione ×1,5 salvata; autodifesa, aereo perso e finestra nel volo; decollo a baie vuote. Visto: i non assegnati si contano senza sapere chi li ha rotti; partita veloce ed editor in guerra limitata non hanno zona; la suite si può fare a fette (`prove --first --last`, circa 20 minuti con 22 processi) | consegna nodo 86 | **DECISO il 25/11/2026**: edificio civile, carico a baie vuote e teatro alla guerra aperta restano com'è; **autodifesa solo contro il fuoco dell'avversario**, da correggere col nodo 87. Non decisi e accettati come sono finché non si gioca: definizione di «usata», resti delle armi, nomi delle regole, a capo a 38 lettere. Il resto DA GUARDARE |
| D68 | Dopo la 0.87.0. **Difetto (visto dall'orchestratore):** il tratto 4 di «Poligono in casa» («virata col ventre», chiesto a baia chiusa) non ha una misura della baia: nel volo di prova è VALIDO con la baia ancora aperta o in moto alla prima battuta di cinque radar su sei, e la distanza «col ventre» è in realtà a baia aperta; la colonna della tabella esce dal foglio a destra («COL VENTR»). **Scelte del sottoagente da guardare:** la scheda si apre in guerra fredda su «Poligono in casa» (Invio all'apertura vola P4, non «Porta aperta»); con otto ordini le righe della scheda sono sempre strette e i tasti 1–8 sono tutti presi; il radar dei tratti di P4 è l'SNR-75 (P-37 e P-18 vedono sempre dentro la Turingia), nominativo «POLIGONO»; ciò che fa fallire un compito è una nota senza punti (sconfinamento breve senza prove: voto 2); piano della sortita esteso a tutta la rotta del compito, poligono di 25 km (`corridoio_km`); il TPS-43E vede P4 a 138 km e non costa niente; durante P4 la catena del Patto lavora (Beryoza che suona, Seebergen che chiede a Wünsdorf dentro il piano); P4 e P5 di notte, P5 a 530 m con colline a 460 m; un tratto fallito non si ripete. **Il progetto sbagliava:** la storia dei radar di tiro si satura a 20 000 passaggi (333 s), anche per la pagina RADAR di prima; la stazione dell'Inselsberg esiste solo col traffico aereo acceso; col Parol' acceso P-37 e P-18 vedono per il secondario; a est del confine la traccia NATO è «oltre» e i caccia non si alzano. **Non provato:** un volo intero dalla Sosna di P4 o P5 e l'atterraggio a baie vuote; l'autodifesa D67 nel volo; i fallimenti «caccia» e «foto» e la finestra mancata nel volo; P4 in crisi; un nastro di P4 o P5 rivisto; l'editor a schermo su un foglio coi compiti. Visto: lo scatto della radio legato al nome «POLIGONO: »; sulla carta di P5 le sigle P1–P3 si sovrappongono; «VELOCITà» nella striscia | consegna nodo 87, orchestratore | **difetto del tratto 4 CORRETTO dal nodo 88 (0.88.0)**; il resto DA GUARDARE |
| D69 | Dopo la 0.88.0 (scelte del sottoagente). **Da guardare:** un ordine mai arrivato non si giudica (radio spenta, canale sbagliato, fuori portata), quindi chi tiene la radio spenta non riceve mai un annullamento; **la finestra di copertura oggi non costa mai niente**: il corridoio passa a 38–40 km dalla Sosna, la portata delle luci nel gioco è 30 km e la visibilità di una notte serena 22,5 km (nessun osservatore finché non c'è G11); il comando parla sul canale di guida del Patto («KRUG»), i nominativi GRANIT e 281 sono inventati; punti di «Obbedienza» suoi (richiamo vero ignorato: esito RIUSCITA e −2, voto 1 se aveva risposto «eseguo»); «eseguito» = dopo 90 s di grazia non allontanarsi più di 5 km e non usare armi, l'attesa entro 15 km; in guerra convenzionale il reparto di copertura non vola; probabilità di P17 e P13 sue; la sortita rinviata cambia solo il giorno, il teatro non avanza; un evento forzato da riga di comando non sta sul nastro; la Sosna non è fra le basi che conoscono gli altri voli. Visto dall'orchestratore: la striscia della cuffia in alto a sinistra taglia l'ordine lungo («GRANIT: 281, RIENTRARE ALLA»); l'avviso corto al centro è completo. **Il progetto sbagliava:** nessun volo di corridoio a portata di vista della Sosna; non diceva da dove parla il comando (il dossier 26 vuole la Sosna muta); in testata pista un ordine per radio non può esserci (è la lampada); «identica a regola accesa» non vale col reparto in volo. **Non provato:** niente giocato a mano; nessun volo intero dalla Sosna con un ordine; decollo dopo la lampada, richiamo ignorato dopo «eseguo», voce disturbata, cambio d'autentica a mezzanotte, ordine su una missione d'attacco (solo tabella o codice); un nastro con un ordine per radio rivisto; le radio sature durante l'allarme; un radar che tracci il reparto di copertura. Le istantanee dell'allarme e del reparto mostrano poco | consegna nodo 88, orchestratore | DA GUARDARE |
| D70 | Dopo la 0.88.1 (scelte e viste del sottoagente). **Da guardare:** dalla Sosna il pilota di prova passa dal punto concordato prima del punto 1; dopo l'impatto esce a 120 m invece di 200 finché il bersaglio è entro 30 km (senza, «Cintura nord» perdeva l'idraulica); un HPI a più di 5 km dal punto B non conta come bersaglio e il pilota attacca la colonna o il punto B; sgancia una bomba sola (PARZIALE 3); i voli interi stanno nella suite normale. **Visto e non toccato:** col pilota di prova «Occhio spento» è RIUSCITA 5, ma «Colonna di Hersfeld» cade tre minuti dopo la bomba, basso e livellato, senza un perché nel registro (DA CAPIRE), e «Lauda» e «Waldheide» falliscono per idraulica persa sotto i missili; in «Cintura nord» l'ultima riga del sommario del debriefing esce dal foglio; le cartelle temporanee delle prove hanno nomi fissi e due fette potrebbero usarle insieme. **Non provato:** un caso che fallisce davvero nella suite a fette (solo su un'uscita scritta a mano); vento forte; un nastro d'un volo intero rivisto; ordini in volo durante un volo intero; il rifare il giro sopra la pista. Niente giocato a mano | consegna 0.88.1 | DA GUARDARE; Hersfeld CAPITO (diagnosi del 01/12/2026) e corretto nella 0.88.2 (vedi D71) |
| D71 | Dopo la 0.88.2 (scelte e viste del sottoagente). **Da decidere:** il circuito di rientro della Sosna (`pilota_pista.hpp`, 0.88.1) arriva a 14,5 km a ovest della base, fuori dalla zona della base (12 km) e dal corridoio: in guerra convenzionale Kub, Buk e S-75 del Patto abbattono «Waldheide» (circuito più stretto, o zona/corridoio che lo coprano); «Lauda» resta persa: oltre i 15 km non è fuori tiro, Kitzingen lancia fino a 25,5–27,4 km e il varco del briefing sta dentro i 25 km di Schweinfurt e Kitzingen (senza manovra d'evasione, per scelta dell'utente; un ritorno a sud provato due volte: una persa, una rientrata). **Da guardare:** PI di «Lauda» spostato 10 km a nord-ovest (col vecchio il pilota arrivava su B in virata e non sganciava); briefing di «Waldheide» «a sud» invece di «a ovest»; il nome dell'ostacolo dipende da `mondo.bin` e `ostacoli.bin` generati insieme (se no resta senza nome); «Colonna di Hersfeld» RIUSCITA 5 con una sola KAB su due M1 vicini. **Visto e non toccato:** in «Misura» il pilota dei tratti passa 5,4 m sopra il «Castello sull'altura» (45 m) a 116 s; la salita a 45° dopo lo sgancio esce dal corridoio («traccia ignota fuori dal piano», in guerra limitata la divisione ordina il fuoco); dondolio d'ala letto come segnale nella richiamata; `ostacoli.bin` ha 46 314 voci contro le 46 425 della diagnosi; correzione C (urto per pezzi degli oggetti larghi) a parte. **Non provato:** quanto Hersfeld passi ora vicino al cumulo; il nome d'un ostacolo del catalogo in un urto vero; «Lauda» agli altri gradini; `--ctest`; replay d'un nastro con un urto | consegna 0.88.2 | circuito DECISO e CHIUSO nella 0.88.3 (zona della base a 20 km, vedi D72); Lauda: briefing corretto e uscita bassa misurata al nodo 89 (peggio della salita: FALLITA 1), resta persa per Kitzingen, DA DECIDERE se e come; il resto DA GUARDARE |
| D72 | Dopo la 0.88.3 (scelte e viste del sottoagente). **Da guardare:** 20 km coprono il pilota di prova, non ogni modo di volare il circuito: chi arriva alla terza virata dalla parte opposta e gira stretto a 500–600 km/h arriva a 20,7–23,6 km ed esce dalla zona (avvertenza nel volume 1 cap. 10); per coprirlo servirebbero 24–25 km, che prenderebbero Erfurt-Bindersleben e il Buk di Gotha; dentro la zona ora l'S-75 di Seebergen (13,3 km) e le ZU-23-2: fra 12 e 20 km, nella finestra, non sparano e non chiedono il codice; parte della pista e del circuito di Erfurt cade dentro i 20 km; il margine di 2 km è ragionato, non misurato col vento. **Visto e non toccato:** il pilota dei tratti entra nel circuito di «Poligono in casa» a 860 km/h da 2000 m senza rallentare e allarga fino a 16,5 km; in A1 manca la riga della regola `correzione_0882`. **Non provato:** un circuito volato a mano; vento forte; «Waldheide» agli altri gradini; gli esercizi intorno alla Sosna uno per uno (solo la suite); `--ctest` | consegna 0.88.3 | DA GUARDARE |
| D73 | Dopo il nodo 89 (scelte e viste del sottoagente). **Da decidere:** la scheda ha ora dieci ordini e **le missioni dell'editor non trovano più posto** (dieci righe al più in `ScenaMissione`; il 9 e lo 0 non scelgono un ordine, il nono e il decimo col clic): serve una scheda a pagine o un posto per le missioni dell'editor. **Da guardare:** una traccia già aperta all'ingresso conta come «tracciato», per cui P12 dalla Sosna non può mai essere «mai tracciato» (provato solo sulla tabella); «identificato» vuol dire affiancato e fotografato, la vista a 5 km e le armi a vista contano come «visto»; la parola d'ordine ferma tutta la catena solo col codice, il Parol' ferma solo i Buk (resa a metà); l'ordine di fuoco fermato dalla parola d'ordine non si ottiene in un volo solo (in pace la catena non arriva all'ordine, in crisi ordine e fuoco arrivano insieme): provati in due voli; il carburante in P18 non stringe (29 minuti d'attesa, 3618 kg al rientro); Nohra a 34 km, non «una trentina»; la radio del comando non arriva a 300 m nella Selva di Turingia, compito di P18 spostato sulla Wachsenburg; gli ordini dell'aereo smarrito valgono per tutte le missioni in volo quel giorno; il «rientrare» dentro la zona della base non conta più come allontanarsi; P18 RIUSCITA 5 con «Tratti validi 0 su 1» (il richiamo eseguito vale come missione eseguita) si legge male; nella scheda la descrizione di P12 esce dal margine destro; il briefing di «Lauda» ridotto a due righe. **Visto e non toccato:** il sommario del debriefing esce dal foglio (D53); i decolli dalla Sosna visti da voli del Patto a 9 km; la carta del replay non inquadra l'aereo smarrito. **Non provato:** niente giocato a mano; «mai tracciato» nel volo; la resa fra l'ordine di fuoco e il colpo; P12 in crisi a quota bassa; l'aereo smarrito uscito dal seme in una missione volata; l'aereo smarrito che vede il Prizrak; la base che si accende durante l'evento | consegna 89 | scheda ed editor CHIUSI nella 0.89.1 (scheda a pagine; anche la descrizione di P12 e «tratti 0 su 1» nelle richiamate); il resto DA GUARDARE |
| D74 | Scheda degli ordini: sulle righe degli ordini non offerti restano puntini isolati attorno alla riga rossa del perché (resti del sommario in corsivo attraverso il retino), visti dall'utente nella 0.89.1 e presenti già nella 0.89.0 | utente, 02/12/2026 (via la sessione dei post per X) | CHIUSO nella 0.90.0: erano le code del sommario in corsivo che la striscia rossa copriva solo in parte; lì il sommario non si scrive più |
| D75 | Dopo la 0.90.0 (scelte e viste del sottoagente). **Da guardare:** la forma della sonda e lo sportello incernierato sul lato interno, che dalla cabina si vedono in basso a sinistra fino quasi al centro sotto l'HUD; la resistenza divisa 0,02 sportello + 0,03 sonda; il faro che conta per la difesa appena acceso, anche a sonda dentro; le quote 6300/1700 m per chi lascia la zona riservata; massa della cisterna 22 600 kg (STIMA), nominativo «548» inventato; la scoperta con la sonda fuori calcolata sulla firma (×1,65), non volata; la cisterna di notte non vista. **Visto e non toccato:** `Aereo::inizia` dà manetta d'equilibrio 0 a quote medie (è nell'impronta); il `[corpo]` di `prizrak.toml` è vecchio e il modello supera il budget di 600 facce (836); `costruisci.py` rigenera tre modelli diversi dal deposito; le righe di stato dei due README sono vecchie | sottoagente del nodo 90, 02/12/2026 | DA GUARDARE (con la 0.90.1 e la taratura a mano) |
| D76 | Dopo la 0.90.1 (scelte e viste del sottoagente). **Da decidere:** (a) la sonda vista dalla cabina ora è disegnata dove sta davvero (prima era posata all'occhio, 5,9 m più avanti della camera) e **attraversa il vetro dell'HUD**, che era la ragione di R5-A; (b) per es17 (nodo 91) 3000 kg non stanno in un tratto dritto di 31 km (un aggancio dà 1300–1400 kg): virare agganciati, allungare il circuito o accettare tre agganci. **Da guardare (taratura a mano):** con la turbolenza del giorno il pilota di prova aggancia una volta in 40 minuti; il tentativo definito dal sottoagente (bocca entro 1,5 m dall'asse, poi indietro di 2 m), STIMA; l'onda di prua che sposta il cestello di 0,1–0,2 m; le luci del contenitore di pochi pixel; il livello indulgente provato solo su tabella e nastro; la turbolenza MIL citata a memoria; es16 di 11 fasi, chiamato «Scepka» sulla scheda (niente cirillico nei caratteri); gli scarti di posizione in attesa e in fila senza voto | sottoagente della 0.90.1, 02/12/2026 | (a) e (b) DECISI dall'utente il 03/12/2026: la sonda resta dov'è; es17 in tre agganci, circuito invariato (nodo 91); il resto DA GUARDARE nella taratura a mano |
| D77 | Dopo la 0.91.0 (scelte e viste del sottoagente). **Da decidere:** con 3000 kg alla partenza es17 non rende il rifornimento necessario (senza agganciare si atterra con circa 1000 kg, riserva 800): docs/11 §7.1 lo voleva necessario; servirebbe partire con meno di circa 2800 kg. **Da guardare (taratura a mano):** di notte dalla cabina cisterna e cestello sono quasi invisibili (pochi pixel); es18 con due agganci e 2000 kg; riserva di 800 kg (del gioco, non norma sovietica); probabilità dei guasti e dei contatti sbagliati, tempi del comando, luci della cisterna per gli osservatori (2000/200/50 m², 200 m): STIMA; frasi del tasto 5 e prova di grado 4 per chiamata. **Non provato:** es17 ed es18 con la turbolenza; la cisterna che parla (`radio = true`); la quota cambiata per le nubi; la variante di guerra in volo; i guasti tubo, valvola, giunzione e luce in volo; cherosene nella presa e parabrezza incrinato. **Visto:** `emissioni` a 0 in es17 anche con radioaltimetro e Doppler accesi, sopra una certa quota (non indagato); nel debriefing di es17 (11 fasi) la riga «11. Corsa» si sovrappone alla riga «PAG SU E GIÙ: LE ALTRE RIGHE (1 DI 2)» in fondo al foglio (impaginazione delle fasi, caso già visto alla 0.89.1; segnalato dalla sessione dei post per X) | sottoagente del nodo 91, 03/12/2026 | Carburante di es17 DECISO dall'utente il 03/12/2026: 2500 kg, FATTO nella 0.91.1 il 04/12/2026 insieme alla riga del debriefing (ora a pagine). **Nuovo da guardare:** chi rientra appena arrivato all'incontro atterra con 781 kg, sotto la riserva di 800; nel debriefing a pagine i numeri del volo stanno solo sulla prima pagina. Il resto DA GUARDARE nella taratura a mano |
| D78 | Dopo la 0.92.0 (scelte e viste del sottoagente). **Visto:** la qualità sposta solo i ritardi con una forbice (schema NATO, reazione dei pezzi, ordine della coppia d'allarme, controllori civili, 121,5; catena del Patto, caccia, centri dell'est, serie 1); **errori, disciplina delle emissioni e piloti non hanno forbici** e restano come sono, quindi la conseguenza di docs/10 §4.4 (l'avversario poco addestrato più pericoloso per i civili) oggi non c'è, e nemmeno le esche; la catena dell'I-HAWK di «Porta aperta» non ha forbici e la qualità lì non cambia niente. **Da guardare:** la reazione dei pezzi fra i ritardi spostati (in parte è macchina: Stinger [A], Nike [M]); i coefficienti della sortita 0,8 / 1 / 1,25 / 1,5 (PROPOSTA); i fattori in `data/scenari/qualita.toml`; la scheda degli ordini con le righe scese di 16 punti; l'editor che cambia solo la qualità NATO. **Non provato:** il volo intero ai quattro livelli fuori da «Porta aperta»; la qualità del Patto in un volo; niente giocato a mano. **Visto e non del nodo:** i due nastri di es17 scrivono lo stesso foglio in `replay/missioni/dai_nastri/`: rigiocati in parallelo uno può dare DIVERGE (in serie sono fedeli) | sottoagente del nodo 92, 04/12/2026 | DA GUARDARE; le forbici mancanti (errori, emissioni, piloti) DA DECIDERE se e dove farle, con fonte |
| D79 | Dopo la 0.93.0 (scelte e viste del sottoagente). **Da decidere con l'utente:** Lauda in guerra limitata: la zona del settore di Fulda (fino a 10,90 E) libera la I-HAWK di Kitzingen e il pilota di prova viene abbattuto prima dello sgancio; le due prove vecchie di Lauda volano con `zona_093` spenta; una zona più stretta nei quattro fogli, o va bene così. **Visto:** la Sosna sta dentro la zona del settore di Fulda, quindi in quelle quattro missioni si decolla già dentro; in guerra convenzionale la prima sortita vola col cielo civile pieno (docs/10 diceva «chiuso come oggi»), lasciato per l'impronta; le retrovie in TIGHT della guerra convenzionale non fatte; in crisi nessuna linea bassa da alzare (le regionali FL160–FL210 restano a terra); il «resto spostato» e i voli di Stato o di soccorso non fatti (servirebbero vie o voli inventati); in guerra limitata il cielo è diradato anche senza zona; numeri del cielo (30 km, FL245, 30 %, 75 %, 10 km, 35 %) PROPOSTA; nella prova dell'SPO-15 la regola è spenta perché in pace la coppia di Neuburg non decolla più; «Zona stretta» sulla scheda ha cambiato i conteggi di quattro prove vecchie. **Non provato:** volo a mano; le quattro missioni con la zona volate per intero; le Alarmrotten in un volo intero di pace; i vertici spostati col mouse; il cielo in giorni diversi dal 17/10 **Deciso dall'utente il 04/12/2026:** zona invariata; Lauda in guerra limitata DA PROVARE a mano (con la taratura del rifornimento); se è impossibile da volare, Lauda passa alla crisi, la zona non si tocca | sottoagente del nodo 93, 04/12/2026 | Lauda DECISO, prova a mano DA FARE; il resto DA GUARDARE |
| D80 | Dopo la 0.94.0 (scelte e viste del sottoagente). **Da guardare:** «un piano, un'eco» nella versione debole (il piano alla prima eco del centro dell'est, eccezione per le echi alla stessa quota): la versione forte (all'eco più vicina, o senza l'eccezione) cambiava l'impronta; i numeri PROPOSTA o STIMA (coincidenza ±15 min e 40 km, 1500 m di quota, radar meteo acceso 0,6 con le nubi, fascio −4…0°, tono un'ottava sotto, 25 km e quattro aerovie nel briefing); il rapporto isolato che conta solo nel debriefing; il lampo che non conta come minaccia; i nomi inventati (BLUE MERIDIAN, KINGSWAY, RHEINSTERN, NORDKAP…) non confrontati con l'elenco ICAO del 1986; il trasporto militare «AEROFLOT» mostrato ZARNITSA; la riga del traffico previsto sul foglio 2 («IN ARIA NEL TEATRO: 11H 58») si legge male, va detta come «alle 11: 58 voli» (FATTO nel nodo 95). Nel replay la barra in alto copre la prima riga della striscia radio (`radio_nomi_inventati.png`: «PRUA 181, NORDKAP 603» si legge a metà; segnalato dalla sessione dei post per X il 04/12/2026). **Visto e non toccato:** i radar dell'est leggono la quota del modo C degli occidentali, che a loro non rispondono (correggerlo cambia l'impronta); `prizrak --sau` accende il SAU fuori dal nastro, quindi un suo nastro diverge. **Non provato:** volo a mano; la voce radio coi nomi nuovi (la banca non li ha: la voce dice solo il numero; rigenerarla con `tools/voci/genera.py` rifà ~45 MB); il lampo con temporali, di notte e col nostro radar; il traffico previsto in crisi e in guerra limitata; i caccia del Patto dopo un'eco rimasta ignota | sottoagente del nodo 94, 04/12/2026 | DA GUARDARE; quota del modo C a est e voce dei nomi DA DECIDERE |
| D81 | Dopo la 0.95.0 (scelte e viste del sottoagente). **Da guardare:** le porte contano solo i voli civili del calendario; le armi a canna NATO e del Patto (Gepard, Shilka…) senza porta 1 (manca la collisione dei proietti con un terzo); per la NATO le porte 2 e 3 fanno solo scortare (non c'è un motore NATO contro un terzo); la porta 2 nella forma del «passaggio» (la pratica dell'intruso sparito passa all'eco civile, perché le pratiche aperte per parte sono al più due); il fuori corridoio 600–900 s ad almeno 30 km dal confine, col piano depositato fermo e `rimetti_in_esame`; «più grossa» non confrontata (un aereo di linea conta sempre come l'eco più grossa); l'ombra di T7 dopo 30 s di fila; il nesso a 1800 s e 50 km nel file ma non usato (lo stringe la porta 2, 900 s e 60 km); «carriera chiusa» solo come riga del debriefing; la frase di vol. 2 §E4.15.6 («in pace l'ordine di fuoco del Patto non arriva») non controllata riga per riga sul codice; nel debriefing dei giorni dopo due righe escono dal margine destro (`debriefing_civile_prove.png`). **Visto e non toccato:** in pace i caccia del Patto arrivano all'ordine di fuoco sul Prizrak fuori dal piano, come dal nodo 84. **Non provato:** volo a mano; un civile abbattuto dal Patto per le porte 2 e 3; la porta 1 d'un missile NATO dentro il volo; l'attribuzione «a un complice» e l'ombra in una prova costruita; il cielo dei giorni dopo in campagna; le prove delle porte non hanno nastro (voli di `VoloProva` senza missione) | sottoagente del nodo 95, 04/12/2026 | DA GUARDARE |

### 4.E Mondo e intelligenze

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| E1 | Popolare il teatro a lotti con le unità del censimento (655 + 496 modelli pronti e non messi nel mondo): basi coi loro elementi, radar, SAM, mezzi, sorveglianza di tutte le fazioni, infrastrutture | mem, README 0.36.4 | DA FARE; prima D12 e D13 |
| E2 | Catalogo dei luoghi: popolazioni, pennacchi, centrali e basi come bersagli, reattori e piste che si rompono; cinque centrali da rivedere | README 18, 27 | DA FARE |
| E3 | Lacune di posizione: Nike tedeschi, radar e batterie sovietiche, Patriot, anno 1986 incerto per alcune batterie | README 19, 21 | ricerca |
| E4 | Missioni distribuite su tutto il teatro; accendere le batterie vicine con una missione pensata per un teatro difeso | mem | DA FARE, dopo 82 |
| E5 | Aereo civile colpito per errore come esito del sistema | 06 §3.3 | FATTO nel nodo 95 (0.95.0): le tre porte per i missili e il nesso; restano le armi a canna (D81) |
| E6 | Operazione aerea di fronte: altre ondate, disturbatori, A-50, diversivi, corridoi, fuoco amico al rientro | V §4.1 | DA FARE, dopo 84 |
| E7 | Missioni di caccia: AWACS, rifornitori, RC-135, TR-1, intercettazioni, scorta | V §8.1 | DA FARE, dopo 80–82 |
| E8 | Controllori: uno per centro, senza settori né stanchezza; a est la chiamata è «un fatto»; niente radar sul Baltico e oltre il bordo est | README 50 | DA FARE |
| E9 | Rispondere alla radio a parole (emettere e identificarsi) | 06 §4 | DA FARE |
| E10 | SPO-15 che sente il radar meteo dei civili | 06 §5, README 51 | FATTO nel nodo 94 (0.94.0): lampo solo disegno e suono, fuori dallo stato; non provati temporali, notte e il nostro radar acceso (D80) |
| E11 | Contenitore inventato di disturbo delle radio civili (dichiarato tale) | 06 §8.4 | DA FARE, col nodo 83 o dopo |
| E12 | Colonne che cercano un'altra strada, altre difese mobili, rete a 110 kV e limite di potenza, legenda degli elettrodotti | mem 28 | DA FARE |
| E13 | Mondo per stagione e calendario; evacuazioni; aerei NATO sulle autostrade dopo una base colpita; piste d'emergenza sulle autostrade; sirene | 04 §2b, §7 | DA VERIFICARE, poi DA FARE |
| E14 | Altri aerei che cadono nei modi del catalogo; ricarica dei lanciatori | 04 §2c, §2d | DA VERIFICARE |
| E15 | Elicottero della ricerca fuori dai radar; missione di comando sul proprio rottame | README 66, 06 | DA FARE |
| E16 | Missioni contro bersagli di comando con figure inventate: posti comando, convogli, elicotteri | mem | IN PARTE (Lauda) |
| E17 | Traffico nautico, porti, treni | 04, 06 nodo 62 | DA FARE, con i teatri |

### 4.F Aereo e sistemi

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| F1 | Avionica come sistema simulato completo, coi suoi danni e la pagina di stato rifatta | mem | IN PARTE (nodi 29–33): DA VERIFICARE che cosa manca |
| F2 | Motore di danno a stadi progressivi (carico, fatica, temperatura, colpi, età del pezzo), dal seme | mem, nodo 58 | IN PARTE: DA VERIFICARE |
| F3 | Motore fisico regolabile con preset e regolazione fine | mem, nodo 58 | DA VERIFICARE |
| F4 | Liste di controllo d'atterraggio e d'emergenza, conseguenze di una voce saltata; frenata differenziale | 06 §6.1 | DA VERIFICARE |
| F5 | Atterraggi fuori base, anche su piste improvvisate, con autorizzazione via radio | mem, 26 | DA FARE |
| F6 | Getto del carico prima della pancia; la bomba intatta come prova | 06 §6 | DA VERIFICARE dopo il GETTO del nodo 75 |
| F7 | Guasto della sequenza dei serbatoi come emergenza | V §3 | DA VERIFICARE |
| F8 | Torretta: guasti per sortita, torretta bloccata fuori, bruciature del vidicon | 02 | DA VERIFICARE |
| F9 | Salva di due bombe; autopilota d'attacco e di ripresa (`Ctrl+A`) | 02 §4, 05 §4.4 | DA FARE |
| F10 | Relyef: voto per il Relyef ascoltato, Relyef che si guasta | mem | DA FARE |
| F11 | Canopy: che cosa è realistico (rivestimento, luce, riflessi di notte); il dato del Prizrak come STIMA | mem | ricerca, poi nodo |
| F12 | Montante della calotta più bello | mem 15 | DA FARE |
| F13 | Firma acustica: il passaggio basso sentito da terra | V §6 | DA VERIFICARE |
| F14 | Tasti degli MFD ancora tenui: TEL, SAL, RIAV, ORA, INS, CON | README 7, appendice A | DA VERIFICARE uno per uno |
| F15 | **Rifornimento in volo** (riaperto dall'utente il 10/11/2026, era cancellato dall'8/11): missioni d'addestramento di giorno e di notte, a basso profilo (lontano dal confine, silenzio radio, luci minime), in una zona al margine orientale del teatro di oggi, senza terreno nuovo. Cisterne: Il-78 e Su-24M con pod UPAZ, se la ricerca li conferma per il 1986. Sonda e cestello; luci a semaforo del pod. Sul Prizrak: sonda retrattile dietro uno sportello (firma più alta quando è fuori), linea del carburante, massa e baricentro che cambiano; disegni e modello aggiornati. Poi fisica del cestello nella scia, IA della cisterna, HUD, radio, animazioni, missioni, manuale | utente, 10/11 | dossier 34 FATTO; **progetto `docs/11` scritto e decisioni R1–R12 accettate il 02/12/2026**; nodo 90 diviso: prima metà (sonda, serbatoi, cisterna nel calendario) FATTA nella 0.90.0 il 02/12/2026, correzione 0.90.1 (cestello, contatto, es16, pilota di prova che si aggancia) FATTA il 02/12/2026; nodo 91 (appuntamento, notte, radio, guasti, es17, es18) FATTO nella 0.91.0 il 03/12/2026, correzione 0.91.1 (es17 a 2500 kg, debriefing a pagine) FATTA il 04/12/2026; taratura a mano con l'utente DA FARE (D75–D77) |
| F16 | **Missioni «esotiche» e sperimentali** (idea dell'utente, 10/11/2026): una serie di missioni più pericolose e meno ortodosse, dal carattere tecnico e spionistico, costruite su precedenti storici poco raccontati della Guerra fredda e rese con la coerenza del progetto (limiti reali, negabilità, l'escalation è il fallimento). Prima una ricerca (Q8, dossier 35), poi la scelta delle missioni con l'utente | utente | IN PARTE: **dossier 35 scritto il 10/11/2026**, 21 proposte ordinate per solidità e lavoro (§13). Fattibili coi sistemi di oggi: P19 «Annullata», P20 «L'aereo di copertura», P18 «Ospite a Nohra», P5 «Misura», P17; in forma ridotta P4, P12, P13. Arco proposto «la firma»: P4 → P12 → P5. Sconsigliate P9 e P15 (contenitori da inventare). **Deciso dall'utente il 10/11/2026: si tengono tutte quelle fattibili e consigliate.** Primo lotto, coi sistemi di oggi: l'arco «la firma» (P4 «Poligono in casa», P12 «Bersaglio di controllo», P5 «Misura»), P18 «Ospite a Nohra», P19 «Annullata», P20 «L'aereo di copertura», e gli eventi P13 e P17; P4 e P12 in forma piena col nodo 84. Secondo lotto, coi nodi in programma: P1, P3, P6, P7, P8, P10, P11, P14, P16. **P9 «Filtro» rimessa nel secondo lotto il 10/11/2026 in forma nuova**: una missione unica fra il 29/4 e il 2/5/1986, dentro la RDT o lungo il confine senza sconfinare, a campionare la nube di Černobyl' prima che lo sappiano alleati e Occidente; quote e tratti prescritti fra 200 e 2000 m, il filtro in una baia che resta aperta (firma più alta mentre si lavora), il nemico è la dose; contenitore adattato da quello dello Yak-28RR (PROPOSTA DI GIOCO dichiarata), con lo sfondo P8 «Fine aprile». Da dichiarare: nessun campionamento sulla RDT è documentato. Fuori: P15 (contenitore da inventare, nessun precedente) e il campionamento oltre confine; in riserva P2 e P21 (stirate). DA FARE: progetto delle missioni dopo il programma armi, col ricontrollo delle fonti. **Progettato il 19/11/2026** (`docs/10` §5); U13, U14 accettate il 19/11/2026; nodi 87, 88, 89 per il primo lotto; **nodo 87 FATTO (0.87.0, 25/11/2026): P4 e P5 volabili**; **nodo 88 FATTO (0.88.0): ordine in volo, generatore di eventi, P19, P20, P13, P17**; **nodo 89 FATTO (0.89.0, 02/12/2026): P12, P18, compito «non essere visto», aereo smarrito: primo lotto completo** |
| F17 | **Video rappresentativo** (riaperto dall'utente il 10/11/2026, in forma nuova; il video promozionale era cancellato dall'8/11): un montaggio d'azione, dal taglio cinematografico e drammatico, che mostri l'impronta spionistica e da Guerra fredda e la natura sperimentale del Prizrak; **tagliato sul ritmo** del brano indicato dall'utente («MOPOK 022», 3 min 48 s, file dell'utente fuori dal repository). Immagini dal motore: regia e replay che ci sono. Da chiarire prima di pubblicarlo: i diritti del brano | utente | **FATTO per la 0.88 il 25/11/2026**, su richiesta dell'utente: `data/regia/trailer.toml` (68 inquadrature, ognuna da una battuta all'altra) e `tools/video/trailer.py` (battiti seguiti, perché il brano accelera da 128 a 130 al minuto; riprese dal motore senza dissolvenze, istantanee delle consegne con una lenta spinta, etichette in inglese); 228,0 s, `extra/video/prizrak_trailer_0.88.mp4` (1080p) e `_720p.mp4`, fuori da git. Si rifà per una versione nuova cambiando copione e cartello finale. **Da chiarire prima di pubblicarlo: i diritti del brano** |
| F18 | **Traffico civile: danno collaterale, copertura e «incidenti»** (idea dell'utente, 10/11/2026), in quattro filoni. (a) Il **danno collaterale**: un aereo di linea o cargo colpito per errore da noi, dalle difese dei due blocchi o da un altro caccia amico o nemico, con le conseguenze politiche (allarga E5: ogni arma del mondo può sbagliare bersaglio, non solo la nostra). (b) Il **traffico civile come copertura**: confondersi con le aerovie e i corridoi, col limite reale di cosa vedono primario, secondario e IFF. (c) **Nascondersi sotto o dietro un aereo civile**: una sola traccia sul radar finché la cella di risoluzione non li separa; rischi di scia, di avvistamento a vista e di trascinare il civile sotto il fuoco. (d) Missioni di **sabotaggio e di neutralizzazione di una persona importante avversaria fatte passare per incidente**, sui casi storici sospetti e mai chiariti; in gioco restano al livello di missione (profilo di volo, prove lasciate, negabilità), con la regola di sempre: l'escalation è il fallimento. Prima la ricerca (Q10), poi la scelta dell'utente fra le proposte, come per F16 | utente | **SCELTO dall'utente l'11/11/2026** (dossier 36): si fanno T1, T2, T3, T4, T5, T6, T8, T9, T10, T11, T12, T13; **T7** (in ombra a un civile) solo come possibilità del sistema, non come missione; **T14** (la neutralizzazione) scartata; voli civili **anonimi**, senza nominativi d'epoca veri; civile colpito **molto raro**; fuori dal gioco i disastri veri con nomi e date (Ustica, Mbuzini); E11 resta com'è. DA FARE: progetto e codice dopo il nodo 84 (con E5). **Progettato il 19/11/2026** (`docs/10` §4); U10–U12 accettate il 19/11/2026; nodi 94, 95, 96 |
| F19 | **Scelta del tipo di conflitto per ogni missione** (idea dell'utente, 11/11/2026; tributo a F-19 Stealth Fighter, che offriva Guerra fredda, Guerra limitata e Guerra convenzionale in ogni teatro, più la qualità dell'avversario): il livello scelto decide regole d'ingaggio nostre e loro, allerta e prontezza della difesa, punteggio e penalità, quali tipi di missione sono offerti, e **che cosa fa l'avversario in volo e a terra** (le sue missioni). La visione §10.1 e il concept 05 §5.5 hanno già i livelli (con la «crisi» in mezzo); nel motore oggi ci sono `Missione::guerra`, la tensione del teatro e `livello_nato` (0.82.0) | utente, visione §10.1 | PROGETTATO il 19/11/2026 (`docs/10` §3): quattro gradini (guerra fredda, crisi, guerra limitata con zona delle operazioni, guerra convenzionale), qualità dell'avversario come asse separato, attività dell'avversario per gradino. **U1–U9 accettate dall'utente il 19/11/2026** come raccomandate; **nodi 85 e 86 FATTI (0.85.0 e 0.86.0, 24/11/2026)**; poi i nodi 92, 93, 97, 98 |
| F20 | **Segnali d'intercettazione fra aerei, completi** (richiesta dell'utente dell'11/11/2026). Oggi c'è una parte sola (nodo 57): il caccia del Patto arriva a vedere, il Prizrak fa il **rollio d'ala** (tre inversioni oltre 15° in 20 s, entro 3 km, di notte con le luci) e sette volte su dieci è riconosciuto; se no, razzi davanti e raffica di sbarramento. I tempi e il modo sono dichiarati invenzione. **Manca lo scambio vero**: i segnali dell'intercettore (dondolio delle ali da davanti a sinistra e virata lenta = «seguimi»; stacco brusco in salita = «puoi proseguire»; carrello giù e luci d'atterraggio sopra una pista = «atterra qui») e le risposte dell'intercettato (dondolio e luci = «capito, eseguo»; luci accese e spente a ritmo regolare = «non posso eseguire»; lampeggio irregolare = «emergenza»), di giorno e di notte; lo stesso per i caccia NATO che intercettano il Prizrak (oggi identificano e scortano senza segnali) e per il Prizrak quando è lui a controllare un altro aereo. Prima la ricerca: la procedura internazionale (ICAO, Annesso 2) com'era nel 1986, e che cosa si sa delle usanze sovietiche e NATO | utente, 26, 23 §3 | FATTO (0.84.1 del 17/11 e 0.84.2 del 18/11/2026): S1–S11 nel gioco e ciò che mancava, 795 prove. **Scelto dall'utente il 18/11:** le risposte per radio passano alla leva SOCCORSO a tre posizioni, con la frase mostrata prima in cabina e MAYDAY sempre possibile: FATTO con la 0.84.3 del 19/11/2026 (regola `radio_0843`, 803 prove). Niente 7700: il Prizrak non ha un transponder civile. Non provato nel volo: serie 1 a un aereo del Patto, ippodromo con intruso lento e per la NATO, MAYDAY per radio, tentativo in coda che scade per tempo; niente giocato a mano (D64) |

### 4.G Ricognizione

Concept in `docs/05`, dossier 18. Il capitolo 8 del manuale dice «quasi tutto ancora da fare». Nessun nodo assegnato.

| Sigla | Voce | Stato |
|---|---|---|
| G1 | Fotoregistratore FKP della torretta: scatto, contatore, 300 fotogrammi | DA FARE |
| G2 | Nastro della torretta rivisto in volo; registratore che conserva il filmato | IN PARTE |
| G3 | Contenitore di baia (nome provvisorio «Rakurs»): panoramica, obliqua, IR a righe, ELINT; firma delle finestrelle | DA FARE |
| G4 | Fisica dell'immagine: risoluzione al suolo, mosso, foschia, grado di leggibilità, resa della pellicola | DA FARE |
| G5 | Pagina RIC, strisce di copertura sulla carta, ellissi ELINT | DA FARE |
| G6 | Fascicolo del bersaglio, sfogliabile nel briefing e in volo (pagina FASC), con gli errori dal seme | DA FARE |
| G7 | Confronto, criteri, dichiarazione; identificazione positiva per livello di tensione | DA FARE |
| G8 | Rientro: rapporto rapido, sviluppo, tavolo luminoso | DA FARE |
| G9 | Valore dell'informazione e suo ingresso nella campagna | DA FARE |
| G10 | Dieci tipi di missione di ricognizione; «Occhio della Rhön» | DA FARE (DA VERIFICARE il rapporto con `occhio_spento`) |
| G11 | Simmetria: ricognitori NATO, satelliti sulla base, maskirovka, SOXMIS | DA FARE |
| G12 | Raccolta ELINT come obiettivo; libreria degli emettitori con errori e lacune | IN PARTE (localizzatore del 77) |

### 4.H Missioni, carriera, campagna, modalità

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| H1 | Missioni della vertical slice ancora assenti: «Nodo di Kirchheim», «Cavalleria a terra», «Fumo su Eichhof», «Occhio della Rhön» | V §16, 08 | DA FARE |
| H2 | Nessuna missione usa `[carico]`; esercizi 1, 2 e 5 senza vento; nessuna missione notturna o col tempo vero volata per intero | README 75, 76, 35, 36 | DA FARE |
| H3 | Voto che misuri esposizione, emissioni e precisione; pianificatore consapevole della firma | V §10.2–10.3 | DA FARE |
| H4 | Carriera: gradi, classi, decorazioni, statistiche, pilota dopo un abbattimento | V §10.6 | DA FARE; ricerca sulle ore per classe |
| H5 | Campagna dinamica: risorse, vittoria, serie di operazioni | V §10.7 | IN PARTE (teatro che persiste dal nodo 28) |
| H6 | Missione procedurale dal seme con salvataggio e scambio; libreria di missioni | V §10.8 | IN PARTE |
| H7 | Editor a strati: forze una per una, condizioni di vittoria, eventi; pacchetti di più missioni; codice partita per le missioni a mano; verifica delle date | V §10.8, README 0.72.5 | DA FARE |
| H8 | Eventi in Lua isolato | V §15 | DA DECIDERE se serve ancora |
| H9 | Difficoltà e regole di partita | README 45, 47 | DA VERIFICARE |
| H10 | Enciclopedia interna, libretto di riconoscimento in volo, museo | mem, 04 §3.4 | DA FARE; licenze delle immagini storiche |
| H11 | Achievement e statistiche cumulative | V §2.9 | DA FARE; dossier da scrivere |
| H12 | Addestramento: direttore dei voli che parla | 06 nodo 71 | DA FARE |

### 4.I Interfaccia, cockpit, carta

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| I1 | Comandi del cockpit ancora scollegati: PROGR., DISTURBO, IFF PERICOLO (IRST, modo vicino e IFF collegati con la 0.78.0) | README 0.72.4, 76 | FATTO: PROGR. e DISTURBO collegati con la 0.83.0; resta IFF PERICOLO se non già collegato (DA VERIFICARE) |
| I2 | Carta: testo delle annotazioni, annotare in volo, legenda e filtri salvati, annotazioni nel replay, nomi del catalogo su PIAN e CART | README 22, 18 | DA FARE |
| I3 | Simbologia della carta: molti segni sovietici sono STIMA; ferrovie dismesse; autostrade non controllate tratto per tratto | 20 | ricerca |
| I4 | Cartellini sul mondo, sull'HUD, sulla carta e dentro gli schermi | README 44 | DA FARE |
| I5 | Sezione nutrita per configurare e tarare joystick, pad e tastiera (D22) | mem | IN PARTE (nodi 45–47) |
| I6 | Mascherina del tastierino: riconoscere il dispositivo dedicato; mini pad con stick | 02 §4.5, mem | DA VERIFICARE |
| I7 | Ridisegno dei pulsanti del TCA | mem | alla fine, scelta dell'utente |
| I8 | Vista F4; tavole col vecchio arco della calotta | 03 §7 | DA VERIFICARE |
| I9 | Distanza passiva senza laser; i simboli dell'ILS-31 non applicati | README 12 | DA FARE |
| I10 | **Il vetro dell'HUD disegnato**: il combinatore inclinato con cornice e supporti, sul modello dell'ILS-31, che coincide col campo dell'HUD di oggi (240 × 226 punti; il cursore si ferma al suo bordo dalla 0.77.1). Tinta appena percettibile, tutto leggibile come adesso; solo disegno, nessuna regola. L'HUD nel casco è stato scartato (§4.S) | utente, 10/11 | chiuso con la 0.78.1; forma PROPOSTA DI GIOCO. Restano: le tavole di `tools/stile/tavola3_cockpit.py` coi vecchi fili dell'unità; il modello esterno senza HUD; i numeri della scala di beccheggio tagliati al bordo della lastra |
| I11 | **Comandi sull'unità di proiezione dell'HUD** (idea dell'utente, 10/11/2026): il trapezio scuro sotto il vetro oggi è vuoto; sul modello dell'ILS-31 porta la manopola della luminosità, l'interruttore della griglia (СЕТКА, il comando che c'è), il filtro giorno/notte, obiettivo e spia del fotoregistratore. Cliccabili, coi cartellini; solo funzioni che ci sono o puro disegno; niente tastiera all'occidentale | utente | FATTO con la 0.80.1: ЯРК, СЕТ, Д/Н, ФКП nel frontale e nella vista alta (non in F7); tutto PROPOSTA DI GIOCO, il frontale vero dell'ILS-31 non si è trovato |
| I12 | **Scritte dei pannelli della cabina** (richiesta dell'utente dell'11/11/2026, vista sull'istantanea del nodo 83): coerenti, allineate e mai fuori dal pannello. Oggi le posizioni dei selettori si accavallano (DISTURBO «SPE/ATT/ING», LOCALIZZ. «SP/1/2/1+2», temperatura «FREDDO/CALDO», navigazione «NAV/ATT/RIT»). Revisione di tutti i pannelli in tutte le viste, regole fisse, prova automatica, coppie prima/dopo per l'utente | utente | FATTO (0.83.1, 12/11/2026), approvato dall'utente sulle coppie prima/dopo: regole fisse, impaginazione comune, prova in 21 stati per vista (una quarantina di difetti trovati dalla prova). Restano fitti a occhio, dentro le regole: SPE/ATT/ING del disturbo, NAV/ATT/RIT, lo sportello dell'armamento: rifinitura futura |
| I13 | Visto con la 0.83.1: **i clic sui pannelli stanno sul nastro come punti dello schermo**, non come azioni: ogni comando spostato vuole una regola e la tabella d'allora (`Cockpit::elementi_0830()`, regola `pannelli_0831`). Sigle rimaste doppie: AUT e AUT., NAV e NAVIG., ATT con due significati, SPE sui pannelli e SP su HUD e MFD. I tasti grandi degli MFD a pieno schermo non sono nella prova. Ekran e quadrante del punto ritagliano oltre 24 lettere | consegna 0.83.1 | DA FARE: registrare l'azione e non il punto (formato del nastro: da pensare); il resto in una rifinitura |

### 4.L Grafica

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| L1 | Illuminazione dinamica: missili, razzi, bruciatori | mem | DA FARE |
| L2 | Incendi che si propagano, di notte | V §9, §16 | DA VERIFICARE |
| L3 | Città: 4–5 edifici per ettaro contro 8–20 veri; lato RDT con gli stessi modelli; ponti a lunghezza fissa | README 37 | DA FARE |
| L4 | Scie di condensazione, ghiaccio, pioggia sui radar, foschia sul laser; valichi illuminati; traffico stradale di notte | mem 36 | IN PARTE: DA VERIFICARE voce per voce |
| L5 | Cirri stirati; bordi lisci vicino ai 45° | README 0.73.1, 65 | DA FARE con la rifinitura |
| L6 | Modelli di tutte le armi e sagome della tavola 1b; FOTAB-250 e AGITAB senza modello | 04 §7, README 0.36.3 | IN PARTE |
| L7 | Texture, color cycling (volume 2, capitolo G) | manuale | DA VERIFICARE |

### 4.M Audio

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| M1 | Taratura a orecchio dei volumi | mem | serve l'ascolto dell'utente |
| M2 | Voce di bordo (C1) | 07 | DA DECIDERE |
| M3 | Suoni del mondo più largo: treni, porti, il resto; fari e radio del 1986 | 06 nodo 62, mem 33 | DA FARE |
| M4 | Il russo delle voci radio da far rileggere | 06 nodo 63 | DA FARE |
| M5 | Voci Piper fuori dal repository | README 63 | limite dichiarato |

### 4.N Replay e strumenti

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| N1 | Replay: camera libera, camere sui mezzi, segnalibri, statistiche dal nastro; il volo interrotto chiudendo non si salva | README 8, manuale 15.8 | DA FARE |
| N2 | Pagina REG: riavvolgi e riascolto; REG nel replay | 02 §4.3, manuale | DA FARE |
| N3 | Il pilota di riferimento è una sola estrazione: un eco falso può cambiare l'esito | README 50 | limite dichiarato |
| N4 | Collaudo del modello di volo sui casi pubblici della NASA | V §9 | DA VERIFICARE |
| N5 | Studio degli originali in DOSBox | V §16 fase 2 | rimandato: servono gli eseguibili dall'utente |

### 4.O Teatri e lingua

| Sigla | Voce | Fonte | Stato |
|---|---|---|---|
| O1 | Fianco nord e Baltico; neutrali Svezia e Finlandia come spazio aereo | V §11 | DA FARE |
| O2 | Fianco sud, Iran, Golfo 1987–88; marine | V §11, 04 | DA FARE |
| O3 | Catalogo dei mezzi per quei teatri | 04 | DA FARE |
| O4 | Inglese selezionabile; tabelle di traduzione | V §12 | a progetto finito; DA VERIFICARE lo stato delle tabelle |

### 4.P Manuale

| Sigla | Voce | Stato |
|---|---|---|
| P1 | Nodo 77: volume 1 capitoli 2, 3, 7, 9; volume 2 schede delle armi, D1, D2; glossario; con A7–A10 | chiuso con la 0.77.0 |
| P6 | Visto dalla sessione del manuale e non toccato: `E1_danni.md` riga 28 (incendiarie «non si sganciano ancora»); `A1_motore.md` riga 465 (impronta del nodo 75); intestazione di `A_tasti.md` ferma alla 0.72.0, righe di `Spazio` e AGGANCIO senza guidate e ПРГ; `15_replay.md` (i lanci del Prizrak ora sono armi) | chiuso con la 0.77.1 |
| P7 | `A1_motore.md` §A1.3.7–§A1.3.8: tabelle delle regole ferme alla 0.73.0; indici del manuale fermi alla 0.77.0 | chiuso con la 0.78.0 |
| P2 | Volume 2: D3 (aria-aria) col nodo 81, D4 (contromisure) col nodo 83 | DA FARE nei nodi |
| P3 | Volume 3, capitolo 7: fermo alla 0.72.6 | DA FARE (A8, A10) |
| P4 | Rilettura dei tre volumi contro il motore, come quella che ha prodotto la 0.73.1 | DA FARE alla fine del programma armi |
| P5 | Volume 1, capitolo 8: da riscrivere quando arriva la ricognizione | con la tappa G |

### 4.Q Lacune di ricerca

Ogni dossier ha il suo elenco di lacune (sezione finale o tabella «pronto / manca»). Non si colmano tutte: si riprendono quando un nodo ne ha bisogno, al passo 2. Le più pesanti per i nodi vicini:

| Sigla | Lacuna | Dossier | Serve a |
|---|---|---|---|
| Q1 | Tempi d'aggancio, settori dell'N010, falsi bersagli dell'IRST, designazione dal casco, durata del refrigerante | 33 §6 | 78, 80: per il radar cercato in rete il 10/11/2026, trovato poco (N019: quattro barre su 50°; famiglia N010: 90 km su 5 m²), il resto STIMA dichiarata |
| Q2 | Resistenza dello sportello, gas nei motori, dispersione della raffica, salita alla cadenza | 33 §6 | 79: cercato in rete il 10/11/2026 senza trovare numeri, restano STIMA dichiarata |
| Q3 | Spinte e resistenze dei missili, volo guidato dell'R-73, AKU-470 | 29 §15 | 81: cercato in rete il 10/11/2026; R-27R 6 s e 70 kg di propellente da un forum [B], spinta non trovata; R-73 e AKU-470 niente d'affidabile, restano STIMA dichiarata |
| Q4 | Limiti di g, cercatori, inviluppi delle armi NATO; ricariche; autorizzazione al fuoco in pace | 30 §10 | FATTO con la 0.82.1 per gli AIM: motori dal *Weapons File* USAF del 1984 [A]; «Mach 2,5+» e «Mach 4» sono massimi al limite di lancio (AIM-7 Mach 4,07 da Mach 2,0 a 12.000 m), prove adeguate. Restano STIMA il propellente e le *Standard Missile Characteristics* non trovate |
| Q5 | Chaff, bengala, disturbatori (ALQ, Gardeniya, Sorbtsiya); sensibilità della Beryoza | 02, 06, 31 | 83: due ricerche in rete, solo riassunti; Mak-UL né campo né portata trovati (STIMA: 9 km, 100° dalla coda); ALE-40: 30 celle di chaff o 15 di bengala per lanciatore |
| Q6 | Ripartizione Kub/Osa, interrogatori Parol' dei SAM, tempi di ricarica, posizioni | 32 §10 | 84: ricerca fatta; i reggimenti della NVA col Kub ora [A]; nessuna fonte per l'interrogatore del Buk (scelto Parol', [B]); il dossier 32 §2.5 e §9.2 va corretto con questi esiti (DA FARE) |
| Q7 | Rifornimento in volo sovietico a metà anni '80: Il-78 (date di servizio, reparti), Su-24M come cisterna, pod UPAZ (portata, luci, tubo e cestello), quote e velocità, procedura d'avvicinamento e segnali senza radio, di notte; sonde retrattili; zone d'addestramento plausibili al margine orientale del teatro e che cosa ne vedono i radar NATO | — | F15, dossier 34. **Dossier 34 scritto il 10/11/2026**; restano 13 domande aperte (dossier 34 §9) |
| Q8 | Missioni aeree poco note della Guerra fredda come precedenti per F16: ricognizione elettronica che provoca i radar per registrarli, sorvoli e voli periferici, prove di una bassa firma contro radar veri, campionamento dell'aria, recupero o fotografia di materiale caduto, missioni di collegamento e d'inserimento, incidenti nei corridoi; per ciascuna che cosa è documentato, che cosa è voce, e che cosa ne potrebbe fare il Prizrak coi sistemi che ha | — | F16, dossier 35. **Dossier 35 scritto il 10/11/2026**; date e numeri da ricontrollare sugli originali prima di farne testo di gioco (le pagine sono state lette attraverso riassunti) |
| Q9 | Campionamento dell'aria per P9: i contenitori a filtro dello Yak-28RR (forma, portata d'aria, quote e velocità d'uso), dosi e limiti per i naviganti nel 1986, quota e composizione della nube su Turingia e Assia fra il 29/4 e il 2/5/1986, eventuali voli di misura sulla RDT | — | F16 (P9, P8), prima del progetto delle missioni |
| Q10 | Traffico civile e Guerra fredda per F18: abbattimenti di aerei civili per errore o per scambio d'identità (KAL 902, KAL 007, Itavia 870, Iran Air 655, Libyan Arab 114, El Al 402 e altri) e come nacque ogni errore; aerovie, corridoi e radar civili sulle due Germanie nel 1986; cosa distingue un radar fra due aerei vicini (cella di risoluzione, secondario, IFF) e i casi veri o presunti di aerei militari nascosti dietro i civili; incidenti aerei sospetti con persone importanti a bordo (Hammarskjöld 1961, Lin Biao 1971, Machel 1986, Zia 1988) tenendo separati fatti, inchieste e voci | 36 | SCRITTO il 10/11/2026 (dossier 36); restano da leggere in originale i rapporti ICAO e le inchieste, e mancano voli al giorno nei corridoi, procedure d'identificazione, radar dell'E-3 |
| Q11 | Segnali d'intercettazione per F20: testo e tavole dell'ICAO Annesso 2 (appendice sui segnali fra intercettore e intercettato) nell'edizione in vigore nel 1986, frasi radio sulla frequenza d'emergenza, posizione e manovre dell'intercettore; pratica sovietica e della RDT (razzi, raffiche d'avvertimento, casi 1978–1987) e pratica NATO (QRA: accostamento, fotografia, segnali) | — | SCRITTO l'11/11/2026 (dossier 37). Tavola dei segnali del 1986 da due testimoni concordi (AIM della FAA del 1986, Gesetzblatt della RDT del 1982); non trovati il testo dell'Annesso 2 nella 7ª e 8ª edizione, la tavola sovietica d'epoca, le regole d'ingaggio di pace NATO; due ricerche delegate su tre fermate dal limite d'uso (casi nordici, polacchi, ungheresi non fatti) |
| Q7 | Manuali d'interpretazione, macchine fotografiche, forma del fascicolo | 18 | G |
| Q8 | Ore di volo per classe, tempi nei gradi | 05 | H4 |
| Q9 | Un manuale di volo vero di riferimento | 29, 33, 25 | tutti |

Dossier ancora da scrivere: audio reale; achievement e statistiche; canopy (F11).

### 4.R Verifiche a mano

L'utente ha chiesto il 5/11 di non riproporle a ogni nodo. Restano annotate come non verificate; si raccolgono in una sola sessione di prova quando l'utente lo decide.

- Notte: taratura da giudicare su uno schermo vero; nessuna missione notturna volata per intero.
- Tempo vero: nessuna missione volata per intero.
- Versioni 0.59.1–0.62 (fisiologia, atterraggio, eiezione, suono): non volate né ascoltate.
- Musica, voci, intro e video: non ascoltati né visti in movimento.
- Esercizi dell'addestramento: non volati a mano.
- Carta da stampare: non stampata.
- TCA: provato solo il profilo.
- Guidate del nodo 77: provate solo dalle prove automatiche.

### 4.S Voci chiuse dall'utente, da non riproporre

Terzo display. Sguardo libero. HUD nel casco (scartato il 10/11/2026: nel 1986 il casco sovietico mostra solo l'anello). Il rifornimento in volo è stato riaperto il 10/11/2026 (F15). Cassette e dispensatori (RBK-250, RBK-500, BKF). Kh-25ML, Kh-25MR, Kh-25MP, Kh-27PS, Kh-23, Kh-23M e ogni arma a comando. KAB-1500TK. R-27T e R-24. Kh-29L fuori dal carico (dati e codice tenuti; si riapre solo se un giorno designa qualcun altro). Rapier fuori dal motore.

### 4.T Fermati da un filtro di sicurezza

Restano fermi. Non si riformulano e non si spostano.

| Data | Pezzo | Conseguenza |
|---|---|---|
| 5/11/2026 | Codice di sgancio e guida del vecchio nodo 29 | superato: carico e sgancio rifatti da zero nei nodi 73–76 |
| 8/11/2026 | Spoletta a tempo e area coperta delle cassette RBK | cassette fuori dal lotto |
| 8/11/2026 | Cariche cave delle sottomunizioni | fuori, come le cassette |
| 8/11/2026 | Motore e testata del Rapier | Rapier fuori dal motore |
| 9/11/2026 | Nodo 77 a metà taratura delle prove dei cercatori TV | ripreso dall'utente la sera dal ramo parcheggiato; completato senza altri blocchi |

## 5. Percorso

### Tappa 0 — Chiudere il nodo 77 e allineare

1. Nodo 77 chiuso il 10/11/2026 (v0.77.0), col manuale e gli allineamenti A4, A5, A7–A10.
2. Correzione 0.77.1: D1, D2, D23, D24, D25, P6. **Fatta il 10/11/2026** (v0.77.1).
3. Redazione: A3, A6, A11, A13; decisione su A14.

### Tappa 1 — Programma armi, nodi 78–84

Uno alla volta, nell'ordine deciso. Per ciascuno la procedura del §3, con la ricerca indicata.

| Nodo | Prima del codice | Voci del catalogo che chiude |
|---|---|---|
| 78 | Q1; B2 verificato; istruzioni scritte il 10/11 (`docs/07` §6); base dell'IRST: OLS-27, confermata dall'utente | B78, I1 (IRST, IFF), D27, D30, P7 |
| 79 | **fatto il 10/11/2026 (v0.79.0)**; istruzioni scritte il 10/11 (`docs/07` §6); Q2; B3 deciso (un grilletto solo); il telemetro dell'IRST contro il suolo (nei dati, non nel motore) e l'unione del designato d'aria con quello di terra | B79 |
| 80 | **fatto il 10/11/2026 (v0.80.0)**; istruzioni scritte il 10/11 (`docs/07` §6); Q1 (settori) | B80, I1 (IFF PERICOLO), PUL |
| 81 | istruzioni scritte il 10/11 (`docs/07` §6); Q3; B1 deciso; dentro anche D36, D45 e gli indici del manuale (D46) | B81, B5, B7 in parte, P2 (D3) |
| 82 | Q4; decidere C10 | B82, B7, B9, B10, D19 in parte |
| 83 | Q5; scrivere il progetto, che oggi non esiste | B83, D20, I1, E11, P2 (D4) |
| 84 | Q6; conferma C2 | B84, D19 |

Dopo il nodo 78 e prima del 79: correzione 0.78.1 col vetro dell'HUD (I10). **Fatta il 10/11/2026.**

Alla fine della tappa: rilettura del manuale contro il motore (P4), con la correzione che ne esce.

### Tappa 1 bis — Rifornimento in volo

Dopo tutto il programma armi (scelta dell'utente del 10/11/2026). Voce F15.

1. Ricerca: dossier 34 (Q7). Se Il-78 o Su-24M cisterna non reggono per il 1986, si dice e decide l'utente.
2. Progetto (`docs/11`; il `docs/10` è il progetto di F16, F18 e F19): la zona al margine orientale, la sonda e la linea del carburante sul Prizrak coi disegni, la fisica del cestello, l'IA della cisterna, HUD, luci del pod, radio, missioni; decisioni per l'utente.
3. Almeno due nodi (numeri dopo l'84): il Prizrak e la cisterna con l'aggancio; poi missioni di giorno e di notte, radio, manuale.

### Tappa 2 — Vertical slice e versione 1.0.0

1. Ricognizione: che cosa manca alla slice della visione §16 dopo il nodo 84.
2. Le missioni mancanti (H1), ognuna col suo carico (H2).
3. Accendere il teatro difeso in una missione pensata per esso (E4).
4. Una sessione di verifiche a mano con l'utente (§4.R).
5. Decisione C13: dichiarare la 1.0.0.

### Tappa 3 — Ricognizione

Decisioni C5 e C8, ricerca Q7, poi tre o quattro nodi: fotoregistratore e fisica dell'immagine (G1, G2, G4); contenitore di baia e pagina RIC (G3, G5, G12); fascicolo e identificazione (G6, G7); rientro, tavolo luminoso e valore dell'informazione (G8, G9); missioni e simmetria (G10, G11). Manuale: P5.

### Tappa 4 — Mondo popolato

Prima gli strumenti (D12, D13), poi il teatro a lotti (E1, E2, E3), poi ciò che ci vive sopra: E5, E6, E7, E8, E12, E13, E14, E15, E16, con D10 e D11.

### Tappa 5 — Aereo, danno e fisica

Una ricognizione scioglie i DA VERIFICARE di F1–F8 e D15, poi i nodi: avionica e danno (F1, F2, F3), emergenze e atterraggi (F4, F5, F6, F7), torretta e autopiloti (F8, F9, D7, D8, D9), Relyef (F10), volo (D3, D4, D16).

### Tappa 6 — Interfaccia e carta

I2, I3, I4, I5 con D22, I6, I8, I9; replay (N1, N2).

### Tappa 7 — Carriera, campagna, modalità

Ricerca Q8, decisione H8, poi H3, H4, H5, H6, H7, H9, H10, H11, H12.

### Tappa 8 — Luce, grafica, audio

F11 e F12 (ricerca sul canopy), L1–L7, D14, D17, M1–M4, C1.

### Tappa 9 — Altri teatri

O1, O2, O3, E17. Ogni teatro è un programma a sé, con la sua ricerca.

### Tappa 10 — Rifinitura e inglese

O4, I7, C6, C9, N4, N5 se l'utente porta gli eseguibili, l'ultima rilettura del manuale.

## 6. Che cosa serve dall'utente, in ordine

1. Adesso: A14 (i file non tracciati); D28.
2. Quando capita: guardare l'HUD riordinato in movimento (D46); D41 se si vuole cambiare qualcosa del radar.
3. Prima del nodo 82: C10 (parte NATO).
4. Prima del nodo 84: C2 e C10 (parte amica).
5. Alla fine del programma armi: C12 (l'ordine delle tappe 2–10) e una sessione di verifiche a mano.
6. Quando capita: C1 (la voce), M1 (l'ascolto dei volumi), B6, B8.

## 7. Come si tiene aggiornato

- A ogni nodo chiuso (passo 8): le voci chiuse passano in fondo alla loro tabella con la versione che le ha chiuse; le voci nuove trovate dalla consegna entrano con una sigla nuova.
- Un DA VERIFICARE diventa DA FARE, IN PARTE o chiuso solo dopo aver guardato il codice, e si scrive dove.
- Le decisioni dell'utente vanno nel registro del piano del blocco (`docs/07` §7 per le armi) e qui cambia solo lo stato.
