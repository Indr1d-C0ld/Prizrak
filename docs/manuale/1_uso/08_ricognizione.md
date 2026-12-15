# Capitolo 8 — La ricognizione

*Stato: concept (3/11/2026), quasi tutto ancora da fare. Riferimento: `docs/05_concept_ricognizione.md`; fonti nel
dossier 18.*

*Che cosa c'è nel gioco alla versione 1.1.0:*
- *la torretta coi canali TV, BL e IR, la lista dei bersagli, il nome dato dall'inseguimento di punto, la foto
  d'archivio (FOT) e i punti segnati (SEG, `N`): capitolo 7;*
- *il nastro della pagina REG, che registra solo i segni, e il replay (capitolo 15);*
- *la pagina PROVE del debriefing: che cosa resta in mano agli altri (capitolo 12, §12.5);*
- *dalla 0.89 la presenza con la torretta su un punto, e dalla 0.96 il compito «segui e riferisci» con l'IRST (capitolo 12,
  §12.1.8): non sono fotografie;*
- *dalla 0.96 la pagina FASCICOLO del debriefing, coi giorni dopo il volo (capitolo 12, §12.1.13);*
- *dalla 1.1.0 il **fotoregistratore ФКП** della torretta (`K`, `*` del tastierino, l'automatico, la raffica allo sparo) e la
  pagina **FOTO** del debriefing, col grado di leggibilità di ogni fotogramma e ciò che vi si poteva leggere (§8.2.1).*

*Non ci sono ancora: il contenitore «Rakurs» e la
pagina RIC, l'ELINT, il fascicolo in volo, la dichiarazione d'identificazione, l'autopilota d'attacco, il rapporto
rapido, il tavolo luminoso e il punteggio della ricognizione, le missioni di sola ricognizione (capitolo 12). Alcuni
tasti di questo capitolo oggi fanno altro: `F` è la visiera, `I` gli aiuti, `O` le opzioni, `J` la luce della cabina
(appendice A). Il resto del capitolo descrive il progetto.*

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
contenitore «Rakurs» (qui sotto), il punteggio della ricognizione. La pagina FOTO dice che cosa una foto permetteva di
leggere; non che cosa avete visto voi.

**Il contenitore «Rakurs»** prende il posto delle armi in una baia principale. La baia resta chiusa: i sensori
guardano da tre finestrelle con otturatore, che alzano la vostra firma molto meno delle porte.

| Sensore | Quando | Come | Che cosa dà |
|---|---|---|---|
| **Panoramica** | di giorno, Sole sopra 5° | sorvolo a 150–1200 m, ali livellate | il dettaglio migliore: sotto l'aereo si identificano mezzi e lanciatori; striscia larga 3,5 volte la quota |
| **Obliqua da 1000 mm** | di giorno, aria limpida | in quota (3–15 km), di lato, senza virare | siti grandi fino a 50 km di distanza, senza sorvolarli |
| **IR a righe** | anche di notte | sorvolo a 150–1500 m | il calore: motori accesi, hangar caldi, esche fredde |
| **ELINT** | sempre | ascolto passivo | posizione e tipo dei radar, sempre più precisi man mano che la rotta li guarda da punti diversi |

Una cassetta della panoramica dura circa 4 minuti a 200 m: accendetela solo sopra gli obiettivi. Il tasto
**AUTO** della pagina RIC (`Ctrl+J`) lo fa per voi sui punti del piano di volo.

**Quale sensore.** Di notte la panoramica e l'obliqua non servono: restano l'IR a righe, il termico della torretta e
l'ELINT. Con la foschia l'obliqua è inutile. Attraverso le nubi non passa nulla, salvo l'ascolto elettronico.

## 8.3 La pagina RIC

Sull'MFD destro, quando il contenitore è caricato:
- **stato** di ogni sensore e fotogrammi rimasti;
- **finestrelle** aperte o chiuse (`O`), con l'avviso RCS;
- **V/H**, il rapporto fra velocità e quota: se la barra entra nel tratteggio la foto viene mossa. Per l'obliqua conta
  anche quanto virate;
- **luce**: altezza del Sole e della Luna;
- **prossimo obiettivo** con il modo, la quota e la velocità consigliati.

Sulla carta, dietro di voi, restano le **strisce** di ciò che avete ripreso: piene dove la ripresa è buona,
tratteggiate dove è rovinata. Per l'ELINT vedete un'ellisse attorno a ogni radar, che si stringe man mano.

L'autopilota d'attacco (`Ctrl+A`) tiene rotta, quota e ali livellate sopra l'obiettivo, mentre voi guardate fuori.

## 8.4 Il fascicolo del bersaglio

Nel briefing ogni bersaglio ha un fascicolo: la carta con il punto iniziale e la direzione d'arrivo, il **materiale
di riferimento** (una foto satellitare, una foto aerea, una foto da terra, lo schizzo di un agente), lo schema, le
sagome del bersaglio e delle esche note, e i **criteri d'identificazione**: due o tre cose che devono esserci.

Leggete sempre **fonte, data e qualità** di ogni informazione. Un satellite di undici giorni fa mostra com'era il
sito undici giorni fa: i mezzi mobili possono essersi spostati, una difesa può essere arrivata, un'esca può
aspettarvi. Lo schizzo di un agente è fresco ma può essere sbagliato.

In volo il fascicolo si apre sull'MFD (`F`; `B` è delle baie, capitolo 9). Nella vista sensore a pieno schermo, `Maiusc+F` lo affianca all'immagine
della torretta; il tasto LAMPO alterna le due immagini. Ruotatelo sulla vostra direzione d'arrivo.

## 8.5 Riconoscere il bersaglio

1. **Dal grande al piccolo**: prima il terreno (strade, fiumi, margini dei boschi), poi la disposizione, infine
   l'oggetto. Il terreno cambia poco: fidatevi di quello.
2. **Attenti alla prospettiva**: la foto del fascicolo è vista dall'alto, voi guardate di lato. Da bassa quota un
   piazzale quadrato sembra una striscia sottile.
3. **Cercate ciò che è cambiato**: un oggetto in più o in meno è un'informazione.
4. **Diffidate delle esche**: niente tracce nel fango, ombre strane, fredde al termico, nessun mezzo di servizio,
   nessuna attività. Un sito troppo perfetto è sospetto.
5. **Spuntate i criteri** che avete visto e dichiarate l'identificazione (`I`). Il gioco registra che cosa avete
   visto e quando, ma **non vi dice se avete ragione**: lo saprete al rientro.

In guerra limitata non si colpisce senza tutti i criteri e un fotogramma, oppure l'autorizzazione del comando via
radio, che arriva in ritardo e vi fa emettere.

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

1. Compilate il **rapporto rapido**: che cosa avete visto e dove.
2. La pellicola va in sviluppo (30–60 minuti).
3. Al **tavolo luminoso** scorrete i fotogrammi con la lente (2×, 4×, 8×), alternate due fotogrammi vicini per vedere
   le altezze, confrontate col fascicolo. Su ogni oggetto marcate **rilevato**, **riconosciuto** (che classe) o
   **identificato** (che tipo).

Potete dichiarare qualunque cosa, ma il punteggio confronta le vostre marche con la verità e con ciò che il
fotogramma permetteva davvero di leggere. Un'esca presa per vera costa; una marca azzeccata su un fotogramma che non
la permetteva vale la metà.

**Che cosa vale una ricognizione**: obiettivi coperti, qualità delle immagini, marche giuste, rapidità (un'informazione
su un lanciatore mobile dimezza il suo valore ogni due ore), e il non essere stati visti. Una foto che smentisce il
fascicolo vale il doppio di una che lo conferma.

In campagna le vostre foto diventano il materiale di riferimento dei briefing successivi: un errore vostro diventa un
attacco contro un'esca.

**Assistenza**: l'interprete del reggimento marca al posto vostro, con i suoi errori. È segnata nelle statistiche.
