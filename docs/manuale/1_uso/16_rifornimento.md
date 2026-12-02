# Capitolo 16 — Il rifornimento in volo

*Stato: **nel gioco di giorno**. Dalla 0.90.0 (nodo 90, regola `rifornimento_090`, 02/12/2026): la sonda del Prizrak con la leva, il
tasto e il faro, i serbatoi che si riempiono, la cisterna di Brand nel calendario quando un foglio la chiede, la zona riservata, il volo
accanto alla cisterna. Dalla correzione 0.90.1 «Il cestello e il contatto» (regola `rifornimento_0901`, 02/12/2026): il tubo e il
cestello con la loro fisica, il tamburo, **il contatto**, il travaso a 1600 l/min, il distacco, la spia «СЦЕПКА» e il totalizzatore del
travaso sul pannello, le tre luci del contenitore, la cisterna che vola nell'aria col vento, l'esercizio 16 «Сцепка a secco» (sulla scheda «Scepka a secco»: i caratteri della scheda non hanno il cirillico) e il contatto
«indulgente» fra le opzioni (§16.9–§16.16). **Col nodo 91** (§16.17): l'appuntamento come ordine in volo, la notte, la radio, i guasti
della cisterna, i contatti sbagliati con le loro conseguenze, gli esercizi 17 e 18. Progetto: `docs/11_progetto_rifornimento_in_volo.md`
(decisioni R1–R12 dell'utente del 02/12/2026); dossier 34. Numeri, codice e prove nel volume 2, capitolo E5, §E5.3.16 (la sonda, la
cisterna, la zona; dalla 0.90.1 anche il cestello e il contatto), B2, §B2.3.10 (i serbatoi) e C3 (la firma con la sonda fuori); che cosa è
documentato e che cosa no nel volume 3, capitolo 3.*

## 16.1 Che cos'è, nel gioco

Nel 1986 un pilota tattico sovietico che sapesse rifornirsi in volo era un'eccezione, e stava su un Su-24M (volume 3, capitolo 3). Nel
gioco il rifornimento è quindi **l'addestramento d'un programma speciale**, non una routine: il Prizrak ha una sonda retrattile, e la
cisterna è **un Su-24M col contenitore UPAZ** (УПАЗ) sotto la fusoliera, del 116° reggimento di **Brand**, distaccato al programma. Il
nominativo è **«548»**, inventato. La cisterna è un volo del calendario come gli altri (capitolo 12, §12.1.5): decolla, va nella sua zona,
gira il suo circuito e rientra. Vola **soltanto quando un foglio di missione dichiara un rifornimento** (§16.6).

Il basso profilo, qui, non è la bassa quota: sotto i 2000 m la cisterna non svolge il tubo, e sopra i 2000 m la zona è in vista dei radar
della NATO. È silenzio radio e sembrare traffico qualunque. In compenso, a pochi metri dalla cisterna, il Prizrak sta nella sua eco
(§16.5).

## 16.2 La sonda

**Dov'è.** Sul muso, **a sinistra** dell'asse, in una nicchia davanti al parabrezza chiusa da uno sportello. Lo sportello è incernierato
sul lato interno e si alza in piedi lungo l'asse: dalla cabina lo vedete di taglio. La sonda è una L rigida che ruota fuori dalla nicchia;
tutta fuori, la testa guarda avanti, circa 1,5 m a sinistra del muso e 0,7 m sopra la sua linea, un poco dietro la punta. Dall'occhio
del pilota sta circa **14° a sinistra e 4° sotto**: fuori dal vetro dell'HUD, che non la copre. La forma a L è quella del MiG-31B (che però
è di dopo il 1986); le misure sono STIMA.

**Come si tira fuori.**

| Comando | Dove | Che cosa fa |
|---|---|---|
| **Leva SONDA** | `F8`, console sinistra, pannello POMPE E SEQUENZA, fra P4 e il selettore SEQ. | su: fuori; giù: dentro (capitolo 2, §2.9) |
| `Alt+S` | tastiera (azione `sonda`) | la stessa leva: fuori o dentro. Come `Alt+M` e `Alt+B`, premuto in fretta vince la combinazione; a grilletto tenuto oltre 0,3 s non vale (appendice A) |

- **Fuori in 5 s**: prima lo sportello (1,5 s), poi la sonda. **Dentro in 7 s**: prima la sonda, poi lo sportello. STIMA.
- **L'idraulica.** Con tutti e due gli impianti, i tempi qui sopra; con uno solo, a metà velocità; senza nessuno, o senza corrente, resta
  dov'è.
- **La resistenza.** Tutta fuori, la sonda con lo sportello aperto aggiunge un poco di resistenza (STIMA): si sente appena nella manetta
  (§16.7). Dentro non costa niente.
- **La massa** non cambia: la sonda è già nei 15 300 kg dell'aereo vuoto. Il baricentro con la sonda fuori si sposta di meno d'un
  centimetro, e il gioco lo trascura.

**Dalla cabina** la sonda e il suo sportello si vedono nella vista frontale (`F1`), in basso a sinistra del vetro, fuori dall'HUD. Il resto
del Prizrak dalla cabina non si disegna, come prima. Da fuori (`F5`) si vedono la nicchia, lo sportello e la sonda. **Dalla 0.90.1** la
vista della cabina guarda il mondo dal baricentro dell'aereo, non dall'occhio, e la sonda vi si disegna dov'è davvero rispetto al
baricentro, perché la testa coincida col cestello agganciato: si vede più verso il centro, davanti al vetro dell'HUD (alla 0.90.0 era
posata all'occhio, in basso a sinistra, e stava «più vicina» del mondo attorno). Scelta da riguardare con la taratura a mano.

**I limiti.**

| Quando | Che cosa succede | Nel registro | Sul vetro |
|---|---|---|---|
| leva su | la sonda esce | SONDA: FUORI | SONDA / FUORI |
| leva giù | la sonda rientra | SONDA: DENTRO | SONDA / DENTRO |
| sopra **700 km/h indicati** con lo sportello aperto | un avviso, una volta per ogni superamento | SONDA: TROPPO VELOCI, OLTRE 700 KM/H | SONDA: / TROPPO VELOCI |
| sopra **800 km/h indicati** con lo sportello aperto | lo sportello si deforma e **non si chiude più fino a terra**: la sonda rientra, lo sportello resta aperto, e la firma resta alta | SPORTELLO DELLA SONDA DEFORMATO: NON SI CHIUDE PIÙ | SPORTELLO SONDA / DEFORMATO |
| leva su con la sonda bloccata | non esce | SONDA: NON ESCE, BLOCCATA | SONDA / BLOCCATA |

Le due velocità sono STIMA. **I guasti** arrivano anche sulla striscia dell'Ekran, dopo quelli dei sistemi e dell'avionica: «SPORTELLO
SONDA» (deformato) e «SONDA BLOCCATA» (leva su e sonda ferma dentro). Il blocco è un'usura rara, l'1% delle sortite (STIMA, come quella
dello sportello del cannone): si decide al decollo dal seme della sortita, e solo coi guasti dell'avionica accesi nelle opzioni. Se
capita, la sonda resta dentro per tutta la sortita.

## 16.3 Il prezzo in firma: fuori prima, non dopo

Con lo sportello aperto la firma radar sale **di fronte e da sopra** (fino a 60° dal muso, da 10° sotto l'orizzonte in su); da sotto la
copre il muso, e da dietro non si vede. Sale **già quando lo sportello si apre**, anche con la sonda ancora dentro, come la torretta che
esce. Il conto parte da +0,2 m² frontali (STIMA del dossier 01, [B]):

| Banda | Di fronte, quanto vale in più |
|---|---|
| VHF (0,15 GHz) | ×1,2 |
| banda X (10 GHz) | ×7,3 |

In banda X, dove il Prizrak è più curato, la sonda fuori fa crescere la distanza a cui un radar vi vede di fronte di circa **1,65 volte**
(CALCOLO con l'equazione del radar, non misurato in volo). Gli altri numeri sono nel capitolo 5, §5.2, e nel volume 2, C3.

**La regola pratica.** Il rifornimento si fa **prima** d'entrare dove vi cercano, non dopo: tirate fuori la sonda solo vicino alla
cisterna e rimettetela dentro prima di voltarvi verso il confine. E state sotto i 700 km/h con lo sportello aperto: uno sportello
deformato a 800 vi porta a casa con la firma alta. Accanto alla cisterna la sonda conta poco, perché per un radar lontano siete nella sua
eco (§16.5): conta prima e dopo.

## 16.4 Il faro della sonda

Il pulsante **FARO SONDA** sta sul pannello **LUCI** (`F8`, console sinistra), sotto le manopole, fra NAVIG. e FORMAZ. Un clic lo accende,
un altro lo spegne; il registro dice «FARO DELLA SONDA ACCESO» o «SPENTO». Acceso, con la sonda fuori, una **luce bianca fioca** illumina
la testa della sonda: è solo disegno, per vederla di notte. Per chi vi guarda da terra conta **come le luci di formazione**: poco, ma si
vede. Attenzione: conta da quando è acceso, anche con la sonda dentro. È la sola luce nuova del Prizrak. Il cartellino dice che illumina
anche il cestello: alla 0.90.1 il faro resta un punto di luce sulla testa della sonda, e il rifornimento di notte è del nodo 91 (§16.17).

## 16.5 La cisterna e la zona

**Da dove viene.** Da **Brand**, a sud-est di Berlino, fuori dal teatro: un campo riservato come la Sosna, che i voli di sempre non
conoscono e che nessuno sceglie come campo più vicino. Il Su-24M a Brand è documentato dal 1985 [M]; che ci fossero contenitori ed
equipaggi abilitati nel 1986 non lo è, ed è una PROPOSTA DI GIOCO (volume 3, capitolo 3).

**Il piano**, dall'ora dell'incontro del foglio (§16.6), tutto PROPOSTA DI GIOCO:
1. decolla da Brand quanto basta prima; sale a 6000 m nei primi 40 km e va verso il teatro in trasferta;
2. entra da est, già in quota, e scende alla quota del rifornimento;
3. arriva **all'ora dell'incontro** al capo sud del tratto est del circuito;
4. gira il **circuito nord-sud con le virate a sinistra** per tutta la **finestra di 20 minuti**, e finisce il giro in corso;
5. rientra a Brand.

**Il circuito** sta fra Zeitz, Gera e Altenburg: il tratto est a 12,20° E verso nord, il tratto ovest a 12,05° E verso sud, fra 50,91 e
51,19° N; i tratti dritti sono di 31 km e le virate hanno circa 5,3 km di raggio, a circa 34° d'inclinazione. Il limite del teatro, a
12,45° E, resta a più di 10 km anche in virata: l'avviso del limite della zona non scatta. Dalla Sosna sono circa 100 km verso est-nordest
(CALCOLO del progetto).

**Quota e velocità.** Di serie **4000 m e 550 km/h indicati** (circa 673 km/h veri con l'aria tipo): STIMA, dentro i regimi provati. Il
foglio può chiedere fra 2000 e 7500 m e fra 400 e 600 km/h. Alla 0.90.0 non c'è una quota di notte diversa (la 4500 m è del nodo 91).
Radio: silenzio. Di notte la cisterna ha tutte le luci accese, come ogni volo del calendario: le luci minime vengono col nodo 91.

**La zona riservata.** Il riquadro **50,85–51,25° N, 11,95–12,30° E**, fra **2000 e 6000 m**, da **15 minuti prima** dell'incontro a **15
minuti dopo** la finestra. Nessun altro volo militare ci passa: chi ci entrerebbe in quel tratto sale a 6300 m (o scende a 1700, se volava
più vicino al basso e il terreno lo lascia). Tutti gli altri voli del calendario sono identici con e senza il rifornimento. I civili lì sotto
i 6000 m non passano.

**Vicino alla cisterna.** Entro 40 km la cisterna diventa un volo «attivo» (capitolo 12, §12.1.5) e segue il suo circuito con virate fino a
35°. **Dalla 0.90.1 vola nell'aria che si muove**: tiene la velocità vera del circuito rispetto all'aria, la rotta sul suolo col vento
della sua quota, e segue **la strada del suo circuito, non l'orologio** (il punto del piano più vicino a dove sta): col vento non resta
indietro né va avanti, e vira dove il circuito vira. La turbolenza la sposta poco, un quinto della raffica (STIMA: è pesante). Il resto del
calendario non cambia. Alla 0.90.0 (e coi nastri di prima della 0.90.1) seguiva l'orologio senza vento. Vicino a lei valgono regole sue:
- **niente schianto per finta**: per la cisterna l'urto si calcola sulle forme vere dei due aerei, non sul cilindro di sempre. Ala a un
  metro dall'ala, in formazione stretta, non vi schiantate; toccandola sì;
- **niente «quasi incontro»** («Vicino»), **niente scia sentita** entro 300 m, e la cisterna **non vi riferisce** a nessuno: non vi scansa,
  non vi chiama, non conta per «non essere visto» (capitolo 12, §12.1.10). Per tutti gli altri voli resta tutto com'era.

**Nella sua eco.** 30 m dietro e 8 m sotto la cisterna, un radar NATO lontano vede **un'eco sola**, quella della cisterna (capitolo 6, §6.4;
volume 2, C1, e E5, §E5.3.16). Il Prizrak si separa solo quando si allontana, e qualche volta per un'eco fantasma.

## 16.6 Come si chiede una cisterna: `[rifornimento]` nel foglio

**Dalla 0.90.1 la dichiara l'esercizio 16** «Сцепка a secco» (§16.15); nessun ordine di missione la dichiara ancora. Per volarci
accanto altrove si scrive la sezione a mano nel file d'una missione (capitolo 14, §14.3):

```toml
[rifornimento]
incontro_dopo_s = 1500     # l'incontro, tanti secondi dopo la partenza del foglio (di serie 1500)
kg = 3000                  # quanto cede la cisterna in tutto col travaso (di serie 3000); 0 è «a secco»: si aggancia, il carburante non passa
quota_m = 4000             # facoltativa: fra 2000 e 7500; di serie quella dei dati
velocita_kmh = 550         # facoltativa, indicata: fra 400 e 600
```

Un valore fuori da quei limiti fa rifiutare il foglio, col perché: sotto i 2000 m la cisterna non svolge il tubo. **L'editor conserva la
sezione** e la riscrive com'è stata letta, ma non la mostra e non la cambia. A regola `rifornimento_090` spenta (i nastri di prima della
0.90.0) il foglio vola senza cisterna; a regola `rifornimento_0901` spenta (i nastri di prima della 0.90.1) la cisterna vola senza tubo,
come alla 0.90.0.

## 16.7 Tenerla, senza postbruciatore

La cisterna va piano per il Prizrak, ma non troppo. Misurato col modello di volo (manetta d'equilibrio, SAU in quota, tre minuti):

| Massa, quota, velocità indicata | Manetta, sonda dentro | Manetta, sonda fuori |
|---|---|---|
| 25 t, 4500 m, 520 km/h | 0,265 (spinta 26 kN) | 0,273 |
| 26 t, 4500 m, 520 km/h | 0,274 | 0,282 |
| 25 t, 4000 m, 550 km/h | 0,258 | 0,266 |
| 25 t, 6000 m, 520 km/h | 0,309 | 0,318 |

Un quarto o un terzo di manetta, molto sotto il massimale a secco: **il postbruciatore non serve mai**. La sonda fuori chiede meno d'un
centesimo di manetta in più.

## 16.8 I serbatoi che si riempiono

Il carburante che entra dalla sonda va nei **cinque serbatoi interni** aperti e non isolati, **prima ai più vuoti in proporzione**, in modo
che restino tutti alla stessa frazione della loro capacità; mai oltre (in tutto 9300 kg). In sequenza **AUT** il baricentro resta fermo;
in **MAN**, dove avete già vuotato T0, lo riporta verso il suo posto riempiendo T0 per primo (capitolo 3, §3.6; capitolo 2, §2.4). Un
serbatoio forato e isolato non si riempie; il serbatoio di baia nemmeno: è un carico (capitolo 9, §9.9). PROPOSTA DI GIOCO. Dalla 0.90.1
il carburante sale davvero, col travaso dal cestello (§16.14); alla 0.90.0 la parte del Prizrak era pronta e provata da sola (volume 2,
B2, §B2.3.10).

## 16.9 Il tubo e il cestello

*Dalla 0.90.1, regola `rifornimento_0901`.* Quando l'operatore della cisterna lo svolge (§16.12), dalla **finestra di coda del
contenitore** esce il tubo, col cestello in fondo. Sono due oggetti del mondo con la loro fisica: il gioco sa in ogni passo quanto tubo è
fuori, dove sta la bocca del cestello e con che velocità, e se è sulla vostra sonda.

| Che cosa | Quanto | Natura |
|---|---|---|
| Tubo svolto | 28 m | [M] |
| Svolgerlo, o riavvolgerlo | 20 s (1,4 m/s) | STIMA |
| Cestello: un tronco di cono a traliccio | bocca di 0,6 m; 40 kg | la bocca STIMA (il diametro non è noto); la massa [M] |
| Dove pende la bocca | a tubo svolto dalla finestra, **sotto la linea del volo** di un angolo che cala con la velocità indicata: 19° a 170 nodi, 10° a 250 nodi e oltre | [A], numeri della NASA su un contenitore americano: ordine di grandezza, STIMA |
| A 550 km/h (297 nodi) | 10°: la bocca circa **27,6 m dietro e 4,9 m sotto la finestra** | misurato nella prova |

**Il cestello si muove.** Oscilla attorno a quel punto d'equilibrio, con un periodo di **3 s** e uno smorzamento forte (STIMA: «qualche
secondo»; l'UPAZ fu disegnato per tenere fermo il cestello [M]). Lo spingono:
- **la turbolenza** del giorno (la stessa del vostro aereo, col seme suo);
- **la vostra onda di prua**: entro **4 m** dalla punta del muso il cestello è spinto via e un po' in su, fino a **0,5 m** (STIMA, da
  tarare volando). Per questo ci si avvicina **da dietro, sull'asse del cestello**: chi arriva di lato lo scaccia;
- **una lieve corrente verso il basso** dietro il contenitore, 0,5 m/s (STIMA: il dossier non ha numeri).

Quanto si muove: a 4000 m, in due minuti, la bocca si sposta in media di **5 cm di lato e 4 in quota con 3 m/s di vento a terra**, 8 e
6 cm con 5 m/s, 15 e 13 cm con 10 m/s, 23 e 19 cm con 15 m/s (al più 12, 19, 39 e 58 cm). Misurato nella prova. Con lo stesso vento,
**il Prizrak dietro la cisterna balla di più** del cestello: in quota ±1–2,7 m a 5 m/s. Il cestello, quindi, si segue poco: è il vostro
aereo che va tenuto fermo.

**Come si vede.** Il tubo pende con la sua freccia (4,5 m libero [M, una fonte], 1 m teso sulla sonda, STIMA); il cestello ha otto facce a
strisce alterne. Dalla cabina, al contatto, la bocca sta a circa 7–8 m dall'occhio, **in basso a sinistra, fuori dal vetro dell'HUD**: la
sonda è a sinistra del muso (§16.2).

## 16.10 Le luci del contenitore

Tre luci attorno alla finestra di coda: **rossa sopra, gialla a sinistra, verde a destra** (guardando da dietro; la posizione è una
scelta del gioco). Ne è accesa una alla volta.

| Luce | Quando | Che cosa vuol dire | Natura |
|---|---|---|---|
| spente | tubo dentro, o mentre esce | — | |
| **verde lampeggiante** (un secondo) | tubo tutto fuori, cestello pronto, nessun aggancio | pronto: potete agganciare | PROPOSTA DI GIOCO |
| **verde** fissa | agganciati, e il tubo fra **16 e 26 m** (2 m dai due capi della corsa, STIMA) | la distanza è buona: tenetela | sostenuto [M, una fonte]: «la distanza si tiene dentro le verdi» |
| **gialla** fissa | agganciati, ma troppo avanti o troppo indietro nella corsa; e, dopo un distacco, finché il tamburo ridà il tubo | non è sicuro | sostenuto [M, una fonte]: «nel giallo non è sicuro» |
| **rossa** fissa | prima della virata (25 s prima) e mentre il tubo rientra; a fine attività (tre tentativi falliti, travaso finito) | non agganciate, o staccatevi | PROPOSTA DI GIOCO (R4-A): analogia occidentale, non provata |

Il significato del rosso non lo dice nessuna fonte letta (volume 3, capitolo 3). A fine attività la rossa resta accesa finché dura la
finestra della cisterna.

## 16.11 La spia «СЦЕПКА» e il totalizzatore

Sul pannello del carburante (gruppo CARBURANTE del pannello MOTORI E CARBURANTE: vista frontale col pannello, o `F7`, capitolo 2,
§2.4):
- la **spia gialla «СЦЕПКА»** («aggancio»), sotto la spia BARIC.: accesa finché il cestello è sulla sonda. Il cartello che s'accende sui
  due aerei al contatto è documentato (dossier 34 §4.1);
- sotto il display TOT, in piccolo, **«TRAVASO +n KG»**: i chili passati dalla sonda in questa sortita. Compare solo quando qualcosa è
  passato (in un aggancio «a secco» non si vede). PROPOSTA DI GIOCO: sul Su-24M non è documentato.

Coi nastri di prima della 0.90.1 nessuno dei due si disegna. **Niente sull'HUD** (decisione R3-A): nessun simbolo di guida al
rifornimento; il vetro mostra solo le righe corte degli avvisi (§16.13).

## 16.12 L'operatore della cisterna

L'operatore è una macchina semplice, tutta PROPOSTA DI GIOCO:
- **svolge il tubo** quando il Prizrak è a **meno di 2000 m**, la cisterna è nella sua finestra, sopra i **2000 m** (R2), e ha davanti
  almeno **40 s** di tratto dritto. In virata il tubo è dentro (STIMA: il dossier non dice se si virasse agganciati);
- **25 s prima della virata** accende la rossa e riavvolge; **10 s prima**, se siete ancora agganciati, interrompe lui;
- dopo **tre tentativi falliti di fila** riavvolge e chiude: rossa fissa, per oggi è finita. Un aggancio rimette il conto a zero;
- **a travaso finito** chiude anche lui (§16.14).

Un tratto dritto del circuito dura poco meno di tre minuti, la virata un minuto e mezzo; la finestra è di 20 minuti.

## 16.13 Il contatto

C'è un **tentativo** quando la testa della sonda passa la bocca del cestello andando avanti, a meno di **1,5 m** dal suo asse (STIMA: più
lontano è un passaggio, non un tentativo). Dopo un tentativo, buono o no, bisogna **tornare indietro di 2 m** prima del prossimo. La testa
della sonda sta 11,85 m davanti al baricentro, 1,5 m a sinistra e 0,5 m sopra.

Conta la **chiusura**: la vostra velocità rispetto al cestello, lungo il suo asse.

| Chiusura | Esito | Natura |
|---|---|---|
| la testa fuori dal raggio di presa (0,3 m dal centro della bocca) | niente aggancio, «fuori dalla bocca» | STIMA |
| di traverso oltre 1 m/s | niente aggancio, «di traverso» | [M] analogia occidentale |
| sotto **0,7 m/s** | aggancio incompleto: «chiusura troppo lenta», si ritenta | [M] analogia occidentale |
| **0,7–2,5 m/s** | **aggancio**: «СЦЕПКА» | 1,5 m/s nominale [M, una fonte]; la forbice STIMA |
| 2,5–4 m/s | una volta su quattro il tubo frusta: niente aggancio, «il tubo ha frustato»; le altre tre, aggancio | STIMA |
| oltre **4 m/s** | niente aggancio, «chiusura troppo forte» | [M] analogia occidentale |

Le righe si guardano in quest'ordine: prima la presa, poi il traverso, poi la chiusura. **Alla 0.90.1 ogni contatto sbagliato è solo
«niente aggancio»**, e conta come tentativo fallito: le conseguenze vere (il cestello strappato che resta sulla sonda, la punta spezzata,
il cherosene sul parabrezza o nella presa d'aria) vengono col nodo 91. La frusta non è un dado qualunque: viene dal seme della sortita,
dal numero del tentativo e da un contatore, e con gli stessi comandi dà gli stessi esiti (anche nel replay).

**Gli avvisi** (sul vetro due righe corte, nel registro la frase intera):

| Nel registro | Sul vetro |
|---|---|
| СЦЕПКА: AGGANCIATI, CHIUSURA 1,6 M/S | СЦЕПКА |
| DISTACCO, ARRETRANDO A 3,6 M/S | DISTACCO |
| CESTELLO: NIENTE AGGANCIO, fuori dalla bocca (o chiusura troppo lenta, o di traverso) | NIENTE AGGANCIO |
| CESTELLO: NIENTE AGGANCIO, chiusura troppo forte (o il tubo ha frustato) | SONDA: / TROPPO VELOCI |
| CESTELLO: INTERROTTO, TROPPO VELOCI IN AVANTI (o TUBO TUTTO DENTRO, o LA CISTERNA VIRA) | CESTELLO: / INTERROTTO |
| CISTERNA: TRE TENTATIVI FALLITI, PER OGGI È FINITA | CISTERNA: / HA CHIUSO |
| TRAVASO FINITO: PASSATI 3000 KG | TRAVASO FINITO |
| CESTELLO: SONDA RIENTRATA | (nessuna riga corta sua) |

I numeri sono esempi. «SONDA: TROPPO VELOCI» c'era già dalla 0.90.0 per i 700 km/h con la sonda fuori (§16.2): ora vale anche per una
chiusura troppo forte.

**Agganciati.** Il **tamburo** tiene il tubo teso e vi segue avanti e indietro lungo **14 m** di corsa, fino a **±2,5 m/s** [M, una fonte].
All'aggancio il tubo è quasi tutto fuori e la luce è **gialla**: avanzate piano finché diventa **verde** (tubo fra 16 e 26 m) e restate lì.
Il contenitore **interrompe**, e il cestello si sfila dalla sonda, se:
- andate avanti oltre **3 m/s** rispetto al tubo: «TROPPO VELOCI IN AVANTI»;
- spingete il tubo **tutto dentro** (14 m): «TUBO TUTTO DENTRO»;
- la cisterna sta per virare (10 s prima) o finisce la finestra: «LA CISTERNA VIRA»;
- rimettete dentro la sonda: «SONDA RIENTRATA».

Un'interruzione non conta come tentativo fallito.

## 16.14 Il travaso e il distacco

**Il travaso** parte **da solo** all'aggancio, se la cisterna ha qualcosa da dare: **1600 l/min** [M], cioè circa **21,3 kg/s**
(1280 kg al minuto) col cherosene TS-1 a 0,8 kg/l (STIMA). Negli ultimi **500 kg** che i vostri serbatoi possono prendere la portata cala,
fino a un quinto (STIMA: la curva vera non si conosce). Il carburante va nei serbatoi come nel §16.8. **Finisce** quando la cisterna ha
dato quanto dice il foglio (`kg`, §16.6) o quando i serbatoi sono pieni: «TRAVASO FINITO», la rossa fissa, e la cisterna ha chiuso per
oggi. Staccatevi. Con `kg = 0` il rifornimento è **«a secco»**: si aggancia, ma il carburante non passa (l'esercizio 16). Provato: 3000 kg
passati dopo un aggancio; partendo con 7500 kg ne entrano meno, fino ai 9300 del tetto.

**Il distacco.** Si **arretra netto**, oltre **3 m/s**, o fino a tubo tutto fuori (28 m più un metro di tensione, STIMA): il cestello si
sfila, e il tamburo ridà il tubo (intanto la luce è gialla, poi torna il verde lampeggiante). Poi **giù e di lato**, via dalla cisterna. Il
battito d'ali di saluto (i gesti, capitolo 12, §12.1.1) si può fare, ma nessuno lo misura.

## 16.15 Come si fa

1. **Il ritrovo.** All'ora dell'incontro la cisterna è al capo sud del tratto est del circuito (§16.5). Di giorno la trovate a vista.
2. **L'attesa**, scalati a destra: 100 m dietro, 100 di lato, 50 sotto. Quando siete vicini e il tratto dritto basta, la cisterna svolge
   il tubo: 20 s, poi **il verde lampeggia**.
3. **In fila**: 100 m dietro e 50 sotto, sull'asse. **Sonda fuori** (`Alt+S` o la leva SONDA, 5 s).
4. **Salite lungo il tubo** e fermatevi qualche metro dietro il cestello, sul suo asse. La sonda è a sinistra del muso: il cestello lo vedete
   in basso a sinistra del vetro, fuori dall'HUD.
5. **Chiudete a 1,5 m/s**, puntando la bocca. Negli ultimi metri l'onda di prua lo sposta via e in su: non inseguitelo di lato, venite da
   dietro.
6. **Agganciati**: «СЦЕПКА» sul pannello, la luce gialla. Avanzate piano fino alla **verde** e tenetela; il tamburo vi segue fino a
   2,5 m/s.
7. **Per staccarvi arretrate netto**, oltre 3 m/s; poi giù e di lato.

Se la **rossa** si accende, non agganciate o staccatevi: la cisterna sta per virare. Tre tentativi falliti di fila e la cisterna chiude.
**Il postbruciatore non serve** (§16.7): la chiusura si fa con un filo di manetta.

### L'esercizio 16, «Сцепка a secco»

Il primo gradino reale (capitolo 13, §13.4): **1ª classe**, il 17 ottobre 1986, partenza alle 10:30 dalla pista della Sosna, sereno,
vento 3 m/s. La cisterna 548 è all'incontro **12 minuti dopo la partenza** (alle 10:42), a 4000 m e 550 km/h indicati, **a secco**
(`kg = 0`). Il punto «INCONTRO» (50,91° N 12,20° E) sta nella rotta; la zona dell'esercizio è di 75 km attorno a 51,00° N 11,57° E.
Undici fasi:

| № | Fase | Si chiude quando | Misure, e soglie del 5, 4 e 3 (PROPOSTA DI GIOCO) |
|---|---|---|---|
| 1 | Decollo | si è a 30 m sul suolo | asse: 5, 10, 20 m |
| 2 | Ritrovo e attesa | 20 s di seguito in attesa, scalati a destra | — |
| 3 | In fila | 15 s di seguito in fila | — |
| 4 | Primo aggancio | un aggancio | chiusura 1,5 m/s (0,3, 0,6, 1,0); tentativi 1 (0,5, 1,5, 2,5: uno vale 5, due 4, tre 3) |
| 5 | Primo distacco | staccati, la testa della sonda ad almeno 20 m dal cestello | fuori dal verde (3, 6, 12 s); arretramento 3,5 m/s (1, 2, 3) |
| 6–9 | Secondo e terzo aggancio e distacco | come 4 e 5 | come 4 e 5 |
| 10 | Finale (rientro alla Sosna) | contatto | contatto: 1,5, 2,5, 3,5 m/s |
| 11 | Corsa | fermi | asse: 5, 10, 20 m |

In volo la striscia dice anche «IN ATTESA n S (20 S)» o «IN FILA n S (15 S)»: i secondi di seguito nella posizione giusta, e quanti ne
servono. Il debriefing ha per ogni aggancio la chiusura e i tentativi, per ogni distacco i secondi fuori dal verde e l'arretramento; il
registro ha ogni tentativo col suo esito. **Non si misurano** in es16 le emissioni (radio, radar, radioaltimetro), la distanza prima di
virare dopo il distacco e la riserva all'atterraggio (questa col nodo 91, dove si parte con poco carburante). Le posizioni d'attesa e di
fila vengono dal film del 1989 sul Tu-95MS [M, una fonte]: per un tattico dietro un Su-24M non sono note (volume 3, capitolo 3).

## 16.16 L'aiuto: il contatto «indulgente»

Nella pagina delle opzioni (capitolo 2, §2.10), scheda **VOLO**, sotto i guasti all'avionica, la voce **CONTATTO COL CESTELLO**:
**VERO** (di serie) o **INDULGENTE**. Indulgente, il raggio di presa è **doppio** (0,6 m invece di 0,3) e la forbice di chiusura è
**0,4–3,5 m/s** invece di 0,7–2,5; il traverso (oltre 1 m/s niente aggancio) resta. È una PROPOSTA DI GIOCO (decisione R6-A). Vale dal
prossimo decollo, **va sul nastro** come le altre regole scelte, e il debriefing scrive che il volo non è standard: «CONTATTO COL
CESTELLO INDULGENTE». Non ha un tasto.

## 16.17 Che cosa non c'è ancora

- **Col nodo 91**: l'appuntamento come ordine in volo del comando; la notte, con le luci minime della cisterna e la quota di 4500 m; la
  radio e le sue frasi; i guasti della cisterna; i contatti sbagliati con le loro conseguenze (il cestello strappato, la punta spezzata, il
  cherosene); gli esercizi 17 e 18; la variante di guerra.
- **Non misurati**: le emissioni durante il rifornimento, la distanza prima di virare dopo il distacco, il saluto.
- **Mai, per scelta** (decisioni R1–R3): nessun Il-78 sopra la RDT nel 1986, nessun rifornimento sotto i 2000 m, nessuna simbologia di
  rifornimento sull'HUD.
