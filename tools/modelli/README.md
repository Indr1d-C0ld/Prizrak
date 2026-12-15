# Modelli 3D della vertical slice (Fulda 1986)

Gli oggetti del nodo 4 del motore, «il nemico che vede». Ci sono la batteria I-HAWK PIP II e il radar di scoperta
AN/TPS-43E della USAF, cioè il set minimo del dossier 04 §6.4, più le piante dei loro siti. Per la vista esterna del
nodo 6 ci sono anche il Prizrak e le due armi che si vedono volare, la KAB-500L e il MIM-23B; poi le armi del catalogo
(`armi_modelli.py`) e le unità del censimento (`unita/`, più sotto). Il formato è quello di
`data/modelli/FORMATO.md`, che il motore legge così com'è (`engine/grafica/src/modello.cpp`).

```bash
python3 -I tools/modelli/costruisci.py .
```

Il comando rigenera da zero `data/modelli/*.toml`, `data/siti/*.toml` e le anteprime in `tavole/modelli/`, e alla
fine lancia la verifica. Le anteprime di tutti i modelli oggi si fermano su `pista_tratto` (`IndexError`, da capire): quelle delle armi si fanno una a una con `anteprime.tavola_modello`. Con `--senza-anteprime` salta le tavole, che richiedono circa 15 s. La verifica si lancia
anche da sola:

```bash
python3 -I tools/modelli/verifica.py .
```

## File

| File | Cosa fa |
|---|---|
| `forme.py` | Classe `Modello` (punti, facce, materiali, parti mobili), primitive chiuse (scatola a pannelli, inviluppo convesso, tronco di cono, fuso, asta, ruota, lastra curva, piatto) ed esportazione in TOML |
| `catalogo.py` | Gli otto modelli e il terrapieno, con misure e fonti |
| `velivolo.py` | Il Prizrak dalle tavole (`tools/stile/prizrak_modello.py`), la KAB-500L e il MIM-23B |
| `armi_modelli.py` | Il lotto del catalogo: bombe, cassette, bombe guidate, missili, cannone, blocco BKF e serbatoio di baia. Rifiuta ciò che non sta in una baia |
| `tavola_munizioni.py` | La tavola delle cartucce da 30 × 165, a parte: `python3 -I tools/modelli/tavola_munizioni.py .` |
| `siti.py` | Piante della batteria e del sito del TPS-43E |
| `verifica.py` | Controllo di modelli e siti, indipendente dalla libreria: legge solo i TOML |
| `anteprime.py` | Tavole 640 × 480 con la palette «12» e la luce delle tavole del Prizrak |
| `costruisci.py` | Lancia tutto in ordine |

## Modelli

| File | Facce | Ingombro (m) | Parti mobili |
|---|---|---|---|
| `an_mpq50_par` | 278 | 6,11 × 6,83 × 4,02 | `antenna`, 20 giri/min |
| `an_mpq55_cwar` | 220 | 5,25 × 2,54 × 3,45 | `antenna`, 20 giri/min (sincrona col PAR) |
| `an_mpq57_hpi` | 274 | 5,85 × 3,35 × 3,64 | `brandeggio`, comandato |
| `m192_lanciatore` | 303 | 5,67 × 4,24 × 3,12 | `brandeggio` e, dentro, `elevazione`; comandate |
| `an_tsw8_bcc` | 270 | 6,65 × 2,84 × 6,00 | — |
| `generatore` | 178 | 4,05 × 2,16 × 2,45 | — |
| `m35_camion` | 170 | 6,70 × 2,40 × 2,85 | — |
| `an_tps43e` | 282 | 14,57 × 6,31 × 7,66 | `antenna`, 6 giri/min |
| `terrapieno_lanciatore` | 22 | 14,70 × 17,00 × 1,60 | — |
| `prizrak` | 836 | 21,65 × 14,00 × 3,95 | 35 parti, elencate più sotto; comandate |
| `kab500l` | 84 | 3,05 × 0,54 × 0,54 | — |
| `mim23b` | 51 | 5,04 × 0,88 × 0,88 | — |
| 46 modelli di `armi_modelli.py`, compreso `serbatoio_baia` | 38–131 | da 0,96 × 0,27 a 4,80 × 0,84 | — |

Ogni file ha nel campo `fonti` la provenienza delle misure con la confidenza [A]/[M]/[B]; le STIME sono marcate.
Il metodo è quello del Prizrak: poligoni larghi con le linee vere. Le mimetiche sono poligoni di colore, come chiede
il dossier 14 §10.3. Il verde NATO a tre colori (dossier 12 §2.8) usa le vernici della palette «12»: `verde` 8,
`sabbia` 4 per il marrone, `grigio scuro` 3 per il nero. Le antenne sono in `grigio chiaro` 8 e 5, le aperture in
nero fisso (indice 32), i missili in `crema` 13. Il materiale di ogni pannello si sceglie con un disegno a bande
larghe sul baricentro della faccia, quindi non è casuale e resta lo stesso a ogni rigenerazione.

## Convenzioni da sapere nel motore

- **Normali.** La normale `(v1 − v0) × (v2 − v0)`, calcolata sui numeri del file, esce dal solido.
  - Ogni primitiva è un solido chiuso, e la verifica lo controlla lato per lato e col numero di avvolgimento.
  - La terna del modello (x avanti, y a destra, z in alto) è sinistrorsa. Nel mondo (x est, y nord) la stessa faccia
    appare quindi in senso orario e il prodotto vettoriale punta dentro.
  - Oggi il motore disegna le facce dai due lati e non ne risente. Se un giorno scarterà le facce posteriori, deve
    invertire il test.
- **Parti annidate.** Nel lanciatore l'intervallo di `elevazione` (facce 144–302) sta dentro quello di `brandeggio`
  (122–302). Le parti in un modello sono disgiunte oppure annidate, mai accavallate, e perno e asse di ogni parte sono
  dati nella posa di riposo.
  - Per un vertice si applica prima la parte più interna, poi quelle che la contengono.
  - Il codice attuale (`resa_terreno.cpp`, flag `ruotato`) ruota ogni vertice una volta sola. Coi missili otterrebbe il
    brandeggio ma non l'elevazione.
- **Angoli comandati.** Il brandeggio gira attorno a +z: un angolo positivo porta x verso y, cioè in senso orario visto
  dall'alto, come la prua. L'elevazione del lanciatore gira attorno a −y: un angolo positivo alza il muso. A riposo i
  missili sono orizzontali; l'elevazione utile è tra 0 e 45° (STIMA: oltre, le code toccano il carrello).
- **Posa di riposo.** Le antenne guardano +x. Il TPS-43E contiene i due shelter: quello dell'antenna è davanti, quello
  dell'operatore 6 m dietro. Il perno dell'antenna è quindi a x = +5,0, non nell'origine.

## Il Prizrak e le armi

Il T-6S è il modello delle tavole p1 e p2, con le stesse sezioni della fusoliera, l'ala a diamante, le prese, le
derive, gli ugelli, il tettuccio e le vernici di `tavola_prizrak.py` (`MATERIALI`; prese, scarichi e stelle sono
indici fissi). Il modello delle tavole però ha facce aperte e quadrilateri non piani, quindi qui è rifatto a solidi
chiusi:

- I quadrilateri storti diventano due triangoli.
- La radice dell'ala scende da y = 1,70 a 1,0 e il piede delle derive di 0,5 m, sugli stessi piani, dentro la
  fusoliera. Le derive diventano lastre di 6 cm.
- Le baie principali (2 × 5,0 × 1,25 m, da x −2,4 a 2,6 come nelle tavole) non entrano nel ventre piatto, largo
  1,6–1,8 m. Stanno quindi in una carenatura piatta 4 cm sotto il ventre, col fondo scuro (`vano`) e rampe davanti e
  dietro. Le baie non hanno profondità: dentro non c'è posto per le bombe.
- Le prese, che nelle tavole restavano aperte dietro, si raccordano all'ala con una rampa.
- Le stelle sono lastrine di 8 cm a cavallo della deriva, quindi si vedono dai due lati.

**Origine** al suolo al centro dell'ingombro, come gli altri modelli, a carrello retratto (il carrello non c'è). Rispetto
alle coordinate di `prizrak_modello.py` il modello è spostato di +0,075 m in x e +0,98 m in z. Ne viene che:

- il muso è a x = +10,825 e la coda degli ugelli a −10,825;
- il punto più basso a riposo, cioè z = 0, è il bordo inferiore delle prese;
- il baricentro del dossier 09 §5.3 (12,23 m dal muso al decollo, campo 12,15–12,41 m) cade a x ≈ −1,40
  (da −1,32 a −1,59), y = 0. La quota è una STIMA: z ≈ +0,98 m, sulla linea di riferimento della fusoliera.

Per mettere l'aereo nel punto del baricentro, l'origine va a (+1,40; 0; −0,98) m da lì, negli assi dell'aereo. Porte
aperte e torretta fuori scendono fino a z = −0,545 e −0,38.

**Parti**, tutte comandate (`giri_min = 0`) e disgiunte: **35**, nell'ordine del file, cioè l'ordine di `Istanza::angoli`
(rilette sul file generato alla 0.104.1: questo README ne dava 9 e 362 facce; poi sono venuti lo sportello del cannone (0.36.1),
il carrello, i flap e l'aerofreno (nodo 56), l'ala e le derive a pezzi (nodo 58), 802 facce dalla 0.58.0, la sonda (0.90.0), 836 facce).
Angolo 0 = chiuso o rientrato; perni e assi nel file. Le parti «nascoste» (`nascosta = true`) ad angolo zero non si
disegnano: l'angolo lo mette chi conosce lo stato.

| Parti, in ordine | Che cosa sono | Angolo |
|---|---|---|
| `ala_int_dx`, `ala_est_dx`, `ala_int_sx`, `ala_est_sx` | i pezzi dell'ala che si rompono (nodo 58), nascosti | diverso da 0 finché il pezzo c'è |
| `deriva_dx`, `deriva_sx` | le derive, che si rompono, nascoste | come l'ala |
| `porta_baia_sx_esterna`, `…_sx_interna`, `…_dx_interna`, `…_dx_esterna` | porte delle baie principali, asse ±x sul bordo lungo | apre verso il basso; 90° = verticale |
| `torretta` | asse −y, sul bordo anteriore | 90° = fuori, finestra verso dietro e in basso; a 0 sta tutta dentro la fusoliera |
| `sportello_cannone` | sulla spalla, incernierato in alto (STIMA [B]) | 90° = aperto |
| `flap_int_sx`, `flap_est_sx`, `elevone_sx`, `flap_int_dx`, `flap_est_dx`, `elevone_dx` | flap e elevoni, lungo la cerniera | bordo d'uscita in basso, come l'equilibratore positivo di `comandi_volo.toml` (muso giù) |
| `timone_sx`, `timone_dx` | lungo la cerniera, dalla punta al piede | bordo d'uscita a destra (+y), muso a destra |
| `gamba_anteriore`, `gamba_sinistra`, `gamba_destra` | il carrello (nodo 56, STIMA [B] su Su-27 e MiG-29), asse −y | 90° = fuori |
| `vano_ant`, `portello_ant_sx`, `portello_ant_dx`, `vano_sx`, `portello_sx`, `vano_dx`, `portello_dx` | vani scuri (fermi: l'angolo dice che si vedono) e portelli del carrello | portelli: aperti verso fuori |
| `aerofreno`, `aerofreno_vano` | sul dorso, cerniera a 10,5 m dal muso | il bordo d'uscita sale |
| `sonda_vano`, `sportello_sonda`, `sonda` | la sonda del rifornimento in volo (nodo 90), sul muso a sinistra | lo sportello si alza di 95°; la sonda esce lungo la nicchia |

Gli elevoni sono il 20% posteriore della corda tra y = 2,6 e 6,2 m; i timoni il 30% posteriore delle derive. Per il
rollio ci vuole un elevone in su e l'altro in giù: `elevone_sx = eq + al`, `elevone_dx = eq − al`. Il segno degli
alettoni lo decide il motore.

**Armi.** Asse x verso il muso, origine al suolo al centro, quindi l'asse del corpo è a z = +0,272 m (KAB-500L) e
+0,438 m (MIM-23B). La KAB-500L ha il cercatore a collare col vetro scuro, le alette canard e gli impennaggi a X di
0,75 m d'apertura, in `verde` 10 come la bomba delle tavole. Il MIM-23B è lo stesso missile del lanciatore M192
(`catalogo.missile_mim23b`) più l'ugello scuro, che sporge di 5 mm.

## Siti

Le chiavi sono quelle che legge `engine/app/difesa.cpp` (FORMATO.md descrive i siti solo a parole).

- **Campi del sito:** `nome`, `fonti`, `dimensioni_m` (area), `prua_minaccia`, `note`, `stima = true`, e per la
  batteria `centro_latlon`. Il centro vero lo dà lo scenario (`data/scenari/slice_fulda.toml`, `lat` e `lon`).
- **Elementi:** una lista `[[elementi]]`, ognuno con `ruolo`, `modello` (il nome del file senza `.toml`), `nome`, `x`
  e `y` in metri dal centro (x est, y nord), `prua` in gradi dal nord in senso orario (l'asse x del modello punta lì)
  e `stima`.
- **Ruoli:** `par`, `cwar`, `hpi` e `tps43e` sono quelli che lo scenario lega ai file radar; gli altri sono
  `lanciatore`, `terrapieno`, `bcc`, `generatore` e `camion`.
- **Quote:** non ci sono; il motore poggia ogni elemento sul terreno.

**`batteria_ihawk.toml`**, centro a ~50,18; 10,10 (dossier 08 §4.8) e asse della minaccia a 45°; tutte le
posizioni sono STIMA:

| Elementi | Posizione |
|---|---|
| PAR e CWAR | sul rilievo centrale, 40 m l'uno dall'altro, 15 m dietro il centro |
| BCC (con l'ICC) | 55 m dietro il centro |
| 4 generatori | quello del BCC e quello dei radar di scoperta dietro il BCC; uno per sezione, 23 m dietro il suo HPI. Dalla 0.104.1 il motore ne legge i nomi: fermo il generatore, si spengono i radar che alimenta (regola `d93_01041`) |
| 2 HPI | 20 m avanti e 60 m ai lati |
| 6 lanciatori | 3 per sezione, in arco a 75 m dal proprio HPI (a −60°, −15° e +30° verso l'esterno), ognuno nel suo terrapieno aperto dietro |
| 4 M35 | 105 m dietro il centro |

La batteria sta in un cerchio di 140 m di raggio, quindi entra nei 300 × 300 m per qualsiasi asse della minaccia.
I 75 m tra lanciatore e HPI rispettano il limite dei cavi pesanti d'epoca, circa 110 m (360 piedi) prima della fase
III. Le piante reali restano una lacuna (dossier 15 §30, punto 5): servirebbe un FM della serie 44, oppure il manuale
d'impiego dell'Improved HAWK (HathiTrust 009781354).

**`radar_tps43e.toml`**: il TPS-43E con due generatori e i due M35 che lo trasportano, in 120 × 120 m. Il
radar è legato all'origine dell'istanza, mentre l'antenna sta 5 m più avanti lungo la prua: per l'orizzonte radar la
differenza non conta.

## Le unità del censimento

Con un generatore cambiato si rilancia anche `corpi.py`. `unita/` raffigura 1151 voci: le 655 del censimento e 496 aggiunte, con le strutture e i mezzi da lavoro che nel censimento stavano riuniti in una riga o non c'erano. Sono 1111 file in `data/modelli/unita` e 40 voci che usano un modello già fatto. Dalla radice del progetto:

```
python3 -I tools/modelli/unita/costruisci_unita.py          # tutti; --solo forme_navi.json per un gruppo, --conta per contare
python3 -I tools/modelli/verifica.py data/modelli/unita/*.toml
python3 -I tools/modelli/unita/fogli.py                     # i fogli in tavole/unita; --solo forme_x.json --uscita cartella per un gruppo
python3 -I tools/modelli/corpi.py                           # massa e volume di ogni modello: dopo ogni ricostruzione, perché i generatori cancellano il blocco
```

| File | Cosa contiene |
|---|---|
| `unita/voci.json` | Il censimento |
| `unita/forme_*.json` | Per ogni voce misure, fonte o stima, vernice e parametri della forma |
| `unita/forme_agg_*.json` | Le voci aggiunte, con la voce dentro il record: id da 1000 in su |
| `unita/generatori.py` | Le famiglie: `aereo`, `elicottero`, `corazzato`, `veicolo`, `difesa`, `nave`, `struttura`, e le primitive libere |
| `unita/SCHEMA.md` | Il formato dei record |
| `corpi.py`, `masse/*.json` | Massa di ogni modello con la fonte o la stima; il volume viene dalla geometria |

Sono raffigurazioni parametriche: 124 voci del censimento e 338 aggiunte hanno misure stimate, e il record lo dichiara. Limiti noti:

- Voci aggiunte da controllare: la moschea di Kocatepe (1586) è completata nel 1987 e sta qui per il cantiere; la diga Atatürk (1591) è il cantiere del 1986; 16 mezzi da lavoro non sono nominati dai dossier, e il campo `dossier` lo dice (3047, 3048, 3051, 3062, 3072–3075, 3080, 3081, 3084–3089). In alcuni mezzi bracci, lame e rulli sporgono oltre `L`, `La` e `H`. Austria e Svizzera non hanno strutture: i dossier non ne nominano.
- Forme stimate per famiglia, più voci coprono altri tipi (`rappresenta`). EF-111A ed EC-130H non hanno antenne proprie.
- 225 HQ-2 usa la rampa dell'S-75. 207 e 212 sono più alti del dato. I tandem sono circa 0,5 m oltre l'altezza, i sottomarini oltre l'altezza; l'altezza delle navi è sempre stimata.
- Le voci 649 e 651 non sono allineate ai modelli NATO omologhi. M1, M2, M113, T-72 e BMP già fatti sono 10 cm più bassi del dossier, e non sono stati toccati.
- `inviluppo` dà una faccia non convessa se un punto sta dentro una faccia piana: nei record vanno dati solo i vertici.

## Lacune e stime principali

- **Prizrak.** Mancano le baie laterali per gli R-73 (la porta laterale del trapezio c'è solo nella firma, regola
  `aria_aria_081`) e i bordi dentellati delle porte. Il carrello c'è dal nodo 56, la sonda dalla 0.90.0. Le baie stanno nella carenatura invece che nel ventre e non hanno profondità.
  - Le tavole mettono le baie a x da −2,4 a 2,6, cioè 10,65 m dal muso, e la torretta dietro le baie. Il dossier 09
    §5.3 le mette a 12,6 m e la torretta a 3,0 m dal muso, cioè sotto il muso come nel dossier 01 §7.8. Qui
    valgono le tavole.

- **Misure dei rimorchi e degli shelter.** Il dossier non le dà e il TM non è stato trovato in rete: sono STIME da foto
  [B]. Le stesse misure servono per quote dei perni, diametro dei piatti dell'HPI (1,5 m), pianale del lanciatore e
  shelter del BCC (4,3 × 2,1 × 2,0 m).
- **Riflettore del PAR.** È di 6,7 × 1,4 m [M]. In realtà è a traliccio aperto; qui è pieno.
- **Riflettore del TPS-43E.** È di 4,27 × 6,20 m [M], con curvatura solo orizzontale e un'inclinazione di 15° (STIMA).
- **ROR AN/MPQ-51.** Non è modellato: nella slice serve solo sotto disturbo.
- **Reti mimetiche, recinto e strada d'accesso.** Non sono modellati.
