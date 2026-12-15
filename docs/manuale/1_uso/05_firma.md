# Capitolo 5 — Firma e stealth

*Stato: nel gioco la firma radar per aspetto e banda, con torretta e baie (nodo 4); il rivestimento danneggiato (nodo 10);
il Relyef che si sente (nodo 16); radioaltimetro, Doppler e RSBN che emettono (nodi 30 e 31); gli occhi di chi guarda
(nodo 36); scie e radar meteo (nodo 39); luci di bordo e grandine (nodo 40); le prove (nodo 54); carrello, flap e
aerofreno nella firma (nodo 56); il lampo d'autenticazione (nodo 57); lo sportello del cannone (versione 0.36.1); la sonda del rifornimento in volo (versione 0.90.0, §5.2; capitolo 16).
Riferimenti:*
- *dossier 01 §7.8–§7.10, la forma e la tabella della firma per settore e banda;*
- *dossier 06 §4.4 (come si interpola la tabella), §3.2–§3.4 (MTI e notch Doppler), §6.1 (chi ascolta);*
- *dossier 07 §4 (scie) e §5 (scoperta a occhio); dossier 23 §4.7–§4.8 e §8 (le prove);*
- *i dati in `data/aerei/prizrak/firma.toml`, `data/sensori/*.toml`, `data/danni/prizrak.toml` e
  `data/scenari/slice_fulda.toml`; il codice in `engine/app/difesa.cpp`, `volo_prova.cpp`, `volo_radio.cpp` e
  `prove.cpp`.*

*Il capitolo 6 spiega come lavorano i radar che vi cercano. Qui c'è la parte del Prizrak: che cosa mostra, che cosa
emette, che cosa lascia.*

Il Prizrak non è invisibile. Vi trovano in quattro modi: un radar riceve la vostra **eco**; qualcuno **ascolta** quello
che emettete; qualcuno vi **vede**; e dopo, qualcuno ha in mano una **prova**. Ognuno ha un rimedio, e ognuno ha un prezzo.

## 5.1 La firma per aspetto e banda

La firma (RCS, σ) è quanto eco tornate a un radar, in metri quadrati. Dipende da **dove vi guarda** e da **che onda usa**.
La tabella viene da `firma.toml`, cioè dalla tabella del dossier 01 §7.9: ogni valore è una **PROPOSTA DI GIOCO [B]**,
perché nessuno ha misurato un aereo che non esiste. In m², visti alla vostra quota, configurazione pulita (CALCOLO col
modello di `tools/radar/modello.py`, quello che il motore riproduce):

| Da dove vi guarda | VHF 0,15 GHz | 0,75 GHz | L 1,3 GHz | S 3 GHz | C 5,5 GHz | X 10 GHz |
|---|---|---|---|---|---|---|
| Di fronte, fino a 30° | 1,0 | 0,27 | 0,17 | 0,07 | 0,04 | **0,03** |
| Sui bordi d'attacco, 48° | 5,5 | 3,6 | 3,2 | 1,7 | 1,7 | 1,7 |
| Di lato, 60° | 5,5 | 2,3 | 1,7 | 1,0 | 0,55 | 0,55 |
| Quasi al traverso, 85° | 5,8 | 2,6 | 1,9 | 1,2 | 0,73 | 0,73 |
| Al traverso, 88° | 19 | 11 | 9,5 | 9,2 | 7,4 | 7,4 |
| **Al traverso esatto, 90°** | **32** | **20** | **17** | **17** | **14** | **14** |
| Sui bordi d'uscita, 132° | 5,5 | 2,8 | 2,2 | 1,7 | 1,7 | 1,7 |
| Di coda | 3,2 | 1,0 | 0,71 | 0,49 | 0,32 | 0,32 |
| Da sotto o da sopra, oltre 30° | 5,5 | 1,5 | 0,95 | 0,39 | 0,23 | 0,17 |

Come si legge:
- **I picchi.** I bordi sono allineati (dossier 01 §7.8): l'eco si concentra in tre direzioni per lato, a ±48°, ±90° e
  ±132°, larghe circa ±2°. Fuori dai picchi siete piccoli; dentro, no.
- **La banda.** La forma e il rivestimento lavorano bene alle onde corte, in S, C e X; in VHF le dimensioni dei dettagli
  sono simili all'onda e la firma risale (dossier 01 §4.3). Fra due bande il motore interpola in dB e nel logaritmo della
  frequenza (dossier 06 §4.4).
- **Chi usa che banda.** VHF: il P-18 dell'est. 0,75 GHz: il PAR dell'HAWK. S: il TPS-43E, l'E-3 e il P-37. X: CWAR e
  HPI dell'HAWK e i radar dei caccia. Le bande di ogni radar sono in `data/radar/`.
- **Sopra e sotto** valete 5,5 volte il frontale (la media di «3–10 volte» del dossier 01). In virata stretta mostrate il
  ventre a chi sta di lato o di sbieco, non a chi sta davanti: per un radar dritto davanti l'inclinazione non cambia
  niente; per uno a 30° dal muso, con 60° d'inclinazione, la firma quadruplica (il «picco in virata»); a uno di lato,
  con 30°, toglie il picco dei fianchi e lascia il ventre (volume 2, capitolo C3).
- **Per confronto** (dossier 01 §7.10, [B]): di fronte, in banda X, il Prizrak è circa dieci volte più visibile di un
  F-117 e cento volte meno di un MiG-29. Un radar che vede un MiG-29 a 200 km vi vede di fronte a circa 60 km.

L'eco fluttua da un passaggio all'altro (Swerling 1): la firma è una media, e un radar vi scopre con una probabilità,
non con una certezza (capitolo 6, §6.1).

## 5.2 Che cosa la peggiora

Ogni configurazione moltiplica la firma in certi settori. I fattori sono quelli del dossier 01 §7.9 dove ci sono, stime
altrove, uguali in tutte le bande salvo l'aerofreno. **Frontale** vuol dire entro 30° dal muso e ±10° d'elevazione;
**laterale** il resto attorno, coda compresa; **da sotto** oltre 10° sotto l'aereo.

| Configurazione | Tasto | Frontale | Laterale | Da sotto | Da sopra | Esempio in banda X |
|---|---|---|---|---|---|---|
| **Baie aperte** (anche mentre si muovono, 2,5 s) | `B` | ×10 | ×55 | ×55 | — | al traverso 774 m² invece di 14 |
| **Torretta fuori** (anche mentre esce, 4 s) | `T` | ×1,3 | ×1,5 | ×5 | — | da sotto 0,87 m² invece di 0,17 |
| **Porta laterale aperta** (dalla 0.81: il trapezio d'un R-73 o d'un R-60M, circa 3,5 s per un lancio) | `Spazio`, con la stazione L | ×2 | ×7 | ×7 | — | vale per i due lati insieme: il formato della firma è simmetrico (capitolo 9, §9.17.8) |
| **Carrello fuori** | `C` | ×55 | — | ×55 | — | di fronte 1,7 m² invece di 0,03 |
| **Flap** oltre 5° | `X`, `Y` | ×2,5 | ×2,5 fino a 60°, ×2 da 120° alla coda | ×2,5 davanti, ×2 dietro | — | di fronte 0,08 m² |
| **Aerofreno**, oltre 5°, 20°, 35° | `W` | fino a ×10 | fino a ×2 di lato, ×3,2 dietro | — | fino a ×32, davanti | tutto aperto: di fronte 0,32 m², da sopra 5,5 (2,3 a 20°) |
| **Sportello del cannone** appena si apre | `U` | ×4 | ×4 fino a 60° | — | ×4, davanti | di fronte 0,13 m² |
| **Sonda del rifornimento** (*dalla 0.90.0*), già con lo sportello aperto | `Alt+S`, leva SONDA | da ×1,2 in VHF a ×7,3 in banda X | lo stesso fino a 60° | — | lo stesso, davanti | di fronte 0,23 m² invece di 0,03: un radar vi vede 1,65 volte più lontano (capitolo 16, §16.3) |

- **Più configurazioni si moltiplicano**: baie aperte e torretta fuori, da sotto, fanno ×275.
- **L'aerofreno** va a tre gradini, un terzo dei dB per volta (STIMA, dossier 25 §P1). Nelle bande basse pesa meno:
  in VHF, tutto aperto, ×2 di fronte. Strappato, il vano aperto vale il primo gradino.
- **Lo sportello** sta sulla spalla sinistra, sopra la presa: da sotto lo copre la fusoliera, da dietro non si vede (STIMA
  [B]; il dossier 01 dava +0,1–0,5 m² frontali).
- **La sonda** (*dalla 0.90.0*) sta sul muso a sinistra: da sotto la copre il muso, da dietro non si vede. Il suo fattore cambia con la
  banda perché il conto parte da +0,2 m² sulla firma frontale di ciascuna (STIMA [B], dossier 01): pesa di più dove il Prizrak è più
  pulito (capitolo 16, §16.3).
- **Non contano** (lacune del formato, `firma.toml`): una baia laterale aperta da un lato solo, i piloni esterni, la vernice
  danneggiata zona per zona. La sonda conta dalla 0.90.0.

**Misurarla volando** (*dalla 0.87.0*). La tabella qui sopra si può provare in volo: l'ordine «Poligono in casa» (capitolo 12, §12.2.1) fa volare quattro tratti contro il radar di tiro SNR-75 della batteria di Seebergen, e una stazione dice dopo ogni tratto da quanti chilometri vi ha visti. In un volo di prova, coi numeri del modello e senza ritocchi: di fronte e pulito, visto a 42 km; di fronte a baie aperte, a 62 km; di coda con la torretta fuori, tenuto fino a 59 km (il tratto finiva a 60); in virata col ventre al radar, sempre in vista. *Dalla 0.88.0* la virata col ventre è davvero a baie chiuse, e misurata: prima il tratto cominciava con le baie ancora aperte dal tratto precedente, e quel «sempre in vista» è di allora; nel volo rifatto (957 s) le altre tre distanze sono le stesse, e alla prima battuta d'ogni radar nella virata la baia è chiusa. Il debriefing ne fa una tabella, radar per radar (capitolo 12, §12.5). «Misura» (§12.2.2) fa la stessa domanda al radar della Wasserkuppe, e lì decide il terreno più della firma.

## 5.3 Il rivestimento danneggiato

Il rivestimento assorbente è parte della firma. Rovinato, non assorbe più:
- **Le schegge.** Ogni colpo che prende il rivestimento **raddoppia la firma**, in tutte le direzioni e in tutte le bande,
  fino a **30 volte** (STIMA; il dossier 16 §4.7 arriva a 10–1000 in un settore, qui è una media). Il registro scrive
  «SCHEGGE: RIVESTIMENTO, FIRMA ×2», l'Ekran «RIVESTIMENTO DANNEGGIATO» (capitolo 3, §3.6.1).
- **La grandine.** Nei nuclei più forti di un temporale, sotto i due terzi della cima, ogni secondo c'è una probabilità
  su trenta di un colpo al rivestimento (STIMA [B]): «GRANDINE: RIVESTIMENTO DANNEGGIATO». Il radar meteo li mostra
  (capitolo 2, §2.7).
- **Dopo il volo.** Il rappezzo sul campo costa 24 ore; poi si vola, ma per **due settimane** la firma resta la radice del
  danno: ×4 diventa ×2 (STIMA). La striscia del comando, nel briefing, scrive «PRIZRAK 2: RAM RAPPEZZATO» (capitolo 12,
  §12.1.2).

Non c'è niente da fare in volo: si pensa il rientro più basso e più lontano dai radar.

## 5.4 Leggerla in cabina

**L'indicatore di firma**, sotto l'SPO-15 (`F1`, `F7`; capitolo 6, §6.5): una rosa della vostra firma in banda X, per
settori di 30°, vista poco da sotto, verde sotto 0,1 m², gialla fino a 2, rossa oltre. Le tacche bianche sul bordo sono i
radar accesi della difesa a terra; a destra, il numero è la σ che mostrate **al più vicino di loro**, nella sua banda.
Sotto: BAIE CHIUSE, APERTE o IN MOTO; una riga che dice, nell'ordine, TORRETTA FUORI, CARRELLO FUORI, AEROFRENO APERTO o
CARRELLO SU; le spie **RAD** (il radar meteo emette), **LAS** (laser acceso) e **AP** (autopilota). **Attenzione:** la rosa e
il numero contano baie, torretta e rivestimento, non carrello, flap, aerofreno e sportello.

**La pagina RCS** dell'MFD sinistro (`4`; di nuovo `4` va al radar meteo): la stessa rosa in banda X, con **tutte** le
configurazioni e il rivestimento, e per i **quattro radar accesi più vicini** la sigla, la distanza in km e la σ che gli
mostrate adesso. È la pagina da guardare prima di aprire qualcosa vicino a un radar.

Né l'una né l'altra conoscono l'E-3, i caccia, i radar civili o quelli dell'est: solo la difesa a terra della missione.

## 5.5 Il traverso e il notch

Il traverso esatto è il vostro aspetto peggiore: 14–32 m². Eppure è anche il migliore, per via del **notch**. Quasi tutti
i radar scartano gli echi che non si avvicinano e non si allontanano abbastanza: i Doppler e a onda continua per togliere
il suolo, gli MTI perché hanno una velocità cieca (dossier 06 §3.2 e §3.4). Se la vostra velocità verso il radar, sul
terreno e col vento, sta sotto la sua soglia, per lui non esistete, qualunque sia la firma.

| Radar | Soglia | Finestra attorno al traverso, a 250 m/s (CALCOLO) |
|---|---|---|
| CWAR, HPI (HAWK), AN/APY-2 (E-3), P-19 | 15 m/s | ±3,4° |
| PAR (HAWK), TPS-43E, P-18, P-37 | 20 m/s | ±4,6° |
| APG-63 (F-15) | 25 m/s | ±5,7° |
| Sapfir-23 (MiG-23) | 40 m/s | ±9,2° |

Soglie da `data/radar/`, quasi tutte STIMA [B]. Più lenti la finestra si allarga, più veloci si stringe.

**La regola** (capitolo 6, §6.2 e §6.4.1): **o di fronte, o perfettamente di traverso**. A metà strada, fra 50° e 85°, siete
fuori dal notch e mostrate 0,5–2 m²: da venti a cinquanta volte il frontale. Sbagliare di cinque gradi il traverso vuol
dire uscire dal notch con la firma dei fianchi ancora alta. Due radar in direzioni diverse non si mettono di traverso
insieme: scegliete quello che conta. L'esercizio 11 (capitolo 13) insegna a stare di traverso all'E-3.

## 5.6 Le emissioni

Ogni cosa che trasmette si può ascoltare, e un ricevitore vi sente molto più lontano di quanto un radar vi veda, perché
il segnale fa una strada sola (dossier 02 §3.7, dossier 06 §6.1). Il Prizrak emette con questi:

| Apparato | Quando emette | Come si spegne | Che cosa perdete |
|---|---|---|---|
| **Radioaltimetro** | sempre, finché funziona | pagina AVI, RALT | l'ago RV, la R dell'HUD, il SUO |
| **Doppler** | sempre, finché funziona | pagina AVI, DOPP | la navigazione: 30 m d'errore al minuto (capitolo 4, §4.2) |
| **Relyef** | col SUO acceso, anche a direttore | SUO spento (pagina SAU) | il volo sul suolo |
| **Radar meteo** | in ogni modo tranne GOTOV | `MOD` su GOTOV (pagina MET) | la vista delle celle |
| **RSBN** | finché è la fonte del FIX | fonte su A VISTA (pagina RAD) | il FIX da RSBN (capitolo 4, §4.5) |
| **Lampo d'autenticazione** | a ogni `D` | non premerlo | il riconoscimento dei nostri (capitolo 12, §12.1.1) |
| **Tasto della radio** | il 5 sulla manetta, con la leva SILENZIO abbassata | SILENZIO alzata, come all'avvio | niente: rispondere a parole non si può |

Il radar meteo accende la spia **RAD** e scrive `IZL`; per gli altri non c'è una spia. **Non emettono**: TV, bassa
luminosità e termico, l'ARK, il goniometro, la Beryoza. Il **laser** nel gioco nessuno lo sente. Il **Parol'** risponde solo
agli interrogatori dei nostri (capitolo 12, §12.1.5).

**Da quanto lontano.** Bande, potenze e antenne del Prizrak sono STIME [B] (`data/sensori/`): il dossier 02 ha solo il
fatto che emettono. Con quei numeri e quelli degli ascoltatori della slice, la distanza a cui vi sentono, in spazio
libero e con la vista libera (CALCOLO; il terreno la accorcia):

| Apparato | Stazione a terra, nel fascio | fuori dal fascio | RC-135, nel fascio | fuori dal fascio |
|---|---|---|---|---|
| Radar meteo, 9 kW | 540 km | 48 km | oltre l'orizzonte | 270 km |
| Radar meteo in RID, 3 kW | 310 km | 28 km | oltre l'orizzonte | 160 km |
| Relyef, 100 W, avanti e 5° sotto | 40 km | 2 km | 225 km | 13 km |
| RSBN, 300 W, quasi in ogni direzione | 50 km | 29 km dietro | 290 km | 160 km dietro |
| Doppler, 2 W, in giù e avanti | 3 km | 0,2 km | — | 1 km |
| Radioaltimetro, 2 W, in giù | 1,4 km | 0,2 km | — | 1,4 km |

Lettura: il radar meteo e l'RSBN si sentono da lontano; il Relyef da chi gli sta davanti; Doppler e radioaltimetro solo
passando quasi sopra chi ascolta. Il fascio del radar meteo spazza: lo prende chi sta nel settore.

## 5.7 Chi ascolta, e che cosa ne fa

Nella slice di Fulda ascoltano tre stazioni (`data/scenari/slice_fulda.toml`; posizioni e sensibilità sono STIME, perché
gli ESM NATO sono una lacuna del dossier 06 §8.1):
- la **stazione della Wasserkuppe** e la **stazione mobile di Hammelburg**, a terra;
- un **RC-135** fisso a 10 000 m, a ovest del teatro, più sensibile.

Una volta al secondo ognuna controlla se vi sente, con la linea di vista sul terreno. Poi:
1. **Identificato.** Sentito per 5 secondi in tutto (8 per l'RC-135), l'emettitore è riconosciuto.
2. **Allerta.** Venti secondi dopo, la difesa è in allerta per tre minuti dall'ultima volta: le batterie valutano in 5
   secondi invece di 15 e lanciano 3 secondi dopo l'aggancio invece di 6 (capitolo 10, §10.4).
3. **Il punto.** Due stazioni che vi sentono insieme danno la vostra posizione: il centro la passa alla batteria, che punta
   l'illuminatore anche senza avervi scoperti col radar (capitolo 6, §6.3).
4. **La prova.** Ogni stazione che vi ha identificato è un indizio di grado 4 nelle mani della NATO (§5.11).

Voi non lo sapete: lo dice il debriefing. Fuori dalle tre stazioni, il **lampo** e il **tasto** hanno regole loro: il
lampo lo prende chi ascolta dall'altra parte se siete entro 150 km dall'ovest (STIMA); il tasto lo sente chi è sulla
frequenza, e ne fa un caso (capitolo 12, §12.1.5).

## 5.8 La scia di condensazione

Sopra una certa quota i gas di scarico gelano e lasciate una scia bianca. Il motore usa il criterio di Schmidt-Appleman
(dossier 07 §4.1) una volta al secondo, con la temperatura della quota e l'umidità del regime. Col postbruciatore la scia
è un po' meno probabile (rendimento 0,10 invece di 0,25). In ottobre, sopra Fulda, la base dello strato delle scie sta
attorno ai **10 km**, fra 9,1 e 10,8 (dossier 07 §4.6, CALCOLO sui radiosondaggi di Meiningen); a gennaio scende attorno
agli 8,5.

- **Voi non la vedete** dalla cabina, come il pilota dell'U-2 del dossier 07 §4.5. Il debriefing lo dice dopo, se è durata
  più di un minuto: «Scia per 120 s: ti hanno visto da lontano».
- **Da terra la vedono da decine di km**: per gli occhi della difesa è un'area di 5 km per 60 m (dossier 07 §4.5), migliaia
  di volte l'aereo.
- **Senza Luna, no**: sotto 0,01 lux la scia non conta.
- **Per uscirne**: si cambia quota, quasi sempre in giù. Ridurre la spinta non serve (dossier 07 §4.7).

## 5.9 Visti a occhio

Chi guarda il cielo vi trova col modello di Andrews (dossier 07 §5.2): conta quanto sembrate grandi, la distanza, la
visibilità e la luce, secondo la soglia di contrasto dell'occhio (capitolo 12, §12.1.4). Quanto sembrate grandi, per lui
(STIME [B]):

| Che cosa | Area vista |
|---|---|
| L'aereo, di fronte o di lato | 12 m² |
| L'aereo, dalla verticale | 70 m² |
| La scia, se c'è e c'è luce | 300 000 m² |
| Di notte: luci di navigazione forti, deboli | 2000, 500 m² |
| Di notte: luci di formazione | 200 m² |
| Di notte: il postbruciatore | 2000 m² |

Le luci e la fiamma contano solo di notte (Sole più di 6° sotto l'orizzonte), e non chiedono contrasto. Le manopole
NAVIG. e FORMAZ. sono sul pannello LUCI della console sinistra (`F8`, capitolo 2, §2.7), e all'avvio sono spente:
lasciatele così.

| Chi guarda | Fino a | Note |
|---|---|---|
| Ogni batteria I-HAWK | 60 km, con la vista libera e senza nubi | in allerta guarda meglio; se vi vede, va in allerta e il centro sa dove siete |
| Le colonne NATO in marcia | 30 km | un terzo degli occhi, e il messaggio arriva con un minuto in più |
| I caccia d'allarme | 5 km di giorno; di notte 400 m a luci spente, 8 km con le luci | vi si mettono di fianco e vi fotografano (§5.11) |
| I piloti civili | 1500 m di giorno; di notte 300 m a luci spente, 1500 con le luci di formazione o di navigazione | solo se vi state avvicinando; scansano e lo dicono al controllore (capitolo 12, §12.1.5) |

In pratica, di giorno a 1,5 km da una batteria vi vedono in meno di un minuto; al buio, a 3 km, no (capitolo 12, §12.1.4).
Il rilievo e le nubi coprono. Sotto un bengala siete più visibili che al buio (capitolo 12, §12.1.4).

## 5.10 Il termico

**Dalla 0.82 la firma infrarossa del Prizrak c'è**, perché c'è chi la cerca: i cercatori dei missili della NATO (AIM-9,
Chaparral, Stinger, Redeye; capitolo 10, §10.11). È una classe in più della tabella degli altri aerei (`firma_ir.toml`), tutta
STIMA: in coda il 70% di un caccia a secco, di fianco la metà (la prolunga dorsale copre gli ugelli di lato), di fronte poco
meno; **col postbruciatore come tutti**, perché il pennacchio domina. In pratica: uno Stinger vi aggancia di coda a 4 km, di
fronte a 1,4, di fronte col postbruciatore a 5. Non c'è ancora nessun IRST che vi cerchi; in cabina c'è, dalla 0.83, l'avvisatore di lancio
(capitolo 10, §10.12).
Dalla 0.78 c'è quella **degli altri aerei**, per classe, aspetto, regime e velocità, perché la guarda il vostro IRST (capitolo 9,
§9.14; volume 2, C4). Il modello
termico che c'è (`termico.hpp`, dossier 07 §6) calcola le temperature del suolo e dei materiali a terra per il canale IR
della vostra torretta (capitolo 7). Del calore del Prizrak, per gli occhi, conta solo la fiamma del postbruciatore di notte
(§5.9); per i cercatori dei missili conta la firma qui sopra.

## 5.11 Le prove che restano

In pace non conta che vi abbiano visto: conta **che cosa resta in mano agli altri** (capitolo 12, §12.1.5, «Dopo: le
prove»). Ogni fatto è un indizio con un grado, dalla scala del dossier 23 §4.8, e ha un proprietario: la NATO, il Patto o
i civili, che prima o poi lo passano alla NATO. Quel che fa il Prizrak:

| Che cosa succede | Indizio | Grado |
|---|---|---|
| Un caccia vi ha visto di lontano | occhi | 1 |
| Un controllore nota la vostra eco; un caccia riceve l'ordine | traccia | 2 |
| Una traccia ignota per più di un minuto sul nastro di un centro militare; una chiamata su 121,5; il radar di un caccia vi prende; il lampo sentito dall'altra parte | traccia registrata | 3 |
| Una stazione identifica una vostra emissione; il tasto della radio; una richiesta d'atterraggio via radio | emissione | 4 |
| Un pilota civile fa rapporto | testimone | 5 |
| Un caccia vi si mette di fianco e vi fotografa | foto e sagoma | 6 e 7 |
| Un pezzo dell'aereo a terra; un relitto in acqua che qualcuno ha visto | frammenti, relitto | 7, 6 |
| Una collisione; l'aereo a terra intero; il pilota | rottame, uomo | 8, 9 |

**Quanto vi attribuiscono.** Dal grado 4 in su un indizio dice anche di chi siete: un'emissione poco (0,15), una foto di
più (0,35), una sagoma molto (0,55), un rottame quasi tutto. Gli indizi si combinano, senza mai superare 1. Che cosa ne viene, con le regole di
`prove.cpp` (CALCOLO):

| In mano alla NATO | Attribuito | Negabilità | Voto in pace |
|---|---|---|---|
| Una stazione vi ha sentito | 0,15 | «qualcuno ha visto qualcosa» | — |
| Due stazioni vi hanno sentito | 0,28 | «sospettano» | −1 |
| Un caccia vi ha fotografato da vicino | 0,71 | «sanno chi è stato» | −2 |
| Un rottame o un uomo a terra | — | «crisi» | −3 |

**Che cosa vuol dire, in volo.** Spegnete quello che emette prima di avvicinarvi alle stazioni d'ascolto: due che vi
sentono costano un punto. Non lasciatevi raggiungere da un caccia: una foto vale più di tutte le tracce. Il lampo e il
tasto sono prove: usateli solo quando servono. Il Patto, dalla parte sua, ha le sue prove, e da quella parte il
Prizrak non esiste: chi vi ha visto ha un problema (capitolo 12, §12.1.5).

## 5.12 Che cosa non c'è ancora

- **Un IRST nemico** che cerchi la firma infrarossa del Prizrak (i cercatori dei missili NATO ci sono dalla 0.82: §5.10;
  l'avvisatore di lancio in cabina dalla 0.83: capitolo 10, §10.12).
- **L'indicatore di firma completo**: la rosa sotto l'SPO-15 non conta carrello, flap, aerofreno e sportello. La pagina RCS
  sì.
- **La firma asimmetrica**: una baia laterale aperta da un lato solo, i danni al rivestimento zona per zona.
- **Gli emettitori a tratti**: un apparato a tratti emette come uno sano quando risponde, e tace quando non risponde.
- **Chi ascolta fuori dalla slice**: le tre stazioni sono quelle; l'E-3 e i caccia NATO non ascoltano. Dalla 0.82 l'avvisatore
  d'un caccia NATO registra solo il vostro radar di bordo, quando lo aggancia o lo illumina: è un'emissione (capitolo 10, §10.11). Dalla *versione
  0.72.6* l'indizio di una stazione dice che cosa ha sentito: il radar meteo, il Relyef, il radioaltimetro, il Doppler o
  l'RSBN.
- **Il laser rilevato** da chi lo riceve. Il disturbo c'è dalla 0.83, e si sente: capitolo 10, §10.12.
- **Gli effetti del ghiaccio** sul rivestimento: non si conoscono, e la firma non cambia (capitolo 12, §12.1.4).
- **Le prove dagli occhi delle batterie**: una batteria che vi vede va in allerta, ma non lascia un indizio. Dalla 0.82 lo lascia
  invece l'arma della NATO che vi tiene e non spara: lo riferisce alla rete (capitolo 10, §10.11).
