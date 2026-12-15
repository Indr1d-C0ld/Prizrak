# D3 — Aria-aria: missili, cercatori, zone di lancio

*Volume 2, riferimento tecnico. Scritto alla 0.81.0 (10/11/2026, nodo 81, regola `aria_aria_081`). Fonti: dossier 29 §2, §4, §12, §13 e §15,
33 §3.3–§3.6, 17 §1.2, 06 §5, 16 §2.12; `docs/08_progetto_puntamento_e_cannone.md` §3.1–§3.6, §5.1–§5.6, §6, §7. Codice in
`engine/app/aria_aria.{hpp,cpp}` (le regole, senza stato del volo), `engine/app/volo_aria_aria.cpp` (nel volo), `engine/nucleo/src/armi.cpp`
(il volo del missile, capitolo D1). Dati in `data/armi/{r27r,r73,r60m}.toml` e `data/sensori/aria_aria.toml`. Nel volume 1: §9.17.*

*Prizrak è un gioco. Questo capitolo descrive come il gioco fa comportare tre missili, al livello che il progetto dichiara
(`docs/07` §2): un punto materiale con spinta e resistenza, la navigazione proporzionale semplice che c'è per tutte le armi guidate, soglie
e tempi dei dossier. Non c'è il modello di un cercatore, di una spoletta o di una testata, e dove un numero non è pubblico è scritto
STIMA. Niente di qui descrive un sistema vero meglio di quanto serva a farlo comportare nel gioco.*

## D3.1 Cosa simula

Tre missili aria-aria che il Prizrak porta nelle baie: l'**R-27R**, medio, a guida semiattiva, dalla baia principale; l'**R-73** e
l'**R-60M**, corti, all'infrarosso, dalle baie laterali. Per ognuno: il volo, il cercatore che aggancia **prima** del lancio, il lancio
dalla baia, la zona di lancio che l'HUD mostra, e che cosa succede all'aereo colpito. L'**R-13M** resta nei dati ma non nel carico.

## D3.2 Stato

*Nel gioco* dalla 0.81.0. Con la regola `aria_aria_081` spenta (nastri di prima della 0.81) i tre missili sono nel carico ma dicono
«NON ANCORA COLLEGATA», come alla 0.80. Arrivati dopo: le armi e la reazione dei caccia NATO e l'esito sui caccia della reazione e
sugli E-3 in orbita, che cadono o rientrano danneggiati (0.82.0, regola `nato_082`; §«Aggiunta della 0.82.0»); le contromisure,
anche dei caccia NATO contro i nostri missili (0.83.0, capitolo D4). Riletto alla 0.104.0 (15/12/2026). Mancano ancora, e sono
dichiarate: le porte laterali e il trapezio nel modello tridimensionale dell'aereo.

## D3.3 Il modello

### D3.3.1 Il volo del missile

È quello di ogni arma del capitolo D1: punto materiale a tre gradi di libertà, RK4 a 1/120 s, resistenza `q·A·Cd(Mach)` sull'aria del
meteo, spinta a fasi, massa che cala col propellente. A motore acceso il coefficiente di resistenza scende di `cd_motore_acceso` (manca la
scia di fondo). La guida è la **navigazione proporzionale** del D1 (§D1.3.5): un'accelerazione perpendicolare alla velocità,
proporzionale alla velocità di chiusura e alla rotazione della linea di mira, con la costante `navigazione` e il limite `g_max`, più la
gravità. Dal nodo 81 la portanza **costa**: con `finezza_max` la resistenza indotta cresce col quadrato della portanza chiesta (polare
parabolica, la stessa della KAB-500L), così virare stretto e reggersi lenti tolgono velocità.

Il missile guida solo se ha un **riferimento**: il punto che il suo cercatore tiene in quel passo. Lo dà il volo (§D3.3.3 e §D3.3.4), non
il motore balistico. Senza riferimento va dritto. Le guide `banderuola`, `comando_vista`, `comando_sar` e gli `[[stadi]]` restano lette e
senza comportamento.

### D3.3.2 Il lancio

| Missile | Da dove | Come | Tempi |
|---|---|---|---|
| R-73, R-60M | baia laterale, **trapezio a rotaia** | la porta si apre, il trapezio porta il missile nel flusso, il cercatore aggancia sulla rotaia, il motore si accende lì | porta 0,5 s, uscita 0,7 s; rientro 0,9 s e chiusura 0,5 s; rientra 0,3 s dopo il lancio |
| R-27R | baia principale, **eiettore AKU-470** | le baie si aprono, l'eiettore spinge il missile in basso, il motore si accende sotto l'aereo | baie 2,5 s; espulsione a 6 m/s; accensione 0,3 s dopo; baie chiuse 1 s dopo |

**Il trapezio a rotaia è una finzione dichiarata.** Nessun aereo sovietico portava missili su un trapezio dentro una baia: è parte
dell'aereo inventato, sul precedente reale delle baie laterali dell'F-22. L'AKU-470 invece è vero, ed è il motivo per cui l'R-27R è il solo
medio nel carico. L'R-13M chiederebbe al trapezio anche il freon per il suo cercatore: un'invenzione in più, quindi resta fuori.

Il trapezio è una macchina a sei stati (dentro, porta che apre, esce, fuori, rientra, porta che chiude). Finché non è «dentro» la porta è
aperta e la firma radar ha la configurazione `porta_laterale` (§D3.4). Può guastarsi a ogni uscita: lento (tempi per tre), bloccato dentro,
bloccato fuori.

I limiti di lancio sono quelli della baia (inclinazione ≤ 30°, Mach ≤ 1,2) più quelli del missile: carico dell'aereo (R-60M 7 g, R-27R
5 g, R-73 8 g), velocità di rollio per l'R-27R (< 50°/s), quote del bersaglio dichiarate.

### D3.3.3 Il cercatore infrarosso (R-73, R-60M)

È la stessa legge di contrasto dell'IRST (§C4.3.9): il segnale è `E = I·e^(−β·R)/R²`, con `I` l'intensità dell'aereo verso chi guarda
(dalla tabella della firma infrarossa, per aspetto, regime e Mach), `β` l'estinzione dell'aria lungo la linea e `R` la distanza. Il
cercatore vede se `E` supera una soglia, **tarata sulla portata d'aggancio in coda** del missile (`portata_coda_km`, STIMA) nelle
condizioni di riferimento dell'IRST. Contro il terreno caldo (linea di mira sotto l'orizzonte) la soglia sale di `fondo_terra`. Non vede
attraverso una nube o il terreno, e non vede entro `sole_deg` dal Sole.

**Prima del lancio** il cercatore guarda dove gli dicono: il bersaglio designato (IRST o radar), l'anello del casco in ШЛЕМ, l'asse in
Фи0. Aggancia l'aereo più vicino a quella direzione, dentro il suo campo istantaneo (`campo_deg`) e dentro il limite fuori asse del
missile (R-73 ±45°, R-60M ±17°), dopo `aggancio_s`. Poi lo tiene da sé, finché resta nel limite fuori asse, la linea di mira non corre
più della sua velocità d'inseguimento (R-73 60°/s, R-60M 35°/s) e lo vede. L'R-60M agganciato dal casco vuole il bersaglio nell'anello
fino al lancio. **Dopo il lancio** vale lo stesso, dall'asse del missile e fino al giroscopio (R-73 ±75°): se non vede per mezzo secondo
ha perso il bersaglio, e non riaggancia.

### D3.3.4 L'illuminazione (R-27R)

L'R-27R vero vola prima a inerzia con correzioni radio e poi a guida semiattiva sul riflesso del radar del caccia. Nel gioco è una
condizione sola: il missile ha il riferimento finché il **radar di bordo è in РНП su quell'aereo ed emette**. Se il radar si spegne, va in
memoria (bersaglio nella tacca Doppler, coperto dal terreno, fuori dai limiti dell'antenna) o passa a un altro bersaglio, il missile resta
senza illuminazione; se torna entro `memoria_s` (2 s) riprende, oltre va dritto. Non si lancia senza РНП, né col bersaglio oltre ±50°
dall'asse. Chi è illuminato è annotato (`illuminati_dal_radar`): dalla 0.82.0 lo legge l'avvisatore del caccia NATO illuminato (capitolo C5,
§C5.3.6; E4).

**La porta 1** (*dalla 0.95.0*, regola `errore_095`; capitolo E4, §E4.15.1; volume 1, §9.17.8 e §10.17). A ogni passo, finché il missile non ha già cambiato bersaglio e non l'ha perso, `VoloProva::porta_uno_nostra` (chiamata in `riferimento_aria`) guarda se un volo civile del calendario in aria sta, insieme al bersaglio, nella **cella** del radar di bordo che illumina (R-27R: stesso intervallo di distanza entro 300 m, di traverso entro distanza × 3°, al più 1500 m; STIMA) o nel **campo** del cercatore infrarosso (R-73, R-60M: 2,5° interi intorno all'asse del missile, entro 8 km; STIMA). Se c'è, il cercatore lo prende con probabilità 0,5 (PROPOSTA DI GIOCO), estratta una volta per missile e civile dal seme della sortita. Cambia solo chi il cercatore segue: la navigazione proporzionale, i limiti e la spoletta restano quelli del missile, e la spoletta lavora sull'aereo nuovo. Il registro scrive «R-73 N. 1: IL CERCATORE HA PRESO UN ALTRO AEREO». Senza civili nella cella o nel campo non si estrae niente, e il volo è quello di prima bit per bit. Un civile colpito da un'arma nostra vale voto 1 e carriera chiusa (capitolo E5, §E5.3.20).

### D3.3.5 La zona di lancio

Dр макс, Dр2 макс e Dр мин **non sono tabelle**: si misurano facendo volare il missile del gioco, come l'indice di sgancio fa con la bomba
e la mira del cannone col proietto. Il calcolatore prende dov'è il lanciatore, la velocità dell'aereo, la direzione e la velocità del
bersaglio designato, e cerca per bisezione:

- **Dр макс**: la distanza più grande da cui il missile arriva, contro un bersaglio che va dritto;
- **Dр2 макс**: la stessa, contro un bersaglio che dal lancio vira via a 6 g in orizzontale finché non ha il missile in coda;
- **Dр мин**: la più piccola da cui arriva con la spoletta armata.

«Arriva» vuol dire che la spoletta di prossimità scatta prima dell'autodistruzione. La zona sta sempre **dentro i limiti dichiarati** del
missile (`portata_min_m`, `portata_max_m`): se il missile del gioco andrebbe più lontano, la zona si ferma alla massima dichiarata. Ogni
volo di previsione è un passo della simulazione: una zona costa 20–40 passi, e si rifà ogni secondo. Serve la **distanza** del
designato (radar, o telemetro dell'IRST entro 3 km): senza distanza non c'è zona, e ПР vuol dire solo «il cercatore vede».

La velocità del bersaglio viene dal radar; con l'IRST si stima dalla posizione di un secondo prima.

**ПР** (stato, deciso nel passo): cercatore agganciato (o radar in РНП dentro ±50°), nessun limite di lancio superato, distanza fra Dр мин e
Dр макс. **ОТВ**: distanza sotto Dр мин. Il lancio fuori zona, col cercatore agganciato, si può fare e l'Ekran lo scrive.

### D3.3.6 L'esito sull'aereo

Quando la spoletta scatta, la distanza `d` dallo scoppio decide, con un numero estratto dal seme della sortita e dal numero del missile:

- `d ≤ letale_m`: l'aereo **cade**;
- fra `letale_m` e 1,2 volte il raggio della spoletta: cade con probabilità che scende a zero in modo lineare, se no è **danneggiato**;
- se la spoletta non scatta: **mancato**.

Sui «grandi» (trasporti, rifornitori, E-3) la probabilità di caduta è moltiplicata per `fattore_grandi`. Un volo del calendario abbattuto
cade davvero (come dal nodo 79 col cannone); danneggiato, dichiara l'emergenza (7700) e continua il suo piano. I resti del missile
arrivano sempre a terra.

## D3.4 Parametri

| Parametro | R-27R | R-73 | R-60M | Natura |
|---|---|---|---|---|
| Massa al lancio / a vuoto (kg) | 253 / 183 | 105 / 79 | 44 / 33,5 | [A], [A], [M]; il propellente [B] e STIMA |
| Spinta | 28,6 kN per 6 s | 8,8 kN per 6,8 s | 11 kN per 1 s, poi 6,75 kN per 2 s | STIMA; R-27R tarato alla 0.81 (B5): 6 s e 70 kg [B] |
| Resistenza | tabella comune dei missili, −0,15 a motore acceso | tabella comune | tabella comune | STIMA [B] (29 §2) |
| `navigazione`, `g_max` | 4; 25 g | 4; 40 g | 4; 45 g | 4 è STIMA; 40 g [M]; 42–47 g [M]; 25 g STIMA |
| `finezza_max` | 5 | 5 | 5 | STIMA (0.81) |
| Limite fuori asse alla designazione | ±50° [M] | ±45° [A] | ±17° [B] | dai dossier |
| Giroscopio in volo | 50° (STIMA) | 75° [A] | 35° (STIMA) | |
| Inseguimento | — | 60°/s [M] | 35°/s [M] | |
| Portata d'aggancio in coda | — | 20 km | 10 km | STIMA |
| Campo istantaneo | — | 2,5° | 2° | STIMA (2° in Фи0 [B]) |
| Tempo d'aggancio | subito, dal РНП | 0,3 s | 0,3 s | STIMA («subito» dal casco [B]) |
| Portata dichiarata (m) | 2000–42 500 | 300–30 000 | 200–10 000 | [M], [B], [M] |
| Volo guidato, autodistruzione | 60 s [M] | 40 s (STIMA) | 25 s [M] | |
| Spoletta: raggio, armamento | 12 m, 1 s | 5 m, 0,5 s | 5 m, 0,5 s | STIMA [B] |
| Raggio letale | 10 m (STIMA) | 3,5 m [M]/[A] | 2,5 m (STIMA) | |
| Fattore sui grandi | 0,9 | 0,6 | 0,4 | STIMA |
| Carico dell'aereo al lancio | 5 g [M], rollio < 50°/s [M] | 8 g (STIMA) | 7 g [M] | |
| Fondo scala dell'HUD | 60 km | 20 km | 10 km | PROPOSTA DI GIOCO |

| Lanciatori e zona | Valore | Natura |
|---|---|---|
| Trapezio: porta, uscita, rientro, chiusura | 0,5; 0,7; 0,9; 0,5 s | STIMA [B] (17 §1.2, 29 §13.5) |
| Trapezio: rientro dopo il lancio; rientro da solo senza lancio | 0,3 s; 12 s | STIMA; PROPOSTA DI GIOCO |
| Trapezio: guasto a ogni uscita; lento | 0,5%; ×3 | STIMA |
| Porta laterale aperta: firma | ×7 di lato e da sotto, ×2 di fronte | ×5–10 [B] (dossier 01 §7.9); di fronte STIMA |
| AKU-470: velocità d'espulsione | 6 m/s | STIMA [B] dentro i 5–7 m/s del 29 §13.4: il dato vero non si è trovato |
| Zona: una al secondo; bersaglio che manovra a 6 g; margine 0,97 | | PROPOSTA DI GIOCO e STIMA |
| Memoria senza illuminazione (R-27R); senza vista (infrarossi) | 2 s; 0,5 s | STIMA |

Le portate misurate facendo volare il missile del gioco (bersaglio a 250 m/s, lanciatore a 250 m/s salvo dove detto):

| Missile | Misura | Nel gioco | Tabella |
|---|---|---|---|
| R-27R | Mach massimo, lanciato a 600 m/s a 10 km | 4,4 | 4,5 [M] |
| R-27R | Mach massimo, lanciato a 250 m/s a 10 km; a 1 km | 3,3; 2,7 | (alla 0.80: 2,5) |
| R-27R | Dр макс di fronte a 10 km | 42,5 km (la dichiarata) | 42,5 km [M] |
| R-27R | Dр макс di fronte a 1 km | 36 km | non trovata |
| R-27R | Dр макс in coda a 1 km; a 10 km | 7,8 km; 19,6 km | 7,5 km [M] |
| R-73 | Mach massimo a 5 km | 2,4 | 2,5 [M] |
| R-73 | Dр макс di fronte a 10 km | 30 km (la dichiarata) | 30 km [B] |
| R-73 | Dр макс in coda a 1 km; a 10 km | 4,6 km; 11,6 km | non trovata |
| R-60M | Mach massimo a 5 km | 2,5 | 2,5 [M] |
| R-60M | Dр макс in coda a 500 m; a 12 km | 3,6 km; 9,6 km (rapporto 0,38) | «circa un terzo» [M] |
| R-60M | Dр макс di fronte | 10 km (la dichiarata) | 10 km [M] |
| R-73, R-60M | aggancio del cercatore su un caccia a regime militare: in coda; di fronte | 20 e 10 km; 4,2 e 1,9 km | STIMA |

Di fronte e in basso il missile del gioco arriva più lontano di quanto ci si aspetta da un missile vero: è un punto materiale, e contro
un bersaglio che viene incontro la distanza la fa in buona parte il bersaglio. Per i due infrarossi il limite vero di fronte è il
cercatore (4 e 2 km), non la cinematica.

## D3.5 Cosa si sente in gioco

- **L'infrarosso è zitto ma apre una porta.** Il cercatore aggancia solo col trapezio fuori: circa 3,5 s di porta laterale aperta per
  un lancio, con la firma che sale. Fuori senza lanciare, il trapezio rientra da sé dopo 12 s.
- **In coda si vede lontano, di fronte no.** Lo stesso aereo che l'R-73 aggancia a 20 km da dietro, di fronte lo aggancia a 4.
- **L'R-27R si paga in emissione.** Vuole il radar in РНП dal lancio all'impatto: mezzo minuto di aggancio che ogni ascoltatore sente.
  Spegnere il radar o perdere il bersaglio nella tacca Doppler butta via il missile.
- **La zona si muove con voi.** In quota e veloci è larga, in basso e in coda è stretta: l'R-60M in coda a 500 m arriva a 3,6 km.
- **Abbattere un aereo è il fallimento.** I rottami sono una prova di grado 8, i resti del missile di grado 7: la negabilità se ne va.

## D3.6 Limiti noti

- Il missile è un punto materiale: niente assetto, niente ritardi del pilota automatico, niente angolo d'attacco massimo. La portanza
  costa solo con la polare parabolica.
- La zona assume che il cercatore tenga per tutto il volo e che il bersaglio continui come adesso (o viri via a 6 g): un bersaglio che
  fa altro può farla sbagliare. La velocità del bersaglio con l'IRST è una differenza di posizioni, rumorosa.
- Di fronte e in basso le portate cinematiche sono generose (vedi la tabella).
- L'esito è una probabilità sulla distanza dello scoppio, non un calcolo sui componenti dell'aereo. Fino alla 0.81 i caccia della
  reazione e gli E-3 in orbita non cadevano e il colpo restava scritto come «danneggiato»; dalla 0.82.0 (regola `nato_082`, D49)
  cadono o rientrano danneggiati (`VoloProva::nato_aereo_colpito`).
- Il fattore di firma della porta laterale vale per i due lati insieme: il formato della firma è simmetrico.
- Fino alla 0.81 nessuna contromisura, nessuna manovra evasiva, nessun avvisatore sui caccia NATO. Dalla 0.82.0 il caccia NATO ha
  l'avvisatore radar, vede il missile che gli arriva (o glielo dice l'avvisatore, se è un semiattivo che lo illumina) e rompe al
  traverso (`caccia.cpp:408–447`); dalla 0.83.0 lancia bengala e chaff (D4, §D4.3.8).
- Il motore che non si accende dopo l'espulsione è previsto nei dati e spento.
- Porte laterali e trapezio non sono nel modello tridimensionale dell'aereo: da fuori si vedono solo la fiamma e la scia.

## D3.7 Casi di prova

Sono in `engine/test/prove_aria_aria.cpp` (20 casi). I principali:

| Caso | Che cosa controlla |
|---|---|
| velocità e portata d'ogni missile contro le tabelle | i numeri della tabella del §D3.4 |
| autodistruzione; il cercatore coi suoi limiti | 25, 40 e 60 s; campo, portata per aspetto, fondo, Sole, nube, pioggia |
| il trapezio coi suoi tempi e i suoi guasti | 0,5 + 0,7 s per uscire, 0,9 + 0,5 s per rientrare; lento, bloccato dentro, bloccato fuori |
| i limiti di lancio | armamento, carrello, quota, inclinazione, Mach, carico, rollio |
| le zone di lancio | a Dр макс arriva e al 112% no; a Dр2 макс arriva anche se manovra; sotto Dр мин non arma; il solutore a passi dà gli stessi numeri |
| l'esito sull'aereo | 1 dentro il raggio letale, 0 oltre, 0,5 a metà; i grandi |
| il radar stabilizzato | muso 7° su a 10 000 m: bersaglio alla stessa quota tenuto; limiti dell'antenna dall'asse |
| l'R-73 dal trapezio | tempi, firma, aggancio dall'IRST, zona, ПР, lancio, massa, rientro, esito, stato del teatro |
| ogni sorgente | IRST, radar, casco, Фи0; senza designazione; R-60M ±17° |
| l'R-27R dall'eiettore | РНП, baie, espulsione, accensione, illuminazione fino all'impatto |
| l'R-27R senza illuminazione | radar spento, tacca Doppler, fuori dal cono |
| ПР e ОТВ | oltre la massima, dentro, sotto la minima; un lancio a 0,9 Dр макс arriva |
| il designato unico | bombe bit per bit con la regola accesa e spenta |
| un volo del calendario colpito | cade, prove, debriefing, negabilità |
| HUD e pagina ARMA | nelle zone, senza sovrapposizioni, in ogni stato |
| determinismo e nastro | due corse uguali; un nastro con un lancio rigiocato fedele |
| regola spenta | «NON ANCORA COLLEGATA», come alla 0.80 |

## D3.8 Fonti

Dossier 29 §4 (tabella comune, spinte), §12 (date), §13 (baie, eiettori, tempi), §15 (che cosa manca); 33 §3.3–§3.6 (modi vicini, casco,
aggancio dei cercatori, zone); 17 §1.2 (sequenze di lancio); 06 §5 (contrasto infrarosso); 16 §2.12 (testate a barre). Ricerca in rete del
10/11/2026 (voce Q3 del catalogo): per l'R-27R 6 s di combustione e 70 kg di propellente da un forum [B]; per l'R-73 e per l'AKU-470
niente di affidabile. Il resto è STIMA dichiarata.

## Aggiunta della 0.82.0: i missili aria-aria degli altri

*Nodo 82, regola `nato_082`. Il dettaglio è nel capitolo E4, §E4.9.3 e §E4.9.4.*

I missili aria-aria dei caccia NATO (AIM-9L, AIM-9M, AIM-7F, AIM-7M, Sky Flash) volano con lo stesso motore di questo capitolo e
sono guidati allo stesso modo, dal riferimento di chi li lancia: l'infrarosso finché `vede_ir` dal missile dice di sì, con la
classe `prizrak` della firma infrarossa e la portata d'aggancio del suo `[[cercatore]]` (`data/scenari/nato_fulda.toml`); il
semiattivo finché il radar del caccia che ha lanciato ha la traccia, con la memoria del suo file (4 s l'AIM-7M, niente l'AIM-7F).
Non hanno una zona di lancio misurata col volo di previsione, come ha il Prizrak: chi lancia guarda la minima e la massima del
file, e la massima cala con la quota (un fattore da 0,4 al suolo a 1 a 9000 m, STIMA). Le chiavi nuove del formato (`aspetto`,
`fumo`, `inganno`, `memoria_s` per i semiattivi, `v_lancio_m_s`) sono in `data/armi/FORMATO.md`. `inganno` è solo un dato per
il nodo 83: alla 0.82 le contromisure non c'erano ancora, da nessuna delle due parti. Dalla 0.83.0 ci sono (capitolo D4).
