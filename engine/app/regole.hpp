#pragma once
// Le regole del volo e il dettaglio della grafica (nodo 47). Le regole cambiano la simulazione: di serie sono quelle vere, si cambiano dalle opzioni, valgono dal decollo dopo,
// vanno sul nastro e il debriefing dice che il volo non è standard. La grafica no: si vede subito, e il volo resta uguale.

#include <string>

#include "grafica/immagine.hpp"

namespace prizrak {

// Il passo che la finestra dava alla simulazione fino alla 0.72.6: 16 667 µs interi (Orologio), cioè 0,016667 s e non 1/60.
// Calcolato come allora: 16 667 × 10⁻⁶
inline constexpr double PASSO_FINESTRA_FINO_0726 = 16667.0 * 1e-6;

struct RegoleVolo {
    // l'aereo
    double spinta = 1.0, resistenza = 1.0, consumo = 1.0;   // moltiplicano i valori veri
    double nz_max = 7.0, alfa_max = 24.0;                   // i limiti del fly-by-wire (data/aerei/prizrak/comandi_volo.toml)
    int danni = 0;                 // 0 veri, 1 non ti abbattono, 2 nessuno
    bool schianto = true;          // col suolo e gli ostacoli
    bool guasti_avionica = true;
    int fisiologia = 0;            // il corpo del pilota: 0 vero, 1 solo la vista (mai svenuto), 2 spento
    bool fine_al_punto = false;    // di serie la missione finisce fermi sulla pista; acceso: all'ultimo punto, come prima
    bool ammaraggio = true;        // l'acqua si può toccare. Spento solo per i nastri di prima della 0.66: non si scrive sul nastro
    bool ruote = true;             // il suolo regge le ruote. Spento solo per i nastri di prima della 0.59: non si scrive sul nastro
    bool awacs = true;             // l'E-3 col suo radar (0.72). Spento solo per i nastri di prima. Non si scrive sul nastro
    bool correzioni_072 = true;    // i difetti trovati rileggendo il manuale (0.72.6): luci viste dai civili, radar degli F-4, deriva dal seme della sortita, RSBN che emette. Spento solo per i nastri di prima. Non si scrive sul nastro
    bool correzioni_0727 = true;   // la firma sul bordo fra due righe di una configurazione: ne vale una (0.72.7). Spento solo per i nastri di prima. Non si scrive sul nastro
    bool correzioni_0731 = true;   // i difetti trovati scrivendo il volume 2 (0.73.1): nubi col vento in quota e nella sua direzione, celle e tempo che passa col regime fisso, radar distrutti che non vedono più, bomba nella RDT che non libera le armi NATO, esercizi al giorno del loro file. Spento solo per i nastri di prima. Non si scrive sul nastro
    bool passo_esatto = true;      // la simulazione a 1/60 s esatto (0.72.7). Spento: 16 667 µs, come la finestra fino alla 0.72.6; per i nastri di prima lo decide il replay dai controlli. Non si scrive sul nastro
    bool balistica_073 = true;     // il motore balistico comune (0.73): RK4 a 1/120 s, aria e vento del meteo, eiettore a 4 m/s, tetti, acqua, spolette, KAB di 534 kg. Spento solo per i nastri di prima. Non si scrive sul nastro
    bool effetti_074 = true;       // effetti e danno unificati (0.74): schegge di Gurney e Mott con THOR, sagome a componenti, nube del combustibile-aria, incendiarie, fuoco di Rothermel, secondarie a processo unico, KAB di 145 kg di TNT. Spento solo per i nastri di prima. Non si scrive sul nastro
    bool carico_075 = true;        // il carico di missione (0.75): masse, baricentro e inerzie delle baie, serbatoio di baia, cartucce, getto d'emergenza, interfaccia scelta al decollo. Spento solo per i nastri di prima: carico fisso di 1391 kg e due KAB-500L. Non si scrive sul nastro
    bool aggancio_076 = true;      // aggancio e puntamento (0.76): la catena d'aggancio, il cursore e l'aggancio dall'HUD, la pagina ARMA, ВПУ, ВОЗД.–ЗЕМЛЯ, il grilletto a due scatti e lo sportello in AUTO, ПР e ОТВ, la voce; lo sgancio armato delle bombe libere e frenate; il vento misurato da Doppler e inerziale nell'indice e nel consenso. Spento solo per i nastri di prima: come la 0.75. Non si scrive sul nastro
    bool guidate_077 = true;       // le guidate aria-superficie (0.77): Kh-29T e KAB-500Kr con l'aggancio TV prima del lancio dalla baia aperta, KAB-1500L, Kh-29L con l'aggancio laser prima del lancio, i codici laser, il localizzatore e il modo ПРГ, la Kh-58 con la testa e la memoria, le velocità tarate di Kh-29 e Kh-58. Spento solo per i nastri di prima: come la 0.76. Non si scrive sul nastro
    bool correzioni_0771 = true;   // il cursore dell'HUD si ferma al bordo del vetro, a −11,5°, invece di scendere a −18° dove non si vede (0.77.1). Spento solo per i nastri di prima. Non si scrive sul nastro
    bool sensori_078 = true;       // i sensori passivi aria-aria (0.78): la firma infrarossa degli aerei del mondo, l'IRST sul modello dell'OLS-27, i modi di combattimento vicino ВС, ОПТ, ШЛЕМ e Фи0, l'anello del casco, la lista aria e la pagina ВОЗД., l'interrogazione IFF Parol' che emette. Spento solo per i nastri di prima: ` e / dicono «NON COLLEGATO», come la 0.77. Non si scrive sul nastro
    bool cannone_079 = true;       // il cannone GSh-301 (0.79): la raffica nei tre modi, calore, acqua, pausa, autoaccensione e usura, i proietti nel mondo coi loro effetti, la mira fatta volando il proietto del gioco, lo sportello con resistenza e guasti, il rinculo, la vampata e il rumore, le prove; il grilletto unico. Spento solo per i nastri di prima: il grilletto apre lo sportello e dice «NON COLLEGATO», come la 0.78. Non si scrive sul nastro
    bool radar_080 = true;         // il radar aria-aria sul modello dell'N010 (0.80): scoperta a barre ОБЗ e СНП, inseguimento continuo РНП, АТК, settori e potenza ridotta, l'emissione ascoltata da terra e dagli avvisatori degli aerei, la sorgente «Р» della mira del cannone, i passaggi IRST ↔ radar e casco → radar, il comando PUL, l'IFF PERICOLO, il radar come apparato che si guasta. Spento solo per i nastri di prima: PUL e IFF PERICOLO dicono «NON COLLEGATO», come la 0.79. Non si scrive sul nastro
    bool correzioni_0801 = true;   // la prova dell'ascoltatore che ha sentito il radar di bordo sale al grado 6 quando i secondi in aggancio bastano, anche se l'aveva già identificato in scoperta o nel secondo della presa (0.80.1, D42: fino alla 0.80.0 restava al grado 5, perché una chiave vale una volta sola); e i comandi sull'unità dell'HUD rispondono al clic (prima lì non c'era niente). Spento solo per i nastri di prima. Non si scrive sul nastro
    bool aria_aria_081 = true;     // i missili aria-aria (0.81): R-27R dall'eiettore AKU-470 della baia principale, R-73 e R-60M dal trapezio a rotaia delle laterali (finzione dichiarata), il cercatore che aggancia prima del lancio da IRST, radar, casco e asse (Фи0), le zone di lancio Dр макс, Dр2 макс, Dр мин misurate col missile del gioco, ПР e ОТВ, l'illuminazione del radar per tutto il volo dell'R-27R, l'aereo colpito che cade o resta danneggiato, rottami e missile fra le prove; il bersaglio designato unico e la scansione del radar riferita all'orizzonte. Spento solo per i nastri di prima: i missili aria-aria dicono «NON ANCORA COLLEGATA», come la 0.80. Non si scrive sul nastro
    bool nato_082 = true;          // armi e reazione NATO (0.82): lo schema pace / allerta / guerra del dossier 30 §8.2 (PROPOSTA DI GIOCO) con l'autodifesa immediata del sito colpito e gli altri a WEAPONS TIGHT coi ritardi; i caccia NATO con AIM-9, AIM-7, Sky Flash e cannone, l'avvisatore radar e la reazione al missile visto; Nike Hercules e Patriot; il corto raggio (Roland, Chaparral, Gepard, Vulcan, Stinger, Redeye) e le armi di reparto delle colonne; i radar che tacciono contro la Kh-58; l'illuminatore dell'HAWK che prende l'eco sbagliata; il carro immobilizzato; gli aerei colpiti che cadono o rientrano. Spento solo per i nastri di prima: caccia, difese e colonne fanno quello che facevano alla 0.81. Non si scrive sul nastro
    bool correzioni_0821 = true;   // la guida da terra dei caccia tiene la coppia in aria sulla traccia quando il quadro le cambia numero (prima la pratica moriva, la coppia rientrava e ne decollava un'altra da un'altra base), e non insegue una velocità di traccia impossibile (0.82.1, D52); con questa regola valgono anche le altre correzioni di comportamento della 0.82.1, scritte nel README del motore. Spento solo per i nastri di prima. Non si scrive sul nastro
    bool contromisure_083 = true;  // le contromisure (0.83): bengala e chaff come oggetti del mondo, il cercatore infrarosso che punta il baricentro d'intensità nel suo campo (classi I, II, III), la nube di chaff come eco nella cella dei radar, il disturbatore di bordo che rompe l'aggancio dei radar di tiro in banda (e chi punta la sorgente del disturbo), l'avvisatore di lancio, i programmi del pannello, le contromisure dei caccia NATO, chi le vede fra le prove; e, dalla 0.82.1, la velocità minima di guida dei missili e il soffio con la durata (D56). Spento solo per i nastri di prima: chaff e bengala scalano le cartucce e basta, DISTURBO e PROGR. dicono «NON COLLEGATO», come la 0.82.1. Non si scrive sul nastro
    bool pannelli_0831 = true;     // i comandi dei pannelli stanno dove li mette il riordino delle scritte (0.83.1): alcuni si sono spostati, e i clic stanno sul nastro come punti dello schermo. Spento solo per i nastri di prima: ogni clic cade sul comando che c'era allora (Cockpit::elementi_0830). Non si scrive sul nastro
    bool patto_084 = true;         // difese e armi amiche (0.84): i SAM, il corto raggio e i caccia del Patto con armi vere e traiettoria vera (Buk, Kub, Osa, Krug, S-75, Strela-10, Strela-2M e 3, Igla-1, Shilka, ZU-23-2; R-60M, R-13M e cannone sui MiG), la catena del servizio di pace con Wünsdorf che solo può ordinare il fuoco, la RDT che chiede e si sente dire di no, l'IFF Parol' che blocca il lancio di chi lo sente, il piano della sortita (corridoio, finestra, zona della base) dentro cui nessuno spara, le armi a vista che fuori dal piano decidono con la loro probabilità, il debriefing con chi ha sparato e che cosa non ha funzionato nella protezione. Spento solo per i nastri di prima: le difese del Patto fanno quello che facevano alla 0.83 (un tempo e un esito). Non si scrive sul nastro
    bool segnali_0841 = true;      // i segnali d'intercettazione (0.84.1, dossier 37): le tre fasi dei caccia delle due parti (da dietro; il capo a sinistra, sopra e davanti a non meno di 300 m; il gregario sopra e dietro), la serie 1 «seguimi», la guida al campo, la serie 3 col carrello sopra la pista, la serie 2 quando si lascia; il dondolio del Prizrak non è più «sono dei vostri» ma «capito, eseguo» e vale solo se poi si segue; «non posso» ed «emergenza» con le luci, «campo inadatto» col carrello; il visto e capito; la raffica davanti al muso al posto dei razzi; il caccia col solo contatto radar; il caso inverso; il verbale. Spento solo per i nastri di prima: come la 0.84.0 (tre inversioni, 3 km, sette su dieci). Non si scrive sul nastro
    bool segnali_0842 = true;      // i segnali d'intercettazione, ciò che mancava (0.84.2): il dondolio si riconosce con due inversioni vere, a ritmo, attorno alle ali in piano e senza cambio di prua; le luci con la mediana degli intervalli, e ogni gruppo di luci conta; la cabina dice che cosa ha riconosciuto; chi segue senza rispondere è riferito com'è e la terra ci mette il doppio; il tasto della radio, con l'ascolto di soccorso inserito e un intercettore accanto, risponde su 121,5 (WILCO, CAN NOT, MAYDAY); il Prizrak può fare lui la serie 1 a un altro aereo; di notte il caccia col solo radar ha un tempo per trovare l'aereo spento e un faro che dipende dalla visibilità; il caccia ha una velocità minima e accanto a un aereo più lento fa i circuiti a ippodromo; gli elicotteri del Patto non chiamano su 121,5; «UN CACCIA CI HA VISTO» solo se il pilota può saperlo. Spento solo per i nastri di prima: come la 0.84.1. Non si scrive sul nastro
    bool radio_0843 = true;        // la radio di soccorso sul pannello (0.84.3): la leva SOCCORSO ha tre posizioni (spento, ascolto, ascolto e trasmissione) e un clic gira fra le tre; con la leva su trasmissione il tasto 5 delle manette parla su 121,5, sempre, e in ogni altra posizione sul canale scelto, sempre; la frase la sceglie il gioco e senza un intercettore è MAYDAY; la cabina mostra prima la frase pronta e i segnali riconosciuti su una o due righe. Spento solo per i nastri di prima: la leva a due posizioni e il tasto 5 che risponde su 121,5 solo con un intercettore accanto. Non si scrive sul nastro
    bool conflitto_085 = true;     // il gradino di conflitto (0.85): guerra fredda, crisi, guerra limitata, guerra convenzionale dal foglio della missione ([conflitto]) e dalla scelta sulla scheda degli ordini; dal gradino vengono `guerra`, il pavimento di tensione del volo e il livello dato allo schema NATO e alla catena del Patto, e le cinque missioni d'attacco che erano «in pace» sono di guerra limitata o convenzionale. Spento solo per i nastri di prima: decide il foglio com'era letto alla 0.84.3 (`guerra` e [forze] tensione), e quelle cinque volano in pace. Non si scrive sul nastro
    bool caccia_0850 = true;       // una pratica, una coppia (0.85, D65): quando il quadro perde una traccia e la ritrova con un altro numero, chi guida i caccia la riconosce anche dall'ultimo punto visto e da quanto un aereo può aver volato nel frattempo, non solo tirando dritta l'ultima velocità della traccia, che in quel momento è la meno affidabile. Prima, con un bersaglio in virata, la pratica moriva, la coppia appena decollata rientrava e ne partiva un'altra, fino a quattro volte. Vale per i caccia della NATO e del Patto. Spento solo per i nastri di prima. Non si scrive sul nastro
    bool voto_086 = true;          // il voto e le regole nostre per gradino (0.86, docs/10 §3.4 e §3.6, PROPOSTA DI GIOCO): le penalità cambiano col gradino di conflitto e ognuna porta nel debriefing il nome della regola violata (arma usata senza autorizzazione, bersaglio militare non assegnato, colpo fuori dalla zona delle operazioni, prove che pesano diversamente, finestra mancata, aereo perso oltre il confine); il passaggio di gradino per colpa nostra vale voto 1 e in guerra limitata porta il teatro alla guerra aperta; in crisi la tensione aggiunta pesa una volta e mezza; il debriefing mostra il coefficiente della sortita; il carico di serie in guerra fredda e in crisi non ha armi e la schermata del carico avvisa. Il voto è fuori dall'impronta. Spento solo per i nastri di prima: il voto della 0.85 (in guerra limitata quello della guerra aperta) e il carico dell'ordine a ogni gradino. Non si scrive sul nastro
    bool compiti_087 = true;       // i compiti senza bombe (0.87, docs/10 §5.1 e §5.3, PROPOSTA DI GIOCO): «misura» (tratti prescritti per quota, distanza e aspetto rispetto a un radar, costruiti sulle fasi e sulle misure degli esercizi del nodo 71) e «presenza» (stare su un punto, o tenervi la torretta, per un tempo) come obiettivi di missione accanto alla distruzione; la tabella delle distanze di scoperta nel debriefing, dalle battute dei radar che il volo ha già; le frasi della stazione alla radio dopo ogni tratto; i fogli «Poligono in casa» e «Misura», col piano della sortita che copre tutta la rotta; e per l'autodifesa in aria conta solo il fuoco dell'avversario, non quello dei nostri (D67, decisione dell'utente del 25/11/2026). Spento solo per i nastri di prima: nessun compito, i due fogli non sono offerti, e l'autodifesa della 0.86 (chiunque avesse sparato). Non si scrive sul nastro
    bool comandi_cabina = true;    // POT.RID, REG., il modo del calcolatore e la sequenza dei serbatoi collegati (0.72.4). Spento solo per i nastri di prima. Non si scrive sul nastro
    bool carrello_lungo = true;    // la gamba del dossier, 2,33 m (0.70). Spento solo per i nastri di prima: 2,0 m. Non si scrive sul nastro
    bool partenza_in_volo = false; // di serie si parte dalla base, sulla pista; acceso: già in aria, come prima della 0.59
    bool motori_stadi = true;      // motori, olio e serbatoi a stadi (dossier 27); spento: come prima della 0.58.1
    int struttura = 0;             // 0 realistica, 1 indulgente, 2 indistruttibile (nodo 58)
    double resistenza_struttura = 1.0, fatica = 1.0, velocita_cricche = 1.0, margine_flutter = 1.0;   // la regolazione fine
    // il tempo
    bool vento = true, ghiaccio = true, appannamento = true, scie = true, temporali = true;
    double turbolenza = 1.0;
    // la difesa
    double firma = 1.0;            // moltiplica la firma radar
    double allerta = 1.0;          // moltiplica il tempo con cui la batteria si mette in allerta
    bool altri_siti = false;       // accese anche le altre batterie del teatro
    // il mondo
    double traffico = 1.0;
    double traffico_aereo = 1.0;
    double imprevisti = 1.0;   // moltiplica i tassi di guasti e sinistri del traffico: i veri sono rari
    double traffico_militare = 1.0;   // quanti voli militari nel cielo (nodo 53)
    bool caccia = true;        // chi si alza per una traccia sconosciuta
    bool fuoco_fronte = true, strade_interrotte = true;

    bool operator==(const RegoleVolo&) const = default;
    bool standard() const { return *this == RegoleVolo{}; }
    std::string in_testo() const;                          // righe chiave=valore: va sul nastro e in opzioni.txt
    static RegoleVolo da_testo(const std::string& testo);  // quel che non capisce o è fuori campo resta di serie
    bool leggi_riga(const std::string& chiave, const std::string& valore);
    std::string differenze() const;                        // per il debriefing: che cosa non è quello vero
};

struct OpzioniGrafica {
    double pixel_per_cella = 10.0;   // il terreno: meno pixel, più triangoli da lontano
    double dettaglio_mondo = 1.0;    // case, mezzi e il resto: quanti e fin dove
    bool ombre_modelli = true, ombre_rilievo = true, riflessi = true, bordo_casco = true, pioggia_vetro = true, fps = true;
    bool nubi_piene = true;          // i cumuli col volume
    OpzioniImmagine immagine;        // bordi lisci e tubi d'epoca: solo aspetto
    bool operator==(const OpzioniGrafica&) const = default;
};

}  // namespace prizrak
