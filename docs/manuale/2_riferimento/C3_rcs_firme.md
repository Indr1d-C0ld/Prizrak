# C3 — RCS e firme

*Volume 2, riferimento tecnico. Per l'uso in volo: volume 1, capitolo 5 (§5.1–§5.5) e capitolo 6 (§6.1, §6.6). Che
cosa ne fa un radar è nel C1 (equazione, Pd) e nel C2 (notch, terreno); chi ascolta le vostre emissioni, l'SPO-15 e il
disturbo sono nel C5; chaff e altre contromisure nel D4; il rivestimento danneggiato nell'E1. La forma del Prizrak e la
teoria di Ufimtsev sono nel volume 3, capitoli 2 e 3.*

## C3.1 Cosa simula

La **firma radar** (RCS, σ) è quanto un oggetto riflette verso il radar che lo illumina, in metri quadrati. Quella del
Prizrak dipende da **dove** lo guarda il radar, in azimut e in elevazione nel riferimento dell'aereo, da **che onda** usa
(la banda) e da **che cosa** è aperto o fuori: baie, torretta, carrello, flap, aerofreno, sportello del cannone. Gli altri
aerei del gioco hanno una firma fissa per tipo.

## C3.2 Stato

*Nel gioco*, versione 0.72.7 (8/11/2026); la sonda del rifornimento in volo alla 0.90.0 (2/12/2026; volume 1, capitolo 16); riletto
alla 0.104.0 (15/12/2026).

| Che cosa | Nodo, versione |
|---|---|
| Firma per banda, azimut ed elevazione; picchi a ±48°, ±90°, ±132°; torretta fuori e baie aperte | nodo 4 (3/11/2026) |
| Indicatore di firma sotto l'SPO-15 | nodo 5 |
| Rivestimento danneggiato: la firma raddoppia a ogni colpo | nodo 10, 0.10.0 |
| Sportello del cannone | correzione 0.36.1 |
| Regola FIRMA delle opzioni | nodo 47, 0.47.0 |
| Firme fisse per tipo degli altri aerei | nodo 49, 0.49.0 |
| Carrello, flap e aerofreno nella firma | nodo 56, 0.56.0 |
| Sul bordo fra due righe di una configurazione vale la prima | correzione 0.72.7 |
| Porta laterale aperta (`porta_laterale`) | nodo 81, 0.81.0; dalla 0.90.0 scritta dal generatore |
| Sonda del rifornimento fuori o sportello aperto (`sonda_fuori`), con un fattore per banda | nodo 90, 0.90.0, regola `rifornimento_090` |
| Il cestello strappato rimasto sulla sonda (`cestello_sonda`), in più di `sonda_fuori`, con un fattore per banda | nodo 91, 0.91.0, regola `rifornimento_091` |

Regole: `RegoleVolo::firma` (`engine/app/regole.hpp:91`) moltiplica la σ del Prizrak, da 0,01 a 100; si cambia da
OPZIONI, Volo e Mondo (volume 1, capitolo 2, §2.10), va sul nastro e il debriefing scrive «FIRMA X…». `firma.toml` è lo
stesso per tutti i nastri dal nodo 56. Una regola di compatibilità: `correzioni_0727` (`regole.hpp:28`, fuori dal
nastro), spenta per i nastri < 0.72.7, rimette il calcolo dei bordi di prima (`FirmaRadar::prima_riga`,
`volo_comandi.cpp:121`; capitolo A1, §A1.3.8).

Non ci sono (lacune del formato, §C3.6): la firma asimmetrica (una baia laterale da un lato solo), i piloni e il carico
esterno, il rivestimento danneggiato zona per zona. La sonda c'è dalla 0.90.0 (§C3.4.3). La firma infrarossa è nel C4: quella
del Prizrak c'è dalla 0.82.0, come una classe della tabella degli aerei (§C4.3.7).

## C3.3 Il modello

### C3.3.1 Da dove viene la tabella

La firma del Prizrak è una **PROPOSTA DI GIOCO [B]**: nessuno ha misurato un aereo che non esiste. La fonte è la tabella
del dossier 01 §7.9, intervalli in m² per settore e banda (VHF 0,15; L 1,3; S 3; C 5,5; X 10; Ku 15 GHz), configurazione
pulita, elevazione ±10°. Lo script `tools/radar/genera_firma.py` la trasforma in `data/aerei/prizrak/firma.toml` con il
metodo del dossier 06 §4.4. **Il file è generato**: non si corregge a mano, si cambia lo script, si guarda la
differenza (`python3 -I tools/radar/genera_firma.py`, che non scrive) e si scrive con `--scrivi aerei/prizrak/firma.toml`. L'8/11/2026 lo script, fatto scrivere in una cartella a parte, ha dato un file
identico a quello della 0.72.6.

**Le configurazioni scritte a mano, fino alla 0.89.** Il nodo 81 aveva aggiunto `porta_laterale` **a mano** in fondo al file generato:
rigenerare il file l'avrebbe persa. Dalla 0.90.0 la scrive lo script, uguale byte per byte, e dopo di lei la configurazione nuova
`sonda_fuori` (§C3.4.3), **in fondo**, così gli indici delle configurazioni di prima non cambiano. Il commento in fondo al file elenca ora
fra i non modellati solo i piloni esterni e la vernice danneggiata zona per zona.

Come lo script costruisce il file (`genera_firma.py`, funzioni `valore_db`, `riga_el0`, `tabella_banda`,
`ampiezza_picco`, `genera`):
1. **Valore di settore** = media geometrica dell'intervallo (0,02–0,05 → 0,032 m²); la dispersione va nella fluttuazione
   (C1), non nel valor medio (dossier 06 §4.4 punto 1).
2. **Bande**: quelle della tabella più **0,75 GHz** (il PAR dell'HAWK), interpolata in dB e in log f fra VHF e L.
3. **Azimut, a elevazione 0**: frontale 0–30°, laterale 60–120°, posteriore 150–180°; fra 30 e 60° e fra 120 e 150° un
   raccordo lineare in dB sulla griglia di 10° (la tabella non dà quei settori).
4. **Elevazione**: le righe da −10° a +10° sono quelle di elevazione 0; oltre ±30° σ = frontale × 5,5 in tutti gli
   azimut (5,5 è la media geometrica di «×3–10 rispetto al frontale»); fra 10° e 30° lineare in dB. Sopra e sotto sono
   simmetrici: il dossier non li distingue.
5. **Picchi**: l'ampiezza di ciascuno è scelta perché base più picco, al centro del picco e a elevazione 0, diano la
   media geometrica della tabella (a 0,75 GHz al traverso: 2,3 + 17,9 = 20 m²).
6. **Configurazioni**: fattori per settore, uguali in tutte le bande salvo l'aerofreno (§C3.3.5).

### C3.3.2 Il formato

| Chiave | Che cosa | Valori |
|---|---|---|
| `bande_ghz` | le bande della tabella | 0,15; 0,75; 1,3; 3,0; 5,5; 10; 15 |
| `az_deg` | azimut dal muso, 0 = di fronte, 180 = di coda | 0, 10, …, 180 (19 valori) |
| `el_deg` | elevazione nel riferimento dell'aereo, positiva = radar sopra | −90, −60, −30, −20, −10, 0, 10, 20, 30, 60, 90 |
| `base_dbsm[banda][el][az]` | la base, in dBsm (dB rispetto a 1 m²) | 7 × 11 × 19 valori |
| `[[picchi]]` | lobi dei bordi allineati: `az_deg`, `larghezza_deg`, `el_larghezza_deg`, `dbsm` per banda | 3 |
| `[[configurazioni]]` | `nome`, settore `az_deg` e `el_deg`, `db` per banda | 21 righe, 8 nomi |
| `swerling` | il modello di fluttuazione | 1, **non letto** dal motore (C1, §C1.3.2) |

Il formato è in `data/radar/FORMATO.md`; lo legge `FirmaRadar::carica` (`radar.cpp:168–207`), che controlla le dimensioni
e si ferma con un errore se non tornano.

### C3.3.3 Come si calcola σ

`FirmaRadar::sigma` e `FirmaRadar::sigma_banda` (`engine/nucleo/src/radar.cpp:236–283`), la stessa sequenza di
`tools/radar/modello.py`, `Firma.sigma`:

1. **Simmetria.** `az ← |az| mod 360`, e se supera 180° si prende 360° − az: destra e sinistra sono uguali. `el` si
   tiene fra −90° e +90°.
2. **Base**, in ogni banda. In azimut una spline di **Catmull-Rom** sulla griglia di 10°, con l'estensione speculare ai
   bordi (v(−1) = v(1), v(n) = v(n−2), cioè −10° vale come +10° e 190° come 170°):

       p(t) = ½ · (2p₁ + (−p₀ + p₂)·t + (2p₀ − 5p₁ + 4p₂ − p₃)·t² + (−p₀ + 3p₁ − 3p₂ + p₃)·t³)

   con `p₀…p₃` i quattro valori in dBsm attorno e `t` la frazione dell'intervallo. In elevazione, lineare fra le due
   righe vicine. Poi `σ = 10^(dB/10)`.
3. **Picchi**, sommati in potenza:

       σ += 10^(dbsm_k/10) · exp(−½·((az − az_k)/w_k)²) · exp(−½·(el/w_el,k)²)

   `az_k` = 48°, 90°, 132°; `w_k` = 1,7° (gaussiana a −3 dB a ±2°, la «larghezza ±2°» della tabella); `w_el` = 15° per i
   bordi d'attacco e d'uscita, 10° per i fianchi (STIMA [B]).
4. **Configurazioni**: per ogni configurazione attiva vale la **prima** sua riga che contiene (az, el), estremi
   compresi: `σ ×= 10^(db/10)` (`radar.cpp:262–272`). Più configurazioni si moltiplicano. Fino alla 0.72.6 valevano
   tutte le righe che contenevano la direzione: sul bordo fra due righe se ne applicavano due (§C3.6).
5. **Frequenza**: si calcola σ nelle due bande vicine `f_k`, `f_k+1` e si interpola in dB e in log f:

       t = log10(f / f_k) / log10(f_k+1 / f_k)
       σ = 10^(((1 − t)·dB(σ_k) + t·dB(σ_k+1)) / 10)

   Sotto 0,15 GHz vale la banda di 0,15, sopra 15 quella di 15. Il PAR (0,75 GHz), il TPS-43E e il P-37 (3,0), CWAR e
   HPI (10), il GRS 3100 (1,3) cadono su una banda; l'E-3 (3,1), il P-18 (0,16), il P-19 (0,85) e gli altri si
   interpolano.

### C3.3.4 L'aspetto visto da un radar

In `Radar::stima` (`radar.cpp:396–402`), per ogni passaggio:

    u = (radar − bersaglio) / R                       direzione dal bersaglio al radar, nel mondo
    b_x = u · avanti     b_y = u · destra     b_z = u · giù
    az = atan2(b_y, b_x)        el = asin(−b_z)
    σ_vista = firma.sigma(f_radar, az, el, configurazioni) · moltiplica_sigma

`avanti`, `destra`, `giù` sono gli assi del corpo dell'aereo nel mondo (`VoloProva::bersaglio`, `volo_prova.cpp:2994–2996`,
da `Aereo::verso_mondo`): contengono prua, beccheggio **e rollio**. La direzione verso il radar è proiettata su di essi:
l'aspetto è quello vero, nel riferimento dell'aereo. La velocità non c'entra: il notch guarda la rotta sul terreno (C2), la
firma il muso.

**Il rollio in virata** (il «picco in virata» del dossier 01 §7.9 e del dossier 06 §4.4). Con un'inclinazione φ e un radar
all'orizzonte a θ gradi dal muso, `el = asin(sin θ · sin φ)`: il radar dalla parte interna della virata vede il dorso,
quello dalla parte esterna il ventre, con lo stesso valore. Un radar dritto davanti non vede differenze. CALCOLO con
`tools/radar/modello.py`, banda X:

| Inclinazione | Radar a 0° dal muso | a 30° | a 48° | a 60° | a 90° (traverso) |
|---|---|---|---|---|---|
| 0° | 0,032 m² | 0,032 | **1,7** (picco) | 0,55 | **14** (picco) |
| 30° | 0,032 | 0,044 | 0,18 | 0,21 | 0,32 |
| 60° | 0,032 | 0,12 | 0,17 | 0,17 | 0,17 |
| 80° | 0,032 | 0,17 | 0,17 | 0,17 | 0,17 |

Con 30° d'inclinazione verso un radar di fianco il picco dei fianchi sparisce (14 → 0,32 m²); per un radar a 30° dal muso
la firma quadruplica (0,032 → 0,12 m²) con 60°. Anche l'**incidenza** conta: tirando, il muso sale e un radar davanti vi
vede un po' da sotto; fino a 10° le righe sono uguali, a 15° la σ frontale cresce di 1,5 volte, a 20° di 2,3.

### C3.3.5 Le configurazioni nel volo

`VoloProva::bersaglio` (`volo_prova.cpp:2997–3005`) e `VoloProva::firma_configurazione` (`volo_comandi.cpp:470–484`)
accendono i bit delle configurazioni a ogni passo:

| Configurazione (`nome`) | Accesa quando | Codice |
|---|---|---|
| `torretta_fuori` | torretta fuori **o in movimento** (4 s) | `volo_prova.cpp:2997–2998` |
| `sportello_cannone` | sportello aperto anche di poco | `volo_prova.cpp:2999` |
| `baie_aperte` | baie aperte **o in movimento** (2,5 s) | `volo_prova.cpp:3001–3002` |
| `carrello` | carrello non tutto su (`carrello_fuori`) | `volo_comandi.cpp:472` |
| `aerofreno_1`, `_2`, `_3` | aerofreno oltre 5°, 20°, 35°; strappato: il primo gradino | `volo_comandi.cpp:473–477` |
| `flap` | almeno un flap oltre 5° | `volo_comandi.cpp:478` |
| `sonda_fuori` | *dalla 0.90.0*, a regola `rifornimento_090` accesa: lo sportello della sonda aperto anche di poco, **anche con la sonda ancora dentro** (`Sonda::aperta`), come la torretta col moto; resta accesa con lo sportello deformato | `VoloProva::firma_configurazione` (`volo_comandi.cpp`) e `VoloProva::bersaglio` (`volo_prova.cpp`) |
| `cestello_sonda` | *dal nodo 91*, a regola `rifornimento_091` accesa: il cestello strappato è rimasto sulla sonda (`Sonda::cestello_sopra`), fino a terra; si somma a `sonda_fuori`, che resta accesa perché la sonda non rientra | `VoloProva::firma_configurazione` (`volo_comandi.cpp`) |

Il fattore finale è `moltiplica_sigma = Sistemi::moltiplica_sigma() · RegoleVolo::firma` (`volo_prova.cpp:3005`): il
primo è il rivestimento danneggiato, ×2 a colpo fino a ×30 (`data/danni/prizrak.toml`, `moltiplica_sigma` e
`sigma_massima`), e dopo il rappezzo la sua radice per due settimane (`sigma_residua`); il secondo è la regola delle
opzioni. Valgono in tutte le direzioni e in tutte le bande. Il danno è nell'E1, il rappezzo nell'E5.

### C3.3.6 Le firme degli altri

`data/aerei/` ha solo il Prizrak, e `data/modelli/` ha le forme 3D, non le firme. Ogni altro aereo ha una σ **fissa**,
uguale in tutte le direzioni e in tutte le bande: `FirmaRadar::costante(sigma_m2)` (`radar.cpp:211–218`) per ogni tipo
del calendario (`volo_prova.cpp:3401`), assegnata al bersaglio con `BersaglioRadar::firma` (`volo_prova.cpp:3432`, `2591`).
Servono ai radar per il quadro e per la cella (C1, §C1.3.7), e ai caccia del Patto e della NATO come bersagli.

## C3.4 Parametri

### C3.4.1 La firma del Prizrak, riassunta

*Da `data/aerei/prizrak/firma.toml` (generato da `tools/radar/genera_firma.py` dal dossier 01 §7.9), versione 0.72.7,
scritta a mano.* Valori in m², configurazione pulita, CALCOLO con `tools/radar/modello.py`, che il motore riproduce. Tutto
**PROPOSTA DI GIOCO [B]**.

| Da dove lo guarda il radar | 0,15 GHz | 0,75 | 1,3 | 3,0 | 5,5 | 10 | 15 |
|---|---|---|---|---|---|---|---|
| Di fronte, 0–30°, el ±10° | 1,0 | 0,27 | 0,17 | 0,071 | 0,042 | **0,032** | 0,028 |
| 40° (raccordo) | 1,8 | 0,56 | 0,37 | 0,17 | 0,10 | 0,082 | 0,076 |
| Bordi d'attacco, 48° | 5,5 | 3,6 | 3,2 | 1,7 | 1,7 | 1,7 | 1,7 |
| Di fianco, 60–120° fuori dai picchi | 5,5 | 2,3 | 1,7 | 1,0 | 0,55 | 0,55 | 0,55 |
| 85° | 5,8 | 2,6 | 1,9 | 1,2 | 0,73 | 0,73 | 0,73 |
| 88° e 92° | 19 | 11 | 9,5 | 9,2 | 7,4 | 7,4 | 7,4 |
| **Traverso esatto, 90°** | **32** | **20** | **17** | **17** | **14** | **14** | **14** |
| Bordi d'uscita, 132° | 5,5 | 2,8 | 2,2 | 1,7 | 1,7 | 1,7 | 1,7 |
| Di coda, 150–180° | 3,2 | 1,0 | 0,71 | 0,49 | 0,32 | 0,32 | 0,32 |
| Da sotto o da sopra, \|el\| ≥ 30° | 5,5 | 1,5 | 0,95 | 0,39 | 0,23 | 0,17 | 0,15 |
| Di fronte, \|el\| = 20° | 2,3 | 0,63 | 0,41 | 0,17 | 0,099 | 0,074 | 0,066 |
| Al traverso, \|el\| = 20° | 9,0 | 4,3 | 3,4 | 2,8 | 2,2 | 2,2 | 2,1 |

Confronto con il dossier 01 §7.9 (medie geometriche): frontale X 0,032 (0,02–0,05), laterale X 0,55 (0,3–1), traverso
14 (10–20), coda X 0,32 (0,2–0,5). Il dossier 06 §4.4 dà a 0,75 / 3,1 / 5,5 GHz: frontale 0,27 / 0,07 / 0,042; laterale
2,3 / 1,0 / 0,55; traverso 20 / 17 / 14 m²: la verifica li ritrova entro il 3,2% (C1, §C1.4.4).

**La larghezza del picco al traverso**, banda X (S fra parentesi), CALCOLO: 90° 14 m² (17); 91° 12 (15); 92° 7,4 (9,1);
93° 3,4 (4,4); 94° 1,4 (2,0); 95° 0,73 (1,2). Il notch di 15 m/s a 250 m/s copre ±3,4° (C2): dentro c'è tutto il picco.

### C3.4.2 I picchi

| Picco | az_k | Larghezza in az | Larghezza in el | dbsm per banda, da 0,15 a 15 GHz | Fonte | Conf. |
|---|---|---|---|---|---|---|
| Bordi d'attacco | ±48° | 1,7° | 15° | 4,32; 4,24; 3,93; 1,42; 1,86; 1,92; 1,94 | dossier 01 §7.8–§7.9; larghezze STIMA | [B] |
| Derive e fianchi | ±90° | 1,7° | 10° | 14,17; 12,52; 11,93; 12,13; 11,33; 11,33; 11,33 | idem | [B] |
| Bordi d'uscita | ±132° | 1,7° | 15° | 0,34; 0,52; 0,11; −0,09; 1,11; 1,11; 1,11 | idem | [B] |

### C3.4.3 Le configurazioni

*Da `firma.toml`, versione 0.72.7, scritta a mano.* Settori in (|az|, el). **Frontale** = 0–30°, −10…+10°; **laterale** =
30–180°, −10…+10° (coda compresa); **da sotto** = −90…−10°. Fattori uguali in tutte le bande, salvo dove si dice.

| Configurazione | Settore | Fattore | Fonte | Conf. |
|---|---|---|---|---|
| `baie_aperte` | frontale | ×10 (+10 dB) | dossier 01 §7.9 | [B] |
| | laterale e da sotto, 30–180° fino a +10° | ×55 (+17,4 dB) | dossier 01 §7.9 (×30–100) | [B] |
| | da sotto, 0–30° | ×55 | idem | [B] |
| `torretta_fuori` | frontale | ×1,3 (+1,14 dB) | concept 02 §2 e §8 | STIMA [B] |
| | laterale | ×1,5 (+1,76 dB) | idem | STIMA [B] |
| | da sotto, tutti gli azimut | ×5 (+7 dB) | idem | STIMA [B] |
| `carrello` | frontale; da sotto, tutti gli azimut | ×55 | dossier 01 §7.7, §7.9 (×30–100) | [B] |
| `aerofreno_3` (oltre 35°) | 0–40°, ±10° | da +3 dB (0,15 GHz) a +10 dB (5,5 GHz e oltre) | dossier 25 §P1, CALCOLO a 50° | STIMA [B] |
| | da sopra, 0–60°, +10…+90° | da +6 a +15 dB | idem | STIMA [B] |
| | 40–120°, ±10° | da +1 a +3 dB | idem | STIMA [B] |
| | 120–180°, −10…+50° | da +1 a +5 dB | idem | STIMA [B] |
| `aerofreno_2`, `_1` | gli stessi settori | due terzi, un terzo dei dB del terzo gradino | nodo 56 | STIMA [B] |
| `flap` (oltre 5°) | 0–60°, −90…+10° | ×2,5 (+4 dB) | dossier 25 §P9 | STIMA [B] |
| | 120–180°, −90…+10° | ×2 (+3 dB) | idem | STIMA [B] |
| `sportello_cannone` | 0–60°, −10…+90° | ×4 (+6 dB) | dossier 01 §7.9 (+0,1–0,5 m²), tradotto in fattore | STIMA [B] |
| `porta_laterale` (dalla 0.81.0) | 0–30°, ±10°; 30–180° e 0–30° da sotto | ×2 (+3 dB); ×7 (+8,45 dB) | dossier 01 §7.9 (×5–10); capitolo D3, §D3.4 | STIMA [B] |
| `sonda_fuori` (dalla 0.90.0) | 0–60°, −10…+90° | **per banda**: +0,79 / +2,40 / +3,33 / +5,83 / +7,57 / **+8,65** / +9,07 dB a 0,15 / 0,75 / 1,3 / 3 / 5,5 / 10 / 15 GHz (×1,2 in VHF, ×7,3 in banda X) | dossier 01 §7.9 (+0,1–0,3 m² frontali); +0,2 m² tradotti in 1 + 0,2 / σ_frontale della banda | STIMA [B]; il fattore è CALCOLO |
| `cestello_sonda` (dal nodo 91), in più di `sonda_fuori` | 0–60°, −10…+90° | **per banda**: +0,35 / +0,84 / +1,03 / +1,37 / +1,50 / **+1,56** / +1,58 dB a 0,15 / 0,75 / 1,3 / 3 / 5,5 / 10 / 15 GHz | `docs/11` §6.5: il +0,2 m² della sonda ×1,5 = +0,3 m²; il fattore in più (1 + 0,3 / σ) / (1 + 0,2 / σ) sulla base frontale della banda; ultima configurazione del file, dal generatore | il ×1,5 STIMA; il fattore CALCOLO |

**La sonda** (*dalla 0.90.0*; capitolo E5, §E5.3.16; volume 1, capitolo 16, §16.3). Il dossier 01 §7.9 dà +0,1–0,3 m² frontali [B],
senza fonte; il gioco prende 0,2 m² e, poiché il formato ha solo fattori, lo traduce per ogni banda in 1 + 0,2 / σ_frontale di quella
banda (CALCOLO, in `genera_firma.py`): pesa molto dove la firma frontale è piccola (banda X, base 0,032 m²: ×7,3) e poco dove è grande
(VHF, base 1 m²: ×1,2). Settore come lo sportello del cannone; da sotto la copre il muso (STIMA). Di fronte in banda X la distanza di
scoperta cresce di 7,3^¼ ≈ **1,65** volte (`R ∝ σ^¼`, C1; non volato).

Esempi in banda X, CALCOLO: baie aperte al traverso 774 m² invece di 14; di fianco 30 invece di 0,55; torretta fuori da
sotto 0,87 invece di 0,17; carrello di fronte 1,7 invece di 0,032; baie e torretta insieme da sotto ×274; aerofreno tutto
aperto di fronte 0,32 e da sopra 5,5 m².

### C3.4.4 Le firme degli altri velivoli

*Da `data/traffico_aereo/rete.toml` e `militari.toml`, chiave `sigma_m2`, versione 0.72.7, scritta a mano.* Fisse, in m².
I civili: «il punto medio del dossier 23 §6.6, STIMA [B]» (commento di `rete.toml`); i militari: STIMA.

| Civili | σ | Militari NATO | σ | Militari del Patto | σ |
|---|---|---|---|---|---|
| B747-200 | 90 | E-3 | 100 | Mi-8 | 20 |
| A300, DC-10, L-1011 | 75 | RC-135 | 80 | An-26 | 20 |
| A310 | 60 | C-130, C-160 | 40 | Su-24 | 15 |
| Il-62, DC-8F | 55 | F-15 | 25 | Mi-24 | 15 |
| B727, Tu-154 | 30 | A-10 | 20 | Su-17 | 8 |
| Il-18 | 22 | F-4 | 15 | MiG-23, MiG-27 | 6 |
| B737, DC-9, MD-82, BAC 1-11, Tu-134 | 15 | Tornado, UH-1 | 8 | MiG-21 | 3 |
| F28 | 12 | F-16, AH-1 | 5 | | |
| F27 | 10 | OH-58, PAH-1 | 3 | | |
| Cessna 172 | 2 | | | | |

Per confronto, il dossier 01 §7.10 dà di fronte, in banda X: MiG-29 3–5 m², Su-27 10–15, F-15 10–25, F-16C circa 1,2,
F-117A 0,001–0,003; il Prizrak, proposta, 0,02–0,05.

## C3.5 Cosa si sente in gioco

- **Di fronte o di traverso, mai a metà.** Fra 40° e 85° mostrate 0,1–2 m² in banda X, da tre a sessanta volte il
  frontale, e siete fuori dal notch. Al traverso esatto il picco è grande ma dentro il notch dei radar con filtro (C2).
- **I picchi sono stretti.** Due gradi d'errore al traverso dimezzano il picco, cinque lo tolgono quasi tutto: è la
  finestra in cui non siete né nascosti dal notch né piccoli.
- **Le onde lunghe vi vedono.** In VHF il P-18 vi vede di fronte come voi vedreste un caccia di lato: 1 m². Il P-18 vi trova
  di fronte a 165 km, il CWAR a 22 (C1, §C1.4.3).
- **In virata mostrate il ventre** a chi sta di lato o di sbieco, non a chi sta davanti. Inclinarsi di 30° verso un radar
  che vi guarda di fianco toglie il picco dei fianchi; inclinarsi di 60° con un radar a 30° dal muso quadruplica la firma.
- **Aprire costa.** Le baie aperte fanno di un aereo stealth un aereo qualunque: 774 m² al traverso, 0,32 di fronte. La
  torretta pesa poco di lato e molto da sotto (×5). Apritele tardi e chiudetele presto; il tempo di movimento conta già
  come aperto (volume 1, §5.2 e §6.6).
- **La pagina RCS** (`4`) mostra la rosa in banda X con tutte le configurazioni e il rivestimento, e la σ verso i quattro
  radar accesi più vicini; l'indicatore sotto l'SPO-15 solo baie, torretta e rivestimento (volume 1, §5.4).

## C3.6 Limiti noti

- **La tabella è una proposta.** Tutti i valori sono [B]; il metodo (media geometrica, dB, log f) è una scelta del
  dossier 06 §4.4.
- **Swerling 1 ovunque.** Il dossier 06 §1.5 propone SW3 vicino ai picchi; `swerling = 1` nel file e il motore non lo
  legge (C1, §C1.6). *Discordanza con il dossier 06 §1.5.*
- **Torretta e sportello come fattori.** Il dossier 01 §7.9 li dà come addendi (+0,2–0,5 m² frontale-inferiore la torretta,
  +0,1–0,5 m² frontale lo sportello); il formato ha solo fattori. La torretta segue il concept 02 (×1,3 / ×1,5 / ×5), lo
  sportello è ×4: di fronte in banda X porta 0,032 a 0,13 m². *Discordanza con il dossier 01 §7.9, voluta e scritta nel
  file.*
- **Mancano**, lacune del formato (commento in fondo a `firma.toml`): la baia laterale aperta da un lato solo (il formato è
  simmetrico), i piloni e il carico esterno, la vernice danneggiata per zona. Fino alla 0.89 il commento elencava ancora la sonda e il
  «portello del cannone» fra i non modellati; dalla 0.90.0 il generatore lo scrive giusto (lo sportello c'è dalla 0.36.1, la sonda dalla
  0.90.0).
- **La sonda come fattore.** Il dossier la dà come addendo (+0,1–0,3 m² frontali); il formato ha solo fattori, e il fattore per banda è
  esatto solo sulla base frontale: dove la firma pulita è già più alta (verso i 30° e da sopra) la sonda conta in proporzione, quindi
  più di 0,2 m². È una conseguenza del formato, come per lo sportello del cannone; il fattore e il suo perché sono scritti nel file.
- **Configurazioni ai bordi dei settori, fino alla 0.72.6.** Il motore applicava **tutte** le righe di una
  configurazione che contenevano (az, el), mentre `tools/radar/README.md`, il commento di `firma.toml` e `modello.py`
  applicano solo la prima. Sui bordi condivisi non era lo stesso: a az = 30° esatti, fra −10° e +10°, le baie aperte
  valevano ×10 · ×55 = ×550, e a az = 120° esatti fra −10° e +10° l'aerofreno contava due righe. Si vedeva sulla rosa
  della pagina RCS e dell'indicatore, che campiona proprio az = 30°, 60°, …, a el −5° (`volo_prova.cpp:4634`,
  `volo_mfd.cpp:1568`): con le baie aperte i settori a ±30° mostravano 17 m² in rosso invece di 0,32 in giallo. Dalla
  0.72.7 vale la prima riga, come negli strumenti: ×10 a 30°, la riga da 40° a 120° per l'aerofreno a 120°. Nessuna
  direzione resta scoperta, nemmeno a 180° e a ±90°. I nastri di prima lo rifanno come allora (`correzioni_0727`).
- **I salti ai bordi dei settori.** Le configurazioni cambiano di colpo ai bordi (a 30°, a ±10° d'elevazione): il commento
  di `firma.toml` dice che il motore «può raccordarlo di qualche grado», ma non lo fa.
- **Le altre firme sono sfere.** Nessun aspetto, nessuna banda: un 747 vale 90 m² di fronte e di lato, in VHF e in banda X.
- **Le viste di cabina approssimano l'aspetto.** L'indicatore e la pagina RCS calcolano la σ verso i radar con l'azimut
  dalla prua e l'elevazione meno il beccheggio, **senza il rollio** (`volo_prova.cpp:4659–4661`, `volo_mfd.cpp:1598–1600`);
  la simulazione usa gli assi veri. In virata il numero mostrato non è quello che vede il radar.
- **La regola FIRMA non è uguale dappertutto.** La simulazione, l'indicatore e i cerchi della carta F3 moltiplicano per
  `RegoleVolo::firma`; la pagina RCS no (`volo_mfd.cpp:1568`, `1488`). Con la regola di serie (×1) non cambia niente.
- **I cerchi della carta F3 e della pagina CART** usano la σ con gli assi veri ma **senza configurazioni**
  (`disegna_carta`, `volo_prova.cpp:4847`; `disegna_mfd_carta`, `volo_prova.cpp:4959`): baie, torretta e carrello non li
  allargano. Il cerchio della pagina PIAN invece passa per `Radar::stima` e le conta (`volo_mfd.cpp:1186`).

## C3.7 Casi di prova

**`tools/radar/verifica.py`** (tabella completa nel C1, §C1.4.4), sezione «Firma del Prizrak»: a 0,75 GHz 0,271 / 2,323 /
20,19 m² (frontale, laterale a 75°, traverso); a 3,1 GHz 0,0687 / 0,968 / 17,14; a 5,5 GHz 0,0425 / 0,548 / 14,13; da sotto
(el −60°) 5,48 volte il frontale in VHF, S e X; in banda S baie aperte ×10 di fronte e ×54,8 di lato e da sotto, carrello
×54,8, torretta ×5 da sotto e ×1,5 di lato. E le portate del PAR con le configurazioni: baie aperte di fronte 93,6 km,
carrello 143,2 km, torretta fuori a 75° 99,7 km (`R ∝ σ^¼`).

**`engine/test/prove_radar.cpp`**
- «firma: costante, simmetria e interpolazione»: una firma costante di 2 m² vale 2 m² a 30°; −30° e 30°, 330° e 30° danno
  lo stesso valore.
- «firma: sul bordo fra due righe di una configurazione ne vale una sola, la prima (0.72.7)»: baie aperte in banda X,
  +10 dB a 30°, −30° e 330° con el 0°, a 20° e a 30° con el −10°; +17,386 dB a 30° con el −50°, a 30,1°, a 180° e a el
  −90°; nessun effetto sopra i 10°. Su tutta la griglia a passi di 5° il fattore è sempre uno dei due, mai la somma. Con
  `prima_riga(false)`, come i nastri di prima, a 30° torna +27,386 dB (×550).

**`engine/test/prove_configurazione.cpp`**
- «firma: sale coi gradini dell'aerofreno, di fronte e da sopra; da sotto niente»: in banda X, di fronte, i tre gradini
  crescono e il terzo vale **+10 dB** (entro il 5%); a el −45° il terzo gradino non cambia niente.
- «configurazione nel volo: la firma sale, i tasti funzionano, il nastro sa dov'è»: col carrello che scende i bit di
  `BersaglioRadar::configurazioni` cambiano.

**`engine/test/prove_rifornimento_090.cpp`** (0.90.0)
- «0.90: «sonda_fuori» è in fondo alla firma; di fronte in banda X vale ×7, in VHF ×1,2; da sotto e da dietro niente»: l'indice è
  quello dopo `porta_laterale` (gli altri non cambiano); la distanza di scoperta di fronte cresce di circa 1,65 volte.
- «0.90: la sonda nel volo: la leva e il tasto, la firma accesa già a sportello aperto, la resistenza solo fuori; regola spenta,
  niente».

**`engine/test/prove_rifornimento_091_volo.cpp`** (0.91.0)
- «0.91: il cestello strappato resta sulla sonda: la sonda non rientra, la firma resta alta, la cisterna chiude»: con la sonda fuori
  e il cestello sopra, `cestello_sonda` c'è, e in banda X di fronte la σ è più di 1,2 volte quella della sola sonda fuori.
- «0.91: i contatti forzati in es17 …»: col cestello strappato nel volo, `cestello_sonda` resta accesa fino a terra.

**`engine/test/prove_sistemi.cpp`**, «sistemi: il rivestimento, la torretta, le baie»: due colpi al rivestimento portano
`moltiplica_sigma` a **4** e la σ della stima del primo radar a 4 volte quella di prima; l'indicatore e la pagina RCS
cambiano; dodici colpi si fermano a **30**.

**`engine/test/prove_awacs.cpp`**, «E-3: il radar del dossier 06 §9.3 contro il Prizrak a 100 m…»: in volo orizzontale, con
l'E-3 a ovest a circa 205 km, la σ a 3,1 GHz vale **0,069 m²** di fronte (prua 270°) e **0,97 m²** con l'E-3 a 110° dal
muso (prua 20°): `Radar::stima` ritrova la tabella attraverso gli assi del corpo.

**Esempio svolto a mano** (§C3.3.3). Banda X, az 0°, el −15°: le righe −10° e −20° valgono −15,0 e −11,3 dBsm (0,032 e
0,074 m²); a metà, −13,15 dBsm = **0,048 m²**, 1,5 volte il frontale: è l'incidenza di 15° di §C3.3.4.

## C3.8 Fonti

- Dossier 01 §7.8 (forme e RAM), §7.9 (la tabella e le configurazioni), §7.10 (il confronto).
- Dossier 06 §1.5 (Swerling), §4.1–§4.4 (RCS, frequenza, cavità, come interpolare la tabella), §9.3.
- Dossier 25 §P1 e §P9 (aerofreno e flap); concept 02 §2 e §8 (torretta); dossier 16 §4.7 (il rivestimento colpito);
  dossier 23 §6.6 (le sezioni degli aerei di linea).
- Codice: `engine/nucleo/src/radar.cpp` (`FirmaRadar::carica`, `sigma`, `sigma_banda`, `costante`; `Radar::stima`);
  `engine/app/volo_prova.cpp` (`VoloProva::bersaglio`, `disegna_firma`, `disegna_carta`), `volo_comandi.cpp`
  (`firma_configurazione`), `volo_mfd.cpp` (`pagina_rcs`), `sistemi.hpp`, `regole.hpp`.
- Dati: `data/aerei/prizrak/firma.toml` (generato), `data/radar/FORMATO.md`, `data/danni/prizrak.toml`,
  `data/traffico_aereo/rete.toml` e `militari.toml`.
- Strumenti: `tools/radar/genera_firma.py`, `modello.py`, `README.md`, `verifica.py`.
- Per la sonda (0.90.0): dossier 01 §7.5 e §7.9, dossier 34 §6; progetto `docs/11_progetto_rifornimento_in_volo.md` §5.2.
