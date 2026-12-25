# Appendice B — Sigle sul cockpit

*Stato: scritta alla versione 0.72.5 e aggiornata alla 0.77.0 per le sigle delle armi (stazioni, ПР, ПРГ, cercatori,
codici del laser, localizzatore) e alla 0.78.0 per quelle dei sensori d'aria (IRST, ВОЗД., ВС, ОПТ, ШЛЕМ, Фи0, la lista aria); le sigle nuove o cambiate dopo, fino
alla 0.92.0, sono nelle tabelle e nei paragrafi in fondo. Vengono dalle scritte che il motore disegna: pannelli (`engine/grafica/src/cockpit.cpp`),
tasti e pagine degli MFD (`engine/app/volo_mfd.cpp`), HUD (`volo_hud.cpp`), SPO-15 e indicatore di firma
(`volo_prova.cpp`), radar meteo (`volo_radar_meteo.cpp`). Che cosa fa ogni tasto, pagina per pagina, è nell'appendice A;
qui c'è che cosa vuol dire una scritta, e dove cercarla nel manuale. Le parole intere (CARBURANTE, LUCI, RADIO) non ci
sono, salvo quando dicono più di quel che sembra.*

Sigle nostre, in italiano, al posto di quelle cirilliche: la scelta è del capitolo 2. Le sigle sovietiche rimaste
(KPP, GOTOV, IZL, KONTUR, ZEMLIA, SNOS, EKRAN) sono le scritte dei pannelli veri o del radar Groza, traslitterate. Dalla 0.76 il
sistema d'arma scrive alcune sigle in cirillico (ПР, ОТВ, ВПУ, МГН, ЗАМ, ВЗР, НЕВ, ПРГ): le altre sono nel glossario e nel capitolo 9.

## Dove

| Sigla | Dove si legge |
|---|---|
| **pann.** | un pannello del cockpit: `F7` il pannello completo, `F8` la console sinistra, `F9` la console destra |
| **MFD** | un tasto o una scritta di una pagina dell'MFD sinistro o destro (capitolo 2, §2.3.1) |
| **HUD** | sul vetro davanti (capitolo 3, §3.5) |
| **SPO** | l'avvisatore SPO-15 e l'indicatore di firma (capitolo 6, §6.5) |

## Le sigle

| Sigla | Che cosa vuol dire | Dove | Capitolo |
|---|---|---|---|
| **×1 … ×16**, **×8** | Il campo della torretta, ingrandimento | MFD TV | 7 |
| **+**, **−** | Più e meno: zoom delle carte, il valore del campo scelto | MFD | 2, 4 |
| **ACC** | Acceso: le leve dei motori e della pompa d'accensione (POMPA), le luci di formazione. Fino alla 0.83.0 la pompa aveva ACC. col punto | pann. `F8` | 3 |
| **ACCENS.** | La spia del motore che prova ad accendersi | pann. `F8` | 3 |
| **AER**, **AER.** | Aerofreno | MFD CONF, pann. `F8` | 3 |
| **AGG** | Aggancio: sullo SPO-15 un illuminatore vi insegue; sulle pagine della torretta l'aggancio su un'area o un punto; sulla pagina ARMA, con una Kh-29T o una KAB-500Kr, **AGG. ARMA**: il punto della torretta al cercatore dell'arma (dalla 0.77) | SPO, MFD | 6, 7, 9 |
| **ALI** | Il serbatoio delle ali | pann. `F7` | 2 |
| **ALT** | Sullo SPO-15, un emettitore di altro tipo | SPO | 6 |
| **ANN** | Annulla il bersaglio scelto | MFD BERS | 7 |
| **ANT**, **ORA** | Antiorario e orario: il verso del cerchio | MFD SAU | 3 |
| **AP** | Autopilota: la spia accesa col SAU inserito, e il pulsante che lo scollega | SPO, pann. | 3 |
| **APP**, **LAN** | Sulla pagina AVI: gli apparati o le lancette (Pitot, statica, giroscopio, accelerometro, bussola) | MFD STAT | 3 |
| **APR**, **CHI** | Aperto e chiuso: baie e sportello. Fino alla 0.83.0 lo sportello aveva APE | pann. `F1`, `F7` | 9 |
| **ARK** | Il radiogoniometro automatico sui radiofari | MFD NAV | 4 |
| **ARM.**, **INSER.** | L'armamento inserito | pann. `F1`, `F7` | 9 |
| **ARR**, **MIN**, **MAX**, **PC** | Le posizioni della manetta: arresto, minimo, massimo, postbruciatore | pann. `F8` | 3 |
| **ASC**, **TRASM**, **GUARDIA** | Dalla 0.84.3, le posizioni della leva SOCCORSO: ascolto del 121,5, e ascolto e trasmissione (la terza è SPE, spento). GUARDIA, sotto la leva, è l'ascolto di guardia sulla frequenza d'emergenza. Fino alla 0.84.2 sotto la leva c'era ASCOLTO. Dalla 1.11.0 sono scritte per intero | pann. `F8` | 2, 12 |
| **ASSERV**, **SERV**, **VAI** | Asservimento: la torretta va dove dice la lista | MFD TV, BERS | 7 |
| **ATT** | Sull'HUD, il modo d'attacco; sul selettore del calcolatore, come NAV (§2.9); sul disturbo, l'attesa: si scalda e non emette (capitolo 10, §10.12) | HUD, pann. `F9` | 3, 4 |
| **AUT** | Automatico: baie, sportello, sequenza dei serbatoi, registratore | pann. | 2, 9 |
| **AUTO** | Il laser che si accende da solo a T−12 s | MFD LASER | 7 |
| **AVI** | La pagina degli apparati dell'avionica | MFD STAT | 3 |
| **B1**, **B2**, **L**, **L1**, **L2**, **CAN** | Le stazioni: le baie principali 1 e 2, le due laterali (L, cioè L1 e L2 insieme) e il cannone. Dalla 0.76 il selettore sceglie l'arma; i missili delle laterali si lanciano dalla 0.81 (§9.17), il cannone spara dalla 0.79 | pann. `F7`, MFD ARMA | 9 |
| **BAIA** | Apre o chiude le baie | MFD ARMA | 9 |
| **BARIC.** | La spia del baricentro: accesa, il carburante lo tiene dove deve stare | pann. `F1`, `F7`, `F8` | 2 |
| **BATT.** | La batteria | pann. `F9` | 2 |
| **POMPE**, **GEN**, **BATT.** (spie) | Dalla 1.8.0, sul quadro MOTORI, verdi quando va tutto bene: le quattro pompe accese, i due generatori e la batteria inseriti. Gli interruttori sono in `F8` e `F9` | `F1`, MOTORI | 2 (§2.3.0) |
| **BC**, **NC** | Bianco-caldo e nero-caldo: la polarità del termico | MFD TV | 7 |
| **BER**, **BERS** | La lista dei bersagli | MFD | 7 |
| **BL** | Bassa luminosità, il canale della torretta per la notte | MFD TV, pann. | 7, 11 |
| **BLOC**, **VIA** | Bloccato, strappato: flap e aerofreno | MFD CONF | 3 |
| **BUS** | La sbarra elettrica: chi la alimenta | MFD AVI | 3 |
| **C+**, **C-** | Cambiano il codice del laser, da K1 a K5 (dalla 0.77) | MFD LASER | 7, 9 |
| **CERC** | Il cercatore dell'arma TV: `CERC ...` mentre aggancia, `CERC AGG` agganciato, `CERC` col motivo se non vede; sulla pagina ARMA `CERC SPENTO`, `CERCA`, `AGGANCIA`, `AGGANCIATO` | HUD, MFD ARMA | 9 |
| **CAC**, **LUN**, **MED**, **COR**, **SCO** | Sullo SPO-15 il tipo dell'emettitore: caccia, missili a lunga, media e corta portata, scoperta; dalla 0.104.1 dalla cartuccia del teatro | SPO | 6 |
| **CALC** | Il calcolatore di navigazione | MFD AVI | 3, 4 |
| **CAM** | Il campo da cambiare sulla pagina radio | MFD NAV | 4 |
| **CAR**, **CARR.**, **CARR. EM.** | Carrello, carrello d'emergenza | MFD CONF, pann. | 3 |
| **CABRATA AUTOM.** | Cabrata automatica del Relyef (fino alla 0.80.0 «CABRATA AUTOMATICA») | HUD | 3 |
| **CANN** | Il cannone come arma della stazione, coi colpi: «CANN 150» e quattro barrette, i colpi in quarti | HUD | 3, §3.5; 9 |
| **CART** | La carta sull'MFD sinistro | MFD | 2, 4 |
| **CEL** | Sulla pagina AVI, torna alla cellula | MFD STAT | 3 |
| **CEN**, **SPO** | Sulle carte: centra o sposta | MFD CART, PIAN | 4 |
| **CIR**, **IPP** | Il SAU in cerchio o in ippodromo | MFD SAU | 3, 4 |
| **CONF** | La pagina della configurazione: flap, carrello, aerofreno | MFD | 3 |
| **CARR.**, **FLAP**, **FRENO** (spie) | Dalla 1.8.0, sul quadro ARMI E SAU: il carrello, una luce per gamba; i flap fuori; l'aerofreno aperto. Si leggono e basta | `F1`, ARMI E SAU | 2 (§2.3.0), 3 |
| **CORR** | Apre la pagina NAV | pann. `F9` | 4 |
| **CW** | Sullo SPO-15, un radar a onda continua | SPO | 6 |
| **D** | La distanza in km: dall'obiettivo nel riquadro dell'HUD; dal punto del cercatore, o dal radar agganciato, contro i limiti di lancio (`D 4.8 / 3-12 KM`, `D 30 / MAX 70 KM`) | HUD, MFD ARMA, TV | 3, 9 |
| **DES** | Designa: il laser acceso | MFD LASER | 7 |
| **DIR** | Diretto al punto scelto | MFD PIAN | 4 |
| **DOPP** | Il Doppler | MFD AVI | 4 |
| **EKRAN** | La striscia dei guasti sulla palpebra | pann. | 2, 3 |
| **ELE**, **SAG** | La pagina STAT come elenco o come sagoma | MFD STAT | 3 |
| **EM.** | Emergenza | pann. | 3 |
| **EMISSIONE** | La spia del radar meteo che emette | pann. `F9` | 2, 5 |
| **EST1**, **EST2** | Gli estintori | MFD STAT | 3 |
| **FERMO PC** | Il fermo del postbruciatore | pann. `F8` | 3 |
| **FIL**, **SET**, **SEL**, **AGG**, **FIN**, **AZ-**, **AZ+**, **EL+**, **EL-** | Sulla pagina ВОЗД.: il filtro della lista aria, la finestra dell'IRST, la traccia dopo, l'aggancio, lo spostamento della finestra | MFD ВОЗД. | 9 |
| **FIL** | Il filtro della lista: tutti, siti, basi, radar, SAM, colonne, segnati | MFD BERS | 7 |
| **FIX** | Dice al calcolatore dove siete | MFD NAV, pann. `F9` | 4 |
| **FL+**, **FL-** | Flap giù, flap su | MFD CONF | 3 |
| **FOR**, **DEB**, **SPE** | Luci forti, deboli, spente | pann. `F8` | 2 |
| **FORMAZ.**, **NAVIG.** | Luci di formazione e di navigazione | pann. `F8` | 2 |
| **FOT** | La foto del bersaglio scelto | MFD BERS | 7 |
| **FREDDO**, **CALDO** | L'aria sul vetro: i due estremi della manopola TEMPERATURA. Fino alla 0.83.0 FRED e CALD | pann. `F9` | 3 |
| **GEN 1**, **GEN 2**, **GEN1**, **GEN2** | I generatori | pann. `F9`, MFD AVI | 2 |
| **GON** | Il goniometro VHF: `OFF`, `RIL` solo la direzione, `COR` anche la cornice sull'HUD | MFD NAV | 4, 12 |
| **GOTOV** | Il radar meteo pronto, che non emette | MFD MET | 2 |
| **H M**, **RV M** | Quota barometrica e quota radar, in metri | pann. | 3 |
| **IDR1**, **IDR2**, **IDRAUL.** | Gli impianti idraulici | MFD STAT, pann. | 3 |
| **INCL**, **VEL IMP** | Sulla pagina SAU, inclinazione; col SUO, la velocità impostata | MFD SAU | 3 |
| **INS** | L'inerziale (pagina AVI); l'inseguimento della torretta (pagina TV) | MFD | 4, 7 |
| **INT** | L'interruttore dell'apparato scelto | MFD AVI | 3 |
| **IR** | Il canale termico, e il suo raffreddamento | MFD TV, LASER | 7 |
| **I**, **З**, **И** | Sulla lista aria, da dove viene una traccia: dall'IRST, da terra, da tutti e due | MFD ВОЗД. | 9 |
| **IFF n/m**, **EM** | Le interrogazioni IFF fatte e le risposte avute; EM mentre l'interrogazione emette | MFD ВОЗД. | 9 |
| **IRST** | Il cercatore a infrarossi degli aerei, dalla 0.78: la leva che lo accende; sull'HUD e sulla pagina ВОЗД. il suo stato: **SP** spento, **CER** cerca, **LARGA**, **MEDIA**, **STRETTA** la finestra, **...** sta agganciando, **AGG** agganciato, **MEM** in memoria coi secondi che restano | pann. `F9`, HUD, MFD ВОЗД. | 9 |
| **ISOL** | Isola i serbatoi che perdono | MFD STAT | 3 |
| **IZL** | Il radar meteo emette (излучение) | MFD MET | 2 |
| **K1 … K5** | I codici del laser e delle armi a guida laser; di serie K2. Un'arma vede la macchia solo col suo codice | MFD LASER, ARMA, carico | 9 |
| **KONTUR**, **ZEMLIA**, **SNOS**, **METEO**, **RID** | I modi del radar meteo: contorno, suolo, deriva, meteo, potenza ridotta | MFD MET | 2, 11 |
| **KPP** | L'indicatore d'assetto e di comando (командно-пилотажный прибор) | pann. | 3 |
| **LAS** | Il laser: spia accesa e tasto | SPO, MFD TV | 7 |
| **LOC**, **LOCALIZZ.** | Il localizzatore che designa la Kh-58: sull'HUD `LOC SPENTO`, `LOC A`, `LOC A+C`; sul pannello il selettore | HUD, MFD ARMA, pann. | 9 |
| **LUN**, **RAG**, **VER**, **QUO** | La regola del cerchio: lunghezza, raggio, verso, quota | MFD SAU | 3 |
| **L+**, **L-**, **R+**, **R-**, **Q+**, **Q-** | Lunghezza, raggio, quota più e meno | MFD SAU | 3 |
| **MENU** | La pagina dopo, sull'MFD sinistro | MFD | 2 |
| **MET** | La pagina del radar meteo | MFD | 2 |
| **MFDS**, **MFDD** | MFD sinistro e destro | MFD AVI | 3 |
| **MIN** | Le portate delle minacce sulla carta | MFD CART | 4 |
| **MOD**, **SCA**, **T+**, **T-**, **SET** | Modo, scala, tilt, settore del radar meteo | MFD MET | 2 |
| **MOR**, **DUR** | Il SUO in regolazione morbida o dura | MFD SAU, HUD | 3 |
| **MOT 1**, **MOT 2**, **MOT1**, **MOT2** | I motori | pann. `F8`, MFD STAT | 3 |
| **NAV**, **ATT**, **RIT** | Il modo del calcolatore: al prossimo punto, come NAV, alla base | pann. `F9` | 4 |
| **NAV**, **RAD** | Sulla pagina NAV: navigazione o radio | MFD NAV | 4 |
| **O2 ×10 BAR** | La pressione dell'ossigeno | pann. `F9` | 3 |
| **OLIO** | Dalla 1.8.0, quanto olio resta ai due motori; nel rosso i cuscinetti scaldano | `F1`, MOTORI | 2 (§2.3.0), 3 |
| **ORIZZ.**, **QUOTA**, **ROTTA**, **SUOLO** | Dalla 1.8.0, i tasti del SAU sul quadro ARMI E SAU: ritorno all'orizzonte, quota, rotta, inseguimento del terreno | `F1`, ARMI E SAU | 2 (§2.3.0), 3 |
| **OK**, **NO** | Sulla pagina LASER: il codice dell'arma è, o non è, quello del laser. Sulla pagina ARMA, `NO` accanto alla banda: la testa della Kh-58 non la copre | MFD LASER, ARMA | 7, 9 |
| **OVE**, **EST**, **NOR**, **SUD**, **FIN** | Spostando la carta: un quarto a ovest, est, nord, sud; FIN la lascia dov'è | MFD CART, PIAN | 4 |
| **P1 … P4** | Le pompe dei serbatoi T0–T3 | pann. `F8` | 2 |
| **PAG** | La pagina dopo | MFD | 2 |
| **PARAC.** | Il paracadute freno | pann. `F7` | 3 |
| **PIAN** | La carta del tragitto, coi tempi | MFD | 4 |
| **POT.RID** | La potenza ridotta del radar meteo | pann. `F9`, MFD MET | 2 |
| **PAN**, **OBL**, **DES**, **SIN**, **IR**, **ELI**, **FIN**, **AUTO** | Dalla 1.2.0, i tasti della pagina RIC: panoramica, obliqua, il suo lato (destra, sinistra), IR a righe, ELINT, finestrelle, l'automatico sopra i punti B | MFD RIC | 8 (§8.3) |
| **PPR**, **PPI** | Le cartucce rimaste: chaff e bengala | pann. `F8` | 2 |
| **PROSS** | Dalla 1.2.0, sulla pagina RIC: il prossimo punto B del piano e la sua distanza | MFD RIC | 8 (§8.3) |
| **FASC**, **FAS** | Dalla 1.3.0, la pagina del fascicolo del bersaglio sull'MFD sinistro (CART di nuovo); sul tasto in alto FAS. Da non confondere con la pagina FASCICOLO del debriefing (i giorni dopo) | MFD sinistro | 8 (§8.4) |
| **PAG**, **SAT**, **AGE**, **ROT**, **SCA**, **SPO** | Dalla 1.3.0, i tasti della pagina FASC: la sottopagina dopo, il satellite o lo schizzo d'agente, ruota, scala, sposta | MFD FASC | 8 (§8.4) |
| **SPU**, **DIC**, **AZZ** | Dalla 1.3.0, sulla sottopagina CRITERI: spunta il criterio, dichiara l'identificazione, azzera le spunte | MFD FASC | 8 (§8.5) |
| **RILEVATO** | Dalla 1.3.0, con l'assistenza «nome automatico» spenta: un oggetto agganciato di cui la fisica non lascia leggere la classe | torretta, HUD | 7, 8 (§8.5) |
| **ID** | Dalla 1.3.0, la sesta linguetta della pagina FOTO del debriefing: le dichiarazioni e la verità | debriefing | 12 |
| **PR**, **PR+**, **PR-** | Il punto di rotta; il prossimo e il precedente | pann. `F9` | 4 |
| **PREC**, **SUCC** | L'apparato prima e dopo | MFD AVI | 3 |
| **PRMG** | Il sistema d'atterraggio strumentale | HUD | 3 |
| **PROGR.** | Il programma delle contromisure: quante salve e ogni quanto | pann. `F8` | 2, 10 |
| **PUSK** | (ПУСК, «lancio») La spia dell'avvisatore di lancio: la fiamma d'un missile dietro di voi | pann. `F9` | 10 |
| **PT** | Il punto, nell'elenco degli orari | MFD PIAN | 4 |
| **RAD** | Sullo SPO-15 la spia del radar che emette; sulla pagina NAV, la radio | SPO, MFD | 2, 4 |
| **RALT** | Il radioaltimetro | MFD AVI | 3 |
| **RCS** | La pagina della firma | MFD | 5 |
| **RCS X2,5** | Dalla 1.2.0, sulla pagina RIC, in negativo: le finestrelle del Rakurs sono aperte, la firma da sotto è salita di 2,5 volte | MFD RIC | 8 (§8.3) |
| **RIC** | Dalla 1.2.0, la pagina del contenitore «Rakurs», dopo STAT, solo col Rakurs nel carico | MFD | 8 (§8.3) |
| **RIPR**, **ATTESA**, **PRONTO**, **FINITO** | Dalla 1.2.0, sulla pagina RIC, lo stato d'un sensore del Rakurs: in ripresa; scelto, aspetta le finestrelle; pronto; carica finita | MFD RIC | 8 (§8.3) |
| **REG**, **REG.**, **SEGN**, **RIAV** | Il registratore e la sua pagina, il segno, il riavvolgimento (spento) | MFD, pann. `F9` | 2, 7 |
| **RELY** | Il Relyef, il radar che segue il terreno | MFD AVI | 3 |
| **RMET** | Il radar meteo | MFD AVI | 3 |
| **ROT** | Il SAU in rotta | MFD SAU | 4 |
| **ROSSA** | La luce rossa della carta | pann. `F8` | 2 |
| **RSBN** | La radionavigazione a corto raggio | MFD NAV, AVI | 4 |
| **SAL** | Salva (spento) | MFD ARMA | 9 |
| **SAU**, **SUO** | L'autopilota; il suo modo che segue il suolo | MFD | 3 |
| **SPE**, **1**, **2**, **1+2** | Le posizioni del selettore LOCALIZZ.: spento, la prima sottobanda montata, la seconda, tutte e due. Fino alla 0.83.0 SP | pann. | 9 |
| **SEG** | Segna sulla carta il punto che la torretta guarda | MFD BERS | 7 |
| **SEL**, **TOG** | Scegli e togli un punto | MFD PIAN | 4 |
| **SEQ.** | La sequenza dei serbatoi, AUT o MAN | pann. `F7`, `F8` | 2 |
| **SETTORE**, **LAR**, **STR** | Il settore del radar meteo, largo o stretto | pann. `F9` | 2 |
| **SGANCIO** | La finestra dello sgancio | HUD | 9 |
| **SPORT.** | Lo sportello del cannone | pann. `F7` | 9 |
| **STAT** | Lo stato del mezzo | MFD | 3 |
| **STAZ.** | Il selettore della stazione: B1, B2, L, CAN. Collegato dalla 0.76: sceglie l'arma e il modo dell'HUD | pann. `F7` | 9 |
| **STRU** | La pagina della struttura | MFD CONF | 3 |
| **T0 … T3** | I serbatoi di fusoliera | pann. `F7` | 2 |
| **T GAS ×100** | La temperatura dei gas allo scarico | pann. `F7` | 3 |
| **TEL** | Il telemetro laser (spento) | MFD LASER | 7 |
| **TESTA** | La banda della testa di una Kh-58: A, A', B o C, scelta al carico | MFD ARMA, carico | 9 |
| **TORR** | La torretta | MFD STAT, AVI | 7 |
| **TV** | La pagina e il canale televisivo della torretta | MFD | 7 |
| **UV** | L'ultravioletto che fa brillare le scale | pann. `F8` | 2 |
| **V KM/H**, **VAR** | Velocità indicata e variometro | pann. | 3 |
| **ПР** | (пуск разрешён) Lancio consentito: il consenso dell'arma scelta | HUD, MFD ARMA, TV | 9 |
| **ПАУЗА** | Il sistema di tiro ha sospeso il fuoco del cannone per 2–4 s: canna calda (dalla 0.79) | HUD, MFD ARMA | 9, §9.15.5 |
| **Л, В, Б, С** (accanto a una distanza) | Da dove viene la distanza della mira del cannone: laser (IRST o torretta), quota e beccheggio, base del bersaglio, nessuna (dalla 0.79; Р, il radar, dal nodo 80) | HUD, MFD ARMA | 9, §9.15.6 |
| **CANNA**, **ACQUA**, **DEF.** | L'indice di calore della canna, i litri d'acqua rimasti, la canna deformata (dalla 0.79) | MFD ARMA | 9, §9.15.5 |
| **ATTESA**, **FERMO**, **INCEPP.**, **ESPLOSO** | Lo stato del cannone: i 3 s fra due raffiche, fermo per le mancate accensioni, nastro inceppato, colpo esploso in camera (dalla 0.79) | MFD ARMA | 9, §9.15 |
| **OFZ, OFZT, BR, BT** | Il colpo in camera: esplosivo incendiario, lo stesso tracciante, perforante con carica, perforante tracciante (dalla 0.79) | MFD ARMA | 9, §9.15.4 |
| **ВОЗД.**, **ВОЗ** | (воздух, aria) La pagina della lista aria, sotto il tasto RCS dopo MET; ВОЗ sulla pagina ARMA è il cannone su aria | MFD | 9 |
| **ВС**, **ОПТ**, **ШЛЕМ**, **ФИ0** | I modi di combattimento vicino: scansione verticale, cerchio, casco, solo il cercatore del missile (dalla 0.81, con un R-73 o un R-60M sulla stazione scelta) | HUD | 9 |
| **Л**, **З** | Accanto a una distanza: misurata dal laser (лазер), stimata da terra (земля); sull'HUD in ATT-ZEM Л, В e С sono laser, quota e griglia | HUD, MFD ВОЗД. | 9 |
| **ПРГ** | Il modo dell'HUD con la Kh-58 sulla stazione: i radar sentiti dal localizzatore | HUD | 9 |
| **?**, **N**, **P** | Sulla lista aria, chi è: ignoto, ha risposto al Parol' (nostro), ha un piano di volo noto a terra | MFD ВОЗД. | 9 |
| **CAC**, **GRA**, **ELI**, **ALT**, **---** | Sulla lista aria, la classe riconosciuta: caccia, grandi, elicotteri, altri, nessuna. Il tipo non c'è mai | MFD ВОЗД. | 9 |
| **TR**, **D** | Quante tracce nella lista; sull'HUD in ATT-VOZ la distanza del bersaglio agganciato | MFD ВОЗД., HUD | 9 |
| **РЛС** | Il radar aria-aria (радиолокационная станция), dalla 0.80 | HUD, MFD ВОЗД., RCS | 9, §9.16 |
| **ЯРК** | (яркость) La manopola della luminosità dell'HUD, sull'unità di proiezione (dalla 0.80.1) | cockpit `F1`, `F2` | 2, §2.3 |
| **СЕТ** | (сетка) La levetta della griglia sull'unità dell'HUD (dalla 0.80.1) | cockpit `F1`, `F2` | 2, §2.3; 9, §9.10 |
| **Д/Н** | (день/ночь) Il filtro dell'HUD, giorno o notte (dalla 0.80.1) | cockpit `F1`, `F2` | 2, §2.3 |
| **ФКП** | (фотоконтрольный прибор) Il fotoregistratore: obiettivo e spia sull'HUD (dalla 0.80.1); dalla 1.1.0 fotografa lo schermo della torretta, 700 fotogrammi, `K` e `*`, il tasto ФКП della pagina REG, la pagina FOTO del debriefing | cockpit `F1`, `F2`; pagina REG | 2, §2.3; 8, §8.2.1 |
| **PUL SPE**, **PUL GOT**, **PUL IZL** | Il pulsante del radar: spento, caldo e zitto, in emissione. Fino alla 0.83.0 PUL SP | pannello RADAR | 9, §9.16.1 |
| **ГОТ**, **ИЗЛ** | (готов, излучение) Il radar pronto e zitto; il radar che emette. «ИЗЛ 1/3» con la potenza ridotta, «!» se è a tratti | HUD, MFD ВОЗД. | 9, §9.16.1 |
| **ОБЗ**, **СНП**, **РНП**, **АТК** | I modi del radar: scoperta, inseguimento durante la scansione (dieci tracce), inseguimento continuo di un bersaglio, attacco | HUD, MFD ВОЗД. | 9, §9.16.2 |
| **ПАМ** | (память) L'agganciato del radar è in memoria: i secondi che restano | MFD ВОЗД. | 9, §9.16.3 |
| **Р** | Sulla lista aria, una traccia del radar; sull'HUD dopo la distanza, e nella mira del cannone, la distanza viene dal radar | MFD ВОЗД., HUD | 9, §9.16.3, §9.16.5 |
| **MEN**, **MOD**, **SEC**, **BAR**, **PAS** | Sulla pagina ВОЗД.: il menu (lista, finestra, radar); modo, settore, barre e passaggio fra i sensori | MFD ВОЗД. | 9, §9.16.2 |
| **Б**, **V** | Sul quadro del radar: le barre («4Б»); in aggancio la velocità d'avvicinamento in m/s | MFD ВОЗД. | 9, §9.16.3 |
| **T3 Р:ИЗЛ** | In fondo alla lista aria col radar acceso: quante tracce, e lo stato del radar | MFD ВОЗД. | 9, §9.16.3 |
| **Х**, **?** | In ПРГ, sul rombo di un radar: onda continua (l'HAWK), o tipo non riconosciuto | HUD | 9 |

## Che cosa non c'è

- Le scritte del banco di prova (`F11`) e quelle delle legende di riserva, che il cockpit disegna solo se l'MFD non ha
  ancora le sue: CONT, MARC, POS, PUL, CONTR. In volo non si vedono.
- Le righe intere delle pagine e i messaggi dell'HUD e dell'Ekran: sono frasi, non sigle. Li spiegano i capitoli.

## Avvisi dell'HUD dalla 0.85.0

Dalla 0.85.0 ogni avviso sta sul vetro in una o due righe di sedici lettere (capitolo 3, §3.5), e per starci alcune parole si accorciano. Il registro
tiene sempre la frase intera.

| Sul vetro | Vuol dire |
|---|---|
| ARM. | armamento |
| AGG. | agganciato |
| CERC., CERCAT. | cercatore |
| MEM. | memoria |
| ILLUMINAZ. | illuminazione |
| BALIST. | balistica |
| COMPR. | compressore |
| RADIOALT. | radioaltimetro |
| CALCOL. | calcolatore |
| ALLINEAM. | allineamento |
| EMERG. | emergenza |
| INTERROGAZ. | interrogazione |
| COMBATT. | combattimento |
| AUTENT. | autenticazione |
| REG., SEQ., PROGR. | regolazione, sequenza, programma |
| ALA SIN., ALA DES. | ala sinistra, ala destra |
| > | al posto di «→», che il carattere dell'HUD non ha |

## Sigle dell'HUD cambiate con la 0.80.1

Col riordino dell'HUD (capitolo 3, §3.5) alcune scritte si sono accorciate, per stare nelle sedici lettere delle colonne basse o nelle
dieci dell'angolo, e una è nuova.

| Prima (0.80.0) | Adesso (0.80.1) | Dove |
|---|---|---|
| «ATT-ZEM KAB-500L ×2», una riga | «ATT-ZEM» e sotto «KAB-500L×2» (senza lo spazio prima di ×) | in alto a sinistra |
| «VPU CANN 150» e il riquadro «ВПУ / ОТСЕЧКА 150 / CH» coi quarti | «VPU», «CANN 150» con quattro barrette; «ВПУ ОТСЕЧКА 150» e «SPORT. CH» (o AUT, APR; «VPU 7» o «VPU SP» accanto se il ВПУ non è pronto) | in alto a sinistra; stato |
| «РЛС ИЗЛ ОБЗ 50/4» | «РЛС ИЗЛ ОБЗ» col settore disegnato accanto | stato, prima riga |
| «SGANCIO TRA 00:37» | «SGANCIO TRA 0:37» | tiro |
| «TORRETTA NON TIENE: CABRA» | «TORRETTA: CABRA» | tiro |
| «ARMAMENTO DISINSERITO» (sull'HUD) | «ARM. DISINSERITO» | tiro |
| «LUN −4,5K LAT +1,2K» | «LU−4,5K LA+1,2K», solo quando non sta in sedici lettere | tiro |
| «FAB-500 M-62 15,6 S» | «CADUTA 15,6 S» (l'arma è scritta in alto a sinistra o nello stato) | tiro |
| il riquadro dell'obiettivo: nome, «D 4,33», «T 00:52», «A+12 E−35», «MASCHERATA» | nome, «D 4,33 T 00:52», «A+12 E−35 MASCH» (lo stato in cinque lettere) | stato |
| la lettera della sorgente da sola («В») | «DIST. В» | stato |
| «SUOLO 100 DIRETTORE MOR» | «SUOLO 100 DIR. MOR» | stato |
| «CABRATA AUTOMATICA» | «CABRATA AUTOM.» | stato |
| «ФИ0 SENZA CERCATORE» | «ФИ0 SENZA CERC.» | stato |
| «K» e «G» ai lati delle barre | «PRMG 4,0 K G» | tiro |
| «VIR 1 600 M 600 KM/H CARR SU», una riga | due righe: «VIR 1 600 M», «600 KM/H CARR SU» | tiro |
| «AUT? CODICE DI MISSIONE 1:23», una riga | due righe: «AUT? CODICE DI», «MISSIONE  1:23» | stato |
| sulla pagina RCS «284,9», «2436,2» | da cento metri quadri in su senza decimali: «285», «2436» | MFD RCS |

## Dalla 0.81.0: i missili aria-aria

| Sigla | Che cosa vuol dire | Dove | Cap. |
|---|---|---|---|
| **ЗРП** | La zona dei lanci consentiti: nelle righe del tiro «ЗРП 0,3-7,8», minima e massima in km | HUD, MFD ARMA | 9 (§9.17.6) |
| scala della distanza | A destra sull'HUD: tacca lunga Dр макс, tacca corta Dр2 макс, tacca lunga col punto Dр мин, il triangolo la distanza di adesso | HUD | 9 (§9.17.6) |
| **Dр макс**, **Dр2 макс**, **Dр мин** | La massima di lancio, la massima contro un bersaglio che manovra, la minima | HUD, MFD ARMA («D2») | 9 (§9.17.6) |
| **CERC AGG Л / Р / Ш / Ф** | Il cercatore del missile è agganciato; la lettera dice chi lo ha designato: IRST, radar, casco, asse (Фи0) | HUD | 9 (§9.17.3) |
| **CERC …** | Il cercatore cerca; al posto dei puntini, perché non vede: NUBE, SOLE, DEBOLE, FUORI CAMPO, NIENTE LÌ, NO DESIGNAZIONE, TRAPEZIO DENTRO | HUD, MFD ARMA | 9 (§9.17.4) |
| **TRAP.**, **TRAP** | Il trapezio a rotaia delle baie laterali: PORTA, ESCE, FUORI, RIENTRA, CHIUDE, DENTRO; LEN lento, BLC bloccato | HUD, MFD ARMA | 9 (§9.17.1) |
| **AKU-470** | L'eiettore dell'R-27R nella baia principale | MFD ARMA | 9 (§9.17.1) |
| **ИЛЛ**, **NO ILL** | Accanto al missile in volo («R-27R 12 S ИЛЛ»): il radar lo illumina, o no | HUD | 9 (§9.17.5) |
| **SERVE РНП**, **FUORI ASSE** | Per l'R-27R: il radar non tiene il bersaglio in РНП, o il bersaglio è oltre 50° dall'asse | HUD, MFD ARMA | 9 (§9.17.5) |
| **D -- SENZA ЗРП** | Il cercatore è agganciato ma la distanza non si sa: non c'è zona, ПР vuol dire solo «il cercatore vede» | HUD | 9 (§9.17.3) |
| **LANCIATORE** | Nella schermata del carico: TRAPEZIO A ROTAIA (R-73, R-60M) o EIETTORE AKU-470 (R-27R) | carico | 9 (§9.17.7) |
| **CONTRO LE REGOLE DELLA NOTTE** | Dalla 0.86.0, in rosso nella schermata del carico: in guerra fredda c'è un'arma a bordo (o dei colpi), in crisi qualcosa che non è un missile aria-aria d'autodifesa. Non impedisce il decollo: ne risponde il voto, se l'arma si usa | carico | 9 (§9.9), 12 (§12.1.7) |
| **COEFFICIENTE DELLA SORTITA** | Dalla 0.86.0, nel debriefing accanto all'esito: 1 con le regole di volo di serie, 0 (in rosso) se sono state cambiate. *Dalla 0.92.0* viene dalla qualità della NATO: 0,8 in addestramento, 1 di linea, 1,25 esperto, 1,5 scelto; sempre 0, in rosso, con le regole cambiate. Si legge anche sulla scheda degli ordini, a destra della riga AVVERSARIO. Pesa il voto nella carriera, che oggi non c'è | debriefing, scheda degli ordini | 12 (§12.1.7, §12.1.11) |
| **AVVERSARIO: DI LINEA** (IN ADDESTRAMENTO, ESPERTO, SCELTO) | Dalla 0.92.0, la riga sotto SITUAZIONE sulla scheda degli ordini: la qualità della NATO di stanotte. A matita rossa sull'ordine del briefing («AVVERSARIO: ESPERTO.»); nella prima pagina del debriefing, sotto la situazione, «AVVERSARIO ESPERTO». Nella partita veloce e nell'editor, la riga AVVERSARIO | scheda, briefing, debriefing | 12 (§12.1.11), 14 |
| **TRATTO n DI m: …** | Dalla 0.87.0, sulla striscia in alto di una missione coi compiti senza bombe: il tratto in corso fra quelli che contano, e che cosa fare. Sotto, le misure di adesso col valore da tenere | striscia sotto l'HUD | 12 (§12.1.8) |
| **TRANSITO: …** | Sulla stessa striscia: un tratto che porta al seguente e non conta (una virata, l'arrivo a un punto) | striscia sotto l'HUD | 12 (§12.1.8) |
| **COMPITI CHIUSI: n TRATTI VALIDI SU m. RIENTRARE** | Sulla stessa striscia, a tratti finiti | striscia sotto l'HUD | 12 (§12.1.8) |
| **SUL PUNTO n S (m S)**, **TORRETTA SUL PUNTO …** | Sulla stessa striscia, in un tratto di presenza: i secondi accumulati e quelli chiesti. Dalla 0.89.0 lo usano «Bersaglio di controllo» e «Ospite a Nohra» | striscia sotto l'HUD | 12 (§12.1.8) |
| **TRATTO n: VISTO / A x KM** *radar* | Dalla 0.87.0, la stazione dopo un tratto di misura: il radar del tratto vi ha visti per la prima volta a quella distanza. Nel registro: «POLIGONO: TRATTO 1, VISTO A 42 KM DA SNR-75» | HUD, registro | 12 (§12.1.8) |
| **TRATTO n: PERSO / A x KM** *radar* | Vi vedeva dall'inizio del tratto e vi ha persi a quella distanza. Nel registro: «… IN VISTA FINO A 59 KM DA SNR-75» | HUD, registro | 12 (§12.1.8) |
| **TRATTO n: VISTO / SEMPRE,** *radar* | Vi ha visti dall'inizio alla fine del tratto. Nel registro: «… SEMPRE IN VISTA DA SNR-75» | HUD, registro | 12 (§12.1.8) |
| **TRATTO n: / NON VISTO** *radar* | In quel tratto non vi ha visti. Nel registro: «… NON VISTO DA SNR-75» | HUD, registro | 12 (§12.1.8) |
| **POLIGONO** | Il nome della stazione che parla in «Poligono in casa». Si sente solo a radio accesa | registro, cronologia | 12 (§12.2.1) |
| **DISTANZE DI SCOPERTA** | Dalla 0.87.0, il titolo della pagina RADAR del debriefing per una missione coi compiti senza bombe: per ogni tratto, quali radar hanno visto e da dove. In nero i nostri, in rosso gli altri | debriefing | 12 (§12.5) |
| **VISTO**, **PRIMA**, **LONTANO**, **ULTIMA**, **T** | Le colonne di quella tabella. VISTO: battute su passaggi del fascio («19/23»), o i secondi di traccia per un radar di tiro (il numero seguito da «S»). PRIMA, LONTANO, ULTIMA: i chilometri alla prima battuta del tratto, alla più lontana, all'ultima. T: i chilometri a cui si è aperta la traccia, o a cui il tratto è cominciato se c'era già. Distanze oblique del modello | debriefing | 12 (§12.5) |
| **VALIDO**, **FUORI TOLLERANZA**, **SCADUTO**, **NON VOLATO** | In testa a ogni tratto di quella tabella: com'è andato | debriefing | 12 (§12.5) |
| **NON HA VISTO**, **NESSUN RADAR HA VISTO**, **E ALTRI n RADAR HANNO VISTO** | Nella stessa tabella: il radar dell'ordine che non ha visto; un tratto senza righe; i radar oltre il sesto | debriefing | 12 (§12.5) |
| **BAIA CH.**, **BAIA AP.**, **TORR. DENTRO**, **TORR. FUORI**, **DI FRONTE**, **DI SBIECO**, **TRAVERSO**, **3/4 CODA**, **DI CODA**, **VENTRE**, **DORSO**, **IFF** | Dalla 0.88.0, le parole corte della colonna «COM'ERA L'AEREO ALLA PRIMA BATTUTA» di quella tabella: baia chiusa o aperta, torretta dentro o fuori, l'aspetto, il ventre o il dorso al radar, l'IFF acceso | debriefing | 12 (§12.5) |
| **GRANIT** | Dalla 0.88.0, il nominativo del comando che dà gli ordini in volo, sul canale 20. Inventato | registro, striscia della radio | 12 (§12.1.9) |
| **281** | Il nominativo del pilota negli ordini del comando e nella risposta. Inventato | registro, striscia della radio | 12 (§12.1.9) |
| **RIENTRARE**, **ATTENDERE n MIN**, **PROSEGUIRE** | Dalla 0.88.0, la prima riga d'un ordine del comando sul vetro: il richiamo, l'attesa, ciò che scioglie l'attesa. Nel registro la frase intera: «GRANIT: 281, RIENTRARE ALLA BASE. AUTENTICO SFIDA 6: 6706» | HUD, registro | 12 (§12.1.9) |
| **AUT. n: cccc** | La seconda riga d'un ordine: l'autentica. `n` è la sfida, una riga della carta del giorno; `cccc` il codice d'emergenza di quella riga a quell'ora. Si controlla sul foglio CARTA del blocco (`V`): il vetro non dice se è giusta | HUD, registro | 12 (§12.1.9) |
| **SENZA AUTENTICA** | L'ordine non porta l'autentica: non è del comando, non si esegue | HUD, registro | 12 (§12.1.9) |
| **AUTENTICA PERSA** | La voce è arrivata disturbata e l'autentica non si capisce: non è un ordine ricevuto, e il comando ripete | HUD, registro | 12 (§12.1.9) |
| **COMANDO: SOLO / CON L'AUTENTICA** | L'avviso d'una notte di radio agitate. Nel registro: «GRANIT: A TUTTI, DISTURBO SULLA RETE. ORDINI SOLO CON L'AUTENTICA». Non chiede risposta | HUD, registro | 12 (§12.1.9) |
| **AL COMANDO: / RICEVUTO, ESEGUO** | La vostra risposta a un ordine, col tasto 5 delle manette. Nel registro: «RADIO: 281, RICEVUTO, ESEGUO» | HUD, registro | 12 (§12.1.9) |
| **TORRE: ROSSO A / LAMPI, ANNULLATA** | In testata pista, a 20 secondi, al posto della lampada verde: la sortita è annullata, si resta fermi. Nel registro: «TORRE: LAMPADA ROSSA A LAMPI, SORTITA ANNULLATA. FERMO, AL RICOVERO» | HUD, registro | 12 (§12.1.9) |
| **COMANDO IN VOLO: CANALE 20.** | Dalla 0.88.0, a matita rossa nel margine in alto dell'ordine: dove ascoltare il comando. Sotto, se ci sono, le righe dell'evento del giorno e della copertura | briefing, foglio 1 | 12 (§12.1.9) |
| **PROVA: PIANO / SPENTO** | Dalla 0.89.0, in una missione col piano spento per ordine: la prova è cominciata, siete un ignoto per i nostri. Nel registro: «PROVA: IL PIANO È SPENTO. DA QUI SIETE UN IGNOTO» | HUD, registro | 12 (§12.1.10) |
| **PROVA FINITA: / NEL PIANO** | Siete all'uscita della prova: il piano torna. Nel registro: «PROVA FINITA: DI NUOVO NEL PIANO» | HUD, registro | 12 (§12.1.10) |
| **PAROLA D'ORDINE: / PROVA PERSA** | Avete detto ai nostri chi siete (il codice accettato, il Parol' che risponde, l'IFF PERICOLO, il riconoscimento): la catena si ferma, la prova è persa. Nel registro: «PAROLA D'ORDINE: il codice accettato. LA PROVA È PERSA» | HUD, registro | 12 (§12.1.10) |
| **·** (al posto del numero) | Dalla 0.89.0, sulla scheda degli ordini: il nono e il decimo ordine non hanno un tasto, si scelgono col clic | scheda degli ordini | 12 (§12.1.1) |
| **ORDINI n DI m** | Sulla riga SITUAZIONE della scheda: quanti ordini sono offerti a quella situazione, su quanti ce ne sono. Dalla 0.89.0 in guerra fredda «ORDINI 4 DI 10» | scheda degli ordini | 12 (§12.1.1) |
| **SONDA** | Dalla 0.90.0, la leva della sonda del rifornimento in volo: su fuori, giù dentro (`Alt+S`) | `F8`, POMPE E SEQUENZA | 16 (§16.2) |
| **BARIC. IN LIMITE** | Dalla 0.90.0, la spia del baricentro (era BARICENTRO IN LIMITE: più corta, per fare posto alla leva SONDA; coi nastri di prima resta com'era) | `F8`, POMPE E SEQUENZA | 2 (§2.4) |
| **FARO SONDA** | Dalla 0.90.0, il faro della sonda: acceso, il pulsante è acceso | `F8`, LUCI | 16 (§16.4) |
| **SONDA / FUORI**, **SONDA / DENTRO** | Dalla 0.90.0, la leva della sonda s'è mossa. Nel registro «SONDA: FUORI», «SONDA: DENTRO» | HUD, registro | 16 (§16.2) |
| **SONDA: / TROPPO VELOCI** | Oltre 700 km/h indicati con lo sportello della sonda aperto. Nel registro «SONDA: TROPPO VELOCI, OLTRE 700 KM/H» | HUD, registro | 16 (§16.2) |
| **SPORTELLO SONDA / DEFORMATO** | Oltre 800 km/h con lo sportello aperto: non si chiude più fino a terra. Nel registro «SPORTELLO DELLA SONDA DEFORMATO: NON SI CHIUDE PIÙ»; sull'Ekran «SPORTELLO SONDA» | HUD, registro, Ekran | 16 (§16.2) |
| **SONDA / BLOCCATA** | La sonda non esce (un guasto d'usura, dal decollo). Nel registro «SONDA: NON ESCE, BLOCCATA»; sull'Ekran «SONDA BLOCCATA» finché la leva è su | HUD, registro, Ekran | 16 (§16.2) |
| **СЦЕПКА** (spia) | Dalla 0.90.1, la spia gialla sotto BARIC.: il cestello della cisterna è sulla sonda | `F7`, CARBURANTE | 16 (§16.11) |
| **TRAVASO +n KG** | Dalla 0.90.1, in piccolo accanto al totale: i chili passati dalla sonda in questa sortita; solo se qualcosa è passato | `F7`, CARBURANTE | 16 (§16.11) |
| **СЦЕПКА** (sul vetro) | Dalla 0.90.1, l'aggancio col cestello. Nel registro «СЦЕПКА: AGGANCIATI, CHIUSURA n M/S» | HUD, registro | 16 (§16.13) |
| **DISTACCO** | Il cestello s'è sfilato arretrando. Nel registro «DISTACCO, ARRETRANDO A n M/S» | HUD, registro | 16 (§16.14) |
| **NIENTE AGGANCIO** | Un tentativo fallito: fuori dalla bocca, chiusura troppo lenta o di traverso. Nel registro «CESTELLO: NIENTE AGGANCIO, …» col perché | HUD, registro | 16 (§16.13) |
| **SONDA: / TROPPO VELOCI** (al cestello) | Dalla 0.90.1 anche un tentativo fallito per chiusura troppo forte, o col tubo che frusta. Nel registro «CESTELLO: NIENTE AGGANCIO, chiusura troppo forte» o «…, il tubo ha frustato» | HUD, registro | 16 (§16.13) |
| **CESTELLO: / INTERROTTO** | Il contenitore ha interrotto il contatto. Nel registro «CESTELLO: INTERROTTO, TROPPO VELOCI IN AVANTI», «…, TUBO TUTTO DENTRO» o «…, LA CISTERNA VIRA» | HUD, registro | 16 (§16.13) |
| **CISTERNA: / HA CHIUSO** | Tre tentativi falliti di fila: la cisterna riavvolge e per oggi è finita. Nel registro «CISTERNA: TRE TENTATIVI FALLITI, PER OGGI È FINITA» | HUD, registro | 16 (§16.12) |
| **TRAVASO FINITO** | La cisterna ha dato quel che doveva, o i serbatoi sono pieni. Nel registro «TRAVASO FINITO: PASSATI n KG» | HUD, registro | 16 (§16.14) |
| **CISTERNA IN ZONA**, **CISTERNA hh.mm**, **CISTERNA 4500 M** | Dal nodo 91, l'appuntamento del comando: confermato, spostato a quell'ora, la cisterna a quella quota per le nubi; la seconda riga è l'autentica, AUT. n: nnnn. Non chiede risposta. Nel registro «GRANIT: 281, CISTERNA 548 IN ZONA, APPUNTAMENTO CONFERMATO. …» | HUD, registro | 16 (§16.17) |
| **RIENTRARE** (la cisterna) | Dal nodo 91, anche l'appuntamento annullato: nel registro «GRANIT: 281, CISTERNA 548 NON DISPONIBILE, RIENTRARE ALLA BASE. …» | HUD, registro | 16 (§16.17) |
| **ALLA CISTERNA: / KONTAKT!** | Dal nodo 91, la frase che il tasto 5 ha detto alla cisterna, in latino; anche IDU NA KONTAKT, IDU NA RASCEP!, SPASIBO. Nel registro in cirillico: «RADIO: 281, «КОНТАКТ!»» | HUD, registro | 16 (§16.18) |
| **CISTERNA: TUBO / FUORI, AVANTI**, **CISTERNA: / TRAVASO FINITO**, **CISTERNA: / RASCEP!** | Dal nodo 91, la cisterna che parla alla radio (solo con `radio = true` nel foglio): «548: TUBO FUORI, AVVICINAMENTO AUTORIZZATO», «548: TRAVASO FINITO, PASSATI n KG», «548: РАСЦЕП!» | HUD, registro | 16 (§16.18) |
| **CESTELLO / SULLA SONDA** | Dal nodo 91, il tubo ha frustato e il cestello strappato è rimasto sulla sonda, fino a terra. Nel registro «CESTELLO STRAPPATO: RESTA SULLA SONDA», e con la leva giù «SONDA: NON RIENTRA, CESTELLO SULLA SONDA»; sull'Ekran **CESTELLO SONDA** | HUD, registro, Ekran | 16 (§16.21) |
| **SONDA: PUNTA / SPEZZATA** | Dal nodo 91, la punta della sonda s'è spezzata: rientra, ma non si aggancia più. Nel registro «SONDA: PUNTA SPEZZATA»; sull'Ekran **PUNTA SONDA** | HUD, registro, Ekran | 16 (§16.21) |
| **CHEROSENE SUL / PARABREZZA** | Dal nodo 91, la vista davanti velata per 180 s, dopo un distacco o dalla giunzione in travaso. Nel registro «CHEROSENE SUL PARABREZZA» o «CHEROSENE DALLA GIUNZIONE» | HUD, registro | 16 (§16.20, §16.21) |
| **CHEROSENE NELLA / PRESA: POMPAGGIO** | Dal nodo 91, un pompaggio di 2 s del motore sinistro dopo un distacco. Nel registro «CHEROSENE NELLA PRESA SINISTRA: POMPAGGIO» | HUD, registro | 16 (§16.21) |
| **URTO COL / CESTELLO: MUSO**, **URTO COL / CESTELLO: VETRO** | Dal nodo 91, il cestello ha colpito il muso, fuori dalla sonda; VETRO: anche il parabrezza, che s'incrina. Nel registro «URTO COL CESTELLO SUL MUSO» o «…: MUSO E PARABREZZA» | HUD, registro | 16 (§16.21) |
| **CISTERNA: / HA CHIUSO** (cestello perso) | Dal nodo 91 anche dopo il cestello strappato: «CISTERNA: CESTELLO PERSO, PER OGGI È FINITA» | HUD, registro | 16 (§16.21) |
| **IN ATTESA n S (10 S)**, **IN FILA n S (15 S)** | Dalla 0.90.1, sulla striscia dell'esercizio: i secondi di seguito nella posizione chiesta rispetto alla cisterna, e quanti ne servono | striscia del compito | 13 (§13.6), 16 (§16.15) |

## Sigle dei pannelli cambiate con la 0.83.1

Col riordino delle scritte dei pannelli (capitolo 2, §2.9.1) una parola ha una sola abbreviazione in tutta la cabina, e dove c'è posto è
scritta intera. Le sigle dell'HUD e degli MFD non sono cambiate: lì «spento» resta SP (IRST SP, VPU SP) e «chiuso» CH.

| Prima (0.83.0) | Adesso (0.83.1) | Dove |
|---|---|---|
| **SP** (spento) sul selettore LOCALIZZ. e sul pulsante «PUL SP» | **SPE**, come su LUCI, IFF e DISTURBO; «PUL SPE» | `F9`, GUERRA ELETTRONICA e RADAR |
| **APE** (aperto) per lo sportello del cannone | **APR**, come le baie e come l'HUD | `F7`, ARMAMENTO |
| **FRED**, **CALD** | **FREDDO**, **CALDO** | `F9`, OSSIGENO |
| **ACC.** sotto la leva POMPA | **ACC**, come le leve dei motori: la leva è la pompa d'accensione, e su è accesa | `F8`, AVVIAMENTO |
| «RADAR EMISS.», «CAMPO TORR.» nella legenda delle manette | «RADAR EMISSIONE», «CAMPO TORRETTA» | `F8`, MANETTE |

**Con la 1.11.0** `F7`, `F8` e `F9` hanno posto per le parole intere. Queste sigle sui pannelli non ci sono più (alcune restano nelle colonne di `F1` e sugli MFD):

| Fino alla 1.10.0 | Dalla 1.11.0 | Dove |
|---|---|---|
| **INSER. ARM.**, **STAZ.**, **SPORT.**, **CHI**, **APR** (sportello) | ARMAMENTO INSERITO, STAZIONE, SPORTELLO, CHIUSO, APERTO | `F7`, ARMI. In `F1` INSER. ARM. resta |
| **SEQ.**, **TOT** | SEQUENZA, TOTALE | `F7`, CARBURANTE; `F8`, POMPE |
| **MOT 1**, **MOT 2**, **ACCENS.** | MOTORE 1, MOTORE 2, ACCENSIONE | `F8`, AVVIAMENTO |
| **PROGR.** | PROGRAMMA | `F8`, CONTROMISURE |
| **FORMAZ.** | FORMAZIONE | `F8`, LUCI |
| **SPE**, **ASC**, **TRASM** (soccorso) | SPENTO, ASCOLTO, TRASMISSIONE | `F8`, RADIO |
| **CARR. EM.** | CARRELLO, EMERGENZA | `F8`, accanto alle manette |
| **PR-**, **PR+**, **CORR**, **ATT**, **RIT** | PRECEDENTE, PROSSIMO, CORREZIONE, ATTACCO, RITORNO | `F9`, NAVIGAZIONE |
| **POT.RID** | POTENZA RIDOTTA | `F9`, RADAR. Sulla pagina MET resta POT.RID |
| **SPE**, **ATT**, **ING**, **DIST.**, **LOCALIZZ.** | SPENTO, ATTESA, INGANNO, DISTURBATORE, LOCALIZZATORE | `F9`, GUERRA ELETTRONICA |
| **GEN 1**, **GEN 2**, **BATT.** | GENERATORE 1, GENERATORE 2, BATTERIA | `F9`, ELETTRICO. In `F1` GEN e BATT. restano |
| **PRESSUR.**, **REG.** | PRESSURIZZAZIONE; la leva del registratore scrive le posizioni, AUT e SPENTO | `F9`, OSSIGENO e REGISTRATORE |

Nuove, sul selettore MODO del radar: **MET**, **KON**, **ZEM**, **SNO** (METEO, KONTUR, ZEMLIA, SNOS), che prima si leggevano solo una alla volta.

Restano due sigle che si somigliano e dicono cose diverse: **AUT** (automatico: baie, sportello, sequenza, registratore) e **AUT.**
col punto (l'autenticazione, accanto alle quattro ruote della radio); **NAV** (il modo del calcolatore e la pagina dell'MFD) e
**NAVIG.** (le luci di navigazione). **ATT** è l'attesa sul selettore DISTURBO e l'attacco sul selettore del calcolatore.
