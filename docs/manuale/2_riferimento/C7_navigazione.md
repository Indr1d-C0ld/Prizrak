# C7 — Navigazione

## C7.1 Cosa simula

Il calcolatore di bordo non sa dove siete: sa dove **crede** l'inerziale. Questo capitolo descrive come nasce e cresce la
differenza fra le due posizioni, chi la usa, e come la si toglie: il Doppler che aiuta l'inerziale o lo sostituisce, la
bussola, le radio dei fari (RSBN e ARK), il FIX su un punto noto e la sua accettazione. Poi il calcolatore di rotta: i
punti, i modi NAV, ATT e RIT, la meta del SAU, e la geometria della guida d'atterraggio. L'uso in cabina è al volume 1,
capitolo 4.

## C7.2 Stato

*Nel gioco, scritto alla 0.72.6 (8/11/2026), riletto alla 0.104.0 (15/12/2026).*

| Parte | Nodo e versione | Dove nel codice |
|---|---|---|
| Piano di volo, punti, passaggio nel raggio | nodo 9 (0.9.0) | `engine/app/volo_rotta.cpp`, `volo_prova.cpp` |
| SAU in ROTTA, punti dentro la virata | nodi 11 e 13 (0.11.0, 0.13.0) | `VoloProva::aggiorna_rotta_sau`; la legge in `Aereo::sau_rotta` (capitolo B3) |
| Limite della zona e rientro | nodo 14 (0.14.0) | `verso_rientro`, `distanza_limite` |
| Avionica a stati, errore di navigazione | nodo 29 (0.29.0) | `engine/app/avionica.hpp`, `avionica.cpp` |
| FIX, interruttori, radioaltimetro che emette | nodo 30 (0.30.0) | `VoloProva::fix_navigazione` in `engine/app/volo_bersagli.cpp` |
| RSBN, ARK, Doppler, bussola | nodo 31 (0.31.0) | `rsbn_riceve`, `ark_rilevamento`, `Avionica::nav_a_stima` |
| I fari veri e le frequenze | nodi 32 e 33 (0.32.0, 0.33.0) | `VoloProva::carica_fari`, `data/sensori/fari.toml` |
| Il vento sulla pagina NAV | nodo 39 (0.39.0) | pagina NAV in `volo_mfd.cpp` |
| Guida d'atterraggio | nodo 60 (0.60.0) | `engine/app/guida_atterraggio.hpp` |
| Modi NAV / ATT / RIT | correzione 0.72.4 | `VoloProva::rientro_base`, `punto_guida` in `volo_comandi.cpp` |
| Deriva dal seme della sortita; RSBN nelle emissioni | correzione 0.72.6 | `Avionica::semina`, `VoloProva::emette` |

*Non ci sono*: la deriva di un inerziale sano col Doppler (è zero), il riallineamento in volo, il FIX da radar, la
navigazione iperbolica a lungo raggio (A-720 «Skip-2», dossier 02 §6.1), il datalink da terra, i fari NATO del 1986
(§C7.6). Il goniometro VHF (nodo 55) non è una fonte del FIX: è al volume 1, capitolo 12, §12.1.5. Il SAU, le sue
leggi e il Relyef come inseguimento del terreno sono al capitolo B3; chi ascolta le emissioni al capitolo C5.

## C7.3 Il modello

### C7.3.1 Posizione vera e posizione creduta

L'avionica tiene un solo vettore, l'**errore di navigazione** `e = (eₓ, e_y)` nel piano locale (capitolo A2), in metri:

    posizione creduta = posizione vera + e

(`Avionica::errore_nav_x`, `errore_nav_y`; `errore_nav_m` = |e|). Chi guida l'aereo usa la posizione creduta; chi
giudica la missione usa quella vera:

| Usa la posizione creduta | Usa la posizione vera |
|---|---|
| pagina CART e carta `F3`, la freccia dell'aereo (`volo_mfd.cpp:1078`, `volo_prova.cpp:4880`) | il registro dei passaggi della missione e del debriefing (`Missione::passo`, `missione.cpp:768`) |
| pagina NAV: RIL e distanza del punto | pagina PIAN; la riga «PR» del pannello NAVIGAZIONE (`volo_comandi.cpp`) |
| HUD: cappelletto sul nastro, triangolo sul terreno, «PR B 12,4» (`volo_hud.cpp:688`) | cerchio (CIR) e ippodromo (IPP) del SAU |
| SAU in ROTTA, anche in RIT (`volo_rotta.cpp:770`, `:843`) | l'asservimento della torretta alla lista |
| il passaggio di un punto per il calcolatore (`volo_prova.cpp:2856`) | la guida d'atterraggio (§C7.3.13) |

In segni: il SAU va verso `P − e`, cioè dove deve stare davvero l'aereo perché l'inerziale lo creda in `P`.

### C7.3.2 Gli stati del calcolatore

Un apparato è sano, a tratti o spento (fuori uso), e ha un interruttore (`Avionica::Stato`, `interruttore`). Funziona se
c'è corrente sui bus, è inserito, non è fuori uso e, se è a tratti, in quel momento risponde (`Avionica::funziona`). Un
apparato a tratti tace a blocchi di mezzo secondo (30 passi), per il 30% del tempo (`spento_tratti`), con un'estrazione
dal seme diversa per ogni apparato; **l'inerziale a tratti non tace mai**: deriva.

Con che cosa il calcolatore sa dove siete (`avionica.hpp:69–70`):

    a stima = inerziale muto  E  Doppler che funziona  E  bussola non fuori uso
    persa   = inerziale muto  E  non a stima

| Seconda riga del pannello NAVIGAZIONE | Condizione |
|---|---|
| NAV INERZIALE | inerziale che funziona, allineato |
| NAV NON ALLINEATA | inerziale che funziona, allineamento perso (§C7.3.3) |
| NAV A STIMA | inerziale muto; Doppler che funziona e bussola non fuori uso |
| NAV PERSA | inerziale muto e niente stima: niente FIX, e il SAU lascia ROTTA e CIRCUITO (`VoloProva::effetti_avionica`) |

La riga la scrive `VoloProva::riempi_comandi` (`volo_comandi.cpp:111`) in quest'ordine: prima PERSA, poi A STIMA, poi NON
ALLINEATA.

### C7.3.3 La deriva

A ogni passo l'errore cresce lungo una direzione fissa α (`Avionica::passo`, `avionica.cpp:155–170`):

    e(t + Δt) = e(t) + D · (sin α, cos α) · Δt

con D la velocità di deriva in m/s e α un angolo dal nord in senso orario, a passi di 0,1°:

    α = 2π · (mescola(seme + 77) mod 3600) / 3600

`mescola` è un rimescolatore di bit (splitmix64). La velocità D dipende dagli stati:

| Inerziale | Doppler | D | Al minuto |
|---|---|---|---|
| funziona, sano, allineato | funziona | 0 | 0 |
| funziona, sano, allineato | non funziona (spento, guasto o a tratti mentre tace) | 0,5 m/s | 30 m |
| funziona, a tratti o non allineato | funziona | 1,0 m/s | 60 m |
| funziona, a tratti o non allineato | non funziona | 3,0 m/s | 180 m |
| muto, a stima (Doppler e bussola) | funziona | 5,0 m/s | 300 m |
| muto, non a stima, ma a tratti o non allineato | — | 3,0 m/s (cresce, ma non si legge) | 180 m |
| muto, fuori uso e non a stima | — | 0: l'errore resta fermo | — |

Un Doppler a tratti tace il 30% del tempo: con l'inerziale sano dà in media 0,15 m/s.

**Il seme** (correzione 0.72.6). Fino alla 0.72.5 il seme dell'avionica era 1986 in ogni volo, e la deriva andava
sempre dalla stessa parte. Ora `VoloProva::riparti` (`volo_prova.cpp:1898`) lo calcola prima di `Avionica::azzera`:

    z ← seme della difesa ⊕ 0xA71C0726
    per v in (round(lat·10⁵), round(lon·10⁵), round(ora di partenza in s), numero della sortita, numero della macchina):
        z ← (z ⊕ v) · 0x9E3779B97F4A7C15;  z ← z ⊕ (z >> 29)
    Avionica::semina(z)

Lat e lon sono quelle della partenza. Lo stesso seme decide anche la direzione in cui se ne vanno la bussola e il
giroscopio del KPP a tratti, e i blocchi in cui gli apparati a tratti tacciono. La regola `correzioni_072` di
`RegoleVolo` (`engine/app/regole.hpp:27`) è spenta per i nastri scritti prima della 0.72.6 (`scena_replay.cpp:98`), che
così tornano col seme 1986; non si scrive sul nastro.

**L'allineamento.** La piattaforma perde l'allineamento se resta **5 s senza corrente** sui bus (`allineamento_s`;
`avionica.cpp:145`) o se si **spegne dall'interruttore** (`Avionica::interruttore`, anche se poi la si riaccende). Da lì
deriva come una a tratti fino alla fine del volo: lo stato si azzera solo con la sortita dopo.

### C7.3.4 Il Doppler

Il Doppler di navigazione, sul modello del DISS-7 (ДИСС, dossier 02 §6.1), ha tre effetti nel codice:
- **aiuta l'inerziale**: senza, anche un inerziale sano deriva (§C7.3.3);
- **sostituisce l'inerziale** quando è muto, con la bussola: a stima, 5 m/s;
- **dice il vento**: finché funziona, la pagina NAV scrive `VENTO ddd/vv`, da dove viene in gradi veri e quanto in m/s,
  dal vento vero che sposta l'aereo (`Aereo::vento()`; capitolo A2, §A2.3.2). Il vento viene dal meteo (capitolo E2).

**Emette** verso il basso, finché funziona (`data/sensori/doppler.toml`: 13,3 GHz, 2 W, quattro fasci in giù, tutto
STIMA): §C7.3.11.

### C7.3.5 Bussola, giroscopio, radioaltimetro

| Apparato | Sano | A tratti | Fuori uso | Per la navigazione |
|---|---|---|---|---|
| **Bussola** (`bussola_letta`) | la prua vera | si allontana di 0,5°/s, fino a 30°, da una parte decisa dal seme | resta ferma | serve alla stima; a tratti basta, fuori uso no. Il suo errore non entra nella deriva |
| **Giroscopio del KPP** (`kpp_rollio`) | il vero | 0,3°/s fino a 30° in rollio, un terzo in beccheggio | resta fermo | nessuno: l'HUD non ne risente |
| **Radioaltimetro** (`quota_radar_m`, `volo_prova.cpp:5010`) | `z − quota del suolo` sotto l'aereo | tace a sprazzi: l'ago a zero il 30% del tempo | l'ago sta a zero | serve al Relyef (capitolo B3); **emette** (`data/sensori/radioaltimetro.toml`, 4,3 GHz, 2 W, STIMA) |

Il **Relyef** (Рельеф) segue il terreno e non naviga: non dà posizioni e non fa FIX. Senza radioaltimetro non si accende
e, se acceso, si spegne (`effetti_avionica`).

### C7.3.6 I fari

`VoloProva::carica_fari` legge `data/sensori/fari.toml`: 25 voci, che danno 15 trasmettitori a frequenza propria
(radiofari d'aeroporto e di rotta della RDT, radio della RFT, radiofari della RFT del 1958/59), 8 radiofari esterni (LOM), 7 interni (LMM) e 6 RSBN.
Ogni trasmettitore sta a 20 m sopra il suolo del suo punto.

- **Sull'asse della pista.** LOM e LMM stanno prima della soglia, sul prolungamento dell'asse, dalla parte da cui si
  arriva con la prua della pista:

        x = x_c − sin(prua) · (L/2 + d)        y = y_c − cos(prua) · (L/2 + d)

  con (x_c, y_c) il centro della pista, L la sua lunghezza e d la distanza dalla soglia, del faro (`lom_m`, `lmm_m`) o,
  se la fonte non la dà, 4000 e 1000 m (STIMA).
- **L'RSBN** sta alle sue coordinate se la fonte le dà (Merseburg, Zerbst), se no al centro dell'aeroporto.
- **Un faro tace** se la torre di controllo del suo aeroporto è un relitto (`faro_vivo`).

### C7.3.7 L'ARK

L'ARK (АРК, radiocompasso automatico) è passivo: non emette. `VoloProva::faro_ark` sceglie, fra i trasmettitori vivi
sulla frequenza sintonizzata, **il più vicino**; `ark_rilevamento` dà il rilevamento se l'aereo è entro la portata di
quel faro, **senza linea di vista** (l'onda media gira attorno al rilievo):

    r = atan2(x_aereo − x_faro, y_aereo − y_faro) + s_falso + 1,75° · sin(passi/600 + indice del faro)

r è dal faro verso l'aereo (l'ago legge il contrario), s_falso lo scarto di un faro che mente (§C7.3.9), e l'ultimo
termine l'errore dell'ago sulla pagina: oscilla lento, con un periodo di 62,8 s. Le portate sono del faro: LOM 150 km,
LMM 50, radiofari di rotta 200, radio da 300 a 400, radiofari RFT del 1958/59 da 60 a 100 (STIMA [B]). La banda va da
150 a 1300 kHz.

### C7.3.8 L'RSBN

L'RSBN (РСБН, radionavigazione a corto raggio) dà azimut e distanza dal faro sul canale scelto, da 1 a 40
(`faro_rsbn`: il primo faro vivo su quel canale). Riceve se (`rsbn_riceve`, `volo_bersagli.cpp:170`):

    funziona  E  distanza ≤ 350 km  E  linea di vista dal faro all'aereo

La linea di vista è quella dei radar, `Radar::linea_di_vista`, con la Terra di raggio 4/3 e il rilievo in mezzo
(capitolo C2). Per avere la distanza l'aereo interroga il faro: **emette** finché la fonte del FIX è RSBN
(`data/sensori/rsbn.toml`: 0,8 GHz, 300 W, quasi omnidirezionale, STIMA), anche senza premere FIX.

### C7.3.9 I fari in guerra

Solo i fari della NATO (`fazione = "nato"`) e solo con il teatro in guerra aperta, sortita per sortita
(`faro_in_guerra`, `volo_bersagli.cpp:115`): da un'estrazione u ∈ [0, 1) del numero della sortita e del faro,

    u < 0,4 → tace        0,4 ≤ u < 0,6 → mente        altrimenti acceso e sincero

Un faro che mente sposta l'ago di s_falso = ±(20° + 20°·u′), con segno e u′ da un'altra estrazione (`scarto_falso`),
e ripete lo stesso identificativo. I fari del Patto non cambiano mai. Tutto STIMA [B] (`[guerra]` di `fari.toml`).

### C7.3.10 Il FIX

`VoloProva::fix_navigazione` (`volo_bersagli.cpp:190`). Prima i divieti: con NAV PERSA «FIX: INERZIALE MUTO», col
calcolatore che non funziona «FIX: CALCOLATORE GUASTO». Poi ogni fonte calcola un **nuovo errore** e′ = stimata − vera,
con S la posizione vera dell'aereo. Gli errori delle radio vengono da un'estrazione deterministica sul numero del passo
in cui si preme, uniforme fra −1 e +1 (`scarto`).

| Fonte | Come si calcola e′ | Condizioni |
|---|---|---|
| **A VISTA, con la torretta** | e′ = (B + ε_B) − T: B l'oggetto vero della voce, ε_B l'errore della lista, T il punto agganciato | torretta fuori, **agganciata**, una voce della lista scelta, non un segno del pilota né una colonna |
| **A VISTA, per sorvolo** | e′ = P − S: il calcolatore si crede sul prossimo punto P | nessuna voce valida scelta; un prossimo punto |
| **RSBN** | A = azimut vero + 0,2°·δ₁, D = distanza vera + 200 m·δ₂; stimata = F + D·(sin A, cos A) | RSBN che riceve (§C7.3.8) |
| **ARK** | due rilevamenti r₁, r₂ (ciascuno vero + s_falso + 1,75°·δ); la retta del primo spostata del tratto volato; stimata = incrocio con la seconda | due fari diversi, entro 300 s, \|sin(r₁ − r₂)\| ≥ sin 30° |

**L'errore della lista** (`lista_bersagli`): ogni voce ha uno scarto fisso, di direzione e modulo dal suo nome, fra metà
e tutto di E_conf: 30 m per la confidenza A, 150 per la M, 500 per la B (STIME). Se T non è l'oggetto della voce (si è
agganciata la cosa sbagliata), e′ porta anche quell'errore.

**L'ARK in due tempi.** La prima pressione memorizza faro, rilevamento, posizione e ora (`PrimoArk`) e scrive «FIX ARK:
PRIMO RILEVAMENTO, …». Una seconda sullo stesso faro, o oltre 300 s, ricomincia. Alla seconda su un altro faro:

    A′ = F_A + (S − S₁)                         il faro del primo rilevamento, spostato del tratto volato
    u = (sin r₁, cos r₁)    v = (sin r₂, cos r₂)
    q = ((F_B − A′) × v) / (u × v)              con a × b = aₓ·b_y − a_y·bₓ
    stimata = A′ + q·u

**L'accettazione** (`volo_bersagli.cpp:279–286`). Il calcolatore confronta la correzione con quella che crede:

    |e′ − e| > 10 km  →  «FIX RIFIUTATO: 12,4 KM SONO TROPPI», e non cambia niente
    altrimenti         →  e ← e′  (`Avionica::correggi`), «FIX SORVOLO DI 2: CORRETTA DI 420 M»

Il FIX corregge la posizione, non la piattaforma: un inerziale che deriva riprende subito, dalla stessa direzione. Ogni
FIX accettato conta in `fix_fatti_` e chiude una fase d'esercizio che lo chiede.

### C7.3.11 Le emissioni

`VoloProva::emette` (`volo_prova.cpp:5526`) dice se il Prizrak emette in questo momento:

    emette = radioaltimetro che funziona  O  Doppler che funziona  O  Relyef acceso
             O  radar meteo non in GOTOV  O  (RSBN che funziona  E  fonte del FIX = RSBN  E  regola correzioni_072)

L'ARK, la bussola e l'inerziale non emettono. La misura `emissioni` degli esercizi conta i secondi in cui `emette` è
vero. **Gli ascoltatori della NATO**, invece, ricevono ogni apparato a parte (`DifesaAerea::doppler`, `radioaltimetro`,
`rsbn`, `relyef`; `volo_prova.cpp:2863–2866`): l'RSBN scelto come fonte lo sentivano già dal nodo 31, e la correzione
0.72.6 lo ha aggiunto solo al conto degli esercizi. Chi sente che cosa è al capitolo C5.

### C7.3.12 I punti e il calcolatore di rotta

**I punti.** La rotta ha al massimo 24 punti (`MAX_PUNTI`); il bersaglio B, l'ultimo e quelli passati non si toccano
(`punto_modificabile`). I tempi previsti si rifanno alla velocità media del piano (`ricalcola_tempi`). Un punto è
passato, per il calcolatore, quando

    |P − (S + e)| < R_punto

con R_punto il raggio della missione (`raggio_punto_m`: 2000 m di serie). La missione registra a parte il passaggio
vero, |P − S| < R_punto, per il debriefing.

**La meta** (`punto_guida`, `volo_comandi.cpp:141`). Il selettore NAV / ATT / RIT del pannello NAVIGAZIONE
(`pannello("nav_modo")`, correzione 0.72.4):

| Modo | Meta | Note |
|---|---|---|
| NAV (di partenza) | il prossimo punto della rotta | — |
| ATT | il prossimo punto, come NAV | l'attacco sull'HUD lo decide il sistema d'arma |
| RIT | il centro della pista della Sosna (`pista_sosna`), punto «RIT» con id −2 | solo se nel teatro c'è la Sosna; il piano non avanza |

`rientro_base()` vale solo con la regola `comandi_cabina` accesa (spenta per i nastri < 0.72.4).

**Il SAU in ROTTA** (`aggiorna_rotta_sau`): a ogni passo chiede a `Aereo::sau_rotta` di andare verso `meta − e`. Tre
eccezioni:
- **Punto dentro la virata.** Se il cerchio tangente alla rotta di adesso e passante per il punto è più stretto del
  raggio di virata, girando il punto resterebbe dentro: il SAU tira dritto finché non ne esce, poi torna. Con l la
  distanza laterale del punto dalla rotta e d quella totale:

        dentro se d² < 2 · l · r_v · m        r_v = v_h² / (g · tan φ_rotta)

  con v_h la velocità orizzontale, φ_rotta = 40° (`sau_rollio_rotta`) e m = 1,05 per cominciare a tirare dritto, 1,3
  per smettere. A 236 m/s, r_v = 6,8 km (CALCOLO).
- **Il limite della zona.** Vicino al limite (capitolo E3; volume 1, §12.4.1) il SAU vira dalla parte che ha più
  margine verso il centro del teatro (`verso_rientro`), e torna al punto quando ha spazio. Se allo stesso punto torna
  due volte, lo abbandona e passa in QUOTA.
- **RIT sopra la base.** A meno di 3 km dalla base creduta (`RIT_ARRIVO_M`, PROPOSTA DI GIOCO) il SAU passa in CIRCUITO
  attorno alla base creduta, a 3 km, girando dalla parte verso cui sta già virando.

Finiti i punti: «ROTTA FINITA: SAU IN QUOTA».

### C7.3.13 La guida d'atterraggio

`GuidaAtterraggio` (`engine/app/guida_atterraggio.hpp`) è pura geometria rispetto a una pista: centro (x_p, y_p),
quota z_p, prua ψ, lunghezza L. Con u = (sin ψ, cos ψ) e la soglia Σ = centro − u·L/2:

    lungo = −(S − Σ)·u                          metri prima della soglia
    lato  = (Sₓ − Σₓ)·u_y − (S_y − Σ_y)·uₓ       metri a destra dell'asse
    quota = z − z_p
    course   = atan2(lato, lungo + L)                      il localizzatore sta in fondo alla pista
    sentiero = atan2(quota − 15 m, max(lungo, 1 m)) − 2°40′

| Elemento | Regola |
|---|---|
| Marker esterno | \|lungo − 4000\| < 150 m e \|lato\| < 500 m |
| Marker interno | \|lungo − 1050\| < 100 m e \|lato\| < 500 m; si sentono solo col PRMG agganciato |
| Aggancio del PRMG (ПРМГ) | solo piste del Patto; in finale, 300 m < lungo ≤ 35 km, \|lato\| ≤ 1,5 km, quota ≤ 1130 m, prua entro ±60° |
| Sgancio | lungo < −200 m, prua oltre ±90°, o \|course\| > 12° |
| Barre sull'HUD | fondo scala ±2,5° in direzione, ±0,7° in sentiero |
| Marca sull'HUD («ESTERNO», «INTERNO») | dalla 0.80.1 una riga di stato dell'HUD, con le altre righe di stato (`volo_hud.cpp:746`). Alla 0.78.1 stava 48 punti sotto il centro delle barre e scendeva di 10 punti alla volta se urtava una scritta; prima ancora stava un punto sotto l'ultima riga d'avviso e le due si coprivano. Solo disegno |
| Korobochka (Коробочка) | quattro punti: 5 km oltre la testata (virata 1), poi 7 km a sinistra (2), 12 km prima della soglia a 7 km a sinistra (3), 12 km sull'asse (4), finale; si passa al successivo entro 2 km |
| Passato oltre la pista in volo | si torna alla virata 1 e si sgancia |

La guida usa la **posizione vera** (`guida_passo`, `volo_prova.cpp:5625`; HUD, `volo_hud.cpp:713`): non sente l'errore
di navigazione, e la distanza scritta sull'HUD, «PRMG 12,4», è quella vera. Le velocità di finale, soglia e contatto
per massa e il resto dell'atterraggio sono al capitolo B1 e al volume 1, capitolo 3, §3.13.

## C7.4 Parametri

Da `data/danni/prizrak.toml` (sezione `[avionica]`), `data/sensori/fari.toml`, `doppler.toml`, `rsbn.toml`,
`radioaltimetro.toml` e dalle costanti del codice, versione 0.72.6, scritta a mano.

| Grandezza | Valore | Unità | Dove nel codice/dati | Fonte | Conf. |
|---|---|---|---|---|---|
| Deriva: inerziale a tratti o non allineato, senza Doppler | 3,0 | m/s | `[avionica]` `deriva_m_s` | dossier 02 §6.1: «precisione inerziale, lacuna» | STIMA [B] |
| Deriva: lo stesso col Doppler | 1,0 | m/s | `deriva_doppler_m_s` | lacuna | STIMA [B] |
| Deriva: inerziale sano senza Doppler | 0,5 | m/s | `deriva_sana_m_s` | «circa 1 miglio all'ora» | STIMA [B] |
| Deriva: a stima con Doppler e bussola | 5,0 | m/s | `deriva_stimata_m_s` | lacuna | STIMA [B] |
| Deriva: inerziale sano col Doppler | 0 | m/s | `Avionica::passo` | scelta di gioco | STIMA |
| A tratti: frazione di tempo muto | 0,3 | — | `spento_tratti` | — | STIMA [B] |
| Allineamento perso senza corrente | 5 | s | `allineamento_s` | — | STIMA [B] |
| Bussola a tratti | 0,5, fino a 30 | °/s, ° | `bussola_deriva_gradi_s` | — | STIMA [B] |
| FIX: correzione massima | 10 | km | `correzione_max_km` | — | STIMA [B] |
| Errore della lista, per confidenza | 30 / 150 / 500 | m | `errore_m`, `volo_bersagli.cpp:18` | — | STIMA |
| RSBN: portata | 350 | km | `rsbn_portata_km` | dewiki: 80–400 km | [B] |
| RSBN: errore d'azimut | 0,2 | ° | `rsbn_errore_gradi` | dewiki: «circa 0,2°» | [B] |
| RSBN: errore di distanza | 200 | m | `rsbn_errore_m` | — | STIMA |
| RSBN: canali | 40 | — | `fari.toml` `rsbn_canali` | RSBN-2N, armedconflicts | [M] |
| RSBN: interrogatore | 0,8 GHz, 300 W, 3 dBi | — | `rsbn.toml` | — | STIMA |
| ARK: errore | 1,75 | ° | `ark_errore_gradi` | ARK-19: 1,5–2°, dossier 02 §6.1 `[AW-MIG29]` | [M] |
| ARK: banda | 150–1300 | kHz | `ark_min_khz`, `ark_max_khz` | banda dell'ARK-9, da un forum | [B] |
| ARK: angolo minimo fra i rilevamenti | 30 | ° | `ark_angolo_min_gradi` | — | STIMA |
| ARK: memoria del primo rilevamento | 300 | s | `ark_memoria_s` | — | STIMA |
| Portata LOM, LMM | 150, 50 | km | `lom_portata_km`, `lmm_portata_km` | dossier 02 §6.1: 200–300 km per un faro da 500 W | STIMA [B] |
| Portata dei radiofari di rotta | 200 | km | `[[faro]]` `portata_km` | — | STIMA [B] |
| Distanze di LOM e LMM dove mancano | 4000, 1000 | m | `lom_distanza_m`, `lmm_distanza_m` | — | STIMA |
| Frequenze e canali dei fari della RDT | dall'elenco | kHz, canale | `[[faro]]` | `[MAD-NDB80]`, `[MAD-RSBN]`, dossier 02 §6.1.1 | [M] |
| Fari della RFT | del 1958/59 | — | `[[faro]]`, `fazione = "nato"` | `[MAD-RFT58]`, dossier 02 §6.1.1 | [M] |
| Fari in guerra: tace, mente | 0,4; 0,2 | probabilità per sortita | `[guerra]` | nessuna fonte | STIMA [B] |
| Fari che mentono: scarto | 20–40 | ° | `falso_min_gradi`, `falso_max_gradi` | nessuna fonte | STIMA [B] |
| Doppler | 13,3 GHz, 2 W, 25 dBi | — | `doppler.toml` | DISS-7, dossier 02 §6.1 (solo l'esistenza) | STIMA |
| Radioaltimetro | 4,3 GHz, 2 W, 8 dBi | — | `radioaltimetro.toml` | RV-21, dossier 02 §6.1 (solo l'esistenza) | STIMA |
| Sintonia di partenza | ARK 614 kHz, RSBN 17 | — | `volo_prova.hpp:2942` | Merseburg LOM, Zerbst | — |
| Punti di rotta | 24 al massimo | — | `MAX_PUNTI` | — | — |
| Raggio del punto | 2000 di serie | m | missione `raggio_punto_m` | — | PROPOSTA DI GIOCO |
| RIT: distanza e raggio sulla base | 3000 | m | `RIT_ARRIVO_M` | — | PROPOSTA DI GIOCO |
| Inclinazione del SAU in rotta | 40 | ° | `comandi_volo.toml` `sau_rollio_rotta` | capitolo B3 | — |
| Sentiero | 2°40′, 15 m sulla soglia | — | `GuidaAtterraggio::SENTIERO`, `SOGLIA_M` | dossier 25 §E2 | [M] |
| Marker | 4000 e 1050 | m | `GuidaAtterraggio::leggi` | dossier 25 §E2 `[VALKA]` | [M] |
| Finestra del PRMG | ≤ 35 km, ±1,5 km, ≤ 1130 m, ±60° | — | `GuidaAtterraggio::passo` | dossier 25 §E7, MiG-29 | [M] |
| Korobochka: finale e larghezza | 12 km; 7 km | — | `punto_mondo` | dossier 25 §E2: 12 km da 600 m [M]; la larghezza STIMA | [M] / STIMA |

## C7.5 Cosa si sente in gioco

- **Finché tutto è sano, la navigazione è perfetta.** L'errore nasce solo da un guasto, da un allineamento perso o dal
  Doppler spento. La cifra ERR sulla pagina AVI e la scia sulla carta lo mostrano (volume 1, §4.1).
- **Spegnere il Doppler costa poco, all'inizio.** 30 m al minuto con l'inerziale sano: 1,8 km in un'ora. In cambio un
  emettitore in meno. Con l'inerziale a tratti invece il Doppler vale molto: 60 m al minuto con lui, 180 senza. Dopo
  un'ora a 3 m/s siete a 10,8 km da dove credete (CALCOLO): oltre il limite del FIX, che a quel punto si rifiuta.
- **FIX presto e spesso.** Il calcolatore rifiuta le correzioni oltre 10 km: con l'inerziale a tratti e senza Doppler
  ci si arriva in 55 minuti; a stima, in 33. Un FIX rifiutato su una radio può anche voler dire un faro che mente.
- **La direzione della deriva cambia da una sortita all'altra.** Dalla 0.72.6 non si impara: dipende da dove e quando
  si parte, dalla sortita e dalla macchina. In un volo resta la stessa: dopo il primo FIX sapete da che parte andrà.
- **Il FIX migliore è la torretta.** Un oggetto di confidenza A lascia al massimo 30 m e non emette. Il sorvolo vale
  il vostro occhio. L'RSBN sbaglia poco vicino al faro e molto lontano: 0,2° a 200 km sono 700 m di lato, più i 200 m
  in distanza (CALCOLO); ed emette finché è la fonte scelta. L'ARK, 1,75° per rilevamento, a 100 km lascia circa 3 km
  per retta (CALCOLO): due fari ad angolo retto danno il punto migliore.
- **Gli RSBN vogliono quota.** Stanno tutti nella RDT, a 180–290 km da Fulda: per vederli servono da 1600 a 4200 m
  (volume 1, §4.5).
- **Il punto passato non è un punto sorvolato.** Con un errore minore del raggio il calcolatore dà il punto per passato
  prima che ci siate sopra: il FIX per sorvolo va premuto quando la pagina NAV dà ancora quel punto.
- **In RIT si torna a casa creduta.** Con 2 km d'errore il SAU gira a 3 km da una base spostata di 2 km; la guida
  d'atterraggio invece è giusta, e vi porta sulla pista vera.

## C7.6 Limiti noti

- **La deriva è una retta.** Direzione fissa e velocità costante per tutto il volo; un inerziale vero ha l'oscillazione
  di Schuler (84 minuti) e un errore che cresce più che in proporzione col tempo. I valori sono STIME: la precisione
  degli inerziali sovietici è una lacuna (dossier 02 §6.1).
- **Il Doppler è perfetto.** Il vento sulla pagina NAV è quello vero, senza errore; sopra l'acqua o col Doppler a tratti
  non cambia niente. La stima con la bussola a tratti non sente i 30° della bussola: deriva sempre di 5 m/s.
- **VS sulla pagina NAV** è la velocità sull'aria in orizzontale, non al suolo: non conta il vento.
- **Il radioaltimetro** misura l'altezza vera sulla verticale, senza limite di quota e senza risentire dell'assetto.
- **L'ARK in due tempi** sposta il primo rilevamento col tratto volato **vero**: è un calcolo morto perfetto fra le due
  pressioni. L'ago oscilla di 1,75° sulla pagina, ma l'errore del FIX è un'estrazione a parte, uniforme. Né la notte né
  i monti cambiano un ARK; due trasmettitori sulla stessa frequenza non si disturbano: risponde il più vicino.
- **L'RSBN sul canale** prende il primo faro dell'elenco, non il più vicino; i canali dei sei RSBN sono diversi, e oggi
  non conta.
- **Le viste che non sentono l'errore:** pagina PIAN, riga «PR» del pannello NAVIGAZIONE, tempo d'arrivo della pagina
  NAV, cerchio e ippodromo del SAU, asservimento della torretta, guida d'atterraggio (volume 1, §4.11).
- **Guida d'atterraggio senza segnale.** È geometria pura: niente errore del faro, niente linea di vista, niente PRMG
  spento con la torre, nessuna emissione a terra. I marker si sentono solo dove c'è il PRMG agganciato: su una pista
  senza PRMG non suonano.
- **A stima con il Doppler a tratti.** Con l'inerziale fuori uso e il Doppler a tratti, ogni volta che il Doppler tace
  (blocchi di mezzo secondo, il 30% del tempo) il calcolatore è a NAV PERSA, e `effetti_avionica` spegne il SAU in
  ROTTA o CIRCUITO. Il codice lo fa così; se sia voluto non è detto (note per l'orchestratore).
- **Discordanze fra codice e dossier.**
  - Il dossier 02 §6.6 elenca il FIX da radar; il codice non l'ha: il Prizrak non ha un radar di mappatura.
  - Il dossier 02 §6.1.1 dà l'RSBN-2N fra 905,1 e 932,4 MHz [M]; `rsbn.toml` usa 0,8 GHz (STIMA). Vale il codice.
  - Il dossier 25 §E7 dà la finestra del PRMG «fra 8,3 e 35 km», e il commento di `guida_atterraggio.hpp:75` la
    ripete; il codice aggancia da 300 m in su (`guida_atterraggio.hpp:91`). Vale il codice.
  - Il dossier 25 §E7 vuole un errore fisso del faro, la curvatura col terreno e la linea di vista; e dice che la
    distanza richiede l'interrogazione RSBN, che emette. Il codice non ha niente di tutto questo: la distanza della guida
    è gratuita e vera.
  - Il commento di `guida_atterraggio.hpp:3` e quello di `volo_hud.cpp:711` dicono che la distanza della guida «è quella
    dell'inerziale»; il codice passa la posizione vera (`posa_`, `aereo_.stato()`). Vale il codice.
  - Il README del motore, nodo 31, dà all'ARK «300 km»; i dati danno la portata faro per faro, da 50 a 400 km.

## C7.7 Casi di prova

| Prova | File, `TEST_CASE` | Numeri |
|---|---|---|
| Deriva col Doppler | `prove_sistemi.cpp`, «avionica: l'inerziale a tratti sposta la carta e la rotta; spento toglie la rotta; le pagine e i danni restano in officina» | inerziale a tratti, un minuto: errore 60 m ± 2% (1 m/s). Fuori uso, col Doppler: a stima; Doppler spento: NAV PERSA |
| Deriva senza Doppler | `prove_sistemi.cpp`, «Doppler, bussola e Relyef: Doppler spento, un inerziale sano deriva poco; la bussola si ferma; senza radioaltimetro niente suolo» | sano col Doppler, 1 s: 0 m; Doppler spento, un minuto: 30 m ± 3% (0,5 m/s); bussola fuori uso ferma mentre l'aereo vira; inerziale e bussola fuori uso: NAV PERSA |
| FIX per sorvolo e rifiuto | `prove_sistemi.cpp`, «FIX: il sorvolo corregge quanto dice il punto, con la torretta sulla lista resta l'errore della lista; troppo è rifiutato» | tre minuti a 1 m/s, oltre 100 m; FIX sul punto (0, 0) lontano: rifiutato, errore invariato; punto a 40 m dall'aereo: errore 40 m ± 5%; un secondo dopo è già cambiato; a NAV PERSA il FIX non fa niente |
| Interruttori | `prove_sistemi.cpp`, «interruttori: dalla pagina AVI si spegne e si riaccende; l'inerziale riacceso deriva; il radioaltimetro spento non si sente» | inerziale spento: a stima; più Doppler spento: persa; riaccesi: non persa, ma allineamento perso |
| RSBN e ARK | `prove_sistemi.cpp`, «fari: l'elenco è quello delle fonti; RSBN a vista e sul suo canale, ARK sulla sua frequenza; due rilevamenti fanno il punto» | LOM e LMM di Merseburg (prua 260) a 4200 − 1030 = 3170 m ± 1%, il LOM a est; 600 kHz: nessuno; 614: Merseburg. A 51,8° N 11,8° E e 8000 m, canale 17: Zerbst in vista; un minuto a 3 m/s (oltre 150 m), FIX da RSBN: sotto 500 m. A 50° N 8° E e 150 m: niente vista. ARK: due minuti a 3 m/s (oltre 200 m); il primo rilevamento non cambia l'errore (± 2%); il secondo, su Cochstedt 950 kHz, lo porta sotto 8 km |
| Fari della NATO | `prove_sistemi.cpp`, «fari loro: una radio si punta come un faro; sulla stessa frequenza il più vicino; in guerra tacciono o mentono, e la prima sortita no» | 594 kHz: Weiskirchen da 50,2° N 9,0° E, Hoher Meißner da 51,0° N 9,8° E. In 60 sortite di guerra i nostri non cambiano mai; i loro tacciono più spesso di quanto mentono; un faro falso sposta l'ago fra 19,9° e 40,1° |
| Seme della 0.72.6 | `prove_missione.cpp`, «rilettura (0.72.6): la deriva va dove vuole la sortita, e l'RSBN scelto per il FIX emette; per i nastri di prima com'era» | Doppler spento, un minuto: partendo da 50,50° e da 50,62° N le direzioni differiscono di più di 0,05 rad; con la regola spenta coincidono a 10⁻⁹. Radioaltimetro e Doppler spenti: non emette; fonte RSBN: emette |
| Esercizio 6 e FIX | `prove_addestramento.cpp`, «addestramento: l'istruttore spegne il motore, il FIX chiude la sua fase, le emissioni si contano, l'E-3 si guarda» | l'istruttore spegne il Doppler: in 20 s errore oltre 5 m. Tre secondi con radioaltimetro e Doppler accesi: 3 s di emissioni, voto 3; il FIX per sorvolo chiude la fase |
| Rotta in ordine | `prove_rotta.cpp`, «SAU: la rotta segue i punti del piano in ordine, alla quota impostata, e alla fine resta in quota» | quattro punti in ordine, quota entro 60 m, inclinazione sotto 45°; alla fine «ROTTA FINITA: SAU IN QUOTA» |
| RIT | `prove_rotta.cpp`, «SAU: col calcolatore in RIT la ROTTA va alla Sosna e sopra la base ci gira attorno; il piano resta dov'era (0.72.4)» | partenza a 50,81° N 11,10° E, oltre 15 km dalla base, prua opposta: entro 240 s il SAU è in CIRCUITO a meno di 4 km dalla base, e un minuto dopo è ancora entro 5 km; il prossimo punto resta il primo |
| Guida d'atterraggio | `prove_suolo.cpp`, «atterraggio: il sentiero del dossier: 201 m a 4000 m, 64 m a 1050, i marker, la finestra del PRMG» | pista di 2600 m: tan 2°40′ · 4000 + 15 = 201 m ± 1%, a 1050 m 64 m ± 2%; marker esterno a 4000 m, interno a 1050; a 9 km e 450 m sull'asse si aggancia; a 1,6 km di lato no, a 1,4 sì; a 1500 m di quota no; passato oltre: virata 1 |

**Esempio svolto a mano**, il raggio di virata del SAU: v_h = 236 m/s, φ = 40°: r_v = 236² / (9,81 · tan 40°) =
55 696 / 8,23 = 6,8 km. Un punto a 3 km dalla rotta e 8 km davanti (d = 8,5 km) è dentro se 8,5² = 73 < 2 · 3 · 6,8 ·
1,05 = 43: no, il SAU ci vira sopra. A 1 km di lato e 3 km davanti (d = 3,2 km): 10 < 14, dentro: tira dritto e torna.

## C7.8 Fonti

- Dossier 02 §6.1 (i sistemi sovietici: MIS-P, IK-VK-80, DISS-7, RSBN, ARK, RV-21), §6.1.1 (i fari del teatro di
  Fulda), §6.6 (implicazioni per il gioco: errore che cresce, FIX, emettitori con interruttore).
- Dossier 25 §E2 (korobochka, sentiero, marker), §E7 (la guida vera, PRMG), §P6.
- Dossier 16 §4.2 (gli apparati sani, a tratti, spenti).
- `engine/app/avionica.hpp`, `avionica.cpp`; `engine/app/volo_bersagli.cpp` (`fix_navigazione`, `faro_ark`,
  `faro_rsbn`, `rsbn_riceve`, `ark_rilevamento`, `faro_in_guerra`, `scarto_falso`, `lista_bersagli`);
  `engine/app/volo_prova.cpp` (`carica_fari`, `effetti_avionica`, `riparti`, `emette`, `guida_passo`);
  `engine/app/volo_rotta.cpp`; `engine/app/volo_comandi.cpp` (`rientro_base`, `punto_guida`);
  `engine/app/guida_atterraggio.hpp`; `engine/app/regole.hpp`.
- `data/danni/prizrak.toml` `[avionica]`; `data/sensori/fari.toml`, `doppler.toml`, `rsbn.toml`, `radioaltimetro.toml`.
- `engine/README.md`: nodi 9, 11, 29, 30, 31, 32, 33, 60; correzioni 0.72.4 e 0.72.6.
- Volume 1: capitolo 4 (navigazione), capitolo 3, §3.4 (il SAU), §3.6.1 (corrente e apparati), §3.13 (l'atterraggio);
  capitolo 13, esercizi 6 e 7.
