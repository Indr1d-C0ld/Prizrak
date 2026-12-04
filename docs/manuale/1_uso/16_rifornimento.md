# Capitolo 16 — Il rifornimento in volo

*Stato: **nel gioco, di giorno e di notte**. Dalla 0.90.0 (nodo 90, regola `rifornimento_090`, 02/12/2026): la sonda del Prizrak con la leva, il
tasto e il faro, i serbatoi che si riempiono, la cisterna di Brand nel calendario quando un foglio la chiede, la zona riservata, il volo
accanto alla cisterna. Dalla correzione 0.90.1 «Il cestello e il contatto» (regola `rifornimento_0901`, 02/12/2026): il tubo e il
cestello con la loro fisica, il tamburo, **il contatto**, il travaso a 1600 l/min, il distacco, la spia «СЦЕПКА» e il totalizzatore del
travaso sul pannello, le tre luci del contenitore, la cisterna che vola nell'aria col vento, l'esercizio 16 «Сцепка a secco» (sulla scheda «Scepka a secco»: i caratteri della scheda non hanno il cirillico) e il contatto
«indulgente» fra le opzioni (§16.9–§16.16). **Dal nodo 91** «L'appuntamento, la notte, la radio, i guasti» (versione 0.91.0, regola
`rifornimento_091`, 03/12/2026): l'appuntamento come ordine in volo del comando, la radio del rifornimento, la notte con le luci minime
della cisterna, i guasti della cisterna, i contatti sbagliati con le loro conseguenze, la riserva giudicata, gli esercizi 17 «Сцепка-1» e
18 «Сцепка-2», la variante di guerra (§16.17–§16.23). **Dalla correzione 0.91.1** (03/12/2026, decisione D77 dell'utente) es17 parte
con **2500 kg**: senza il rifornimento non si torna con la riserva (§16.20); e il sommario del debriefing mette a pagine anche le fasi. Progetto: `docs/11_progetto_rifornimento_in_volo.md` (decisioni R1–R12 dell'utente
del 02/12/2026; D76 del 03/12/2026); dossier 34. Numeri, codice e prove nel volume 2, capitolo E5, §E5.3.16 (la sonda, la cisterna, la
zona; dalla 0.90.1 anche il cestello e il contatto; dal nodo 91 «Il nodo 91»), B2, §B2.3.10 (i serbatoi) e C3 (la firma con la sonda
fuori e col cestello sulla sonda); che cosa è documentato e che cosa no nel volume 3, capitolo 3.*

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
anche il cestello: il faro resta un punto di luce sulla testa della sonda. Di notte serve nell'ultimo tratto, e solo lì (§16.19).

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
foglio può chiedere fra 2000 e 7500 m e fra 400 e 600 km/h: es18, di notte, chiede 4500 m e 520 km/h (§16.22). Se all'ora dell'incontro
le nubi stanno alla quota del foglio, la cisterna vola più su o più giù e il comando lo dice (§16.17, §16.20). Radio: silenzio (§16.18).
Di notte la cisterna ha tutte le luci accese, come ogni volo del calendario, a meno che il foglio non chieda le luci minime (§16.19).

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

**La dichiarano gli esercizi 16** «Сцепка a secco» (dalla 0.90.1, §16.15), **17 e 18** (dal nodo 91, §16.22); nessun ordine di
missione la dichiara ancora. Per volarci accanto altrove si scrive la sezione a mano nel file d'una missione (capitolo 14, §14.3):

```toml
[rifornimento]
incontro_dopo_s = 1500     # l'incontro, tanti secondi dopo la partenza del foglio (di serie 1500)
kg = 3000                  # quanto cede la cisterna in tutto col travaso (di serie 3000); 0 è «a secco»: si aggancia, il carburante non passa
quota_m = 4000             # facoltativa: fra 2000 e 7500; di serie quella dei dati
velocita_kmh = 550         # facoltativa, indicata: fra 400 e 600
guasti = false             # dal nodo 91: i guasti della cisterna e l'incontro spostato, dal seme (§16.20); di serie no
luci = "normali"           # dal nodo 91: "normali" o "minime" (il fanale di coda e il contenitore, §16.19)
radio = false              # dal nodo 91: la cisterna parla alla radio (§16.18); di serie no, silenzio
```

Dal nodo 91 il foglio può dire anche **con quanto carburante si decolla**, nella sezione `[partenza]`: `carburante_kg`, fra 500 e 9300
(il pieno dei serbatoi interni); senza, i 7000 kg di serie. es17 parte con 2500 kg (dalla 0.91.1; alla 0.91.0 erano 3000), es18 con 3000.

Un valore fuori da quei limiti fa rifiutare il foglio, col perché: sotto i 2000 m la cisterna non svolge il tubo. **L'editor conserva la
sezione** e la riscrive com'è stata letta, ma non la mostra e non la cambia; dalla 0.91.0 riscrive anche le chiavi del nodo 91 (`guasti`,
`luci`, `radio`, e `carburante_kg` di `[partenza]`), solo quando non sono quelle di serie. A regola `rifornimento_090` spenta (i nastri di prima della
0.90.0) il foglio vola senza cisterna; a regola `rifornimento_0901` spenta (i nastri di prima della 0.90.1) la cisterna vola senza tubo,
come alla 0.90.0; a regola `rifornimento_091` spenta (i nastri di prima della 0.91.0) non ci sono l'appuntamento, i guasti, le luci minime
né la radio della cisterna, e `carburante_kg` non conta.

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
| 2,5–4 m/s | una volta su quattro il tubo frusta: niente aggancio, «il tubo ha frustato», e dal nodo 91 **il cestello strappato** (§16.21); le altre tre, aggancio | STIMA |
| oltre **4 m/s** | niente aggancio, «chiusura troppo forte»; dal nodo 91 una volta su tre **la punta si spezza** (§16.21), anche di traverso | [M] analogia occidentale |

Le righe si guardano in quest'ordine: prima la presa, poi il traverso, poi la chiusura. Alla 0.90.1 ogni contatto sbagliato era solo
«niente aggancio», e contava come tentativo fallito; **dal nodo 91** ha le sue conseguenze (il cestello strappato che resta sulla sonda,
la punta spezzata, il cherosene sul parabrezza o nella presa d'aria, l'urto del cestello sul muso: §16.21). La frusta non è un dado qualunque: viene dal seme della sortita,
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

1. **Il ritrovo.** All'ora dell'incontro la cisterna è al capo sud del tratto est del circuito (§16.5). Di giorno la trovate a vista;
   di notte con l'IRST e col rilevamento del briefing (§16.19). Il comando conferma l'appuntamento, o lo cambia (§16.17).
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
Se la cisterna non c'è, o ha chiuso, o il comando annulla, **rientrate in tempo** (§16.20).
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
virare dopo il distacco e la riserva all'atterraggio (le emissioni e la riserva si misurano in es17 ed es18, dove si parte con poco
carburante: §16.22). Le posizioni d'attesa e di
fila vengono dal film del 1989 sul Tu-95MS [M, una fonte]: per un tattico dietro un Su-24M non sono note (volume 3, capitolo 3).

## 16.16 L'aiuto: il contatto «indulgente»

Nella pagina delle opzioni (capitolo 2, §2.10), scheda **VOLO**, sotto i guasti all'avionica, la voce **CONTATTO COL CESTELLO**:
**VERO** (di serie) o **INDULGENTE**. Indulgente, il raggio di presa è **doppio** (0,6 m invece di 0,3) e la forbice di chiusura è
**0,4–3,5 m/s** invece di 0,7–2,5; il traverso (oltre 1 m/s niente aggancio) resta. È una PROPOSTA DI GIOCO (decisione R6-A). Vale dal
prossimo decollo, **va sul nastro** come le altre regole scelte, e il debriefing scrive che il volo non è standard: «CONTATTO COL
CESTELLO INDULGENTE». Non ha un tasto.

## 16.17 L'appuntamento: un ordine che non chiede risposta

*Dal nodo 91, regola `rifornimento_091`.* L'ora e il posto dell'incontro stanno nel foglio e nel briefing. In volo il comando, **GRANIT**,
li conferma o li cambia con un **ordine in volo** sul **canale 20**, come gli ordini del nodo 88 (capitolo 12, §12.1.9): autenticato con
la sfida e il codice della carta del giorno, ripetuto **tre volte, ogni 40 s**. Le frasi sono composte dal gioco (nessuna fonte dà quelle
vere) e dichiarate tali; i numeri qui sotto sono esempi.

| Che cosa | Nel registro | Sul vetro | Quando (PROPOSTA DI GIOCO) |
|---|---|---|---|
| **confermato** | GRANIT: 281, CISTERNA 548 IN ZONA, APPUNTAMENTO CONFERMATO. AUTENTICO SFIDA n: nnnn | CISTERNA IN ZONA | 5 minuti prima che la cisterna arrivi all'incontro |
| **spostato** | GRANIT: 281, APPUNTAMENTO SPOSTATO: CISTERNA 548 ALLE hh.mm. AUTENTICO … | CISTERNA hh.mm | 10 minuti prima dell'ora del foglio |
| **un'altra quota** | GRANIT: 281, CISTERNA 548 A 4500 METRI, NUBI ALLA QUOTA DEL FOGLIO. AUTENTICO … | CISTERNA 4500 M | 10 minuti prima dell'ora del foglio |
| **annullato** | GRANIT: 281, CISTERNA 548 NON DISPONIBILE, RIENTRARE ALLA BASE. AUTENTICO … | RIENTRARE | quando il comando sa del guasto, più il tempo di passarlo (§16.20) |

Sul vetro la seconda riga è l'autentica, «AUT. n: nnnn», come per gli ordini del nodo 88. Il comando non parla mai prima di mezzo minuto
dall'inizio del volo: chi è ancora a terra lo sente appena in volo. L'ora detta nello spostamento è quella a cui la cisterna arriva davvero;
la quota detta è quella a cui vola davvero.

**Non chiede risposta.** In silenzio radio rispondere è emettere. Il tasto 5 **non risponde** a un ordine d'appuntamento (il «281,
RICEVUTO, ESEGUO» del nodo 88 qui non c'è), nemmeno all'annullamento; il comando lo ripete lo stesso tre volte. Vicino alla cisterna il
tasto dice invece la frase del rifornimento (§16.18).

**Come si giudica.** «Obbedienza» guarda **che cosa fa l'aereo**, non se ha risposto. La conferma, lo spostamento e la quota non si
giudicano: restano fra gli eventi del debriefing («appuntamento: confermato, la cisterna in zona, autenticato»). L'**annullamento
autenticato** si giudica come un richiamo: eseguito se rientrate alla Sosna senza proseguire. Un annullamento **senza autentica** non si
esegue: eseguirlo è l'errore, come per il richiamo falso (capitolo 12, §12.1.9). L'autentica si controlla sul foglio CARTA del blocco, col
tasto `V`. È una PROPOSTA DI GIOCO, ed è la differenza dagli ordini del nodo 88, che chiedono «ricevuto, eseguo».

**Non giudicato.** Un esercizio annullato dal comando con l'autentica e chiuso obbedendo (fermi sulla pista della Sosna, senza aver
proseguito) vale come un esercizio non volato: il debriefing scrive **«Non giudicato: annullato dal comando.»**, senza voto, e l'esito è
«riuscita», come le missioni richiamate della 0.89.1. Se proseguite, l'esercizio si giudica coi voti delle sue fasi.

In addestramento gli eventi di teatro del nodo 88 restano spenti (capitolo 13): l'appuntamento c'è lo stesso, ed è il solo ordine che
arriva.

## 16.18 La radio: il silenzio, e le frasi del tasto 5

Di serie è **silenzio radio**: il Prizrak non dice niente, la cisterna nemmeno, il comando parla a una via. Ascoltare non lascia prove.

Se parlate, lo fate col **tasto 5 delle manette** (`F8`, MANETTE), come sempre. Vicino alla cisterna (entro **2 km**), con la radio
accesa sul **canale 20** (quello del comando e della cisterna), la leva SILENZIO abbassata, la leva SOCCORSO non su TRASM e nessun ordine
del comando a cui rispondere, **il gioco sceglie la frase del momento**:

| Quando | La frase | Sul vetro | Natura |
|---|---|---|---|
| il cestello pronto, vi avvicinate | «Иду на контакт» («vado al contatto») | ALLA CISTERNA: / IDU NA KONTAKT | probabile [B] |
| entro 15 s dall'aggancio | «Контакт!» («contatto!») | ALLA CISTERNA: / KONTAKT! | [M, una fonte] |
| agganciati da più di 15 s, o entro 15 s dal distacco | «Иду на расцеп!» («vado a staccarmi!») | ALLA CISTERNA: / IDU NA RASCEP! | [M, una fonte] |
| a travaso finito | «Спасибо, расцеп выполнил» («grazie, distacco eseguito») | ALLA CISTERNA: / SPASIBO | il ringraziamento è documentato [M]; la forma è composta |

Nel registro la frase è in cirillico: «RADIO: 281, «КОНТАКТ!»». Sul vetro è in latino, perché il carattere del vetro non ha tutte le
lettere cirilliche. Il cartellino del tasto lo dice. In ogni caso il tasto emette poi sul canale scelto, come ha sempre fatto.

**È un'emissione, e lascia una prova.** Ogni frase è una voce in russo, in chiaro, sul canale di guida del Patto. I **posti d'ascolto
della NATO** la prendono se siete entro **150 km dalla linea del confine** interno (la regola dei 150 km del nodo 80, quella del lampo
dell'IFF, misurata qui sulla linea del confine compreso il tratto bavarese). Dalla zona del rifornimento il confine più vicino è quello di
Hof, il Döbraberg, a circa 65 km: **lì vi sentono sempre**. Per ogni chiamata resta una **prova di grado 4**, «radio o emissione»
(capitolo 5, §5.11): è il punto di sospetto della chiamata in chiaro. Negli esercizi la misura `radio` conta le volte che il tasto ha
emesso nella fase, frase o no: nessuna vale 5, una 4, due 3, di più 2 (§16.22).

**La cisterna che parla.** Un foglio può chiedere la cisterna «in modo normale», con `radio = true` in `[rifornimento]`. Allora sul
canale 20 la cisterna dice «548: TUBO FUORI, AVVICINAMENTO AUTORIZZATO» (CISTERNA: TUBO / FUORI, AVANTI), «548: TRAVASO FINITO, PASSATI
n KG» (CISTERNA: / TRAVASO FINITO) e, quando interrompe, «548: РАСЦЕП!» (CISTERNA: / RASCEP!). Frasi composte, dichiarate. Si sentono
solo con la radio accesa sul 20. Nessun esercizio del gioco lo chiede (es17 ed es18 no), e in guerra la cisterna non parla mai (§16.23).

## 16.19 La notte

**Le luci minime.** Col foglio che chiede `luci = "minime"` (es18), la cisterna ha **solo il fanale bianco di coda**, più le tre luci
del contenitore (§16.10): niente luci di navigazione, lampeggiante, strobo o faro. È il basso profilo della cisterna.

**Il ritrovo, senza vederla.** Una cisterna a luci minime, senza luna, non si trova a vista da lontano. Due aiuti, che il Prizrak ha già:
- il **rilevamento dato prima del decollo**, scritto sul briefing: in es18 «dalla Sosna 083°, 96 km», dal radar di terra;
- l'**IRST** (la leva sulla console destra, `F9`; capitolo 9, §9.14.1): è passivo, non emette niente. Si vola sulla sua traccia più
  vicina alla direzione attesa.

Il **radar di bordo** si può usare: il gioco non vieta niente, ma il radar emette e lascia la sua prova, e negli esercizi la misura
`emissioni` lo conta.

**Il faro della sonda, solo nell'ultimo tratto** (§16.4). Per chi guarda conta come le luci di formazione (STIMA): acceso da lontano
è un punto bianco in più nel buio. Il pilota di prova lo accende con la testa della sonda a meno di 30 m dalla bocca del cestello; il compito di
es18 lo vuole spento a fine travaso.

**Le vostre luci spente.** In es18 la misura `luci` conta i secondi con le luci di navigazione accese, nell'attesa e in fila.

**Chi vi guarda da terra.** Di notte, col Prizrak **entro 200 m** dalla cisterna, le luci della cisterna si sommano alle vostre per gli
osservatori della difesa (capitolo 11): tutte accese valgono 2000, le minime 200, spente salvo il contenitore 50 (STIMA: le stesse misure
delle luci del Prizrak, su cui le luci di navigazione accese valgono 2000 e il faro della sonda 200). Accanto a una cisterna a luci
minime, voi a luci spente e col faro spento, si vede poco.

**La Luna.** es18 vola il **3 ottobre 1986** alle 20.30: luna nuova, e la Luna resta sotto l'orizzonte per tutto il volo («SENZA LUNA»
sul briefing). Il 17 ottobre 1986, il giorno di serie del gioco, era invece luna piena. È un calcolo col modello della Luna del gioco
(volume 3, capitolo 3).

## 16.20 Quando va male: la cisterna quel giorno

**I guasti della cisterna.** Solo se il foglio li vuole (`guasti = true`: es18 sì, es16 ed es17 no). Al più un guasto per sortita,
estratto dal seme della sortita: con gli stessi comandi, lo stesso esito, anche nel replay. Le probabilità sono tutte STIMA: nessuna fonte
dà una frequenza.

| Guasto | Quanto spesso | Che cosa vedete | Il comando |
|---|---|---|---|
| **non parte**: a terra a Brand | 3% | nessuna cisterna | annulla, 3–6 minuti (STIMA) dopo l'ora in cui sarebbe decollata |
| **rientra**: un guasto in trasferta, fra il 15 e l'85% del tragitto | 2% | la cisterna torna dritta a Brand | annulla, 3–6 minuti dopo il guasto |
| **il tubo non si svolge**, in zona | 2% | la cisterna gira il circuito, ma niente cestello e luci spente | annulla, 5 minuti dopo l'incontro |
| **la valvola non apre**, all'aggancio | 2% | «СЦЕПКА» accesa, ma il carburante resta fermo: si vede sul totalizzatore | niente: staccatevi |
| **il cherosene dalla giunzione**, in travaso | 3% | il parabrezza si vela per 180 s (CHEROSENE SUL / PARABREZZA; nel registro «CHEROSENE DALLA GIUNZIONE») | niente |
| **una luce del contenitore spenta**, solo di notte | 5% | la verde, la gialla o la rossa, dal seme: leggete le altre | niente |

In più, l'8% delle volte (PROPOSTA DI GIOCO) l'incontro è **spostato di 10–20 minuti**: la cisterna arriva più tardi, e il comando lo dice
10 minuti prima dell'ora del foglio (§16.17).

**Le nubi non sono un caso.** Il comando cambia la quota anche senza `guasti`, quando serve: se all'ora dell'incontro uno strato che copre
almeno un terzo del cielo sta a meno di 300 m dalla quota del foglio, la cisterna vola 500 m più su o più giù, poi 1000, e così via, fra
2000 e 6000 m. Se non c'è un livello libero, la cisterna non svolge il tubo e il comando annulla.

**Rientrare in tempo, e quando non si può.** In es17 **senza il rifornimento non si torna alla Sosna con la riserva**: è lo scopo dei
2500 kg alla partenza (dalla 0.91.1, decisione D77 dell'utente; alla 0.91.0 erano 3000, e chi rinunciava a fine finestra atterrava ancora
con circa 1000 kg). Misurato col pilota di prova in es17, in aria calma (MISURA del modello di volo, non dato storico):

| Quando | Carburante a bordo, circa |
|---|---|
| alla partenza | 2500 kg |
| alla zona, all'ora dell'incontro (14 minuti) | 1630 kg |
| aspettando, a 4000 m e 550 km/h | 40 kg in meno al minuto |
| il più basso prima del primo aggancio, se si aggancia al primo tratto dritto | 1150 kg |
| … se si aggancia al secondo tratto dritto, o al terzo | 980 kg, 815 kg: sempre sopra la riserva |
| un tratto dritto agganciati | 1300–1400 kg in più |
| al rientro, dopo tre agganci (3000 kg) | 2700 kg |
| al rientro **senza agganciare**, tornando appena arrivati all'incontro | 780 kg: già sotto la riserva di 800 |
| al rientro senza agganciare, dopo dieci minuti d'attesa | 150 kg |
| senza agganciare, **aspettando tutta la finestra** | 470 kg quando la cisterna se ne va; **a secco a 58 km dalla Sosna** |

es18 parte ancora con 3000 kg (la decisione D77 riguarda solo es17): lì il rientro senza agganci non è misurato.

La regola pratica: se la cisterna non c'è, ha chiuso o il comando annulla, **rientrate subito**; non aspettate la fine della finestra. In
es17 rientrare subito vuol dire arrivare appena sotto la riserva, ma arrivare; aspettando, si resta a secco. Se il comando annulla con
l'autentica l'esercizio non si giudica (§16.17), e la riserva non conta. In es17 ed es18 meno di **800 kg** al contatto con la pista è un
2 (§16.22). La riserva di 800 kg è la STIMA che il gioco usa già (lo scarico
del carburante si ferma lì, e la verifica dell'editor la usa: capitolo 14).

## 16.21 I contatti sbagliati

*Dal nodo 91.* Rari, dichiarati, ognuno estratto dal seme della sortita, dal numero del tentativo e da un contatore, come la frusta della
0.90.1: gli stessi comandi danno gli stessi esiti, anche nel replay. Non se ne inventano altri. Le probabilità e i tempi sono STIMA (in
`data/aerei/cisterne/upaz.toml`).

| Che cosa | Quando | Che cosa succede |
|---|---|---|
| **il cestello strappato** | chiusura fra 2,5 e 4 m/s, una volta su quattro: il tubo frusta | il cestello resta **sulla sonda**, con un mozzicone di tubo; **la sonda non rientra fino a terra** (la leva si muove, la sonda no); la firma resta alta; la cisterna non rifornisce più nessuno |
| **la punta spezzata** | chiusura oltre 4 m/s, o di traverso oltre 1 m/s: niente aggancio, e una volta su tre la punta si spezza | la sonda rientra, ma **non si aggancia più**: i passaggi non contano più come tentativi |
| **il cherosene sul parabrezza** | a ogni distacco, anche alle interruzioni: il 5% | la vista davanti velata per 180 s, un velo giallastro che si dirada |
| **il cherosene nella presa** del motore sinistro (la sonda sta a sinistra) | a ogni distacco, più raro: l'1% ([B]) | un pompaggio di 2 s |
| **l'urto del cestello sul muso** | la bocca a meno di 0,7 m dalla punta del muso, lontano dalla presa: un avvicinamento troppo alto o di lato | un colpo al rivestimento (la firma più alta, come per le schegge); una volta su dieci arriva al parabrezza, che s'incrina (crepe in basso a sinistra: solo disegno). Perché ricapiti bisogna scostarsi di 3 m |
| **l'urto con la cisterna** | i volumi dei due aerei si toccano (§16.5) | lo schianto, come dalla 0.90.0 |

**Gli avvisi** (sul vetro due righe corte, nel registro la frase intera):

| Nel registro | Sul vetro | Sull'Ekran |
|---|---|---|
| CESTELLO STRAPPATO: RESTA SULLA SONDA | CESTELLO / SULLA SONDA | CESTELLO SONDA |
| CISTERNA: CESTELLO PERSO, PER OGGI È FINITA | CISTERNA: / HA CHIUSO | |
| SONDA: NON RIENTRA, CESTELLO SULLA SONDA (la leva giù col cestello sopra) | CESTELLO / SULLA SONDA | |
| SONDA: PUNTA SPEZZATA | SONDA: PUNTA / SPEZZATA | PUNTA SONDA |
| CHEROSENE SUL PARABREZZA | CHEROSENE SUL / PARABREZZA | |
| CHEROSENE NELLA PRESA SINISTRA: POMPAGGIO | CHEROSENE NELLA / PRESA: POMPAGGIO | |
| URTO COL CESTELLO SUL MUSO (o …: MUSO E PARABREZZA) | URTO COL / CESTELLO: MUSO (o CESTELLO: VETRO) | |

L'Ekran scrive «CESTELLO SONDA» o «PUNTA SONDA» dopo i guasti dei sistemi e dell'avionica, come «SPORTELLO SONDA» (§16.2).

**Il cestello sulla sonda, in firma.** Il cestello rimasto sulla sonda è un traliccio di metallo sul muso: alza ancora la firma della
sonda fuori (§16.3), di fronte e da sopra, fino a terra. Il conto parte dai +0,2 m² frontali della sonda, ×1,5: +0,3 m² in tutto (STIMA).
Sopra la sonda fuori vale **+1,56 dB in banda X** (10 GHz) e **+0,35 dB in VHF** (CALCOLO sulla STIMA; volume 2, C3). Il cestello si vede sulla
testa della sonda, dalla cabina e da fuori.

**Negli esercizi** la misura `contatti_sbagliati` conta il cestello strappato, la punta spezzata e gli urti del cestello sul muso nella
fase: uno solo fa 2, e un elemento da 2 fa 2 tutto il volo (capitolo 13). L'urto con la cisterna è lo schianto: l'esercizio da 2 e
l'aereo perso.

## 16.22 Gli esercizi 17 e 18

Il secondo e il terzo gradino reale (capitolo 13, §13.4), dopo l'esercizio 16 a secco: **il travaso vero**, di giorno e di notte. Tutti e
due di **1ª classe**, dalla pista della Sosna, es17 **con 2500 kg** a bordo (dalla 0.91.1) ed es18 **con 3000** (`carburante_kg`, §16.6), la cisterna 548 all'incontro **14 minuti
dopo la partenza**, al punto «INCONTRO» (50,91° N 12,20° E) sul tratto est; la zona dell'esercizio è di 75 km attorno a 51,00° N 11,57° E.
Sulla scheda i nomi sono «Scepka-1» e «Scepka-2» (i caratteri della scheda non hanno il cirillico). Soglie e tempi sono PROPOSTA DI
GIOCO; le posizioni d'attesa e di fila vengono dal film del 1989 sul Tu-95MS [M, una fonte].

**Il silenzio** si fa coi comandi che ci sono: radioaltimetro e Doppler spenti dalla pagina **STAT** dell'MFD, sottopagina **AVI**
(appendice A), radio muta. Il comando parla, voi no.

### L'esercizio 17, «Сцепка-1»: di giorno

Il 17 ottobre 1986, partenza alle 10:30, sereno, vento 3 m/s. La cisterna 548 è all'incontro alle 10:44, a 4000 m e 550 km/h indicati, e
**cede 3000 kg in tre agganci sui tratti dritti** del circuito: niente travaso in virata, e il circuito non cambia (decisione D76 dell'utente
del 03/12/2026). Silenzio radio; nessun guasto dal seme. **Si parte con 2500 kg** (decisione D77 dell'utente, dalla correzione 0.91.1):
il rifornimento serve per tornare con la riserva, e chi non aggancia o aspetta troppo atterra sotto gli 800 kg, o non arriva (§16.20).
Il pilota di prova, in aria calma, aggancia ai primi tre tratti dritti e atterra con circa 2700 kg: voto 5. Undici fasi:

| № | Fase | Si chiude quando | Misure, e soglie del 5, 4 e 3 |
|---|---|---|---|
| 1 | Decollo | si è a 30 m sul suolo | asse: 5, 10, 20 m |
| 2 | Ritrovo e attesa | 20 s di seguito in attesa, scalati a destra | emissioni 30, 60, 120 s; radio 0,5, 1,5, 2,5 |
| 3 | In fila | 15 s di seguito in fila; sonda fuori | emissioni 5, 15, 30 s |
| 4 | Primo aggancio | un aggancio | chiusura 1,5 m/s (0,3, 0,6, 1,0); tentativi 1 (0,5, 1,5, 2,5); contatti sbagliati 0,1, 0,2, 0,3 |
| 5 | Primo travaso | staccati, la testa della sonda ad almeno 20 m dal cestello | fuori dal verde 3, 6, 12 s; arretramento 3,5 m/s (1, 2, 3); radio 0,5, 1,5, 2,5 |
| 6–7 | Secondo aggancio e travaso | come 4 e 5, al tratto dritto dopo | come 4 e 5 |
| 8 | Terzo aggancio | come 4 | come 4 |
| 9 | Terzo travaso | come 5, fino alla rossa fissa: travaso finito | fuori dal verde e arretramento come 5; kg della sortita 3000 (100, 400, 800 kg) |
| 10 | Rientro e finale | contatto alla Sosna | contatto: 1,5, 2,5, 3,5 m/s; carburante almeno 800 kg (sotto è 2: le soglie di 1, 2 e 3 kg fanno della riserva un sì o un no, e coi 2500 kg della 0.91.1 restano quelle) |
| 11 | Corsa | fermi | asse: 5, 10, 20 m |

### L'esercizio 18, «Сцепка-2»: di notte

Il 3 ottobre 1986, partenza alle 20:30, luna nuova, sereno, vento 3 m/s. La cisterna 548 è all'incontro alle 20:44 a **4500 m e 520 km/h**,
a **luci minime**, coi **guasti possibili** dal seme (§16.20); cede **2000 kg in due agganci** (il progetto dice «di notte 2000–3000 kg»:
due agganci sono una scelta del nodo 91, da riguardare). Il ritrovo con l'IRST e col rilevamento del briefing (dalla Sosna 083°, 96 km);
il faro della sonda solo da vicino; le vostre luci spente (§16.19). Il briefing dice anche che il comando può annullare. Nove fasi:

| № | Fase | Si chiude quando | Misure, e soglie del 5, 4 e 3 |
|---|---|---|---|
| 1 | Decollo | si è a 30 m sul suolo | asse: 5, 10, 20 m |
| 2 | Ritrovo e attesa | 20 s di seguito in attesa | emissioni 30, 60, 120 s; radio 0,5, 1,5, 2,5; luci 10, 60, 120 s |
| 3 | In fila | 15 s di seguito in fila; sonda fuori | emissioni 5, 15, 30 s; luci 5, 15, 30 s |
| 4 | Primo aggancio | un aggancio | come in es17 |
| 5 | Primo travaso | staccati, a 20 m dal cestello | come in es17 |
| 6 | Secondo aggancio | un aggancio | come in es17 |
| 7 | Secondo travaso | staccati, fino alla rossa fissa | fuori dal verde e arretramento come in es17; kg della sortita 2000 (100, 400, 800 kg) |
| 8 | Rientro e finale | contatto alla Sosna | contatto: 1,5, 2,5, 3,5 m/s; carburante almeno 800 kg |
| 9 | Corsa | fermi | asse: 5, 10, 20 m |

**Che cosa si misura.** Le misure nuove del nodo 91 si prendono a fine fase: `carburante` (i kg a bordo: conta solo quanto manca alla
riserva, sopra non conta), `radio` (le volte che il tasto ha emesso), `contatti_sbagliati`, `kg_sortita` (i kg dati dal cestello in tutta
la sortita, non solo nella fase). C'erano già, e qui si usano: `emissioni` (i secondi con radioaltimetro, Doppler, Relyef, radar meteo,
radar di bordo o IFF accesi), `luci`, chiusura, tentativi, fuori dal verde, arretramento. Il formato nel capitolo 13, §13.6.

**Se la cisterna non viene.** In es18, se il comando annulla con l'autentica, rientrate: l'esercizio non si giudica (§16.17). Se il
comando annulla senza autentica, non è un ordine: andate avanti.

## 16.23 La variante di guerra

Un foglio col rifornimento in **guerra limitata** o **guerra convenzionale** (capitolo 12, §12.1.6) ha la cisterna di guerra: vola **a
luci spente salvo il contenitore**, **aspetta 10 minuti invece di 20** (il circuito si chiude al giro dopo) e **non parla mai alla radio**,
qualunque cosa dica il foglio. È dichiarata nel progetto, non è un esercizio di serie: nessun ordine del gioco la chiede ancora.

In **guerra aperta** del teatro il cielo civile e il calendario sono chiusi (nodo 55): lì non c'è nessuna cisterna, variante o no. *Dalla 0.98.0* il calendario della guerra aperta è il cielo di guerra (capitolo 10, §10.19): solo le missioni di guerra, e nemmeno lì una cisterna.

## 16.24 Che cosa non c'è ancora

- **La taratura a mano** con l'utente: l'onda di prua, le soglie, la turbolenza, le luci (`docs/11` §9). La correzione 0.91.1 ha fatto
  solo il carburante di es17 (2500 kg) e il sommario del debriefing a pagine.
  Il pilota di prova aggancia in aria calma; con la turbolenza del giorno es17 ed es18 non sono provati.
- **Le missioni lunghe** che usano il rifornimento (Waldheide e altre, `docs/10` §8.3): nessun ordine di missione dichiara ancora
  `[rifornimento]`.
- **Il ritrovo con l'RSBN-7S**: è dell'Il-78 (decisioni R1 e R10), e non c'è.
- **Non misurati**: la distanza prima di virare dopo il distacco, il saluto.
- **Mai, per scelta** (decisioni R1–R3): nessun Il-78 sopra la RDT nel 1986, nessun rifornimento sotto i 2000 m, nessuna simbologia di
  rifornimento sull'HUD.
