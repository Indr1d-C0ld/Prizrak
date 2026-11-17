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

namespace segnali {
// --- riconoscere il gesto del pilota: necessità del programma, STIMA ---
inline constexpr double DONDOLIO_GRADI = 15.0;      // l'ala deve passare questa inclinazione, da una parte e poi dall'altra
inline constexpr int DONDOLIO_INVERSIONI = 2;       // due inversioni nette (37 §8, S2: «bastano a un occhio»); alla 0.84.0 erano tre
inline constexpr double DONDOLIO_ENTRO_S = 10.0;    // dentro questo tempo
inline constexpr int LUCI_CICLI = 4;                // almeno quattro cicli acceso-spento (37 §8, S3: PROPOSTA)
inline constexpr double LUCI_PAUSA_S = 5.0;         // un intervallo più lungo spezza la serie
inline constexpr double LUCI_REGOLARE = 1.6;        // l'intervallo più lungo su quello più corto: sotto, il ritmo è regolare («non posso»)
inline constexpr double LUCI_IRREGOLARE = 2.5;      // sopra, è irregolare («emergenza»); in mezzo non si capisce che cosa voglia dire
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
    void azzera() { *this = GestiPilota{}; }
    // rollio in gradi; luci: quelle di navigazione o di formazione accese; carrello: fuori. Rende il gesto riconosciuto in questo passo
    Gesto passo(double t, double rollio_gradi, bool luci, bool carrello);
    // 0.84.0 (regola spenta): non serve, il rollio di prima sta in Autenticazione
    double t_dondolio() const { return t_dondolio_; }
    std::uint64_t impronta() const;

private:
    int segno_ = 0, inversioni_ = 0, lampi_ = 0;
    double t_inversione_[2] = {-1e9, -1e9}, t_dondolio_ = -1e9;
    bool luci_ = false, carrello_ = false, primo_ = true;
    double t_luci_ = -1e9, breve_ = 1e9, lungo_ = 0.0;
    bool detto_ = false;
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
    std::string chi;           // il nominativo del caccia
    std::string gesto;         // «serie 1: dondola le ali davanti a sinistra»
    bool visto = true, capito = true;
    std::string perche;        // se non visto o non capito
    std::string seguito;       // che cosa è stato riferito e deciso
    std::string testo() const; // una riga, per gli eventi del debriefing
};

}  // namespace prizrak
