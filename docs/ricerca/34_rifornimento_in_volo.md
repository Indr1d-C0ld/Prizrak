# 34 — Rifornimento in volo sovietico a metà anni '80

> Ricerca Q7 del catalogo (`docs/09_catalogo_e_percorso.md`, voce F15, «Tappa 1 bis»). Raccoglie che cosa c'era davvero nel 1986:
> cisterne, contenitore UPAZ, procedura, sonde, addestramento; che cosa ne vede la NATO da ovest; e, separate, le proposte per il
> Prizrak fittizio. Il progetto che ne segue sarà `docs/10`.
>
> Compilato il 10/11/2026. È solo ricerca: codice, `data/`, manuale e gli altri documenti non sono stati toccati. Nessuna funzione
> entra nel gioco per il fatto di essere qui.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una fonte affidabile;
**[B]** fonte debole (blog, forum, fonte di gioco, titolo di notizia) o conflitto tra fonti. **STIMA** = valore del compilatore.
**CALCOLO** = conto fatto qui da dati citati. **PROPOSTA DI GIOCO** = scelta di progetto, mai un fatto.

**Livello di dettaglio.** Quello che serve a far comportare il gioco: date, numeri di cabina, che cosa vede e che cosa fa il pilota.
Niente ingegneria del contenitore né procedure d'impiego oltre a ciò che le fonti pubbliche raccontano.

**Le fonti, in breve.** Nessun manuale di volo (РЛЭ) né istruzione sovietica sul rifornimento è stata trovata. Il grosso viene da:
- la pagina di airwar.ru sull'Il-78 `[AW-IL78]`, che riassume una monografia con ricordi dei veterani del 409° reggimento e il
  contenuto del film didattico sovietico «Иду на контакт» (1989): **[M]**, ma è **una fonte sola** per quasi tutta la procedura;
- la voce di Wikipedia russa sul contenitore `[RUW-UPAZ]`, che cita la pagina del costruttore (NPP «Zvezda»), Butowski
  («Авиация и время» 3/1998) e Shunkov: **[M]**. Gli originali non li ho letti;
- un blog divulgativo `[AS-3]` e una pagina d'un gruppo sociale `[OK-UPAZ]` che ricopiano il testo della «Zvezda»: **[B]**, utili
  solo dove concordano col resto;
- per la fisica del cestello, un rapporto NASA `[NASA-AAR]` e la voce inglese di Wikipedia `[ENW-AAR]`: dati **occidentali**, usati
  per analogia e dichiarati tali.

**Sigle** (elenco completo con indirizzi al §10): `AW-…` = airwar.ru; `RUW-…`/`ENW-…` = Wikipedia russa/inglese; `AS-3` =
avia-simply.ru; `GS-IL78` = GlobalSecurity; `RIA-2020` = RIA Novosti; `SGV` = forum sgvavia.ru; `DCS-FORUM` = forum di DCS World
(**fonte di gioco**); `WOFMD` = scheda del «Su-24M(TZ)».

---

## 1. Sintesi: che cosa cambia per il progetto

1. **Nel 1986 il rifornimento in volo dell'aviazione tattica sovietica era appena nato e raro.** **[M]** L'unico aereo tattico in
   linea con la sonda era il **Su-24M** (coi derivati MR e MP). MiG-31, MiG-25, Su-27, MiG-29 **non** l'avevano in reparto: per
   loro nel 1986 c'erano solo prototipi. Il resto del rifornimento sovietico era cosa dei bombardieri a lungo raggio.
2. **L'Il-78 nel 1986 esiste ma è agli inizi.** **[M]** Primo volo 26/6/1983; prove statali chiuse il 30/6/1984; cinque aerei al
   610° centro d'addestramento di Ivanovo tra il giugno 1984 e il gennaio 1985; i primi due arrivano al 409° reggimento di **Uzin**
   (Ucraina) il **25/6/1986**, primi voli pianificati il 16/7/1986, circa undici aerei a fine anno. I rifornimenti «per davvero»
   (Tu-95MS e Su-24M) cominciano **dal 1987**. Un Il-78 che nel 1986 rifornisce un aereo tattico sopra la RDT **non è documentato**:
   è possibile solo come incarico speciale di un equipaggio del centro di Ivanovo o di collaudo. Portava livrea e marche civili
   dell'Aeroflot **[M]**, cosa che a un aereo segreto fa comodo.
3. **Il Su-24M come cisterna col contenitore UPAZ è coerente col 1986, con una riserva.** Il contenitore («Sakhalin») fu fatto
   apposta per lui, lo sviluppo si chiude nel 1983, il Su-24M entra in servizio nel 1983 con sonda e possibilità di portare il
   contenitore **[M]**. Che i contenitori fossero **nei reparti** dal 1983 lo dice **una sola fonte debole** **[B]**; quali reggimenti
   li usassero davvero nel 1986, e se i Su-24 della RDT (Brand, Großenhain) fossero già della serie M, **non l'ho trovato**.
4. **Il contenitore dà al pilota pochi segnali semplici.** Tre luci colorate in coda al contenitore (rossa, gialla, verde) **[B]**;
   la distanza si tiene «dentro le verdi», il giallo è zona non sicura **[M]**. Il travaso parte **da solo** all'aggancio e si
   ferma da solo alla quantità impostata. Regimi provati: **2–7,5 km di quota, 400–600 km/h**, fuori dalle nubi **[M]**.
5. **La zona al margine orientale del teatro è in piena vista dei radar NATO** (CALCOLO, §7.3): a 2 km di quota e oltre, sopra
   Zeitz–Altenburg, una cisterna si vede dal Döbraberg e dalla Wasserkuppe. Il «basso profilo» reale è **silenzio radio, luci
   minime e sembrare traffico qualunque**, non l'invisibilità. In compenso un aereo a 15–25 m da una cisterna sta nella stessa
   cella radar: da lontano è un'eco sola.
6. **Non sono sostenuti dai dati**: il rifornimento **a bassa quota** (sotto i 2 km), una simbologia di rifornimento **sull'HUD**,
   la procedura sovietica **senza radio**, i tempi d'estensione delle sonde, il diametro del cestello, la massa del contenitore.

---

## 2. Le cisterne nel 1986

### 2.1 Quadro

| Cisterna | Sistema | Che cosa riforniva | Stato nel 1986 | Conf. |
|---|---|---|---|---|
| **3MS-2 / 3MN-2** (e i vecchi M-4-2) | tubo e cestello «Konus», un solo punto in fusoliera | Tu-95 delle varie serie, Tu-142, 3M, Tu-22 | **la cisterna principale** dell'aviazione a lungo raggio; base tipica Engels (1230° reggimento); cede fino a 40 t, 2250 l/min | [M] `[AW-3MS2]` `[AW-IL78]` |
| **Tu-16N** (e Tu-16NN) | lo stesso «Konus» del 3MS, serbatoio più piccolo | i Tu-22 (KD, RD, PD, UD) | in linea dal 1963; fari FR-100 per illuminare la zona dal 1971; striscia rossa sotto la fusoliera come riferimento | [M] `[AW-TU16N]` |
| **Tu-16Z** | **ala-ala** (крыло-крыло), solo sovietico | altri Tu-16 (571 modificati per ricevere) | ancora in uso, soprattutto nell'aviazione navale; 114 cisterne secondo i documenti Tupolev (46 secondo altri) | [M] `[AW-TU16Z]`; uso fino agli anni '90 [B] `[SGV]` |
| **Il-78** | tre contenitori UPAZ-1A: due alari, uno a sinistra in coda | pesanti dal punto di coda, due tattici dai punti alari | **in conversione**: vedi §2.2 | [M] `[AW-IL78]` |
| **Su-24M con UPAZ** | un contenitore sotto la fusoliera | un altro Su-24M | previsto e provato; diffusione reale nel 1986 **incerta** (§2.3) | [M]/[B] |

Numeri d'insieme: stime straniere riportate da `[AW-IL78]` danno, nel 1982, circa **75 cisterne 3M/3MS e 70 Tu-16N** **[B]** (stima
di seconda mano). Sempre secondo `[AW-IL78]`, nel 1982 la flotta delle cisterne aveva circa 1100 «clienti potenziali» **[M]**: le
cisterne bastavano a stento ai bombardieri. È il motivo dichiarato sia dell'Il-78 sia del contenitore da appendere a un aereo
qualunque.

Limite comune delle vecchie cisterne **[M]** `[AW-IL78]`: **un solo ricevitore per volta**; tubo che pendeva molto (17 m di
freccia sul 3MS contro 4,5 m dell'UPAZ) e cestello da **240 kg** (40 kg sull'UPAZ). Nel 1983 un Tu-95 in rifornimento da un 3MS
ebbe il tubo strappato: finì nei motori, l'aereo entrò in stallo profondo, un uomo ferito, radio persa, atterraggio d'emergenza
sopra il peso massimo a circa 360 km/h **[M, una fonte]** `[AW-IL78]`. L'episodio spinse a volere la cisterna nuova.

### 2.2 Il-78: le date, una per una

| Data | Fatto | Conf. |
|---|---|---|
| 14/3/1968 | l'OKB Ilyushin comincia a studiare una cisterna dall'Il-76: ne uscirebbero solo 10 t cedibili, si lascia | [M] `[AW-IL78]` |
| 20/3/1982 | decreto del Consiglio dei ministri; base l'Il-76MD | [M] `[AW-IL78]` |
| 26/6/1983 | primo volo (СССР-76556, Tashkent, equipaggio Belousov) | [A] `[AW-IL78]` `[RUW-IL78]` `[ENW-IL78]` |
| marzo – 30/6/1984 | prove statali, chiuse con esito buono | [M] `[AW-IL78]` |
| 1984 | produzione di serie a Tashkent | [A] `[AW-IL78]` `[RUW-IL78]` |
| 19/6/1984 – 5/1/1985 | cinque aerei al **610° centro** dell'aviazione da trasporto, **Ivanovo**: qui si formano gli equipaggi | [M] `[AW-IL78]` |
| 1986 | il 409° reggimento di bombardieri pesanti di **Uzin** (Tu-95) diventa **409° reggimento di aerei cisterna** | [M] `[AW-IL78]`; il 409° anche in `[GS-IL78]` |
| 25/6/1986 | i primi due Il-78 arrivano a Uzin da Ivanovo | [M] `[AW-IL78]` |
| 16/7/1986 | primi voli pianificati del 409° sull'Il-78 | [M] `[AW-IL78]` |
| fine 1986 | a Uzin altri due da Ivanovo e **sette nuovi** di fabbrica: circa **undici** (CALCOLO sulla stessa fonte) | [M] `[AW-IL78]` |
| dal 1987 | il reggimento vola «per il suo compito»: Tu-95MS (voli veri di pattuglia) e **Su-24M** (addestramento ed esercitazioni) | [M] `[AW-IL78]` |
| 1987 | voli dimostrativi e di ricerca: Su-27UB con sonda Mosca–Komsomol'sk–Mosca (23/6, quattro rifornimenti); MiG-31 Monchegorsk–Polo–Anadyr' (30/7, due rifornimenti, 6 h 26 min); Tu-142M (21/6–4/8) | [M] `[AW-IL78]` `[AW-MIG31B]` |
| 7/3/1988 | primo volo dell'Il-78M (serbatoi fissi, 210 t) | [A] `[RUW-IL78]` |
| giugno 1988 | quattro Il-78 riforniscono due volte dodici Su-24M di Dubno in un volo di oltre 4 ore | [M] `[AW-IL78]` |
| 2/8/1988 | primo aereo mostrato a un occidentale (Kubinka, Carlucci) | [M] `[AW-IL78]` |
| 1989 | primo Il-78 al 1230° reggimento di **Engels**, al posto dei 3MS-2 | [M] `[AW-IL78]` |
| primavera 1989 | il 409° ha ricevuto in tutto 23 aerei | [M] `[AW-IL78]` |

**Quando «entra in servizio»?** Le fonti dicono tre cose diverse: consegne dal 1984 (Ivanovo), «servizio dal 1985» `[RUW-IL78]`,
«in servizio dal giugno 1987» `[ENW-IL78]` `[GS-IL78]`. Non si contraddicono: sono le consegne al centro, l'atto formale e
l'attività operativa. Per il gioco conta la terza: **nel 1986 l'Il-78 è un aereo da pochi equipaggi in addestramento**.

**Correzione al dossier 13.** La riga dell'Il-78 (§2.5, «1987–89, quasi assente per l'aviazione del fronte») resta giusta nella
sostanza; si può precisare: consegne 1984, Uzin dal giugno 1986, operativo dal 1987. Non l'ho modificata.

**L'aereo, per il gioco** **[M]** `[AW-IL78]` salvo nota:
- due serbatoi cilindrici smontabili in stiva; carburante totale circa 118 t; **84–86 t cedibili** a 600–650 km dalla base
  (`[GS-IL78]` dà cifre diverse, 57,7 t dalle ali e 85,7 t in tutto: stesso ordine);
- tre UPAZ-1A; i contenitori alari a **16,4 m** dall'asse (spostati di 2 m verso l'estremità dopo le prove);
- **operatore del rifornimento** al posto del mitragliere di coda, con due periscopi e **due fari** per l'avvicinamento di notte;
- sistema radiotecnico di ritrovo **RSBN-7S «Vstrecha»**: azimut e distanza reciproci fino a 300 km. **Emette**;
- uso normale: **un pesante** dal punto di coda **oppure due caccia** dai punti alari; tre insieme solo in prova;
- **livrea Aeroflot e marche civili СССР-76xxx/78xxx**; le stelle rosse comparvero in fretta solo per la visita del 1988;
- si converte in trasporto in circa 6 ore; a fine anni '80 metà dei voli erano trasporti;
- velocità di rifornimento 430–590 km/h, quote 2000–9000 m `[RUW-IL78]`; nelle prove 400–600 km/h e 2–7,5 km `[AW-IL78]`.

**Un errore della fonte.** `[AW-IL78]` chiama «Su-30» gli aerei del volo del giugno 1987 e parla del trattato «СНВ-2» per le sonde
tolte ai Tu-22M. Erano Su-27UB con sonda (T-10U-2, `[AW-SU33]`) e le sonde furono tolte nel 1979 nel quadro del SALT `[ENW-TU22M]`.
È il segno che la pagina va presa come **[M]**, non di più.

### 2.3 Il Su-24M come cisterna

Che cosa è sicuro **[M]**:
- il contenitore nacque **per il Su-24**: serviva una cisterna con le stesse prestazioni e sugli stessi aeroporti; il Su-24 non ha
  stiva, quindi contenitore esterno `[RUW-UPAZ]` `[AW-SU24M]`;
- prime prove in volo nel **1975** con due Su-15 (uno cisterna, uno con sonda fissa); provato anche su un Il-38; il progetto
  unificato si chiama «Sakhalin»; **sviluppo chiuso nel 1983** `[RUW-UPAZ]`;
- due Su-24 delle prime serie provarono la sonda retrattile (pezzo T6M-6160-30, testa GPT-2) e il contenitore UPAZ-A
  `[AW-SU24M]`;
- il Su-24M è in produzione dal 1979, accettato in servizio nel **1983**; primi aerei al 4° centro (Voronezh/Lipetsk) nel giugno
  1981, prove di reparto 1984–85 `[AW-SU24M]`; la sonda è di serie. `[AW-SU24M]` nota che era **la prima volta su un aereo
  tattico sovietico di serie**;
- il contenitore va **all'ottavo punto d'attacco**, sotto la fusoliera, collegato all'impianto del carburante `[AW-SU24M]`.

Che cosa è debole:
- «i contenitori cominciarono ad arrivare ai reparti nel **1983**, quasi insieme ai Su-24M»: **[B]**, solo `[AS-3]`;
- la configurazione «da cisterna» con due serbatoi PTB-3000 e **fino a 9000 kg ceduti**, anche di notte: **[B]**, solo `[WOFMD]`
  (scheda di un «Su-24M(TZ)» che non è una variante ufficiale). Il conto regge: 9800 kg interni `[AW-SU24M]` più due PTB;
- quali reggimenti si addestrassero **tra Su-24M** nel 1986: **non trovato**. Dal 1987 l'Il-78 si allena coi Su-24M/MR di
  **Dubno** (947°), **Chernyakhovsk** (63°) e **Dzhida** (2° gv.), e qualche volta vola fino a **Żagań** in Polonia
  **[M, una fonte]** `[AW-IL78]`. Nessuna menzione della RDT.

Com'era per gli equipaggi **[M]** `[AW-SU24M]`: una fatica nuova per «quelli del fronte»; il cestello oscilla **subito davanti al
parabrezza**, molto più vicino che su un bombardiere pesante; dalla giunzione tra tubo e cestello **trafilava cherosene**, che
velava la vista e si depositava tra i pannelli.

Oggi il Su-24 con contenitore fa soprattutto da **cisterna d'addestramento**, per non alzare un Il-78 **[M]** `[RIA-2020]`; nel 2019
l'Ucraina ha ripreso questi voli dopo più di vent'anni `[ARMYINF]`. È una conferma che il sistema funziona, **non** una prova
dell'uso nel 1986.

### 2.4 Chi aveva la sonda nel 1986

| Aereo | Sonda | Stato reale nel 1986 | Conf. |
|---|---|---|---|
| **Su-24M** | retrattile, sull'asse davanti al parabrezza | **in linea**; rifornimento in addestramento, raro | [M] `[AW-SU24M]` |
| Su-24MR, Su-24MP | come il Su-24M | MR dal 1985, MP in pochi esemplari (dossier 13) | [M] |
| **MiG-31** | retrattile a L, a sinistra davanti al parabrezza | **solo prototipi**: una sonda finta sull'aereo 1604, impianto completo sul 3603; volo polare nel luglio 1987; **MiG-31B di serie dal 1990** | [M] `[AW-MIG31B]` `[RUW-MIG31]` |
| MiG-25 (PDZ, RBVDZ, RBShDZ) | sperimentale | pochi esemplari di prova; il PDZ avrebbe volato all'inizio del 1986 **[B]** (solo un forum, dai risultati di ricerca). **Mai in linea** | [B] |
| **Su-27** | nessuna sul caccia di serie | sonda provata sul T-10U-2 dal 1987; Su-27K (poi Su-33) e Su-27PU (poi Su-30) a fine decennio | [M] `[AW-SU33]` `[AW-SU30]` |
| MiG-29 | nessuna | solo il MiG-29K imbarcato, a fine decennio | [M] `[AW-MIG29K]` `[RUW-UPAZ]` |
| MiG-23, MiG-27, Su-17, Su-25 | nessuna | — | [M] |
| **Tu-95MS** | fissa sul muso | in linea; dal 3MS-2, dal 1987 dall'Il-78 | [M] `[AW-IL78]` |
| Tu-95 più vecchi, Tu-142 | fissa | in linea, dal 3MS-2 | [M] `[AW-TU95MS]` |
| Tu-22 (KD, RD, PD, UD) | fissa | in linea, dal Tu-16N e dal 3MS-2 | [M] `[AW-TU16N]` |
| Tu-22M | tolta | sonde smontate nel 1979 | [M] `[ENW-TU22M]` |
| Tu-160, A-50, Il-80, A-40 | previste | prototipi o primissimi esemplari | [M] `[RUW-UPAZ]` |

**Detto chiaro:** nel 1986 un pilota tattico sovietico che sapesse rifornirsi in volo era **un'eccezione**, e stava su un Su-24M.
Il progetto, che tiene ai limiti reali, deve trattare il rifornimento del Prizrak come **capacità sperimentale di un programma
speciale**, non come routine.

---

## 3. Il contenitore UPAZ

### 3.1 Varianti

| Variante | Su | Tubo in volo | Diametro interno | Portata | Conf. |
|---|---|---|---|---|---|
| **UPAZ** (UPAZ-A, «Sakhalin») | Su-24M, sotto la fusoliera | circa **28 m** | 40 mm | fino a **1600 l/min** | [M] `[RUW-UPAZ]`; uguale in `[AS-3]` `[OK-UPAZ]` (stessa origine) |
| **UPAZ-1 / UPAZ-1A** | Il-78: due alari e uno in coda a sinistra | circa **26 m** | 52 mm | fino a **2300 l/min**; due regimi: **~900 l/min** per i «piccoli» (Su, MiG), **~2200 l/min** per i «grandi» | [M] `[RUW-UPAZ]` (da Shunkov); 900–2200 anche in `[GS-IL78]` |
| PAZ-1M | Il-78M, punto di coda | circa 26 m | 52 mm | fino a 2900 l/min | [M]; **dopo il 1986** |
| UPAZ-1K | Su-27K/Su-33 | circa 26 m | 52 mm | fino a 2300 l/min | [M]; **dopo il 1986** |
| PAZ-MK | MiG-29K | — | — | fino a 750 l/min | [M]; **dopo il 1986** |

Storia della portata sull'Il-78 **[M, una fonte]** `[AW-IL78]`: i primi contenitori dell'Il-78 avevano il tubo da 28 m; i collaudatori
dei MiG trovarono il travaso troppo lento (la fonte scrive «1200 kg/min»; l'unità è dubbia, potrebbero essere litri) e chiesero il
doppio. Si allargò il tubo e lo si accorciò a 26 m.

### 3.2 Com'è fatto

Tutto **[M]** `[RUW-UPAZ]` `[AW-IL78]`, salvo nota.
- Una gondola con parte cilindrica di **600 mm** di diametro, appesa con una trave a un attacco unificato che porta anche le
  tubazioni.
- **Nessuna energia dall'aereo per pompare**: la pompa centrifuga del carburante è mossa da una **turbina ad aria** nel muso. Il
  cono di prua si sposta in avanti con un comando idraulico e scopre la presa d'aria. Il muso ha lo sbrinatore elettrico.
- Il **tamburo** del tubo è mosso da una **seconda turbina ad aria**, con presa apribile sul fianco sinistro. Ha le pale a passo
  variabile: il passo cresce per svolgere e riavvolgere, cala per tenere il tubo teso. È questa turbina che **recupera il lasco**
  quando il ricevitore avanza.
- Il **cestello** è pieghevole, a traliccio leggero, pesa **40 kg** `[AW-IL78]`; chiuso, rientra tutto nella finestra di coda del
  contenitore. È lui a tendere il tubo. **Diametro: non trovato.**
- Comando elettrico; gli attuatori usano il carburante come fluido.
- Sicurezze: sgancio d'emergenza del tubo in qualunque posizione, sgancio dell'intero contenitore, avviso d'incendio.
- Sul ricevitore: testa GPT-1, -1I, -1M o -2E secondo l'aereo, compatibile con gli attacchi occidentali `[AS-3]` **[B]**.
- **Massa e lunghezza del contenitore: non trovate.**

### 3.3 Come lavora

| Voce | Valore | Conf. |
|---|---|---|
| Tubo svolto prima del contatto | circa 26 m (26–28 m secondo la variante) | [M] `[RUW-UPAZ]` `[AW-IL78]` |
| Freccia del tubo | 4,5 m (17 m sul vecchio 3MS) | [M, una fonte] `[AW-IL78]` |
| Velocità di chiusura al contatto | **1,5 m/s** (il tamburo «raccoglie» il tubo a questa velocità) | [M, una fonte] `[AW-IL78]`, da testo della «Zvezda» |
| Zona di travaso | **14 m** di corsa del tubo | [M, una fonte] `[AW-IL78]` |
| Moto relativo tollerato in travaso | **±2,5 m/s** | [M, una fonte] `[AW-IL78]` |
| Avvio del travaso | **automatico** all'aggancio | [A] `[RUW-UPAZ]` `[AW-IL78]` `[AW-SU24M]` |
| Fine del travaso | automatica alla quantità impostata dall'operatore | [M] `[RUW-UPAZ]` `[AW-IL78]` |
| Interruzione | dall'operatore; da sola se il tubo esce tutto o se la velocità relativa passa i **3 m/s**; il ricevitore stacca arretrando a più di 3 m/s | [M] `[RUW-UPAZ]` `[AW-IL78]` |
| Distanza minima tra gli aerei | 13 m (prove dell'Il-78) | [M, una fonte] `[AW-IL78]` |
| Regimi provati | quota 2–7,5 km, velocità 400–600 km/h | [M, una fonte] `[AW-IL78]` |

### 3.4 Le luci del contenitore

È il punto più debole della ricerca. Che cosa c'è:
- in coda al contenitore, attorno alla finestra da cui esce il cestello, ci sono le **lampade di segnalazione per il pilota del
  ricevitore** **[A]** `[RUW-UPAZ]` `[AW-IL78]`;
- sono **tre fari colorati: rosso, giallo, verde**, «per informare l'equipaggio sulle fasi del rifornimento» **[B]** `[AS-3]`;
- nel film didattico del 1989: la distanza si tiene **nel campo in cui sono accese le verdi**, che segnalano la **lunghezza di tubo
  svolta**; volare **nel giallo non è sicuro** **[M, una fonte]** `[AW-IL78]`;
- sul forum di DCS World un utente descrive le luci del gioco: lampeggio a sinistra = stai avanzando, a destra = stai arretrando,
  luce fissa = sei al limite. Un altro risponde che non corrisponde al contenitore vero. **Fonte di gioco [B]**: non la uso.

Quindi è **sostenuto** che le luci dicano al pilota **dov'è lungo la corsa del tubo** (verde = zona buona, giallo = fuori zona).
**Non è sostenuto** da nessuna fonte letta il significato del **rosso**, né la sequenza prima del contatto. Per analogia coi
contenitori occidentali (rosso = non agganciare, ambra = pronto, verde = carburante che passa) si può proporre un significato, ma
resta una **PROPOSTA** (§8.4), e la corrispondenza tra i due sistemi non è provata.

---

## 4. La procedura

### 4.1 Com'è descritta nel film «Иду на контакт» (1989)

Unica descrizione completa trovata; riguarda il **Tu-95MS dietro l'Il-78**, punto di coda. **[M, una fonte]** `[AW-IL78]`. Per un
tattico dietro un punto alare o dietro un Su-24M i numeri non sono noti: quanto segue è **il modello disponibile**, non la
procedura di un caccia.

1. **Prima del volo**: zona e «linea» di rifornimento fissate; i navigatori calcolano se sarà **«попутная»** (sulla rotta
   d'andata), **«встречная»** (al rientro) o combinata. Durante il rifornimento **comanda il capo equipaggio del ricevitore**.
2. **Ritrovo**: nella zona, col sistema RSBN-7S; poi contatto visivo e **contatto radio**.
3. **Attesa**: il ricevitore si mette in **«правый пеленг»** (scalato a destra), **50 m più in basso**, 100 m d'intervallo e 100 m
   di distanza. La cisterna intanto **svolge il cestello**.
4. **Dietro**: passa in **«кильватер»** (in fila), sempre 50 m sotto e a 100 m; poi chiude fino a **10 m**.
5. **Salita lungo il tubo**: sale e avanza lungo la linea del tubo teso.
6. **Contatto**: a mezzo metro dal cestello una lieve trazione sul volantino; sul Tu-95 si preme il pulsante **«Выстрел»** (la
   sonda dei vecchi aerei si «spara» nel cestello; gli aerei più moderni non ce l'hanno). Il pilota dice in radio **«Контакт!»**.
   Su tutti e due gli aerei si accende il cartello **«Сцепка»**.
7. **Travaso**: si resta nella «finestra»: **non più di 3,5 m sotto**; **non più di 1 m sopra** (più in alto la scia può spegnere
   un motore del Tu-95MS); di lato fino a riferimenti presi sulla sagoma della cisterna; in distanza **dentro le luci verdi**. La
   linea di mira per tenere la rotta è «bordo alto del cestello – luce a impulsi bassa sul portellone».
8. **Distacco**: il ricevitore dice **«Иду на расцеп!»**, ringrazia, **batte le ali** in saluto e si allontana **prima in distanza**,
   poi di lato e in quota. A travaso finito **riavvicinarsi è pericoloso**: il tubo può oscillare **«a frusta»**.

Regime **[M]**: **450–520 km/h, 4–7 km, fuori dalle nubi**, **15–20 minuti**, cioè 100–150 km di volo.

### 4.2 Altri numeri di procedura

- La cisterna «sale a una certa quota e scende a **500–600 km/h**», tiene rotta costante e svolge i tubi; il ricevitore si mette
  in coda e **un po' più basso**; la cosa prende **dieci-quindici minuti** **[M]** `[RIA-2020]` (generale Popov, descrizione
  d'oggi).
- Rifornimento d'oggi di Su-34 e Su-24MR dall'Il-78: circa 4500 m e fino a 700 km/h **[B]** (da un risultato di ricerca, pagina
  non letta).
- Le fonti **non dicono** se le velocità siano indicate o vere. Per coerenza con l'uso sovietico le prendo come indicate (STIMA).
- Formazione di più cisterne (giugno 1988): Il-78 a 500 × 500 m, scalati di 300 m in quota, con le quattro di Su-24M in mezzo
  **[M, una fonte]** `[AW-IL78]`.
- Guadagno: un rifornimento all'andata allunga il raggio di un bombardiere del fronte del **60–85%**; al ritorno del 55–65%;
  combinato del 95–145% **[M, una fonte]** `[AW-IL78]` (la fonte scrive due volte «попутная»: la seconda è un refuso per
  «встречная»).

### 4.3 Addestramento del pilota

**[M]** `[RIA-2020]`, descrizione d'oggi, coerente con le fonti d'epoca:
- ci arrivano solo piloti di **prima classe** con molta pratica di volo in formazione;
- tre gradini: **tenersi in coda** alla cisterna alla distanza data; **aggancio «a secco»** senza travaso; poi il rifornimento
  vero;
- chi non ce la fa vola coi serbatoi esterni.

Dall'aviazione navale (sistema ala-ala, ricordo di un pilota) **[B]** `[SGV]`: dei piloti «abilitati» solo una decina per
reggimento aveva cinquanta e più agganci; gli altri pochi agganci o poca sicurezza. Al rientro da una rotta si chiedeva alla torre
di «lavorare» con la cisterna in volo, spesso solo per **«bagnare il tubo»** senza travaso.

### 4.4 Radio e segnali

Frasi documentate **[M, una fonte]** `[AW-IL78]`: **«Контакт!»** all'aggancio; **«Иду на расцеп!»** al distacco; ringraziamento;
il cartello luminoso **«Сцепка»**. Il titolo del film, **«Иду на контакт»**, è con ogni probabilità la chiamata d'inizio
dell'avvicinamento, ma la fonte non lo dice: **[B]**.

Segnali **senza radio** documentati: solo le **luci del contenitore** (§3.4) e il **battere le ali** al distacco. Una procedura
sovietica completa in silenzio radio **non l'ho trovata**. La procedura descritta **prevede** il contatto radio prima
dell'avvicinamento.

### 4.5 Di notte

- L'Il-78 è nato per rifornire **di giorno e di notte** **[M]** `[AW-IL78]`: due **fari** alla cabina dell'operatore per
  l'avvicinamento, luci e segnali per l'aggancio e il volo in coda, una **luce a impulsi** sul portellone usata come riferimento.
- Il Tu-16N ebbe nel 1971 i fari **FR-100** per illuminare la zona, dopo i difetti visti in reparto **[M]** `[AW-TU16N]`.
- Sul ricevitore: **fari per illuminare la sonda** sul Su-24M **[M]** `[AW-SU24M]`; sul Su-27K un faro che **esce dal fianco
  sinistro** del muso; sul MiG-29K un faro apposito **[M]** `[AW-SU33]` `[AW-MIG29K]`.
- Il primo rifornimento notturno con un UPAZ fu fatto sugli Il-38 di prova (1974–77) **[B]** `[AS-3]`.
- Ricordo d'un pilota navale (ala-ala) **[B]** `[SGV]`: di notte il difficile era **trovare la cisterna e mettersi in coda**; il
  rifornimento in sé, **se** l'illuminazione di tubo e ala funzionava («cosa rara»), era perfino più facile, perché nulla distrae
  e l'aria è più calma.
- Ancora in anni recenti i comunicati russi presentano come novità il «primo rifornimento notturno» di reparti tattici **[B]**
  (titoli visti nei risultati di ricerca, pagine non lette): la notte è rimasta **cosa da pochi**.

### 4.6 Meteo

Solo due dati: **fuori dalle nubi** **[M]** `[AW-IL78]`; la turbolenza rende tutto più difficile e può far uscire di rotta
**[M]** `[RIA-2020]`. Limiti numerici di visibilità, turbolenza o ghiaccio: **non trovati**. Il contenitore ha lo sbrinatore del
muso (§3.2).

### 4.7 Incidenti e difetti documentati (spunti per i guasti)

| Che cosa | Dove e quando | Conf. |
|---|---|---|
| **Tubo strappato** che entra nei motori; stallo, ferito, radio persa, atterraggio pesante | Tu-95 da 3MS, 1983 | [M] `[AW-IL78]` |
| **Testa della sonda spezzata** al secondo aggancio; atterraggio forzato per poco carburante a Primorsko-Akhtarsk | Su-24M (il comandante del reggimento), giugno 1988 | [M] `[AW-IL78]` |
| **Cherosene che trafila** dalla giunzione del cestello e vela il parabrezza | Su-24M, difetto mai eliminato | [M] `[AW-SU24M]` |
| Tenuta dell'aggancio che cede dopo 400 l; **cestello strappato** al distacco | prima prova M-4, luglio 1955 | [B] `[AS-3]` |
| Tubo **lanciato sugli impennaggi della cisterna**; carburante versato al distacco | prove degli anni '50 | [B] `[AS-3]` |
| **Frusta** del tubo se ci si riavvicina a travaso finito | avvertenza del film | [M] `[AW-IL78]` |
| **Motore che si spegne** se il ricevitore sale troppo nella scia | Tu-95MS dietro l'Il-78 (oltre 1 m sopra) | [M] `[AW-IL78]` |
| Chiusura troppo veloce: oscillazione trasversale del tubo che **trancia la punta della sonda**; chiusura troppo lenta: aggancio incompleto, niente travaso o perdita | sistemi occidentali | [M] `[ENW-AAR]`, analogia |
| La valvola della sonda ha **rivetti a taglio**: si stacca lei prima che si rompa la sonda; può restare nel cestello e metterlo fuori uso | sistemi occidentali | [M] `[ENW-AAR]`, analogia |

**Ingestione di carburante nel motore del ricevitore**: non ho trovato un caso sovietico descritto. Il trafilamento sul Su-24M e il
carburante versato al distacco la rendono plausibile: **[B]**, da tenere come guasto raro e dichiarato tale.

---

## 5. Fisica utile al gioco

Livello di gioco. Dove il dato è occidentale lo dico.

### 5.1 Il cestello

- **È leggero (40 kg) e sta dove lo mette l'aria** `[AW-IL78]`. Tende il tubo con la sua resistenza.
- Ordine di grandezza della resistenza (dato **occidentale**, contenitore della US Navy sotto un F/A-18A): l'insieme tubo-cestello
  vale **200–450 lbf (0,9–2,0 kN) tra 170 e 250 nodi indicati**; quando il ricevitore aggancia, la cisterna sente **35–270 lbf
  (0,16–1,2 kN)** in meno; il tubo pende **10–19°** sotto l'asse del contenitore secondo la pressione dinamica **[A]**
  `[NASA-AAR]`. Per l'UPAZ non ci sono numeri: usarli come **STIMA d'ordine di grandezza**.
- **Onda di prua del ricevitore**: il cestello viene **spostato** dal muso dell'aereo che arriva, anche in aria calma; per questo
  ci si avvicina **da dietro e da sotto**, non in piano **[M]** `[ENW-AAR]`; il programma NASA dedicò una fase intera a misurare
  quest'effetto `[NASA-AAR]`. Sul Su-24M l'effetto si vede bene, col cestello che balla davanti al parabrezza `[AW-SU24M]`.
- **Turbolenza**: il cestello oscilla; l'UPAZ fu disegnato proprio per stabilizzarlo meglio dei vecchi (forma e misure scelte «a
  lungo») **[M]** `[AW-IL78]`.
- **Al contatto** la sonda spinge il cestello in avanti e il tamburo **recupera il tubo**: serve una chiusura netta ma piccola,
  **1,5 m/s** sull'UPAZ `[AW-IL78]` (circa 1 m/s sui sistemi occidentali `[ENW-AAR]`).
- **In travaso** il tamburo segue il ricevitore avanti e indietro lungo **14 m**, fino a ±2,5 m/s; oltre 3 m/s stacca (§3.3).

### 5.2 La scia della cisterna

- Dietro un Il-78 la scia conta: per il Tu-95MS la finestra verticale è **+1 m / −3,5 m** attorno alla linea del tubo
  **[M]** `[AW-IL78]`.
- All'inizio si temeva che il punto di coda mettesse i motori del ricevitore nella scia dell'Il-78; in pratica non fu un problema
  **[M]** `[AW-IL78]`.
- I punti **alari**, a 16,4 m dall'asse, mettono il caccia dietro l'ala esterna: qui ci sono il **vortice d'estremità** e la
  deflessione verso il basso dietro l'ala. Numeri: **non trovati**. **STIMA qualitativa**: un rollio indotto verso la fusoliera
  della cisterna, da tenere col piede e con la barra, più forte quanto più si è alti e vicini.
- Dietro un **Su-24M** la scia è molto più debole, ma si è a 20–25 m dai suoi motori e il tubo è il più lungo (28 m) e il più
  sottile: **nessun dato** trovato.
- Un pilota di Su-27 ricorda il suo primo rifornimento d'addestramento da un Su-24: **turbolenza** e **tre tentativi** per
  centrare il cestello **[B]** (da un risultato di ricerca su `[RIA-2020]`; nel testo letto il passo non c'era per intero).

### 5.3 La massa che sale

Nessuna fonte sovietica ne parla. È meccanica del volo ordinaria (dossier 09 §5): **CALCOLO/STIMA**.
- Col Prizrak del dossier 09 (15 300 kg a vuoto, 9300 kg di carburante interno), entrare con 3000 kg e uscire pieno vuol dire
  passare da circa 18,3 t a 24,6 t più il carico: **+34% di peso** in pochi minuti, a velocità costante.
- A velocità costante la portanza richiesta cresce uguale: **incidenza in aumento**, muso che sale di qualche grado rispetto al
  cestello; la **resistenza indotta** cresce col quadrato del peso (qui circa +80%): serve **più manetta** man mano, con continuità.
- Il **baricentro** si sposta secondo l'ordine in cui si riempiono i serbatoi: il trim va seguito. L'ordine di riempimento del
  Prizrak è da fissare nel progetto.
- Un aereo carico vicino al limite di spinta a secco, in quota, **può non farcela a tenere la cisterna** senza postbruciatore:
  è il motivo reale per cui si rifornisce a quote medie e non alte. Da verificare col modello dei motori.

### 5.4 Tempi (CALCOLO)

Cherosene a 0,785 kg/l (dossier 09: 0,78–0,80).

| Travaso | Portata massima | kg/min | 3000 kg | 6000 kg |
|---|---|---|---|---|
| Su-24M con UPAZ | 1600 l/min | ~1255 | 2,4 min | 4,8 min |
| Il-78, regime «piccoli» | ~900 l/min | ~705 | 4,3 min | 8,5 min |
| Il-78, regime «grandi» | ~2200 l/min | ~1725 | — | — |

Sono **minimi**: le portate sono massimi di targa e il ricevitore accetta meno a serbatoi quasi pieni. Con attesa, avvicinamento
e un tentativo fallito, i **10–15 minuti** di `[RIA-2020]` sono il tempo realistico. A 550 km/h si fanno **9,2 km al minuto**:
8,5 minuti di travaso sono 78 km in linea retta; 15 minuti, 138 km.

Un Su-24M cisterna cede al più ~9000 kg **[B]**: **un pieno del Prizrak, uno solo**.

---

## 6. Le sonde retrattili

| Aereo | Dove | Particolari | Conf. |
|---|---|---|---|
| **Su-24M** | sull'asse, davanti al parabrezza, all'ordinata 4; nicchia chiusa da uno **sportello che si ribalta all'indietro** all'uscita | mossa dal **terzo impianto idraulico**; **fari** per illuminarla di notte; il muso è più lungo di 0,76 m, anche per farle posto | [M] `[AW-SU24M]`; 0,76 m da `[ENW-SU24]` (airwar scrive «7760 mm», refuso) |
| **Su-27K / Su-33**, Su-30 | a **sinistra** davanti all'abitacolo; il sensore ottico è spostato a destra per farle posto | di notte un **faro esce dal fianco sinistro** del muso | [M] `[AW-SU33]` `[AW-SU30]`; **dopo il 1986** |
| **MiG-29K** | a sinistra davanti all'abitacolo | faro apposito di notte | [M] `[AW-MIG29K]`; **dopo il 1986** |
| **MiG-31B** | a sinistra davanti al parabrezza, a L; provata anche a destra (a destra sul MiG-31M) | sul MiG-31 non servì un sistema di comando fine in più: bastava la manetta | [M] `[AW-MIG31B]` `[RUW-MIG31]`; **dopo il 1986** |
| Tu-95MS, Tu-22 | fissa sul muso | sui vecchi la punta si «spara» col pulsante «Выстрел» | [M] `[AW-IL78]` |

**Tempi d'estensione e di rientro: non trovati** per nessun tipo. **Velocità massima a sonda fuori: non trovata.**

**Firma radar con la sonda fuori.** Nessun dato pubblico. Qualitativamente (dossier 06 §4): un tubo metallico con una testa, uno
sportello aperto e una nicchia sono **spigoli e una cavità** proprio nel settore frontale, cioè dove un aereo a bassa firma è più
curato. Il dossier 01 §7 dà già **+0,1–0,3 m² frontali [B]**: resta una stima senza fonte, e non ho trovato nulla che la migliori.
Va però messa in proporzione: durante il rifornimento il Prizrak è a 15–25 m da un aereo che vale decine di m² (§7.3).

---

## 7. Dove ci si addestrava, e che cosa se ne vede

### 7.1 In URSS

- **Zone** documentate **[M, una fonte]** `[AW-IL78]`: i Tu-95MS si rifornivano a nord della penisola di Kola e verso l'Atlantico,
  nel nord dell'URSS e sull'Artico, cedendo di solito 30–50 t; una coppia di Il-78 era quasi sempre in zona. Per i Su-24M: il
  volo del giugno 1988 Dubno – poligono in Crimea – rifornimento – poligono di Krasnoarmeyka a sud di Engels – rifornimento –
  rientro. I voli di ricerca coi caccia: Akhtubinsk, il Nord, l'Artico, la zona di Chita e di Novosibirsk.
- **Reparti di Su-24M** che si allenavano con l'Il-78 dal 1987: Dubno (Ucraina occidentale), Chernyakhovsk (Kaliningrad), Dzhida
  (Transbajkalia) **[M, una fonte]** `[AW-IL78]`.
- **Dove si formavano** gli equipaggi: cisterne al 610° centro di Ivanovo (due mesi di teoria), poi in reggimento a Uzin; gli
  operatori del rifornimento in reggimento **[M]** `[AW-IL78]`. Per i Su-24M: 4° centro di Lipetsk/Voronezh **[M]**
  `[AW-SU24M]` (che lì si insegnasse il rifornimento è una deduzione: **[B]**).

### 7.2 Fuori dall'URSS

- **Polonia**: gli Il-78 volarono «qualche volta» fino a **Żagań** **[M, una fonte]** `[AW-IL78]`. Il dossier 13 dà i Su-24M a
  Żagań solo dal **1988**: quei voli sono quindi di fine decennio.
- **RDT**: **nessuna fonte trovata** su rifornimenti in volo sopra la Germania Est, né con l'Il-78 né tra Su-24. I due reggimenti
  di Su-24 della 16ª armata aerea (116° gv. a Brand dal 1982, 497° a Großenhain dal 1985, dossier 05 §1.4) sono a 150–200 km a
  est-nordest del teatro; se nel 1986 avessero Su-24M e contenitori **non lo so**.

**Conclusione onesta:** un rifornimento d'addestramento sopra la Turingia orientale nel 1986 è **un'invenzione del gioco**. Non
contraddice nessun fatto trovato, ma nessun fatto lo sostiene.

### 7.3 Che cosa ne vede la NATO (valutazione qualitativa)

Il teatro va da 48,95 a 52,25° N e da 7,35 a 12,45° E (`docs/00_VISIONE.md`). Il **margine orientale** utile è la fascia tra
11,9 e 12,45° E, larga circa **38 km**. Tolta la parte sud (il Vogtland è a 20–30 km dal confine bavarese presso Hof) e la parte
nord (il corridoio sud per Berlino passa, a questa longitudine, attorno a 51,8° N: STIMA dalla linea Mansbach–Berlino, dossier 23),
resta **Zeitz – Altenburg – Weißenfels – Borna**, circa 50,9–51,5° N: una sessantina di km da nord a sud.

**CALCOLO** con la formula del dossier 04 §0, `d [km] ≈ 4,12 × (√h_radar + √h_bersaglio)`:

| Radar NATO | Quota | Distanza dalla zona (Zeitz) | Orizzonte per un bersaglio a 2000 m | a 5000 m | Quota minima vista a quella distanza (terra liscia) |
|---|---|---|---|---|---|
| Döbraberg | ~795 m | ~90 km | ~300 km | ~410 km | il suolo |
| Wasserkuppe | ~950 m | ~165 km | ~310 km | ~420 km | ~90 m |
| E-3 in orbita a 9150 m | — | 300 km e più | oltre 500 km | — | il suolo (dossier 04 §3) |

Il terreno in mezzo (Selva di Turingia, monti di Franconia e dell'Ardesia, 700–980 m) scherma solo sotto qualche centinaio di
metri dal suolo. **A 2000 m e oltre, cioè a qualunque quota a cui il rifornimento è documentato, la zona è scoperta.**

Che cosa vede davvero l'operatore NATO (STIMA qualitativa):
- **una traccia grossa e lenta** (la cisterna vale decine di m²), che fa avanti e indietro a 450–600 km/h tra 2 e 7 km. Un Il-78
  è indistinguibile da un Il-76 da trasporto, e di Il-76 sovietici la RDT ne vede (dossier 23); un Su-24M è una traccia tattica
  qualunque in mezzo agli aeroporti della 16ª armata (Altenburg, Merseburg);
- **il ricevitore non si separa**: a 90 km un fascio largo 1,5° copre circa 2,4 km di traverso e la cella in distanza è di
  centinaia di metri (ordini di grandezza, dossier 06): due aerei a 15–100 m sono **un'eco sola**. Si separano solo
  nell'attesa e nel distacco, se il ricevitore ha firma sufficiente a quella distanza. Per il Prizrak (dossier 01 §7) di solito
  no; **con la sonda fuori e in virata, forse sì**;
- **l'ascolto conta più del radar**: Stöberhai, Hoher Meißner, Wasserkuppe e Schneeberg erano posti d'ascolto (dossier 26). Una
  chiamata «Контакт!» o le emissioni del sistema di ritrovo RSBN dicono «rifornimento» molto meglio di una traccia. Qui il
  **silenzio radio ha senso vero**;
- le **missioni militari alleate** a terra (dossier 23 §3) osservavano gli aeroporti: una cisterna che decolla da un campo della
  RDT è cosa che si nota. Meglio che arrivi da fuori teatro, da est.

### 7.4 Bassa quota e silenzio radio: quanto sono plausibili

- **Bassa quota (sotto i 2000 m): non sostenuta.** Il minimo provato è 2 km `[AW-IL78]` `[RUW-IL78]`; il film dà 4–7 km. In basso
  l'aria è più mossa, il cestello balla di più, non c'è margine per un errore, e la turbina ad aria del contenitore lavora
  comunque. Non ho trovato nessun caso sovietico. Scendere a 2000–3000 m è il limite basso **documentato** e non nasconde nulla
  ai radar (§7.3): costa difficoltà e non compra niente.
- **Silenzio radio: plausibile ma non documentato.** A favore: il travaso parte e si ferma da solo, le luci del contenitore
  parlano al pilota, il saluto è un battito d'ali, la zona e l'ora si fissano a terra. Contro: la procedura nota **chiede** il
  contatto radio e il ritrovo usa un sistema che emette. Un incontro in silenzio vuol dire **ora e punto esatti, a vista**, cioè
  di giorno e con buona visibilità; di notte servono le luci della cisterna, e allora si è visibili da terra.
- **Luci minime di notte: ragionevole** ma senza fonte: quali luci della cisterna fossero indispensabili non l'ho trovato. Il
  ricordo navale (§4.5) dice che senza illuminazione di tubo e ala la notte era dura.

---

## 8. PROPOSTE per il Prizrak fittizio

Tutto questo paragrafo è **proposta di gioco**. Nessuna riga è un fatto storico. Decide l'utente.

### 8.1 Quale cisterna

| Scelta | Coerenza col 1986 | Proposta |
|---|---|---|
| **Su-24M con UPAZ** | **Buona, con riserva**: aereo e contenitore esistono dal 1983; l'uso in reparto nel 1986 poggia su una fonte debole | **Cisterna principale.** Stessa classe e stesse velocità del Prizrak; decolla da un campo della 16ª armata o arriva da est; sul radar è una traccia tattica qualunque. Cede al più ~9000 kg: un solo pieno |
| **Il-78** | **Stirata**: nel 1986 undici aerei a Uzin in conversione, operativi dal 1987; mai documentati sulla RDT | **Solo come evento raro** e dichiarato tale nel manuale: «un equipaggio del centro di Ivanovo, distaccato al programma». Vantaggi veri: livrea Aeroflot, sembra un Il-76, due punti alari. Se l'utente tiene alla data, l'Il-78 esce e resta il Su-24M |
| Entrambe | — | Su-24M per le missioni d'addestramento della slice; l'Il-78 per una missione «di prova» a parte, o rinviato alle campagne dal 1987 |

Regime dell'Il-78 per il Prizrak: punto alare, **~900 l/min** (regime «piccoli»).

### 8.2 Sonda, sportello, linea del carburante

- **Sonda retrattile sull'asse davanti al parabrezza, dietro uno sportello**, sul modello del Su-24M (§6), come già
  previsto dal dossier 01 §7.5. Sportello che si ribalta all'indietro; attuatore idraulico; un faro per la notte.
- **Linea del carburante** dalla sonda al collettore di rifornimento a pressione, lo stesso del rifornimento a terra, come sul
  Su-24M `[AW-SU24M]`. Passa accanto al serbatoio T0 (dossier 09 §5): l'ordine di riempimento è da fissare nel progetto perché
  muove il baricentro.
- **Tempi d'estensione**: nessun dato reale. **STIMA** 4–6 s fuori, 6–8 s dentro, da dichiarare come stima nei dati.
- **Prezzo in massa**: nessun dato reale. **STIMA 70–100 kg** (sonda, attuatore, sportello, tubazione, valvole, faro),
  **non sostenuta da fonti**. Il Su-24M per sonda e avionica nuova si allungò di 0,76 m: la sonda non è gratis.
- **Prezzo in firma**: sportello chiuso, una giuntura in più nel settore frontale (piccolo peggioramento fisso, STIMA: nessuno
  nel modello a settori, oppure un nulla dichiarato). **Sonda fuori: +0,1–0,3 m² frontali** come nel dossier 01 §7 **[B]**.
  Sportello che non si richiude dopo un guasto: la firma resta alta fino a terra. È il prezzo vero, e una buona ragione di gioco
  per rifornirsi **prima** di entrare e non dopo.
- **Velocità massima a sonda fuori**: STIMA 700 km/h indicati, da dichiarare.

### 8.3 Due missioni d'addestramento

**Di giorno, «Сцепка-1».** Decollo da «Sosna»; salita a 4000 m verso est; zona a nord di Altenburg, 96 km circa da Ohrdruf.
La cisterna (Su-24M) percorre un circuito nord-sud di circa 60 km a **4000 m e 550 km/h**. Ritrovo **a vista**, a ora fissa, in
silenzio radio. Attesa scalato a destra e 50 m sotto; in fila; salita lungo il tubo; contatto a 1,5 m/s; travaso di 3000 kg
(circa 2,5 minuti); distacco all'indietro; sonda dentro; rientro basso. Tre tentativi concessi; il primo volo del pilota è «a
secco». **Limite da dichiarare**: un tratto dritto di 60 km a 550 km/h dura 6,5 minuti; per un pieno dall'Il-78 non basta e la
cisterna deve virare in travaso. Se le cisterne sovietiche virassero col ricevitore agganciato **non l'ho trovato**.

**Di notte, «Сцепка-2».** Stessa zona, **5000 m** (sopra il tetto del corridoio civile, per stare alla larga dal traffico a
vista). Cisterna con le sole luci di formazione e le luci del contenitore; faro della sonda acceso solo nell'ultimo tratto.
Ritrovo con un rilevamento da terra dato **prima** del decollo, o con una sola chiamata breve. Niente luna piena (dossier 07 §8).
Più difficile trovare la cisterna che agganciare (§4.5). Guasti possibili dal §4.7: luce del contenitore spenta, cherosene sul
parabrezza, frusta al distacco.

In tutte e due: l'ascolto NATO sente ogni trasmissione (§7.3); una chiamata in chiaro vale un punto di sospetto.

### 8.4 Che cosa mostrare

- **Sull'HUD: nulla di specifico.** Non ho trovato nessun aereo sovietico con una simbologia di rifornimento sul visore. Il
  pilota guardava il **cestello** e le **luci del contenitore**. Proposta: l'HUD resta quello di navigazione (velocità, quota,
  assetto); si aggiunge solo la **spia «СЦЕПКА»** sul cruscotto, documentata, e il **totalizzatore del carburante** che sale.
  Una marca di guida verso il cestello sarebbe **un'invenzione**: se la si vuole come aiuto, va tra gli aiuti disattivabili e
  detta tale nel manuale.
- **Luci del contenitore** (proposta, §3.4): **verde** = distanza buona, travaso possibile (sostenuto); **gialla** = fuori dalla
  zona buona, troppo avanti o troppo indietro (sostenuto); **rossa** = non agganciare o staccare subito (**non sostenuto**:
  analogia occidentale). Nel manuale va scritto che il significato del rosso è una scelta del gioco.
- **Il vetro dell'HUD** (0.78.1) non deve nascondere il cestello: è un tema di disegno, non di dati.

### 8.5 Frasi radio

Documentate: **«Контакт!»**, **«Иду на расцеп!»**, il ringraziamento. Probabile: **«Иду на контакт»**. Il resto va **composto**
nello stile delle radio procedurali del progetto (dossier 23) e dichiarato composto: autorizzazione all'avvicinamento dalla
cisterna, «tubo fuori», «travaso finito», quantità passata, ordine di staccare, emergenza («Расцеп!» secco). In missione a
basso profilo la proposta è **zero frasi** in condizioni normali e la sola parola d'emergenza.

### 8.6 Dove la funzione desiderata non è sostenuta dai dati

| Desiderio (F15) | Stato |
|---|---|
| Il-78 nel 1986 sopra la RDT | **non documentato**; possibile solo come eccezione dichiarata |
| Su-24M con UPAZ nel 1986 | **plausibile**; diffusione in reparto su una fonte debole |
| Rifornimento a bassa quota | **non sostenuto**: minimo provato 2000 m |
| Silenzio radio completo | **plausibile, non documentato** |
| Luci minime di notte | **plausibile, non documentato** |
| Significato delle tre luci | verde e giallo sì; **rosso no** |
| Simbologia sull'HUD | **non sostenuta** |
| Tempi e massa della sonda, diametro del cestello, massa del contenitore | **nessun dato**: solo stime dichiarate |
| «Senza terreno nuovo» | la zona entra nel teatro, ma è **stretta**: 38 × 60 km circa |
| Passare inosservati alla NATO | **no** per la cisterna; il ricevitore si confonde nella sua eco |

---

## 9. Domande aperte

1. **Su-24M cisterna nei reparti nel 1986**: quali reggimenti avevano i contenitori, da quando, e con quanti equipaggi abilitati?
   I Su-24 di Brand e Großenhain erano della serie M nel 1986? (Da cercare: 16va.be, monografie di Markovskij e di Gordon sul
   Su-24, «Авиация и время» 3/1998.)
2. **Le luci dell'UPAZ**: significato esatto dei tre colori, fisse o lampeggianti, sequenza prima del contatto. Serve un manuale
   o il film «Иду на контакт» visto per intero.
3. **Procedura per un tattico** dietro un punto alare dell'Il-78 e dietro un Su-24M: quote, velocità, finestra, riferimenti a
   vista. Quella nota è del Tu-95MS.
4. **Procedura senza radio** e segnali visivi sovietici; luci minime della cisterna di notte.
5. **Virate in travaso**: ammesse o no; inclinazione.
6. **Limiti meteo** in numeri.
7. **Contenitore**: massa, lunghezza, diametro del cestello, velocità e quota limite, tempo per svolgere e riavvolgere il tubo.
8. **Sonde**: tempi d'estensione, velocità limite a sonda fuori, massa dell'impianto.
9. **Scia dietro i punti alari dell'Il-78** e dietro un Su-24M: nessun numero.
10. **Unità dubbia**: «1200 kg/min» della prima versione del contenitore dell'Il-78.
11. **MiG-25PDZ**: data e sorte (solo un forum).
12. **A-50**: il rifornimento in volo funzionava in pratica? Non approfondito.
13. **Rifornimenti sopra la RDT o la Cecoslovacchia** prima del 1989: nessuna traccia trovata; non vuol dire che non ci fossero.

---

## 10. Fonti

Tutte consultate il **10/11/2026**.

### 10.1 Scaricate e lette in testo

Scaricate con `curl` nello scratchpad di questa sessione, **non nel repository**:
`/tmp/claude-1000/-home-randolph--claude-spares-spare-CemzOp/7a88205a-f78e-4059-b967-b47a68105d1f/scratchpad/dl/`
(script `…/scratchpad/script/get.py`, che riduce le pagine a testo; nessun file scaricato è stato eseguito).

| Sigla | Titolo, autore o sito | Indirizzo | Affidabilità |
|---|---|---|---|
| `[AW-IL78]` | «Ильюшин Ил-78», Уголок неба (airwar.ru); riassume una monografia coi ricordi del 409° reggimento e il film «Иду на контакт» | http://www.airwar.ru/enc/craft/il78.html | **[M]**: ricca e precisa sulle date, con qualche svista (§2.2). Fonte unica di gran parte del §4 |
| `[AW-SU24M]` | «Сухой Су-24М», airwar.ru | http://www.airwar.ru/enc/bomber/su24m.html | [M] |
| `[AW-3MS2]` | «Мясищев 3МС-2», airwar.ru | http://www.airwar.ru/enc/craft/3ms2.html | [M] |
| `[AW-TU16N]` | «Туполев Ту-16Н», airwar.ru (da Rigmant, Gordon) | http://www.airwar.ru/enc/craft/tu16n.html | [M] |
| `[AW-TU16Z]` | «Туполев Ту-16З», airwar.ru | http://www.airwar.ru/enc/craft/tu16z.html | [M] |
| `[AW-MIG31B]` | «МиГ-31Б», airwar.ru | http://www.airwar.ru/enc/fighter/mig31b.html | [M] |
| `[AW-SU33]` | «Сухой Су-33 (Су-27К)», airwar.ru | http://www.airwar.ru/enc/fighter/su33.html | [M] |
| `[AW-SU30]` | «Сухой Су-30», airwar.ru | http://www.airwar.ru/enc/fighter/su30.html | [M] |
| `[AW-MIG29K]` | «МиГ-29К», airwar.ru | http://www.airwar.ru/enc/fighter/mig29k.html | [M] |
| `[AW-TU95MS]` | «Туполев Ту-95МС», airwar.ru | http://www.airwar.ru/enc/bomber/tu95ms.html | [M] |
| `[RUW-UPAZ]` | Wikipedia russa, «Подвесной агрегат заправки» (cita NPP «Zvezda», Butowski 1998, Il'in 2003, Shunkov 1998) | https://ru.wikipedia.org/wiki/УПАЗ | [M]: le fonti citate non le ho lette |
| `[RUW-IL78]` | Wikipedia russa, «Ил-78» | https://ru.wikipedia.org/wiki/Ил-78 | [M] |
| `[ENW-IL78]` | Wikipedia inglese, «Ilyushin Il-78» | https://en.wikipedia.org/wiki/Ilyushin_Il-78 | [M] |
| `[RUW-MIG31]` | Wikipedia russa, «МиГ-31» | https://ru.wikipedia.org/wiki/МиГ-31 | [M] |
| `[ENW-SU24]` | Wikipedia inglese, «Sukhoi Su-24» | https://en.wikipedia.org/wiki/Sukhoi_Su-24 | [M] |
| `[ENW-TU22M]` | Wikipedia inglese, «Tupolev Tu-22M» | https://en.wikipedia.org/wiki/Tupolev_Tu-22M | [M] |
| `[ENW-AAR]` | Wikipedia inglese, «Aerial refueling» | https://en.wikipedia.org/wiki/Aerial_refueling | [M], sistemi **occidentali**; alcuni passi senza citazione |
| `[GS-IL78]` | GlobalSecurity, «Il-78 Midas» (già nel dossier 13) | https://www.globalsecurity.org/military/world/russia/il-78.htm | [M]/[B]: cifre non sempre coerenti |
| `[AS-3]` | «Дозаправка в воздухе, часть 3», blog «Авиация, понятная всем» | http://avia-simply.ru/dozapravka-v-vozduhe-3/ | **[B]**: divulgazione senza fonti citate |
| `[OK-UPAZ]` | post del gruppo «ВВС России» su ok.ru, copia del testo della «Zvezda» | https://ok.ru/group/56549539184676/topic/65744491790372 | [B] |
| `[WOFMD]` | «Сухой Су-24М(ТЗ) Тактический топливозаправщик» | https://wofmd.com/2019/06/12/suxoj-su-24mtz-takticheskij-toplivozapravshhik/ | **[B]** |
| `[RIA-2020]` | A. Kots, «Вспотел, как в бане…», RIA Novosti, 11/6/2020 (intervista al gen. V. Popov) | https://ria.ru/20200611/1572127908.html | [M], pratica **d'oggi** |
| `[ARMYINF]` | ArmiyaInform, 5/12/2019, ripresa dei voli col contenitore in Ucraina | https://armyinform.com.ua/2019/12/05/bombarduvalnyky-trenuyutsya-u-dozapravczi-v-povitri-vpershe-za-20-rokiv/ | [M], **d'oggi** |
| `[SGV]` | forum «Авиации СГВ», «Дозаправка в полете: история и современность» (articolo più ricordi di un pilota navale) | https://www.sgvavia.ru/forum/931-4408-1 | **[B]**: ricordi, sistema ala-ala |
| `[DCS-FORUM]` | forum di DCS World, «What do the lights on Il-78M refueling pods mean?» (2016) | https://forum.dcs.world/topic/150186-what-do-the-lights-on-il-78m-refueling-pods-mean | **fonte di gioco [B]**, non usata per i dati |
| `[NASA-AAR]` | M. J. Vachon, R. J. Ray, C. Calianno, *Calculated Drag of an Aerial Refueling Assembly Through Airplane Performance Analysis*, AIAA-2004-0381, NASA Dryden, 2004 (PDF, lette le prime 12 pagine) | https://ntrs.nasa.gov/api/citations/20040013408/downloads/20040013408.pdf | **[A]** per ciò che misura; contenitore **americano** |

### 10.2 Solo dai risultati di ricerca (pagine non lette)

- Titoli di notizie russe su «primi rifornimenti notturni» di reparti tattici (eastrussia.ru, www1.ru) e sul rifornimento di un
  MiG-31BM da un Su-24M con UPAZ (www1.ru, 25/10/2025): usati solo per dire che il Su-24M cisterna esiste ancora e che la notte
  resta rara. **[B]**
- Forum di War Thunder sul MiG-25PDZ (primo volo a inizio 1986). **[B]**
- airrecognition.com, agosto 2016, sulle prove del PAZ-1M: portata 2300–3000 l/min. **[B]**, dopo l'epoca.

### 10.3 Cercate e non trovate o non raggiunte

- La pagina dei sistemi di rifornimento sul sito di NPP «Zvezda» (non raggiunta; ne restano le copie in `[RUW-UPAZ]`,
  `[OK-UPAZ]`, `[AW-IL78]`).
- P. Butowski, «Развитие советских средств дозаправки в воздухе», «Авиация и время» 3/1998; A. Shevel'kov, «Воздушные танкеры»,
  «Крылья Родины» 3/1998; V. Shunkov, *Самолёты спецназначения*, 1998: citati da Wikipedia, **non trovati in rete**.
- Il film «Иду на контакт» (1989): non cercato come video.
- 16va.be, pagina dei Su-24 in RDT: la richiesta non ha dato testo utile sul rifornimento.
- airwar.ru: le pagine di M-4-2, MiG-25PDZ e «Su-24TZ» agli indirizzi provati non esistono.
- Un РЛЭ del Su-24M o dell'Il-78: non trovato (vale il dossier 29 §14.1).

### 10.4 Affermazioni che poggiano su una fonte sola

Da ricontrollare prima di farne dati del motore:
- tutta la **procedura** del §4.1 e le finestre in metri (`[AW-IL78]`, dal film);
- **1,5 m/s** al contatto, **14 m** di zona di travaso, **±2,5 m/s**, **13 m** minimi, **2–7,5 km e 400–600 km/h**
  (`[AW-IL78]`); i **3 m/s** hanno due fonti;
- cestello da **40 kg**, freccia di **4,5 m** (`[AW-IL78]`);
- date di Ivanovo e di Uzin e il numero di aerei a fine 1986 (`[AW-IL78]`);
- reggimenti di Su-24M che si allenavano con l'Il-78, e i voli a Żagań (`[AW-IL78]`);
- **contenitori ai reparti dal 1983** (`[AS-3]`, debole);
- **tre luci rossa, gialla, verde** (`[AS-3]`, debole); verde e giallo sulla lunghezza del tubo (`[AW-IL78]`);
- **9000 kg** ceduti da un Su-24M (`[WOFMD]`, debole);
- i due regimi **900 e 2200 l/min** hanno due fonti (`[RUW-UPAZ]` da Shunkov, `[GS-IL78]`), forse non indipendenti.

### 10.5 Dossier del progetto

01 (§7), 04 (§0, §3), 05 (§1.4), 06 (§4), 07 (§8), 09 (§5, §8.4), 13 (§2.5), 23 (§3), 26 (§1);
`docs/00_VISIONE.md` (riquadro del teatro); `docs/09_catalogo_e_percorso.md` (F15, Q7, Tappa 1 bis).
