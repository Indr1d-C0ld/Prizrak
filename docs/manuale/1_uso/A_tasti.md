# Appendice A — Tasti

*Stato: i comandi nel gioco al nodo 7 del motore (3/11/2026). Sono i predefiniti, uguali a
`data/comandi/comandi.toml`; si cambiano lì (capitolo 3 §3.2 e capitolo 7 §7.4). I tasti si leggono per posizione:
valgono con qualunque disposizione della tastiera e col num lock acceso o spento. I comandi previsti dai concept e non
ancora nel gioco sono nei capitoli 7, 8 e 9.*

## Viste

| Tasto | Vista |
|---|---|
| `F1` | cockpit frontale |
| `F2` | vista alta |
| `F3` | carta a pieno schermo (carta di controllo) |
| `F6` | sensore a pieno schermo |
| `F7` | pannello completo |
| `F8` / `F9` | console sinistra / destra |
| `F5` | vista esterna; di nuovo: inseguimento, di lato, dietro l'arma in volo |
| `F11` | banco di prova della torretta (un tasto di vista torna alla missione) |
| `F10` | uscita nitida a multipli interi o sharp bilinear |
| `F12` | istantanea in `istantanee/` |
| `Esc` | indietro di un livello d'ingrandimento; con niente di ingrandito, esce |

## MFD e ingrandimento

| Tasto | Comando |
|---|---|
| `1` … `5` | i tasti in alto dell'MFD attivo, da sinistra a destra |
| `6` … `0` | i tasti in basso dell'MFD attivo; `0` è PAG o MENU |
| `M` | passa all'altro MFD |
| `G` | ingrandisce l'MFD attivo: 2×, poi pieno schermo |
| mouse, sinistro su un tasto d'MFD | preme il tasto |
| rotella avanti su una zona, o tocco breve del destro | la ingrandisce: 2×, poi pieno schermo dove è previsto |
| rotella indietro | torna indietro di un livello (non esce mai dal programma) |
| mouse, centrale; doppio clic fuori dai tasti | ingrandiscono come la rotella |

Tasti e pagine sono nel capitolo 2, §2.3.1.

## Missione

| Tasto | Comando |
|---|---|
| `Invio` | decollo dal briefing; nuova missione dal debriefing |
| `E` | chiude la missione in volo e va al debriefing |

In missione `R` non riparte (capitolo 12).

I tasti valgono per posizione, come su una tastiera americana. Sulla tastiera italiana la manetta è quindi su `ì` (più) e `'` (meno),
i due tasti a sinistra di Backspace: il `-` e il `+` italiani non fanno niente. `,` e `.` sono al loro posto. Per cambiarli: `data/comandi/comandi.toml`.

## Replay (capitolo 15)

| Tasto | Azione | |
|---|---|---|
| `R` | dal debriefing: rivede il volo. Nel replay: riprende il volo da quell'istante | |
| `F4` | vista divina (solo nel replay) | |
| `Spazio` | pausa; a nastro finito, ricomincia | |
| Frecce a destra e a sinistra | evento dopo, evento prima | |
| Frecce su e giù | velocità: ¼, ½, 1, 2, 4, 8, 16 | |
| `G` | la carta segue il Prizrak o mostra tutta la zona; nel cockpit, la vista del pilota | |
| `M`, clic su un radar | sceglie il radar | |
| Clic sulla linea temporale | porta a quell'istante | |
| `Esc` | torna al debriefing; se il replay è stato aperto da un file, esce | |

## Volo

| Tasto | Comando | Gamepad |
|---|---|---|
| frecce | cloche: ↑ spinge, ↓ tira, ← → rollio | levetta sinistra |
| `,` `.` | pedaliera | grilletti |
| `=` `-` | manetta (sulla tastiera italiana: `ì` e `'`, vedi sotto) | croce su e giù |
| `Tab` | postbruciatore acceso o spento | dorsale destro |
| `H` | autopilota: ritorno all'orizzonte | Back |
| `Q` | autopilota: quota barometrica | Start |
| `R` | ripartire dopo uno schianto o un abbattimento | — |

## Torretta

| Tasto | Comando | Gamepad |
|---|---|---|
| `T` | torretta fuori o dentro (4 s) | — |
| tastierino `8` `2` `4` `6`, diagonali `7` `9` `1` `3` | linea di mira: tocco = passo di 1/16 di campo, tenuto = velocità in rampa | levetta destra |
| tastierino `+` / `−`; `Z` | campo più stretto / più largo; `Z` in ciclo | croce a destra / a sinistra |
| tastierino `0`, Maiuscolo | lento (× 0,25) | dorsale sinistro |
| tastierino `.`, `A` | asservire | Y |
| mouse, sinistro tenuto sull'immagine della torretta | a sfera: la linea di mira va dove va il mouse | — |
| mouse, destro tenuto | a leva: lo scarto dal punto di pressione è la deflessione (un tocco breve ingrandisce) | — |
| tastierino `5`, `/`, `*`; `K` | aggancio, canale, scatto: per ora solo nella diagnostica del banco | A, —, X |

## Armi

| Tasto | Comando | Gamepad |
|---|---|---|
| `B` | baie aperte o chiuse (2,5 s) | pressione della levetta sinistra |
| `L`, tastierino `Invio` | laser acceso o spento | B |
| `Spazio` | sgancio (con le baie chiuse le apre e poi le richiude) | pressione della levetta destra |

Il fascicolo della ricognizione (capitolo 8, concept) è su `F`, perché `B` è delle baie.
