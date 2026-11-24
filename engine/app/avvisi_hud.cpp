// 0.85 (regola conflitto_085, D65): gli avvisi dell'HUD scritti apposta, una o due righe di sedici lettere (vedi avvisi_hud.hpp).
// La tabella è scritta a mano, frase per frase, da tutte le chiamate di `annota` e dagli avvisi che l'HUD scrive da sé: chi aggiunge una frase
// al registro aggiunge qui la sua riga (la prova prove_avvisi_hud.cpp tiene l'inventario, e nessuna frase dell'inventario deve finire nel ripiego)
#include "avvisi_hud.hpp"

#include <algorithm>
#include <array>
#include <cstring>

#include "testo.hpp"

namespace prizrak {
namespace {

constexpr std::size_t L = AVVISO_CORTO_LETTERE;

// Uno schema: il testo fisso della frase con «*» dove cambia; le due righe corte, con «{1}», «{2}»… per le parti che cambiano, nell'ordine
// degli asterischi («{1u}» l'ultima parola della parte, «{1p}» tutto tranne l'ultima). r1 nullo: la frase sta già in una riga, resta com'è.
// Vale il primo schema che combacia: i più precisi stanno prima dei più larghi, e quelli che cominciano con «*» in fondo
struct Voce {
    const char* schema;
    const char* r1 = nullptr;
    const char* r2 = nullptr;
};

constexpr Voce TABELLA[] = {
    // --- gli avvisi che l'HUD scrive da sé (volo_hud.cpp) e la riga dell'Ekran col fuoco
    {"KAB SENZA LASER"},
    {"BAIE: MEMORIA * S", "BAIE: MEM. {1} S"},
    {"NUBE: MEMORIA * S", "NUBE: MEM. {1} S"},
    {"LIMITE: MEMORIA * S", "LIMITE: MEM. {1} S"},
    {"SOVRACCARICO"},
    {"ANGOLO CRITICO"},
    {"LIMITE ZONA"},
    {"TERRA"},
    {"ABBATTUTO"},
    {"GHIACCIO"},
    {"LIMITE ZONA: PRUA *", "LIMITE ZONA:", "PRUA {1}"},
    {"FUOCO MOTORE *", "FUOCO MOTORE {1}"},
    {"IDRAULICA PERSA"},
    {"UN IMPIANTO IDRAULICO", "UN IMPIANTO", "IDRAULICO"},
    {"PERDITA IDRAULICA *", "PERDITA", "IDRAULICA {1}"},
    {"PERDITA DI CARBURANTE", "PERDITA DI", "CARBURANTE"},
    {"MOTORE * DANNEGGIATO", "MOTORE {1}", "DANNEGGIATO"},
    {"BAIA BLOCCATA APERTA", "BAIA BLOCCATA", "APERTA"},
    {"TORRETTA GUASTA"},
    {"RIVESTIMENTO DANNEGGIATO", "RIVESTIMENTO", "DANNEGGIATO"},
    {"BATTERIA ESAURITA", "BATTERIA", "ESAURITA"},
    {"GENERATORI PERSI"},
    {"INERZIALE IN DERIVA", "INERZIALE", "IN DERIVA"},

    // --- i segnali e la radio di soccorso (0.84.2, 0.84.3): le stesse righe che dà chi annota
    {"SEGNALE: DONDOLIO DELLE ALI", "SEGNALE DATO:", "DONDOLIO ALI"},
    {"SEGNALE: NON POSSO ESEGUIRE*", "SEGNALE DATO:", "NON POSSO"},
    {"SEGNALE: EMERGENZA*", "SEGNALE DATO:", "EMERGENZA"},
    {"SEGNALE LUCI: RITMO NON CHIARO*", "SEGNALE LUCI:", "NON CHIARO"},
    {"SEGNALE: «SEGUIMI» (SERIE 1) A *", "SEGNALE: SEGUIMI", "A {1}"},
    {"RADIO 121,5: «*, *» GIÀ DETTO", "121,5: {1}", "GIÀ DETTO"},
    {"RADIO 121,5: «*» GIÀ DETTO", "121,5: {1}", "GIÀ DETTO"},
    {"RADIO 121,5: *", "DETTO SU 121,5:", "{1}"},
    {"SOCCORSO: SPENTO*", "SOCCORSO 121,5:", "SPENTO"},
    {"SOCCORSO: ASCOLTO E TRASMISSIONE*", "SOCCORSO 121,5:", "TRASMISSIONE"},
    {"SOCCORSO: ASCOLTO*", "SOCCORSO 121,5:", "ASCOLTO"},
    {"TORRE *: VISTO IL PASSAGGIO*", "TORRE {1}:", "VISTO, ATTERRI"},
    {"A VISTA: *, MARCHE LETTE A * M", "A VISTA: {1u}", "{1p}"},
    {"A VISTA: UN * A * M*", "A VISTA: {2} M", "{1}"},

    // --- quel che fa il caccia che intercetta, visto dalla cabina (caccia.cpp, caccia_segnali.cpp)
    {"IL CACCIA SI STACCA IN SALITA", "IL CACCIA SI", "STACCA IN SALITA"},
    {"UN CACCIA CI PASSA A SINISTRA*", "CACCIA: CI PASSA", "A SINISTRA"},
    {"UN CACCIA A SINISTRA, A 300 METRI", "UN CACCIA A", "SINISTRA, 300 M"},
    {"UN FARO CI ILLUMINA DA SINISTRA", "FARO DA SINISTRA", "CI ILLUMINA"},
    {"IL CACCIA CI PASSA SOTTO", "IL CACCIA", "CI PASSA SOTTO"},
    {"IL CACCIA È PASSATO A DESTRA", "IL CACCIA È", "PASSATO A DESTRA"},
    {"IL CACCIA DAVANTI A SINISTRA DONDOLA LE ALI", "CACCIA DAVANTI:", "DONDOLA LE ALI"},
    {"LE LUCI D'UN CACCIA DAVANTI A SINISTRA DONDOLANO E LAMPEGGIANO", "CACCIA DAVANTI:", "LUCI E DONDOLIO"},
    {"IL CACCIA HA IL CARRELLO GIÙ SOPRA LA PISTA", "CACCIA: CARRELLO", "GIÙ SULLA PISTA"},
    {"TRACCIANTI DAVANTI A NOI", "TRACCIANTI", "DAVANTI A NOI"},
    {"RAZZI DAVANTI A NOI", "RAZZI", "DAVANTI A NOI"},
    {"UN CACCIA CI HA VISTO", "UN CACCIA", "CI HA VISTO"},
    {"LANCIO DI MISSILE", "LANCIO", "DI MISSILE"},
    {"COLPITI DAL CANNONE", "COLPITI", "DAL CANNONE"},
    {"COLLISIONE CON *", "COLLISIONE CON", "{1}"},

    // --- le difese: la NATO, il Patto, la batteria di prima (volo_nato.cpp, volo_patto.cpp, volo_prova.cpp)
    {"DIFESE DEL PATTO: ABBATTUTO *", "PATTO: ABBATTUTO", "{1}"},
    {"DIFESE DEL PATTO: COLPITO *", "PATTO: COLPITO", "{1}"},
    {"A TERRA CI HANNO PRESI PER NEMICI", "DA TERRA: PRESI", "PER NEMICI"},
    {"TI AVREBBERO ABBATTUTO", "TI AVREBBERO", "ABBATTUTO"},
    {"ABBATTUTO DAI NOSTRI: * · *", "AMICI: ABBATTUTO", "{1}"},
    {"COLPITI DAI NOSTRI: * · *", "AMICI: COLPITI", "{1}"},
    {"ABBATTUTO DA UN MIM-23B", "ABBATTUTO DA", "UN MIM-23B"},
    {"ABBATTUTO DA * · *", "ABBATTUTO DA", "{1}"},
    {"ABBATTUTO A CANNONATE: *", "CANNONE: ABBATTE", "{1}"},
    {"COLPITI: * · *", "COLPITI DA", "{1}"},
    {"MIM-23B SULL'ECO SBAGLIATA: ABBATTUTO *", "MIM-23B ABBATTE", "{1}"},
    {"MIM-23B SULL'ECO SBAGLIATA: DANNEGGIATO *", "MIM-23B COLPISCE", "{1}"},
    {"FUOCO DA * · *", "FUOCO: {2}", "{1}"},
    {"SCOPPIO * A * M", "SCOPPIO A {2} M", "{1}"},

    // --- i lanci e gli sganci negati, i lanci, gli sganci, gli impatti (volo_aria_aria.cpp, volo_guidate.cpp, volo_puntamento.cpp, volo_prova.cpp)
    {"LANCIO FUORI ZONA", "LANCIO", "FUORI ZONA"},
    {"LANCIO NEGATO: ARMAMENTO DISINSERITO", "LANCIO NEGATO:", "ARM. DISINSERITO"},
    {"LANCIO NEGATO: ARM. DISINSERITO", "LANCIO NEGATO:", "ARM. DISINSERITO"},
    {"LANCIO NEGATO: CARRELLO COMPRESSO", "LANCIO NEGATO:", "CARRELLO A TERRA"},
    {"LANCIO NEGATO: QUOTA SOTTO * M", "NEGATO: QUOTA", "SOTTO {1} M"},
    {"LANCIO NEGATO: QUOTA SOPRA * M", "NEGATO: QUOTA", "SOPRA {1} M"},
    {"LANCIO NEGATO: INCLINATO OLTRE *°", "LANCIO NEGATO:", "INCLIN. MAX {1}°"},
    {"LANCIO NEGATO: MACH OLTRE *", "LANCIO NEGATO:", "MACH MAX {1}"},
    {"LANCIO NEGATO: CARICO OLTRE * G", "LANCIO NEGATO:", "CARICO MAX {1} G"},
    {"LANCIO NEGATO: ROLLIO OLTRE *°/S", "NEGATO: ROLLIO", "OLTRE {1}°/S"},
    {"LANCIO NEGATO: NESSUN MISSILE", "LANCIO NEGATO:", "NESSUN MISSILE"},
    {"LANCIO NEGATO: CERCATORE NON AGGANCIATO (*)", "NEGATO: NON AGG.", "{1}"},
    {"LANCIO NEGATO: CERCATORE NON AGGANCIATO", "LANCIO NEGATO:", "CERCAT. NON AGG."},
    {"LANCIO NEGATO: NESSUN RADAR AGGANCIATO", "LANCIO NEGATO:", "RADAR NON AGG."},
    {"LANCIO NEGATO: LA TESTA * NON COPRE LA BANDA DEL RADAR", "NEGATO: TESTA {1}", "FUORI BANDA"},
    {"LANCIO NEGATO: *", "LANCIO NEGATO:", "{1}"},   // il motivo del radar per l'R-27R: «SERVE РНП», «RADAR SPENTO», «FUORI ASSE»…
    {"SGANCIO NEGATO: ARMAMENTO DISINSERITO", "SGANCIO NEGATO:", "ARM. DISINSERITO"},
    {"SGANCIO NEGATO: CARRELLO COMPRESSO", "SGANCIO NEGATO:", "CARRELLO A TERRA"},
    {"SGANCIO NEGATO: QUOTA SOTTO * M", "NEGATO: QUOTA", "SOTTO {1} M"},
    {"SGANCIO NEGATO: QUOTA SOPRA * M", "NEGATO: QUOTA", "SOPRA {1} M"},
    {"SGANCIO: LA STAZIONE SCELTA È IL CANNONE", "SGANCIO: SCELTO", "IL CANNONE"},
    {"SGANCIO: SOLO LA KAB-500L*", "SGANCIO: SOLO", "LA KAB-500L"},
    {"SGANCIO: * NON ANCORA COLLEGATA", "{1}:", "NON COLLEGATA"},
    {"NESSUNA ARMA"},
    {"LANCIO * N. * · * · *", "LANCIO {3} N. {2}", "{1}"},
    {"LANCIO * DA *", "LANCIO {1}", "DA {2}"},
    {"SGANCIO * N. * · * · QUOTA *", "SGANCIO {3} N. {2}", "{1}"},
    {"SGANCIO * N. * · QUOTA *", "SGANCIO N. {2}", "{1}"},
    {"IMPATTO * N. * INERTE*", "{1}", "IMPATTO INERTE"},
    {"IMPATTO * N. * GUIDATA · A * M DAL PUNTO", "{1}", "GUIDATA, {3} M"},
    {"IMPATTO * N. * BALISTICA · A * M DAL PUNTO", "{1}", "BALIST., {3} M"},
    {"IMPATTO * N. * GUIDATA", "{1}", "IMPATTO GUIDATA"},
    {"IMPATTO * N. * BALISTICA", "{1}", "IMPATTO BALIST."},
    {"INCENDIARIA: STRISCIA DI * M, * IN FIAMME", "INCEND.: {1} M", "{2} IN FIAMME"},
    {"INCENDIARIA: STRISCIA DI * M", "INCENDIARIA:", "STRISCIA {1} M"},
    {"GETTO: BAIE VUOTE", "GETTO:", "BAIE VUOTE"},
    {"GETTO NEGATO: RUOTE A TERRA", "GETTO NEGATO:", "RUOTE A TERRA"},
    {"GETTO: COPERCHIO ALZATO*", "GETTO: ANCORA", "UNA VOLTA IN 2 S"},
    {"GETTO D'EMERGENZA: * ARM*, NON ARMATE", "GETTO EMERGENZA:", "{1} ARM{2}"},
    {"GETTATA * DALLA *", "GETTATA DALLA {2}", "{1}"},
    {"A TERRA, INERTE: * IN ACQUA", "INERTE IN ACQUA:", "{1}"},
    {"A TERRA, INERTE: *", "A TERRA, INERTE:", "{1}"},

    // --- i cercatori, i trapezi, il ПРГ (volo_aria_aria.cpp, volo_guidate.cpp, volo_puntamento.cpp)
    {"CERCATORE *: SPENTO, IL TRAPEZIO RIENTRA", "CERC. {1}:", "SPENTO"},
    {"CERCATORE *: AGGANCIATO · *", "CERC. {1}:", "AGG. · {2}"},
    {"CERCATORE *: AGGANCIATO", "CERC. {1}:", "AGGANCIATO"},
    {"CERCATORE *: PERSO (*)", "{1}: PERSO", "{2}"},
    {"TRAPEZIO *: BLOCCATO, NON ESCE", "TRAPEZIO {1}:", "BLOCCATO DENTRO"},
    {"TRAPEZIO *: FUORI, IL CERCATORE GUARDA", "TRAPEZIO {1}:", "FUORI, CERCA"},
    {"TRAPEZIO *: RIENTRA, NESSUN LANCIO", "TRAPEZIO {1}:", "RIENTRA"},
    {"TRAPEZIO *: BLOCCATO FUORI", "TRAPEZIO {1}:", "BLOCCATO FUORI"},
    {"AGG. ARMA: CERCATORE LASER, FA DA SÉ", "AGG. ARMA: LASER", "FA DA SÉ"},
    {"AGG. ARMA: L'ARMA NON HA CERCATORE TV", "AGG. ARMA: NON", "HA CERCATORE TV"},
    {"AGG. ARMA: CERCATORE SPENTO", "AGG. ARMA:", "CERCATORE SPENTO"},
    {"AGG. ARMA: LA TORRETTA NON HA UN PUNTO", "AGG. ARMA: MANCA", "IL PUNTO"},
    {"AGG. ARMA: PUNTO AL CERCATORE *", "AGG. ARMA: PUNTO", "A {1}"},
    {"ПРГ: IL RADAR TACE, AGGANCIO PERSO", "ПРГ: RADAR TACE,", "AGGANCIO PERSO"},
    {"ПРГ: AGGANCIO LASCIATO", "ПРГ: AGGANCIO", "LASCIATO"},
    {"ПРГ: NESSUN RADAR SOTTO IL CURSORE", "ПРГ: NIENTE", "SOTTO IL CURSORE"},
    {"ПРГ: AGGANCIATO, BANDA *, ONDA CONTINUA", "ПРГ: AGGANCIATO", "BANDA {1}, CONT."},
    {"ПРГ: AGGANCIATO, BANDA *", "ПРГ: AGGANCIATO", "BANDA {1}"},

    // --- il cannone e il suo sportello (volo_cannone.cpp, volo_puntamento.cpp, volo_mfd.cpp)
    {"SPORTELLO: GHIACCIO, NON SI APRE. RIPROVA", "SPORTELLO GELATO", "RIPROVA"},
    {"SPORTELLO BLOCCATO CHIUSO*", "SPORTELLO", "BLOCCATO CHIUSO"},
    {"SPORTELLO BLOCCATO APERTO*", "SPORTELLO", "BLOCCATO APERTO"},
    {"SCHEGGE NELLO SPORTELLO DEL CANNONE", "SCHEGGE:", "SPORT. CANNONE"},
    {"CANNONE FERMO: TROPPE MANCATE ACCENSIONI", "CANNONE FERMO:", "TROPPE MANCATE"},
    {"CANNONE: MANCATA ACCENSIONE, RIARMATO", "CANNONE: MANCATA", "RIARMATO"},
    {"CANNONE: NASTRO INCEPPATO*", "CANNONE FERMO:", "NASTRO INCEPPATO"},
    {"CANNONE: PAUSA AUTOMATICA DI * S, CANNA A *", "CANNONE: {1} S", "PAUSA, CANNA {2}"},
    {"CANNONE: ACQUA FINITA", "CANNONE:", "ACQUA FINITA"},
    {"RAFFICA LUNGA: LE SCOSSE HANNO TOCCATO UN APPARATO", "RAFFICA LUNGA:", "APPARATO SCOSSO"},
    {"CANNONE: RAFFICA DI * · RESTANO * · CANNA *", "RAFFICA DI {1}", "RESTANO {2}"},
    {"GAS DI SPARO NEL MOTORE SINISTRO: POMPAGGIO", "MOTORE SINISTRO:", "GAS, POMPAGGIO"},
    {"CANNONE: COLPO ESPLOSO IN CAMERA", "CANNONE:", "COLPO ESPLOSO"},
    {"SCHEGGE NEL MOTORE SINISTRO", "SCHEGGE NEL", "MOTORE SINISTRO"},
    {"CANNONE: A SEGNO SU UN AEREO", "CANNONE: A SEGNO", "SU UN AEREO"},
    {"CANNONE: DANNEGGIATO *", "CANNONE: COLPITO", "{1}"},
    {"CANNONE: ARMAMENTO DISINSERITO", "CANNONE:", "ARM. DISINSERITO"},
    {"CANNONE: CARRELLO COMPRESSO", "CANNONE:", "CARRELLO A TERRA"},
    {"CANNONE: VPU SPENTO", "CANNONE:", "VPU SPENTO"},
    {"CANNONE: VPU NON ANCORA PRONTO", "CANNONE: VPU", "NON PRONTO"},
    {"CANNONE: SPORTELLO CHIUSO", "CANNONE:", "SPORTELLO CHIUSO"},
    {"CANNONE: FUORI USO", "CANNONE:", "FUORI USO"},
    {"CANNONE: FERMO FINO AL RIENTRO", "CANNONE: FERMO", "FINO AL RIENTRO"},
    {"CANNONE: NESSUN COLPO", "CANNONE:", "NESSUN COLPO"},
    {"CANNONE: PAUSA, CANNA CALDA", "CANNONE: PAUSA,", "CANNA CALDA"},
    {"CANNONE: * S ALLA PROSSIMA RAFFICA", "CANNONE: ASPETTA", "{1} S"},
    {"ВПУ INSERITO: CANNONE PRONTO TRA 10 S", "ВПУ INSERITO:", "PRONTO TRA 10 S"},
    {"ВПУ DISINSERITO"},
    {"CODICE LASER K*", "CODICE LASER:", "K{1}"},
    {"REG: LA LEVA REG. È GIÙ*", "REGISTRATORE", "SPENTO: LEVA GIÙ"},

    // --- i danni a terra (volo_danni.cpp, volo_effetti.cpp, volo_cannone.cpp, volo_prova.cpp)
    {"FUORI USO: SQUADRA DI RIPARAZIONE", "FUORI USO:", "SQUADRA RIPARAZ."},
    {"FUORI USO: * · FUOCO AMICO*", "AMICO FUORI USO:", "{1}"},
    {"IMMOBILIZZATO: * · FUOCO AMICO*", "AMICO IMMOBIL.:", "{1}"},
    {"DANNEGGIATO: * · FUOCO AMICO*", "AMICO DANNEGG.:", "{1}"},
    {"FUORI USO: * · CANNONE", "FUORI USO:", "{1}"},
    {"IMMOBILIZZATO: * · CANNONE", "IMMOBILIZZATO:", "{1}"},
    {"DANNEGGIATO: * · CANNONE", "DANNEGGIATO:", "{1}"},
    {"FUORI USO: * (* M)", "FUORI USO:", "{1}"},
    {"FUORI USO: *", "FUORI USO:", "{1}"},
    {"IMMOBILIZZATO: *", "IMMOBILIZZATO:", "{1}"},
    {"DANNEGGIATO: *", "DANNEGGIATO:", "{1}"},
    {"STRADA INTERROTTA", "STRADA", "INTERROTTA"},
    {"HANGAR: TETTO FORATO", "HANGAR:", "TETTO FORATO"},
    {"HANGAR: SCOPPIO INTERNO*", "HANGAR: SCOPPIO", "INTERNO"},
    {"IL FUOCO SI ALLARGA", "IL FUOCO", "SI ALLARGA"},
    {"ARRIVANO I SOCCORSI", "ARRIVANO", "I SOCCORSI"},
    {"NEL MONDO: * CROLLATI, * GRAVI, * CIVILI*", "CROLLATI {1}", "CIVILI {3}"},
    {"NEL MONDO: * CROLLATI, * GRAVI*", "CROLLATI {1}", "GRAVI {2}"},

    // --- le contromisure (volo_contromisure.cpp, volo_comandi.cpp)
    {"CONTROMISURE: A TERRA I LANCIATORI SONO BLOCCATI", "CONTROMISURE:", "A TERRA BLOCCATE"},
    {"CONTROMISURE: CARTUCCE FINITE", "CONTROMISURE:", "CARTUCCE FINITE"},
    {"CONTROMISURE: PPR *, PPI *. I MISSILI*", "CONTROMISURE:", "PPR {1} PPI {2}"},
    {"CONTROMISURE: PPR *, PPI *", "CONTROMISURE:", "PPR {1} PPI {2}"},
    {"BENGALA: TROPPO IN ALTO, NON SI ACCENDE", "BENGALA: TROPPO", "IN ALTO, SPENTO"},
    {"PUSK: LANCIO *", "PUSK: LANCIO", "{1}"},
    {"IRST: AGGANCIO PERSO SU UN BENGALA", "IRST: PERSO", "SU UN BENGALA"},
    {"PROGRAMMA *: * SALVE OGNI * S, E I BENGALA*", "PROGR. {1}, AUTO:", "{2} SALVE, {3} S"},
    {"PROGRAMMA *: * SALVE OGNI * S", "PROGRAMMA {1}:", "{2} SALVE, {3} S"},
    {"PROGRAMMA *: 1 SALVA, E I BENGALA*", "PROGR. {1}, AUTO:", "1 SALVA"},
    {"PROGRAMMA *: 1 SALVA", "PROGRAMMA {1}:", "1 SALVA"},
    {"DISTURBO: SPENTO"},
    {"DISTURBO: ATTESA*", "DISTURBO: ATTESA", "NON EMETTE"},
    {"DISTURBO: INGANNO*", "DISTURBO:", "INGANNO, EMETTE"},
    {"LOCALIZZATORE: SPENTO", "LOCALIZZATORE:", "SPENTO"},
    {"LOCALIZZATORE: SOTTOBANDE * E *", "LOCALIZZATORE:", "BANDE {1} E {2}"},
    {"LOCALIZZATORE: SOTTOBANDA *", "LOCALIZZATORE:", "SOTTOBANDA {1}"},

    // --- la torretta, il laser, il termico, i bersagli, il fix (volo_prova.cpp, volo_bersagli.cpp, volo_puntamento.cpp)
    {"TERMICO: BOMBOLA VUOTA", "TERMICO:", "BOMBOLA VUOTA"},
    {"TERMICO GUASTO"},
    {"BAIA BLOCCATA"},
    {"LASER IN RAFFREDDAMENTO", "LASER IN", "RAFFREDDAMENTO"},
    {"LASER: TORRETTA GUASTA", "LASER:", "TORRETTA GUASTA"},
    {"LASER: TORRETTA RIENTRATA", "LASER: TORRETTA", "RIENTRATA"},
    {"LASER SPENTO: RAFFREDDAMENTO 60 S", "LASER SPENTO:", "RAFFREDDA 60 S"},
    {"TORRETTA LIBERA"},
    {"INSEGUIMENTO AREA", "INSEGUIMENTO", "AREA"},
    {"INSEGUIMENTO PUNTO", "INSEGUIMENTO", "PUNTO"},
    {"AGGANCIO: LA LINEA DI MIRA NON TOCCA TERRA", "AGGANCIO: MIRA", "NON TOCCA TERRA"},
    {"SEGNA: LA LINEA DI MIRA NON TOCCA TERRA", "SEGNA: MIRA", "NON TOCCA TERRA"},
    {"SEGNATO S*", "SEGNATO S{1}"},
    {"PUNTO: NIENTE NELLA FINESTRA", "PUNTO: NIENTE", "NELLA FINESTRA"},
    {"PUNTO: TROPPO PICCOLO, STRINGI IL CAMPO", "PUNTO: PICCOLO,", "STRINGI IL CAMPO"},
    {"PUNTO: CONTRASTO BASSO", "PUNTO:", "CONTRASTO BASSO"},
    {"PUNTO PERSO: CONTRASTO BASSO", "PUNTO PERSO:", "CONTRASTO BASSO"},
    {"MEMORIA FINITA: RIAGGANCIA", "MEMORIA FINITA:", "RIAGGANCIA"},
    {"ID *", "IDENTIFICATO:", "{1}"},
    {"FIX: INERZIALE MUTO", "FIX:", "INERZIALE MUTO"},
    {"FIX: CALCOLATORE GUASTO", "FIX: CALCOLATORE", "GUASTO"},
    {"FIX: RSBN MUTO"},
    {"FIX: NESSUN FARO SUL CANALE *", "FIX: NESSUN FARO", "SUL CANALE {1}"},
    {"FIX: FARO RSBN NON IN VISTA", "FIX: FARO RSBN", "NON IN VISTA"},
    {"FIX: ARK MUTO"},
    {"FIX: FARO ARK NON SI SENTE", "FIX: FARO ARK", "NON SI SENTE"},
    {"FIX ARK: PRIMO RILEVAMENTO, *. ORA UN ALTRO FARO", "FIX ARK: PRIMO,", "ORA ALTRO FARO"},
    {"FIX ARK: I DUE FARI SI INCROCIANO TROPPO POCO", "FIX ARK: FARI", "TROPPO ALLINEATI"},
    {"FIX: NESSUN PUNTO", "FIX:", "NESSUN PUNTO"},
    {"FIX RIFIUTATO: * KM SONO TROPPI", "FIX RIFIUTATO:", "{1} KM, TROPPI"},
    {"FIX *: CORRETTA DI * M", "FIX: {2} M", "{1}"},
    {"ASSERVIMENTO: CALCOLATORE GUASTO", "ASSERVIMENTO:", "CALCOL. GUASTO"},
    {"ASSERVIMENTO: NESSUN BERSAGLIO SCELTO", "ASSERVIMENTO:", "NESSUN BERSAGLIO"},
    {"ASSERVIMENTO: TORRETTA DENTRO", "ASSERVIMENTO:", "TORRETTA DENTRO"},
    {"TORRETTA ASSERVITA: *", "TORRETTA SU:", "{1}"},
    {"DESIGNATO DALL'HUD: TORRETTA DENTRO", "DESIGNATO HUD:", "TORRETTA DENTRO"},
    {"DESIGNAZIONE: IL CURSORE NON TOCCA TERRA", "DESIGNAZIONE:", "NON TOCCA TERRA"},
    {"AGGANCIO: * FUORI DAL BRANDEGGIO", "FUORI BRANDEGGIO", "{1}"},
    {"TORRETTA GUASTA: DESIGNATO *", "TORRETTA GUASTA:", "{1}"},
    {"TORRETTA DENTRO: DESIGNATO *", "TORRETTA DENTRO:", "{1}"},

    // --- il combattimento vicino, l'IRST, il radar, l'IFF (volo_sensori.cpp, volo_radar_bordo.cpp)
    {"COMBATTIMENTO VICINO: SPENTO", "COMBATT. VICINO:", "SPENTO"},
    {"ВС: FASCIA VERTICALE · IRST SPENTO", "ВС: FASCIA VERT.", "IRST SPENTO"},
    {"ВС: FASCIA VERTICALE", "ВС: FASCIA", "VERTICALE"},
    {"ОПТ: CERCHIO SULL'ASSE · IRST SPENTO", "ОПТ: CERCHIO", "IRST SPENTO"},
    {"ОПТ: CERCHIO SULL'ASSE", "ОПТ: CERCHIO", "SULL'ASSE"},
    {"ШЛЕМ: ANELLO DEL CASCO · IRST SPENTO", "ШЛЕМ: ANELLO", "IRST SPENTO"},
    {"ШЛЕМ: ANELLO DEL CASCO", "ШЛЕМ: ANELLO", "DEL CASCO"},
    {"ШЛЕМ: SOLO NELLE VISTE DI CABINA", "ШЛЕМ: SOLO IN", "VISTE DI CABINA"},
    {"ШЛЕМ: *: *", "ШЛЕМ: {1}", "{2}"},
    {"ФИ0: IL CERCATORE GUARDA SULL'ASSE", "ФИ0: CERCATORE", "SULL'ASSE"},
    {"ФИ0: NESSUN CERCATORE", "ФИ0: NESSUN", "CERCATORE"},
    {"ФИ0: IL CERCATORE AGGANCIA DA SÉ*", "ФИ0: IL CERCAT.", "AGGANCIA DA SÉ"},
    {"ВС: AGGANCIA DA SOLO NELLA FASCIA", "ВС: AGGANCIA", "DA SOLO"},
    {"ВС: IL RADAR AGGANCIA DA SOLO NELLA FASCIA", "ВС: IL RADAR", "AGGANCIA DA SOLO"},
    {"ВС: COL RADAR SERVE ИЗЛ", "ВС: COL RADAR", "SERVE ИЗЛ"},
    {"IFF: SENZA CORRENTE", "IFF:", "SENZA CORRENTE"},
    {"IFF SPENTO: NESSUNA INTERROGAZIONE", "IFF SPENTO:", "NON INTERROGA"},
    {"IFF: INTERROGAZIONE * · TRACCE * · RISPOSTE * · EMETTE", "IFF: TRACCE {2}", "RISPOSTE {3}"},
    {"IFF: PERICOLO TOLTO", "IFF: PERICOLO", "TOLTO"},
    {"IFF: PERICOLO INSERITO, MA L'IFF È SPENTO", "IFF: PERICOLO,", "MA IFF SPENTO"},
    {"IFF: PERICOLO, RISPONDE COME AEREO IN EMERGENZA", "IFF: PERICOLO", "INSERITO"},
    {"IRST: AGGANCIO LASCIATO", "IRST: AGGANCIO", "LASCIATO"},
    {"IRST: AGGANCIATO · *", "IRST: AGGANCIATO", "{1}"},
    {"IRST: AGGANCIATO"},
    {"IRST: NON LO VEDE · AL RADAR", "IRST: NON VEDE,", "PASSA AL RADAR"},
    {"IRST: NESSUN BERSAGLIO LÌ", "IRST: NESSUN", "BERSAGLIO LÌ"},
    {"IRST: AGGANCIO PERSO", "IRST: AGGANCIO", "PERSO"},
    {"IRST ACCESO: CERCA, NON EMETTE", "IRST ACCESO:", "NON EMETTE"},
    {"IRST SPENTO"},
    {"AGGANCIO: IRST SPENTO", "AGGANCIO:", "IRST SPENTO"},
    {"AGGANCIO: NESSUNA TRACCIA SOTTO IL CURSORE", "AGGANCIO: NIENTE", "SOTTO IL CURSORE"},
    {"AGGANCIO: RADAR NON PRONTO", "AGGANCIO: RADAR", "NON PRONTO"},
    {"AGGANCIO: NESSUNA TRACCIA SCELTA", "AGGANCIO: SCEGLI", "UNA TRACCIA"},
    {"AGGANCIO: LA TRACCIA È FUORI DAL CAMPO DELL'IRST", "AGGANCIO: FUORI", "CAMPO DELL'IRST"},
    {"PUL: RADAR SPENTO", "PUL:", "RADAR SPENTO"},
    {"PUL: ГОТ, RADAR CALDO E ZITTO", "PUL: ГОТ, CALDO", "E ZITTO"},
    {"PUL: ГОТ, IL RADAR SI SCALDA, * S", "PUL: ГОТ,", "SI SCALDA, {1} S"},
    {"PUL: ИЗЛ, A TERRA NON EMETTE", "PUL: ИЗЛ A TERRA", "NON EMETTE"},
    {"PUL: ИЗЛ, IL RADAR CERCA ED EMETTE", "PUL: ИЗЛ,", "CERCA ED EMETTE"},
    {"PUL: ИЗЛ, EMETTERÀ APPENA CALDO", "PUL: ИЗЛ, EMETTE", "APPENA CALDO"},
    {"RADAR COLPITO: A TRATTI", "RADAR COLPITO:", "A TRATTI"},
    {"RADAR COLPITO: FUORI USO", "RADAR COLPITO:", "FUORI USO"},
    {"RADAR: AGGANCIATO · РНП", "RADAR:", "AGGANCIATO · РНП"},
    {"RADAR: NESSUN BERSAGLIO LÌ", "RADAR: NESSUN", "BERSAGLIO LÌ"},
    {"RADAR: AGGANCIO PERSO", "RADAR: AGGANCIO", "PERSO"},
    {"RADAR: AGGANCIO LASCIATO", "RADAR: AGGANCIO", "LASCIATO"},
    {"RADAR → IRST: IL RADAR TACE", "RADAR > IRST:", "IL RADAR TACE"},
    {"RADAR → IRST: L'IRST NON LO VEDE", "RADAR > IRST:", "IRST NON LO VEDE"},
    {"RADAR → IRST: IRST SPENTO", "RADAR > IRST:", "IRST SPENTO"},
    {"RADAR → IRST", "RADAR > IRST"},   // il carattere del vetro non ha la freccia: «>»
    {"RADAR: EMETTE · POTENZA RIDOTTA", "RADAR: EMETTE", "POTENZA RIDOTTA"},
    {"RADAR: EMETTE"},
    {"RADAR: GUASTO, A TRATTI", "RADAR: GUASTO,", "A TRATTI"},
    {"RADAR: GUASTO, FUORI USO", "RADAR: GUASTO,", "FUORI USO"},
    {"IRST → RADAR: RADAR SPENTO", "IRST > RADAR:", "RADAR SPENTO"},
    {"IRST → RADAR: RADAR NON PRONTO", "IRST > RADAR:", "RADAR NON PRONTO"},
    {"IRST → RADAR: EMETTE", "IRST > RADAR:", "EMETTE"},
    {"PASSAGGIO: NESSUN BERSAGLIO AGGANCIATO", "PASSAGGIO:", "NESSUN AGGANCIO"},
    {"RADAR: ОБЗ, SCOPERTA", "RADAR: ОБЗ,", "SCOPERTA"},
    {"RADAR: СНП, FINO A * TRACCE", "RADAR: СНП,", "FINO A {1} TRACCE"},
    {"POTENZA RIDOTTA: RADAR E RADAR METEO A UN TERZO", "POTENZA RIDOTTA:", "RADAR A UN TERZO"},
    {"POTENZA PIENA"},
    {"SPO-15: PROVA, SANO", "SPO-15: PROVA,", "SANO"},
    {"SPO-15: PROVA, NON RISPONDE", "SPO-15: PROVA,", "NON RISPONDE"},
    {"SPO-15: VOLUME A ZERO*", "SPO-15: VOLUME", "A ZERO"},
    {"SPO-15: VOLUME A METÀ", "SPO-15: VOLUME", "A METÀ"},
    {"SPO-15: VOLUME AL MASSIMO", "SPO-15: VOLUME", "AL MASSIMO"},

    // --- la rotta, il SAU, il Relyef, la guida d'atterraggio (volo_rotta.cpp, volo_prova.cpp, volo_comandi.cpp)
    {"ROTTA: TROPPI PUNTI", "ROTTA:", "TROPPI PUNTI"},
    {"ROTTA: NUOVO PUNTO *", "NUOVO PUNTO:", "{1}"},
    {"ROTTA: TOLTO IL PUNTO *", "TOLTO IL PUNTO:", "{1}"},
    {"ROTTA: QUEL PUNTO NON SI SPOSTA", "ROTTA: IL PUNTO", "NON SI SPOSTA"},
    {"ROTTA: SPOSTATO IL PUNTO *", "PUNTO SPOSTATO:", "{1}"},
    {"ROTTA: TROPPO VICINO AL LIMITE DELLA ZONA", "ROTTA: VICINO", "AL LIMITE ZONA"},
    {"ROTTA: DIRETTI AL PUNTO *", "ROTTA: DIRETTI A", "{1}"},
    {"ROTTA: NESSUN PUNTO DAVANTI", "ROTTA: NESSUN", "PUNTO DAVANTI"},
    {"ROTTA: * TROPPO VICINO AL LIMITE: SAU IN QUOTA", "{1}:", "TROPPO AL LIMITE"},
    {"ROTTA FINITA: SAU IN QUOTA", "ROTTA FINITA:", "SAU IN QUOTA"},
    {"IPPODROMO SPENTO"},
    {"IPPODROMO: FUORI DALLA ZONA", "IPPODROMO:", "FUORI DALLA ZONA"},
    {"IPPODROMO"},
    {"CIRCUITAZIONE SPENTA", "CIRCUITAZIONE", "SPENTA"},
    {"CIRCUITAZIONE: NESSUN PUNTO", "CIRCUITAZIONE:", "NESSUN PUNTO"},
    {"CIRCUITAZIONE SU *", "CIRCUITAZIONE SU", "{1}"},
    {"RELYEF: RADIOALTIMETRO MUTO", "RELYEF:", "RADIOALT. MUTO"},
    {"RELYEF: REGOLAZIONE DURA", "RELYEF:", "REGOLAZIONE DURA"},
    {"RELYEF SPENTO"},
    {"SAU: SEGUE IL SUOLO, RELYEF EMETTE", "SAU SEGUE SUOLO,", "RELYEF EMETTE"},
    {"RELYEF: DIRETTORE SULL'HUD, EMETTE", "RELYEF: EMETTE,", "DIRETTORE SU HUD"},
    {"SAU SCOLLEGATO: RESTA IL DIRETTORE", "SAU SCOLLEGATO:", "RESTA DIRETTORE"},
    {"CABRATA AUTOMATICA", "CABRATA", "AUTOMATICA"},
    {"CABRATA FINITA: SAU IN QUOTA, RELYEF SPENTO", "CABRATA FINITA:", "SAU IN QUOTA"},
    {"SAU SPENTO"},
    {"SAU ROTTA VERSO *", "SAU ROTTA VERSO", "{1}"},
    {"RIT: SULLA BASE, SAU IN CIRCUITAZIONE", "RIT: SULLA BASE,", "CIRCUITAZIONE"},
    {"SAU: LIMITE DELLA ZONA, RIENTRO", "SAU: LIMITE ZONA", "RIENTRO"},
    {"VICINI AL LIMITE DELLA ZONA", "VICINI AL LIMITE", "DELLA ZONA"},
    {"CALCOLATORE: NAV, AL PROSSIMO PUNTO", "CALCOLATORE: NAV", "PROSSIMO PUNTO"},
    {"CALCOLATORE: ATT, AL PROSSIMO PUNTO", "CALCOLATORE: ATT", "PROSSIMO PUNTO"},
    {"CALCOLATORE: RIT, ALLA BASE", "CALCOLATORE: RIT", "ALLA BASE"},
    {"CALCOLATORE: RIT, NESSUNA BASE NOSTRA NEL TEATRO", "CALCOLATORE: RIT", "NESSUNA BASE"},
    {"GUIDA SPENTA"},
    {"GUIDA: *", "GUIDA:", "{1}"},
    {"PIANO FINITO: SI RIENTRA ALLA SOSNA", "PIANO FINITO:", "SI VA ALLA SOSNA"},
    {"TORRE *: AUTORIZZATO, VENGA", "TORRE {1}:", "AUTORIZZATO"},
    {"TORRE: LAMPADA ROSSA, ASPETTA", "TORRE: ROSSO,", "ASPETTA"},
    {"TORRE: LAMPADA VERDE, PISTA LIBERA. RADIO MUTA", "TORRE: VERDE,", "PISTA LIBERA"},
    {"PARTITO SENZA IL VERDE DELLA TORRE", "PARTITO SENZA", "IL VERDE"},

    // --- il carrello, i freni, il contatto, l'acqua, l'eiezione, il pilota (volo_prova.cpp, volo_comandi.cpp, volo_effetti.cpp)
    {"CARRELLO: LA LEVA NON VA, C'È PESO SULLE RUOTE", "CARRELLO: LEVA", "FERMA, C'È PESO"},
    {"CARRELLO: LEVA GIÙ", "CARRELLO:", "LEVA GIÙ"},
    {"CARRELLO: LEVA SU", "CARRELLO:", "LEVA SU"},
    {"CARRELLO D'EMERGENZA: TENTATIVI FINITI", "CARRELLO EMERG.:", "TENTATIVI FINITI"},
    {"CARRELLO D'EMERGENZA: * GAMBA SBLOCCATA", "CARRELLO EMERG.:", "{1} SBLOCCATA"},
    {"CARRELLO D'EMERGENZA: * GAMBE SBLOCCATE", "CARRELLO EMERG.:", "{1} SBLOCCATE"},
    {"IDRAULICA 1: IL CARRELLO L'HA ROTTA, PERDE", "IDRAULICA 1:", "ROTTA, PERDE"},
    {"FRENO DI STAZIONAMENTO TIRATO", "FRENO DI STAZ.:", "TIRATO"},
    {"FRENO DI STAZIONAMENTO VIA", "FRENO DI STAZ.:", "VIA"},
    {"IL TAPPO HA CEDUTO: GOMMA A TERRA, *", "GOMMA A TERRA:", "{1}"},
    {"GOMMA SCOPPIATA: TROPPO VELOCE, *", "GOMMA SCOPPIATA:", "{1}"},
    {"CONTATTO BUONO"},
    {"CONTATTO DURO"},
    {"CONTATTO MOLTO DURO", "CONTATTO", "MOLTO DURO"},
    {"L'ALA HA TOCCATO"},
    {"LA CODA HA TOCCATO", "LA CODA", "HA TOCCATO"},
    {"PARACADUTE FRENO"},
    {"PARACADUTE SGANCIATO", "PARACADUTE", "SGANCIATO"},
    {"PARACADUTE STRAPPATO: TROPPO VELOCE", "PARACADUTE", "STRAPPATO"},
    {"PANCIA: CONTATTO *", "PANCIA: CONTATTO", "{1}"},
    {"FUOCO A BORDO: VIA DI LÌ", "FUOCO A BORDO:", "VIA DI LÌ"},
    {"PILOTA FERITO"},
    {"IL PILOTA È FERITO", "IL PILOTA", "È FERITO"},
    {"L'ACQUA L'HA SPEZZATO", "L'ACQUA", "L'HA SPEZZATO"},
    {"AMMARAGGIO DURO"},
    {"AMMARAGGIO"},
    {"GALLEGGIA: FUORI, PRIMA CHE AFFONDI", "GALLEGGIA:", "FUORI, AFFONDA"},
    {"L'AEREO AFFONDA"},
    {"SCARICO CHIUSO"},
    {"SCARICO APERTO"},
    {"SCARICO: NON COL POSTBRUCIATORE", "SCARICO: NON COL", "POSTBRUCIATORE"},
    {"EIEZIONE: ANCORA UNA VOLTA PER USCIRE", "EIEZIONE: ANCORA", "UNA VOLTA"},
    {"EIEZIONE"},
    {"IN ACQUA"},
    {"IL PILOTA NON CE L'HA FATTA", "IL PILOTA NON", "CE L'HA FATTA"},
    {"IL PILOTA È A TERRA, FERITO", "PILOTA A TERRA,", "FERITO"},
    {"IL PILOTA È A TERRA", "IL PILOTA", "È A TERRA"},
    {"IL PILOTA HA PERSO CONOSCENZA: MANCA L'OSSIGENO", "PILOTA SVENUTO:", "MANCA L'OSSIGENO"},
    {"IL PILOTA HA PERSO CONOSCENZA: TROPPI G", "PILOTA SVENUTO:", "TROPPI G"},
    {"IL PILOTA TORNA IN SÉ", "IL PILOTA", "TORNA IN SÉ"},
    {"DENTRO LA CELLA"},
    {"GRANDINE: RIVESTIMENTO DANNEGGIATO", "GRANDINE: DANNI", "AL RIVESTIMENTO"},

    // --- la radio e l'autenticazione (volo_radio.cpp, autenticazione.cpp, volo_comandi.cpp)
    {"RADIO COLPITA: SI SENTE MALE", "RADIO COLPITA:", "SI SENTE MALE"},
    {"RADIO COLPITA: MUTA", "RADIO COLPITA:", "MUTA"},
    {"RADIO: SILENZIO INSERITO, IL TASTO NON EMETTE", "RADIO: SILENZIO,", "NON EMETTE"},
    {"DAL COMANDO: CODICE NUOVO *, IL VECCHIO NON VALE", "COMANDO: CODICE", "NUOVO {1}"},
    {"RICONOSCIUTO A VISTA: IL CACCIA HA CAPITO", "RICONOSCIUTO", "A VISTA"},
    {"AUTENTICAZIONE: CODICE D'EMERGENZA, SFIDA *", "AUTENTICAZIONE:", "EMERG., SFIDA {1}"},
    {"AUTENTICAZIONE: CODICE DI MISSIONE", "AUTENTICAZIONE:", "CODICE MISSIONE"},
    {"AUTENTICAZIONE: NESSUNA RISPOSTA", "AUTENTICAZIONE:", "NESSUNA RISPOSTA"},
    {"AUTENTICAZIONE: CODICE SBAGLIATO", "AUTENTICAZIONE:", "CODICE SBAGLIATO"},
    {"AUTENTICAZIONE RESPINTA: PER I NOSTRI SEI IGNOTO", "AUTENT. RESPINTA", "SEI UN IGNOTO"},
    {"LAMPO SENZA RICHIESTA", "LAMPO SENZA", "RICHIESTA"},
    {"AUTENTICATO: PER MEZZ'ORA SEI DEI NOSTRI", "AUTENTICATO:", "PER MEZZ'ORA"},

    // --- gli interruttori e le leve della cabina (volo_comandi.cpp)
    {"ARMAMENTO INSERITO", "ARMAMENTO", "INSERITO"},
    {"ARMAMENTO DISINSERITO", "ARMAMENTO", "DISINSERITO"},
    {"AVVIO: POMPA D'ACCENSIONE SPENTA", "AVVIO: POMPA", "ACCENS. SPENTA"},
    {"AVVIO: I MOTORI SONO ACCESI", "AVVIO: MOTORI", "GIÀ ACCESI"},
    {"COMPENSATORE: I COMANDI ELETTRICI COMPENSANO DA SOLI", "COMPENSATORE:", "FA DA SÉ"},
    {"AEROFRENO: APERTO, RESTA COSÌ", "AEROFRENO:", "APERTO, FISSO"},
    {"AEROFRENO: CHIUSO", "AEROFRENO:", "CHIUSO"},
    {"REGISTRATORE SPENTO*", "REGISTRATORE", "SPENTO"},
    {"REGISTRATORE ACCESO: IL NASTRO GIRA", "REG. ACCESO:", "IL NASTRO GIRA"},
    {"REGISTRATORE ACCESO: IL NASTRO È FINITO", "REG. ACCESO:", "NASTRO FINITO"},
    {"SEGNO SUL NASTRO"},
    {"SEGNO: IL NASTRO È FERMO", "SEGNO: IL NASTRO", "È FERMO"},
    {"COMBATTIMENTO VICINO: NON COLLEGATO", "COMBATT. VICINO:", "NON COLLEGATO"},
    {"INTERROGAZIONE IFF: NON COLLEGATO", "INTERROGAZ. IFF:", "NON COLLEGATO"},
    {"TIRO DEL CANNONE: NON COLLEGATO", "TIRO CANNONE:", "NON COLLEGATO"},
    {"MODO DEL CALCOLATORE: NON COLLEGATO", "MODO CALCOLAT.:", "NON COLLEGATO"},
    {"REGISTRATORE: IL NASTRO VA SEMPRE: NON COLLEGATO", "REGISTRATORE:", "NON COLLEGATO"},
    {"STAZIONE: NON COLLEGATO", "STAZIONE:", "NON COLLEGATO"},
    {"GETTO: NON COLLEGATO", "GETTO:", "NON COLLEGATO"},
    {"SEQUENZA: NON COLLEGATO", "SEQUENZA:", "NON COLLEGATO"},
    {"PROGRAMMA: NON COLLEGATO", "PROGRAMMA:", "NON COLLEGATO"},
    {"DISTURBO: NON COLLEGATO", "DISTURBO:", "NON COLLEGATO"},
    {"LOCALIZZATORE: NON COLLEGATO", "LOCALIZZATORE:", "NON COLLEGATO"},
    {"POTENZA RIDOTTA: NON COLLEGATO", "POTENZA RIDOTTA:", "NON COLLEGATO"},
    {"IFF PERICOLO: NON COLLEGATO", "IFF PERICOLO:", "NON COLLEGATO"},
    {"IRST: NON COLLEGATO", "IRST:", "NON COLLEGATO"},
    {"PUL: NON COLLEGATO", "PUL:", "NON COLLEGATO"},
    {"COMPENSATORE: NON COLLEGATO", "COMPENSATORE:", "NON COLLEGATO"},
    {"VOLUME SPO-15: NON COLLEGATO", "VOLUME SPO-15:", "NON COLLEGATO"},

    // --- i sistemi dell'aereo: motori, idraulica, serbatoi, schegge (sistemi.cpp), elettrico e apparati (avionica.cpp)
    {"SCHEGGE: TORRETTA GUASTA", "SCHEGGE:", "TORRETTA GUASTA"},
    {"SCHEGGE: BAIA BLOCCATA APERTA", "SCHEGGE: BAIA", "BLOCCATA APERTA"},
    {"SCHEGGE: IDRAULICA * PERDE", "IDRAULICA {1}:", "PERDE"},
    {"SCHEGGE: SERBATOIO *: ARIETE, SQUARCIATO", "SERBATOIO {1}:", "SQUARCIATO"},
    {"SCHEGGE: SERBATOIO * FORATO", "SERBATOIO {1}:", "FORATO"},
    {"SCHEGGE: RIVESTIMENTO, FIRMA ×*", "RIVESTIMENTO:", "FIRMA ×{1}"},
    {"SCHEGGE: * DISTRUTTO", "{1}:", "DISTRUTTO"},
    {"SCHEGGE: *, PERDE OLIO", "{1}:", "PERDE OLIO"},
    {"SCHEGGE: *, COMPRESSORE COLPITO", "{1}:", "COMPR. COLPITO"},
    {"SCHEGGE: *, DI STRISCIO", "{1}:", "DI STRISCIO"},
    {"SCHEGGE: * GRIPPATO", "{1}:", "GRIPPATO"},
    {"SCHEGGE: * DANNEGGIATO", "{1}:", "DANNEGGIATO"},
    {"SCHEGGE: * FUORI USO", "{1}:", "FUORI USO"},
    {"SCHEGGE: * A TRATTI", "{1}:", "A TRATTI"},
    {"MOTORE *: HA INGOIATO QUALCOSA", "MOTORE {1}:", "CORPO ESTRANEO"},
    {"MOTORE *: OLIO, BASSA PRESSIONE", "MOTORE {1}: OLIO", "BASSA PRESSIONE"},
    {"MOTORE *: I CUSCINETTI HANNO CEDUTO, GRIPPATO", "MOTORE {1}:", "GRIPPATO"},
    {"MOTORE *: POMPAGGIO", "MOTORE {1}:", "POMPAGGIO"},
    {"MOTORE * SPENTO DAL POMPAGGIO", "MOTORE {1} SPENTO", "DAL POMPAGGIO"},
    {"MOTORE * RIACCESO", "MOTORE {1}", "RIACCESO"},
    {"MOTORE *: RIACCENSIONE FALLITA", "MOTORE {1}:", "RIACC. FALLITA"},
    {"MOTORE * SPENTO", "MOTORE {1} SPENTO"},
    {"MOTORE *: NON SI RIACCENDE", "MOTORE {1}:", "NON SI RIACCENDE"},
    {"MOTORE *: NON CON IL FUOCO", "MOTORE {1}:", "NON COL FUOCO"},
    {"MOTORE *: TROPPO LENTI O TROPPO ALTI", "MOTORE {1}:", "LENTI O ALTI"},
    {"MOTORE *: RIACCENSIONE IN CORSO", "MOTORE {1}:", "SI RIACCENDE"},
    {"IL MOTORE * È ESPLOSO", "IL MOTORE {1}", "È ESPLOSO"},
    {"FUOCO AL MOTORE *", "FUOCO AL", "MOTORE {1}"},
    {"FUOCO AL SERBATOIO *", "FUOCO AL", "SERBATOIO {1}"},
    {"IL FUOCO HA RAGGIUNTO L'IDRAULICA *", "FUOCO: RAGGIUNTA", "L'IDRAULICA {1}"},
    {"UN SOLO IMPIANTO IDRAULICO", "UN SOLO IMPIANTO", "IDRAULICO"},
    {"IDRAULICA PERSA: COMANDI BLOCCATI", "IDRAULICA PERSA:", "COMANDI BLOCCATI"},
    {"SERBATOIO *: SI È RICHIUSO", "SERBATOIO {1}:", "SI È RICHIUSO"},
    {"IL FUOCO AL SERBATOIO SI È SPENTO*", "FUOCO SERBATOIO:", "SPENTO, È VUOTO"},
    {"IL SERBATOIO È ESPLOSO", "IL SERBATOIO", "È ESPLOSO"},
    {"ESTINTORE SCARICATO SUL MOTORE *", "ESTINTORE SUL", "MOTORE {1}"},
    {"FUOCO SPENTO SUL MOTORE *", "FUOCO SPENTO SUL", "MOTORE {1}"},
    {"ESTINTORE SCARICO, IL MOTORE * BRUCIA ANCORA", "ESTINTORE VUOTO:", "MOTORE {1} BRUCIA"},
    {"SEQUENZA DEI SERBATOI: MANUALE*", "SEQ. SERBATOI:", "MANUALE"},
    {"SEQUENZA DEI SERBATOI: AUTOMATICA", "SEQ. SERBATOI:", "AUTOMATICA"},
    {"POMPA * SPENTA", "POMPA {1} SPENTA"},
    {"POMPA * ACCESA", "POMPA {1} ACCESA"},
    {"SERBATOIO * ISOLATO", "SERBATOIO {1}", "ISOLATO"},
    {"BATTERIA INSERITA", "BATTERIA", "INSERITA"},
    {"BATTERIA DISINSERITA", "BATTERIA", "DISINSERITA"},
    {"GENERATORI PERSI: A BATTERIA", "GENERATORI PERSI", "A BATTERIA"},
    {"GENERATORI: CORRENTE TORNATA", "GENERATORI:", "CORRENTE TORNATA"},
    {"BATTERIA ESAURITA: COMANDI PERSI", "BATTERIA FINITA:", "COMANDI PERSI"},
    {"INERZIALE: ALLINEAMENTO PERSO", "INERZIALE:", "ALLINEAM. PERSO"},

    // --- la struttura e le superfici (nucleo: struttura.cpp, configurazione.cpp; volo_comandi.cpp)
    {"ALA SINISTRA, RADICE: *", "ALA SIN. RADICE", "{1}"},
    {"ALA DESTRA, RADICE: *", "ALA DES. RADICE", "{1}"},
    {"ALA SINISTRA, ESTERNA: *", "ALA SIN. ESTERNA", "{1}"},
    {"ALA DESTRA, ESTERNA: *", "ALA DES. ESTERNA", "{1}"},
    {"DERIVA SINISTRA: *", "DERIVA SINISTRA:", "{1}"},
    {"DERIVA DESTRA: *", "DERIVA DESTRA:", "{1}"},
    {"FUSOLIERA: *", "FUSOLIERA:", "{1}"},
    {"CODA: *", "CODA:", "{1}"},
    {"UN PEZZO DI STRUTTURA SE NE VA", "STRUTTURA: UN", "PEZZO SE NE VA"},
    {"UN PEZZO SE NE VA", "UN PEZZO", "SE NE VA"},
    {"FLAP * STRAPPATO", "FLAP {1}", "STRAPPATO"},
    {"FLAP * BLOCCATO*", "FLAP {1}", "BLOCCATO"},
    {"AEROFRENO STRAPPATO", "AEROFRENO", "STRAPPATO"},
    {"AEROFRENO BLOCCATO", "AEROFRENO", "BLOCCATO"},
    {"GAMBA *: *", "GAMBA {1}:", "{2}"},

    // --- gli schemi che cominciano con la parte che cambia: un'arma in volo, un sito, un apparato
    {"* N. *: TROPPO LENTO, NON GUIDA PIÙ", "{1} N. {2}:", "NON GUIDA PIÙ"},
    {"* N. *: SEGUE UN BENGALA", "{1} N. {2}:", "SEGUE UN BENGALA"},
    {"* N. *: BERSAGLIO PERSO (*), VA DRITT*", "{1}: PERSO", "{3}"},
    {"* N. *: BATTERIA FINITA, SI PERDE", "{1} N. {2}:", "BATTERIA FINITA"},
    {"* N. *: IL RADAR È TORNATO, LO RIPRENDE", "{1} N. {2}:", "RADAR RIPRESO"},
    {"* N. *: IL RADAR TACE, MEMORIA", "{1} N. {2}:", "RADAR TACE, MEM."},
    {"* N. *: MEMORIA FINITA, VA SULL'ULTIMO PUNTO", "{1} N. {2}:", "MEMORIA FINITA"},
    {"* N. *: ABBATTUTO * · A * M", "{1}: ABBATTUTO", "{3}"},
    {"* N. *: A SEGNO, DANNEGGIATO * · A * M*", "{1}: A SEGNO", "{3}"},
    {"* N. *: A TERRA · MANCATO DI * M", "{1}: A TERRA", "MANCATO, {3} M"},
    {"* N. *: A TERRA NON ARMATO, INTERO", "{1}: A TERRA", "NON ARMATO"},
    {"* N. *: A TERRA", "{1} N. {2}:", "A TERRA"},
    {"* N. *: AUTODISTRUZIONE · MANCATO DI * M", "{1}: MANCATO", "AUTODISTRUZIONE"},
    {"* N. *: AUTODISTRUZIONE · MANCATO", "{1}: MANCATO", "AUTODISTRUZIONE"},
    {"* N. *: FINE DEL VOLO · MANCATO DI * M", "{1}: MANCATO", "FINE VOLO, {3} M"},
    {"* N. *: FINE DEL VOLO · MANCATO", "{1}: MANCATO", "FINE DEL VOLO"},
    {"*: SENZA ILLUMINAZIONE (*)", "ILLUMINAZ. PERSA", "{2}"},
    {"*: NESSUNA RISPOSTA PER NOI", "{1}:", "NESSUNA RISPOSTA"},
    {"*: guida persa, mancato di * m", "{1}", "PERSO, A {2} M"},
    {"*: mancato di * m", "{1}", "MANCATO, {2} M"},
    {"*: mancato", "{1}", "MANCATO"},
    {"* FUORI USO", "{1}", "FUORI USO"},
    {"* A TRATTI", "{1}", "A TRATTI"},
    {"* DISINSERITO", "{1}", "DISINSERITO"},
    {"* INSERITO", "{1}", "INSERITO"},
    {"GENERATORE *", "GENERATORE {1}"},   // la riga dell'Ekran: dopo «GENERATORE 1 DISINSERITO», che è dell'interruttore
};

// Le parti che cambiano e che hanno una forma corta scritta apposta: i motivi, le zone, i nomi lunghi che tornano spesso
struct Nota {
    const char* lunga;
    const char* corta;
};
constexpr Nota NOTE[] = {
    {"SOVRACCARICO, UN COLPO SECCO", "COLPO SECCO"},
    {"UNA VIA DI CARICO PERSA", "VIA CARICO PERSA"},
    {"COLPITA, UNA VIA DI CARICO PERSA", "COLP., VIA PERSA"},
    {"COLPITA, UNA CRICCA", "COLPITA, CRICCA"},
    {"PERSA, UN PEZZO", "PERSO UN PEZZO"},
    {"TROPPO DURO, HA CEDUTO", "HA CEDUTO"},
    {"FUORI PISTA, HA CEDUTO", "HA CEDUTO"},
    {"TROPPO VELOCI PER ESTRARLA, INCASTRATA", "INCASTRATA"},
    {"GANCIO ROTTO, È FUORI", "GANCIO ROTTO"},
    {"COLPITA, GIOCO NELL'ATTACCO", "COLPITA: GIOCO"},
    {"SENZA ILLUMINAZIONE", "SENZA ILLUMINAZ."},
    {"NON SENTE GLI EMETTITORI", "NON SENTE EMETT."},
    {"UN AEREO MILITARE", "UN MILITARE"},
    {"un aereo della NATO", "AEREO DELLA NATO"},
};

std::size_t byte_di(const std::string& s, std::size_t lettere) {   // dove finiscono le prime n lettere, senza spezzare un carattere di più byte
    std::size_t i = 0;
    for (std::size_t viste = 0; i < s.size(); ++i)
        if ((static_cast<unsigned char>(s[i]) & 0xC0) != 0x80 && viste++ == lettere) break;
    return i;
}

// Le parti che cambiano, in maiuscolo come il resto dell'avviso; le sigle con una cifra restano come le scrive il gioco («Kh-29T», «Igla-1»)
std::string maiuscole(const std::string& s) {
    std::string r;
    for (std::size_t i = 0; i < s.size();) {
        std::size_t j = i;
        while (j < s.size() && s[j] != ' ') ++j;
        std::string parola = s.substr(i, j - i);
        if (std::none_of(parola.begin(), parola.end(), [](char c) { return c >= '0' && c <= '9'; }))
            for (std::size_t k = 0; k < parola.size(); ++k) {
                const auto c = static_cast<unsigned char>(parola[k]);
                if (c >= 'a' && c <= 'z') parola[k] = static_cast<char>(c - 32);
                // à, ä, è, é, ì, ò, ö, ù, ü: il carattere del vetro ha le loro maiuscole
                else if (c == 0xC3 && k + 1 < parola.size() && static_cast<unsigned char>(parola[k + 1]) >= 0xA0 && static_cast<unsigned char>(parola[k + 1]) <= 0xBC &&
                         static_cast<unsigned char>(parola[k + 1]) != 0xB7)
                    parola[k + 1] = static_cast<char>(static_cast<unsigned char>(parola[k + 1]) - 0x20);
            }
        r += parola;
        while (j < s.size() && s[j] == ' ') r += s[j++];
        i = j;
    }
    return r;
}

// una parola che non può restare in fondo a un nome accorciato: «PATRIOT DELLA» torna «PATRIOT»
bool parola_appesa(const std::string& p) {
    static constexpr std::array<const char*, 30> APPESE{"DI", "DEL", "DELLA", "DELLO", "DEI", "DELLE", "DA", "DAL", "DALLA", "A", "AL", "ALLA", "E", "IL", "LA",
                                                        "LO", "I", "LE", "SU", "SUL", "SULLA", "CON", "PER", "IN", "SENZA", "PRESSO", "UN", "UNA", "D'UN", "TRA"};
    const std::string m = maiuscole(p);
    return std::any_of(APPESE.begin(), APPESE.end(), [&m](const char* a) { return m == a; });
}

void pulisci_fine(std::string& s) {   // via gli spazi e la punteggiatura rimasti in fondo dopo un taglio
    for (;;) {
        if (!s.empty() && std::strchr(" ,;:.", s.back())) s.pop_back();
        else if (s.size() >= 2 && s.compare(s.size() - 2, 2, "·") == 0) s.erase(s.size() - 2);
        else break;
    }
}

// Lo schema combacia con tutta la frase? Gli asterischi prendono il meno possibile, da sinistra; `parti` le parti prese, nell'ordine
bool combacia(const char* schema, const char* s, std::vector<std::string>& parti) {
    if (*schema == '\0') return *s == '\0';
    if (*schema != '*') return *schema == *s && combacia(schema + 1, s + 1, parti);
    const std::size_t qui = parti.size();
    for (const char* fine = s;; ++fine) {
        parti.resize(qui);
        parti.emplace_back(s, fine);
        if (combacia(schema + 1, fine, parti)) return true;
        if (*fine == '\0') break;
    }
    parti.resize(qui);
    return false;
}

std::string taglia_con_puntini(const std::string& s) {
    if (conta_lettere(s) <= L) return s;
    std::string r = s.substr(0, byte_di(s, L - 1));
    while (!r.empty() && r.back() == ' ') r.pop_back();
    return r + "…";
}

// Una riga dal suo modello: le parti al loro posto, e se la riga passa le sedici lettere si accorcia la parte più lunga, quanto serve
std::string componi(const char* modello, const std::vector<std::string>& parti) {
    struct Pezzo {
        std::string testo;
        bool parte = false;
    };
    std::vector<Pezzo> pezzi;
    for (const char* p = modello; *p;) {
        if (*p == '{' && p[1] >= '1' && p[1] <= '9') {
            const std::size_t k = static_cast<std::size_t>(p[1] - '1');
            std::string v = k < parti.size() ? parti[k] : std::string();
            while (!v.empty() && v.front() == ' ') v.erase(0, 1);
            while (!v.empty() && v.back() == ' ') v.pop_back();
            p += 2;
            if (*p == 'u' || *p == 'p') {
                const std::size_t sp = v.rfind(' ');
                if (*p == 'u') v = sp == std::string::npos ? v : v.substr(sp + 1);
                else v = sp == std::string::npos ? std::string() : v.substr(0, sp);
                ++p;
            }
            if (*p == '}') ++p;
            for (const Nota& n : NOTE)
                if (v == n.lunga) v = n.corta;
            v = maiuscole(v);
            pezzi.push_back({std::move(v), true});
        } else {
            if (pezzi.empty() || pezzi.back().parte) pezzi.push_back({});
            pezzi.back().testo += *p++;
        }
    }
    const auto lunghezza = [&] {
        std::size_t n = 0;
        for (const Pezzo& q : pezzi) n += conta_lettere(q.testo);
        return n;
    };
    for (int giro = 0; giro < 8 && lunghezza() > L; ++giro) {
        Pezzo* lungo = nullptr;
        for (Pezzo& q : pezzi)
            if (q.parte && (!lungo || conta_lettere(q.testo) > conta_lettere(lungo->testo))) lungo = &q;
        if (!lungo || conta_lettere(lungo->testo) <= 1) break;
        const std::size_t ora = conta_lettere(lungo->testo), troppo = lunghezza() - L;
        lungo->testo = accorcia_avviso(lungo->testo, ora > troppo ? ora - troppo : 1);
    }
    std::string r;
    for (const Pezzo& q : pezzi) r += q.testo;
    while (!r.empty() && r.back() == ' ') r.pop_back();
    return taglia_con_puntini(r);   // non dovrebbe servire: è la cintura per un testo fisso scritto troppo lungo
}

// Il ripiego dichiarato: una riga se ci sta; se no prima e dopo i due punti; se no a capo una volta fra due parole. «…» dove taglia
std::vector<std::string> ripiego(const std::string& riga) {
    if (conta_lettere(riga) <= L) return {riga};
    std::string a, b;
    if (const std::size_t dp = riga.find(": "); dp != std::string::npos && dp > 0) {
        a = riga.substr(0, dp + 1), b = riga.substr(dp + 2);
        if (conta_lettere(a) > L) a = taglia_con_puntini(riga.substr(0, dp));
    } else {
        const std::vector<std::string> r = righe_avviso(riga, L, 0);
        a = r.empty() ? std::string() : r[0];
        for (std::size_t i = 1; i < r.size(); ++i) b += (i > 1 ? " " : "") + r[i];
    }
    std::vector<std::string> righe;
    if (!a.empty()) righe.push_back(taglia_con_puntini(a));
    if (!b.empty()) righe.push_back(taglia_con_puntini(b));
    return righe;
}

}  // namespace

std::string accorcia_avviso(const std::string& s, std::size_t lettere) {
    std::string r = s;
    if (conta_lettere(r) <= lettere) return r;
    // la parentesi è una precisazione: «9M32M (Strela-2M)» resta «9M32M»
    if (const std::size_t ap = r.find(" ("); ap != std::string::npos && ap > 0) {
        const std::size_t ch = r.find(')', ap);
        r.erase(ap, ch == std::string::npos ? std::string::npos : ch - ap + 1);
        pulisci_fine(r);
    }
    // poi le ultime parole, finché ne resta una
    while (conta_lettere(r) > lettere) {
        const std::size_t sp = r.rfind(' ');
        if (sp == std::string::npos || sp == 0) break;
        r.erase(sp);
        pulisci_fine(r);
        // e non si lascia in fondo un articolo o una preposizione
        for (std::size_t u = r.rfind(' '); u != std::string::npos && u > 0 && parola_appesa(r.substr(u + 1)); u = r.rfind(' ')) {
            r.erase(u);
            pulisci_fine(r);
        }
    }
    if (conta_lettere(r) <= lettere) return r;
    // una parola sola troppo lunga: troncata, col punto dell'abbreviazione
    if (lettere <= 1) return r.substr(0, byte_di(r, lettere));
    r.erase(byte_di(r, lettere - 1));
    pulisci_fine(r);
    return r + ".";
}

AvvisoCorto avviso_corto_di(const std::string& riga) {
    AvvisoCorto a;
    if (riga.empty()) return a;
    std::vector<std::string> parti;
    for (const Voce& v : TABELLA) {
        parti.clear();
        if (!combacia(v.schema, riga.c_str(), parti)) continue;
        if (!v.r1) {
            if (conta_lettere(riga) > L) break;   // segnata «com'è» ma non ci sta: al ripiego, e la prova lo vede
            a.righe.push_back(riga);
            return a;
        }
        for (const char* m : {v.r1, v.r2})
            if (m)
                if (std::string r = componi(m, parti); !r.empty()) a.righe.push_back(std::move(r));
        if (!a.righe.empty()) return a;
        break;
    }
    a.righe = ripiego(riga);
    a.ripiego = true;
    return a;
}

std::vector<std::string> avviso_corto(const std::string& riga) { return avviso_corto_di(riga).righe; }

std::vector<std::string> stringi_avviso(const std::vector<std::string>& righe) {
    std::vector<std::string> r;
    for (const std::string& s : righe)
        if (r.size() < AVVISO_CORTO_RIGHE && !s.empty()) r.push_back(conta_lettere(s) <= L ? s : accorcia_avviso(s, L));
    return r;
}

}  // namespace prizrak
