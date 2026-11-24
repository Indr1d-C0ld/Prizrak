#pragma once
// Una missione (nodo 6): i dati di data/missioni/<nome>.toml (partenza, punti di rotta coi tempi previsti, obiettivi
// per ruolo su un sito della difesa, finestra, testo dell'ordine) e il suo svolgimento: punti passati, esposizione a
// ogni radar, cronologia degli eventi, fine (rientro, abbattimento, schianto o interruzione), esito e voto per il
// debriefing. Deterministica: avanza col passo della scena di volo e legge solo il suo stato.

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "esercizio.hpp"
#include "giudizio.hpp"
#include "prove.hpp"

namespace prizrak {

class Terreno;
class VoloProva;

struct PuntoRotta {
    std::string nome;
    double lat = 0, lon = 0, x = 0, y = 0;   // geografiche e piano locale
    double tempo_s = 0;                      // tempo previsto dalla partenza
};

struct DatiMissione {
    std::string nome, data, scenario = "slice_fulda";
    std::string carico;   // [carico]: il carico consigliato di questa missione, nel testo di CaricoMissione; vuoto: quello di serie di baie.toml (nodo 75)
    bool guerra = false;       // guerra aperta: «se salta tutto». Le prove ci sono, ma nessuno chiede conto. Dal foglio, o dal mondo se ci si è arrivati
    bool guerra_nel_foglio = false;
    // Il gradino di conflitto (nodo 85, app/conflitto.hpp): [conflitto] del foglio, o la lettura dei fogli di prima. `gradino` è quello scelto per questo
    // volo fra gli ammessi: di serie quello del foglio. Vale a regola conflitto_085 accesa; a regola spenta decidono `guerra_nel_foglio` e [forze] come prima
    Conflitto conflitto;
    Gradino gradino = Gradino::guerra_fredda;
    bool guerra_del_foglio(bool regola_085) const { return regola_085 ? guerra_del_gradino(gradino) : guerra_nel_foglio; }
    double pavimento(bool regola_085) const { return regola_085 ? std::max(tensione_minima, pavimento_tensione(gradino)) : tensione_minima; }
    // L'ordine com'è battuto a quel gradino: il titolo (ordine speciale in pace, di combattimento in guerra), il punto 1 «Situazione» e, in fondo, il punto «Regole»
    std::vector<std::string> righe_al_gradino(Gradino g) const;
    int codice_missione = 0;   // unico per sortita: dalla carta del giorno (dossier 26)
    bool altri_siti = false;   // anche gli altri siti dello scenario, oltre al set della missione
    double vento_m_s = 0.0;   // [meteo]: il vento a 6 m, da cui la turbolenza
    std::string regime;       // [meteo]: il tempo fissato dalla missione; vuoto, quello del teatro a quell'ora
    bool vento_076 = false;   // [meteo] vento_dal_076: dalla 0.76 (regola aggancio_076) col regime fissato l'aria si sposta, anche se il regime dice di no
    double tensione_minima = 0.0;   // [forze]: la tensione con cui si parte, se il teatro ne ha meno. Vale per il volo; dopo resta quel che il volo ha aggiunto
    int ordine = 1;
    int ora[3] = {11, 0, 0};
    double partenza[4] = {50.5, 10.4, 300.0, 215.0};   // lat, lon, metri sul terreno, prua
    bool atterra = false;                    // si finisce fermi sulla pista, non all'ultimo punto
    bool decollo = false;                    // si parte dalla base, sulla pista (nodo 59); se no, già in aria nel punto qui sopra
    std::vector<PuntoRotta> rotta;
    std::string sito;
    std::vector<std::string> primari, secondari;
    // Di che cosa è fatto l'obiettivo. Di norma gli elementi dei ruoli primari del sito della missione; oppure di un altro sito del teatro, di una colonna, di un punto da colpire
    std::string posto;                 // il nome del sito fra i [[siti_teatro]]; vuoto: quelli della missione
    std::string colonna;               // una colonna: `mezzi` fuori uso
    int mezzi = 0;
    double punto_x = 0, punto_y = 0, punto_raggio_m = 0;   // un punto: una bomba entro il raggio
    double punto_lat = 0, punto_lon = 0;
    std::string luogo;                 // una voce del catalogo: `strutture` fuori uso. Il punto resta per misurare lo scarto
    int strutture = 0;
    std::string nome_primari = "HPI";  // come si chiamano nel debriefing
    std::string sommario, carta = "CARTA DI LAVORO · RHÖN", difficolta;   // la scheda fra gli ordini
    double finestra_s = 600.0, raggio_punto_m = 2000.0, raggio_uscita_m = 3000.0;
    std::string timbro, esemplare, protocollo, foto;
    std::vector<std::string> righe;   // l'ordine, con i segnaposto già sostituiti
    std::vector<std::string> righe_modello;   // coi segnaposto
    int giorno_anno = 290, mese = 10;         // il 17 ottobre
    int giorno_foglio = -1, mese_foglio = 0;  // dalla `data` del file, se si legge («1 luglio 1986»); se no −1. Dalla 0.73.1 l'esercizio vola quel giorno
    int giorno_del_volo(bool foglio) const { return foglio && giorno_foglio > 0 ? giorno_foglio : giorno_anno; }
    int mese_del_volo(bool foglio) const { return foglio && giorno_foglio > 0 ? mese_foglio : mese; }
    // L'ordine riscritto per quell'ora, in ore dalla mezzanotte del 17 ottobre 1986: la guerra va avanti, il foglio segue
    void quando(double ore);
    void scrivi_righe();

    // Lancia std::runtime_error; il terreno dà il piano locale dei punti
    static DatiMissione carica(const std::string& percorso, const Terreno& terreno);
    std::string orologio(double t) const;   // «11:24:07» al tempo t dalla partenza
    std::string in_toml() const;            // il file che carica() rilegge uguale: l'editor salva così (nodo 64)
    std::string codice_rapida;              // la partita veloce che l'ha generata, se è una
    double uscita_vecchia[2] = {0.0, 0.0};  // dove stava l'ultimo punto prima della 0.70: per i nastri di allora
    DatiEsercizio esercizio;                // [esercizio]: un volo d'addestramento, senza obiettivi (nodo 71, app/esercizio.hpp)
};

// Un secondo di volo, per l'analisi: non entra nella simulazione
struct CampioneVolo {
    double t = 0;
    float x = 0, y = 0, z = 0, suolo = 0, ias = 0, mach = 0, vz = 0, nz = 1, alfa = 0, rollio = 0, becc = 0, prua = 0, giri = 0, pb = 0, carb = 0;
    std::uint8_t tracce = 0, illuminato = 0, minacce = 0;   // quanti radar l'hanno in traccia, quanti illuminatori, quanti contatti sulla Beryoza
};

enum class FineMissione : std::uint8_t { in_corso, rientro, abbattuto, schianto, interrotta, fuori_zona, altrove, eiezione, ammaraggio };
enum class EsitoMissione : std::uint8_t { in_corso, riuscita, parziale, fallita };
const char* nome_esito(EsitoMissione e);

class Missione {
public:
    struct Evento {
        double t = 0.0;
        std::string testo;
        bool registro = false;   // dal registro della scena (maiuscolo, come sull'HUD)
    };
    struct Esposizione {
        std::string radar;   // nome dell'elemento del sito o del radar
        double secondi = 0.0;
        double prima = -1.0;   // primo istante in traccia, −1 se mai
    };

    explicit Missione(DatiMissione d) : d_(std::move(d)), esercizio_(d_.esercizio, d_.rotta, d_.raggio_punto_m) {}

    // Un passo dopo VoloProva::passo; `interrompi` chiude la missione a comando
    void passo(const VoloProva& v, double dt, bool interrompi = false);

    const DatiMissione& dati() const { return d_; }
    double tempo() const { return t_; }
    FineMissione fine() const { return fine_; }
    bool finita() const { return fine_ != FineMissione::in_corso; }
    EsitoMissione esito() const;
    bool aereo_perso() const;                // abbattuto, schiantato, in acqua o lasciato col sedile
    int voto() const;                        // 5 ottimo … 1 pessimo
    // 0.86 (regola voto_086, app/giudizio.hpp): il voto dell'esito e della fine del volo, prima di ogni penalità. `finestra_fallisce`: in guerra
    // convenzionale i primari caduti fuori dalla finestra fanno fallita la missione, non parziale
    int voto_base(bool finestra_fallisce = false) const;
    // Il giudizio secondo il gradino, da chi chiude il volo. Se c'è, voto, esito e osservazioni vengono da lui; se no (regola spenta, un nastro di
    // prima, l'addestramento) vale il voto della 0.85
    void giudizio_del_gradino(Giudizio g) { giudizio_ = std::move(g); }
    const std::optional<Giudizio>& giudizio_del_gradino() const { return giudizio_; }
    double t_prima_raffica() const { return t_prima_raffica_; }   // quando ha sparato il cannone la prima volta, −1 se mai
    // chi chiude il volo le ha lette: in pace pesano sul voto. Se per colpa di questo volo è guerra, è il fallimento
    void prove_finali(Negabilita n, bool guerra_scatenata = false) { negabilita_ = n, guerra_scatenata_ = guerra_scatenata; }
    bool guerra_scatenata() const { return guerra_scatenata_; }
    Negabilita negabilita() const { return negabilita_; }
    static int penalita_civili(int civili, int protetti);   // i punti tolti al voto per i danni al mondo, in questo volo
    int civili_colpiti() const { return civili_colpiti_; }
    int siti_protetti_colpiti() const { return siti_protetti_colpiti_; }
    const char* giudizio() const;            // la parola del voto
    std::vector<std::string> osservazioni() const;   // le note del comandante, al più due
    int primari_distrutti() const { return primari_distrutti_; }
    int primari_totali() const { return primari_totali_; }
    int secondari_distrutti() const { return secondari_distrutti_; }
    double t_primari() const { return t_primari_; }   // quando sono caduti tutti i primari, −1 se no
    const std::vector<double>& passaggi() const { return passaggi_; }   // per punto della rotta di adesso: tempo di passaggio, −1 se no
    const std::vector<Esposizione>& esposizione() const { return esposizione_; }
    const std::vector<Evento>& eventi() const { return eventi_; }       // della missione (punti, scoperte)
    // la cronologia per il debriefing: eventi della missione e registro della scena, in ordine di tempo
    std::vector<Evento> cronologia(const VoloProva& v) const;
    const std::vector<std::array<double, 2>>& traccia() const { return traccia_; }   // ogni secondo
    const std::vector<CampioneVolo>& telemetria() const { return telemetria_; }       // ogni secondo
    CampioneVolo telemetria_a(double t) const;                                        // quello più vicino
    std::vector<double> scarti_impatti(const VoloProva& v) const;   // da ogni impatto al primario più vicino, m
    double carburante_finale() const { return carburante_; }
    // l'addestramento: il giudice dell'esercizio, se la missione ne ha uno
    const Esercizio& esercizio() const { return esercizio_; }
    bool addestramento() const { return esercizio_.attivo(); }
    std::string prendi_guasto() { return esercizio_.prendi_guasto(); }   // quel che l'istruttore fa adesso: la scena lo fa al volo

private:
    void evento(const std::string& testo) { eventi_.push_back({t_, testo}); }

    DatiMissione d_;
    Esercizio esercizio_;
    double t_ = 0.0, t_fine_ = -1.0, t_primari_ = -1.0, carburante_ = 0.0;
    std::uint64_t passi_ = 0;
    int pancia_classe_ = -1;
    std::vector<std::string> righe_ricerca_;   // chi arriva, dopo: il debriefing
    bool fuoco_a_bordo_ = false;
    FineMissione fine_ = FineMissione::in_corso, fine_pendente_ = FineMissione::in_corso;
    int primari_distrutti_ = 0, primari_totali_ = 0, secondari_distrutti_ = 0, danni_ = 0;
    int civili_colpiti_ = 0, siti_protetti_colpiti_ = 0;
    double scia_s_ = 0.0;
    bool b_passato_ = false;
    bool relyef_identificato_ = false;
    int iff_interrogazioni_ = 0;      // le interrogazioni IFF del Prizrak (0.78): emettono
    std::string iff_ascoltato_;       // chi le ha identificate
    // 0.80: il radar aria-aria: quanto ha emesso e agganciato, chi l'ha ascoltato e per quanto, quanti agganciati, quanti avvisatori dei nostri
    double radar_emesso_s_ = 0.0, radar_aggancio_s_ = 0.0, radar_ascoltato_s_ = 0.0, iff_pericolo_s_ = 0.0;
    std::string radar_ascoltato_da_;
    int radar_agganciati_ = 0, radar_avvisatori_ = 0;
    int raffiche_ = 0, raffiche_viste_ = 0, raffiche_sentite_ = 0;   // il cannone (0.79)
    std::string cannone_riga_;
    int aa_lanci_ = 0, aa_chiusi_ = 0;   // i missili aria-aria (0.81): lanci ed esiti già scritti
    std::size_t aa_visti_ = 0;
    std::string aria_riga_;
    std::string segnali_riga_;   // 0.84.1: l'intercettazione, quanti segnali non visti o non capiti e perché
    std::size_t verbale_letti_ = 0;
    std::string cm_riga_;   // 0.83: le contromisure: che cosa hanno salvato e che cosa sono costate
    // 0.82: chi ha sparato al Prizrak, con che cosa, da dove e perché gli era permesso; e i fatti della NATO che il pilota non ha visto
    std::size_t nato_fatti_ = 0, nato_fuochi_ = 0;
    std::vector<std::string> nato_righe_;
    double relyef_sentito_s_ = 0.0;
    std::vector<double> passaggi_;
    std::map<int, double> passati_id_;
    bool ritardo_pi_ = false;
    std::vector<Esposizione> esposizione_;
    std::vector<char> in_traccia_, agganciato_;
    std::map<std::string, bool> awacs_in_traccia_;
    std::vector<Evento> eventi_;
    bool avvistato_ = false;
    std::vector<bool> centri_visti_;
    std::size_t fatti_letti_ = 0;
    std::string collisione_;
    Negabilita negabilita_ = Negabilita::piena;
    bool guerra_scatenata_ = false;
    std::optional<Giudizio> giudizio_;
    double t_prima_raffica_ = -1.0;
    int echi_notati_ = 0, echi_falsi_ = 0, radio_sentite_ = 0, radio_soccorso_ = 0;
    double quadro_sconosciuto_s_ = 0.0;
    std::string nome_quadro_;
    int battute_nascoste_ = 0;
    std::vector<std::array<double, 2>> traccia_;
    std::vector<CampioneVolo> telemetria_;
};

}  // namespace prizrak
