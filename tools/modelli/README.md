# Modelli 3D della difesa aerea (vertical slice, Fulda 1986)

Gli oggetti del nodo 4 del motore, «il nemico che vede». Ci sono la batteria I-HAWK PIP II e il radar di scoperta
AN/TPS-43E della USAF, cioè il set minimo del dossier 04 §6.4, più le piante dei loro siti. Il formato è quello di
`data/modelli/FORMATO.md`, che il motore legge così com'è (`engine/grafica/src/modello.cpp`).

```bash
python3 -I tools/modelli/costruisci.py .
```

Il comando rigenera da zero `data/modelli/*.toml`, `data/siti/*.toml` e le anteprime in `tavole/modelli/`, e alla
fine lancia la verifica. Con `--senza-anteprime` salta le tavole, che richiedono circa 15 s. La verifica si lancia
anche da sola:

```bash
python3 -I tools/modelli/verifica.py .
```

## File

| File | Cosa fa |
|---|---|
| `forme.py` | Classe `Modello` (punti, facce, materiali, parti mobili), primitive chiuse (scatola a pannelli, inviluppo convesso, tronco di cono, fuso, asta, ruota, lastra curva, piatto) ed esportazione in TOML |
| `catalogo.py` | Gli otto modelli e il terrapieno, con misure e fonti |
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
| 2 generatori | dietro il BCC |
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

## Lacune e stime principali

- **Misure dei rimorchi e degli shelter.** Il dossier non le dà e il TM non è stato trovato in rete: sono STIME da foto
  [B]. Le stesse misure servono per quote dei perni, diametro dei piatti dell'HPI (1,5 m), pianale del lanciatore e
  shelter del BCC (4,3 × 2,1 × 2,0 m).
- **Riflettore del PAR.** È di 6,7 × 1,4 m [M]. In realtà è a traliccio aperto; qui è pieno.
- **Riflettore del TPS-43E.** È di 4,27 × 6,20 m [M], con curvatura solo orizzontale e un'inclinazione di 15° (STIMA).
- **ROR AN/MPQ-51.** Non è modellato: nella slice serve solo sotto disturbo.
- **Reti mimetiche, recinto e strada d'accesso.** Non sono modellati.
