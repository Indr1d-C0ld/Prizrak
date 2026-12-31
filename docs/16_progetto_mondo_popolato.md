# 16 — Progetto: il mondo popolato (tappa 4)

Progetto del 22/12/2026, scritto sui file del commit `182613d` (motore 1.5.0). Prepara la tappa 4 di `docs/09`: prima gli strumenti (D12, D13),
poi il teatro a lotti (E1). È un documento: non ha cambiato codice, dati né strumenti.

**Come leggere i numeri.** Ogni numero porta la sua natura:

- **LETTO**: sta scritto in un file del repo, citato;
- **CONTO**: ottenuto qui con uno script in sola lettura, o con un calcolo;
- **STIMA**: valore plausibile, da misurare;
- **PROPOSTA**: scelta di progetto o di gioco.

[A], [M] e [B] sono i gradi di confidenza dei dossier. I nodi hanno lettere: i numeri e le versioni li assegna l'orchestratore, perché li chiedono
anche `docs/14` e `docs/15`.

## 0. In breve

1. **D12 si risolve senza toccare il mondo di oggi.** `mondo.bin` resta congelato come strato 0. Le unità nuove stanno in file di lotto separati,
   con identificativi propri, accesi da una regola. Un nastro vecchio vede zero lotti e resta fedele.
2. **Il mondo di oggi non si può comunque rigenerare**: `genera.py` si ferma su sei nomi che il catalogo dei luoghi non ha più (§1.4).
3. **D13 è più piccolo di quanto si temeva.** Su 1208 modelli, quelli scritti o ritoccati a mano sono 7, più un nome di file che non torna. I
   blocchi `[corpo]` non sono scritti a mano: vengono da un altro strumento, tranne uno (§2).
4. **La frase del catalogo «655 + 496 modelli pronti e non messi nel mondo» è superata.** Le voci sono 1151: 304 sono già nel mondo, 32 volano o
   stanno negli scenari, 815 non sono da nessuna parte. Di queste, 407 riguardano il teatro di Fulda, ma molte non vanno messe: o sono fuori anno,
   o sono modelli d'insieme di posti già costruiti pezzo per pezzo (§3).
5. **I pezzi del Patto senza modello sono soprattutto un collegamento mancante.** I modelli di Buk, Kub, Osa, Strela-10, Shilka e ZU-23-2 ci sono;
   lo scenario non li nomina (§3.4).
6. **Sette lotti**, dalle zone delle missioni: Fulda e Rhön, Sosna e Ohrdruf, confine, nord, sud, Merseburg, civili (§4).
7. **Nodi in sequenza**: fondamenta, strumenti, pezzi del Patto, poi i lotti. La bozza del primo è al §8.
8. **Quattro decisioni per l'utente** al §9.

## 1. D12 — Gli identificativi dei corpi

### 1.1 Come nascono oggi (LETTO)

`engine/grafica/src/popolamento.cpp` (`corpi_vicini`, `corpo`, `genera_celle`) dà a ogni corpo del mondo un numero di 64 bit:

```
id = blocco << 32 | indice
blocco = riga × colonne_di_blocchi + colonna      (blocchi di 32 × 32 celle da 90 m)
indice = posizione nella lista × 2 + parità       (0 = punto fisso di mondo.bin, 1 = casa generata)
```

L'identità è quindi una **posizione in una lista**. Dipende da cose diverse secondo il tipo di corpo:

| Corpo | Che cosa ne sposta il numero |
|---|---|
| Punto fisso (pari) | inserire o togliere un punto prima di lui nello stesso blocco. Aggiungere in fondo al file **non** sposta nulla |
| Casa generata (dispari) | celle, strade del blocco (le case sulla carreggiata si scartano), quote (oltre 10 m di dislivello si scartano), `ricette.toml`, raggio dei modelli |
| Tutti | cambiare le dimensioni del terreno, perché cambia il numero di colonne di blocchi |

### 1.2 Che cosa si rompe se il mondo cambia (LETTO)

- **Partite salvate.** `stato_teatro.cpp` scrive una riga `M|id|stato` per ogni corpo grave o crollato. Con un mondo rigenerato la riga indica un
  altro corpo: una chiesa intatta diventa un rudere e il deposito colpito torna intero.
- **Nastri con uno stato iniziale.** La stessa riga sta nella testa del nastro.
- **Nastri qualsiasi in cui si colpisce qualcosa.** L'id entra nei numeri casuali di danno, incendio ed esplosioni secondarie, e nell'impronta delle
  strutture, che il replay controlla (`volo_prova.cpp`, `colpo_mondo`). Se cambia l'id di un corpo colpito, il nastro diverge.
- **Nastri in cui il corpo nuovo è soltanto vicino.** Questo caso resta anche con identificativi perfetti. Un corpo in più ferma una bomba, scherma
  un'esplosione, conta come danno o come civile, entra nel fascicolo e nella foto del ФКП. Se è alto 25 m o più entra in `ostacoli.bin`, e quindi
  nel Relyef, negli urti e nel pilota di prova.

Ne segue il punto centrale: **identificativi stabili sono necessari ma non bastano. Il nastro vecchio deve vedere il mondo vecchio.**

**D12 è più largo dei corpi.** Altre tre identità sono posizioni in una lista (LETTO):

- le **strutture del catalogo** (`Perdita`: indice in `luoghi_->istanze()`): un luogo con pianta o pista inserito a metà di `luoghi.toml` sposta le
  successive. `luoghi.cpp` lo sa già: mette `pista_riga` per ultima perché «gli indici degli altri non si muovono»;
- i **mezzi delle colonne** (indice nella colonna);
- i **veicoli del traffico** (linea, flusso, verso, numero).

I reparti della difesa usano il nome, e non hanno il problema.

**Lacuna nelle prove (CONTO).** Nessuno degli 86 nastri di `prova_a_mano/nastri_riferimento/` contiene una riga `M|`. Oggi una rottura dei danni
riportati passerebbe inosservata: serve una prova apposta (§8, punto 6).

### 1.3 Le strade

| Strada | Come | A favore | Contro |
|---|---|---|---|
| **A. Identità dal contenuto** | id da modello e posizione, o numero esplicito; tabella dal vecchio al nuovo per i salvataggi | il mondo si può rigenerare senza perdere i danni | non basta: i corpi nuovi esistono anche per i nastri vecchi. Cambia i numeri casuali dei corpi colpiti, quindi serve comunque la strada vecchia. Tabella da mantenere per sempre |
| **B. Strato congelato più lotti** | `mondo.bin` non cambia; ogni lotto è un file a parte, solo in aggiunta, con numeri propri, acceso da una regola | id vecchi identici; i nastri vecchi vedono zero lotti; differenze leggibili in git; costo piccolo | non corregge gli errori dello strato 0, se non nascondendo un corpo; il mondo di base resta quello della 0.41 |
| **C. Mondi interi per versione** | un `mondo.bin` per ogni epoca, scelto dalla versione del nastro | permette qualsiasi cambio, anche le città | circa 11 MB per epoca in git; le partite salvate vanno comunque convertite; oggi `genera.py` non gira |

**Scelta: B.** È anche il modo già usato nel progetto: dati nuovi in un file a parte più una regola (`fronte_101.toml`, `avversario_097.toml`), e un
mondo «di allora» per i nastri vecchi (`VoloProva::usa_terreno_di_allora`, nastri prima della 0.66). **C resta di riserva** per l'unica volta in cui
servisse rigenerare tutto, cioè la densità delle città (L3).

### 1.4 La soluzione B in dettaglio (PROPOSTA)

**File.** `data/mondo/lotti/<lotto>.toml`, scritto in latitudine e longitudine, leggibile e con le fonti:

```toml
lotto = 1                     # numero del lotto: mai riusato
dalla = "1.16.0"              # la versione che lo porta: un nastro di prima non lo vede
[[posto]]
nome = "Deposito di Eichhof, piazzale"
fonti = ["dossier 08 §4.5 [M]", "dossier 12 §4.3"]
natura = "STIMA: numero e posti"   # la disposizione dei mezzi
[[posto.cosa]]
uid = 1                       # mai riusato, mai cambiato dentro il lotto
modello = "unita/u171_m49_autocisterna"
parte = "militare"            # o "civile"
lat = 50.8557
lon = 9.7236
prua = 90
presenza = [0.8, 1.0, 0.2, 0.1]   # guerra fredda, crisi, guerra limitata, guerra convenzionale
ore = [[7, 17], [], [], []]   # facoltativa: la fascia dell'ora del decollo, per gradino
```

> **Corretto dal nodo 122 (1.16.0, 31/12/2026).** Il formato in uso è questo; la descrizione completa è nel manuale, volume 2, §E3.3.9.1.
> - **`dalla` al posto di `regola`.** Con una regola per lotto un nastro avrebbe dovuto portarle tutte. La versione del nastro c'è già e basta:
>   una regola sola, `lotti_122`, accende il meccanismo, e `dalla` dice quali lotti (e quali lapidi) esistevano.
> - **`parte`.** Nello strato 0 militare o civile si deduce dal numero del modello, e un camion può essere dell'uno o dell'altro: nel lotto si scrive.
> - **Le presenze** dell'esempio di prima (piena in guerra fredda, zero in guerra) contraddicevano il §4.2: vale il §4.2.
> - **Un distrutto c'è sempre**, come relitto, qualunque sia la presenza di quel giorno.

**Identità.** `blocco` con il bit più alto acceso e il numero del lotto; `indice` = `uid × 2`. Lo spazio c'è: i blocchi veri sono circa 17 000 (CONTO,
col margine del terreno), meno di 2¹⁵ su 32 bit. Il formato `M|id|stato` non cambia, perché l'id è già letto come intero senza segno di 64 bit.

**Regole dei file.**

1. **Solo in aggiunta.** Un lotto pubblicato non si modifica. Per correggere, un lotto successivo dichiara una **lapide** (id da nascondere) e, se
   serve, un oggetto nuovo.
2. Le lapidi valgono anche per lo strato 0: così si toglie un mezzo sbagliato di `mondo.bin` senza spostare gli altri.
3. **Un modello già usato nel mondo è congelato** in altezza, ingombro, massa e volume. Per cambiarlo si fa un modello nuovo con un altro nome.
4. **Niente oggetti da 25 m in su nei primi lotti.** Quando serviranno, il lotto porterà anche i suoi ostacoli, con la stessa regola.
5. Lo stesso criterio vale per `luoghi.toml` (voci con pianta o pista solo in fondo) e per le colonne (reparti nuovi in un file nuovo).

**Quando si sceglie.** Il teatro si carica una volta e resta in memoria, ma le regole arrivano al decollo (`imposta_regole`, chiamata da
`scena_missione.cpp`). I lotti si caricano tutti insieme al teatro; al decollo si accendono quelli della regola e si decide la presenza dei loro
oggetti. L'oggetto `Popolamento` è condiviso fra più voli: la scelta deve stare nel volo, non nell'oggetto condiviso.

**Danni riportati.** I nastri che portano in testa i danni di una sortita di prima (`M|id|stato`) li ritrovano sugli stessi corpi. Dentro la stessa versione
il relitto resta nella sortita dopo.

> **Corretto dal nodo 122.** Qui c'era scritto che una campagna della 1.5 continua nella versione nuova. Non è così: il gioco scarta `teatro.txt` se è di
> un'altra versione (`ScenaMissione::carica_stato`), e a ogni versione nuova la campagna ricomincia, con o senza lotti. Era così anche prima. Dove questo
> documento parla di salvataggi vecchi (§1.2, §1.3, §8) vale per il formato e per gli id, cioè per i nastri.
>
> **Superato dalla correzione 1.16.1 (D118).** Ora la campagna continua da una versione all'altra, dai file della 0.84.0 in poi: i corpi dei lotti passano
> col loro id, e quelli di un lotto che non c'è restano scritti senza effetto. Manuale, volume 2, §E5.3.4.1.

**`genera.py` oggi non gira (CONTO).** `militare()` lanciato su una copia si ferma con `KeyError`: `assegna` di `tools/mondo/militare.json` nomina
sei luoghi che il catalogo non ha più (51ª brigata contraerea, FRA 5121, 5122, 5123, 5124, 5125). Tolti i sei nomi, i 60 917 elementi militari e di
confine si ritrovano tutti in `mondo.bin`, che però contiene ancora i pezzi dei luoghi spariti. `mondo.bin` è del 6/11/2026 (0.41.0), il catalogo è
cambiato dopo. Con la strada B non serve ripararlo subito: basta che si rifiuti di sovrascrivere `mondo.bin` senza un'opzione esplicita.

## 2. D13 — Che cosa è scritto a mano nei modelli

**Metodo (CONTO).** Ho ricostruito i modelli in memoria da una copia di `tools/` nella cartella temporanea e li ho confrontati con i file, campo per
campo. `costruisci.py` non è mai stato lanciato. Nella copia ho reso più veloce la funzione `inviluppo`; tutti i modelli che tornano sono identici.

### 2.1 Il risultato

| Gruppo | File | Identici alla sorgente, tolto `[corpo]` | Non identici |
|---|---|---|---|
| Modelli di base (`data/modelli/*.toml`) | 96 | 89 | 3 ritoccati a mano, 4 senza sorgente |
| Unità (`data/modelli/unita/`) | 1112 | 1110 | 1 col nome del file diverso, 1 con un generatore suo |
| **Totale** | **1208** | **1199** | **9** |

`costruisci.py` rigenera anche le disposizioni dei siti (`data/siti/`: `batteria_ihawk`, `radar_tps43e`, `centro_mcc`): sono uguali byte per byte.

### 2.2 I casi uno per uno

| File | Campi | Che cosa succede rilanciando gli strumenti |
|---|---|---|
| `piazzale_tratto`, `raccordo_tratto` | quote dei vertici: da 0..41 m a −40..1 m (0.52.0) | piazzali e raccordi **si alzano di 40 m** |
| `pista_riga` | ordine di vertici e facce (0.59.0); `[corpo]` a mano | cambia l'ordine di disegno; perde il corpo |
| `carrello_caccia`, `detrito`, `sedile_eiettabile`, `vela_eiezione` | tutto: nessuna sorgente. Gli ultimi due portano una falsa intestazione «generato da costruisci.py» | `costruisci.py` non li tocca; `corpi.py` dà errore, perché non hanno massa |
| `u434_valico_illuminato_philippsthalvacha_herl` | il nome: la sorgente ora darebbe `u434_valico_illuminato_herleshausenwartha` | nasce un **doppione senza massa**, e il mondo continua a usare il vecchio |
| `u322_su_24m_upaz` | generatore a parte, `cisterna_upaz.py` | nessun danno: va solo dichiarato |

**I blocchi `[corpo]`** vengono da `corpi.py` e da `masse/*.json`. Di 1208 modelli, 1200 tornano uguali, 5 non hanno massa (i quattro sopra e
`pista_riga`), 3 sono vecchi rispetto alla sorgente: `piazzale_tratto`, `raccordo_tratto` e `prizrak` (volume 105,071 m³ nel file, 106,194 rifatto;
stessa massa). Toccare quello del Prizrak va deciso guardando l'impronta.

**Il pericolo vero** è un altro: `costruisci.py` riscrive i 92 modelli di base **togliendo `[corpo]`**, non lancia `corpi.py`, e poi si ferma nelle
anteprime (`pista_tratto`, LETTO in `tools/modelli/README.md`). Chi lo lancia si ritrova 92 modelli senza corpo e un errore che parla d'altro.

### 2.3 Come renderlo sicuro (PROPOSTA)

1. **Di serie controlla e non scrive.** `costruisci.py` senza opzioni confronta in memoria e stampa le differenze. Per scrivere serve
   `--scrivi nome1 nome2`; `--uscita cartella` scrive altrove. Mai «tutti» in un colpo solo sopra `data/`.
2. **`[corpo]` nello stesso passo.** Chi riscrive un modello ne ricalcola il corpo, o si ferma se manca la massa.
3. **Le modifiche a mano tornano nella sorgente**: le quote di piazzali e raccordi, l'ordine di `pista_riga`, i quattro orfani, con le loro masse.
4. **Un elenco dichiarato**, `tools/modelli/a_mano.json`, per ciò che resta fuori, col motivo. Il controllo fallisce se trova una differenza non
   dichiarata.
5. **Il nome del file è un dato**, non una conseguenza del titolo: campo `file` per u434.
6. **Modelli congelati**: l'elenco di quelli nel mondo o in un lotto, con le misure che contano per la simulazione. Se cambiano, il controllo fallisce.
7. **Una prova nella suite**: confronto completo sorgente–file. Sulla copia è durato circa 90 s con 6 processi (CONTO, a macchina occupata): va
   bene come fetta a parte.
8. Correggere `anteprime.py` su `pista_tratto`, così l'errore non copre più il resto.

Lo stesso riguarda `tools/luoghi/costruisci.py` (D63: perderebbe «Sosna») e `tools/mondo/genera.py`: per ora devono **rifiutarsi di sovrascrivere**.

> **Fatto dal nodo 123 (31/12/2026).** Conto rifatto: gli stessi nove casi. Ora 1201 modelli su 1208 e i 3 siti tornano dalla sorgente al byte, `[corpo]` compreso;
> 7 sono dichiarati in `tools/modelli/a_mano.json`: i quattro senza sorgente (portarli in un generatore avrebbe cambiato i file) e i tre `[corpo]` vecchi. Tornano
> nella sorgente le quote di piazzali e raccordi, l'ordine e la massa di `pista_riga`, il nome di u434 (campo `file`); la cisterna sta con le altre unità.
> Tre cose di questo paragrafo non erano più vere: `anteprime.py` non cade più dalla 0.36.4, `tools/luoghi/costruisci.py` rifà il catalogo al byte dalla 0.88.1 (D63), e
> il confronto completo dura circa un minuto, non 90 s, perché `inviluppo` scarta in blocco le terne che non possono stare su una faccia.
> La guardia è una sola, `tools/guardia.py`, e vale per ogni strumento che scrive in `data/`. Il confronto con le sorgenti è in `tools/verifica_strumenti/verifica.sh` e
> non nella suite, che non chiama Python; nella suite c'è la misura dei modelli congelati. Come si aggiunge un modello: `tools/modelli/README.md`.

## 3. Il censimento vero

### 3.1 Quanti sono (CONTO sui file)

Le voci sono 1151 (655 del censimento e 496 aggiunte): 1111 con un modello proprio, 40 che usano un modello già esistente. `mondo.bin` contiene 243
modelli diversi, 345 490 punti fissi, 1 179 100 celle di case e 75 299 tratti di strade e linee.

| Gruppo | Voci | Già nel mondo | Solo in cielo, scenari o motore | Da nessuna parte |
|---|---|---|---|---|
| NATO (1–310) | 310 | 47 | 11 | 252 |
| URSS e Patto (311–438) | 128 | 21 | 7 | 100 |
| Civili (439–648) | 210 | 69 | 14 | 127 |
| Neutrali (649–655) | 7 | 0 | 0 | 7 |
| Aggiunte civili (1xxx) | 240 | 69 | 0 | 171 |
| Aggiunte militari (2xxx) | 177 | 90 | 0 | 87 |
| Aggiunte, mezzi da lavoro (3xxx) | 79 | 8 | 0 | 71 |
| **Totale** | **1151** | **304** | **32** | **815** |

La colonna «solo in cielo, scenari o motore» viene da una ricerca per nome e può sbagliare di poche unità.

**Delle 815, 407 riguardano il teatro di Fulda**: NATO 118, Patto 77, civili 41, aggiunte civili 70, militari 59, da lavoro 42. Le altre 408 sono di
teatri che non ci sono ancora.

### 3.2 «Ha un modello» non vuol dire «va messo»

Tre filtri vengono prima della posa:

1. **L'anno.** Il gioco sta nell'ottobre 1986. L'M1A1 serve dal 1987 (dossier 12 §8.1). Il MiG-29 a Merseburg arriva nel 1988 (32 §2.6). In Turingia nel
   1986 non c'è un S-125, un S-200 o un S-300 (32 §2.4). Quei modelli restano fuori.
2. **I doppioni.** Alcune voci assenti sono **modelli d'insieme** di posti che nel mondo ci sono già a pezzi. La stazione della Wasserkuppe (2052) è già
   fatta con radome, blocco operativo, centrale e torre dei ponti radio (2053–2055). Lo stesso rischio c'è per Eichhof (2084 contro 2085 e 2087),
   gli hangar di Sickels (283 contro 2008 e 2010), Wildflecken (305 contro 2091–2095), la fascia di confine (433 contro 2503–2506), Point Alpha
   (303) e la posizione I-HAWK (2058). Vanno confrontati uno per uno; di regola si tengono i pezzi.
3. **Il posto.** Molti reparti sono noti solo per città. Senza una posizione la regola attuale è non metterli, e resta.

Quante delle 407 passino i tre filtri **non è stato contato**: è il primo lavoro di ogni lotto. STIMA: fra 120 e 200 tipi.

### 3.3 Gli assenti che servono davvero

| Parte | Modelli pronti, oggi non nel mondo |
|---|---|
| NATO, mezzi | M60A3 (120), Leopard 1 e 2 (122, 123), M577 (134), M901 (136), Marder (143), Luchs (148), Fuchs (149), MLRS (153), M939 (172), HEMTT (173), Unimog (175), Firefinder (184, 185) |
| NATO, campo | tende (2067, 2068), rete mimetica (2069), traliccio campale (2070), shelter (2071), serbatoio flessibile e FARP (2072, 2073), radar Nike (205, 206), ROR della batteria I-HAWK (200) |
| Patto, mezzi | T-80B (351, reparto da provare), BMP-1KSh (358), BTR-60PB, 70 e 80 (359–361), BRDM-2 (362), MT-LB (363), 2S1 e 2S3 (365, 366), Ural-375D, BM-21, ZIL-131, autocisterne, KamAZ, GAZ-66 (373–378), KrAZ con pontone (381) |
| Patto, difesa | Buk (401), Strela-10 (403), tiratori (405), ZU-23-2 (408), PU-12 (410), P-15, P-19, P-14 (413–415), P-40 (417) |
| Patto, campo | tenda comando, rete, fossa, rampa ferroviaria, ponte PMP, TMM (2550, 2551, 2552, 2553, 2555, 2556), posto comando campale (435) |

Da 25 m in su, quindi con ostacolo proprio: HIPAR su torre (205, 27 m), posto comando con antenne (297, 28 m), stazione d'insieme della Wasserkuppe
(2052, 34 m). Fuori dai primi lotti.

### 3.4 I pezzi del Patto senza modello

D63 dice che i pezzi del Patto non hanno un modello 3D. **È vero solo in parte** (LETTO in `data/scenari/patto_fulda.toml` e `engine/app/nato.cpp`):

| Sistema | Modello nominato oggi | Modello che c'è già |
|---|---|---|
| S-75 | lanciatore del Krug | `rampa_s75`, `cabina_fan_song` |
| Buk | lanciatore del Krug | u401, veicolo di tiro 9A310 |
| Krug | il suo (u396) | u397, radar 1S32 |
| Kub | nessuno: non si vede | u398 lanciatore, u399 radar 1S91 |
| Osa | nessuno | u400 |
| Strela-10 | nessuno | u403 |
| Shilka, sovietica e della NVA | nessuno | u406 |
| ZU-23-2 | nessuno | u408 |
| Strela-2M, Strela-3, Igla-1 | nessuno | u405: **solo il tubo**, non la squadra |

**Quello che manca da modellare**: la squadra di tiratori come figura (persone a terra), il veicolo radar 9S18 del Buk come mezzo separato (la voce 401 lo
nomina, il modello è il solo 9A310), i caricatori di Kub, Osa e Buk. Da verificare: se la resa di questi modelli basta a 960 × 540.

**Attenzione: non è «solo disegno».** Le istanze di questi reparti entrano anche nella raccolta del ФКП (`volo_fkp.cpp`). Dare un modello al Kub cambia
le fotografie: serve una regola. Nessun conflitto invece con danni e bombe trovato nelle letture, ma il punto non è stato seguito fino in fondo.

**Un doppione già pronto a comparire**: a Ohrdruf nel mondo ci sono 4 lanciatori Kub fermi nel parco (CONTO), e lo scenario ha lì la batteria Kub in servizio, oggi
invisibile. Quando si vedrà, il parco e la batteria dovranno raccontare la stessa cosa.

### 3.5 Quanto è vuoto oggi attorno alle missioni (CONTO)

Punti fissi entro 5 km, e corpi militari entro 1,5 km, senza case generate, colonne e pezzi degli scenari:

| Posto | Punti, 5 km | Militari, 1,5 km | Che cosa c'è |
|---|---|---|---|
| Sickels | 313 | 41 | UH-60, UH-1, AH-1, CH-47, OH-58, hangar, serbatoi |
| Wasserkuppe | 236 | 7 | radome ed edifici; nessun mezzo |
| Reiterswiesen | 70 | 6 | baracche, postazioni; la batteria viene dallo scenario |
| Point Alpha | 1150 | 252 | quasi tutto fascia di confine |
| Eichhof (Hersfeld) | 163 | 30 | jeep e camion, banchina, pompe |
| Wildflecken | 103 | 36 | rampe, camion, bersagli del poligono |
| Flechtdorf | 171 | 14 | posizione HAWK senza mezzi |
| Lauda | 165 | **0** | niente dal mondo: il centro MCC viene dallo scenario, posizione STIMA |
| Waldheide | 168 | 57 | recinti, bunker, piazzole; pochi mezzi |
| **Sosna** | 72 | **0** | niente dal mondo: la base la disegna il catalogo |
| Ohrdruf | 78 | 43 | parco della 39ª: T-64, BMP, Kub, UAZ |
| Nohra | 256 | 47 | BMP, Mi-24, Mi-8, caserme |
| Seebergen | 75 | 13 | terrapieni, bunker, P-18 |
| Sprötau | 104 | 7 | bunker, P-37, altimetro |
| Gotha-Trügleben, Blankenburg, Remda, Dietersdorf, Meiningen | 65–211 | **0** | reparti dello scenario in un campo vuoto |
| Merseburg | 289 | 66 | Su-17, MiG-27, MiG-23, ricoveri |

Due lezioni. Le basi grandi hanno già i mezzi e mancano di **vita e servizi**. I **siti dei reparti** (SAM del Patto, radar, Lauda) sono invece nudi: lì
pochi oggetti cambiano molto.

## 4. I lotti

### 4.1 Le regole di ogni lotto (PROPOSTA)

- Prima di posare: elenco delle voci coi tre filtri del §3.2 e una fonte per ogni reparto.
- Reparto e luogo dalle fonti. La **disposizione** dei singoli mezzi è STIMA dichiarata, dalle foto e dagli organici dei dossier.
- **Chi spara o emette sta negli scenari, non nel lotto.** Un radar posato come arredo sarebbe muto per la SPO-15: una bugia. Il lotto porta ciò che
  non emette e non spara; se un reparto manca, si aggiunge allo scenario in un file nuovo.
- Al più 300 oggetti per lotto, 120 nel raggio di 1,5 km (limiti del §5).
- Un lotto è una versione: si prova, si guarda e si pubblica da solo.

### 4.2 Lo stato per livello di tensione

Base: dossier 15 §28.2 e §14, dossier 32 §6, `docs/10` §3.5. Le frazioni sono STIMA, da tarare guardando.

| Oggetto | Guerra fredda | Crisi | Guerra limitata | Guerra aperta |
|---|---|---|---|---|
| Mezzi nel parco di caserma | pieno (0,9) | si svuota in ore (0,3) | vuoto (0,1) | vuoto (0,1), relitti se colpito |
| Tende, reti, posti comando in campo | nessuno, salvo esercitazione | montati (0,8) | montati (1,0) | spostati (0,6) |
| Mezzi di servizio di un sito radar | pochi, fissi | raddoppiati, con guardie | dispersi | dispersi |
| Elicotteri NATO | in linea a Sickels | in parte ai FARP (metà) | ai FARP | ai FARP |
| Autocisterne ai depositi | poche, di giorno | file, anche di notte | dispersi | poche |
| SAM mobili del Patto | in caserma; in servizio Seebergen, Blankenburg e una batteria Kub | in campo | in campo | in campo |
| Aerei in piazzale | allineati | nei ricoveri o distanziati | nei ricoveri | nei ricoveri |
| Luci | accese | ridotte | spente | spente |

La presenza di ogni oggetto si decide **al decollo**, da gradino, giorno e seme, e non cambia in volo. Fascicolo, ФКП, collisioni e disegno devono usare la
stessa risposta: se il fascicolo contasse mezzi che il disegno non mostra, mentirebbe.

### 4.3 L'ordine

**Lotto 1 — Fulda, Rhön, Hersfeld.** Missioni servite: «Porta aperta», «Occhio della Rhön», «Occhio spento», «Cavalleria a terra», «Colonna di Hersfeld», «Zona
stretta».

| Luogo | Unità | Fonti | Lacune |
|---|---|---|---|
| Sickels (50,542; 9,645) | autocisterne, M939, HEMTT, rimorchi, shelter, tende; in crisi FARP fuori dal campo | 08 §4.5 [M]; 11 §3.0; 12 §4.5; 15 §29.3 | posizione [B]; posti dei FARP: PROPOSTA |
| Wasserkuppe (50,4976; 9,9363) | mezzi della Luftwaffe (Unimog, MAN), generatori, guardia | 08 §4.6 [A] posizione | numero di mezzi: STIMA |
| Reiterswiesen (50,18; 10,10) | servizi della batteria I-HAWK: camion, generatori, tende, reti; ROR nello **scenario** | 08 §4.6; 04 §4.2 | pianta vera della batteria (15 §30, n. 5); posizione [B] |
| Eichhof (50,8556; 9,7233): **fatto, lotto campione, 1.16.0** | 8 autobotti M49, 1 camion M939, 2 tende di guardia, 1 rete | 08 §4.5 [M] | quantità: STIMA |
| Point Alpha (50,7237; 9,9323) | pattuglia dell'11° (M113, jeep), M577 in crisi | 08 §4.5 [A] | confronto col modello 303 |
| Wildflecken (50,383; 9,835) | reparti al poligono in guerra fredda, vuoto in crisi | 08 §4.5 [A] | turni del poligono non trovati |
| Caserme di Fulda, Hersfeld, Kissingen | **niente finché mancano le coordinate** di Downs, McPheeters e Daley | 08 §4.5 «non trovate» | ricerca, da fare prima del lotto |

STIMA: 180–250 oggetti, 25–35 tipi. Il Vulcan e lo Stinger dell'11° (30 §2.2) sono [B], una sola fonte di forum: vanno nello scenario come PROPOSTA, non qui.

**Lotto 2 — Sosna, Ohrdruf, Gotha, Erfurt, Nohra.** Ogni sortita comincia e finisce qui, e il giocatore ci passa basso e lento.

| Luogo | Unità | Fonti | Lacune |
|---|---|---|---|
| Sosna (50,81; 10,84) | autocisterne, generatori, KamAZ, GAZ-66, BTR della guardia, reti | dossier 26 (la base è finzione dichiarata) | tutto PROPOSTA, coerente con ciò che la base già disegna |
| Ohrdruf (50,827; 10,733) | servizi della 39ª motorizzata: autocisterne, ZIL-131, officine, BRDM-2; in crisi il parco si svuota | 32 §2.2 [M] | dotazioni del 1990 usate per il 1986 [B] |
| Seebergen, FRA-513 | 6 rampe S-75, cabina, trasportatori-caricatori, furgoni | 32 §2.4 e §9.2 [M] | il modello della rampa c'è; il trasportatore da verificare |
| Gotha-Trügleben | caserma del 923° battaglione Buk; in campo in crisi | 32 §2.3 [M] | posizione del 1988 [B]; edifici da cercare |
| Nohra (50,982; 11,256) | servizi degli elicotteri, comando dell'8ª armata | 32 §1 [M]; catalogo [B] | pianta |
| Erfurt, FRR-4 | caserma, solo se si trova il posto | 32 §2.5 [B] | sistema (Kub o Osa) e posto |

STIMA: 200–280 oggetti, 25–30 tipi. Richiede prima il nodo dei pezzi del Patto (§7, C).

**Lotto 3 — La fascia di confine**, da Herleshausen a Meiningen. Mezzi delle guardie di confine della RDT, la FuTK-513 di Breitungen, i suoi Mi-24D
tutto l'anno dal campo delle guardie di confine di Meiningen (32 §5.1 [M]; posizioni [B]), pattuglie dell'11° (30 §2.2) e del Bundesgrenzschutz (dossier 14, 19 e
23; reparti e posti da trovare), servizi del battaglione Buk di Meiningen. In crisi pattuglie doppie; in guerra i posti
sono vuoti. La recinzione c'è già: servono le persone e i mezzi. **È la zona dove gli oggetti sono già più fitti** (1150 punti attorno a Point Alpha).
Lacune: OP India e OP Romeo non trovati; varchi delle recinzioni. STIMA: 150–200.

**Lotto 4 — Nord: Flechtdorf e Fritzlar.** «Cintura nord». Servizi della batteria I-HAWK di Flechtdorf (posizione già disegnata, senza mezzi), aviazione
dell'esercito tedesco a Fritzlar (08 §4.5 [M]). STIMA: 80–120.

**Lotto 5 — Sud: Lauda, Waldheide, Kitzingen, Schweinfurt.** «Lauda» e «Waldheide». A Lauda oggi c'è solo il centro dello scenario. Per Waldheide: Pershing II e trattori nel sito in
guerra fredda, **dispersi in crisi** (15 §28.2; 12 §8.2). Lacune: pianta dei siti Pershing e del centro di Lauda (15 §30). STIMA: 150–200.

**Lotto 6 — Merseburg, Sprötau, Blankenburg, Remda, Dietersdorf, Mühlhausen, Bad Langensalza.** «Scorta che non c'è», «Bersaglio di controllo». Siti dei reparti, oggi
nudi, e servizi della base. STIMA: 180–250.

**Lotto 7 — Civili e mezzi da lavoro.** Trattori nei campi d'ottobre, cantieri della nuova ferrovia (08 §4.4), stazioni, distributori, auto parcheggiate; a
est i mezzi della RDT. Sono 153 voci di Fulda assenti (CONTO). È l'ultimo perché ha più oggetti, tocca il conto dei civili e pesa sul voto. STIMA: 300, solo
attorno alle rotte.

Fuori dai lotti: Hanau, Giessen e Francoforte (nessuna missione ci arriva), le città (L3), gli altri teatri.

## 5. Il costo

### 5.1 Quello che è già misurato (LETTO in `engine/README.md`; niente è stato rimisurato)

| Che cosa | Valore | Note |
|---|---|---|
| Mondo popolato della 0.37 | +12–17 ms per quadro sulle città | Fulda da 28 a 40 ms, Francoforte da 23 a 40; macchina carica |
| Alla 0.72.3, carico 25 | Erfurt 39,2 ms, Francoforte 46,4 ms | dopo l'ottimizzazione |
| Passo di simulazione | 0,059 ms col pilota (nodo 21) | il passo dura 16,7 ms |
| Linea di vista di un radar su 60 km | 0,036 ms | |
| Memoria | 303 MB contro 51 | nodi 18–20 |
| Prima scena | 1,4 s; le altre 40 ms | |

**Tutte queste misure sono a 640 × 480.** A 960 × 540 i pixel sono 1,69 volte tanti (CONTO: 518 400 contro 307 200). Le soglie di dettaglio sono in pixel:
con la focale nuova più oggetti passeranno dal punto alla scatola e dalla scatola al modello.

### 5.2 Perché i lotti pesano poco

- **Il disegno ha già un tetto** (`popolamento.cpp`): 90 modelli pieni, 380 medi, 1500 bassi, 24 000 punti, 60 ombre. Dove il tetto è raggiunto, un oggetto
  nuovo ne sostituisce uno più lontano. Costa di più solo dove oggi c'è poco, cioè proprio nei lotti. I modelli da posare hanno in genere 40–180 facce
  (CONTO).
- **La simulazione** guarda i corpi solo attorno a un colpo, a un incendio, a una foto o al fascicolo. Non c'è un costo per oggetto a ogni passo.
- **La memoria**: circa 1500 oggetti in tutto sono trascurabili rispetto ai 345 490 punti di oggi. Pesano i modelli nuovi, ognuno in tre livelli.

STIMA per lotto: da 0,5 a 1,5 ms per quadro nel punto peggiore, meno di 0,01 ms per passo, da 2 a 6 MB, meno di 50 ms di caricamento.

### 5.3 I limiti (PROPOSTA)

| Voce | Limite | Come si misura |
|---|---|---|
| Quadro, per lotto | +1,5 ms nel punto peggiore del lotto | regola accesa e spenta, stesso volo, stesso seme, macchina libera, mediana e 95° percentile |
| Quadro, tutti i lotti | +3 ms in qualsiasi punto; **zero sulle città già al limite** | Erfurt, Francoforte, Fulda, più un punto per lotto |
| Passo di simulazione | +0,01 ms in media; nessun picco nuovo oltre 1 ms | pilota di prova |
| Memoria | +10 MB per lotto, +50 MB in tutto | dopo il caricamento |
| Prima scena | +0,1 s per lotto | |
| Oggetti | 300 per lotto, 120 entro 1,5 km | controllo dello strumento, non a mano |

Se un lotto supera il limite si tolgono oggetti, non si alza il tetto. **La misura di partenza va rifatta** prima del lotto 1, sulla tela che ci sarà in quel
momento: quelle sopra sono vecchie e prese a macchina carica.

## 6. Come restano credibili

Il criterio: **ogni oggetto deve avere un motivo per stare lì a quell'ora e con quella tensione**, e il gioco deve raccontarlo allo stesso modo ovunque.

| Aspetto | Che cosa si fa | Base | Natura |
|---|---|---|---|
| **Turni** | Il turno della difesa della RDT dura 24 ore, dalle 7 alle 7: due battaglioni su quattro in servizio. I mezzi del sito in servizio sono pronti, gli altri nel parco. I Mi-24 di Breitungen cambiano il lunedì | 32 §5.1 [M] | fatto; la resa è PROPOSTA |
| **Ora del giorno** | mezzi di servizio sul piazzale di giorno, pochi di notte; finestre accese nelle caserme in pace | 15 §14 [M] | STIMA |
| **Comportamento** | primo passo: oggetti fermi, scelti al decollo. Ciò che si muove passa dalle **colonne** e dai **voli**, che lo sanno già fare | `colonne.cpp`, `militari.toml` | PROPOSTA |
| **Allarme** | la catena che c'è decide (centro, batteria, Wünsdorf). Il lotto **reagisce**: luci spente, uomini ai pezzi, generatori accesi. Nessun oggetto di lotto dà da solo un allarme | 15 §28.3; 32 §5.3 | PROPOSTA |
| **Radio** | solo i reparti dello scenario parlano, con le procedure che ci sono. Un sito popolato non aggiunge messaggi. Eccezione utile: chi segnala un aereo basso, con ritardo ed errore | 15 §28.3; 32 §5.1 (3–4 minuti) [M] | ritardo [M], resto PROPOSTA |
| **Carta (F3)** | il lotto non aggiunge simboli. La carta mostra solo ciò che il fascicolo o la ricognizione sanno | `docs/05` | PROPOSTA |
| **Fascicolo e ФКП** | contano già i corpi del mondo attorno al bersaglio: i mezzi nuovi vi entrano da soli, coi loro errori e con l'età della foto | `volo_fascicolo_bersaglio.cpp`, `volo_fkp.cpp` | LETTO |
| **Danni** | restano per la campagna, dentro la stessa versione del gioco: `M\|id\|stato`, con l'id di lotto. Un mezzo distrutto non ricompare | `stato_teatro.cpp` | LETTO |

**Da fare con attenzione**

- **Il fascicolo di «Occhio della Rhön» e di «Porta aperta» cambia** a regola accesa: più elementi, quindi altri errori estratti dal seme. Va riletto, non solo
  provato.
- **I mezzi contano nel voto.** Chi è militare e chi è civile lo decide il numero della voce (`corpo_militare`): 1–438 e 2000–2999 militari. I mezzi da lavoro
  (3xxx) di una base risulterebbero **civili**. Ogni lotto dichiara la parte di ogni oggetto.
- **La crisi sposta le batterie** (`avversario_097.toml`): i servizi posati accanto a una batteria devono seguirla o sparire. Una batteria andata via con le
  tende ancora in piedi può essere un inganno voluto, mai un errore.

**Un'incoerenza vista e non toccata**: a Ohrdruf il mondo mette i T-64, mentre la colonna della 39ª motorizzata in `colonne_fulda.toml` usa i T-72. Si corregge
nel lotto 2, con la regola, perché i mezzi delle colonne contano nei nastri.

## 7. Il piano dei nodi

In sequenza. Ogni nodo è una versione minore, salvo B, che non cambia il gioco.

| Nodo | Che cosa | Regola | File principali | Prove | Finito quando |
|---|---|---|---|---|---|
| **A — Fondamenta** (fatto: nodo 122, 1.16.0) | strato 0 congelato, lotti, identità, lapidi, presenza per tensione, **lotto campione** a Eichhof | `lotti_NNN` | `popolamento.*`, `volo_prova.*`, `regole.*`, `scena_replay.cpp`, `data/mondo/lotti/`, `tools/mondo/lotti.py` | id; salvataggi; danni riportati; ogni consumatore vede gli stessi corpi | nastri fedeli, coi danni riportati sugli stessi corpi; il campione si vede, si colpisce, si fotografa |
| **B — Strumenti sicuri** (D13) | §2.3 | nessuna: il gioco non cambia | `tools/modelli/*`, guardia in `genera.py` e `tools/luoghi/costruisci.py`, una prova | sorgente e file uguali o dichiarati | lanciare ogni strumento senza opzioni non cambia un byte in `data/`. **FATTO, nodo 123** |
| **C — Pezzi del Patto** | modelli collegati, rampa S-75, radar separati, squadra di tiratori | `pezzi_patto_NNN` | `patto_fulda.toml` o un file accanto, `nato.cpp`, modelli nuovi | istanze per sistema; ФКП a regola spenta come prima | ogni sistema si riconosce in volo e nella foto; Ohrdruf senza doppioni |
| **D — Lotto 1** Fulda, Rhön, Hersfeld | §4.3 | `lotto_1` | un file di lotto; scenario se serve | presenza ai quattro gradini; limiti del §5 | sei missioni rigiocate dal pilota di prova; fascicoli riletti |
| **E — Lotto 2** Sosna, Ohrdruf, Nohra | §4.3; colonna della 39ª | `lotto_2` | come D, e un file nuovo di colonne | decollo e rientro senza urti nuovi; zona della base | il rientro mostra una zona abitata, diversa in crisi |
| **F — Chi ci vive** | turni, ora, luci, reazione all'allarme sui lotti che ci sono | `vita_lotti_NNN` | un file nuovo `vita_lotti.*`, `prepara_luci` | stesso seme, stessa risposta; nessuna estrazione che sposti le altre | lo stesso posto alle 11 e alle 23, in pace e in allarme, è diverso per un motivo |
| **G — Lotto 3** confine | §4.3 | `lotto_3` | come D | misura a Point Alpha | limite rispettato nel punto più denso |
| **H — Lotti 4 e 5** nord e sud | §4.3 | `lotto_4`, `lotto_5` | come D | come D | Lauda ha i suoi servizi attorno al centro; in crisi Waldheide si svuota |
| **I — Lotto 6** Merseburg e siti dei reparti | §4.3 | `lotto_6` | come D | come D | nessun reparto dello scenario in un campo nudo |
| **L — Lotto 7** civili e lavoro | §4.3 | `lotto_7` | come D, `corpo_militare` | conto dei civili, voto | un danno civile nuovo compare nel debriefing col suo nome |

**A e B** non toccano gli stessi file e potrebbero andare insieme; secondo l'uso del progetto (codice in sequenza) A va per primo. **B deve finire prima di C**,
che è il primo nodo a fare modelli nuovi.

**Rispetto alla tela (`docs/14`).** A e B non disegnano nulla di nuovo: possono andare prima. **C e i lotti vanno dopo**: la qualità dei modelli e il costo si
giudicano sui 960 × 540, coi 256 colori definitivi.

**Rispetto a `docs/15`.** Il suo nodo A legge ciò che sta alla Sosna: se arriva prima del lotto 2, il lotto dovrà dire quali mezzi scoperti si fotografano.

**Fuori dal piano, da riprendere dopo il lotto 7**: rigenerare le città (L3) con la strada C; strade e colonne alternative (E12); stagioni ed evacuazioni (E13).

**Prove comuni a ogni nodo**: `engine/costruisci.sh`; «Porta aperta» con l'impronta `6A78DFAAD2A08B30`; tutti i nastri di riferimento fedeli, in serie, e i `.tav` con gli
stessi valori; `tools/verifica_slice/verifica.sh engine/build`. Se a regola accesa l'impronta cambia, si spiega perché e quale corpo l'ha cambiata; **a
regola spenta deve essere quella di prima**.

## 8. Bozza di istruzioni per il primo nodo

Nella forma di `docs/07` §6. `NNN` e `1.X.0` li mette l'orchestratore.

#### Nodo NNN — Le fondamenta del mondo popolato: lotti e identità dei corpi (1.X.0, tappa 4)

> *Preambolo comune* (§5), con l'impronta di partenza **`6A78DFAAD2A08B30`** (28 776 passi, PARZIALE 3, 479,6 s) e i nastri di
> `prova_a_mano/nastri_riferimento/`.
>
> **Compito.** Permettere di aggiungere oggetti al mondo senza spostare quelli che ci sono (D12). Versione **1.X.0**, regola **`lotti_NNN`** in `RegoleVolo`, accesa
> di serie e spenta in `scena_replay.cpp` per i nastri prima della 1.X.0. A regola spenta il gioco è quello di prima, bit per bit. Lavori nel tuo worktree. Se
> manca `tools/deps`, collegalo a quello del repo principale e togli il collegamento prima della consegna.
>
> **Decisioni dell'utente da rispettare.** Quelle di `docs/16` §9. Se una manca, vale la raccomandazione e lo scrivi nella consegna.
>
> **Da leggere:** `docs/16` §1, §4.1, §4.2, §5, §6; `docs/09` D12 ed E1; `engine/README.md` sul popolamento e sui danni al mondo; `popolamento.{hpp,cpp}` per
> intero; `volo_prova.cpp` attorno a `teatro()`, `segna_corpo`, `colpo_mondo` e al caricamento di `stato_.corpi`; `stato_teatro.cpp`; `volo_comandi.cpp`
> (`imposta_regole`); `volo_fkp.cpp` e `volo_fascicolo_bersaglio.cpp` (chi chiama `corpi_vicini`).
>
> **Che cosa fare, in quest'ordine.**
>
> 0. **Primo passo, prima del codice.** Riferisci:
>    - a) tutti i punti che leggono i corpi del mondo o i danni, e per ognuno se vedrebbe un oggetto di lotto (disegno, ombre, luci, schermi delle esplosioni,
>      incendi, cannone, `dentro_un_corpo`, urti dell'aereo, linee di vista, ФКП, fascicolo, conto dei civili);
>    - b) come tenere la scelta dei lotti nel volo, visto che `Popolamento` è condiviso fra più `VoloProva` e le regole arrivano dopo il costruttore;
>    - c) in che momento sono noti gradino, giorno e seme, e se sono gli stessi nel volo e nel replay;
>    - d) se il bit più alto di `blocco` è davvero libero in ogni mappa, salvataggio e numero casuale;
>    - e) che cosa fa una versione vecchia del gioco con una riga `M|` di lotto.
>
>    Se un punto non si fa senza rompere l'impronta, i nastri o il formato, fermati e riferisci.
> 1. **Lo strato 0 congelato.** `mondo.bin` e `ostacoli.bin` non cambiano. Una prova ne controlla lo SHA-256 e dice, se cambia, che si spostano i danni salvati.
> 2. **Il file di lotto**, come in `docs/16` §1.4: `data/mondo/lotti/*.toml`, letto col teatro. Errori chiari per numero di lotto o `uid` doppi, modello mancante,
>    oggetto fuori dal teatro, altezza di 25 m o più.
> 3. **L'identità**: bit alto e lotto in `blocco`, `uid × 2` in `indice`. `corpi_vicini` e `corpo` danno prima lo strato 0, nell'ordine di oggi, poi i lotti per
>    lotto e `uid`.
> 4. **Le lapidi**: un lotto nasconde un corpo dello strato 0 o di un altro lotto. Nascosto vuol dire nascosto per tutti: disegno, bombe, foto, fascicolo.
> 5. **La presenza** per gradino: una funzione pura di oggetto, gradino, giorno e seme, calcolata al decollo e ferma per tutto il volo. Una serie di numeri sua, che
>    non consuma quelle esistenti.
> 6. **Le prove che oggi mancano** (`engine/test/prove_lotti_NNN.cpp`):
>    - a regola spenta, `corpi_vicini` in 50 punti dà gli stessi corpi con gli stessi id di prima;
>    - a regola accesa, gli id dello strato 0 sono gli stessi;
>    - un salvataggio con righe `M|` della versione di partenza ridà gli stessi danni sugli stessi corpi, con e senza lotti;
>    - un oggetto di lotto colpito è danneggiato, salvato, ricaricato e ancora danneggiato nella sortita dopo;
>    - un nastro con danni riportati si rigioca fedele: **registralo e aggiungilo ai nastri di riferimento**, dove oggi non ce n'è nessuno;
>    - una lapide vale per tutti i punti del passo 0 a);
>    - aggiungere un lotto dopo non cambia gli id del primo;
>    - la presenza è la stessa nel volo e nel replay, ai quattro gradini.
> 7. **Il lotto campione**: deposito di Eichhof (50,8556; 9,7233), al più 12 oggetti: HEMTT, M939, due tende, una rete. Modelli che ci sono, disposizione
>    STIMA, fonti dossier 08 §4.5 e 12 §4.3. Controlla prima che cosa c'è già (camion, jeep, banchina, pompe), per non sovrapporre nulla.
> 8. **Lo strumento** `tools/mondo/lotti.py`: controlla un lotto (doppioni con lo strato 0 entro l'ingombro, pendenza, strade, limiti di `docs/16` §5.3, fonti presenti)
>    e **non scrive** in `data/`.
> 9. **Misure**: quadro e passo a regola accesa e spenta sopra Eichhof, Fulda, Erfurt e Francoforte; memoria; prima scena. Macchina libera, e scrivi il carico.
> 10. **Versione e documenti:** `engine/CMakeLists.txt`; manuale nei tre volumi (volume 1: il mondo cambia con la tensione; volume 2: formato dei lotti, identità, natura dei
>     numeri; volume 3: Eichhof); appendice A solo se cambia un tasto; README del motore, di `tools/mondo` e della radice, con almeno un'immagine nuova.
>
> **Non fare:** altri lotti; rigenerare `mondo.bin`; lanciare `tools/modelli/costruisci.py`, `corpi.py`, `genera.py` o `tools/luoghi/costruisci.py`; modificare modelli
> esistenti; oggetti da 25 m in su; oggetti che si muovono, emettono o sparano; cambiare il formato del nastro; modifiche a `docs/07` §7 e a `docs/09`.
>
> **Filtro di sicurezza:** se ferma una risposta, quel pezzo si ferma e lo riferisci, senza riformularlo.
>
> **Consegna:** `nodo_NNN_consegna.md` con le risposte al passo 0, i file toccati, l'impronta a regola accesa e spenta, le misure, le scelte da guardare e che cosa non è
> provato; istantanee di Eichhof in guerra fredda e in crisi; il nastro coi danni riportati e un nastro del pilota di prova, registrati dopo l'ultimo ritocco ai dati.
> Niente commit, tag o push.

**Fine del nodo:** nastri e salvataggi vecchi identici; Eichhof mostra i suoi mezzi in guerra fredda e quasi nessuno in guerra; un mezzo distrutto resta distrutto
nella sortita dopo.

> **Fatto col nodo 122, versione 1.16.0 (31/12/2026).** Il testo eseguito è in `docs/07` §6 e in più punti supera questo: Eichhof ha qualche mezzo in guerra
> fredda, **si riempie in crisi** e si svuota in guerra, come dice il §4.2. Le autobotti sono M49, per scelta dell'utente dello stesso giorno: il modello dell'HEMTT non ha la cisterna.

## 9. Decisioni per l'utente

| # | Domanda | Raccomandazione | Alternativa |
|---|---|---|---|
| 1 | **Il mondo di oggi resta congelato e si aggiunge a lotti?** Le città non diventano più fitte in questa tappa. **DECISO dall'utente il 31/12/2026: sì** | **Sì** (strada B). I nastri restano fedeli; la densità delle città si riprende dopo, da sola | rigenerare tutto subito: più lungo, prima va riparato `genera.py` |
| 2 | **Da quale zona si comincia?** | **Fulda, Rhön e Hersfeld**: sei missioni hanno lì il bersaglio | Sosna e Ohrdruf: si vedono in ogni sortita, ma serve prima il nodo dei pezzi del Patto |
| 3 | **I lotti prima o dopo la tela a 960 × 540?** | **Dopo.** Fondamenta e strumenti (A, B) possono andare prima | lotti subito, e qualità e costi da rivedere poi |
| 4 | **Un reparto noto solo per città si mette?** Vale per le caserme di Fulda, Hersfeld e Kissingen | **No**, come oggi: prima una ricerca delle posizioni, e se non si trovano restano fuori | metterlo in un posto plausibile, dichiarato STIMA nel manuale |

## 10. Che cosa non è verificato

- **Costi**: nessuna misura nuova; la macchina era impegnata e non si poteva compilare. Le cifre del §5.2 sono STIME.
- **Quante delle 407 voci** passino i filtri di anno, doppione e posto (§3.2). I doppioni sono dedotti da nomi e posizioni, non guardati in 3D.
- **La qualità dei modelli** a 960 × 540: nessuno è stato guardato.
- **Fonti**: nessuna ricerca in rete. Posti e reparti vengono dai dossier, coi loro gradi; le quantità nei lotti sono STIME.
- **`genera.py` per intero**: provata la parte militare su una copia; non strade, celle e città, che vogliono i dati grezzi fuori da git.
- **I pezzi degli scenari** (`nato.cpp`): letti disegno e ФКП; non seguito se un colpo o una bomba li tratti diversamente quando hanno un modello.
- **La ricerca delle righe `M|`** nei nastri è stata fatta sui byte, senza il lettore del gioco.
- **`docs/14`** non era ancora in un commit: l'ordine rispetto alla tela è una proposta. **`docs/15`** è stato letto dal suo ramo.
- **La 1.5.1**, unita a `main` durante questo lavoro, non è in questo ramo: i fatti vengono dalla 1.5.0.
