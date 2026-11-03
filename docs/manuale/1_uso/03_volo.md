# Capitolo 3 — Il volo

*Stato: prima versione giocabile (nodo 3 del motore, 3/11/2026). Riferimenti: dossier 09 (aerodinamica e modello di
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
- L'HUD mostra il modo inserito (**SAU ORIZZONTE**, **SAU QUOTA**).

## 3.5 L'HUD

L'HUD sta nella sua zona del cockpit frontale (F1) e della vista alta (F2), al centro del vetro. È **collimato**: la
scala di beccheggio, l'asse e il vettore velocità sono proiettati sul mondo e lo coprono esattamente.

| Dove | Che cosa |
|---|---|
| In alto | la prua su un nastro, a decine di gradi (24 = 240°), con una tacca ogni 5° |
| Al centro | il riferimento dell'asse dell'aereo (la «W»), il **vettore velocità** (il quadratino con le ali: dove sta andando davvero l'aereo) e la scala di beccheggio, tratteggiata sotto l'orizzonte, che ruota col rollio |
| A sinistra, nel riquadro | velocità indicata in km/h |
| A destra, nel riquadro | quota barometrica in metri |
| In basso a sinistra | numero di Mach (**M**) e fattore di carico (**G**) |
| In basso a destra | altezza sul terreno dal radioaltimetro (**R**) e manetta in percentuale, con **PB** quando il postbruciatore è acceso |
| In basso al centro | modi dell'autopilota e avvisi; **TERRA** lampeggia se siete sotto 150 m e scendete; gli esiti delle armi per qualche secondo |
| Con una bomba a bordo | l'indice di sgancio (capitolo 9): «ATT KAB-500L ×2 T 20,5», lo scarto, «SGANCIO» |

Le unità sono quelle sovietiche: km/h e metri. L'incidenza non è più sull'HUD: la mostrano i limitatori (ANGOLO
CRITICO) e, più avanti, la pagina di volo.

## 3.6 Motori e carburante

- **Accelerazione dei motori:** dal minimo al massimale servono circa 4 secondi al suolo, di più in quota.
- **Postbruciatore:** si accende solo con i motori al massimale e dopo circa un secondo. La spinta sale del 65%, ma il
  consumo si moltiplica: a pieno postbruciatore al suolo, due motori bruciano circa 800 kg al minuto.
- **Riserva:** la missione di prova parte con 4650 kg, metà del pieno.

## 3.7 Schianto

Se toccate il terreno il volo si ferma e compare **SCHIANTO** (o **ABBATTUTO**, se vi ha preso un missile: capitolo
6): `R` riparte dal punto iniziale, a ovest di Fulda, 500 m
sopra il terreno verso la Wasserkuppe.
