# Capitolo 6 — Radar e guerra elettronica

*Stato: nel gioco (nodi 4 e 5 del motore, 3/11/2026). Riferimenti:*
- *dossier 01 §7.9, la firma del Prizrak;*
- *dossier 02 §4.1, l'SPO-15;*
- *dossier 04, i radar NATO;*
- *dossier 06, i modelli fisici;*
- *i dati in `data/radar/`, `data/aerei/prizrak/firma.toml`, `data/sensori/spo15.toml`, `data/armi/mim23b.toml` e
  `data/danni/prizrak.toml`.*

*Ci sono il radar di scoperta TPS-43E e la batteria I-HAWK della slice di Fulda, che dal nodo 5 lancia i suoi MIM-23B,
e dal nodo 72 l'E-3 col suo radar (§6.4.1). Dalla 0.83 il disturbatore, il chaff e i bengala ci sono e fanno effetto: capitolo 10, §10.12. I radar di
bordo sono quello meteo (*nodo 39*; capitolo 2, §2.7) e, dalla 0.80, quello aria-aria (capitolo 9, §9.16): emettono tutti e due.*

## 6.1 Come vi vede un radar

Il Prizrak non è invisibile: è **piccolo**, e solo da certe direzioni. Un radar vi scopre se l'eco che gli tornate
supera il rumore, e l'eco dipende da quattro cose.

1. **Da dove vi guarda.**
   - Di fronte siete un decimo di metro quadrato o meno.
   - Di fianco tornate un aereo normale.
   - Esattamente al traverso, per un grado o due, le derive e i fianchi fanno un lampo di decine di metri quadrati.
   - Da sotto o da sopra, in virata stretta, mostrate il ventre o il dorso: molto di più.
2. **Con che onda vi guarda.** Le onde lunghe, come quelle del PAR dell'HAWK, «vedono» la forma meno bene e vi trovano
   prima; quelle corte, in banda X come CWAR e HPI, molto meno.
3. **Quanto siete lontani.** L'eco cala con la quarta potenza della distanza: dimezzare la firma accorcia la portata
   solo del 16%.
4. **Cosa avete aperto.** La torretta fuori moltiplica la firma verso il basso. Le baie aperte (`B`) la moltiplicano
   di molto: 10 volte davanti, 50 volte dai lati e da sotto. Lo sportello del cannone aperto (`U`, su APERTO) la moltiplica
   per 4 di fronte e da sopra (stima): sta sulla spalla, e da sotto lo copre la fusoliera.

Ogni volta che il fascio vi passa sopra, il radar ha una **probabilità** di scoprirvi, non una certezza. Per aprire una
traccia gli servono più conferme: per esempio 2 passaggi su 3.

## 6.2 Come gli si sfugge

- **Terreno.** Un radar non vede oltre l'orizzonte e dietro le colline. Volare bassi nelle valli è la difesa migliore.
- **Notch Doppler.** I radar ad onda continua e Doppler (CWAR e HPI dell'HAWK) scartano tutto ciò che non si avvicina
  né si allontana. Se volate **di traverso** rispetto a loro, a meno di 15 m/s di velocità radiale, per loro non
  esistete. Anche i radar MTI, come il PAR e il TPS-43E, hanno una velocità cieca, di 20 m/s: il traverso preciso
  nasconde anche a loro. Il prezzo: sbagliando di qualche grado mostrate il fianco, la vostra firma più grande (capitolo 5).
- **Aspetto.** Di fronte o perfettamente di fianco: mai a metà strada.
- **Tempo.** La batteria HAWK impiega circa mezzo minuto dalla scoperta al lancio. A 850 km/h in mezzo minuto
  percorrete 7 km: uscire dalla copertura prima dell'aggancio azzera la catena.

## 6.3 La batteria I-HAWK

| Radar | Che cosa fa | La Beryoza lo sente? |
|---|---|---|
| **PAR** | Scoperta a impulsi, onde lunghe (UHF), rotazione in 3 s | **No** |
| **CWAR** | Scoperta a onda continua, banda X, per la bassa quota, ruota insieme al PAR | Sì: lettera **X** |
| **HPI** (due) | Illuminatore: punta un bersaglio e lo illumina finché il missile non arriva | Sì, e accende l'**aggancio** |

**La catena d'ingaggio:**

| Fase | Che cosa succede |
|---|---|
| **Scoperta** | PAR o CWAR aprono una traccia |
| **Valutazione** | circa 15 s: l'ufficiale di batteria assegna il bersaglio |
| **Acquisizione** | un HPI cerca e illumina |
| **Aggancio** | l'HPI vi insegue |
| **Pronta al lancio** | dopo circa 6 s di aggancio parte il primo missile |

Se la batteria perde ogni traccia per 10 secondi torna a riposo.

**Più batterie.** *Nodo 21 del motore, versione 0.21.0.* Una missione può accendere anche gli altri siti del teatro: le I-HAWK di Wildflecken, Schweinfurt, Kitzingen e Flechtdorf, belga, e il TPS-43E di Mehlingen. Ognuna ha la sua catena, i suoi radar e i suoi missili, uno alla volta per batteria: tre batterie sono tre missili insieme. Le coordina il centro di controllo, sotto. Oltre i 60 km (STIMA) una batteria non vi assegna un illuminatore, e quello assegnato molla. Colpire una batteria non tocca le altre. Dei loro radar sono segnati il posto e il nome, per esempio «Wildflecken: HPI della sezione A», e nel debriefing compaiono solo i cinque che vi hanno visto più a lungo. In «Porta aperta» sono spenti (capitolo 12, §12.2).

**Il centro di controllo.** *Nodo 25 del motore, versione 0.25.0.* Sopra le batterie c'è il centro di controllo missili di Lauda, con l'allocatore dei bersagli, bunker «Gustav» (dossier 04). Sta nel mondo, come stima: colpirne le antenne lo zittisce (capitolo 12, §12.1.1).
- I radar di scoperta gli riportano le tracce: **20 s dopo** sa che ci siete (stima, fra i 10 e i 30 del dossier).
- Dà l'ordine alla batteria più vicina che può tirarvi: gli arriva **30 s dopo** (stima, fra 15 e 60), e lei punta l'HPI su di voi **anche se non vi ha scoperto da sola**. Agganciare resta affare del radar.
- **Una batteria sola:** le altre, una volta dato l'ordine, aspettano e non sprecano missili, salvo quelle a meno di **15 km**, che si difendono da sé, e chi ha un missile in volo da guidare. Se la batteria assegnata perde gli illuminatori o vi perde oltre i 60 km, l'ordine passa alla prossima.
- Perse tutte le tracce per **30 s**, il centro si dimentica di voi.
- Il punto delle stazioni d'ascolto arriva al centro, che lo gira alla batteria giusta.

In guerra vale *weapons free*: chi non risponde all'IFF è un bersaglio. In pace la catena vi segue e vi aggancia, ma nessuno lancia per una traccia sola (*nodo 55*; capitolo 12, §12.1.1). Ritardi e autodifesa sono stime; la vista divina del replay scrive che cosa sa il centro. **Prima di lui, ciascuna batteria che vi scopre fa da sé:** nei primi 50 s possono muoversi in più di una.

**Le batterie vicine restano spente in «Porta aperta».** Anche col centro, che toglie le salve inutili, il pilota di prova cade poco dopo lo sgancio, a tutte le quote provate, anche con un rientro lontano da Schweinfurt: Reiterswiesen sta a 15 km da Schweinfurt, che ha diritto all'autodifesa. Le accendono le altre missioni, col teatro acceso (capitolo 12, §12.1.1).

### 6.3.1 I missili MIM-23B

*Nel gioco dal nodo 5.*

La batteria ha due **sezioni**, ognuna con un HPI e tre lanciatori M192 da tre missili: 18 missili in tutto.
- **Il lancio.** Quando la batteria è pronta al lancio, parte un MIM-23B da un lanciatore della sezione dell'HPI che vi
  illumina. Il lanciatore si gira verso di voi mentre l'HPI vi aggancia: dal lanciatore esce una vampata di fumo.
- **Uno alla volta.** Il missile successivo parte quando il precedente è esploso o caduto, e dopo altri 5 secondi: il
  tempo di capire se vi ha presi.
- **Quando non lancia.** Oltre 40 km o sotto 1,5 km dal lanciatore, sotto 60 m dal terreno o sopra 17,7 km di quota.
- **Il volo.** Spinta forte per 5 s fino a Mach 2,5, poi mantenimento per altri 21 s: per tutto quel tempo lascia una
  **scia bianca** ben visibile. 40 km in poco meno di un minuto.
- **La guida.** Il missile insegue l'eco dell'HPI che vi illumina, in navigazione proporzionale, fino a 15 g. **È
  guidato solo finché l'HPI vi illumina**: se l'HPI vi perde (terreno, notch, una bomba sull'HPI) il missile vola
  dritto e cade. La spia rossa d'aggancio della Beryoza è la vostra assicurazione: finché lampeggia, il missile vede.
- **La spoletta.** Scoppia di prossimità appena arriva entro 15 m da voi.

**Che cosa vi fa.** La testata è a frammentazione. L'esito dipende dalla distanza dello scoppio:

| Scoppio a | Abbattuto | Almeno un danno |
|---|---|---|
| 5 m | 93% | 99% |
| 10 m | 74% | 96% |
| 15 m | 50% | 92% |

Un missile che scoppia vicino abbatte più di una volta su due; un **danno** che non abbatte colpisce un sistema, e
l'**Ekran** dice il più grave, per esempio «RIVESTIMENTO DANNEGGIATO». Il danno conta (*nodo 10*): il rivestimento colpito
raddoppia la firma a ogni colpo, fino a 30 volte, e motori, idraulica, serbatoi, torretta e baie hanno le loro conseguenze
(capitolo 3, §3.6.1). Abbattuti, la missione finisce: in missione `R` non riparte (capitolo 12, §12.1).

Una bomba sull'HPI della sezione che vi illumina toglie la guida al missile in volo e ferma la sezione; senza BCC la
batteria non valuta più nuovi bersagli (capitolo 9).

## 6.4 Il TPS-43E

Il TPS-43E è il radar di scoperta dell'aviazione americana. È sulla Wasserkuppe, ruota in 10 secondi e lavora in banda
S. Vede lontano, centinaia di chilometri contro un aereo normale. **La Beryoza non lo sente**: che vi abbia visti lo
capite solo da come reagisce il nemico.

### 6.4.1 L'E-3, il radar che vola (*versione 0.72.0*)

L'E-3A Sentry della NATO porta sulla schiena un rotodome di 9 m: il radar AN/APY-2, in banda S, che gira in 10 secondi a
9150 m di quota. **Da lassù il volo radente non protegge**: l'orizzonte è a oltre 400 km, e vede fino in fondo alla RDT.
**La Beryoza non lo sente.** Protegge solo il terreno che fa da schermo, e il suo filtro Doppler.

| Come vi presentate all'E-3 | Che cosa vede (a 100 m, 250 m/s) |
|---|---|
| **Di fronte** (o di coda) | 0,07 m²: vi vede solo sotto i **137 km** |
| **Di sbieco**, fuori dal notch | circa 1 m²: vi vede fino a **265 km** |
| **Al traverso preciso**, entro ±3,4° | 17 m², ma la vostra velocità verso di lui è quasi zero: il **notch** del Doppler vi toglie del tutto |
| Al traverso, ma sbagliando di 4–5° | il picco dei fianchi, fuori dal notch: fino all'orizzonte |

La regola: **o perfettamente di traverso, o di fronte**. Più veloci la finestra si stringe (±2,9° a 300 m/s), più lenti si
allarga. I numeri sono quelli del dossier 06 §9.3: la calibrazione è il dato NATO di 400 km sui bersagli bassi, letti come
5 m², e il notch di 15 m/s è una stima.

**Dove sta.** In pace vola l'E-3 del calendario, quasi ogni feriale, da Geilenkirchen, in un'orbita a circa 200 km dal
confine, dal mattino per otto ore. Dall'**allerta** in su (la tensione del teatro all'inizio della sortita) la NATO ne
tiene uno in orbita giorno e notte, NATO 51, a circa 135 km dal varco di Fulda; in **guerra aperta** ce n'è un secondo,
NATO 52, più a sud. Le orbite vere del 1986 non si sono trovate: queste sono una proposta di gioco
(`data/sensori/awacs.toml`).

**Che cosa fa della traccia.** La passa al quadro della NATO, come i radar a terra: chi non risponde all'IFF, dalla parte
NATO del confine, fa alzare i caccia (capitolo 12, §12.1.5). E la passa al **centro** della difesa (Lauda), che la
smista alle batterie: una batteria può sapere dove siete prima che il suo radar vi veda. In pace le batterie non sparano;
in guerra sì.

**Come lo sapete.** Le orbite che il comando conosce sono sulla carta del briefing e sulla `F3`, a matita rossa e a tratti
lunghi, col nome: «E-3 IN PACE», «E-3 NATO 51». Nel briefing di un esercizio sull'E-3 la carta si apre abbastanza da
comprenderle (*versione 0.72.2*). Dove sia l'E-3 sull'orbita, adesso, no. Nel debriefing l'E-3 compare fra i
radar dell'esposizione, coi secondi in cui vi ha avuto in traccia; nella cronologia, quando vi ha visto e perso.
L'esercizio 11 (capitolo 13) insegna a stargli di traverso.

## 6.5 L'avvisatore SPO-15 «Beryoza»

Il pannello sta in alto nel riquadro turchese delle minacce, a destra dell'MFD della torretta (cockpit frontale F1 e
pannello completo F7); nelle viste alta, sensore e carta ne resta il riassunto nella striscia in basso.

- **Spie d'azimut** rosse attorno alla sagoma dell'aereo: 10°, 30°, 50°, 90° e 150° per lato.
  - Si accendono a ogni rilevazione. Un radar rotante dà un lampo a ogni giro.
  - La minaccia principale ha l'**alone**.
  - La precisione è di ±10° davanti, ±20° di lato e ±45° dietro.
- **Tipo dell'emettitore**, con sigle nostre al posto delle lettere cirilliche: CAC (caccia), LUN, MED, COR (missili a
  lunga, media e corta portata), SCO (scoperta), ALT. *Dalla 0.104.1* la sigla viene dalla **cartuccia** del teatro, che
  dice di ogni radar a che sistema appartiene:

  | Sigla | Radar |
  |---|---|
  | **CAC** | il radar di un caccia: F-15, F-4 e Phantom inglesi, MiG-21 e MiG-23 |
  | **LUN** | il Nike Hercules e il Patriot |
  | **MED** | l'HAWK, sia il CWAR sia l'HPI; i radar del Kub, del Krug, del Buk e dell'S-75 |
  | **COR** | l'Osa |

  CWAR e HPI accendono la stessa sigla perché l'apparato li riconosce tutti e due come HAWK: a dire chi vi illumina per
  il missile sono **AGG** e la spia che lampeggia. Un radar che la cartuccia non ha non accende nessuna sigla: la
  direzione si vede lo stesso. SCO e ALT restano spente: i radar di scoperta che l'SPO-15 potrebbe chiamare così stanno
  tutti fuori dalla sua banda. Fino alla 0.104.0 il pannello accendeva MED per ogni radar d'inseguimento e SCO per tutti
  gli altri, caccia e CWAR compresi; i nastri di prima si rivedono così.
- **Scala di potenza:** 10 spie a passi di 3 dB, le ultime tre rosse. Più spie accese vogliono dire più vicino, o più
  dritti nel suo fascio.
- **AGG: aggancio.** Un illuminatore vi sta inseguendo: lampeggia.
- **CW:** la minaccia principale è un radar a onda continua (CWAR o HPI).
- **In cuffia** (0.72.4): due note brevi che salgono quando un radar entra nell'elenco; agganciati, un trillo ogni mezzo
  secondo, finché l'aggancio dura. Un radar rotante, che sparisce e torna a ogni giro, dà le due note a ogni giro. Il
  volume è la manopola sul pannello GUERRA EL. (`F9`): 0 lo zittisce, parte a metà. I toni veri non si sono trovati:
  sono PROPOSTA DI GIOCO, e si sentono soltanto, senza toccare il volo.
- **Il radar meteo degli aerei di linea** (*dalla 0.94.0*, capitolo 10, §10.16). Lavora a 9,36 GHz, dentro la banda
  dell'apparato. Se siete davanti a un aereo di linea che ce l'ha acceso, dentro il suo settore e in vista, a ogni passata
  del fascio (una ogni 4–8 s) c'è un lampo di 0,15 s: la spia del settore, con l'alone se è il segnale più forte, e le
  spie di potenza. **Nessuna sigla del tipo**, perché l'SPO-15 non ha i radar meteo in libreria, e mai AGG. Sulla
  striscia delle viste alta, sensore e carta compare il settore senza sigla; un radar vero ha la precedenza. In cuffia un
  tono basso e più piano: le note della scoperta un'ottava sotto (PROPOSTA DI GIOCO). Se il vostro radar di bordo o il
  vostro radar meteo emette, la metà davanti è cieca, e i lampi da lì non arrivano. Solo disegno e suono: non tocca il volo.

**Spenta o guasta** (l'interruttore della pagina AVI, o un colpo), la Beryoza non dice niente: il pannello è nero, la
cuffia tace, e *dalla 0.104.1* non si accendono più nemmeno la riga **AGG** dell'HUD, la spia **PERICOLO** per un aggancio e
il riquadro dell'SPO-15 nella striscia delle viste alta, sensore e carta; neanche la musica passa all'«azione» per un
aggancio. Restano gli altri avvisatori: la spia PERICOLO si accende ancora per un guasto grave e per l'avvisatore di lancio
(ПУСК), che è un altro apparato. Fino alla 0.104.0 queste cose leggevano l'elenco dei radar anche ad apparato spento.

Sotto l'SPO-15 c'è l'**indicatore di firma**: una rosa con la vostra firma in banda X per settore di 30° (verde sotto
0,1 m², gialla fino a 2, rossa oltre), con le baie e la torretta di adesso; le tacche bianche sul bordo sono i radar
noti; a destra la firma che mostrate al radar più vicino, lo stato di baie e torretta e le spie RAD, LAS (laser
acceso) e AP (autopilota).

L'SPO-15 copre solo da 4,4 a 10 GHz: non sente il PAR dell'HAWK, il TPS-43E, gli AWACS. Non dice nulla neanche dei radar
che non stanno emettendo verso di voi.

## 6.6 La torretta e il suo prezzo

La torretta parte **rientrata**. `T` la fa uscire o rientrare: servono 4 secondi, e in quei secondi conta già come
fuori. Fuori, la vostra firma verso il basso aumenta, e i radar che vi guardano dal basso vi trovano prima. Fatela
uscire tardi e rientrare appena finito.

## 6.7 La carta di controllo (F3)

`F3` è la carta di tutto il teatro: una carta d'epoca vista dall'alto, 360 × 367 km, con a destra il foglio del piano di volo e il margine,
e in basso la striscia degli strumenti. `F1` torna al cockpit.

![La carta di controllo](../../immagini/tela_960/carta_giorno.png)

*`F3` a tutto il teatro (1.11.0), con un piano di volo.*

**Si muove col mouse.** La **rotella** ingrandisce sul punto che ha sotto: ×1 (734 m per pixel), ×2, ×4, ×8, ×16, ×32 (23 m per pixel); le curve di
livello passano da 500 a 200, 100, 50 e 20 m, e il reticolo da 50 a 10 km. Oltre ×32 una cella dei dati, da 90 m, sarebbe ancora più grande, non più dettagliata. Il
**destro tenuto** sposta la carta. Il tasto **SEGUI L'AEREO** sul margine la tiene su di voi, finché non la spostate. La carta non esce mai dalla
zona dei dati, quindi niente grigio; se ingrandita non vi comprende più, la vostra freccia resta sul bordo, in un quadrato, dalla vostra parte. Il
clic mette o sposta un punto di rotta (capitolo 12, §12.3.1), alla scala e nel posto che state guardando.

Sulla carta trovate:
- lo stesso foglio del briefing (capitolo 12, §12.2): boschi, acqua, abitati, curve, sfumo, autostrade e ferrovie, coi colori più vicini che questa schermata ha;
- le tue annotazioni a matita;
- le **città**, gli **aeroporti**, le **centrali**, le **basi e i reparti**, i **radar e i posti d'ascolto** e i **SAM**, coi segni descritti al capitolo 12, §12.2, in rosso se del Patto, col nome secondo la scala. Sono ciò che l'intelligence sa: di molti reparti si conosce solo la città. Dal nodo 21 ci sono anche le forze della RDT. I radar e i SAM segnati **non vedono e non sparano tutti**: vive sono la batteria di Reiterswiesen e il radar della Wasserkuppe, e, se la missione li accende (§6.3), le batterie di Wildflecken, Schweinfurt, Kitzingen e Flechtdorf e il radar di Mehlingen; dalla 0.82 anche i reparti delle armi NATO (capitolo 10, §10.11), dalla 0.84 le difese del Patto (capitolo 10, §10.13). Vi vedono anche i radar dei centri civili e militari, di qua e di là dal confine, e l'E-3 (§6.4.1; capitolo 12, §12.1.5). I nomi: a tutto il teatro i maggiori, più vicino gli altri. Un nome che finirebbe sopra un altro si salta. Sono i luoghi del 1986, con fonti in `tools/luoghi/`: alcuni sono da verificare, da una parte e dall'altra, e il catalogo lo dice voce per voce;
- i radar, col nome; il quadratino diventa rosso quando quel radar ha la vostra traccia;
- per ogni radar, un cerchio tratteggiato con la distanza a cui vi scoprirebbe con probabilità 0,5 nell'aspetto che
  gli mostrate **adesso**, senza contare il terreno. Virate e lo vedete cambiare;
- la vostra scia e una **X** in ogni punto in cui un radar vi ha scoperti;
- in cerchio e in ippodromo, il percorso del SAU a tratti, con un rombo sul punto scelto (capitolo 3);
- i missili in volo (quadratini rossi) e le vostre bombe (quadratini vuoti); un radar distrutto è «SPENTO»;
- il reticolo ogni 10 km, ogni 50 a tutto il teatro.

Sul margine: la scala, con la sua barra, le curve, la distanza dal limite della zona (capitolo 12, §12.4.1), la legenda e le ultime righe del registro della
missione (sganci, impatti, lanci, danni), scritte intere, a capo.

**Il foglio del piano di volo** (*versione 1.11.0*) sta fra la carta e il margine, a tutto il teatro. Per ogni punto: il nome, la prua per arrivarci, i chilometri, l'ora prevista;
una spunta su quelli passati, il prossimo in un riquadro rosso. In fondo il **profilo del terreno** lungo la rotta: le quote del suolo sotto le tratte, coi punti come righe
rosse tratteggiate e una croce dove siete, alla vostra quota. È la stessa carta che avete a bordo: non mostra ostacoli né dice se una quota è sicura. Quando ingrandite,
la carta prende il posto del foglio; tornando a ×1 il foglio riappare.

La stessa carta, in piccolo e a fosforo verde, è la pagina CART dell'MFD sinistro: da 10 a 80 km di lato (40 all'inizio,
capitolo 2, §2.3.1), nord in alto, i cerchi dei radar, la scia, i missili e lo stato della batteria.

È una vista di prova: serve a capire come funziona la scoperta, in volo. Per l'analisi a volo finito c'è la vista divina del
replay (capitolo 15), con le bolle vere: i cerchi di questa carta ignorano terreno, notch e lobi, le bolle no.
