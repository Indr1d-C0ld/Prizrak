# Volume 2 — Riferimento tecnico: indice

Ogni capitolo segue lo schema di `SCHEMA_AUTORI.md`: cosa simula, formule, parametri con fonte e confidenza, scelte e
STIME, limiti noti, casi di prova.

| Cap. | Titolo | Fonti | Stato |
|---|---|---|---|
| A1 | [Il motore: passo fisso, determinismo, interpolazione](A1_motore.md) | visione §15, dossier 09 §1, tavola 10 | scritto, 0.72.6; le tabelle del nastro e delle regole alla 0.79.0 Alla 0.80.0 la regola `radar_080`. Alla 0.80.1 la regola `correzioni_0801`; alla 0.81.0 la regola `aria_aria_081`; alla 0.82.0 la regola `nato_082`; alla 0.83.0 la regola `contromisure_083`; alla 0.84.0 la regola `patto_084` (§A1.3.8), senza bit nuovi sul nastro.; alla 0.85.0 le regole `conflitto_085` e `caccia_0850` e il formato `PRZRPLY9` Alla 0.86.0 la regola `voto_086`; alla 0.87.0 la regola `compiti_087`, senza bit nuovi |
| A2 | [Unità, coordinate, tempo, astronomia](A2_unita_coordinate_tempo.md) | dossier 07 §8, 08 §5 | scritto, 0.72.6 |
| B1 | [Dinamica di volo a 6 gradi di libertà](B1_dinamica_volo.md) | dossier 09 | scritto, 0.72.6 |
| B2 | [Motori, carburante, baricentro](B2_motori_carburante.md) | dossier 09 §4–5 | scritto, 0.72.6 |
| B3 | [Comandi di volo e autopilota](B3_comandi_autopilota.md) | dossier 09 §3 | scritto, 0.72.6 |
| C1 | [Equazione radar e probabilità di scoperta](C1_equazione_radar.md) | dossier 06 §1 | scritto, 0.72.6 Dalla 0.80.0 il radar di bordo del Prizrak (§C1.3.11). Dalla 0.81.0 la scansione stabilizzata sull'orizzonte (§C1.3.11). |
| C2 | [Propagazione, terreno, clutter, Doppler](C2_propagazione_clutter.md) | dossier 06 §2–3 | scritto, 0.72.6 |
| C3 | [RCS e firme](C3_rcs_firme.md) | dossier 01 §7.9, 06 §4 | scritto, 0.72.6; dalla 0.81.0 la configurazione `porta_laterale` (§D3.4) |
| C4 | [Firma IR, scoperta visiva, scie](C4_ir_visiva_scie.md) | dossier 06 §5, 07 §3–4, 33 §3, 02 §2 | scritto, 0.72.6; dalla 0.78.0 la firma infrarossa degli aerei, l'IRST e il casco (§C4.3.9, §C4.4.4) |
| C5 | [Guerra elettronica](C5_guerra_elettronica.md) | dossier 06 §6, 02 §4 | scritto, 0.72.6; il localizzatore della 0.77 è in D1; dalla 0.78.0 l'interrogazione IFF che emette (§C5.3.6) Dalla 0.80.0 l'emissione del radar aria-aria, gli avvisatori degli aerei, il PERICOLO dell'IFF (§C5.3.6). |
| C6 | [Sensori elettro-ottici e laser](C6_elettroottici_laser.md) | dossier 02 §1, concept della torretta | scritto, 0.72.6 |
| C7 | [Navigazione](C7_navigazione.md) | dossier 02 §6 | scritto, 0.72.6; dalla 0.78.1 la marca della guida d'atterraggio sull'HUD (§C7.3) |
| D1 | [Balistica: tutto ciò che cade o si spara](D1_balistica.md) | dossier 29, 31 §7.3, 17, 33 | scritto alla 0.73.0, aggiornato alla 0.79.0: balistica comune, indice col vento misurato, guidate aria-superficie, localizzatore, cannone GSh-301 e i suoi proietti (§D1.3.9); dalla 0.81.0 la guida `ir` col riferimento e i missili aria-aria tarati (capitolo D3) |
| D2 | [Spolette, impatto e penetrazione](D2_spolette_impatto.md) | dossier 16 §2.9, 29 §6–§8, 31 §7.4 | scritto alla 0.73.0, riletto alla 0.77.0 |
| D3 | [Aria-aria: missili, cercatori, zone di lancio](D3_aria_aria.md) | dossier 29 §4, §13, 33 §3.3–§3.6, 17 §1.2, 06 §5 | scritto alla 0.81.0: R-27R, R-73, R-60M, il trapezio (finzione dichiarata) e l'eiettore, il cercatore infrarosso, l'illuminazione, le zone misurate col missile del gioco, l'esito sull'aereo, le portate misurate contro le tabelle |
| D4 | [Contromisure](D4_contromisure.md) | dossier 31 §6, 06 §6, 02 §4 e §7, 16 §2.5–§2.6 | scritto alla 0.83.0: bengala e chaff nel mondo, il cercatore sul baricentro e le tre classi, la nube nella cella dei radar, il disturbatore e chi punta il disturbo, l'avvisatore di lancio, chi le vede, la tabella di che cosa funziona contro che cosa; la velocità minima di guida e il soffio con la durata |
| E1 | [Danni: testate, schegge, componenti, fuoco](E1_danni.md) | dossier 16, 27, 29 §5.6, 31 | scritto, 0.74.0 |
| E2 | [Meteo e termico](E2_meteo.md) | dossier 07 | scritto, 0.72.6 |
| E3 | [Terreno e dati geografici](E3_terreno.md) | dossier 08, `docs/01_tavole_di_prova.md` | scritto, 0.72.6 |
| E4 | [Difesa aerea NATO e IA](E4_difesa_aerea.md) | dossier 04, 05, 13, 26, 30, 32 | scritto, 0.72.6; alla 0.82.0 il §E4.9: lo schema d'ingaggio (PROPOSTA DI GIOCO dichiarata), i reparti nuovi e i loro sensi, le armi NATO misurate contro il dossier 30, i caccia armati, gli esiti sul Prizrak, B9, B10, D37; alla 0.84.0 il §E4.10, le difese del Patto: la catena com'è nel codice (PROPOSTA DI GIOCO dichiarata), l'IFF per sistema, il piano della sortita, i reparti del 1986 e i loro sensi, le armi misurate contro il dossier 32, i caccia con l'ordine di fuoco, le stesse difese contro la NATO, esiti e debriefing, limiti e casi di prova; note nei §E4.2 e §E4.3.8; alla 0.84.1 il §E4.11: i segnali d'intercettazione (i gesti, il visto e capito, la sequenza per le due parti, tutte le STIME dichiarate); alla 0.84.2 il §E4.11.10: ciò che mancava (il dondolio severo, le luci, la radio, la serie 1 del Prizrak, la notte, la velocità minima), e alla 0.84.3 la radio di soccorso sul pannello (regola `radio_0843`); alla 0.85.0 il livello dato dal gradino di conflitto e «una pratica, una coppia» (§E4.9.4, regola `caccia_0850`) |
| E5 | [Missioni, seme, codici, pacchetti](E5_missioni.md) | visione §10.8 | scritto, 0.72.6; alla 0.85.0 il §E5.3.10: il gradino di conflitto; alla 0.86.0 il §E5.3.11: il voto e le regole nostre per gradino; alla 0.87.0 il §E5.3.12: i compiti senza bombe (il formato `[compiti]`, le fini e le misure nuove, la tabella delle distanze di scoperta, le frasi della stazione, l'autodifesa D67) |
| E6 | [Replay e statistiche](E6_replay.md) | visione §10.4 | scritto, 0.72.6 |
| G | [Grafica e audio d'epoca](G_grafica_audio.md) | dossier 10, guida di stile | scritto, 0.72.6; dalla 0.78.1 il vetro combinatore dell'HUD (§G.3); dalla 0.80.1 le zone fisse dell'HUD |


