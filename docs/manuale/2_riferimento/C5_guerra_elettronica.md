# C5 — Guerra elettronica

*Volume 2, riferimento tecnico. Corrisponde al volume 1, capitolo 6 (§6.5 la Beryoza) e capitolo 5 (§5.6 le emissioni,
§5.7 chi ascolta). Fonti: dossier 06 §6, dossier 02 §4. Codice e dati della versione 0.72.7; il disturbatore (§C5.3.8) alla 0.83.0.*

## C5.1 Cosa simula

La guerra elettronica del gioco ha due versi. **Verso di voi**: l'avvisatore SPO-15 «Beryoza» (Берёза, «betulla») riceve
i radar nemici che vi illuminano e vi dice da dove, quanto forte, se vi agganciano e se sono a onda continua. **Da voi
verso gli altri**: tutto ciò che il Prizrak trasmette (Relyef, radar meteo, radioaltimetro, Doppler, RSBN) può essere
ascoltato dalle stazioni ESM (ricevitori d'ascolto) e ELINT della NATO, che lo identificano e mettono in allerta la
difesa. Dalla 0.83 c'è anche il disturbatore di bordo, un ripetitore d'inganno: il suo modello è nel capitolo D4, e qui si dice come lo sente chi ascolta.

## C5.2 Stato

*Scritto all'8/11/2026, versione 0.72.7; riletto alla 0.104.0 (15/12/2026).*

| Parte | Stato | Da quando |
|---|---|---|
| Beryoza: banda, potenza ricevuta, soglie, settori, precisione, spie, aggancio, scala, CW | *nel gioco* | nodo 4 (0.4.0); missili dal nodo 5 |
| Beryoza: sente anche i radar dei caccia e dei SAM che si muovono | *nel gioco* | nodo 53 (0.53.0) |
| Beryoza: guasto e interruttore (pagina AVI) | *nel gioco* | nodi 29 e 30 (0.29.0, 0.30.0) |
| Beryoza in cuffia, manopola del volume | *nel gioco* | 0.72.4 |
| Beryoza: libreria a sei lettere, priorità, memoria, sottobande, «pronta in 20 s», cecità avanti col radar di bordo | *concept* (nei dati, non nel codice) | — |
| Ascolto del Relyef | *nel gioco* | nodo 16 (0.16.0) |
| Ascolto di radioaltimetro, Doppler, RSBN | *nel gioco* | nodi 30 e 31 (0.30.0, 0.31.0) |
| Ascolto del radar meteo, col fascio che spazza | *nel gioco* | nodo 39 (0.39.0); POT.RID dalla 0.72.4 |
| Che cosa ha sentito la stazione (`Ascoltatore::cosa`) | *nel gioco* | 0.72.6 |
| MED o SCO anche per i radar che si muovono: caccia, SAM, E-3 (`Contatto::genere`) | *nel gioco* fino alla 0.104.0; i nastri di prima | 0.72.7 |
| La sigla del tipo dalla cartuccia del teatro (`[[cartuccia]]` di `spo15.toml`): CAC per i caccia, LUN, MED, COR; nessuna per un radar che non c'è | *nel gioco*, solo disegno | 0.104.1, regola `d93_01041` |
| Beryoza spenta o guasta: niente riga AGG, spia PERICOLO per l'aggancio, striscia, lettura, musica | *nel gioco*, solo disegno e suono | 0.104.1, regola `d93_01041` |
| Disturbo (selettore DISTURBO) | *nel gioco*: ripetitore d'inganno della classe Gardeniya; capitolo D4, §D4.3.4, e qui §C5.3.8 | nodo 83 (0.83.0) |
| Avvisatore di lancio (spia PUSK) | *nel gioco*: infrarosso, classe Mak-UL; capitolo D4, §D4.3.5 | nodo 83 (0.83.0) |
| Localizzatore antiradar (selettore LOCALIZZ.) | *nel gioco*: ricevitore passivo che designa la Kh-58, descritto nel capitolo D1, §D1.3.8 | nodo 77 (0.77.0) |
| Chaff e bengala | *nel gioco*: capitolo D4 | nodo 83 (0.83.0) |
| Beryoza: sente anche i radar dei reparti NATO e, dalla 0.84, quelli dei reparti del Patto (in `radar_mobili_`) | *nel gioco* | nodi 82 e 84 (0.82.0, 0.84.0) |
| Avvisatore radar dei caccia NATO, agganciati dal radar di bordo o illuminati per l'R-27R | *nel gioco*: si manovra, ed è una prova (grado 4) | nodo 82 (0.82.0), regola `nato_082` |
| Disturbo di rumore dei Mi-8PPA sui radar di scoperta (§C5.3.11) | *nel gioco* | nodo 101 (0.101.0), regola `fronte_101` |
| Beryoza: il lampo del radar meteo degli aerei di linea, senza lettera, col tono un'ottava sotto; la metà davanti cieca a quei lampi quando il radar di bordo o il radar meteo emette (§C5.3.10) | *nel gioco*, solo disegno e suono | nodo 94 (0.94.0), regola `civili_094` |

## C5.3 Il modello

### C5.3.1 La Beryoza: quali radar entrano nell'elenco

`DifesaAerea::passo`, in fondo (`engine/app/difesa.cpp:1267–1312`), rifà da capo a ogni passo di 1/60 s l'elenco dei
**contatti**. Guarda tutti i radar della difesa: quelli dei siti (`radar_`), quelli che si muovono, cioè caccia in fase
di vettore e SAM del Patto (`radar_mobili_`, dal nodo 53; dalla 0.82 anche i radar accesi dei reparti NATO, dalla 0.84 quelli
dei reparti del Patto: `VoloProva::nato_radar_mobili`), e l'E-3 (`radar_aerei_`, dal nodo 72). Un radar entra
nell'elenco se passa cinque prove, in quest'ordine:

1. **È acceso** e la sua frequenza sta nella banda: `f_min ≤ f ≤ f_max`, cioè 4,4–10 GHz, estremi compresi.
2. **Elevazione.** L'angolo del radar visto dal Prizrak, `el = asin(Δz / R)`, sta fra −30° e +30°, allargati del rollio:
   `el_min − |φ| ≤ el ≤ el_max + |φ|`, con φ il rollio in gradi. È un modo rozzo di dire che le antenne, inclinate con
   l'aereo, guardano più in alto o più in basso.
3. **Linea di vista** sul terreno, con la Terra di raggio 4/3 (`Radar::linea_di_vista`, capitolo C2).
4. **Lobo principale o laterale.**
   - Un radar d'**inseguimento** (l'HPI) si sente **solo se illumina proprio voi** (`emette_su`): puntato altrove o
     spento, niente, nemmeno dai lobi laterali.
   - Un radar **rotante** o **a settore** è «principale» se il fascio sta su di voi: entro metà della larghezza del
     fascio prima del passaggio, oppure fino a `360 · giri/60 · 0,15 s + fascio/2` gradi dopo. Lo 0,15 s è `LAMPO_S`
     (`difesa.cpp:21`): la spia resta accesa almeno 125 ms, come dice il dossier 02 §4.1.
5. **Potenza sopra la soglia.** La formula a una via del dossier 06 §6.1, in decibel:

```
P_r = 10·log10(P_t) + G_t + G_i − L_i + 20·log10( λ / (4π·R) ) + (0 se principale, altrimenti L_sl)
livello = P_r − S_min
```

| Simbolo | Che cos'è | Unità |
|---|---|---|
| P_r | potenza ricevuta dalla Beryoza | dBm |
| P_t | potenza di picco del radar (per l'onda continua, media = picco), `potenza_picco_kw` | mW nel logaritmo |
| G_t | guadagno d'antenna del radar, `guadagno_dbi` | dBi |
| G_i | guadagno d'antenna della Beryoza | dBi |
| L_i | perdite del ricevitore | dB |
| λ | lunghezza d'onda, `0,2998 / f` con f in GHz | m |
| R | distanza fra radar e Prizrak, almeno 1 m | m |
| L_sl | livello dei lobi laterali del radar, `lobi_laterali_db` (negativo) | dB |
| S_min | soglia: −45 dBm per gli impulsi, −60 dBm per l'onda continua (`Elaborazione::cw`) | dBm |

Se `livello ≤ 0` il radar non c'è. Altrimenti diventa un `Contatto` (`difesa.hpp`): rilevamento, livello (al più la
dinamica, 30 dB), aggancio, lettera.

Rovesciando la formula, la **portata** a cui un radar si sente è quella del dossier 06 §6.1:

```
R_i = λ/(4π) · 10^((P_t + G_t + G_i − L_i − S_min) / 20)          sul lobo principale
R_i,sl = R_i · 10^(L_sl / 20)                                     sui lobi laterali
```

Un radar che non vi guarda si sente solo da vicino: a −30 dB di lobi laterali, a un trentesimo della distanza.

### C5.3.2 Direzione e precisione

Il rilevamento vero, rispetto alla prua e positivo a destra, è `vero = atan2(Δx, Δy) − prua`, riportato a ±180°.
L'apparato lo sbaglia di un errore uniforme (`difesa.cpp:1303–1305`):

```
rilevamento = vero + p · u        u uniforme in [−1, 1)
p = 10° se |vero| ≤ 50°;  20° se |vero| ≤ 110°;  45° oltre
```

`u` viene da `scarto(seme, radar + 1, ⌊2t⌋)` (`difesa.cpp:38`): deterministico, uguale per tutto un mezzo secondo,
nuovo al mezzo secondo dopo. Così la spia non trema a ogni passo, e un nastro rigiocato dà gli stessi errori.

Sul pannello (`VoloProva::disegna_spo15`, `engine/app/volo_prova.cpp:4534`) ci sono dieci spie di settore, a ±10°,
±30°, ±50°, ±90° e ±150°. Ogni contatto accende **la spia più vicina** al suo rilevamento (con l'errore). Non c'è
interpolazione fra due spie e non c'è una spia di elevazione.

### C5.3.3 Minaccia principale, spie, scala, lettere

**Minaccia principale** (`disegna_spo15` e `VoloProva::strumenti`, `volo_prova.cpp:5076`): fra i contatti vince chi vi
**aggancia**; a parità, chi ha il **livello** più alto. La sua spia di settore ha l'alone.

**Scala di potenza.** Dieci spie, le prime sette gialle e le ultime tre rosse:

```
spie accese = ⌊livello / 3 dB⌋ + 1        (al più 10)
```

Un contatto appena sopra la soglia ne accende una; 27 dB o più le accendono tutte.

**Tipo.** Il pannello ha sei sigle: CAC, LUN, MED, COR, SCO, ALT, nell'ordine delle sei lettere П З Х Н F С; le sigle sono
la lettura della seconda interpretazione del dossier 02 §4.1 (П caccia, З lunga portata, Х media, Н corta, F scoperta, С
AWACS) [B]. *Dalla 0.104.1* (regola `d93_01041`, D93) la sigla della minaccia principale viene dalla **cartuccia** del
teatro, `[[cartuccia]]` in fondo a `spo15.toml`: per ogni radar (`radar`, il `nome` del suo file) la sigla della sua classe.
Quale sistema sia ogni radar viene dalla libreria della prima interpretazione [M] `[ED-M29A]`: l'HAWK è Х, CWAR e HPI; il
Nike è Н; i radar di caccia F o С; poi ogni sistema prende la sigla della sua classe:

| Sigla | Radar della cartuccia | Fonte della classe |
|---|---|---|
| CAC | APG-63 (F-15C), AWG-12 (Phantom FGR.2), APQ-120 (F-4E/F), RP-21 (MiG-21), SAPFIR-23 (MiG-23) | [M] (F, С); STIMA che la cartuccia abbia i due del Patto |
| LUN | TTR del Nike Hercules; AN/MPQ-53, ricerca e guida (Patriot) | [M] per il Nike (Н); [B] per il Patriot (un forum russo) |
| MED | AN/MPQ-57 HPI e AN/MPQ-55 CWAR (HAWK); 1S91 (Kub), 1S32 (Krug), 9S35 (Buk), SNR-75 (S-75) | [M] per l'HAWK (Х); STIMA per i sistemi del Patto |
| COR | Land Roll, la ricerca dell'Osa | STIMA |

`DatiBeryoza::cartuccia` la legge; `DifesaAerea::passo` mette nel contatto l'indice della sigla (`Contatto::sigla`, −1 se il
radar non c'è: nessuna sigla, la direzione sì, come dice il dossier 02 §4.1 [M]); `VoloProva::sigla_spo15` la dà al pannello,
alla striscia e alla lettura. I quindici radar della cartuccia sono tutti quelli dei dati che stanno nella banda, tolto il
radar del Prizrak; SCO e ALT non li accende nessuno. Fino alla 0.104.0, e a regola spenta per i nastri di prima, il codice
ne accendeva due sole: **MED** se la minaccia principale era un radar d'inseguimento (l'HPI, i radar di tiro del Kub e del
Krug), **SCO** per tutti gli altri, compresi i radar dei caccia, che sono a settore, e il CWAR. Il tipo viene dal contatto
stesso, che lo prende dai dati del radar anche per quelli che si muovono e non stanno in `radar()`. Fino alla 0.72.6 si
leggeva da `radar()`, e un caccia come minaccia principale leggeva `radar()[−1]`, fuori dal vettore; la 0.72.7 l'ha
corretto. È solo disegno e suono: non cambia il volo.
Internamente il contatto ha la lettera `X` se il radar è a onda continua, altrimenti nessuna (`difesa.cpp:1308`); la usa
solo la prova automatica.

**AGG**, rossa e lampeggiante (8 passi accesa, 8 spenta): la minaccia principale vi sta illuminando per guidare
(`Radar::emette_su`). **CW**: la minaccia principale è a onda continua.

### C5.3.4 Che cosa fa a ogni passo

1. La difesa avanza i suoi radar (`Radar::passo`): antenne, scoperta, tracce, illuminatori.
2. Si svuota l'elenco dei contatti e lo si rifà con le cinque prove di §C5.3.1. Nessuna memoria: un radar che smette di
   illuminarvi sparisce al passo dopo.
3. La scena legge l'elenco quando disegna: spie, alone, scala, MED o SCO, AGG, CW; e la striscia in basso nelle viste
   alta, sensore e carta (`StrumentiVolo::spo_*`).
4. L'HUD scrive `AGG` col rilevamento del contatto agganciato più forte (`volo_hud.cpp:877`), e la spia di pericolo si
   accende (`VoloProva::in_pericolo`, `volo_prova.cpp:5702`).
5. Fuori dalla simulazione, i suoni (§C5.3.5).

Se la Beryoza è spenta o guasta (`Avionica::spo15`, pagina AVI) il pannello è nero e la cuffia tace. *Dalla 0.104.1*
(regola `d93_01041`, D93) non dice niente neanche altrove: `VoloProva::beryoza_funziona` spegne la riga `AGG` dell'HUD,
l'aggancio nella spia PERICOLO (`StrumentiVolo::spo_aggancio`), il riquadro della striscia (`spo_contatto`, `spo_tipo`), la
lettura dello strumento («SPO-15: SPENTA O GUASTA, NON DICE NIENTE») e la musica d'«azione» (`in_pericolo`). La spia
PERICOLO resta per le altre vie: un guasto grave dell'aereo o dell'avionica, l'avvisatore di lancio ПУСК (un altro
apparato, capitolo D4). Fino alla 0.104.0 queste cose leggevano l'elenco dei contatti anche ad apparato spento. Il conto dei
contatti va, una volta al secondo, nella telemetria del volo come `minacce` (`CampioneVolo`, `missione.cpp:756`),
per l'analisi del debriefing; non entra nella simulazione.

### C5.3.5 In cuffia

`VoloProva::suoni` (`engine/app/volo_comandi.cpp:287–311`), dalla 0.72.4:
- un radar che **entra** nell'elenco, e prima non c'era, dà `spo_scoperta`: due note, 900 e 1200 Hz;
- **agganciati**, `spo_aggancio` ogni 30 passi, cioè ogni mezzo secondo: un trillo 1500/1800 Hz;
- il volume è la manopola `spo_vol` del pannello GUERRA EL.: 0, metà, pieno. Parte a metà.

Un radar rotante sparisce e torna a ogni giro, e quindi dà le due note a ogni giro. I toni sono sintetici
(`tools/suoni/prepara.py`, `data/suoni/CREDITI.md`) e non toccano la simulazione né l'impronta.

### C5.3.6 Le emissioni del Prizrak

`VoloProva::emette` (`volo_prova.cpp:5526`) dice se il Prizrak sta trasmettendo qualcosa. Serve alla misura `emissioni`
degli esercizi (`esercizio.cpp:214`). A ogni passo `VoloProva` passa alla difesa che cosa è acceso
(`volo_prova.cpp:2863–2866`, `volo_radar_meteo.cpp:39`):

| Apparato | Emette quando | Chiamata |
|---|---|---|
| Relyef | col SUO acceso (`suolo_attivo_`), anche a direttore | `DifesaAerea::relyef` |
| Radioaltimetro | finché funziona | `DifesaAerea::radioaltimetro` |
| Doppler | finché funziona | `DifesaAerea::doppler` |
| RSBN | finché funziona ed è la fonte del FIX | `DifesaAerea::rsbn` |
| Radar meteo «Groza-P» | in ogni modo tranne GOTOV, se funziona | `DifesaAerea::radar_meteo(acceso, az, ridotta)` |

**Il diagramma d'antenna** di tutti tranne il radar meteo è un cono (`DatiRelyef::guadagno`, `difesa.cpp:91`). L'asse
sta nel piano di simmetria, abbassato di `asse_giu` sotto l'avanti dell'aereo. Detto `θ` l'angolo fra l'asse e la
direzione dell'ascoltatore, negli assi dell'aereo:

```
cos θ = a·cos(β) + g·sin(β)          a, g: componenti avanti e in giù del versore verso l'ascoltatore; β = asse_giu
G = G_0                      se θ ≤ lobo_mezzo
G = G_0 + lobi_laterali_db   altrimenti, se l'ascoltatore sta davanti (a ≥ 0)
G = G_0 + dietro_db          altrimenti
```

La componente di lato non conta: il cono è rotondo.

**Il radar meteo** ha un fascio stretto (2,5° di mezzo lobo) con l'asse orizzontale nel piano dell'aereo, girato di
`az` rispetto alla prua. Il fascio spazza a 80°/s (`GIRI_GRADI_S`, `volo_radar_meteo.cpp:19`) entro ±45°, o ±20° nel
settore stretto. Lo si sente sul lobo principale solo mentre il fascio passa sull'ascoltatore, e solo se l'ascoltatore
sta quasi alla vostra quota (entro 2,5° sotto l'orizzonte dell'aereo). Altrimenti dai lobi laterali, −21 dB.
**POT.RID** (`VoloProva::radar_meteo_ridotto`, `volo_radar_meteo.cpp:35`): nel modo RID, o con la leva POT.RID alzata,
la potenza è un terzo, 3 kW invece di 9, sia per l'eco sia per chi ascolta (−4,8 dB, portata × 0,58).

**L'interrogazione IFF** (0.78, regola `sensori_078`): il tasto `/` interroga col Parol'. Per un secondo (`durata_s` di
`data/sensori/iff_parol.toml`) `VoloProva::iff_emette` è vero, `emette()` lo conta e `DifesaAerea::iff` lo passa a chi ascolta:
è un emettitore in più, col formato del Relyef (1,532 GHz [M]; 500 W, 6 dBi, lobo di 60° in avanti, STIMA). Un secondo di
interrogazione cade sempre su un ascolto, che gira una volta al secondo: ogni pressione vale un secondo d'ascolto, e alla quinta
l'ascoltatore identifica «l'interrogatore IFF». Nell'ordine di `ascolta` viene per ultimo: se si sente anche un altro apparato,
l'identificazione porta il suo nome. Che cosa la NATO ascoltasse davvero del Parol' non si è trovato (dossier 33 §4.1): STIMA.
Chi risponde è nel capitolo C4 (§C4.3.9) e nel volume 1 (§9.14.6).

**Non emettono**, nel gioco: TV, BL e termico della torretta, il laser della torretta e il telemetro dell'IRST (nel 1986
nessuno li sente), l'IRST, il casco, il localizzatore, l'ARK, il goniometro, la
Beryoza. Il lampo d'autenticazione e il tasto della radio hanno regole loro, fuori da `ascolta` (volume 1, §5.7, e
capitolo E4).

**Dalla 0.80.0 (regola `radar_080`): il radar aria-aria.** Quando emette (ИЗЛ in scoperta; in ГОТ solo durante un aggancio chiesto e
in РНП), `VoloProva` passa a `DifesaAerea::radar_bordo` la sua emissione (`EmissioneBordo`): 9,5 GHz, 5 kW di picco (un terzo con POT.RID),
3 dB di perdite, e una funzione che dà il guadagno dell'antenna verso un punto. Chi ascolta usa la formula a una via di sempre.

| Dove sta chi ascolta | Guadagno |
|---|---|
| Nel settore spazzato (più mezzo fascio), in scoperta; entro un fascio dal bersaglio, in РНП; attorno al punto chiesto, durante l'aggancio | 33 dBi (lobo principale) |
| Altrove, davanti | 33 − 25 = 8 dBi (lobi laterali) |
| Dietro | 33 − 40 = −7 dBi |

Con l'ascoltatore della slice (−60 dBm, 10 dBi) il lobo principale si sente fin dove c'è la linea di vista; i lobi laterali fino a circa
32 km a piena potenza e 18 km a potenza ridotta (la distanza va con la radice della potenza: 0,58). Nelle prove: a 24 km sui lobi
laterali, 10 secondi su 10 a piena potenza e 0 a potenza ridotta. Nel fascio che spazza l'ascoltatore conta un secondo per ogni secondo,
anche se il fascio gli passa sopra una volta per quadro: è una semplificazione.

Ogni `Ascoltatore` tiene per il radar un conto a parte (`radar_s`, `radar_aggancio_s`, `radar_identificato`), perché il radar è una
prova per conto suo: `elint_radar:<nome>`, grado 5, e grado 6 se l'ha sentito in aggancio per il tempo d'identificazione (STIMA di
gioco). Il radar entra anche nel conto comune (`sentito_s`, allerta, punto dei due ascoltatori), in testa all'ordine: «il radar di bordo».

**Gli avvisatori degli aerei.** Una volta al secondo, per ogni aereo dei nostri (di una base del Patto, di un tipo della lista
`beryoza_tipi`), la stessa formula con la soglia dell'SPO-15 (`data/sensori/spo15.toml`): se sente, conta (`avvisatori_amici`), ed è
un indizio a est (`est_elint:avvisatore`, grado 2). Chi è agganciato dal radar resta in `agganciati_dal_radar` coi suoi secondi: è il
dato che leggono gli avvisatori dei caccia NATO dalla 0.82.0: chi ne è agganciato, o illuminato per l'R-27R, manovra dopo 2 s
(`rwr_reazione_s`), e la registrazione del suo avvisatore è una prova a ovest (`rwr:caccia:<nominativo>`, grado 4; `volo_nato.cpp:158–169`).

**Il PERICOLO dell'IFF** (0.80): col Parol' acceso e la leva su, il risponditore dà agli interrogatori sovietici il codice del giorno
qualunque sia quello impostato, e la traccia è un «proprio». Ogni secondo così è contato, ed è un indizio a est (`est_iff:pericolo`,
grado 3).

### C5.3.7 Chi ascolta: identificazione, allerta, punto

`DifesaAerea::ascolta` (`difesa.cpp:712`) gira **una volta al secondo**, al cambio del secondo intero. Per ogni
`Ascoltatore` dello scenario (`[[ascolto]]` in `data/scenari/slice_fulda.toml`) calcola la stessa formula a una via:

```
P_r = 10·log10(P_t) + G(direzione) + G_a − L + 20·log10( λ / (4π·R) )
sente  se  P_r ≥ S_min,a  e c'è la linea di vista
```

con `G_a` e `S_min,a` dell'ascoltatore. Prova gli apparati in quest'ordine: radar meteo, Relyef, radioaltimetro,
Doppler, RSBN. Il primo che si sente è «che cosa» ha sentito (`Ascoltatore::cosa`, dalla 0.72.6: il registro e le
prove lo scrivono).

| Passo | Regola | Codice |
|---|---|---|
| Sentito | `sentito_s += 1` per ogni secondo in cui sente; il conto **non si azzera** quando smette | `difesa.cpp:778–782` |
| Identificato | al primo `sentito_s ≥ identifica_s` (5 s; 8 per l'RC-135) | `difesa.cpp:783` |
| Allerta | ogni secondo in cui una stazione che ha identificato vi sente: se non c'è già un'allerta, ne apre una che comincia a `t + 20 s`; in ogni caso la fa durare fino a `t + 20 + 180 s` | `difesa.cpp:784–787` |
| In allerta | le batterie valutano in `min(15, 5)` s e lanciano `min(6, 3)` s dopo l'aggancio | `difesa.cpp:1080–1081` |
| Punto | due ascoltatori o più vi sentono **nello stesso secondo** (non serve che abbiano identificato): `punto_esm` | `difesa.cpp:790` |
| Uso del punto | vale solo dentro la finestra d'allerta. Col centro di controllo, il centro sa (`t_prima` anticipato del suo ritardo) e dà l'ordine senza i suoi 30 s; senza centro, va alla batteria della missione, che punta l'HPI senza scoperta | `difesa.cpp:1003–1028`, `:1065` |

Agganciarvi resta affare del radar: il punto dice all'HPI dove guardare, non lo fa illuminare al posto suo. Il pilota
non sa niente di tutto questo: lo legge nel debriefing, nella cronologia, nelle osservazioni e nella pagina PROVE, dove
ogni stazione che vi ha identificato è un indizio (volume 1, §5.11, §12.5).

### C5.3.8 Il disturbo (0.83)

**Nel gioco** dalla 0.83.0 (regola `contromisure_083`): il selettore **DISTURBO** sul pannello GUERRA EL. (`F9`) comanda un
ripetitore d'inganno della classe Gardeniya. Il modello (stati, banda, J/S, cattura, aggancio rotto, burn-through, chi punta
la sorgente del disturbo) è nel capitolo **D4, §D4.3.4**, coi parametri al §D4.4. Con la regola spenta, cioè nei nastri di
prima, il selettore dice ancora «DISTURBO: NON COLLEGATO». **LOCALIZZ.**, il localizzatore antiradar, sullo stesso pannello,
è collegato dalla 0.77 (capitolo D1, §D1.3.8).

**Chi lo sente.** Il disturbatore emette solo quando ripete un radar in banda che lo aggancia. In quei passi è un
emettitore in più per gli ascoltatori del §C5.3.7, con la stessa formula a una via: potenza irradiata 200 W (STIMA) a 10 GHz,
senza lobo (un ripetitore d'autoprotezione irradia attorno). Chi lo sente lo conta a parte (`Ascoltatore::disturbo_s`) e
dopo il suo tempo d'identificazione lo riconosce: una prova di grado 4, «un ripetitore d'inganno in banda X». Il radar
ripetuto vede la striscia nella direzione della traccia: un'altra prova di grado 4, una per radar. CALCOLO: con
l'ascoltatore di serie (−60 dBm, 10 dBi) 200 W a 10 GHz si sentono solo entro 3–4 km (53 dBm + 10 dBi − 123 dB di percorso);
chi sente il disturbo da lontano è il **radar ripetuto**, che lo riceve col guadagno della sua antenna (il J/N di decine di
dB a 100 km del dossier 06 §6.4). I «50–100 km» del dossier 02 §7 per gli avvisatori NATO chiedono un ricevitore più
sensibile di quello delle stazioni del gioco: gli avvisatori dei caccia non sentono ancora il disturbatore.

**Che cosa dice il dossier** (06 §6.2–§6.5; 02 §4.2, §4.5, §7): la base del modello. Di tutto questo nel gioco c'è il
solo inganno, come una macchina a stati sul radar che aggancia; il rumore, le false tracce e i lobi laterali no.
- **Dotazione proposta del Prizrak** (dossier 02 §7, FINZIONE): un ripetitore interno, solo d'inganno, sul modello della
  Gardeniya, spento di serie. Rompe l'aggancio dei radar di tiro, non nasconde l'aereo, e accende i ricevitori
  d'allarme NATO a 50–100 km. Il disturbo di rumore lo fanno aerei di scorta dedicati (Yak-28PP, Su-24MP, Mi-8PPA).
- **Rumore** (§6.2): *spot*, tutta la potenza nella banda del radar; *barrage*, potenza su una banda larga `B_j`, di cui
  entra solo la frazione `B_r / B_j`; *sweep*, barrage a tempo.
- **Inganno** (§6.3): trascinamento della finestra in distanza (RGPO) o in velocità (VGPO), false tracce, inganno
  angolare. Il dossier propone come modello di gioco una macchina a stati del radar inseguitore: TRACCIA → CATTURATO
  (se J/S supera una soglia di cattura di 0–10 dB, secondo le difese del radar) → TRASCINATO → PERSO → RIACQUISIZIONE
  (2–10 s). La riuscita per ciclo è una funzione logistica di `J/S − J/S_cattura`, non un dado arbitrario. [B]
- **J/S e burn-through** (§6.4) [A], autoprotezione, in forma d'energia:

```
S/J  = P_av·T_d·G_r·σ·B_j / (4π·P_j·G_j·R²·L_s)
R_bt = √( P_av·T_d·G_r·σ·B_j / (4π·P_j·G_j·L_s·SNR_req) )
```

  `P_av·T_d` energia del radar sul bersaglio, `G_r` guadagno del radar, `σ` la firma, `P_j·G_j` la potenza irradiata
  dal disturbatore, `B_j` la sua banda, `L_s` le perdite del solo segnale, `SNR_req` il rapporto richiesto. La
  conseguenza chiave: `R_bt ∝ √σ`. **Stealth e disturbo si sommano**: con una firma cento volte più piccola, il radar
  «sfonda» il disturbo a un decimo della distanza.
- **Il prezzo** (§6.4–§6.5): il disturbo si vede. Il radar disturbato vede una striscia nella direzione del disturbatore,
  e più radar sulla stessa striscia ne fanno il punto. Il rapporto disturbo/rumore termico
  `J/N = P_j·G_j·G_r·λ² / ((4π)²·R²·B_j·k·T_0·F_n)` vale circa +31 dB a 100 km nell'esempio del dossier [B]. E i missili
  con *home-on-jam* inseguono la sorgente del rumore: chi disturba diventa un bersaglio migliore [A].

### C5.3.9 Contromisure e localizzatore

Chaff, bengala e avvisatore di lancio: capitolo D4 (0.83). Il localizzatore antiradar (dossier 02 §4.3, sul modello Fantasmagoriya) è *nel gioco* dalla 0.77:
il modello è nel capitolo D1, §D1.3.8; non emette, quindi gli ascoltatori di questo capitolo non lo sentono. La libreria
degli emettitori dal briefing (visione §5.2) è *concept*; l'ELINT del contenitore «Rakurs» è nel volume 1, capitolo 8.

### C5.3.10 Il radar meteo degli aerei di linea (nodo 94, regola `civili_094`)

*Dalla 0.94.0. Progetto: `docs/09` E10; dossier 23 §6.1 e §6.13 (il parametro `spo15.civil_wxr`); dossier 22 (il Groza); dossier 02 §4.1. Codice: `app/civili.{hpp,cpp}` (`lampi_radar_meteo`, `radar_meteo_del_volo`, `tempo_per_radar_meteo`), `app/volo_civili.cpp` (`VoloProva::lampi_radar_meteo`), `volo_prova.cpp` (`disegna_spo15`, `strumenti`), `volo_comandi.cpp` (il tono). Dati: `data/traffico_aereo/segni_civili.toml`, `[radar_meteo]`. Volume 1: capitolo 6, §6.5; capitolo 10, §10.16.*

**Che cosa.** Il radar meteo degli aerei di linea lavora in banda X, dentro la banda della Beryoza (4,4–10 GHz). Il dossier 23 lo dà come «sì, a colpi»: un lampo di settore a ogni passata del fascio, senza lettera del tipo, con la direzione. È **solo disegno e suono**: i lampi si calcolano quando si disegna il pannello e quando si sceglie il suono, mai nel passo; non entrano nell'elenco dei contatti della difesa, nello stato del volo né nell'impronta.

**Chi ce l'ha.** Fra i tipi del calendario: A300, A310, B727, B737-200 e -300, B747, DC-9, MD-82, DC-10, L-1011, F28, BAC 1-11, DC-8F, F27, a 10 kW, ±90°; Tu-134, Tu-154, Il-18, Il-62 col Groza, 9 kW, ±100°. Il Cessna 172 no. I voli militari no.

**Chi l'ha acceso** (`radar_meteo_del_volo`). Per ogni aereo, dal seme della difesa, dalla coda e dal giorno, con un sale suo che non tocca nessun'altra estrazione del mondo: acceso o spento, il periodo della passata, la fase, l'inclinazione del fascio. La probabilità d'acceso dipende dal tempo (`tempo_per_radar_meteo`): coi temporali (celle) 1; con copertura almeno metà o pioggia 0,6; se no 0,3. Spento comunque a terra, sotto i 300 m, nel primo minuto dopo lo stacco e nell'ultimo prima del contatto.

**Il lampo** (`lampi_radar_meteo`, per ogni volo civile in aria, entro 300 km). C'è se:

1. il Prizrak è davanti all'aereo, dentro il suo settore (±90° o ±100° dalla prua);
2. il fascio è su di lui adesso: `fmod(t + fase, periodo) < lampo_s`;
3. il livello supera la soglia della Beryoza:

   ```
   P_r [dBm] = 10·log10(P_t [mW]) + G + (0 sul fascio, lobi fuori) + G_r − L − 20·log10(4π f / c) − 20·log10(R)
   livello = P_r − S_min ≥ 0
   ```

   con la Beryoza di §C5.4.1 (G_r 0 dBi, L 3 dB, S_min −45 dBm). È «sul fascio» se l'elevazione del Prizrak vista dall'aereo sta entro metà del fascio in elevazione (2°) dall'inclinazione del volo; se no vale il lobo, −25 dB;
4. l'elevazione sta nella copertura delle antenne della Beryoza;
5. la metà davanti della Beryoza non è cieca: se il radar di bordo (N010) o il radar meteo del Prizrak emette, i lampi entro ±90° dalla prua non ci sono (dossier 02 §4.1);
6. la linea di vista passa sopra il terreno: venti campioni lungo il raggio, con la Terra curva a 4/3.

Portate che ne vengono (CALCOLO, come nel dossier 23 §6.13): a 10 kW sul fascio 50,9 km, sui lobi 2,9 km.

**Come si vede** (`disegna_spo15`). Ogni lampo è un contatto di passaggio, solo per il disegno: accende la spia del suo settore e conta per la minaccia principale come gli altri, quindi ha l'alone se è il più forte, e le spie di potenza. **Nessuna lettera** (l'apparato non ha i radar meteo in libreria: la «С» falsa che il dossier dà come [B] non si fa) e mai AGG. Sulla striscia breve delle viste alta, sensore e carta (`strumenti`) il lampo più forte dà il settore senza sigla, ma solo se nessun radar vero è nell'elenco: le spie di un radar vero hanno la precedenza.

**Come si sente** (`VoloProva::suoni`). Quando un aereo di linea entra fra quelli che lampeggiano, `spo_scoperta` a volume 0,35 (invece di 0,6) e a mezza frequenza: le due note di scoperta un'ottava sotto (PROPOSTA DI GIOCO: i toni veri non si sono trovati). Non mentre si è agganciati. Il volume è la manopola di sempre.

| Parametro | Valore | Unità | Chiave | Natura |
|---|---|---|---|---|
| Frequenza | 9,36 | GHz | `f_ghz` | [M] (23 §6.1: 9345–9375 MHz) |
| Potenza, tipi occidentali e F27 | 10 | kW | `[[radar_meteo.tipo]] kw` | [M] di classe (RM121, RT-1301B); per tipo STIMA (RDR-1E/4A, WXR-700 non trovati) |
| Potenza, Groza (Tu-134, Tu-154, Il-18, Il-62) | 9 | kW | idem | [A] (22) |
| Guadagno d'antenna | 34 | dB | `guadagno_db` | CALCOLO del dossier 23 §6.13 (i Groza 32 dB, [A]) |
| Lobi laterali | −25 | dB | `lobi_db` | [B] |
| Fascio in elevazione | 4 | ° | `fascio_el_deg` | CALCOLO del dossier 22 (70·λ/D su 560 mm) |
| Inclinazione del fascio, per volo | −4…0 | ° | `inclinazione_deg` | STIMA |
| Settore, occidentali; Groza | ±90; ±100 | ° | `settore_deg` | [M]; [A] (22) |
| Una passata ogni, occidentali; Groza | 4–8; 4,3–5,9 | s | `periodo_s` | [B] (23 §6.13); [A] (22) |
| Durata del lampo | 0,15 | s | `lampo_s` | [B]: 0,1–0,2 |
| Acceso: sereno; nubi a metà cielo o pioggia; temporali | 0,3; 0,6; 1 | — | `acceso_sereno`, `acceso_nubi`, `acceso_temporali` | [B]; STIMA nostra; [B] |
| Spento sotto | 300 | m | `quota_min_m` | STIMA (23 §6.1, «spesso spento a terra» [B]) |
| Spento dopo lo stacco e prima del contatto | 60 | s | `civili.cpp` | STIMA |
| Portata sul fascio; sui lobi (10 kW) | 50,9; 2,9 | km | — | CALCOLO, con la soglia STIMA [B] della Beryoza |

**Che cosa non fa.** Il radar meteo dei civili in banda C, che il dossier non conferma in uso. La lettera «С» falsa. Una memoria dei lampi: ogni passata vale per sé.

### C5.3.11 Il disturbo dei Mi-8PPA sui radar di scoperta (nodo 101, regola `fronte_101`)

*Nodo 101, versione 0.101.0. Regola `fronte_101` (A1, §A1.3.8): accesa di serie, spenta per i nastri di prima della 0.101.0, non scritta sul nastro. Vale solo col cielo di guerra, cioè col teatro già in guerra aperta (`VoloProva::fronte_101_acceso`). Codice: `nucleo/radar` (`DisturboRadar`, `Radar::disturbi`, `Radar::disturbo_verso`), `app/volo_fronte.cpp` (`disturbo_passo_101`, `scoperta_prizrak_101`). Dati: `data/scenari/fronte_101.toml` `[disturbo]`. Fonti: dossier 06 §6.2, §6.4 [A], §8.2 e §9.4; dossier 13 §2.6 e §8.5; 16va.be (Mi-8 del GSFG, parte 4) [M]. Per il gioco: volume 1, §10.20.*

**Chi disturba.** I voli delle missioni `DISTURBO` e `DISTURBO_2` del calendario (capitolo E5, §E5.3.24), quando sono **in volo e sulla loro orbita**: entro `stazione_m` = 8000 m dalla via (PROPOSTA DI GIOCO: vanno e tornano in silenzio). Una volta al secondo (`passi_ % 60 == 49`) se ne fa l'elenco; `prova_disturbo_101(false)` li fa volare muti, per le prove.

**La stazione.** «Azaliya» (SPS-63 o SPS-66) [M]: 150–250 W, bande centimetriche e decimetriche, 360°, scansione a passi di 240 MHz, senza ricevitore.

| Parametro | Valore | Natura |
|---|---|---|
| `potenza_w` | 200 W | [M], il mezzo di 150–250 |
| `guadagno_db` | 5 dB | STIMA (la «classe Mi-8PPA» del dossier 06 §9.4) |
| `banda_mhz` | 240 MHz, la banda istantanea | [M], il passo |
| `banda_min_ghz`–`banda_max_ghz` | 0,3–30 GHz | [M] decimetriche e centimetriche, alla lettera |
| `rumore_db` (F_n dei ricevitori) | 5 dB | STIMA, come nell'esempio del dossier 06 §6.4 |
| `portata_m` | 400 km | STIMA, il limite di calcolo |

**Quali radar.** I passi: le finestre di 240 MHz che coprono le frequenze dei radar NATO di scoperta elencati in `radar_bersaglio` (PAR 0,75 GHz; FAAR, Roland e HIPAR 1,3–1,4; TPS-43E, E-3 e Gepard 3,0–3,1; CWAR 10): **quattro finestre**, e su ciascuna la stazione sta un quarto del tempo (`presenza` = 1/4; dossier 06 §6.2: «barrage con ciclo di presenza < 1»; quanti passi e come si sceglievano: PROPOSTA DI GIOCO). Disturbato è **ogni radar che gira** (`TipoRadar::rotante`), della NATO o del Patto, con la frequenza in una finestra, che vede il disturbatore (orizzonte e terreno, `Radar::linea_di_vista`): i radar della difesa, i radar civili e dell'est dei centri, l'E-3, i radar dei reparti del nodo 82 e del Patto. I radar a settore (caccia, Patriot, PRV-13) e gli inseguitori no: l'Azaliya è contro i radar di scoperta [M].

**Il conto.** Per ogni disturbatore che il radar vede, in `Radar::stima` e nella bolla:

```
J/N = presenza · P_j·G_j · G_r · λ² / ((4π)² · R_j² · B_j · k · T₀ · F_n)
G_r = guadagno del radar                         se in azimut bersaglio e disturbatore distano ≤ mezzo fascio (lobo principale)
    = guadagno + lobi laterali (−30 … −40 dB)    altrimenti
SNR' = SNR / (1 + Σ J/N)                          poi Pd di Swerling 1 come sempre
```

Il rumore non ha il guadagno d'integrazione del radar; il segnale calibrato (`K_r`) sì, quindi J/N e SNR stanno sulla stessa scala del rumore termico. Senza disturbatori la lista è vuota e il conto non si fa: il radar è quello di prima, bit per bit. Il passaggio scrive J/N in `Passaggio::disturbo`.

**Numeri** (CALCOLO, presenza 1/4, Mi-8PPA a 40 km): PAR dell'HAWK, lobo laterale **+13 dB**, portata ×0,46; lobo principale **+43 dB**, portata ×0,08. TPS-43E: +4 dB e +34 dB. CWAR: −7 dB (quasi niente) e +23 dB. HIPAR: +18 dB e +48 dB. E-3 (lobi a −40 dB): +1 dB e +41 dB. Nella prova (radar PAR, bersaglio di 0,05 m² a 30 km): Pd 0,66 senza disturbo, 0,0036 col Mi-8PPA di lato, 10⁻⁶ col Mi-8PPA dietro.

**Nel volo.** Misurato su «Porta aperta» alle 13:42 col teatro in guerra aperta (`prove_fronte_101.cpp`): due Mi-8PPA in orbita, 6 radar disturbati, 958 s·disturbatore; dei 2653 passaggi dei radar NATO di scoperta sul Prizrak, 112 nel disturbo; visto 130 volte col disturbo, 131 senza, il primo passaggio allo stesso istante. Il disturbo dai lobi laterali, a 40–80 km, toglie poco a un radar che il Prizrak già batte con la firma; aiuta molto nel lobo principale, cioè col Mi-8PPA alle spalle.

**Il fuoco amico elettronico.** I radar dell'est nelle stesse finestre (un P-37 in banda S, un P-19 vicino al PAR) sono disturbati come quelli della NATO (dossier 13 §2.6 [M]). Il Fasol' (20 W, onde metriche [M]) resta spento: la NATO non ha radar metrici (dossier 04 §1.4) e toglierebbe solo i P-18 nostri (PROPOSTA DI GIOCO). L'IFF perso sotto disturbo e la radio corta del dossier 13 §8.5 (STIMA) non sono fatti.

**Chi resta fuori.** Lo Yak-28PP: bande e potenze delle stazioni «Buket» non trovate (dossier 06 §10.1 n. 3; ricerca del 05/12/2026 senza esito). L'A-50: banda del radar contesa [B], orbite note a 330–500 km dal teatro [B], oltre la portata su un caccia basso (200–230 km [M]).

## C5.4 Parametri

### C5.4.1 La Beryoza

Da `data/sensori/spo15.toml` e da `engine/app/difesa.hpp`, `difesa.cpp`, `volo_prova.cpp`, versione 0.72.6, scritta a
mano.

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Banda | 4,4–10,0, estremi compresi | GHz | `spo15.toml` `banda_ghz`; `DatiBeryoza` | dossier 02 §4.1 `[CYC-SPO15]` | [M] |
| Copertura in elevazione | −30…+30, allargata di \|rollio\| | ° | `el_min_deg`, `el_max_deg`; `difesa.cpp:1281` | dossier 02 §4.1 | [A] (±30°); STIMA l'allargamento |
| Soglia, impulsi | −45 | dBm | `sensibilita_dbm` | dossier 06 §6.1 (classe dei RWR a cristallo video) | STIMA [B] |
| Soglia, onda continua | −60 | dBm | `sensibilita_cw_dbm` | ragionamento in `spo15.toml` | STIMA [B] |
| Guadagno d'antenna | 0 | dBi | `guadagno_dbi` | esempio del dossier 06 §6.1 | STIMA [B] |
| Perdite | 3 | dB | `perdite_db` | idem | STIMA [B] |
| Dinamica | 30 | dB | `dinamica_db` | dossier 02 §4.1 | [A] |
| Passo della scala sul pannello | 3 (10 spie) | dB | `disegna_spo15` | il dossier dice 2 dB | discordanza, §C5.6 |
| Precisione d'azimut | ±10 fino a 50°, ±20 fino a 110°, ±45 oltre | ° | `difesa.cpp:1304` | dossier 02 §4.1; confine 110° nel codice | [M]; confine STIMA |
| Ricambio dell'errore | 0,5 | s | `difesa.cpp:1305` | — | STIMA |
| Spie di settore | ±10, ±30, ±50, ±90, ±150 | ° | `disegna_spo15` | dossier 02 §4.1 | [M] |
| Tenuta del lampo d'un radar rotante | 0,15 | s | `LAMPO_S` | dossier 02 §4.1 («almeno 125 ms») | [M] |
| Lampeggio di AGG | 8 passi accesa, 8 spenta | passi di 1/60 s | `disegna_spo15` | — | STIMA |
| Toni | 900 e 1200 Hz; trillo 1500/1800 Hz ogni 0,5 s | Hz, s | `prepara.py`, `volo_comandi.cpp:297` | PROPOSTA DI GIOCO | — |

Nel file ci sono anche, **non letti dal codice**: `sottobande_ghz`, `separazione_impulsi_db`, `spie_az_deg`,
`errore_el_deg`, `tracce`, `cieca_avanti_con_radar_di_bordo`, `prf_instabile_senza_lettera`, `priorita_*`,
`quote_riferimento_km`, `[tempi]`, `[[precisione]]`, `[[libreria]]`, `[[radar_slice]]` (quest'ultimo lo controlla
`tools/radar/verifica.py`). La `[[cartuccia]]`, dalla 0.104.1, il codice la legge (§C5.3.3).

### C5.4.2 I radar che la Beryoza sente

Da `data/radar/*.toml`, versione 0.72.6, scritta a mano. Portate CALCOLO con la formula di §C5.3.1, in spazio libero
(il terreno e l'orizzonte le accorciano).

| Radar | f (GHz) | Potenza | Guadagno | Soglia | Lobo principale | Lobi laterali (−30 dB) | Conf. dei dati |
|---|---|---|---|---|---|---|---|
| HPI (AN/MPQ-57), onda continua | 10,0 | 125 W | 39,5 dBi | −60 dBm | 56 km, solo se illumina voi | non si sente | [B] potenza, STIMA lobi |
| CWAR (AN/MPQ-55), onda continua, rotante | 10,0 | 400 W | 30 dBi | −60 dBm | 34 km, al passaggio del fascio | 1,1 km | STIMA |
| APG-63 (F-15), Doppler a impulsi | 9,7 | 5,2 kW | 34 dBi | −45 dBm | 35 km | 1,1 km | STIMA |
| APQ-120 (F-4F), impulsi | 9,0 | 150 kW | 32 dBi | −45 dBm | 163 km | 5,2 km | STIMA da fonti secondarie |
| AWG-12 (Phantom FGR.2) | 9,5 | 150 kW | 33 dBi | −45 dBm | 173 km | 5,5 km | STIMA da fonti secondarie |
| 1S91 (Kub), del Patto, d'inseguimento | 8,0 | 600 kW | 35 dBi | −45 dBm | oltre l'orizzonte (CALCOLO 520 km), solo se insegue voi | non si sente | STIMA |
| 1S32 (Krug), del Patto, d'inseguimento | 6,5 | 750 kW | 36 dBi | −45 dBm | oltre l'orizzonte (CALCOLO 800 km), solo se insegue voi | non si sente | STIMA |
| PAR, TPS-43E, E-3 (APY-2) | 0,5–3 | — | — | — | **mai**: fuori banda | | [M] |

### C5.4.3 Le emissioni del Prizrak e chi le sente

Da `data/sensori/*.toml` e `data/scenari/slice_fulda.toml`, versione 0.72.6, scritta a mano. Tutti i numeri degli
apparati sono STIMA [B], salvo banda e potenza del radar meteo (Groza-40, dossier 22, [A/M]).

| Apparato | f (GHz) | Potenza | G_0 (dBi) | Mezzo lobo | Asse sotto l'avanti | Lobi laterali | Dietro |
|---|---|---|---|---|---|---|---|
| Relyef | 13,3 | 100 W | 30 | 15° | 5° | −25 dB | −40 dB |
| Radioaltimetro | 4,3 | 2 W | 8 | 60° | 90° (in giù) | −15 dB | −30 dB |
| Doppler | 13,3 | 2 W | 25 | 30° | 70° | −25 dB | −40 dB |
| RSBN | 0,8 | 300 W | 3 | 90° | 0° | −5 dB | −5 dB |
| Interrogatore IFF Parol' (0.78) | 1,532 [M] | 500 W | 6 | 60° | 0° | −10 dB | −15 dB |
| Radar meteo | 9,37 | 9 kW (3 kW in RID o POT.RID) | 30 | 2,5° | 0°, girato di `az` | −21 dB | −40 dB |

| Ascoltatore | Dove | S_min (dBm) | G_a (dBi) | Identifica in | Conf. |
|---|---|---|---|---|---|
| Stazione della Wasserkuppe | 50,4976 N 9,9363 E, 30 m sul terreno | −60 | 10 | 5 s | STIMA [B] |
| Stazione mobile di Hammelburg | 50,12 N 9,89 E, 30 m sul terreno | −60 | 10 | 5 s | STIMA [B] |
| RC-135 in orbita | 50,4 N 8,6 E, fisso a 10 000 m | −70 | 15 | 8 s | STIMA [B] (dossier 06 §8.1) |

| `[allerta_esm]` | Valore | Al posto di |
|---|---|---|
| `ritardo_s` | 20 s dalla stazione alla batteria | — |
| `durata_s` | 180 s dopo l'ultima volta | — |
| `valutazione_s` | 5 s | 15 s di `catena_ihawk` |
| `lancio_dopo_aggancio_s` | 3 s | 6 s |

Tutti STIMA. La regola `r_allerta` (opzioni) moltiplica il ritardo (`DifesaAerea::fattore_allerta`).

Portate CALCOLO, in spazio libero e con la vista libera (le stesse del volume 1, §5.6):

| Apparato | Stazione a terra, nel lobo | fuori dal lobo | dietro | RC-135, nel lobo | fuori dal lobo |
|---|---|---|---|---|---|
| Radar meteo, 9 kW | 541 km | 48 km | 5,4 km | oltre l'orizzonte | 271 km |
| Radar meteo, 3 kW | 312 km | 28 km | 3,1 km | oltre l'orizzonte | 156 km |
| Relyef | 40 km | 2,3 km | 0,4 km | 226 km | 12,7 km |
| RSBN | 52 km | 29 km | 29 km | 290 km | 163 km |
| Doppler | 3,2 km | 0,2 km | — | 18 km | 1,0 km |
| Radioaltimetro | 1,4 km | 0,25 km | — | 7,8 km | 1,4 km |

### C5.4.4 Regole dei nastri

| Regola (`RegoleVolo`) | Che cosa tocca qui | Spenta per i nastri |
|---|---|---|
| `comandi_cabina` | la leva POT.RID vale per chi ascolta; la manopola del volume SPO-15 dice il suo valore | < 0.72.4 |
| `d93_01041` | la sigla dalla cartuccia; la Beryoza spenta non accende niente (solo disegno e suono) | < 0.104.1 |
| `correzioni_072` | l'RSBN conta in `VoloProva::emette`, quindi nella misura `emissioni` degli esercizi | < 0.72.6 |

L'ascolto dell'RSBN da parte delle stazioni c'è dal nodo 31 e non dipende da `correzioni_072`. Il testo
`Ascoltatore::cosa` non sta dietro una regola, perché è solo testo.

## C5.5 Cosa si sente in gioco

- **La Beryoza è sorda alla scoperta.** Il PAR dell'HAWK, il TPS-43E e l'E-3 non accendono niente: che vi abbiano visti lo
  capite da come reagisce la difesa. La prima cosa che si accende, di solito, è il **CWAR**, una spia a ogni giro (MED
  dalla 0.104.1, SCO prima; CW), e solo entro una trentina di km dal fascio.
- **MED e AGG insieme** vogliono dire un HPI che vi illumina (MED da solo, dalla 0.104.1, può essere il CWAR): il missile può partire 6 s dopo (3 in allerta). Finché AGG
  lampeggia, il missile in volo è guidato (capitolo E4, volume 1 §6.3.1).
- **La scala dice la distanza, non la minaccia.** Un HPI a 40 km accende una spia, a 20 km quattro, a 10 km sei, a 5 km
  otto (CALCOLO). Più spie vogliono dire più vicino o più dritti nel fascio.
- **Davanti la direzione è buona, dietro no.** ±10° entro 50° dal muso; ±45° in coda: in fuga, la spia può stare dalla
  parte sbagliata.
- **Il silenzio è un'arma.** Il radar meteo si sente a centinaia di km; con POT.RID la portata cala del 42%, ma resta
  enorme. Il Relyef lo sente chi gli sta **davanti**: il SUO va spento puntando verso una stazione nota, e si può
  lasciare acceso volando di traverso o di coda. Doppler e radioaltimetro si sentono solo passando quasi sopra la
  stazione. L'RSBN si sente in ogni direzione: si usa poco e lontano dalle stazioni.
- **Due stazioni insieme** bastano per il punto, anche senza identificazione: col centro di controllo l'ordine alla
  batteria parte subito. Le stazioni non si vedono e non avvisano: lo dice solo il debriefing.

## C5.6 Limiti noti

**Il modello semplifica.**
- La Beryoza è **un ricevitore isotropo** (0 dBi): l'aereo non fa ombra alle antenne, e non ci sono i fasci di 20° dei
  canali anteriori. I dieci canali non sono elaborati uno alla volta.
- **Nessuna memoria e nessuna identificazione vera.** La libreria a sei lettere, la riga di priorità, la memoria di 8–12
  s in ricerca e 2–4 s in inseguimento, i tempi d'identificazione, la PRF instabile, i due radar nello stesso settore
  distinti solo a 6 dB, la soglia sulla zona di tiro: sono nei dati (`spo15.toml`) ma il codice non li legge. Il tipo
  sul pannello viene dalla cartuccia (dalla 0.104.1): un radar o lo riconosce o no, senza tempo d'identificazione e senza
  sbagliare.
- **Non c'è la «pronta in 20 s»**: accesa, funziona subito.
- **Non c'è la cecità della metà anteriore** quando il radar di bordo emette (dossier 02 §4.1), salvo per i lampi dei
  radar meteo degli aerei di linea (dalla 0.94, §C5.3.10). Il radar meteo del Prizrak, a 9,37 GHz, sta nella banda della
  Beryoza ma non la acceca per gli altri radar.
- La Beryoza **non sente il radar meteo** dei caccia, né i radar civili a terra, né ciò che non è nella difesa (`radar_`,
  `radar_mobili_`, `radar_aerei_`). Dalla 0.94 sente, solo come lampo, il radar meteo degli aerei di linea (§C5.3.10).
- **Con la Beryoza spenta o guasta**, fino alla 0.104.0, il pannello era nero ma la riga `AGG` dell'HUD e la spia di
  pericolo si accendevano ancora. Corretto nella 0.104.1 (D93, §C5.3.4). Il conto dei contatti nella telemetria del
  debriefing (`minacce`) resta quello vero, anche ad apparato spento: è l'analisi del volo, non uno strumento.
- **Gli ascoltatori** sentono senza tempo di scansione in frequenza, senza libreria e senza errori di posizione. Il
  conto dei secondi sentiti non si azzera mai: 5 secondi sparsi in un'ora bastano. I secondi si contano per stazione,
  non per apparato; `cosa` dice solo il primo apparato sentito nel secondo dell'identificazione.
- **Una sola stazione sente tutto**: non c'è distinzione di banda fra gli ascoltatori. Le posizioni sono STIME: gli ESM
  NATO a terra sono una lacuna del dossier 06 §8.1.
- **Il disturbo** c'è dalla 0.83 (§C5.3.8; capitolo D4); il localizzatore c'è dalla 0.77 e non emette (capitolo D1, §D1.3.8). Il
  laser non lo sente nessuno.

**Discordanze fra codice e dossier** (vale il codice).

| Che cosa | Codice | Dossier |
|---|---|---|
| Confine fra «oltre» (±20°) e «dietro» (±45°) | 110° (`difesa.cpp:1304`) | `spo15.toml` dice 90°, STIMA; dossier 02 §4.1 non lo dà |
| Passo della scala di potenza | 3 dB, 10 spie (`volo_prova.cpp:4606`) | 2 dB su 30 dB (dossier 02 §4.1 [A]); `passo_potenza_db = 2` è letto ma non usato |
| Lettere del tipo | sigle CAC, LUN, MED, COR, SCO, ALT, lette come la seconda interpretazione [B]; dalla 0.104.1 la cartuccia: l'HAWK (CWAR e HPI) MED, i caccia CAC | sei lettere П З Х Н F С; l'HAWK, CWAR e HPI, è Х; i radar di caccia F o С (dossier 02 §4.1 [M]): nella prima interpretazione la spia d'un caccia sarebbe la quinta, la nostra SCO |
| Colori | spie di settore rosse, alone sulla principale | lampo verde a ogni rilevazione, gialle per la principale, rossa l'aggancio (dossier 02 §4.1 [M]) |
| Toni | 900/1200 Hz e trillo 1500/1800 Hz ogni 0,5 s, «i toni veri non si sono trovati» | 400 Hz in ricerca, 800 Hz in inseguimento, 800 Hz intermittente ogni 0,25 s (dossier 02 §4.1 [M]; anche in `spo15.toml`) |
| Spie d'elevazione «В»/«Н» | assenti | presenti, poco sensibili (dossier 02 §4.1 [M]) |


## C5.7 Casi di prova

**La Beryoza sente CWAR e HPI.** `engine/test/prove_grafica.cpp`, «difesa: il Prizrak in arrivo è scoperto, la batteria
lo aggancia e la Beryoza lo dice». Terreno piatto, Prizrak a 600 m che viene dritto da 30 km a 250 m/s, per 115 s. La
prova chiede: scoperta fra 12 e 32 km, almeno un contatto con lettera `X` (il CWAR, onda continua), almeno un contatto
in aggancio (l'HPI), batteria pronta al lancio.

Svolto a mano: il CWAR si sente dal lobo principale entro 34 km, quindi al passaggio del fascio fin dall'inizio; l'HPI
entro 56 km, ma solo da quando illumina. Dai lobi laterali il CWAR si sente solo sotto 1,1 km.

**La Beryoza sente i caccia.** `prove_militari.cpp`, «militari: in volo. Un Prizrak visibile fa decollare i caccia veri,
si sente la guida e la Beryoza li sente, anche come minaccia principale»: con la firma per mille, i caccia salgono, almeno
un contatto ha `radar == -1` e il tipo dei radar a settore; quando un caccia è la minaccia principale, gli strumenti
scrivono CAC e sul pannello la spia CAC è accesa, SCO e MED spente (dalla 0.104.1; fino alla 0.104.0 SCO, 0.72.7).

**La cartuccia, la sigla e la Beryoza spenta** (0.104.1). `prove_d93_01041.cpp`: la cartuccia si legge, ogni radar dei dati
nella banda ha la sua sigla (15), un radar che non c'è nessuna; la sigla sul pannello a regola accesa e spenta; il Prizrak
verso la batteria della missione con la firma × 1000, l'HPI aggancia a 17 s: AGG, spia, striscia e lettura accese; spenta
la Beryoza all'interruttore, l'HPI lo tiene ancora e niente si accende (a regola spenta tutto come prima).

**Il tipo del caccia.** `prove_grafica.cpp`, «difesa: la Beryoza sente il radar di un caccia, e ne sa il tipo anche se non
è dei siti (0.72.7)»: i contatti dei siti hanno il tipo del loro radar; quello dell'APQ-120 è a settore, senza la lettera
dell'onda continua; a 3 km il caccia è più forte della batteria a 30 ed è lui la minaccia principale.

**La striscia segue il valore.** `prove_cockpit.cpp`, «cockpit: gli strumenti seguono i valori», voce «SPO-15 nella
striscia»: col rilevamento a −80° il disegno cambia nella zona della striscia della vista sensore.

**I due toni esistono.** `prove_danno.cpp`, «suoni: tutti i file si leggono, tutti hanno la licenza scritta; gli eventi
nascono da quel che succede»: `spo_scoperta` e `spo_aggancio` sono fra i file.

**Il Relyef si sente davanti.** `prove_rotta.cpp`, «Relyef: il lobo davanti si sente, spento o di coda no, e
l'identificazione mette la batteria in allerta col suo ritardo». A 20 km a ovest della Wasserkuppe, 2000 m sopra il
terreno, prua est, 236 m/s. Col SUO spento, 5 s: `sentito_s == 0`. Acceso, 8 s: `sentito_s > 5`, identificato,
`cosa == "il Relyef"`; l'allerta **non** c'è subito, c'è dopo altri 25 s. Di coda, 20 km a est, 10 s: niente.

Svolto a mano: a 20 km la stazione sta pochi gradi sotto l'avanti dell'aereo (meno di 2000 m di dislivello su 20 km,
quindi meno di 6°): dentro i 15° del lobo attorno all'asse, che è 5° sotto l'avanti. Nel lobo il Relyef si sente fino a
40 km. Di coda la stazione è nel `dietro_db` (−40 dB): 0,4 km.

**Il punto di due stazioni.** `prove_rotta.cpp`, «Relyef: due ascoltatori fanno il punto, e la batteria si muove senza
scoperta di PAR e CWAR; spento resta a riposo». Da 50,52 N 10,55 E, a 600 m, prua 268°, 120 s: col SUO `punto_esm`
vero e batteria mossa; senza, né l'uno né l'altra.

**Nel debriefing.** `prove_carta.cpp`, «debriefing: il Relyef ascoltato si legge nella cronologia e nelle osservazioni;
senza Relyef no».

**POT.RID.** `prove_pannelli.cpp`, «cockpit col mouse: POT.RID, REG., il modo del calcolatore e la sequenza dei serbatoi
(0.72.4)»: la leva alzata dà `radar_meteo_ridotto()`, abbassata no.

**Esempio svolto a mano: la scala di un HPI.** HPI a 125 W, 39,5 dBi, 10 GHz, Beryoza a 0 dBi con 3 dB di perdite e
soglia −60 dBm.
`P_r(20 km) = 51,0 + 39,5 + 0 − 3 + 20·log10(0,02998 / (4π·20 000)) = 87,5 − 138,5 = −51,0 dBm`;
`livello = −51,0 + 60 = 9,0 dB`, quindi `⌊9/3⌋ + 1 = 4` spie. A 5 km il livello è 21 dB: 8 spie.

**Il radar meteo dei civili (0.94.0).** `engine/test/prove_civili_094.cpp` (capitolo E5, §E5.7): «radar meteo: i tipi del
calendario, il seme, il settore, la passata, la portata sul fascio e sui lobi» (fuori dal volo); «radar meteo nel volo»:
davanti a un aereo di linea col radar meteo acceso la Beryoza ha i lampi, senza lettera; dietro no; a regola spenta
niente.

**Esempio svolto a mano: la portata del radar meteo** (§C5.3.10). 10 kW = 70 dBm, 34 dB, Beryoza a 0 dBi con 3 dB di
perdite e soglia −45 dBm, 9,36 GHz (`20·log10(4π f / c) = 51,9 dB`). Sul fascio
`70 + 34 + 0 − 3 − 51,9 − 20·log10(R) ≥ −45`, cioè `20·log10(R) ≤ 94,1`: R ≤ 50,9 km. Sui lobi, 25 dB in meno: R ≤ 2,9 km.

## C5.8 Fonti

- Dossier 06 §6.1 (ricevitore a una via), §6.2–§6.5 (disturbo, J/S, burn-through, home-on-jam), §8.1 (ESM NATO),
  §10.1 (lacune: sensibilità della Beryoza).
- Dossier 02 §4.1 (SPO-15LM), §4.2 (disturbatori), §4.3 (localizzatori), §4.5 (implicazioni per il gioco), §7
  (dotazione proposta), §3.7 (le emissioni proprie si sentono).
- Dossier 22 (radar meteo Groza), dossier 04 §6.3 (che cosa sente la Beryoza nella slice).
- Per il radar meteo degli aerei di linea (0.94.0): dossier 23 §6.1 (banda, potenze di classe, prassi) e §6.13 (che cosa
  ne sente la Beryoza, il CALCOLO delle portate); `docs/09` E10; dati in `data/traffico_aereo/segni_civili.toml`, `[radar_meteo]`,
  riga per riga col grado.
- Visione §5.2 (`docs/00_VISIONE.md`); programma armi, nodo 83 (`docs/07_progetto_armi_e_balistica.md`).
- Dati: `data/sensori/spo15.toml`, `relyef.toml`, `radioaltimetro.toml`, `doppler.toml`, `rsbn.toml`, `radar_meteo.toml`;
  `data/scenari/slice_fulda.toml` (`[[ascolto]]`, `[allerta_esm]`); `data/radar/`.
- Codice: `engine/app/difesa.hpp`, `difesa.cpp` (`DatiBeryoza`, `DatiRelyef`, `Ascoltatore`, `DifesaAerea::ascolta`,
  `DifesaAerea::passo`); `volo_prova.cpp` (`disegna_spo15`, `strumenti`, `emette`, `in_pericolo`);
  `volo_radar_meteo.cpp`; `volo_comandi.cpp` (suoni, interruttori non collegati); `volo_hud.cpp`.
- Volume 1: capitolo 5 (§5.6, §5.7, §5.11), capitolo 6 (§6.3, §6.5), capitolo 2 (§2.6, §2.9), capitolo 11 (§11.6).
- Capitoli di questo volume: C1 e C2 (radar e propagazione), C3 (firme), D4 (contromisure), E4 (difesa aerea e IA).
