# 25 — Aerofreno, carrello e freni, decollo, liste di controllo, atterraggio e guida su HUD

Ricerca per Prizrak (T-6S), 6/11/2026. Riassunti con parole mie. Confidenze come da README dei dossier: **[A]** alta,
**[M]** media, **[B]** bassa. *n.v.* = letto solo attraverso una sintesi di ricerca, non sul documento. **CALCOLO** e **STIMA** sono
miei e dichiarati. Le **PROPOSTE** per il gioco stanno tutte nella Parte P, separate dai fatti.

Riferimenti: coefficienti, masse, spinte da `data/aerei/prizrak/aereo.toml`; polare, carrello, attriti, effetto suolo da dossier 09
§1.7, §2.4–2.5, §6; baricentro da dossier 09 §5.3 (28,4–33,4% di c̄, cioè x = 12,15–12,41 m); carrello in emergenza da dossier 24 §A5 e
§P5; radio da dossier 23 §5.7; firma da `data/aerei/prizrak/firma.toml` e dossier 01 §7.9.

**Sulla fonte principale.** `[M21]` è il testo integrale dell'*Istruzione ai piloti del MiG-21UM (MiG-21US)*, Voenizdat, trascritto su
un sito di documenti russo. È **l'unico manuale di volo sovietico di un caccia che ho letto per intero**: un biposto da addestramento
degli anni '70 (nel testo le date arrivano al 1973), non un aereo del 1986. Per quel tipo vale **[A]** come testo (salvo refusi di trascrizione); per «i caccia sovietici» in
generale è una **[M]** per analogia, da non scambiare per il Su-27. `[ED-M29]` e `[ED-S27]` sono i manuali DCS: scritti con cura e su
documenti russi, ma manuali di simulatore, quindi **[M]** al massimo. Il manuale del MiG-29 è in unità occidentali: i km/h e i metri
che scrivo sono conversioni mie.

## 0. Cosa ne viene fuori

1. **L'aerofreno dorsale sovietico esiste ed è ben descritto.** Su-27: 2,6 m², 54°, cerniera subito dietro la cabina, «senza momento»,
   fino a 1000 km/h indicati [M]. **Nacque perché i freni sui portelli del carrello del T-10 facevano tremare la coda e non passarono le
   prove** [M]. Per questo non va messo troppo indietro.
2. **Nessun vero aereo stealth ha un pannello così**, per quel che ho trovato: F-117 senza freni né flap, F-22 con le superfici di
   comando [B]. Il pannello del T-6S è una scelta di progetto legittima, e il suo prezzo si calcola: ~+10 dB di fronte, nulla da sotto.
3. **Il pannello si richiude da solo per fisica, non per logica:** l'aria lo spinge chiuso. MiG-29: si richiude sopra 1000 km/h e se manca
   la corrente [M]. La logica vera è poca: angolo d'attacco sull'F-15 [B], carrello su F-16 e MiG-29 [M].
4. **Gamba singola estratta: in volo l'effetto è piccolo.** Cn ≈ 0,0014, derapata 0,8°, 1,3° di timone, un sedicesimo di un motore in
   avaria a 350 km/h (CALCOLO §B4). **Il pericolo vero è a terra**, dove l'ala cade a ~260 km/h, e nel portello: il manuale sovietico prescrive di rientrare tutto
   e, se in emergenza una principale non scende, di **lasciare l'aereo** [A su MiG-21].
5. **I limiti sovietici del carrello che il dossier 24 non aveva trovato ora ci sono**, sul MiG-21US: rientro ≤ 600, estratto ≤ 700 km/h, per
   la resistenza di portelli e flap; 7–8 s; paracadute ≤ 320 km/h; freni solo sotto 330 km/h al suolo senza paracadute [A]. Prova NASA sul
   T-38: i carichi crescono con q e **anche col Mach** [A].
6. **Procedura sovietica di decollo e atterraggio leggibile articolo per articolo**, con le chiamate al direttore del volo (РП),
   e la geometria di 200 m a 4 km e 60 m a 1 km, che torna esattamente con la discesa di 2°40′ (CALCOLO §E2).
7. **Carta di controllo: esiste nei plurimotori e nei biposto da trasporto** (Ан-2: 5 fasi, ~39 voci, la legge il secondo pilota [A]), **non
   l'ho trovata in nessun caccia sovietico**. Nel MiG-21 le verifiche sono dentro il testo della procedura. Il blocco appunti in cabina è
   quindi una forma nostra, con voci vere.
8. **La guida vera è RSBN + PRMG:** localizzatore e sentiero si ricevono senza emettere; la **distanza** richiede invece che l'aereo interroghi
   [M]. Per un aereo che non deve farsi sentire è la scoperta più utile. Su HUD reale: barrette course-glide, indici di aggancio, cerchio di direzione, scala del
   variometro, distanza dalla soglia; il SAU porta fino a **50–60 m** [M].
9. **Il dossier 09 si contraddice un po' con il toml:** i 320 km/h di distacco e i 500 m di corsa esigono CL 0,85, che la tabella raggiunge a
   16° in aria libera, oltre il limite di coda. Col toml vengono 350–380 km/h e 710–1065 m (CALCOLO §C3). Da decidere: flaperoni o numeri nuovi.

---

## A. Aerofreno

### A1. Precedenti

| Aereo | Dove | Area, angolo | Comando e limite | Conf. |
|---|---|---|---|---|
| **Su-27** | Sul dorso, sopra il serbatoio anteriore, cerniera all'ordinata 18 e cilindro all'ordinata 28, dietro la cabina | **2,6 m², 54° in su** (Su-27UB, Su-30, Su-35: 3,0 m²) | Idraulico, **impianto 2** con il freno ruote principale. Uso in avvicinamento e in combattimento **fino a 1000 km/h indicati**. Definito «senza momento». Sotto: carter che proteggono i cavi e i condotti del dorso | [M] `[AW-SU27]` |
| **T-10** (progenitore) | Portelli anteriori dei vani delle principali | 2,05 m² | **Bocciati alle prove per il tremito dello stabilizzatore** a freno aperto; sostituiti col pannello dorsale | [M] `[AW-SU27]` `[ED-S27]` |
| **MiG-29** | Coda, tra i motori: superiore e inferiore, in mezzo il contenitore del paracadute | sup. 0,75 m², 56°; inf. 0,55 m², 60° | Idraulico. Interruttore a molla sulla manetta destra che torna su DENTRO al rilascio; **~3 s** a fondo. **Blow-back sopra 540 kt (1000 km/h).** Inibito col serbatoio ventrale o col carrello fuori; **senza corrente si richiude** | [M] aree `[AW-MIG29]`; [M] logica `[ED-M29]` |
| **Su-24** | Ventrali, sono i portelli anteriori dei vani delle principali, chiusi a carrello fuori | 1,68 m², 62° | Idraulico | [M] `[AW-SU24]` |
| **MiG-21** | Fusoliera | n.d. | Si possono usare **a tutte le velocità e quote**. Alle velocità limite: effetto trascurabile su stabilità e comandi, **leggera cabrata e piccolo prurito, frenata energica**, soprattutto in basso. Pilota: cursore sulla manetta; lampada ЩИТКИ ВЫПУЩЕНЫ; il tecnico controlla a vista la simmetria | [A] `[M21]` sez. I e art. sulle prove a terra |
| **Su-25** | Pianelli a coccodrillo nelle estremità alari | n.d. | Usabili in modo differenziale | [M] `[AW-SU25]` |
| **F-15** | Dorsale, dietro la cabina; lo chiamano «barn door» | area, angolo, tempo: **non trovati** in fonte seria | Si richiude da solo sopra ~15,5° d'incidenza (25,5 unità), nota di sviluppo del modello DCS, non manuale | [B] `[DCS-F15-FAQ]` *n.v.* |
| **F-16** | Due coppie a coda | 60°, 43° con la principale destra bloccata fuori (per non toccare la pista; si può forzare tenendo il comando) | Con carrello in abbassamento se è oltre 43° si richiude a 43° | [M] T.O. citato su forum `[F16N]` *n.v.*; JSBSim: 60° in 1 s [A come file] `[JSB-F16]` |
| **F-4E** | Sotto le ali | n.d. | Out/Stop/In, Out è momentaneo. Idraulico. Accende una spia, **non** il master caution | [M] `[HB-F4]` |

**Stealth:**

| Aereo | Che cosa fa | Conf. |
|---|---|---|
| F-117 | **Nessun freno aerodinamico e nessun flap**; solo paracadute a terra | [B] (forum di ex piloti e siti) `[PPR-117]` `[AFT-117]` *n.v.* |
| F-22 | Nessun pannello: flaperoni giù, alettoni su, stabilizzatori e timoni aperti, con i momenti che si elidono | [B] (forum) `[F16N-F22]` *n.v.* |
| B-2 | Superfici sdoppiate alle estremità. Uno studio del 2021 dice che danneggiano la firma nella direzione opposta | [M] sul fatto; [B] sul numero `[NWPU]` *n.v.* |
| Su-35S | Pannello dorsale tolto, frenata coi timoni | [B] (sito di notizie) `[W1-S35]` *n.v.* |

**Nessuna misura di firma radar di un aerofreno aperto** è pubblica, per quel che ho trovato. Vedi CALCOLO §A6.

### A2. Resistenza: fatti e CALCOLO

- **F-16** (tabelle NASA TP-1538 in JSBSim) [A come file] `[JSB-F16]`: ΔCD per radiante dipende molto dall'incidenza: 0,0096 a α 0°, 0,059 a 5°, 0,124 a 10°, 0,232 a 20°, poi cala. A 60° (1,047 rad): **ΔCD 0,010 a 0°, 0,062 a 5°, 0,13 a 10°, 0,24 a 20°**, su 27,9 m², cioè D/q 0,3–6,8 m². Quello dell'F-16 sta nella scia della fusoliera a bassa incidenza; non si trasferisce a un pannello dorsale, ma insegna che **non è una costante**.
- **X-15** (NASA, freni aperti a 35°): resistenza aggiunta 1,73 volte quella a portanza nulla dell'aereo pulito in subsonico, 1–1,3 volte in supersonico [A] `[TN-X15]`. Cala col Mach.
- **MiG-29:** 1,3 m² totali su 38 m² d'ala.
- **Su-27:** ΔCD pubblicato non trovato.

**CALCOLO per un pannello da 2,6 m² su 62 m²** (lastra con CD 1,0–1,2 riferito alla frontale; [B] come coefficiente, ordine di una lastra su parete, Hoerner non riletto):

| δ | Frontale | D/q | ΔCD |
|---|---|---|---|
| 50° | 1,99 m² | 2,0–2,4 m² | **0,032–0,039** |
| 54° | 2,10 m² | 2,1–2,5 m² | 0,034–0,041 |

Vale quasi **il doppio del CD0 (0,021)**. Dossier 09 aveva ΔCD_aerofreno senza valore.

**Che cosa fa** (CALCOLO, polare del toml, ΔCD 0,036, minimo a 6,7 kN, al suolo):

| Massa, V | Decel. senza | Con freno | Tempo 900 → 500 km/h, 100 m: senza / con / con carrello |
|---|---|---|---|
| 18 t, 900 km/h | 0,25 g | 0,74 g | 83 / 28 / 20 s (5,2 km col freno) |
| 21,65 t, 900 km/h | 0,21 g | 0,62 g | **93 / 33 / 24 s (6,1 km col freno, 17,2 senza)** |
| 21,65 t, 600 km/h | 0,10 g | 0,28 g | — |
| 21,65 t, 450 km/h | 0,07 g | 0,17 g | — |

Il T-6S è pulito: senza freno impiega un minuto e mezzo. La dimensione è giusta per aereo e gioco.

### A3. Momento di beccheggio e buffet

**Fatti:** Su-27 «senza momento» [M]; MiG-21 leggera cabrata e prurito [A]; T-10 tremito dello stabilizzatore [M]; F-16 CmDsb +0,03/rad a α 5–10° con freni a coda [A come file], cioè ~+0,03 a 60°.

**CALCOLO, perché sul dorso è quasi senza momento.** Il pannello spinto all'indietro sopra il baricentro dà cabrata; spinto in giù davanti al baricentro dà picchiata. Con piano a 1,2 m sopra il baricentro, corda 1,9 m, Cn 1,2, δ 50°, baricentro al 30%:

| Cerniera x (cabina a 4,2 m, baricentro 12,2 m) | ΔCm cabrante | δe per equilibrare | A q 47 kPa senza equilibrio |
|---|---|---|---|
| 10,0 m | +0,0043 | 0,4° | 63 kN·m, 0,18 rad/s² |
| **10,5 m** | **+0,0075** | **0,7°** | 110 kN·m, 0,31 rad/s² |
| 12,0 m | +0,017 | 1,6° | 250 kN·m |
| 13,0 m | +0,023 | 2,2° | 345 kN·m, 1,0 rad/s² |
| 14,0 m | +0,030 | 2,8° | 440 kN·m (come l'F-16 con freni a coda: controllo buono) |

Il baricentro fra 28,4 e 33,4% sposta meno di 0,001. **Conseguenza:** «dietro la cabina, verso la coda» va inteso come nel Su-27: subito dietro, davanti al baricentro. Più indietro il fly-by-wire regge il momento, ma la scia finisce sugli stabilizzatori e sulle derive: è il difetto del T-10, non quantificabile senza galleria.

**Incidenza:** alla cerniera dorsale la zona è in scia della fusoliera a α alto (STIMA dalla geometria e dal limite dell'F-15).

### A4. Limite di velocità, attuatore, come si richiude

**L'aria chiude il pannello.** La forza sulla faccia esterna tende a chiuderlo: per aprirlo l'attuatore lavora, per chiuderlo no.

CALCOLO con Cn 1,2, 2,6 m², corda 1,9 m; il braccio di 0,35 m è STIMA, a 27,5 MPa come Su-27 [M]:

| V indicata | q | Forza normale | Resistenza | Momento cerniera | Forza attuatore | Pistone |
|---|---|---|---|---|---|---|
| 600 km/h | 17,0 kPa | 53 kN | 41 kN | 50 kN·m | 144 kN | Ø 82 mm |
| 800 | 30,2 | 94 | 72 | 90 | 256 | Ø 109 |
| **1000** | **47,3** | **147** | **113** | **140** | **400** | **Ø 136** |
| 1250 (limite T-6S) | 73,8 | 230 | 176 | 219 | 625 | Ø 170 |

Oltre la portata del cilindro non serve logica: una valvola di sovrappressione scarica e il pannello cede. È il blow-back del MiG-29 [M], stessa soglia del Su-27 [M]: **1000 km/h è un dato sovietico comune e consigliabile**.

**Logiche reali trovate per la chiusura da sola:**

| Che cosa | Dove | Conf. |
|---|---|---|
| Sovrappressione per q alta | MiG-29 a 1000 km/h | [M] |
| Manca corrente: si richiude | MiG-29 | [M] |
| Incidenza oltre soglia | F-15 ~15,5° | [B] |
| Carrello fuori: chiuso o limitato | MiG-29 chiuso; F-16 43° per toccare terra | [M] |
| Serbatoio ventrale montato: inibito | MiG-29 | [M] |
| Idraulica persa: resta dov'è | Un utente del forum DCS, sul modello F-15. Contraddice il MiG-29 solo in apparenza: valvola chiusa, olio intrappolato | [B] `[DCS-F15-HYD]` *n.v.* |

**Sul Su-27 con carrello fuori:** il pannello si usa: il manuale ED dice che con carrello fuori l'ugello si chiude e la spinta sul sentiero è più alta, per cui per togliere velocità serve il pannello [M] `[ED-S27]`. Il dorso non tocca terra. **L'inibizione del MiG-29 e il limite dell'F-16 non si applicano** a un pannello dorsale.

### A5. Idraulica

**Su-27** `[AW-SU27]` [M], ripartizione da copiare:
- **Impianto 1:** carrello e portelli, rampa della presa sinistra, griglie delle prese, sterzo del ruotino, **freno di avvio e d'emergenza**, radar, limitatori di rollio e pedali.
- **Impianto 2:** **freno ruote normale, aerofreno**, rampa della presa destra.
- Entrambi, in parallelo: comandi di volo.

Perso l'impianto 2 si perdono aerofreno e freno normale; resta quello d'emergenza. Dossier 09 §8.3 già scrive «due impianti».

### A6. Firma radar a pannello aperto (CALCOLO, nessuna misura)

Lastra quadrata di lato L, a θ dalla normale: picco normale σ = 4πA²/λ²; fuori dal picco, inviluppo σ ≈ (L²/π)·cot²θ, **indipendente dalla frequenza** (L = 1,6 m). A δ 50° la normale punta in avanti e in alto, a 40° d'elevazione.

| Da dove | θ dalla normale | Lastra nuda | RAM −10 dB | Nota |
|---|---|---|---|---|
| Picco normale, X | 0° | 94 000 m² (50 dBsm), ±0,5° | 9400 | solo da 40° sopra il muso: caccia sopra, satellite. S 8500 m² ±1,8°; L 1600 m² ±4°; VHF risonanza |
| Sopra-davanti | 20° | 6,2 m² | 0,6 | |
| **Di fronte, a livello (radar a terra lontano, E-3)** | **40°** | **1,2 m²** | **0,12** | frontale pulito in X: 0,02–0,05 m² (dossier 01 §7.9) |
| Di lato | 70° e oltre | 0,1 | 0,01 | laterale pulito 0,3–1: quasi nulla |
| Da dietro a livello | 40° sulla faccia interna | 1,2 | senza RAM: centine e vano | posteriore pulito 0,2–0,5 |
| Da sotto | coperta | 0 | 0 | la fusoliera scherma |

Più il vano aperto, cerniera e bordi: non calcolabili (STIMA +50–100% in potenza). **Di fronte, in X/S/C: da 0,03 a ~0,2–0,5 m², ×6–15, +8–12 dB.** Rispetto al carrello (×55, +17,4 dB, dal basso) è meno grave, e **da sotto non c'è**: un radar vicino a terra non lo nota, un radar lontano sì. Da −10° a +10° di elevazione rientra la gran parte delle minacce. A δ 90° farebbe un diedro retto col dorso, riflettore di ritorno: è una ragione per fermarsi sotto i 60° (mia, nessuna fonte).

---

## B. Carrello e freni

### B1. Tempi e limiti

| Aereo | Rientro | Estrazione | Limiti | Conf. |
|---|---|---|---|---|
| **MiG-21UM/US** | **7–8 s fino a 550 km/h**; più veloce il tempo cresce e **può non chiudersi**: lascia il comando su, rallenta a 550, si chiude | n.d. | **Rientro ≤ 600 km/h; estrazione e volo estratto ≤ 700** (ragione dichiarata: possibilità di rientro, resistenza di flap e portelli). Distacco: velocità al suolo ≤ 360 km/h (battistrada) | [A] `[M21]` art. 49, tab. 2 |
| MiG-29 | Parte da 10–15 m d'altezza | | Se non si chiude: 80% giri, 220 kt (407 km/h), si controlla. Estrazione sottovento a 200–220 kt (370–407) | [M] `[ED-M29]` |
| Su-27 | | | La voce di bordo del gioco DCS rimprovera sopra **470 km/h** col carrello fuori. Non è un limite documentato. Con il carrello in rientro sopra 600 km/h una molla blocca i pedali a metà corsa, per i carichi sulle derive | [B] / [M] `[ED-S27]` |
| An-26 | | | Estrazione e rientro ≤ 510 km/h | [A] `[AN26]` |
| F-15 | | | Voce sopra 250 kt (463 km/h) | [B] `[ED-F15]` |
| T-38 | | | 240 KIAS (444 km/h); provato a 280 KCAS (519 km/h) con alette | [A] `[TM58226]` |
| F-4E | | | Lampada WHEELS sotto 230 kt se il carrello è su | [M] `[HB-F4]` |
| JSBSim F-16, F-15 | 5 s | 5 s | Modello | [A come file] |

Dossier 17: rientro 5–8, estrazione 6–10 s, coerente. Dossier 24 §A5 «non trovate» è ora superato per il MiG-21.

### B2. La prova del T-38: che cosa si rompe

`[TM58226]` [A], prova strumentata:

- La gamba, liberata, cade sotto peso e aria: **picco di pressione nell'attuatore mentre scende**, limitato da strozzatori idraulici. Il limite è la pressione: 24,1 MPa (3500 psi).
- A 1524 m: 12,0 MPa a 220 kt, 14,1 a 240, 16,4 a 260. **p ∝ KCAS²** (CALCOLO: 0,0355 psi/kt²). Limite a ~314 kt, cioè **1,31 volte quello d'esercizio** (CALCOLO).
- A 12 192 m, a parità di KCAS, **molto di più**: 18,7 MPa a 240 kt e M 0,79; 24,5 a 257 kt e M 0,84, **oltre il limite**. Fattore 1,33 a M 0,79; 1,46 a M 0,86 (CALCOLO, forma ≈ 1 + 1,05·(M − 0,45)). **Un limite sicuro in basso non lo è in alto** (conclusione del rapporto).
- Alette sui portelli: fino a quasi −30% del picco.
- **Le altre parti hanno ampi margini: i carichi di estrazione sono piccoli rispetto a quelli d'atterraggio.** Quindi, oltre il limite, **si rompono portelli e impianto, non la gamba** [A su T-38], coerente col MiG-21.

### B3. Resistenza e momento

- Dossier 09 §2.5: F-16 ΔCD 0,027 su 27,9 m², D/q 0,75 m² [A]; Prizrak D/q 1,2–1,5 m², ΔCD 0,02–0,025 [B].
- **Momento** (CALCOLO): 1,35 m² a 2 m sotto il baricentro, ΔCm = −0,0086 picchiante, 0,8° di stabilizzatore. Nessun dato reale; nel modello F-16 di JSBSim non c'è. Il MiG-21 non cita momenti per il carrello.

### B4. Gamba estratta singola: il conto

**Non ho trovato una sola misura di volo** per un caccia. CALCOLO con il toml: S 62, b 14, cn_beta 0,10, cn_dr 0,06, cl_beta −0,10 (α 10°), cl_da 0,11, Izz 429 000; gamba a y = 2,2 m (STIMA, come metà carreggiata Su-27).

| Caso | D/q | Cn | Derapata di equilibrio | Timone | Alettoni |
|---|---|---|---|---|---|
| Una principale | 0,55 m² | **0,0014** | **0,8°** | **1,3°** | 0,7° |
| Principale col portello aperto | 1,0 | 0,0025 | 1,45° | 2,4° | 1,3° |
| Portello piantato di traverso (1,5 m², CD 1,2) | 1,8 | 0,0046 | 2,6° | 4,4° | 2,4° |

| V | Una principale: resistenza, momento | Acc. d'imbardata iniziale | Portello di traverso |
|---|---|---|---|
| 350 km/h | 3,2 kN, 7 kN·m | 0,9 °/s² | 23 kN·m, 3,1 °/s² |
| 500 | 6,5, 14 | 1,9 | 47, 6,3 |
| 700 | 12,7, 28 | 3,7 | 92, 12 |
| 900 | 21, 46 | 6,2 | 152, 20 |

**Lettura:**
1. **I coefficienti non dipendono dalla velocità:** la derapata resta 0,8° a qualsiasi velocità, e la forza cresce con q solo in valore assoluto.
2. **È poca cosa.** Un motore fuori a massimale: 112 kN·m, Cn 0,022 a 350 km/h, **16 volte la gamba**; 0,011 a 500.
3. **Effetto sulla stabilità direzionale (CALCOLO):** il portello anteriore aperto, 0,6 m², davanti al baricentro di 7,4 m, ΔCnβ ≈ −0,006, ovvero il 6% di cn_beta a bassa incidenza. A 20° (cn_beta 0,05) diventa 12%. Le principali, dietro il baricentro, compensano. Piccolo.
4. **Rollio da massa:** 475 kg spostati di 0,9 m, Cl 0,0008 a 350 km/h, 0,4° di alettone.
5. **In volo il rischio è l'evento, non lo stato:** una gamba o un portello che si strappa dà un gradino fino a 20 °/s² a 900 km/h. Lo smorzatore lo riprende, ma si sente.
6. **Il portello strappato può colpire** (STIMA, non documentato).

**Il pericolo vero è toccare terra (CALCOLO).** Una sola principale: il peso che rimane fra portanza e peso, sul braccio di 2,2 m, contro l'alettone pieno: 20 t, CL 0,7 tenuto: **l'ala cade a ~258 km/h**, 3–5 s dopo il contatto; muso basso (CL 0,3): 333 km/h, cioè subito. 16 t: 231 e 297. Poi l'estremità tocca e l'aereo imbarda: dossier 24 §A5 (Kunsan, F-16).

**Che cosa prescrive il manuale sovietico** [A su MiG-21] `[M21]` art. 325–328:

| Caso | Prescrizione |
|---|---|
| Lampade dubbie, pressione c'è | Prova lampade. Se una è spenta: **passaggio basso sopra il posto di partenza** perché il РП guardi; se confermato atterra |
| Lampade sane, gamba no | Comando su e subito giù, 2–3 volte, **con g alterni** |
| Tre gambe non escono dai ganci | Estrazione d'emergenza |
| **Emergenza:** | **Sotto 500 km/h**; leva su e al neutro; apertura meccanica del gancio anteriore (spia e indicatore meccanico); apri rubinetto d'emergenza |
| Tutte e tre ferme dopo tutto questo | **Lasciare l'aereo** |
| Principali non scese, anteriore sì | Terreno non preparato, sul ruotino, con **aerofreni fuori** e serbatoio vuoto |
| **In emergenza una sola principale non scende** | **Lasciare l'aereo** |
| Una principale non esce, normalmente | 2–3 tentativi con g alterni; poi **tutto dentro**; **niente emergenza**; carichi via; terreno non preparato, sul ruotino + aerofreni + serbatoio vuoto; carburante minimo; motore spento prima del contatto, paracadute e batteria dopo |
| Anteriore non esce | Principali dentro, apertura meccanica; rubinetto d'emergenza; poi **700 km/h e g**; poi lasciare l'aereo |

Concorda con la regola «se ce n'è una, rientrare tutte» del dossier 24 §A5. **Scuotere con g** è prescritto dal manuale sovietico [A]: il dubbio del dossier 24 §P5 (F-100 sconsiglia) si scioglie a favore di farlo, sul lato sovietico. Non ho trovato un Su-27 equivalente.

### B5. Oltre il limite

- Rientro veloce: tempo che cresce, non si chiude, finisce rallentando [A MiG-21]; il comando resta su.
- Estrazione veloce: picco di pressione ∝ q e crescente col Mach, portelli prima di tutto [A T-38, MiG-21].
- Volo estratto oltre il limite: flap e portelli [A]. Non ho trovato dati di distruzione.
- Danni reali: dopo un atterraggio oltre 6800 kg, MiG-21: ispezione del carrello e prova di rientro; tali atterraggi non oltre il 3% del totale [A].

### B6. Estrazione d'emergenza

Dossier 24 §A5 più nuovi: **MiG-21:** ≤ 500 km/h e si comanda con rubinetto [A]. **MiG-29:** rientro normale impossibile finché non si è a terra [M] `[ED-M29]`. **F-4E:** due bombole, una sola estensione [M] `[HB-F4]`. MiG-23: bombole dentro le gambe, 120–130 kgf/cm² [B]. **Dossier 24 §P5 metteva 300–420 km/h da F-100:** il MiG-21 dice sotto 500: l'estremo alto può salire.

### B7. Freni

| Fatto | Conf. |
|---|---|
| **MiG-21:** una **sola leva** e **i pedali fanno il differenziale**: a leva tirata, pedale a fondo, la pressione nel freno dell'altra ruota **va a zero** (prova prima del volo). 9–10 kgf/cm² a fondo | [A] `[M21]` art. 15 |
| MiG-21: **velocità al suolo d'inizio frenata senza paracadute ≤ 330 km/h**, «per l'energia assorbibile» delle ruote KT-92A | [A] tab. 2 |
| MiG-21: **automa di sblocco ruote** (antiskid) escludibile; si esclude se una gomma è rotta o una ruota si blocca | [A] art. 324, 329 |
| MiG-21: dopo l'estrazione, **controllare che non ci sia pressione nei freni**, se c'è toglierla | [A] art. 54 |
| MiG-21: freno del ruotino separato da inserire sulla pista prima del decollo e togliere a fine corsa | [A] art. 42, 65 |
| MiG-29: freni pneumatici a dischi su tutte le ruote, anteriori escludibili; emergenza solo principali; **antiskid elettromeccanico solo con freno normale**; freno automatico al rientro; 8 kgf/cm² a leva, 11 con freno di avvio | [M] `[AW-MIG29]` `[ED-M29]` |
| MiG-23ML: dischi pneumatici; **tappi fusibili** e **testimoni di calore** nelle ruote | [M] `[AW-MIG23]` |
| Su-27: principali frenate, **ruotino senza freno** | [M] |
| Su-24: pneumatico; emergenza dall'impianto pneumatico d'emergenza | [M] |
| Tappi fusibili: 175–200 °C al cerchio; il calore arriva **dopo minuti** dai dischi | [B] sintesi; [M] principio `[CORE]` *n.v.* |
| MiG-29 con vento: freni solo sotto 115 kt (213 km/h) | [M] |
| F-4E: antiskid sopra 30 kt; freni disabilitati fino a 3 s dopo il contatto o 50 kt di ruote; 10 frenate d'emergenza da accumulatore | [M] `[HB-F4]` |
| Una frenata forte abbassa il muso | [M] `[ED-M29]` |

**CALCOLO energia, T-6S:** a 20 t, 300 km/h, μ 0,4: 66 MJ ai freni senza paracadute, **33 MJ per ruota**; col paracadute 33 MJ, **16 per ruota**. A 26 t, 345 km/h: 112 MJ, 56 per ruota. MiG-21 al suo limite: 6,5 t, 330 km/h, 27 MJ, ≤ 14 MJ per ruota (da 800 × 200). Il MiG-21 e il Su-24 stanno nella stessa logica: **il paracadute c'è per i freni** (Su-24: a ogni atterraggio [M]).

**Differenziale contro timone (CALCOLO, 20 t):** un freno a μ 0,3 sul braccio di 2,2 m, ~60 kN·m; timone a 30°: 13 kN·m a 100 km/h, 52 a 200, 81 a 250. **Sotto ~215 km/h il freno comanda più del timone.**

### B8. Sterzo

- **MiG-29:** ±8° in decollo e atterraggio, **±31° in rullaggio** col pulsante; smorzatore di shimmy [M] `[AW-MIG29]`.
- **Su-24:** comando da cabina; a ruote staccate torna al centro da solo [M].
- **Su-27:** dall'impianto 1 [M].
- **MiG-21:** nessuno: **solo freni**; all'inizio della corsa la direzione si tiene coi freni, poi col timone [A] art. 46.
- **F-4E:** ±70°, staccare a 70 kt [M]. **JSBSim F-16:** 80° a 10 ft/s, 15° a 50 ft/s, 2° a 150 ft/s [A come file].

### B9. Paracadute

| Aereo | Dati | Limite | Conf. |
|---|---|---|---|
| MiG-21 | sgancio **dopo** esser usciti di pista | **≤ 320 km/h**, per la resistenza dell'attacco | [A] |
| MiG-23ML | PT-10370-65 | **≤ 320; oltre si strappa** | [M] `[AW-MIG23]` |
| MiG-29 | 17 m² | **si stacca sopra 175 kt (324 km/h)**. Obbligatorio: atterraggio subito dopo il decollo, pista bagnata, pista corta, senza becchi, decollo interrotto dopo lo stacco del ruotino, carico della cloche in pesante | [M] `[AW-MIG29]` `[ED-M29]` |
| Su-24 | PTK-6: 2 × 25 m² crociformi; a ogni atterraggio; alla base della deriva: la trazione passa vicino al baricentro a 14° | | [M] `[AW-SU24]` |
| Su-27 | | 300 km/h | [M], dossier 24 |
| F-4E | | 200 kt | [M] |
| F-117 | Obbligatorio; freni poco usati perché il paracadute basta | | [B] `[PPR-117]` *n.v.* |

**Con vento:** strappo laterale verso il vento, si corregge con freni e alettoni [A MiG-21 art. 72]; se sbanda troppo si sgancia [M MiG-29]. In volo: MiG-21 fino a 1 m dal suolo solo con SPS, autopilota e vento ≤ 10 m/s; rischio di «forte discesa» [A].

**CALCOLO forze:** 35 m² di D/q: 66 kN a 200 km/h, 149 a 300, 169 a 320, 203 a 350: lo strappo è fra 320 e 350.

---

## C. Decollo visto dal pilota

### C1. Sequenza MiG-21 [A su quel tipo] `[M21]` art. 4, 23–50

Il testo è una scaletta con le chiamate. Riassumo:

1. **A terra.** Il tecnico riferisce: pronto, carburante, ossigeno, armi, lavori fatti. Giro esterno: tappi e fodere via, morsa del timone via, presa libera, gomme, trafilamenti, carichi come da missione, tacchi.
2. **Prima dell'avvio.** Spine del tettuccio e del sedile tolte; manetta libera; **chiede al РП il permesso di avvio**. Ottenuto: «al tecnico: К запуску»; poi «От двигателя», risposta «Есть от двигателя».
3. **Avvio.** Pulsante di avvio a terra; temperatura massima; se sale, si interrompe. Giri a minimo. Via il generatore di terra, a gesto.
4. **Prove:** generatore, idraulica, aerofreni fuori e dentro con la spia, flap, trim, il tecnico guarda.
5. **Prima di muoversi.** Leva d'emergenza freni chiusa; flap decollo; **tettuccio chiuso e sigillato** con la spia; ossigeno; freni, **tacchi via con segnale al tecnico**; riferire tettuccio chiuso, **chiedere rullaggio al РП**; poi il tecnico alza il braccio; poi via.
6. **Rullaggio.** ≤ 30 km/h; prima di virare ≤ 15, ≤ 5 con carichi. Verifica ARK e bussola. Alla pista: **chiede di entrare**.
7. **Sulla pista.** Rulla 20–30 m per centrare il ruotino; **freni a fondo**; freno del ruotino, bretelle bloccate, sblocco leva carrello; strumenti d'accordo con la pista; **chiede il decollo**.
8. **Decollo.** Al «Взлет разрешен»: cronometro. Manetta a massimo **sui freni**; a giri pieni lascia i freni; con postbruciatore: acceso e confermato dalla spinta e dalla temperatura, poi rilascio.
9. **Corsa.** Freni e poi timone. A 100–150 km/h cloche indietro per ¾; **a 180–200 il ruotino si stacca da solo**; assetto; distacco a **330 km/h, 12° d'incidenza**.
10. **In aria.** Stesso assetto. **A 10–15 m: carrello su.** Lampade, pressione a 210; leva al neutro. **A 100–200 m flap su.** Postbruciatore spento non prima di 600 km/h.

**Interruzioni:** ugello che non si muove o postbruciatore che non si accende: non si parte, o si interrompe con tutti i mezzi [A]. Gomma rotta nella prima metà: interrompere, motore spento, paracadute; prima dello stacco: continuare, **frenare le ruote, carrello fuori** (salvo missione), bruciare carburante [A] art. 323–324.

### C2. MiG-29 e NATO

**MiG-29** `[ED-M29]` [M]: flap decollo; freno di avvio; manetta a massimo sui freni, il muso si abbassa; giri ±4%, EGT; rilascio; stacco ruotino a 125–135 kt (232–250 km/h); assetto 8–10°, 10° massimo; distacco a 140–150 kt (259–278); **carrello a 10–15 m**, flap a ~100 m; a 270 kt (500 km/h) 83–85%. Le prese si aprono a ~200 km/h con un calo di muso: rotazione dopo. Tirare di colpo fa toccare gli ugelli. **Decollo con o senza postbruciatore:** deciso da massa, temperatura, pista, velocità massima di interruzione e minima per continuare. Motore in avaria col postbruciatore: più difficile.

**F-15C** `[ED-F15]` [B]: 12° d'assetto dopo lo stacco; più di metà cloche sconsigliato. **Su-27:** ruotino a 180–190 km/h, distacco a 280–300 [B] `[LOCK]`, scuola di simulatore; 450 m di corsa [M].

### C3. Prizrak: distanze per massa (CALCOLO, passo 1/60 s)

Ipotesi: lapse del toml, μ rotolamento 0,03, ΔCD carrello 0,022, stacco a 0,86·V di distacco, 3 °/s, 12° d'incidenza, effetto suolo ×1,12 (dossier 09 §1.7), ISA, pista piana, nessun vento, CL(12°) = 0,67 dalla tabella:

| Massa | V rotazione | Distacco, secco | Corsa, secco | Distacco, PB | Corsa, PB |
|---|---|---|---|---|---|
| 18 000 | 244 | 316 | 576 m, 13 s | 350 | 406 m, 8 s |
| 21 650 | 267 | 332 | 777, 16 | 364 | 533, 10 |
| 24 000 | 281 | 342 | 922, 19 | 372 | 623, 12 |
| **26 100** | **293** | **350** | **1065, 21** | **380** | **709, 13** |
| 28 000 | 304 | 358 | 1201, 23 | 387 | 793, 14 |
| 30 000 | 315 | 366 | 1360, 26 | 394 | 886, 16 |
| 32 000 | 325 | 378 | 1569, 29 | 401 | 985, 17 |

**Confronto con dossier 09 §7.1** (26,1 t: 320 km/h; 500 m PB; 880 m secco; 32 t: 750 m). Il mio stesso codice a CL 0,85 dà 321 km/h, 499 m, 882 m, 765 m: **dossier 09 è giusto per CL 0,85**. Ma la tabella del toml fa CL 0,85 a **15,9°**, oltre i 12–13° del limite di coda che il dossier stesso cita (§2.4), e non ci sono flap nel toml. Differenza: +30–60 km/h, +20–40% di corsa. La prova automatica non lo vede perché non prova il decollo.

**Decollo interrotto** (CALCOLO, μ 0,3, 2 s di reazione, paracadute sotto 320): distanza totale per velocità di interruzione:

| Massa, spinta | 200 km/h | 250 | 300 | 320 | 340 |
|---|---|---|---|---|---|
| 21,65 t secco | 877 m | 1215 | 1585 | 1750 | 2021 |
| 26,1 t secco | 938 | 1324 | 1755 | 1944 | 2224 |
| 26,1 t PB | 846 | 1147 | 1470 | 1642 | 1899 |
| 32 t PB | 888 | 1231 | 1602 | 1774 | 2044 |

Su una pista da 2000 m (dossier 01), a 26 t secco: si può interrompere fino a ~325 km/h.

### C4. Chiamate con la torre

**Non ho trovato un regolamento radio sovietico.** Dossier 23 §5.7 dà un modello [B]. Il manuale conferma **i punti di chiamata e chi parla** [A], non le parole:

| Punto (art. MiG-21) | Pilota al РП | Che cosa conferma |
|---|---|---|
| 24 | chiede avvio | |
| 39 | tettuccio chiuso, chiede rullaggio | |
| 41 | alla pista, chiede di entrare | |
| 42 | sulla pista, strumenti a posto: chiede decollo | |
| 43 | | **«Взлет разрешен»**: forma del testo. Dossier 23 ha «Взлёт разрешаю»: entrambe possibili, nessuna da regolamento radio |
| 55 | **Prima della terza virata: carrello fuori, chiede atterraggio** | Dossier 23: «Шасси выпущены, к посадке готов» |
| 215 | Sul punto: chiede condizioni: pista in uso, livello di transizione, pressione alla pista | **Il РП dà QFE** [A] |
| 220 | Contatta КП (РСП), dà la quota, riceve rotta e discesa | |
| 223 | Traverso del ДПРС | |
| 325 | Riferisce il guasto, passa basso | Il РП guarda |

**Parla anche col tecnico**, a voce e a gesti: tacchi, generatore. **Di notte a luci:** mette la lampeggiante per i tacchi, accende il faro di rullaggio per dire che parte [A] art. 228.

Termini NVA del §5.4 del dossier 23 restano preferibili per la RDT. **Silenzio radio** in avvicinamento [A] `[FM1]` (dossier 23): significa punti di chiamata brevi o nulli, non altre parole.

### C5. Una base sovietica di notte

**Fatti da `[M21]` art. 225–238** [A su MiG-21]:

- **In cabina:** luce rossa, luminosità al minimo; luce bianca a parte. Si provano fari e luci di posizione col tecnico.
- **Rullaggio:** faro di rullaggio; luce d'atterraggio al massimo **5 min** per surriscaldamento.
- **Sulla pista: fari spenti.** Direzione sui fanali della pista; a notte buia l'assetto solo da quelli (**10°**). Se oltre la pista non ci sono fanali (mare, lago): subito strumenti.
- **Pista stretta o terra:** il decollo si fa col faro di rullaggio acceso, perché i fanali laterali non bastano; al distacco i fanali spariscono [A].
- **Atterraggio su pista illuminata da proiettori:** punto di richiamata 150–200 m dalla soglia, **illuminato da un proiettore a terra**; faro dopo la quarta virata, o **dopo il ДПРС se si è sullo strumentale**. +10 km/h.
- **Atterraggio senza proiettori, con i fari di bordo:** «più complicato»; il punto di mira sono **i fanali di soglia**; faro ≥ 100 m dopo la quarta; da 20–30 m lo sguardo a terra; richiamata a 10–12 m; +10 km/h.
- **Terza virata di notte:** un po' più tardi, a КУР 260°/100°, non al traverso.
- **In nube di notte:** riflessi delle luci di posizione; postbruciatore: bagliore azzurro.

**Sul resto, cosa non ho trovato:** lampade esatte (Луч, ОМИ, ночной старт: solo fonti civili moderne), regole sovietiche d'oscuramento di base, numero di fanali, «base segreta sovietica». Mi fermo.

**Precedente più vicino, americano:** F-117 a Tonopah, **solo di notte** fino al novembre 1988 [A] `[AFA-TON]`; decolli «lights out, comm out», rullaggio fra i ricoveri con le torce [M] `[EVG]` `[JAL]` *n.v.* Le fonti lette non danno orari rispetto ad alba e tramonto.

---

## D. Liste di controllo

### D1. Esisteva la carta? Sì, altrove

| Che cosa | Conf. |
|---|---|
| **Ан-2: «Карта контрольной проверки самолета»**, appendice 2 del manuale. **5 fasi, ~39 voci:** prima dell'avvio 14, prima del rullaggio 11, sulla pista 7, preparazione all'atterraggio 6, in finale 1. La legge il **secondo pilota** dopo che le operazioni sono fatte; ogni voce ha la **risposta prescritta** (es. «Отшвартован»); colonne dicono chi risponde e in che ordine; ridotta per i voli di circuito | [A] `[AN2]` |
| Tu-154: carta sul parcheggio, «предварительный старт» e «исполнительный». Forum: troppo carica di voci secondarie | [M] `[FA-154]` *n.v.* |
| **Caccia monoposto sovietico:** nel testo intero del MiG-21 **nessuna carta**: le verifiche sono inserite nella procedura. Non significa che nei reparti non ci fosse altro | [A] per quel testo; [M] per i caccia |
| Oggi, Russia: sulla gamba sinistra, carta e liste di controllo; Indiani su MiG-29: «bigliettini» d'emergenza sulla gamba | [B] `[TI-KNEE]` *n.v.* |

**Quindi** una «carta» non è falsa per l'URSS, ma **il blocco in cabina di un monoposto è nostro**.

### D2. Voci reali: MiG-21 (art. 1–37 preparazione, 38–139 volo, dal 251 almeno 80 di emergenze; letti in parte)

| Fase | Voci vere (articolo) |
|---|---|
| Rapporto del tecnico (4) | Pronto, carburante, ossigeno, alcool, munizioni, lavori |
| Giro esterno (5) | ~9: tappi e fodere, morsa timone, cono della presa, oggetti nella presa, gomme, struttura, trafilamenti, carichi, tacchi |
| In cabina prima dell'avvio (6–22) | Bretelle, sedile, leve, interruttori nella loro posizione, carburante, ossigeno, freni a 9–10 kgf/cm² con la prova differenziale |
| Avvio (23–26) | Spine, manetta, permesso, «К запуску», «От двигателя» |
| Dopo l'avvio (27+) | Generatore, pompe, idraulica, aerofreni, flap, trim, strumenti |
| Prima del rullaggio (38–39) | Freno d'emergenza chiuso; freno ruotino staccato; flap; tettuccio chiuso e sigillato; ossigeno; tacchi; permesso |
| Sulla pista (42) | Ruotino al centro; freni; freno ruotino; bretelle; leva sbloccata; strumenti contro la realtà; riscaldamento del Pitot se serve; permesso |
| Dopo il decollo (49–51) | Carrello; lampade e 210; leva neutro; flap; postbruciatore; ARU |
| Prima dell'atterraggio (53–56) | **Dopo la seconda virata: pressioni idrauliche e aria (90 e 110 almeno), automa di sblocco e freno ruotino; carrello; lampade; pressione nei freni a zero**; bretelle; prima della terza, riferisci; flap; **se esce la scritta ESTRAI CARRELLO dopo i flap: riattaccare** |
| Dopo l'atterraggio (63–65) | Paracadute via fuori pista; freno ruotino via; flap su; leva al neutro al parcheggio |

**MiG-29:** 25 punti di preparazione più 9 di avvio [M] `[ED-M29]`: test lampade, radar altimetro a **60 m** come quota di allarme, pressione idraulica, carburante, freni a 8 e 11, ossigeno; poi **autotest del SAU: non muovere la cloche o fallisce**.

**NATO, F-4E** `[HB-F4]` [M]: prima del decollo **13** voci, dopo il decollo **5**, discesa/prima dell'atterraggio **9**, dopo l'atterraggio **24** (gran parte interruttori da spegnere). Forma scritta «voce: stato».

**Emergenze (MiG-21, sezione VII):** per ogni guasto **«Признаки» e «Действия»**: segni, poi azioni in ordine. Il modello giusto.

**Sul numero:** nei manuali decine di controlli per fase; le carte vere stanno su **6–14 voci per fase**, e in fase critica sono pochissime (1 in finale sull'Ан-2, 5 dopo il decollo sull'F-4E).

### D3. Quando si salta: casi veri

| Caso | Voce | Esito | Conf. |
|---|---|---|---|
| **Boeing 299, 30/10/1935** | blocco delle superfici non tolto | stallo dopo il decollo; 2 morti; da qui nasce la lista scritta | [A] sul blocco; [M] sull'origine `[WP-B17]` |
| **Northwest 255, 16/8/1987** | lista di rullaggio non usata; flap e becchi non estratti; avviso elettrico senza corrente | 156 morti | [A] `[WP-NW255]` |
| **Delta 1141, 1988** | Flap e becchi; avviso non ha suonato | 14 morti (numero a memoria, non riletto) | [A] sull'NTSB `[ALU]` *n.v.* |
| **Aeroperú 603, 2/10/1996** | nastro sulle prese statiche; giro esterno non l'ha visto | 70 morti; notte, mare, dati falsi | [A] `[WP-AP603]` |
| **Tu-154B-1, Pulkovo, 23/5/1991** | non letto il foglio d'avvertenze sul sentiero spento; chiamata «valutazione» saltata; preparazione incompleta | 4,5 g, fusoliera spezzata, 13 morti | [M] `[WP-TU154]` |
| **MiG-29, Zernograd, 2004** | **Carrello fuori a 7–10 s dalla pista, il РП ordina «faro», il generale, abituato al Su-27, alza la leva sbagliata** | Pancia di notte, eiezione a zero. **Il pericolo non era la lista, ma il momento** | [M] `[RG-2004]` `[KOM-2004]`; versione iniziale del comandante: «dimenticato» |
| MiG-21, manuale | Dopo i flap, «ESTRAI CARRELLO» sul pannello | Riattaccare | [A] |

**Lezione per il gioco (mia):** i casi uccidono perché la conseguenza **è fisica e arriva più tardi**, spesso con l'avviso che non funziona. Nessuno viene punito dal sistema.

---

## E. Atterraggio

### E1. Il rientro

**Sovietico, MiG-21 con strumenti** [A] `[M21]` art. 216–220, in forma di finestra:

| Tratta | Che cosa |
|---|---|
| Chiama | КП (РСП): quota, poi rotta di discesa. Il РП: pista, transizione, pressione |
| Dalla quota | Discesa a 550 km/h, **40 m/s** fino a 2000 m |
| Sulla rotta finale | **«Tratto di 30 s» in piano:** rallenta, **carrello**, 500 km/h, comincia la discesa |
| 2000 → 1000 m | **15 m/s** |
| 1000 → 600 m | **10 m/s**. A 600 m flap decollo, 450 km/h |
| 600 → 200 m | **5 m/s**. Flap d'atterraggio a 300–400 m, se col soffiaggio SPS |
| ДПРС (200 m) | 400–420 km/h (360–380 con SPS). ARK cambia da solo |
| 200 → БПРС | **3–5 m/s**. КУР 0 |
| БПРС (50–70 m) | 350–360 km/h. Poi a vista. Mira a 200–250 m dalla soglia |

**MiG-29 con RSBN (modo RITORNO)** [M] `[ED-M29]`, unità convertite:

| Quota | 4570 m | 3660 | 2740 | 1830 | 915 |
|---|---|---|---|---|---|
| Distanza | 55 km | 46 | 37 | 28 | 18,5 |

Pendenza fra le righe ~5,7° (CALCOLO); il manuale dice 7° fino al punto di 1130 m a 17 km: le due non coincidono. Punto di entrata finale a **17 km**. Il RSBN va **entro 80 km**.

### E2. Korobochka

**Fatti:** nomenclatura: quattro virate numerate dal decollo (Occidente: downwind ecc.) [M] `[WP-KRUG]`. 600 m in pianura, 1200 e oltre in montagna [M] `[WP-KRUG]` `[STUD]`. **2°40′ standard; 12 km da 600 m** [M]; l'ho controllato: 12,9 km (CALCOLO).

**Grande korobochka, MiG-21** [A] art. 223: motore pieno, al passaggio del БПРС cronometro, 10–15 m/s, carrello e flap su, **600 km/h**; **dopo 1 min** prima virata di 90° (30° d'inclinazione); a КУР 240°/120° seconda; **al traverso del ДПРС**: rallenta, **chiama**, carrello, **500 km/h**; a КУР 240°/120° terza; a КУР 285–290°/75–80° quarta; poi flap decollo, 450, **5 m/s**. **Piccola (poco carburante):** prima virata subito, seconda dopo 30 s a 600 km/h. **Due virate di 180°:** a tempo.

**Circuito visivo, MiG-21** [A] art. 52–58: 600 km/h, carrello fuori dopo la seconda virata, 500; **terza al traverso del ДПРС**, 100–110°, senza scendere; poi 3–5 m/s; prima della quarta flap, 450; **quarta finita ≥ 200 m**; 400–420; ДПРС 200 m; БПРС 50–70; richiamata 330–340; contatto **300 km/h** a 6,5 t.

**MiG-29** [M] `[ED-M29]`: circuito 2000 ft (600 m), sottovento 5,4 nm (10 km); 200–220 kt (370–407) carrello e flap fuori; base 180 kt (333), incidenza max 15°; finale 175 kt (324); **contatto 140 kt (259), 11°, max 13°**; +5–10 kt a massa massima. Radar altimetro a 60 m. Riattaccata: 600 ft, 270 kt, inclinazione 30°, a 2000 ft; 2 min alla seconda virata; 10–12 nm dalla pista.

**Geometria (CALCOLO, conferma):** 4000 m × tan 2°40′ + 15 m = **201 m**; 1050 m → **64 m**: ДПРС 200 m, БПРС 60 m tornano esatti. Il MiG-21 dà le quote, non le distanze: 200 e 60 m anche sull'Ил-76 [M] `[IL76]` *n.v.*; 1050 m nei marker SP-70/SP-75 (7400, 1050, 75 m) [M] `[VALKA]`; 4000 m è conoscenza comune che non ho riletto [M].

### E3. Velocità, assetto, rateo (T-6S, CALCOLO)

Velocità indicate per massa, CL dal toml; effetto suolo solo al contatto. La massa massima d'atterraggio STIMA è 22 t (dossier 24 §P5):

| Massa | Finale (CL 0,60; α 10,6°) | Soglia (CL 0,66) | Contatto (CL 0,75 con effetto suolo ×1,12, α ~12°) | Stallo (CL 1,05) | Vz a 2°40′, finale |
|---|---|---|---|---|---|
| 16 t | 299 | 285 | 267 | 226 | 3,9 m/s |
| 18 t | 317 | 302 | 284 | 240 | 4,1 |
| **20 t** | **334** | **319** | **299** | **253** | **4,3** |
| 22 t | 350 | 334 | 313 | 265 | 4,5 |
| 24 t | 366 | 349 | 327 | 277 | 4,7 |
| 26 t | 381 | 363 | 341 | 288 | 4,9 |

**Controlli:** F-117: finale ~180 kt (333 km/h) [B] `[PPR-117]`, contatto 150–160 kt (278–296), α 9° [B] (wiki di FlightGear). Dossier 09 §7.1 dà 290 km/h a 20 t: accettabile con α ~13°. A 20 t: **rateo 4,3 m/s**, **rapporto finale/stallo 1,32**.

**Spinta sul sentiero (20 t, CALCOLO):** 15–16% del massimale con carrello; 24% con freno aperto: si tiene il motore più in alto **e si risponde più in fretta**, ragione analoga al Su-27 [M]. Con motore a minimo si scende fuori dal sentiero.

### E4. Richiamata e contatto

| | MiG-21 [A] | MiG-29 [M] | F-15 [B] |
|---|---|---|---|
| Sguardo a terra | 20–30 m | | |
| Inizio richiamata | **8–10 m**, 10–12 m con SPS | 20–30 ft (6–9 m) | |
| Fine | ≤ 1 m | | 0,75–1 m |
| Manetta | gradualmente, a minimo solo dopo | a richiamata | minimo |
| Dopo il contatto | due principali, poi ruotino a corsa stabile | | Muso alto fino a ~90 kt, poi ruotino |
| Limite d'assetto | | 13° | 15° |
| Rimbalzo | manuale: tenere; poi ripoggiare (due casi) | paracadute subito | |

CALCOLO: da 4,3 m/s a 93 m/s, richiamata a 10 m: 4,6 s, 1,10 g.

**Rimbalzi e dopo:** cloche ferma, ruotino giù a corsa stabile, freni gradualmente, fondo-corsa ammesso dall'inizio se serve (MiG-21). Riattaccata possibile fino all'inizio della richiamata [A] art. 74; col soffiaggio, decidere prima di 50 m.

### E5. Distanze d'atterraggio (CALCOLO)

Ipotesi: 3 s prima dei freni, resistenza da assetto all'inizio, paracadute 2 × 25 m² (D/q 35 m²; 1 s di ritardo, 1,5 s d'apertura; solo sotto 320 km/h), CL 0,12, minimo 6,7 kN.

| Massa, contatto | μ | Senza | Col paracadute | Freni, per ruota |
|---|---|---|---|---|
| 18 t, 285 | 0,40 | 1066 m | 628 m | 27 MJ / 13 |
| | 0,30 | 1353 | 712 | |
| **20 t, 300** | **0,40** | **1159** | **684** | **33 / 16** |
| | 0,30 | 1470 | 776 | |
| | 0,20 (bagnato) | 2105 | 928 | |
| | 0,08 (ghiaccio) | 5313 | 1411 | |
| 22 t, 315 | 0,40 | 1257 | 742 | 40 / 20 |
| 24 t, 330 | 0,40 | 1360 | 915 (apertura più tardi) | 57 / 28 |
| 26 t, 345 | 0,40 | 1468 | 1047 | 112 senza; 72 con |

Dossier 09 (~1150, ~750 ±10%): **conferma**. Su-27 450/620 [M]: nel sito airwar la tabella indica 620 senza paracadute e 700 con (invertiti, verosimilmente).

### E6. Vento al traverso

- **MiG-21** [A] art. 71–72: fino a 10 m/s nessuna difficoltà; **10–15 m/s** attenzione; corsa **+15–20%**; decollo con 10–15 km/h in più. Nessun limite scritto oltre 15 nel passo letto. Toccare senza scorrimento, poi ruotino, poi freni.
- **MiG-29** [M]: fino a 15 kt (7,7 m/s): ala bassa e correzione; sopra: solo correzione di prua; ~1° per 3 kt. Se vicino al limite, considerare atterraggio **senza** paracadute, salvo pista bagnata.
- **CALCOLO T-6S a 340 km/h:** 5 m/s, 3°; 10 m/s, 6,1°; 15 m/s, 9,1°.
- **Limite specifico di Su-27 e MiG-29:** non trovato.

### E7. La guida vera

| Sistema | Che cos'è | Numeri | Conf. |
|---|---|---|---|
| **ОСП** («oborudovanie sistemy posadki») | **Due NDB con marker:** ДПРМ/ДПРС e БПРМ/БПРС (distanze §E2) + radar РСП. Guida ARK: passaggio quando l'ago ruota e con marker. **Il MiG-21 fa tutto così** | ДПРС 200 m, БПРС 60–80 m | [A] `[M21]` |
| **SP-50 «Materik»** | **ILS sovietico:** PRMG-2 (radiofaro KRM-2, sentiero GRM-2, ripetitore RD-2) + parte dell'OSP-48 (NDB PAR-3/7, marker MRM-48, 75 MHz) | Modulazioni **90 e 150 Hz invertite rispetto all'ILS**: incompatibile con alcuni aerei. Dagli anni '50 | [M] `[VALKA]` |
| SP-68, SP-70, SP-75 | Dal 1975 configurazione ILS ICAO con tre marker | | [M] `[VALKA]` |
| **PRMG-4/5/76** | Banda decimetrica; con RSBN | PRMG-5: **categorie I e II**; PRMG-76U: I; PRMG-76UM: I, II, 905,1–932,4 MHz localizzatore | [M] `[ALET]` `[KAT]` `[STUDOPEDIA]` *n.v.* |
| **RSBN-4N** | Radiofaro azimut più distanza, a terra, mobile su camion | Azimut 873,6–935,2 MHz, 100 aerei in distanza, **ricevitore di terra 770–812,8 MHz**; azimut 0,25°, distanza 200 m + 0,03% | [M] `[VALKA-RSBN]`; [B] `[3NET]` |
| **«Katet»** | **Modo RSBN** con funzione ILS, se il radiofaro ha l'apparato PRMG. Un'**unica fonte** | | [B] `[RSBN-GH]` |
| ILS occidentale | Solo come opzione d'esportazione del MiG-29, VOR/ILS | | [M] `[AW-MIG29]` |
| **A-317/A-323** a bordo | RSBN con calcolatore: rotta, ritorno, manovra, **avvicinamento automatico fino a 50 m**, riattaccata | | [M] `[AW-SU27]` `[AW-MIG29]` |

**Che cosa emette l'aereo (CALCOLO e inferenza, [M]).** Il faro trasmette azimut e riceve su 770–812,8 MHz: quelli sono i segnali **di bordo**, l'interrogazione di distanza. Localizzatore e sentiero sono solo ricezione, come ILS. **Quindi senza distanza il T-6S ha guida passiva.** Non l'ho trovato scritto da nessuna parte, è deduzione; concorda con «azimut: numero illimitato di aerei, distanza: fino a 100» `[VALKA-RSBN]`.

**Le fasce di precisione:** ILS: fascio circa ±2,5° e ±0,7° a fondo scala [M] (conoscenza, non riletto). Sovietico: non ho trovato il fondo scala.

### E8. Che cosa si vede in cabina

**Su-27, HUD, sottomodo ПОС** [M] `[ED-S27]` figura 43: **barrette di localizzatore e sentiero**, **indici di aggancio** dei due fari, **marca di visione** con direzione, **deviazione dal course-glide**, **scala del variometro** a destra (solo in questo modo), distanza dalla soglia, modo di volo. Il passaggio da ВЗВ (ritorno) a ПОС è **automatico** vicino al punto d'entrata. Anche КПП con due barre di direttore e pallina; le due barre al centro: sei sulla traiettoria.

**MiG-29** [M] `[ED-M29]`:

- **Si aggancia da solo se:** ±0,8 nm (±1,5 km) dalla pista prolungata; differenza di prua < 60°; sotto **1130 m**; fra **8,3 e 35 km**.
- **Allora:** spariscono le bandierine sull'HSI, **sull'HUD compaiono le marche GS e L**; il cerchio di direzione diventa comando; le barre del KPP fanno da direttore; ago piccolo sul NDB esterno; la lampada di correzione si spegne, RITORNO resta pronto per riattaccare.
- Manuale: interruttore, con il canale d'ILS giusto.
- **Comandi:** il pilota segue cerchio e barre, oppure il SAU.
- **In modo RITORNO:** la marca di direzione cade in su o in giù se si è fuori di ±560 dalla traiettoria (unità non detta: se piedi, ±170 m).

**Fino a che quota** [M]: SAU-451 e SAU-10 **50–60 m** `[AW-MIG29]` `[AW-SU27]` `[ED-S27]`. **Atterraggio automatico fino a terra: nessuna fonte**, come già nel dossier 09. Tutto il resto è a mano e a vista: dal БПРС.

**MiG-21 con SAU/AP:** nulla di simile; ARK e bussola.

---

## F. Un aereo che non deve farsi vedere

### F1. Che cosa cambia nelle procedure

| Cosa | Che cosa fa di vero | Conseguenza (mia) |
|---|---|---|
| Carrello fuori | RCS ×55, frontale e dal basso | Finestra: **tutto dentro fino al «tratto di 30 s»**, o al traverso. Nel gioco la scelta è reale |
| Aerofreno | +10 dB di fronte | Si apre dove non serve la firma; a bassa quota vicino a un radar da sotto no |
| Luci | Un faro si vede lontano (progetto §5: luci di un 737 a 10–40 km). Il manuale: dopo il ДПРС, o ≥ 100 m | **Le ultime 45 s** (CALCOLO: 4 km a 320 km/h) |
| Radio | Silenzio [A] | РП non può dire pista, vento, pressione: deve essere prefissato; **il QFE è in briefing, o sbagli** |
| Radar altimetro | Emette | Allarme 60 m dipende da quello: scelta. Barometro con QFE vecchio: rischio di urto col suolo |
| RSBN distanza | Emette | Si vola a inerziale e tempo, come il «tratto»; precisione bassa |
| PRMG e fari da terra | **Emettono a terra sempre** se accesi; NATO ELINT può vedere «una base che apre» | Accendere solo per il rientro |
| Radar РСП | Traccia | Vede il T-6S soprattutto a carrello fuori (×55): chi è al radar deve sapere o farsi domande |
| Paracadute | Resta su pista o fuori | Serve chi lo raccoglie subito (mia; nessuna fonte); a pista larga |
| Registratore | MiG-21 SARPP-12G: su film quota, velocità, assetto ecc. [A] | Un rottame «parla» (dossier 24) |
| Pneumatici, frenata | Tracce in pista, calore | Testimoni termici per il ritorno e ispezione (mia) |

### F2. Chi sa

- **Fatti, F-117:** ~2500 persone a Tonopah con voli noleggiati dal lunedì al venerdì; a Nellis lo sapeva solo un generale; **gli equipaggi di KC-135 non avevano i dati del rifornimento**; le mogli no; A-7 come copertura e addestramento; **F-117 caduto nel 1986 presso Bakersfield: zona di sicurezza nazionale** [A/M] `[AFA-TON]`. Un F-16 notò un F-117 sopra Las Vegas illuminato da sotto: **debriefing e silenzio** [B] `[JAL]` *n.v.* Gli A-7 erano anche addestramento, non solo copertura.
- **Lato sovietico:** nessuna fonte su una base segreta analoga. Mi fermo qui.
- **Il minimo per il T-6S (mia deduzione):** РП, РЗП, штурман наведения, il tecnico e chi fa carburante, ossigeno e armi. **Sono almeno una decina in pista, ogni notte.**

---

## P. PROPOSTA per il motore

**Tutto questo è progetto, non storia.** Numeri STIMA [B] salvo dove rimando a sopra. Motore a 60 Hz, deterministico: nessun numero casuale dentro la fisica; i dati casuali solo da generatore con seme e registrati. **Forze applicate per gamba e per pannello in posizione vera:** momenti e dipendenza dal baricentro vengono da soli, senza tabelle Cm separate.

### P1. Aerofreno

```toml
# aerofreno (chiave nuova nel toml dell'aereo)
area_m2 = 2.6              # Su-27 [M]
corda_m = 1.9
cerniera_x_m = 10.5        # davanti al baricentro; §A3. Da decidere con l'utente
cerniera_z_sopra_cg_m = 1.2
delta_max_deg = 50.0       # sotto 54°; niente diedro retto
t_apertura_s = 3.0         # MiG-29 [M]; dossier 17 diceva 1–2
t_chiusura_s = 2.0         # con q ≥ 2 kPa; 8 s a terra, per gravità
cn50 = 1.15                # dà ΔCD 0,037
cn_esp = 0.7               # Cn(δ) = cn50·(δ/50)^0,7
q_blowback_pa = 47300.0    # 1000 km/h indicati, Su-27 e MiG-29 [M]
alfa_chiude_deg = 15.0     # F-15 [B]
alfa_riapre_deg = 12.0
fattore_alfa = [[8.0, 1.0], [20.0, 0.6]]   # pannello in scia, §A3
fattore_mach = [[0.9, 1.0], [1.2, 0.8]]    # X-15 [A]
coda_efficacia_max = 0.04  # cm_de × (1 − 0,04·f)
buffet_g_rms = 0.02        # a q 30 kPa e aperto a fondo, 8–12 Hz; prurito MiG-21
buffet_max_g = 0.06
impianto = 2               # Su-27 [M]
```

- **Forza** N = Cn(δ)·f_α·f_M·q·A, normale al pannello, applicata al centro (x_p = x_c + c/2·cos δ, z_p = z_c + c/2·sin δ).
- **Limite (blow-back)** δ_lim = 50°·min(1, (q_b·p/p_nom / q)^(1/0,7)): a 1100 km/h 38°, 1250 km/h 26°. La chiusura è passiva, senza logica. **Controllo:** a 1000 km/h, δ = 50°, ΔCD ≈ 0,037; decelerazione 21,65 t a 900 km/h: 0,62 g ±10%.

**Stati:**

    CHIUSO → (comando) APERTURA → APERTO → (rilascio) CHIUSURA → CHIUSO
    APERTO: δ_cmd = min(δ_max, δ_lim(q,p))
    In qualsiasi stato: portata idraulica nulla → CHIUSURA con t_chiusura
    BLOCCATO(δ) [cilindro danneggiato: resta dov'è]
    STRAPPATO [danno o q > 95 kPa a pannello bloccato: N = 0, vano aperto ΔCD +0,006, firma +6 dB]

**Si chiude da solo se:** 1) δ_lim, fisica; 2) α ≥ 15° (riapre a 12° se comando ancora tenuto); 3) manca la corrente (MiG-29 [M]); 4) «collegamento rigido» (mia: è instabile); **non** se si estrae il carrello (§A4).

**Comando:** tasto 2. Modo di base **a molla**, tieni per aprire, come il MiG-29 [M]; opzione **tre posizioni** FUORI/FERMO/DENTRO come F-4 [M]. Lampada FRENO AER. Nessun master caution [M F-4].

**Firma** in `tools/radar/genera_firma.py`, configurazione `aerofreno`, attiva con δ > 5° (il formato non scala con δ, lacuna minore). Bande 0,15; 0,75; 1,3; 3; 5,5; 10; 15 GHz:

| Sett. az (dal muso) | el | dB per banda |
|---|---|---|
| 0–40° | −10…+10° | +3 +5 +7 +9 +10 +10 +10 |
| 0–60° | +10…+90° | +6 +9 +12 +15 +15 +15 +15 |
| 40–120° | −10…+10° | +1 +2 +3 +3 +3 +3 +3 |
| 120–180° | −10…+50° | +1 +2 +3 +4 +5 +5 +5 |
| Da sotto, el < −10° | | 0 |

Picco normale ±0,5° in X non modellato: serve un radar 40° sopra il muso.

**Vista esterna:** pannello che ruota con l'angolo vero, il vano scuro sotto. Dossier 17 da aggiornare: 2–3 s, solo su un'animazione.

### P2. Carrello: stati per gamba

Tre gambe indipendenti, ognuna con portello p ∈ [0,1], gamba g ∈ [0,1], gancio su, gancio giù, danno.

    SU_BLOCCATA → PORTELLO_APRE (1,5 s) → GAMBA_SCENDE (5,5 s) → BLOCCO (0,5 s) → GIU_BLOCCATA    [~8 s, come oggi]
    GIU_BLOCCATA → SBLOCCO (0,5) → GAMBA_SALE (6 s) → PORTELLO_CHIUDE (1,5) → SU_BLOCCATA, con freno ruote automatico [M]
    PENDENTE (gancio giù rotto: rientra se scaricata; dossier 24 §A5, Kunsan)
    INCASTRATA(x) [non si muove; g = x]
    STRAPPATA

**Aerodinamica (forza per gamba alla sua posizione):**

| Gamba | y, x, z (dal CG) | D/q gamba | D/q portello in moto | Bloccato di traverso |
|---|---|---|---|---|
| Anteriore | 0; +7,4; 2 | 0,25 | 0,10 | 0,6 (ΔCnβ −0,006) |
| Principale | ±2,2; −1,6; 2 | 0,55 | 0,15 | 1,8 |

Totale 1,35 m², ΔCD 0,0218, ΔCm −0,0086. **In numeri, da prova:** gamba sola: Cn 0,0014, 0,8°.

**Limiti:**

```toml
v_comando_rientro_kmh = 500.0   # dossier 24 §P5
v_estratto_kmh = 550.0          # MiG-21: 700 [A], An-26: 510 [A]
v_rientro_rallenta = 1.0        # t = t0·(V/V_lim)² sopra il limite
v_rientro_incastra = 1.15       # oltre: resta incompleto fino a V ≤ V_lim, comando su [MiG-21 art. 49]
mach_carichi = 1.05             # V_eff = V·√(1 + 1,05·max(0, M − 0,45)), T-38 [A]
v_rottura_picco_kmh = 650.0     # 1,31 × comando, T-38 [A]; estrazione sopra: impianto 1 cede
v_portelli_kmh = [550.0, 650.0] # danno lineare; a 650 il primo portello se ne va (ordine dal seme)
v_gamba_kmh = 800.0             # gamba solo qui: ampi margini [A]
```

**Portello perso:** ΔCD di meno, firma non diminuisce, momento di gradino, oggetto che cade (dossier 16).

**Emergenza** (dossier 24 §P5 corretto): una volta; **280–450 km/h**; anteriore prima; ~12 s; non rientra. **Tentativi con g alterni:** +20% di sblocco per tentativo, massimo 3. Leve: normale; apertura meccanica anteriore; rubinetto.

**Regole d'esito, tutte fisiche:** una sola principale: in aria nulla di grave, a terra l'ala cade a 258 km/h (20 t), a 333 col muso giù, quindi ground loop. **Non c'è ordine di espulsione:** il manuale che lo dice è un fatto da mettere nella lista d'emergenza.

**РП:** passaggio basso: se ha gli occhi, comunica «шасси выпущено» con confidenza (MiG-21). Di notte, proiettore, se accendibile.

### P3. Freni, sterzo, paracadute

**Freno.** F_ruota = min(leva·F_max·fade(T), μ_eff·N).

- **Comandi come il MiG-21 [A]:** tasto unico + pedale: pedale oltre 25% scarica il freno dell'altra ruota, lineare fino a zero a fondo. Opzione: tasti sinistro e destro, dichiarata non sovietica.
- **Freno d'avvio:** tiene spinta massimale secca, non PB oltre il 90% (STIMA); F_max sale del 37%, come 8→11 kgf/cm² [M].
- **Antiskid:** μ_eff = 0,85·μ di dossier 09 §6.2; spento: se domanda > μN, ruota bloccata, μ × 0,6, gomma rotta dopo 1,5 s sopra 100 km/h. Sotto 55 km/h non agisce [M F-4]. Niente freni i primi 3 s o fino a ruota in moto [M F-4].
- **Calore:** C = 60 kJ/K a ruota; dT/dt = F·v/C − (T − T_aria)/τ, τ = 900 s a terra, 300 s in volo col carrello fuori. Fade 1 fino a 450 °C, lineare a 0,5 a 800 °C. **Cerchio:** T_c tende a T_aria + 0,6·(T − T_aria) con τ = 240 s; **a 190 °C si fonde il tappo: gomma a terra in 5 s**. Controllo (CALCOLO, sim. a 1 s): 20 t, paracadute: 16 MJ → ~280 °C, cerchio al massimo 114 °C, sano. 20 t, senza: 33 MJ → ~565 °C, **tappo fuso dopo ~3,8 min, a terra**. 26 t, senza: 56 MJ → ~950 °C, freni in fade, tappo dopo ~1,6 min. Costanti tarate perché il paracadute sia la norma, come sul Su-24 [M]: non vengono da un dato di freno.
- **Limite:** velocità al suolo d'inizio frenata: nessun divieto tecnico, ma senza paracadute a 26 t si bruciano.
- **Impianti:** normale = 2, emergenza e avvio = 1 (Su-27 [M]). Niente antiskid con emergenza.

**Sterzo:** ±31° con pulsante ≤ 50 km/h; ±8° fino a 250; centra al distacco (Su-24 [M]); impianto 1. Rullaggio ≤ 30, prima di virare ≤ 15, ≤ 5 carico (MiG-21 [A]). Oltre: nessun divieto, ma raggio minimo (fisica).

**Gomme:** limite 420 km/h al suolo (MiG-21 360 [A], scalato alla ruota, STIMA). Oltre per più di 5 s: si rompe.

**Paracadute:** una volta a volo; apertura 1,5 s dopo 1 s; 2 × 25 m², D/q 35 m²; attacco alla base delle derive; **≤ 320 km/h**, sopra: nel primo mezzo secondo **si strappa**, un oggetto a terra; col vento: forza laterale D·(w/v), strappo verso il vento; sgancio manuale; **chi lo raccoglie** entra in F. Attacco a muso alto: Su-24: 14° [M].

### P4. Decollo: sequenza

    PARCHEGGIATO → PROVE (tecnico) → AVVIO (РП) → PROVE MOTORE → TACCHI VIA → RULLAGGIO → PUNTO D'ATTESA
    → SULLA PISTA → CENTRATO, FRENATO → AUTORIZZATO → SPINTA → RILASCIO → CORSA → STACCO → DISTACCO
    → (10–15 m) CARRELLO → (500 km/h) POSTBRUCIATORE VIA / rotta

Parametri: V rotazione e distacco dal §C3 (o nuovi, se si mettono i flaperoni); assetto 10–12°; limite di coda 13° (tocca sopra). Carrello a 10–15 m, entro 500 km/h (anche il MiG-21 di notte: art. 229 [A]). **Il limite arriva presto:** da 350 a 500 km/h a 26 t, ~10 s a secco, **5–6 s a postbruciatore pieno** (CALCOLO): col postbruciatore il carrello, che impiega 8 s, non fa in tempo se non si toglie spinta. Chi tarda rischia i portelli, e il MiG-21 spiega che cosa fare (rallentare, comando su).

**Radio (agente del mondo vivo §3.3).** Coppie di §C4, in italiano:

| Evento | Pilota | РП | Conferma |
|---|---|---|---|
| Permesso d'avvio | «Avvio?» | «Avvio consentito» | |
| Tettuccio chiuso | «Tettuccio chiuso, rullaggio?» | «Rullaggio consentito, pista N» | |
| Alla pista | «Pronto a entrare» | «Entra» | |
| Sulla pista | «Pronto al decollo» | «Decollo consentito» | Cronometro |
| In aria | «Decollato, quota H» | «Capito, lavora» | |

Modo silenzio: si salta, ma lo stesso orario viene **concordato**, e chi lo sbaglia si trova contro un altro.

### P5. Liste in cabina

**Forma:** blocco appunti, stile di gioco, **dichiarato invenzione nella forma**; voci da §D2. Nessun punteggio: **spuntare non cambia nulla**. Ogni voce è uno stato reale della macchina: la lista legge le stesse variabili e la spunta non le sostituisce. Il manuale del gioco dirà che per i monoposto sovietici una carta così non si è trovata.

| Fase | Voci | Se la salti (fisica già nel modello o da farvi) |
|---|---|---|
| **Giro esterno e tecnico** (6) | Fodere, spine; tacchi; carichi; gomme; Pitot; rapporto | Pitot coperto: velocità false (Aeroperú); spine: sedile che non parte; tacchi: non si muove |
| **Prima dell'avvio** (6) | Batteria; pressioni; freni a test con pedali; aerofreno chiuso; carrello giù e bloccato; radio | Leva carrello sbagliata: non rientra a terra (interblocco) |
| **Dopo l'avvio, prima del rullaggio** (7) | Generatore; idraulica 1 e 2; aerofreno prova; SAU autotest, non toccare la cloche; navigazione; tettuccio sigillato; ossigeno | Autotest toccato: SAU fuori (MiG-29 [M]); tettuccio non chiuso: non pressurizza, spia; ossigeno: dossier fisiologia |
| **Allineato** (6) | Freno di avvio; bretelle; leva carrello sbloccata; **strumenti con pista**; Pitot riscaldato; QFE | Altimetro: errore; Pitot: ghiaccio; leva bloccata: carrello non sale |
| **Dopo il decollo** (4) | Carrello; lampade; idraulica; rotta | Carrello fuori sopra i limiti: portelli |
| **Rientro** (5) | Pressioni; antiskid; **paracadute armato**; luci; QFE | Antiskid: gomme; QFE vecchio: quota |
| **Prima dell'atterraggio** (5) | Carrello: 3 verdi; **pressione nei freni zero**; bretelle; aerofreno come serve; fari | **Pressione: gomme che scoppiano al contatto** (controllo prescritto da MiG-21 art. 54 [A]; l'esito è deduzione mia); carrello: pancia |
| **Dopo l'atterraggio** (5) | Paracadute via fuori pista; flap se ci sono; freno; radar via; calore | Tappo a 4 min |
| **Emergenze** | Segni/azioni, una per guasto: carrello, idraulica, freni, gomma alla corsa, motore | Si legge e basta: non è un'ingiunzione |

**Avvisi di bordo:** ESTRAI CARRELLO, voce (Almaz), sotto una soglia con manetta a minimo; possono guastarsi: Northwest 255. **Trappola vera:** leva carrello e fari vicini (Zernograd): un tasto solo per il faro, ma **la chiamata «faro» del РП a 10 s dalla pista può esistere** come effetto, senza giochi con i tasti.

### P6. Atterraggio: finestra, fasi, HUD

**Finestra di rientro (per sistema di guida):**

| Sistema | Aggancio | Allora |
|---|---|---|
| **Niente** | | Vista, carta, ARK |
| **ОСП** (2 NDB, marker) | ARK sul faro, sempre | Ago sull'HSI + **marker con tono e lampada** a 4000 e 1050 m; nessuna barra su HUD; solo cerchio di direzione verso il faro |
| **PRMG (Katet)** | Fra 8,3 e 35 km; ±1,5 km; prua ±60°; sotto 1130 m; canale giusto (MiG-29 [M]) | Barre su HUD e direttore; SAU possibile |
| **RSBN** | Entro 80 km | Rotta di ritorno: quota 4570/55 km, 915/18,5 km |

**Fasi:**

    RITORNO (quota, velocità, punto 17 km) → (tratto di 30 s) CARRELLO → DISCESA (5 m/s, poi 2°40′)
    → ДПРС 200 m → БПРС 60 m → (50 m: fine SAU; decisione) → SGUARDO FUORI (20–30 m) → RICHIAMATA (10 m) → TENUTA (1 m) → CONTATTO
    → (paracadute ≤ 320) → MUSO GIÙ → FRENI → (55 km/h) VIA PARACADUTE → LASCIA PISTA
    Da ogni punto, fino a richiamata: RIATTACCA (massimale; 350–370 km/h: piano; 400: sali; carrello su; poi korobochka grande o piccola)

**Velocità:** tabella §E3: V = √(2·m·g/(ρ·S·CL)), CL 0,60 / 0,66 / 0,75; indicate. +10 km/h di notte (MiG-21 [A]). Contatto buono ≤ 1,5 m/s; ammesso 3; rottura 4,5 (dossier 09). Massa massima 22 t; sopra: dossier 24 (−0,3 m/s per 1000 kg), ispezione dopo, come il MiG-21 [A].

**Pseudo-ILS su HUD.** Dal vero Su-27/MiG-29 [M]; l'unica invenzione è il nome del modo.

| Elemento | Che cosa | Da dove |
|---|---|---|
| **Modo** | «ATT» dopo aggancio o a mano. Da RITORNO passa da solo | Su-27 ВЗВ→ПОС |
| **Indici K e G** | Piccoli segni ai bordi: compaiono quando il faro è agganciato; spariti = segnale perso | fig. 43 |
| **Barra verticale (course)** | Fondo scala **±2,5°** (0 al centro); oltre, inchiodata e lampeggia | Barre di ILS |
| **Barra orizzontale (sentiero)** | Fondo scala **±0,7°** attorno a 2°40′ | |
| **Cerchio di direzione** | Comando: tienilo sulla marca fissa. Ricostruito da scarto e rateo | MiG-29 |
| **Variometro** | Scala a destra, 0–10 m/s, tacca a 4,3 calcolata da V | fig. 43 |
| **Distanza** | km dalla soglia. **Solo con interrogatore RSBN acceso (emette); altrimenti «—» o stima inerziale con la sua deriva** | deduzione §E7 |
| **V, H** | QFE; radar altimetro se acceso | |
| **SAU** | Modo automatico: spia. **Fine a 50 m:** tono e voce «Quota» | 50–60 m [M] |
| **Marker** | Tono e lampada a 4000 e 1050 m | MRP |
| **Errore** | Cerchio che cade se fuori di ±170 m | MiG-29 |

**Fisica del segnale (deterministica):** scarto vero + errore fisso di base (±0,05°, dal seme della base) + **curvatura con terreno** (funzione di posizione, non di tempo); fuori dal settore nessun segnale; a < 1,5 km il sentiero si fa nervoso, perciò è a vista. Linea di vista dal faro col `Radar::linea_di_vista` già esistente. **Se il faro è spento:** nulla. **Se la base è senza PRMG:** solo ОСП.

**Direttore (SAU a 50 m):** rollio = K·scarto course + smorzatore, fino a ±15°; g da scarto sentiero, con dossier 09 §3.3. **Quando il SAU cede a 50 m:** si è 4,3 m/s giù: 11 s al suolo, a mano.

**Vento:** toccare prima della correzione; oltre 15 m/s: nulla che lo vieti, fisica. Corsa +15–20% viene dal modello (da controllare).

### P7. Base segreta (per il mondo vivo)

**Tre stati della base di notte**, dichiarati invenzione: nessuna fonte sovietica:

| Stato | Che cosa | Vista dal Prizrak | Vista da fuori |
|---|---|---|---|
| **Aperta** | Fanali di pista, proiettore al punto (MiG-21) | Come il manuale | Si vede lontano; rapporto al CRC se c'è |
| **Soglia** | Solo fanali di soglia, faro dell'aereo | Manuale: «più complicato»; +10 km/h; 10–12 m | Per pochi secondi |
| **Buia** | Niente | Solo strumenti e radar altimetro; rischio | F-117 a rullare [M], atterraggio buio non documentato |

**Chi sa:** un agente per ruolo (РП, РЗП, штурман, tecnico, sentinella), con il loro sapere e la loro stanchezza; il loro «sapere» entra nella scala delle prove (dossier 23 §4.8) solo se qualcuno parla o sono catturati. Il PVO non sa (progetto §8.5). **Radar РСП acceso:** vede il T-6S ×55 a carrello fuori.

### P8. Prove automatiche

1. Aerofreno: a 900 km/h, 21,65 t, 100 m: 0,62 g ±10%; 900 → 500 km/h 33 s ±15%.
2. Blow-back: a 1250 km/h δ = 26° ±3°; senza idraulica a 800 km/h chiuso in ≤ 2,5 s.
3. α 16°: chiude; α 11°: riapre, comando tenuto.
4. δe di equilibrio con pannello: 0,7° ±0,3° a baricentro 30%.
5. Gamba sola a 350 km/h: derapata 0,8° ±0,2°; timone 1,3° ±0,3°.
6. Carrello pieno a 350 km/h: ΔCD 0,022 ±0,001, ΔCm −0,0086 ±0,002, per somma delle forze delle tre gambe.
7. Gamba strappata a 900 km/h: gradino d'imbardata 6,2 °/s² ±10%.
8. Rientro a 575 km/h: incastra (1,15), completa rallentando sotto 500. Estrazione: a M 0,45 e 650 km/h di V_eff è al limite; a 12 km e M 0,8 lo stesso limite cade a ~550 km/h indicati.
9. Decollo: 26,1 t PB 709 m ±10% e secco 1065 m ±10% se si tiene il toml. **Misurato al nodo 59, flap 20, con le ruote vere: 781 e 1261 m; 21,65 t 598 e 919 m (attesi 533 e 777).** Il conto del §C3 ruota da subito: qui il ruotino si stacca quando l'equilibratore vince il peso, 1,6 m davanti alle ruote, oltre i 300 km/h. Velocità di distacco 381 e 366 km/h (attese 380 e 350). La prova accetta +15% e +20%, e la pista basta.
10. Atterraggio: 20 t, 300 km/h, μ 0,4: 1159 m e 684 m ±10%; con μ 0,2, 2105 e 928 m.
11. Freno: 20 t senza paracadute: tappo fuso a ~3,8 min; con paracadute no.
12. Paracadute a 330 km/h: strappato; a 310: tiene, 149 kN circa a 300 km/h.
13. Stesso seme, stessi comandi: stessa traccia dopo guasto. **Ogni passo intero 1/60 s.**
14. Sentiero: a 4000 m in asse e sentiero: 201 m; 1050 m: 64 m.
15. Aggancio PRMG: non a 1,6 km laterali, sì a 1,4; non sopra 1130 m.

### P9. Da decidere con l'utente

1. **Flaperoni** o no: (a) senza, come F-117: distacco 350–380 km/h, corsa 709–1065 m: correggere dossier 09 §7.1 e le aspettative; (b) con flaperoni (ΔCL +0,12–0,15): tornano i numeri del dossier, ma aggiungono fessure e una voce di firma. **La mia proposta: (a)**, coerente con lo stealth; contatto a 300 km/h.
2. **Cerniera:** x 10,5 m (come Su-27) o più indietro (più Cm, più scia).
3. **Avvisi vocali di carrello:** se fanno parte di Almaz nel T-6S (RI-65 e Almaz: frasi non trovate).
4. **Regole della base buia:** invenzione, da tenere?
5. **Dramma della gamba sola:** se serve più di 0,8°, è una scelta, non un limite reale.

---

## L. Leggende e cose da non prendere per buone

- **«Una gamba fuori fa vagare l'aereo»**: non trovato. Calcolato 0,8°. Il rischio è a terra.
- **L'inibizione a carrello fuori** del MiG-29 non va trasferita al Su-27 né al T-6S: dipende da dove sta il pannello.
- **«Il Su-27 tocca a 225–240 km/h»**: tabelle discordanti, 290 in altri siti [B].
- **Limiti di carrello di 470 km/h nel Su-27 e 250 kt nell'F-15**: sono avvisi di gioco DCS. Non usarli come fonte primaria.
- **«Katet» come sistema a sé**: una sola fonte, e dice modo del RSBN.
- **«SP-50 uguale a ILS»**: modulazioni invertite, secondo valka.cz [M].
- **«Atterraggio automatico sovietico»**: fino a 50–60 m, non a terra.
- **«La checklist era nel MiG»**: non trovata; solo nei plurimotori.
- **Komisarov 2004**: la prima versione «ha dimenticato»; la Rossiyskaya Gazeta: leva sbagliata. La seconda è più documentata.
- **Il F-117 senza flap**: sapere di forum, tutti coerenti, non manuale.
- **Tabella Su-27 di airwar**: 620 m senza paracadute e 700 con: invertita, o refuso.
- **Aerofreno a tutte le velocità**: il MiG-21 lo permette [A], il Su-27 si ferma a 1000 km/h [M]. Non è una regola universale; oltre, la spinta dell'aria lo richiude.

## Buchi

1. **Manuali di volo veri di Su-27, MiG-29, Su-24, MiG-23** (РЛЭ) non trovati in rete: limiti di carrello, tempi di estensione, aerofreni, logica. Il MiG-21 è la base, e copre gli anni '70.
2. **ΔCD reale, area dell'F-15, Cm del Su-27:** nessun documento. Il mio ΔCD è lastra, F-16 e X-15 fanno da limite.
3. **Firma radar di un aerofreno aperto:** nessuna misura; CALCOLO con lastra, senza vano.
4. **Gamba singola in volo:** nessuna misura di volo o prova per caccia. Solo CALCOLO e regole del manuale.
5. **Fraseologia sovietica** da regolamento: non trovata; punti di chiamata sì, parole no. Forum DCS (ricerca su PRMG, RSBN, approach sovietici) bloccati a 403.
6. **Base sovietica di notte:** tipi di lampade, oscuramento, regole. Non trovato. Il F-117 è americano.
7. **Fasce di precisione sovietiche:** PRMG categoria I/II [M], non il fondo scala. Minimi di decisione per OSP: non trovati.
8. **Limiti di vento al traverso** di Su-27 e MiG-29: non trovati.
9. **Antiskid sovietico:** esiste, ma nessun dettaglio sulle soglie. Energia dei freni del Su-27: nulla. Tempi di raffreddamento: nulla di sovietico.
10. **Carta di controllo** in un caccia: non esclusa, non trovata. Liste reali F-15 e F-16: non lette.
11. **Delta 1141, F-22, Su-35S, tecniche Su-27:** *n.v.*

**Correzioni da fare altrove (non toccate qui):**

- **Dossier 09 §2.4 e §7.1:** CL 0,85 a 12–13° non corrisponde al toml (16°); velocità e corse da rivedere, o flaperoni. **§2.5:** ΔCD_aerofreno ora 0,036.
- **Dossier 09 §6.2:** apertura paracadute ~300 km/h: 320 è il dato sovietico.
- **Dossier 17 §7.1:** aerofreni 1–2 s → 2–3 s; carrello rientro 5–8: ok.
- **Dossier 24 §A5:** velocità limite sovietiche trovate (MiG-21). **§P5:** emergenza 280–450 km/h; g alterni: si fa.
- **Dossier 23 §5.7:** aggiungere «Взлет разрешен» e i punti di chiamata del §C4.
- **Dossier 01 §7:** corsa di decollo 800 m → 1065 secco (se si tiene il toml).
- **Firma:** aggiungere la configurazione §P1, in `tools/radar/genera_firma.py`, non a mano.
- **Manuale:** `docs/manuale/1_uso/02_cockpit.md`, riga FRENO AER. e CARRELLO, quando si implementa.

## Fonti

**Lette sul documento:**

- `[M21]` *Инструкция летчикам самолета МиГ-21УМ (МиГ-21УС)*, Военное издательство, testo integrale trascritto: https://gigabaza.ru/doc/96253-pall.html . Sezioni I (limiti), II (preparazione), III (volo di circuito), V (maltempo e notte), VII (guasti)
- `[AN2]` *РЛЭ Ан-2*, appendice 2: https://aviatus.ru/aircraft/an_2/flight_manual/pr_2/
- `[AN26]` *РЛЭ Ан-26*: https://an-26.com/literature/an26rle.pdf
- `[TN-X15]` E. J. Saltzman, D. G. Garringer, *Summary of Full-Scale Lift and Drag Characteristics of the X-15 Airplane*, NASA Technical Note, marzo 1966: https://ntrs.nasa.gov/api/citations/19660010056/downloads/19660010056.pdf
- `[TM58226]` A. L. Schmitt, *High-Speed T-38A Landing Gear Extension Loads*, NASA TM-58226, 1980: https://ntrs.nasa.gov/citations/19800016824
- `[JSB-F16]` `[JSB-F15]` JSBSim, `aircraft/f16/f16.xml`, `aircraft/f15/f15.xml`: https://github.com/JSBSim-Team/jsbsim (LGPL)
- `[ED-M29]` Eagle Dynamics, *DCS MiG-29A Early Access Manual*, inglese (procedure, navigazione, aerofreni): https://www.digitalcombatsimulator.com/ (upload/iblock/aa2/…)
- `[ED-S27]` Eagle Dynamics, *Su-27 DCS Flaming Cliffs Flight Manual*, russo (storia, ИПВ, ИЛС, idraulica): https://digitalcombatsimulator.com/ (upload/iblock/52b/…)
- `[ED-F15]` Belsimtek, *DCS F-15C Flight Manual*: https://www.digitalcombatsimulator.com/upload/iblock/1ad/F-15C%20DCS%20Flaming%20Cliffs%20Flight%20Manual%20EN.pdf
- `[AW-SU27]` `[AW-MIG29]` `[AW-SU24]` `[AW-MIG23]` `[AW-SU25]` airwar.ru: /enc/fighter/su27.html, /enc/fighter/mig29.html, /enc/bomber/su24.html, /enc/fighter/mig23ml.html, /enc/attack/su25.html

**Lette su pagina, attraverso un estrattore:**

- `[HB-F4]` Heatblur, *DCS F-4E Manual*: https://f4.manuals.heatblur.se/ (systems/flight_controls_gear; procedures/takeoff/checklists; procedures/landing/checklists)
- `[AFA-TON]` *The Secret Doings at Tonopah*, Air Force Magazine, 1993: https://www.airandspaceforces.com/article/0193tonopah/
- `[VALKA]` valka.cz / armedconflicts, SP-50, PRMG-2: https://origin.armedconflicts.com/topic/view/122701 , /79735 ; `[VALKA-RSBN]` RSBN-4N: https://www.armedconflicts.com/RSBN-4N-Radio-Engineering-System-of-Short-Range-Navigation-t41759
- `[RSBN-GH]` J. Tarkhanov, *rsbn*, plugin X-Plane: https://github.com/julik/rsbn
- `[WP-KRUG]` Полёт по кругу: https://ru.wikipedia.org/wiki/Полёт_по_кругу
- `[STUD]` *Привод самолёта на аэродром*: https://studfile.net/preview/11086007/page:14/ (estratto parziale)
- `[WP-TU154]` Катастрофа Ту-154 в Ленинграде: https://ru.wikipedia.org/wiki/Катастрофа_Ту-154_в_Ленинграде
- `[WP-B17]` https://en.wikipedia.org/wiki/Boeing_Y1B-17 ; `[WP-NW255]` https://en.wikipedia.org/wiki/Northwest_Airlines_Flight_255 ; `[WP-AP603]` https://en.wikipedia.org/wiki/Aeroperú_Flight_603
- `[RG-2004]` *Жесткая посадка*, Российская газета, 13/2/2004: https://rg.ru/2004/02/13/samolet.html

**Solo da sintesi di ricerca (*n.v.*):**

`[IL76]` https://testpilot.ru/review/il76/803.htm ; `[DCS-F15-FAQ]` https://forum.dcs.world/topic/102317-faq-for-f-15-afm-development/ ; `[DCS-F15-HYD]` https://forum.dcs.world/topic/330571-the-moment-hyd-pressure-is-lost-the-speed-brake-is-fixed ; `[F16N]` f-16.net e forum Falcon BMS, citazioni del T.O. F-16: https://forum.falcon-bms.com/post/365 ; `[F16N-F22]` https://www.f-16.net/forum/viewtopic.php?p=33350 ; `[PPR-117]` PPRuNe: https://www.pprune.org/military-aviation/printthread-289886-using-chute-stop-2.html ; `[AFT-117]` https://www.airforce-technology.com/?p=1573 ; `[NWPU]` https://pure.nwpu.edu.cn/en/publications/investigations-on-electromagnetic-scattering-characteristics-of-a/ ; `[W1-S35]` https://www1.ru/articles/2026/09/08/sverxzvukovoi-su-35s-sproektirovali-bez-tormoznogo-shhitka-na-2500-kmc.html ; `[KOM-2004]` https://www.kommersant.ru/doc/444849 ; `[ALU]` https://aviationlessonsunlearned.squarespace.com/blog/aircraft-accidents-and-lessons-unlearned-lxiv-delta-airlines-flight-1141 ; `[FA-154]` https://www.forumavia.ru/t/176201/ ; `[TI-KNEE]` https://www.techinsider.ru/weapon/1577889-zachem-piloty-prikalyvayut-listy-bumagi-k-kolenyam/ ; `[LOCK]` http://lockon.spb.ru/take_off.html ; `[ALET]` http://tc-alet.ru/Produksia6.html ; `[KAT]` https://katalog-rek.ru/catalog/228/1156/ ; `[STUDOPEDIA]` https://studopedia.org/8-37118.html ; `[3NET]` http://3-net.ru/sign/sign-457575.php ; `[CORE]` https://core.ac.uk/download/83144451.pdf ; `[EVG]` https://www.evergreenmuseum.org/?p=106996 ; `[JAL]` https://jalopnik.com/keeping-stealth-stealthy-the-f-117s-secret-life-at-ton-1747371730 ; `[FM1]` da dossier 23.

**Calcoli:** due programmi Python miei, passo 1/60 s, nella cartella temporanea della sessione, non nel progetto; le ipotesi stanno accanto a ogni tabella.
