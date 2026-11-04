# Capitolo 3 — Il volo

*Stato: prima versione giocabile (nodo 3 del motore, 3/11/2026), con la circuitazione dal nodo 9, i danni dal nodo 10, la pagina SAU dal nodo 11 e l'HUD completo dal nodo 12. Riferimenti: dossier 09 (aerodinamica e modello di
volo), `data/aerei/prizrak/`. Decollo, atterraggio e carrello arriveranno più avanti: per ora si parte già in volo.*

## 3.1 Che aereo pilotate

Il Prizrak è un aereo grande per un caccia:
- 21,5 m di lunghezza e 62 m² d'ala, come un Su-27;
- 21–26 tonnellate in missione;
- due motori da 7,6 t a secco e 12,5 t col postbruciatore.

Non è un aereo da duello. Sale e accelera meno di un MiG-29 e vira peggio, ma va lontano e non si vede.

La forma sfaccettata che lo rende difficile da vedere al radar lo rende anche **instabile in beccheggio**: senza
calcolatore divergerebbe in un secondo o due. Lo tiene in volo il **fly-by-wire SDU-6S**, costruito sul modello di
quello del Su-27, l'unico sovietico in servizio negli anni '80.

## 3.2 I comandi

| Comando | Tastiera | Joystick | Gamepad |
|---|---|---|---|
| Cloche (rollio e beccheggio) | frecce: ↑ spinge, ↓ tira | stick | levetta sinistra |
| Pedaliera | `,` e `.` | torsione o pedaliera (da assegnare nel file) | grilletti |
| Manetta | `=` più, `-` meno | asse della manetta (da assegnare) | croce su e giù |
| Postbruciatore | `Tab` (acceso o spento) | — | dorsale destro |
| Ritorno all'orizzonte | `H` | — | `Back` |
| Quota barometrica | `Q` | — | `Start` |
| Ripartire dopo uno schianto | `R` | — | — |
| Torretta fuori o dentro | `T` | — | — |
| Viste del cockpit | `F1`–`F3`, `F6`–`F9` (capitolo 2) | — | — |

Con i tasti la cloche non scatta a fondo corsa: si sposta a 3 unità al secondo finché tenete il tasto e torna al
centro quando lo lasciate. Gli assi e i tasti si cambiano in `data/comandi/comandi.toml`. Per sapere quale indice ha
lo stick o la manetta del vostro joystick, guardate la diagnostica del banco di prova (F11).

## 3.3 Che cosa fa il fly-by-wire

- **Beccheggio:** la cloche comanda il **fattore di carico**, non l'equilibratore.
  - Cloche al centro: 1 g, quindi l'aereo tiene la traiettoria che ha.
  - Tutta tirata: 7 g. Tutta spinta: −2,5 g.
  - Inclinati in virata, per non scendere dovete tirare un po'.
- **Limitatore di α:** non lascia superare **24°** di incidenza, nemmeno a bassa velocità col postbruciatore. Vicino
  al limite l'HUD scrive **ANGOLO CRITICO**; vicino al limite di g scrive **SOVRACCARICO**.
- **Rollio:** la cloche comanda la **velocità di rollio**. Lasciata la cloche, l'aereo smette di rollare e resta
  inclinato.
- **Imbardata:** lo smorzatore coordina la virata da solo. I pedali servono per le correzioni fini.

## 3.4 L'autopilota SAU-6S

- **Ritorno all'orizzonte** (`H`): da qualunque assetto, anche rovesciati, livella le ali e porta la traiettoria in
  orizzontale. È il pulsante da premere quando non sapete più dov'è il cielo.
- **Quota barometrica** (`Q`): livella le ali e tiene la quota del momento in cui lo inserite.
- Se muovete la cloche oltre una piccola soglia, l'autopilota si scollega: comandate voi.
- L'HUD mostra il modo inserito in alto a sinistra (**SAU ORIZZ**, **SAU QUOTA**, **SAU CERCHIO** col raggio, **SAU ROTTA**) e la quota impostata sul nastro della quota.

### 3.4.1 La pagina SAU

*Nodi 9 e 11 del motore, versione 0.11.0 (4/11/2026). Dossier 09 §3.3: i modi sono quelli dei SAU reali.* L'autopilota si comanda dalla pagina **SAU** dell'MFD sinistro. Dice il modo, la quota impostata e quella vera,
l'altezza sul suolo, l'inclinazione, e dove state andando. Premere il modo acceso lo spegne; muovere la cloche scollega tutto. `H` e `Q` restano da tastiera.

| Tasto | Che cosa fa |
|---|---|
| **ROT** | Segue i punti del piano in ordine, cambiandoli man mano, alla quota impostata; inclinazione al massimo 40°. Finiti i punti resta in quota con le ali livellate. Cambiate il piano (capitolo 12) e va subito dove dite |
| **CIR** | Gira attorno a un punto, come un AC-130 |
| **QUO** | Ali livellate e la quota di adesso. Durante la rotta: smette di seguire i punti e tiene la quota impostata |
| **Q+**, **Q-** | La quota impostata, a multipli di 100 m; ci va in salita o in discesa morbida. Passando fra rotta, cerchio e quota, la quota impostata resta |
| **VER**, **R+**, **R-** | In cerchio, al posto di QUOTA, Q+ e Q-: il verso e il raggio |

**La circuitazione.** Il punto è quello che la torretta sta guardando, se è fuori e stabilizzata sul terreno; altrimenti il punto di rotta scelto sulla pagina PIAN, altrimenti il prossimo. Il raggio è la
distanza di adesso, fra 1 e 20 km, e cambia di 500 m. Il verso è quello in cui state già andando. L'inclinazione viene dal raggio e dalla velocità, al massimo 55°: un raggio più stretto di quanto si può volare a quella velocità non si
raggiunge, e l'autopilota vola il cerchio più stretto possibile. A 850 km/h sono poco meno di 5 km.

**La torretta non tiene il punto per tutto il giro.** In una virata coordinata attorno a un punto, quel punto sta lungo l'ala interna, non sotto la pancia: è il motivo per cui l'AC-130 spara dal fianco. Si è oltre i ±35° del brandeggio, che è quello vero
della Kaira. La torretta arriva al limite e perde il punto: la circuitazione serve ad aspettare, non a tenere il bersaglio inquadrato.

**Che cosa non fa, in nessun modo:**
- **Non guarda il terreno.** Tiene la quota, non l'altezza. Se davanti c'è una montagna più alta, ci finite dentro: la pagina dice quanto suolo avete sotto, e l'HUD fa lampeggiare TERRA sotto i 150 m in discesa. L'inseguimento del terreno verrà col radar che serve, e che si fa sentire.
- **Non tocca la manetta.** In virata stretta l'aereo perde velocità: lasciata lì, il cerchio si stringe e il margine cala.
- **Non evita niente.** La rotta dell'ordine, seguita da sola in quota costante, vi porta sopra la batteria.

Un punto troppo stretto per la virata, cioè dentro il cerchio che l'aereo può descrivere, non si prende virando: il SAU prosegue dritto finché il punto non ne è uscito, poi torna indietro. Il punto conta come passato solo quando ci si arriva davvero, cioè entro il raggio della missione (2 km): non è un sorvolo esatto. Punti troppo ravvicinati costano giri larghi: a 850 km/h il raggio di virata è quasi 7 km.

**Il limite della zona viene prima del punto.** In ROTTA il SAU calcola se riesce ancora a girarsi verso il centro del teatro senza passare il limite (capitolo 12, §12.4.1). Quando non ha più margine scrive «SAU: LIMITE DELLA ZONA, RIENTRO», vira dalla parte che tiene dentro e riprende appena ha spazio. Se gli capita di nuovo per lo stesso punto, a quella velocità il punto non si prende: scrive «TROPPO VICINO AL LIMITE: SAU IN QUOTA» e lascia a voi. A manetta piena, oltre 1100 km/h, il raggio di virata è di 13 km e succede spesso. Solo ROT è protetto: in QUOTA e a mano il limite resta affar vostro.

## 3.5 L'HUD

*Nodo 12 del motore, versione 0.12.0 (4/11/2026). Tavola 3, concept 02 §4.1. La forma dei simboli del vero ILS-31 non è stata trovata (dossier 10 §4.3): quella che vedete è una proposta, con le sigle in italiano.*

L'HUD sta nella sua zona del cockpit frontale (F1) e della vista alta (F2), al centro del vetro. È **collimato**: la
scala di beccheggio, l'asse, il vettore velocità, il punto di rotta e l'obiettivo sono proiettati sul mondo e lo coprono esattamente.

Ha due modi, scritti in alto a sinistra, che decide il sistema d'arma: **NAV**, e **ATT** quando la torretta è fuori e sana.

| Dove | Che cosa |
|---|---|
| In alto | la prua su un nastro, a decine di gradi (24 = 240°), con una tacca ogni 5°. Sotto, il **cappelletto** verso il prossimo punto di rotta e il **rombo** verso l'obiettivo; arrivati al bordo si fermano lì |
| In alto a sinistra | il modo e le bombe (**ATT KAB ×2**), poi solo quello che è acceso: il modo del SAU, **BAIE APERTE** o **IN MOTO** (la firma sale), **TV GUASTA**, **LASER 37** coi secondi che restano o **LASER RAFFR 23**, **AGG +30°** se un radar d'inseguimento ci tiene agganciati, col rilevamento dal muso |
| In alto a destra | il prossimo punto (**PR B 12,4**: sigla e km), e sotto il tempo per arrivarci a questa velocità e quanto siete in ritardo (+) o in anticipo (−) sul piano: **01:32 +00:12**. Senza avvicinarvi, il tempo sparisce |
| Al centro | il riferimento dell'asse dell'aereo (la «W»), il **vettore velocità** (il quadratino con le ali: dove sta andando davvero l'aereo) e la scala di beccheggio, tratteggiata sotto l'orizzonte. Un **triangolo** sul terreno segna il punto di rotta, se è nel campo |
| A sinistra | velocità indicata in km/h: nastro e riquadro, una tacca ogni 50, il numero ogni 100 |
| A destra | quota barometrica in metri: nastro e riquadro. In un modo del SAU che tiene la quota, la **marca** sul nastro e il numero in cima sono la quota impostata |
| In basso a sinistra | numero di Mach (**M**) e fattore di carico (**G**) |
| In basso a destra | velocità verticale in m/s (**VY**), carburante in kg (**C**), altezza sul terreno dal radioaltimetro (**R**), manetta in percentuale, con **PB** quando il postbruciatore è acceso |
| Sopra il centro basso | gli avvisi, uno alla volta: gli esiti delle armi per qualche secondo, ANGOLO CRITICO, SOVRACCARICO; lampeggiano il fuoco a un motore, **TERRA** sotto i 150 m in discesa e **KAB SENZA LASER** |
| Con la torretta fuori | il **quadrato** sull'obiettivo, o la **freccia** se è fuori campo, e il **riquadro dei dati** (qui sotto) |
| Con una bomba a bordo, in ATT o a baie aperte | l'indice di sgancio (capitolo 9, §9.5): il cerchio, la caduta, gli scarti, quanto manca, «SGANCIO» |

**L'obiettivo designato.** Il **quadrato** sta sul punto dove la torretta è stabilizzata. Il quadratino che lampeggia al centro è il laser che segna il punto. Se la torretta non è stabilizzata su niente, per esempio appena uscita, guarda avanti e in basso, e del quadrato restano solo gli angoli. L'HUD è stretto, poco più di 26° per 24°, mentre il bersaglio sta spesso molto sotto il muso: allora al posto del quadrato c'è una **freccia** dal centro verso la linea di mira, coi gradi dall'asse dell'aereo.

**Il riquadro**, in basso a sinistra, si legge dall'alto:

| Riga | Che cosa |
|---|---|
| **D 4,33** | distanza dall'obiettivo in km, in linea d'aria |
| **T 00:52** | tempo per sorvolarlo a questa velocità; **--:--** se non vi state avvicinando |
| **A+12 E−35** | azimut ed elevazione della torretta. I limiti sono ±35° e 0…−160°: da qui si vede quanto manca a perderlo |
| **STAB** | stabilizzata sul punto. **AREA**: non è su nessun punto. **LIMITE**: è arrivata al limite e non lo tiene più. **MASCHERATA**: le baie aperte coprono la linea di mira. Gli ultimi due spengono la macchia dove serve, e vale la pena accorgersene senza guardare giù |

Le unità sono quelle sovietiche: km/h e metri. L'incidenza non è più sull'HUD: la mostrano i limitatori (ANGOLO
CRITICO) e, più avanti, la pagina di volo.

**Limiti di questo HUD.** Il tempo dello sgancio e quello del sorvolo valgono «a questa velocità»: se rallentate sono ottimisti. Il vero ILS-31 traccia 120 simboli, o 60 più un raster (dossier 02 §5.1): con tutto acceso qui ci sono circa 160 caratteri, più scale e marche; la fonte non dice come si contano, e il limite non è ancora applicato. La distanza viene dal punto vero sul terreno anche col laser spento, mentre un sistema dell'epoca, senza telemetro, la stimerebbe da quota e angolo. **AGG** sull'HUD è una scelta di gioco: non ho una fonte che ripeta lo SPO-15 sul vetro.

## 3.6 Motori e carburante

- **Accelerazione dei motori:** dal minimo al massimale servono circa 4 secondi al suolo, di più in quota.
- **Postbruciatore:** si accende solo con i motori al massimale e dopo circa un secondo. La spinta sale del 65%, ma il
  consumo si moltiplica: a pieno postbruciatore al suolo, due motori bruciano circa 800 kg al minuto.
- **Riserva:** la missione di prova parte con 4650 kg, metà del pieno.

### 3.6.1 Lo stato del mezzo e i danni

*Nodo 10 del motore, versione 0.10.0 (4/11/2026). Riferimenti: dossier 09 §4.2 e §8, dossier 16 §4; `data/danni/prizrak.toml`. Pesi e tempi sono stime: per i guasti in volo non ci sono
dati aperti.*

I due motori sono due: ognuno ha i suoi giri, la sua spinta, il suo stato. Una scheggia che non vi abbatte colpisce un sistema preciso, e da lì il danno va avanti nel tempo finché non fate
qualcosa. Più vicino lo scoppio, più colpi: 4 entro 15 m, 1 oltre 50 m.

Si guarda tutto sulla pagina **STAT** dell'MFD destro: `S`, o il tasto STAT dalla pagina TV, o PAG. L'**Ekran** dice la cosa più grave, le spie **PERICOLO** e **ATTENZIONE** si accendono, l'HUD fa lampeggiare il
fuoco, e il tasto STAT brilla quando c'è qualcosa.

| Sistema | Che cosa succede | Che cosa fate |
|---|---|---|
| **Motore colpito** | giri massimi all'80%, niente postbruciatore; il secondo colpo lo grippa, e un motore grippato non si riaccende e frena di più | meno velocità: ripensate il rientro |
| **Fuoco a un motore** | 35% per colpo. A 20 s raggiunge il suo impianto idraulico, **a 60 s il motore esplode e l'aereo è perso** | **MOT1 o MOT2 per spegnerlo, poi EST1 o EST2.** A motore spento basta quasi sempre (90%), acceso di rado (30%). Una scarica per motore. Un motore bruciato non si riaccende |
| **Motore spento** | autorotazione al 15–25%: frena invece di spingere. Il fly-by-wire tiene l'imbardata da solo | di nuovo MOT1 o MOT2 per riaccenderlo: 15 s, sopra 350 km/h e sotto 10 km, riesce 4 volte su 5 |
| **Idraulica forata** | l'impianto si svuota in 40 s. Con **uno solo** gli attuatori vanno a metà velocità. Con **nessuno i comandi restano dove sono**: non c'è più modo di pilotare | non si ripara. La pompa di un impianto è sul suo motore: grippato il motore, niente pressione |
| **Serbatoio forato** | 1,2 kg/s, che fanno circa 70 kg al minuto, e una scia che si vede | **ISOL** chiude i serbatoi che perdono: smette, ma il carburante rimasto dentro non arriva più ai motori |
| **Rivestimento** | la firma raddoppia a ogni colpo, fino a 30 volte: i radar vi vedono da più lontano, e le bolle del replay lo mostrano | niente: il rientro va pensato più basso e più lontano |
| **Torretta guasta** | niente immagine, niente laser | si bombarda senza guida, o si torna a casa |
| **Baia bloccata** | resta aperta: firma e resistenza alte; la vista in avanti della torretta è coperta | le bombe escono ancora |

Ogni colpo aggiunge anche un po' di resistenza. Tutto finisce nel registro della missione, nel debriefing e nel replay.

*Che cosa non c'è ancora.* Eiezione e atterraggio: un aereo senza idraulica è perso. Pompaggio, ugello bloccato, regolatore in avaria, sovraccarichi che rompono la struttura, ali e derive colpite, cambi del baricentro coi serbatoi. Il
suono. E il danno non aggiunge rischi nuovi alla manovra.

## 3.7 Schianto

Se toccate il terreno il volo si ferma e compare **SCHIANTO** (o **ABBATTUTO**, se vi ha preso un missile: capitolo
6): `R` riparte dal punto iniziale, a ovest di Fulda, 500 m
sopra il terreno verso la Wasserkuppe.
