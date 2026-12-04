#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "avvisi_hud.hpp"
#include "doctest.h"
#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// 0.85 (regola conflitto_085, D65): gli avvisi dell'HUD scritti apposta. Qui sta l'INVENTARIO: un esempio per ogni frase che passa per la zona
// degli avvisi (ogni chiamata di `annota` in engine/app, le liste che arrivano dagli altri moduli, gli avvisi che l'HUD scrive da sé), coi
// valori che cambiano presi lunghi e veri dai dati. Per tutti: una o due righe, sedici lettere al più, nessuna vuota, nessuna nel ripiego.
// Chi aggiunge una frase al registro aggiunge qui il suo esempio e in avvisi_hud.cpp la sua riga.
// L'elenco prima/dopo della consegna esce con PRIZRAK_ELENCO_AVVISI=file.md; le istantanee con PRIZRAK_FOTO_AVVISI=cartella.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

struct Gruppo {
    const char* da;                      // da dove viene la frase
    std::vector<const char*> frasi;
};

const std::vector<Gruppo>& inventario() {
    static const std::vector<Gruppo> I = {
        {"volo_hud.cpp (scritti dall'HUD) e la riga dell'Ekran",
         {"KAB SENZA LASER", "BAIE: MEMORIA 8 S", "NUBE: MEMORIA 8 S", "LIMITE: MEMORIA 8 S", "SOVRACCARICO", "ANGOLO CRITICO", "LIMITE ZONA", "TERRA", "ABBATTUTO", "GHIACCIO",
          "LIMITE ZONA: PRUA 045", "FUOCO MOTORE 2", "IDRAULICA PERSA", "MOTORE 2 SPENTO", "UN IMPIANTO IDRAULICO", "PERDITA IDRAULICA 2", "PERDITA DI CARBURANTE", "MOTORE 2 DANNEGGIATO",
          "BAIA BLOCCATA APERTA", "TORRETTA GUASTA", "RIVESTIMENTO DANNEGGIATO", "BATTERIA ESAURITA", "GENERATORI PERSI", "INERZIALE FUORI USO", "CALCOLATORE FUORI USO", "SAU FUORI USO",
          "GENERATORE 2", "RADIOALTIMETRO FUORI USO", "PRESA STATICA A TRATTI", "INERZIALE IN DERIVA"}},
        {"volo_segnali.cpp, volo_comandi.cpp (con le righe corte della 0.84.3)",
         {"SEGNALE: DONDOLIO DELLE ALI", "SEGNALE: NON POSSO ESEGUIRE (LUCI A RITMO REGOLARE)", "SEGNALE: EMERGENZA (LUCI A RITMO IRREGOLARE)",
          "SEGNALE LUCI: RITMO NON CHIARO, RIFARE DOPO UNA PAUSA", "RADIO 121,5: «CAN NOT, CAN NOT» GIÀ DETTO", "RADIO 121,5: MAYDAY, MAYDAY", "RADIO 121,5: CAN NOT, CAN NOT",
          "SEGNALE: «SEGUIMI» (SERIE 1) A UN AEREO MILITARE", "SEGNALE: «SEGUIMI» (SERIE 1) A Boeing 727", "SOCCORSO: SPENTO, IL 121,5 NON SI ASCOLTA",
          "SOCCORSO: ASCOLTO DEL 121,5, INSIEME AL CANALE SCELTO", "SOCCORSO: ASCOLTO E TRASMISSIONE, IL TASTO 5 PARLA SU 121,5"}},
        {"missione.cpp, la stazione dopo ogni tratto d'una misura (0.87)",
         {"POLIGONO: TRATTO 1, NON VISTO DA SNR-75", "POLIGONO: TRATTO 3, SEMPRE IN VISTA DA SNR-75", "POLIGONO: TRATTO 2, IN VISTA FINO A 58 KM DA SNR-75",
          "POLIGONO: TRATTO 1, VISTO A 41 KM DA SNR-75", "POLIGONO: TRATTO 4, VISTO A 118 KM DA P-37", "POLIGONO: TRATTO 2, NON VISTO DA AN/TPS-43E"}},
        {"eventi_teatro.cpp e volo_ordini.cpp: gli ordini in volo del comando, la risposta, la lampada che annulla (0.88)",
         {"GRANIT: 281, RIENTRARE ALLA BASE. AUTENTICO SFIDA 4: 3762", "GRANIT: 281, RIENTRARE ALLA BASE. AUTENTICO SFIDA 0: 0007", "GRANIT: 281, RIENTRARE ALLA BASE. SENZA AUTENTICA",
          "GRANIT: 281, RIENTRARE ALLA BASE… DISTURBATO, L'AUTENTICA NON SI CAPISCE", "GRANIT: 281, ATTENDERE SUL POSTO 3 MINUTI. AUTENTICO SFIDA 9: 9999",
          "GRANIT: 281, ATTENDERE SUL POSTO 4 MINUTI. SENZA AUTENTICA", "GRANIT: 281, ATTENDERE SUL POSTO 2 MINUTI… DISTURBATO, L'AUTENTICA NON SI CAPISCE",
          "GRANIT: 281, PROSEGUIRE. AUTENTICO SFIDA 7: 1203", "GRANIT: 281, PROSEGUIRE. SENZA AUTENTICA", "GRANIT: 281, PROSEGUIRE… DISTURBATO, L'AUTENTICA NON SI CAPISCE",
          "GRANIT: A TUTTI, DISTURBO SULLA RETE. ORDINI SOLO CON L'AUTENTICA", "RADIO: 281, RICEVUTO, ESEGUO", "TORRE: LAMPADA ROSSA A LAMPI, SORTITA ANNULLATA. FERMO, AL RICOVERO"}},
        {"volo_segnali.cpp",
         {"TORRE Erfurt-Bindersleben: VISTO IL PASSAGGIO E IL DONDOLIO. LUCI DI PISTA ACCESE: ATTERRI", "A VISTA: Boeing 727 D-ABKQ, MARCHE LETTE A 280 M",
          "A VISTA: UN Tupolev Tu-134 A 1450 M", "A VISTA: UN Tupolev Tu-134 A 650 M, DI NOTTE SOLO IL TIPO"}},
        {"caccia.cpp, caccia_segnali.cpp (dalla cabina), volo_prova.cpp",
         {"IL CACCIA SI STACCA IN SALITA", "UN CACCIA CI PASSA A SINISTRA, PIÙ VELOCE DI NOI", "UN CACCIA A SINISTRA, A 300 METRI", "UN FARO CI ILLUMINA DA SINISTRA",
          "IL CACCIA CI PASSA SOTTO", "IL CACCIA È PASSATO A DESTRA", "IL CACCIA DAVANTI A SINISTRA DONDOLA LE ALI", "LE LUCI D'UN CACCIA DAVANTI A SINISTRA DONDOLANO E LAMPEGGIANO",
          "IL CACCIA HA IL CARRELLO GIÙ SOPRA LA PISTA", "TRACCIANTI DAVANTI A NOI", "RAZZI DAVANTI A NOI", "UN CACCIA CI HA VISTO", "LANCIO DI MISSILE", "COLPITI DAL CANNONE",
          "COLLISIONE CON BATTLE FLIGHT 2", "COLLISIONE CON LUFTHANSA 4410"}},
        {"volo_nato.cpp",
         {"LANCIO MIM-104A Patriot DA Patriot della Hohe Warte (4-43 ADA, batteria A)", "FUOCO DA Gepard del FlaRgt 5, Fulda · Oerlikon KDA 35 mm (Gepard)", "SCOPPIO MIM-104A Patriot A 380 M",
          "TI AVREBBERO ABBATTUTO", "ABBATTUTO DA MIM-72C Chaparral · Chaparral del 3-61 ADA", "COLPITI: Oerlikon KDA 35 mm (Gepard) · Gepard del FlaRgt 5, Fulda",
          "FIM-92A Stinger: mancato di 35 m", "MIM-14B Nike Hercules: guida persa, mancato di 1240 m", "AIM-9L: mancato", "FUORI USO: Nike di Schöneck (FlaRakBtl 23) (1234 M)",
          "ZONA DELLE OPERAZIONI: DENTRO, REGOLE DI GUERRA", "ZONA DELLE OPERAZIONI: FUORI, REGOLE DI CRISI"}},
        {"volo_patto.cpp",
         {"DIFESE DEL PATTO: ABBATTUTO BATTLE FLIGHT 1", "DIFESE DEL PATTO: COLPITO un aereo della NATO", "A TERRA CI HANNO PRESI PER NEMICI",
          "LANCIO 9M33M3 DA 915° rgt Kub, Ohrdruf (2ª batteria)", "FUOCO DA batteria Shilka, 39ª div., Ohrdruf · 2A7 23 mm (ZSU-23-4 Shilka)", "SCOPPIO 9M32M (Strela-2M) A 120 M",
          "ABBATTUTO DAI NOSTRI: 9M38M1 · 915° rgt Kub, Ohrdruf (2ª batteria)", "COLPITI DAI NOSTRI: 2A7 23 mm (ZSU-23-4 Shilka) · batteria Shilka della NVA, Erfurt",
          "9M313 (Igla-1): mancato di 60 m"}},
        {"volo_prova.cpp (la batteria di prima)",
         {"LANCIO MIM-23B DA HPI della sezione A", "SCOPPIO MIM-23B A 240 M", "ABBATTUTO DA UN MIM-23B", "FUORI USO: HPI della sezione A (1830 M)", "DANNEGGIATO: CWAR",
          "MIM-23B SULL'ECO SBAGLIATA: ABBATTUTO LUFTHANSA 4410", "MIM-23B SULL'ECO SBAGLIATA: DANNEGGIATO BATTLE FLIGHT 2"}},
        {"volo_aria_aria.cpp",
         {"CERCATORE R-73: SPENTO, IL TRAPEZIO RIENTRA", "CERCATORE R-60M: AGGANCIATO · ФИ0", "CERCATORE R-73: AGGANCIATO · LOCALIZZ.", "CERCATORE R-73: AGGANCIATO · CERCATORE",
          "CERCATORE R-60M: PERSO (FUORI CAMPO)", "CERCATORE R-73: PERSO (TRAPEZIO IN MOTO)", "R-27R: SENZA ILLUMINAZIONE (RADAR IN MEMORIA)", "LANCIO NEGATO: ARM. DISINSERITO",
          "LANCIO NEGATO: CARRELLO COMPRESSO", "LANCIO NEGATO: QUOTA SOTTO 300 M", "LANCIO NEGATO: QUOTA SOPRA 20000 M", "LANCIO NEGATO: INCLINATO OLTRE 60°", "LANCIO NEGATO: MACH OLTRE 1,8",
          "LANCIO NEGATO: CARICO OLTRE 5 G", "LANCIO NEGATO: ROLLIO OLTRE 120°/S", "LANCIO NEGATO: NESSUN MISSILE", "LANCIO NEGATO: SERVE РНП", "LANCIO NEGATO: RADAR IN MEMORIA",
          "LANCIO NEGATO: RADAR SPENTO", "LANCIO NEGATO: FUORI ASSE", "LANCIO FUORI ZONA", "TRAPEZIO L1: BLOCCATO, NON ESCE", "TRAPEZIO L2: FUORI, IL CERCATORE GUARDA",
          "LANCIO NEGATO: CERCATORE NON AGGANCIATO (TRAPEZIO DENTRO)", "LANCIO NEGATO: CERCATORE NON AGGANCIATO", "LANCIO R-27R N. 12 · B2 · QUOTA 10000 M · D 24,5 KM · IL RADAR ILLUMINA",
          "LANCIO R-73 N. 3 · L1 · QUOTA 4500 M · D --", "R-73 N. 12: TROPPO LENTO, NON GUIDA PIÙ", "R-60M N. 12: SEGUE UN BENGALA", "R-27R N. 12: BERSAGLIO PERSO (SENZA ILLUMINAZIONE), VA DRITTO",
          "R-73 N. 3: BERSAGLIO PERSO (TROPPO VELOCE), VA DRITTO", "R-27R N. 12: ABBATTUTO BATTLE FLIGHT 1 · A 4,5 M", "R-73 N. 3: ABBATTUTO UN AEREO · A 2,0 M",
          "R-27R N. 12: A SEGNO, DANNEGGIATO E-3 MAGIC · A 11,5 M · NON CADE", "R-73 N. 3: A SEGNO, DANNEGGIATO LIMA ALPHA 1 · A 8,0 M", "R-27R N. 12: A TERRA · MANCATO DI 1450 M",
          "R-73 N. 3: A TERRA", "R-73 N. 3: A TERRA NON ARMATO, INTERO", "R-27R N. 12: AUTODISTRUZIONE · MANCATO DI 320 M", "R-27R N. 12: AUTODISTRUZIONE · MANCATO",
          "R-60M N. 12: FINE DEL VOLO · MANCATO DI 2300 M", "R-60M N. 12: FINE DEL VOLO · MANCATO", "TRAPEZIO L1: RIENTRA, NESSUN LANCIO", "TRAPEZIO L2: BLOCCATO FUORI"}},
        {"volo_guidate.cpp",
         {"AGG. ARMA: CERCATORE LASER, FA DA SÉ", "AGG. ARMA: L'ARMA NON HA CERCATORE TV", "AGG. ARMA: CERCATORE SPENTO", "AGG. ARMA: LA TORRETTA NON HA UN PUNTO",
          "AGG. ARMA: PUNTO AL CERCATORE KAB-500Kr", "CERCATORE Kh-29T: AGGANCIATO", "CERCATORE KAB-500Kr: PERSO (FUORI DALLA BAIA)", "CERCATORE Kh-29T: PERSO (CONTRASTO)",
          "ПРГ: IL RADAR TACE, AGGANCIO PERSO", "LANCIO NEGATO: ARMAMENTO DISINSERITO", "LANCIO NEGATO: CERCATORE NON AGGANCIATO (SERVE IL PUNTO)",
          "LANCIO NEGATO: CERCATORE NON AGGANCIATO (MACCHIA COPERTA)", "LANCIO NEGATO: NESSUN RADAR AGGANCIATO", "LANCIO NEGATO: LA TESTA A' NON COPRE LA BANDA DEL RADAR",
          "LANCIO Kh-58 N. 12 · B2 · QUOTA 10000 M · TESTA A'", "LANCIO Kh-29L N. 12 · B1 · QUOTA 3500 M · K1688", "LANCIO Kh-29T N. 3 · B1 · QUOTA 900 M",
          "Kh-29T N. 12: BERSAGLIO PERSO (CONTRASTO), VA DRITTA", "Kh-58 N. 12: IL RADAR È TORNATO, LO RIPRENDE", "Kh-58 N. 12: IL RADAR TACE, MEMORIA",
          "Kh-58 N. 12: MEMORIA FINITA, VA SULL'ULTIMO PUNTO"}},
        {"volo_puntamento.cpp",
         {"ПРГ: AGGANCIO LASCIATO", "ПРГ: NESSUN RADAR SOTTO IL CURSORE", "ПРГ: AGGANCIATO, BANDA J, ONDA CONTINUA", "ПРГ: AGGANCIATO, BANDA C", "DESIGNATO DALL'HUD: TORRETTA DENTRO",
          "DESIGNAZIONE: IL CURSORE NON TOCCA TERRA", "AGGANCIO: Sottostazione di Großgartach TransnetBW FUORI DAL BRANDEGGIO", "TORRETTA GUASTA: DESIGNATO HPI della sezione A",
          "TORRETTA DENTRO: DESIGNATO Sottostazione presso Francoforte sul Meno", "COMBATTIMENTO VICINO: NON COLLEGATO", "INTERROGAZIONE IFF: NON COLLEGATO",
          "CANNONE: ARMAMENTO DISINSERITO", "CANNONE: CARRELLO COMPRESSO", "CANNONE: VPU SPENTO", "CANNONE: VPU NON ANCORA PRONTO", "CANNONE: SPORTELLO CHIUSO",
          "TIRO DEL CANNONE: NON COLLEGATO", "CANNONE: FUORI USO", "CANNONE: FERMO FINO AL RIENTRO", "CANNONE: NESSUN COLPO", "CANNONE: PAUSA, CANNA CALDA",
          "CANNONE: 12,5 S ALLA PROSSIMA RAFFICA", "SGANCIO NEGATO: ARMAMENTO DISINSERITO", "SGANCIO NEGATO: CARRELLO COMPRESSO",
          "SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO 1234 M", "SGANCIO BetAB-500ShP N. 3 · B1 · QUOTA 250 M"}},
        {"volo_cannone.cpp, volo_mfd.cpp",
         {"SPORTELLO: GHIACCIO, NON SI APRE. RIPROVA", "SPORTELLO BLOCCATO CHIUSO: IL CANNONE NON SPARA", "SPORTELLO BLOCCATO APERTO: FIRMA E RESISTENZA FINO AL RIENTRO",
          "SCHEGGE NELLO SPORTELLO DEL CANNONE", "CANNONE FERMO: TROPPE MANCATE ACCENSIONI", "CANNONE: MANCATA ACCENSIONE, RIARMATO", "CANNONE: NASTRO INCEPPATO, FERMO FINO AL RIENTRO",
          "CANNONE: PAUSA AUTOMATICA DI 12,5 S, CANNA A 100", "CANNONE: ACQUA FINITA", "RAFFICA LUNGA: LE SCOSSE HANNO TOCCATO UN APPARATO", "CANNONE: RAFFICA DI 48 · RESTANO 102 · CANNA 40",
          "GAS DI SPARO NEL MOTORE SINISTRO: POMPAGGIO", "CANNONE: COLPO ESPLOSO IN CAMERA", "SCHEGGE NEL MOTORE SINISTRO", "FUORI USO: BTR-70 · FUOCO AMICO · CANNONE",
          "IMMOBILIZZATO: M113 portamortaio · CANNONE", "DANNEGGIATO: autocisterna Ural-375 · FUOCO AMICO · CANNONE", "DANNEGGIATO: M60A3 · CANNONE", "CANNONE: A SEGNO SU UN AEREO",
          "ABBATTUTO A CANNONATE: BATTLE FLIGHT 2", "CANNONE: DANNEGGIATO LUFTHANSA 4410", "FUORI USO: M113 portamortaio · CANNONE", "ВПУ INSERITO: CANNONE PRONTO TRA 10 S",
          "ВПУ DISINSERITO", "CODICE LASER K1688", "REG: LA LEVA REG. È GIÙ, IL REGISTRATORE È SPENTO"}},
        {"volo_contromisure.cpp, volo_comandi.cpp (contromisure)",
         {"CONTROMISURE: A TERRA I LANCIATORI SONO BLOCCATI", "CONTROMISURE: CARTUCCE FINITE", "BENGALA: TROPPO IN ALTO, NON SI ACCENDE", "CONTROMISURE: PPR 120, PPI 120",
          "CONTROMISURE: PPR 60, PPI 32. I MISSILI NON LE SENTONO ANCORA", "PUSK: LANCIO A SINISTRA", "PUSK: LANCIO IN CODA", "IRST: AGGANCIO PERSO SU UN BENGALA", "PROGRAMMA 2: 1 SALVA",
          "PROGRAMMA 3: 8 SALVE OGNI 0,5 S", "PROGRAMMA 4: 12 SALVE OGNI 0,2 S, E I BENGALA DA SÉ ALL'AVVISO DI LANCIO", "PROGRAMMA 4: 1 SALVA, E I BENGALA DA SÉ ALL'AVVISO DI LANCIO",
          "DISTURBO: SPENTO", "DISTURBO: ATTESA, SI SCALDA E NON EMETTE", "DISTURBO: INGANNO. RIPETE I RADAR DI TIRO IN BANDA: CHI ASCOLTA LO SENTE", "LOCALIZZATORE: SPENTO",
          "LOCALIZZATORE: SOTTOBANDE A' E C", "LOCALIZZATORE: SOTTOBANDA A'", "PROGRAMMA: NON COLLEGATO", "DISTURBO: NON COLLEGATO", "LOCALIZZATORE: NON COLLEGATO"}},
        {"volo_danni.cpp, volo_effetti.cpp, volo_tempo.cpp",
         {"STRADA INTERROTTA", "HANGAR: TETTO FORATO", "HANGAR: SCOPPIO INTERNO, PERSO IL CONTENUTO", "IL FUOCO SI ALLARGA", "ARRIVANO I SOCCORSI", "PILOTA FERITO",
          "INCENDIARIA: STRISCIA DI 180 M, 12 IN FIAMME", "INCENDIARIA: STRISCIA DI 180 M", "IMPATTO KAB N. 12 GUIDATA · A 3 M DAL PUNTO", "IMPATTO FAB-1500 M-54 N. 12 BALISTICA · A 1250 M DAL PUNTO",
          "IMPATTO BetAB-500ShP N. 3 BALISTICA", "IMPATTO KAB-1500L N. 12 GUIDATA", "FUORI USO: autocisterna Ural-375 · FUOCO AMICO", "DANNEGGIATO: M113 portamortaio", "DENTRO LA CELLA",
          "GRANDINE: RIVESTIMENTO DANNEGGIATO"}},
        {"volo_prova.cpp (armi, torretta, danni nel mondo)",
         {"TERMICO: BOMBOLA VUOTA", "TERMICO GUASTO", "FUORI USO: Sottostazione di Kabelübergangsanlage Süd", "FUORI USO: struttura", "FUORI USO: SQUADRA DI RIPARAZIONE",
          "NEL MONDO: 12 CROLLATI, 24 GRAVI, 10 CIVILI, 2 SITI PROTETTI", "NEL MONDO: 3 CROLLATI, 14 GRAVI", "NEL MONDO: 0 CROLLATI, 2 GRAVI, 1 SITI PROTETTI", "BAIA BLOCCATA",
          "LASER IN RAFFREDDAMENTO", "LASER: TORRETTA GUASTA", "LASER: TORRETTA RIENTRATA", "LASER SPENTO: RAFFREDDAMENTO 60 S", "SGANCIO: LA STAZIONE SCELTA È IL CANNONE", "NESSUNA ARMA",
          "SGANCIO: FOTAB-100-80 NON ANCORA COLLEGATA", "SGANCIO: SOLO LA KAB-500L, LE ALTRE ARMI NON SONO COLLEGATE", "SGANCIO NEGATO: QUOTA SOTTO 500 M", "SGANCIO NEGATO: QUOTA SOPRA 12000 M",
          "SGANCIO KAB-500L N. 12 · QUOTA 5000 M · SCARTO +120 M", "SGANCIO KAB-1500L N. 3 · QUOTA 8000 M", "KAB-500Kr N. 12: BATTERIA FINITA, SI PERDE",
          "IMPATTO KAB-1500L N. 12 INERTE: SPOLETTA NON ARMATA", "IMPATTO KAB N. 3 INERTE: SPOLETTA NON ARMATA", "IMPATTO KAB N. 3 BALISTICA · A 85 M DAL PUNTO",
          "DANNEGGIATO: BMP-1 · FUOCO AMICO", "FUORI USO: M60A3", "TORRETTA LIBERA", "INSEGUIMENTO AREA", "AGGANCIO: LA LINEA DI MIRA NON TOCCA TERRA", "GETTO: BAIE VUOTE",
          "GETTO NEGATO: RUOTE A TERRA", "GETTO: COPERCHIO ALZATO, ANCORA UNA VOLTA ENTRO 2 S", "GETTO D'EMERGENZA: 1 ARMA, NON ARMATE", "GETTO D'EMERGENZA: 12 ARMI, NON ARMATE",
          "GETTATA FAB-1500 M-54 DALLA B2", "A TERRA, INERTE: BetAB-500ShP IN ACQUA", "A TERRA, INERTE: FAB-1500 M-54"}},
        {"volo_prova.cpp (a terra, in acqua, il pilota)",
         {"VICINI AL LIMITE DELLA ZONA", "FRENO DI STAZIONAMENTO TIRATO", "FRENO DI STAZIONAMENTO VIA", "IL TAPPO HA CEDUTO: GOMMA A TERRA, ANTERIORE", "GOMMA SCOPPIATA: TROPPO VELOCE, SINISTRA",
          "TORRE: LAMPADA ROSSA, ASPETTA", "TORRE: LAMPADA VERDE, PISTA LIBERA. RADIO MUTA", "PARTITO SENZA IL VERDE DELLA TORRE", "CONTATTO BUONO", "CONTATTO DURO", "CONTATTO MOLTO DURO",
          "L'ALA HA TOCCATO", "LA CODA HA TOCCATO", "URTO COL SUOLO", "URTO CONTRO UN OSTACOLO", "URTO CONTRO UN OSTACOLO: Hattorf, Philippsthal, ALTO 120 M", "GUIDA: Erfurt-Bindersleben", "GUIDA SPENTA", "PIANO FINITO: SI RIENTRA ALLA SOSNA", "TORRE Erfurt-Bindersleben: AUTORIZZATO, VENGA",
          "Frankfurt Rhein-Main: NESSUNA RISPOSTA PER NOI", "PARACADUTE FRENO", "PARACADUTE SGANCIATO", "PARACADUTE STRAPPATO: TROPPO VELOCE", "PANCIA: CONTATTO CATASTROFICO",
          "PANCIA: CONTATTO BUONO", "FUOCO A BORDO: VIA DI LÌ", "IL PILOTA È FERITO", "L'ACQUA L'HA SPEZZATO", "AMMARAGGIO DURO", "AMMARAGGIO", "GALLEGGIA: FUORI, PRIMA CHE AFFONDI",
          "L'AEREO AFFONDA", "SCARICO CHIUSO", "SCARICO: NON COL POSTBRUCIATORE", "SCARICO APERTO", "EIEZIONE: ANCORA UNA VOLTA PER USCIRE", "EIEZIONE", "IN ACQUA",
          "IL PILOTA NON CE L'HA FATTA", "IL PILOTA È A TERRA, FERITO", "IL PILOTA È A TERRA", "IL PILOTA HA PERSO CONOSCENZA: MANCA L'OSSIGENO", "IL PILOTA HA PERSO CONOSCENZA: TROPPI G",
          "IL PILOTA TORNA IN SÉ"}},
        {"volo_radio.cpp, autenticazione.cpp",
         {"RADIO COLPITA: SI SENTE MALE", "RADIO COLPITA: MUTA", "DAL COMANDO: CODICE NUOVO 4821, IL VECCHIO NON VALE", "RICONOSCIUTO A VISTA: IL CACCIA HA CAPITO",
          "AUTENTICAZIONE: CODICE D'EMERGENZA, SFIDA 7", "AUTENTICAZIONE: CODICE DI MISSIONE", "AUTENTICAZIONE: NESSUNA RISPOSTA", "AUTENTICAZIONE: CODICE SBAGLIATO",
          "AUTENTICAZIONE RESPINTA: PER I NOSTRI SEI IGNOTO", "LAMPO SENZA RICHIESTA", "AUTENTICATO: PER MEZZ'ORA SEI DEI NOSTRI"}},
        {"volo_sensori.cpp",
         {"COMBATTIMENTO VICINO: SPENTO", "ВС: FASCIA VERTICALE · IRST SPENTO", "ВС: FASCIA VERTICALE", "ОПТ: CERCHIO SULL'ASSE · IRST SPENTO", "ОПТ: CERCHIO SULL'ASSE",
          "ШЛЕМ: ANELLO DEL CASCO · IRST SPENTO", "ШЛЕМ: ANELLO DEL CASCO", "ФИ0: IL CERCATORE GUARDA SULL'ASSE", "ФИ0: NESSUN CERCATORE", "IFF: SENZA CORRENTE",
          "IFF SPENTO: NESSUNA INTERROGAZIONE", "IFF: INTERROGAZIONE 12 · TRACCE 10 · RISPOSTE 10 · EMETTE", "IRST: AGGANCIO LASCIATO", "ФИ0: IL CERCATORE AGGANCIA DA SÉ, COL TRAPEZIO FUORI",
          "AGGANCIO: IRST SPENTO", "ВС: AGGANCIA DA SOLO NELLA FASCIA", "ШЛЕМ: SOLO NELLE VISTE DI CABINA", "ШЛЕМ: IRST: NON COLLEGATO", "ШЛЕМ: IRST: NON VEDE IN ARIA",
          "AGGANCIO: NESSUNA TRACCIA SOTTO IL CURSORE", "IRST: AGGANCIATO · ШЛЕМ", "IRST: AGGANCIATO", "IRST: NON LO VEDE · AL RADAR", "IRST: NESSUN BERSAGLIO LÌ", "IRST: AGGANCIO PERSO",
          "RADAR: AGGANCIO LASCIATO", "AGGANCIO: RADAR NON PRONTO", "AGGANCIO: NESSUNA TRACCIA SCELTA", "AGGANCIO: LA TRACCIA È FUORI DAL CAMPO DELL'IRST"}},
        {"volo_radar_bordo.cpp",
         {"PUL: NON COLLEGATO", "PUL: RADAR SPENTO", "PUL: ГОТ, RADAR CALDO E ZITTO", "PUL: ГОТ, IL RADAR SI SCALDA, 180 S", "PUL: ИЗЛ, A TERRA NON EMETTE",
          "PUL: ИЗЛ, IL RADAR CERCA ED EMETTE", "PUL: ИЗЛ, EMETTERÀ APPENA CALDO", "IFF: PERICOLO TOLTO", "IFF: PERICOLO INSERITO, MA L'IFF È SPENTO",
          "IFF: PERICOLO, RISPONDE COME AEREO IN EMERGENZA", "RADAR COLPITO: A TRATTI", "RADAR COLPITO: FUORI USO", "RADAR: AGGANCIATO · РНП", "RADAR: NESSUN BERSAGLIO LÌ",
          "RADAR: AGGANCIO PERSO", "RADAR → IRST: IL RADAR TACE", "RADAR → IRST: L'IRST NON LO VEDE", "RADAR: EMETTE · POTENZA RIDOTTA", "RADAR: EMETTE", "RADAR: GUASTO, A TRATTI",
          "RADAR: GUASTO, FUORI USO", "ВС: IL RADAR AGGANCIA DA SOLO NELLA FASCIA", "ВС: COL RADAR SERVE ИЗЛ", "RADAR → IRST: IRST SPENTO", "RADAR → IRST", "IRST → RADAR: RADAR SPENTO",
          "IRST → RADAR: RADAR NON PRONTO", "IRST → RADAR: EMETTE", "PASSAGGIO: NESSUN BERSAGLIO AGGANCIATO", "RADAR: ОБЗ, SCOPERTA", "RADAR: СНП, FINO A 10 TRACCE"}},
        {"volo_bersagli.cpp",
         {"FIX: INERZIALE MUTO", "FIX: CALCOLATORE GUASTO", "FIX: RSBN MUTO", "FIX: NESSUN FARO SUL CANALE 12", "FIX: FARO RSBN NON IN VISTA", "FIX: ARK MUTO", "FIX: FARO ARK NON SI SENTE",
          "FIX ARK: PRIMO RILEVAMENTO, Erfurt-Bindersleben. ORA UN ALTRO FARO", "FIX ARK: I DUE FARI SI INCROCIANO TROPPO POCO", "FIX: NESSUN PUNTO", "FIX RIFIUTATO: 12,5 KM SONO TROPPI",
          "FIX ARK SU Erfurt-Bindersleben E Sosna: CORRETTA DI 1250 M", "FIX SU Sottostazione presso Francoforte sul Meno: CORRETTA DI 380 M", "FIX RSBN: CORRETTA DI 85 M",
          "ASSERVIMENTO: CALCOLATORE GUASTO", "ASSERVIMENTO: NESSUN BERSAGLIO SCELTO", "ASSERVIMENTO: TORRETTA DENTRO", "TORRETTA ASSERVITA: Sottostazione di Großgartach TransnetBW",
          "ID AUTOCISTERNA URAL-375", "ID 286° REGGIMENTO CONTRAEREO DELLA GUARDIA", "PUNTO: NIENTE NELLA FINESTRA", "PUNTO: TROPPO PICCOLO, STRINGI IL CAMPO", "PUNTO: CONTRASTO BASSO",
          "INSEGUIMENTO PUNTO", "MEMORIA FINITA: RIAGGANCIA", "PUNTO PERSO: CONTRASTO BASSO", "SEGNA: LA LINEA DI MIRA NON TOCCA TERRA", "SEGNATO S12"}},
        {"volo_rotta.cpp",
         {"ROTTA: TROPPI PUNTI", "ROTTA: NUOVO PUNTO P12", "ROTTA: TOLTO IL PUNTO P12", "ROTTA: QUEL PUNTO NON SI SPOSTA", "ROTTA: SPOSTATO IL PUNTO INGRESSO NORD",
          "ROTTA: TROPPO VICINO AL LIMITE DELLA ZONA", "ROTTA: DIRETTI AL PUNTO INGRESSO NORD", "IPPODROMO SPENTO", "CIRCUITAZIONE SPENTA", "CIRCUITAZIONE: NESSUN PUNTO",
          "CIRCUITAZIONE SU PUNTO GUARDATO", "CIRCUITAZIONE SU INGRESSO NORD DEL CORRIDOIO", "IPPODROMO: FUORI DALLA ZONA", "IPPODROMO", "RELYEF: RADIOALTIMETRO MUTO",
          "RELYEF: REGOLAZIONE DURA", "RELYEF SPENTO", "SAU: SEGUE IL SUOLO, RELYEF EMETTE", "RELYEF: DIRETTORE SULL'HUD, EMETTE", "SAU SCOLLEGATO: RESTA IL DIRETTORE", "CABRATA AUTOMATICA",
          "CABRATA FINITA: SAU IN QUOTA, RELYEF SPENTO", "SAU SPENTO", "ROTTA: NESSUN PUNTO DAVANTI", "SAU ROTTA VERSO INGRESSO NORD DEL CORRIDOIO", "ROTTA FINITA: SAU IN QUOTA",
          "RIT: SULLA BASE, SAU IN CIRCUITAZIONE", "SAU: LIMITE DELLA ZONA, RIENTRO", "ROTTA: INGRESSO NORD TROPPO VICINO AL LIMITE: SAU IN QUOTA"}},
        {"volo_comandi.cpp",
         {"STAZIONE: NON COLLEGATO", "GETTO: NON COLLEGATO", "SEQUENZA: NON COLLEGATO", "MODO DEL CALCOLATORE: NON COLLEGATO", "POTENZA RIDOTTA: NON COLLEGATO", "IFF PERICOLO: NON COLLEGATO",
          "IRST: NON COLLEGATO", "REGISTRATORE: IL NASTRO VA SEMPRE: NON COLLEGATO", "CARRELLO: LA LEVA NON VA, C'È PESO SULLE RUOTE", "CARRELLO: LEVA GIÙ", "CARRELLO: LEVA SU",
          "IDRAULICA 1: IL CARRELLO L'HA ROTTA, PERDE", "UN PEZZO DI STRUTTURA SE NE VA", "UN PEZZO SE NE VA", "ARMAMENTO INSERITO", "ARMAMENTO DISINSERITO",
          "AVVIO: POMPA D'ACCENSIONE SPENTA", "AVVIO: I MOTORI SONO ACCESI", "COMPENSATORE: I COMANDI ELETTRICI COMPENSANO DA SOLI", "COMPENSATORE: NON COLLEGATO",
          "AEROFRENO: APERTO, RESTA COSÌ", "AEROFRENO: CHIUSO", "RADIO: SILENZIO INSERITO, IL TASTO NON EMETTE", "SPO-15: VOLUME A ZERO, IN CUFFIA NON SI SENTE", "SPO-15: VOLUME A METÀ",
          "SPO-15: VOLUME AL MASSIMO", "VOLUME SPO-15: NON COLLEGATO", "CALCOLATORE: NAV, AL PROSSIMO PUNTO", "CALCOLATORE: ATT, AL PROSSIMO PUNTO", "CALCOLATORE: RIT, ALLA BASE",
          "CALCOLATORE: RIT, NESSUNA BASE NOSTRA NEL TEATRO", "POTENZA RIDOTTA: RADAR E RADAR METEO A UN TERZO", "POTENZA PIENA", "SPO-15: PROVA, SANO", "SPO-15: PROVA, NON RISPONDE",
          "IRST ACCESO: CERCA, NON EMETTE", "IRST SPENTO", "REGISTRATORE SPENTO: NASTRO FERMO, NIENTE IMMAGINI", "REGISTRATORE ACCESO: IL NASTRO GIRA",
          "REGISTRATORE ACCESO: IL NASTRO È FINITO", "SEGNO SUL NASTRO", "SEGNO: IL NASTRO È FERMO"}},
        {"sistemi.cpp (per `sistemi_.messaggi()`)",
         {"MOTORE 2: HA INGOIATO QUALCOSA", "SCHEGGE: MOTORE 2 DISTRUTTO", "SCHEGGE: MOTORE 1, PERDE OLIO", "SCHEGGE: MOTORE 2, COMPRESSORE COLPITO", "SCHEGGE: MOTORE 1, DI STRISCIO",
          "SCHEGGE: MOTORE 2 GRIPPATO", "SCHEGGE: MOTORE 1 DANNEGGIATO", "SCHEGGE: IDRAULICA 2 PERDE", "SCHEGGE: SERBATOIO ALI: ARIETE, SQUARCIATO", "SCHEGGE: SERBATOIO ALI FORATO",
          "FUOCO AL SERBATOIO ALI", "SCHEGGE: RIVESTIMENTO, FIRMA ×12", "SCHEGGE: TORRETTA GUASTA", "SCHEGGE: BAIA BLOCCATA APERTA", "FUOCO AL MOTORE 2",
          "IL FUOCO HA RAGGIUNTO L'IDRAULICA 2", "UN SOLO IMPIANTO IDRAULICO", "IDRAULICA PERSA: COMANDI BLOCCATI", "SERBATOIO ALI: SI È RICHIUSO",
          "IL FUOCO AL SERBATOIO SI È SPENTO: NON C'È PIÙ NIENTE", "IL SERBATOIO È ESPLOSO", "MOTORE 2: OLIO, BASSA PRESSIONE", "MOTORE 2: I CUSCINETTI HANNO CEDUTO, GRIPPATO",
          "MOTORE 2: POMPAGGIO", "MOTORE 2 SPENTO DAL POMPAGGIO", "IL MOTORE 2 È ESPLOSO", "MOTORE 2 RIACCESO", "MOTORE 2: RIACCENSIONE FALLITA", "MOTORE 2 SPENTO",
          "MOTORE 2: NON SI RIACCENDE", "MOTORE 2: NON CON IL FUOCO", "MOTORE 2: TROPPO LENTI O TROPPO ALTI", "MOTORE 2: RIACCENSIONE IN CORSO", "ESTINTORE SCARICATO SUL MOTORE 2",
          "FUOCO SPENTO SUL MOTORE 2", "ESTINTORE SCARICO, IL MOTORE 2 BRUCIA ANCORA", "SEQUENZA DEI SERBATOI: MANUALE, UNO ALLA VOLTA", "SEQUENZA DEI SERBATOI: AUTOMATICA",
          "POMPA ALI SPENTA", "POMPA ALI ACCESA", "SERBATOIO ALI ISOLATO"}},
        {"avionica.cpp (per `avionica_.messaggi()`)",
         {"SCHEGGE: RADIOALTIMETRO FUORI USO", "SCHEGGE: PRESA STATICA A TRATTI", "SCHEGGE: GENERATORE 2 FUORI USO", "BATTERIA INSERITA", "BATTERIA DISINSERITA",
          "GENERATORE 2 DISINSERITO", "RADIOALTIMETRO INSERITO", "MFD SINISTRO DISINSERITO", "RADAR METEO INSERITO", "GENERATORI PERSI: A BATTERIA", "GENERATORI: CORRENTE TORNATA",
          "BATTERIA ESAURITA: COMANDI PERSI", "INERZIALE: ALLINEAMENTO PERSO"}},
        {"nucleo: struttura.cpp (per `struttura_.fatti()`), configurazione.cpp (per `conf_.fatti()`)",
         {"ALA SINISTRA, RADICE: SCRICCHIOLA", "ALA DESTRA, RADICE: SOVRACCARICO, UN COLPO SECCO", "ALA SINISTRA, ESTERNA: FLUTTER", "ALA DESTRA, ESTERNA: PERSA, UN PEZZO",
          "DERIVA SINISTRA: PERSA", "DERIVA DESTRA: COLPITA, UNA VIA DI CARICO PERSA", "FUSOLIERA: CEDUTA", "FUSOLIERA: DEFORMATA", "CODA: UNA CRICCA", "ALA SINISTRA, RADICE: UNA VIA DI CARICO PERSA",
          "ALA DESTRA, ESTERNA: COLPITA, UNA CRICCA", "CODA: PERSA", "FLAP SINISTRO STRAPPATO", "FLAP DESTRO STRAPPATO", "FLAP SINISTRO BLOCCATO: TROPPO VELOCI", "FLAP DESTRO BLOCCATO",
          "AEROFRENO STRAPPATO", "AEROFRENO BLOCCATO", "GAMBA ANTERIORE: PORTELLO PERSO", "GAMBA SINISTRA: STRAPPATA", "GAMBA ANTERIORE: TROPPO VELOCI PER ESTRARLA, INCASTRATA",
          "CARRELLO D'EMERGENZA: TENTATIVI FINITI", "CARRELLO D'EMERGENZA: 1 GAMBA SBLOCCATA", "CARRELLO D'EMERGENZA: 3 GAMBE SBLOCCATE", "GAMBA ANTERIORE: GANCIO ROTTO, È FUORI",
          "GAMBA DESTRA: INCASTRATA", "GAMBA ANTERIORE: COLPITA, GIOCO NELL'ATTACCO", "GAMBA ANTERIORE: TROPPO DURO, HA CEDUTO", "GAMBA SINISTRA: FUORI PISTA, HA CEDUTO"}},
    };
    return I;
}

std::unique_ptr<VoloProva> in_volo(bool regola) {
    auto v = std::make_unique<VoloProva>(DATI);
    RegoleVolo r = v->regole();
    r.conflitto_085 = regola;
    r.guasti_avionica = false;
    v->imposta_regole(r);
    v->armi_ferme(true);
    v->imposta_ora(11.0 * 3600.0);
    v->imposta_partenza(50.0, 7.6, 3500.0, 0.0);
    v->imposta_sole(290, 11.0, 50.0, 7.6);
    ComandiBanco k;
    k.volo.quota = true;
    v->passo(k, DT);
    for (int i = 0; i < 120; ++i) v->passo({}, DT);
    return v;
}
bool urta(const Rettangolo& a, const Rettangolo& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
bool dentro(const Rettangolo& a, const Rettangolo& z) { return a.x >= z.x && a.y >= z.y && a.x + a.w <= z.x + z.w && a.y + a.h <= z.y + z.h; }
// le righe della zona degli avvisi dell'ultimo disegno, dall'alto in basso
std::vector<VoloProva::ScrittaHud> righe_avvisi(const VoloProva& v) {
    std::vector<VoloProva::ScrittaHud> r;
    for (const auto& q : v.scritte_hud())
        if (q.zona == 'w') r.push_back(q);
    std::sort(r.begin(), r.end(), [](const auto& a, const auto& b) { return a.r.y < b.r.y; });
    return r;
}
// gli avvisi nella loro zona, dentro il vetro, fuori dal centro e dal canale della simbologia, e senza toccare nessun'altra scritta
int fuori_posto(const VoloProva& v) {
    const Rettangolo vetro = v.vetro_hud();
    const VoloProva::ZoneHud z = VoloProva::zone_hud(vetro);
    int n = 0;
    for (const auto& q : v.scritte_hud()) {
        if (q.zona != 'w') continue;
        if (!dentro(q.r, z.avvisi) || !dentro(q.r, vetro)) ++n;
        for (const Rettangolo* altra : {&z.modo, &z.rotta, &z.dati_s, &z.dati_d, &z.tiro, &z.stato, &z.voce, &z.centro, &z.canale})
            if (urta(q.r, *altra)) ++n;
        for (const auto& o : v.scritte_hud())
            if (&o != &q && urta(q.r, o.r)) ++n;
    }
    return n;
}
void foto(VoloProva& v, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_AVVISI");
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
}  // namespace

TEST_CASE("avvisi dell'HUD 0.85: ogni frase dell'inventario ha il suo testo corto, una o due righe di sedici lettere, e nessuna finisce nel ripiego") {
    int frasi = 0, una = 0, due = 0;
    std::string elenco = "| Da dove | Frase del registro (o avviso dell'HUD) | Riga 1 | Riga 2 |\n|---|---|---|---|\n";
    for (const Gruppo& g : inventario())
        for (const char* cf : g.frasi) {
            const std::string f = cf;
            CAPTURE(f);
            const AvvisoCorto a = avviso_corto_di(f);
            ++frasi;
            CHECK_FALSE(a.ripiego);
            REQUIRE(a.righe.size() >= 1);
            CHECK(a.righe.size() <= AVVISO_CORTO_RIGHE);
            for (const std::string& r : a.righe) {
                CAPTURE(r);
                CHECK_FALSE(r.empty());
                CHECK(conta_lettere(r) <= AVVISO_CORTO_LETTERE);
                CHECK(r.front() != ' ');
                CHECK(r.back() != ' ');
                CHECK(r.find("…") == std::string::npos);   // scritta apposta, non tagliata
            }
            CHECK(avviso_corto(f) == a.righe);
            (a.righe.size() == 1 ? una : due) += 1;
            elenco += std::string("| ") + g.da + " | " + f + " | " + a.righe[0] + " | " + (a.righe.size() > 1 ? a.righe[1] : std::string()) + " |\n";
        }
    CHECK(frasi >= 480);
    MESSAGE("frasi dell'inventario: ", frasi, " (su una riga ", una, ", su due ", due, ")");
    if (const char* dove = std::getenv("PRIZRAK_ELENCO_AVVISI")) std::ofstream(dove) << elenco;
}

TEST_CASE("avvisi dell'HUD 0.85: le righe corte tengono le parti che servono, accorciate con criterio") {
    using R = std::vector<std::string>;
    CHECK(avviso_corto("UN CACCIA A SINISTRA, A 300 METRI") == R{"UN CACCIA A", "SINISTRA, 300 M"});
    CHECK(avviso_corto("LANCIO NEGATO: QUOTA SOTTO 300 M") == R{"NEGATO: QUOTA", "SOTTO 300 M"});
    CHECK(avviso_corto("LANCIO NEGATO: CERCATORE NON AGGANCIATO (TRAPEZIO DENTRO)") == R{"NEGATO: NON AGG.", "TRAPEZIO DENTRO"});
    CHECK(avviso_corto("LANCIO R-27R N. 12 · B2 · QUOTA 10000 M · D 24,5 KM · IL RADAR ILLUMINA") == R{"LANCIO B2 N. 12", "R-27R"});
    CHECK(avviso_corto("SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO 1234 M") == R{"SGANCIO B2 N. 12", "FAB-1500 M-54"});
    CHECK(avviso_corto("IFF: INTERROGAZIONE 12 · TRACCE 10 · RISPOSTE 10 · EMETTE") == R{"IFF: TRACCE 10", "RISPOSTE 10"});
    CHECK(avviso_corto("ALA DESTRA, RADICE: SOVRACCARICO, UN COLPO SECCO") == R{"ALA DES. RADICE", "COLPO SECCO"});
    CHECK(avviso_corto("GAMBA ANTERIORE: TROPPO VELOCI PER ESTRARLA, INCASTRATA") == R{"GAMBA ANTERIORE:", "INCASTRATA"});
    CHECK(avviso_corto("MOTORE 2 SPENTO") == R{"MOTORE 2 SPENTO"});
    CHECK(avviso_corto("GENERATORE 2 DISINSERITO") == R{"GENERATORE 2", "DISINSERITO"});
    CHECK(avviso_corto("LIMITE: MEMORIA 8 S") == R{"LIMITE: MEM. 8 S"});
    // i nomi: via la parentesi, poi le ultime parole, senza lasciare in fondo una preposizione; le sigle con una cifra restano come sono
    CHECK(avviso_corto("LANCIO MIM-104A Patriot DA Patriot della Hohe Warte (4-43 ADA, batteria A)") == R{"LANCIO MIM-104A", "DA PATRIOT"});
    CHECK(avviso_corto("CERCATORE Kh-29T: PERSO (CONTRASTO)") == R{"Kh-29T: PERSO", "CONTRASTO"});
    CHECK(avviso_corto("A VISTA: Boeing 727 D-ABKQ, MARCHE LETTE A 280 M") == R{"A VISTA: D-ABKQ", "BOEING 727"});
    CHECK(accorcia_avviso("9M32M (Strela-2M)", 12) == "9M32M");
    CHECK(accorcia_avviso("RADIOALTIMETRO", 9) == "RADIOALT.");
    CHECK(accorcia_avviso("Erfurt-Bindersleben", 19) == "Erfurt-Bindersleben");
    // le righe corte della 0.84.3 sono le stesse che dà la tabella, per chi passasse senza
    CHECK(avviso_corto("SEGNALE: NON POSSO ESEGUIRE (LUCI A RITMO REGOLARE)") == R{"SEGNALE DATO:", "NON POSSO"});
    CHECK(avviso_corto("RADIO 121,5: «MAYDAY, MAYDAY» GIÀ DETTO") == R{"121,5: MAYDAY", "GIÀ DETTO"});
    CHECK(stringi_avviso({"SEGNALE: SEGUIMI", "A Tupolev Tu-134 della Interflug"}) == R{"SEGNALE: SEGUIMI", "A Tupolev Tu-134"});
}

TEST_CASE("avvisi dell'HUD 0.85: il ripiego, per una frase che la tabella non conosce, dà comunque una o due righe entro le sedici lettere") {
    using R = std::vector<std::string>;
    const AvvisoCorto corta = avviso_corto_di("FRASE NUOVA");
    CHECK(corta.ripiego);
    CHECK(corta.righe == R{"FRASE NUOVA"});
    const AvvisoCorto punti = avviso_corto_di("APPARATO NUOVO: UNA COSA LUNGA DA DIRE TUTTA");
    CHECK(punti.ripiego);
    CHECK(punti.righe == R{"APPARATO NUOVO:", "UNA COSA LUNGA…"});
    const AvvisoCorto senza = avviso_corto_di("UN AVVISO MOLTO LUNGO CHE DA SOLO PRENDEREBBE TUTTE E CINQUE LE RIGHE");
    CHECK(senza.ripiego);
    CHECK(senza.righe == R{"UN AVVISO MOLTO", "LUNGO CHE DA SO…"});
    for (const char* f : {"VISTO DAL RADAR PAR", "UNAPAROLASOLALUNGHISSIMACHENONFINISCEMAI", "PRIMA DEI DUE PUNTI C'È GIÀ TROPPA ROBA: E DOPO ANCHE DI PIÙ, MOLTO DI PIÙ", "A: B"}) {
        CAPTURE(f);
        const AvvisoCorto a = avviso_corto_di(f);
        CHECK(a.ripiego);
        CHECK(a.righe.size() >= 1);
        CHECK(a.righe.size() <= AVVISO_CORTO_RIGHE);
        for (const std::string& r : a.righe) CHECK((!r.empty() && conta_lettere(r) <= AVVISO_CORTO_LETTERE));
    }
    CHECK(avviso_corto("").empty());
}

TEST_CASE("avvisi dell'HUD 0.85: nel volo vero gli avvisi lunghi stanno su due righe dentro la loro zona e non toccano le altre; a regola spenta l'a capo di prima") {
    const std::vector<const char*> lunghi = {
        "UN CACCIA A SINISTRA, A 300 METRI",
        "LANCIO NEGATO: CERCATORE NON AGGANCIATO (TRAPEZIO DENTRO)",
        "LANCIO NEGATO: LA TESTA A' NON COPRE LA BANDA DEL RADAR",
        "LE LUCI D'UN CACCIA DAVANTI A SINISTRA DONDOLANO E LAMPEGGIANO",
        "SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO 1234 M",
        "LANCIO R-27R N. 12 · B2 · QUOTA 10000 M · D 24,5 KM · IL RADAR ILLUMINA",
        "IFF: INTERROGAZIONE 12 · TRACCE 10 · RISPOSTE 10 · EMETTE",
        "DISTURBO: INGANNO. RIPETE I RADAR DI TIRO IN BANDA: CHI ASCOLTA LO SENTE",
        "TORRE Erfurt-Bindersleben: VISTO IL PASSAGGIO E IL DONDOLIO. LUCI DI PISTA ACCESE: ATTERRI",
        "FUOCO DA batteria Shilka, 39ª div., Ohrdruf · 2A7 23 mm (ZSU-23-4 Shilka)",
        "PROGRAMMA 4: 12 SALVE OGNI 0,2 S, E I BENGALA DA SÉ ALL'AVVISO DI LANCIO",
        "SOCCORSO: ASCOLTO E TRASMISSIONE, IL TASTO 5 PARLA SU 121,5",
        "ALA DESTRA, ESTERNA: COLPITA, UNA VIA DI CARICO PERSA",
        "IL PILOTA HA PERSO CONOSCENZA: MANCA L'OSSIGENO",
    };
    auto vp = in_volo(true);
    VoloProva& v = *vp;
    const std::size_t registro = v.registro().size();
    Tela t;
    for (std::size_t k = 0; k < lunghi.size(); ++k) {
        const char* f = lunghi[k];
        CAPTURE(f);
        v.annota_per_prova(f);
        CHECK(v.registro().back().testo == f);   // il registro tiene la frase intera
        v.disegna(t, 1.0, {});
        const auto righe = righe_avvisi(v);
        const auto attese = avviso_corto(f);
        REQUIRE(attese.size() == 2);
        REQUIRE(righe.size() == 2);
        for (std::size_t i = 0; i < 2; ++i) {
            CHECK(righe[i].testo == attese[i]);   // intera: la zona è larga sedici lettere e non la taglia
            CHECK(conta_lettere(righe[i].testo) <= 16);
        }
        CHECK(righe[1].r.y >= righe[0].r.y + righe[0].r.h);
        CHECK(fuori_posto(v) == 0);
        CHECK(v.righe_avviso_hud(f) == attese);
    }
    CHECK(v.registro().size() == registro + lunghi.size());
    // gli avvisi che l'HUD scrive da sé passano per la stessa tabella: qui uno corto, com'è
    v.prova_avviso("KAB SENZA LASER");
    v.disegna(t, 1.0, {});
    REQUIRE(righe_avvisi(v).size() == 1);
    CHECK(righe_avvisi(v)[0].testo == "KAB SENZA LASER");
    // con la frase pronta della radio di soccorso in fondo alla zona (0.84.3) l'avviso le sta sopra, sulle sue due righe
    v.radio_leve(true, false, 2);
    v.prova_leva_soccorso(2);
    REQUIRE(v.frase_pronta_hud() == "121,5: MAYDAY");
    v.annota_per_prova(lunghi[0]);
    v.disegna(t, 1.0, {});
    {
        const auto righe = righe_avvisi(v);
        REQUIRE(righe.size() == 3);
        CHECK(righe[0].testo == "UN CACCIA A");
        CHECK(righe[1].testo == "SINISTRA, 300 M");
        CHECK(righe[2].testo == "121,5: MAYDAY");
        CHECK(fuori_posto(v) == 0);
    }
    foto(v, "avviso_caccia_con_frase_pronta_dopo");
    // --- le istantanee della consegna e la regola spenta: il vetro di prima, a capo da sé ogni sedici lettere ---
    auto pp = in_volo(false);
    VoloProva& p = *pp;
    auto dp = in_volo(true);
    VoloProva& d = *dp;
    const std::vector<std::pair<const char*, const char*>> foto_di = {{"caccia_a_sinistra", lunghi[0]}, {"lancio_negato", lunghi[1]}, {"sgancio", lunghi[4]}, {"torre", lunghi[8]}};
    for (const auto& [nome, f] : foto_di) {
        CAPTURE(f);
        p.annota_per_prova(f);
        d.annota_per_prova(f);
        p.disegna(t, 1.0, {});
        const auto prima = righe_avvisi(p);
        const auto a_capo = righe_avviso(f, VoloProva::AVVISO_LETTERE, VoloProva::AVVISO_RIGHE);
        REQUIRE(prima.size() == a_capo.size());
        CHECK(prima.size() >= 3);
        for (std::size_t i = 0; i < prima.size(); ++i) CHECK(prima[i].testo == a_capo[i]);
        CHECK(p.righe_avviso_hud(f) == a_capo);
        foto(p, std::string("avviso_") + nome + "_prima");
        foto(d, std::string("avviso_") + nome + "_dopo");
    }
}
