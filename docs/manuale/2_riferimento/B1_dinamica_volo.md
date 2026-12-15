# B1 — Dinamica di volo a 6 gradi di libertà

## B1.1 Cosa simula

Il Prizrak è un corpo rigido con sei gradi di libertà: tre di posizione e tre di rotazione. Ogni sotto-passo il
modello somma le forze dell'aria, della spinta, del peso e del suolo, e ne ricava come si muove e come ruota. Le forze
dell'aria escono da una tabella di coefficienti a somma di contributi: l'ala, l'equilibratore, i flap, il carrello, i
danni. Lo stesso conto regge il volo, la corsa sulle ruote, la pancia sul cemento e l'ammaraggio.

L'uso in cabina sta nel volume 1, capitolo 3. Qui ci sono le formule, i numeri e da dove vengono.

## B1.2 Stato

*Nel gioco*, scritto alla 0.72.6 (8/11/2026), riletto alla 0.104.0 (15/12/2026). È entrato a pezzi:

| Parte | Nodo, versione |
|---|---|
| Corpo rigido, ISA, aerodinamica, fly-by-wire, motori | nodo 3 (3/11/2026) |
| Danni dei sistemi: idraulica, motori, resistenza dei fori | nodo 10 |
| Turbolenza di Dryden | nodo 16, 0.16.0 |
| Vento medio, ghiaccio | nodo 39, 0.39.0 |
| Regole del volo (`RegoleVolo`) | nodo 47, 0.47.0 |
| Scia di un altro aereo | nodo 51, 0.51.0 |
| Flap, aerofreno e carrello in volo (`ContributoAero`) | nodo 56, 0.56.0 |
| Struttura che cede: fattori di stabilità e di comando | nodo 58, 0.58.0 |
| Ruote, freni, sterzo, effetto suolo | nodo 59, 0.59.0 |
| Pancia e scafo | nodo 61, 0.61.0 |
| Ammaraggio | nodo 66, 0.66.0 |
| Gamba di 2,33 m | 0.70.0 |
| Massa e baricentro del carico di missione (regola `carico_075`) | 0.75.0 |

Quello che il dossier 09 prevede e il codice non fa è elencato in §B1.6. Le leggi del fly-by-wire e dell'autopilota
sono del capitolo B3; motori, carburante e baricentro del B2; il passo fisso e l'integratore dell'A1.

## B1.3 Il modello

Tutto il modello sta in `engine/nucleo/src/volo.cpp` e `engine/nucleo/include/nucleo/volo.hpp`, salvo dove detto. I
numeri vengono da `data/aerei/prizrak/aereo.toml` (aerodinamica, masse, inerzie) e `configurazione.toml` (flap,
aerofreno, carrello, suolo).

### B1.3.1 Lo stato e gli assi

`StatoVolo` (`volo.hpp:109`) ha tredici numeri:

| Simbolo | Che cos'è | Unità |
|---|---|---|
| x, y, z | posizione nel piano locale del terreno: est, nord, su | m |
| u, v, w | velocità **rispetto all'aria** negli assi corpo | m/s |
| q₀, q₁, q₂, q₃ | quaternione d'assetto, dal corpo al riferimento NED | — |
| p, q, r | velocità di rollio, beccheggio, imbardata | rad/s |

**Assi corpo**: x avanti, y a destra, z in basso. **NED** (nord, est, giù) è il riferimento locale per l'assetto. Gli
angoli di Eulero (prua, beccheggio, rollio, sequenza 3-2-1) si ricavano dal quaternione solo per strumenti e IA
(`Aereo::prua`, `beccheggio`, `rollio`). La Terra è piatta e non ruota (capitolo A2).

### B1.3.2 Le equazioni del moto

`Aereo::derivate` (`volo.cpp:407`). Massa m e inerzie sono quelle del sotto-passo. X, Y, Z sono le forze in assi corpo
(aria, spinta, suolo); L, M, N i momenti di rollio, beccheggio, imbardata.

Traslazione (Newton negli assi corpo, con la gravità portata in assi corpo dal quaternione):

    u̇ = r·v − q·w + X/m + gx
    v̇ = p·w − r·u + Y/m + gy
    ẇ = q·u − p·v + Z/m + gz
    gx = −g₀·sinθ,  gy = g₀·cosθ·sinφ,  gz = g₀·cosθ·cosφ,  g₀ = 9,80665 m/s²

Rotazione (Eulero, aereo simmetrico, un solo prodotto d'inerzia Ixz):

    Γ = Ixx·Izz − Ixz²
    ṗ = [Izz·L + Ixz·N + Ixz·(Ixx − Iyy + Izz)·p·q − (Izz·(Izz − Iyy) + Ixz²)·q·r] / Γ  (+ ṗ_scia)
    q̇ = [M + (Izz − Ixx)·p·r − Ixz·(p² − r²)] / Iyy
    ṙ = [Ixz·L + Ixx·N + (Ixx·(Ixx − Iyy) + Ixz²)·p·q − Ixz·(Ixx − Iyy + Izz)·q·r] / Γ

Assetto:

    q̇uat = ½ · quat ⊗ (0, p, q, r)

Posizione: la velocità corpo portata nel NED, **più il vento** (§B1.3.5):

    ẋ = v_est + vento_est,  ẏ = v_nord + vento_nord,  ż = −v_giù

**Inerzie.** Ixx, Iyy, Izz, Ixz sono tabelle per massa totale, interpolate in linea e bloccate agli estremi
(`Tabella1D`, `volo.cpp:85`). La massa è vuoto + pilota + carico + carburante + carburante chiuso nei serbatoi + `dm`
dei pezzi persi (`volo.cpp:783`). Massa e inerzie si aggiornano dopo ogni sotto-passo, non dentro i quattro stadi
dell'integratore. Il conto delle masse è del capitolo B2.

### B1.3.3 Integrazione e quaternione

`Aereo::passo` (`volo.cpp:688`) divide il passo del gioco in sotto-passi da 1/120 s: due per ogni passo di 1/60 s.
Per ogni sotto-passo, in quest'ordine:

1. avanza la turbolenza;
2. leggi di controllo e attuatori (capitolo B3);
3. motori e consumo (capitolo B2);
4. RK4 (Runge-Kutta del quarto ordine) sul corpo rigido, con superfici e spinta ferme nel sotto-passo;
5. ruote e scafo: chi tocca, e quanto carica ogni gamba;
6. **il quaternione si rinormalizza**: q ← q/|q| (`volo.cpp:734`). RK4 non ne conserva la norma;
7. massa, inerzie e uscite (α, β, Mach, fattore di carico).

Il perché di RK4 e del passo, e il determinismo bit per bit, sono del capitolo A1.

### B1.3.4 L'atmosfera ISA

`isa` (`volo.cpp:67`). ISA è l'atmosfera standard internazionale (ICAO). La quota è z, bloccata fra −500 e 20 000 m:

    troposfera, h ≤ 11 000 m:   T = 288,15 − 0,0065·h       p = 101 325·(T/288,15)^5,25588
    stratosfera, 11–20 km:      T = 216,65                 p = 22 632,06·exp(−g₀·(h − 11 000)/(R·216,65))
    ρ = p/(R·T)    a = √(1,4·R·T)    R = 287,053 J/(kg·K)

T in K, p in Pa, ρ in kg/m³, a (velocità del suono) in m/s. Lo stesso modulo lo usano le armi (`armi.cpp`). Il
giorno caldo o freddo non c'è: il volo vede sempre la ISA (§B1.6).

### B1.3.5 L'aria attorno all'aereo

**Il vento medio** non fa forza. Lo stato u, v, w è già rispetto all'aria: il vento si aggiunge solo alla posizione
(`Aereo::vento`, `volo.hpp:181`) e alla velocità delle ruote sul suolo. Il valore lo dà il meteo ogni secondo, alla
quota sul suolo dell'aereo (`volo_tempo.cpp:81`; il meteo è del capitolo E2). Un cambio di vento sposta la velocità sul
suolo, non quella all'aria.

**La raffica** e **la scia** di un altro aereo, invece, entrano nelle forze. `Aereo::in_aria` (`volo.hpp:266`) toglie
dalla velocità corpo la raffica (uₜ, vₜ, wₜ) e l'aria mossa dalla scia, e su quello si calcola l'aerodinamica:

    u_aria = u − uₜ − u_scia,  v_aria = v − vₜ − v_scia,  w_aria = w − wₜ − w_scia

La raffica è il modello di Dryden della MIL-F-8785C, la norma militare americana sulle qualità di volo (`Turbolenza`, `volo.cpp:803–846`), dal vento a 6 m (W20)
moltiplicato per la regola `turbolenza`. Sotto i 300 m (1000 ft), con h in piedi:

    σw = 0,1·W20    Lw = h    σu = σv = σw/(0,177 + 0,000823·h)^0,4    Lu = Lv = h/(0,177 + 0,000823·h)^1,2

h vale almeno 30 ft. Fra 1000 e 2000 ft le scale vanno in linea verso 1750 ft (533 m); le σ restano quelle dei 1000 ft
(STIMA: la tabella della norma per l'alta quota non è nel dossier). u è un filtro del primo ordine, v e w del secondo,
una volta per sotto-passo, col generatore deterministico. Non ci sono raffiche di rotazione: p, q, r vengono solo dalla
risposta dell'aereo.

La scia (nodo 51) dà anche un'accelerazione di rollio, dalla differenza Δw di vento verticale fra le due semiali
(`Aereo::scia`, `volo.cpp:680`; STIMA a strisce, CLα 3,5 /rad):

    ṗ_scia = −½·ρ·V·(S/2)·3,5·Δw·(b/4) / Ixx

**I dati d'aria** (`forze_aereo`, `volo.cpp:257`), dalla velocità all'aria:

    V = max(√(u² + v² + w²), 1 m/s)    α = atan2(w, u)    β = asin(v/V)
    Mach = V/a    q̄ = ½·ρ·V²
    p̂ = p·b/(2V)    q̂ = q·c̄/(2V)    r̂ = r·b/(2V)

α è l'incidenza, β la derapata, q̄ la pressione dinamica, c̄ la corda media aerodinamica, b l'apertura. p̂, q̂, r̂ sono
le velocità angolari adimensionali. La **velocità indicata** del cockpit è V·√(ρ/1,225): è la velocità equivalente,
senza la correzione di comprimibilità (`volo.cpp:759`).

### B1.3.6 Portanza

`volo.cpp:271`:

    CL = [CL(α)·f_M(Mach) + CLq·q̂ + CLδe·δe]·k_suolo + ΔCL

- **CL(α)** è una tabella da −20° a 90°. A piccoli α la pendenza è 3,2 /rad; poi la portanza vorticosa degli spigoli,
  secondo l'analogia di Polhamus (CL = Kp·sinα·cos²α + Kv·cosα·sin²α), **contenuta** dai flap di bordo d'attacco: la
  formula pura darebbe 1,24 a 20°, la tabella dà 0,99. Il massimo utile è 1,05 a 24°. Oltre lo stallo, la forma
  dell'F-16 riscalata.
- **f_M** è il fattore di Mach: sale a 1,19 a M 0,9 (pendenza dell'ala col DATCOM, il manuale dei metodi semi-empirici dell'aviazione americana), scende a 0,75 a M 2. Moltiplica tutta
  la curva, anche la parte vorticosa.
- **CLq·q̂** e **CLδe·δe** (δe in radianti, positivo muso giù) sono piccoli: servono alla dinamica, non alle
  prestazioni.
- **k_suolo** è l'effetto suolo (§B1.3.11); **ΔCL** viene dai flap e dai danni (§B1.3.10).

### B1.3.7 Resistenza

`volo.cpp:272–285`:

    CD = CD0 + ΔCD_extra + ΔCD_regola + ΔCD + ΔCD_onda(Mach) + K(CL, Mach)·CL²
    se |α| > 25°:  CD = max(CD, CD_alto(|α|))

**K subsonico** (M ≤ 0,95), dal metodo della depressione di bordo d'attacco: 0,126 fino a |CL| = 0,55
(`cl_rottura`); poi lineare fino a 0,20 a |CL| = 1,05; costante oltre. Il bordo affilato perde la depressione e la
resistenza indotta cresce.

**K supersonico** (M ≥ 1,05), formula di Raymer, con AR l'allungamento e Λ la freccia del bordo d'attacco:

    K_sup = AR·(M² − 1)·cosΛ / (4·AR·√(M² − 1) − 2)

Fra M 0,95 e 1,05 K va in linea dal subsonico al valore di Raymer a M 1,05 (la formula vale 0 a M 1). **ΔCD_onda** è
la resistenza d'onda, una tabella per Mach. **CD_alto** è la resistenza dopo lo stallo, come una lastra.

ΔCD_extra raccoglie le resistenze aggiunte una volta e tenute (`Aereo::aggiungi_resistenza`): i fori delle schegge
(+0,0008 a colpo, `sistemi.hpp:30`; capitolo E1), la baia bloccata aperta (+0,01, `volo_prova.cpp:2160`), il
tettuccio via all'eiezione (+0,02), lo sportello del cannone per quanto è aperto (dalla 0.79.0: ΔCdA dei dati del cannone
sulla superficie alare, `volo_cannone.cpp:163`; capitolo D1), il ghiaccio (+0,0025 per mm fino a 0,03, `volo_tempo.cpp:16`; capitolo E2).
ΔCD_regola è la regola `resistenza` (§B1.3.15).

### B1.3.8 Beccheggio

`volo.cpp:287–289`:

    Cm = Cm0 + Cmα(Mach)·α + Cmq·q̂ + Cmδe·δe·k_coda + ΔCm − CL·Δx_cg/c̄
    Cmα(Mach) = Cmα_sub + (Cmα_super − Cmα_sub)·t,   t = (Mach − 0,9)/0,2 bloccato fra 0 e 1

- In subsonico **Cmα = +0,093**: l'aereo è **instabile**, con un margine statico di −2,9% di c̄ a M 0 e −2,4% a M 0,9
  (margine = −Cmα/CLα). Senza fly-by-wire diverge.
- Da M 0,9 a 1,1 il fuoco arretra: **Cmα = −0,15**, stabile, +4,7% a M 1,2 e +5,5% a M 1,6.
- **k_coda** è l'efficacia dell'equilibratore: cala con l'aerofreno aperto e con la coda ceduta.
- **Δx_cg** è lo spostamento del baricentro in avanti, in metri: dal carburante che non è dove deve
  (`sistemi.cpp:202`, capitolo B2) e dai pezzi persi. Il baricentro in avanti dà muso giù.

### B1.3.9 Laterale e direzionale

`volo.cpp:286`, `290–291`:

    CY = CYβ·β + CYδr·δr
    Cl = Clβ(α)·β + Clp·p̂·f_clp + Clr·r̂ + Clδa·δa·f_clda + Clδr·δr + ΔCl
    Cn = Cnβ(α)·β·f_cnb + Cnp·p̂ + Cnr·r̂·f_cnr + Cnδa·δa + Cnδr·δr·f_cndr

δa è il comando di rollio (sul Prizrak alettoni ed elevoni, con lo stabilizzatore differenziale), δr il timone: entrambi in radianti. Clβ e Cnβ
sono tabelle per α da 0° a 40°. **Cnβ cala ad alto α**: 0,10 a 0°, 0,05 a 20°, zero a circa 28°, −0,04 a 40°. Oltre i
28° l'aereo non torna da solo contro la derapata: è la fusoliera a spigoli. Clβ è l'effetto diedro. Clp e Cnr sono gli
smorzamenti; Cnδa negativo è l'imbardata inversa; Clδr viene dalle derive inclinate di 30°. I fattori f_… valgono 1
di serie: li cambia la struttura (§B1.3.10).

### B1.3.10 Dai coefficienti alle forze

`volo.cpp:294–301`. S è la superficie alare, T la spinta, ca = cosα, sa = sinα:

    X = q̄·S·(−CD·ca + CL·sa) + T + q̄·fx_q
    Y = q̄·S·CY + q̄·fy_q
    Z = q̄·S·(−CD·sa − CL·ca) + q̄·fz_q + fz_n
    L = q̄·S·b·Cl + q̄·l_q
    M = q̄·S·c̄·Cm + q̄·m_q
    N = q̄·S·b·Cn + N_motori + q̄·n_q

La spinta T è lungo l'asse x, per il baricentro. N_motori è l'imbardata dei due motori diversi, ±1,1 m × spinta di
ciascuno (`volo.cpp:662`, capitolo B2). Il fattore di carico che si sente sul sedile è nz = −Z/(m·g₀), ruote comprese
(`calcola_uscite`, `volo.cpp:667`).

**`ContributoAero`** (`configurazione.hpp:13`) porta dentro tutto ciò che si aggiunge all'aereo pulito. Lo riempiono
la configurazione (flap, aerofreno, gambe: `Configurazione::forze`, `configurazione.cpp:331`), la struttura
(`Struttura::aggiungi_a`, `struttura.cpp:243`) e il volo (`VoloProva::struttura_passo`, `volo_comandi.cpp:351`):
paracadute, baricentro, effetto suolo. Ogni passo si ricompone da zero.

| Campo | Entra in | Chi lo scrive |
|---|---|---|
| `dcl`, `dcd`, `dcm`, `dcll` | ΔCL, ΔCD, ΔCm, ΔCl | flap; struttura deformata o ceduta |
| `coda` | k_coda su Cmδe | aerofreno (fino a −4%); coda ceduta (×0,7) |
| `effetto_suolo` | k_suolo su CL | il volo, vicino al suolo (§B1.3.11) |
| `fx_q`, `fy_q`, `fz_q` (m²) | forza = q̄ × questo | aerofreno, gambe (D/q), paracadute (−35 m²) |
| `l_q`, `m_q`, `n_q` (m³) | momento = q̄ × questo | aerofreno, gambe, dove stanno davvero |
| `fz_n` (N) | forza in z | il tremolio dell'aerofreno, 10 Hz |
| `f_cnb`, `f_cnr`, `f_cndr`, `f_clda`, `f_clp` | moltiplicano Cnβ, Cnr, Cnδr, Clδa, Clp | struttura: deriva, coda, ala che cedono |
| `dm` (kg), `dx_cg` (m) | massa; −CL·Δx_cg/c̄ | pezzi persi; carburante fuori posto |

Le forze delle superfici stanno nella posizione vera del pezzo, e i momenti vengono da soli. Una gamba fuori, per
esempio, è una forza −q̄·(D/q), dove D/q è la sua area di resistenza, alla sua quota z e al suo lato y: dà resistenza, muso giù (m_q = −z·D/q) e imbardata
(n_q = y·D/q). L'aerofreno è una forza normale al pannello, q̄·Cn(δ)·A, con Cn(δ) = 1,15·(δ/50°)^0,7 ridotto da α e
Mach, applicata al centro del pannello. I flap danno ΔCL = 0,14·(f_s + f_d)/2 e ΔCD = 0,024·(f_s² + f_d²)/2, con f la
frazione dei 30°; l'asimmetria dà ΔCl = −0,020·(f_d − f_s). Quanto valgono i danni, e quando, è del capitolo E1; come
si comandano flap, aerofreno e carrello, del volume 1, capitolo 3, §3.8.

### B1.3.11 Effetto suolo

`volo_comandi.cpp:373–377`, solo con la regola `ruote`. h è quanto le ruote stanno sopra la loro posizione da fermi:
h = z − z_suolo − (gamba − 0,25 m). Se h < b:

    k_suolo = 1 + 0,12·(1 − max(h, 0)/b)²

Con b = 14 m: 1,12 a ruote sulla pista, 1,09 a 1,6 m, 1,03 a 7 m, niente da 14 m in su. Il +12% al contatto è quello
del dossier 09 §1.7; come cala con la quota è STIMA. Moltiplica la portanza della tabella, CLq e CLδe, non quella dei
flap. Non tocca la resistenza indotta né il beccheggio (§B1.6).

### B1.3.12 Le ruote: molla, smorzatore, attrito

`Aereo::ruote` (`volo.cpp:332`), dentro le derivate, quindi dentro RK4. Il contatto si accende entro 12 m dal suolo
(`VoloProva::ruote_passo`, `volo_prova.cpp:5374`). `ContattoSuolo` (`volo.hpp:124`) ha tre gambe e sette punti di
scafo; `contatto_ruote` (`volo.cpp:306`) lo riempie dai dati del carrello e dai comandi. Per ogni gamba giù e bloccata:

1. Dove sta la ruota: il punto (x, y, z) dal baricentro, girato col quaternione. **p** è quanto è dentro il suolo; se
   p ≤ 0 la gamba non fa niente.
2. Sua velocità sul suolo: quella del corpo, più ω × r, più il vento.
3. **Forza normale**, molla e smorzatore lineari, che non tirano mai:

       N = max(0, k·p + c·ṗ)

4. **Attrito longitudinale e laterale**, lungo la direzione della ruota sul piano (girata dallo sterzo):

       F_lon = clamp(−v_lon·C_lon, ±[(μ_rot + μ_gomma)·N + min(F_freno, μ_f·N)])
       F_lat = clamp(−v_lat·6·10⁴, ±μ_lat·N)

   C_lon vale 10⁵ N/(m/s), 10⁶ coi freni. μ_f è 0,9 da fermi (|v_lon| < 0,5 m/s) e μ_freni strisciando. μ_gomma vale
   0,25 con la gomma a terra.
5. Forze e momenti tornano in assi corpo e si sommano: L += y·Fz − z·Fy, M += z·Fx − x·Fz, N += x·Fy − y·Fx.

**I freni**: F_freno = 120 kN × comando per ruota principale; oltre un quarto di pedaliera il freno di quel lato
scarica quello dell'altro (`volo.cpp:325`). **Lo sterzo** del ruotino: ±31° fino a 50 km/h, poi giù fino a ±8° a
80 km/h, ±8° fino a 250, zero da 280 km/h; senza idraulica niente sterzo. **Il fondo**: pista e strada col cemento,
il resto con l'erba (`volo_prova.cpp:5393`). Il riscaldamento dei freni e lo scoppio delle gomme, le gambe che cedono,
la torre: uso a terra, volume 1, capitolo 3, §3.10 e §3.13.

Sulle ruote il fly-by-wire non cerca un carico: la cloche chiede un rateo di beccheggio (capitolo B3).

### B1.3.13 Scafo, pancia e acqua

Senza ruote tocca **lo scafo**: sette punti fissi sotto la pancia e la coda, ognuno una molla da 1,5·10⁶ N/m e uno
smorzatore da 3·10⁵ N·s/m (`volo.hpp:131`, STIMA). L'attrito va contro la velocità sul suolo, senza direzione della
ruota (`volo.cpp:367–386`):

    F = μ_scafo·N·min(v/0,5 m/s, 1)

| Fondo | μ_scafo | Fonte |
|---|---|---|
| Cemento, strada | 0,22 | dossier 24 §A3.3 |
| Prato | 0,35 | dossier 24 §A3.3 |
| Altro suolo | 0,55 | dossier 24 §A3.3 |
| Acqua, con la regola `ammaraggio` | 1,8 | tarato sui 100–200 m del dossier 24 §P2 (STIMA) |

Lo scafo è spento con la regola senza schianti (`scafo_attivo = schianto`, `volo_prova.cpp:5400`).

**L'acqua** è un suolo come gli altri, con l'attrito più alto: è lui a fermare l'aereo. Al primo contatto
`VoloProva::acqua_primo_contatto` (`volo_prova.cpp:5711`) classifica l'urto. Lo spezzano il carrello fuori, una discesa
oltre 5 m/s, un rollio oltre 10° o il muso sotto 2°; è duro sotto 5° o oltre 3 m/s di discesa. I motori si spengono.
Poi `VoloProva::acqua_passo` (`volo_prova.cpp:5742`) conta soltanto il tempo a galla, da 15 a 60 s dal seme (STIMA):
non c'è galleggiamento fisico. Le conseguenze sono del volume 1, capitolo 3, §3.14.

### B1.3.14 L'equilibrio di partenza

`Aereo::inizia` (`volo.cpp:438`) mette l'aereo in volo livellato alla quota, prua e velocità date:

1. CL voluto = m·g₀/(q̄·S); α per bisezione su CL(α)·f_M fra −5° e 22°, cinquanta passi;
2. beccheggio = α, ali livellate;
3. δe = −(Cm0 + Cmα_sub·α)/Cmδe;
4. manetta di equilibrio: spinta = resistenza, con la spinta a secco del capitolo B2.

Azzera `ContributoAero` e il contatto col suolo. `inizia_a_terra` (`volo.cpp:394`) mette l'aereo fermo sulle ruote, al
minimo, col baricentro a gamba − 0,25 m sul suolo.

### B1.3.15 Le regole del volo

`RegoleVolo` (`engine/app/regole.hpp:15`) cambia la fisica dalle opzioni. Vale dal decollo (`VoloProva::imposta_regole`,
`volo_comandi.cpp:114`), e il debriefing dice che il volo non è standard. Quelle che toccano la dinamica:

| Regola | Di serie | Campo | Che cosa fa | Nastri vecchi |
|---|---|---|---|---|
| `spinta` | 1 | 0,1–3 | moltiplica la spinta di ogni motore (`volo.cpp:649`) | sul nastro |
| `resistenza` | 1 | 0,1–3 | aggiunge ΔCD = CD0·(r − 1): moltiplica solo CD0 (`volo.hpp:184`) | sul nastro |
| `consumo` | 1 | 0–5 | moltiplica il consumo (capitolo B2) | sul nastro |
| `nz_max` | 7 g | 2–15 | sostituisce il limite di g del fly-by-wire (capitolo B3) | sul nastro |
| `alfa_max` | 24° | 5–60 | sostituisce il limite di α (capitolo B3) | sul nastro |
| `schianto` | sì | — | spento: niente scafo, e l'aereo resta 1 m sopra il suolo (`Aereo::appoggia`, `volo_prova.cpp:2747`) | sul nastro |
| `ruote` | sì | — | spento: niente ruote né effetto suolo; schianto sotto 1 m invece di 0,2 m di baricentro | spento per i nastri prima della 0.59, non si scrive |
| `ammaraggio` | sì | — | spento: niente μ 1,8; l'acqua oltre 60 km/h è uno schianto | spento prima della 0.66, non si scrive |
| `carrello_lungo` | sì | — | gamba di 2,33 m; spento, 2,0 m (`VoloProva::gamba_m`, `volo_prova.cpp:5504`): cambiano contatto, altezza da fermi ed effetto suolo | spento prima della 0.70, non si scrive |
| `vento` | sì | — | spento: vento medio a zero | sul nastro |
| `turbolenza` | 1 | 0–5 | moltiplica W20 della turbolenza | sul nastro |

I nastri vecchi li riconosce `ScenaReplay` dalla versione nell'intestazione (`scena_replay.cpp:92–196`). Per i nastri
prima della 0.58 la struttura è indistruttibile: i fattori di §B1.3.10 restano a 1 (capitolo E1).

## B1.4 Parametri

Tabelle scritte a mano da `data/aerei/prizrak/aereo.toml` e `configurazione.toml`, versione 0.72.6. Le confidenze
sono quelle che `aereo.toml` riporta dal dossier 09.

**Geometria e masse**

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Superficie S | 62,0 | m² | `[riferimenti]` | dossier 09 §2.2, come il Su-27 | [M] |
| Apertura b | 14,0 | m | `[riferimenti]` | dossier 09 §2.2 | [B] |
| Corda media c̄ | 5,08 | m | `[riferimenti]` | CALCOLO, dossier 09 §2.2 | [B] |
| Massa a vuoto + pilota + carico | 15 300 + 100 + 1391 | kg | `[masse]` | dossier 09 §5.1–5.2 | [B] |
| Ixx, Iyy, Izz, Ixz a 21 650 kg | 70 000; 359 000; 429 000; 6700 | kg·m² | `[masse]` | dossier 09 §5.4, raggi d'inerzia dell'F-16 | [B] |
| Le stesse a 17 500 e 26 300 kg | 57 000…85 000; 290 000…436 000; 346 000…521 000; 5400…8000 | kg·m² | `[masse]` | dossier 09 §5.4 | [B] |

**Portanza e resistenza**

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| CL(α) | −0,85 a −20°; 0 a 0°; 0,28 a 5°; 0,57 a 10°; 0,82 a 15°; 0,99 a 20°; 1,05 a 24°; 1,02 a 28°; 0,85 a 45°; 0 a 90° | — | `[aero.portanza]` | dossier 09 §2.3–2.4; post-stallo forma F-16 (NASA TP-1538, galleria del vento) | [B] |
| f_M | 1,0 a M 0; 1,13 a 0,8; 1,19 a 0,9; 1,15 a 1,0; 1,0 a 1,2; 0,85 a 1,6; 0,75 a 2,0 | — | `[aero.portanza]` | DATCOM, dossier 09 §2.2 [M]; transonico e supersonico [B] | [M]/[B] |
| CLq | 5,0 | /rad | `cl_q` | dalla coda, dossier 09 §2.1 | [B] |
| CLδe | 0,45 | /rad | `cl_de` | −Cmδe·c̄/l_t; F-16 0,44 [A] | [B] |
| CD0 | 0,021 | — | `cd0` | dossier 09 §2.4, vernice RAM compresa | [B] |
| ΔCD d'onda | 0 fino a M 0,8; 0,002 a 0,9; 0,013 a 1,0; 0,025 a 1,1–1,2; 0,019 a 1,6; 0,016 a 2,0 | — | `dcd_onda` | profilo F-16 di JSBSim (motore di volo aperto) [A] +10% | [B] |
| K subsonico | 0,126 fino a CL 0,55 | — | `k_subsonico`, `cl_rottura` | depressione di bordo d'attacco, S ≈ 0,85, dossier 09 §2.3 | [M] metodo, [B] valore |
| K a CL 1,05 | 0,20 | — | `k_alto` | dossier 09 §2.3 | [B] |
| AR, Λ bordo d'attacco | 3,16; 48,0° | —, ° | `allungamento`, `freccia_bordo_attacco_deg` | CALCOLO, dossier 09 §2.2 | [B] |
| K supersonico | formula di Raymer: 0,106 a M 1,05; 0,146 a 1,2; 0,260 a 1,7; 0,319 a 2,0 | — | `volo.cpp:280` | dossier 09 §2.4 | [M] |
| CD dopo lo stallo | 0,60 a 30°; 1,10 a 45°; 1,50 a 60°; 1,80 a 90° | — | `cd_alto` | lastra | [B] |

**Beccheggio**

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Cm0 | 0 | — | `cm0` | — | [B] |
| Cmα subsonico | +0,093 (margine −2…−3%) | /rad | `cm_alfa` | dossier 09 §3.2 | [B] |
| Cmα supersonico | −0,15 (margine +5%) | /rad | `cm_alfa_supersonico` | dossier 09 §3.2 | [B] |
| Passaggio fra i due | M 0,9–1,1, lineare | — | `volo.cpp:287` | codice | STIMA |
| Cmq | −5,0 | /rad | `cm_q` | F-16 −5,23 [A] | [B] |
| Cmα̇ | −2,0 (letto, non usato) | /rad | `cm_alfa_punto` | — | [B] |
| Cmδe | −0,60 | /rad | `cm_de` | F-16 ~−0,5 | [B] |

**Laterale e direzionale** (tutto [B], ordini di grandezza dell'F-16 di Stevens & Lewis [A] riportati sull'ala da 62 m²)

| Grandezza | Valore | Unità | Dove |
|---|---|---|---|
| CYβ; CYδr | −0,90; 0,17 | /rad | `cy_beta`, `cy_dr` |
| Clβ(α) | −0,08 a 0°; −0,10 a 10°; −0,12 a 20°; −0,08 a 30°; −0,03 a 40° | /rad | `cl_beta` |
| Cnβ(α) | 0,10 a 0°; 0,09 a 10°; 0,05 a 20°; −0,01 a 30°; −0,04 a 40° | /rad | `cn_beta` |
| Clp; Clr | −0,40; 0,10 | /rad | `cl_p`, `cl_r` |
| Clδa; Clδr | 0,11 (F-16 0,14–0,15 [A]); 0,01 | /rad | `cl_da`, `cl_dr` |
| Cnp; Cnr | −0,03; −0,35 | /rad | `cn_p`, `cn_r` |
| Cnδa; Cnδr | −0,005; 0,06 | /rad | `cn_da`, `cn_dr` |

**Suolo** (da `configurazione.toml`, `[suolo]` e `[[carrello.gamba]]`, salvo dove detto)

| Grandezza | Valore | Unità | Dove | Fonte | Conf. |
|---|---|---|---|---|---|
| Gambe: x, y dal baricentro | anteriore 7,4, 0; principali −1,6, ±2,2 | m | `[[carrello.gamba]]` | dossier 25 §P2 | STIMA |
| Gamba sotto il baricentro | 2,33 (2,0 fino alla 0.69) | m | `z_m` | 4,6 m da fermi, dossier 01 §7.3 | [B] |
| k; c anteriore | 180 000; 30 000 | N/m; N·s/m | `k_n_m`, `c_n_s_m` | 0,25 m da fermi | STIMA |
| k; c principali | 400 000; 63 000 | N/m; N·s/m | `k_n_m`, `c_n_s_m` | 0,25 m da fermi | STIMA |
| μ rotolamento: cemento; erba | 0,03; 0,08 | — | `mu_rotolamento…` | Raymer, dossier 09 §6.2 | [M] |
| μ freni: cemento; erba | 0,4; 0,3 | — | `mu_freni…` | Raymer, dossier 09 §6.2 | [M] |
| μ laterale: cemento; erba | 0,7; 0,45 | — | `mu_laterale…` | — | STIMA |
| μ da fermi | 0,9 | — | `volo.cpp:354` | codice | STIMA |
| Rigidezza dell'attrito: lon; lon coi freni; lat | 10⁵; 10⁶; 6·10⁴ | N/(m/s) | `volo.cpp:356` | codice | STIMA |
| Freno per ruota | 120 000 | N | `freno_n` | — | STIMA |
| Sterzo | ±31° fino a 50 km/h; ±8° fino a 250 | °, km/h | `sterzo_deg`, `sterzo_kmh` | MiG-29, dossier 09 §6.1 | [M] |
| Effetto suolo al contatto | +12% | — | `volo_comandi.cpp:376` | dossier 09 §1.7 | [B]; la legge STIMA |
| Scafo: k; c | 1,5·10⁶; 3·10⁵ | N/m; N·s/m | `volo.hpp:131` | — | STIMA |
| Paracadute | D/q 35 | m² | `volo_comandi.cpp:379` | dossier 25 §B9 | [B] |

**Costanti del codice**: g₀ = 9,80665 m/s²; R = 287,053 J/(kg·K); γ = 1,4; sotto-passo 1/120 s (`volo.cpp:16–18`).

### B1.4.1 Prestazioni attese

`aereo.toml` ha in fondo diciannove righe `[[prestazioni]]` con valore atteso e tolleranza, dalla §7.1 del dossier 09.
Condizioni: 21 650 kg, ISA, armi nelle baie chiuse; limiti d'esercizio q̄ ≤ 73,8 kPa, M ≤ 1,70, 7 g, 24°. Le controlla
`tools/volo/prestazioni.py`, che legge solo `aereo.toml` e stampa: un modello a punto-massa con la stessa ISA, la
stessa polare (tabella di CL, K a tratti, Raymer, onda) e la spinta del capitolo B2, in volo livellato o in virata
coordinata, senza transitori. Controlla le tabelle, non il modello a 6 gradi di libertà.

Generata con `python3 -I tools/volo/prestazioni.py` l'8/11/2026, versione 0.72.6:

<!-- generato: prestazioni -->
```text
Prizrak T-6S monoposto — massa di prova 21650 kg, ISA
limiti d'esercizio: q ≤ 73.8 kPa, M ≤ 1.70, n ≤ 7 g, α ≤ 24°

prova                                       atteso  calcolato   scarto  toll.  ESITO  nota
----------------------------------------------------------------------------------------------------------------------------------
velocita_massima_suolo_kmh                1250.000   1249.619    -0.0%     2%  OK     M 1.020 = 1250 km/h, limite: q; la spinta da sola darebbe M 1.112
velocita_spinta_suolo_mach                   1.120      1.112    -0.7%     3%  OK     M 1.112 = 1362 km/h, limite: spinta
velocita_massima_secco_suolo_mach            1.010      1.008    -0.2%     3%  OK     M 1.008 = 1235 km/h, limite: spinta
velocita_massima_1000m_kmh                1310.000   1311.787    +0.1%     2%  OK     M 1.083 = 1312 km/h, limite: q; la spinta da sola darebbe M 1.151
velocita_massima_3000m_kmh                1440.000   1450.557    +0.7%     3%  OK     M 1.226 = 1451 km/h, limite: q; la spinta da sola darebbe M 1.245
velocita_massima_5000m_kmh                1610.000   1604.529    -0.3%     3%  OK     M 1.391 = 1605 km/h, limite: spinta
velocita_massima_8000m_kmh                1850.000   1815.984    -1.8%     3%  OK     M 1.637 = 1816 km/h, limite: spinta
velocita_massima_11000m_mach                 1.700      1.700    +0.0%     2%  OK     M 1.700 = 1806 km/h, limite: Mach di progetto; la spinta da sola darebbe M 1.815
velocita_spinta_11000m_mach                  1.820      1.815    -0.3%     3%  OK     M 1.815 = 1928 km/h, limite: spinta
velocita_massima_15000m_mach                 1.700      1.700    +0.0%     2%  OK     M 1.700 = 1806 km/h, limite: Mach di progetto; la spinta da sola darebbe M 1.775
velocita_massima_secco_5000m_mach            1.050      1.051    +0.1%     3%  OK     M 1.051 = 1212 km/h, limite: spinta
velocita_massima_secco_11000m_mach           1.080      1.088    +0.8%     3%  OK     M 1.088 = 1156 km/h, limite: spinta
rateo_salita_suolo_ms                      230.000    220.044    -4.3%    10%  OK     a M 0.89
tangenza_secco_m                         15500.000  14940.487    -3.6%     5%  OK     Ps = 5 m/s
tangenza_postbruciatore_m                17000.000  16673.862    -1.9%     5%  OK     Ps = 5 m/s
virata_sostenuta_1000m_gradi_s              17.500     16.151    -7.7%     9%  OK     a M 0.72, 6.99 g
virata_sostenuta_5000m_gradi_s              12.000     11.664    -2.8%     9%  OK     a M 0.90, 6.07 g
consumo_crociera_100m_kg_km                  5.300      5.367    +1.3%    10%  OK     M 0.69, L/D 4.60, 34% del massimale
consumo_crociera_11000m_kg_km                2.200      2.209    +0.4%    10%  OK     M 0.85, L/D 8.99, 49% del massimale

tutte le prove passano
```
<!-- fine: prestazioni -->

Lo script usa il punto decimale. Ps è l'energia specifica (la velocità di salita a velocità costante), L/D l'efficienza.

## B1.5 Cosa si sente in gioco

- **Lo tiene il calcolatore.** In subsonico l'aereo è instabile in beccheggio: per volare dritto a 850 km/h serve
  l'equilibratore un poco a picchiare (+0,28°, §B1.7). Il fly-by-wire lo fa da solo (volume 1, capitolo 3, §3.3). Oltre
  M 1,1 diventa stabile: il muso è più pesante e la stessa cloche dà meno virata.
- **La virata la decide K.** Fino a CL 0,55 la resistenza indotta è bassa; oltre, i bordi affilati perdono la
  depressione e l'aereo frena forte. A 1000 m la virata sostenuta migliore è circa 16 °/s a M 0,72, al limite di 7 g:
  tirare più a lungo, più piano, costa velocità.
- **Ad alto α la derapata morde.** Sopra i 28° Cnβ cambia segno. Il limitatore si ferma a 24°; con la regola `alfa_max`
  più larga l'aereo si mette di traverso. Oltre i 25° la resistenza salta a quella di una lastra, 0,60.
- **Il transonico costa.** Fra M 0,9 e 1,1 la resistenza d'onda cresce di 0,025, quanto il carrello fuori; insieme
  cambia il beccheggio. A secco si passa M 1 di poco (supercrociera leggera).
- **Vicino al suolo l'ala porta di più**: +12% sulle ruote. All'arrotondata l'aereo «galleggia» un poco; la
  resistenza invece non cala.
- **Il vento non si sente nelle mani**, solo nella rotta. La raffica sì: con molto vento, bassi, l'aereo sussulta.
  Il carico alare alto le attenua.
- **Le ruote sono vere molle**: la corsa di decollo cresce con la massa, i freni scaldano, una gamba sola fa girare.
  Sull'erba si rotola peggio, sull'acqua lo scafo si ferma in 100–200 m.

## B1.6 Limiti noti

**Semplificazioni del modello**

- **Forze dagli assi vento agli assi corpo senza β** (`volo.cpp:296–298`): con la derapata la resistenza non ha la
  componente laterale.
- **Spinta per il baricentro**: nessun momento di beccheggio dalla linea di spinta (capitolo B2).
- **Massa e inerzie aggiornate a fine sotto-passo**; le inerzie sono tabelle per massa, non somme per serbatoio; il
  carico di missione aggiunge solo la sua differenza dal carico di riferimento. **Il carico pesa dalla 0.75.0** (regola
  `carico_075`): lo sgancio e il getto alleggeriscono l'aereo e spostano il baricentro (§B2.3.9); senza la regola, nei
  nastri di prima, il carico è fisso.
- **CL a un solo ingresso** (α) per il fattore di Mach: la parte vorticosa ha la stessa legge di Mach di quella
  lineare. CLδe è lineare, senza dipendenza da α. Clβ e Cnβ dipendono solo da α (non da β né da Mach); le altre
  derivate laterali sono costanti. Oltre 40° e sotto 0° le tabelle laterali restano al valore dell'estremo.
- **Il wing rock** (rollio oscillante fra 25° e 35°, dossier 09 §2.3) non è modellato a parte.
- **K nel transonico**: fra M 0,95 e 1,05 K scende da 0,126 a 0,106, perché Raymer vicino a M 1 dà meno del valore
  subsonico. K supersonico non dipende da CL.
- **Il salto della resistenza a 25°**: sopra |α| 25° vale il massimo fra polare e `cd_alto`, che comincia a 30° con
  0,60 ed è bloccato sotto. A 25° CD passa di colpo da circa 0,24 a 0,60.
- **L'equilibrio di partenza** usa sempre Cmα subsonico e non conta CLδe né la regola `resistenza`: in supersonico,
  o con la regola, il fly-by-wire corregge nei primi secondi.
- **La regola `resistenza` moltiplica solo CD0**, non l'onda né l'indotta.
- **Velocità indicata = equivalente**: niente correzione di comprimibilità né errori di presa.
- **Ruote**: molla e smorzatore lineari, non la gamba oleopneumatica; attrito lineare saturato, senza curva
  μ(scorrimento) né angolo di deriva della gomma; asperità, cedevolezza e crateri del dossier 09 §6.3 non ci sono.
- **Acqua**: niente galleggiamento né onde; il tempo a galla è un numero dal seme.
- **Vento medio senza forza**: un gradiente di vento non dà né porta né toglie energia.

**Discordanze col dossier 09** (vale il codice)

| Che cosa | Codice | Dossier |
|---|---|---|
| Passo e sotto-passi: 1/60 s con due sotto-passi da 1/120 (capitolo A1) | `volo.cpp:18`, `686` | §1.3: 1/30 s con quattro |
| Niente termine giroscopico dei motori (hE) | `volo.cpp:420–422` | §1.2 |
| Trasporto del baricentro solo su Cm, con CL e in metri; niente su Cn | `volo.cpp:289` | §1.2: Cm con CZ, e Cn |
| Piano locale piatto invece di ECEF, coordinate dal centro della Terra (capitolo A2) | `volo.hpp:110` | §1.4 |
| Solo ISA: niente ΔT del giorno, niente QNH (pressione al suolo), niente quota di pressione | `volo.cpp:261` | §1.5 |
| Turbolenza: niente raffiche di rotazione; σ sopra i 600 m quella dei 300 m; sempre assi corpo | `volo.cpp:814–846` | §1.6: Hp, Hq, Hr; tabella in quota; assi del vento in basso |
| Effetto suolo: 1 + 0,12·(1 − h/b)² sull'altezza delle ruote, solo sulla portanza | `volo_comandi.cpp:373–377` | §1.7: tabella F-16 (1,229 a h/b 0) sull'altezza dell'ala, −45% di indotta (Wieselsberger), momento picchiante |
| Cmα̇ letto e mai usato; niente CLα̇ | `volo.cpp:154`, `289` | §2.1 |
| CY senza CYδa, CYp, CYr; derivate di smorzamento senza α | `volo.cpp:286`, `290–291` | §2.1 |
| Polhamus come tabella contenuta (0,99 a 20°) | `aereo.toml` `[aero.portanza]` | §2.3: la formula pura, 1,20 a 20° |
| Baie aperte e torretta fuori: nessun effetto aerodinamico; solo la baia bloccata +0,01 per sempre | `volo_prova.cpp:2160` | §2.5: ΔCD 0,010–0,015 per baia, ΔCm, buffet; §8.2 |
| Virata sostenuta a 1000 m: 16,2 °/s a M 0,72, al limite di 7 g | `prestazioni.py` | §2.4: 18,6 °/s con K 0,126; §7.1: 16–19 a M 0,55–0,7 |
| Ruote nell'RK4 a 1/120 s | `volo.cpp:409` | §1.3: otto sotto-passi da 1/240 s, Eulero semi-implicito |
| Le righe `[[prestazioni]]` le legge solo lo script Python: nessuna prova C++ le confronta col modello a 6 gradi di libertà. Mancano accelerazione e virata istantanea | `tools/volo/prestazioni.py` | §9.4, §7.1 |
| Mancano le prove di caduta libera, rotazione libera, casi NESC (i casi di confronto della NASA), trim F-16 | `engine/test/` | §9.4 |

## B1.7 Casi di prova

**Dai test** (`engine/test/`):

| File, `TEST_CASE` | Che cosa prova | Numeri |
|---|---|---|
| `prove_volo.cpp`, «atmosfera ISA: densità e velocità del suono (dossier 09 §1.5)» | §B1.3.4 | ρ = 1,2250 a 0 m, 1,1116 a 1000, 0,7361 a 5000, 0,3639 a 11 000 (±0,2%), 0,1937 a 15 000 (±0,3%); a = 340,3 m/s a 0 m e 295,1 a 12 000 (±0,1%) |
| `prove_volo.cpp`, «volo livellato: a cloche ferma il fly-by-wire tiene 1 g e la traiettoria» | equilibrio e stabilizzazione | 1000 m, 236 m/s, 4650 kg di carburante, 20 s: nz 1 ±5%, \|vz\| < 10 m/s, \|rollio\| < 0,5° |
| `prove_volo.cpp`, «tirata piena: il limitatore tiene g e α» | carico a 7 g | 3 s a cloche tirata: nz fra 5,5 e 7,6, α < 25,5° |
| `prove_volo.cpp`, «a bassa velocità col postbruciatore α non supera il limite» | portanza ad alto α | 2500 m, 110 m/s, 15 s: α < 25,5° |
| `prove_volo.cpp`, «rollio a comando di velocità, e si ferma lasciando la cloche» | Clδa, Clp | in 0,7 s oltre 45° di rollio; lasciata, \|p\| < 5 °/s dopo 1 s |
| `prove_volo.cpp`, «volo: determinismo bit per bit» | §B1.3.3 | 10 s di cloche a sinusoide: stessa impronta |
| `prove_volo.cpp`, «turbolenza: le scale della MIL-F-8785C, la varianza dei filtri e la sequenza che si ripete» | §B1.3.5 | W20 15 m/s a 100 m: σw 1,5 m/s, Lw 100 m; a 1500 m Lw 533,4 m; su 400 000 sotto-passi σu entro il 5%, σv e σw entro l'8%; stesso seme, stessa sequenza |
| `prove_suolo.cpp`, «ruote: fermo sulle ruote regge, i carichi stanno sulle tre gambe» | §B1.3.12 | 7000 kg di carburante, 10 s coi freni: baricentro a 2,08 m ±5%, beccheggio < 0,5°, nz 1 ±5%, somma dei carichi = peso ±3%, principali uguali ±1% |
| `prove_suolo.cpp`, «ruote: la corsa di decollo del dossier 25» | ruote, effetto suolo 1,12, flap 20 | 26,1 t: 709 m ±15% col postbruciatore, 1065 m ±20% a secco; 21,65 t: 533 m e 777 m; distacco 380 km/h ±8% e 350 ±10% a 26,1 t |
| `prove_suolo.cpp`, «ruote: i freni fermano, lo sterzo gira, la pedaliera oltre un quarto scarica l'altra ruota» | freni e sterzo | da 200 km/h a zero fra 300 e 900 m; sterzo 31° a 40 km/h, 8° a 200, 0° a 300; pedaliera a destra: freno sinistro 0 |
| `prove_suolo.cpp`, «ruote: troppo duro, la gamba cede» | contatto | oltre 4,5 m/s la gamba sinistra si strappa |
| `prove_suolo.cpp`, «atterraggio: sul sentiero fino a fermarsi: corsa del dossier 25 §E5, col paracadute molto meno» | ruote, paracadute | 3000 kg di carburante (circa 20 t), finale a 334 km/h: contatto < 3 m/s, corsa fra 500 e 2000 m, col paracadute meno |
| `prove_suolo.cpp`, «pancia: sul cemento, 18 t a 280 km/h: si ferma, e la corsa torna col dossier 24» | scafo, μ 0,22 | corsa fra 500 e 1700 m, col paracadute meno |
| `prove_suolo.cpp`, «pancia: troppo in fretta o troppo forte, è uno schianto» | scafo | 700 km/h e 6 m/s: schianto |
| `prove_suolo.cpp`, «ammaraggio: muso alto e piano, si ferma in 100-200 m e galleggia; poi affonda» | μ 1,8 sull'acqua | 290 km/h, 1,5 m/s: classe 0, corsa fra 60 e 400 m, a galla fra 15 e 61 s |
| `prove_suolo.cpp`, «ammaraggio: le ruote fuori e il muso giù spezzano l'aereo» | classificazione | ruote fuori a 290 km/h: schianto; 480 km/h a 9 m/s: schianto |
| `prove_struttura.cpp`, «struttura: quel che si perde cambia il volo: rollio, stabilità, massa, baricentro» | `ContributoAero`, fattori | semiala esterna sinistra ceduta: ΔCL < 0, ΔCl < 0, f_clda < 1, dm < 0; a 1500 m e 200 m/s, 10 s a mani ferme: massa −300 kg o più, \|rollio\| > 5°. Deriva destra ceduta: f_cnb = 0,55 |
| `prove_configurazione.cpp`, «carrello: ci mette otto secondi; tutte e tre le gambe; la resistenza è la somma delle gambe» | gambe come D/q | 1,35 m²: ΔCD 0,0218 e ΔCm −0,0086 (±5%), n_q = 0 |
| `prove_configurazione.cpp`, «carrello: una gamba sola fa imbardare e derapare, poco: il conto del dossier» | n_q | n_q = 2,2 × (0,55 + 0,15) m³; derapata fra 0,05° e 1° a 350 km/h |
| `prove_configurazione.cpp`, «aerofreno: a 900 km/h frena come dice il dossier; la corsa e il tempo» | forza normale del pannello | 0,558–0,682 g a 100 m; da 900 a 500 km/h fra 28 e 38 s |
| `prove_configurazione.cpp`, «aerofreno: il momento di beccheggio, a pannello aperto» | m_q | 700 km/h, 1000 m: δe di equilibrio diverso di 0,4–1,0° |
| `prove_configurazione.cpp`, «flap: portano e frenano; le tacche; l'aria li spinge su oltre il limite; uno bloccato fa rollare» | ΔCL, ΔCD, ΔCl | a 30°: ΔCL 0,14, ΔCD 0,024, α più basso di 0,5° o più; a 20°: ΔCD 0,024·4/9; uno bloccato: ΔCl > 0 |
| `prove_replay.cpp`, «regole del volo: di serie quelle vere; cambiano la fisica, vanno sul nastro e il replay le rifà» | §B1.3.15 | 10 s a manetta piena da 3000 m: spinta ×1,5 più veloce, resistenza ×1,5 più lento; senza schianti, picchiando da 30 m, resta sopra il suolo |

**Svolti a mano** (con i dati di `aereo.toml`, non dai test):

*Equilibrio a 1000 m e 236 m/s* (le condizioni del «volo livellato»). Massa 15 300 + 100 + 1391 + 4650 = 21 441 kg.
ISA: ρ = 1,1116 kg/m³, a = 336,4 m/s, quindi M 0,701 e q̄ = ½·1,1116·236² = 30 957 Pa. CL voluto =
21 441·9,80665/(30 957·62) = 0,1096. f_M a M 0,70 = 1,091, quindi CL(α) = 0,1005 e α = 1,79°. δe =
−0,093·0,0313/(−0,60) = +0,0049 rad = **+0,28°, muso giù**: l'aereo instabile vuole picchiare per tenere l'incidenza.
CL con CLδe·δe = 0,1117; CD = 0,021 + 0 + 0,126·0,1117² = 0,0226; L/D ≈ 4,9. Resistenza 36,6 kN, contro 127,4 kN di
massimale a secco: manetta d'equilibrio 0,25.

*Molle da fermi* (le condizioni di «fermo sulle ruote», 23 791 kg). Il baricentro è a 1,6 m dalle principali su un passo
di 9,0 m: l'anteriore porta 1,6/9,0 = 17,8% del peso, 41,5 kN, e si schiaccia 41 500/180 000 = 0,23 m; ogni principale
porta 95,9 kN e si schiaccia 0,24 m. Il baricentro sta a 2,33 − 0,24 ≈ 2,09 m, dentro il 5% della prova.

*Rollio stazionario* con gli alettoni a fondo (25°): p̂ = Clδa·δa/|Clp| = 0,11·0,436/0,40 = 0,120, cioè
p = 0,120·2·236/14 ≈ 232 °/s a 236 m/s. È sopra i 200 °/s del limitatore: a quella velocità il rollio lo ferma il
fly-by-wire, non l'aria.

*Effetto suolo*: con b = 14 m, k_suolo = 1,120 a h = 0; 1,094 a 1,6 m; 1,068 a 3,5 m; 1,030 a 7 m.

*Turbolenza a 100 m con W20 = 15 m/s*: h = 328 ft, 0,177 + 0,000823·328 = 0,447. σu = 1,5/0,447^0,4 = 2,07 m/s;
Lu = 328/0,447^1,2 = 862 ft = 263 m. È il valore che il test confronta con la σ misurata.

## B1.8 Fonti

- Dossier 09 (`docs/ricerca/09_aerodinamica_e_modello_di_volo.md`): §0 convenzioni; §1.1–1.4 schema, equazioni,
  integratori, riferimenti; §1.5 ISA; §1.6 vento e Dryden; §1.7 effetto suolo; §2.1–2.4 coefficienti e polare; §2.5
  baie, carichi, carrello; §5.4 inerzie; §6 carrello e terra; §7.1 prestazioni; §8.1–8.2 danni per componenti; §9.4 test.
- Dossier 25 Parte P (flap, aerofreno, carrello, ruote, paracadute) e dossier 24 §A3.3, §P2 (pancia, acqua); dossier 07
  §3.5 (forma dei filtri di Dryden).
- Codice: `engine/nucleo/include/nucleo/volo.hpp`, `engine/nucleo/src/volo.cpp`,
  `engine/nucleo/include/nucleo/configurazione.hpp`, `engine/nucleo/src/configurazione.cpp`,
  `engine/nucleo/src/struttura.cpp`, `engine/app/volo_comandi.cpp`, `engine/app/volo_prova.cpp`,
  `engine/app/volo_tempo.cpp`, `engine/app/regole.hpp`, `engine/app/regole.cpp`, `engine/app/scena_replay.cpp`.
- Dati: `data/aerei/prizrak/aereo.toml`, `data/aerei/prizrak/configurazione.toml`,
  `data/aerei/prizrak/comandi_volo.toml`. Controllo: `tools/volo/prestazioni.py`, `tools/volo/README.md`.
- Altri capitoli: volume 1, capitolo 3 (§3.3 fly-by-wire, §3.8 flap e carrello, §3.10 a terra, §3.13 atterraggio, §3.14
  pancia e ammaraggio); volume 2, A1 (passo e determinismo), A2 (coordinate), B2 (motori, masse, baricentro), B3
  (comandi), E1 (danni), E2 (meteo, ghiaccio).
