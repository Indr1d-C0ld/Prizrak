# 36 — Traffico civile, danno collaterale e «incidenti»: precedenti e proposte

> Ricerca Q10 del catalogo (`docs/09_catalogo_e_percorso.md`, voce F18; tocca E5, E10, E11). Quattro filoni: aerei civili
> colpiti per errore o per scambio d'identità; il traffico civile sulle due Germanie nel 1986; nascondersi nel traffico o
> dietro un aereo civile; incidenti aerei sospetti con persone importanti a bordo. Per ciascuno tiene separati **fatti
> accertati, conclusioni d'inchiesta, ipotesi contese e voci**, e in fondo, separate, le proposte per il gioco.
>
> Compilato il 10/11/2026. È solo ricerca: codice, `data/`, manuale e gli altri documenti non sono stati toccati. Nessuna
> proposta entra nel gioco per il fatto di essere qui: sceglie l'utente.

---

## 0. Come si legge

**Confidenza** come negli altri dossier: **[A]** fonte primaria o due fonti indipendenti concordi; **[M]** una fonte affidabile;
**[B]** fonte debole o conflitto tra fonti. **LEGGENDA** = racconto che circola senza un documento dietro. **PROPOSTA** = scelta
di progetto, mai un fatto. **STIMA**, **CALCOLO** e **DEDUZIONE** = del compilatore.

**Quattro colonne, sempre.** In questo dossier la distinzione che conta è un'altra, e sta in ogni scheda:
**FATTO** (nessuno lo contesta) · **INCHIESTA** (ciò che ha concluso un organo nominato, con data) · **CONTESO** (ipotesi
sostenuta da qualcuno con argomenti, e negata da altri) · **VOCE** (circola, senza riscontro).

**Livello di dettaglio.** Quello di un libro di storia e di un manuale universitario di radar: chi, quando, dove, come nacque
l'errore, come finì. **Niente procedure, niente metodi.** Del filone 4 si riporta solo ciò che scrivono inchieste e storici.

**Rispetto per i morti.** Quasi tutti i casi di questo dossier hanno vittime vere, molte con famiglie che aspettano ancora una
risposta (Ustica, Mbuzini, Ndola). Le proposte del §8 ne tengono conto; il §9 dice che cosa si sconsiglia e perché.

**Come è stata fatta la ricerca.** Quattro sottosessioni di ricerca in rete (italiano, inglese, tedesco, russo, polacco) il
10/11/2026. Ogni fonte è **(L)** se la pagina è stata letta, **(S)** se se ne è visto solo l'estratto nei risultati. La lettura
passa per uno strumento che riassume: **date, numeri e citazioni vanno ricontrollati sull'originale prima di farne testo di
gioco o di manuale**. Molte letture sono voci di Wikipedia: valgono **[M]** e rimandano alle loro fonti. I rapporti ICAO, il
rapporto Fogarty, i rapporti Othman e la sentenza-ordinanza Priore **non sono stati letti in originale**. Nessun file è stato
scaricato nel repository. Nessuna risposta è stata bloccata da filtri.

**Che cosa non si ripete.** Sta già negli altri dossier, e qui si rimanda:
- KAL 007 e Iran Air 655 come «due lezioni per le regole d'ingaggio», coi segni combinati del civile: **14 §1.6**;
- aerovie, settori, geometria e traffico dei corridoi, Interflug, orari: **14 §1.2** e **23 §1–§2**;
- radar civili della RFT, che cosa vede il controllore, sezioni radar: **23 §6.5–6.7**; scia e collisione: **23 §6.11–6.12**;
- lo «shadowing» giudicato mito come tecnica provata, con Ustica, Osirak, Entebbe, MH370: **23 §6.14**;
- sconfinamenti e loro chiusura, Rust, MiG-23 del 1989, Sabena del 1968, scala delle prove: **23 §4.3–4.8**;
- voli di ricognizione nei corridoi, Aeroflot su Boulmer, livree civili su aerei militari: **35 §7**.

**Che cosa il gioco ha già** (`engine/app/traffico_aereo.hpp`): un calendario di voli con orari, rotazioni e ritardi; per ogni
volo il codice del secondario, il transponder che può essere guasto, se risponde agli interrogatori dell'est, se è del Patto;
gli imprevisti (radio persa, motore, medico, nebbia); la deviazione ordinata da un controllore; lo stato «colpito», da cui
l'aereo cade; massa e apertura per la scia; la sezione radar per tipo; i radar civili. **Manca** chi guarda: le tracce, la
correlazione col piano di volo, chi decide (06 §3.3, nodi 82 e 84).

**Sigle delle fonti**: elenco al §11.

---

## 1. Sintesi

1. **Gli abbattimenti per errore hanno una forma sola, che si ripete dal 1955 al 1988.** Un aereo di linea è **dove non
   dovrebbe** (deviazione di rotta, quasi sempre per un guasto o un errore banale di navigazione) oppure è dove deve ma **chi
   guarda aspetta un altro** (un ricognitore, un caccia); l'identificazione a vista avviene di notte o non viene chiesta; i
   segnali d'intercettazione non sono capiti; e l'aereo **vira verso l'uscita**, che viene letta come fuga. In nessuno dei sei
   casi maggiori chi ha sparato voleva un aereo di linea **[A]**.
2. **Il ricognitore vero nei paraggi è la costante più utile al gioco.** Un RC-135 aveva orbitato al largo della Kamčatka ore
   prima del KAL 007 **[A]**; il pilota del KAL 902 fu preso dapprima per un RC-135 **[M]**; il *Vincennes* aspettava un F-14
   **[A]**; gli israeliani temevano una ricognizione su Bir Gifgafa **[M]**. Chi vola di nascosto vicino al traffico civile
   **crea l'aspettativa** che uccide il civile. È esattamente la posizione del Prizrak.
3. **Le conseguenze politiche seguono una scala nota**: negazione, ammissione parziale dopo giorni, risarcimento «a titolo di
   grazia» dopo anni, nessun processo; sanzioni brevi (Aeroflot, 1983: due settimane in mezza Europa); e una regola nuova che
   resta (articolo 3 bis, adottato il 10/5/1984) **[A]**. Nessuno di questi fatti ha portato alla guerra. Ustica mostra
   l'altro esito: **quarantasei anni senza autore**, e un'inchiesta riaperta ancora nell'ottobre 2026 **[A]**.
4. **Sulle due Germanie il confine interno non si attraversa fuori dai corridoi.** I voli occidentali per Schönefeld passano
   dalla Danimarca, Interflug verso ovest dalla Cecoslovacchia **[M]**. Nei corridoi volano solo i tre alleati (e pochi
   altri), fra 7000 e 10 000 piedi; a Tegel passano oltre 4,6 milioni di persone nel 1986 **[M]**. Nella RFT del 1986 le
   quasi-collisioni registrate sono 42, di cui 18 con militari **[A]**.
5. **La fisica dice che due aerei vicini sono una traccia sola, e dice anche quanto vicini.** In distanza la cella è fine
   (da 180 m a 1,5 km secondo l'impulso), in azimut è larga e cresce con la distanza: 2–4 km a 100 km per i radar centimetrici,
   **7–20 km per i radar metrici sovietici** **[M]**. Ma ciò che decide non è il radar: è che la traccia del civile è **già
   correlata**, e nessuno ha ragione di guardarla.
6. **Come tecnica provata, il volo in ombra a un aereo di linea resta senza un solo caso documentato.** Ci sono **accuse
   ufficiali** (Ogarkov 1983, Mosca 2018 e 2020), tutte respinte e poco credibili; c'è un caso solido di **aereo civile usato
   esso stesso come ricognitore** (Il-62 su Boulmer, 1981 **[A]**); e c'è la pratica vera delle formazioni strette per
   sembrare altri aerei *militari* (1967, 1970) **[M]**. Il rischio invece è documentato: un missile che perde il bersaglio
   prende **l'eco più grossa** (Mar Nero, 2001 **[M]**).
7. **Gli incidenti sospetti insegnano che il sospetto non ha bisogno di prove per durare, e che colpisce anche gli innocenti.**
   Ndola: 65 anni, verdetto aperto, e nel 2024 l'ONU dice ancora «plausibile» l'attacco **[A]**. Mbuzini, **19 ottobre 1986**,
   Tu-134 con equipaggio sovietico: due rapporti tecnici opposti, ciascuno utile a chi lo firmò **[A]**. Bahawalpur: accusati
   tutti, processato nessuno. E il rovescio: Puškin 1981, un incidente vero per sovraccarico, e la Flotta del Pacifico messa
   in prontezza al combattimento perché **si pensò subito all'attentato** **[M]**.
8. **Per il teatro e l'anno non c'è un precedente di «incidente» procurato.** Un solo caso con sospetto in Europa centrale
   (Goleniów 1973, due ministri dell'Interno del Patto) **[M]**; nulla per NATO, Bundeswehr o forze sovietiche in Germania.
   Quando un aereo con un capo di Stato è stato davvero attaccato dall'aria (Marocco 1972, Kigali 1994), **si è saputo
   subito che era un attacco** **[A]**. Per il Prizrak la missione coerente è il rovescio: **non essere la spiegazione**.

---

## 2. Filone 1 — Aerei civili colpiti per errore o per scambio d'identità

### 2.1 I sei casi maggiori

Ogni scheda: fatto, come nacque l'errore, inchiesta, conteso, conseguenze.

**El Al 402 — 27/7/1955, presso Petrič, Bulgaria** `[ENW-402]` (L)
- **FATTO [A]**: Constellation 4X-AKC, Londra–Vienna–Istanbul–Tel Aviv; 58 morti. Esce dall'aerovia sulla Jugoslavia, sorvola la
  Bulgaria, è abbattuto da due MiG-15.
- **Come nacque**: deviazione di rotta **mai spiegata**. **CONTESO**: temporali che disturbano il radiofaro (l'equipaggio si
  sarebbe creduto su Skopje), ipotesi respinta dai militari bulgari. I colpi d'avvertimento e la virata verso la Grecia vengono
  da un passo senza fonte **[B]**. L'ordine finale («se sta lasciando il territorio, abbattetelo») è memorialistica bulgara **[M]**.
- **INCHIESTA**: solo bulgara; la squadra israeliana non fu ammessa. La Corte internazionale di giustizia (1959) non entrò nel
  merito per difetto di giurisdizione **[M]** (visto in estratto).
- **Conseguenze**: rifiuto, poi scuse («piloti troppo precipitosi») e, nel 1963, 195 000 dollari per le 22 vittime israeliane
  contro circa 2,5 milioni chiesti **[M]**.

**Libyan Arab Airlines 114 — 21/2/1973, Sinai occupato** `[ENW-114]` (L)
- **FATTO [A]**: Boeing 727 5A-DAH, Tripoli–Bengasi–Il Cairo; 108 morti su 113. Tempesta di sabbia, vento forte da ovest,
  navigazione strumentale: l'equipaggio si crede vicino al Cairo. Due F-4 israeliani lo intercettano; colpi di cannone;
  atterraggio forzato sulle dune.
- **Come nacque**: tre errori sovrapposti. Il comandante (francese) **prende i caccia per MiG egiziani**; quando capisce
  **vira verso ovest**, e la virata è letta come fuga; da terra si teme una ricognizione sulla base di Bir Gifgafa o un attacco
  suicida **[M]**. **CONTESO**: i piloti israeliani dicono di aver fatto segni con le mani e con le ali e d'aver avuto un gesto
  di rifiuto; le registrazioni di cabina non lo sostengono.
- **INCHIESTA**: rapporto ICAO (giugno 1973) e voto di censura contro Israele **[M]**. Verbali del governo israeliano
  desecretati nel 2023: scelta di non assumersi la responsabilità e di non aprire un'inchiesta ufficiale **[M]**.
- **Conseguenze**: «errore di giudizio» (Dayan); risarcimenti alle famiglie; nessuna sanzione.

**Korean Air Lines 902 — 20/4/1978, Carelia** `[ENW-902]` (L, parziale), `[SH-902]` (L, senza bibliografia)
- **FATTO [A]**: Boeing 707 HL7429, Parigi–Anchorage–Seul; 2 morti su 109. Errore di navigazione presso il polo magnetico:
  l'aereo inverte quasi la rotta ed entra sopra la penisola di Kola. Un Su-15 lancia due missili: il secondo porta via circa
  quattro metri d'ala. Atterraggio su un lago ghiacciato. Passeggeri liberati in tre giorni, comandante e navigatore il 29/4.
- **Come nacque [M]/[B]**: il pilota del Su-15, cap. A. Bosov, **lo prende dapprima per un RC-135**; riferisce un segno sulla
  deriva letto come NATO, poi si corregge (caratteri asiatici, il simbolo della compagnia) e prova a dire ai superiori che non è
  una minaccia. Dopo i segnali, l'aereo **vira verso la Finlandia**: pesa sulla decisione. I radar scambiano poi il pezzo d'ala
  che cade per un missile da crociera e fanno decollare un altro caccia.
- **INCHIESTA**: nessuna internazionale; i registratori non furono consegnati.
- **Conseguenze**: confessione e «grazia» secondo la TASS; un conto sovietico di 100 000 dollari mai pagato. Effetti sui
  comandi della difesa aerea sovietica: **non trovati**.
- **Perché conta**: è il precedente diretto del 1983. Cinque anni prima, stessa compagnia, stesso tipo d'errore, stessa
  prima lettura («è un ricognitore»), e stavolta **il pilota aveva visto giusto e non bastò**.

**Itavia 870 — 27/6/1980, Tirreno, presso Ustica** `[ITW-UST]` (L, parziale), `[ENW-870]` (L)
- **FATTO [A]**: DC-9 I-TIGI, Bologna–Palermo, 81 morti, ore 20:59. Relitto recuperato per circa il 96 % (1987 e 1991). Un
  MiG-23 libico è trovato sulla Sila il 18/7/1980.
- **INCHIESTA, e sono molte e discordi**:
  - commissione ministeriale Luzzatti (1981): cedimento strutturale come ipotesi;
  - collegio Blasi (1989–90): si divide nella relazione supplementare del 26/5/1990 **[M]**;
  - collegio Misiti, con F. Taylor (23/7/1994): **bomba** nella toilette posteriore; il giudice la respinge per contraddizioni **[M]**;
  - sentenza-ordinanza Priore (31/8/1999): esclusi bomba e cedimento; abbattimento dentro un'azione militare
    d'intercettazione, autori ignoti; depistaggi **[M]** (formula esatta da verificare sull'originale);
  - processo ai generali: assolti o prescritti (2004), assolti in appello (2005), conferma in Cassazione il 10/1/2007 **[A]**;
  - sede civile: Palermo 2011, Cassazione civile gennaio 2013 (tesi del **missile**), altre condanne dei ministeri fino al
    2020 **[M]**.
- **CONTESO**: bomba contro missile contro quasi-collisione; l'aereo militare nascosto nella scia del DC-9 (23 §6.14). Le
  dichiarazioni di Cossiga (2007 o 2008 secondo la fonte: un caccia francese che mirava a un aereo libico) e di Amato
  (settembre 2023) **sono dichiarazioni, non prove**.
- **VOCE**: la data vera della caduta del MiG; un serbatoio esterno recuperato nel 1992.
- **Stato [A]** `[AVV-25]` (L), `[ILPOST-26]` (L), `[LAPRESSE-26]` (L): la Procura di Roma chiede l'archiviazione nel marzo
  2025 (esclusa la bomba, resta lo scenario di battaglia aerea, rogatorie con risposte incomplete); il 28–30/9/2026 la ritira
  dopo la disponibilità francese a dare documenti; ai primi d'ottobre 2026 il giudice dispone nuove indagini. **Non archiviato.**
- **Perché conta**: è il solo caso in cui **non si sa chi**, e il danno politico viene tutto dal non saperlo. Due sedi di
  giustizia dello stesso Stato hanno dato esiti che non stanno insieme.

**Korean Air Lines 007 — 1/9/1983, presso Moneron** `[ENW-007]` (L, parziale), `[ASF-007]` (L); già in 14 §1.6
- **FATTO [A]**: 747 HL7442, 269 morti; due missili da un Su-15. La deviazione comincia circa dieci minuti dopo il decollo da
  Anchorage e resta su prua costante. Un RC-135 americano aveva orbitato al largo della Kamčatka per una prova missilistica
  attesa; quattro MiG-23 non raggiungono il 747 sulla Kamčatka.
- **INCHIESTA**: ICAO, 2/12/1983: violazione accidentale, autopilota rimasto in modo prua o inerziale non agganciato; senza
  accesso ai dati sovietici. ICAO, giugno 1993, coi registratori e i nastri consegnati nel 1992: conferma; la vicinanza dei
  due aerei a nord-est della Kamčatka «produsse confusione», la difesa aerea **presunse** un RC-135, e non furono fatti sforzi
  esaurienti per identificarlo; la salita di livello chiesta al controllo fu letta come manovra evasiva **[A]** sul contenuto,
  **[M]** sul testo (visto in estratti).
- **Che cosa vide il pilota [M]** (Osipovič, 1991): due file di finestrini e luci lampeggianti; capì che era un aereo grande
  di tipo civile, non lo disse e nessuno glielo chiese; i colpi di cannone erano perforanti, **non traccianti**, dunque
  quasi invisibili; la chiamata sulla frequenza di soccorso non ci fu.
- **CONTESO**: se le tracce dei due aerei si siano davvero confuse sui radar. J. Oberg (1993), dai rapporti militari
  sovietici: mai a meno di circa 150 km, e mai confusi **[B]** (S). Hersh (1986): errore d'identificazione, nessun complotto.
  Pearson (missione deliberata): colpita nel 1992 dal registratore di cabina. Brun (battaglia aerea): marginale.
- **Accusa sovietica** (Ogarkov, 9/9/1983): missione di spionaggio coordinata, con un volo affiancato dei due aerei per una
  decina di minuti **[M]** (S). Respinta. È il primo caso di **accusa ufficiale d'aver usato un civile come copertura** (§4.3).
- **Conseguenze [A]/[M]**: negazione il 1/9, ammissione il 6/9; uffici Aeroflot chiusi negli Stati Uniti, sospensione dei voli
  per due settimane in vari paesi europei (Italia compresa), 60 giorni in Canada; Francia, Grecia, Spagna e Turchia non
  aderiscono; annuncio americano sul GPS (16/9/1983); **articolo 3 bis** della Convenzione di Chicago, adottato il 10/5/1984,
  in vigore solo dal 1/10/1998.

**Iran Air 655 — 3/7/1988, stretto di Hormuz** `[ENW-655]` (L, parziale); già in 14 §1.6
- **FATTO [A]**: Airbus A300 EP-IBU, 290 morti; due missili dall'incrociatore *Vincennes*. L'aereo era nell'aerovia, in salita
  continua, col transponder civile acceso. La nave stava combattendo con motovedette, dentro le acque iraniane.
- **INCHIESTA**: rapporto Fogarty (agosto 1988): un operatore reinterroga **senza spostare la finestra di distanza** e riceve
  un codice militare, probabilmente da un aereo a terra a Bandar Abbas; la traccia diventa «F-14»; al comandante si riferisce
  «in discesa» mentre il sistema registra la salita; è il **«compimento dello scenario»**: si vede ciò che ci si aspetta.
  Rapporto ICAO (dicembre 1988): undici chiamate, sette su frequenza militare che un aereo di linea non ascolta; quelle
  civili davano una velocità che l'equipaggio non poteva riconoscere come sua.
- **CONTESO**: inchieste di stampa del 1992 accusano il rapporto di omissioni.
- **Conseguenze**: rammarico senza ammissione; nel 1996, 131,8 milioni di dollari a titolo di grazia e ritiro della causa
  davanti alla Corte internazionale; una decorazione al comandante nel 1990.

### 2.2 Altri casi, in breve

| Caso | Che cosa accadde | Come nacque l'errore | Come finì | Conf. |
|---|---|---|---|---|
| **Air France, 29/4/1952**, corridoio Francoforte–Berlino | Un C-54 colpito da due MiG-15, due motori spenti, atterra a Tempelhof; nessun morto | Per i sovietici era **fuori dal corridoio** | Protesta; feriti discordi fra le fonti | [M] `[ENW-LIST]` (L), ASN (S) |
| **Il-12 sovietico, 27/7/1953**, giorno dell'armistizio in Corea | Abbattuto da un caccia americano, 21 morti | Scambiato per nordcoreano; luogo conteso | Unico trasporto del blocco orientale abbattuto da occidentali che si sia trovato | [M] (S) |
| **Cathay Pacific VR-HEU, 23/7/1954**, Hainan | DC-4 abbattuto da due caccia cinesi, 10 morti | Scambiato per un aereo nazionalista | **Ammissione, scuse e offerta di risarcimento in tre giorni**; il 26/7 aerei americani abbattono due caccia cinesi durante le ricerche | [M] `[ENW-HEU]` (L) |
| **Aeroflot 902, 30/6/1962**, Krasnojarsk | Tu-104A, 84 morti | Ufficiale: stallo. Un missile d'esercitazione che perde il bersaglio in un temporale: solo fonti non ufficiali | **VOCE.** Già segnalato nel 35 §8.2 come «non usare»: resta tale | [B] `[ENW-AF902]` (L) |
| **Siberia Airlines 1812, 4/10/2001**, Mar Nero | Tu-154M, 78 morti; un S-200 ucraino in esercitazione | Il bersaglio era già stato distrutto da un altro missile; l'S-200 prosegue e aggancia l'aereo circa 250 km più lontano (valutazione americana) | Negazione, poi ammissione «probabile»; ministro rimosso; risarcimenti a titolo di grazia; i tribunali di Kiev negano poi la responsabilità | [A] il fatto, [M] il meccanismo `[ENW-1812]` (L) |
| **Sahara Occidentale, 1985 e 1988** | Un Dornier tedesco di ricerca polare (24/2/1985) e un DC-7 (8/12/1988) colpiti da missili portatili | Scambiati per aerei militari marocchini | — | [M] `[ENW-LIST]` (L) |
| **Finnair 915, 23/12/1987** | Un missile sovietico avrebbe mancato un DC-10 presso le Svalbard | Rivelato decenni dopo | Fuori area, fonte debole | [B] (S) |
| **Air Rhodesia 825 e 827, 1978–79** | Deliberati | — | Solo cenno: non sono errori | [A] |

**Non trovato**: aerei di Interflug, Aeroflot o altri del blocco minacciati da difese NATO in Germania; aerei di linea
intercettati sopra la RFT negli anni '80. **Precedente tedesco** **[M]** `[FISCHER]` (L): 28/3/1961, un Il-18 cecoslovacco cade
fra Norimberga e Ansbach, con proiettili nei motori secondo la fonte, forse preso per bersaglio. Da leggere per intero
prima dell'uso.

### 2.3 Come nasce l'errore: i sette ingredienti

DEDUZIONE dai casi sopra. Quasi mai uno solo.

| # | Ingrediente | Casi |
|---|---|---|
| 1 | **L'aereo è fuori posto** per un errore banale: autopilota nel modo sbagliato, bussola, vento, radiofaro | 1955, 1973, 1978, 1983 |
| 2 | **Chi guarda aspetta un altro**: un ricognitore c'era stato poco prima, o un attacco era temuto | 1973, 1978, 1983, 1988 |
| 3 | **Il secondario non aiuta**: l'interrogatore militare non legge il civile, o legge il codice di un altro | 1983 (sistemi diversi), 1988 (finestra di distanza) |
| 4 | **L'identificazione a vista** è di notte, di coda, o non viene chiesta; e quando c'è non risale la catena | 1978 (visto giusto, ignorato), 1983 |
| 5 | **I segnali non arrivano**: colpi non traccianti, chiamate su frequenze che il civile non ascolta, gesti nel buio | 1973, 1983, 1988 |
| 6 | **La virata verso casa** è letta come fuga, e apre la finestra «ora o mai più» | 1955, 1973, 1978, 1983 |
| 7 | **Regole allargate da un fatto recente** e un comandante che non vuole essere quello che ha lasciato passare | 1983 (dopo il 1978 e i sorvoli del 1983), 1988 (dopo la *Stark*) |

Un ottavo, più raro e più inquietante per il gioco: **l'arma sbaglia da sola**. Nel 2001 nessuno ha scelto il Tu-154.

### 2.4 Le conseguenze: la scala

DEDUZIONE, concorde con 23 §4.7.

| Tempo | Che cosa accade | Casi |
|---|---|---|
| Ore | Silenzio o negazione. Chi ha il radar parla per primo | 1983, 2001 |
| Giorni | Ammissione parziale con la colpa all'altro («spia», «non ha risposto»). **Rara l'ammissione piena e rapida** (Cina 1954) | 1955, 1973, 1983 |
| Settimane | Sanzioni simboliche e brevi; voto di censura all'ICAO; il traffico **non si ferma** | 1973, 1983 |
| Anni | Risarcimenti «a titolo di grazia», senza responsabilità; nessun processo a chi ha sparato | 1963, 1996, 2003 |
| Decenni | Una regola nuova (3 bis); oppure nessuna verità (Ustica) | 1984; 1980–2026 |

**Lezione per l'escalation**: l'abbattimento di un civile **non sale di livello militare**; sale di **costo politico**, e il
costo lo paga chi ha sparato, a meno che riesca a far credere che il civile fosse una copertura. Per questo l'accusa di
«copertura» torna sempre (§4.3).

### 2.5 Come un errore simile può nascere nel nostro teatro nel 1986

DEDUZIONE e STIMA. Non sono scenari scritti: sono catene che il sistema del 06 §3.3 potrà produrre.

**Da noi.**
- Un missile a guida radar o all'infrarosso lanciato contro un caccia che vola vicino a un'aerovia perde il bersaglio e prende
  **l'eco o la sorgente più grossa** (nodo 81; 2001). Un aereo di linea ha 10–100 m² e quattro motori caldi (23 §6.6).
- Il giocatore tira su un contatto che non ha identificato: di notte l'IRST non identifica (23 §6.13), e un trasporto militare
  e uno civile dello stesso tipo sono lo stesso punto caldo. È il caso Osipovič visto da dentro.
- **Senza sparare**: il Prizrak attraversa un'aerovia, un controllore sposta un volo (il gioco ha già `devia`), il volo
  deviato finisce verso la zona d'identificazione. Qui il Prizrak è l'ingrediente 1 di qualcun altro.

**Dalle difese NATO.**
- Una traccia non correlata presso il confine (il Prizrak, visto per pochi giri) mette in allarme una batteria; pochi minuti
  dopo, nello stesso settore, compare un aereo **senza risposta del secondario** (il gioco ha già il transponder guasto e la
  radio persa). Ingredienti 2 e 3 insieme.
- La coppia d'allarme mandata a identificare **noi** trova **lui**. In pace la NATO identifica a vista e non spara (23 §4.6,
  il MiG-23 del 1989): l'esito probabile è un aereo di linea affiancato da due caccia e una storia sui giornali, non un
  abbattimento. **STIMA: in pace il colpo NATO su un civile è l'esito meno probabile**; sale solo ai livelli alti di crisi.
- Un aereo del blocco (Interflug, Aeroflot, LOT) è l'unico che la NATO può prendere per ciò che non è: negli anni '80 la RAF
  ne seguiva centinaia al mese proprio perché alcuni facevano ricognizione (§3.5).

**Dalle difese del Patto, che non sanno che il Prizrak esiste.**
- È il caso più ricco. Il Prizrak **è** una traccia sconosciuta dentro la RDT. La difesa aerea non ha un piano di volo da
  correlare (26, autenticazione) e cerca la spiegazione meno costosa: un aereo uscito dal corridoio sud.
- La regola nota era: non si tocca chi sta nel corridoio, **si spara a chi esce** (35 §7.1, **[M]**, fonte unica). Un volo
  alleato che allarga per un temporale (il gioco ha già la nebbia e la deviazione) proprio mentre il Prizrak ha acceso
  l'allarme è l'ingrediente 1 più il 2.
- Per il Patto l'esito storico più probabile è però **l'intercettazione con colpi d'avvertimento e l'atterraggio forzato**
  (23 §4.5), e nei corridoi, nel 1984, la prudenza politica (23 §4.4). **STIMA: abbattimento raro; incidente diplomatico
  grave, frequente.**

**Da un caccia, dell'una o dell'altra parte.**
- Di notte, di coda, sotto pressione da terra: il 1978 e il 1983 dicono che il pilota può vedere giusto e l'ordine arrivare
  lo stesso. L'IA del pilota e quella del posto comando devono essere **due menti distinte** (06 §3.3), con un canale che
  può perdere il messaggio.
- I colpi d'avvertimento che il civile non vede (munizioni senza traccianti) sono un dettaglio vero, e costa poco.

**Che cosa rende il 1986 diverso dal 1983**: il 3 bis è stato adottato (non ancora in vigore); dopo il 1983 la catena
sovietica è più riluttante a sparare (lo mostrerà Rust nel 1987; 23 §4.4, deduzione **[B]**); nei cieli tedeschi il traffico è
fitto, identificato e parla tutto il tempo. **L'errore nel nostro teatro è meno probabile che sul Pacifico o nel Golfo, e
proprio per questo, se accade, non ha scuse.**

---

## 3. Filone 2 — Il traffico civile sulle due Germanie nel 1986

Solo ciò che completa i dossier 14 e 23. L'anno è sempre detto.

### 3.1 I corridoi di Berlino a metà anni '80

| Dato | Valore | Anno | Fonte | Conf. |
|---|---|---|---|---|
| Passeggeri a Tegel | Oltre 4,6 milioni, +0,8 % sul 1985 | 1986 | `[TSP-87]` (L) | [M] |
| Per confronto | Berlino Ovest circa 4,1 milioni (1982); massimo circa 6,1 milioni (1971) | 1982, 1971 | `[DIW-83]` (L, riassunto) | [M] |
| Quote | Tetto a 10 000 ft; civili fra 7000 e 10 000, militari sotto | anni '80 | `[ENW-COR]` (L), `[PANAM]` (L) | [M]; la ripartizione non viene da fonte primaria |
| Tetto alzato | A volte a 13 000 ft durante esercitazioni sovietiche | — | `[ENW-COR]` (L) | [M] |
| Perché 10 000 ft | Le fonti lette dicono solo che è il limite del 1945; «la quota degli aerei a pistoni» compare solo in estratto | — | — | [B] |
| Effetto | Jet lenti e assetati, in fila dietro i turboelica; preferito il corridoio centrale, più corto | — | `[PANAM]` (L) | [M] |
| Molestie | 20/2/1984: i sovietici annunciano riserve di spazio aereo ai livelli bassi per tutta la lunghezza dei corridoi; protesta alleata, voli invariati (già in 23 §4.4) | 1984 | CIA e FRUS (S) | [M] |
| Totale storico | 733 episodi di molestia registrati dal 1945 al 1990 | — | `[MIGFLUG]` (L), senza fonte del numero | [B] |

**Chi volava** **[M]** `[ENW-TXL]` (L):
- **Pan Am** (circa il 60 % del traffico, **[B]** senza anno): 737-200 dal 1982, A300 su Berlino–Francoforte a metà decennio,
  poi A310; turboelica ATR 42 dal novembre 1987.
- **British Airways**: 737-200 dal 1983 al posto dei BAC 1-11; BAe 748 dal 1986.
- **Air France**: 727-200.
- **Minori**: Dan-Air (748); Tempelhof Airways (linea da Tempelhof dal 1985; date discordi); dal 1987 Berlin European UK e TWA;
  dal 1988 Euroberlin. **Nel 1986 i corridoi sono quasi soltanto Pan Am, British Airways, Air France e Dan-Air.**

**Tre dirottamenti nel 1982, dentro il teatro largo** **[M]** `[PORTA]` (L): aerei polacchi di linea (An-24) portati a
Tempelhof il 12/2, il 30/4 e il 22/11/1982. Nel primo caso l'aereo è affiancato da caccia della RDT e da un aereo sovietico,
finge l'avvicinamento a Schönefeld e poi atterra a ovest; nel secondo è «minacciato» da due caccia sovietici sopra la RDT.
«Almeno sette» casi nei primi anni '80; altri estratti dicono di più. È il caso vero di un civile del blocco **scortato dai
suoi stessi caccia** fino al limite di Berlino, senza che nessuno spari.

**Non trovati**: voli al giorno e movimenti del 1985–86 (la fonte giusta è la statistica federale dei trasporti aerei, vista
solo come indice); il coprifuoco di Tegel negli anni '80; molestie datate fra il 1985 e il 1989.

### 3.2 Il traffico della RDT

| Dato | Valore | Anno | Fonte | Conf. |
|---|---|---|---|---|
| Interflug | 1,446 milioni di passeggeri, 65 linee, 34,2 milioni di km volati | 1985 | `[STJB-86]` (L), statistica ufficiale | [A] |
| Flotta | Il-18, Tu-134/134A, Il-62/62M. **Il Tu-154M arriva solo nel 1989, l'A310 nel giugno 1989** | 1986 | `[ENW-IF]` (L) | [M]; numeri per tipo non trovati |
| Voli interni | Finiti nell'aprile 1980 | — | `[ENW-IF]` (L) | [M] |
| Schönefeld, blocco | Aeroflot (Il-62, Il-86, Tu-134, Tu-154), Balkan, ČSA, LOT, Malév, TAROM, Cubana | orario 1/7/1983 | `[DEPF-83]` (L) | [M] |
| Schönefeld, occidentali e neutrali | KLM (F28), Austrian (DC-9), Finnair (DC-9), THY; e JAT, Syrian, Iraqi, Air Algérie | orario 1/7/1983 | `[DEPF-83]` (L) | [M] |

**Il confine interno non si attraversa fuori dai corridoi** **[M]** `[ENW-IF]` (L): i voli KLM per Schönefeld passano dalla
Danimarca; Interflug verso ovest, a metà anni '80, scende dalla Cecoslovacchia. Lufthansa non ha diritti di sorvolo; voli
Lipsia–RFT solo per la fiera, con permesso speciale. **Conseguenza per il gioco**: sopra Fulda, da est a ovest, **non
dovrebbe passare nessun aereo di linea**; chi lo fa è già un'anomalia, per tutti.

**Chi controlla** **[A]** `[TREMPLER]` (L), testimonianza di un protagonista:
- Gerarchia dello spazio aereo: forze sovietiche, poi NVA, poi aviazione civile. Dal 1978 il controllo civile è un reparto
  dentro Interflug.
- Dal 1978 a Berlino un radar primario polacco (AVIA-D) con un **secondario sovietico (KOREN)**; dal 1980 un sistema con
  calcolatore polacco che presenta dati primari e secondari; un altro AVIA-D presso Dresda negli anni '80. Sedi a Cottbus e
  Neubrandenburg in comune coi militari.
- L'area d'avvicinamento di Schönefeld cade in parte dentro la zona di controllo alleata di Berlino.
- Verso il 1990: circa 600 addetti e circa 300 000 movimenti assistiti l'anno.

### 3.3 Primario, secondario, identificazione: chi vede che cosa

Completa 23 §6.7.

| Chi | Che cosa ha | Che cosa vede di un aereo di linea occidentale | Che cosa vede del Prizrak | Conf. |
|---|---|---|---|---|
| Controllore civile RFT | Primario in banda L, secondario (modi 3/A e C) | Etichetta con codice e quota | Forse un'eco primaria senza quota, se il primario è sullo schermo (23, conflitto C1) | [M] |
| Difesa aerea NATO (centro di controllo) | Radar 3D, interrogatore; i **piani di volo** passati dal controllo civile attraverso un addetto di collegamento | Traccia correlata al piano | Traccia non correlata: identificare con mezzi elettronici, poi **a vista coi caccia** | [M] `[FISCHER]` (L), `[USA-TACS]` (L) |
| Controllore civile RDT | Primario polacco, secondario sovietico | I voli di Schönefeld; i corridoi li gestiscono gli alleati da Berlino | Come sopra | [A] `[TREMPLER]` |
| Difesa aerea del Patto | Radar metrici e centimetrici, quotametri; interrogatore del sistema d'identificazione militare sovietico (a 668 MHz, dodici codici cambiati a ore) | **Nessuna risposta**: un aereo occidentale non porta quel risponditore. È «sconosciuto» salvo ciò che dice il piano di volo | Risposta amica solo se il risponditore è acceso e sul codice giusto (dossier 13 e 26) | [M] `[CRYPTO]` (L) |

**Il nodo**: per un radar militare dell'est un Pan Am nel corridoio e un intruso sono **la stessa cosa sullo schermo**, due echi
senza risposta. A distinguerli è **il posto** (dentro il corridoio, alla quota giusta, all'ora dell'orario) e nient'altro.
Rust, nel 1987, è una traccia senza risposta che riceve prima un numero di bersaglio, poi per errore lo stato di «amico»
**[M]** `[ENW-RUST]` (L). KAL 007 è la stessa struttura con l'esito opposto.

**Gli aerei del blocco portavano il transponder civile occidentale sui voli a ovest?** Coerente con tutto ciò che si è letto
(l'Il-62 del 1981 «spegne il secondario» sopra il Regno Unito), ma **una fonte tecnica diretta non è stata trovata** **[B]**.

**Non trovati**: la «regola dei due minuti» e le categorie di traccia della NATO in Europa, in una fonte consultabile; la
procedura di classificazione delle tracce civili nei sistemi automatizzati del Patto. Piste nel §10.

### 3.4 Quasi-collisioni nella RFT

**[A]** `[BT-12/5111]` (L), dai rapporti annuali dell'ente federale del controllo aereo:

| Anno | Totale | Fra civili | Con militari |
|---|---|---|---|
| 1980 | 50 | 37 | 13 |
| 1981 | 43 | 34 | 9 |
| 1982 | 36 | 19 | 17 |
| 1983 | 48 | 35 | 13 |
| 1984 | 39 | 24 | 15 |
| 1985 | 48 | 34 | 14 |
| **1986** | **42** | **24** | **18** |
| 1987 | 41 | 34 | 7 |
| 1988 | 33 | 28 | 5 |

Per confronto: 317 nel 1972, 107 nel 1979. Un altro atto parlamentare `[BT-11/3785]` (L) dà 247 incontri pericolosi per il
1980–87, di cui 106 con militari: il 106 coincide con la tabella, il 247 è con ogni probabilità un refuso per 347.

**Lettura**: nel 1986 un incontro pericoloso registrato ogni nove giorni circa, e quasi metà coinvolge un militare. **Un
aereo di linea che riferisce un jet militare troppo vicino è routine**, non un allarme: va nel rapporto, quasi sempre a nulla
(23 §6.7). È uno sfondo che protegge il Prizrak e insieme lo minaccia: il rapporto esiste, con ora e posizione.

### 3.5 Aerei civili che guardano

- **Il-62 di Aeroflot su Boulmer, 9/11/1981** **[A]** (già in 35 §7.1; qui la conferma d'una seconda lettura) `[AEROTEL]` (L),
  `[HNN]` (L): discesa non autorizzata da 35 000 a 10 000 ft sotto le nubi sopra un radar della difesa aerea, secondario spento
  durante la manovra, risalita. Nota del ministro della Difesa al primo ministro, dicembre 1981; il ministro degli Esteri
  parla di una «serie» di casi; la RAF seguiva **centinaia di voli al mese** di aerei di linea del Patto.
- **Quadro generale** **[M]** `[AART]` (L, solo introduzione): rotte prescritte lontano dalle basi, deviazioni annotate in
  riepiloghi periodici, la «nube pericolosa» come scusa abituale; **non ogni deviazione era spionaggio**; la regola occidentale:
  intercettare sì, abbattere mai. Un capitolo riguarda la Germania e non è in rete.
- **Non trovati**: casi datati degli anni '80 di LOT, ČSA o Interflug sopra la RFT; casi occidentali inversi oltre ai voli nei
  corridoi (35 §7).

---

## 4. Filone 3 — Nascondersi nel traffico o dietro un aereo civile

### 4.1 La fisica, a livello di manuale

**La cella di risoluzione.** Un radar a impulsi non distingue due bersagli che stanno nello stesso «volume»: in distanza
`ΔR = c·τ/2` (150 m per ogni microsecondo d'impulso; con la compressione d'impulso conta la banda, `c/2B`), di traverso
`≈ R·θ`, con `θ` la larghezza del fascio a metà potenza **[A]** `[RT-CELL]` (S). In distanza la cella è fissa; di traverso
**cresce con la distanza**.

Valori pubblicati per i radar dell'epoca (da schede viste **in estratto**: da ricontrollare) e celle calcolate. CALCOLO:

| Radar | Impulso | Fascio in azimut | Cella in distanza | Cella di traverso a 100 / 200 km |
|---|---|---|---|---|
| AN/TPS-43 (NATO, mobile) | 6,5 µs | 1,1° | 975 m | 1,9 / 3,8 km |
| HIPAR (Nike-Hercules) | 6 µs | 1,2° | 900 m | 2,1 / 4,2 km |
| Radar di scoperta dell'HAWK | 3 µs | non trovato | 450 m | — |
| HADR (difesa aerea RFT) | impulsi compressi, banda non trovata | 1,1–1,7° | — | 1,9–3,0 / 3,8–5,9 km |
| Radar civile RFT (23 §6.5) | 2 µs (risoluzione dichiarata 1000 m) | 1,1° | ~1000 m | 1,9 / 3,8 km |
| P-37 | 1,2 µs | 2° (dato di scheda) | 180 m | 3,5 / 7,0 km |
| P-40 | 2 µs | 1,5° | 300 m | 2,6 / 5,2 km |
| PRV-11 (quotametro) | 1,5–3 µs | 2°; 1,2° in elevazione | 225–450 m | 3,5 / 7,0 km; in quota 2,1 / 4,2 km |
| P-18 (metrico) | 6 µs | 6° | 900 m | 10,5 / 20,9 km |
| P-14 (metrico) | 10 µs | da 4°20' | 1500 m | 7,6 / 15,1 km |
| Radar dell'E-3 | **non trovato** | **non trovato** | — | — |

Fonte: `[RT-KART]` (S), **[M]**; le schede nelle diverse lingue non coincidono sempre.

**Che cosa se ne ricava.**
- Due aerei **uno dietro l'altro** rispetto al radar si separano presto: bastano da qualche centinaio di metri a un
  chilometro e mezzo. Due aerei **affiancati** rispetto al radar restano uno solo fino a chilometri di distanza.
- Poiché in un teatro ci sono molti radar da direzioni diverse, **la geometria buona per uno è cattiva per un altro**: per
  restare una sola eco per tutti bisogna stare dentro la cella più piccola di tutti, cioè **a poche centinaia di metri**.
  Concorda con la stima di Hansman per il caso del 2014 (400–800 m; 23 §6.14).
- I radar metrici sovietici, quelli che vedono meglio un aereo a bassa firma (dossier 01 e 06), sono anche quelli che
  **separano peggio**.
- **In quota** non separa quasi nessuno: un quotametro a 100 km ha una cella di un paio di chilometri. Sopra o sotto di
  qualche centinaio di metri è, per il radar, lo stesso posto.

**Il Doppler** aggiunge una terza misura, la velocità radiale: due bersagli nella stessa cella si separano se cadono in
filtri diversi. Stessa rotta e stessa velocità, stesso filtro **[A]** come principio; **la pagina di Skolnik o di Stimson va
citata dal libro**, non è stata trovata in rete.

**Il secondario.** Un aereo senza transponder, sul solo secondario, **non esiste**; accanto a uno che risponde, il controllore
vede una sola etichetta. Due transponder vicini (dell'ordine di un paio di miglia in distanza obliqua) danno risposte
sovrapposte e non decodificabili: è il difetto per cui è nato il modo S **[A]** `[RT-SSR]` (S), ICAO (S). Conferma moderna:
il 3/3/2014 un Il-20 col transponder spento non è visto né dal controllo civile né dall'anticollisione di bordo di un 737,
ma dal radar militare svedese sì; a evitarlo è il pilota, a occhio, a circa 90 m **[A]** `[AVI-2014]` (L).

**La fusione delle tracce.** A valle del radar, gli inseguitori automatici fondono due tracce parallele e vicine in una, e
faticano a dividerle di nuovo: è un problema classico della letteratura **[A]** (S). Per il 1986 vale a maggior ragione per
gli estrattori dell'epoca e per l'operatore con la matita.

**E soprattutto**: tutto questo riguarda *se si può* separare. Storicamente decide *se qualcuno guarda*. La traccia
dell'aereo di linea è correlata col piano di volo dal primo minuto; un'eco che ogni tanto si sdoppia è, per chi la vede,
un difetto del radar (JAL 1628, 1986: 23 §6.7).

### 4.2 Nascondersi *nel* traffico non è nascondersi *dietro* un aereo

Sono due cose, e la storia ne sostiene una sola.

- **Nel traffico** = essere un'eco fra molte dove un'eco in più non fa notizia: le aree di volo basso della RFT, l'ora di
  punta, il bordo d'un corridoio, la coda d'un'esercitazione. Sostegno: il 40 % di militari ignoti al controllo civile nel
  1968 (23 §6.7), le 42 quasi-collisioni del 1986 (§3.4), Rust che diventa «elicottero di soccorso» e «aereo scuola». **Solido.**
- **Dietro un aereo** = stare dentro la sua cella per chilometri. Sostegno: la fisica sì, la storia no (§4.3).

### 4.3 I casi, veri e presunti

| Caso | Che cosa è | Che cosa regge | Conf. |
|---|---|---|---|
| **KAL 007 e l'RC-135, 1983** | ACCUSA sovietica: i due aerei volarono affiancati, il civile era la copertura | L'RC-135 c'era, ore prima e lontano. L'ICAO nel 1993 parla di **confusione e presunzione**, non di un volo in coppia. Nessuno si nascose dietro nessuno. Che le tracce si siano mai fuse è **conteso** | [A] i fatti; [B] la fusione |
| **Il-20 russo, 17/9/2018**, Siria | ACCUSA ufficiale russa: caccia israeliani «coperti» dietro il ricognitore, abbattuto da un S-200 siriano (15 morti) | L'abbattimento è un fatto. La copertura è **smentita** da Israele e giudicata non credibile dagli analisti (armi lanciate da lontano, tempi che non tornano) | [A] il fatto; [B] l'accusa `[TWZ-IL20]` (L) |
| **A320 Cham Wings, 6/2/2020**, Damasco | ACCUSA russa: pratica «abituale» di farsi scudo dei voli civili | Fatto: un aereo con 172 persone deviato in emergenza durante un attacco. L'accusa non ha riscontro indipendente | [A] il rischio; [B] l'accusa `[AVI-2020]` (L) |
| **Il-62 su Boulmer, 1981** | FATTO: il civile **è** il ricognitore | Documento di governo | [A] (§3.5) |
| **Il-20 e SAS, 2014** | FATTO: un militare invisibile al sistema civile, non «in ombra» a qualcuno | Ambasciatori convocati; Mosca nega | [A] |
| **Formazioni strette per sembrare altri** | PRATICA VERA fra militari: caccia con rotte, quote e apparati d'un altro tipo (Vietnam, 2/1/1967); caccia stretti per sembrare una coppia di ricognitori (Suez, 30/7/1970) | Ingannano sul **tipo e sul numero** di aerei militari. Nessun civile coinvolto | [M] (S) |
| **Ustica, 1980** | IPOTESI giudiziaria (Priore): un militare senza transponder nella scia del DC-9 | Mai confermata da una sentenza; resta l'unica volta in cui un giudice l'ha scritta | [B] (23 §6.14; §2.1) |
| **Entebbe 1976, Osirak 1981, Tunisi 1985** | LEGGENDA | Nessuna fonte letta documenta un aereo di linea usato come schermo. Per Tunisi la versione ufficiale parla di rotta **fuori** dalle aerovie | [M] sull'assenza |
| **Aerei sovietici nelle aerovie atlantiche** | LEGGENDA di forum e di reduci | Nessun documento trovato | [B] |

**Il giudizio del dossier 23 regge**: come tecnica provata è un mito. Si aggiunge una cosa nuova: **l'accusa è storia**. Tre
volte in quarant'anni uno Stato ha detto ufficialmente che l'altro si era nascosto dietro un civile, e tutte e tre le volte
lo ha detto **chi aveva appena abbattuto o quasi abbattuto qualcosa che non doveva**. L'ombra è prima di tutto un argomento
di chi deve giustificarsi.

### 4.4 I rischi

| Rischio | Che cosa dice la storia | Conf. |
|---|---|---|
| **Scia** | Collisione fra un F-104 e l'XB-70 in formazione fotografica (8/6/1966): l'inchiesta indica il vortice d'estremità e la difficoltà di percepire il moto relativo a una ventina di metri. In scia a un bimotore di linea medio, cinque incidenti con 13 morti negli Stati Uniti dal dicembre 1992. Numeri della scia: 23 §6.11 | [A] (S) |
| **Collisione** | Su-27 e P-3 norvegese (13/9/1987), EP-3 e J-8 (1/4/2001): chi si avvicina troppo a un aereo grande e lento lo tocca. Un caso «Tu-16 e P-3 nel 1980» **non esiste**: probabile confusione | [A] (S) |
| **Vista** | Nel 2014 l'Il-20 è stato visto dal pilota del 737, di giorno. Di notte l'equipaggio è cieco a coda e non ha anticollisione (23 §6.14); i passeggeri guardano di lato e in basso. Proteste datate di passeggeri: **non trovate** | [A] il 2014; il resto [M] |
| **Radar meteo di bordo** | Fonti discordi e tutte moderne: è fatto per la pioggia; alcuni apparati sensibili mostrano altri aerei come echi indesiderati. **Per gli apparati degli anni '80 nessuna fonte.** Guarda comunque avanti: chi sta dietro o sotto è fuori dal fascio (22; 23 §6.13) | [B] |
| **Il rapporto** | Un equipaggio che vede un jet vicino lo dice in frequenza e poi lo scrive. Nella RFT del 1986 è routine (§3.4), ma lascia ora e posizione | [A] |
| **Trascinare il civile sotto il fuoco** | Un missile a guida radar segue l'eco più forte nella sua cella; perso il bersaglio, il più grande è l'aereo di linea. Mar Nero 2001 **[M]**; per l'Il-20 del 2018 è l'ipotesi d'un analista militare russo **[M]** `[MEDUZA]` (L). **Chi sta accanto a un aereo di linea non si protegge: sposta il rischio su di lui** | [M] |
| **La politica** | Se scoperta, la cosa non è uno sconfinamento: è aver usato cento passeggeri come schermo. È il solo caso in cui l'accusa falsa del 1983 diventerebbe vera | DEDUZIONE |

### 4.5 Nel nostro teatro

DEDUZIONE.
- **Dove ci sarebbe un civile da seguire?** In rotta sopra la RFT oltre gli 8800 m, cioè fuori dal profilo del Prizrak; nei
  corridoi fra 2100 e 3000 m, in piena vista dei radar di tutti e sotto gli occhi dei voli di ricognizione alleati (35 §7);
  dentro la RDT, i voli di Schönefeld. Da est a ovest sopra il confine interno: **nessuno** (§3.2).
- **Dunque l'ombra non porta oltre il confine.** L'unico civile che attraversa la cortina è nel corridoio, e va a Berlino o
  ne viene: seguendolo si entra nella RFT a 3000 m sopra Fulda, **nel punto più guardato d'Europa**, e ci si deve separare
  proprio lì.
- **Regge, in piccolo, un'altra cosa**: attraversare un'aerovia o un corridoio **nel momento** in cui passa un aereo grande,
  così che per i pochi giri in cui si è visibili l'eco in più cada nella sua cella. Non è seguire: è scegliere l'istante.
  È coerente con la fisica del §4.1 e non chiede di stare vicino a nessuno per più di qualche decina di secondi.

---

## 5. Filone 4 — Incidenti aerei sospetti con persone importanti a bordo

Solo storia: che cosa accertò l'inchiesta, che cosa resta ipotesi, **e come pesò il sospetto**. Niente metodi.

### 5.1 I quattro casi maggiori

**Dag Hammarskjöld — DC-6 SE-BDY, Ndola (Rhodesia del Nord), notte del 17–18/9/1961** `[ENW-NDOLA]` (L), `[DT-24]` (L), ONU (S)
- **FATTO [A]**: l'aereo del segretario generale dell'ONU cade a circa 15 km dalla pista; 16 morti (un superstite vive cinque
  giorni e parla di esplosioni). I soccorsi tardano.
- **INCHIESTA**: commissione tecnica rhodesiana (1961): nessuna traccia di bomba o di attacco, volo troppo basso, causa non
  determinata. Commissione rhodesiana (1962): errore del pilota **[M]**. Commissione ONU (24/4/1962): **nessuna causa
  stabilita**. Commissione privata Hammarskjöld (2013): chiede la riapertura. Pannello ONU (2015): valore «moderato» a nuove
  testimonianze. Giudice Othman per l'ONU: 2019, attacco «plausibile»; 2022, «quasi certo» che esistano informazioni decisive
  non divulgate negli archivi di alcuni Stati; **2024: resta plausibile che un attacco o una minaccia esterna sia stata una
  causa**, con sabotaggio ed errore umano ancora aperti. Mandato rinnovato il 24/12/2024.
- **CONTESO**: un secondo aereo; un pilota mercenario indicato per nome dalla stampa nel 2014; un perito svedese (2013) che
  propende invece per il volo controllato contro il terreno.
- **VOCE**: carte d'una presunta organizzazione sudafricana rese note nel 1998, che Londra giudicò possibile disinformazione.
- **Il peso del sospetto**: 65 anni di accuse a Katanga, Rhodesia, Londra, Washington, Pretoria. Oggi il sospetto si regge
  sul **silenzio d'archivio**: è la mancata collaborazione, non una prova, a tenerlo vivo.

**Lin Biao — Trident n. 256, Öndörkhaan (Mongolia), 13/9/1971** `[ENW-LIN]` (L)
- **FATTO [A]**: l'aereo decolla da Shanhaiguan e cade in Mongolia; 9 morti, fra cui il maresciallo, la moglie e il figlio.
- **INCHIESTA**: versione ufficiale cinese: complotto fallito, fuga verso l'URSS, carburante finito; molti atti distrutti a
  fine anni '70. Rapporto mongolo con esperti sovietici (novembre 1971): **errore del pilota, non fuoco ostile**; l'incendio
  dopo l'urto contraddice il serbatoio vuoto **[M]** (S). I medici sovietici identificano i corpi nel 1972; il risultato resta
  segreto fino ai primi anni '90 **[M]**.
- **CONTESO**: la ricerca giornalistica del 1994 (Hannam e Lawrence) conferma i morti e aggiunge che al momento della
  caduta l'aereo volava **in direzione opposta** all'URSS.
- **VOCE**: abbattimento per ordine di Pechino o per mano sovietica (nessun riscontro); l'uccisione a Pechino in un libro
  anonimo del 1983.
- **Il peso del sospetto**: qui lo usa **il potere**. Il morto diventa il colpevole; oltre mille alti ufficiali epurati in
  un mese; e due Stati nemici tengono lo stesso segreto per vent'anni.

**Samora Machel — Tu-134A-3 C9-CAA, Mbuzini (Sudafrica), 19/10/1986** `[ENW-MACHEL]` (L, parziale)
- **FATTO [A]**: aereo della compagnia mozambicana **con equipaggio sovietico**, di ritorno da un vertice in Zambia. Verso le
  21:10 una virata a destra di circa 37° lo porta fuori rotta; l'avviso di prossimità del suolo suona per 32 secondi senza che
  la discesa s'interrompa; urto a circa 150 m dentro il Sudafrica. 34 morti su 44.
- **INCHIESTA**: commissione Margo (sudafricana con tre membri stranieri; rapporto 2/7/1987): **colpa dell'equipaggio**, sceso
  sotto la quota di sicurezza senza vedere il suolo; la virata dovuta probabilmente alla sintonia sul radiofaro sbagliato
  (uno dello Swaziland invece di quello di Maputo). **Rapporto sovietico**: respinge; quel segnale lì era troppo debole;
  **un radiofaro falso, messo apposta**. Mozambico: gli errori dell'equipaggio non sono la causa prima. Commissione per la
  verità e la riconciliazione (indagine del 1998): **nessuna prova conclusiva in un senso o nell'altro**; il falso radiofaro
  «richiede ulteriore indagine».
- **CONTESO**: tutto il resto. Una confessione del 2003 non trova riscontri. Indagini riaperte nel 2006 e nel 2012; nessun
  esito pubblicato trovato.
- **Il peso del sospetto**: accuse immediate al Sudafrica da molti governi africani, violenze di piazza; nel 1998 Mandela
  parla d'assassinio. **Quarant'anni d'accusa mai provata e mai smentita, con due rapporti tecnici opposti, ciascuno utile a
  chi lo firmò.**
- **Perché conta per noi, e perché va maneggiato con cura**: è dell'**anno del gioco**; l'equipaggio accusato dall'inchiesta
  era **sovietico**; i morti hanno nomi e famiglie. Mostra che Mosca, nel 1986, sapeva benissimo che cosa vuol dire trovarsi
  dalla parte di chi dice «non è stato un incidente» senza poterlo provare. Vedi §9.

**Muhammad Zia ul-Haq — C-130B, Bahawalpur (Pakistan), 17/8/1988** `[ENW-ZIA]` (L)
- **FATTO [A]**: l'aereo presidenziale cade undici minuti dopo il decollo; 30 morti, fra cui il presidente, il capo di stato
  maggiore congiunto, l'ambasciatore americano e un generale americano.
- **INCHIESTA**: commissione dell'aeronautica pakistana (sintesi pubblica d'un rapporto segreto, autunno 1988): esclusa la causa
  meccanica, dunque **«molto probabilmente» un atto criminale**, senza prova conclusiva e senza autori. Linea ufficiosa
  americana: un guasto tipico di quell'aereo. Le due parti **non concordano**; la polizia federale americana, pur competente,
  restò fuori **[M]**. Una seconda commissione non pubblicò le conclusioni.
- **VOCE**: accusati, senza prove, sovietici, afghani, indiani, americani, israeliani, generali pakistani, oppositori interni.
- **Il peso del sospetto**: si sparse su tutti e non colpì nessuno. Nessun processo. Il paese andò alle elezioni tre mesi dopo.

### 5.2 Altri casi, in breve

| Caso | Fatto | Inchiesta | Conteso o voce | Il peso del sospetto | Conf. |
|---|---|---|---|---|---|
| **Sikorski**, Gibilterra, 4/7/1943 | Un Liberator cade al decollo; muore il capo del governo polacco in esilio | Corte RAF 1943: comandi bloccati, causa ignota, sabotaggio escluso. Esumazione 2008–09: lesioni da incidente. Chiusura polacca 2013: prove insufficienti **per confermare o escludere** | Sovietici, britannici, polacchi | Settant'anni di veleno fra alleati | [A] `[ENW-SIK]` (L) |
| **«Kashmir Princess»**, 11/4/1955 | Un aereo indiano noleggiato per la delegazione cinese a Bandung esplode in volo; 16 morti. Il primo ministro cinese non era a bordo | **Attentato accertato**; Hong Kong lo attribuisce a un servizio avversario, il sospetto fugge | Uno storico (1994): Pechino sapeva in anticipo | Il caso accertato: e a bordo c'erano giornalisti e funzionari, non il bersaglio | [A] `[ENW-KP]` (L) |
| **Mattei**, Bascapè, 27/10/1962 | Cade l'aereo del presidente dell'ENI | Archiviato nel 1966 come incidente. Riaperto nel 1994: la richiesta d'archiviazione del 2003 afferma l'attentato, autori ignoti (data della chiusura discorde: 2004 o 2005) | I mandanti | Due verità giudiziarie opposte a quarant'anni di distanza | [M] `[ITW-MAT]` (L, parziale) |
| **Hassan II**, 16/8/1972 | Il 727 del re attaccato da caccia della sua stessa aeronautica; 8 morti, l'aereo atterra | **Attacco deliberato, accertato**: è un colpo di Stato | — | Nessun dubbio dal primo minuto: processi, fucilazioni, un ministro «suicida» | [A] `[ENW-1972]` (L) |
| **Goleniów**, 28/2/1973 | Un An-24 del governo polacco cade in avvicinamento presso Stettino; muoiono i **ministri dell'Interno polacco e cecoslovacco** | Atto segreto: perdita di quota, turbolenza e ghiaccio | Voci di sabotaggio, attribuite a questo o a quel servizio del blocco; nessun riscontro | Censura totale, e perciò voci per cinquant'anni. Vittime: 13 o 18 secondo la fonte | [M] `[INTERIA]` (L) |
| **Puškin**, 7/2/1981 | Un Tu-104 della Marina cade al decollo presso Leningrado: 50 morti, **16 fra ammiragli e generali**, quasi tutto il comando della Flotta del Pacifico | **Accertato**: sovraccarico e carico non fissato | L'attentato fu fra le prime ipotesi | **La Flotta messa in piena prontezza al combattimento**; ipotesi presto scartata; segreto quasi totale, un necrologio in terza pagina | [M] `[RUW-PUSH]` (L) |
| **Roldós** (24/5/1981) e **Torrijos** (31/7/1981) | Due capi di Stato latinoamericani morti in due mesi | Errore dei piloti e maltempo, in tutti e due i casi | Accuse incrociate per decenni; atti dispersi | Due incidenti vicini nel tempo **diventano uno schema**, vero o no | [M] `[ENW-ROL]` `[ENW-TOR]` (L) |
| **Kigali**, 6/4/1994 | L'aereo di due presidenti abbattuto in avvicinamento | **Attacco accertato**; autori contesi fra due inchieste opposte; procedimento francese chiuso nel 2022 | — | Innesca un genocidio | [A] `[ENW-KIG]` (L) |
| **Smolensk**, 10/4/2010 | Cade l'aereo del presidente polacco | Inchiesta russa e polacca concordi: errore dell'equipaggio | Una commissione di parte sostenne l'attentato; revocata nel 2023 | **Il sospetto dura anche con inchieste chiare**, e diventa identità politica | [A] `[ENW-SMO]` (L, parziale) |

**Affini, fuori perimetro** **[M]**: un membro dell'ufficio politico della RDT morto in elicottero in Libia (6/3/1978), coi
tedeschi orientali tenuti lontani dal luogo; il primo ministro portoghese e il ministro della Difesa (4/12/1980): incidente per
i tribunali, attentato per una commissione parlamentare; il primo ministro jugoslavo (18/1/1977).

**In Europa centrale, anni '70–'80, alto ufficiale NATO o del Patto con sospetto documentato: solo Goleniów.** Per forze
sovietiche in Germania, Bundeswehr e comandi NATO: **non trovato**, dopo ricerche in tedesco e in russo. È un dato.

### 5.3 Che cosa insegnano

DEDUZIONE.

1. **Un attacco dall'aria si riconosce.** Dove l'aereo è stato davvero colpito da altri aerei o da missili (1972, 1994) nessuno
   ha mai creduto all'incidente. I casi che restano sospetti sono quelli in cui **non si è trovato nulla**, e il sospetto vive
   di assenze: un registratore non consegnato, un archivio chiuso, un luogo vietato.
2. **Il sospetto non segue le prove: segue il movente e il momento.** A Mbuzini bastò il luogo (150 m dentro il Sudafrica).
   A Puškin bastò l'elenco dei morti.
3. **Colpisce anche chi non c'entra.** A Bahawalpur furono accusati sette soggetti diversi. Chi era nei paraggi, chi aveva
   un motivo, chi tace: tutti candidati.
4. **L'inchiesta di parte non chiude nulla.** Due rapporti opposti (1987) o due giustizie opposte (1966 e 2003) lasciano
   il caso aperto per sempre.
5. **Il segreto è la prima reazione, ed è quella che nutre le voci** (1971, 1973, 1981).
6. **La prima reazione militare a un incidente con molti capi a bordo è l'allerta** (1981). È l'unico punto in cui un
   incidente, vero o no, tocca direttamente la scala dell'escalation.

---

## 6. Dove il desiderio non è sostenuto dai dati

- **«Il Prizrak passa il confine in ombra a un aereo di linea.»** Non c'è l'aereo: nessun volo di linea attraversa il confine
  interno fuori dai corridoi (§3.2), e i corridoi portano nel punto più guardato (§4.5). Nessun precedente.
- **«In ombra non si è visti.»** Per un radar solo, sì. Per molti radar da direzioni diverse, solo a poche centinaia di metri,
  di notte, a vista, in scia. E resta il rapporto dell'equipaggio.
- **«Il civile fa da scudo.»** Al contrario: l'eco più grossa attira il missile che ha perso il bersaglio (§4.4).
- **«Un abbattimento per errore porta alla guerra.»** Nessuno dei casi l'ha fatto. Porta costo politico a chi ha sparato.
- **«Un incidente procurato non lascia sospetti.»** La storia dice il contrario in ogni caso letto: **il sospetto nasce anche
  dagli incidenti veri** (1981, 2010). Non esiste l'esito «nessuno sospetta»; esiste «nessuno può provare».
- **«Nel 1986 in Germania queste cose succedevano.»** Per gli «incidenti» non si è trovato nulla; per gli abbattimenti di
  civili nulla dopo il 1952.

---

## 7. Tabella dei precedenti per il teatro

| Che cosa | Precedente più vicino al teatro e all'anno | Distanza dal 1986 in Germania |
|---|---|---|
| Civile colpito nel corridoio | Air France, 1952 | Stesso luogo, 34 anni prima |
| Civile fuori rotta verso il confine | Sabena, 1968 (23 §4.4) | Stesso luogo, 18 anni |
| Civile del blocco scortato dai suoi caccia fino a Berlino | Dirottamenti polacchi, 1982 | Stesso teatro, 4 anni |
| Scambio col ricognitore | KAL 902 (1978), KAL 007 (1983) | Altro teatro, stessa difesa aerea |
| Arma che sbaglia da sola | Mar Nero, 2001 | Stessa arma d'epoca, 15 anni dopo |
| Civile come ricognitore | Boulmer, 1981 | Stesso avversario, 5 anni |
| Incidente che fa scattare l'allerta | Puškin, 1981 | Stesse forze armate, 5 anni |
| Incidente sospetto con ministri del Patto | Goleniów, 1973 | Teatro vicino, 13 anni |
| Incidente sospetto dell'anno, con sovietici a bordo | Mbuzini, 19/10/1986 | Stesso anno, altro continente |

---

## 8. PROPOSTE per il gioco

Ordinate per **solidità storica** (prima le più solide) e, a parità, per **lavoro** (prima il meno). Forma delle proposte P
del dossier 35. «Coerenza» è il giudizio del compilatore: **solida**, **plausibile**, **stirata**, **sconsigliata**.

### 8.1 Regole (non missioni)

**T1 — «Ogni arma può sbagliare» (il danno collaterale come esito del sistema).** Allarga E5 nel senso di F18 (a). *Che cosa*:
non uno scenario scritto. Tre porte da cui il civile può entrare nel fuoco, per **ogni** arma del mondo e non solo per le
nostre: (1) il cercatore che perde il bersaglio e prende l'eco o la sorgente più grossa nella sua cella (2001); (2) la
traccia sbagliata: il centro che assegna a un'eco non correlata l'identità che si aspetta (1983, 1988); (3) l'identificazione
a vista che non risale la catena (1978). *Usa*: lo stato «colpito» e la caduta dei voli del calendario, le sezioni radar per
tipo, che ci sono; i cercatori del nodo 81; le tracce e le menti dei nodi 82 e 84. *Difficile*: tenere la cosa **rara**: nel
teatro del 1986 la STIMA del §2.5 è che l'esito normale sia l'intercettazione, non il colpo. *Prove*: è un fatto di livello
massimo per chi ha sparato. **Sistemi**: in parte esistono; dipende da 81, 82, 84. **Coerenza: solida.**

**T2 — «La scala del dopo».** *Che cosa*: le conseguenze di un civile colpito seguono la scala del §2.4, non un contatore:
ore di silenzio, chi parla per primo, ammissione o negazione, sanzioni brevi, il traffico che **non si ferma** ma cambia
(quote, scorte, radio più tese), e nel debriefing dei giorni dopo la domanda che conta: **chi viene creduto**. Se a sparare è
stata una difesa che reagiva a noi, il Prizrak non è nominato da nessuno, e proprio per questo la missione è fallita senza
che nessuno lo sappia tranne il comando: carriera chiusa (14 §1.6, punto 3). *Usa*: catena delle prove e dell'escalation
(06 §3.4), debriefing differito (35, P3). **Sistemi**: esistono in gran parte. **Coerenza: solida.**

**T3 — «Il civile ha i suoi segni, e possono mentire».** Completa 14 §1.6. *Che cosa*: per l'IA di **tutti** (e per il
giocatore) l'identità d'un contatto è la somma di posto, quota, orario, risposta del secondario, luci, voce in frequenza,
lampo del radar meteo sulla Beryoza (E10). Ogni segno può mancare per un imprevisto che il calendario ha già (transponder
guasto, radio persa, deviazione per maltempo). Per le difese del Patto un aereo occidentale **non risponde mai**
all'interrogatore: lo distingue solo il posto (§3.3). *Sistemi*: il calendario ha quasi tutto; servono le menti. **Coerenza:
solida.**

**T4 — «Il rapporto del comandante».** *Che cosa*: un equipaggio di linea che vede il Prizrak (o lo sente passare in scia)
lo dice in frequenza e lo scrive. Nella RFT del 1986 è routine: una riga fra le 42 dell'anno. Diventa una prova (livello 5
della scala, testimoni terzi) solo se **coincide** con una traccia o con un allarme. *Usa*: radio procedurali, scala delle
prove. **Sistemi**: esistono. **Coerenza: solida**, dato primario.

### 8.2 Il traffico come copertura

**T5 — «Uno fra molti».** F18 (b). *Scopo*: usare ciò che la storia sostiene davvero: un'eco in più dove le echi ignote
sono normali. *Profilo*: nessuna missione nuova; un **modo di pianificare**: le aree di volo basso nelle ore d'attività, la
coda d'un'esercitazione, l'ora di punta d'un'aerovia, contro la notte vuota in cui ogni eco è l'unica. *Difficile*: il
traffico che copre è anche traffico che vede, e che si scontra. *Fallimento*: una quasi-collisione che finisce in un
rapporto con ora e posizione (T4). **Sistemi**: calendario e traffico militare ci sono; serve l'attenzione dei controllori
legata al carico (23 §6.7). **Coerenza: solida.**

**T6 — «L'istante».** *Scopo*: attraversare un'aerovia o un corridoio nei secondi in cui un aereo grande passa, così che i
pochi giri d'antenna in cui il Prizrak è visibile cadano nella cella d'un'eco già spiegata (§4.5). *Profilo*: il giocatore
legge l'orario e aspetta; non segue nessuno. *Usa*: calendario, modello di scoperta con la **cella di risoluzione** (da
aggiungere: oggi il modello non fonde due echi). *Difficile*: il ritardo dell'aereo atteso; la scia se si passa sotto e
dietro; l'equipaggio. *Prove*: nessuna se riesce. **Sistemi**: serve la fusione delle echi nel radar, lavoro contenuto.
**Coerenza: plausibile** (fisica da manuale; nessun precedente documentato, e lo si dice).

**T7 — «In ombra» (seguire un aereo dentro la sua cella).** F18 (c). *Scopo*: quello che il catalogo chiede. *Che cosa dice
la ricerca*: la fisica lo permette solo a poche centinaia di metri e contro tutti i radar insieme solo di coda; la storia
**non ha un caso**; nel teatro non c'è un aereo che porti oltre il confine. *Se si fa lo stesso*, la forma onesta è questa:
dentro la RDT o lungo un corridoio, per un tratto breve, con tutti i costi veri accesi: scia (23 §6.11), tenuta della
posizione a vista di notte, il momento della separazione in cui **compare un'eco nuova**, il rapporto dell'equipaggio, e
soprattutto T1: se qualcuno spara, il missile sceglie il civile. *Fallimento*: non essere scoperti da soli, ma **essere
scoperti lì**: è l'accusa del 1983 che diventa vera. **Sistemi**: fusione delle echi, scia (i dati ci sono), menti.
**Coerenza: stirata.** Il compilatore la terrebbe come **possibilità del sistema**, non come missione né come consiglio del
briefing.

### 8.3 Eventi del mondo vivo

**T8 — «Fuori corridoio».** *Che cosa*: un volo alleato allarga fuori dal corridoio sud per un temporale, o un aereo di linea
devia verso il confine (Sabena 1968). Le difese del Patto reagiscono come sanno: caccia, affiancamento, segnali. Il Prizrak
non c'entra, ma è in volo, e ogni sua traccia in quei minuti viene attribuita **o al civile o a un complice del civile**.
*Per il giocatore*: sparire finché dura; se è lui ad aver acceso l'allarme (§2.5), sapere che il civile sta pagando per lui.
*Usa*: deviazione e imprevisti del calendario, radio procedurali. **Sistemi**: esistono in parte; servono le menti del
Patto (84). **Coerenza: solida.**

**T9 — «Tempelhof».** *Che cosa*: evento raro sul modello del 1982: un aereo di linea del blocco cambia rotta verso Berlino
Ovest, scortato dai caccia del Patto che non sparano. Radio tese, caccia in volo, attenzione altrove. Va **spostato al 1986
dichiarandolo**: i casi veri sono del 1982. Nessun nome di persone. **Sistemi**: calendario, traffico militare. **Coerenza:
plausibile.**

**T10 — «L'occhio di linea».** Simmetria di Boulmer 1981. *Che cosa*: fra i voli occidentali per Schönefeld o nei corridoi,
qualcuno guarda (35, P10); e fra i voli del blocco verso ovest, qualcuno fa ciò che fece l'Il-62. Per il Prizrak è sfondo: un
aereo di linea amico che scende dove non deve attira i caccia NATO **lontano** o **vicino**, secondo il caso. **Coerenza:
solida** per il fatto, **dichiarata** per il teatro (nessun caso datato sopra la RFT negli anni '80).

### 8.4 Missioni: l'«incidente», e ciò che se ne può fare

Qui il catalogo chiede missioni di neutralizzazione fatte passare per incidente, «al livello di missione». La ricerca porta
a una conclusione che va detta prima delle proposte: **coi mezzi d'un aereo, un incidente non si fabbrica**. Ogni caso in cui
un aereo è stato colpito dall'aria si è saputo subito (§5.3, punto 1). Ciò che la storia offre in abbondanza è altro: **il
sospetto**, anche quando è stato un incidente. Le proposte seguono questa strada.

**T11 — «Non essere la spiegazione».** *Scopo*: è caduto da solo un aereo che conta (un trasporto militare con un comando a
bordo, da una parte o dall'altra: aereo e persone **inventati**). Il Prizrak era in volo nello stesso settore per tutt'altro.
Da quel momento ogni sua traccia è un indizio d'un delitto che non ha commesso. *Profilo*: rientrare senza lasciare altro:
né emissioni, né un'eco che un'inchiesta potrà mettere accanto all'ora dell'urto, né un testimone. *Usa*: tutto ciò che c'è:
Beryoza, localizzatore, autenticazione, catena delle prove. *Difficile*: dopo un incidente così **l'allerta sale da sola**
(Puškin 1981), da tutte e due le parti; le proprie difese cercano un colpevole e non sanno che il Prizrak esiste. *Successo*:
l'inchiesta conclude ciò che è vero. *Fallimento*: una traccia non correlata nel fascicolo: nessuno potrà mai provare nulla,
e nessuno smetterà di crederlo. **Il sospetto è il costo**, esattamente come chiede F18. **Sistemi**: esistono quasi tutti;
l'evento «incidente con allerta» è da costruire. **Coerenza: solida** nella dinamica (§5.3), **finzione dichiarata** nel
caso.

**T12 — «Il fascicolo».** Complemento di T11 e di P3 del dossier 35. *Che cosa*: nel debriefing dei giorni dopo un fatto
grave (T1, T8, T11) il giocatore non legge un punteggio ma **le versioni**: il comunicato dell'una e dell'altra parte, il
rapporto tecnico, quello di minoranza, ciò che dice un terzo. Il suo volo c'è o non c'è secondo le prove lasciate. Modello:
i due rapporti del 1987, senza citarli. **Sistemi**: scala delle prove; testi da scrivere. **Coerenza: solida.**

**T13 — «Scorta che non c'è».** *Scopo*: un aereo con una persona importante **della propria parte** vola di notte dentro la
RDT in un periodo teso; il comando vuole sapere se qualcuno gli si avvicina, senza che l'equipaggio, la difesa aerea o
l'avversario sappiano d'essere guardati. *Profilo*: a distanza, con l'IRST, mai dentro la sua cella (T7 e i suoi rischi sono
il modo di fallire). *Difficile*: le proprie difese vedono un'eco che segue un aereo di Stato. *Fallimento*: essere presi
per la minaccia. **Sistemi**: esistono. **Coerenza: plausibile** (nessun precedente; usa in positivo il materiale del filone
4).

**T14 — «Un aereo non arriva» (la neutralizzazione).** È la proposta che F18 (d) nomina. *Forma minima possibile*: bersaglio
**militare e inventato** (un aereo di collegamento con un ufficiale avversario), mai un aereo di linea, mai un civile, mai un
nome o una data veri; il gioco non rappresenta **come**, giudica soltanto **che cosa resta**: e ciò che resta, per la
lezione del §5.3, è un rottame che parla. L'esito migliore raggiungibile non è «incidente» ma «causa non determinata», con
la scala del §2.4 che parte lo stesso e l'allerta che sale. *Giudizio del compilatore*: **poco plausibile per il 1986** (in
Europa centrale nessun precedente, nemmeno sospetto, fra i due blocchi: §5.2); **contraria alla regola del progetto**
(l'escalation è il fallimento, e questa missione la cerca); e a un passo dal cattivo gusto, perché nell'ottobre di quello
stesso anno morirono davvero 34 persone in un caso che somiglia. **Coerenza: sconsigliata.** Se l'utente la vuole comunque,
la forma sopra è la sola che il compilatore saprebbe difendere, e T11 dice le stesse cose senza chiedere al giocatore di
farlo.

### 8.5 Tabella finale

| # | Nome | Tipo | Solidità storica | Lavoro | Dipende da | Coerenza |
|---|---|---|---|---|---|---|
| T1 | Ogni arma può sbagliare | regola | alta | medio | 81, 82, 84 | solida |
| T2 | La scala del dopo | regola | alta | basso | 06 §3.4 | solida |
| T3 | I segni del civile | regola | alta | medio | 82, 84, E10 | solida |
| T4 | Il rapporto del comandante | regola | alta (dato primario) | basso | radio | solida |
| T5 | Uno fra molti | copertura | alta | basso | carico dei controllori | solida |
| T8 | Fuori corridoio | evento | alta | medio | 84 | solida |
| T10 | L'occhio di linea | evento | alta altrove | basso | G11 | solida / dichiarata |
| T11 | Non essere la spiegazione | missione | alta nella dinamica | medio | evento d'incidente | solida / dichiarata |
| T12 | Il fascicolo | debriefing | alta | basso (testi) | scala delle prove | solida |
| T6 | L'istante | copertura | media (fisica) | medio | fusione delle echi | plausibile |
| T9 | Tempelhof | evento | media (1982, non 1986) | medio | — | plausibile |
| T13 | Scorta che non c'è | missione | bassa | basso | — | plausibile |
| T7 | In ombra | copertura | bassa (nessun caso) | alto | fusione, scia, menti | stirata |
| T14 | Un aereo non arriva | missione | nulla per teatro e anno | alto | — | **sconsigliata** |

---

## 9. Ciò che si sconsiglia, detto apertamente

**Di cattivo gusto rispetto a vittime reali.**
- **Non ricostruire un disastro vero**: né Ustica, né KAL 007, né Mbuzini, né alcun altro, con nomi, marche, date o rotte
  vere. Vale anche per i casi «utili»: Mbuzini è del 1986 e ha un equipaggio sovietico, ed è proprio per questo che va
  lasciato fuori dal gioco. Si può citare nel manuale come storia; non si gioca.
- **Nessun aereo di linea come bersaglio assegnato**, in nessuna missione, nemmeno come prova o esercizio. Il civile colpito
  esiste solo come errore (T1), ed è sempre il fallimento peggiore.
- **Nessuna compagnia vera sul relitto.** Il calendario usa nominativi d'epoca per il traffico vivo; un aereo che cade per
  T1 andrebbe reso senza livrea riconoscibile nel rapporto, o con una compagnia inventata. Da decidere (§10).
- **Niente conto dei morti come punteggio**, e niente premio per chi «la fa franca» dopo un civile colpito.
- **Ustica in particolare**: è una ferita aperta di questo paese, con un'indagine riaperta il mese scorso. Nessun
  riferimento, nemmeno allusivo, in missioni o testi di gioco.

**Poco plausibili per il 1986.**
- **T14**, per le ragioni dette.
- **Un «falso radiofaro» o altro apparato per sviare un aereo**: è l'ipotesi sovietica su Mbuzini, mai provata. Farne un
  apparato del Prizrak sarebbe un pezzo inventato (regola «arma senza invenzioni»), costruito sopra un'accusa non accertata
  e sopra 34 morti veri. **Non proposto.** Tocca E11 (il contenitore inventato di disturbo delle radio civili): la ricerca
  non gli dà nuovi sostegni e ne aggiunge un rischio di tono; si suggerisce di rivalutarlo.
- **T7 come via per passare il confine**: non c'è l'aereo da seguire.
- **Abbattimenti di civili frequenti**: nel teatro, in pace, sarebbero un'esagerazione. Uno in una campagna intera è già
  molto.
- **La NATO che abbatte un Interflug in pace**: nessun precedente; l'esito storico è l'identificazione a vista.

---

## 10. Domande aperte

**Senza fonte, da cercare.**
1. Voli al giorno e movimenti nei corridoi nel 1985–86; quote effettive per vettore; coprifuoco di Tegel (statistica federale
   dei trasporti aerei, serie mensile).
2. La procedura d'identificazione delle tracce nella difesa aerea NATO in Europa (tempi, categorie) e nei sistemi
   automatizzati del Patto. Piste: gli altri volumi di Fischer; i regolamenti dell'NVA al Bundesarchiv.
3. Se e con che apparati gli aerei di linea del blocco rispondessero al secondario occidentale.
4. Larghezza di fascio e impulso del radar dell'E-3 e dei radar dell'HAWK; **tutte le schede radar del §4.1 vanno rilette
   sull'originale**.
5. Che cosa vede un radar meteo di bordo degli anni '80 d'un aereo vicino.
6. Il testo dei rapporti ICAO del 1983 e del 1993 su KAL 007, in particolare sulla distanza minima fra i due aerei.
7. Le conseguenze del 1978 sui comandi della difesa aerea sovietica.
8. Il capitolo sulla Germania di van der Aart; l'Il-18 cecoslovacco del 1961 in Fischer.
9. Flotta di Interflug per tipo nel 1986; sorvoli occidentali della RDT per anno.
10. Lo studio polacco su Goleniów; l'esito delle indagini sudafricane dopo il 2016.

**Da decidere (utente).**
- Se T1 debba poter colpire un volo con nominativo d'epoca vero o solo voli resi anonimi.
- Se T7 resti una possibilità del sistema o diventi una missione.
- Se T14 si scarti (consiglio) o si tenga nella forma minima.
- Se E11 resti nel catalogo.
- Quanto raro: la frequenza massima d'un civile colpito per campagna.

---

## 11. Fonti

**(L)** letta, **(S)** solo estratto. Le voci di Wikipedia valgono **[M]** e rimandano alle proprie fonti.

### 11.1 Lette

| Sigla | Che cos'è | Indirizzo |
|---|---|---|
| `[ENW-402]` | Wikipedia inglese, El Al Flight 402 | https://en.wikipedia.org/wiki/El_Al_Flight_402 |
| `[ENW-114]` | Wikipedia inglese, Libyan Arab Airlines Flight 114 | https://en.wikipedia.org/wiki/Libyan_Arab_Airlines_Flight_114 |
| `[ENW-902]` | Wikipedia inglese, Korean Air Lines Flight 902 (parziale) | https://en.wikipedia.org/wiki/Korean_Air_Lines_Flight_902 |
| `[SH-902]` | Sierra Hotel, sul KAL 902 (senza bibliografia, **[B]**) | https://sierrahotel.net/blogs/news/the-downing-of-korean-air-lines-flight-902 |
| `[ENW-007]` | Wikipedia inglese, Korean Air Lines Flight 007 (parziale) e teorie alternative | https://en.wikipedia.org/wiki/Korean_Air_Lines_Flight_007 ; https://en.wikipedia.org/wiki/Korean_Air_Lines_Flight_007_alternative_theories |
| `[ASF-007]` | Air & Space Forces Magazine, gennaio 2013, su KAL 007 | https://www.airandspaceforces.com/article/0113korean/ |
| `[ENW-655]` | Wikipedia inglese, Iran Air Flight 655 (parziale) | https://en.wikipedia.org/wiki/Iran_Air_Flight_655 |
| `[ENW-870]` `[ITW-UST]` | Wikipedia inglese e italiana su Ustica (la seconda parziale) | https://en.wikipedia.org/wiki/Itavia_Flight_870 ; https://it.wikipedia.org/wiki/Strage_di_Ustica |
| `[AVV-25]` | Avvenire, 5/3/2025, richiesta d'archiviazione | https://www.avvenire.it/politica/ustica-procura-di-roma-chiede-archiviazione-dellultima-inchiesta-sulla-strage_86089 |
| `[ILPOST-26]` | Il Post, 30/9/2026, ritiro della richiesta | https://www.ilpost.it/2026/09/30/ritiro-richiesta-archiviazione-strage-ustica/ |
| `[LAPRESSE-26]` | LaPresse, 2/10/2026, nuove indagini | https://www.lapresse.it/cronaca/2026/10/02/ustica-gip-revoca-richiesta-di-archiviazione-e-dispone-nuove-indagini/ |
| `[ENW-1812]` | Wikipedia inglese, Siberia Airlines Flight 1812 | https://en.wikipedia.org/wiki/Siberia_Airlines_Flight_1812 |
| `[ENW-HEU]` | Wikipedia inglese, DC-4 Cathay Pacific del 1954 | https://en.wikipedia.org/wiki/1954_Cathay_Pacific_Douglas_DC-4_shootdown |
| `[ENW-LIST]` | Wikipedia inglese, elenco degli aerei di linea abbattuti (parziale) | https://en.wikipedia.org/wiki/List_of_airliner_shootdown_incidents |
| `[ENW-AF902]` | Wikipedia inglese, Aeroflot Flight 902 | https://en.wikipedia.org/wiki/Aeroflot_Flight_902 |
| `[ENW-COR]` `[ENW-TXL]` `[ENW-IF]` `[ENW-RUST]` | Wikipedia inglese: corridoi di Berlino, Tegel (parziale), Interflug, Rust | https://en.wikipedia.org/wiki/West_Berlin_Air_Corridor ; https://en.wikipedia.org/wiki/Berlin_Tegel_Airport ; https://en.wikipedia.org/wiki/Interflug ; https://en.wikipedia.org/wiki/Mathias_Rust |
| `[TSP-87]` | Tagesspiegel, cronaca del 15/1/1987 | https://www.tagesspiegel.de/berlin/15-januar-1987-3943744.html |
| `[DIW-83]` | DIW, rapporto settimanale 32/1983 sul traffico aereo di Berlino Ovest (riassunto) | https://www.diw.de/de/diw_01.c.488900.de/publikationen/wochenberichte/1983_32_2/flugverkehr_von_und_nach_berlin__west.html |
| `[DEPF-83]` | departedflights.com, Schönefeld, orario 1/7/1983 | https://www.departedflights.com/SXF83intro.html |
| `[PANAM]` | Pan Am Historical Foundation, «A dangerous game» | https://panam.org/jet-age/a-dangerous-game |
| `[CRANKY]` | Cranky Flier, sul servizio interno tedesco di Pan Am | https://crankyflier.com/2026/07/14/remembering-pan-ams-internal-german-service/ |
| `[MIGFLUG]` | MiGFlug, sui corridoi (**[B]** per i numeri) | https://migflug.com/afterburner/berlin-air-corridors-three-lanes-cold-war-harassment/ |
| `[PORTA]` | Porta Polonica, LOT e Tempelhof | https://www.porta-polonica.de/en/atlas-of-remembrance-places/lot-tempelhof |
| `[STJB-86]` | Annuario statistico della RDT 1986, p. 223 | https://www.gvoon.de/art/dokumente/1986/statistisches-jahrbuch-ddr-1986-1/pdf/statistisches-jahrbuch-ddr-1986-1-seite_223.pdf |
| `[TREMPLER]` | W. Trempler, «35 Jahre zivile Flugsicherung in der DDR», DGLR 2009 | https://www.fzt.haw-hamburg.de/pers/Scholz/dglr/dlrk2009_ohneReview/Papers/121247.pdf |
| `[BT-12/5111]` `[BT-11/3785]` | Bundestag, Drucksachen 12/5111 e 11/3785 | https://dserver.bundestag.de/btd/12/051/1205111.pdf ; https://dserver.bundestag.de/btd/11/037/1103785.pdf |
| `[FISCHER]` | F. W. Fischer, *Tatort Süddeutschland* (pp. 1–8) | https://www.luftfahrt-bibliothek.de/literatur/buch-tatort-sueddeutschland-flugsicherung-im-kalten-krieg.pdf |
| `[CRYPTO]` | Crypto Museum, Kremnij-2 | https://www.cryptomuseum.com/radar/kremnij2/index.htm |
| `[USA-TACS]` | usarmygermany.com, USAFE TACS (già nel 23) | https://www.usarmygermany.com/USAFE%20TACS%202.htm |
| `[AEROTEL]` | aeroTELEGRAPH, Aeroflot e lo spionaggio (già nel 35) | https://www.aerotelegraph.com/sowjetunion-benutzte-aeroflot-fuer-spionage |
| `[HNN]` | History News Network, sullo stesso caso | https://www.hnn.us/article/149917 |
| `[CSM81b]` | Christian Science Monitor, 17/11/1981 | https://csmonitor.com/1981/1117/111715.html |
| `[AART]` | D. van der Aart, *De Spionnen van Aeroflot*, 2018 (introduzione) | https://download.boekhuis.nl/9789402183375_fragm-docb.pdf |
| `[TWZ-IL20]` | The War Zone, sull'accusa russa del 2018 | https://twz.com/23673/russias-claim-that-israeli-f-16s-used-their-doomed-il-20-spy-plane-as-cover-doesnt-add-up |
| `[MEDUZA]` | Meduza, 19/9/2018, un analista militare sull'Il-20 | https://meduza.io/en/feature/2018/09/19/a-military-expert-explains-what-could-have-led-syria-to-shoot-down-a-russian-warplane |
| `[AVI-2020]` `[AVI-2014]` | The Aviationist, 7/2/2020 e 14/12/2014 | https://theaviationist.com/2020/02/07/airbus-a320-with-172-passengers-on-board-nearly-hit-by-syrian-air-defense-during-israeli-raid/ ; https://theaviationist.com/2014/12/14/near-collision-off-sweden |
| `[ENW-NDOLA]` | Wikipedia inglese, incidente di Ndola | https://en.wikipedia.org/wiki/1961_Ndola_Transair_Sweden_DC-6_crash |
| `[DT-24]` | Diplomatic Times, 25/10/2024, sul rapporto ONU | https://diplomatictimes.net/2024/10/25/external-attack-or-threat-a-plausible-cause-of-plane-crash-that-killed-dag-hammarskjold-un-report/ |
| `[ENW-LIN]` | Wikipedia inglese, Lin Biao incident | https://en.wikipedia.org/wiki/Lin_Biao_incident |
| `[ENW-MACHEL]` | Wikipedia inglese, Tu-134 mozambicano del 1986 (parziale) | https://en.wikipedia.org/wiki/1986_Mozambican_Tupolev_Tu-134_crash |
| `[ENW-ZIA]` | Wikipedia inglese, morte di Zia ul-Haq | https://en.wikipedia.org/wiki/Death_of_Muhammad_Zia-ul-Haq |
| `[ENW-SIK]` | Wikipedia inglese, Liberator di Gibilterra | https://en.wikipedia.org/wiki/1943_Gibraltar_Liberator_AL523_crash |
| `[ITW-MAT]` | Wikipedia italiana, caso Mattei (parziale) | https://it.wikipedia.org/wiki/Caso_Mattei |
| `[ENW-KIG]` | Wikipedia inglese, attentato di Kigali | https://en.wikipedia.org/wiki/Assassination_of_Juv%C3%A9nal_Habyarimana_and_Cyprien_Ntaryamira |
| `[ENW-ROL]` `[ENW-TOR]` | Wikipedia inglese, Roldós; Twin Otter panamense del 1981 (voce con avvisi di qualità) | https://en.wikipedia.org/wiki/Jaime_Rold%C3%B3s_Aguilera ; https://en.wikipedia.org/wiki/1981_Panamanian_Air_Force_Twin_Otter_crash |
| `[ENW-1972]` | Wikipedia inglese, tentato colpo di Stato marocchino del 1972 | https://en.wikipedia.org/wiki/1972_Moroccan_coup_attempt |
| `[ENW-KP]` | Wikipedia inglese, Kashmir Princess | https://en.wikipedia.org/wiki/Kashmir_Princess |
| `[RUW-PUSH]` | Wikipedia russa e inglese, Tu-104 di Puškin | https://ru.wikipedia.org/wiki/Катастрофа_Ту-104_в_Пушкине ; https://en.wikipedia.org/wiki/1981_Pushkin_Tu-104_crash |
| `[ENW-SMO]` | Wikipedia inglese, Smolensk (parziale) | https://en.wikipedia.org/wiki/Smolensk_air_disaster |
| `[INTERIA]` | Interia, sull'An-24 di Goleniów | https://geekweek.interia.pl/historia/news-katastrofa-rzadowego-antonowa-co-stalo-sie-w-goleniowie,nId,2857921 |
| — | Wikipedia tedesca, Werner Lamberz; inglese, Camarate 1980 e Džemal Bijedić | https://de.wikipedia.org/wiki/Werner_Lamberz ; https://en.wikipedia.org/wiki/1980_Camarate_air_crash ; https://en.wikipedia.org/wiki/D%C5%BEemal_Bijedi%C4%87 |

### 11.2 Solo dagli estratti di ricerca

- `[RT-CELL]` `[RT-SSR]` `[RT-KART]`: radartutorial.eu, cella di risoluzione, secondario e schede dei radar
  (https://www.radartutorial.eu/01.basics/The%20resolution%20cell.en.html ; https://www.radartutorial.eu/13.ssr/sr13.en.html ;
  schede in https://www.radartutorial.eu/19.kartei/11.ancient/ : karte020 TPS-43, karte042 Oborona, karte047 P-14, karte049
  P-18, karte051 P-37, karte052 P-40, karte055 PRV-11, karte056 PRV-13; HADR in …/02.surv/karte003.en.html; HIPAR in
  …/11.ancient5/karte005.en.html; HAWK in …/11.ancient3/karte078.en.html). **Il sito non si è lasciato leggere: tutti i valori
  del §4.1 vengono da estratti.**
- Rapporto Fogarty (https://apps.dtic.mil/sti/pdfs/ADA203577.pdf); elenco delle parti del 3 bis
  (https://www.icao.int/sites/default/files/secretariat/legal/CurrentListofParties/3bis_EN.pdf); sentenza della Corte
  internazionale del 26/5/1959 (https://www.icj-cij.org/node/103113); JTA sul risarcimento bulgaro
  (https://jta.org/archive/bulgaria-agrees-to-pay-195000-to-israel-for-shot-down-el-al-plane); Newsweek 1992
  (https://www.newsweek.com/sea-lies-200118); perizie su stragi80.it (https://www.stragi80.it/documenti/gi/perizie/009.pdf).
- J. Oberg, 1993, su KAL 007 (https://jamesoberg.com/101993realstorykal.html); copia del sommario ICAO
  (https://hkintexts.histsyn.com/page/1545641); CIA Reading Room su Ogarkov (https://www.cia.gov/readingroom/print/1448905).
- CIA e FRUS sui corridoi nel 1984 (https://www.cia.gov/readingroom/document/cia-rdp90t00114r000800100001-9 ;
  https://history.state.gov/historicaldocuments/frus1981-88v10/d278); statistica federale dei trasporti aerei, dicembre 1986
  (https://www.statistischebibliothek.de/mir/servlets/MCRFileNodeServlet/DEHeft_derivate_00074229/FS-8-6-M-1986-12.pdf).
- Rapporti ONU su Ndola (https://documents.un.org/doc/undoc/gen/n24/238/46/pdf/n2423846.pdf ;
  https://digitallibrary.un.org/record/3992440?ln=en); rapporto mongolo su Lin Biao
  (https://www.scmp.com/news/china/article/2017978/mongolian-report-blames-lin-biao-plane-crash-pilot-error); stampa
  sudafricana su Mbuzini (https://www.dispatchlive.co.za/news/2016-10-17-mozambique-still-seeking-answers-over-machel-crash/);
  Dawn su Bahawalpur (https://www.dawn.com/news/1427540).
- Museo dell'USAF sull'operazione del 2/1/1967
  (https://www.nationalmuseum.af.mil/Visit/Museum-Exhibits/Fact-Sheets/Display/Article/196006/operation-bolo/); Wikipedia
  inglese sull'operazione del 30/7/1970 (https://en.wikipedia.org/wiki/Operation_Rimon_20); FAA sulla scia
  (https://www.faa.gov/sites/faa.gov/files/training_testing/training/wake/11APP4A.PDF); arXiv sulla fusione delle tracce
  (https://arxiv.org/pdf/2308.06326); ASN per vari casi (aviation-safety.net).

### 11.3 Cercate e non raggiunte o non trovate

- radartutorial.eu (errore alla lettura); i rapporti ICAO in originale; il testo integrale della dichiarazione di Ogarkov; la
  nota del ministro britannico del 1981 in originale; lo studio polacco su Goleniów; la pagina del 1952 su Air France.
- Skolnik, *Introduction to Radar Systems*, e Stimson, *Introduction to Airborne Radar*: nessun testo in rete; **vanno citati
  dal libro** per cella di risoluzione e Doppler.
- Tutto ciò che è «non trovato» nelle schede e al §10.

### 11.4 Affermazioni che poggiano su una fonte sola o debole

Da ricontrollare prima di farne testo di gioco o di manuale:
- **tutti i valori d'impulso e di fascio del §4.1**;
- le parole e i ripensamenti del pilota del 1978; l'ordine del 1955; i dettagli del 1973 sui segnali;
- la distanza di 150 km fra RC-135 e KAL 007 (Oberg);
- la ripartizione delle quote nei corridoi e la quota di mercato di Pan Am; i 733 episodi di molestia;
- l'orario di Schönefeld del 1983; i dirottamenti polacchi (date sì, totali no);
- il controllo del traffico della RDT (un solo autore, però protagonista);
- l'Il-18 cecoslovacco del 1961;
- la reazione della Flotta del Pacifico nel 1981 (solo la voce russa); Goleniów (un articolo divulgativo);
- il meccanismo del 2001 (valutazione americana riferita dalla stampa) e del 2018 (un analista);
- le date discordi: Cossiga (2007 o 2008), Cassazione civile su Ustica (23 o 28/1/2013), chiusura del caso Mattei, Torrijos.

### 11.5 Dossier del progetto

06 (§3.3, §3.4, §5, §8.4), 13, 14 (§1.2, §1.6), 22, 23 (§1.5, §2, §4.3–4.8, §6.5–6.14), 26, 35 (§7, §8, P3, P10, P11);
`docs/09_catalogo_e_percorso.md` (E5, E10, E11, F18, Q10, nodi 81, 82, 84); `engine/app/traffico_aereo.hpp`.
