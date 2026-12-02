# Capitolo 16 — Il rifornimento in volo

*Stato: **in parte nel gioco**, dalla 0.90.0 (nodo 90, regola `rifornimento_090`, 02/12/2026): la sonda del Prizrak con la leva, il tasto
e il faro, i serbatoi che si riempiono, la cisterna di Brand nel calendario quando un foglio la chiede, la zona riservata, il volo accanto
alla cisterna. **Il contatto non c'è ancora**: il cestello, l'aggancio, il travaso, la spia «СЦЕПКА», le luci del contenitore e
l'esercizio 16 vengono con la correzione 0.90.1; la notte, la radio, l'appuntamento e gli esercizi 17 e 18 col nodo 91 (§16.9).
Progetto: `docs/11_progetto_rifornimento_in_volo.md` (decisioni R1–R12 dell'utente del 02/12/2026); dossier 34. Numeri, codice e prove nel
volume 2, capitolo E5, §E5.3.16 (la sonda, la cisterna, la zona), B2, §B2.3.10 (i serbatoi) e C3 (la firma con la sonda fuori); che cosa
è documentato e che cosa no nel volume 3, capitolo 3.*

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
del Prizrak dalla cabina non si disegna, come prima. Da fuori (`F5`) si vedono la nicchia, lo sportello e la sonda.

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
anche il cestello: il cestello verrà con la 0.90.1.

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
35°. Alla 0.90.0 non corregge il vento (il calendario non ne ha), non ha i piccoli errori della turbolenza e non svolge il tubo in attesa:
vengono col cestello (0.90.1). Vicino a lei valgono regole sue:
- **niente schianto per finta**: per la cisterna l'urto si calcola sulle forme vere dei due aerei, non sul cilindro di sempre. Ala a un
  metro dall'ala, in formazione stretta, non vi schiantate; toccandola sì;
- **niente «quasi incontro»** («Vicino»), **niente scia sentita** entro 300 m, e la cisterna **non vi riferisce** a nessuno: non vi scansa,
  non vi chiama, non conta per «non essere visto» (capitolo 12, §12.1.10). Per tutti gli altri voli resta tutto com'era.

**Nella sua eco.** 30 m dietro e 8 m sotto la cisterna, un radar NATO lontano vede **un'eco sola**, quella della cisterna (capitolo 6, §6.4;
volume 2, C1, e E5, §E5.3.16). Il Prizrak si separa solo quando si allontana, e qualche volta per un'eco fantasma.

## 16.6 Come si chiede una cisterna: `[rifornimento]` nel foglio

**Nessun foglio del gioco la dichiara ancora** alla 0.90.0: la prima missione che lo farà è l'esercizio 16 della 0.90.1. Per volarci
accanto oggi si scrive la sezione a mano nel file d'una missione (capitolo 14, §14.3):

```toml
[rifornimento]
incontro_dopo_s = 1500     # l'incontro, tanti secondi dopo la partenza del foglio (di serie 1500)
kg = 3000                  # quanto cede la cisterna (lo userà il travaso della 0.90.1; di serie 3000)
quota_m = 4000             # facoltativa: fra 2000 e 7500; di serie quella dei dati
velocita_kmh = 550         # facoltativa, indicata: fra 400 e 600
```

Un valore fuori da quei limiti fa rifiutare il foglio, col perché: sotto i 2000 m la cisterna non svolge il tubo. **L'editor conserva la
sezione** e la riscrive com'è stata letta, ma non la mostra e non la cambia. A regola `rifornimento_090` spenta (i nastri di prima) il foglio
vola senza cisterna.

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
serbatoio forato e isolato non si riempie; il serbatoio di baia nemmeno: è un carico (capitolo 9, §9.9). PROPOSTA DI GIOCO. Alla 0.90.0
il carburante non sale ancora in volo, perché non c'è il travaso: la parte del Prizrak è pronta, e il volume 2 (B2, §B2.3.10) dice come
è stata provata.

## 16.9 Che cosa non c'è ancora

- **Con la 0.90.1**: il tubo e il cestello, con la loro fisica; **il contatto** e il distacco; il travaso (1600 l/min); la spia
  **«СЦЕПКА»** sul pannello; le luci del contenitore (verde, giallo, rosso); un livello «indulgente» fra le regole del volo; l'esercizio 16
  **«Сцепка»**, agganci «a secco», e il pilota di prova che si aggancia. Fino ad allora accanto alla cisterna si vola in formazione, e basta.
- **Col nodo 91**: l'appuntamento come ordine in volo del comando; la notte, con le luci minime della cisterna e la quota di 4500 m; la
  radio; i guasti della cisterna e dei contatti sbagliati; gli esercizi 17 e 18; la variante di guerra.
- **Mai, per scelta** (decisioni R1–R3): nessun Il-78 sopra la RDT nel 1986, nessun rifornimento sotto i 2000 m, nessuna simbologia di
  rifornimento sull'HUD.
