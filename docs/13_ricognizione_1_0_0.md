# Prizrak verso la 1.0.0

Ricognizione del 12 dicembre 2026 su `main`, commit `19b9e8f` con modifiche locali. Ultimo tag e versione del motore 0.102.1. La decisione C13 resta dell’utente.

## Quale versione vogliamo chiudere

La [visione, §16](00_VISIONE.md) propone una prima esperienza completa su Fulda nel 1986, dalla scelta della missione al debriefing e al replay. Il [catalogo, tappa 2](09_catalogo_e_percorso.md) associa a questo traguardo anche una rosa di missioni. Il ciclo è già percorribile. La distanza dalla 1.0 dipende soprattutto da quali missioni scegliamo di garantire.

**Raccomandazione** — conservare come riferimento le quattro missioni principali del [dossier 08, §4.9](ricerca/08_teatri_terreno_e_bersagli.md). Prima di sviluppare le tre assenti, chiarire il confine con la tappa 3. Se si preferisce chiudere con le 13 schede attuali, registrare in C13 il cambio di perimetro e le esperienze che si accetta di rimandare.

| Missione proposta | Riscontro in data/missioni | Conseguenza |
|---|---|---|
| Porta aperta | Presente, anche come nastro di riferimento | Ripetere il ciclo completo sulla candidata |
| Occhio della Rhön | Assente. «Occhio spento» è offerta solo nei gradini 2 e 3 | Decidere se la ricognizione in pace rientra nella 1.0 o resta con G10 nella tappa 3 |
| Nodo di Kirchheim | Assente | Da realizzare se si mantiene la rosa originale |
| Cavalleria a terra | Assente | Da realizzare se si mantiene la rosa originale |
| Fumo su Eichhof | Assente, facoltativa fin dalla proposta | Rinviabile |

Un secondo punto da esplicitare è il terreno. La visione §11 indica un obiettivo di 30 m per la zona centrale. Il [teatro attuale](../data/terreno/fulda/terreno.toml) usa una griglia di 4000 × 4078 campioni a 90 m per circa 360 × 367 km. Propongo di accettare questa base per la 1.0 e valutare separatamente un cambio di risoluzione e i suoi effetti sui replay.

## Risultati ripetibili

| Gruppo | Avvii riusciti | Ordini del menu |
|---|---:|---|
| Guerra fredda | 6/6 | 15, 16, 17, 18, 20, 21 |
| Crisi | 4/4 | 15, 17, 20, 21 |
| Guerra limitata | 5/5 | 10, 11, 12, 14, 19 |
| Guerra convenzionale | 6/6 | 9, 10, 11, 12, 13, 14 |
| Addestramento e volo libero | 19/19 | Esercizi 1–18 e volo libero |
| **Totale** | **40/40** | **13 missioni in 21 combinazioni, 18 esercizi e un volo libero** |

La [prova](../tools/verifica_slice/catalogo.cpp) interroga il menu attraverso le funzioni del motore, disegna il briefing, conferma, avanza di 600 passi senza input, disegna il volo, serializza e rilegge il nastro e controlla il primo riscontro del replay. Tutti i casi raggiungono 10 secondi senza divergenze. Restano fuori la navigazione fisica dei menu, il giudizio visivo, la conclusione del volo e il debriefing.

Per ripetere la prova dalla radice dopo aver compilato il motore, eseguire `bash tools/verifica_slice/verifica.sh engine/build-d78` sostituendo il percorso con quello della build in esame. Lo script usa cartelle temporanee e confronta i risultati con [l’elenco del 12 dicembre](../tools/verifica_slice/attesi.tsv). Le colonne indicano gruppo, ordine, nome, passi, controlli, divergenza ed esito. Il gruppo 4 indica l’addestramento. Se cambia il menu, verificare le differenze prima di aggiornare l’elenco.

## Che cosa è già coperto

- **E4** — Cintura nord, Occhio spento, Colonna di Hersfeld, Waldheide, Lauda e Zona stretta abilitano `altri_siti` e lasciano il meteo al teatro. La richiesta minima della tappa 2 è soddisfatta. Rimane da valutare la distribuzione geografica complessiva.
- **H2** — Nessuna delle 13 schede specifica `[carico]`. [La scena di configurazione](../engine/app/scena_carico.cpp) applica valori predefiniti e consente eccezioni. Verificare per ogni scheda se il risultato è quello voluto. Nei primi due esercizi e nel quinto la turbolenza a regime fisso non implica vento medio.
- **Notte e meteo** — La consegna locale 0.102.1 documenta «Cintura nord» alle 21:30 nei due gradini, con meteo del teatro ed esito PARZIALE 3. La misura è esplicita in [prove_controllore_01021.cpp](../engine/test/prove_controllore_01021.cpp). Il registro locale dei nastri documenta «Scorta che non c’è» alle 22:20 a cielo sereno, RIUSCITA 5 nella 0.96.0. Sono voli automatici precedenti.
- **Android I14** — Il [collaudo iniziale](12_mfd_tablet_android.md) copre l’interazione NAV sul tablet. Sul PC il collaudo successivo con il client Kotlin ha verificato entrambi i pannelli, una riconnessione e due controlli di replay. Se incluso tra le funzioni stabili, provare entrambi i pannelli in volo prolungato, misurare la latenza e verificare la riconnessione. Mantenere il PC utilizzabile da solo.

## Controlli prima della decisione C13

1. **Fissare il perimetro** di H1 e G10 e rivedere le configurazioni H2. Per ogni missione scelta registrare un percorso completo fino al debriefing e alla riproduzione del nastro.
2. **Preparare una copia riproducibile** con i sorgenti locali necessari, inclusi i file MFD e i relativi test che CMake cita ma Git ancora non traccia. Separare le dipendenze esterne e il materiale personale. Verificare la disponibilità dei nastri di riferimento, conservati localmente in `prova_a_mano`.
3. **Compilare da zero e verificare la stessa candidata.** La 0.102.1 aveva 1052 prove superate e 70 nastri fedeli. Con gli MFD, prima di D78, erano 1055 e 70. Dopo D78 la build elenca 1056 prove. Sono documentati 11 controlli mirati superati e i due es17 fedeli in parallelo. Restano da ripetere l’intera suite, tutti i nastri e il controllo del menu sulla candidata definitiva.
4. **Controllare «Porta aperta»** rispetto al riferimento attuale `6A78DFAAD2A08B30`, 28 776 passi, 479,6 s, PARZIALE 3. A parità di versione confrontare anche i byte. Al cambio di versione distinguere il campo versione del [nastro](../engine/app/replay.cpp) da una divergenza della simulazione.
5. **Rileggere i tre volumi** contro la candidata (P4), in particolare comandi, appendice A, scheda comandi, mascherina, replay e MFD. Riunire le prove manuali del §4.R in una sessione scelta dall’utente con notte, meteo, TCA, audio, leggibilità, debriefing e replay. Conservare il rinvio della taratura del rifornimento.
6. **Presentare gli esiti e i limiti residui all’utente** per C13. Le tappe 3–10 restano successive secondo il piano attuale, salvo l’incrocio G10 da risolvere. Campagna, altri teatri e inglese non sono prerequisiti della tappa 2.
