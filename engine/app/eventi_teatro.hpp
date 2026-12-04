#pragma once
// Il generatore di eventi di teatro e gli ordini in volo, come dati (nodo 88, regola eventi_088; docs/10_progetto_missioni_traffico_conflitto.md
// §5.1 P13, P17, P19, P20, §5.3, §7). Pochi eventi rari che cambiano il calendario d'un giorno o la sorte d'una sortita. Sono una funzione pura
// del seme, della data e d'un contatore (il numero della sortita): niente viene dall'orologio, e gli eventi non stanno sul nastro, si rigenerano.
// Ogni genere d'evento estrae da una serie sua (il numero del genere entra nell'estrazione): chi ne aggiunge uno (l'aereo smarrito del nodo 89,
// il fuori corridoio del 95, l'incidente con allerta del 96) non sposta quelli che ci sono per uno stesso seme.
// Probabilità e tempi stanno in data/scenari/eventi_teatro.toml, e sono PROPOSTA DI GIOCO o STIMA dichiarate.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "conflitto.hpp"

namespace prizrak {

class Terreno;

// I numeri sono fissi: entrano nelle estrazioni. I prossimi generi prendono i numeri liberi dal 4 in su
// 0.89 (regola firma_089): il 4, l'aereo leggero smarrito (P18), con la sua serie: gli eventi di prima, per uno stesso seme, non cambiano
// 0.91 (regola rifornimento_091): il 5, la cisterna del rifornimento in volo (docs/11 §4.5), con la sua serie
// 0.95: il 6, il fuori corridoio (T8). 0.96 (regola fascicolo_096): il 7, l'incidente con allerta (T11); l'8, il volo dell'est verso Berlino Ovest (T9)
enum class GenereEventoTeatro : std::uint8_t { annullamento = 1, falso_allarme = 2, allarme_generale = 3, aereo_smarrito = 4, cisterna = 5, fuori_corridoio = 6, incidente = 7, tempelhof = 8 };

// 0.91: che cosa fa la cisterna del rifornimento quel giorno (docs/11 §4.5). Un guasto al più: non parte (a terra a Brand), rientra (in
// trasferta), il tubo non si svolge (in zona), la valvola che non apre (all'aggancio), il cherosene dalla giunzione (in travaso), una luce del
// contenitore spenta (di notte). In più l'ora dell'incontro spostata, e la quota cambiata per le nubi. Probabilità STIMA in eventi_teatro.toml
enum class GuastoCisterna : std::uint8_t { niente, non_parte, rientra, tubo, valvola, giunzione, luce };
const char* nome_guasto(GuastoCisterna g);
struct EventiCisterna {
    bool c_e = false;                 // un foglio col rifornimento, a regola accesa: allora sì, il resto vale
    GuastoCisterna guasto = GuastoCisterna::niente;
    double frazione = 0.5;            // rientra: a che punto della trasferta, da 0 a 1
    double sposta_s = 0.0;            // l'incontro spostato di tanto (10–20 minuti); 0: all'ora del foglio
    double quota_m = 0.0;             // la quota cambiata per le nubi; 0: quella del foglio (la decide chi prepara il volo, dal meteo)
    int luce = 0;                     // la luce spenta: 0 verde, 1 gialla, 2 rossa
    double passa_s = 240.0;           // quanto dopo il guasto il comando lo passa al Prizrak
    bool annullo_falso = false;       // un annullamento non autenticato, sul canale del comando (solo imposto: «cisterna_annullo_falso»)
    bool operator==(const EventiCisterna&) const = default;
};

struct DatiEventi {
    // per gradino: guerra fredda, crisi, guerra limitata, guerra convenzionale
    std::array<double, N_GRADINI> p_annullamento{0.04, 0.04, 0.01, 0.005};
    double in_pista = 0.5;
    std::array<double, 2> frazione_annullata{0.15, 0.85};
    std::array<double, N_GRADINI> p_falso_allarme{0.025, 0.0125, 0.0, 0.0};
    double rinvio = 0.5, agitate_attesa = 0.4, agitate_falso = 0.4;
    std::array<double, 2> attesa_s{120.0, 240.0}, frazione_agitate{0.20, 0.60};
    std::array<double, N_GRADINI> p_allarme_generale{0.004, 0.004, 0.0, 0.0};
    std::array<double, 2> dopo_alba_min{0.0, 20.0};
    // il comando che parla in volo
    std::string comando = "GRANIT", pilota = "281";
    int preimpostato = 20;   // il canale della scheda dell'R-862, da 1
    double khz = 130000.0;
    std::vector<std::array<double, 3>> antenne_geo;   // lat, lon, quota sul mare
    std::vector<std::array<double, 3>> antenne;       // nel piano locale, se c'è il terreno
    int trasmissioni = 3;
    double ogni_s = 40.0;
    double grazia_s = 90.0, margine_m = 5000.0, attesa_raggio_m = 15000.0, pista_fermo_s = 30.0;
    // la finestra di copertura
    std::string missione_copertura = "COPERTURA";
    double vista_notte_m = 30000.0, vista_giorno_m = 12000.0;
    std::vector<std::string> corridoi{"TXL"};
    // 0.89 (regola firma_089): l'aereo leggero smarrito (P18; dossier 35 §11, dossier 23 §4.5). Un aereo da turismo dell'ovest passa il confine
    // della Turingia, si perde, e gli elicotteri di Nohra lo portano a terra lì. Per gradino; quando, rispetto al tramonto alla Sosna; dove passa
    // il confine (lat, lon sulla linea); quanto vaga prima che gli elicotteri decollino e dopo; e gli ordini del comando a chi è in volo
    std::array<double, N_GRADINI> p_smarrito{0.003, 0.0015, 0.0, 0.0};
    std::array<double, 2> smarrito_tramonto_min{-60.0, 30.0};
    std::vector<std::array<double, 2>> smarrito_ingressi{{51.12, 10.20}, {51.05, 10.16}, {50.78, 9.95}};
    double smarrito_decollo_s = 600.0;   // dopo il passaggio del confine: traccia, ordine e prontezza degli elicotteri di Nohra
    double smarrito_quota_m = 900.0;     // sul mare, almeno 500 m sul suolo
    double smarrito_attesa_dopo_s = 180.0, smarrito_rientro_dopo_s = 120.0;
    // 0.91 (regola rifornimento_091): la cisterna del rifornimento (docs/11 §4.5), probabilità STIMA per sortita, e i tempi del comando
    double cis_non_parte = 0.03, cis_rientra = 0.02, cis_tubo = 0.02, cis_valvola = 0.02, cis_giunzione = 0.03, cis_luce = 0.05, cis_sposta = 0.08;
    std::array<double, 2> cis_sposta_min{10.0, 20.0}, cis_passa_min{3.0, 6.0};
    double cis_conferma_prima_s = 300.0, cis_sposta_prima_s = 600.0, cis_tubo_dopo_s = 300.0;
    // Lancia std::runtime_error se il file c'è ed è sbagliato; se non c'è restano i valori di serie. Col terreno, le antenne nel piano locale
    static DatiEventi carica(const std::string& file, const Terreno* terreno);
};

// Gli eventi d'una sortita: quelli del giorno (ci sono anche se il giocatore è altrove: dipendono solo dal seme del teatro e dalla data) e
// quelli suoi (dal seme della sortita, dalla data e dal contatore)
struct EventiTeatro {
    // --- del giorno ---
    bool allarme_generale = false;   // P13: all'alba di questo giorno
    double allarme_ora_s = 0.0;      // secondi dalla mezzanotte
    bool falso_allarme = false;      // P17
    enum class Falso : std::uint8_t { rinvio, radio_agitate } forma_falso = Falso::rinvio;
    enum class Agitate : std::uint8_t { niente, attesa, richiamo_falso } agitate = Agitate::niente;
    double frazione_agitate = 0.0, attesa_s = 0.0;
    bool falso_senza_autentica = false;   // il richiamo falso: senza autentica, o col codice sbagliato
    // --- della sortita ---
    bool annullata = false;          // P19
    bool in_pista = false;           // in testata pista (la lampada), o richiamata in volo
    double frazione = 0.0;           // del tempo previsto fino all'obiettivo
    // --- 0.89: l'aereo leggero smarrito (P18). Del giorno: c'è anche se nessuno vola. L'ora è quella in cui passa il confine, in secondi
    // dalla mezzanotte; `smarrito_ingresso` quale dei passaggi dei dati; `smarrito_u` sceglie il suo vagare (un numero fra 0 e 1) ---
    bool smarrito = false;
    double smarrito_ora_s = 0.0, smarrito_u = 0.0;
    int smarrito_ingresso = 0;
    bool smarrito_dal_foglio = false;   // imposto dal foglio (P18): il comando ordina di attendere e poi di rientrare
    // --- 0.91: la cisterna del rifornimento, della sortita (genera_cisterna); c_e falso senza un foglio col rifornimento ---
    EventiCisterna cisterna;
    // --- solo imposto (`forza_evento`, «senza_copertura»): il reparto di copertura quel giorno resta a terra, e il cielo è quello di prima ---
    bool senza_copertura = false;
    bool qualcuno() const { return allarme_generale || falso_allarme || annullata || smarrito; }
    bool rinviata() const { return falso_allarme && forma_falso == Falso::rinvio; }
    bool radio_agitate() const { return falso_allarme && forma_falso == Falso::radio_agitate; }
    // Ciò che il pilota sa prima del decollo, per la riga a matita sull'ordine: l'allarme generale, il rinvio, le radio agitate. L'annullamento
    // no: se lo si sapesse prima non si andrebbe in pista. Vuota: niente da dire. Due righe corte, divise da «|» (al più 27 lettere l'una:
    // stanno a matita nel margine in alto dell'ordine, a sinistra del timbro)
    std::string riga_briefing() const;
    bool operator==(const EventiTeatro&) const = default;
};

// Un'estrazione fra 0 e 1, sempre la stessa per (seme, giorno, contatore, genere, k): la serie d'ogni genere è indipendente dalle altre
double caso_evento(std::uint64_t seme, int giorno, int contatore, GenereEventoTeatro genere, int k);
std::uint64_t seme_da_nome(const std::string& nome);   // FNV-1a: il nome della missione nel seme della sortita, uguale su ogni macchina
// Il crepuscolo civile del mattino alla Sosna (Sole a −6°), in secondi dalla mezzanotte dell'ora del gioco
double alba_s(int giorno_anno);
// 0.89: il tramonto alla Sosna (Sole a 0°), in secondi dalla mezzanotte dell'ora del gioco
double tramonto_s(int giorno_anno);

// `seme_teatro`: quello del calendario (la difesa dello scenario). `seme_sortita`: lo stesso con dentro il nome della missione.
// `contatore`: le sortite già volate nel teatro. `missione_vera`: non un esercizio d'addestramento (lì nessun annullamento, mai)
// `firma_089`: con la regola della 0.89 anche l'aereo smarrito, dalla sua serie (gli altri eventi restano quelli di prima, estrazione per estrazione)
EventiTeatro genera_eventi(const DatiEventi& d, std::uint64_t seme_teatro, std::uint64_t seme_sortita, int giorno, int contatore, Gradino g, bool missione_vera, bool firma_089 = false);
// 0.91 (regola rifornimento_091): la cisterna di questa sortita, dalla serie del genere 5 (seme della sortita, giorno, contatore). `notte`: di
// notte anche la luce spenta. La quota per le nubi non è un caso: la mette chi prepara il volo, dal meteo
EventiCisterna genera_cisterna(const DatiEventi& d, std::uint64_t seme_sortita, int giorno, int contatore, bool notte);

// Un ordine in volo del comando (§5.3). Tre forme: richiamo, attesa, e il «proseguire» che scioglie un'attesa (il cambio di compito è dei
// nodi dopo). Un avviso è una frase del comando a cui non si risponde. L'ordine vero porta l'autentica: la sfida (una riga della carta del
// giorno) e il codice d'emergenza di quella riga a quell'ora; quello falso non la porta, o la porta sbagliata. Lo stato lo scrive il volo
// (app/volo_ordini.cpp): quante volte è stato trasmesso, se e quando è arrivato, se e quando il pilota ha risposto col tasto della radio
struct OrdineVolo {
    enum class Forma : std::uint8_t { richiamo, attesa, prosegui, avviso, appuntamento };
    Forma forma = Forma::richiamo;
    // 0.91 (regola rifornimento_091; docs/11 §6.8): l'appuntamento con la cisterna. La forma «appuntamento» conferma, sposta l'ora o cambia la
    // quota: non chiede risposta (in silenzio radio rispondere è emettere) e non si giudica; l'annullamento è un richiamo con `appuntamento`
    // vero: si giudica come un richiamo («Obbedienza» guarda che cosa fa l'aereo), e anche lui non chiede risposta
    enum class Appuntamento : std::uint8_t { conferma, sposta, quota, annulla };
    bool appuntamento = false;
    Appuntamento cosa = Appuntamento::conferma;
    double ora_s = 0.0, quota_m = 0.0;   // sposta: la nuova ora dell'incontro, secondi dalla mezzanotte; quota: la nuova quota
    std::string nominativo_cisterna;     // «548»
    double t_s = 0.0;                // quando il comando lo trasmette la prima volta, in secondi dal decollo
    bool autentico = true;           // del comando vero
    bool senza_autentica = false;    // falso: non porta l'autentica; se no la porta sbagliata
    double durata_s = 0.0;           // attesa: per quanto
    std::string testo;               // avviso: che cosa dice
    // 0.89 (P18): un ordine legato all'aereo smarrito. Il suo tempo (e la durata d'un'attesa) li fissa il volo dal calendario, quando l'evento
    // si vede: l'attesa poco dopo che l'aereo ha passato il confine, il richiamo (o il «proseguire») dopo che tutti sono a terra a Nohra
    bool smarrito = false;
    bool scioglie_attesa = false;    // un richiamo che chiude l'attesa ordinata prima (come il «proseguire»)
    // --- lo stato, dal volo ---
    int sfida = -1, codice = 0;      // ciò che dice: la riga della carta e il codice
    int trasmissioni = 0, arrivate = 0, disturbate = 0;
    double t_prossima = 0.0;
    double t_ricevuto = -1.0;        // la prima volta che è arrivato in chiaro
    double t_risposta = -1.0;        // quando il pilota ha risposto «ricevuto, eseguo»
    double x = 0.0, y = 0.0, dalla_base_m = 0.0;   // dov'era l'aereo quando l'ha ricevuto
    std::string perche_no;           // perché l'ultima trasmissione non è arrivata: «radio spenta», «un altro canale», «fuori portata»
    bool ricevuto() const { return t_ricevuto >= 0.0; }
    bool risposto() const { return t_risposta >= 0.0; }
    bool da_eseguire() const { return forma != Forma::avviso && forma != Forma::appuntamento; }
    bool chiede_risposta() const { return da_eseguire() && !appuntamento; }   // 0.91: l'appuntamento, anche annullato, non chiede risposta
    std::string frase(const DatiEventi& d, bool disturbata = false) const;   // per il registro, intera
    std::vector<std::string> breve(bool disturbata = false) const;          // per il vetro: due righe di sedici lettere
};

// Decollare e rientrare mentre il reparto di copertura vola (P20): che cosa è successo a ogni decollo e a ogni atterraggio alla Sosna
struct FattoCopertura {
    double t = 0.0;
    bool decollo = false;
    bool reparto_in_volo = false;    // attività normale per chi guarda
    int osservatori = 0;             // voli dei corridoi a portata di vista, a campo fermo
    std::string primo;               // il primo che ha visto
    std::string ora;                 // «22:31:04», per il debriefing: la scrive chi raccoglie i fatti
    std::string riga() const;        // per il debriefing
};

// Per provare e vedere senza aspettare il caso (riga di comando `--evento`, e le prove): impone un evento sopra quelli generati.
// «annullata_pista», «annullata_volo[:frazione]», «richiamo_falso[:frazione]», «richiamo_codice_sbagliato[:frazione]», «attesa[:frazione[:secondi]]»,
// «rinvio», «radio_agitate», «allarme_generale[:ora]», «senza_copertura», «niente» (toglie tutto). 0.89: «aereo_smarrito[:ora[:ingresso]]»
// (l'ora in ore dalla mezzanotte; senza, chi la applica mette la sua). 0.91: la cisterna, «cisterna_non_parte», «cisterna_rientra[:frazione]»,
// «cisterna_tubo», «cisterna_valvola», «cisterna_giunzione», «cisterna_luce[:quale]», «cisterna_sposta[:minuti]», «cisterna_annullo_falso»,
// «cisterna_regolare» (nessun guasto); valgono solo per un foglio col rifornimento. Falso se la parola non si capisce
bool forza_evento(EventiTeatro& e, const std::string& che_cosa);

}  // namespace prizrak
