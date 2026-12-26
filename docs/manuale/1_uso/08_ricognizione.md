# Capitolo 8 — La ricognizione

*Stato: concept (3/11/2026), quasi tutto ancora da fare. Riferimento: `docs/05_concept_ricognizione.md`; fonti nel
dossier 18.*

*Che cosa c'è nel gioco alla versione 1.4.0:*
- *la torretta coi canali TV, BL e IR, la lista dei bersagli, il nome dato dall'inseguimento di punto, la foto
  d'archivio (FOT) e i punti segnati (SEG, `N`): capitolo 7;*
- *il nastro della pagina REG, che registra solo i segni, e il replay (capitolo 15);*
- *la pagina PROVE del debriefing: che cosa resta in mano agli altri (capitolo 12, §12.5);*
- *dalla 0.89 la presenza con la torretta su un punto, e dalla 0.96 il compito «segui e riferisci» con l'IRST (capitolo 12,
  §12.1.8): non sono fotografie;*
- *dalla 0.96 la pagina FASCICOLO del debriefing, coi giorni dopo il volo (capitolo 12, §12.1.13);*
- *dalla 1.1.0 il **fotoregistratore ФКП** della torretta (`K`, `*` del tastierino, l'automatico, la raffica allo sparo) e la
  pagina **FOTO** del debriefing, col grado di leggibilità di ogni fotogramma e ciò che vi si poteva leggere (§8.2.1);*
- *dalla 1.2.0 il **contenitore «Rakurs»** nella baia principale (panoramica, obliqua da 1000 mm, IR a righe, ELINT), la pagina
  **RIC** dell'MFD destro coi suoi tasti, le **strisce** di copertura sulla carta e l'analisi a terra dell'ELINT nel debriefing
  (§8.2.2, §8.3);*
- *dalla 1.3.0 il **fascicolo del bersaglio**: si sfoglia nel briefing e in volo sulla pagina **FASC** dell'MFD sinistro (CART di
  nuovo), coi criteri da spuntare e la **dichiarazione d'identificazione**; l'assistenza dichiarata «nome automatico»; nel
  debriefing il rullo **ID** della pagina FOTO, con le dichiarazioni accanto alla verità e gli errori del fascicolo svelati
  (§8.4, §8.5);*
- *dalla 1.4.0 il **rientro**: il rapporto rapido, lo sviluppo, il **tavolo luminoso** (strisce per sensore, lenti, lampo col
  fascicolo, termico in negativo, marcatura), l'**interprete del reggimento**, la velina e lo schema di ricognizione; nel debriefing il
  rullo **VAL** col **valore dell'informazione**, fuori dal voto e dall'esito; l'assistenza «fascicolo senza errori» (§8.7).*

*Non ci sono ancora: il confronto affiancato in vista sensore, l'autopilota d'attacco, lo stereo e l'altezza dall'ombra al tavolo, il
collegamento dati, le missioni di sola ricognizione col valore nel voto (capitolo 12), la campagna, le conseguenze delle regole
d'ingaggio. Il Rakurs si comanda solo dai tasti della pagina RIC: `J`, `O`, `F` e `I` restano la luce della cabina, le
opzioni, la visiera e gli aiuti (appendice A); il fascicolo e la dichiarazione stanno sui tasti della pagina FASC, e nessun tasto
diretto è nuovo. Il resto del capitolo, dove non dice «com'è nel gioco», descrive il progetto.*

## 8.1 Tre cose da fare

In tempo di pace la ricognizione è il vostro mestiere principale. Una missione riesce solo se riuscite a:
1. **vedere** ciò che il comando chiede, abbastanza bene da poterlo leggere;
2. **portarlo a casa**: le foto sono su pellicola, e la pellicola torna con voi;
3. **non farvi vedere**: una foto perfetta di un sito che sa di essere stato fotografato vale poco, e un Prizrak
   fotografato dalla NATO è un incidente politico.

La foto migliore è anche la più rischiosa. Ogni missione vi chiede di scegliere fra dettaglio e rischio.

## 8.2 Con che cosa riprendete

**La torretta «Sova»** (capitolo 7) trova e conferma i bersagli. Due aiuti per la ricognizione:
- il **nastro** registra tutto ciò che mostra, ma rivisto è meno nitido del vivo;
- il **fotoregistratore** ФКП fotografa lo schermo a ogni scatto (`K` o `*` del tastierino; tenendoli, uno al secondo), a piena
  qualità, così com'è: i dati sono quelli che lo schermo mostra, niente a margine. Avete 700 fotogrammi. Com'è nel gioco dalla
  1.1.0: §8.2.1.

### 8.2.1 Il fotoregistratore ФКП, com'è nel gioco (dalla 1.1.0)

*Regola `fkp_105`; i nastri di prima della 1.1.0 si rivedono senza. Fonti e numeri: volume 2, capitolo C6, §C6.3.13; la macchina
vera: volume 3.*

Il Prizrak porta il fotoregistratore dei caccia del suo tempo, il ФКП-ЕУ del MiG-29: una piccola cinepresa con 20 m di
pellicola da 35 mm, circa 700 fotogrammi. Su quei caccia guarda il collimatore; sul Prizrak fotografa **lo schermo della torretta**, cioè l'immagine della
pagina TV dell'MFD destro con i suoi simboli, nel canale e nel campo di quel momento. La posa è di 1/20 di secondo.

**Quando scatta**, uno scatto per volta, in quest'ordine:
1. **la raffica**: quando un'arma parte (una bomba sganciata, un missile lanciato, un colpo del cannone), nove fotogrammi al
   secondo, fino a 2 s dopo l'ultima partenza. Non si spegne: è il ФКП che documenta il tiro;
2. **a mano**: `K` o `*` del tastierino (sul gamepad, X) scattano un fotogramma alla pressione; tenuti, uno al secondo;
3. **l'automatico**, acceso al decollo: con la torretta fuori e **asservita**, un fotogramma ogni 1,75 s; **agganciata** (area,
   punto, memoria, deriva), uno al secondo. Con la torretta libera, a riposo o dentro non scatta. Si spegne e si riaccende col
   tasto **ФКП** della pagina REG (capitolo 7, §7.5).

L'automatico consuma pellicola: un volo come «Porta aperta» col pilota di prova ne usa circa metà. Se vi serve per dopo,
spegnetelo e scattate a mano. **A pellicola finita** il ФКП non scatta più, e lo dice nel registro di bordo (e ogni volta che
premete il tasto a vuoto). Senza corrente sulla barra non scatta. Un fotogramma preso con la torretta dentro, guasta, o con
l'MFD destro spento non mostra il mondo.

**In volo** la pagina REG mostra i fotogrammi rimasti e il modo, e una tacca sopra la striscia del nastro per ogni scatto fatto
mentre il nastro girava; il clic sull'obiettivo ФКП dell'HUD dice lo stesso. **Che cosa vale una foto, in volo non lo sapete**:
lo dice soltanto il debriefing.

**Nel debriefing**, la pagina **FOTO** (la settima linguetta, fra PROVE e FASCICOLO): i fotogrammi in fila su una striscia di
pellicola, con l'ora, il canale, il campo, la distanza e il grado; su e giù (o un clic sulla striscia) scelgono il fotogramma,
PagSu e PagGiù saltano di dieci. Il fotogramma scelto è stampato a grandezza vera, con i suoi numeri:
- la **distanza** dal punto che la linea di mira tocca, la depressione e la luce;
- il **dettaglio**: quanti metri vale una coppia di righe dello schermo, lungo la vista e sul terreno;
- il **mosso**: quanto il terreno è scivolato nel campo durante la posa. Con la torretta stabilizzata su un punto è quasi zero; ferma
  sull'aereo, bassa e veloce, è di metri;
- il **contrasto**: la foschia, la luce (di notte la TV non tiene niente) e le nubi; al termico, il calore e l'umidità;
- il **grado di leggibilità**, da 0 a 9, su una scala come la NIIRS: 9 sotto i 10 cm, 5 fino a 1,2 m, 1 oltre i 9 m, 0 se non
  resta niente.

Sotto, gli oggetti dentro il fotogramma, ciascuno con **che cosa se ne poteva leggere** (niente, rilevato, riconosciuto, cioè la
classe, identificato, cioè il tipo) accanto a **che cos'era davvero**: un'esca presa per una batteria è in rosso. Un oggetto
coperto da una rete mimetica vuole un dettaglio una volta e mezzo più fine; al termico, di notte, un'esca è lamiera fredda e si
stacca poco dal fondo.

Che cosa **non** c'è ancora: il tavolo luminoso con le lenti e le marche (§8.7), la dichiarazione d'identificazione (§8.5), il
punteggio della ricognizione. Il contenitore «Rakurs» c'è dalla 1.2.0: §8.2.2. La pagina FOTO dice che cosa una foto permetteva di
leggere; non che cosa avete visto voi.

### 8.2.2 Il contenitore «Rakurs», com'è nel gioco (dalla 1.2.0)

*Regola `rakurs_106`; i nastri di prima della 1.2.0 si rivedono senza. Il nome e il contenitore sono inventati; ogni parte ha
un modello vero (volume 3, «Il contenitore Rakurs»). Fonti e numeri: volume 2, capitolo C6, §C6.3.14.*

**Come si porta.** Nella schermata del carico (dal briefing, dall'editor o dalla partita veloce) la riga della **B1** o della
**B2** ha, fra le scelte, «RAKURS, CONTENITORE DA RICOGNIZIONE»: prende il posto delle armi di quella baia e pesa 750 kg, al
baricentro della baia. Ce n'è uno solo; l'altra baia resta come volete, e i due R-73 delle laterali restano. Il carico di serie
delle missioni non lo porta: lo scegliete voi. In guerra fredda e in crisi il carico di serie toglie le armi, non il Rakurs.

**Le finestrelle.** La baia resta chiusa: i sensori guardano da tre finestrelle con otturatore, che si aprono e si chiudono in
un secondo. **Aperte, alzano la firma da sotto di circa 2,5 volte** (le porte della baia aperte la alzano di 30–100 volte): i
radar che vi guardano dal basso se ne accorgono. Chiuse, la panoramica, l'obliqua e l'IR non riprendono e non consumano pellicola.
L'ELINT ha le sue antenne e ascolta sempre.

| Sensore | Modello vero | Quote | Luce | Carica | Che cosa dà |
|---|---|---|---|---|---|
| **Panoramica** | AP-402M, 90,5 mm f/3,5 | 150–2000 m sul suolo | Sole sopra 5° | 800 fotogrammi | sotto l'aereo il dettaglio migliore: a 200 m una coppia di linee vale 9 cm (grado 8–9). Striscia larga 10 volte la quota, qualità piena entro ±60° |
| **Obliqua 1000 mm** | AFA-42/100, f/7 | 3000–15 000 m | Sole sopra 10–15° | 250 fotogrammi | di lato (a destra o a sinistra), 15° sotto l'orizzonte: da 5000 m guarda fra 11 e 44 km. Vuole ali livellate: oltre 0,5°/s di rateo la foto è mossa |
| **IR a righe** | Zima | 200–1000 m | anche di notte | 15 minuti | il calore: motori accesi, hangar caldi, esche fredde. Meno sensibile del termico della torretta; al crossover (alba, tramonto) non si stacca niente |
| **ELINT** | SRS-13 Tangazh | — | sempre | ore | per ogni radar acceso che arriva fino a voi: la frequenza, la ripetizione e **il lato**, destra o sinistra. Non dove |

**Quanto dura la carica.** La panoramica scatta da sola, con la cadenza che serve a coprire il terreno senza buchi: un
fotogramma ogni 0,75 volte la quota, meno il 15 % di sovrapposizione. A 200 m e 950 km/h è un fotogramma ogni mezzo secondo, e
la carica dura 6–7 minuti, circa 100 km; a 400 m il doppio. Accendetela solo sopra gli obiettivi. L'obliqua tiene il 60 % di
sovrapposizione, per la coppia stereo.

**Quando una ripresa vale poco.** Se la quota è fuori dal campo del sensore, la luce sotto la soglia della pellicola, il mosso
più grande del dettaglio (la panoramica e l'obliqua compensano il moto in avanti, ma non la virata; l'IR a righe sotto i 200 m e
veloce lascia buchi fra le righe), la foschia o una nube in mezzo, **la ripresa avviene lo stesso**, ma vale poco. Il gioco non
ve la nasconde e non la corregge: la pagina RIC e le strisce lo dicono mentre riprendete (§8.3), la pagina FOTO del debriefing
dice quanto valeva.

**A mano o con AUTO.** Ogni sensore si sceglie col suo tasto della pagina RIC. Con **AUTO spento**, scelto vuol dire in ripresa
(se le finestrelle sono aperte: le aprite voi, col tasto FIN). Con **AUTO acceso**, i sensori scelti riprendono soltanto sopra
i punti «B» del piano di volo (le missioni di oggi non hanno obiettivi di ricognizione: i loro bersagli sì), da 1,5 km prima a
1,5 km dopo il punto e se il punto cade nella loro striscia; le finestrelle si aprono da sole un secondo prima e si richiudono
dopo. È la pratica reale: il pilota pensa al volo. L'ELINT, se scelto, ascolta sempre.

**Annotazione a margine.** Ogni fotogramma del contenitore porta sul bordo l'ora, il numero, la posizione e la quota, e un
segno ogni cinque fotogrammi (sul Su-24MR «posizione e ora registrate per ogni foto»). Il ФКП invece non ha niente a margine.

**Quale sensore.** Di notte la panoramica e l'obliqua non servono: restano l'IR a righe, il termico della torretta e
l'ELINT. Con la foschia l'obliqua è inutile. Attraverso le nubi non passa nulla, salvo l'ascolto elettronico.

## 8.3 La pagina RIC e le strisce

*Dalla 1.2.0, regola `rakurs_106`.*

La pagina **RIC** dell'MFD destro c'è solo col Rakurs nel carico: col tasto PAG viene dopo STAT. Sul tablet MFD si vede come
le altre.

| Riga | Che cosa dice |
|---|---|
| PAN, OBL D o S, IR, ELI | lo stato di ogni sensore: PRONTO, ATTESA (scelto, aspetta le finestrelle), AUTO (scelto, aspetta un punto B), RIPR (in ripresa), FINITO, SPENTO (senza corrente); a destra i fotogrammi rimasti, i minuti d'IR, le ore di pellicola dell'ELINT. Un sensore scelto la cui ripresa vale poco ha il motivo in negativo: QUOTA, LUCE, MOSSO, FOSCHIA, NUBE, RATEO, V/H, TERMICO |
| FIN | le finestrelle APERTE, CHIUSE o IN MOTO, e l'avviso «RCS ×2,5» in negativo quando sono aperte |
| V/H | la velocità al suolo divisa per la quota: la zona buona piena, quella del mosso a tratteggio (per l'IR il limite dello specchio, per la panoramica quello della compensazione), la tacca è adesso. A destra il valore; con l'obliqua scelta, il rateo dell'asse in °/s (R) |
| SOL, LUN | l'altezza del Sole e della Luna; «LUCE» in negativo sotto la soglia della macchina scelta |
| PROSS | il prossimo punto B del piano e la sua distanza |
| ELINT | gli ultimi radar sentiti: la frequenza, la ripetizione (BAS bassa, MED media, CW onda continua) e il lato. **Non dove** |

| Tasto | Che cosa fa |
|---|---|
| 1 PAN | sceglie o spegne la panoramica |
| 2 OBL | sceglie o spegne l'obliqua |
| 3 DES/SIN | il lato dell'obliqua |
| 4 IR | sceglie o spegne l'IR a righe |
| 5 ELI | sceglie o spegne l'ELINT |
| 6 FIN | apre o chiude le finestrelle (con AUTO le comanda lui) |
| 7 AUTO | AUTO acceso o spento |
| 8 TV | torna alla pagina TV |
| 0 PAG | la pagina dopo |

**Le strisce.** Sulla carta dell'MFD sinistro (pagina CART), dietro di voi, restano le strisce di ciò che avete ripreso con la
panoramica, l'obliqua e l'IR, larghe quanto il campo vero a terra: **piene dove la ripresa è buona, tratteggiate dove mosso,
luce, foschia o quota la rovinano**. Dicono dove avete ripreso e come, non che cosa c'era: quello si scopre al rientro. Per
l'ELINT, in volo, nessuna ellisse: la pellicola dice solo il lato.

**Nel debriefing**, la pagina **FOTO** ha cinque linguette in alto a destra (il tasto `/` del tastierino le gira): **ФКП**, i
fotogrammi della torretta (§8.2.1); **PAN**, **OBL** e **IR**, quelli del contenitore, ognuno con l'annotazione a margine, la
fisica (dettaglio, V/H, rateo, mosso, contrasto, grado) e gli oggetti dentro con la lettura accanto alla verità; **ELINT**,
l'elenco dei radar ascoltati e, **dall'analisi a terra**, un'ellisse per ciascuno sulla carta: 10–30 km con una sola passata,
più stretta con più passate e con la rotta che lo lascia ora a destra ora a sinistra. A matita rossa, dov'era davvero. A terra
ci vogliono circa 8 ore d'analisi per ogni ora di pellicola: il debriefing lo dice. Le strisce stanno anche sulla carta del
sommario.

Che cosa **non** c'è ancora: il tavolo luminoso con le lenti e le marche (§8.7), il collegamento dati, il valore dell'informazione
e il punteggio della ricognizione.

## 8.4 Il fascicolo del bersaglio

*Com'è nel gioco dalla 1.3.0 (regola `fascicolo_107`). Da non confondere con la pagina **FASCICOLO** del debriefing (capitolo 12,
§12.1.13), che dice i giorni dopo il volo: questo è il materiale che studiate **prima**, e che portate in cabina.*

Ogni missione d'attacco ha il fascicolo del suo bersaglio (gli esercizi e i compiti senza bombe no). Quello di «Porta aperta» e
quello di «Cavalleria a terra» sono scritti a mano; gli altri si fanno dalla classe del sito (batteria I-HAWK, radar, centro,
colonna, impianto, aeroporto degli elicotteri). Dentro:
- la **carta** 1:50 000 attorno alle coordinate del bersaglio, con la rotta, la croce e la direzione d'arrivo;
- la **foto del satellite** a pellicola «Kobalt», con i suoi giorni, l'ora del passaggio e la scala (0,5–2 m), le nubi di quel
  giorno e la grana; nord in alto. *Dalla 1.5.1* è una stampa più fitta e contrastata: si contano i terrapieni e i mezzi. La
  risoluzione resta quella scritta sotto la foto: due cose più vicine restano una macchia, anche ingrandendo;
- lo **schizzo d'agente**, coi suoi giorni: i pezzi a matita, numerati;
- lo **schema**: che cosa c'è (quanti, che cosa, le misure), che cosa conta, le difese note, i rapporti degli equipaggi;
- le **sagome** del tipo, dall'alto e di fianco, e degli oggetti finti noti;
- i **criteri d'identificazione**: due o tre cose che devono esserci;
- le **fonti** con la loro età e qualità, e la **luce all'ora d'arrivo** (il Sole, la Luna).

**La foto la disegna il motore**: è il mondo com'era al passaggio, ripreso dall'alto con la luce di quell'ora. Per questo le
differenze sono vere. E il fascicolo **può sbagliare**, come sbagliavano quelli veri: il seme della sortita decide se un
bersaglio mobile al passaggio stava altrove, se l'intelligence ha preso un'esca per il vero (solo se un'esca nel mondo c'è), se
manca una costruzione o una difesa arrivata dopo, se le coordinate sono sbagliate di 200–500 m, se lo schizzo è superato. In
guerra fredda gli errori sono più rari, in crisi e in guerra più frequenti (volume 2, §E5.3.26). **Il mondo del volo non cambia**:
cambia solo che cosa dice il fascicolo. *Dalla 1.5.1* gli errori stanno a ciò che un satellite può davvero mancare: arrivano dopo la
foto solo mezzi, difese mobili e costruzioni leggere (mai un terrapieno o un hangar); se la batteria era altrove, i terrapieni e gli
edifici sono rimasti dov'erano; un aeroporto non si sposta, ma i suoi elicotteri quel giorno potevano non esserci. Che cosa era sbagliato lo sapete al debriefing.

**Nel briefing** il cartellino **FASCICOLO DEL BERSAGLIO**, in alto accanto a quello del carico, apre il fascicolo sul tavolo:
cinque pagine (carta; foto e schizzo; schema; sagome; criteri, fonti e luce). Un clic a destra del foglio volta avanti, a sinistra
indietro, fuori lo chiude; Invio decolla come sempre.

![Il fascicolo del bersaglio nel briefing](../../immagini/tela_960/fascicolo.png)

*Dalla 1.12.0* la foto del satellite è a **un punto per punto**, senza ridurla: si vede tutto quel che il satellite ha visto, e niente di più. Se
è più larga della finestra (gli aeroporti), il **destro tenuto** la fa scorrere. Accanto stanno insieme lo **schizzo d'agente**, i **criteri** e le
**fonti**, che prima erano su pagine diverse: si guarda la foto e si legge che cosa cercarci. Le **sagome** sono i modelli del gioco, dall'alto e di
fianco, coi metri; l'ultima pagina ha le fonti messe nel tempo e la **rosa della luce**: dov'è il Sole o la Luna all'ora d'arrivo, e da dove arrivate voi.

**In volo**, sull'**MFD sinistro**: **CART di nuovo** apre la pagina **FASC** (il tasto in alto diventa FAS; solo se la sortita ha un fascicolo), e CART torna alla
carta. Il tasto 6 della tastiera (**PAG**) gira le sottopagine:
- **CARTA**: la carta del fascicolo, con la croce e la rotta; a destra la scala, l'edizione, le coordinate (gradi e primi); sotto
  l'ora d'arrivo, il Sole e la Luna;
- **FOTO**: il riferimento. **Non si allinea da solo**: **SAT** passa allo schizzo d'agente (AGE) e torna, **ROT** lo ruota di 15°,
  **SCA** lo ingrandisce ×2 e ×4, **SPO** fa dei quattro tasti le direzioni (FIN finisce). In alto la fonte, i giorni e la scala;
- **SCHEMA**: i pezzi coi numeri e le misure, e che cosa conta;
- **SAGOME**: il tipo e l'esca nota;
- **CRITERI**: §8.5.

Come ogni pagina dell'MFD, la FASC s'ingrandisce a 2× e a pieno schermo. La pagina TV sta sull'MFD destro: confrontate da lì.

Leggete sempre **fonte, data e qualità**. Una foto di undici giorni fa mostra com'era il sito undici giorni fa; lo schizzo di un
agente è fresco ma può essere sbagliato.

*Non c'è ancora* il confronto affiancato in vista sensore (`F6`) col tasto LAMPO del progetto: vorrebbe un tasto diretto nuovo e
l'immagine della torretta a metà, ed è rimandato (la tabella dei tasti di `docs/05` §4.4 è superata).

## 8.5 Riconoscere il bersaglio

1. **Dal grande al piccolo**: prima il terreno (strade, fiumi, margini dei boschi), poi la disposizione, infine
   l'oggetto. Il terreno cambia poco: fidatevi di quello.
2. **Attenti alla prospettiva**: la foto del fascicolo è vista dall'alto, voi guardate di lato. Da bassa quota un
   piazzale quadrato sembra una striscia sottile.
3. **Cercate ciò che è cambiato**: un oggetto in più o in meno è un'informazione.
4. **Diffidate delle esche**: niente tracce nel fango, ombre strane, fredde al termico, nessun mezzo di servizio,
   nessuna attività. Un sito troppo perfetto è sospetto.
5. **Spuntate i criteri e dichiarate.** Sulla sottopagina **CRITERI** della FASC: **SU** e **GIÙ** (tasti 7 e 8) scelgono la riga,
   **SPU** (9) spunta o toglie il criterio visto; sulle ultime tre righe lo stesso tasto, **DIC**, dichiara: **È LUI**, **ESCA** o
   **NON È LUI**. **AZZ** (0) toglie le spunte. La dichiarazione riguarda **ciò che la torretta guarda**: il pezzo agganciato, o il
   punto del terreno sulla linea di mira; con la torretta dentro, il punto del fascicolo. Il motore registra l'ora, il canale, la
   distanza, i criteri spuntati e fin dove la fisica lasciava leggere ciò che guardavate, ma **non vi dice se avete ragione**: il
   registro scrive «DICHIARATO: È LUI · CRITERI 3/3» e basta (C8). Potete dichiarare più volte: contano tutte.

**L'assistenza «nome automatico».** Accesa, la torretta e l'HUD danno al punto agganciato il nome della lista, come prima della
1.3.0 (capitolo 7, §7.3.1). Spenta (opzioni, scheda GENERALE, «NOME DEL BERSAGLIO: DICHIARATO»), danno solo ciò che la fisica
permette: entro la portata di riconoscimento la **classe** del pezzo dalla sua forma («STAZIONE RADAR»), oltre **RILEVATO**; il
tipo lo dite voi con la dichiarazione. Di serie è **accesa** in tutte le missioni di oggi, e non rende il volo «non standard»: non
tocca il voto. Il debriefing la segna. Le missioni di ricognizione, quando ci saranno, la spegneranno di serie.

**Le regole d'ingaggio** (docs/05 §5.5) in questa versione **si registrano soltanto**: per ogni bomba, missile o raffica il
debriefing dice se è partito con l'identificazione positiva che il gradino chiede. In guerra fredda e in crisi non si colpisce; in
guerra limitata servono tutti i criteri spuntati, la dichiarazione «è lui» e un fotogramma ФКП prima del colpo (l'autorizzazione
del comando via radio non c'è ancora); in guerra convenzionale basta la dichiarazione «è lui». **Nessuna conseguenza** su esito,
voto o carriera: arriveranno con le missioni e la campagna.

**Al debriefing**, sulla pagina FOTO, il rullo **ID** (la sesta linguetta, o il `/` del tastierino): la foto del fascicolo con il
bersaglio vero a matita rossa, dove lo diceva il fascicolo a matita blu e i punti dichiarati; poi ogni dichiarazione accanto alla
verità (**giusta**, **sbagliata**, **esca presa per vera**, **vero preso per esca**; senza dichiarazioni il bersaglio resta **non
confermato**), con la scala del giudizio in tre gradini (per «Porta aperta»: un mezzo – un radar – l'HPI dell'I-HAWK) e il gradino a
cui arrivava la fisica; il fascicolo svelato, errore per errore; i colpi con le regole d'ingaggio. Un clic su una dichiarazione
porta al suo fotogramma ФКП.

## 8.6 Non farsi vedere

| Che cosa vi tradisce | Come evitarlo |
|---|---|
| Radar | rotte di taglio rispetto ai radar; finestrelle e torretta aperte solo sopra l'obiettivo |
| Vista | notte, valli, quota sotto le scie |
| Rumore | non passare bassi sui villaggi e sulle caserme: le segnalazioni arrivano ai comandi in pochi minuti |
| Calore | niente postbruciatore |
| Emissioni | silenzio elettronico; IFF spento sopra la NATO |
| Abitudini | **una sola passata**; rotte diverse da una missione all'altra |

Il debriefing, alla pagina PROVE, dice che cosa resta in mano agli altri: **rilevato**, **correlato**, **attribuito**,
**intenzione** (capitolo 12, §12.1.5). Nelle missioni di pace le prove abbassano il voto, e lo faranno anche con foto
perfette. E un ricognitore scoperto avverte il nemico: nei giorni seguenti
coprirà, disperderà, porterà esche.

## 8.7 Al rientro: il tavolo luminoso

*Com'è nel gioco dalla 1.4.0 (regola `tavolo_108`; `docs/05` §7 e §8; dossier 40 §4–§5). Si apre da solo a volo finito, nel gioco in
finestra, se il volo ha portato a casa dei fotogrammi (del ФКП o del «Rakurs»); senza materiale si va al debriefing come prima. Dal
debriefing ci si torna dalla pagina FOTO, rullo VAL, col tasto `0` o col bottone AL TAVOLO.*

### 8.7.1 Il rapporto rapido

Un modulo battuto a macchina, «ДОНЕСЕНИЕ ЭКИПАЖА»: il rapporto dell'equipaggio dopo l'atterraggio. Quattro righe, ognuna con quattro
campi che si scelgono da elenchi:
- **BERSAGLIO**: niente, il bersaglio del fascicolo, o un altro oggetto;
- **CLASSE**: le classi della tabella sovietica delle scale (stazione radar, rampa di missili, mezzi fermi…);
- **QUADRATO**: il quadrato chilometrico della carta di lavoro (le decine e le unità dei km est e nord, «4357»), fra quelli dove la
  torretta o il contenitore hanno guardato;
- **ORA**: i minuti in cui avete scattato.

Le frecce scelgono la riga e il campo, `PageUp` e `PageDown` o un clic (a sinistra indietro, a destra avanti) cambiano il valore, i tasti
`1`…`4` girano il campo corrispondente. `Invio` consegna; `0`, o SALTA, salta il rapporto. Il rapporto porta la sua ora, 20 minuti dopo
l'atterraggio: se dice il bersaglio giusto, con una classe d'un suo pezzo e il suo quadrato, è il **primo rapporto** e la tempestività
dell'informazione parte da lì (§8.7.5). Sbagliato non costa niente: non arriva prima.

### 8.7.2 Lo sviluppo

Un foglio con l'ora di ogni passo: l'atterraggio, il rapporto dell'equipaggio, il film al laboratorio del reggimento (un'ora dopo), le
prime letture sul negativo bagnato (12–15 minuti dopo), la pellicola sviluppata e asciutta dopo un **salto di 30–60 minuti** (STIMA,
dal seme della sortita: ogni sortita ha il suo). Lì si va al tavolo. **Al tavolo l'orologio è fermo**: è una missione singola. Il foglio
dice anche a che ora il rapporto completo arriverà al comando: 1–3 ore dopo il film al laboratorio.

*Dalla 1.13.0* accanto al modulo c'è la **cartina dei quadrati ripresi**, con quanti fotogrammi ci sono in ognuno, e accanto all'orario la **camera oscura**, con la pellicola appesa: sono i fotogrammi del
vostro volo, in piccolo. Nessuna delle due dice che cosa c'è nelle foto.

### 8.7.3 Il tavolo

![Il tavolo luminoso](../../immagini/tela_960/tavolo_luminoso.png)

Il vetro illuminato. In alto le **linguette dei rulli**: ФКП, e se c'era il Rakurs PAN, OBL, IR, e il nastro ELINT con le sue ellissi.
Sotto, la **striscia** del rullo scelto, coi numeri e le ore. *Dalla 1.13.0* tiene nove fotogrammi, e il fotogramma scelto è a sinistra, ingrandito un numero intero di volte: tre il ФКП e l'obliqua,
due la panoramica e l'IR a righe, che sono larghi. A destra, **sempre in vista** e mai sopra la foto, gli strumenti, la lente, le misure, la marca che state facendo e l'elenco di quelle fatte. Fino alla
1.12.0 lente e menù si aprivano uno sull'altro. Quando due marche sono vicine le loro scritte si spostano, con un filo che le riporta al segno.
Passando a un fotogramma più basso, la lente che cadrebbe fuori si rimette al centro.

Il nastro **ELINT** al tavolo mostra le ellissi, la frequenza, la ripetizione e, *dalla 1.13.0*, **quando si sentiva** ogni radar e da che lato. Non dice più chi era il radar, né dov'era, né di quanto
l'ellisse sbagliava: fino alla 1.12.0 lo diceva già qui, ma è la verità, e la dice il debriefing, nella pagina FOTO al rullo ELINT.

Le marche stanno nei punti del fotogramma, non dello schermo: un tavolo lavorato con una versione di prima si apre con ogni segno al suo posto e lo stesso valore.

| Tasto | Strumento |
|---|---|
| `1` `2` `3` `4` | le **lenti** 2×, 4×, 8× e 10× con la scala di misura (di nuovo: via la lente). La lente segue il mouse sul fotogramma; la rotella la cambia |
| `5` | il **lampo** col fascicolo: il fotogramma grande e la foto del satellite del fascicolo si alternano; il satellite resta piccolo nel pannello |
| `6` | il **termico in negativo**, sui fotogrammi termici (il canale IR del ФКП, l'IR a righe) |
| `7` | il **grado visibile**: il grado di leggibilità di ogni fotogramma sotto la striscia e sotto il fotogramma. È un'**assistenza dichiarata** |
| `8` | l'**interprete del reggimento**: marca da solo (§8.7.4). Assistenza dichiarata |
| `0`, `Invio` | il rapporto completo (§8.7.6) |
| frecce a sinistra e a destra; `PageUp` e `PageDown` | il fotogramma; dieci alla volta |
| frecce su e giù | il rullo, e in fondo il nastro ELINT |

**Le lenti non inventano.** Ingrandiscono i punti del fotogramma: un punto diventa un quadratino, e sopra si vede la **grana** della
pellicola. Se il dettaglio che resta (dopo il mosso e la foschia) è più grosso d'un punto, la lente mostra la media dei punti vicini.
La 10× ha la scala in metri, misurata lì dove la lente guarda.

**La marca.** Un clic sul fotogramma apre il menù della marca, col segno dov'è il clic:
- **RILEVATO** (c'è qualcosa), **RICONOSCIUTO** (la classe), **IDENTIFICATO** (il tipo, dalle sagome del fascicolo), oppure **ESCA**
  (identificato come finto);
- la **CLASSE** e il **TIPO** con le frecce a sinistra e a destra;
- il **NUMERO**, se sono più d'uno (`PageUp` e `PageDown` di dieci): la marca conta i pezzi della classe dentro un cerchio attorno al
  segno, e un conteggio grande, da dieci in su, ha la tolleranza del **10 %**, come nei manuali del 1948;
- SEGNA (`Invio`), TOGLI LA MARCA QUI, LASCIA STARE (`0`).

Il fotogramma non impedisce di sbagliare: potete dire «radar» di un punto grigio. Il giudizio arriva col punteggio. Si può marcare
anche ciò che si è visto solo dal vivo: è sul rullo del ФКП, che fotografava lo schermo della torretta. Sulla striscia i segni del
pilota sono rossi; quelli dell'interprete blu, con la И.

### 8.7.4 L'interprete del reggimento

Un'assistenza dichiarata, segnata nel debriefing. Marca da solo ogni oggetto che si poteva leggere, una volta, sulla foto dove si legge
meglio, fin dove la foto lo permette. E sbaglia come gli interpreti veri:
- **conta le esche** quando la forma è giusta: un'esca riconoscibile è per lui una batteria;
- **non vede i mezzi sotto la rete**;
- **scambia i tipi al limite della risoluzione**: quando il dettaglio è appena sotto la soglia d'identificazione, un tipo per un altro;
- **in pace è un soldato di leva** (guerra fredda): lento, lascia indietro qualcosa, sbaglia il tipo una volta su due al limite; **in
  crisi e in guerra un ufficiale**: una volta su cinque. È un dato del 1962 (due generali che chiedevano ufficiali al posto dei soldati
  di leva) usato per il 1986, e lo si dichiara.

Il pannello dice quanto ci metterebbe (3 minuti a fotogramma la leva, 1,5 l'ufficiale): solo detto, perché qui l'orologio è fermo.
Se marcate anche voi lo stesso pezzo, conta la vostra marca.

### 8.7.5 Il valore dell'informazione

Al debriefing, pagina FOTO, il settimo rullo **VAL**. **Non entra nel voto né nell'esito delle missioni d'attacco**: è un numero a sé,
una STIMA da tarare. Dalla 1.5.0, nelle **missioni di ricognizione**, diventa il voto (§8.8); dalla 1.5.1 lì il rullo VAL mostra gli
EEI uno per uno (copertura, qualità, giustezza, peso, nuovo, esche, il perché), la parte del valore pieno, l'esito e il voto.

    valore = Σ voci ( copertura × qualità × giustezza × peso × nuovo ) × tempestività × politico

- **Le voci** sono i pezzi del bersaglio per tipo, dallo schema del fascicolo (gli HPI, i lanciatori, il PAR…).
- **Copertura**: quanti pezzi della voce sono stati ripresi in modo da **riconoscerli** (il compito d'una missione d'attacco).
- **Qualità**: il grado migliore delle foto della voce rispetto a quello che serve per riconoscerla.
- **Giustezza**, pezzo per pezzo: +1 la marca giusta; −1 un vero non visto dove la foto lo lasciava rilevare, un vero detto esca, una
  marca dove non c'è niente; −0,5 la classe o il tipo sbagliato, o un conteggio fuori tolleranza; una marca giusta ma oltre ciò che il
  fotogramma lasciava leggere vale la metà (fortuna, non lettura); una marca giusta ma sotto il compito (rilevato dove serviva
  riconoscere) vale la metà.
- **Le esche prese per vere** e le marche senza oggetto stanno in una riga a sé: −1 ciascuna, col peso del bersaglio.
- **Peso**: le quattro categorie del fronte, nucleari 4, aeroporti 3, difese e comandi 2, riserve e ponti 1.
- **Nuovo contro noto**: dove il fascicolo sbagliava (il mobile spostato, le coordinate, il pezzo non segnato, lo schizzo superato), la
  foto giusta che lo smentisce vale il doppio.
- **Tempestività**: dimezza ogni **2 ore** per un bersaglio mobile, ogni **2 giorni** per un fisso, dalla prima ripresa buona al primo
  rapporto (il rapido, se giusto; se no il completo).
- **Politico**: 1 se non vi hanno visti, 0,7 sospettati, 0,4 tracciati, 0 identificati a vista o fotografati. Vale in guerra fredda e
  in crisi; in guerra essere visti non è un fallimento politico, e il fattore è 1.

Sotto, marca per marca: chi l'ha fatta (P il pilota, И l'interprete), il rullo e il fotogramma, il grado, che cosa avete dichiarato,
fin dove si poteva leggere, che cos'era davvero, il giudizio e i punti. Su e giù scorrono le marche.

### 8.7.6 Il rapporto completo: la velina e lo schema

- **La velina** (восковка): il fotogramma marcato sotto la carta trasparente, i segni a matita rossa (un cerchio rilevato, un quadrato
  riconosciuto, un triangolo identificato, una croce nel cerchio per l'esca) e l'intestazione dei manuali: «ВОСКОВКА ДЕШИФРИРОВАНИЯ
  АЭРОСНИМКА 9/56 — КАРТА M-32-69-А — МАСШТАБ 1:15100», cioè la missione e il fotogramma, il foglio della carta sovietica 1:50 000 e
  la scala al centro. Sinistra e destra: gli altri fotogrammi marcati.
- **Lo schema di ricognizione** (разведсхема): la carta muta col bersaglio, le marche del pilota **in blu** (i dati aerei) e ciò che
  diceva il fascicolo **in marrone** (le altre fonti).
- Il rapporto arriva al comando 1–3 ore dopo il film al laboratorio: in una missione singola basta dirlo. Il foto-schema non c'è: lo si
  monta il giorno dopo.

`Invio` consegna e porta al debriefing; `0` torna indietro d'un foglio.

### 8.7.7 Il lavoro del tavolo si conserva

Le marche non sono comandi di volo: il nastro del volo non cambia. Il lavoro del tavolo (il rapporto rapido, le marche, l'interprete, il
grado visibile) si salva in un file accanto al nastro, con lo stesso nome e `.tav` al posto di `.prz`. Per rivederlo: si rigioca il
nastro, che rifà gli stessi fotogrammi, e si rilegge il file (volume 2, §E6). Da riga di comando: `prizrak --istantanea-tavolo
<immagine> <nastro.prz>`.

**L'altra assistenza del tavolo**: **FASCICOLO SENZA ERRORI**, nelle opzioni, scheda GENERALE. Accesa, il fascicolo non ha gli errori
dal seme. Va sul nastro, il debriefing la segna, non tocca il volo né il voto.

**Che cosa manca ancora**: lo **stereo** fra due fotogrammi sovrapposti e l'**altezza dall'ombra** (§8.7.8); le missioni di sola
ricognizione, col valore nel voto; la campagna, dove le vostre foto diventano il materiale dei briefing dopo e un'esca presa per vera
produce un attacco contro un'esca.

### 8.7.8 Che cosa non c'è: lo stereo e l'altezza dall'ombra

Lo stereo vuole due fotogrammi sovrapposti al 60 % e la parallasse d'ogni oggetto; il tavolo ha i fotogrammi come immagini, e i
fotogrammi del ФКП guardano di taglio. L'altezza dall'ombra vuole un'ombra misurabile: nei 16 grigi a queste scale un mezzo fa due o
tre punti, e l'ombra uno. Restano fuori, e lo si scrive: non erano piccoli.

## 8.8 Le missioni di ricognizione (dalla 1.5.0)

*Regola `ricognizione_109`. La prima è «Occhio della Rhön» (capitolo 12, §12.2.9). I numeri sono PROPOSTA DI GIOCO, scritti nel foglio
della missione; le formule nel volume 2, §E5.3.28.*

Una missione d'attacco si giudica sui bersagli distrutti; una di ricognizione **su ciò che portate a casa e su chi vi ha visto**.
L'ordine non elenca bersagli: elenca gli **EEI**, gli elementi d'informazione che il comando vuole, ognuno col suo compito:

| Compito | Che cosa chiede | Da dove viene |
|---|---|---|
| **rilevare** | che il pezzo ci sia, e dove | i fotogrammi (ФКП, Rakurs) e le vostre marche al tavolo |
| **riconoscere** | la classe: radar, rampa, mezzo | come sopra, a un dettaglio più fine |
| **identificare** | il tipo | le foto, oppure **la vostra dichiarazione in volo** sulla pagina FASC (§8.5): «è lui» giusto vale l'identificazione, coi criteri spuntati come qualità |
| **contare** | quanti sono, **esche comprese** | le marche al tavolo: metà del valore viene dal dire quali sono esche |
| **ascoltare** | il radar sentito e messo in un'ellisse | l'ELINT del Rakurs e l'analisi a terra (§8.3): più stretta l'ellisse, meglio |

Ogni EEI ha il peso della sua categoria (nucleari 4, aeroporti 3, difese e comandi 2, riserve e ponti 1). Il **valore** è quello del
tavolo (§8.7.5) portato sugli EEI: copertura × qualità × giustezza × peso × nuovo, poi × tempestività × politico. Un'informazione che
**smentisce il fascicolo** (la batteria non è dove la mette il satellite) vale il doppio.

**Il voto.** La parte del valore pieno (la somma dei pesi) contro le soglie del foglio. In «Occhio della Rhön»: dall'80 % il 5, dal 50 %
il 4 (e la missione è riuscita), dal 25 % il 3, sotto il 2 (parziale); niente, fallita col 2. Poi le regole del gradino, come in ogni
missione (§12.1.7): le prove in mano all'occidente tolgono punti.

**Il fallimento.** Comunque siano le foto, la missione è **fallita**:
- se il **centro di controllo** della difesa NATO vi tiene una traccia più a lungo di quanto il foglio ammette (in «Occhio della Rhön»
  30 s), dalla prima all'ultima battuta che la aggiorna. Il quadro del centro prende il TPS-43E e i radar di scoperta delle batterie (PAR
  e CWAR): passare sopra una batteria vuol dire farsi vedere da lei;
- se in pace vi hanno **identificati a vista o fotografati**;
- se l'aereo è perso.

**Il tavolo conta.** Nelle missioni di ricognizione il rapporto **è** il prodotto: il voto si dà quando consegnate il rapporto (chiudete
il tavolo). Nel gioco in finestra il rientro si apre da solo; se saltate il tavolo, i pezzi che le foto lasciavano vedere e che non avete
marcato valgono −1. L'interprete del reggimento (§8.7.4) marca per voi, coi suoi errori: è un'assistenza dichiarata.

**Il nome automatico è spento.** In ricognizione l'identificazione la dichiarate voi (decisione C8): torretta e HUD dicono solo ciò che la
fisica permette, rilevato o la classe. L'assistenza si accende dalle opzioni, scheda TORRETTA, sezione RICOGNIZIONE, **NOME IN RICOGNIZIONE**, ed è segnata.

**La notte del foglio.** Una ricognizione si vola il giorno scritto nel suo foglio, con la sua Luna: «Occhio della Rhön» il 3 ottobre
1986, Luna nuova. Le missioni d'attacco volano il 17 ottobre, come sempre.

**Che cosa non c'è ancora.** Gli altri tipi di missione del concept (la foto obliqua dal confine, l'ascolto elettronico lungo il confine,
il conteggio di REFORGER, i Pershing dispersi, la ricognizione della rotta, quella meteo, la доразведка, il controllo dei risultati, la
navale) e la variante di ricognizione di «Occhio spento» in guerra fredda e in crisi; il tipo ricognizione nella partita veloce; la
ricognizione NATO sulla nostra base (la simmetria); le foto come riferimento delle missioni dopo (la campagna).
