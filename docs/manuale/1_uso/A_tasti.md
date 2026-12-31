# Appendice A — Tutti i tasti

*Stato: i comandi nel gioco alla versione 0.104.1 (15/12/2026), riletti contro `data/comandi/comandi.toml` e il codice. L'ultimo tasto nuovo è `Alt+S` (la sonda, 0.90.0); alla 1.15.0 la sezione TELEMETRIA del quaderno; alla 1.14.0 `L` a terra apre il quaderno del pilota (le note in fondo). È il documento di riferimento dei tasti e si aggiorna a ogni modifica: una
prova (`prove_comandi.cpp`) fallisce se un tasto di `data/comandi/comandi.toml` non è qui. Le colonne «Nel file» sono i nomi da
usare in quel file per cambiare un tasto. I comandi previsti dai concept e non ancora nel gioco sono nei capitoli 7, 8 e 9.*

**La tastiera italiana.** I tasti valgono per posizione, come su una tastiera americana, con qualunque disposizione e col num lock
acceso o spento. Le lettere, i numeri e i tasti funzione sono al loro posto; la punteggiatura no, e le tabelle dicono il tasto
italiano accanto a quello americano. La manetta: `=` è il tasto `ì` e `-` è il tasto `'`, i due a sinistra di Backspace. Il `+`
italiano è `]` (la vista a destra) e il `-` italiano è `/` (l'interrogazione IFF): attenzione, **emette**. Il `+` e il `-` del
tastierino sono il campo della torretta. La mascherina, con le scritte italiane, li mostra tutti (capitolo 2, §2.13).

## In volo

### Pilotaggio

| Tasto | Nel file | Che cosa fa |
|---|---|---|
| Freccia su, `Up` | `cloche_avanti` | spinge la cloche: il muso scende |
| Freccia giù, `Down` | `cloche_indietro` | tira la cloche: il muso sale |
| Freccia a sinistra, `Left` | `cloche_sinistra` | rollio a sinistra |
| Freccia a destra, `Right` | `cloche_destra` | rollio a destra |
| `,` | `pedale_sinistro` | pedaliera a sinistra |
| `.` | `pedale_destro` | pedaliera a destra |
| `=` (italiana: `ì`) | `manetta_piu` | più manetta, finché è tenuto |
| `-` (italiana: `'`) | `manetta_meno` | meno manetta, finché è tenuto |
| `Tab` | `postbruciatore` | postbruciatore acceso o spento |
| `H` | `orizzonte` | autopilota: torna all'orizzonte e lo tiene |
| `Q` | `quota` | autopilota: tiene la quota di adesso. Rotta e cerchio si comandano dalla pagina SAU (capitolo 3, §3.4) |
| `R` | `riparti` | fuori missione: riparte dopo uno schianto. Sulla scheda degli ordini, due volte: guerra nuova, teatro intatto. Nel briefing: torna al piano dell'ordine. Nel debriefing: rivede il volo. Nel replay: riprende il volo da lì. In missione, in volo, non fa niente |

### Torretta

| Tasto | Nel file | Che cosa fa |
|---|---|---|
| `T` | `torretta` | fuori o dentro (4 s). Appena uscita guarda avanti e 20° in basso, finché non la si comanda |
| `A`, tastierino `.` (`Keypad .`) | `asservire` | la riporta a riposo: avanti e 20° in basso. Sulla scheda degli ordini apre l'addestramento (capitolo 13) |
| `Z` | `campo_ciclo` | campo in ciclo: ×1, ×3,5, ×16 |
| `Keypad +` | `campo_stretto` | campo più stretto |
| `Keypad -` | `campo_largo` | campo più largo |
| `Keypad 8` | `brandeggio_su` | mira in su: un tocco è 1/16 di campo, tenuto accelera |
| `Keypad 2` | `brandeggio_giu` | mira in giù |
| `Keypad 4` | `brandeggio_sinistra` | mira a sinistra |
| `Keypad 6` | `brandeggio_destra` | mira a destra |
| `Keypad 7` | `brandeggio_su_sinistra` | diagonale |
| `Keypad 9` | `brandeggio_su_destra` | diagonale |
| `Keypad 1` | `brandeggio_giu_sinistra` | diagonale |
| `Keypad 3` | `brandeggio_giu_destra` | diagonale |
| i tasti del brandeggio, in ATT-VOZ | | dalla 0.78: nel cockpit frontale muovono il cursore dell'HUD (in ОПТ il cerchio); in ШЛЕМ, in ogni vista di cabina (`F1`, `F2`, `[`, `]`), l'anello del casco, a non più di 20°/s e dentro la vista (capitolo 9, §9.14.5) |
| `Left Shift`, `Right Shift`, `Keypad 0` | `lento` | tenuto: la mira va a un quarto della velocità |
| `Keypad 5` | `aggancio` | inseguimento: il primo tocco area, il secondo punto, il terzo torna in area; due tocchi in fretta la lasciano libera, ferma dov'è. Dalla 0.76, nel cockpit frontale in ATT-ZEM col cursore dell'HUD su un rombo: asserve la torretta a quella voce e aggancia, o a torretta dentro la designa (capitolo 7, §7.8). Dalla 0.77, in ПРГ: aggancia il radar sotto il cursore; senza un rombo sotto il cursore lascia quello agganciato (capitolo 9, §9.13.4). Dalla 0.78, in ATT-VOZ: è dei sensori d'aria e non va mai alla torretta. Aggancia con l'IRST la traccia sotto il cursore, quel che sta nel cerchio di ОПТ o nell'anello del casco; con un bersaglio agganciato lo lascia (capitolo 9, §9.14.3) |
| `PageDown`, `PageUp` | `bersaglio_dopo`, `bersaglio_prima` | scorre la lista dei bersagli, senza guardare giù. *Dalla 0.89.1*, fuori dal volo: sulla scheda degli ordini volta pagina (`PageDown` avanti, `PageUp` indietro); nel debriefing, sul SOMMARIO, mostra le altre righe del giudizio quando non ci stanno in un foglio |
| `Insert` | `bersaglio_vai` | asserve la torretta allo scelto |
| `N` | `segna_punto` | segna dove guarda la torretta: sulle carte e nella lista |
| `Keypad /` | `canale` | il canale in ciclo: TV, BL, IR. Il termico va acceso prima, dalla pagina LASER |
| `Keypad *`, `K` | `scatto` | *dalla 1.1.0* lo scatto del fotoregistratore ФКП: un fotogramma alla pressione, tenuto uno al secondo (capitolo 8, §8.2.1). Il tasto tenuto va nel nastro del replay. Fino alla 1.0.0 non faceva niente |

### Armi

| Tasto | Nel file | Che cosa fa |
|---|---|---|
| `B` | `baie` | baie aperte o chiuse (2,5 s) |
| `L`, `Keypad Enter` | `laser` | laser acceso o spento: 40 s di calore, poi 60 s per smaltirlo. *Dalla 1.14.0*, sulla scheda degli ordini e nel debriefing apre il **quaderno del pilota**, e lì lo chiude (sotto, «Nel quaderno del pilota») |
| `Spazio` (`Space`) | `sgancio` | sgancia l'arma della stazione scelta (dalla 0.76 anche le bombe libere e frenate, capitolo 9, §9.10); con le baie chiuse le apre e poi le richiude. Dalla 0.77 lancia anche le guidate: Kh-29T e KAB-500Kr col cercatore agganciato e le baie già aperte da voi, la KAB-1500L come la KAB-500L, la Kh-58 col radar agganciato in ПРГ, che apre e richiude le baie da sé (capitolo 9, §9.13) Dalla 0.81 i missili aria-aria: con R-73 e R-60M la prima pressione porta fuori il trapezio e la seconda, col cercatore agganciato, lancia; con l'R-27R, radar in РНП, apre le baie e lancia (§9.17.2) |
| `Alt` sinistro (`Left Alt`), tenuto | `grilletto` | il grilletto del cannone: il primo istante è il primo scatto; dalla 0.79 spara finché è tenuto, secondo il modo (§9.15). Con `Alt+M` e `Alt+B` premuti in fretta vince la combinazione; a grilletto tenuto oltre 0,3 s la combinazione non vale |
| `Ctrl` sinistro (`Left Ctrl`), tenuto | `primo_scatto` | il primo scatto da solo: modo ВПУ sull'HUD, lo sportello in AUTO si apre e si richiude 2 s dopo |
| — (joystick e gamepad), tenuto | `grilletto_arma` | dalla 0.79 il grilletto unico della cloche: col ВПУ inserito è il grilletto del cannone, se no il pulsante di lancio e sgancio, una volta per pressione. Di serie sul grilletto del TCA e sul clic della levetta destra del gamepad; sulla tastiera non ha un tasto (ci sono `Alt` sinistro e `Spazio`), ma gli si può dare (§9.15.2) |
| ``` ` ``` (italiana: `\`, a sinistra dell'1) | `modo_vicino` | il combattimento vicino, in ciclo: ВС (la fascia verticale, aggancio da solo), ОПТ (il cerchio), ШЛЕМ (l'anello del casco), Фи0 (dalla 0.81 il cercatore dell'R-73 o dell'R-60M scelto guarda sull'asse; senza, non ha un cercatore), niente. Porta l'HUD in ATT-VOZ; vuole l'IRST acceso (leva su `F9`). Capitolo 9, §9.14.4. Nei nastri di prima della 0.78: non collegato |
| `\\` (italiana: `ù`) | `griglia` | la griglia dell'HUD (СЕТКА), accesa o spenta. Dalla 0.80.1 anche col mouse, sulla levetta **СЕТ** dell'unità dell'HUD (capitolo 2, §2.3): nessun tasto nuovo |
| `/` (italiana: `-`) | `iff` | l'interrogazione IFF Parol', con l'IFF acceso: risponde solo chi ha il Parol', chi non risponde resta ignoto. **Emette** per un secondo a ogni pressione (capitolo 9, §9.14.6). Nei nastri di prima della 0.78: non collegata |

### Viste

| Tasto | Nel file | Che cosa fa |
|---|---|---|
| `F1` | `vista_frontale` | cockpit frontale |
| `F2` | `vista_alta` | vista alta: il pannello si abbassa |
| `F3` | `vista_carta` | carta di tutto il teatro (carta di controllo) |
| `F5` | `vista_esterna` | vista esterna; di nuovo, in ciclo: inseguimento, destra, davanti, sinistra, sopra, sotto e, solo se c'è un'arma in volo, dietro l'arma |
| `F6` | `vista_sensore` | immagine della torretta a pieno schermo |
| `F7` | `vista_pannello` | pannello completo |
| `F8` | `vista_console_sinistra` | console sinistra |
| `F9` | `vista_console_destra` | console destra |
| `[` | `vista_fianco_sinistro` | vista fissa a sinistra, sopra la strumentazione; di nuovo: si torna alla frontale. Su una tastiera italiana è il tasto `è` |
| `]` | `vista_fianco_destro` | vista fissa a destra, sopra la strumentazione; di nuovo: si torna alla frontale. Su una tastiera italiana è il tasto `+` |
| `F4` | `vista_divina` | in volo: l'inseguimento della torretta, come `Keypad 5` (anche l'aggancio dall'HUD e in ПРГ); nel replay: vista divina |
| `F11` | `vista_banco` | banco di prova della torretta; un tasto di vista torna alla missione |
| `F10` | `uscita_schermo` | uscita NITIDA (a volte intere, con la cornice nera) o SFUMATA (schermo pieno, bordi appena morbidi): capitolo 2, §2.10.1 |
| `Alt+M` | `musica` | musica accesa o spenta, in ogni momento; resta per la prossima volta |
| `F12` | `istantanea` | salva l'immagine in `istantanee/` |

### Missione e programma

| Tasto | Nel file | Che cosa fa |
|---|---|---|
| `Invio` (`Return`) | `conferma` | decollo dal briefing e dalla schermata del carico; nuova missione dal debriefing |
| `0` | `mfd_tasto_10` | nel briefing: la schermata del carico e dell'interfaccia al decollo (capitolo 9, §9.9); `Esc` torna al briefing |
| Frecce a sinistra e a destra | `dir_x` | nel debriefing: la pagina. Nella schermata del carico: cambia la riga scelta. Sulla scheda degli ordini (dalla 0.85.0) la situazione; *dalla 0.92.0* la riga in testa scelta con su e giù |
| Frecce su e giù | `dir_y` | nel debriefing: l'evento. Nella schermata del carico: la riga. *Dalla 0.92.0*, sulla scheda degli ordini: la riga in testa, SITUAZIONE o AVVERSARIO |
| `PageDown`, `PageUp` | `bersaglio_dopo`, `bersaglio_prima` | *dalla 0.89.1*: sulla scheda degli ordini la pagina dopo e quella prima; nel debriefing, sul SOMMARIO, le altre righe del giudizio (`PageDown` avanti, `PageUp` indietro). Gli stessi tasti che in volo scorrono la lista dei bersagli: nessun tasto nuovo |
| `E` | `fine_missione` | chiude il volo e va al debriefing |
| `S` | `pagina_stato` | l'MFD destro sullo stato del mezzo: danni, motori, estintori (capitolo 3) |
| `C` | `carrello` | il carrello, su o giù (anche col clic sulla leva sul pannello ARMAMENTO) |
| `X` | `flap_giu` | i flap, una tacca giù: SU, 10°, 20°, 30° (anche col clic sulla leva accanto alle manette, o sulla pagina CONF) |
| `Y` | `flap_su` | i flap, una tacca su |
| `W` | `aerofreno` | tenuto, apre l'aerofreno. Col clic sul tasto 2 delle manette resta aperto finché non riclicchi |
| | `carrello_emergenza` | senza tasto di serie, si assegna dalle opzioni: la bombola del carrello d'emergenza. Di serie il clic sulla maniglia EM.CARR accanto alle manette |
| `D` | `autentica` | il lampo col codice delle quattro ruote (anche col clic su LAMPO sul pannello RADIO, `F8`). Emette |
| `F` | `visiera` | la visiera del casco, su o giù: scurisce tutto, e il Sole dà meno fastidio (§3.11) |
| `Backspace` | `freni` | tenuto, i freni alle ruote. Oltre un quarto di pedaliera il freno di quel lato scarica l'altro |
| `Home` | `paracadute` | il paracadute freno: apre sotto i 320 km/h, una volta; ripremuto lo sgancia (§3.13) |
| `;` (italiana: `ò`) | `guida_atterraggio` | la guida d'atterraggio sull'HUD: la Sosna, le tre piste più vicine, spenta. Su un'altra pista chiede via radio (§3.13) |
| `'` (italiana: `à`) | `scarico` | apre e chiude lo scarico del carburante: 600 kg al minuto, si ferma a 800 kg (§3.14) |
| `Right Ctrl` | `eiezione` | l'eiezione: **due volte in 2 secondi** (§3.14) |
| `Bloc Maiusc` (`CapsLock`) | `contromisure` | dalla 0.83: lancia il programma delle contromisure, chaff e bengala insieme, come il pulsante LANCIO del pannello CONTROMISURE (`F8`). Quante salve lo dice PROGR., quante cartucce SALVA. Negato a terra (capitolo 10, §10.12) |
| `Alt+B` | `getto` | il getto d'emergenza dei carichi: **due volte in 2 secondi**; le armi delle baie cadono non armate, il serbatoio di baia resta. Negato con le ruote a terra (anche coi due clic sul pulsante GETTO, pannello `F7`; capitolo 9, §9.2.1) |
| `Alt+S` | `sonda` | *dalla 0.90*: la sonda del rifornimento in volo, fuori o dentro (5 s fuori, 7 dentro), come la leva SONDA del pannello POMPE E SEQUENZA (`F8`). Fuori la firma sale di fronte e da sopra; non oltre 700 km/h, e oltre 800 lo sportello si deforma (capitolo 16, §16.2). Come `Alt+M` e `Alt+B`: premuto in fretta vince la combinazione, a grilletto tenuto oltre 0,3 s non vale (e resta `S`, la pagina dello stato). Bit 61 del nastro |
| `End` | `freno_fermo` | il freno di stazionamento: tirato o via. Sulla pista parti con questo tirato |
| `V` | `blocco_appunti` | il blocco in cabina con la carta del giorno: si apre e si chiude in qualunque vista |
| `U` | `sportello` | lo sportello del cannone, in ciclo CHIUSO, AUTO, APERTO (anche col clic sul pannello ARMAMENTO). Aperto, la firma sale di fronte e da sopra e c'è un poco di resistenza. Dalla 0.79 il cannone spara solo a sportello aperto: CHIUSO è la sicura (§9.15.7) |
| `J` | `luce_cabina` | la manopola ROSSA della cabina, in ciclo 0, 1, 2, 3 (anche col clic sulla console sinistra, `F8`): di notte si legge la carta `F3`, e fuori si vede meno, anche per due minuti dopo averla spenta |
| `I` | `aiuti` | i cartellini di aiuto accesi o spenti, in qualunque momento. La scelta resta per la partita dopo |
| `O` | `opzioni` | sulla scheda degli ordini e nella pausa, apre la pagina delle opzioni (capitolo 2, §2.10) |
| `P` | `pausa` | ferma il volo e apre il menù: riprendi, opzioni, chiudi il volo, esci. Anche `Esc`, se non c'è una zona ingrandita. Il nastro non la vede |
| clic su `F8`, pannello LUCI | | manopole NAVIG. (spente, deboli, forti), FORMAZ. e UV (0–3): in volo solo col mouse |
| clic su `F8`, pannello LUCI, **FARO SONDA** | | *dalla 0.90*: il faro della sonda, acceso o spento; solo col mouse (capitolo 16, §16.4) |
| clic su `F8`, pannello POMPE E SEQUENZA, leva **SONDA** | | *dalla 0.90*: la sonda fuori (su) o dentro (giù), come `Alt+S` |
| `Canc` (`Delete`) | `togli_punto` | toglie il punto di rotta scelto, in volo e nel briefing (capitolo 12) |
| `Esc` (`Escape`) | `esci` | indietro di un livello d'ingrandimento. Con niente di ingrandito: in volo apre la pausa, come `P`; nelle opzioni, nella partita veloce, nell'editor, nell'addestramento e nella schermata del carico torna indietro; sulla scheda degli ordini, nel briefing e nel debriefing esce dal programma. *Dalla 1.4.0*, al rientro (capitolo 8, §8.7), torna indietro d'un passo: chiude il menù della marca, salta il rapporto rapido, dallo sviluppo va al tavolo, dal tavolo al debriefing, dallo schema alla velina e dalla velina al tavolo |
| tasti che scrivono, `Invio`, frecce su e giù, `Backspace`, `Esc` | | sul foglio TESTO DELL'ORDINE dell'editor: scrivono, fanno una riga nuova, salgono e scendono, cancellano (su una riga vuota la tolgono), chiudono. Lì gli altri tasti non fanno niente e non si cambiano (capitolo 14, §14.2) |

Questa tabella dice i tasti di serie: dalle opzioni si cambiano tutti, tranne `Esc` e `Alt+M`, che sono fissi (la pagina dice «È FISSO»), e la mascherina da stampare segue quelli di adesso (capitolo 2, §2.10 e §2.13). Il TCA Sidestick Airbus ha il suo profilo (§2.12): dalla 0.79 il suo grilletto è il grilletto unico, `grilletto_arma` (capitolo 9, §9.15.2).

## Il mouse

Il puntatore è libero: il mouse si «prende» solo mentre tenete premuto un tasto sull'immagine o il destro.

| Gesto | Che cosa fa |
|---|---|
| Sinistro tenuto su un punto di rotta, sulla carta del tragitto (pagina PIAN), sulla carta `F3` o sulla carta del briefing | trascina il punto; si ferma prima del limite della zona. I punti già passati, l'ultimo e il bersaglio non si spostano |
| Clic sulla carta del tragitto (pagina PIAN), sulla carta `F3` o sulla carta del briefing | su un punto lo sceglie; altrove sposta il punto scelto, o senza punto scelto ne mette uno nuovo (capitolo 12) |
| Puntatore fermo su un tasto d'MFD, mezzo secondo | l'aiuto: che cosa fa quel tasto e come si preme da tastiera |
| Sinistro su un tasto d'MFD | preme il tasto |
| Clic su un comando dei pannelli | ogni leva, selettore e pulsante di `F1`, `F7`, `F8`, `F9` risponde: a destra del centro di un selettore avanti, a sinistra indietro. Quali fanno qualcosa e quali non sono ancora collegati: capitolo 2, §2.9 |
| Clic su **PUL**, pannello RADAR di `F9` | dalla 0.80 il radar aria-aria, a giro: spento, ГОТ (zitto), ИЗЛ (emette). **Non ha un tasto**: come la leva IRST, si usa col mouse. Modo, settore, barre e passaggio fra i sensori sono i tasti MOD, SEC, BAR, PAS della pagina ВОЗД. (MEN). L'aggancio è `Keypad 5` o `F4`, come per l'IRST (capitolo 9, §9.16) |
| Clic su uno strumento | il valore esatto per qualche secondo, come lo segna lui; dalle spie e dalla striscia EKRAN si va alla pagina STAT |
| Sinistro tenuto sulla guida delle manette | le manette seguono il mouse |
| Puntatore fermo su un comando, un quadrante o un pannello | il cartellino: a che cosa serve, che cosa segna, dove sta nel manuale. Si spengono con `I`, e l'attesa si regola nelle opzioni |
| Clic su OPZIONI, in fondo alla scheda degli ordini | la pagina delle opzioni. Sul valore di una voce: a sinistra indietro, a destra avanti; sul nome, avanti. Sinistro tenuto sul riquadro di prova: muove la mira |
| Clic nella colonna TASTO o PULSANTE, nelle opzioni | aspetta il tasto o il pulsante da assegnare: capitolo 2, §2.10 |
| Sinistro tenuto sull'immagine della torretta | la mira va dove va il mouse (`inverti_mouse = true`: si trascina il terreno, al contrario) |
| Destro tenuto sulla carta della pagina PIAN | la trascina, quando è ingrandita |
| Rotella sulla carta `F3` o sulla carta del briefing | la ingrandisce, da ×1 a ×32, a passi doppi, sul punto sotto il puntatore; indietro la riduce |
| Destro tenuto sulla carta `F3` o sulla carta del briefing | la sposta; non esce dalla zona dei dati. Sulla `F3` lascia SEGUI |
| Clic su SEGUI L'AEREO, sul margine della carta `F3` | la carta sta sull'aereo, acceso o spento |
| Clic o tasti `1`…`8`, sulla scheda degli ordini | sceglie la missione (un tasto per riga: con gli otto ordini della 0.87.0 arrivano a `8`; `9` e `0` restano partita veloce ed editor). *Dalla 0.89.1* la scheda è a pagine di otto righe, e `1`…`8` sono le righe della pagina che si vede (alla 0.89.0 il nono e il decimo ordine si sceglievano solo col clic); `Invio` va al briefing (dalla 0.85.0 solo se la missione è offerta a quella situazione) |
| `PageDown` e `PageUp`, o clic a destra o a sinistra della riga PAGINA, sulla scheda degli ordini | *dalla 0.89.1*: la pagina dopo o quella prima, quando gli ordini sono più di otto (i dieci del gioco, undici dalla 0.93.0, tredici dalla 0.96.0, quattordici dalla 0.104.0, e dopo quelli dell'editor). La riga scelta va sul primo ordine offerto di quella pagina (capitolo 12, §12.1.1) |
| `PageDown` e `PageUp`, o clic a destra o a sinistra della riga «LE ALTRE RIGHE», sul SOMMARIO del debriefing | *dalla 0.89.1*: le altre righe del giudizio, quando non ci stanno in un foglio (capitolo 12, §12.5). *Dalla 0.91.1*, in un esercizio con molte fasi, anche le fasi che non ci stanno, con l'esito e il voto. Le frecce su e giù restano l'evento |
| Frecce su e giù (`dir_y`), sulla scheda degli ordini | *dalla 0.92.0*: scelgono quale delle due righe in testa cambiano le frecce a sinistra e a destra, SITUAZIONE o AVVERSARIO; le frecce rosse `<` `>` stanno sulla riga scelta (capitolo 12, §12.1.1 e §12.1.11). Come nella schermata del carico: su e giù la riga, a sinistra e a destra il valore |
| Frecce a sinistra e a destra (`cloche` a sinistra e a destra), o clic a sinistra o a destra della riga SITUAZIONE o della riga AVVERSARIO, sulla scheda degli ordini | *dalla 0.85.0*: cambia la situazione, cioè il gradino di conflitto (capitolo 12, §12.1.6). *Dalla 0.92.0* le frecce cambiano la riga scelta con su e giù: la situazione, o la qualità dell'avversario (in addestramento, di linea, esperto, scelto, in fila, senza giro: §12.1.11); il clic sceglie la riga che tocca e la cambia. Nessun tasto nuovo: sono gli stessi comandi che scorrono le righe del carico |
| Clic sull'ordine, nel briefing | *dalla 0.85.0*: volta il foglio; dietro ci sono le regole di quella notte (capitolo 12, §12.3) |
| Clic su ADDESTRAMENTO, in cima alla scheda degli ordini (o `A`) | il foglio degli esercizi e del volo libero (capitolo 13) |
| Clic, tasti `1`…`0` o frecce su e giù, sul foglio dell'addestramento | sceglie l'esercizio (le frecce anche oltre il decimo); `Invio` o AL BRIEFING va al briefing, `Esc` o TORNA AGLI ORDINI torna indietro. Sulle righe del volo libero (PARTENZA, ORA, METEO): a sinistra del centro indietro, a destra avanti. Dal debriefing di un esercizio, `Invio` torna qui |
| Clic su una riga del pannello dell'editor | a sinistra del centro indietro, a destra avanti; sulla riga degli appunti, a sinistra COPIA, a destra INCOLLA (capitolo 14, §14.2 e §14.4). Sulla carta dell'editor il clic su un punto lo sceglie, il clic altrove ce lo porta; *dalla 0.93.0*, in guerra limitata, allo stesso modo sceglie e porta anche i vertici rossi della zona delle operazioni (dopo i punti della rotta; capitolo 14, §14.2) |
| Un file trascinato sulla finestra | fra gli ordini, nella partita veloce, nell'editor e nel briefing: una missione (`.toml`) si apre nell'editor, un nastro (`.prz`) va fra i replay (capitolo 14, §14.4) |
| Clic su MATITA, nel briefing | gira fra spenta, croce, cerchio, triangolo e tratto; col clic sulla carta scrive un segno, un tocco lo cancella |
| Clic su FILTRI, nel briefing | apre i filtri; ogni riga accende o spegne quel genere di segni; un clic altrove sul foglio li chiude. La legenda, uguale a quella di `F3`, è sempre sul cartoncino |
| Clic sulla foto, nel briefing | la ingrandisce; un altro clic la rimpicciolisce |
| Destro tenuto, altrove | a leva: lo scarto dal punto di pressione è la deflessione di uno stick |
| Rotella avanti su una zona | la ingrandisce: 2×, poi pieno schermo dove è previsto. È l'unico modo |
| Rotella indietro | indietro di un livello; non esce mai dal programma |

Sul [tablet Android](02_cockpit.md#232-portare-i-due-mfd-sul-tablet-android) il tocco seleziona il lato e preme il tasto corrispondente. Non occorre assegnare nuovi comandi alla tastiera, alla mascherina o al joystick.

## I tasti degli MFD

I pulsanti sono lisci: la funzione la dice la legenda sullo schermo, accanto a ciascuno, e cambia con la pagina. Da tastiera valgono sull'**MFD attivo**, quello con la
cornice accesa. Una legenda tenue è un tasto che non fa ancora niente, o che ora non può fare niente.

| Tasto | Nel file | Che cosa fa |
|---|---|---|
| `M` | `mfd_attivo` | passa all'altro MFD (anche un clic su un MFD lo rende attivo) |
| `G` | `ingrandisci` | in volo niente, si ingrandisce con la rotella; nel replay, la scala della carta |
| `1` | `mfd_tasto_1` | primo tasto in alto |
| `2` | `mfd_tasto_2` | secondo tasto in alto |
| `3` | `mfd_tasto_3` | terzo tasto in alto |
| `4` | `mfd_tasto_4` | quarto tasto in alto |
| `5` | `mfd_tasto_5` | quinto tasto in alto |
| `6` | `mfd_tasto_6` | primo tasto in basso |
| `7` | `mfd_tasto_7` | secondo tasto in basso |
| `8` | `mfd_tasto_8` | terzo tasto in basso |
| `9` | `mfd_tasto_9` | quarto tasto in basso |
| `0` | `mfd_tasto_10` | quinto tasto in basso |

### MFD destro

| Pagina | `1` | `2` | `3` | `4` | `5` | `6` | `7` | `8` | `9` | `0` |
|---|---|---|---|---|---|---|---|---|---|---|
| **TV** | TV, BL o IR: il canale in ciclo | campo; col canale IR, BC o NC: la polarità | SERV: mira a riposo | LAS: laser | ARMI: pagina ARMA | REG: pagina REG | BER: la lista dei bersagli | INS: area, punto; due tocchi la sganciano | STAT: pagina STAT | PAG: pagina dopo |
| **BERS** | FIL: il tipo | SU | GIU | VAI: asserve la torretta allo scelto | TV: pagina TV | ANN: nessuno scelto | FOT: foto dello scelto | SEG: segna dove guarda | | PAG: pagina TV |
| **FOTO** | | SU | GIU | VAI: asserve | BER: la lista | | | | | PAG: pagina TV |
| **ARMA** (dalla 0.76) | ARMA: la stazione dopo (B1, B2, L, CAN), come STAZ. | BAIA: baie | М1, М2, М4, МTUT: quante a ogni pressione; dalla 0.77, con una Kh-29T o una KAB-500Kr sulla stazione, AGG (AGG. ARMA): il punto della torretta al cercatore dell'arma, o lo spegne (capitolo 7, §7.9) | МГН o ЗАМ: la spoletta | TV: pagina TV | ВЗР o НЕВ: armate o inerti | ОТС, АВТ, УЧБ: il modo del cannone | ВПУ: il cannone alimentato | ЗЕМ o ВОЗ: la mira del cannone | PAG |
| **ARMA** (nastri < 0.76) | ARMA: questa pagina | BAIA: baie | SAL *(non ancora)* | AGG *(non ancora)* | TV: pagina TV | | | | | PAG |
| **LASER** | C-: il codice del laser, meno (K1–K5; dalla 0.77, nei nastri di prima spento) | C+: il codice del laser, più (dalla 0.77) | AUTO: laser da solo a T−12 s | TEL *(non ancora)* | DES: laser | IR: raffreddamento del termico acceso o spento | | | | PAG |
| **REG** | REG: nastro acceso o fermo | SEGN: un segno | RIAV *(non ancora)* | | | | | | | PAG |
| **STAT** | MOT1: spegne o riaccende | MOT2: spegne o riaccende | EST1: estintore | EST2: estintore | ISOL: isola i serbatoi che perdono | TV: pagina TV | ELE: passa all'elenco coi valori (dall'elenco, SAG: torna alla sagoma) | AVI: corrente e apparati (da lì, CEL: torna alla cellula) | CONF: pagina CONF | PAG |
| **STAT, pagina AVI** | PREC: cursore indietro | SUCC: cursore avanti | INT: spegne o riaccende | LAN: le lancette (da lì, APP: gli apparati) | | TV: pagina TV | ELE o SAG | CEL: torna alla cellula | CONF: pagina CONF | PAG |
| **CONF** (dalla STAT, tasto CONF) | FL+: flap giù | FL−: flap su | CAR: carrello | AER: aerofreno, resta aperto | STAT: torna | STRU: le zone della struttura (da lì, CONF: torna) | | | | PAG |

### MFD sinistro

| `1` | `2` | `3` | `4` | `5` |
|---|---|---|---|---|
| CART: carta; di nuovo, dalla 1.3.0: FAS, la pagina FASC col fascicolo del bersaglio; di nuovo: la carta | NAV: navigazione | PIAN: carta del tragitto; di nuovo: elenco degli orari | RCS: firma; di nuovo: MET, il radar meteo; di nuovo, dalla 0.78: ВОЗ, la pagina ВОЗД. con la lista aria; di nuovo: RCS | SAU: autopilota; di nuovo, SUO: segue il suolo o direttore, gira fra MOR, DUR e spento (capitolo 3, §3.4.1) |

In basso, secondo la pagina.

| Pagina | `6` | `7` | `8` | `9` | `0` |
|---|---|---|---|---|---|
| **CART** | MIN: portate dei radar | SPO: i tasti in basso spostano la carta; spostata, CEN la riporta sull'aereo | +: avvicina, fino a 10 km | −: allontana, fino a 80 km | MENU: pagina dopo |
| **PIAN** | +: avvicina la carta | −: allontana, fino a tutto il tragitto | SEL: sceglie il punto dopo | TOG: toglie il punto scelto; senza punto scelto SPO, sposta la carta, o CEN, la riporta sul tragitto | DIR: diretti al punto scelto |
| **ВОЗД.** (dalla 0.78) | FIL: il filtro della lista aria (tutti, caccia, grandi, elicotteri, sconosciuti) | SET: la finestra dell'IRST (larga, media, stretta) | SEL: la traccia dopo | AGG: aggancia la traccia scelta con l'IRST (dalla 0.80 anche col radar); con un aggancio, lo lascia | MEN: il menu dopo, la finestra di ricerca (dalla 0.80; nei nastri di prima FIN: i tasti spostano la finestra) |
| **ВОЗД., la finestra di ricerca** | AZ-: 10° a sinistra | AZ+: a destra | EL+: 5° in su | EL-: in giù | MEN: il menu del radar (nei nastri di prima della 0.80 FIN: fine) |
| **ВОЗД., il menu del radar** (dalla 0.80) | MOD: il modo, ОБЗ o СНП | SEC: il settore | BAR: le barre | PAS: il passaggio fra IRST e radar | MEN: torna alla lista (capitolo 9, §9.16.2) |
| **CART, PIAN, spostando** | OVE: un quarto di carta a ovest | EST: a est | NOR: a nord | SUD: a sud | FIN: fine, la carta resta dov'è |
| **SAU** | ROT: segue i punti del piano | CIR: gira attorno a un punto; un altro tocco, IPP: ippodromo sullo stesso punto; un altro, spento | QUO: tiene la quota (in cerchio e in ippodromo, sceglie che cosa regolano i due tasti accanto: RAG, QUO, VER e, in ippodromo, LUN) | Q+: quota +100 m, o altezza sul suolo con SUO (in cerchio e in ippodromo: R+ raggio +500 m, Q+ quota +100 m, ORA verso orario, L+ gambe +1 km) | Q-: quota −100 m, o altezza sul suolo con SUO (in cerchio e in ippodromo: R- raggio −500 m, Q- quota −100 m, ANT verso antiorario, L- gambe −1 km) |
| **NAV** | FIX: dice al calcolatore dove sei, dalla fonte scelta | RAD: le radio | | | MENU |
| **NAV, radio** | FIX | NAV: torna alla rotta | CAM: il campo da cambiare: fonte, cifre dei kHz, canale; la scheda dei fari degli altri; il canale VHF con la sua scheda; infine il goniometro GON (`OFF`, `RIL`, `COR`) | +: aumenta | −: diminuisce |
| **RCS** | | | | | MENU |
| **MET** | MOD: GOTOV, METEO, RID, KONTUR, ZEMLIA, SNOS | SCA: scala | T+: tilt in su | T−: tilt in giù | SET: settore ±45° o ±20° |
| **FASC** (dalla 1.3.0), CARTA, SCHEMA, SAGOME | PAG: la sottopagina dopo (CARTA, FOTO, SCHEMA, SAGOME, CRITERI) | | | | |
| **FASC, FOTO** | PAG | SAT: il satellite; AGE: lo schizzo d'agente (gira fra i due) | ROT: ruota il riferimento di 15° | SCA: la scala, ×1, ×2, ×4 | SPO: i tasti in basso spostano il riferimento |
| **FASC, FOTO, spostando** | OVE: sei punti a ovest | EST: a est | NOR: a nord | SUD: a sud | FIN: fine, il riferimento resta dov'è |
| **FASC, CRITERI** | PAG | SU: la riga sopra | GIÙ: la riga sotto | SPU: spunta o toglie il criterio della riga; sulle tre righe in fondo DIC: dichiara «è lui», «esca» o «non è lui» | AZZ: toglie tutte le spunte |

## Al rientro: rapporto rapido, tavolo luminoso, velina e schema (capitolo 8, §8.7; dalla 1.4.0)

Gli stessi tasti di sempre, con un uso nuovo fuori dal volo: nessun tasto e nessuna azione nuovi, niente sul nastro (le marche non sono comandi di volo; stanno nel file `.tav` accanto al nastro).

| Dove | Tasto | Che cosa fa |
|---|---|---|
| **Rapporto rapido** | frecce su e giù; a sinistra e a destra | la riga; il campo (BERSAGLIO, CLASSE, QUADRATO, ORA) |
| | `PageDown`, `PageUp`; clic sul campo | il valore avanti e indietro (il clic: a destra della metà avanti, a sinistra indietro) |
| | `1` `2` `3` `4` | gira il campo corrispondente, avanti |
| | `Invio`; `0` o SALTA | consegna; salta il rapporto |
| **Sviluppo** | `Invio` o clic | al tavolo |
| **Tavolo** | `1` `2` `3` `4` | la lente 2×, 4×, 8×, 10× con la scala; di nuovo: via la lente. La rotella del mouse la cambia; la lente segue il mouse sul fotogramma |
| | `5`, `6`, `7`, `8` | il lampo col fascicolo; il termico in negativo; il grado visibile (assistenza); l'interprete del reggimento (assistenza) |
| | frecce a sinistra e a destra; `PageDown`, `PageUp` | il fotogramma; dieci alla volta |
| | frecce su e giù; clic sulle linguette in alto | il rullo (ФКП, PAN, OBL, IR) e il nastro ELINT |
| | clic sulla striscia | sceglie il fotogramma |
| | clic sul fotogramma | il menù della marca, col segno lì |
| | `0` o `Invio` | il rapporto completo: la velina |
| **Menù della marca** | frecce su e giù; a sinistra e a destra | la riga (LIVELLO, CLASSE, TIPO, NUMERO, SEGNA, TOGLI, LASCIA STARE); il valore |
| | `PageDown`, `PageUp` | il numero, di dieci |
| | clic sul fotogramma | sposta il segno |
| | `Invio`; `0` | segna; lascia stare |
| **Velina** | frecce a sinistra e a destra | gli altri fotogrammi marcati |
| | `Invio`; `0` | lo schema di ricognizione; torna al tavolo |
| **Schema** | `Invio`; `0` | consegna, e al debriefing (pagina FOTO, rullo VAL); torna alla velina |
| **Ovunque al rientro** | `Esc` | indietro d'un passo (vedi sopra, `Esc`); dal tavolo al debriefing |
| **Debriefing, pagina FOTO, rullo VAL** | frecce su e giù | scorrono le marche |
| | `0`, o il bottone AL TAVOLO | riporta al tavolo luminoso |

Da riga di comando (non sono tasti): `--rientro <1–5>`, `--tavolo <file.tav>`, `--tavolo-foto <r>,<n>`, `--lente <u>,<v>,<x>`, `--interprete` con `--istantanea-debriefing`, e `--istantanea-tavolo <immagine> <nastro.prz> [<file.tav>]` (volume 2, §E6).

## Nel quaderno del pilota (capitolo 15, §15.8; dalla 1.14.0)

Si apre a terra: dalla scheda degli ordini e dal debriefing. Sono i tasti di sempre, con un altro significato; se li cambiate nelle opzioni, cambiano anche qui.

| Tasto | Nel file | Che cosa fa |
|---|---|---|
| `L` | `laser` | apre e chiude il quaderno; anche col clic su LIBRETTO, in fondo alla scheda degli ordini, sul libretto o sui cartoncini del debriefing, e su L: CHIUDE |
| `1`, `2`, `3`, `4` | `mfd_tasto_1`…`mfd_tasto_4` | LIBRETTO, STATISTICHE, TELEMETRIA, OBIETTIVI (*fino alla 1.14.0* `3` era OBIETTIVI). Sulla scheda di una sortita `3` apre la telemetria di quella |
| `5` | `mfd_tasto_5` | statistiche: quali sortite contano; obiettivi: tutti, presi, da prendere, i più vicini |
| `6` | `mfd_tasto_6` | PERSONALI o TUTTI I LIBRETTI (*fino alla 1.14.0* `4` e `5`) |
| `0` | `mfd_tasto_10` | il titolare: scegliere, cominciare o nominare un libretto |
| Frecce | `dir_x`, `dir_y` | scelgono; tenute, ripetono |
| `PageUp`, `PageDown` | `bersaglio_prima`, `bersaglio_dopo` | foglio, categoria, o una pagina d'elenco |
| `Invio`, clic | `conferma` | apre quello che è scelto |
| `R` | `riparti` | rivede il nastro della sortita scelta; `Esc` nel replay riporta alla sua scheda |
| Rotella | | scorre l'elenco sotto il mouse |
| `Esc` | `esci` | indietro d'un passo; dalla prima pagina chiude |
| tasti che scrivono, `Invio`, `Backspace`, `Esc` | | solo mentre si scrive il nome: scrivono, confermano, cancellano, lasciano com'era |

### Nella sezione TELEMETRIA (capitolo 15, §15.8.1; dalla 1.15.0)

| Tasto | Nel file | Che cosa fa |
|---|---|---|
| Frecce a sinistra e a destra | `dir_x` | il cursore, un secondo al tocco; tenute, corre sempre più svelto |
| Frecce su e giù | `dir_y` | il cursore all'evento dopo e a quello prima |
| `PageUp`, `PageDown` | `bersaglio_prima`, `bersaglio_dopo` | il foglio: VOLO, ASSETTO, MOTORI, ESPOSIZIONE, ROTTA |
| `=` e `-`; `+` e `-` del tastierino | `manetta_piu`, `manetta_meno`; `campo_stretto`, `campo_largo` | ingrandiscono e rimpiccioliscono il tempo attorno al cursore |
| `,` e `.` | `pedale_sinistro`, `pedale_destro` | scorrono il tempo, quando è ingrandito |
| `G` | `ingrandisci` | tutto il volo |
| Rotella | | sui grafici ingrandisce attorno al mouse; sulla scala dei tempi e sulla striscia di tutto il volo scorre |
| Clic e trascinamento | | sui grafici il cursore; su un evento, a quell'evento; sulla striscia in fondo, a quel momento del volo |
| `Invio` | `conferma` | sceglie un'altra sortita |
| `C` | `carrello` | sceglie la sortita da confrontare; a confronto aperto, lo toglie |
| `5` | `mfd_tasto_5` | a confronto: a quale momento si allineano le due (decollo, confine, primo sgancio, prima traccia, ritorno a terra) |
| `6` | `mfd_tasto_6` | a confronto: scambia le due |
| `7` | `mfd_tasto_7` | sul foglio ESPOSIZIONE, quando i radar non ci stanno tutti: gli altri |
| `R` | `riparti` | apre il replay fermo a quell'istante; `Esc` riporta qui |
| `E` | `fine_missione` | scrive il `.csv` accanto al nastro |
| `Esc`; `L` | `esci`; `laser` | indietro d'un passo; chiude il quaderno. Mentre si rifà la telemetria da un nastro, `Esc` smette |

Nella pagina **TELEMETRIA del debriefing** valgono gli stessi `=`, `-`, `,`, `.`, `G` e rotella; le frecce restano quelle del debriefing (pagina ed evento), e l'ingrandimento si fa attorno all'evento scelto.

Da riga di comando (non sono tasti): `--istantanea-quaderno <immagine> <cartella dei replay>` con `--tasti <a,b,…>`, e `--telemetria <nastro.prz>` (volume 2, §E6).

## Nel replay (capitolo 15)

Gli stessi tasti, con un altro significato.

| Tasto | Che cosa fa |
|---|---|
| `F4` | vista divina |
| `F1`–`F3`, `F5`–`F9` | cockpit e vista esterna, come in volo |
| `Spazio` | pausa; a nastro finito, ricomincia |
| Frecce a destra e a sinistra | evento dopo, evento prima |
| Frecce su e giù | velocità: ¼, ½, 1, 2, 4, 8, 16 |
| `G` | la carta segue il Prizrak o mostra tutta la zona; nel cockpit, la vista del pilota |
| `M`, clic su un radar | sceglie il radar |
| Clic sulla linea temporale | porta a quell'istante |
| `R` | riprende il volo da quell'istante |
| `Esc` | torna al debriefing, o alla scheda della sortita se è stato aperto dal quaderno; se il replay è stato aperto da un file, esce |

## Gamepad e joystick

Il gamepad (anche i mini pad a una mano): levetta sinistra cloche, levetta destra mira, grilletti pedaliera.

| Pulsante | Nel file | Che cosa fa |
|---|---|---|
| croce su e giù | `manetta_piu`, `manetta_meno` | manetta |
| croce a destra e a sinistra | `campo_stretto`, `campo_largo` | campo |
| dorsale destro | `postbruciatore` | postbruciatore |
| dorsale sinistro | `lento` | mira lenta |
| Back, Start | `orizzonte`, `quota` | autopilota |
| Y | `asservire` | mira a riposo |
| B | `laser` | laser |
| pressione della levetta sinistra | `baie` | baie |
| pressione della levetta destra | `grilletto_arma` | il grilletto unico (dalla 0.79): il cannone, tenuto, se il ВПУ è inserito; se no lancio o sgancio |
| A, X | `aggancio`, `scatto` | A: aggancia e sgancia la torretta; X, *dalla 1.1.0*, scatta il ФКП (tenuto, uno al secondo) |

Il joystick ha cloche sugli assi 0 e 1 e mira sul cappello; manetta, pedaliera e mini-stick si assegnano nel file, leggendo gli indici
nella diagnostica del banco (`F11`).

Il TCA Sidestick Airbus ha il suo profilo, pulsante per pulsante, nel capitolo 2, §2.12. Ha un'azione che sulla tastiera non ha un tasto di
serie: `autopilota_fuori`, il pulsante rosso sulla testa, che scollega il SAU come sull'Airbus. Dalle opzioni la si può dare anche a un tasto.

## Cambiare un tasto

Si scrive in `data/comandi/comandi.toml`, nella sezione `[tastiera]`: `"Nome del tasto" = "nome_dell_azione"`. Un tasto o un'azione
sbagliati fermano il programma con l'errore e la riga. Si può dare una mappa a parte a un tastierino USB dedicato (capitolo 3 §3.2 e capitolo 7 §7.4).

*0.80.0: il radar aria-aria non aggiunge tasti né pulsanti del joystick. La mascherina e la scheda dei comandi delle opzioni restano quelle della 0.79.*

*0.81.0: i missili aria-aria non aggiungono tasti. Il pulsante di lancio di sempre (`Spazio`, `sgancio`; sulla cloche `grilletto_arma`) con un
R-73 o un R-60M sulla stazione scelta fa due cose: la prima pressione porta fuori il trapezio, la seconda, col cercatore agganciato, lancia; con
l'R-27R e il radar in РНП apre le baie e lancia (capitolo 9, §9.17.2). La mascherina e la scheda dei comandi delle opzioni restano quelle della 0.79.*

*0.84.1: i segnali d'intercettazione non aggiungono tasti, pulsanti né bit sul nastro. Si risponde coi comandi di sempre: la cloche per
dondolare le ali, le manopole NAVIG. e FORMAZ. del pannello LUCI (`F8`, col mouse) per «non posso» ed «emergenza», `C` per il carrello
(capitolo 12, §12.1.1, «Se vi intercettano»; la scheda è l'appendice C). La mascherina e la scheda dei comandi delle opzioni restano quelle
della 0.83.0.*

*0.84.2: nessun tasto, pulsante o bit nuovo, e nessun comando dei pannelli spostato. **Un comando che c'era fa una cosa in più:** il tasto 5
delle manette (`F8`, MANETTE, col mouse o dalla legenda), che emette sul canale della radio. Con la leva SILENZIO abbassata, l'ascolto di
SOCCORSO inserito e un intercettore accanto, dice su 121,5 la frase che la situazione chiede («WILCO, WILCO», «CAN NOT, CAN NOT», «MAYDAY,
MAYDAY»), una volta ciascuna; in ogni altro caso fa quello che ha sempre fatto sul canale scelto (capitolo 12, §12.1.1; appendice C). La
mascherina e la scheda dei comandi delle opzioni restano quelle della 0.83.0.*

*0.84.3: nessun tasto, pulsante o bit nuovo, e nessun comando spostato. **Due comandi che c'erano cambiano:** la **leva SOCCORSO** del
pannello RADIO (`F8`, col mouse) ha tre posizioni invece di due, SPE, ASC e TRASM, e un clic gira fra le tre (ASC, TRASM, SPE); sta dov'era
ed è grande com'era. Il **tasto 5 delle manette** (`F8`, MANETTE, col mouse o dalla legenda) parla su 121,5 **solo e sempre** con la leva su
TRASM (la radio accesa, la leva SILENZIO abbassata), con la frase che sceglie il gioco («WILCO, WILCO», «CAN NOT, CAN NOT», e in ogni altro
caso «MAYDAY, MAYDAY»), una volta ciascuna; con la leva su ASC o su SPE emette sul canale scelto, sempre. La condizione della 0.84.2 («solo
con un intercettore accanto») non c'è più (capitolo 12, §12.1.1; appendice C). I nastri di prima si rivedono con la leva a due posizioni e
il tasto d'allora. La mascherina e la scheda dei comandi delle opzioni non nominano né la leva né il tasto 5: restano quelle della 0.83.0.*

*0.87.0: i compiti senza bombe («Poligono in casa» e «Misura») non aggiungono e non cambiano tasti, pulsanti né bit sul nastro. I tratti si volano coi comandi di sempre: `Q` per la quota, `B` per le baie, `T` per la torretta, il selettore IFF del pannello `F9` (capitolo 12, §12.2.1 e §12.2.2). Sulla scheda degli ordini i tasti dei numeri sono quelli di prima: con due ordini in più scelgono fino all'ottavo. La mascherina e la scheda dei comandi delle opzioni restano quelle della 0.83.0.*

*0.88.0: gli ordini in volo e gli eventi di teatro non aggiungono tasti, pulsanti né bit sul nastro. Il **tasto 5 delle manette** (`F8`, MANETTE, col mouse o dalla legenda) fa una cosa in più: con un ordine del comando arrivato in chiaro e ancora senza risposta, la radio accesa sul canale 20, la leva SILENZIO abbassata e la leva SOCCORSO non su TRASM, dice «281, RICEVUTO, ESEGUO»; poi emette sul canale scelto, come ha sempre fatto. Con la leva SILENZIO alzata non emette, e con la leva SOCCORSO su TRASM parla su 121,5, come prima. Il canale 20 si sceglie dalla pagina NAV dell'MFD, parte RAD (un passo indietro dall'1: lì il canale gira in tondo), o col selettore CANALE del pannello RADIO (diciannove scatti avanti: si ferma in fondo). L'autentica dell'ordine si controlla sul foglio CARTA del blocco, col tasto `V` di sempre (capitolo 12, §12.1.9). I nastri di prima si rivedono senza ordini. La mascherina e la scheda dei comandi delle opzioni non nominano il tasto 5: restano quelle della 0.83.0.*

*0.89.0: la firma messa alla prova («Bersaglio di controllo», «Ospite a Nohra», il piano spento, il compito «non essere visto», l'aereo smarrito) non aggiunge, non cambia e non sposta nessun tasto, pulsante o bit sul nastro. Sulla scheda degli ordini i tasti `1`…`8` scelgono i primi otto ordini; il nono e il decimo (№ 17 e № 18) si scelgono col clic, e la loro riga ha un punto al posto del numero, perché `9` e `0` restano la partita veloce e l'editor (capitolo 12, §12.1.1). La parola d'ordine si dice coi comandi di sempre: `D` o il tasto LAMPO per il codice, il selettore IFF e la leva PERICOLO del pannello `F9`. La mascherina e la scheda dei comandi delle opzioni restano quelle della 0.83.0.*

*0.89.1: la scheda degli ordini a pagine e il sommario del debriefing a pagine non aggiungono tasti né bit sul nastro: usano `PageDown` e `PageUp` (`bersaglio_dopo` e `bersaglio_prima`), che fuori dal volo non facevano niente, e il clic sulla riga della pagina. Nessun tasto di prima cambia: `1`…`8` scelgono sempre una riga della scheda (ora della pagina che si vede), `9` e `0` restano partita veloce ed editor, le frecce restano la situazione sulla scheda e la pagina e l'evento nel debriefing. Chi ha spostato `bersaglio_dopo` o `bersaglio_prima` su altri tasti o su un pulsante volta pagina con quelli. La mascherina e la scheda dei comandi delle opzioni dicono il nuovo uso accanto al vecchio, come per `asservire`: «BERSAGLIO DOPO; ORDINI: PAGINA DOPO» (sulla mascherina «BERS. + PAG. +»), e lo stesso per PRIMA.*

*0.90.0: il rifornimento in volo, prima metà, aggiunge **un tasto**, `Alt+S` (azione `sonda`, gruppo VOLO), e **due comandi della cabina**, la leva **SONDA** sul pannello POMPE E SEQUENZA e il pulsante **FARO SONDA** sul pannello LUCI (`F8`, col mouse); il faro non ha un tasto. Il tasto va sul nastro nel bit 61, che era libero: il formato resta `PRZRPLY9`, e i nastri di prima non hanno quel bit. I due comandi stanno in posti che erano vuoti: nessun clic d'un nastro di prima cade su di loro, e coi nastri di prima non si disegnano. Nessun tasto di prima cambia. **La mascherina e la scheda dei comandi delle opzioni** si fanno dalla tabella dei comandi e mostrano il tasto nuovo da sole: «SONDA DEL RIFORNIMENTO: FUORI O DENTRO (5 S FUORI, 7 DENTRO)», sulla mascherina «SONDA». Il contatto con la cisterna e i suoi segnali vengono con la 0.90.1 (capitolo 16, §16.9).*

*0.91.0: il rifornimento in volo, secondo nodo (l'appuntamento, la notte, la radio, i guasti), non aggiunge, non cambia e non sposta nessun tasto, pulsante o bit sul nastro. Si usano comandi che c'erano. Il **tasto 5 delle manette** (`F8`, MANETTE, col mouse o dalla legenda) fa una cosa in più: vicino alla cisterna (entro 2 km), con la radio accesa sul canale 20, la leva SILENZIO abbassata, la leva SOCCORSO non su TRASM e nessun ordine del comando a cui rispondere, dice la frase del rifornimento che sceglie il gioco («Иду на контакт», «Контакт!», «Иду на расцеп!», il ringraziamento); poi emette sul canale scelto, come ha sempre fatto. Non risponde all'appuntamento del comando, che non chiede risposta. Il cartellino del tasto lo dice (capitolo 16, §16.17 e §16.18). Per la notte: il pulsante **FARO SONDA** del pannello LUCI (`F8`), solo nell'ultimo tratto, e la leva dell'**IRST** sulla console destra (`F9`) per il ritrovo (§16.19). Per il silenzio degli esercizi 17 e 18: radioaltimetro e Doppler si spengono dalla pagina **STAT** dell'MFD, sottopagina **AVI** (tasto INT). I nastri di prima si rivedono senza le frasi. La mascherina e la scheda dei comandi delle opzioni non nominano il tasto 5: restano invariate, come alla 0.88.0.*

*0.91.1: nessun tasto, pulsante o bit sul nastro nuovo o cambiato. Nel debriefing d'un esercizio con molte fasi `PageDown` e `PageUp` voltano anche le fasi che non stanno nel foglio (sopra). Mascherina e scheda comandi delle opzioni non cambiano.*

*0.92.0: la qualità dell'avversario non aggiunge, non cambia e non sposta nessun tasto, pulsante o bit sul nastro. Sulla scheda degli ordini le **frecce su e giù**, che lì non facevano niente, scelgono la riga SITUAZIONE o la riga AVVERSARIO, e le frecce a sinistra e a destra cambiano quella scelta; il clic va sulla riga che tocca (sopra). Sono i comandi `cloche` di sempre. Nella partita veloce e nell'editor la riga AVVERSARIO si cambia come le altre righe. In volo niente cambia. Mascherina e scheda comandi delle opzioni non cambiano: non elencano i tasti delle schermate.*

*0.93.0: la zona delle operazioni e il cielo civile per gradino non aggiungono, non cambiano e non spostano nessun tasto, pulsante o bit sul nastro. Nell'editor, in guerra limitata, il clic sulla carta sceglie e porta anche i vertici rossi della zona, come i punti della rotta (sopra). Mascherina e scheda comandi delle opzioni non cambiano.*

*0.94.0: i segni del civile e i voli anonimi non aggiungono, non cambiano e non spostano nessun tasto, pulsante o bit sul nastro. Il traffico previsto si legge sul foglio 2 dell'ordine, che si apre col clic di sempre; il lampo del radar meteo si vede sull'SPO-15 e si sente in cuffia (§6.5). Mascherina e scheda comandi delle opzioni non cambiano.*

*0.95.0 (nodo 95, «Ogni arma può sbagliare», regola `errore_095`): nessun tasto nuovo. Le tre porte, il nesso, le conseguenze, il fuori corridoio e l'ombra d'un aereo di linea non aggiungono, non cambiano e non spostano nessun tasto, pulsante o bit sul nastro (capitolo 10, §10.17). Mascherina e scheda comandi delle opzioni non cambiano.*

*0.96.0 (nodo 96, «Il fascicolo e le missioni del sospetto», regola `fascicolo_096`): nessun tasto nuovo. Sulla pagina FASCICOLO del debriefing le frecce su e giù scorrono le righe, come sul VERBALE (volume 1, §12.5); le frecce a sinistra e a destra sfogliano le pagine, che ora sono otto. Il compito «segui e riferisci» usa la leva IRST della console destra, col mouse, come prima (capitolo 9, §9.14.1). Nessun tasto, pulsante o bit sul nastro aggiunto, cambiato o spostato. Mascherina e scheda comandi delle opzioni non cambiano.*

*0.97.0 (nodo 97, «L'avversario in pace e in crisi», regola `avversario_097`): nessun tasto nuovo. Le pattuglie, i rinforzi, la dispersione dei reparti, le esche, l'informazione che invecchia e le reazioni dopo che vi hanno scoperti non aggiungono, non cambiano e non spostano nessun tasto, pulsante o bit sul nastro (capitolo 10, §10.18; capitolo 12, §12.1.14). Le righe «DIFESE: …» si leggono sull'ordine come le altre righe a matita, e le due carte, del briefing e del debriefing, si usano come prima. Mascherina e scheda comandi delle opzioni non cambiano.*

*0.98.0 (nodo 98, «L'avversario in guerra», regola `avversario_098`): nessun tasto nuovo. Il cielo di guerra, i pacchetti della NATO, le ondate del Patto, le scorte in comune, il fuoco amico al rientro e l'incursione sulla Sosna non aggiungono, non cambiano e non spostano nessun tasto, pulsante o bit sul nastro (capitolo 10, §10.19; capitolo 12, §12.1.15). La pista chiusa si legge sul registro e nel debriefing, e si atterra come prima. C'è un'opzione nuova da riga di comando, non un tasto: `--guerra-aperta`, insieme a `--teatro-ore`, mette il teatro già in guerra aperta (volume 2, capitolo E5, §E5.3.13). Mascherina e scheda comandi delle opzioni non cambiano.*

*0.101.1 (correzione 0.101.1, regole `radar_01011` ed `eiettore_01011`; D86 senza regola): nessun tasto nuovo, nessun bit sul nastro. La riga PATTO nella partita veloce e nell'editor (capitolo 14) si usa come le altre: clic a sinistra della metà indietro, a destra avanti (riga «Clic su una riga del pannello dell'editor» qui sopra, che vale anche per la partita veloce). Le righe della partita veloce sono più basse di quattro punti e quelle del pannello dell'editor di uno, perché ci stia la riga nuova: i bottoni restano dove sono. Mascherina e scheda comandi delle opzioni non cambiano.*

*0.102.0 (nodo 102, «L'identità dalla rete NATO alla batteria», regola `rete_102`): nessun tasto nuovo, nessun bit sul nastro. L'identità che il centro manda alle batterie I-HAWK, il collegamento che cade e il modo autonomo non aggiungono, non cambiano e non spostano nessun tasto, pulsante o spia (capitolo 10, §10.21): si leggono nel debriefing. Mascherina e scheda comandi invariate.*

*0.102.1 (correzione 0.102.1, «La chiamata del controllore civile, poi la portata del PAR e l'IFF della batteria», regole `controllore_01021` e `portata_01012`): nessun tasto nuovo, nessun bit sul nastro. Lo schermo dei radar, la portata del secondario e il controllore civile che riconosce un volo noto non aggiungono, non cambiano e non spostano nessun tasto, pulsante o spia (capitolo 10, §10.2). Mascherina e scheda comandi invariate.*

*0.102.2 (correzione 0.102.2, «I caccia d'allarme NATO che arrivano tardi», regola `allarme_01022`): nessun tasto nuovo, nessun bit sul nastro. Cambia solo chi guida i caccia d'allarme da terra (volume 2, E4, §E4.14.7). Mascherina e scheda comandi invariate.*

*0.104.0 (nodo 104, «Cavalleria a terra», regola `sickels_104`): nessun tasto nuovo, nessun bit sul nastro. La missione si vola coi comandi di sempre: `L` per il laser, `Spazio` per le due KAB-500L, la torretta. Sulla scheda degli ordini «Cavalleria a terra» è il № 22, sulla seconda pagina dopo «Scorta che non c'è» (tasto `6`; capitolo 12, §12.1.1 e §12.2.8). Mascherina e scheda comandi invariate.*

*0.104.1 (correzione 0.104.1, «I piccoli difetti della rilettura», D93, regola `d93_01041`): nessun tasto nuovo, nessun bit sul nastro. Cambiano la sigla del tipo sull'SPO-15 (dalla cartuccia: CAC per un caccia, MED per tutta l'HAWK) e ciò che si accende con la Beryoza spenta all'interruttore della pagina AVI: niente più AGG sull'HUD né spia PERICOLO per l'aggancio (volume 1, §6.5). Mascherina e scheda comandi invariate.*

*1.1.0 (nodo 105, «Il fotoregistratore della torretta e la fisica dell'immagine», regola `fkp_105`): nessun tasto nuovo, un uso nuovo e un bit sul nastro. `K`, `*` del tastierino e X del gamepad, che non facevano niente, scattano il ФКП: uno alla pressione, tenuti uno al secondo (capitolo 8, §8.2.1); l'azione `scatto` è ora un comando tenuto, e il tasto tenuto va nel nastro (bit 62). Sulla pagina REG il quarto tasto in alto, **ФКП**, accende e spegne l'automatico. Nel debriefing, sulla pagina FOTO, su e giù scelgono il fotogramma e `PageUp` e `PageDown` saltano di dieci. La mascherina e la scheda dei comandi delle opzioni: la voce SCATTO ha la descrizione nuova («SCATTO DEL FOTOREGISTRATORE FKP: TENUTO, UNO AL SECONDO»), il resto è quello della 1.0.0.*

*1.2.0 (nodo 106, «Il contenitore Rakurs, la pagina RIC e l'ascolto ELINT», regola `rakurs_106`): nessun tasto diretto nuovo, nessun bit sul nastro. Il Rakurs si comanda dai **tasti della pagina RIC** dell'MFD destro (capitolo 8, §8.3), che si raggiunge con PAG dopo STAT quando il contenitore è nel carico: 1 PAN (panoramica), 2 OBL (obliqua), 3 DES/SIN (il lato dell'obliqua), 4 IR (IR a righe), 5 ELI (ELINT), 6 FIN (finestrelle), 7 AUTO, 8 TV, 0 PAG; sui tasti `1`…`0` della tastiera con l'MFD destro attivo, o col clic. I tasti dell'MFD vanno già sul nastro: i nastri restano nel formato di prima. `K` e `*` del tastierino restano lo scatto del ФКП; `J`, `O`, `F` e `I`, che il concept 05 §4.4 dava al contenitore, restano la luce della cabina, le opzioni, la visiera e gli aiuti (decisione C5 dell'utente): la tabella di `docs/05` §4.4 è superata su questo punto. Nel **debriefing**, sulla pagina FOTO, il `/` del tastierino (il tasto del canale della torretta) gira il rullo: ФКП, PAN, OBL, IR, ELINT; anche col clic sulle linguette. La mascherina e la scheda dei comandi delle opzioni si fanno dal catalogo dei comandi, che non cambia: restano quelle della 1.1.0.*

*1.3.0 (nodo 107, «Il fascicolo del bersaglio e l'identificazione dichiarata», regola `fascicolo_107`): nessun tasto diretto nuovo, nessun bit sul nastro. Il fascicolo si apre sull'**MFD sinistro** premendo di nuovo **CART** (il tasto `1` della tastiera con l'MFD sinistro attivo, o il clic): la pagina **FASC**, e CART torna alla carta (capitolo 8, §8.4). I tasti della pagina, `6`…`0` della tastiera: PAG gira le sottopagine CARTA, FOTO, SCHEMA, SAGOME, CRITERI; sulla FOTO SAT/AGE, ROT, SCA, SPO (e, spostando, OVE, EST, NOR, SUD, FIN); sui CRITERI SU, GIÙ, SPU o DIC, AZZ (§8.5). I tasti dell'MFD vanno già sul nastro: i nastri restano nel formato di prima. `F` resta la visiera e `I` gli aiuti (decisione C5): la tabella di `docs/05` §4.4 (`F`, `Maiusc+F`, `Invio`, `I`) è superata, e il confronto affiancato in vista sensore col LAMPO non c'è. Nel **briefing** il cartellino FASCICOLO DEL BERSAGLIO si apre col clic; a fascicolo aperto un clic a destra del foglio volta avanti, a sinistra indietro, fuori lo chiude, e le frecce a destra e a sinistra voltano anch'esse. Nel **debriefing**, sulla pagina FOTO, il `/` del tastierino gira anche la sesta linguetta, **ID**, e lì un clic su una dichiarazione porta al suo fotogramma ФКП. Nelle **opzioni**, scheda GENERALE, la voce NOME DEL BERSAGLIO (AUTOMATICO o DICHIARATO). La mascherina e la scheda dei comandi delle opzioni si fanno dal catalogo dei comandi, che non cambia: restano quelle della 1.1.0.*

*1.6.0 (nodo 110, «L'azione sul nastro, non il punto»): nessun tasto nuovo, cambiato o spostato, e lo stesso per clic, rotella e trascinamenti. Cambia che cosa ne resta sul nastro: l'azione, non il punto dello schermo (capitolo 15, §15.4).*

*1.8.0 (nodo 112, «La tela», regola `tela_960`): nessun tasto nuovo, cambiato o spostato, nessun bit sul nastro. **Comandi nuovi col mouse**, nella vista frontale: le due colonne MOTORI e ARMI E SAU (capitolo 2, §2.3.0). Ogni pezzo aziona un comando che c'era già in `F7`, in `F8` o sulla pagina SAU; di nome nuovo ci sono solo i tre tasti **QUOTA**, **ROTTA** e **SUOLO**, che fanno quel che fanno QUO, ROT e SUO sulla pagina SAU. La domanda sullo schermo pieno, che può comparire una volta alla prima apertura, si risponde col clic, con le frecce e `Invio`, o con `Esc` (§2.10.1). Mascherina e scheda comandi invariate: dicono i tasti.*

*1.9.0 (nodo 117, «Il libretto del pilota»): nessun tasto nuovo, cambiato o spostato, nessun bit sul nastro. Chiudere la finestra in volo, o ESCI DAL GIOCO dalla pausa, ora vale come CHIUDI IL VOLO (capitolo 15, §15.1). Dalla pausa, CHIUDI IL VOLO fa lo stesso passo del tasto `E`, e il clic sul menù non arriva più in cabina.*

*1.10.0 (nodo 118, «Gli obiettivi»): nessun tasto nuovo, cambiato o spostato, nessun bit sul nastro. Gli obiettivi si leggono a gioco chiuso con `--obiettivi` (capitolo 15, §15.9).*

*1.11.0 (nodo 113, «Il resto della cabina»): nessun tasto nuovo, cambiato o spostato, nessun bit sul nastro. I comandi di `F3`, `F6`, `F7`, `F8`, `F9` e dell'MFD a pieno schermo sono gli stessi, in posti nuovi e coi nomi per intero (capitolo 2, §2.9.1). Col mouse, a pieno schermo, si premono anche i dieci tasti dell'altro MFD.*

*1.12.0 (nodo 114, «Prima del volo»): nessun tasto nuovo, cambiato o spostato, nessun bit sul nastro. I bottoni dei fogli a terra sono gli stessi, in posti nuovi. Il destro tenuto, che nel briefing sposta la carta, sulla foto del fascicolo aperto fa scorrere la foto, se è più larga della sua finestra (capitolo 8, §8.4).*

*1.13.0 (nodo 115, «Dopo il volo»): nessun tasto nuovo, cambiato o spostato, nessun bit sul nastro. Al tavolo, nel debriefing, nell'editor e nella vista divina i bottoni sono gli stessi, in posti nuovi. Gli strumenti del tavolo restano in vista mentre si fa una marca, e lì si possono toccare anche col mouse.*

*1.14.0 (nodo 120, «Il quaderno del pilota»): nessuna azione nuova nel catalogo dei comandi, nessun bit sul nastro. `L` (`laser`), che a terra non faceva niente, sulla scheda degli ordini e nel debriefing apre il quaderno e nel quaderno lo chiude; in volo resta il laser. Le voci LIBRETTO e OPZIONI stanno affiancate in fondo alla scheda degli ordini. Dentro valgono i tasti della tabella «Nel quaderno del pilota». La **mascherina** scrive LASER LIBRETTO sul tasto, e la **scheda dei comandi** delle opzioni «LASER; ORDINI E DEBRIEFING: IL LIBRETTO». Nelle **opzioni**, scheda GRAFICA, CARTONCINI AL DEBRIEFING e SEGNO IN VOLO.*

*1.15.0 (nodo 121, «La telemetria nel quaderno»): nessuna azione nuova nel catalogo dei comandi, nessun bit sul nastro. Nel quaderno le linguette sono quattro (`1`–`4`), il filtro passa da `4` a `5` e l'ambito da `5` a `6`. Nella sezione TELEMETRIA, e in parte nella pagina TELEMETRIA del debriefing, prendono un significato `C`, `E`, `G`, `=`, `-`, `,`, `.` e i tasti del campo (tabella sopra). La mascherina e la scheda dei comandi lo dicono alle voci di questi tasti.*

*1.4.0 (nodo 108, «Il rientro, il tavolo luminoso e il valore dell'informazione», regola `tavolo_108`): nessun tasto diretto nuovo, nessuna azione nuova nel catalogo dei comandi, nessun bit sul nastro. Al rientro e al tavolo luminoso valgono i tasti di sempre (sopra, «Al rientro»): le frecce, `PageUp` e `PageDown`, `Invio`, i tasti `1`…`0` degli MFD, il clic e la rotella. Le marche e il rapporto rapido non sono comandi di volo: stanno nel file `.tav` accanto al nastro, e il nastro non cambia formato. Nel debriefing, sulla pagina FOTO, la settima linguetta **VAL** (il `/` del tastierino gira anche lei); lì su e giù scorrono le marche e `0` riporta al tavolo. Nelle **opzioni**, scheda GENERALE, la voce FASCICOLO SENZA ERRORI (SÌ o NO). `Esc` al rientro torna indietro d'un passo e non esce dal gioco. La mascherina e la scheda dei comandi delle opzioni si fanno dal catalogo dei comandi, che non cambia: restano quelle della 1.1.0.*
