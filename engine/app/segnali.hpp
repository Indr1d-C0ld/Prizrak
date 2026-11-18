#pragma once
// I segnali fra intercettore e intercettato (correzione 0.84.1, regola segnali_0841; dossier 37). La tavola è quella dell'ICAO com'era nel 1986,
// la stessa della legge della RDT del 1982 (37 §2.2): serie 1 «seguimi» (l'intercettore davanti e a sinistra dondola le ali, poi vira piano; di
// notte anche le luci a intervalli irregolari), serie 2 «puoi proseguire» (stacco brusco in salita), serie 3 «atterra qui» (carrello giù sopra
// la pista, di notte i fari fissi); e dell'intercettato: dondolio «capito, eseguo», serie 4 «campo inadatto» (carrello su sopra la pista),
// serie 5 «non posso eseguire» (tutte le luci a ritmo regolare), serie 6 «emergenza» (lampeggio irregolare).
// Qui stanno tre cose, senza il volo attorno: i gesti del pilota riconosciuti dai comandi che ci sono già (rollio, luci, carrello: nessun tasto
// nuovo); la regola del «visto e capito» (37 §8, S4), nei due sensi; e il verbale dell'intercettazione per il debriefing (S10).
// LA CARTA NON DÀ NUMERI (37 §2.2: né gradi, né quante volte, né in quanti secondi). Tutti i numeri qui sotto sono STIMA: le soglie per
// riconoscere un gesto sono una necessità del programma, non un dato; le distanze poggiano sui testimoni del dossier (fra 30 e 500 m).

#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

enum class Gesto : std::uint8_t { nessuno, dondolio, luci_regolari, luci_irregolari, luci_confuse, carrello_giu, carrello_su };
const char* nome_gesto(Gesto g);
std::vector<std::string> righe_segnale_cabina(Gesto g);   // 0.84.3: la stessa riga per l'HUD, su una o due righe di sedici lettere al più
const char* nome_segnale_cabina(Gesto g);   // 0.84.2: la riga che dice al pilota che cosa il gioco ha riconosciuto; vuota per il carrello

namespace segnali {
// --- riconoscere il gesto del pilota: necessità del programma, STIMA ---
inline constexpr double DONDOLIO_GRADI = 15.0;      // l'ala deve passare questa inclinazione, da una parte e poi dall'altra
inline constexpr int DONDOLIO_INVERSIONI = 2;       // due inversioni nette (37 §8, S2: «bastano a un occhio»); alla 0.84.0 erano tre
inline constexpr double DONDOLIO_ENTRO_S = 10.0;    // dentro questo tempo
inline constexpr int LUCI_CICLI = 4;                // almeno quattro cicli acceso-spento (37 §8, S3: PROPOSTA)
inline constexpr double LUCI_PAUSA_S = 5.0;         // un intervallo più lungo spezza la serie
inline constexpr double LUCI_REGOLARE = 1.6;        // l'intervallo più lungo su quello più corto: sotto, il ritmo è regolare («non posso»)
inline constexpr double LUCI_IRREGOLARE = 2.5;      // sopra, è irregolare («emergenza»); in mezzo non si capisce che cosa voglia dire
// --- 0.84.2 (regola segnali_0842): il dondolio più severo e le luci più comode. Sempre necessità del programma, sempre STIMA: la carta non
// dà numeri, e questi non sono «storici». Un dondolio è: l'ala oltre l'ampiezza minima da una parte, poi dall'altra, poi di nuovo dalla prima
// (due inversioni vere: alla 0.84.1 ne bastava una, e rimettere le ali in piano passando dall'altra parte era preso per un segnale); a ritmo
// (da un lato all'altro in non più di tanto); attorno alle ali in piano e tornando in piano; senza cambiare prua (un dondolio non è una virata)
inline constexpr double DONDOLIO_AMPIEZZA_GRADI = 20.0;   // ogni volta l'ala passa questa inclinazione
inline constexpr int DONDOLIO_LATI = 3;                   // da una parte, dall'altra, e di nuovo: due inversioni
inline constexpr double DONDOLIO_RITMO_S = 4.0;           // da un lato all'altro, e dall'ultimo lato alle ali in piano, in non più di tanto
inline constexpr double DONDOLIO_PIANO_GRADI = 10.0;      // «ali in piano»: dentro tanto
inline constexpr double DONDOLIO_CENTRO_GRADI = 12.0;     // il mezzo fra le due inclinazioni estreme non è più in là di tanto dalle ali in piano
inline constexpr double DONDOLIO_PRUA_GRADI = 15.0;       // la prua, finito il gesto, non è più in là di tanto da dov'era
inline constexpr double DONDOLIO_PRUA_MAX_GRADI = 30.0;   // e durante il gesto non si sposta mai più di tanto (un aereo lento, dondolando, la muove)
// le luci: una mano che intanto vola non tiene un ritmo entro il 60% (misurato con un modello dichiarato d'una mano, nella consegna della
// 0.84.2: riconosciuta una volta su nove, e una su due presa per «emergenza»). Si guarda la mediana dei sette intervalli e quanti le stanno
// vicino: un inciampo non rovina la serie, e nel dubbio il gioco dice «non chiaro» invece di scegliere un significato
inline constexpr double LUCI_BANDA = 1.8;                 // «vicino alla mediana»: fra la mediana diviso tanto e la mediana per tanto
inline constexpr int LUCI_REGOLARI_MIN = 6;               // regolare: almeno sei intervalli su sette vicini alla mediana
inline constexpr int LUCI_IRREGOLARI_MAX = 4;             // irregolare: non più di quattro, e il più lungo almeno LUCI_IRREGOLARE volte il più corto
inline constexpr double LUCI_PAUSA_0842_S = 6.0;          // la pausa che spezza la serie
// --- essere visti (37 §8, S4): STIMA, sui testimoni del §6 ---
inline constexpr double GESTO_GIORNO_M = 1000.0;    // un dondolio o un carrello si leggono di giorno entro circa 1 km
inline constexpr double GESTO_NOTTE_M = 1500.0;     // di notte solo dalle luci che si muovono, un po' più in là; a luci spente mai
inline constexpr double CARRELLO_GIORNO_M = 4000.0; // il carrello fuori o dentro d'un aereo che gira sul campo si vede da più lontano d'un dondolio; di notte non si vede
inline constexpr double LUCI_GIORNO_M = 400.0;      // un lampeggio di luci di giorno si nota solo da vicino
inline constexpr double LUCI_NOTTE_M = 5000.0;
inline constexpr double BORDO = 0.8;                // oltre questa parte della distanza massima si vede una volta su due (dal seme)
inline constexpr double P_BORDO = 0.5;
inline constexpr double P_LETTO_NOTTE = 0.75;       // di notte, visto, è letto giusto «spesso» (dal seme); di giorno sempre
inline constexpr double CODA_CIECA_GRADI = 10.0;    // chi guarda non vede dritto dietro di sé, dentro questo cono attorno alla coda (oltre, voltandosi e con gli specchi, sì)
// --- la cabina del Prizrak: che cosa il pilota può vedere (montanti e lato cieco). STIMA sulla forma della cabina del gioco ---
inline constexpr double CABINA_DIETRO_GRADI = 135.0;   // oltre, dietro le spalle: sedile e fusoliera
inline constexpr double CABINA_SOTTO_MUSO_GRADI = -15.0, CABINA_MUSO_GRADI = 25.0;   // sotto il muso, dentro ±25°
inline constexpr double CABINA_SOTTO_GUANCIA_GRADI = -30.0, CABINA_GUANCIA_GRADI = 70.0;   // di lato al muso, fino a ±70°, si vede più in basso
inline constexpr double CABINA_SOTTO_GRADI = -50.0;    // sotto la pancia, da ogni parte
inline constexpr double MONTANTE_GRADI = 31.0, MONTANTE_LARGO_GRADI = 2.5;   // i due montanti del parabrezza
inline constexpr double CABINA_GIORNO_M = 1500.0, CABINA_NOTTE_M = 4000.0;   // un caccia che dondola, di giorno; le sue luci, di notte
}  // namespace segnali

// I gesti del pilota del Prizrak, riconosciuti dai comandi che ci sono già. Un passo alla volta; un gesto riconosciuto esce una volta sola
class GestiPilota {
public:
    void azzera() {
        const bool s = severo_;
        *this = GestiPilota{};
        severo_ = s;
    }
    // rollio in gradi; luci: quelle di navigazione o di formazione accese; carrello: fuori. Rende il gesto riconosciuto in questo passo
    Gesto passo(double t, double rollio_gradi, bool luci, bool carrello);
    // 0.84.2 (regola segnali_0842): il dondolio severo (tre lati, ritmo, ali in piano, prua ferma) e le luci comode. prua in gradi; luci: una
    // maschera, un bit per ogni gruppo di luci che il Prizrak ha (navigazione, formazione): conta ogni gruppo che si accende o si spegne,
    // anche con l'altro acceso fisso («tutte le luci»). Con severo spento fa quello che fa l'altra
    void severo(bool si) { severo_ = si; }
    Gesto passo(double t, double rollio_gradi, double prua_gradi, unsigned luci, bool carrello);
    int lampi() const { return lampi_; }   // i cambi di luce della serie in corso
    // 0.84.0 (regola spenta): non serve, il rollio di prima sta in Autenticazione
    double t_dondolio() const { return t_dondolio_; }
    std::uint64_t impronta() const;

private:
    int segno_ = 0, inversioni_ = 0, lampi_ = 0;
    double t_inversione_[2] = {-1e9, -1e9}, t_dondolio_ = -1e9;
    bool luci_ = false, carrello_ = false, primo_ = true;
    double t_luci_ = -1e9, breve_ = 1e9, lungo_ = 0.0;
    bool detto_ = false;
    // 0.84.2
    bool severo_ = false;
    int lati_ = 0, lato_ = 0;   // quanti lati alternati finora, e l'ultimo contato
    double t_lato_ = -1e9, prua0_ = 0.0, rollio_max_ = 0.0, rollio_min_ = 0.0;
    unsigned maschera_ = 0;
    double intervalli_[7] = {};
};

// Chi guarda e che cosa c'è da vedere. Le direzioni sono di chi guarda: dove sta l'altro rispetto al suo muso
struct Sguardo {
    double avanti_m = 0, destra_m = 0, su_m = 0;   // l'altro, negli assi di chi guarda
    bool notte = false;
    bool luci = false;        // l'altro ha le luci accese (di notte un gesto si legge solo dalle luci)
    bool di_luci = false;     // il gesto è fatto con le luci (serie 5 e 6), non con l'aereo
    bool del_carrello = false;   // il gesto è il carrello: chi gira sul campo lo guarda da ogni parte, e di notte non lo vede
    bool dalla_cabina = false;   // chi guarda è il pilota del Prizrak: valgono i montanti e il lato cieco della sua cabina
    double visibilita_m = 30000.0;
    double caso_visto = 0.0, caso_letto = 0.0;   // due estrazioni dal seme, usate solo dove non basta la geometria
};
struct Lettura {
    bool visto = false, capito = false;
    const char* perche = "";   // perché non è stato visto, o non è stato capito: lo dice il debriefing
};
Lettura leggi_gesto(const Sguardo& s);

// Una riga del verbale (37 §8, S10): gesto fatto — visto o no — come fu letto — che cosa fu riferito a terra — che cosa decise la terra
struct RigaVerbale {
    double t = 0.0;
    bool patto = false;        // la parte del caccia
    bool del_caccia = true;    // chi ha fatto il gesto: il caccia, o il Prizrak
    bool nota = false;         // non un gesto: che cosa è stato riferito a terra, o che cosa ha deciso la terra
    bool per_radio = false;    // 0.84.2: non un gesto ma una frase sul canale di soccorso: «sentito», non «visto»
    std::string chi;           // il nominativo del caccia
    std::string gesto;         // «serie 1: dondola le ali davanti a sinistra»
    bool visto = true, capito = true;
    std::string perche;        // se non visto o non capito
    std::string seguito;       // che cosa è stato riferito e deciso
    std::string testo() const; // una riga, per gli eventi del debriefing
};

}  // namespace prizrak
