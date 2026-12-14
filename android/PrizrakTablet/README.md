# Prizrak MFD per il tuo tablet

Android 8 o successivo. Il pacchetto `it.melchior.prizrak.tablet` può convivere con Melchior MFD. Dalla radice del progetto sul PC esegui `./tablet.sh` oppure `./tablet.sh --sola-lettura`. Il servizio PRZMFD1 usa UDP e TCP 18512. Il debug wireless si può spegnere dopo l’installazione.

## Installazione su questa macchina

Attiva il debug wireless sul tablet. Per il primo abbinamento ADB apri «Associa dispositivo con codice» e usa l'indirizzo e la porta mostrati in quella finestra. Per la connessione usa invece la porta nella schermata principale del debug wireless. Se il tablet compare già come `device`, passa direttamente all'installazione.

```bash
source ~/Android/env.sh
cd /media/randolph/Data/Claude/melchior-f19_f117/android/PrizrakTablet
adb pair IP_TABLET:PORTA_ABBINAMENTO
adb connect IP_TABLET:PORTA_DEBUG
adb devices
adb install -r app/build/outputs/apk/debug/app-debug.apk
adb shell am start -n it.melchior.prizrak.tablet/.MainActivity
```

## Collegamento al gioco

1. Metti PC e tablet sulla stessa LAN e attiva il servizio sul PC. Lascia aperti sul PC il PIN e l'impronta. L'app cerca il primo PC che risponde. Se il broadcast è filtrato, apri **Rete**, scrivi l'IPv4 del PC senza porta e premi **Connetti**. Svuota il campo per tornare alla ricerca automatica.
2. La prima connessione serve a leggere il certificato e si interrompe prima dell'autenticazione. Confronta tutte le prime 16 cifre esadecimali SHA-256 con quelle visualizzate dal gioco. Se coincidono, spunta la casella, inserisci le sei cifre del gioco, inclusi eventuali zeri iniziali, e premi **Abbina**. Il codice ADB serve soltanto all'installazione.
3. L'app conserva l'impronta completa del DER e la ricontrolla durante TLS prima di inviare il PIN. Il PIN rimane in memoria per la riconnessione. Quando riapri l'app dopo la chiusura del processo dovrai reinserirlo. Se il PC nega l'accesso o non conferma il PIN, apri **Rete → Connetti** per riprovare. Se hai cambiato PC o certificato, verifica la causa e usa **Rete → Dimentica PC** per ripartire.
4. Tocca **Coppia** per passare a **Sinistro**, poi **Destro**, poi di nuovo **Coppia**. Ruota il tablet per impilare i pannelli. La vista è locale. In **Interattivo** premi e rilascia sullo stesso tasto o legenda. Il lampo indica il contatto. Il segno ✓ riporta solo l'ultimo progressivo accettato dal PC. Il protocollo non distingue un rifiuto da una conferma ancora in attesa.
5. Prova il cambio pagina dal PC mentre tieni premuto, l'uscita dal tasto, due dita e la rotazione. Nessuno di questi gesti deve produrre un comando residuo. In sola lettura i pannelli restano visibili. Fuori linea o a connessione persa vengono oscurati. Dopo 4 secondi senza dati la lettura scade. Alla riconnessione i tocchi ripartono da 1.

## Ricompilazione e prova locale

Dalla stessa directory, con l'ambiente Android caricato e il servizio del gioco spento per lasciare libera la porta locale.

```bash
./gradlew --offline assembleDebug
./gradlew --stop
"$ANDROID_HOME/build-tools/37.0.0/apksigner" verify --verbose app/build/outputs/apk/debug/app-debug.apk
./prove/esegui.sh
```

La prova usa le classi Kotlin della build debug sulla JVM con un server Python su 127.0.0.1 e un certificato temporaneo OpenSSL. Controlla abbinamento, impronta diversa, PIN rifiutato, palette, stati, numeri senza segno, comando e conferma su due connessioni. Per il broadcast UDP, il rendering e il touch serve la prova sul dispositivo.
