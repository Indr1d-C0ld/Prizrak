# C2 — Propagazione, terreno, clutter, Doppler

*Volume 2, riferimento tecnico. Per l'uso in volo: volume 1, capitolo 5 (§5.5, il notch) e capitolo 6 (§6.2, §6.4.1).
L'equazione radar e la Pd sono nel C1; la firma nel C3; il meteo che fa piovere nell'E2; il terreno e i suoi dati
nell'E3.*

## C2.1 Cosa simula

Prima di chiedersi quanto eco tornate, un radar deve potervi **vedere**: la Terra è curva, le colline coprono, il fascio
ha un limite in alto e in basso. Poi deve potervi **distinguere dal suolo**: quasi tutti i radar del gioco scartano gli
echi che non si avvicinano né si allontanano abbastanza, e chi vola di traverso sparisce. Infine la **pioggia** toglie
segnale e aggiunge un'eco sua, soprattutto alle onde corte.

## C2.2 Stato

*Nel gioco*, scritto alla 0.72.6 (8/11/2026), riletto alla 0.104.0 (15/12/2026).

| Che cosa | Stato | Nodo, versione |
|---|---|---|
| Orizzonte con la Terra di raggio 4/3 e mascheramento del terreno lungo la linea di vista | nel gioco | nodo 4 |
| Limiti di elevazione del fascio, cono di silenzio | nel gioco | nodo 4; nella bolla dal nodo 8 |
| Notch Doppler e velocità cieca MTI, a soglia | nel gioco | nodo 4 |
| Crateri nella linea di vista | nel gioco | correzione 0.43.1 |
| Attenuazione della pioggia (ITU-R P.838) | nel gioco | nodo 39, 0.39.0 |
| Eco di volume della pioggia | nel gioco | nodo 40, 0.40.0 |
| Notch sulla velocità rispetto al suolo per un radar che vola (APY-2) | nel gioco | nodo 72, 0.72.0 |
| Caccia senza vista in basso: APQ-120 sugli F-4F, al posto dell'APG-63 | nel gioco | correzione 0.72.6 (regola `correzioni_072`) |
| Clutter del terreno e del mare | **non modellato** | — |
| Multipath, diffrazione oltre le creste, condotti, gas atmosferici | **non modellati** | — |
| Velocità cieche multiple degli MTI, risposta continua del filtro | **non modellate** | — |

Regole di compatibilità: `correzioni_072` (0.72.6) rimette l'APG-63, che guarda in basso, sugli F-4 dei nastri < 0.72.6;
`awacs` (0.72) toglie l'E-3 dai nastri < 0.72 (`engine/app/regole.hpp`). Nessuna regola cambia la geometria o il notch.

## C2.3 Il modello

Codice in `engine/nucleo/src/radar.cpp`. La visibilità e il notch si decidono in `Radar::stima` (`radar.cpp:387–418`),
la stessa funzione del passaggio vero e della bolla (C1, §C1.3.8–C1.3.9).

### C2.3.1 La Terra di raggio 4/3 e l'orizzonte

L'atmosfera standard curva i raggi verso il basso; si tiene conto di questo con una Terra più grande, di raggio
`k·a = 4/3 · 6371 km = 8495 km` (`RAGGIO_EFFICACE`, `radar.cpp:19`; dossier 06 §2.1, [A]). Su un terreno liscio
l'orizzonte fra un'antenna a quota `h_r` e un bersaglio a quota `h_t` (metri sul suolo) è

    d = √(2·k·a·h_r + h_r²) + √(2·k·a·h_t + h_t²)   ≈ 4,12 · (√h_r + √h_t)  km

Il motore non usa questa formula: la ottiene dalla linea di vista (§C2.3.2), che aggiunge il rigonfiamento della Terra
a ogni campione. Su terreno piatto le due cose coincidono (prova di §C2.7).

Orizzonte su terreno liscio, CALCOLO a mano con la formula; l'antenna è `h_antenna_m` del file del radar. Sui rilievi il
sito conta più dell'antenna: la Wasserkuppe è a 950 m.

| Antenna | Prizrak a 30 m | 100 m | 300 m | 1000 m |
|---|---|---|---|---|
| CWAR e HPI, 3 m | 30 km | 48 km | 79 km | 138 km |
| PAR, 4 m | 31 km | 50 km | 80 km | 139 km |
| 1S91 e 1S32, 6 m | 33 km | 51 km | 82 km | 140 km |
| TPS-43E e P-19, 8 m | 34 km | 53 km | 83 km | 142 km |
| P-18, 10 m | 36 km | 54 km | 84 km | 143 km |
| P-37, 12 m | 37 km | 56 km | 86 km | 145 km |
| GRS 3100 e AVIA-B, 30 m | 45 km | 64 km | 94 km | 153 km |
| E-3, 9150 m | 417 km | 436 km | 466 km | 525 km |

### C2.3.2 Il terreno lungo la linea di vista

`Radar::linea_di_vista` (`radar.cpp:360–385`), la marcia del raggio del dossier 06 §2.2 ([A]):
1. si divide la distanza al suolo `D` in `n = max(2, D / (0,75 · lato))` tratti: con la griglia di 90 m, un campione
   ogni **67,5 m** (2960 campioni a 200 km);
2. a ogni campione, alla distanza `d1` dal radar e `d2 = D − d1` dal bersaglio, si confrontano la quota della retta
   radar–bersaglio e l'altezza efficace del suolo:

       h_eff = quota_griglia(x, y) + d1 · d2 / (2 · k · a)

   dove `quota_griglia` è il terreno bilineare dei dati, senza crateri. Se in un solo campione il suolo sta sopra la
   retta, il bersaglio è nascosto;
3. poi i **crateri** (`Terreno::timbri`), che sono più piccoli del passo: solo quelli che la linea attraversa entro 1,5
   diametri, campionati a un sedicesimo del diametro con la quota vera (griglia più crateri). È la correzione 0.43.1.

Il rigonfiamento `d1·d2/(2ka)` vale 147 m a metà di 100 km e 2,5 km a metà di 410 km: è lui a fare l'orizzonte.

L'antenna sta a `z_suolo + h_antenna` (`radar.cpp:288`), dove `z_suolo` è la quota dell'elemento del sito posato sul
terreno. I radar in volo (E-3, caccia) hanno la quota dell'aereo (`Radar::posiziona`). Il bersaglio è un punto: la sua
quota è quella del baricentro.

La visibilità è **sì o no**: non c'è diffrazione oltre la cresta (§C2.6).

### C2.3.3 I limiti di elevazione del fascio

Nello stesso passaggio (`radar.cpp:394–395`) il bersaglio deve stare dentro la copertura in elevazione del radar:

    el = asin(Δz / R)          el_min ≤ el ≤ el_max

- `Δz`: quota del bersaglio meno quota dell'antenna; `R`: distanza obliqua (C1);
- `el` si misura dall'orizzontale locale, nel piano del teatro (senza la curvatura); per un radar che vola, dall'orizzonte,
  non dall'assetto dell'aereo: il naso del caccia orienta solo il settore in azimut;
- `el_min_deg`, `el_max_deg` dal file del radar (tabella di §C2.4).

Ne vengono due buchi:
- **Il cono di silenzio** sopra il radar: un bersaglio a quota `H` sopra l'antenna è invisibile entro `H / tan(el_max)`
  al suolo. Con `el_max` 30° (PAR) a 5000 m sono 8,7 km; con 20° (CWAR, TPS-43E) 13,7 km.
- **Il buco sotto**: un radar su un crinale, più alto del bersaglio di `H`, non lo vede entro `H / tan(|el_min|)`. Con
  `el_min` −1°, 500 m sotto, sono 28,6 km.

La bolla (C1, §C1.3.9) li calcola una volta per tutte le direzioni, perché a quota costante dipendono solo dalla distanza.

### C2.3.4 La vista in basso dei caccia

Il clutter del suolo **non è modellato** (§C2.3.7). La differenza fra un radar di caccia che guarda in basso e uno che non
ci riesce sta tutta in due chiavi del file:
- **con il Doppler** (`elaborazione = "pd"`: APG-63, AWG-12; o `"mti"`: Sapfir-23): `el_min` larga (−30°, −10°). Vedono
  sotto di sé, ma hanno il notch (§C2.3.5);
- **senza** (`elaborazione = "nessuna"`: RP-21, APQ-120): `el_min` = **−2°**. Niente notch, ma niente sotto i 2° dal loro
  orizzonte: è il modo del gioco di dire che contro il suolo l'eco si perde nel clutter (dossier 04 §3.3, dossier 11:
  «APQ-120 non Doppler, quasi cieco verso il basso»; dossier 23 §3.16 per l'RP-21).

Un caccia senza vista in basso vi trova solo se vola quasi alla vostra quota. Esempio, CALCOLO a mano: un F-4F con
l'APQ-120 vi vede di fronte a 14 km (C1, §C1.4.3); entro 14 km i 2° sono 490 m di dislivello. Se vola più di 490 m sopra di
voi, non vi vede mai; a 3000 m sopra, la linea dei 2° passa a 86 km, ben oltre la sua portata.

**Correzione 0.72.6.** Fino alla 0.72.5 gli F-4 di Neuburg, Wittmund e Wildenrath avevano l'APG-63 dell'F-15, Doppler, con
`el_min` −30°. Dalla 0.72.6 gli F-4F della Luftwaffe hanno l'APQ-120 semplificato, a impulsi e senza vista in basso; i
Phantom FGR.2 della RAF l'AWG-12, Doppler, che guarda in basso ma ha la metà della portata dell'APG-63
(`data/radar/apq120.toml`, `awg12.toml`; `ReazioneAerea::carica`, `caccia.cpp:44–64`). Per i nastri di prima vale la chiave
`radar_fino_alla_0_72_5` di `data/traffico_aereo/militari.toml`.

### C2.3.5 Il notch Doppler e la velocità cieca

Un radar che toglie il suolo con il Doppler, o con un MTI (indicatore di bersagli mobili), toglie anche chi ha la stessa
velocità radiale del suolo, cioè quasi zero (dossier 06 §3.2 e §3.4, [A] la fisica, [B] le soglie). Il gioco usa per tutti
la stessa regola a soglia (`radar.cpp:403–405`):

    v_r = (v_x·Δx + v_y·Δy + v_z·Δz) / R
    nel notch  se  elaborazione ≠ "nessuna"  e  |v_r| < v_min

- `v_r`: velocità radiale del bersaglio, in m/s, lungo la linea radar–bersaglio;
- `(v_x, v_y, v_z)`: velocità del bersaglio **rispetto al suolo**. Per il Prizrak è la velocità rispetto all'aria più il
  vento orizzontale (`VoloProva::bersaglio`, `volo_prova.cpp:2988–2992`): è il Doppler del suolo che il filtro toglie;
- `(Δx, Δy, Δz)`, `R`: dal radar al bersaglio;
- `v_min`: `v_min_ms` del file, la semiampiezza del notch o la velocità minima rilevabile dell'MTI;
- la velocità del radar **non entra**: per l'E-3 e per i caccia vale la velocità del bersaglio rispetto al suolo, come
  chiede il dossier 06 §3.4 («calcolare `v_r` del bersaglio rispetto al terreno»).

Nel notch la SNR resta 0 e la Pd è 0, qualunque sia la firma; resta solo il secondario, per chi risponde (C1, §C1.3.7). Le
quattro elaborazioni (`Elaborazione`, `radar.hpp:20`):

| `elaborazione` | Che cosa è | Radar | Nel gioco |
|---|---|---|---|
| `nessuna` | a impulsi senza filtro del suolo | RP-21, APQ-120 | niente notch; `el_min` −2° (§C2.3.4) |
| `mti` | indicatore di bersagli mobili: cancella gli echi fermi | PAR, TPS-43E, P-18, P-19, P-37, GRS 3100, AVIA-B, 1S91, 1S32, Sapfir-23 | notch a soglia; toglie 20 dB all'eco della pioggia |
| `pd` | Doppler a impulsi | APY-2, APG-63, AWG-12 | notch a soglia; toglie 30 dB alla pioggia; cella Doppler (C1) |
| `cw` | onda continua | CWAR, HPI | notch a soglia; toglie 30 dB alla pioggia; cella Doppler, senza distanza (C1) |

**La finestra attorno al traverso.** In volo orizzontale, con il radar alla vostra quota, `v_r = v · cos(az)`, e il notch
è largo `±asin(v_min / v)` attorno al traverso (CALCOLO a mano):

| v_min | 150 m/s | 200 m/s | 250 m/s | 300 m/s |
|---|---|---|---|---|
| 15 m/s | ±5,7° | ±4,3° | ±3,4° | ±2,9° |
| 20 m/s | ±7,7° | ±5,7° | ±4,6° | ±3,8° |
| 25 m/s | ±9,6° | ±7,2° | ±5,7° | ±4,8° |
| 40 m/s | ±15,5° | ±11,5° | ±9,2° | ±7,7° |

Il picco della firma al traverso è largo ±2° (C3): con 15 m/s a 250 m/s sta **tutto dentro** il notch. Basta sbagliare di
4–5° per uscire dal notch col fianco ancora acceso (dossier 06 §9.3).

**Il vento.** Il notch guarda la **rotta sul terreno**, la firma la **prua**. Con vento al traverso le due differiscono
dell'angolo di deriva: 20 m/s di vento laterale a 250 m/s fanno 4,6° (CALCOLO a mano). Per sparire nel notch va messa di
traverso la traccia al suolo, non il muso.

**In salita e in discesa.** `v_z` entra in `v_r`: chi sale o scende verso un radar che lo guarda dall'alto o dal basso
cambia la propria velocità radiale. Con il radar quasi alla stessa quota l'effetto è piccolo.

### C2.3.6 La pioggia

La pioggia è la sola perdita variabile del bilancio e il solo clutter del gioco. Il campo di pioggia (`CampoPioggia`,
`radar.hpp:90–98`) ha un'intensità per tutto il teatro, quella del regime meteo, più i **nuclei** delle celle temporalesche,
cerchi con la loro intensità (`VoloProva::prepara_tempo`, `volo_tempo.cpp:21–35`): il raggio cresce con la vita della
cella, e i mm/h vengono dalla riflettività con la relazione di Marshall-Palmer, `Z = 200 · R^1,6`. Da dove vengono regimi
e celle è nell'E2.

**Attenuazione** (dossier 06 §2.5, ITU-R P.838-3, [A]):

    γ = k(f) · R_p^α(f)                       dB/km, a una via   (gamma_pioggia_db_km, radar.cpp:65–73)
    A = 2·γ(regime)·D + Σ_nuclei 2·γ(nucleo)·min(corda, D)        dB   (CampoPioggia::attenuazione_db, radar.cpp:75–88)
    SNR' = SNR · 10^(−A/10)

- `R_p`: intensità di pioggia in mm/h; `f` in GHz;
- `k`, `α`: dalla tabella del dossier 06 §2.5 a 0,75; 1,3; 3,0; 5,5; 10; 15 GHz, interpolati in log f (log k e α lineari);
  sotto 0,75 GHz valgono quelli di 0,75, sopra 15 quelli di 15;
- `D`: distanza al suolo radar–bersaglio, in km; `corda`: la corda del nucleo tagliata dalla retta radar–bersaglio;
- il 2 è l'andata e ritorno.

**Eco di volume** (dossier 06 §3.1, [M]; il volume e il filtro sono STIMA [B]; `snr_nella_pioggia`, `radar.cpp:100–110`):

    η = 7·10⁻¹² · f⁴ · R_p^1,6                      m²/m³, con R_p nel punto del bersaglio
    L = R · max(fascio_az, 0,3°)                    lato della cella, in m (fascio in radianti)
    eco = η · 0,785 · L² · 150 m                     m²: fascio circolare, 150 m in distanza (un impulso di 1 µs)
    S/C = σ · F_filtro / eco                         F_filtro = 1 (nessuna), 100 (mti), 1000 (pd, cw)
    SNR'' = 1 / (1/SNR' + 1/(S/C))

L'eco cresce con f⁴: la pioggia «brilla» in banda X e quasi sparisce in UHF. E cresce con R², mentre il segnale cala con
R⁴: lontano, nella pioggia, un bersaglio piccolo affoga.

Esempi, CALCOLO a mano con le formule del codice, contro il Prizrak di fronte, pioggia uniforme del regime:

| Radar, distanza | Pd all'asciutto | 1 mm/h | 4 mm/h | 16 mm/h |
|---|---|---|---|---|
| CWAR, 20 km (σ 0,032) | 0,63 | 0,14 | 0,0005 | 0 |
| HPI, 25 km (σ 0,032) | 0,76 | 0,14 | 0,0004 | 0 |
| TPS-43E, 100 km (σ 0,071) | 0,82 | 0,52 | 0,03 | 0 |
| PAR, 40 km (σ 0,27) | 0,79 | 0,79 | 0,78 | 0,72 |

A 4 mm/h su 20 km la banda X perde 2,8 dB di sola attenuazione (−15% di portata), come nel dossier 06 §2.5; il resto lo
fa l'eco. I regimi di `data/scenari/meteo.toml` danno fino a 1,5 mm/h (prefrontale), 0,3 (settore caldo), 6 (fronte
freddo); i nuclei dei temporali molto di più.

### C2.3.7 Che cosa non c'è: clutter del suolo, multipath, diffrazione

- **Clutter del terreno e del mare** (dossier 06 §3.1): nessuna riflettività del suolo, nessun rapporto segnale/clutter
  per cella. Ne fanno le veci il notch dei radar con filtro e l'`el_min` di quelli senza (§C2.3.4). Il PAR dell'HAWK,
  che il file dice «cieco sotto i 5 km per il clutter [M]», nel gioco non lo è.
- **Multipath** (dossier 06 §2.3): niente lobi d'interferenza, niente regione in cui il segnale cala come R⁻⁸. Sul mare e
  sulle pianure lisce, a bassa quota, i radar del gioco vedono più lontano di quelli veri: il caso di prova 1 del dossier
  dà per il PAR, a 100 m sul mare, una traccia a 19 km invece di 38.
- **Diffrazione** oltre le creste (dossier 06 §2.2, `J(ν)` di ITU-R P.526): la visibilità è binaria. I radar metrici, che
  davvero «vedono» un po' dietro le colline, nel gioco non lo fanno.
- **Condotti e anomalie** (§2.4): `k` è sempre 4/3.
- **Gas atmosferici** (§2.5): niente; a 300 km in banda S il dossier stima 2–3 dB andata e ritorno.

## C2.4 Parametri

### C2.4.1 Costanti

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Raggio terrestre efficace | 4/3 · 6 371 000 | m | `RAGGIO_EFFICACE`, `radar.cpp:19` | dossier 06 §2.1, ITU-R P.453 | [A] |
| Passo della linea di vista | 0,75 · lato della griglia (67,5 m) | m | `radar.cpp:362` | dossier 06 §2.2 (100–200 m) | scelta |
| Passo sui crateri | diametro / 16, entro 1,5 diametri | m | `radar.cpp:373–377` | — | scelta |
| Regola del notch | soglia su \|v_r\| rispetto al suolo | m/s | `radar.cpp:403–405` | dossier 06 §3.4, dossier 04 §6.2 | [A] fisica, [B] soglie |
| Coefficienti P.838-3 | k, α a 6 frequenze | — | `radar.cpp:67` | dossier 06 §2.5 | [A] |
| Clutter della pioggia | η = 7·10⁻¹²·f⁴·R^1,6 | m²/m³ | `radar.cpp:104` | dossier 06 §3.1 | [M] |
| Cella per la pioggia | fascio circolare, 150 m, fascio minimo 0,3° | — | `radar.cpp:105–106` | — | STIMA [B] |
| Filtro sulla pioggia | 20 dB MTI, 30 dB Doppler e CW | dB | `radar.cpp:107` | dossier 06 §3.2 (20–40 dB) | STIMA [B] |
| Intensità dai dBZ | Z = 200·R^1,6 | — | `volo_tempo.cpp:35` | Marshall-Palmer | [A] |

### C2.4.2 Elaborazione, notch ed elevazione dei radar

*Da `data/radar/*.toml`, versione 0.72.6, scritta a mano.* La finestra del notch è un CALCOLO a mano a 250 m/s, in volo
orizzontale. Confidenza: le soglie dei radar Doppler e MTI non sono pubblicate (dossier 06 §10.1 n. 2), i limiti di
elevazione quasi mai.

| Radar | Elaborazione | v_min | Notch a 250 m/s | el_min … el_max | Fonte e conf. |
|---|---|---|---|---|---|
| PAR | mti | 20 m/s | ±4,6° | −1° … 30° | MTI digitale [M]; MDV STIMA [B], dossier 06 §3.2; elevazione STIMA [B] |
| CWAR | cw | 15 m/s | ±3,4° | −1° … 20° | onda continua [M]; soglia STIMA [B] come l'E-3 |
| HPI | cw | 15 m/s | ±3,4° | −1° … 85° | [A] fisica, [B] soglia |
| TPS-43E | mti | 20 m/s | ±4,6° | −1° … 20° | MTI [A]; MDV STIMA 15–25 m/s, dossier 04 §6.1; 20° [A] |
| APY-2 (E-3) | pd | 15 m/s | ±3,4° | −25° … 15° | dossier 06 §9.3, STIMA [B] |
| APG-63 | pd | 25 m/s | ±5,7° | −30° … 30° | STIMA |
| AWG-12 | pd | 25 m/s | ±5,7° | −30° … 30° | STIMA [B] (0.72.6) |
| APQ-120 | nessuna | — | — | −2° … 30° | STIMA [B] (0.72.6) |
| Sapfir-23 | mti | 40 m/s | ±9,2° | −10° … 30° | dossier 02 §3.3 [B]; soglia STIMA |
| RP-21 | nessuna | — | — | −2° … 25° | dossier 23 §3.16, STIMA |
| 1S91 | mti | 20 m/s | ±4,6° | −1° … 70° | STIMA |
| 1S32 | mti | 20 m/s | ±4,6° | −1° … 70° | STIMA |
| P-18 | mti | 20 m/s | ±4,6° | −1° … 30° | STIMA |
| P-19 | mti | 15 m/s | ±3,4° | −1° … 30° | STIMA |
| P-37 | mti | 20 m/s | ±4,6° | −1° … 30° | STIMA |
| GRS 3100 | mti | 15 m/s | ±3,4° | −1° … 40° | STIMA |
| AVIA-B | mti | 15 m/s | ±3,4° | −1° … 40° | STIMA |

I radar entrati dopo la 0.72.6 (il radar di bordo, i reparti NATO della 0.82.0, le difese amiche della 0.84.0: C1,
§C1.4.2) hanno elaborazione, `v_min_ms` ed elevazione nei loro file; la tabella non li riporta.

L'APY-2 a 9150 m, con `el_min` −25°, vede un bersaglio a 100 m sul suolo solo oltre 19 km al suolo: sotto la fusoliera
dell'E-3 no (CALCOLO a mano).

## C2.5 Cosa si sente in gioco

- **Il terreno è la difesa migliore.** A 100 m sul suolo l'orizzonte di un radar a terra è a circa 50 km su terreno piatto,
  e le valli lo accorciano a pochi km. Il cerchio della carta F3 non lo sa; la bolla del replay sì (volume 1, §6.7 e §15.2).
  Contro l'E-3 il volo radente non basta: da 9150 m l'orizzonte è a 436 km, e proteggono solo le creste vicine.
- **O di fronte, o di traverso.** Di traverso a un radar con filtro, entro la finestra della tabella, non esistete. È la
  regola del volume 1 (§5.5, §6.2). La finestra si allarga rallentando e si stringe accelerando; il Sapfir-23 del MiG-23,
  con 40 m/s, ha la finestra più larga di tutti.
- **Col vento, la traccia al suolo.** Il notch segue la rotta sul terreno, non il muso.
- **Il notch spezza l'aggancio.** L'HPI vi valuta quattro volte al secondo: tre valutazioni nel notch e la traccia si
  chiude, e il MIM-23B perde la guida (volume 1, §6.3.1; la guida è nel D1).
- **I caccia vecchi guardano solo avanti e in alto.** Un F-4F o un MiG-21 non vi trovano se volano sopra di voi; un
  Phantom della RAF o un F-15 sì, ma hanno il notch. Il MiG-23 ha la vista in basso, con la finestra larga.
- **Nella pioggia la banda X è cieca.** In un fronte freddo (6 mm/h), di fronte, il CWAR vi vede a 10 km con Pd 0,007 e
  l'HPI a 5 km con 0,29 (CALCOLO a mano con le formule di §C2.3.6); il TPS-43E a 50 km scende da 0,99 a 0,16; il PAR, in
  UHF, quasi non se ne accorge. Sotto un temporale l'eco del nucleo nasconde anche
  chi è grande. È il caso in cui conviene il cattivo tempo (volume 1, capitolo 11).
- **Il cono di silenzio** esiste, ma per sfruttarlo bisogna passare sopra il radar, dentro la portata di tutti gli altri.

## C2.6 Limiti noti

- **Niente clutter del suolo e del mare.** Il dossier 06 §3.1 ha i modelli (γ costante, NRL per il mare) e propone di
  calcolare il clutter nella cella del bersaglio; il motore non lo fa. *Discordanza con il dossier 06 §3.1 e §9.1.*
- **Niente multipath** (dossier 06 §2.3): la verifica di `tools/radar/` esclude le righe «terreno» e «mare» del caso di
  prova 1. *Discordanza con il dossier 06 §1.9 punto 3 e §2.3.*
- **Niente diffrazione, visibilità binaria**, e nessuna tabella di maschera precalcolata per i siti fissi: il motore
  marcia il raggio a ogni passaggio per tutti i radar. *Discordanza con il dossier 06 §2.2 («Versione per il gioco»);
  costa poco ed è più semplice.*
- **Condotti, k variabile, gas**: assenti (dossier 06 §2.4, §2.5).
- **MTI a soglia.** Il dossier 06 §3.2 chiede di ridurre la SNR del fattore |H|² del cancellatore, che è continuo, e di
  contare le velocità cieche multiple `n·λ·PRF/2`. Il gioco azzera sotto la soglia e lascia passare sopra; la PRF non è nel
  formato. *Discordanza con il dossier 06 §3.2.*
- **Doppler a impulsi senza ambiguità.** La debolezza in coda dei radar HPRF (dossier 06 §3.4) e il clutter dei lobi
  laterali non ci sono: il notch è l'unico effetto Doppler.
- **Il Sapfir-23** ha nel suo file «verso il basso −60% [B]» (dossier 02 §3.3): il motore non lo applica; restano `el_min`
  −10° e il notch di 40 m/s.
- **La pioggia è piatta.** L'intensità del regime vale in tutto il teatro e **a ogni quota**: l'attenuazione si conta su
  tutta la distanza al suolo, e l'eco nel punto del bersaglio, anche a 10 km di quota, sopra le nubi e sopra lo zero
  termico. La corda di un nucleo è quella del cerchio intero, limitata solo dalla distanza: un bersaglio dentro un nucleo
  paga la corda anche oltre di sé.
- **La cella della pioggia è circolare** con il fascio in azimut: un ventaglio come quello del TPS-43E (1,1° × 20°) conta
  come 1,1° × 1,1°. STIMA [B].
- **Bordi dei dati.** Oltre il bordo del terreno (360 × 367 km) `quota_griglia` ripete la quota del bordo: per un E-3 in
  orbita fuori dai dati, il tratto di linea di vista oltre il bordo è un altopiano alla quota del bordo.
- **Solo griglia e crateri.** Boschi, case e mezzi non coprono; i modelli dei siti nemmeno.
- **Elevazione nel piano.** `el` è calcolata senza curvatura (C1, §C1.6): a 205 km da un E-3 risulta 2,5° invece di 1,8°.

## C2.7 Casi di prova

**`engine/test/prove_radar.cpp`**
- «linea di vista: orizzonte della Terra 4/3 su terreno piatto»: suolo piatto a 200 m, antenna a 10 m, bersaglio a 100 m:
  visibile a 50 km, nascosto a 58 km. La formula dà 4,12 · (√10 + √100) = 54,2 km.
- «radar rotante: scoperta, notch Doppler e traccia M su N, deterministici»: con velocità tutta tangenziale (250 m/s di
  traverso) ogni passaggio è `nel_notch` e la traccia non si apre; con la stessa velocità radiale si apre.

**`engine/test/prove_awacs.cpp`**
- «E-3: il radar del dossier 06 §9.3 contro il Prizrak a 100 m: di fronte no, di fianco fuori dal notch sì, al traverso
  preciso no»: a 205 km, 250 m/s, notch di 15 m/s: al traverso esatto `250 · cos 90° = 0 < 15`, nel notch; a **3°** dal
  traverso ancora nel notch, a **4°** fuori. La finestra è `asin(15/250)` = 3,44°.

**`engine/test/prove_replay.cpp`**
- «radar: la stima è il passaggio vero, senza estrazioni; la bolla ha lobi, notch e terreno»: un bersaglio verso est è
  nel notch a nord e a sud del radar; a 150 m di quota la bolla è tagliata dall'orizzonte, visibile al 97% del raggio e non
  al 103%.
- «radar: la bolla rispetta i limiti di elevazione, sopra e sotto il radar»: il cono di silenzio a 5 km di quota con
  `el_max` 30°; il radar sul crinale a 1000 m che non vede un bersaglio a 500 m entro 28,6 km; il bersaglio a 2 m sotto
  l'orizzonte di un radar a 300 m (`el_min` −0,01°) che dà una bolla vuota.

**`engine/test/prove_missione.cpp`**
- «meteo: scie, foschia e pioggia secondo le tabelle dei dossier»: in banda X a 50 mm/h γ = **1,66 dB/km**; un nucleo di
  5 km di raggio e 50 mm/h attraversato per 10 km toglie **33 dB** andata e ritorno; un percorso che non lo tocca, 0 dB.
- «meteo: la pioggia bagna il radar nel punto e l'eco nasconde chi è piccolo»: con 1 mm/h di regime e un nucleo di
  40 mm/h, nel nucleo valgono 40 mm/h, a 9 km dal centro 1.

**`engine/test/prove_militari.cpp`**
- «caccia: gli F-4 d'allarme coi loro radar (0.72.6): APQ-120 senza vista in basso per la Luftwaffe, AWG-12 Doppler per
  la RAF; per i nastri di prima l'APG-63»: l'APQ-120 ha `el_min` > −5° ed elaborazione `nessuna`; l'AWG-12 ha `el_min`
  ≤ −30° ed elaborazione `pd`.

**`tools/radar/verifica.py`** (la tabella completa è nel C1, §C1.4.4): orizzonte 4/3 per 4–100 m (49,5 km), 4–3000 m
(234 km), 9000–100 m (432 km); il TPS-43E contro il Prizrak a 100 m, limitato dall'orizzonte a 52,9 km; la semiampiezza
del notch del CWAR a 250 m/s, 3,44°; portata nulla in «beaming» (di traverso, dentro il notch) a 90° e 93° per il CWAR e al traverso esatto per il TPS-43E.

## C2.8 Fonti

- Dossier 06 §2.1–§2.5 (propagazione), §3.1–§3.4 (clutter, MTI, Doppler, notch), §9.2 e §9.3 (casi di prova), §10.1
  (lacune 2 e 8–11).
- Dossier 04 §3.3 e §6.1–§6.2 (radar NATO, regola del notch); dossier 11 (F-4F, Phantom FGR.2); dossier 02 §3.3
  (Sapfir-23); dossier 23 §3.16 (RP-21); dossier 16 §6.1 e §6.6 (i crateri).
- Codice: `engine/nucleo/src/radar.cpp` (`linea_di_vista`, `stima`, `raggio_bolla`, `gamma_pioggia_db_km`,
  `CampoPioggia`, `snr_nella_pioggia`); `engine/app/volo_prova.cpp` (`VoloProva::bersaglio`), `volo_tempo.cpp`
  (`prepara_tempo`), `caccia.cpp` (`ReazioneAerea::carica`).
- Dati: `data/radar/*.toml`, `data/scenari/meteo.toml`, `data/traffico_aereo/militari.toml`.
- Motore: `engine/README.md`, nodi 4, 39, 40, 72; correzioni 0.43.1 e 0.72.6.
