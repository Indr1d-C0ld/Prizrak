#include "scena_replay.hpp"

#include "disposizioni.hpp"

#include "qualita.hpp"

#include <fstream>

#include "missione_rapida.hpp"
#include "volo_prova.hpp"

#include <cstdio>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>

#include "grafica/tela.hpp"

namespace prizrak {

bool versione_prima_di_055(const std::string& v) {
    int a = 0, b = 0;
    return std::sscanf(v.c_str(), "%d.%d", &a, &b) == 2 && (a == 0 && b < 55);
}


namespace {

ScenaReplay::TipoEvento tipo_di(const std::string& s) {
    using T = ScenaReplay::TipoEvento;
    const auto inizia = [&s](const char* p) { return s.rfind(p, 0) == 0; };
    if (inizia("visto dal") || inizia("perso dal") || inizia("illuminato")) return T::scoperta;
    if (inizia("SGANCIO") || inizia("IMPATTO") || inizia("LASER") || inizia("BOMBA") || inizia("KAB")) return T::arma;
    // i lanci del Prizrak (0.77: «LANCIO Kh-58 N. 1 · …», «LANCIO NEGATO: …») sono armi sue, non minacce come «LANCIO MIM-23B DA …»
    if (inizia("LANCIO NEGATO") || (inizia("LANCIO") && s.find(" N. ") != std::string::npos)) return T::arma;
    if (inizia("LANCIO") || inizia("SCOPPIO") || inizia("ABBATTUTO") || inizia("COLPITO")) return T::minaccia;
    if (inizia("DANNEGGIATO") || inizia("FUORI USO")) return T::danno;
    return T::rotta;
}

constexpr double ANTICIPO_SALTO_S = 2.0;   // ai salti si arriva un po' prima dell'evento, per vederlo accadere

}  // namespace

ScenaReplay::ScenaReplay(const std::string& d, RegistroComandi nastro, RegolazioniBrandeggio r)
    : dati_(d),
      nastro_(std::move(nastro)),
      b7_(Carattere::carica(d + "/stile/caratteri/gost_b7.fnt")),
      b10_(Carattere::carica(d + "/stile/caratteri/gost_b10.fnt")),
      a14_(Carattere::carica(d + "/stile/caratteri/gost_a14.fnt")),
      fosforo_(Carattere::carica(d + "/stile/caratteri/fosforo_5x7.fnt")) {
    const auto& testa = nastro_.testa;
    std::string f = testa.missione + ".toml";
    if (testa.testo_missione.empty()) {
        // Senza scheda nel nastro si cerca quella del gioco o dell'editor, o si rigenera la rapida.
        f = d + "/missioni/" + f;
        if (!std::filesystem::exists(f)) f = "replay/missioni/" + testa.missione + ".toml";
        ParametriRapida pr;
        if (!std::filesystem::exists(f) && testa.missione.rfind("rapida_", 0) == 0 && ParametriRapida::da_codice(testa.missione.substr(7), pr)) {
            const VoloProva teatro(d);
            std::filesystem::create_directories("replay/missioni");
            std::ofstream(f) << genera_rapida(pr, d, teatro.terreno(), teatro.luoghi()).toml;
        }
        if (!std::filesystem::exists(f)) throw std::runtime_error("replay: manca la missione «" + testa.missione + "» (" + f + ")");
    }
    {
        // Fino alla 0.65 era spianata solo la Sosna: linee di vista e radar di quel volo erano su quel terreno
        int a = 0, b = 0;
        VoloProva::usa_terreno_di_allora(std::sscanf(nastro_.testa.regole_di().c_str(), "%d.%d", &a, &b) == 2 && a == 0 && b < 66);
        live_ = std::make_unique<ScenaMissione>(d, f, r, testa.testo_missione);
        VoloProva::usa_terreno_di_allora(false);
    }
    // fino alla 0.54 tutte le missioni erano di guerra: quel nastro si rivede com'è stato volato
    live_->guerra_forzata(versione_prima_di_055(nastro_.testa.regole_di()));
    {
        int a = 0, b = 0;
        if (std::sscanf(nastro_.testa.regole_di().c_str(), "%d.%d", &a, &b) == 2 && a == 0 && b < 70) live_->uscita_dei_nastri_vecchi();
    }
    {
        // dalla 0.73.1 l'impronta conta anche mondo, carta e traffico aereo: un nastro di prima si confronta con quella di allora
        int a = 0, b = 0, k = 0;
        const bool prima = std::sscanf(nastro_.testa.versione.c_str(), "%d.%d.%d", &a, &b, &k) >= 2 && a == 0 && (b < 73 || (b == 73 && k < 1));
        dati_diversi_ = (prima ? live_->impronta_dati_0730() : live_->registro().testa.dati) != nastro_.testa.dati;
    }
    versione_diversa_ = nastro_.testa.versione != PRIZRAK_VERSIONE;
    // Le regole spente qui sotto non stanno nel testo delle regole: le decide la versione. Un volo ripreso da un nastro di prima le conserva, e il suo
    // nastro lo dice (PRZRPLYA, `versione_regole`): fino alla 1.5.1 portava solo la versione di chi l'aveva scritto, e rivisto divergeva dall'inizio
    live_->segue_le_regole_di(nastro_.testa.regole_di());
    live_->opzioni_gioco().regole = RegoleVolo::da_testo(nastro_.testa.regole);   // le regole del nastro, non quelle di adesso
    live_->opzioni_gioco().nome_automatico_ricognizione = live_->opzioni_gioco().regole.nome_automatico;   // 1.5.0: in ricognizione la regola del nastro
    // fino alla 0.57 la struttura non si rompeva: il nastro si rivede com'è stato volato
    {
        int a = 0, b = 0;
        int k = 0;
        const int letti = std::sscanf(nastro_.testa.regole_di().c_str(), "%d.%d.%d", &a, &b, &k);
        if (letti >= 2 && a == 0 && b < 58) live_->opzioni_gioco().regole.struttura = 2;
        if (letti >= 2 && a == 0 && (b < 58 || (b == 58 && k < 1))) live_->opzioni_gioco().regole.motori_stadi = false;
        if (letti >= 2 && a == 0 && b < 66) live_->opzioni_gioco().regole.ammaraggio = false;
        if (letti >= 2 && a == 0 && b < 70) live_->opzioni_gioco().regole.carrello_lungo = false;
        if (letti >= 2 && a == 0 && b < 72) live_->opzioni_gioco().regole.awacs = false;
        if (letti >= 2 && a == 0 && (b < 72 || (b == 72 && k < 4))) live_->opzioni_gioco().regole.comandi_cabina = false;
        if (letti >= 2 && a == 0 && (b < 72 || (b == 72 && k < 6))) live_->opzioni_gioco().regole.correzioni_072 = false;
        if (letti >= 2 && a == 0 && (b < 72 || (b == 72 && k < 7))) live_->opzioni_gioco().regole.correzioni_0727 = false, nastro_vecchio_ = true;
        if (letti >= 2 && a == 0 && b < 73) live_->opzioni_gioco().regole.balistica_073 = false;
        if (letti >= 2 && a == 0 && (b < 73 || (b == 73 && k < 1))) live_->opzioni_gioco().regole.correzioni_0731 = false;
        if (letti >= 2 && a == 0 && b < 74) live_->opzioni_gioco().regole.effetti_074 = false;
        if (letti >= 2 && a == 0 && b < 75) live_->opzioni_gioco().regole.carico_075 = false;
        if (letti >= 2 && a == 0 && b < 76) live_->opzioni_gioco().regole.aggancio_076 = false;
        if (letti >= 2 && a == 0 && b < 77) live_->opzioni_gioco().regole.guidate_077 = false;
        if (letti >= 2 && a == 0 && (b < 77 || (b == 77 && k < 1))) live_->opzioni_gioco().regole.correzioni_0771 = false;
        if (letti >= 2 && a == 0 && b < 78) live_->opzioni_gioco().regole.sensori_078 = false;
        if (letti >= 2 && a == 0 && b < 79) live_->opzioni_gioco().regole.cannone_079 = false;
        if (letti >= 2 && a == 0 && b < 80) live_->opzioni_gioco().regole.radar_080 = false;
        if (letti >= 2 && a == 0 && b < 81) live_->opzioni_gioco().regole.aria_aria_081 = false;
        if (letti >= 2 && a == 0 && b < 82) live_->opzioni_gioco().regole.nato_082 = false;
        if (letti >= 2 && a == 0 && (b < 80 || (b == 80 && k < 1))) live_->opzioni_gioco().regole.correzioni_0801 = false;
        if (letti >= 2 && a == 0 && (b < 82 || (b == 82 && k < 1))) live_->opzioni_gioco().regole.correzioni_0821 = false;
        if (letti >= 2 && a == 0 && b < 83) live_->opzioni_gioco().regole.contromisure_083 = false;
        if (letti >= 2 && a == 0 && (b < 83 || (b == 83 && k < 1))) live_->opzioni_gioco().regole.pannelli_0831 = false;
        // le difese del Patto con le armi vere e la catena sono della 0.84: prima i SAM d'armata e i caccia dell'est davano un tempo e un esito
        if (letti >= 2 && a == 0 && b < 84) live_->opzioni_gioco().regole.patto_084 = false;
        // lo scambio dei segnali d'intercettazione è della 0.84.1: prima il caccia si affiancava a destra e il rollio d'ala valeva da solo
        if (letti >= 2 && a == 0 && (b < 84 || (b == 84 && k < 1))) live_->opzioni_gioco().regole.segnali_0841 = false;
        // il dondolio severo, le luci comode, le risposte per radio, il caso inverso completo, la notte e la velocità minima dei caccia sono della 0.84.2
        if (letti >= 2 && a == 0 && (b < 84 || (b == 84 && k < 2))) live_->opzioni_gioco().regole.segnali_0842 = false;
        // la leva SOCCORSO a tre posizioni e il tasto 5 che parla su 121,5 solo e sempre con la leva su trasmissione sono della 0.84.3
        if (letti >= 2 && a == 0 && (b < 84 || (b == 84 && k < 3))) live_->opzioni_gioco().regole.radio_0843 = false;
        // il gradino di conflitto è della 0.85: prima il foglio diceva solo `guerra`, e le cinque missioni d'attacco oltre «Porta aperta» si volavano in pace
        if (letti >= 2 && a == 0 && b < 85) live_->opzioni_gioco().regole.conflitto_085 = false;
        // la pratica dei caccia che non muore quando il quadro rinumera la traccia due volte è della 0.85 (regola caccia_0850)
        if (letti >= 2 && a == 0 && b < 85) live_->opzioni_gioco().regole.caccia_0850 = false;
        // il voto per gradino è della 0.86: un nastro di prima rivisto dà il voto d'allora (regola voto_086)
        if (letti >= 2 && a == 0 && b < 86) live_->opzioni_gioco().regole.voto_086 = false;
        // i compiti senza bombe e l'autodifesa contro il solo fuoco dell'avversario sono della 0.87: un nastro di prima si rivede com'era (regola compiti_087)
        if (letti >= 2 && a == 0 && b < 87) live_->opzioni_gioco().regole.compiti_087 = false;
        // gli ordini in volo, gli eventi di teatro e il reparto di copertura della Sosna sono della 0.88: un nastro di prima si rivede col
        // calendario di allora e senza ordini (regola eventi_088)
        if (letti >= 2 && a == 0 && b < 88) live_->opzioni_gioco().regole.eventi_088 = false;
        // l'urto col suolo o con un ostacolo scritto nel registro e negli eventi è della 0.88.2: un nastro di prima si rivede col registro di allora
        if (letti >= 2 && a == 0 && (b < 88 || (b == 88 && k < 2))) live_->opzioni_gioco().regole.correzione_0882 = false;
        // la zona della base larga quanto la korobochka è della 0.88.3: un nastro di prima si rivede coi 12 km di allora
        if (letti >= 2 && a == 0 && (b < 88 || (b == 88 && k < 3))) live_->opzioni_gioco().regole.zona_base_0883 = false;
        // il piano spento per ordine, il compito «non essere visto», l'aereo smarrito e il giudizio a tre esiti sono della 0.89: un nastro di prima
        // si rivede col calendario e col giudizio di allora (regola firma_089)
        if (letti >= 2 && a == 0 && b < 89) live_->opzioni_gioco().regole.firma_089 = false;
        // la riga dei tratti che dice «(richiamata)» o «(annullata)» è della 0.89.1: un nastro di prima si rivede con la riga di allora
        if (letti >= 2 && a == 0 && (b < 89 || (b == 89 && k < 1))) live_->opzioni_gioco().regole.correzione_0891 = false;
        // la sonda, la cisterna, i serbatoi che si riempiono e l'urto per volumi: i nastri di prima non li hanno (regola rifornimento_090)
        if (letti >= 2 && a == 0 && b < 90) live_->opzioni_gioco().regole.rifornimento_090 = false;
        // il tubo, il cestello, il contatto, la guida della cisterna col vento, le misure e le fini nuove degli esercizi: i nastri di prima della
        // 0.90.1 non li hanno (regola rifornimento_0901). La regola d'aiuto rifornimento_aiuto invece sta sul nastro, con le altre regole scelte
        if (letti >= 2 && a == 0 && (b < 90 || (b == 90 && k < 1))) live_->opzioni_gioco().regole.rifornimento_0901 = false;
        // l'appuntamento come ordine in volo, la radio del rifornimento, la notte, i guasti della cisterna e dei contatti, il carburante del foglio:
        // i nastri di prima della 0.91.0 non li hanno (regola rifornimento_091)
        if (letti >= 2 && a == 0 && b < 91) live_->opzioni_gioco().regole.rifornimento_091 = false;
        // la qualità dell'avversario è della 0.92: i nastri di prima volano tutti «di linea», col coefficiente di allora (regola qualita_092)
        if (letti >= 2 && a == 0 && b < 92) live_->opzioni_gioco().regole.qualita_092 = false;
        // la zona delle operazioni, il cielo civile per gradino e le Alarmrotten in pace sono della 0.93: i nastri di prima si rivedono con lo
        // stato delle armi, il calendario e i caccia d'allora (regola zona_093)
        if (letti >= 2 && a == 0 && b < 93) live_->opzioni_gioco().regole.zona_093 = false;
        // i segni del civile e i voli anonimi sono della 0.94: i nastri di prima rivedono i nomi d'allora, la correlazione dell'est d'allora e il
        // rapporto dell'equipaggio sempre prova (regola civili_094)
        if (letti >= 2 && a == 0 && b < 94) live_->opzioni_gioco().regole.civili_094 = false;
        // le tre porte, il nesso, le conseguenze, la scala del dopo e il fuori corridoio sono della 0.95: i nastri di prima si rivedono con le armi,
        // i centri e i caccia d'allora (regola errore_095)
        if (letti >= 2 && a == 0 && b < 95) live_->opzioni_gioco().regole.errore_095 = false;
        // il fascicolo, gli eventi del giorno nuovi e i fogli del sospetto d'allora (regola fascicolo_096)
        if (letti >= 2 && a == 0 && b < 96) live_->opzioni_gioco().regole.fascicolo_096 = false;
        // l'avversario in pace e in crisi: il calendario, i reparti e il briefing d'allora (regola avversario_097)
        if (letti >= 2 && a == 0 && b < 97) live_->opzioni_gioco().regole.avversario_097 = false;
        // l'avversario in guerra: il cielo e le difese d'allora (regola avversario_098)
        if (letti >= 2 && a == 0 && b < 98) live_->opzioni_gioco().regole.avversario_098 = false;
        // la quota del modo C a est solo da chi risponde al loro interrogatore è della 0.98.2: i nastri di prima la danno a chiunque (regola modo_c_0982)
        if (letti >= 2 && a == 0 && (b < 98 || (b == 98 && k < 2))) live_->opzioni_gioco().regole.modo_c_0982 = false;
        // le forbici con fonte nella qualità del Patto sono della 0.99: i nastri di prima hanno i valori d'allora a ogni livello (regola forbici_099)
        if (letti >= 2 && a == 0 && b < 99) live_->opzioni_gioco().regole.forbici_099 = false;
        // la porta 1 delle armi a canna è della 0.100: i nastri di prima hanno i proietti che toccano soltanto il bersaglio (regola canna_100)
        if (letti >= 2 && a == 0 && b < 100) live_->opzioni_gioco().regole.canna_100 = false;
        // l'operazione aerea di fronte (disturbo, difese NATO contro le ondate, fuoco amico «o») è della 0.101: i nastri di prima hanno il cielo di guerra della 0.98 (regola fronte_101)
        if (letti >= 2 && a == 0 && b < 101) live_->opzioni_gioco().regole.fronte_101 = false;
        // i radar di D85 (Cottbus col secondario sovietico, il modo C a ovest solo da chi risponde) e l'eiettore
        // per classe di peso sono della 0.101.1: i nastri di prima hanno i radar e l'eiettore d'allora (regole radar_01011 ed eiettore_01011)
        if (letti >= 2 && a == 0 && (b < 101 || (b == 101 && k < 1))) live_->opzioni_gioco().regole.radar_01011 = false, live_->opzioni_gioco().regole.eiettore_01011 = false;
        // l'identità dalla rete NATO alla batteria I-HAWK (il centro che correla, il ritardo e la perdita del collegamento, il modo autonomo, gli stati
        // delle armi con l'identità) è della 0.102: i nastri di prima hanno la catena che sceglie fra le tracce senza risposta (regola rete_102)
        if (letti >= 2 && a == 0 && b < 102) live_->opzioni_gioco().regole.rete_102 = false;
        // il controllore civile dell'ovest che riconosce il volo noto con la risposta persa oltre la portata del secondario è della 0.102.1: i
        // nastri di prima hanno il controllore per cui ogni eco senza risposta è ignota (regola controllore_01021)
        if (letti >= 2 && a == 0 && (b < 102 || (b == 102 && k < 1))) live_->opzioni_gioco().regole.controllore_01021 = false;
        // la portata strumentale dei radar e il secondario entro la portata dell'interrogatore, con l'IFF della batteria I-HAWK (la patch della
        // 0.101.2), sono della 0.102.1: i nastri di prima hanno lo schermo senza limite e il secondario a ogni distanza (regola portata_01012)
        if (letti >= 2 && a == 0 && (b < 102 || (b == 102 && k < 1))) live_->opzioni_gioco().regole.portata_01012 = false;
        // la pratica dei caccia che riprende la traccia rinata dopo la fusione con un volo che risponde è della 0.102.2: i nastri di prima la
        // scartano quando la sua prima battuta è più vecchia della sparizione (regola allarme_01022, D91)
        if (letti >= 2 && a == 0 && (b < 102 || (b == 102 && k < 2))) live_->opzioni_gioco().regole.allarme_01022 = false;
        // i reparti dichiarati dal foglio, l'obiettivo dei velivoli a terra e i mezzi militari del mondo che non contano fra i civili sono della
        // 0.104: i nastri di prima hanno le armi NATO dello scenario e il conto dei civili d'allora (regola sickels_104)
        if (letti >= 2 && a == 0 && b < 104) live_->opzioni_gioco().regole.sickels_104 = false;
        // 0.104.1: la sigla dell'SPO-15 dalla cartuccia, niente dalla Beryoza spenta, i radar dell'I-HAWK senza il loro generatore: i nastri di prima
        // hanno MED o SCO, la riga AGG e la spia anche a Beryoza spenta, i radar accesi col generatore fuori uso (regola d93_01041, D93)
        if (letti >= 2 && a == 0 && (b < 104 || (b == 104 && k < 1))) live_->opzioni_gioco().regole.d93_01041 = false;
        // 1.1.0: il fotoregistratore della torretta e la fisica dell'immagine (regola fkp_105). Dopo la 1.0.0 il confronto guarda anche il primo
        // numero: un nastro 1.0.0 è di prima, come ogni 0.x. I confronti qui sopra (a == 0) restano giusti: un nastro 1.x non spegne niente di loro
        if (letti >= 2 && (a < 1 || (a == 1 && b < 1))) live_->opzioni_gioco().regole.fkp_105 = false;
        // 1.2.0: il contenitore «Rakurs», la pagina RIC, le strisce e l'ELINT (regola rakurs_106). Un nastro di prima non lo porta: la regola spenta
        // tiene fuori dal volo anche ciò che non dipende dal carico (la pagina RIC nel giro di PAG, la configurazione «finestrelle» della firma)
        if (letti >= 2 && (a < 1 || (a == 1 && b < 2))) live_->opzioni_gioco().regole.rakurs_106 = false;
        // 1.3.0: il fascicolo del bersaglio, la pagina FASC, la dichiarazione e il rullo ID del debriefing (regola fascicolo_107). Un nastro di prima
        // non li ha: la regola spenta tiene fuori anche CART di nuovo (che resta sulla carta) e l'assistenza «nome automatico» (sempre accesa)
        if (letti >= 2 && (a < 1 || (a == 1 && b < 3))) live_->opzioni_gioco().regole.fascicolo_107 = false;
        // 1.4.0: il rientro, il tavolo luminoso e il valore dell'informazione (regola tavolo_108). Un nastro di prima non ha avuto il tavolo né
        // l'assistenza «fascicolo senza errori»: la regola spenta. Il confronto guarda anche il primo numero
        if (letti >= 2 && (a < 1 || (a == 1 && b < 4))) live_->opzioni_gioco().regole.tavolo_108 = false, live_->opzioni_gioco().regole.fascicolo_esatto = false;
        // 1.5.0: le missioni di ricognizione e «Occhio della Rhön» (regola ricognizione_109). Un nastro di prima non ne ha: il mondo, il giorno e il
        // voto di prima
        if (letti >= 2 && (a < 1 || (a == 1 && b < 5))) live_->opzioni_gioco().regole.ricognizione_109 = false;
        // 1.5.1: le soglie dei posti comando, gli errori del fascicolo, la foto del satellite e la riga delle difese (regola correzione_151). Il
        // confronto guarda tutti e tre i numeri: un nastro 1.5.0 è di prima
        if (letti >= 2 && (a < 1 || (a == 1 && (b < 5 || (b == 5 && k < 1))))) live_->opzioni_gioco().regole.correzione_151 = false;
        // 1.8.0: la tela a 960 × 540 (regola tela_960). Un nastro di prima, anche di azioni (1.6.0 e 1.7.0), ha volato col casco centrato sulle viste
        // della tela 640 × 480: a regola spenta valgono quegli angoli, congelati
        if (letti >= 2 && (a < 1 || (a == 1 && b < 8))) live_->opzioni_gioco().regole.tela_960 = false;
        // 1.9.0: un lancio contro un altro aereo non vale per l'autodifesa (regola autodifesa_190). Un nastro di prima tiene il voto d'allora
        if (letti >= 2 && (a < 1 || (a == 1 && b < 9))) live_->opzioni_gioco().regole.autodifesa_190 = false;
        // 1.16.0: i lotti del mondo popolato (regola lotti_122). Un nastro di prima ha il mondo di mondo.bin; uno dalla 1.16.0 in poi vede i lotti fino alla
        // sua versione, e non quelli aggiunti dopo
        if (letti >= 2) {
            if (a < 1 || (a == 1 && b < 16)) live_->opzioni_gioco().regole.lotti_122 = false;
            live_->opzioni_gioco().regole.lotti_fino = {a, b, k};
        }
        if (letti >= 2 && a == 0 && (b < 59 || (b == 59 && k < 1))) live_->opzioni_gioco().regole.fisiologia = 2;
        if (letti >= 2 && a == 0 && b < 59) live_->opzioni_gioco().regole.partenza_in_volo = true, live_->opzioni_gioco().regole.ruote = false;
    }
    if (!nastro_.testa.stato.empty()) live_->imposta_stato(StatoTeatro::da_testo(nastro_.testa.stato));
    if (!nastro_.testa.piano.empty()) live_->imposta_piano(nastro_.testa.piano);
    // 0.75: il carico e l'interfaccia di quel decollo. Il carico si controlla contro armi e baie, non contro la data: si rivede com'è stato volato
    if (!nastro_.testa.carico.empty()) {
        const CaricoMissione c = CaricoMissione::da_testo(nastro_.testa.carico);
        if (const std::string e = verifica(c, live_->volo().armeria(), live_->volo().dati_baie(), std::nullopt); !e.empty()) throw std::runtime_error("replay: il carico non è valido: " + e);
        live_->imposta_decollo(c, InterfacciaDecollo::da_testo(nastro_.testa.interfaccia));
    }
    // 0.85: il gradino scelto per quel volo sta nell'intestazione. Un nastro di prima non l'ha: vola a regola spenta, col foglio letto come allora
    // 0.92: dopo il gradino, separata da «;», la qualità dell'avversario scelta («;avversario=esperto»); senza, di linea
    {
        std::string chiave;
        Qualita q = Qualita::di_linea;
        leggi_campo_conflitto(nastro_.testa.conflitto, chiave, q);
        if (Gradino g{}; !chiave.empty() && gradino_da_chiave(chiave, g)) live_->imposta_gradino(g);
        live_->imposta_avversario(q);
    }
    live_->decolla();
    obiettivo_ = nastro_.passi();
}

const Palette& ScenaReplay::palette() const { return ripreso() ? live_->palette() : live_->volo().palette(); }

void ScenaReplay::un_passo() {
    live_->passo(nastro_.al_passo(cursore_), dt_);
    ++cursore_;
    if (stato_ == Stato::analisi) letto_ = std::max(letto_, cursore_);
    if (stato_ == Stato::analisi && !divergenza_) {
        const auto& k = nastro_.controlli();
        const std::size_t n = cursore_ / RegistroComandi::PASSI_CONTROLLO;
        if (cursore_ % RegistroComandi::PASSI_CONTROLLO == 0 && n <= k.size() && k[n - 1] != live_->impronta()) {
            divergenza_ = tempo();
            riprova_passo();   // un nastro di prima: non si aspetta la fine per provare l'altro passo
        }
    }
}

bool ScenaReplay::riprova_passo() {
    // 0.72.7: fino alla 0.72.6 la finestra andava a 16 667 µs, le prove, la regia e il pilota di prova a 1/60, e il nastro non lo
    // scrive. Vale il passo con cui tornano tutti i controlli e l'impronta finale; se non torna nessuno dei due, il nastro diverge
    // a 1/60, come prima. Chi guarda vede solo la barra dell'analisi, che non torna indietro
    if (!nastro_vecchio_ || tentativo_ >= 2) return false;
    ++tentativo_;
    live_->opzioni_gioco().regole.passo_esatto = tentativo_ != 1;
    divergenza_.reset();
    live_->decolla();
    cursore_ = 0;
    return true;
}

void ScenaReplay::avanza_fino(std::uint32_t passo, double budget_ms) {
    const auto t0 = std::chrono::steady_clock::now();
    while (cursore_ < passo) {
        un_passo();
        if (cursore_ % 32 == 0 && std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() > budget_ms) break;
    }
}

void ScenaReplay::fine_analisi() {
    if (!divergenza_ && nastro_.testa.impronta_finale != 0 && nastro_.testa.impronta_finale != live_->impronta()) {
        divergenza_ = durata();
        if (riprova_passo()) return;   // l'analisi ricomincia con l'altro passo
    }
    const VoloProva& v = live_->volo();
    for (const auto& e : live_->missione().cronologia(v)) eventi_.push_back({e.t, e.testo, tipo_di(e.testo), classifica_evento(e.testo)});
    // le strisce dei radar per la linea temporale, col loro nome nel debriefing
    constexpr int COLONNE = divina::STRISCE.w;   // 1.13.0: erano 576, e le strisce finivano prima della loro linea del tempo
    if (const DifesaAerea* d = v.difesa()) {
        const auto& es = live_->missione().esposizione();
        for (std::size_t i = 0; i < d->radar().size(); ++i) {
            Corsia c;
            c.nome = i < es.size() ? es[i].radar : d->radar()[i]->dati().nome;
            c.pd.assign(COLONNE, 0);
            for (const auto& p : d->radar()[i]->storia(1)) {
                const int x = std::clamp(static_cast<int>(p.t / std::max(durata(), 1.0) * COLONNE), 0, COLONNE - 1);
                const auto liv = static_cast<std::uint8_t>(p.scoperto ? 6 : p.pd >= 0.75 ? 5 : p.pd >= 0.5 ? 4 : p.pd >= 0.25 ? 3 : p.pd >= 0.05 ? 2 : 1);
                c.pd[static_cast<std::size_t>(x)] = std::max(c.pd[static_cast<std::size_t>(x)], liv);
            }
            corsie_.push_back(std::move(c));
        }
    }
    if (!divergenza_) {   // 1.15.0: prima che il volo riparta da capo
        telemetria_ = live_->telemetria_adesso();
        telemetria_->impronta = nastro_.testa.impronta_finale, telemetria_->passi = nastro_.passi(), telemetria_->seme = nastro_.testa.seme, telemetria_->missione = nastro_.testa.missione;
        if (telemetria_->campioni() == 0) telemetria_.reset();
    }
    live_->decolla();
    cursore_ = 0;
    obiettivo_ = 0;
    stato_ = Stato::riproduzione;
    bolle_vecchie_ = true;
    if (parti_da_ > 0) salta(parti_da_ / 60.0), pausa_ = true;   // 1.15.0: dal cursore della telemetria
}

void ScenaReplay::completa() {
    if (stato_ == Stato::analisi) {
        while (stato_ == Stato::analisi) {   // un nastro di prima può dover essere riletto con l'altro passo
            avanza_fino(nastro_.passi(), 1e12);
            fine_analisi();
        }
    } else if (stato_ == Stato::ricerca) {
        avanza_fino(obiettivo_, 1e12);
        stato_ = Stato::riproduzione;
        bolle_vecchie_ = true;
    }
}

void ScenaReplay::salta(double secondi) {
    if (stato_ == Stato::analisi || ripreso()) return;
    obiettivo_ = static_cast<std::uint32_t>(std::lround(std::clamp(secondi * 60.0, 0.0, static_cast<double>(nastro_.passi()))));   // lround: durata × 60 può cadere un soffio sotto, e si resterebbe a un passo dalla fine
    accumulo_ = 0.0;
    if (obiettivo_ < cursore_) {
        // gli stati non si salvano: indietro si rigioca da capo
        live_->decolla();
        cursore_ = 0;
    }
    stato_ = Stato::ricerca;
}

void ScenaReplay::scegli_vista(const std::string& id) {
    if (id == "esterna") {
        inquadratura_ = vista_ == "esterna" ? live_->volo().inquadratura_seguente(inquadratura_) : 0;
        vista_ = id;
        return;
    }
    if (id == "divina" || id == "pilota") {
        vista_ = id;
        return;
    }
    const auto& vv = live_->volo().cockpit().viste();
    if (std::find(vv.begin(), vv.end(), id) != vv.end()) vista_ = id;
}

void ScenaReplay::evento_vicino(int verso) {
    if (verso > 0) {
        for (const auto& e : eventi_)
            if (e.t - ANTICIPO_SALTO_S > tempo() + 0.5) {
                salta(e.t - ANTICIPO_SALTO_S);
                return;
            }
        return;
    }
    for (auto it = eventi_.rbegin(); it != eventi_.rend(); ++it)
        if (it->t - ANTICIPO_SALTO_S < tempo() - 0.5) {
            salta(it->t - ANTICIPO_SALTO_S);
            return;
        }
    salta(0.0);
}

void ScenaReplay::riprendi() {
    // solo in volo: la missione viva continua coi comandi di chi gioca, e il suo nastro va avanti da qui
    if (live_->fase() != ScenaMissione::Fase::volo) return;
    live_->salva_replay_in(cartella_replay_);
    // 1.9.0: il volo va nel libretto di chi gioca, segnato come ripreso. Le altre opzioni restano quelle del nastro
    if (!cartella_replay_.empty()) live_->opzioni_gioco().libretto = Opzioni::leggi(cartella_replay_ + "/opzioni.txt", {}).libretto;
    live_->segna_ripreso();
    stato_ = Stato::ripreso;
}

void ScenaReplay::comandi(const ComandiBanco& c) {
    if (c.indietro) uscita_ = true;
    if (stato_ == Stato::analisi) return;
    if (!c.vista.empty()) scegli_vista(c.vista);
    if (c.volo.riparti) {
        if (stato_ == Stato::ricerca) completa();
        riprendi();
        if (ripreso()) return;
    }
    if (c.sgancio) {
        if (cursore_ >= nastro_.passi()) {
            salta(0.0);
            pausa_ = false;
        } else {
            pausa_ = !pausa_;
        }
    }
    const int dx = c.volo.dir_x, dy = c.volo.dir_y;
    if (dx != 0 && dir_x_prima_ == 0) evento_vicino(dx);
    if (dy != 0 && dir_y_prima_ == 0) indice_velocita_ = std::clamp(indice_velocita_ - dy, 0, static_cast<int>(std::size(VELOCITA)) - 1);
    dir_x_prima_ = dx;
    dir_y_prima_ = dy;
    if (c.mfd_attivo && !bolle_.empty()) scelto_ = (scelto_ + 1) % static_cast<int>(bolle_.size());
    if (c.ingrandisci) {
        if (vista_ == "divina") segui_ = !segui_;
        else vista_ = "pilota";
    }
    if (c.clic.tipo == ClicSchermo::Tipo::sinistro && vista_ == "divina") clic(c.clic);
}

void ScenaReplay::passo(const ComandiBanco& c, double dt) {
    ++passi_;
    if (ripreso()) {
        live_->passo(c, dt);
        return;
    }
    dt_ = dt;
    comandi(c);
    if (ripreso()) return;
    constexpr double BUDGET_MS = 10.0;   // per passo: la finestra resta viva, la barra avanza
    if (stato_ == Stato::analisi) {
        avanza_fino(nastro_.passi(), BUDGET_MS);
        if (cursore_ >= nastro_.passi()) fine_analisi();
        return;
    }
    if (stato_ == Stato::ricerca) {
        avanza_fino(obiettivo_, BUDGET_MS);
        if (cursore_ >= obiettivo_) {
            stato_ = Stato::riproduzione;
            bolle_vecchie_ = true;
        }
        return;
    }
    if (pausa_) return;
    accumulo_ += velocita();
    while (accumulo_ >= 1.0) {
        accumulo_ -= 1.0;
        if (cursore_ >= nastro_.passi()) {
            pausa_ = true;
            accumulo_ = 0.0;
            break;
        }
        un_passo();
    }
}

void ScenaReplay::disegna(Tela& t, double alfa, const Diagnostica& d) {
    if (ripreso()) {
        live_->volo().testata_replay(0);
        live_->disegna(t, alfa, d);
        return;
    }
    if (stato_ == Stato::analisi) {
        disegna_attesa(t);
        return;
    }
    // l'interpolazione tiene conto del rallentatore; in pausa, lo stato di adesso
    alfa_ = pausa_ || stato_ == Stato::ricerca ? 1.0 : std::clamp(accumulo_ + alfa * velocita(), 0.0, 1.0);
    if (vista_ == "divina") {
        disegna_divina(t);
    } else {
        VoloProva& v = live_->volo();
        v.testata_replay(16);   // 0.96 (D80): la striscia della radio sotto la barra del replay (alta 16 punti), non sotto di lei
        if (vista_ == "pilota") v.disegna(t, alfa_, d);
        else v.disegna_osservando(t, alfa_, d, vista_, inquadratura_);
        disegna_testata(t);
    }
    if (stato_ == Stato::ricerca) disegna_attesa(t);
}

}  // namespace prizrak
