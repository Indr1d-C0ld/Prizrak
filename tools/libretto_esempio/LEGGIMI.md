# I libretti d'esempio

`engine/test/libretti_esempio/libretti/` ha tre libretti del pilota per le prove del quaderno (nodo 120) e per le figure del manuale. **Li hanno volati i piloti di prova del gioco**, non una persona, e i nomi lo dicono: PILOTA DEGLI ATTACCHI (`pilota_prova.hpp`), PILOTA DEI TRATTI (`pilota_tratti.hpp`), PILOTA DI RICOGNIZIONE (`pilota_ricognizione.hpp`).

Nessuna riga è scritta a mano. Ogni riga `S` è quella che il motore ricava da un volo: dai nastri di riferimento rigiocati, e da voli fatti apposta con le regole di serie (`--istantanea-debriefing`, `--intero`, `--cartella-replay`). La data è quella in cui il volo è stato registrato. Le righe `O` le calcola il gioco. Lo stesso volo su due nastri entra una volta.

`crea.cpp` li mette insieme: `crea <dati> <cartella delle righe> <cartella dei nastri> <uscita>`, dove la cartella delle righe ha un file per volo con una riga `#<nastro>|…` e una riga `S|…`. I nastri di riferimento non stanno nel repo.
