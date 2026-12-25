# Capitolo 11 — Meteo, notte e Luna

*Stato: nel gioco dai nodi 34 e 35 (notte, Luna, luce, termico, bengala), 36 (tempo a regimi, nubi, occhi), 39 e 40 (vento, celle,
ghiaccio, scie, radar meteo, grandine, appannamento) e dalla versione 0.70.0 (la forma delle nubi). Riferimenti:*
- *dossier 07 (meteo, scie, scoperta visiva, termico, astronomia) e 22 (radar meteo di bordo);*
- *il codice in `engine/app/`: `meteo`, `volo_tempo.cpp`, `volo_radar_meteo.cpp`, `sole.hpp`, `termico.hpp`;*
- *i dati in `data/scenari/meteo.toml`, `data/scenari/luce.toml` e `data/sensori/radar_meteo.toml`.*

*Il capitolo 12, §12.1.3 e §12.1.4, racconta notte e tempo per le missioni. Questo è il riferimento completo: che cosa c'è, da dove
viene, che cosa cambia per voi e per chi vi cerca. Le tabelle dei canali della torretta e del termico sono al capitolo 7.*

## 11.1 Il tempo a regimi

*Nodo 36, versione 0.36.0.* Il tempo del teatro è **uno stato solo**, per tutto il teatro, da cui vengono nubi, pioggia, luce,
visibilità, vento, turbolenza, temperature del termico e quel che vede il radar meteo. Dipende solo dal giorno, dall'ora e dal seme:
due sortite alla stessa ora trovano lo stesso cielo, e un nastro si rivede col suo.

Sei regimi si succedono in un ciclo di 5–6 giorni, con durate casuali (dossier 07 §3.3). Dentro un regime le grandezze vanno
dall'inizio alla fine: un prefrontale comincia limpido e finisce coperto. Le quote sono sopra il suolo medio del teatro, 350 m.

| Regime | Durata | Nubi | Visibilità | Pioggia | Vento al suolo |
|---|---|---|---|---|---|
| **Sereno** | 22 h | nessuna; nebbia nelle notti | 30 → 15 km | — | 1,8 m/s da 60° |
| **Strato** | 28 h | 7/8, da 350 a 900 m | 6 km | — | 2,5 m/s da 90° |
| **Prefrontale** | 20 h | alte, da 3/8 a 8/8, che scendono da 8000 a 3000 m; sotto, uno strato che cresce fino a 7/8 con base a 500 m | 30 → 6 km | dalla metà, fino a 1,5 mm/h | 3,5 → 6 m/s da 150–190° |
| **Settore caldo** | 20 h | 8/8, da 250 a 1500 m | 4 km | pioviggine a tratti | 5 m/s da 220° |
| **Fronte freddo** | 6 h | 7/8, da 600 a 9000 m; celle temporalesche | 2 km | 6 mm/h | 8 m/s da 240–290° |
| **Postfrontale** | 24 h | cumuli da 4/8 a 2/8, da 1200 a 3000 m; qualche cella | 40 km | — | 6 → 3,5 m/s da 300° |

Strati, durate e direzioni sono del dossier 07 §3.3, le visibilità STIMA. Le durate sono tarate perché le ore di Fulda in ottobre
tornino con ERA5: il riscontro su un anno è al capitolo 12, §12.1.4. Gli altri mesi non sono tarati.

**Il cielo fisso.** «Porta aperta» vola sul cielo della tavola 5: sereno, 45 km di visibilità, turbolenza da 4 m/s di vento, ma
aria ferma. Nell'editor (capitolo 14, §14.2) e nel volo libero (capitolo 13) la riga METEO dà il tempo del teatro o un regime
fisso a metà della sua vita: SERENO, ARIA FERMA è la tavola 5; ALTA PRESSIONE il sereno; poi STRATO BASSO, PREFRONTALE, SETTORE
CALDO, FRONTE FREDDO, TEMPORALI e POSTFRONTALE, CUMULI. Dalla 0.73.1 nel regime fisso restano fermi i valori, non l'orologio: le
nubi vanno col vento e le celle del regime nascono e muoiono come nel tempo del teatro, con la stessa stagione (§11.5). Il regime
fisso resta di mezzogiorno: niente nebbia della notte. Fino alla 0.73.0 il cielo fisso era immobile e senza celle.

**La previsione.** Sul briefing, nel punto Meteo dell'ordine: copertura, base, visibilità, pioggia, nebbia, vento. È una previsione
del 1986 a sei ore: la base sbaglia di una classe una volta su cinque, la visibilità una su quattro (dossier 07 §3.8). La base è
quella dello strato più basso; la nebbia delle valli ha la sua voce e non conta fra le nubi, né nella base né negli ottavi (dalla
0.73.1: prima la base era quella del primo strato del file, nel prefrontale lo strato alto).

## 11.2 Le nubi

**Come si vedono** (*versione 0.70.0*). Cumuli col volume, strati a onde, cirri a fili, cumulonembi dove il radar vede le celle,
pioggia sotto la base: è al capitolo 12, §12.1.4, con l'opzione DETTAGLIO DELLE NUBI. La forma è solo da vedere: per la simulazione
una nube copre o non copre, come prima della 0.70.

**Che cosa fanno.**

| Su che cosa | Effetto |
|---|---|
| **Torretta** (TV, BL, termico) | Una nube sulla linea di mira la ferma: `NUBE`, il punto in memoria per 8 s |
| **Laser** | Non arriva al bersaglio |
| **Occhi a terra** (batterie, colonne) | Una nube fra loro e voi vi nasconde (capitolo 10, §10.4) |
| **Luce** | Il coperto taglia Sole e Luna: a 8/8 ne resta un quarto; la luce delle stelle si dimezza |
| **Visibilità** | Sotto la cima dello strato più alto vale quella del regime; sopra, l'aria è limpida |
| **Termico** | Col coperto il Sole scalda meno e la notte raffredda meno: il contrasto resta piccolo |
| **Ghiaccio** | Si forma dentro le nubi (§11.5) |
| **Radar** | Le nubi no; la pioggia sì (§11.3) |

Il Rhön e le cime più alte bucano gli strati bassi: chi vola sotto lo strato vede, ma da più vicino e più in fretta.

**Come si muovono** (*versione 0.73.1*). Ogni strato va col vento che c'è a metà della sua altezza, verso dove soffia: gli strati
bassi piano, i cirri col getto. Vale per ciò che si vede e per ciò che copre torretta, laser e occhi a terra. Fino alla 0.73.0 tutte
le nubi andavano verso ovest a tre volte il vento al suolo, qualunque fosse la direzione; i nastri di prima si rivedono così.

## 11.3 Pioggia, nebbia e visibilità

**La pioggia** (*nodi 39 e 40*). Viene dallo stesso campo per tutto: le chiazze dello strato e i nuclei delle celle.
- **Sui radar nemici** attenua secondo la banda (ITU-R P.838): in banda X, quella di CWAR e HPI, un temporale li acceca oltre la
  cella; la banda S del TPS-43E e dell'E-3 quasi non se ne accorge. E fa eco: attorno a un'eco piccola come la vostra può coprirla.
  Le cifre di lavorazione Doppler sono STIMA.
- **Sul termico** bagna tutto e porta ogni superficie verso la temperatura dell'aria: a 2 mm/h il contrasto è quasi sparito, e
  l'aria assorbe di più.
- **Sul vetro:** righe in diagonale, tante quanto piove. Sopra le nubi non piove.
- **Sul fuoco:** un incendio si allarga meno (capitolo 12, §12.1.5).

**La nebbia.** Solo nel regime sereno, fra l'una di notte e le 09:30: a banchi nelle valli, fino a 120 m sopra il suolo medio
(STIMA). Dall'alto è bianca e le colline restano fuori. Sopra i banchi la visibilità è di 6 km. Ogni aeroporto ha la sua nebbia,
che cambia ogni giorno: sotto i 550 m di visibilità chiude, e i voli vanno all'alternato (capitolo 12, §12.1.5). Dalla cabina la
nebbia è ancora una per tutto il teatro.

**La foschia sul laser.** Il raggio va e torna: con 3 km di visibilità arriva a poche migliaia di metri, con 10 km a una dozzina.
Oltre compare `FOSCHIA`. La soglia del cercatore, il 2%, è STIMA (legge di Kim, dossier 07 §7.1).

## 11.4 Vento e turbolenza

*Nodo 39, versione 0.39.0.* Il vento sposta l'aereo. Conta quello della vostra quota sul suolo: dal vento del regime a pochi metri
cresce fino a 1000 m, poi fino al getto, **25 m/s a 10,5 km** (mediana di ottobre a Meiningen, dossier 07 §2.6), girando di 30°.
Il SAU corregge la deriva da solo; l'HUD mostra il vettore sul terreno; la pagina NAV scrive `VENTO 240/12` finché il Doppler
funziona; la pagina MET in SNOS dà l'angolo di deriva (capitolo 2). Il fumo va col vento a 50 m. Che cosa il vento non fa alle armi è
detto al capitolo 12, §12.1.4.

**La turbolenza** viene dal vento al suolo del regime, col modello della MIL-F-8785C. Dentro una cella è almeno **forte**, e la quota
minima dell'inseguimento del terreno sale di 200 m (capitolo 3, §3.4.1).

## 11.5 Celle, ghiaccio, grandine, vetro

**Le celle temporalesche.** Nascono nei fronti freddi e, meno, nei postfrontali; d'estate tutte, d'inverno un ottavo (STIMA). In
ottobre le nascite sono il 12% di luglio: in un fronte freddo da circa una a tre l'ora in tutto il teatro (CALCOLO dal file).

| Una cella | |
|---|---|
| Diametro del nucleo | 5–20 km, più piccolo da giovane e da morente |
| Base e cima | 500–1500 m e 8–12 km |
| Vita | da mezz'ora a un'ora, con una crescita e un declino |
| Riflettività | 45–60 dBZ al massimo (STIMA), meno di 20 dB da giovane |
| Moto | col vento di 3 km |

Dentro: turbolenza forte, **600 m di visibilità**, torretta e laser fermi, ghiaccio più rapido, «DENTRO LA CELLA» nel registro. Ogni
3–20 s c'è un lampo in una cella viva: entro 40 km lo vedete, e di notte rischiara il terreno e abbaglia il BL; poi il tuono. La
regola: 20–40 km dalle celle per i piloti occidentali (dossier 07 §3.7); 15 km dal bordo dell'eco e un varco di almeno 50 km per la
norma russa, del 2008 (dossier 22). L'esercizio 14 (capitolo 13) si vola in un fronte freddo fisso, che dalla 0.73.1 ha le sue
celle. Si vola il 1° luglio, perché in ottobre le celle sono poche in tutto il teatro: quel giorno, nella zona dell'esercizio, ce n'è
almeno una viva per tutte le fasi.

**Il ghiaccio.** Si forma dentro una nube o una cella, con l'aria fra 0 e −20 °C, se la superficie resta sotto zero. Il volo la
scalda: a 850 km/h di 24 K (CALCOLO, dossier 07 §3.6), quindi è un guaio di chi vola piano o in alto.
- Cresce con la velocità e con l'acqua: 0,3 g/m³ in una nube, 1 in una cella.
- Aggiunge resistenza, come un carrello fuori a una decina di millimetri; toglie spinta, fino al 15%.
- Da 1,5 mm il tubo di Pitot ritarda: `PITOT GHIACCIO` sulla pagina AVI, `GHIACCIO` sull'Ekran.
- Si scioglie quando la superficie torna sopra zero. Tutti i numeri sono STIMA; l'effetto sul rivestimento assorbente non si
  conosce, e la firma non cambia.

**La grandine.** Nei nuclei da 53 dBZ in su, sotto i due terzi della cima: un colpo al rivestimento ogni mezzo minuto, in media
(STIMA). «GRANDINE: RIVESTIMENTO DANNEGGIATO»: la firma peggiora (capitolo 12, §12.1.2).

**Il vetro appannato.** Scendendo da quote fredde in aria umida la pelle resta fredda: se è sotto la rugiada, il vetro e la finestra
della torretta si bagnano in una ventina di secondi, e tolgono luce anche alla torretta. La pelle insegue l'aria in circa 90 s. La
manopola **TEMPERATURA** sulla console destra (`F9`) manda aria più calda: si appanna meno e si asciuga prima (STIMA).

## 11.6 Il radar meteo «Groza-P»

*Nodo 39.* La pagina MET dell'MFD sinistro, coi suoi tasti, è al capitolo 2 (il radar meteo) e all'appendice A. Qui quel che
conta.

- **Che cosa è.** Della famiglia Groza, banda X a 9,37 GHz, 9 kW, 3 in RID. Su un aereo d'attacco è una scelta di progetto: nessun
  aereo tattico sovietico del 1986 lo aveva (dossier 22). Vede una cella media a circa 100 km, 60 in RID (CALCOLO, dossier 22).
- **Che cosa vede.** La riflettività del tempo del teatro, la stessa che fa le nubi e la pioggia: chiazze dello strato e nuclei delle
  celle. La pioggia attraversata attenua: **dietro una cella forte c'è un'ombra nera che sembra aria buona.** Dietro il rilievo,
  ombra anche lì. Col tilt basso vedete il suolo.
- **Che cosa costa.** **Emette**, e il fascio spazza: gli ascoltatori NATO lo sentono come il Relyef, ed è la cosa meno furtiva a
  bordo (capitolo 10, §10.4). Sulla pagina `IZL` dice che emette; GOTOV non emette. Le soglie in dBZ sono STIMA.

## 11.7 Sole e Luna

*Nodi 28, 34 e 35.* Sole e Luna sono quelli veri, per data, ora e luogo, calcolati in volo e ricalcolati ogni 10 s
(`sole.hpp`):
- **Sole:** le formule di Spencer del 1971, quelle del calcolatore solare della NOAA, con l'ora dell'Europa centrale (nell'ottobre
  1986 l'ora legale era già finita); errore di pochi decimi di grado.
- **Luna:** i termini maggiori dell'Astronomical Almanac, posizione e fase; luce con la legge di Allen, che conta fase, altezza e
  aria attraversata.
- **L'eclissi del 17 ottobre 1986** è un dato: massimo alle 20:18, totalità di 1 ora e 14, parziale di 3 ore e 36 (Espenak). In
  totalità resta lo 0,2% della luce della Luna (STIMA). Una Luna in eclissi non fa ombre. «Colonna di Hersfeld» ci vola dentro.

**Giorno, crepuscolo, notte.** Col Sole sopra 6° è giorno; fra +6° e −6° crepuscolo; sotto −6° notte, con le stelle. La tabella
dei lux e dei livelli dello schermo è al capitolo 12, §12.1.3: Luna piena alta circa 0,2 lux, stelle 0,0002, mille volte meno; sotto
il coperto, senza Luna, 0,0001.

## 11.8 La luce di notte e i vostri occhi

**Quanto è buio.** Il lux diventa un livello dello schermo con la legge di Ward (1994), tarata sulla luminanza del terreno: sotto il
livello 4 il terreno è nero, e fuori restano luci, stelle e foschia sull'orizzonte. Di notte la foschia va da 6 km col buio a 16 km
con la Luna alta (STIMA). Se la vostra notte è troppo nera o troppo chiara, c'è `ld_max` in `data/scenari/luce.toml`, ma cambia
l'impronta dei dati.

**Il tettuccio** lascia passare il 75% della luce (STIMA): di notte la vista dalla cabina è un po' più scura di quella esterna.

**La lampada rossa e l'ultravioletto.** Contano di notte, dalla cabina.

| Manopola ROSSA (`J`, o `F8`, pannello LUCI) | Luce che resta fuori |
|---|---|
| 1 | 60% |
| 2 | 40% |
| 3 | 25%; la carta si legge meglio |
| 0, appena spenta | 25%, e torna tutta in due minuti |

L'ultravioletto (UV, da 0 a 3) alle ultime due tacche toglie ancora il 10% e il 25%; spento nasconde gli strumenti. Tutto STIMA:
l'adattamento vero al buio vuole 20–30 minuti (dossier 07 §5.3). La carta `F3` è carta, non uno schermo: di notte la leggete solo
con la lampada, e quel che è stampato in rosso sbiadisce. Di notte gli MFD accesi si riflettono fiochi sul vetro.

## 11.9 La torretta e la luce

I canali sono al capitolo 7: le tabelle di TV e BL, il termico, il riconoscimento per canale. In sintesi, per sapere quale usare:

| Luce | TV | BL | Termico |
|---|---|---|---|
| Giorno pieno, sopra 100 lux | piena | abbagliato: `SOLE` | va, non guarda la luce |
| Crepuscolo, 1–50 lux | cala | va | va |
| Luna piena, 0,25 lux | cieca: `LUCE` | pieno | va |
| Stelle, eclissi, coperto | cieca | `POCA LUCE`, un quarto del contrasto | va; crossover di notte |

Il canale si cambia col primo tasto della pagina TV o con `Keypad /`, in ciclo TV, BL, IR; il termico va acceso prima dalla pagina
LASER. Il laser non ha bisogno di luce, ma della nube e della foschia sì (§11.2, §11.3). Lampi e bengala lasciano un segno sul tubo
del BL. Soglie: STIMA, salvo i 50 lux delle armi TV (dossier 03).

## 11.10 Il termico

*Nodo 35.* Ogni materiale ha la sua curva del giorno, dal bilancio del dossier 07 §6.2, integrata per quattro giorni col mese, il
luogo, la temperatura di Fulda (ERA5) e, dal nodo 36, col **coperto e il vento del regime**. Il crossover viene dalle curve: il 17
ottobre a Fulda, a cielo sereno, corazza ed erba si incrociano verso l'una di notte e alle 08:40, e di notte restano a meno di 1 K.
Col coperto la corazza non si scalda più e il contrasto resta piccolo tutto il giorno. Con la pioggia sparisce quasi (§11.3). Che
cosa spicca e come si aggancia: capitolo 7.

## 11.11 Le luci

**A terra** (capitolo 12, §12.1.3, proposta di resa): città a punti gialli e bianchi, piste e basi, colonne con un punto rosso fioco
per mezzo; dalla 0.66 le luci delle piste, e la Sosna solo con la guida entro 40 km. In guerra aperta le città sono oscurate (resta
un punto su tre) e piste e siti si spengono; una città senza corrente si spegne del tutto.

**In volo, gli altri:** rossa a sinistra, verde a destra, bianca in coda, lampeggiante e strobo; sotto i 10 000 piedi anche il faro.
Di notte li riconoscete dalle luci; i militari bassi volano spenti.

**In volo, voi** (`F8`, pannello LUCI, col mouse):

| Luci | Chi vi vede da terra | Un caccia | Un civile vicino |
|---|---|---|---|
| Spente | solo la sagoma, se c'è luce | a 400 m | entro 300 m, una volta su dieci |
| FORMAZ. | si vedono poco, ma si vedono | a 8 km | entro 1500 m, una su due |
| NAVIG. deboli | un quarto della fiamma | a 8 km | entro 1500 m, una su due |
| NAVIG. forti | come il postbruciatore | a 8 km | entro 1500 m, sette su dieci |

Gli occhi a terra sono quelli del capitolo 10, §10.4; i valori sono STIMA. Il postbruciatore di notte si vede da decine di km. Il
dondolio delle ali con cui si risponde a un caccia che vi intercetta si legge solo dalle luci accese, e il carrello di notte non si vede affatto (capitolo 12, §12.1.1, «Se vi intercettano»; dalla 0.84.1 un caccia col radar vi trova anche spenti, con un faro: capitolo 10, §10.3).

**Che cosa è cambiato alla 0.84.2 per chi vola di notte a luci spente.** Il caccia col radar vi cerca ancora, da dietro, col
faro; ma ora ha dei limiti, e sono quelli del gioco. Il faro arriva a 900 m col tempo buono e non oltre il 15% della
visibilità: **in foschia vi cerca più da vicino, e con poca visibilità (sotto un chilometro e mezzo) non ci prova**, perché a
un aereo che non vede non si mette a meno di 150 m. Ha **due minuti** per trovarvi nel fascio, e vi deve tenere dentro tre
secondi; se intanto il radar vi perde, o il tempo scade, spegne, lo riferisce e riprova dopo un minuto e mezzo, **tre volte
al più**. Il contatto radar dipende dalla vostra firma e da come vi vede (di fronte molto meno che da dietro), non da una
distanza fissa. Per rispondere ai segnali ora potete lampeggiare le luci di formazione anche con quelle di navigazione
accese; e una frase per radio su 121,5 (dalla 0.84.3 con la leva SOCCORSO su TRASMISSIONE) arriva al caccia della NATO anche a luci spente, al prezzo d'una voce registrata
(capitolo 12, §12.1.1).

**I bengala.** Di notte, col Sole sotto −3°, una bomba che cade entro 5 km da un sito o da una colonna fa salire i bengala dopo 45 s:
fino a sei, uno al minuto, sparsi attorno al punto. Il proiettile M485 da 155 mm: 1 000 000 di candele, 120 s, 5 m/s di discesa,
scoppio a 600 m. Sotto c'è qualche lux, e la TV torna a vedere entro circa 500 m. **Lavorano anche contro di voi:** gli occhi a terra
contano la loro luce sul vostro aereo. Quando e quanti è PROPOSTA DI GIOCO. Le vostre cartucce (tasto 3 della manetta) sono
contromisure, non luce: dalla 0.83 portano via i missili infrarossi, e di notte si vedono a trenta chilometri (capitolo 10, §10.12).

## 11.12 Le scie

*Nodo 39.* Sopra una certa quota lasciate la scia, secondo il criterio di Schmidt-Appleman: dipende dalla temperatura, dalla quota e
dall'umidità in quota del regime (dal 20% del sereno all'80% del fronte freddo, STIMA). A ottobre di solito sopra gli 8–9 km. Col
postbruciatore il motore rende meno e la scia è un po' meno probabile (dossier 07 §4.1–§4.3).

- **Chi la vede.** Gli occhi a terra, come una macchia di 5 km per 60 m (dossier 07 §4.5): le batterie entro 60 km, le colonne entro
  30. Basta un po' di Luna, 0,01 lux; senza Luna, no.
- **Voi no.** Il gioco la disegna dietro di voi, e dalla cabina guardate avanti, come il pilota dell'U-2 del dossier.
- **Il debriefing** lo scrive dopo: `Scia per 120 s`.

## 11.13 Che cosa non c'è ancora

- I fronti non hanno una geografia: il tempo è uno per tutto il teatro, e un cambio di regime avviene di colpo.
- La nebbia degli aeroporti non si vede dalla cabina; niente neve.
- Le armi sentono il vento medio dalla 0.73, e dalla 0.76 indice e consenso conoscono il vento misurato (capitolo 9, §9.4 e
  §9.10). Non sentono le raffiche e la turbolenza, e il calcolatore non sa come il vento cambia sotto l'aereo.
- Il QNH dell'ATIS è una stima: il modello del tempo non ha la pressione.
- I caccia nemici guardano con la visibilità del regime, senza le nubi fra loro e voi.
- La Luna e il tettuccio visti dagli altri; le ombre del terreno oltre la griglia; luci di città su quote e strade reali.
- I bengala nostri, che sono carico.
- La taratura della notte dipende dallo schermo: va giudicata su uno schermo vero. Col tempo del teatro il pilota di prova ha
  volato per intero solo due missioni: «Zona stretta», di notte in eclissi (dalla 0.93.0), e «Cavalleria a terra», all'alba
  (dalla 0.104.0; capitolo 12, §12.2.5 e §12.2.8). Sono numeri del modello, non una taratura a occhio.
