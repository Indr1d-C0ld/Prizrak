# D2 — Spolette, impatto e penetrazione

*Volume 2, riferimento tecnico. Scritto alla 0.73.0 (8/11/2026), riletto alla 0.77.0 (10/11/2026) e alla 0.104.0 (15/12/2026): alla 0.77.0 cambiano solo gli esempi
della spoletta di prossimità e un limite superato. Fonti: dossier 16 §2.9, 29 §2, §6.3, §7 e §8, 31 §7.4;
codice in `engine/nucleo/src/armi.cpp` (`sottopasso`, `contatto`, `young_percorso`, `s_young_suolo`), `engine/grafica/src/popolamento.cpp`
(`urto_corpo`), `engine/app/volo_prova.cpp` (`OstacoliMondo::primo`). Il volo è nel capitolo D1; che cosa fa lo scoppio al bersaglio
è del capitolo E1 (nodo 74). Nel volume 1: capitolo 9.*

## D2.1 Cosa simula

Dove e quando un'arma scoppia: in aria vicino al bersaglio, a una quota sopra il suolo, al primo contatto o dopo un ritardo, quando è
entrata nel suolo, nell'acqua o in un edificio. Il motore trova il primo contatto lungo la traiettoria, sul suolo, sull'acqua, su un
tetto o su una parete, e decide secondo la spoletta. Non decide che cosa succede al bersaglio: dalla 0.74 lo dice il capitolo E1.

## D2.2 Stato

| Parte | Stato | Da quando |
|---|---|---|
| Spoletta di prossimità (punto di massimo avvicinamento nel sotto-passo), impatto sul terreno | *nel gioco* | nodo 5, 0.5.0 |
| La bomba che entra in un corpo scoppia dove è entrata | *nel gioco*, regola spenta | nodo 37, 0.37.0 |
| Primo contatto sul segmento: suolo, acqua, tetto, parete; spolette a impatto, ritardo, prossimità e quota; armamento; autodistruzione; Young | *nel gioco* | nodo 73, 0.73.0 |
| Crateri, camouflet e danno secondo la profondità dello scoppio | *nel gioco*: il nodo 74 legge `profondita` e `dentro` (capitolo E1) | nodo 74, 0.74.0 |
| Rimbalzo delle bombe sul terreno duro a bassa quota | *concept* (dossier 16 §2.9, 29 §7): non c'è | — |
| Scatti prematuri delle spolette di prossimità in pioggia e nube | *concept* (dossier 31 §7.4, PROPOSTA): non c'è | — |

Con la regola `balistica_073` spenta (nastri di prima della 0.73) vale solo la prima riga e la seconda: la KAB entra di qualche metro
nel tetto prima che il mondo se ne accorga.

## D2.3 Il modello

### D2.3.1 Il primo contatto

In ogni sotto-passo (1/120 s) il motore prende il segmento fra lo stato di prima e quello dopo e cerca, in quest'ordine:

1. **Prossimità**, se la spoletta è di prossimità ed è armata: il punto di massimo avvicinamento al bersaglio, col moto relativo
   lineare nel sotto-passo; se è entro `raggio_m`, scoppia lì (`esploso_prossimita`). È la regola della 0.72.
2. **Il suolo**: il primo punto del segmento sotto il terreno vero (con i crateri), per bisezione in 24 passi.
3. **Un corpo** del mondo (`Popolamento::urto_corpo`): le stesse scatole che usava `dentro_un_corpo`, lato 1,5 volte il raggio
   d'ingombro, dal suolo fino all'85% dell'altezza (il tetto); piazzali, tralicci e corpi già crollati non contano. Le tre lastre
   della scatola dicono dove il segmento entra e da quale faccia: dall'alto è il **tetto**, di lato una **parete**. Si guarda solo
   sotto i 250 m dal suolo.
4. **Quota**, se la spoletta è a quota ed è armata: quando l'altezza sul suolo scende sotto `quota_m`, o sotto `leader_m·sin γ` se
   la frenata ha il leader (la ShL, dossier 29 §7: il leader pende 5 m davanti sul cavo, e tocca quando la bomba è a 5·sin γ dal
   suolo), scoppia lì, prima del contatto.

Il contatto è il più vicino fra suolo e corpo; tempo, punto e velocità si interpolano nel sotto-passo. Il suolo è **acqua** se la
cella è d'acqua (capitolo E3).

### D2.3.2 Le spolette

| `tipo` | Che cosa fa | Esempi |
|---|---|---|
| `impatto` | scoppia al primo contatto, sul tetto, sulla parete, sul suolo o sull'acqua | KAB-500L, FAB d'uso generale nel modo istantaneo |
| `ritardo` | entra e scoppia `ritardo_s` dopo il primo contatto (§D2.3.3) | proietti OFZ, BetAB-500ShP, FAB nel modo ritardato |
| `prossimita` | scoppia vicino al bersaglio (§D2.3.1); a contatto, come a impatto | MIM-23B, aria-aria; dalla 0.77 la Kh-58 (entro 5 m [A], più l'impatto) |
| `quota` | scoppia a quella quota sul suolo, o al leader | FAB-500ShL, SAB |

- **Armamento**: prima di `armamento_s` secondi dallo sgancio, o di `armamento_m` metri di volo per i proietti, la spoletta non è
  armata e al contatto l'ordigno è **inerte**. Un file della 0.72 senza `[spoletta]` si arma dopo `ritardo_guida_s` (1 s per la
  KAB-500L): una KAB sganciata così bassa da toccare prima di un secondo non scoppia.
- **Autodistruzione**: armata e ancora in volo dopo `autodistruzione_s`, scoppia in aria (`autodistrutto`), come la R-60M a 25 s.
- **Modi**: `modi` dice quali sceglierà il pilota in cabina (istantanea, ritardata, ritardo d'assalto, sopra il suolo). Si leggono
  e si controllano. Dalla 0.76 per le bombe libere e frenate si sceglie sulla pagina ARMA МГН (istantanea, la spoletta del file) o
  ЗАМ (ritardata): una copia dei dati con `ritardo` e `RITARDATA_S` = 0,08 s (STIMA [B]: 0,05–0,1 s nel dossier 29 §6.3), se fra i
  `modi` c'è «ritardata». НЕВЗРЫВ lascia cadere la copia «на невзрыв» del getto: la spoletta non si arma.
- **Tempo massimo**: oltre `tempo_volo_max_s` un ordigno ancora in volo è perso, come alla 0.72.

### D2.3.3 Dove arriva una spoletta a ritardo

Un ordigno a ritardo entra in ciò che ha toccato e resta **fermo** nel punto dello scoppio fino a quando la spoletta scatta; allora
scoppia (`esploso_impatto`), con la **profondità** sotto la superficie toccata e il segno `dentro` se ha passato un tetto o una parete.
Il percorso nel mezzo viene da Young (§D2.3.4) con una decelerazione costante, STIMA del motore (Young dà solo il percorso):

    s(τ) = v·τ − v²·τ²/(4D)   per τ < 2D/v;   s = D dopo        D: percorso di Young, v: velocità d'impatto

- **Suolo**: D con la S della cella (tabella del §D2.4). Il percorso nel suolo morbido piega verso l'alto («J-hook», dossier 16
  §2.9): la profondità vale **0,7** di quella in linea retta [B].
- **Tetto o parete**: uno strato di `spessore` m e penetrabilità `s_young`. Se D non basta a passarlo, l'ordigno resta nello strato.
  Se lo passa, esce con v·√(1 − sp/D) dopo t = (2D/v)·(1 − √(1 − sp/D)), vola dentro il corpo verso il pavimento (al più 30 m) e,
  se ci arriva prima che la spoletta scatti, entra nel suolo sotto l'edificio con la S del riporto (6).
- **Acqua**: la resistenza dell'acqua frena come v², v = v₀·e^(−s/λ) con λ = 2m/(ρ_acqua·Cd·S) e Cd 0,3 (STIMA [B]): s(τ) =
  λ·ln(1 + v₀·τ/λ), al più fino al fondo, a 3 m (fiumi e laghi del settore, STIMA [B]).

### D2.3.4 La penetrazione di Young

Le equazioni di Young (1997) in unità SI, dossier 16 §2.9 [A]:

    V ≥ 61 m/s:   D = 0,000018 · S · N · K · (m/A)^0,7 · (V − 30,5)
    V < 61 m/s:   D = 0,0008 · S · N · K · (m/A)^0,7 · ln(1 + 2,15·10⁻⁴·V²)

- D: lunghezza del percorso, m; m: massa, kg; A: sezione, m²; V: velocità d'impatto, m/s.
- S: penetrabilità del bersaglio (§D2.4). N: coefficiente d'ogiva, `naso_n` del file, di serie 0,8 (ogiva di 2 calibri); il dossier
  dà N = 0,18·√(CRH − 0,25) + 0,56.
- K: correzione per i penetratori leggeri: 0,46·m^0,15 sotto i 182 kg su roccia e calcestruzzo (S < 5 nel motore), 0,27·m^0,4
  sotto i 27 kg nei suoli; altrimenti 1.
- Valgono sotto 1200 m/s, con il penetratore intatto; ±20% con la scelta di S. Non valgono per acqua e corazze.

## D2.4 Parametri

| Parametro | Valore | Fonte, confidenza |
|---|---|---|
| S dei campi | 12 | dossier 16 §2.9 (terreno vegetale umido 10–20) [A]; scelta STIMA [B] |
| S dei prati e delle latifoglie | 10 | come sopra |
| S delle conifere | 8 | STIMA [B]: suolo più sottile e radici |
| S dell'abitato | 6 | riporto 8–10 con pavimentazioni, STIMA [B] |
| S dell'industria | 3 | piazzali in calcestruzzo su riporto, STIMA [B] |
| S della roccia | 2 | arenaria, STIMA [B] |
| S del calcestruzzo spesso | 0,9 | dossier 16 §2.9 [A] |
| Tetto: spessore, S | 0,2 m, 1,5 | STIMA [B]: tegole, travi e solaio di una casa dell'epoca |
| Parete: spessore, S | 0,3 m, 1,2 | STIMA [B]: mattoni o calcestruzzo |
| Piega del percorso nel suolo | 0,7 | dossier 16 §2.9 (0,6–0,8) [B] |
| Acqua: Cd, profondità | 0,3; 3 m | STIMA [B] |
| Corsa dentro un corpo | al più 30 m | STIMA |
| Ritardo delle spolette generiche | 0,05–0,1 s | dossier 29 §6.3, STIMA [B] |
| Ritardo d'assalto delle frenate | 20–32 s | dossier 29 §7 [M] |
| Armamento della FAB-500Sh | 3,6–4,0 s | dossier 29 §7 [M] |
| Armamento dei proietti da 30 mm | 150 m | dossier 29 §3.2 [M] |
| Autodistruzione della R-60M | 25 s | dossier 29 §4.1 [M] |

## D2.5 Cosa si sente in gioco

- **La bomba scoppia sul tetto**, non dentro la casa: fino alla 0.72 la KAB attraversava il tetto e scoppiava qualche metro sotto,
  dove il mondo si accorgeva che era entrata.
- Una bomba **a ritardo** passa il tetto e scoppia dentro, o sotto il pavimento; nel prato entra per metri. Il cratere e il
  camouflet che ne vengono sono del nodo 74.
- Sganciare **troppo bassi** con una frenata vuol dire una bomba inerte: la spoletta non ha avuto il tempo d'armarsi.
- Nell'acqua una bomba a impatto scoppia in superficie; una a ritardo affonda fino al fondo.

## D2.6 Limiti noti

- Niente rimbalzo: una bomba libera sganciata bassa, che nella realtà rimbalza sul terreno duro (dossier 16 §2.9), qui entra o
  scoppia dove tocca.
- Gli strati dei corpi sono uguali per ogni edificio: un hangar, un capannone, una chiesa e una casa hanno lo stesso tetto. I corpi
  sono scatole: niente tetti a falda, finestre, piani.
- Il percorso nel suolo è una retta con la profondità ridotta, non una curva; il suolo è omogeneo per cella, senza strati.
- La profondità dell'acqua è una sola per tutto il teatro.
- Dalla 0.74 il danno al bersaglio legge profondità e `dentro` (capitolo E1); coi nastri di prima scoppia come alla 0.72 nel
  punto dello scoppio.
- Le spolette di prossimità non sentono pioggia, nubi e suolo (dossier 31 §7.4).

## D2.7 Casi di prova

Gli stessi di `engine/test/prove_balistica.cpp`.

| Caso | Motore | Atteso |
|---|---|---|
| Young: FAB-500 a 290 m/s in campo arato umido (S 12, N 0,76) | 14,1 m | 14 m (dossier 16 §2.9) |
| Young: FAB-500 in terreno compatto (S 8) | 9,4 m | 9,4 m |
| Young: KAB-500L a 330 m/s in prato (S 10, N 0,8) | 14,9 m | 15 m |
| Young: FAB-500 su calcestruzzo spesso (S 0,9) | 1,06 m | 1,1 m |
| Young: KAB-500Kr a 330 m/s su calcestruzzo (N 0,86) | 1,71 m | 1,7 m |
| Young: BetAB-500ShP a 257 m/s su calcestruzzo (S 1,3) | 1,80 m | 1,8 m |
| KAB-500L a impatto su una casa alta 10 m | scoppia a 10 m, sul tetto | — |
| La stessa a ritardo di 5 ms | passa il tetto e scoppia a 9,2 m | dentro la casa |
| La stessa a ritardo di 100 ms | 2,2 m sotto il pavimento, 100 ms dopo il contatto sul tetto | sotto il pavimento |
| La stessa sull'acqua, a impatto e a ritardo | in superficie; a 100 ms sul fondo, a 3 m | al più 3 m |
| KAB-500L che tocca prima di 1 s | inerte | — |
| FAB-500ShL da 150 m a 950 km/h | scoppia a 4,0 m dopo 7,55 s, con 53,6° | 3–5 m, circa 4 m a 52° (dossier 29 §7) |
| R-60M lasciata andare in quota | si autodistrugge a 25 s | dossier 29 §4.1 |

## D2.8 Fonti

Dossier 16 §2.9 (Young, coefficienti, S dei suoli e del calcestruzzo, J-hook), 29 §6.3 (spolette d'uso generale), §7 (frenate:
tempi, leader, ritardo d'assalto), §8 (BetAB), §3.2 (spolette dei proietti da 30 mm), 31 §7.4 (spolette e tempo).

### Nota della 0.79.0: i proietti del cannone

Dalla 0.79 le spolette dei proietti da 30 × 165 lavorano davvero (volume 1, §9.15; §D1.3.9): l'OFZ e il BR, a ritardo, si armano dopo
150 m di percorso e scoppiano dove si fermano, sul suolo, in acqua o dopo aver passato un tetto o una parete; prima dei 150 m arrivano
inerti. Il BT non ha carica. Un proietto che scoppia non scava un cratere e non interrompe una strada (49 g non bastano): l'effetto è
solo quello della sua testata sui corpi vicini (capitolo E1). Gli inesplosi restano a terra e si contano fra le prove.
