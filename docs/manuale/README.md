# Prizrak: il manuale

Il manuale di Prizrak è un compendio: chi gioca deve trovarci qualunque informazione sulla simulazione, da come si
estrae la torretta alla formula che decide se un radar NATO ti vede. È diviso in tre volumi, in italiano.

| Volume | Cartella | Per chi | Contenuto |
|---|---|---|---|
| **1. Manuale d'uso** | `1_uso/` | chi gioca | il cockpit, il volo, i sensori, le armi, le procedure, capitolo per capitolo come si usano in missione |
| **2. Riferimento tecnico** | `2_riferimento/` | chi vuole capire | ogni modello della simulazione: formule, parametri, fonti, confidenza, limiti |
| **3. Storia e unità** | `3_storia/` | chi vuole sapere | i giochi MicroProse a cui rendiamo omaggio, la stealth e Ufimtsev, l'aviazione del fronte, la difesa aerea NATO, i teatri, ogni unità e arma |

Accanto c'è il glossario delle sigle (`glossario.md`), comune ai tre volumi.

## Regole comuni

- **Sempre aggiornato.** Ogni funzione che entra nel gioco entra anche nel manuale nello stesso lavoro; ogni funzione
  che cambia cambia anche qui. Un capitolo che descrive qualcosa che il gioco non fa ancora lo dice.
- **Stati di una funzione**: *nel gioco*, *in arrivo* (decisa e in lavorazione), *concept* (studiata, non ancora
  decisa nei dettagli). Ogni sezione dice il suo stato; prima del motore quasi tutto è *concept*.
- **Lingua e termini**: italiano, con le sigle spiegate alla prima occorrenza e raccolte nel glossario. Un termine
  nuovo va nel glossario prima di usarlo. I nomi russi in traslitterazione, col cirillico alla prima occorrenza.
- **Fonti**: i dossier di `docs/ricerca/` restano le fonti con la loro confidenza [A], [M], [B]. Il volume 2 ne riporta
  la confidenza; i volumi 1 e 3 citano il dossier quando serve.
- **STIMA**: ogni valore scelto per il gioco dove le fonti tacciono si dice STIMA.
- **Tabelle di dati**: non si copiano a mano. Quando esisterà il motore, uno script le genererà dai file di `data/`
  fra i segni `<!-- generato: NOME -->` e `<!-- fine: NOME -->`.
- **Tasti**: ogni tasto nuovo o cambiato va nell'appendice A del volume 1.
- **Figure**: in `figure/`, condivise fra i volumi: tavole della guida di stile, schermate del gioco, foto storiche
  solo a licenza libera, con i crediti.
- **Omaggio, non copia**: del manuale di F-19 e F-117A si può parlare e si possono citare frasi brevissime; non se ne
  copiano testi, figure o tabelle.

## Stato all'8/11/2026

Volume 1, aggiornato alla versione 0.72.5: scritti i capitoli 1–7, 9–15 e le appendici A e B; il capitolo 8 è il concept della
ricognizione, con quel che di esso è già nel gioco; il 14 raccoglie partita veloce, editor, file di missione e scambio.
Ogni capitolo dice in fondo che cosa non c'è ancora. Volume 2: scritti A1–C7, E2–E6 e G, confrontati col codice della 0.72.6; D1–D4 ed E1 arrivano coi nodi 73–80 del
programma armi. Volume 3: tutti i capitoli scritti. Gli indici dei volumi elencano tutti i capitoli previsti con le loro fonti.
