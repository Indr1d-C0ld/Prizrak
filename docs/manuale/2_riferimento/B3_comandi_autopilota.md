# B3 — Comandi di volo e autopilota

*Volume 2, riferimento tecnico. Scritto alla 0.72.6 (8/11/2026), riletto alla 0.104.0 (15/12/2026). Fonti: dossier 09 §3; codice in
`engine/nucleo/src/volo.cpp` (`Aereo::leggi_di_controllo`), `engine/app/volo_rotta.cpp`, `engine/app/volo_prova.cpp`,
`engine/piattaforma/src/ingressi.cpp`; leggi e guadagni in `data/aerei/prizrak/comandi_volo.toml`. Nel volume 1:
capitolo 3, §3.2–3.4; capitolo 2, §2.10 e §2.12.*

## B3.1 Cosa simula

Il Prizrak è instabile in beccheggio: senza calcolatore divergerebbe in un paio di secondi. Lo tiene il fly-by-wire
**SDU-6S** (СДУ, «sistema di comando a distanza»), costruito sul modello dell'SDU-10 del Su-27: la cloche chiede un
fattore di carico e una velocità di rollio, non una posizione delle superfici, e due limitatori non lasciano superare
24° d'incidenza e +7/−2,5 g. Sopra c'è l'autopilota **SAU-6S** (САУ, «sistema di comando automatico»): ritorno
all'orizzonte, quota, rotta, cerchio, ippodromo, rientro alla base e inseguimento del terreno col radar Relyef.

## B3.2 Stato

| Parte | Stato | Da quando |
|---|---|---|
| Fly-by-wire: g in beccheggio, limitatori di α e di g, rollio a comando di velocità, smorzatore d'imbardata, attuatori | *nel gioco* | nodo 3, 0.3.0 (3/11/2026) |
| SAU: ritorno all'orizzonte (`H`) e quota barometrica (`Q`) | *nel gioco* | nodo 3, 0.3.0 |
| SAU: circuitazione | *nel gioco* | nodo 9, 0.9.0 |
| Idraulica: un impianto a metà velocità, nessuno a comandi fermi | *nel gioco* | nodo 10, 0.10.0 |
| SAU: rotta, pagina SAU, quota impostata | *nel gioco* | nodo 11, 0.11.0 |
| SAU: ippodromo, inseguimento del terreno, direttore, cabrata automatica | *nel gioco* | nodo 16, 0.16.0 |
| SAU: la rotta corregge la deriva del vento | *nel gioco* | nodo 39, 0.39.0 |
| Zona morta e curva degli assi di volo | *nel gioco* | nodo 46, 0.46.0 |
| Limiti di g e α regolabili dalle opzioni | *nel gioco* | nodo 47, 0.47.0 |
| g massimo che cala con la massa | *nel gioco* | nodo 58, 0.58.0 |
| Comando diretto sulle ruote | *nel gioco* | nodo 59, 0.59.0 |
| RIT: la rotta va alla base, poi cerchio a 3 km | *nel gioco* | 0.72.4 |
| Modo «collegamento rigido», guasti dei canali del fly-by-wire, avvicinamento automatico, comandi da terra | *concept* (dossier 09 §3.2–3.4): non c'è | — |

**Regole per i nastri vecchi e opzioni** (`RegoleVolo` in `engine/app/regole.hpp`):
- `nz_max` e `alfa_max` (opzioni, scheda VOLO): sostituiscono i limiti di `comandi_volo.toml`, da 2 a 15 g e da 5 a
  60° (`Aereo::regole_fisica`). Vanno sul nastro e il debriefing scrive che il volo non è standard.
- `comandi_cabina`: spenta per i nastri di prima della 0.72.4. Spenta, il selettore NAV/ATT/RIT non porta la ROTTA alla
  base.
- `struttura`: col preset indistruttibile il g massimo non cala con la massa.

## B3.3 Il modello

Le leggi girano a ogni sotto-passo di 1/120 s, prima dell'integrazione (`Aereo::passo`, `volo.cpp:688`).
Simboli comuni: V la velocità rispetto all'aria (m/s, non meno di 50 nelle leggi), g0 = 9,80665 m/s², θ il beccheggio,
φ il rollio, α l'incidenza, β la derapata, p, q, r le velocità angolari in assi corpo (rad/s), n_z il fattore di carico
misurato, q̄ = ½ρV² la pressione dinamica (Pa).

### B3.3.1 Dalle mani alla cloche

Gli ingressi arrivano in `ComandiVolo` (`volo.hpp:78`): cloche x e y da −1 a 1 (y positivo = tirare), pedaliera da −1
a 1, manetta da 0 (minimo) a 1 (massimale), postbruciatore sì o no.

- **Tasti** (`VoloProva::passo`, `volo_prova.cpp:2693–2702`). Frecce, `,` e `.` muovono cloche e pedaliera a
  **3 unità al secondo** finché si tengono, e tornano al centro a 5 unità al secondo. Fondo corsa in 0,33 s.
- **Assi del joystick** (`ingressi.cpp:354–358`): zona morta z e curva e, poi la somma con i tasti, limitata a ±1:

      u = segno(v) · min((|v| − z)/(1 − z), 1)^e     per |v| > z;   u = 0 altrimenti

  Di serie z = 0,02 ed e = 1 (una retta). Il preset del TCA Sidestick Airbus ha 0,02 e 1,5 sulla cloche, 0,06 e 1,5
  sulla pedaliera (`comandi.cpp:100`). Dalle opzioni, scheda JOYSTICK: zona da 0 a 0,12, curva da 1 a 3.
- **Gamepad**: zona morta fissa di 0,02, lineare.
- **Manetta**: coi tasti `=` e `-` corre a 0,5 al secondo (tutta la corsa in 2 s). Un asse prende il comando solo quando
  si muove di più di 0,004 (`ingressi.cpp:373–383`). `Tab` inverte il postbruciatore.
- **Il corpo del pilota** (volume 1, §3.12): con l'ipossia le mani ritardano, primo ordine con τ = 0,05 + 1,5·ipossia
  s; svenuto, la cloche torna al centro.
- **Senza corrente**: finita la batteria la cloche e la pedaliera valgono zero (`volo_prova.cpp:2735`).

### B3.3.2 Beccheggio: si comanda il fattore di carico

Il comando del pilota (`volo.cpp:534`):

    n_cmd = 1 + y·(n_max − 1)      per y ≥ 0
    n_cmd = 1 − y·(n_min − 1)      per y < 0
    n_cmd ← clamp(n_cmd, n_min, min(n_max, n_massa))

Cloche al centro: 1 g, la traiettoria resta quella che è. Tutta tirata 7 g, tutta spinta −2,5 g.
n_massa è il limite della struttura (capitolo E1): n_max · 21 650 kg / m quando la massa supera i 21 650 kg
(`volo_comandi.cpp:367`), cioè 5,8 g a 26,1 t.

Il **guadagno con la pressione dinamica** (`volo.cpp:576`) vale per tutti e tre gli assi:

    k_s = clamp(q̄_rif / max(q̄, q̄_min), 0,2, 6)       q̄_rif = 30 000 Pa, q̄_min = 4000 Pa

Fa quel che sui Su-24 e Su-27 facevano gli automatismi del rapporto di trasmissione: poca superficie quando l'aria è
densa e veloce, molta quando è lenta.

L'**anello esterno** sul fattore di carico, con integrale, dà la velocità di beccheggio voluta (`volo.cpp:577–579`):

    e = n_cmd − n_z
    q_cmd = (g0/V) · (n_cmd − cosθ·cosφ + K_p·e + I)

Il primo termine è la velocità di beccheggio di una traiettoria che si curva a n_cmd; K_p·e e l'integrale I correggono
quel che resta.

L'**anello interno** sulla velocità di beccheggio dà l'equilibratore (`volo.cpp:587`):

    δe_cmd = K_q · k_s · (q − q_cmd)       in gradi, con q − q_cmd in °/s; δe positivo = muso giù

**L'integrale condizionato con anti-windup** (`volo.cpp:588–592`):

    I ← clamp(I + K_i · e · Δt, −1,5, +1,5)

Ma solo se |e| < 0,5 g (le tirate brusche non lo caricano), se il limitatore di α non sta tagliando una richiesta di più
g, e se l'equilibratore non è a fondo corsa nel verso dell'errore. Si azzera quando un modo del SAU si inserisce o si
spegne dai tasti (`Aereo::sau`), non quando lo scollega la cloche.

### B3.3.3 I limitatori

**Il limitatore di α** (sul modello dell'OPR del Su-27, ОПР, «limitatore dei regimi limite») non tocca l'equilibratore:
mette un tetto alla velocità di beccheggio (`volo.cpp:580–584`):

    q_lim = (g0/V) · (n_z − cosθ·cosφ) + K_α · (α_max − α)
    q_cmd ← min(q_cmd, q_lim)

Il primo termine tiene la curvatura di adesso; il secondo lascia salire α solo quanto manca al limite, e a α = α_max
non lascia più niente. A α = 4° il margine è 30°/s, a 23° è 1,5°/s.

**Il limite di g** è il clamp di n_cmd del §B3.3.2. Non è un tetto rigido: n_z può superarlo di poco nei transitori
(la prova arriva fino a 7,6 g).

**Le segnalazioni** (`volo.cpp:585–586`, `volo_hud.cpp:921–922`):

| Avviso sull'HUD | Quando | Anche |
|---|---|---|
| **ANGOLO CRITICO** | α > α_max − 0,5°, cioè oltre 23,5° | spia ATTENZIONE; ha la precedenza su SOVRACCARICO |
| **SOVRACCARICO** | n_z > n_max − 0,2 o n_z < n_min + 0,2, cioè oltre 6,8 g o sotto −2,3 g | spia ATTENZIONE |

Con le regole cambiate, le soglie seguono i limiti nuovi. Il SOVRACCARICO della struttura, oltre il carico limite, è
un'altra cosa e sta nelle righe di stato (capitolo E1).

### B3.3.4 Rollio a comando di velocità

    p_cmd = x · p_max                         p_max = 200°/s
    δa_cmd = K_r · k_s · (p_cmd − p)          in gradi, con p in °/s; limitato a ±25°

Lasciata la cloche, p_cmd = 0: l'aereo smette di rollare e resta inclinato (`volo.cpp:535`, `:593`).

### B3.3.5 Imbardata: smorzatore e coordinazione

    r_coord = g0 · sinφ · cosθ / V
    δr_cmd = K_β · k_s · β + K_rr · k_s · (r_coord − r) + pedaliera · 30°       (β e r in gradi e °/s)

Il primo termine annulla la derapata, il secondo dà la velocità d'imbardata di una virata coordinata e smorza il
resto (`volo.cpp:594–595`). I pedali si sommano in diretta, per le correzioni fini. Lo stesso smorzatore tiene la prua
con un motore spento (capitolo B2).

### B3.3.6 Gli attuatori e l'idraulica

Ogni superficie insegue il suo comando con un primo ordine a velocità limitata (`volo.cpp:597–606`):

    passo = (δ_cmd − δ) · (1 − e^(−Δt/τ_a)),   limitato a ±v_a·Δt

- τ_a = 0,04 s, v_a = 60°/s. Escursioni: equilibratore da −25° (muso su) a +15°, alettoni ±25°, timone ±30°.
- **Un impianto idraulico solo**: v_a dimezzata, 30°/s.
- **Nessun impianto**: le superfici restano dove sono. Non c'è ritorno manuale (dossier 09 §3.4).
- Gli impianti attivi li conta `SistemiAereo` (capitolo B2 per la pompa sul motore, E1 per le perdite).

### B3.3.7 Sulle ruote

Con almeno una ruota o lo scafo a terra il comando di volo non cerca un carico (`volo.cpp:513–527`): il SAU si
spegne, l'integrale si azzera, e la cloche muove le superfici quasi in diretta.

    δe_cmd = clamp(8 · (q − 5°/s · y), −25°, +15°)      (q in °/s)
    δa_cmd = x · 25°        δr_cmd = pedaliera · 30°

Nel beccheggio la cloche chiede un rateo fino a 5°/s a fondo corsa, e lasciata tiene l'assetto (dossier 25 §C3). Il
guadagno 8 è STIMA. La pedaliera sterza anche il ruotino (volume 1, §3.10).

### B3.3.8 Flap, aerofreno e carrello

Non passano dalle leggi di controllo. Sono forze e momenti in più (`ContributoAero`, da
`data/aerei/prizrak/configurazione.toml`), e il comando di volo li compensa come ogni altro disturbo: il muso che sale
con l'aerofreno lo riprende l'anello del fattore di carico, un flap bloccato da una parte lo riprende il rollio finché
gli alettoni bastano. Movimenti, limiti e firma sono nel volume 1, §3.8.

### B3.3.9 Il SAU: regole comuni

Il SAU non muove le superfici: sostituisce la cloche, dando n_cmd e p_cmd al fly-by-wire (`volo.cpp:538–573`). I
limitatori restano sopra.

    p_cmd = clamp(K_φ · (φ_cmd − φ), ±100°/s)                 K_φ = 2 s⁻¹
    base = 1 / max(cosφ, 0,3)  per |φ| < 75°;   base = 0,5  oltre
    n_cmd ← clamp(n_cmd, 0, 4 g)

- **Scollegamento**: la cloche oltre 0,12 su uno dei due assi spegne qualunque modo (`volo.cpp:510`). Coi tasti ci vuole
  meno di mezzo decimo di secondo. La pedaliera non scollega.
- **Inserire un modo** fissa la quota impostata a quella di adesso e azzera l'integrale (`Aereo::sau`). Passando fra
  ROTTA, CIR e QUOTA la quota impostata resta.
- **Lo spengono** (`VoloProva::effetti_avionica`, `volo_prova.cpp:515–528`): il SAU guasto, anche solo a tratti; pitot o
  presa statica fuori uso; in ROTTA e CIR il calcolatore muto o la navigazione persa. L'ippodromo si perde col SAU o col
  calcolatore muti; il volo sul suolo col SAU, il Relyef o il radioaltimetro muti.
- **La manetta** il SAU non la tocca, tranne in SUO (§B3.3.12).

### B3.3.10 Ritorno all'orizzonte e quota

| Modo | Tasto, HUD | φ_cmd | n_cmd |
|---|---|---|---|
| Ritorno all'orizzonte | `H`; **SAU ORIZZ** | 0 | base − K_γ·γ |
| Quota barometrica | `Q` o QUO; **SAU QUOTA** | 0 | base + clamp(K_h·(h_imp − h), ±1 g) − K_vz·v_z |

γ è l'angolo di traiettoria (rad), h la quota (m), v_z la velocità verticale (m/s). In quota il termine di quota è
limitato a ±1 g: i cambi di quota sono salite morbide. A regime la salita si ferma dove K_vz·v_z = 1 g, cioè
16,7 m/s; da vicino l'errore di quota si chiude con τ = K_vz/K_h = 15 s. Il ritorno all'orizzonte chiude γ con
τ ≈ V/(K_γ·g0): 6 s a 850 km/h. Rovesciati (|φ| oltre 75°) chiede 0,5 g e intanto rolla verso le ali livellate.

**Q+ e Q-** sulla pagina SAU portano la quota impostata al multiplo di 100 m successivo o precedente
(`VoloProva::cambia_quota`, `volo_rotta.cpp:741`).

### B3.3.11 Rotta, cerchio, ippodromo, rientro

**ROTTA** (tasto ROT, **SAU ROTTA**; `volo.cpp:560–565`). Dritti al punto, alla quota impostata:

    errore = rilevamento del punto − rotta sul terreno (vento compreso)
    φ_cmd = clamp(K_ψ · errore, ±40°)       K_ψ = 1,2

Il punto è dove il calcolatore crede che sia: la posizione dell'inerziale, con il suo errore (capitolo C7). La rotta
sul terreno toglie da sola la deriva del vento. `VoloProva::aggiorna_rotta_sau` (`volo_rotta.cpp:774`) passa il prossimo
punto a ogni passo; finiti i punti, QUOTA («ROTTA FINITA: SAU IN QUOTA»).
- **Punto troppo stretto.** Se il punto sta dentro il cerchio di virata a 40°, r = V²/(g·tan 40°), con un margine di
  1,05, il SAU tira dritto finché il punto non ne esce con un margine di 1,3, poi torna (`punto_dentro_virata`). Ogni
  punto si sorvola davvero.
- **Limite della zona.** Vicino al bordo (entro 3r + 1,5 km) il SAU prova le due virate piene verso il centro del
  teatro, partendo 1,5 km più avanti; quando la migliore delle due ha meno di 500 m di margine, vira da quella parte
  (`verso_rientro`) finché la prua è entro 15° dal centro del teatro, poi va verso il centro, e riprende il punto quando
  dal limite ha 3 km più del raggio di virata. Se capita due volte per lo stesso punto, lo abbandona e passa in QUOTA.

**CIR** (**SAU CERCHIO** e il raggio; `volo.cpp:541–559`). Il punto è quello che la torretta guarda, o il punto scelto
sulla pagina PIAN, o il prossimo. Il raggio parte dalla distanza di adesso, fra 1 e 20 km; il verso è quello in cui si
sta già virando.

    r = max(R, V_s² / (g0 · tan(0,9 · 55°)))                    il più stretto volabile
    voluta = direzione dal centro + verso · (90° + atan(1,5 · (d − r)/r))
    φ_cmd = clamp(verso · atan(V_s² / (g0·r)) + K_ψ · (voluta − rotta), ±55°)

V_s è la velocità sul terreno, d la distanza dal centro. Fuori raggio la rotta voluta si piega verso il cerchio, fino a
puntare il centro da lontano. Da qui R+, R- (500 m), VER e la quota di stazionamento.

**IPP** (**SAU IPPODROMO**; `VoloProva::aggiorna_ippodromo`, `volo_rotta.cpp:418`). Un altro tocco di CIR. Due gambe e
due semicerchi; il punto sta a metà della gamba d'andata, sulla rotta che portava a lui. Sulle gambe la legge della
ROTTA, verso un punto 4 km avanti sulla linea della gamba; in curva quella del cerchio, attorno al centro della curva,
finché la prua non è entro 10° dalla gamba dopo. Raggio di partenza 6 km (minimo 2), gambe di 20 km (da 4 a 40). Non
parte, e non cambia misura, se il giro passa a meno di 1,5 km dal limite della zona («IPPODROMO: FUORI DALLA ZONA»).

**RIT** (selettore NAV/ATT/RIT su RIT, con `comandi_cabina`). La ROTTA va alla Sosna; a 3 km dalla base il SAU passa
in CIR attorno a lei, raggio 3 km («RIT: SULLA BASE, SAU IN CIRCUITAZIONE»). L'atterraggio è del pilota. PROPOSTA DI
GIOCO (`RIT_ARRIVO_M`, `volo_rotta.cpp:16`).

### B3.3.12 SUO: l'inseguimento del terreno

Il tasto SAU della pagina SAU, premuto di nuovo, accende il Relyef (capitolo C2 per il radar e chi lo ascolta) e gira
fra **MOR**, **DUR** e spento (`VoloProva::comando_suolo`, `volo_rotta.cpp:640`). Serve il radioaltimetro.

**Il profilo davanti** (`VoloProva::aggiorna_suolo`, `volo_rotta.cpp:679`). Lungo la traiettoria di adesso, anche in
virata (la curvatura è g0·tanφ/V²), a passi di 100 m fino a L = clamp(V·t_avanti, 2 km, 6 km):

    γ_cmd = min( max(−γ_disc, max_d atan((H(d) + h_imp − h) / d)), 20° )

H(d) è il terreno, o la cima di una torre o ciminiera se è più alta; h_imp l'altezza impostata. Vale la salita più
ripida che serve per passare ogni punto del profilo: l'aereo non scende finché non ha passato il rilievo.

**La legge** (`volo.cpp:570`): al posto della quota,

    n_cmd = clamp(base + K_s · (γ_cmd − γ) · V/g0 / max(cosφ, 0,3), n_min_reg, n_max_reg)      K_s = 1 s⁻¹

che chiude l'errore di traiettoria con τ = 1 s.

| | Morbida (MOR) | Dura (DUR) |
|---|---|---|
| Profilo davanti, t_avanti | 18 s | 12 s |
| Discesa massima γ_disc | 5° | 10° |
| Carico n_min_reg … n_max_reg | 0,5 … 2 g | 0,2 … 3,5 g |

- **Altezza**: parte da quella di adesso, arrotondata ai 100 m, fra il minimo e 1500 m; Q+ e Q- a 100 m.
- **Minimo**: 200 m in automatico, 100 m a direttore; +100 m col vento a 6 m da 15 m/s, +200 m da 23 m/s
  (`suolo_minima`, `volo_rotta.cpp:630`).
- **Automatico o direttore.** È automatico con QUOTA, ROTTA o CIR inseriti. A SAU spento il Relyef dà solo il
  **direttore**: una V sull'HUD dove deve stare il vettore velocità, **SUOLO 150 DIRETTORE MOR**. La cloche scollega
  l'automatico e lascia il direttore.
- **Cabrata automatica.** Sotto metà del minimo il SAU passa in QUOTA, livella le ali e chiede γ = 20° fino a 3,5 g
  (**CABRATA AUTOMATICA**). Passata di 100 m l'altezza impostata, resta in QUOTA lì, col Relyef spento. La cloche la
  interrompe.
- **La manetta in SUO** (PROPOSTA DI GIOCO): tiene la velocità sul terreno di quando si è inserito.

      manetta = clamp(m₀ + 0,03 · (V_voluta − V_s)),   m₀ ← m₀ + 0,002 · (V_voluta − V_s) · Δt

  Toccando la manetta, coi tasti o muovendo l'asse di oltre 0,02, si sceglie la velocità nuova.

## B3.4 Parametri

**Fly-by-wire e SAU**, da `data/aerei/prizrak/comandi_volo.toml`, versione 0.72.6, scritta a mano. Tutto il file è
STIMA [B] del dossier 09 §3.2–3.3, tarato sulle prove del motore.

| Grandezza | Valore | Unità | Chiave | Fonte | Conf. |
|---|---|---|---|---|---|
| α massimo | 24 | ° | `[limiti] alfa_deg` | OPR, §3.2 | [B] |
| n massimo, minimo | 7; −2,5 | g | `nz_max`, `nz_min` | §3.2 | [B] |
| Velocità di rollio massima | 200 | °/s | `rollio_max_deg_s` | — | STIMA |
| Equilibratore | −25 … +15 | ° | `equilibratore_min_deg`, `_max_deg` | §3.2 | [B] |
| Alettoni; timone | ±25; ±30 | ° | `alettoni_deg`, `timone_deg` | — | STIMA |
| Attuatore: costante; velocità | 0,04; 60 | s; °/s | `attuatore_tau_s`, `attuatore_vel_deg_s` | §3.2 | [B] |
| q̄ di riferimento; minima | 30 000; 4000 | Pa | `q_riferimento_pa`, `q_minimo_pa` | — | STIMA |
| K_q | 0,5 | rad per rad/s | `[beccheggio] kq` | — | STIMA |
| K_p (proporzionale su n) | 0,4 | — | `kp_nz` | — | STIMA |
| K_i (integrale su n) | 0,8 | s⁻¹ | `ki_nz` | — | STIMA |
| K_α | 1,5 | s⁻¹ | `k_alfa` | — | STIMA |
| K_r (rollio) | 0,35 | rad per rad/s | `[rollio] kp` | — | STIMA |
| K_β; K_rr | 1,5; 2,0 | — ; s | `[imbardata] k_beta`, `k_r` | — | STIMA |
| K_φ | 2,0 | s⁻¹ | `[sau] k_rollio` | — | STIMA |
| K_γ | 4,0 | g/rad | `k_gamma` | — | STIMA |
| K_h | 0,004 | g/m | `k_quota` | — | STIMA |
| K_vz | 0,06 | g per m/s | `k_vz` | — | STIMA |
| Soglia di scollegamento | 0,12 | della corsa | `soglia_cloche` | regola d'interazione, §3.3 | [B] |
| Inclinazione massima in cerchio | 55 | ° | `rollio_max` | — | PROPOSTA DI GIOCO |
| Inclinazione massima in rotta | 40 | ° | `rollio_rotta` | — | PROPOSTA DI GIOCO |
| K_ψ | 1,2 | rad/rad | `k_rotta` | — | STIMA |
| K_s | 1,0 | s⁻¹ | `k_suolo` | — | STIMA |

**Costanti nel codice**, versione 0.72.6.

| Grandezza | Valore | Dove | Conf. |
|---|---|---|---|
| k_s fra | 0,2 e 6 | `volo.cpp:576` | STIMA |
| Integrale: limite; solo con \|e\| sotto | ±1,5 g; 0,5 g | `volo.cpp:591–592` | STIMA |
| Soglie degli avvisi | α_max − 0,5°; n_max − 0,2, n_min + 0,2 | `volo.cpp:585–586` | STIMA |
| SAU: n; p; coseno minimo; rovesciato | 0…4 g; ±100°/s; 0,3; oltre 75° → 0,5 g | `volo.cpp:566–572` | STIMA |
| Cerchio: margine sul più stretto; piega | 0,9 · 55°; 1,5 | `volo.cpp:549–553` | STIMA |
| Sulle ruote: guadagno; rateo a fondo corsa | 8; 5°/s | `volo.cpp:523` | dossier 25 §C3 (3°/s); STIMA |
| Tasti: salita; ritorno | 3; 5 unità/s | `volo_prova.cpp:2695` | STIMA |
| Manetta coi tasti | 0,5 /s | `volo_prova.cpp:2713` | STIMA |
| Assi: zona morta; curva (di serie) | 0,02; 1 | `comandi_dati.hpp:77` | STIMA |
| Raggio del cerchio: minimo, massimo, passo | 1; 20; 0,5 km | `volo_rotta.cpp:15` | PROPOSTA DI GIOCO |
| Ippodromo: raggio minimo; gambe; passo; punto avanti; margine dal limite | 2 km; 4–40 km (20); 1 km; 4 km; 1,5 km | `volo_rotta.cpp:17–19`, `volo_prova.hpp:1203` | PROPOSTA DI GIOCO |
| RIT: cerchio sulla base | 3 km | `RIT_ARRIVO_M` | PROPOSTA DI GIOCO |
| Rientro dal limite: entrata; margine; prua; spazio | 1,5 km; 500 m; 15°; 3 km | `volo_prova.hpp:1187` | STIMA |
| SUO: minimo automatico; a direttore; massimo | 200; 100; 1500 m | `volo_prova.hpp:1211` | dossier 09 §3.3 [B]; STIMA il massimo |
| SUO: col vento (≥ 15, ≥ 23 m/s) | +100, +200 m | `volo_rotta.cpp:632` | STIMA |
| SUO: profilo; passo | 2–6 km; 100 m | `volo_rotta.cpp:25` | STIMA |
| SUO: salita massima; cabrata | 20°; 3,5 g | `volo_rotta.cpp:26` | STIMA |
| SUO: regimi MOR e DUR | tabella del §B3.3.12 | `volo_rotta.cpp:24` | STIMA |

## B3.5 Cosa si sente in gioco

- **La cloche al centro tiene la traiettoria.** Non serve compensare: il compensatore della cloche dice che i comandi
  elettrici compensano da soli. Inclinati in virata, per non scendere si tira un po': 1 g con 60° d'inclinazione fa
  scendere.
- **Il limitatore non si sfonda.** A bassa velocità l'aereo smette di cabrare prima di arrivare ai 7 g: lo ferma α.
  Ad alta velocità lo ferma il g. ANGOLO CRITICO e SOVRACCARICO dicono quale dei due.
- **Pesanti si tira meno.** Sopra i 21 650 kg il limite cala: 5,8 g a 26,1 t. Il carburante chiuso conta come peso.
- **Il rollio si ferma dove lo lasci.** Fino a 200°/s; a bassa velocità gli alettoni non bastano per arrivarci.
- **Con un impianto idraulico solo** le superfici vanno a metà: la risposta è più molle e l'aereo può oscillare di più
  nelle manovre brusche. Con nessuno non si pilota più.
- **Il SAU si stacca con un niente.** Basta un ottavo di corsa della cloche. Coi tasti, un tocco.
- **La quota cambia piano.** In QUOTA le salite sono di 1000 m al minuto al più, e senza tirate (meno di 2,2 g nella
  prova).
- **Il cerchio ha un raggio minimo.** A 850 km/h il SAU non stringe sotto i 4,9 km. Il SAU non regola la manetta: in
  virata l'aereo rallenta, e il cerchio si stringe da solo.
- **In SUO morbida l'aereo galleggia sulle creste**, in dura le segue più da vicino ma tira di più. La cloche lo
  scollega e resta il direttore: il volo basso a mano si fa seguendo la V.

## B3.6 Limiti noti

**Dove il modello semplifica.**
- Le leggi leggono lo stato vero dell'aereo: n_z, α, q, quota e velocità verticale sono esatti. I guasti di pitot e
  presa statica spengono il SAU invece di dargli dati sbagliati.
- Il guadagno k_s dipende solo da q̄, non dalla quota né dalla configurazione.
- Niente prefiltro della cloche: con i tasti la rampa a 3 unità al secondo fa da filtro, con un asse no.
- Niente sforzo sulla cloche, niente scuotimento al limite: i limitatori sono rigidi.
- La circuitazione e l'ippodromo usano la posizione vera dell'aereo e del punto; ROTTA e RIT usano quella
  dell'inerziale (capitolo C7).
- In cerchio il controllo dell'ippodromo nella zona si fa solo all'inserimento e a ogni cambio di misura, con la velocità
  di quel momento: accelerando dopo, il raggio cresce e il controllo non si rifà.
- Il SAU non guarda il terreno fuori da SUO, e non evita niente: la rotta in quota costante porta sopra le batterie.
- La V del direttore e il profilo del Relyef vedono il terreno del modello (Copernicus GLO-90, chiome comprese) e le
  torri del catalogo, non un albero o un traliccio singolo.

**Discordanze col dossier 09** (vale il codice):
- **Rollio e imbardata.** Il dossier §3.2 li vuole meccanici con servocomandi, smorzatori e aumento di stabilità, come
  il Su-27. Il codice ha un rollio a comando di velocità del tipo fly-by-wire (`volo.cpp:535`, `:593`).
- **Forma della legge di beccheggio.** Il dossier: δe = Kc(H, q̄)·Prefiltro(cloche) − Kq(q̄)·q − Knz(q̄)·Filtro(n − 1),
  col prefiltro di 0,1–0,2 s. Il codice: comando di n con integrale e anello interno su q (`volo.cpp:577–592`); niente
  prefiltro, guadagno solo in q̄.
- **Modi del fly-by-wire.** Il dossier ha «decollo-atterraggio», «volo» e «collegamento rigido», l'emergenza in cui
  l'aereo instabile diverge lentamente. Il codice ha solo il volo e il comando diretto sulle ruote; il collegamento
  rigido non c'è.
- **OPR.** Il dossier: spinge e scuote la cloche, il pilota lo forza di +2 g e +4° col rischio di danno; con carichi
  pesanti +6 g. Il codice: limiti rigidi; si alzano solo dalle opzioni; con l'aereo pesante cala a massa × g costante
  (5,8 g a 26,1 t).
- **ARU nel rollio.** Il dossier vuole un rapporto cloche–alettoni che cala con q̄; il codice ha lo stesso k_s su tutti
  gli assi.
- **Avvisatore vocale.** Il dossier: «Angolo critico», «Sovraccarico» a voce. Il codice: solo testo sull'HUD e spia
  ATTENZIONE.
- **Guasti dei comandi** (§3.4). Ci sono solo quelli dell'idraulica (metà velocità, poi fermi); manca il dimezzamento del
  momento di cerniera, e mancano i guasti dei canali, del calcolatore del guadagno, del sensore di α e dello smorzatore
  d'imbardata.
- **SUO.** Il dossier: si scollega solo col pulsante o con la cabrata; il codice lo scollega con la cloche, scelta di
  sicurezza dell'utente (`volo.cpp:509–511`). Il dossier: +3 g in salita, −0,5 g in discesa, profilo di 5–10 km; il
  codice: i regimi della tabella del §B3.3.12, profilo di 2–6 km.
- **SAU coi sensori simulati.** Il dossier §3.3 vuole che l'autopilota legga i sensori con i loro errori, per tutti gli
  aerei. Il codice usa la quota e la velocità verticale vere; solo la posizione in ROTTA passa dall'inerziale.
- **Modi che mancano** (§3.3): uscita dalla quota pericolosa fuori da SUO (qui c'è solo la cabrata del volo sul suolo),
  avvicinamento automatico fino a 50–60 m, comandi da terra, stabilizzazione d'assetto come modo a sé (il fly-by-wire
  la fa già a cloche ferma), attuatori di sicurezza se il SAU si guasta a bassa quota (qui il SAU muto spegne tutto e
  l'aereo torna al pilota).

## B3.7 Casi di prova

**Svolti a mano** dalle formule del §B3.3 (non sono prove automatiche):

| Caso | Conto | Risultato |
|---|---|---|
| Cloche a metà; alla soglia del SAU | 1 + 0,5·6; 1 + 0,12·6 | 4,0 g; 1,72 g |
| k_s a 850 km/h e 1000 m | q̄ = 30 957 Pa | 0,97 |
| k_s a 325 km/h al suolo; a 1250 km/h al suolo | q̄ = 4961 Pa; 73 750 Pa | 6 (il massimo); 0,41 |
| Tirata piena a 236 m/s, in orizzontale | (9,81/236)·(7 − 1 + 0,4·6) | q_cmd iniziale 0,35 rad/s, 20°/s |
| Margine del limitatore di α | 1,5·(24 − α)° | 30°/s a 4°, 1,5°/s a 23° |
| QUOTA: salita a regime; costante | 1/0,06; 0,06/0,004 | 16,7 m/s; 15 s |
| ORIZZ a 236 m/s | V/(4·g0) | τ ≈ 6 s |
| ROTTA: inclinazione piena | 40°/1,2 | errore di rotta 33° |
| Raggio di virata in ROTTA a 850 km/h | V²/(g·tan 40°) | 6,8 km |
| Cerchio più stretto a 850 km/h | V²/(g·tan 49,5°) | 4,85 km (il volume 1, §3.4.1: «poco meno di 5 km») |

**Prove automatiche** in `engine/test/`:

| File | `TEST_CASE` | Che cosa controlla |
|---|---|---|
| `prove_volo.cpp` | «volo livellato: a cloche ferma il fly-by-wire tiene 1 g e la traiettoria» | 1000 m, 236 m/s, 20 s: n entro il 5% di 1 g, \|v_z\| sotto 10 m/s, rollio sotto 0,5° |
| `prove_volo.cpp` | «tirata piena: il limitatore tiene g e α» | 3 s a cloche tirata: n_max fra 5,5 e 7,6 g, α sotto 25,5° |
| `prove_volo.cpp` | «a bassa velocità col postbruciatore α non supera il limite» | 2500 m, 110 m/s, cloche a metà, 15 s: α sotto 25,5° |
| `prove_volo.cpp` | «rollio a comando di velocità, e si ferma lasciando la cloche» | cloche a fondo 0,7 s: oltre 45°; lasciata, dopo 1 s \|p\| sotto 5°/s |
| `prove_volo.cpp` | «SAU: ritorno all'orizzonte da un assetto inusuale» | 3000 m, rollati e in salita: dopo 15 s rollio sotto 3°, traiettoria entro 5°; la cloche a 0,5 lo scollega |
| `prove_volo.cpp` | «SAU: quota barometrica tenuta» | 1500 m, 30 s: entro il 2% |
| `prove_volo.cpp` | «volo: determinismo bit per bit» | due voli con la stessa cloche danno la stessa impronta |
| `prove_sistemi.cpp` | «sistemi: l'idraulica: una perdita lascia a secco, uno solo rallenta i comandi, nessuno li blocca» | un impianto: in 0,25 s si rolla meno; nessuno: l'equilibratore non si muove a cloche tirata |
| `prove_sistemi.cpp` | «avionica: un generatore basta; senza tutti e due si va a batteria, e poi le superfici stanno ferme» | a batteria il SAU non funziona; la fine della batteria, con le superfici ferme, la prova non la raggiunge |
| `prove_sistemi.cpp` | «avionica: il SAU muto lascia i comandi, il Relyef muto spegne il suolo, il calcolatore muto toglie l'indice» | SAU guasto: il modo si spegne e i tasti non lo riaccendono; l'Ekran dice SAU |
| `prove_sistemi.cpp` | «lancette: il pitot fermo blocca la velocità e il SAU, la statica la quota, il giroscopio se ne va; da sane sono il vero» | pitot fuori uso: SAU spento |
| `prove_rotta.cpp` | «circuitazione: gira attorno al punto, alla quota e al raggio voluti» | 6 km da 2500 m, 240 s: raggio fra 5,7 e 6,3 km, quota entro 40 m, inclinazione sotto 56°; R+ quattro volte: +2 km; VER; la cloche lo scollega |
| `prove_rotta.cpp` | «circuitazione: col raggio troppo stretto l'inclinazione resta al limite e il volo regge» | 1,5 km chiesti: inclinazione sotto 57°, quota entro 80 m, raggio fra 1,5 e 6 km, velocità sopra 120 m/s, niente schianto |
| `prove_rotta.cpp` | «SAU: la rotta segue i punti del piano in ordine, alla quota impostata, e alla fine resta in quota» | quota entro 60 m, inclinazione sotto 45°, punti in ordine, poi QUOTA |
| `prove_rotta.cpp` | «SAU: col calcolatore in RIT la ROTTA va alla Sosna e sopra la base ci gira attorno; il piano resta dov'era (0.72.4)» | da 18 km: in CIR entro 4 km dalla base, dopo 60 s ancora entro 5 |
| `prove_rotta.cpp` | «SAU: la quota si cambia a passi di 100 m, in salita morbida, e passa fra i modi senza saltare» | +500 m: entro 25 m in 90 s, sotto 2,2 g; la quota impostata resta fra ROTTA, CIR, QUOTA |
| `prove_rotta.cpp` | «SAU: un punto troppo stretto si sorvola lo stesso, senza girargli attorno, e la rotta cambiata si segue» | punto a 3 km di lato: passato dopo oltre 20 s, a meno di 2 km; `H` passa all'orizzonte |
| `prove_rotta.cpp` | «SAU: in cerchio si sceglie la quota di stazionamento, e l'aereo ci va continuando a girare» | +500 m e −300 m entro 25 m, continuando a girare |
| `prove_rotta.cpp` | «SAU: l'ippodromo sul punto scelto, con le gambe e le curve che dice, la quota impostata e la torretta che tiene il punto sulla gamba» | almeno 2 sorvoli, il più vicino sotto 300 m, quota entro 60 m |
| `prove_rotta.cpp` | «SAU: un ippodromo che uscirebbe dalla zona non parte, e resta il cerchio» | «IPPODROMO: FUORI DALLA ZONA» |
| `prove_rotta.cpp` | «suolo: il tasto gira fra morbida, dura e spento, l'altezza va da 200 a 1500 m, e la cloche scollega l'automatico lasciando il direttore» | il giro dei tasti, i limiti, il direttore dopo la cloche |
| `prove_rotta.cpp` | «suolo: a SAU spento è il direttore, fino a 100 m, e inserendo il SAU l'altezza torna ad almeno 200 m» | 100 m a direttore, 200 in automatico |
| `prove_rotta.cpp` | «suolo: sotto metà del minimo la cabrata automatica livella le ali, sale e lascia il SAU in quota» | da 90 m: niente schianto, oltre 250 m, QUOTA; la cloche interrompe la cabrata |
| `prove_rotta.cpp` | «suolo: tiene la velocità di quando si è inserito, e toccando la manetta si sceglie la nuova» | in dura, 200 s: entro l'8% |
| `prove_rotta.cpp` | «suolo: fra le colline, a 200 m, in regolazione dura l'ippodromo non tocca; a quota fissa lo stesso volo finisce a terra» | 694 m di dislivello in 10 km: minima oltre 120 m; senza SUO, schianto |

Le misure più larghe sul volo sul suolo (972 voli, altezze minime e medie, carichi) sono nel volume 1, §3.4.1, e nel
`engine/README.md`, nodo 16.

## B3.8 Fonti

- Dossier 09: §3.1 (comandi sovietici veri), §3.2 (SDU-6S), §3.3 (SAU-6S), §3.4 (guasti). Dossier 25 §C3 (la cloche
  sulle ruote).
- Codice: `engine/nucleo/src/volo.cpp` (`Aereo::leggi_di_controllo`, `Aereo::sau`, `Aereo::sau_rotta`,
  `Aereo::sau_circuito`), `engine/nucleo/include/nucleo/volo.hpp`, `engine/app/volo_rotta.cpp`,
  `engine/app/volo_prova.cpp` (`passo`, `effetti_avionica`), `engine/app/volo_mfd.cpp` (tasti della pagina SAU),
  `engine/app/volo_hud.cpp` (avvisi e righe del SAU), `engine/app/volo_comandi.cpp` (limite con la massa),
  `engine/piattaforma/src/ingressi.cpp`, `engine/piattaforma/src/comandi.cpp`, `engine/app/comandi_dati.hpp`.
- Dati: `data/aerei/prizrak/comandi_volo.toml`; `data/aerei/prizrak/configurazione.toml` per flap, aerofreno e carrello.
- `engine/README.md`: «Il modello di volo», «Il computer di bordo (nodo 9)», «La pagina SAU (nodo 11)», nodo 16,
  «I comandi del cockpit collegati (correzione 0.72.4)».
- Volume 1: capitolo 3, §3.2–3.4 e §3.12; capitolo 2, §2.10 e §2.12. La navigazione (inerziale, FIX, RSBN) è del
  capitolo C7; il Relyef come emettitore dei capitoli C2 e C5.
