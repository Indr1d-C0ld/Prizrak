# D4 — Contromisure

*Versione 0.83.0, 11/11/2026; riletto alla 0.104.0 (15/12/2026). Regola `contromisure_083` (A1, §A1.3.8). Codice: `engine/app/contromisure.*`,
`volo_contromisure.cpp`; dati: `data/sensori/contromisure.toml`. Per chi gioca: volume 1, capitolo 10, §10.12.*

## D4.1 Cosa simula

Bengala e chaff come oggetti del mondo, di chiunque li lanci (il Prizrak e i caccia NATO); che cosa fanno ai cercatori
infrarossi e ai radar del gioco; il disturbatore di bordo; l'avvisatore di lancio; e chi le vede. Due idee reggono tutto:

- **Niente dadi dove basta la geometria** (dossier 31 §6.3). Il bengala porta via un cercatore perché nel suo campo e nella
  sua banda pesa più del bersaglio, e conta quando e da dove lo si lancia. Il chaff inganna chi guarda in distanza e non chi
  filtra in Doppler. Le sole estrazioni dal seme sono il rifiuto dei cercatori di classe III e la riuscita d'un ciclo del
  disturbatore.
- **Ogni contromisura è anche un segnale** (31 §6.6). La nube è un'eco nuova, il bengala una luce, il disturbo
  un'emissione: entrano nella stessa catena di chi vede che cosa degli altri sensori, fra le prove e nel debriefing.

Il livello è quello di gioco del piano (07 §2): baricentro d'intensità, RCS della nube, rapporto fra disturbo e segnale come
soglia. Nessuna tecnica di disturbo è descritta oltre il nome e l'effetto, nessun cercatore oltre la sua classe.

## D4.2 Stato

*Nel gioco* dalla 0.83.0, dietro la regola `contromisure_083` (spenta per i nastri < 0.83: lì chaff e bengala scalano le
cartucce e basta, come alla 0.82.1). *Non nel gioco:* un disturbatore infrarosso (non c'era su aerei tattici sovietici: 31
§6.5); il contenitore di disturbo delle radio civili (catalogo E11); le contromisure delle difese e degli aerei del Patto
(nodo 84); il disturbo di rumore da aerei di scorta
(dalla 0.101.0 c'è quello dei Mi-8PPA in orbita sui radar di scoperta: capitolo C5, §C5.3.11).

## D4.3 Il modello

### D4.3.1 Il bengala nel mondo

Un punto materiale: esce a `espulsione` m/s nella direzione del lanciatore (per il Prizrak verso l'alto, dal dorso, una
cartuccia a sinistra e una a destra; per i caccia NATO verso il basso), poi resistenza di corpo tozzo e gravità:

```
m(t) = massa − composizione · min(t / durata, 1)
a    = −½ · ρ(z) · (Cd·A) · |v| · v / m(t)  −  g
I(t) = I₀ · min(t / salita, 1) · (1 − 0,4 · min(z / 12 000, 1))        per t < durata; poi 0
```

`ρ` dall'atmosfera tipo, `I` in W/sr nella banda 3–5 µm. Sopra la sua quota massima la cartuccia è spesa e non si accende.
Un bengala che tocca terra prima della fine della combustione è un evento «a terra acceso» (§D4.3.7).

### D4.3.2 Il cercatore infrarosso contro i bengala

Ogni cercatore infrarosso in volo, nostro (R-73, R-60M) o loro (AIM-9L/M, Chaparral, Stinger, Redeye), tiene una direzione
in cui guarda. A ogni passo:

1. entrano nel conto le sorgenti dentro il **campo istantaneo** attorno a quella direzione (`campo_deg` del missile): il
   bersaglio, se il cercatore lo vede con la legge di sempre (D3, §D3.3: `E = I·τ/R²` contro la soglia, con Sole, nubi,
   terreno, fondo), e ogni bengala acceso sopra la soglia e non coperto da una nube;
2. ognuna ha un peso: per il bersaglio il suo rapporto segnale/soglia; per un bengala lo stesso rapporto **diviso il
   vantaggio della classe** (1 per la classe I; 2,5 per la II e la III: «il bengala vince se vale 2–3 volte il bersaglio»);
3. la **classe III** scarta ogni bengala con probabilità `p_rifiuto`: un'estrazione dal seme per missile e per bengala;
4. il cercatore guarda il **baricentro**: `dir = Σ wᵢ·dirᵢ / |…|`, e il missile guida sul punto `Σ wᵢ·posᵢ / Σ wᵢ`;
5. se il bersaglio non è più nel campo attorno al baricentro il missile è **portato via**. Quando i bengala si spengono e
   nel campo non c'è niente resta a guardare dov'era; se il bersaglio ci rientra lo riprende, se no dopo la memoria
   dell'arma è perso e va dritto.

La spoletta lavora sempre sull'aereo vero. Senza bengala in mezzo il cercatore segue il bersaglio come alla 0.82.1.

Da qui escono, senza regole apposta: di fianco il bengala si stacca in fretta e porta via il missile; **in coda e di fronte
sta sulla linea fra il missile e l'aereo**, che resta nel campo, e serve solo se intanto si vira; col postbruciatore il
pennacchio pesa più d'un PPI-26; lanciato nell'ultimo mezzo secondo il missile non ha più tempo d'andarsene; bruciato prima
che il missile parta non serve.

L'**IRST** agganciato su un aereo è trattato come un cercatore di classe II: se un bengala altrui pesa più dell'aereo
(diviso 2,5) e se n'è staccato di più di 0,4° restando nel campo d'aggancio, l'aggancio è perso sul bengala.

### D4.3.3 La nube di chaff

Un oggetto con posizione, velocità e un'eco per banda:

```
v  → vento(z) con costante di tempo τ = 0,3 s;  v_z → −0,3 m/s
σ(f, t) = σ(f) · min(t / fioritura, 1) · exp(−t / dispersione)
```

`σ(f)` si interpola fra le bande del file come le firme (in dB e in log f). **Non c'è altro codice sui radar:** la nube è
messa fra gli echi del cielo di quel passo (id 300–399), e il modello radar che c'è (C1–C3) fa il resto:

- **la cella**: un'eco più forte nella stessa cella di distanza, azimut ed elevazione del bersaglio lo copre (C2), e la
  traccia M su N cade. Dalla 0.83 anche i radar **in inseguimento** hanno la cella, per le sole nubi;
- **il notch**: ferma nell'aria, la nube ha la velocità radiale del vento. Un radar con filtro Doppler (MTI, Doppler a
  impulsi, onda continua) non la vede, salvo nel primo istante, quando ha ancora la velocità dell'aereo, o col vento sopra
  la sua velocità cieca. Un radar a impulsi senza filtro la vede sempre;
- l'onda continua non ha cella di distanza: per lei conta solo la cella Doppler, dove la nube non è.

### D4.3.4 Il disturbatore

Classe «Gardeniya» (dossier 02 §4.2, §7): un **ripetitore d'inganno**. Tre stati dal selettore DISTURBO: spento; attesa (si
scalda in `riscaldamento` s e non emette); inganno. In inganno **emette solo quando un radar in banda lo aggancia**: i radar
di tiro in inseguimento su di lui e i radar dei caccia che ne hanno la traccia. Fuori banda non sente e non ripete.

Per ogni radar ripetuto, il rapporto fra disturbo e segnale (06 §6.4, autoprotezione, J/S grezzo del ripetitore):

```
J/S = ERP_j · 4π · R² / (P_t · G_t · σ)          R_bt = √( soglia · P_t · G_t · σ / (ERP_j · 4π) )
```

e una macchina a stati (06 §6.3): a ogni ciclo la cattura riesce con probabilità `1 / (1 + exp(−(J/S − soglia) / larghezza))`
(in dB; un'estrazione dal seme per radar e per ciclo). Se riesce: `trascina` secondi di trascinamento (il radar tiene
ancora), poi l'**aggancio è rotto** per il tempo di riacquisizione di quel radar (estratto fra i suoi due estremi), poi si
ricomincia. Se non riesce il radar resiste per `riprova` secondi. Sotto la soglia è il **burn-through**: `R_bt ∝ √σ`, stealth
e disturbo si sommano. Spento a metà d'un trascinamento, il trascinamento non finisce.

Con l'aggancio rotto: un semiattivo non ha più l'eco, un comando non ha più il bersaglio, un caccia non può lanciare il
semiattivo. **Ma chi punta la sorgente del disturbo** (`home_on_jam` del file) **tiene lo stesso finché il disturbatore è
in inganno**: per lui il disturbo è un bersaglio migliore (06 §6.5). Se il disturbatore si spegne durante una rottura, anche
lui resta senza niente finché il radar non riaggancia.

### D4.3.5 L'avvisatore di lancio

Classe «Mak-UL» (02 §4.4: c'era sul Su-24M [A]; i numeri sono STIMA). Infrarosso, sul dorso, guarda indietro: vede la
**fiamma d'un motore a razzo che brucia** entro `portata`, entro `coda_deg` dall'asse di coda, sopra `el_min_deg` negli
assi dell'aereo, con la linea di vista libera da terreno e nubi. Dopo `ritardo` s accende la spia ПУСК per `tiene` s dopo
l'ultima fiamma, dice il quadrante (in coda, a destra, a sinistra) e la voce dice «LANCIO». **Non vede** un missile a motore
spento, un lancio davanti o sotto la pancia, un cannone. **Falsi allarmi:** il bengala d'un altro aereo nel campo
(PROPOSTA DI GIOCO dichiarata); il dossier non ne sostiene altri (Sole, incendi), e non ce ne sono.

### D4.3.6 Programmi, cartucce, comandi

Le cartucce sono quelle del carico (2 × 30 al massimo: BVP-30-26M, 02 §7). SALVA dice quante per salva (1, 2, 4, 8), a 0,1 s
l'una dall'altra. PROGR. dice quante salve e ogni quanto: 1 una; 2 due a 2 s; 3 quattro a 1 s; 4 otto a 0,5 s. LANCIO (e il
tasto, bit 60 del nastro) fa partire il programma con chaff e bengala insieme; i tasti 3 e 4 della manetta una salva d'un
tipo solo, subito. In PROGR. 4, all'avviso di lancio, una salva di soli bengala parte da sé (sul MiG-29 il programma lo
sceglie la direzione della minaccia: 02 §4.4 [M]). A terra i lanciatori sono bloccati.

### D4.3.7 Chi le vede

| Che cosa | Chi | Regola | Grado della prova |
|---|---|---|---|
| Bengala | batterie, pezzi in posizione, caccia NATO in aria | entro 30 km di notte (non oltre due volte la visibilità), entro 5 km di giorno (la scia), linea di vista libera da terreno e nubi. Una volta per bengala, mezzo secondo dopo l'accensione | 2, e allerta |
| Bengala a terra acceso | chi indaga | se la cella ha un combustibile (E1) e non piove si accende, e il fronte lo porta il modello degli incendi | 2 |
| Nube di chaff | i radar che ne aprono la traccia | la fisica del §D4.3.3, una volta al secondo | 3 |
| Disturbo | il radar ripetuto | vede la striscia nella direzione della traccia | 4 |
| Disturbo | gli ascoltatori | formula a una via (C5, §C5.3.7) con l'ERP del disturbatore; riconosciuto dopo il loro tempo | 4 |

### D4.3.8 Le contromisure dei caccia NATO

Un caccia NATO che ha visto arrivare un missile del Prizrak (D3; E4, §E4.9.4) e lo ha a meno di `entro_m` lancia un
bengala e un chaff ogni `fra_lanci_s` dalle sue scorte, verso il basso. I bengala agiscono sui nostri R-73 e R-60M come nel
§D4.3.2. Il chaff contro il radar di bordo, che è Doppler, non serve (§D4.3.3): un bersaglio nel notch è già perso senza.

### D4.3.9 Dalla 0.82.1: velocità minima di guida e soffio (catalogo D56)

- **Velocità minima.** A motore spento e sotto Mach `v_min_mach` un missile non guida più e va dritto. Vale per i
  missili NATO del nodo 82, per i nostri aria-aria, e per il volo di previsione delle zone di lancio (D3), che così non
  promette un colpo a cui il missile arriverebbe fermo. Non vale per il MIM-23B, rimasto com'era.
- **Soffio.** A pari picco conta la durata (dossier 16 §2.5): la soglia è una coppia pressione–impulso. Nel gioco il picco
  si valuta alla distanza `d · [1 + (3175 / W)²]^(1/6)`, il fattore di Jarrett (16 §2.6), con W in kg di TNT. Una testata da
  pochi chili a 4 m non «rompe» più l'aereo col soffio; una da centinaia a dieci metri sì. Le schegge non cambiano.

## D4.4 Parametri

Da `data/sensori/contromisure.toml`.

| Parametro | Valore | Fonte | Natura |
|---|---|---|---|
| PPI-26: massa, composizione, durata, quota | 84 g, 50 g, 3,5 s, ≤ 12 km | 31 §6.2 `[YUGO-PPI]` | [A] versione serba, [M] |
| PPI-26: intensità media 3–5 µm | 2500 W/sr | 31 §6.2 | CALCOLO da efficienza [M] |
| MJU-7 / M206: intensità, durata | 12 500 / 7000 W/sr; 5,0 / 4,5 s | 31 §6.2 | [B] |
| Salita, espulsione, Cd·A | 0,15 s; 30 m/s; 5,6 cm² (PPI-26) | 31 §6.2, 06 §6.7 | STIMA [B] |
| Meno intensità in quota | −40% a 12 km | 31 §6.2 | STIMA |
| Vantaggio per classe | 1 / 2,5 / 2,5 | 31 §6.3 | STIMA |
| Rifiuto della classe III (AIM-9M) | 0,8 | 06 §6.7 | STIMA [B] |
| Classi: Redeye I; AIM-9L, Chaparral, Stinger, R-73, R-60M II; AIM-9M III | | 31 §6.3 | [M] |
| Classi del Patto (dalla 0.84): Strela-2M e R-13M I; Strela-3, Igla-1, Strela-10M2 II | | 32 §3.4–§3.5 | [M] i cercatori, STIMA le classi salvo lo Strela-2M |
| PPR-26: eco | 500 m² a 3 GHz, 50 m² a 10 GHz | 31 §6.4 | STIMA [B] |
| RR-170: eco | il triplo | 31 §6.4 | STIMA [B] |
| Fioritura, τ, caduta | 0,3 s; 0,3 s; 0,3 m/s | 06 §6.6, 31 §6.4 | [M], [B], [A] |
| Dispersione, fine | 240 s; 900 s | — | STIMA |
| Disturbatore: banda | 8–12 GHz | 02 §4.2 («3 cm» [M]) | STIMA |
| Disturbatore: ERP | 200 W | 02 §4.2 (Siren' ~20 W [B]) | STIMA |
| Riscaldamento, trascinamento, riprova, larghezza | 60 s; 3 s; 5 s; 3 dB | 06 §6.3 | STIMA |
| Soglia di cattura e riacquisizione | APG-63 10 dB, 2–4 s; AWG-12 6 dB, 3–6 s; APQ-120 0 dB, 5–10 s; HPI 8 dB, 3–6 s; TTR 6 dB, 4–8 s; gli altri 0 dB, 2–10 s | 06 §6.3 (0–10 dB, 2–10 s) | STIMA |
| Home-on-jam | MIM-23B, AIM-7F, AIM-7M, MIM-104A, MIM-14B | 06 §6.5 [B]; Nike: TTR in angolo, TRR in distanza [M] | [B] |
| Avvisatore: portata, campo, ritardo, tiene | 9 km; 100° dalla coda, sopra −20°; 0,5 s; 4 s | 02 §7 («8–10 km in coda») | STIMA |
| Bengala visto | 30 km di notte, 5 km di giorno | 31 §6.6, 16 §10.2 | PROPOSTA DI GIOCO |
| Programmi | 1 / 2 a 2 s / 4 a 1 s / 8 a 0,5 s | — | PROPOSTA DI GIOCO |
| Caccia NATO: scorte | F-15 e F-4: 30 bengala, 60 chaff | ALE-40: 30 celle di chaff o 15 di bengala per lanciatore [M] | STIMA |
| Velocità minima di guida | Mach 1,0 | — | STIMA |
| Jarrett | 3175 kg | 16 §2.6 [M], misurato sugli edifici | STIMA per un aereo |

## D4.5 Cosa si sente in gioco

**Che cosa funziona contro che cosa.**

| Minaccia | Guida | Bengala | Chaff | Disturbatore |
|---|---|---|---|---|
| AIM-9L (F-4, F-16, gli F-15 di Soesterberg), Chaparral, Stinger | infrarossa, classe II | **sì** di fianco; in coda e di fronte solo virando; col postbruciatore acceso di fianco e in coda no | — | — |
| AIM-9M (gli F-15 di Bitburg) | infrarossa, classe III | **una volta su cinque** per bengala | — | — |
| Redeye | infrarossa, classe I, solo di coda | **sì** | — | — |
| AIM-7F, AIM-7M (F-15, radar Doppler APG-63) | semiattiva | — | no | no: il missile punta il disturbo. Sì solo spegnendolo ad aggancio rotto, finché il radar non riaggancia |
| Il radar a impulsi dell'F-4F (APQ-120; niente missili radar) | — | — | **sì**: la nube copre l'aereo nella cella, e perde la traccia | **sì**: aggancio rotto per due terzi del tempo |
| Sky Flash (Phantom FGR.2, AWG-12) | semiattiva | — | no | **sì**: l'aggancio rotto gli toglie l'eco |
| MIM-23B I-HAWK (onda continua, banda X) | semiattiva | — | no: la nube è nel notch | no: punta il disturbo |
| Nike Hercules (inseguimento a impulsi, banda X) | comando | — | **sì** | no: angolo sul disturbo, distanza dall'altro radar |
| Patriot (banda C, Doppler) | comando | — | no | no: fuori banda |
| Roland, Gepard (15–16 GHz, Doppler) | comando, cannone | — | no | no: fuori banda |
| Radar di sorveglianza con MTI | — | — | li inganna poco: la vedono solo col vento forte o nel primo istante | non nasconde |

Il disturbatore serve quindi contro lo Sky Flash e il radar degli F-4F, e **si paga sempre**: chi lo ha addosso sa in
che direzione siete (le stazioni d'ascolto lo sentono solo da pochi chilometri: C5, §C5.3.8). I bengala sono il mezzo migliore contro i missili a corto raggio, e di notte
si vedono a trenta chilometri. Il chaff serve contro i radar vecchi.

## D4.6 Limiti noti

- Il bengala è un punto con un'intensità: niente spettro a due bande, niente cinematica nel rifiuto della classe III (solo
  la probabilità del dossier).
- Il cercatore sul lanciatore, prima del lancio, non vede i bengala: un bengala non impedisce l'aggancio, lo rompe in volo.
- Il disturbatore è un solo modo «inganno»: non si distinguono distanza, velocità e angolo; non fa false tracce; ha un
  solo J/S per radar, senza lobi laterali.
- Gli avvisatori radar dei caccia NATO non sentono il disturbatore; le stazioni d'ascolto solo da 3–4 km.
- Le batterie non cambiano bersaglio se disturbate; l'I-HAWK e gli altri con home-on-jam continuano come se niente fosse
  finché il disturbatore emette. Il cambio di modo c'è per il Roland (ottica, dalla 0.82) e per chi punta il disturbo.
- La nube non ha un volume: è un punto con un'eco che cala nel tempo.
- L'avvisatore non ha falsi allarmi dal Sole e dagli incendi. Non c'è un guasto suo fra quelli dell'avionica.
- I caccia NATO lanciano contromisure solo col missile visto, non all'aggancio. Gli aerei del calendario non ne hanno.
- Alla 0.83 le difese del Patto non c'erano. Dalla 0.84.0 le loro armi, quando sparano al Prizrak, ricevono i nostri bengala
  e il disturbatore come quelle della NATO (`volo_patto.cpp:141`, `volo_nato.cpp:140–144`), e `contromisure.toml` dà la classe
  dei loro cercatori: Strela-2M e R-13M classe I; Strela-3, Igla-1 e Strela-10M2 classe II (STIMA).
- La velocità minima di guida e il soffio con la durata non valgono per il MIM-23B.

## D4.7 Casi di prova

Da `engine/test/prove_contromisure.cpp` e `prove_contromisure_volo.cpp` (si leggono con `-s`).

| Caso | Esito |
|---|---|
| PPI-26 lanciato a 250 m/s a 3000 m | a 1 s va a 136 m/s, a 2 s a 87; intensità massima 2250 W/sr; spento a 3,5 s |
| PPI-26 a terra acceso, se lanciato sotto | verso l'alto in volo livellato: mai; verso il basso: 80 m; verso l'alto scendendo a 40 m/s: 50 m; MJU-7 verso il basso: 160 m |
| AIM-9L di fianco da 3,5 km, tre PPI-26 | portato via, passa a 327 m; col postbruciatore: a segno |
| AIM-9L in coda da 3,5 km, tre PPI-26 | dritto: a segno (6 m); virando a 5 g: portato via (580 m) |
| AIM-9L di fronte, col postbruciatore | senza bengala a segno; con tre PPI-26 portato via |
| AIM-9L di fianco da 4,5 km, un PPI-26 a t secondi dal lancio (a segno a 7,2 s) | portato via da 0 a 6,5 s (passa da 1013 a 31 m); a 7,0 s scoppia a 6 m; a −5 s (bruciato prima) a segno |
| Redeye da sotto e dietro | senza bengala a segno; con tre PPI-26 portato via (523 m) |
| AIM-9M di fianco, un PPI-26, 40 semi | portato via 10 volte |
| R-73 e R-60M di fianco a un caccia da 2,5 km, MJU-7 | senza: 0,8 e 4,4 m; con: 258 e 108 m; col postbruciatore 66 e 22 m |
| Traccia tenuta per 7 s con una nube ogni 0,5 s, senza → con chaff | impulsi (TTR Nike) 100% → 50%; Doppler (Patriot) 100% → 100%; onda continua (HPI) 100% → 100% |
| APQ-120 a 20 km sul Prizrak (0,05 m²) | J/S 49 dB; aggancio rotto per il 70% del tempo, 6 volte in un minuto |
| Burn-through dell'APQ-120 | 69 m con 0,05 m²; 2175 m con 50 m² (√1000 volte) |
| Patriot (5,5 GHz) | mai ripetuto, mai rotto |
| Soffio dell'AIM-9L a segno di fianco, 12 semi | abbattuto 12 volte alla 0.82.1, 5 con la regola (le schegge) |
| AIM-9L in coda da 9 km a 3000 m | rallenta sotto Mach 1 e non guida più: passa a 2,4 km |
| Nel volo: disturbatore contro l'I-HAWK, 90 s | 30 s d'emissione, 7 agganci rotti, la batteria resta «pronta al lancio» |

## D4.8 Fonti

Dossier 31 §6 (bengala, classi, chaff, chi le vede) e §4.6 (incendio); 06 §6.3–§6.7 (inganno, J/S, home-on-jam, chaff,
bengala); 02 §4.2, §4.4, §7 (Gardeniya, lanciatori, Mak-UL, dotazione del Prizrak); 16 §2.5–§2.6 (durata del soffio,
Jarrett). Ricerca del nodo 83 (voce Q5 del catalogo): per il Mak-UL né campo né portata pubblicati; per l'ALE-40 il numero
delle celle.
