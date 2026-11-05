# 20. La carta di lavoro: segni e cartografia

*Dossier del 5/11/2026, per il nodo 22. Confidenza: **[A]** fonte primaria o manuale ufficiale, **[M]** fonte secondaria, **[B]** da verificare. Continua il dossier 10 §3.7, §3.8 e §5.*

## 1. Che cosa si è cercato e che cosa manca

Si cercava un manuale sovietico degli anni '80 coi segni tattici di aeroporti, siti SAM e radar. **Non l'ho trovato.** Il più vicino è il **TM 30-547 *Soviet Military Symbols*** (US Army, 1958, 217 pagine) **[A]** `[OSHER]`: esiste, ma non ne ho trovato una copia leggibile in rete. Da leggere, se si trova: cambierebbe i segni marcati STIMA qui sotto. Il TM 30-430 (1946) ha i segni dell'aviazione e della contraerea `[UNL]`, ma il server ha rifiutato la lettura. Una ricerca in russo non ha dato di meglio. Il riferimento accademico nota che manca ancora un'analisi sistematica della simbologia sovietica sulle sue specifiche ufficiali **[M]** `[CARTOJ]`.

Le fonti usate sono quindi tre:
- **TM 30-548 *Soviet Topographic Map Symbols*** (US Army, 12 giugno 1958), dominio pubblico: più di 750 segni delle carte topografiche **[A]** `[TM30-548]`. Letto il testo e guardate le tavole nella galleria `[GALL]`.
- **Dossier 10 §3.8**, dal manuale della Samara `[SAMGTU]`: i colori **[A]**.
- **La simbologia russa di oggi**, spiegata da BattleOrder `[BO-RUS]`: l'articolo non distingue fra sovietica e attuale, quindi per il 1986 è **[M]** al massimo.

## 2. I colori

| Che cosa | Colore | Confidenza |
|---|---|---|
| Nostri | rosso | **[A]** dossier 10 §3.8 |
| Nostri missili, artiglieria, contraerea | nero | **[A]** dossier 10 §3.8 |
| Nemico, scritte comprese | blu | **[A]** dossier 10 §3.8 |
| Civili e geografia | nero | scelta nostra, dal fondo nero dei fogli **[A]** |

## 3. I segni della carta

Disegnati da noi in pixel, a 640 × 480: i manuali danno la forma, non i pixel. Il segno sta in `Luogo::segno`, dedotto da nome e uso in `tools/luoghi/costruisci.py`.

| Segno | Forma | Da dove | Confidenza della forma |
|---|---|---|---|
| Aeroporto | aeroplanino pieno | TM 30-548 n. 111 | **[A]** per le carte topografiche |
| Centrale | fabbrica con ciminiera, saetta dentro | TM 30-548 n. 19; la saetta è nostra | **[M]** |
| Centrale atomica | cerchio con centro pieno | nostra, per distinguerla | STIMA |
| Posto d'ascolto | palo con saetta | TM 30-548 n. 110, palo radio | **[M]** |
| Deposito | cerchio con riga, il serbatoio | TM 30-548 n. 30 | **[M]** |
| Radar | semicerchio su un'asta | `[BO-RUS]`, semicerchio del radar | STIMA |
| SAM | freccia in su, due barre alla base | `[BO-RUS]`: freccia della contraerea; le barre dei missili | STIMA |
| Comando SAM | la stessa con una bandierina | nostra | STIMA |
| Comandi e reparti | bandierina: triangolo battaglione, rettangolo reggimento, obliquo brigata, coda di rondine divisione, due righe verticali corpo, due orizzontali armata | `[BO-RUS]`, dossier 10 §3.8 | **[M]** |
| Missili a terra | missile con alette | nostra | STIMA |
| Poligono, posto | quadrato con la croce; triangolo | nostra | STIMA |

Il **rombo per il nemico** della NATO non si usa: arriva dopo il 1990, e qui la carta è sovietica (dossier 10 §5.2, §5.3). I **documenti NATO catturati** coi loro segni restano un'idea per dopo.

## 4. La cartografia

- **Stile.** Il fondo dei fogli dello Stato Maggiore (dossier 10 §3.7): verde, azzurro, curve marroni con la quinta ingrossata, abitati arancio, reticolo. Il TM 30-548 mostra le ferrovie nere a tratti alterni e gli abitati a isolati.
- **Lo sfumo a retino** non è sui fogli 1:200 000 che ho visto descritti: è una scelta di gioco, si spegne coi filtri.
- **La generalizzazione.** Ogni pixel riassume le celle che copre; da lontano le tinte isolate spariscono e i fiumi vengono dalla rete. Il rilievo si liscia: il GLO-90 comprende le chiome, che alle curve fanno solo rumore.
- **Le scritte** hanno un bordo color carta, che sui fogli veri non c'è: a questa risoluzione è ciò che le rende leggibili.
- **Nomi di monti e fiumi:** 30, in `tools/luoghi/catalogo.py`, con la posizione del nome STIMA.

## 5. La rete, e che cosa è del 1986

`tools/carta/rete.py` prende da **OpenStreetMap** autostrade, ferrovie principali e grandi fiumi. OSM è di oggi, e la sua cronologia parte dal 2007 (dossier 08 §1.5): il 1986 si ottiene togliendo ciò che si sa più recente.

- **Ferrovie.** `usage=main` senza `highspeed=yes`: via le linee veloci, aperte dal 1988 (dossier 08 §4.4) **[M]**. Non si tolgono le linee dismesse, che in OSM non sono `usage=main`: nel 1986 alcune c'erano e **mancano**. Le linee costruite dopo il 1986 senza `highspeed` restano.
- **Autostrade.** Solo i numeri esistenti nel 1986, con i tratti recenti tagliati per zona, dalle date di de.wikipedia **[M]**: A66 a est di Bad Soden-Salmünster (dossier 08 §4.4 **[A]**), A44 a est di Kassel, A14 a nord di Halle, A6 oltre Amberg-Ost, A63 da Freimersheim a Kaiserslautern, A70 da Knetzgau a Bamberg, A93 a nord di Falkenberg, A4 da Wenden a Krombach. Controllata anche la A60, senza tagli in teatro. Il filtro a memoria della prima versione era sbagliato su 4 numeri su 4 controllati dalla sessione dei post. A1, A2, A3, A5, A7, A8, A9, A45, A48, A61, A65, A67, A81 **non** sono controllati tratto per tratto **[B]**. Altri tratti di un numero che c'era già possono essere più recenti.
- **Statali** (nodo 24). `trunk` e `primary`, come sono oggi: circonvallazioni e varianti recenti non si sanno togliere **[B]**. Non c'è filtro del 1986. Per i percorsi delle colonne servono anche le `secondary`, che sulla carta non si disegnano.
- **Fiumi.** Non si spostano.
- **Licenza.** Dati © OpenStreetMap contributors, **ODbL**: `data/carta/rete.toml` è un database derivato, sotto la stessa licenza, e chi pubblica il gioco deve dirlo.

## 6. Fonti

- `[TM30-548]` US Army, *Soviet Topographic Map Symbols*, TM 30-548, 1958: https://archive.org/details/TM30-548
- `[GALL]` Tavole del TM 30-548: https://www.metaldetectingworld.com/topographic_symbols/soviet_topographic_symbols/index.htm
- `[OSHER]` Scheda del TM 30-547 *Soviet Military Symbols*, 1958: https://oshermaps.org/browse-maps?id=109002
- `[UNL]` *Handbook on USSR Military Forces*, cap. XII, TM 30-430, 1946: https://digitalcommons.unl.edu/dodmilintel/29
- `[BO-RUS]` *How to Read Russian Army Battle Maps*: https://www.battleorder.org/post/rus-maps
- `[CARTOJ]` Articolo sulla cartografia sovietica in *The Cartographic Journal*, 2021: https://informahealthcare.com/doi/abs/10.1080/00087041.2021.1958193
- `[SAMGTU]` dossier 10, bibliografia.
- OpenStreetMap: https://www.openstreetmap.org/copyright
