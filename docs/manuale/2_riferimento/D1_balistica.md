# D1 — Balistica: tutto ciò che cade o si spara

*Volume 2, riferimento tecnico. Scritto alla 0.73.0 (8/11/2026), aggiornato alla 0.76.0 per l'indice e alla **0.77.0** (10/11/2026)
per le guidate aria-superficie (§D1.3.7, §D1.3.8); riletto alla 0.104.0 (15/12/2026). Fonti: dossier 29 §2–§13, 31 §7.3, 16 §2.9, 17 §1 e
§8.5, 07 §7.4; per le guidate 29 §5, 33 §2 e §6, 03 §8.3, 02 §7, 06 §4; codice in `engine/nucleo/src/armi.cpp`, `engine/app/volo_prova.cpp` (`passo_armi`), `engine/app/volo_tempo.cpp`
(`prepara_ambiente_armi`), `engine/app/difesa.cpp`, `engine/app/guidate.{hpp,cpp}`, `engine/app/volo_guidate.cpp`,
`engine/app/localizzatore.{hpp,cpp}`; dati in `data/armi/*.toml` e `data/sensori/localizzatore.toml`, formato in `data/armi/FORMATO.md`; controllo in
`tools/armi/traiettorie.py`. Spolette, contatti e penetrazione sono nel capitolo D2. Nel volume 1: capitolo 9.*

## D1.1 Cosa simula

Il volo di ogni bomba, missile e proietto del teatro, da quando lascia l'aereo, il lanciatore o la canna a quando tocca
qualcosa. È un punto materiale con la sua massa, la sua resistenza per Mach, il suo freno se è una frenata, il suo motore se è un
missile e la sua guida se ne ha una. Vola nell'aria del giorno, con la temperatura del meteo, e il vento medio lo sposta. Dalla
0.77 simula anche i cercatori delle guidate aria-superficie del Prizrak (televisivo, laser coi codici, antiradar con la memoria) e
il localizzatore che designa la Kh-58, come soglie e tempi dei dossier.

## D1.2 Stato

| Parte | Stato | Da quando |
|---|---|---|
| Punto materiale con Cd per Mach, spinta a fasi, navigazione proporzionale (semiattiva, laser) | *nel gioco* | nodo 5, 0.5.0 (3/11/2026) |
| Finezza massima della KAB, finestra di sgancio misurata | *nel gioco* | nodo 15, 0.15.0 (4/11/2026) |
| **Motore comune** per famiglie: bomba, frenata, bomba guidata, missile, proietto; RK4 a 1/120 s; aria e vento del meteo; eiettore a 4 m/s; proietti in raffica | *nel gioco* | nodo 73, 0.73.0 (8/11/2026) |
| File del lotto del Prizrak (dossier 29 §15) e proietti di GSh-301 e M61 | *nel gioco*: si caricano dal nodo 75 (carico e baie), le bombe libere e frenate si sganciano armate dal nodo 76; dalla 0.79 i proietti del GSh-301 li spara il cannone (§D1.3.9) | 0.73.0, 0.79.0 |
| Indice e consenso col vento misurato; ПР delle bombe libere e frenate | *nel gioco* | nodo 76, 0.76.0 |
| Guide `tv` e `antiradar` con comportamento: cercatori di Kh-29T e KAB-500Kr, Kh-58 col localizzatore e la memoria; codici del laser; KAB-1500L; resistenza tarata di Kh-29 e Kh-58 | *nel gioco* | nodo 77, 0.77.0 (9/11/2026) |
| Guida `ir`; illuminatore sul caccia | *nel gioco* dalla 0.81: guida sul riferimento che dà il volo, come `tv` e `antiradar` (capitolo D3) | nodo 81 |
| Guide `comando_vista` e `comando_sar` con l'operatore o il radar che punta; `v_lancio_m_s` di chi stacca il booster | *nel gioco* dalla 0.82: navigazione proporzionale sul riferimento di chi punta; perso quello, il missile va dritto (armi NATO e, dalla 0.84, del Patto; capitolo E4) | nodo 82, 0.82.0 |
| Guida `banderuola`; `[[stadi]]` come stadi che si staccano | si leggono e si controllano, ma non guidano | — |
| Kh-29L | *fuori dal carico* dalla 0.77 (chiave `fuori_dal_carico`, §D1.3.7): dati, modello e guida restano, la schermata del carico non la offre | nodo 77 |
| Cassette e sottomunizioni, R-27T, R-24, KAB-1500TK; Kh-25ML, MR e MP, Kh-27PS, Kh-23 e ogni arma a comando (la rotaia APU-68 vorrebbe un trapezio inventato) | fuori dal lotto (registro del 07 §7; le ultime tolte dall'utente l'8/11) | — |

**La regola** `balistica_073` (`RegoleVolo`, `engine/app/regole.hpp`). Accesa di serie. Spenta per i nastri di prima della 0.73
(`engine/app/scena_replay.cpp`) e non scritta sul nastro: spenta, la KAB-500L e il MIM-23B volano bit per bit come alla 0.72.6
(Eulero semi-implicito a 1/240 s, ISA, niente vento, eiettore a 6 m/s, KAB di 525 kg, la bomba che entra in un corpo scoppia dove
è entrata).

**La regola** `guidate_077`. Accesa di serie, spenta per i nastri di prima della 0.77 e fuori dal nastro. Spenta, tutto è come
alla 0.76: missili e TV «NON ANCORA COLLEGATA», la KAB-1500L pure, i tasti C− e C+ tenui e fermi, LOCALIZZ. non collegato, niente
ПРГ, nessun missile nel cielo né guardato; e una Kh-29 o una Kh-58 gettata inerte cade con la resistenza di allora
(`cd_prima_della_077`, §D1.3.7).

## D1.3 Il modello

### D1.3.1 Lo stato e l'integrazione

Lo stato è la posizione (x, y, z) nel piano locale (x est, y nord, z in alto) e la velocità rispetto al suolo. A ogni passo della
simulazione (1/60 s) l'ordigno fa due sotto-passi di h = 1/120 s con Runge-Kutta del quarto ordine (`rk4`, `armi.cpp`):

    k₁ = f(t, s)    k₂ = f(t + h/2, s + h/2·k₁)    k₃ = f(t + h/2, s + h/2·k₂)    k₄ = f(t + h, s + h·k₃)
    s(t + h) = s + h/6·(k₁ + 2k₂ + 2k₃ + k₄)

f dà la derivata: la velocità e l'accelerazione (§D1.3.2). Massa, spinta e freno seguono il tempo di ogni stadio. Fino alla 0.72
l'integrazione era Eulero semi-implicito a 1/240 s: a parità di dati, con RK4 a 1/120 s la KAB della cabrata (20 s di caduta)
arriva 0,3 m più in là. L'aria e il vento sono quelli del punto all'inizio del sotto-passo, per i quattro stadi: in 1/120 s la
quota cambia di qualche metro e la densità dello 0,04%.

L'indice di sgancio e il conto all'impatto sono una previsione: lo stesso RK4 a passi di 1/30 s, senza i corpi del mondo. Sbaglia di
centimetri e costa 0,38 ms per una caduta di 26 s, contro gli 0,81 dell'Eulero della 0.72.

### D1.3.2 Le forze

    v_r = v − w                                   la velocità rispetto all'aria; w è il vento medio (est, nord), zero in verticale
    q = ½·ρ·|v_r|²                                pressione dinamica
    D = q·S·[Cd(M) + ΔCd_motore] + q·A_f·Cd_f·k(t)  resistenza del corpo e del freno, lungo −v_r
    a = (F − D)/m · v_r/|v_r| − g₀·ẑ + a_guida

- S = π·d²/4, la sezione maestra; Cd(M) dalla tabella `cd_mach`/`cd` del file, lineare e bloccata agli estremi; M = |v_r|/a.
- ΔCd_motore = `cd_motore_acceso` finché il motore spinge: un missile acceso non ha la scia di fondo (dossier 29 §2, STIMA).
- F, la spinta della fase in corso, lungo l'aria relativa; le fasi partono dopo `ritardo_accensione_s` (i missili espulsi si
  accendono sotto l'aereo, dossier 29 §13.4).
- m cala in modo lineare dalla massa al lancio a quella a vuoto lungo la combustione.
- k(t) è il freno: 0 prima di `apertura_s`, poi cresce in modo lineare fino a 1 in `piena_s` (STIMA del motore: la calotta che si
  gonfia). A_f e Cd_f sono area e coefficiente della calotta o delle alette.
- a_guida è la navigazione proporzionale della 0.72, uguale: `N'·Vc·(ω × r̂) + g₀·ẑ`, solo la parte perpendicolare alla
  velocità, limitata a `g_max`; la portanza costa resistenza indotta con la finezza massima. Guida per `sar`, `laser` e
  `comando`, se il punto da inseguire è dentro il cono del cercatore; dalla 0.77 anche per `tv` e `antiradar`
  (`guida_cercatore`), con la stessa legge e col punto da inseguire che dà chi lancia (§D1.3.7). Le guide degli aria-aria sono
  del capitolo D3 (dalla 0.81).

### D1.3.3 L'aria e il vento

L'aria delle armi (`Ambiente`, `armi.hpp`) si rifà una volta al secondo dal meteo (`VoloProva::prepara_ambiente_armi`):

    T(z) = temperatura_aria(giorno, z) + 273,15        la media del giorno a Meiningen, 1981–1990 (dossier 07 §2.6), capitolo E2
    p(z) = p_ISA(z)                                     la pressione resta quella dell'ISA
    ρ = p/(R·T),  a = √(1,4·R·T),  R = 287,053 J/(kg·K)

Fra −10 °C e +30 °C al suolo la densità cambia del 15% (dossier 07 §7.4): una bomba sganciata d'estate va più lontano. Il vento è
quello medio del meteo (`StatoMeteo::vento_a`, legge di Hellmann fino a 1000 m e poi verso il getto), lo stesso che sente l'aereo,
campionato a 16 altezze sul suolo fra 0 e 15 km e interpolato all'altezza dell'ordigno. Con la regola `vento` spenta è calma. Il
cielo `tavola5` di «Porta aperta» non ha vento medio.

**La regola del ritardo** (dossier 31 §7.3). Con la resistenza lungo l'aria relativa, un vento traverso costante W sposta il punto
di caduta di

    d = W·(t − x/V₀)

dove t è il tempo di volo, x la distanza lungo la rotta e V₀ la velocità iniziale. Nel motore è esatta, perché la resistenza non
cambia il rapporto fra le componenti orizzontali della velocità rispetto all'aria: le prove la usano come controllo.

### D1.3.4 Le famiglie

| `tipo` | Che cosa ha in più | Esempi del lotto |
|---|---|---|
| `bomba` | solo la resistenza | FAB-250, FAB-500 M-62, FAB-1500, BetAB-500, incendiarie, SAB e FOTAB |
| `frenata` | il freno `[frenata]` | FAB-500Sh, ShN, ShL, OFAB-250ShN e ShL, BetAB-500ShP, ODAB-500P |
| `bomba_guidata` | la guida | KAB-500L, KAB-500Kr, KAB-1500L |
| `missile` | le fasi del motore e la guida | MIM-23B, R-60M, R-73, R-13M, R-27R, Kh-29, Kh-58 |
| `proietto` | la velocità alla bocca `v0_m_s` | OFZ, OFZT, BR e BT del GSh-301; i 20 mm dell'M61 |

### D1.3.5 L'eiettore e l'indice di sgancio

La bomba lascia la baia a 1,5 m sotto il baricentro, con la velocità dell'aereo più quella dell'eiettore verso il ventre. Dalla 0.73
l'eiettore dà **4 m/s** a una KAB-500L (`EIETTORE_073_M_S`): il dossier 29 §13.4 propone 3,5–4,5 m/s a 500–700 kg per un eiettore
a cartucce del 1985, sul modello dei BRU-46/47 (4,4–4,9 m/s a 227 kg, 3,1–4,5 a 454 kg). Fino alla 0.72 era 6 m/s, il valore dei
missili leggeri.

**Per classe di peso** (*dalla 0.101.1*, regola `eiettore_01011`; `docs/09` A14, decisione dell'utente del 05/12/2026). Fino alla
0.101.0 lo stesso 4,0 m/s andava a ogni ordigno della baia, anche alle bombe da 1500 kg, per cui il dossier 29 §13.4 dà
**2,5–3,5 m/s**. Ora la velocità d'uscita viene dalla massa dell'arma (`VoloProva::eiettore_m_s(arma)`, `app/volo_prova.hpp`):

| Ordigno | Massa | Uscita | Fonte |
|---|---|---|---|
| Bombe libere, frenate e guidate sotto 1000 kg (FAB-500, KAB-500L, KAB-500Kr, ODAB-500PM, le FAB-250 e le altre) | da 80 a 534 kg | **4,0 m/s**, come dalla 0.73 | 29 §13.4: 3,5–4,5 a 500–700 kg, STIMA [B] sui BRU-46/47 [M] |
| Bombe da 1000 kg in su (FAB-1500M54, KAB-1500L) | 1550 e 1560 kg | **3,0 m/s** | 29 §13.4: 2,5–3,5 a 1500 kg, STIMA [B]; 3,0 è il mezzo |
| Missili dall'AKU-58 (Kh-29L, Kh-29T, Kh-58) | 650–680 kg | **4,0 m/s**, invariati | la velocità dell'AKU-58 del 1980 non si è trovata (29 §15); l'AKU-58AE, più tardo, dà «fino a 5 m/s» [B]: un tetto che il 4,0 rispetta |
| R-27R dall'AKU-470 | 253 kg | il suo valore, in `data/sensori/aria_aria.toml` (capitolo D3): non passa di qui, non toccato | — |

**La soglia, 1000 kg, è STIMA**: il dossier dà due classi, 500–700 e 1500 kg, e niente in mezzo; nel carico del Prizrak non c'è niente
fra 534 e 1550 kg, quindi qualunque soglia fra le due dà gli stessi voli. 1000 kg sta dove il BRU-46/47 dà ancora «oltre 3,4 m/s» (a
907 kg). Lo stesso valore va all'indice di sgancio, al consenso, al conto all'impatto e al getto delle armi: la bomba che si prevede è
quella che si sgancia. A regola spenta (nastri di prima della 0.101.1) 4,0 m/s per tutti, e prima della 0.73 6 m/s. «Porta aperta»
sgancia una KAB-500L: non cambia.

L'indice di sgancio dell'HUD e il conto all'impatto (KAB T−18, il laser AUTO a T−12) volano la bomba senza guida con lo stesso
integratore e la stessa aria. Fino alla 0.75 **senza vento**. **Dalla 0.76** (regola `aggancio_076`) l'indice e il consenso volano
nell'aria del calcolatore (`VoloProva::ambiente_misurato`, `ambito_misurato`): la temperatura del giorno e il **vento misurato**
(`VentoMisurato`, `app/aggancio.*`), cioè la velocità al suolo del Doppler meno quella nell'aria dell'anemometro girata con la prua
dell'inerziale, all'altezza dell'aereo, liscia in 10 s, misurata una volta al secondo e **uguale a ogni altezza**. Gli errori sono
fissati per sortita dal seme dell'avionica: un coefficiente fra −1 e 1 per apparato, per Doppler 0,3% della velocità al suolo e
0,15° di deriva, anemometro 0,5%, prua 0,1° (1° a stima, dalla bussola), tutto STIMA [B]. Lungo la rotta l'errore è
`V·(ε_dop − ε_anem)`, di traverso `V·(δ_der + δ_prua)`: a 250 m/s 1–3 m/s. Senza Doppler il vento non si sa e vale zero.
La previsione della KAB-500L passa all'integratore della 0.73 (RK4 a 1/60 s) su quest'aria; l'aereo, nella previsione,
si sposta anche col vento misurato, e la bomba parte con la velocità al suolo che il calcolatore crede. La bomba vera parte con
la velocità al suolo vera (`aereo_.vento()` sommato: fino alla 0.75 partiva con quella nell'aria, e col vento le mancava il vento).

**Il consenso delle bombe libere e frenate** (`calcola_consenso_libera`): lo sgancio di adesso, dritti alla velocità al suolo
creduta finché le baie si aprono, poi `impatto_balistico` nell'aria del calcolatore. ПР se la caduta prevista è entro
`CONSENSO_LIBERA_M` = 15 m dal designato lungo la rotta ed entro `CONSENSO_LATERALE_M` = 30 m di lato (PROPOSTA DI GIOCO); dieci
volte al secondo, a ogni passo quando mancano meno di 300 m. Misurato (`prove_aggancio.cpp`): FAB-500 M-62 da 1000 m a 250 m/s,
40 m dall'HPI a cielo fermo e 19 m con 12 m/s in coda; FAB-500ShN da 200 m, 10 m. L'errore è quello del vento misurato.

### D1.3.6 I proietti

I colpi di cannone stanno in un contenitore a ordine fisso (`Proietti`, `armi.hpp`): un vettore compatto, in ordine di sparo, da cui
i colpi arrivati escono senza cambiare l'ordine degli altri. Ogni colpo è un punto materiale con sola resistenza e gravità, sullo
stesso RK4 e sulla stessa aria; quando tocca, va nell'elenco degli arrivati con il punto, la superficie, la velocità e il tempo dello
scoppio (capitolo D2). Basta per raffiche di centinaia di colpi: è il contenitore del cannone (dalla 0.79, §D1.3.9) e delle armi dei nodi 82 e
84. Dalla 0.79 `Proietti::togli` leva un colpo che ha toccato qualcosa che il contenitore non conosce (un mezzo, un aereo), senza
cambiare l'ordine degli altri.

### D1.3.7 Le guidate aria-superficie

*Dalla 0.77 (nodo 77). Nel volume 1: capitolo 9, §9.13, e capitolo 7, §7.9.* Il motore del nucleo non cambia: `guida_cercatore`
(`nucleo/armi`) guida le armi `tv` e `antiradar` con la navigazione proporzionale del §D1.3.2 verso un **riferimento** che gli dà
chi lancia, uno per arma, finché l'arma vola (`riferimento_guida`, `app/volo_guidate.cpp`). Tutto ciò che è cercatore sta
nell'applicazione, in regole senza stato che si provano da sole (`app/guidate.{hpp,cpp}`), valutate a ogni passo prima che le armi
avanzino (`passo_guidate` dentro `passo_armi`).

**Le famiglie di guida** (`famiglia(DatiArma)`): televisiva (Kh-29T, KAB-500Kr); laser dopo lo sgancio (KAB-500L, KAB-1500L);
laser prima del lancio (Kh-29L, da `aggancio = "prima"`); antiradar (Kh-58).

**Il cercatore televisivo** (`vede_tv(arma, VistaTv, prima_del_lancio)`). Vede, o dà un motivo, il primo che trova in
quest'ordine: BAIA CHIUSA, SERVE IL PUNTO, FUORI DALLA BAIA, CARDANO, LUCE, PORTATA, NUBE, FUMO, CONTRASTO. Le soglie:

    luce ≥ luce_min_lux (50 lux)              contrasto ≥ 0,2 (Kh-29T), 0,15 (KAB-500Kr)
    angolo dall'asse ≤ cercatore_cono_deg     30° la Kh-29T, 40° la KAB-500Kr
    distanza ≤ R_agg · min(1, V/10 km)        R_agg: 12 km la Kh-29T, 16 km la KAB-500Kr; V la visibilità
    fumo e polvere ≤ 40% del campo            nessuna nube sulla linea di vista

Lo stato (`passo_cercatore`) va da CERCA ad AGGANCIA ad AGGANCIATO dopo 1,5 s di fila in cui vede; se una condizione cade torna a
CERCA. Finché cerca prende il punto dalla torretta, che lo deve tenere in PUNTO (per la KAB-500Kr anche in AREA), o dalla sua
memoria di 8 s; agganciato lo tiene da sé e segue un mezzo in marcia.

**La vista dalla baia** (`vista_dalla_baia`; decisione 13 del progetto 08). La linea dalla testa dell'arma al bersaglio deve uscire
dall'apertura della baia. Con la baia di `baie.toml` (5,0 × 1,6 × 0,95 m), l'asse dell'arma a metà dell'altezza e l'arma a poppa,
la Kh-29 (3,9 m) vede in avanti da 23,4° sotto l'asse in giù, la KAB-500Kr (3,05 m) da 13,7°, di lato da 30,7°.

**Il consenso** (`calcola_pr_guidata`): ПР se il cercatore è agganciato (o, per la Kh-58, c'è un radar agganciato nella banda
della testa con una distanza stimata), la distanza è fra `portata_min_m` e la massima, la quota fra `quota_min_m` e
`quota_max_m`, l'inclinazione non supera 30° e il Mach 1,2.

**Dopo il lancio.** L'arma parte dall'eiettore a 4 m/s con la velocità al suolo dell'aereo. La TV insegue il suo punto e lo perde
(e allora va dritta) per fumo, nube, luce sotto la soglia o punto fuori dal cardano; il contrasto non si ricontrolla. La KAB-500Kr
a meno di 100 m dal punto non corregge più. La Kh-29T da `ritardo_guida_s` = 0,8 s punta per 1,5 s un punto più alto dell'8%
della distanza (la salita programmata).

**Il laser e i codici** (`vede_codice`). La KAB-1500L è una `bomba_laser()` come la KAB-500L: stessa previsione, stesso consenso
con `simula_sgancio` e il cono più stretto, stesso AUTO a T−12, con la sua `[finestra]` e la sua quota. Ogni arma laser ha un
codice K1–K5 (`CaricoBaia::codice`), il laser il suo (`codice_laser_`, K2 alla partenza): l'arma riceve la macchia solo se i due
sono uguali, se no cade balistica. La macchia si vede fino a 10 km. Sulla pagina LASER **C−** scende di un codice e **C+** sale,
in tondo: `codice = (codice − 1 + 4) mod 5 + 1` per C−, `(codice − 1 + 1) mod 5 + 1` per C+ (`volo_mfd.cpp`); da K1 con C− si va a
K5, da K5 con C+ a K1.

**Che cosa non si sceglie** (letto nel codice alla 0.77.1). **La spoletta**: МГН/ЗАМ e ВЗРЫВ/НЕВЗРЫВ valgono solo per `bomba` e
`frenata` (`volo_mfd.cpp`, `libera`); `lancio_guidata` non legge `ritardata_` né `inerte_`, quindi una guidata parte sempre armata
con la spoletta del suo file, anche la KAB-500Kr che nel file ha il modo `ritardata`. **La serie**: ogni `Spazio` lascia una
guidata sola. **ПР non blocca**: `lancio_guidata` nega il lancio per armamento, carrello, quota e cercatore o radar non agganciato
o testa sbagliata; distanza, inclinazione e Mach tolgono solo il ПР (`calcola_pr_guidata`).

**La KAB-500Kr** non ha una `[finestra]`: il suo ПР è cercatore agganciato, distanza dal punto in linea d'aria fra `portata_min_m`
e `portata_max_m` (1,5–9 km, STIMA [B]), quota sul terreno fra 500 e 5000 m [A], inclinazione ≤ 30° e M ≤ 1,2. Due per baia
principale (`per_baia = "B2"`: 1040 kg dei 1600 della baia, dossier 29 §13.2; `massimo_in_baia`); Kh-29T, KAB-1500L e Kh-58 una.

**La Kh-58.** Il riferimento è il radar agganciato dal localizzatore (§D1.3.8).

    R_max(h) = 40 km + 30 km · (h − 200 m)/(4800 m)    per 200 m ≤ h ≤ 5000 m;   70 km sopra      (`massima_kh58_m`)

Profilo: salita a 20°, poi picchiata quando il radar è 27° sotto la rotta. Il missile sente il suo radar se è acceso, nella banda
della testa ed entro 50° dalla rotta. Se tace, **memoria**: vola sull'ultima posizione; se torna entro `memoria_s` = 15 s lo
riprende; oltre va sull'ultimo punto con un errore di 2,5° più l'1% del volato al buio (`punto_al_buio`), e non riprende più. La
spoletta di prossimità scoppia come all'urto (capitolo D2).

**La resistenza tarata.** Fino alla 0.76 le Kh-29 e la Kh-58 avevano la tabella comune ai missili del dossier 29 §2 (per 1,2 le
Kh-29, per il muso a bottiglia). Al nodo 77 sono tarate, e la misura è in `engine/test/prove_guidate.cpp`:

| Arma | Taratura | Misura col motore | Dichiarato |
|---|---|---|---|
| Kh-29T (e Kh-29L) | il Cd di prima dimezzato | lanciata a 250 m/s da 1000 m: picco 438 m/s la T, 442 la L (Mach 1,3) | 450 m/s la T [B]; 600–720 m/s di massima [B] |
| Kh-58 | il Cd di prima per 0,45 | col profilo del gioco: 40 km da 200 m in 107 s, picco 590 m/s; 70 km da 5 km in 173 s, picco 669 m/s; 70 km da 10 km in 134 s, picco 735 m/s. In volo livellato senza profilo (la misura di controllo): picco 566 m/s da 200 m, 699 da 5 km, 772 da 10 km | portate [M]; massimo 1195 m/s [M]; 100 km da 10 km [M] |

Sono **STIMA tarate**: non dati, ma valori scelti perché col motore delle fonti il missile del gioco faccia le portate pubblicate.
Le velocità dichiarate non si raggiungono: il PRD-280 [M] delle Kh-29 (22,8 kN per 6,2 s) dà circa 220 m/s di Δv, e per i
600–720 m/s ne servirebbero più di 350; il motore [A] della Kh-58 dà al più 2300·ln(650/495) = 627 m/s. I 100 km da 10 km la
Kh-58 del gioco non li fa: la batteria di 200 s finisce prima.

**Le chiavi nuove del formato** (`data/armi/FORMATO.md`).
- `cd_prima_della_077`, accanto a `cd` e sugli stessi `cd_mach`: la resistenza con cui l'arma cadeva fino alla 0.76
  (`DatiArma::cd_076`). Fino alla 0.76 Kh-29 e Kh-58 si potevano solo gettare inerti, e una copia inerte cade con la resistenza
  dell'arma: a regola `guidate_077` spenta il getto usa quella tabella, e i nastri 0.75–0.76 tornano uguali.
- `fuori_dal_carico = "perché"`: l'arma resta nei dati ma `armi_per_baia` non la offre, e la schermata del carico non la propone.
  `verifica` accetta ancora un carico che la porta, così i nastri di prima si rivedono e le prove la montano a mano. Alla 0.104.0 la
  hanno `kh29l.toml` e, dalla 0.81.0, `r13m.toml` (il cercatore vuole il freon del lanciatore APU-13MT).

**Perché la Kh-29L è fuori dal carico** (decisione dell'utente del 9/11/2026). Il suo cercatore aggancia la macchia prima del
lancio, dalla baia aperta, entro 30° dall'asse [A] e, dalla baia, da 23,4° in giù. Ma a baie aperte la torretta è mascherata in
avanti fino a −35° entro ±20° d'azimut (concept 02 §2, `mascherata()`). Le due zone si sfiorano solo nell'angolo, appena fuori dai 20° di lato.
Misurato per altezza dell'asse dell'arma sopra le porte, su una griglia di 0,25°:

| Asse dell'arma sopra le porte | Il cercatore vede in avanti da | Fascia in cui il laser illumina e il cercatore vede |
|---|---|---|
| 0,54 m (l'eiettore AKU-58, alto 0,22 m, al soffitto) | 26,1° | nessuna |
| 0,475 m (il modello di oggi: metà baia, STIMA) | 23,4° | 0,25 gradi quadri |
| 0,43 m | 21,4° | 4 gradi quadri |
| 0,39 m (il più basso che ci sta con le ali di 1,10 m a X) | 19,5° | 10 gradi quadri: 20–24° di lato, 18–22,5° sotto l'asse |
| 0,30 m (non ci sta) | 15,3° | 33 gradi quadri |

A 0,39 m, in volo, ПР dura 2,2 s da 2000 m e 1,0 s da 1000 m, solo sulla traccia giusta. Servirebbe un eiettore abbassato di
15 cm, inventato: l'arma è stata tolta, e la baia e la Kh-29T restano come sono.

**Che cosa mostra un missile in volo.** Per i radar ogni missile del Prizrak è un'eco nuova di 0,1 m² (`missili_nel_cielo`,
identità 900 più il numero): entra nel cielo del calendario, e dove il cielo non c'è (guerra aperta, traffico spento) passa lo
stesso alla difesa. Una volta al secondo `DifesaAerea::osserva_missile` lo fa guardare da chi sta nelle batterie con la legge
di Andrews che vale per il Prizrak (capitolo C4): di giorno 30 m² di fumo finché il motore spinge e per 10 s dopo, di notte la fiamma come il
postbruciatore; entro 60 km, a linea di vista e senza nubi in mezzo. Chi lo vede mette la batteria in allerta.

### D1.3.8 Il localizzatore

*Dalla 0.77. `app/localizzatore.{hpp,cpp}`, `data/sensori/localizzatore.toml`.* **FINZIONE dichiarata** sul modello della
Fantasmagoriya del Su-24M (dossier 03 §8.3, 02 §7, 29 §5.5): un ricevitore passivo interno, direzionale, che **non emette**
(`VoloProva::emette()` e gli ascoltatori del capitolo C5 non lo conoscono). Dieci volte al secondo guarda i radar accesi della
difesa e sente quelli che stanno:
- davanti, entro ±30° di lato e da +10° a −47° in elevazione;
- a linea di vista;
- in una sottobanda accesa (il selettore LOCALIZZ.: nessuna, la prima, la seconda, tutte e due quelle montate a terra);
- con una potenza ricevuta sopra la sensibilità. La potenza è quella dell'equazione della Beryoza (capitolo C5): il lobo
  principale per i radar che girano e per l'illuminatore che guarda il Prizrak, se no i lobi laterali.

Di ogni radar sentito dà la **direzione**, con un errore fisso per radar e per sortita, estratto dal seme
(`seme_sortita_ ^ 0x077010CA`); il **tipo** dalla libreria della Beryoza (riconosce l'onda continua dell'HAWK, «Х»; il resto
«?»); la **distanza** non la misura: prende quella della voce della lista dei bersagli entro 300 m dal radar, con l'errore della
lista, oppure la stima dopo 10 s, quando il rilievo è cambiato di almeno 3°, con un errore del 15%. Un radar che tace sparisce
subito. Sull'HUD in ПРГ un radar più in basso del vetro (che finisce a −12,4°) è disegnato e preso sul bordo, a −11,5°
(`PRG_EL_MIN_DEG`). Dalla 0.77.1 è lo stesso numero del limite basso del cursore (`CursoreHud::EL_MIN_VETRO`, regola
`correzioni_0771`: nei nastri di prima il cursore scende ancora a −18°).

**AGGANCIO in ПРГ** (`comando_aggancio_hud`): con un rombo entro 2° dal cursore quel radar diventa l'agganciato («ПРГ:
AGGANCIATO, BANDA …»), anche se prima ce n'era un altro. Senza un rombo sotto il cursore: se un radar era agganciato lo lascia
(«ПРГ: AGGANCIO LASCIATO»), se no il registro scrive «ПРГ: NESSUN RADAR SOTTO IL CURSORE» e non cambia niente.

**Il gancio per l'IA**: `DifesaAerea::accendi_radar(indice, si)`; un radar fuori uso resta spento. Chi decide di spegnere un radar
contro una Kh-58 è il nodo 82: dalla 0.82.0 (regola `nato_082`), visto un lancio antiradar, i radar della difesa e dei
reparti entro 40 km tacciono dopo 4 s, per 90 s, poi si riaccendono (`data/scenari/nato_fulda.toml`, STIMA; `volo_nato.cpp:279`;
capitolo E4).

### D1.3.9 Il cannone GSh-301 e i suoi proietti

*Dalla 0.79.0 (regola `cannone_079`). Codice: `app/cannone.{hpp,cpp}` (l'arma, senza volo e senza disegno), `app/volo_cannone.cpp` (nel
volo); dati `data/armi/gsh301.toml`, `ofz30gsh`, `ofzt30gsh`, `br30gsh`, `bt30gsh`. Uso: volume 1, §9.15.*

**La scheda.**

| Voce | Valore | Natura |
|---|---|---|
| Cadenza | 1500 colpi/min, uno ogni 0,04 s; il primo dopo 0,05 s | [M]; il primo colpo STIMA |
| Proietti | OFZ 390 g (49 g di A-IX-2, TNT equivalente 38 g), OFZT 387 g, BR 390 g (14,6 g), BT 403 g senza carica | [A]/[M], dossier 29 §3.2 |
| Alla bocca | 870 m/s (BT 860) più la velocità dell'aereo al suolo | PROPOSTA del dossier [B] |
| Resistenza | Cd per Mach del dossier 29 §3.2 su 7,07 cm² | STIMA da velocità residue pubblicate |
| Spoletta | OFZ e BR a ritardo (0,5 e 1 ms), armate dopo 150 m; BT a impatto, senza carica | [M] l'armamento; i ritardi STIMA |
| Fine corsa | 12 s di volo | STIMA |
| Massa che esce a ogni colpo | il proietto più 0,117 kg di carica; bossolo e maglia (0,832 kg la cartuccia intera) restano nella cassetta | CALCOLO e PROPOSTA DI GIOCO |
| Volata | 4,78 m avanti al baricentro, 1,1 m a sinistra, 0,5 m sopra; asse parallelo a quello dell'aereo | STIMA |

**Il passo** (`VoloProva::passo_cannone`, dopo lo sportello). `Cannone::passo` riceve il grilletto, se si può sparare (armamento, in
volo, ВПУ pronto, sportello tutto aperto, corrente) e se la logica del sistema di tiro c'è (il calcolatore funziona). Parte al più un
colpo per passo: a 0,04 s fra i colpi e 1/60 s di passo l'intervallo si conta con un resto, senza deriva. L'indice della canna, l'acqua,
la pausa, l'usura e l'autoaccensione sono nel volume 1, §9.15.5; le soglie in `gsh301.toml`.

**Le estrazioni** vengono da un generatore a contatore, `mescola(seme ⊕ canale·K₁ + n·K₂)` (splitmix64), col seme della sortita e un
contatore per canale: dispersione (due canali), mancata accensione, nastro, pausa, autoaccensione (probabilità, tempo, motore), scosse
(se e quale apparato), sportello (se e quale guasto), ghiaccio, colpo a segno. Così una mancata accensione in più non sposta la
dispersione dei colpi dopo. Con la regola dei guasti spenta le probabilità dei guasti a caso sono zero.

**La dispersione**: due scarti normali uguali (Box-Muller) sui due assi della canna, con σ = D₈₀ / (2 · 1,794), dove D₈₀ è il diametro
del cerchio che tiene l'80% dei colpi (per una Rayleigh, 1 − exp(−r²/2σ²) = 0,8 a r = 1,794 σ). Con D₈₀ = 5 mrad σ è 1,39 mrad. La
turbolenza non allarga σ: muove l'aereo, e la canna con lui.

**Il rinculo.** A ogni colpo l'impulso J = m·v₀ + β·m_c·v₀ (β = 1,5 per il gas, regola dei manuali di balistica interna) è dato
all'aereo come una forza J/dt per un passo lungo −x, col momento del suo braccio: M = −z_v·F a cabrare, N = y_v·F a muso a sinistra
(`Aereo::forza_esterna`, sommata in `Aereo::derivate` solo quando è accesa: da spenta il volo è bit per bit quello di prima). Con
l'OFZ sono 492 N·s a colpo, 12,3 kN di media in raffica. Il fly-by-wire non lo sa prima: lo riprende coi suoi giroscopi.

**I proietti nel mondo.** `Proietti::avanza` li porta col RK4 a 1/120 s, nell'aria e nel vento veri, e ferma quelli che toccano il
suolo, l'acqua o un corpo del mondo (tetti e pareti, §D1.3.5). Mezzi delle colonne, elementi dei siti e aerei il contenitore non li
conosce: per ogni proietto si prova il segmento del passo contro una sfera per bersaglio (mezzo: metà della sua lunghezza, almeno
1,5 m; elemento: 2,5 m; aereo: 0,2 aperture, almeno 2,5 m, nel riferimento dell'aereo che si muove), in ordine di sparo, e vale il
primo toccato. Un OFZ o un BR armato scoppia lì con la sua testata nel motore degli effetti (capitolo E1); prima dei 150 m e per il
BT conta solo l'urto.

**La mira** (`vola_proietto`): il proietto che sta in camera è fatto volare dalla volata con lo stesso `Proietti::avanza`, nell'aria
che il calcolatore conosce (vento misurato, niente corpi), fino a una di tre fini: una distanza, il suolo vero, un piano orizzontale.

- *Croce mobile e дорожка*: la fine è la distanza **dall'aereo**, che intanto è estrapolato con la sua velocità al suolo e le sue
  velocità angolari tenute costanti (rotazione di Rodrigues a ogni passo di 1/60 s); il punto si esprime negli assi dell'aereo a
  quell'istante e l'HUD lo disegna a quegli angoli. Per un bersaglio che resta fermo rispetto all'aereo (in coda, nella stessa virata)
  è il punto giusto; il moto proprio del bersaglio non entra.
- *Marca contro terra*: senza estrapolare l'aereo. Col laser dell'IRST la fine è il suolo vero (da 300 m a `max_terra_m` = 5 km,
  dentro il campo del sensore); col laser della torretta la distanza del suo punto; con quota e beccheggio il piano alla quota del
  terreno sotto l'aereo; senza niente, 600 m.

ПР, ОТВ e la sorgente sono stato (`calcola_mira_cannone`, ogni 6 passi e a ogni passo col grilletto tenuto); croce, дорожка e marca
si rifanno nel disegno, che non tocca niente.

**Casi di prova** (`test/prove_cannone.cpp`): i tre modi, i 3 s, i 3/4, le pause e la loro durata dal seme; calore e acqua;
autoaccensione e usura senza la logica; i quattro nastri colpo per colpo; guasti a seme fisso; dispersione nel cerchio dichiarato;
massa che scende di 15 × (0,39 + 0,117) kg per raffica; sportello nelle tre posizioni e nei tre guasti, ghiaccio, resistenza;
rinculo (0,37 m/s persi per raffica contro un volo uguale che non spara, imbardata a sinistra ripresa in 3 s); marca contro terra
(13 colpi su 15 entro 12 millesimi lungo il radente, tirando da 1800 m); sorgenti di distanza e passaggi; ПР e ОТВ; croce mobile
dritti (almeno 8 su 15 a 700 m) e in virata (14 su 15 a 500 m e 6,8°/s; nessuno sulla croce di chi andasse dritto); urti su corpo,
mezzo e sito; vampata, rumore, prove e stato del teatro; grilletto unico e nastro; HUD e pagina ARMA; determinismo.

## D1.4 Parametri

| Parametro | Valore | Fonte, confidenza |
|---|---|---|
| Passo della simulazione; sotto-passo delle armi | 1/60 s; 1/120 s, RK4 | progetto (A1) |
| Eiettore delle bombe (KAB-500L) | 4 m/s | dossier 29 §13.4, STIMA [B] sui BRU-46/47 [M] |
| Eiettore fino alla 0.72 | 6 m/s | dossier 17 §1.2, STIMA [B] |
| Distacco dalla baia | 1,5 m sotto il baricentro | dossier 17 §1.4 |
| KAB-500L, massa | 534 kg (525 fino alla 0.72) | dossier 29 §1 [A] |
| Temperatura dell'aria | media del giorno per quota | dossier 07 §2.6 |
| Vento delle armi | medio del meteo, 16 altezze da 0 a 15 km | capitolo E2 |
| Cd delle bombe d'uso generale | forme M-62, M-54, M-46 | dossier 29 §6.2, STIMA [B] |
| Cd dei missili del lotto | forma comune; tarata per Kh-29 e Kh-58 (§D1.3.7), da tarare per gli aria-aria | dossier 29 §2, STIMA [B] |
| Cd dell'OFZ-30-GSh | 0,20 a M 0,8, 0,40 a M 1, 0,26 a M 3 | dossier 29 §3.2, STIMA [M] dalle velocità residue |
| Freno della FAB-500ShN | calotta di 6 m², Cd 0,62 | dossier 29 §7, CALCOLO dalla discesa a 47 m/s |

I valori di ogni arma sono nei file di `data/armi`, ognuno con la fonte e la confidenza accanto.

### D1.4.1 Le quattro guidate della 0.77

Dai file `kh29t.toml`, `kab500kr.toml`, `kab1500l.toml`, `kh58.toml`.

| Dato | Kh-29T | KAB-500Kr | KAB-1500L | Kh-58 |
|---|---|---|---|---|
| Tipo e guida | missile, `tv` | bomba guidata, `tv` | bomba guidata, `laser` | missile, `antiradar` |
| In servizio | 1980 [A] | 1984 [A] | 1987, STIMA dichiarata (l'unica data trovata, [B]) | 1980 |
| Massa | 680 kg [A] | 520 kg [M] | 1560 kg [M] | 650 kg [A] |
| Lunghezza, diametro | 3,90 m, 0,38 m | 3,05 m, 0,35 m [A] | 4,60 m, 0,58 m | 4,80 m, 0,38 m [A] |
| Motore | PRD-280 [M]: 22,8 kN per 6,2 s (fase STIMA [B]) | — | — | 58,8 kN per 3,6 s, poi 9,8 kN per 15 s [A] |
| Testata, esplosivo | 317 kg, 116 kg [A] | 380 kg, 100 kg [M] | 1180 kg [M], 440 kg (STIMA [B]) | 149 kg, 58,5 kg [M] |
| TNT equivalente (CALCOLO, dossier 16 §2.2) | 88 kg | 73 kg | 335 kg | 45 kg |
| Spoletta | impatto, armata dopo 1,0 s (STIMA [B]) | impatto, 1,5 s (STIMA [B]) | impatto, 1,5 s (STIMA [B]) | prossimità entro 5 m, più impatto [A]; 1,0 s (STIMA [B]) |
| Aggancio | prima del lancio [A]/[M] | prima dello sgancio [A] | dopo lo sgancio [M] | radar dato prima del lancio dal localizzatore [M] |
| Cono del cercatore | 30° (STIMA [B]) | 40° [M] | 30° (STIMA [B]) | ±30° prima del lancio [M]; 50° dalla rotta in volo (STIMA) |
| N' e g massimi | 4; 10 g (STIMA [B]) | 3; 4 g; finezza 2 (STIMA [B]) | 3; 3 g; finezza 2 (STIMA [B]) | 4; 10 g (STIMA [B]) |
| Distanza di lancio | 3–12 km [A]/[M] | 1,5–9 km (STIMA [B]) | la `[finestra]` misurata | 10 km (STIMA [B]) – 40 km da 200 m, 70 km da 5 km [M] |
| Quota di lancio | 200–10 000 m [A]/[M] | 500–5000 m [A] | 1000–8000 m [B] | 200–10 000 m [M] |
| Tempo di volo massimo | 40 s, la batteria [A] | 60 s (STIMA [B]) | 60 s (STIMA [B]) | 200 s, la batteria [A] |
| Per baia principale | 1 | 2 (1040 kg, CALCOLO del dossier 29 §13.2) | 1 | 1 |
| Spoletta scelta dalla cabina | no | no (il file ha anche la ritardata) | no | no |

### D1.4.2 I numeri del nodo 77 e la loro natura

| Parametro | Valore | Natura |
|---|---|---|
| Luce minima dei cercatori TV | 50 lux | dato [A]/[M], dossier 29 §5.1 e §5.4 |
| Contrasto minimo | 0,2 la Kh-29T, 0,15 la KAB-500Kr | dato [M] |
| Campo dell'immagine | 2,8° × 2,1° la T; 3,2° in diagonale la Kr | dato [A]/[M]; [M] |
| Aggancio della KAB-500Kr | 16 km con 10 km di visibilità; cieca negli ultimi 100 m | dato [M] |
| Aggancio TV | 1,5 s di fila | STIMA (dossier 33 §6) |
| Portata d'aggancio sotto i 10 km di visibilità | in proporzione | STIMA |
| Fumo e polvere | oltre il 40% del campo | dato [M] per la Kr; lo stesso per la T, STIMA |
| Salita programmata della Kh-29T | da 0,8 s [A]/[M]; per 1,5 s, l'8% della distanza | il tempo è un dato; durata e altezza STIMA |
| Dopo l'aggancio il contrasto non si rifà | — | PROPOSTA DI GIOCO |
| Baia | 5,0 × 1,6 × 0,95 m | STIMA [B] |
| Arma nella baia | a metà altezza; a poppa | STIMA; PROPOSTA DI GIOCO |
| Vista dalla baia | 23,4° la Kh-29, 13,7° la Kr, 30,7° di lato | misura sulla geometria |
| Codici del laser | K1–K5, di serie K2 | dato [M], dossier 33 §2.4 |
| Portata del cercatore laser | 10 km | STIMA |
| Limiti di sgancio dalla baia | 30° d'inclinazione, Mach 1,2 | dossier 29 §13.5 |
| Eiettore dei missili | 4 m/s | STIMA (la spinta dell'AKU-58 non è pubblicata) |
| Localizzatore, campo | ±30° di lato [B]; da +10° a −47° [M] | dato |
| Localizzatore, errore di direzione | 2,5° | STIMA (dossier 02 §7: 2–3°) |
| Localizzatore, sensibilità, antenna, perdite, portata | −65 dBm, 10 dBi, 3 dB, 150 km | STIMA [B] |
| Localizzatore, distanza stimata | dopo 10 s e 3° di rilievo, errore 15%; voce della lista entro 300 m | STIMA |
| Sottobande | A 1,2–3,5, A' 3,5–6, B 6–8,5, C 8,5–11 GHz | i nomi [M]; i confini PROPOSTA DI GIOCO |
| Kh-58, memoria | 15 s | dato [M]/[A] |
| Kh-58, massima | 40 km da 200 m, 70 km da 5 km | dato [M] |
| Kh-58, massima sopra i 5 km | 70 km | STIMA |
| Kh-58, minima | 10 km | STIMA [B] |
| Kh-58, profilo | salita a 20°, picchiata a 27°; cono di 50° dopo il lancio | il profilo [A]; gli angoli STIMA |
| Kh-58, errore oltre la memoria | 2,5° più l'1% del volato al buio | STIMA (08 §3.7.3) |
| Radar sotto il vetro dell'HUD | presi sul bordo a −11,5° (il vetro finisce a −12,4°, misurato) | PROPOSTA DI GIOCO |
| Cd di Kh-29T e L | la metà di prima | STIMA tarata, misurata |
| Cd della Kh-58 | 0,45 di prima | STIMA tarata, misurata |
| Finestra della KAB-1500L | nove quote, in `kab1500l.toml` | misura col motore |
| Eco del missile | 0,1 m² | STIMA [B], dossier 06 §4 |
| Fumo del missile | 30 m², visibile 10 s dopo il motore, entro 60 km | STIMA |

## D1.5 Cosa si sente in gioco

- **La KAB-500L cade un po' più corta**: con l'eiettore a 4 m/s esce più piano verso il basso, e pesa 9 kg in più. L'indice di
  sgancio ne tiene conto, e il consenso anche.
- **D'estate le bombe vanno più lontano** che d'inverno, a parità di sgancio: l'aria è meno densa.
- **Il vento sposta le bombe libere**, e l'indice non lo sa: in una missione col vento una bomba libera da 3000 m con 10 m/s di
  traverso cade 18 m sottovento (§D1.7), una KAB senza laser 25 m. La KAB guidata lo corregge finché ha il laser e il margine di manovra.
- **Una frenata cade dietro l'aereo** e lo lascia lontano dalle schegge: da 150 m a 950 km/h l'aereo è a più di un chilometro quando
  scoppia, senza paracadute a qualche decina di metri.
- Le armi del lotto **si caricano** dalla 0.75 e le bombe libere e frenate si sganciano armate dalla 0.76 (volume 1, capitolo 9).
- **Dalla 0.77 una guidata TV va agganciata prima del lancio e poi va da sola**, ma il fumo, una nube o la notte la fermano; una
  bomba laser col codice sbagliato cade come una bomba libera; una Kh-58 arriva sul radar anche se tace per qualche secondo, e lo
  manca se tace per sempre (di 182 m nella prova).
- **La Kh-29T si lancia da vicino e dall'alto**: dalla baia il suo cercatore vede solo fra 23,4° e 30° sotto l'asse.

## D1.6 Limiti noti

- Punto materiale: niente assetto, oscillazioni, rotazione dei proietti né deriva da rotazione; niente separazione con il flusso
  della baia (dossier 17 §1.3).
- La pressione è quella dell'ISA: il meteo cambia solo la temperatura; niente umidità (dossier 31 §7.3: meno del 2%).
- Il vento è quello medio: le raffiche e la turbolenza non spostano le armi. Le celle temporalesche non hanno vento proprio.
- Il consenso conosce il vento solo come lo misurano Doppler e inerziale all'altezza dell'aereo (dalla 0.76, §D1.3.5): come cambia
  sotto non lo sa (dossier 07 §7.4), e l'errore che resta è proprio quello. Coi nastri di prima della 0.76 vola ancora la previsione
  della 0.72, senza vento.
- I Cd degli aria-aria restano la forma comune del dossier 29 §2; alla 0.81 è stato tarato il motore dell'R-27R e misurate velocità e
  portate dei tre missili contro le tabelle (capitolo D3, §D3.4). Quelli di Kh-29 e Kh-58 sono tarati sulle portate, e restano sotto le velocità dichiarate (§D1.3.7).
- La guida `banderuola` non guida. `comando_vista` e `comando_sar` guidano dalla 0.82, solo per le armi dei reparti (capitolo E4). La `ir` guida dalla 0.81, sul bersaglio che il cercatore tiene (capitolo D3).
- I cercatori sono soglie, non immagini: il contrasto viene dal suolo, dalla distanza e dalla luce, il fumo da quanto campo copre.
- La finestra della KAB-1500L è misurata una volta sola e non rimisurata; quella della KAB-500Kr non è misurata: per lei vale il
  ПР del §D1.3.7.
- Nessuna IA reagisce al missile oltre l'allerta, e nessun radar si spegne per una Kh-58 (nodo 82); l'eco e l'avvistamento del
  missile non entrano nella catena delle prove né nel debriefing.
- Il tipo sul rombo del ПРГ è quello della Beryoza di oggi: «Х» o «?».
- La temperatura non cambia la combustione dei motori a razzo (dossier 31 §7.3 la propone).

## D1.7 Casi di prova

Gli stessi di `engine/test/prove_balistica.cpp`, sul suolo piatto a quota 0 e in ISA salvo dove detto; lo strumento
`tools/armi/traiettorie.py` (sezione 6) dà gli stessi numeri.

| Caso | Motore | Atteso |
|---|---|---|
| KAB-500L livellata da 1000 m a 950 km/h | 3558 m in 14,69 s | 3,55 km in 14,7 s (dossier 17 §8.5) |
| KAB-500L, cabrata a 4 g fino a 20° (sgancio a 261 m) | 4580 m in 20,47 s, apice 649 m | 4,57 km, 20,5 s, 649 m |
| La stessa guidata, laser a T−12 su un punto a 4,6 km e a ±200 m | sotto i 7 m | CEP 7–10 m (dossier 29 §5.1) |
| L'eiettore a 4 m/s, livellata da 1000 m | cade 91 m e 0,4 s prima | — |
| MIM-23B lanciato a 46 km contro un bersaglio a 10 km di quota che viene a 250 m/s | scoppia a 35,16 km dopo 49,11 s (716 m/s medi), Mach 2,65, a 4 m dallo scoppio della 0.72 | 700 m/s medi, Mach 2,5 (dossier 04 §2.13) |
| FAB-500ShN da 150 m a 950 km/h | 7,67 s, 678 m, 54,7°, 42,9 m/s; l'aereo 1345 m avanti | 7,8 s, 790 m, 52°, 44 m/s, l'aereo 1,25 km avanti (dossier 17 §2.3) |
| La stessa senza paracadute | 5,63 s; l'aereo 79 m avanti | l'aereo solo 60 m avanti |
| FAB-500 M-62 da 3000 m a 800 km/h, 10 m/s di vento traverso | 25,43 s, 5244 m, deriva 18,34 m, uguale alla regola | d = W·(t − x/V₀) esatta |
| FAB-500 M-62, tempo caratteristico (2000 m, 40 m/s) | 20,40 s, 196 m/s | 20,40 s (dossier 29 §6.2) |
| OFZ-30-GSh da 1000 m, bocca più 800 km/h, a 1, 2, 3 km | 1,05 s e 831 m/s, 2,47 s e 601 m/s, 4,49 s e 408 m/s; cade di 4,9, 24,7 e 73,2 m | — |
| OFZ al livello del mare, V₀ 980 m/s, a 2000 m | 2,93 s, 475 m/s | 2,9 s e 472 m/s (dossier 29 §3.2) |
| OFZ, 1000 m con 10 m/s di traverso | 1,96 m, uguale alla regola | circa 2,5 m (dossier 31 §7.3) |
| Raffica di 300 colpi in picchiata | arrivano tutti, nell'ordine di sparo | — |
| Due corse con vento, freni guasti dal seme, casa e raffica | uguali bit per bit | determinismo |

Le guidate, da `engine/test/prove_guidate.cpp` (16 casi):

| Caso | Motore |
|---|---|
| Kh-29T da AGG. ARMA all'impatto: baia chiusa, lancio negato, aggancio, ПР | a 0 m dal punto |
| Kh-29T di notte | niente aggancio |
| Kh-29T, fumo sul bersaglio dopo il lancio | persa dopo 3 s, cade a 1442 m |
| KAB-500Kr, cieca negli ultimi 100 m | a 1,2 m |
| Una nube dopo il lancio | la Kh-29T a 2063 m, la KAB-500Kr a 844 m |
| Le TV, due corse, con e senza nube | uguali bit per bit |
| Kh-29T e L lanciate a 250 m/s da 1000 m | picco 438 e 442 m/s |
| Kh-58 col profilo: 40 km da 200 m; 70 km da 5 km; 70 km da 10 km | 107 s, picco 590 m/s; 173 s, picco 669 m/s; 134 s, picco 735 m/s |
| Kh-58 in volo livellato, senza profilo, da 200 m, 5 km, 10 km | picco 566, 699, 772 m/s |
| KAB-1500L: codice giusto; sbagliato; laser spento un secondo dopo l'accensione | 0 m; 1396 m; 1302 m |
| Kh-29L (lancio forzato): sulla macchia; col laser in K4; col laser spento a 7 s | 0 m; 2721 m; 98 m |
| Kh-58 sul CWAR acceso | a 4 m; il CWAR apre la traccia sul missile 357 m sopra la quota di lancio |
| Kh-58, radar spento 10 s e ripreso | a 4 m |
| Kh-58, radar spento per sempre | memoria finita, a 182 m |
| Kh-58 con la testa B, che non copre la banda del radar | niente ПР, niente lancio |
| Kh-58: 40 km da 200 m; 70 km da 5 km | in 107 s, a 4 m dal punto; in 173 s |
| Il cursore sul rombo del CWAR in ПРГ, AGGANCIO due volte | lo prende, poi lo lascia |
| `osserva_missile` di giorno, di notte, dietro una nube, lontano; il localizzatore | visto o no come atteso; il localizzatore non emette |
| Regola `guidate_077` spenta | come la 0.76 |

## D1.8 Fonti

Dossier 29 (lo schema delle chiavi §2, le armi §3–§11 con le guidate al §5, le date §12, le baie e gli eiettori §13), 33 §2 e §6
(codici, localizzatori, tempo d'aggancio), 03 §8.3 e 02 §7 (il localizzatore del Prizrak), 06 §4 (l'eco di un missile), 31 §7.3 (vento e densità sulle
traiettorie), 07 §7.4 (le bombe col vento), 17 §1 e §8.5 (sgancio e casi della KAB), 16 §2.9 (Young, nel capitolo D2), 04 §2.13
(MIM-23B). Il formato è in `data/armi/FORMATO.md`, le formule dello strumento in `tools/armi/README.md`.
