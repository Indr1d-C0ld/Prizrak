# Capitolo 6 — Radar e guerra elettronica

*Stato: prima versione giocabile (nodo 4 del motore, 3/11/2026). Riferimenti:*
- *dossier 01 §7.9, la firma del Prizrak;*
- *dossier 02 §4.1, l'SPO-15;*
- *dossier 04, i radar NATO;*
- *dossier 06, i modelli fisici;*
- *i dati in `data/radar/`, `data/aerei/prizrak/firma.toml` e `data/sensori/spo15.toml`.*

*Ci sono il radar di scoperta TPS-43E e la batteria I-HAWK della slice di Fulda. Missili, disturbo e radar di bordo
arriveranno più avanti.*

## 6.1 Come vi vede un radar

Il Prizrak non è invisibile: è **piccolo**, e solo da certe direzioni. Un radar vi scopre se l'eco che gli tornate
supera il rumore, e l'eco dipende da quattro cose.

1. **Da dove vi guarda.**
   - Di fronte siete un decimo di metro quadrato o meno.
   - Di fianco tornate un aereo normale.
   - Esattamente al traverso, per un grado o due, le derive e i fianchi fanno un lampo di decine di metri quadrati.
   - Da sotto o da sopra, in virata stretta, mostrate il ventre o il dorso: molto di più.
2. **Con che onda vi guarda.** Le onde lunghe, come quelle del PAR dell'HAWK, «vedono» la forma meno bene e vi trovano
   prima; quelle corte, in banda X come CWAR e HPI, molto meno.
3. **Quanto siete lontani.** L'eco cala con la quarta potenza della distanza: dimezzare la firma accorcia la portata
   solo del 16%.
4. **Cosa avete aperto.** La torretta fuori moltiplica la firma verso il basso. Le baie aperte la moltiplicano di
   molto.

Ogni volta che il fascio vi passa sopra, il radar ha una **probabilità** di scoprirvi, non una certezza. Per aprire una
traccia gli servono più conferme: per esempio 2 passaggi su 3.

## 6.2 Come gli si sfugge

- **Terreno.** Un radar non vede oltre l'orizzonte e dietro le colline. Volare bassi nelle valli è la difesa migliore.
- **Notch Doppler.** I radar ad onda continua e Doppler (CWAR e HPI dell'HAWK) scartano tutto ciò che non si avvicina
  né si allontana. Se volate **di traverso** rispetto a loro, a meno di 15 m/s di velocità radiale, per loro non
  esistete. Il prezzo: di traverso mostrate il fianco ai radar che non usano il Doppler.
- **Aspetto.** Di fronte o perfettamente di fianco: mai a metà strada.
- **Tempo.** La batteria HAWK impiega circa mezzo minuto dalla scoperta al lancio. A 850 km/h in mezzo minuto
  percorrete 7 km: uscire dalla copertura prima dell'aggancio azzera la catena.

## 6.3 La batteria I-HAWK

| Radar | Che cosa fa | La Beryoza lo sente? |
|---|---|---|
| **PAR** | Scoperta a impulsi, onde lunghe (UHF), rotazione in 3 s | **No** |
| **CWAR** | Scoperta a onda continua, banda X, per la bassa quota, ruota insieme al PAR | Sì: lettera **X** |
| **HPI** (due) | Illuminatore: punta un bersaglio e lo illumina finché il missile non arriva | Sì, e accende l'**aggancio** |

**La catena d'ingaggio:**

| Fase | Che cosa succede |
|---|---|
| **Scoperta** | PAR o CWAR aprono una traccia |
| **Valutazione** | circa 15 s: l'ufficiale di batteria assegna il bersaglio |
| **Acquisizione** | un HPI cerca e illumina |
| **Aggancio** | l'HPI vi insegue |
| **Pronta al lancio** | dopo circa 6 s di aggancio |

Se la batteria perde ogni traccia per 10 secondi torna a riposo. In questa versione la batteria non lancia ancora: i
missili arriveranno col prossimo nodo.

## 6.4 Il TPS-43E

Il TPS-43E è il radar di scoperta dell'aviazione americana. È sulla Wasserkuppe, ruota in 10 secondi e lavora in banda
S. Vede lontano, centinaia di chilometri contro un aereo normale. **La Beryoza non lo sente**: che vi abbia visti lo
capite solo da come reagisce il nemico.

## 6.5 L'avvisatore SPO-15 «Beryoza»

Il pannello sta a destra dell'MFD della torretta.

- **Spie d'azimut** attorno alla sagoma dell'aereo: davanti a 10°, 30°, 50° e 90° per lato, più due settori dietro.
  - Si accendono **in verde** a ogni rilevazione. Un radar rotante dà un lampo a ogni giro.
  - **In giallo** indicano la minaccia principale.
  - La precisione è di ±10° davanti, ±20° di lato e ±45° dietro.
- **Spia rossa al centro: aggancio.** Un illuminatore vi sta inseguendo. Lampeggia.
- **Scala di potenza:** 15 spie a passi di 2 dB. Più spie accese vogliono dire più vicino, o più dritti nel suo
  fascio.
- **Lettere dei tipi:** П З X H F C. Per la batteria HAWK si accende la **X**, il radar a onda continua.

L'SPO-15 copre solo da 4,4 a 10 GHz: non sente il PAR dell'HAWK, il TPS-43E, gli AWACS. Non dice nulla neanche dei radar
che non stanno emettendo verso di voi.

## 6.6 La torretta e il suo prezzo

La torretta parte **rientrata**. `T` la fa uscire o rientrare: servono 4 secondi, e in quei secondi conta già come
fuori. Fuori, la vostra firma verso il basso aumenta, e i radar che vi guardano dal basso vi trovano prima. Fatela
uscire tardi e rientrare appena finito.

## 6.7 La carta di controllo (F3)

`F3` sostituisce la vista dal muso con una carta d'epoca vista dall'alto, centrata su di voi (250 m per pixel). Sulla
carta trovate:
- i boschi, l'acqua, i paesi e le curve di livello;
- i radar, col nome; il quadratino diventa rosso quando quel radar ha la vostra traccia;
- per ogni radar, un cerchio tratteggiato con la distanza a cui vi scoprirebbe con probabilità 0,5 nell'aspetto che
  gli mostrate **adesso**, senza contare il terreno. Virate e lo vedete cambiare;
- la vostra scia e una **X** in ogni punto in cui un radar vi ha scoperti.

È una vista di prova: serve a capire come funziona la scoperta. Nel gioco finito diventerà parte del debriefing e del
replay.
