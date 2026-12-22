# 12 — Gli MFD di Prizrak sul tablet Android

Integrazione sperimentale I14 del 12 dicembre 2026 sulla base v0.102.1. Nessuna modifica al formato dei nastri.

## Come provarla

Dalla radice del progetto su Linux eseguire `./tablet.sh`. Lo script aggiorna il solo eseguibile in `engine/build-mfd` e avvia il [servizio locale](../tools/tablet/avvia.py). Con `./tablet.sh --sola-lettura` il PC esclude i tocchi. Eventuali argomenti del gioco vanno dopo `--`. L'avvio ordinario rimane indipendente dal tablet.

Installare [Prizrak MFD per Android](../android/PrizrakTablet/README.md) e seguire l'abbinamento indicato sul terminale. Avviare un volo. In cabina il tablet mostra i due strumenti. Il pulsante Coppia cicla fra le tre disposizioni. La pressione dà un riscontro visivo e, se abilitato da Android, tattile. Il segno di spunta indica il numero dell'ultima pressione accettata dal gioco. Un tasto ignorato non incrementa la conferma. La superficie centrale non interpreta gesti.

### Realizzazione e differenze rispetto allo studio iniziale

- Il [collegamento nel motore](../engine/app/tablet_mfd.cpp) riceve i tocchi prima del passo. Invia le immagini a cadenza nominale massima di 20 Hz più gli aggiornamenti immediati. In vista frontale e bassa copia le due zone già disegnate. Fuori campo prepara il pannello su una tela separata. In vista esterna, pausa, replay e fuori dal volo i dati sono oscurati. Con il blocco appunti aperto la copia resta in lettura.
- La selezione dell'MFD e il suo tasto entrano insieme nei campi già previsti da PRZRPLY9 (e, dalla 1.6.0, da PRZRPLYA: lì non è cambiato niente). Se arriva un comando locale di interfaccia nello stesso passo, prevale il PC. Il gioco scarta duplicati e immagini più vecchie di 400 ms. La revisione è comune alla coppia e cambia con la vista, le pagine, il lato attivo e le legende. Si può annullare una pressione anche per una variazione sull'altro schermo.
- Il servizio Python 3 e OpenSSL usa una coppia locale di socket a datagrammi. UDP 18512 serve alla ricerca e TCP 18512 al canale TLS. Si confrontano i primi 16 caratteri esadecimali dell'impronta SHA-256 e si conferma un PIN di sei cifre generato ad ogni avvio. Il tablet memorizza l'impronta completa, con PIN solo in memoria. Un client per volta, nessun QR o registro di dispositivi. La chiusura del servizio revoca la sessione. La chiave privata rimane sul PC.
- Ogni pacchetto contiene un prefisso di 4 byte con la lunghezza compressa e un flusso zlib completo. In chiaro sono 54 544 byte. Quattro interi senza segno a 32 bit in ordine di rete indicano fotogramma, revisione, ultima conferma e stato (0 oscurato, 1 lettura, 2 interattivo). Seguono 768 byte RGB e i due pannelli indicizzati. Il dispositivo restituisce lato e posizione del pulsante, senza coordinate del desktop. Non si accodano comandi da ripetere alla riconnessione.
- Collaudo fisico sul tablet 2560 × 1600 via Wi-Fi con banco a posa fissa del motore. Due pressioni NAV ricevute, conferma 2 letta sull'app e ritorno alla carta tramite clic sul PC. Mancano la misura della latenza in volo e una sessione prolungata sulla rete di casa.

### Risultati delle prove del 12 dicembre

La compilazione pulita ha superato 1 055 casi su 1 055 e 70 replay di riferimento su 70. Il pilota automatico di «Porta aperta» ha conservato l'impronta `6A78DFAAD2A08B30` a 28 776 passi, PARZIALE 3 in 479,6 s. Il suo nastro coincide byte per byte con quello della 0.102.1.

Su un volo di «Porta aperta» il client sintetico ha alternato 100 volte NAV e CART tramite TLS su loopback. Ad ogni conferma ha atteso 35 ms prima della pressione successiva. Dal momento dell'invio alla ricezione e decompressione del fotogramma di conferma si sono misurati 52,95 ms di mediana e 68,94 ms al 95° percentile. Dimensione media dei messaggi con prefisso 3 593 byte. Tutte le pressioni sono state confermate. Il [nastro della prova](../prova_a_mano/consegne/tablet_mfd/tocchi.prz) dura 312 passi e si rilegge senza il servizio attivo. È un campione breve che non raggiunge il primo controllo periodico a 600 passi. La prova automatica in `engine/test/prove_tablet.cpp` confronta direttamente pagina e impronta al primo passo.

Il tempo misurato esclude il Wi-Fi, il tocco fisico e la presentazione Android. La prova non certifica la latenza del tablet. Le cinque prove di collegamento si eseguono a servizio spento con `python3 -B tools/tablet/test_avvia.py -v`. Per le prove C++ usare `engine/build-mfd/prove --test-case='tablet:*'` dopo aver compilato anche il bersaglio `prove`.

Le sezioni seguenti conservano lo studio originale e le ipotesi da confrontare con questa prima versione.

## I due pannelli con il client Kotlin sul PC

Il [collaudo integrato](../tools/tablet/collaudo/esegui.sh) usa il motore compilato, il servizio TLS e le classi Kotlin della build di debug Android eseguite sulla JVM locale. Dalla radice del progetto, con JDK 21, librerie C++ aggiornate, app debug già compilata e porta 18512 libera, eseguire il comando seguente. Sostituire il percorso della build se diverso.

```bash
bash tools/tablet/collaudo/esegui.sh engine/build-d78
```

Il banco crea in una cartella temporanea una nuova identità e una partita isolata. Alterna NAV e CART a sinistra e cambia pagina a destra. Dopo 50 conferme chiude la connessione, ne apre una nuova e richiede altre 50 conferme con il contatore ripartito da zero. Il motore verifica il lato attivo, il tasto e il cambio pagina. Il replay viene ricostruito in memoria senza usare gli ingressi del tablet.

Il 12/12/2026 sono arrivati **100 comandi su 100**, 50 per lato. Dal richiamo di `tocco` al quadro decodificato dal client la mediana è stata di 50,85 ms e il 95° percentile di 67,64 ms. Il replay di 1 200 passi (20 secondi simulati) ha superato entrambi i controlli. Sono passati anche i cinque test Python del servizio, le cinque sequenze del client JVM e i tre casi C++ dedicati al tablet, con 641 asserzioni.

Restano da misurare la latenza effettiva sul dispositivo, la tenuta in volo prolungato e la ripresa dopo una perdita del Wi-Fi. Il cambio di connessione del banco è volontario e usa lo stesso processo di gioco.

## La prova che vogliamo fare in cabina

Il pilota guarda fuori sul PC. Sul tablet in orizzontale vede il pannello verde a sinistra e quello ambra a destra. Tocca NAV sul sinistro. Cambiano insieme pagina, legende e bordo attivo in cabina e sul tablet. Col mouse sul PC torna alla carta e il tablet lo segue. Se ingrandisce il sinistro sul tablet, la vista sul PC resta dov'era. Anche guardando di lato, gli strumenti sul tavolo devono restare vivi.

Ogni MFD ha un solo stato, di proprietà del gioco. Il tablet decide soltanto come disporre gli strumenti. In verticale li impila. In modalità singola usa tutto lo spazio utile per uno strumento mantenendo le proporzioni. Nessuna barra sopra le legende. Vibrazione facoltativa al tocco, conferma effettiva soltanto dal PC.

## Che cosa recuperare da Melchior KSP

Nel progetto fratello, `docs/12_tablet.md` §§2.2, 3.2–3.6 e `android/MelchiorTablet` descrivono e realizzano due esperienze distinte. Gli schermi indipendenti sono interattivi, le copie di cabina sono in sola lettura. Qui servono copie interattive.

Riprendere in una app Kotlin separata le parti utili di Scoperta.kt, Collegamento.kt e MainActivity.kt, con identità, credenziali e porta proprie. Lasciare intatta l'app KSP. Adattare MfdView.kt alla cornice Prizrak. Il protocollo grafico di Disegnatore.kt sarebbe costoso da replicare in C++ e rischierebbe differenze nei caratteri. Prizrak ha già pronti tutti i pixel necessari.

## Il pannello è l'unità da trasmettere

- [Geometria](../data/cockpit/prizrak.toml) e [cornice](../engine/grafica/src/cockpit.cpp) definiscono due pannelli di 160 × 168 pixel. La finestra centrale misura 128 × 90. Sopra e sotto ci sono cinque pulsanti lisci per fila. La legenda adiacente cambia funzione e intensità.
- [Tela](../engine/grafica/include/grafica/tela.hpp) conserva un byte per pixel. Trasmettere i due pannelli completi e la palette effettiva della presentazione. Su Android espandere gli indici e ingrandire senza interpolazione. Con 2560 × 1600 pixel utili, la coppia a 8× occupa 2560 × 1344 senza margine orizzontale. A 7× resta spazio anche per la separazione. Scegliere la scala sulla superficie realmente disponibile.
- [Disegno in volo](../engine/app/volo_prova.cpp) e [pagine](../engine/app/volo_mfd.cpp) mostrano perché copiare solo pagina_tela_ sarebbe fragile. È un buffer condiviso, alcune pagine hanno percorsi propri e uno schermo spento può uscire prima di aggiornarlo.
- Primo esperimento nella vista frontale, con copia delle due zone complete prima delle sovrimpressioni personali come puntatore e aiuti. Individuare le zone per nome. Per le altre viste estrarre un disegno comune su due piccole tele, riusabili anche dalla cabina. Verificare che il disegno fuori vista non alteri cache usate dai clic, palette, stato o sequenza casuale. Evitare di renderizzare due volte l'intera cabina. Se manca un pannello segnalare l'indisponibilità, senza mostrare dati vecchi come attuali.

### Bilancio dei dati

Due pannelli interi occupano 53 760 byte per aggiornamento. A 20 aggiornamenti al secondo sono 8,60 Mbit/s prima di intestazioni e palette. Partire da 20 Hz, aggiornare subito al cambio pagina e misurare prima di introdurre differenze tra fotogrammi.

| Istantanea di archivio | Sinistro in byte | Destro in byte |
|---|---:|---:|
| Nodo 90, cabina_sonda_fuori | 1 083 | 1 015 |
| Nodo 91, cestello_sulla_sonda_cabina | 1 255 | 1 015 |
| Nodo 91, notte_cabina_cestello_luci_minime | 1 581 | 2 011 |

Misura locale sui PNG indicizzati 640 × 480 delle consegne. Per ciascuno, letti gli indici nei rettangoli di origine (160,312) e (320,312), compressi separatamente con zlib livello 1, senza palette. Tre immagini ferme indicano che conviene provare la compressione. Per dimensionare la rete serve una sequenza in movimento. Usare il formato grezzo quando più piccolo.

## Collegamento e comandi

1. Servizio locale disattivato di serie, attivabile sul PC. Ricerca UDP con identificatore Prizrak distinto da KSP e indirizzo manuale di riserva. Connessione TCP protetta con TLS, impronta del certificato verificata tramite QR sul PC e autorizzazione revocabile per dispositivo. Prevedere anche confronto manuale dell'impronta e codice temporaneo a tentativi limitati. Un solo tablet di comando. Nessun servizio cloud.
2. Il gioco pubblica una coppia coerente di pannelli con numero di passo, identificativo di sessione, versione della palette, revisione dei comandi per lato e geometria dei tasti. Un thread separato comprime e invia. Conservare solo l'ultima coppia in attesa, limitare i dati in transito e risincronizzare con immagine completa al rientro. Il passo a 1/60 s non aspetta mai la rete.
3. Riutilizzare la geometria di Cockpit::tasto_mfd. Pulsante e legenda formano un'unica area. Alla pressione evidenziare, al rilascio nella stessa area inviare una sola volta sessione, progressivo, lato, indice 0–9 e revisione vista al contatto. Uscita dal tasto, annullamento Android o cambio di orientamento annullano il gesto. Il vetro centrale rimane inattivo nella prima prova.
4. Il PC verifica sessione, duplicati, freschezza, pagina, disponibilità e permessi correnti. Cambiare revisione se cambia il significato di un tasto, anche a legenda identica. Un semplice aggiornamento dell'orologio non invalida il tocco. Confermare il progressivo con esito e passo applicato. In caso di conflitto nello stesso passo dare precedenza al comando locale e segnalare il rifiuto. Mai ritentare automaticamente un tocco.
5. In pausa, replay e fuori dal volo bloccare i comandi e svuotare le richieste. Se il collegamento cade, oscurare i dati con un avviso distinto dallo schermo spento di bordo. Alla ripresa attendere stato completo e nuova sessione prima di riabilitare il tocco.

## Il vincolo dei nastri

Il numero di tasto da tastiera agisce sul display attivo. Il clic locale seleziona anche il lato. In [scena_missione.cpp](../engine/app/scena_missione.cpp) i comandi vengono ripuliti prima di volo_->passo e registrati dopo. Un richiamo diretto dal thread di rete a premi_tasto_mfd perderebbe questo percorso.

Per la prima prova accettare soltanto la vista frontale normale e i tasti di navigazione. Tradurre l'evento in un clic equivalente al centro del pulsante attraverso la geometria del cockpit, prima della pulizia dei comandi. Confrontare al medesimo passo con un clic locale nella stessa posizione. In altre viste coordinate simili possono cadere su comandi diversi.

Prima di estendere il controllo fuori vista, verificare se i campi registrati consentono di combinare selezione del lato e tasto nello stesso passo, con gli stessi controlli di disponibilità e lo stesso risultato del clic. Se manca equivalenza, introdurre un evento logico versionato con lato e tasto e la relativa regola RegoleVolo disabilitata sui vecchi nastri. Nessun dato di rete nel replay. Per la carta valutare il trascinamento solo dopo aver verificato rilascio, perdita del contatto e riproducibilità.

## Criteri per passare alla versione utilizzabile

| Tappa | Prova di accettazione |
|---|---|
| Due strumenti in lettura | Confrontare pixel, legende e colori per giorno, notte, variazione luce e display spento. Controllare anche il cambio di vista. |
| Primo tocco NAV | Un tocco produce un solo cambio sul lato giusto. Provare anche il percorso inverso col mouse e il cambio pagina mentre il dito è ancora appoggiato. |
| Tablet reale | Misurare su rete domestica il tempo dal rilascio al fotogramma confermato sul tablet. Obiettivo iniziale sotto 100 ms al 95° percentile su 100 tocchi. Misurare carico e regolarità sul PC con servizio spento, acceso e sotto congestione. |
| Robustezza | Rotazione, sospensione Android, due dita, perdita Wi-Fi, riconnessione, pausa, nuova missione e client non abbinato. Zero tocchi residui. |
| Regressione | Build pulita, prove, impronta di riferimento con e senza tablet in lettura, nastri storici in serie, nuovo nastro tattile riprodotto col servizio spento. Confrontare con input locale allo stesso passo. |

Registrare la funzione nei tre volumi del manuale al momento dell'implementazione e aggiornare le schede comandi se si introducono nuovi comandi. Questa proposta non assegna un nodo o una versione.
