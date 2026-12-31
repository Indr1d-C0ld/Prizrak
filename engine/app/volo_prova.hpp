#pragma once
// Volo (nodi 3–5): il Prizrak col modello di volo a 6 gradi di libertà sul terreno di Fulda (o procedurale), comandato
// dal pilota con cloche, pedaliera e manetta, fly-by-wire e autopilota, visto dal cockpit (grafica/cockpit.hpp) in
// tutte le viste del telaio: F1 frontale (mondo, HUD, MFD della carta e della torretta, SPO-15 e firma), F2 alta,
// F3 carta, F6 sensore, F7 pannello completo, F8 e F9 console. La torretta si stabilizza sul terreno (lasciato il
// comando, resta sul punto che guardava). Armi (nodo 5): baie (2,5 s), laser della torretta sul punto guardato (40 s di calore, 60 s per
// smaltirlo), due KAB-500L guidate sulla macchia con l'indice di sgancio nell'HUD, danni al sito, MIM-23B della
// batteria con l'esito sul Prizrak, esplosioni, fumo e scie. Schianto col terreno; R per ripartire. Pagine degli MFD coi
// tasti e ingrandimento delle zone (nodo 7, volo_mfd.cpp).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_set>
#include <vector>

#include "guida_atterraggio.hpp"
#include "eventi_teatro.hpp"
#include "eiezione.hpp"
#include "ricerca.hpp"
#include "fisiologia.hpp"
#include "regole.hpp"
#include "cestello.hpp"
#include "sonda.hpp"
#include "grafica/caratteri.hpp"
#include "grafica/cockpit.hpp"
#include "grafica/effetti.hpp"
#include "grafica/palette.hpp"
#include "grafica/resa_terreno.hpp"
#include "avionica.hpp"
#include "carico.hpp"
#include "aggancio.hpp"
#include "cannone.hpp"
#include "guidate.hpp"
#include "localizzatore.hpp"
#include "fascicolo.hpp"
#include "avversario.hpp"
#include "irst.hpp"
#include "radar_bordo.hpp"
#include "aria_aria.hpp"
#include "awacs.hpp"
#include "colonne.hpp"
#include "conflitto.hpp"
#include "civili.hpp"
#include "errore.hpp"
#include "danni_mondo.hpp"
#include "difesa.hpp"
#include "foglio_carta.hpp"
#include "geometria_nastro_640.hpp"
#include "geometria_schermo.hpp"
#include "interprete_clic.hpp"
#include "meteo.hpp"
#include "termico.hpp"
#include "grafica/mondo_del_volo.hpp"
#include "grafica/popolamento.hpp"
#include "luoghi.hpp"
#include "stato_teatro.hpp"
#include "vista_carta.hpp"
#include "nucleo/armi.hpp"
#include "nucleo/brandeggio.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "nucleo/torretta.hpp"
#include "nucleo/struttura.hpp"
#include "nucleo/volo.hpp"
#include "scena.hpp"
#include "sole.hpp"
#include "sistemi.hpp"
#include "controllore.hpp"
#include "quadro_radar.hpp"
#include "radio.hpp"
#include "voli_vivi.hpp"
#include "caccia.hpp"
#include "segnali.hpp"
#include "contromisure.hpp"
#include "nato.hpp"
#include "patto.hpp"
#include "autenticazione.hpp"
#include "prove.hpp"
#include "traffico_aereo.hpp"
#include "fkp.hpp"
#include "rakurs.hpp"
#include "fascicolo_bersaglio.hpp"

namespace prizrak {

// direzione dagli assi corpo (x avanti, y destra, z giù) al piano locale (est, nord, su) con gli angoli di Eulero
inline std::array<double, 3> corpo_a_mondo(double prua, double becc, double rollio, const std::array<double, 3>& b) {
    constexpr double G = std::numbers::pi / 180.0;
    const double cf = std::cos(rollio * G), sf = std::sin(rollio * G), ct = std::cos(becc * G), st = std::sin(becc * G);
    const double cp = std::cos(prua * G), sp = std::sin(prua * G);
    const double n = ct * cp * b[0] + (sf * st * cp - cf * sp) * b[1] + (cf * st * cp + sf * sp) * b[2];
    const double e = ct * sp * b[0] + (sf * st * sp + cf * cp) * b[1] + (cf * st * sp - sf * cp) * b[2];
    const double d = -st * b[0] + sf * ct * b[1] + cf * ct * b[2];
    return {e, n, -d};
}

// la linea di mira negli assi del corpo: il prisma ruota attorno all'asse trasversale (elevazione: 0 avanti, −90 sotto,
// −160 indietro) e devia di lato (azimut ±35°, i limiti della Kaira) dentro quel piano (concept 02 §2), quindi copre ±35° di lato anche
// sotto l'aereo
inline std::array<double, 3> verso_torretta(double az, double el) {
    constexpr double G = std::numbers::pi / 180.0;
    return {std::cos(az * G) * std::cos(el * G), std::sin(az * G), -std::cos(az * G) * std::sin(el * G)};
}

// Uno scoppio per il modello del nodo 74 (regola effetti_074): la testata con le sue schegge, e dove è scoppiata rispetto a ciò che ha toccato
struct Scoppio074 {
    ScoppioSchegge schegge;
    double profondita = 0.0;   // m sotto la superficie (Young, nodo 73)
    bool dentro = false;       // ha passato un tetto o una parete
    Superficie superficie = Superficie::suolo;
    double vx = 0.0, vy = 0.0; // il verso in pianta, per la striscia delle incendiarie
    bool proietto = false;     // un proietto del cannone (0.79): niente cratere e niente strada interrotta
};

struct Annotazione {
    enum class Genere { croce, cerchio, triangolo, tratto, punto };   // punto: segnato in volo
    Genere genere = Genere::croce;
    double x = 0, y = 0, x2 = 0, y2 = 0;   // il tratto ha due capi
    int numero = 0;
};

class TabletMfd;
class VoloProva : public Scena {
    friend class TabletMfd;
    TabletMfd* copia_mfd_ = nullptr;  // solo per la durata di un disegno richiesto dal tablet
public:
    // un E-3 (nodo 72, app/volo_awacs.cpp)
    struct Awacs {
        std::string nome;
        std::unique_ptr<Radar> radar;
        int volo = -1, orbita = -1;   // il volo del calendario, o l'orbita di awacs.toml
        double x = 0, y = 0, z = 0, prua = 0;
        bool in_orbita = false;       // in quota, col radar acceso
        bool fuori = false;           // 0.82 (D49): colpito, ha lasciato l'orbita (o è caduto): non torna
    };
    VoloProva(const std::string& cartella_dati, RegolazioniBrandeggio r = {});
    static void usa_terreno_di_allora(bool si);   // per chi costruisce la scena di un nastro di prima della 0.66

    void passo(const ComandiBanco& c, double dt) override;
    void disegna(Tela& t, double alfa, const Diagnostica& d) override;
    const Palette& palette() const override { return viso_ ? pal_viso_ : pal_; }
    std::uint64_t passi() const override { return passi_; }
    std::uint64_t impronta() const override;
    const Terreno& terreno() const { return terreno_; }
    const Luoghi& luoghi() const { return *luoghi_; }
    // Lo scoppio sul mondo: abitati, oggetti, basi. W in kg di TNT. Quel che crolla si vede, non si urta più e resta fino alla fine della guerra
    void colpo_mondo(double x, double y, double z, double W_kg);
    // dal nodo 74: con la testata intera (schegge sulle sagome, nube, incendiaria, cratere dalla profondità). W è la sua W_aria
    void colpo_mondo(double x, double y, double z, double W_kg, const Scoppio074* s);
    // il modello del nodo 74 per un'arma arrivata: soffio e schegge su siti, colonne e mondo, il fuoco, gli effetti dell'evento (volo_effetti.cpp)
    void scoppio_ordigno(const Ordigno& b);
    const Sagome& sagome() const { return sagome_; }
    struct ConteggioMondo {
        int crollati = 0, gravi = 0, lievi = 0, civili = 0, protetti = 0;   // civili e protetti: crollati o gravi
        double massa_kg = 0.0;   // quella venuta giù
    };
    const ConteggioMondo& conteggio_mondo() const { return conteggio_mondo_; }
    // Quanti girano rispetto all'ora di punta: l'ora, il giorno e la guerra (dossier 14 §2.4 e §2.7)
    double fattore_traffico() const { return traffico_ora().fattore; }
    double fattore_treni() const { return traffico_ora().fattore_treni; }
    const std::vector<Istanza>& relitti_traffico() const { return relitti_traffico_; }
    int crateri_mondo() const { return static_cast<int>(crateri_.size()); }
    const std::vector<std::array<float, 3>>& crateri() const { return crateri_; }
    int incendi_vivi() const { return static_cast<int>(incendi_mondo_.size()); }
    int secondari_attesi() const { return static_cast<int>(secondari_.size()); }
    int macerie_mondo() const { return static_cast<int>(macerie_.size()); }
    int soccorsi_arrivati() const { return static_cast<int>(soccorsi_vivi_.size()); }
    int soccorsi_chiamati() const { return static_cast<int>(soccorsi_chiamati_.size()); }
    int strade_interrotte() const { return static_cast<int>(interruzioni_.size()); }
    int celle_in_fiamme() const { return static_cast<int>(celle_fuoco_.size()); }
    int corpi_in_caduta() const { return static_cast<int>(in_caduta_.size()); }
    int hangar_scoppiati() const { return hangar_scoppiati_; }
    int celle_arse() const { return static_cast<int>(celle_arse_.size()); }
    void accendi_cella_prova(double x, double y);   // per le prove
    void fuoco_prova(int giri) { for (int i = 0; i < giri; ++i) passo_fuoco_campi(); }
    const std::vector<Schermo>& schermi_ora() const { return schermi_; }
    const Popolamento::Danni& danni_mondo() const { return danni_mondo_; }
    const MondoDelVolo& mondo() const { return mondo_; }   // 1.16.0: i corpi come li vede questo volo, coi suoi lotti
    bool ostacolo_abbattuto(const Ostacolo* o) const { return std::find(abbattuti_.begin(), abbattuti_.end(), o) != abbattuti_.end(); }
    const Aereo& aereo() const { return aereo_; }
    bool schiantato() const { return schianto_; }
    // 0.88.2 (regola correzione_0882): come è finito il volo contro il mondo, e il nome dell'ostacolo se si sa. Nessuno: non è finito così, o regola spenta
    enum class FineUrto { nessuno, suolo, ostacolo };
    FineUrto urto() const { return urto_; }
    const std::string& urto_nome() const { return urto_nome_; }
    const Torretta& torretta() const { return torretta_; }
    const std::optional<std::array<double, 3>>& punto_stabilizzato() const { return punto_; }
    // appena uscita, o col tasto SERV (A), la torretta guarda avanti e in basso (el_riposo) rispetto alla fusoliera, senza agganciare
    // il terreno; il primo comando di brandeggio le lascia il passo, e da lì si stabilizza sul terreno come sempre
    bool guarda_avanti() const { return guarda_avanti_; }
    const DifesaAerea* difesa() const { return difesa_.get(); }
    const std::vector<Istanza>& istanze_luoghi() const { return luoghi_vivi_; }   // le strutture di questo volo: si rompono, e accesi i siti i loro modelli sono quelli della difesa
    void prova_colpo_strutture(double x, double y, double z) { colpo_strutture(x, y, z, "scoppio"); }   // per le prove
    int strutture_fuori_uso(const std::string& luogo) const;   // di quel luogo del catalogo; i pezzi leggeri non contano
    // 0.104 (regola sickels_104): i velivoli a terra (corpi del mondo di categoria «velivolo») entro `raggio` da (x, y) messi fuori uso, gravi o
    // crollati, in questo volo; quelli già fuori uso da una sortita di prima non sono merito di questo volo
    int velivoli_fuori_uso(double x, double y, double raggio) const;
    // 0.104 (regola sickels_104, la guarda il volo): le difese che il foglio mette sul bersaglio, solo in questo volo. Valgono dal decollo dopo
    void imposta_reparti_foglio(std::vector<DatiReparto> r) { reparti_foglio_ = std::move(r); }
    const std::vector<DatiReparto>& reparti_foglio() const { return reparti_foglio_; }
    const Colonne* colonne() const { return colonne_.get(); }
    // Lo stato del teatro (nodo 27): quel che le sortite di prima hanno lasciato fuori uso e le ore passate. Vale subito e a ogni ripartenza
    void imposta_stato(StatoTeatro s) { stato_ = std::move(s); crea_difesa(); }
    const StatoTeatro& stato() const { return stato_; }
    StatoTeatro chiudi_sortita(double durata_s) const;   // lo stato di prima, con le perdite di questo volo e il tempo passato
    const std::vector<int>& citta_al_buio() const { return al_buio_; }   // gli indici nel catalogo, crescenti. Serviranno al volo notturno; per ora si vedono sulle carte
    std::vector<std::string> dal_comando() const;   // quel che il comando dice al pilota: tre righe al massimo
    std::vector<std::array<double, 2>> punti_fuori_uso(bool anche_di_questo_volo) const;   // per la croce sulle carte
    int fuochi() const { return static_cast<int>(fuochi_.size()); }
    // quanto una batteria sta lontana da dove la crede l'intelligence: la carta e la lista la mettono dov'era
    std::array<double, 2> scarto_noto(const std::string& posto, int batteria) const;
    // --- 0.97 (regola avversario_097; app/avversario.hpp, app/volo_avversario.cpp): l'avversario in pace e in crisi ---
    // Ciò che vale per questo volo: dove stanno davvero le batterie e i reparti mobili, dove li sa il comando e da quando, le esche, i SAM pronti.
    // Vuoto (attivo falso) a regola spenta, in addestramento, in guerra limitata e convenzionale: allora tutto com'era
    struct Avversario097 {
        bool attivo = false, crisi = false, scoperti = false, pronte = false;
        double t = 0.0, info_t = 0.0, eta_h = 0.0, scoperti_t = -1.0;   // ore del teatro (giorno × 24 + ora); l'età dell'informazione
        std::string fonte;
        std::map<std::string, std::array<double, 2>> batterie_vere, batterie_note;   // I-HAWK, per posto («missione» o il nome): dal sito di pace
        std::map<std::string, int> indice_vero, indice_noto;                          // −1 al sito di pace, n il posto della notte n
        std::map<std::string, std::array<double, 2>> reparti;                         // nato_fulda.toml, per nome: dalla posizione dei dati
        struct Esca {
            std::string posto;
            double x = 0.0, y = 0.0;
            bool nota = false;   // il comando la crede una batteria (la carta la mette)
            bool operator==(const Esca&) const = default;
        };
        std::vector<Esca> esche;
        bool operator==(const Avversario097&) const = default;
    };
    const Avversario097& avversario() const { return avv_; }
    void esche_per_prova(std::vector<Avversario097::Esca> e) { avv_.esche = std::move(e); prepara_esche(); }   // 1.1.0, solo per le prove del ФКП: le esche, senza il resto
    // 1.5.0 (regola ricognizione_109): il mondo d'una sola missione, dal suo foglio ([ricognizione] sposta ed esche): le batterie spostate (posto,
    // est e nord in metri) e i pezzi della batteria della missione che sono esche fredde. Vale dalla prossima partenza (crea_difesa); vuoto per
    // tutte le altre missioni, che restano come sono
    struct MondoMissione {
        std::vector<std::pair<std::string, std::array<double, 2>>> sposta;
        std::vector<std::string> esche;
        bool operator==(const MondoMissione&) const = default;
        bool vuoto() const { return sposta.empty() && esche.empty(); }
    };
    void imposta_mondo_missione(MondoMissione m) { mondo_missione_ = std::move(m); }
    const MondoMissione& mondo_missione() const { return mondo_missione_; }
    // Da chiamare quando gradino, giorno, ora e stato del teatro sono quelli del volo (ScenaMissione::nuova): se ciò che vale cambia, la difesa si rifà
    void aggiorna_avversario();
    // Le batterie I-HAWK fuori dal sito che il comando sa (per le prove e il debriefing): posto, dove sta, dove la crede
    int fuori_dal_noto() const;
    const DatiAvversario& dati_avversario() const { return dati_avv_; }
    struct SitoPace {
        std::string posto;   // «missione» o il nome
        double x = 0.0, y = 0.0;
    };
    const std::vector<SitoPace>& siti_di_pace() const { return siti_hawk_; }   // le batterie I-HAWK al loro sito di pace (catalogo)
    const std::vector<Istanza>& squadre_al_lavoro() const { return squadre_vive_; }   // in volo, dove si sta riparando
    // --- 0.98 (regola avversario_098; app/volo_guerra.cpp; docs/10 §3.5, §8.1 riga 98): l'avversario in guerra ---
    // La regola vale col gradino (serve anche conflitto_085). Il cielo di guerra: col teatro già in guerra aperta, al posto del cielo chiuso
    bool avversario_098_acceso() const;
    bool cielo_di_guerra() const;
    // I numeri di data/scenari/avversario_098.toml, ognuno con la sua natura nel file
    struct DatiGuerra098 {
        std::vector<std::string> incursioni_sosna{"PACCHETTO_SOSNA"};   // le missioni del calendario che attaccano la Sosna
        double raggio_sosna_m = 3000.0, quota_sosna_m = 600.0;          // un attaccante «sulla Sosna»: entro il raggio, sotto la quota dal suolo. STIMA
        double p_pista_chiusa = 0.23, pista_chiusa_h = 4.0;             // dossier 05 §2.8 [A] (CIA 1979): 3–4 piste su 15 aeroporti, riaperte in 4 ore
        std::vector<std::string> ondate{"ONDATA_1", "ONDATA_2"};        // le missioni del calendario del Patto che rientrano per un corridoio
        double corridoio_m = 6000.0, p_risponditore_guasto = 0.05;      // fuori dal corridoio oltre questa distanza; il risponditore guasto: STIMA
        static DatiGuerra098 carica(const std::string& file);           // lancia std::runtime_error; senza file, i valori qui sopra
    };
    const DatiGuerra098& dati_guerra() const { return dati_guerra_; }
    void dati_guerra(const DatiGuerra098& d) { dati_guerra_ = d, dati_guerra_letti_ = true; }   // per le prove: altri numeri
    struct Incursione098 {
        double t = 0.0, t_s = 0.0;       // tempo del volo; secondi del giorno del cielo
        std::string chi, missione;
        bool pista_chiusa = false;
        double fino_s = 0.0;             // secondi del giorno del cielo: fin quando la pista resta chiusa
    };
    const std::vector<Incursione098>& incursioni() const { return incursioni_; }
    bool pista_sosna_chiusa() const;   // adesso
    // 0.99 (regola forbici_099): la probabilità che il risponditore d'un aereo delle ondate taccia, per la qualità del Patto (di linea: il file)
    double p_risponditore_guasto_099() const { return risponditore_q_ >= 0.0 ? risponditore_q_ : dati_guerra_.p_risponditore_guasto; }
    int fuoco_amico_098() const { return fuoco_amico_; }   // i nostri rientranti abbattuti o colpiti dalle difese amiche in questo volo
    int scorte_condivise_098() const { return scorte_toccate_; }   // quante volte un motore ha consumato le scorte dell'altro
    std::vector<std::string> righe_guerra() const;   // per il debriefing: che cosa è successo intorno, in guerra
    // Per le prove: il risponditore di quel volo del calendario guasto, e il volo fuori dal corridoio al rientro (un guasto che lo fa tornare dritto)
    void prova_rientro_098(const std::string& nominativo) { forzati_098_.push_back(nominativo); }
    // --- 0.101 (regola fronte_101; app/volo_fronte.cpp; docs/09 E6 e D84; data/scenari/fronte_101.toml): l'operazione aerea di fronte ---
    // Vale col cielo di guerra (il teatro già in guerra aperta): la sortita che apre la guerra resta quella di prima
    bool fronte_101_acceso() const;
    struct DatiFronte101 {
        std::vector<std::string> disturbatori{"DISTURBO", "DISTURBO_2"};   // le missioni coi Mi-8PPA
        double potenza_w = 200.0, guadagno_db = 5.0, banda_mhz = 240.0;   // Azaliya: 150–250 W e passi di 240 MHz [M]; il guadagno STIMA
        double banda_min_ghz = 0.3, banda_max_ghz = 30.0;    // decimetriche e centimetriche [M]
        double rumore_db = 5.0;                              // F_n dei ricevitori: STIMA
        double stazione_m = 8000.0, portata_m = 400000.0;    // PROPOSTA DI GIOCO, STIMA
        std::vector<std::string> radar_bersaglio;            // i radar NATO di scoperta che danno le finestre
        std::vector<std::string> ondate{"ONDATA_1", "ONDATA_2", "SCORTA_PATTO", "DISTURBO", "DISTURBO_2"};   // chi del Patto le difese NATO possono ingaggiare
        double oltre_confine_m = 10000.0;                    // STIMA
        double letale_per_raggio = 0.4;                      // come patto_fulda.toml: STIMA
        static DatiFronte101 carica(const std::string& file);   // lancia std::runtime_error; senza file, i valori qui sopra
    };
    const DatiFronte101& dati_fronte() const { return dati_fronte_; }
    void dati_fronte(const DatiFronte101& d) { dati_fronte_ = d, dati_fronte_letti_ = true, finestre_101_.clear(); }   // per le prove
    // Per le prove: i Mi-8PPA volano ma tacciono (il disturbo spento), per misurare la scoperta del Prizrak nei due casi
    void prova_disturbo_101(bool acceso) { disturbo_spento_101_ = !acceso; }
    // Per le prove: un reparto NATO in più (un sistema di nato_fulda.toml) in quel punto, nei due motori, quando nasce quello delle ondate
    void prova_reparto_101(const std::string& sistema, double lat, double lon) { reparti_prova_101_.push_back({sistema, lat, lon}); }
    // Per le prove: quel volo delle ondate rientra fuori dal corridoio (o no), col risponditore muto (o no)
    void prova_rientro_101(const std::string& nominativo, bool fuori, bool muto) { forzati_101_.push_back({nominativo, fuori, muto}); }
    struct Rientro101 {
        bool fuori = false, muto = false;
    };
    Rientro101 rientro_101(const VoloCalendario& v, double t_s) const;   // un nostro delle ondate che rientra: fuori dal corridoio, risponditore muto
    int disturbatori_101() const { return static_cast<int>(disturbatori_ora_.size()); }   // quanti emettono adesso
    double disturbo_s_101() const { return disturbo_s_; }                // secondi d'emissione, sommati sui disturbatori
    int radar_disturbati_101() const { return radar_disturbati_; }       // i radar che nell'ultimo secondo avevano un disturbatore in vista
    // La scoperta del Prizrak sui radar di scoperta della NATO (difesa, E-3, reparti del nodo 82): i passaggi del fascio, quelli in cui c'era il
    // disturbo, e quelli che l'hanno visto. Per le prove e il debriefing
    struct Scoperta101 {
        int passaggi = 0, disturbati = 0, scoperti = 0;
        double primo_t = -1.0;   // il primo passaggio che l'ha visto
    };
    Scoperta101 scoperta_prizrak_101() const;
    int ondate_lanci_101() const { return ondate_lanci_; }
    int ondate_abbattute_101() const { return ondate_abbattute_; }
    int ondate_colpite_101() const { return ondate_colpite_; }
    int scorte_nato_101() const { return scorte_nato_toccate_; }         // quante volte le scorte NATO sono passate da un motore all'altro
    int ondata_ingaggiata_101() const { return nato_ondata_id_; }        // l'aereo del Patto che le difese NATO guardano adesso; 0 nessuno
    const ArmiNato* nato_ondata() const { return nato_ondata_.get(); }   // il motore delle difese NATO contro le ondate, se è nato
    std::vector<std::string> righe_fronte() const;                       // per il debriefing
    void prova_colpo_vicino(double x, double y, double z) { colpo_strutture(x, y, z, "scoppio"); }
    void disegna_colonne(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t nemico, std::uint8_t nostri, int alone) const;
    // le annotazioni del pilota sulla carta, a matita: si fanno nel briefing e restano in volo, su F3, CART e PIAN. Non contano per il volo
    const std::vector<Annotazione>& annotazioni() const { return annotazioni_; }
    void annota(Annotazione::Genere g, double x, double y, double tolleranza_m);   // vicino a una che c'è la toglie
    void annulla_tratto() { tratto_da_.reset(); }
    bool tratto_aperto() const { return tratto_da_.has_value(); }
    void imposta_altri_siti(bool si) { if (si != altri_siti_) { altri_siti_ = si; crea_difesa(); } }
    bool torretta_fuori() const { return torretta_fuori_ && torretta_moto_ <= 0.0; }
    // Punto di partenza (e di ripartenza con R): latitudine, longitudine, metri sul terreno, prua
    void imposta_partenza(double lat, double lon, double sul_terreno, double prua);
    void imposta_partenza_a_terra(double lat, double lon, double prua, double carburante_kg);   // fermo sulla pista, al minimo, freno tirato
    bool a_terra() const { return aereo_.a_terra(); }
    bool freno_stazionamento() const { return freno_stazionamento_; }
    bool torre_verde() const { return torre_verde_; }
    bool visiera_giu() const { return visiera_giu_; }
    double visiera_posizione() const { return visiera_pos_; }
    double abbaglio() const { return abbaglio_; }
    const Fisiologia& corpo() const { return corpo_; }
    double quota_cabina() const { return cabina_z_; }
    double adattamento() const { return adatt_; }
    double testa_destra() const { return testa_destra_; }
    double visiera_appannata() const { return nebbia_visiera_; }
    void cambia_visiera();
    // Nodo 60: la guida, il paracadute, i freni, come ci si ferma
    enum class Fermo { no, sosna, pista_amica, pista_nemica, fuori };
    // Nodo 61: la pancia, lo scarico, l'eiezione
    bool in_pericolo() const;                                  // agganciato o grave: la stessa spia PERICOLO
    // 1.14.0: qualcosa che il pilota ha davanti adesso: un contatto sulla Beryoza che funziona, la spia PERICOLO, ПУСК, un avviso sull'HUD. Un radar che
    // ci segue senza che lei lo senta qui non c'è: dalla cabina non si sa
    bool allarme_in_cabina() const;
    bool beryoza_funziona() const;                             // 0.104.1 (regola d93_01041): accesa e sana; a regola spenta sempre
    std::string sigla_spo15(const Contatto& c) const;          // 0.104.1: la sigla del tipo sul pannello dell'SPO-15
    int acqua_classe() const { return acqua_classe_; }         // −1 non è toccata; 0 buono, 1 duro; il resto è uno schianto (dossier 24 §P2)
    bool galleggia() const { return galleggia_s_ > 0.0; }
    bool affondato() const { return affondato_; }
    EsitoRicerca esito_ricerca() const;                        // chi arriva dopo la caduta: vuoto se è ancora tutto a posto
    int pancia_classe() const { return pancia_classe_; }       // −1 non è toccata; 0 buono … 3 catastrofico (dossier 24 §P1)
    bool fuoco_a_bordo() const { return fuoco_pancia_; }
    bool pilota_ferito() const { return pilota_ferito_; }
    bool scarico_aperto() const { return scarico_; }
    const Eiezione& eiezione() const { return eiezione_; }
    Fermo fermo() const;
    double contatto_ms() const { return contatto_ms_; }   // l'ultimo contatto col suolo
    double contatto_m() const { return contatto_m_; }     // quanto dopo la soglia
    const GuidaAtterraggio& guida() const { return guida_; }
    PistaGuida pista_sosna() const;                       // la nostra pista: per gli esercizi (nodo 71)
    void guida_su(const std::string& nome);               // per le prove e per il rientro
    double paracadute_aperto() const { return parac_f_; }
    bool paracadute_perso() const { return parac_stato_ == 3; }
    double freno_c(int i) const { return freno_t_[static_cast<std::size_t>(i)]; }
    bool gomma_a_terra(int i) const { return gomma_giu_[static_cast<std::size_t>(i)]; }
    void rientro_atteso(bool si) { rientro_atteso_ = si; }
    void configura_giu_prova() { conf_.tutto_giu(), carrello_giu_ = true; }
    // per le prove: già in finale, a quella quota assoluta e velocità
    void imposta_partenza_quota(double lat, double lon, double z, double prua, double kmh, double carburante) {
        double x = 0.0, y = 0.0;
        terreno_.metri(lat, lon, x, y);
        partenza_[0] = lat, partenza_[1] = lon, partenza_[2] = z - terreno_.quota(x, y), partenza_[3] = prua;
        parte_a_terra_ = false;
        riparti();
        aereo_.inizia(x, y, z, prua, kmh / 3.6, carburante);
        sistemi_.azzera(aereo_);
        volo_.manetta = aereo_.manetta_equilibrio();
        posa_ = {aereo_.stato().x, aereo_.stato().y, aereo_.stato().z, aereo_.prua(), aereo_.beccheggio(), aereo_.rollio()};
        posa_prec_ = posa_;
    }
    void scalda_freno_prova(int i, double c) { freno_t_[static_cast<std::size_t>(i)] = c; }
    // La torretta stabilizzata su un punto del mondo (asservimento a un bersaglio noto)
    void punta_torretta_su(double x, double y, double z) {
        punto_ = std::array<double, 3>{x, y, z};
        insegue_ = Insegue::punto;
        oggetto_.reset();
        banco_fermo_ = true;
        comandava_ = stabilizzata_ = guarda_avanti_ = false;
        asservito_.reset();
        consenso_.valido = false;
    }
    // Dove la linea di mira vera della torretta incontra il terreno (per le prove)
    std::optional<std::array<double, 3>> punto_guardato() const;

    // --- armi (nodo 5) ---
    static constexpr double BAIE_S = 2.5, LASER_MAX_S = 40.0, LASER_RAFFREDDA_S = 60.0;
    static constexpr double BAIA_M = 1.5, EIETTORE_M_S = 6.0;   // la bomba lascia la baia così, verso il ventre, più la velocità dell'aereo (fino alla 0.72)
    // Dalla 0.73 (regola balistica_073) l'eiettore di bombe dà 4 m/s a una KAB-500L: 3,5–4,5 a 500–700 kg nel dossier 29 §13.4, STIMA [B] sui BRU-46/47.
    // Il 6,0 qui sopra resta solo per i nastri di prima della 0.73 (correzione 0.98.1: la riga 15 del dossier 29 §1, che cita EIETTORE_M_S, è già
    // risolta così). Lo stesso valore va a ogni ordigno che esce dalla baia (bombe di ogni massa, missili dall'AKU-58): anche alla classe da
    // 1500 kg, per cui il 29 §13.4 dà 2,5–3,5 m/s. Non cambiato qui (correzione di solo testo)
    static constexpr double EIETTORE_073_M_S = 4.0;
    // 0.101.1 (regola eiettore_01011; docs/09 A14): l'eiettore per classe di peso, dossier 29 §13.4 (STIMA [B] sui BRU-46/47 [M]): 3,5–4,5 m/s a
    // 500–700 kg (resta 4,0) e 2,5–3,5 m/s a 1500 kg (3,0, il mezzo). Il 29 non dà nulla fra 700 e 1500 kg e nel carico non c'è niente lì (la
    // più pesante delle leggere 534 kg, la più leggera delle pesanti 1550): la soglia è 1000 kg, STIMA (il BRU-46/47 dà ancora «oltre 3,4 m/s» a
    // 907 kg). I missili dall'AKU-58 (Kh-29, Kh-58) restano a 4,0: la velocità dell'AKU-58 del 1980 non si è trovata (29 §15), e l'AKU-58AE dà
    // «fino a 5 m/s» [B], un tetto che il 4,0 rispetta. L'R-27R dall'AKU-470 non passa di qui (data/sensori/aria_aria.toml, [eiettore]).
    // A regola spenta, 4,0 per tutti come dalla 0.73
    static constexpr double EIETTORE_PESANTE_M_S = 3.0, SOGLIA_PESANTE_KG = 1000.0;
    double eiettore_m_s(const DatiArma& d) const {
        if (!regole_.balistica_073) return EIETTORE_M_S;
        if (regole_.eiettore_01011 && d.tipo != TipoArma::missile && d.massa >= SOGLIA_PESANTE_KG) return EIETTORE_PESANTE_M_S;
        return EIETTORE_073_M_S;
    }
    const Ambiente& ambiente_armi() const { return ambiente_; }   // l'aria e il vento delle armi, dal meteo (0.73)
    bool baie_aperte() const { return baie_aperte_ && baie_moto_ <= 0.0; }   // del tutto
    bool baie_in_moto() const { return baie_moto_ > 0.0; }
    bool laser_acceso() const { return laser_; }
    bool laser_in_raffreddamento() const { return raffredda_; }
    double calore_laser() const { return calore_s_; }   // secondi di designazione accumulati (0–40)
    const std::optional<std::array<double, 3>>& macchia() const { return macchia_; }
    bool mascherata() const;                            // le baie aperte coprono la linea di mira
    int kab_rimaste() const { return kab_rimaste_; }
    const std::vector<Ordigno>& bombe() const { return bombe_; }
    const std::optional<std::array<double, 3>>& impatto_previsto() const { return impatto_; }   // indice di sgancio
    double caduta_prevista() const { return caduta_s_; }
    // il bersaglio designato (dove la torretta è stabilizzata) e lo scarto dell'impatto previsto lungo la rotta
    std::optional<double> scarto_sgancio() const;
    std::optional<double> scarto_laterale() const;   // di traverso alla rotta: positivo, la bomba cadrebbe a destra del bersaglio
    // Quello che l'HUD dice dell'attacco (nodo 12, volo_hud.cpp): si calcola al bisogno, non è stato della simulazione
    struct SituazioneAttacco {
        enum class Sgancio : std::uint8_t { niente, attendi, pronto, vira_sinistra, vira_destra, oltre, quota_bassa, quota_alta, disinserito, torretta };
        bool attacco = false, obiettivo = false;   // il modo ATT (torretta fuori e sana); un punto designato
        double distanza_m = 0.0, rilevamento_deg = 0.0;
        double sorvolo_s = -1.0;                   // al punto, alla velocità di adesso; negativo se non ci si avvicina
        double scarto_m = 0.0, laterale_m = 0.0;
        double tra_s = -1.0;                       // allo sgancio, in volo diritto
        Sgancio sgancio = Sgancio::niente;
    };
    SituazioneAttacco situazione_attacco() const;
    // Il consenso allo sgancio è una simulazione dello sgancio di adesso, col modello della bomba (volo_hud.cpp): entro CONSENSO_M dal punto, col laser
    // acceso subito e a T−12, lasciata la cloche. Margine sul cono del cercatore: una macchia al limite del cono non si promette
    static constexpr double CONSENSO_MARGINE_M = 200.0;
    static constexpr double CONSENSO_M = 5.0, CONSENSO_CONO_DEG = 2.0, CONSENSO_V_MIN_M_S = 120.0;   // più piano l'aereo cade, e il volo previsto non vale
    bool abbattuto() const { return abbattuto_; }
    int danni() const { return danni_; }
    const std::string& ekran() const { return ekran_; }
    const Effetti& effetti() const { return effetti_; }
    struct VoceRegistro {
        double t = 0.0;   // secondi dalla partenza
        std::string testo;
    };
    const std::vector<VoceRegistro>& registro() const { return registro_; }   // esiti (sgancio, impatti, missili)
    const std::vector<std::array<double, 3>>& impatti() const { return impatti_; }   // dove sono esplose le bombe
    // 1.9.0 (nodo 117): di ogni impatto, allo stesso posto della lista, l'arma e se ha messo fuori uso o danneggiato qualcosa di militare. Un diario per
    // il libretto: non entra nell'impronta. Un missile aria-aria c'è solo se è scoppiato a terra
    struct ImpattoArma {
        std::string arma;
        double t = 0.0;
        bool a_segno = false;
    };
    const std::vector<ImpattoArma>& impatti_armi() const { return impatti_armi_; }
    // e le armi lasciate armate dalla partenza, una voce l'una nell'ordine, coi nomi di impatti_armi(): il conto di armi_lasciate(), per tipo
    const std::vector<std::string>& armi_sganciate() const { return armi_sganciate_; }
    double tempo() const { return static_cast<double>(passi_) / 60.0; }   // dalla partenza (o da R)

    // --- aggancio e puntamento (nodo 76, regola aggancio_076; app/aggancio.*, volo_puntamento.cpp) ---
    // I modi dell'HUD: NAV e ATT fino alla 0.75; dalla 0.76 decide l'arma scelta col selettore ВОЗД.–ЗЕМЛЯ, il primo scatto e la griglia (08 §5.1)
    enum class ModoHud : std::uint8_t { nav, att, att_zem, att_voz, vpu, setka, prg };   // ПРГ dalla 0.77: l'antiradar scelta
    ModoHud modo_hud() const;
    LetturaTorretta lettura_torretta() const;
    Traccia traccia_torretta_ora() const { return traccia_torretta(lettura_torretta()); }
    // il bersaglio designato, uno solo (08 §3.5). Fino alla 0.80 quello di terra: la torretta agganciata, asservita, o la voce scelta dall'HUD.
    // Dalla 0.81 (D36, regola aria_aria_081) di terra o d'aria, secondo l'arma che si punta; `designato_terra()` è quello di prima
    Designato designato() const;
    const CursoreHud& cursore_hud() const { return cursore_; }
    bool cursore_attivo() const;                  // il brandeggio va al cursore dell'HUD: vista frontale in ATT-ZEM
    bool brandeggio_al_cursore() const { return al_cursore_; }   // in quest'ultimo passo: va sul nastro (bit 55)
    std::vector<VoceHud> voci_hud() const;        // i rombi che l'HUD mostra, con gli angoli dall'asse
    int voce_cursore() const { return voce_cursore_; }
    // la stazione scelta (selettore STAZ. del pannello e ARMA della pagina): 0 B1, 1 B2, 2 L, 3 CAN; e l'arma che ne viene, con la sua baia
    int stazione() const { return pannello("staz", 0); }
    struct ArmaScelta {
        int baia = -1;
        const Armeria::Voce* v = nullptr;
        bool cannone = false;
    };
    ArmaScelta arma_scelta() const;
    int in_stazione(const ArmaScelta& a) const;   // quante ne restano di quell'arma nella sua stazione (le laterali insieme)
    bool kab_scelta() const;                      // la KAB-500L di sempre: indice, consenso e guida della 0.75
    const DatiArma* arma_indice() const;          // l'arma dell'indice di sgancio
    bool lancio_consentito() const { return pr_; }   // ПР
    double lungo_libera() const { return lungo_libera_; }   // la caduta prevista della bomba libera allo sgancio di adesso, lungo la rotta dal designato
    bool allontanati() const { return otv_; }        // ОТВ
    bool vpu() const { return vpu_; }
    bool vpu_pronto() const { return vpu_ && vpu_s_ >= VPU_S; }
    bool aria() const { return aria_; }           // ВОЗД.–ЗЕМЛЯ: vero in aria
    int modo_cannone() const { return modo_cannone_; }   // 0 ОТСЕЧКА, 1 АВТ, 2 УЧЕБ.
    bool griglia() const { return griglia_; }
    bool primo_scatto() const { return primo_scatto_; }
    int modo_sgancio() const { return modo_sgancio_; }   // 0 una, 1 due, 2 quattro, 3 tutte
    bool spoletta_ritardata() const { return ritardata_; }
    bool inerte() const { return inerte_; }       // НЕВЗРЫВ
    const VentoMisurato& vento_misurato() const { return vento_mis_; }
    const VoceBordo& voce_bordo() const { return voce_; }
    const Ambiente& ambiente_misurato() const { return ambiente_misurato_; }
    static constexpr double VPU_S = 10.0, SPORTELLO_AUTO_S = 2.0, INTERVALLO_SERIE_S = 0.1;   // PROPOSTA DI GIOCO (08 §5.4, §4.5)
    int pagina(int mfd) const { return pagina_[mfd == 0 ? 0 : 1]; }
    // per le prove: la pagina ARMA disegnata da sola, e quante righe di testo sono uscite dai 128 × 90 della pagina dall'ultimo azzeramento
    void disegna_pagina_arma_prova() { regole_.aggancio_076 ? pagina_arma_076() : pagina_arma(); }
    int righe_fuori_pagina() const { return fuori_pagina_; }
    void azzera_righe_fuori_pagina() { fuori_pagina_ = 0; }
    // per le prove (0.76.1): i rettangoli delle scritte fisse dell'HUD dell'ultimo disegno, la fascia della scala delle prue e i suoi numeri.
    // Solo disegno: le righe degli angoli scendono finché non urtano niente
    struct ScrittaHud {
        Rettangolo r;
        std::string testo;
        const Carattere* f = nullptr;   // per riscriverla pulita alla fine; nessuno per i riquadri dei nastri
        int x = 0, y = 0;
        std::uint8_t colore = 0;
        Allinea al = Allinea::sinistra;
        char zona = 0;                  // 0.80.1: la zona dell'HUD che la tiene (ZonaHud), 0 per i riquadri e le scritte delle scale
    };
    // 0.80.1, il disegno d'insieme dell'HUD: le zone fisse, uguali in ogni modo (volo_hud.cpp, `zone_hud`). Solo disegno.
    //   modo    in alto a sinistra: il modo, l'arma della stazione, e sotto il consenso (ПР, ОТВ, SGANCIO)
    //   rotta   in alto a destra: il punto di rotta e il bersaglio scelto
    //   dati_s  sopra il nastro della velocità: manetta, Mach, g          dati_d  sopra il nastro della quota: carburante, variometro, radioaltimetro
    //   tiro    in basso a sinistra, tre righe: mira, sgancio, guida d'atterraggio
    //   avvisi  in basso a sinistra, sotto il tiro: cinque righe di sedici lettere
    //   stato   in basso a destra: le righe di stato dei sensori e dell'arma (prima il radar che emette)
    //   voce    l'ultima riga a destra: la frase della voce di bordo
    //   centro  fra i nastri e, sotto, il canale fra le due colonne: la simbologia. Nessuna scritta
    struct ZoneHud {
        Rettangolo modo, rotta, dati_s, dati_d, tiro, avvisi, stato, voce, centro, canale;
    };
    static ZoneHud zone_hud(const Rettangolo& vetro);
    int righe_hud_scartate() const { return hud_scartate_; }
    // la pagina RCS (0.80.1, D44): dove finiscono le colonne KM e M², e come si scrive la firma perché non si tocchino mai
    static constexpr int RCS_COLONNA_KM = 82, RCS_COLONNA_M2 = 124;
    static std::string testo_firma(double sigma_m2);   // le righe di stato che nell'ultimo disegno non hanno trovato posto
    struct ScalaHud {                              // le scale fisse dell'HUD dell'ultimo disegno (0.78, D30): le scritte non ci stanno sopra
        Rettangolo r;
        std::string nome;
    };
    const std::vector<ScrittaHud>& scritte_hud() const { return scritte_hud_; }
    const std::vector<ScrittaHud>& numeri_prue_hud() const { return numeri_prue_; }
    const Rettangolo& fascia_prue_hud() const { return fascia_prue_; }
    // la riga d'avviso dell'HUD (0.77.1, solo disegno): 40 lettere per riga, e un avviso più lungo va a capo, fino a tre righe (testo.hpp, righe_avviso).
    // In ПРГ sta a sinistra della scala della distanza, che è a 61 punti dal bordo destro: 28 lettere per riga, fino a quattro righe
    // Dalla 0.78 (D30) l'avviso sta fra i due nastri di velocità e quota, che prima attraversava: 24 lettere per riga, fino a cinque righe; in ПРГ
    // fra il nastro della velocità e la scala della distanza, 20 lettere e sei righe
    // Dalla 0.80.1 (D33) l'avviso sta nella sua zona, in basso a sinistra, fuori dal centro e dalla fascia di ВС: 16 lettere per riga, fino a cinque
    // righe, uguale in ogni modo (le costanti del ПРГ restano, coi valori degli altri modi)
    static constexpr std::size_t AVVISO_LETTERE = 16, AVVISO_RIGHE = 5, AVVISO_LETTERE_PRG = 16, AVVISO_RIGHE_PRG = 5;
    static constexpr int NASTRO_VEL_X = 40, NASTRO_QUOTA_DA_DESTRA = 45;   // dove stanno le linee dei due nastri, dai bordi del vetro
    static constexpr int PRG_SCALA_DA_DESTRA = 61;
    // la marca della guida d'atterraggio («ESTERNO», «INTERNO»): dalla 0.80.1 è una riga della zona di stato, in chiaro (fino alla 0.80.0 stava
    // sotto le barre, al centro)
    int marca_guida() const { return marker_; }   // 0 niente, 1 esterno, 2 interno
    std::vector<std::string> righe_avviso_hud(const std::string& s) const;   // come le scrive l'HUD nel modo di adesso
    // per le prove: un avviso sulla riga dell'HUD senza passare dal registro; il vetro e il quadrato del cursore dell'ultimo disegno (vuoto se non c'è)
    bool avviso_in_vista() const { return avviso_s_ > 0.0; }   // 1.14.0: c'è una riga d'avviso sull'HUD
    void prova_avviso(const std::string& s) { avviso_ = s, avviso_s_ = 4.0, avviso_breve_.clear(); }
    // 0.84.3 (regola radio_0843): la riga della frase pronta sul canale di soccorso, come la scrive l'HUD («121,5: WILCO»); vuota se la leva
    // SOCCORSO non è su trasmissione o la radio è spenta. E le righe corte dell'avviso di adesso (vuote se l'avviso va a capo da sé)
    std::string frase_pronta_hud() const;
    const std::vector<std::string>& avviso_breve() const { return avviso_breve_; }
    int radio_leva_soccorso() const;   // 0 spento, 1 ascolto, 2 ascolto e trasmissione (a regola spenta 0 o 1)
    const Rettangolo& vetro_hud() const { return vetro_hud_; }
    const Rettangolo& quadrato_cursore_hud() const { return quadrato_cursore_; }
    // per le prove: la pagina dell'MFD destro su quella pagina, poi quel tasto (di serie quello di c.mfd_tasto)
    void premi_tasto_mfd_prova(int mfd, int pagina, ComandiBanco& c, int tasto = -1) {
        pagina_[mfd == 0 ? 0 : 1] = pagina;
        premi_tasto_mfd(mfd, tasto >= 0 ? tasto : c.mfd_tasto, c);
    }
    static constexpr double RITARDATA_S = 0.08;   // la spoletta «ritardata» delle bombe: 0,05–0,1 s, STIMA [B] (dossier 29 §6.3)

    // --- il cannone GSh-301 (nodo 79, regola cannone_079; app/cannone.*, volo_cannone.cpp; docs/08 §4, §5.1, §5.2, §6) ---
    // Il cannone spara: la raffica nei tre modi, i proietti del nodo 73 nel mondo con gli effetti del nodo 74, la mira fatta volando il proietto
    // del gioco, lo sportello con la sua resistenza e i suoi guasti, il rinculo, la vampata e il rumore per chi guarda e ascolta, le prove
    bool cannone_attivo() const { return regole_.cannone_079 && regole_.aggancio_076 && regole_.carico_075 && cannone_dati_ && baie_dati_; }
    const Cannone& cannone() const { return cannone_; }
    Cannone& cannone_prova() { return cannone_; }   // per le prove: calore, acqua, probabilità
    const Proietti& proietti() const { return proietti_; }
    int colpi_cannone() const { return cannone_attivo() ? cannone_.colpi() : baie_dati_ ? carico_montato_.colpi : 0; }
    // Da dove viene la distanza della mira (08 §4.4), scelta da sé: il laser dell'IRST, il laser della torretta, quota e beccheggio, la base del
    // bersaglio, nessuna (griglia). Il radar arriva col nodo 80: la riga è prevista e spenta
    enum class SorgenteDistanza : std::uint8_t { radar, laser_irst, laser_torretta, quota, base, fissa };
    static const char* lettera_sorgente(SorgenteDistanza s);   // Р, Л, Л, В, Б, С
    static const char* nome_sorgente_distanza(SorgenteDistanza s);
    struct MiraCannone {
        bool attiva = false;         // il cannone è l'arma che si sta puntando: ВПУ inserito e primo scatto, o la stazione CAN
        bool aria = false;           // ВОЗД.–ЗЕМЛЯ
        SorgenteDistanza sorgente = SorgenteDistanza::fissa;
        double distanza_m = 0.0;     // quella della sorgente
        bool croce = false;          // aria: la croce mobile (distanza misurata entro 1200 m); se no la дорожка
        bool marca = false;          // terra: la marca ha un punto
        std::array<double, 3> punto{};   // terra: dove cadrebbero adesso i proietti, secondo la sorgente
        double tempo_s = 0.0;
        bool pr = false, otv = false;
    };
    const MiraCannone& mira_cannone() const { return mira_; }
    // Il proietto del gioco fatto volare da adesso, nell'aria che il calcolatore conosce: dove sarebbe dopo aver percorso quella distanza, visto
    // dall'aereo che intanto continua il suo moto (angoli dall'asse, in gradi: azimut a destra, elevazione in su). Solo lettura
    struct PuntoMira {
        bool valido = false;
        double az = 0.0, el = 0.0, tempo_s = 0.0, distanza_m = 0.0;
        std::array<double, 3> mondo{};
    };
    PuntoMira previsione_cannone(double distanza_m, bool moto_proprio = true) const;
    // Il designato per il cannone: quello d'aria (IRST) con ВОЗД., quello di terra con ЗЕМЛЯ. I due restano accanto (docs/07 §6, nodo 79, punto 4)
    // 0.81 (D36): una cosa sola con `designato()`, del genere del selettore (volo_puntamento.cpp)
    Designato designato_cannone() const;
    Designato designato_unico(bool vuole_aria) const;   // il designato unico, visto da chi vuole quel genere: mai dell'altro
    enum class GuastoSportello : std::uint8_t { nessuno, bloccato_chiuso, bloccato_aperto, lento };
    GuastoSportello guasto_sportello() const { return guasto_sportello_; }
    void prova_guasto_sportello(GuastoSportello g, bool danneggiato = false) { guasto_sportello_ = g, sportello_danneggiato_ = danneggiato; }
    void prova_ghiaccio(double mm) { ghiaccio_mm_ = mm; }
    // per le prove: il ВПУ inserito e già pronto, il selettore ВОЗД.–ЗЕМЛЯ, il modo del cannone, lo sportello
    void prova_vpu() { vpu_ = true, vpu_s_ = VPU_S; }
    void prova_aria(bool aria) { aria_ = aria; }
    void prova_modo_cannone(int m) { modo_cannone_ = m; }
    void prova_sportello(int modo) { sportello_modo_ = modo; }
    void prova_notte(bool si, double lux) { notte_ = si, lux_ = lux; }
    void disegna_pagina_cannone_prova() { pagina_arma_cannone(); }
    void scegli_pagina_prova(int mfd, int pagina) { pagina_[mfd == 0 ? 0 : 1] = pagina; }
    // per le prove: il corpo del mondo più grande entro quel raggio (x, y, la base); niente se non ce ne sono
    std::optional<std::array<double, 3>> prova_corpo_del_mondo(double x, double y, double raggio);
    // Che cosa ha fatto il cannone in questo volo: per il debriefing e per le prove
    struct RapportoCannone {
        int colpi = 0, raffiche = 0;
        int a_terra = 0, in_acqua = 0, su_corpi = 0, su_mezzi = 0, su_siti = 0, su_aerei = 0, inesplosi = 0, persi = 0;
        int a_ovest = 0;                  // i proietti caduti a ovest del confine
        int mezzi_fuori_uso = 0, aerei_abbattuti = 0, mezzi_immobilizzati = 0;
        int raffiche_viste = 0, raffiche_sentite = 0;
        std::vector<std::string> visto, sentito;   // chi, una volta sola
        double sportello_aperto_s = 0.0;
        double rinculo_n_s = 0.0;         // l'impulso totale
    };
    const RapportoCannone& rapporto_cannone() const { return rapporto_; }
    struct ColpoArrivato {
        int numero = 0;
        TipoColpo tipo = TipoColpo::ofz;
        double x = 0, y = 0, z = 0;
        char su = 't';   // t terra, a acqua, c corpo del mondo, m mezzo, s sito, v velivolo, p perso in aria
        bool esploso = false;
    };
    const std::vector<ColpoArrivato>& colpi_arrivati() const { return colpi_arrivati_; }   // gli ultimi 600
    int colpi_su_aereo(int id) const;   // quanti proietti ha preso quell'aereo (l'id della sorgente)
    const std::vector<std::array<float, 3>>& proietti_a_terra() const { return proietti_a_terra_; }   // x, y, quanti: per lo stato del teatro
    std::array<double, 3> volata() const;   // dov'è la bocca del cannone, nel mondo
    std::uint64_t impronta_cannone() const;

    // --- sensori passivi aria-aria (nodo 78, regola sensori_078; app/irst.*, volo_sensori.cpp) ---
    // L'IRST sul modello dell'OLS-27, i modi di combattimento vicino ВС, ОПТ, ШЛЕМ, Фи0, l'anello del casco, la lista aria con le tracce ricevute
    // da terra, l'interrogazione IFF Parol'. Designano e misurano: nessun lancio (i missili aria-aria sono del nodo 81)
    bool irst_acceso() const;                      // la leva IRST della console destra, col bus
    const Irst& irst() const { return irst_; }
    const DatiIrst& dati_irst() const { return dati_irst_; }
    const FirmeIR& firme_ir() const { return firme_ir_; }
    const DatiIff& dati_iff() const { return dati_iff_; }
    ModoVicino modo_vicino() const { return modo_vicino_; }
    const AnelloCasco& anello_casco() const { return anello_; }
    bool casco_attivo() const;                     // il brandeggio va all'anello del casco: ШЛЕМ in una vista di cabina
    bool brandeggio_al_casco() const { return al_casco_; }
    int finestra_irst() const { return irst_finestra_; }
    std::array<double, 2> centro_irst() const { return {irst_centro_az_, irst_centro_el_}; }
    // Una voce della lista aria (08 §3.6): una traccia dell'IRST o una ricevuta da terra. Il tipo è ignoto finché non si identifica
    struct VoceAria {
        int numero = 0;                  // dell'IRST; da 5001 quelle del radar (0.80); da 10000 in su quelle di terra
        bool irst = false, terra = false;
        bool radar = false;              // 0.80: una traccia o un'eco del radar di bordo
        double chiusura_m_s = 0.0, qualita = 0.0;   // del radar: la velocità d'avvicinamento, la qualità della traccia
        StatoTraccia stato = StatoTraccia::insegue;
        double az = 0, el = 0;           // dall'asse dell'aereo, adesso (gradi)
        bool davanti = true;
        double distanza_m = -1.0;
        Distanza distanza = Distanza::assente;   // misurata dal laser, stimata dalla traccia di terra, assente
        char identita = '?';             // '?' ignoto, 'N' ha risposto al Parol', 'P' ha un piano noto a terra
        bool interrogato = false;        // interrogato senza risposta: resta ignoto
        std::string classe;              // «caccia», «grandi», «elicotteri», «altri»; vuota finché non si è riconosciuta
    };
    enum FiltroAria { ARIA_TUTTI, ARIA_CACCIA, ARIA_GRANDI, ARIA_ELICOTTERI, ARIA_SCONOSCIUTI, ARIA_FILTRI };
    std::vector<VoceAria> lista_aria(int filtro) const;
    std::vector<VoceAria> lista_aria() const { return lista_aria(filtro_aria_); }
    int filtro_aria() const { return filtro_aria_; }
    int aria_scelta() const { return aria_scelta_; }
    std::optional<Traccia> traccia_aria() const;   // la traccia agganciata dall'IRST nella catena d'aggancio (08 §3.2)
    Designato designato_aria() const;              // il bersaglio d'aria designato: l'agganciato dell'IRST
    int interrogazioni_iff() const { return iff_interrogazioni_; }
    int risposte_iff() const { return iff_risposte_; }
    bool iff_emette() const { return passi_ < iff_fino_; }   // l'interrogazione in corso: emette
    // per le prove: un aereo nel cielo senza calendario, che va dritto con la sua velocità; col tipo e la base per il Parol'
    void aggiungi_aereo_prova(const SorgenteIR& s, const std::string& tipo = "F15", const std::string& base = "", double sigma_m2 = 5.0);
    void togli_aerei_prova() { aerei_prova_.clear(); }
    std::vector<SorgenteIR> aerei_prova() const {   // dove sono adesso (0.81, per le prove)
        std::vector<SorgenteIR> r;
        for (const AereoProva& a : aerei_prova_) r.push_back(a.s);
        return r;
    }
    std::vector<SorgenteIR> sorgenti_ir() const { return sorgenti_ir_; }
    void disegna_pagina_aria_prova() { pagina_aria(); }
    const std::vector<ScalaHud>& scale_hud() const { return scale_hud_; }
    const std::vector<ScrittaHud>& numeri_beccheggio_hud() const { return numeri_becc_; }

    // --- radar aria-aria (nodo 80, regola radar_080; app/radar_bordo.*, volo_radar_bordo.cpp) ---
    // Sul modello dell'N010, anacronismo dichiarato. Il comando PUL della console destra: spento, ГОТ (caldo e zitto: emette solo per un aggancio
    // chiesto da IRST, casco o ОПТ), ИЗЛ (cerca ed emette). Scopre a barre (ОБЗ, СНП), aggancia un bersaglio (РНП, АТК), dà la distanza al cannone
    // (Р). Nessun missile (nodo 81), nessun modo aria-superficie. Ogni emissione è ascoltata e va nel debriefing
    enum class SaluteRadar : std::uint8_t { sano, a_tratti, fuori_uso };
    const RadarBordo& radar_bordo() const { return radar_bordo_; }
    const DatiRadarBordo& dati_radar_bordo() const { return dati_rb_; }
    bool radar_c_e() const { return regole_.radar_080 && radar_dati_ && sensori_dati_ && regole_.sensori_078; }
    int pul() const;                               // 0 spento, 1 ГОТ, 2 ИЗЛ
    bool radar_bordo_emette() const { return radar_c_e() && radar_bordo_.emette(); }
    bool radar_bordo_ridotto() const;              // la leva POT.RID: un terzo della potenza
    bool radar_atk() const;                        // АТК: agganciato, con l'armamento inserito e il cannone su ВОЗД.
    ModoRadar modo_radar() const { return rb_modo_; }
    int settore_radar() const { return rb_settore_; }
    int barre_radar() const { return rb_barre_; }
    SaluteRadar salute_radar() const { return rb_salute_; }
    double radar_emesso_s() const { return rb_emesso_s_; }
    std::uint64_t seme_sortita() const { return seme_sortita_; }   // per le prove (0.80.1): da lì vengono le estrazioni del guasto del radar
    double radar_aggancio_s() const { return rb_aggancio_s_; }
    // chi è stato agganciato dal radar, e per quanti secondi: lo «sa». Il gancio per gli RWR dei caccia NATO del nodo 82
    const std::map<int, double>& agganciati_dal_radar() const { return rb_agganciati_; }
    // gli aerei dei nostri il cui avvisatore ha sentito il radar, e per quanti secondi
    const std::map<int, double>& avvisatori_amici() const { return rb_beryoza_; }
    bool iff_pericolo() const;                     // la leva PERICOLO dell'IFF, con l'IFF acceso: risponde come aereo in emergenza
    double iff_pericolo_s() const { return pericolo_s_; }
    // ЗРП, la zona dei lanci consentiti (0.81): Dр макс, Dр2 макс, Dр мин in metri, misurate facendo volare il missile del gioco contro il
    // bersaglio designato. Niente se non c'è un missile aria-aria scelto, o se del bersaglio non si sa la distanza
    std::optional<std::array<double, 3>> zona_lancio() const;
    int menu_aria() const { return vozd_menu_; }
    void comando_passaggio_sensori();              // ПЕР: IRST → radar (per la distanza), radar → IRST (per tacere)
    void comando_pul();
    ComandoRadar comando_radar() const;
    std::vector<BersaglioAria> bersagli_radar() const { return rb_bersagli_; }
    // per le prove: il modo, il settore e le barre come dai tasti della pagina; la salute; le schegge
    void prova_radar(ModoRadar m, int settore, int barre) { rb_modo_ = m, rb_settore_ = settore, rb_barre_ = barre; }
    void prova_salute_radar(SaluteRadar s) { rb_salute_ = s; }
    void prova_schegge_radar(int quante) { radar_colpi(quante); }
    void prova_menu_aria(int m) { vozd_menu_ = m, irst_sposta_ = m == 1; }
    void prova_tasto_aria(int tasto) { tasto_aria(tasto); }
    void prova_centro_ricerca(double az, double el) { irst_centro_az_ = az, irst_centro_el_ = el; }
    void prova_cursore(double az, double el) { cursore_.az = az, cursore_.el = el; }
    void irst_prova_lascia() { irst_.lascia(); }

    // --- missili aria-aria (nodo 81, regola aria_aria_081; app/aria_aria.*, volo_aria_aria.cpp) ---
    // R-27R dalla baia principale con l'eiettore AKU-470; R-73 e R-60M dalle laterali sul trapezio a rotaia (FINZIONE dichiarata). Il cercatore
    // aggancia prima del lancio: l'infrarosso sulla rotaia, col trapezio fuori, dove gli dicono IRST, radar, casco o l'asse (Фи0); l'R-27R vuole il
    // radar in РНП, che illumina fino all'impatto. Il pulsante di lancio porta fuori il trapezio; premuto di nuovo col cercatore agganciato, lancia
    bool aria_aria_c_e() const { return regole_.aria_aria_081 && aa_dati_ && sensori_dati_ && regole_.sensori_078 && regole_.guidate_077 && regole_.aggancio_076 && regole_.carico_075 && baie_dati_; }
    const DatiAriaAria& dati_aria_aria() const { return dati_aa_; }
    FamigliaAA famiglia_aa_scelta() const;         // del missile della stazione scelta (con la regola), o nessuna
    struct CercatoreAA {
        enum class Stato : std::uint8_t { spento, cerca, aggancia, agganciato };
        Stato stato = Stato::spento;
        std::string arma;                 // l'id del missile di cui è il cercatore
        int baia = -1;
        int vero = 0;                     // l'id dell'aereo che tiene. Mai mostrato al pilota
        Sorgente da = Sorgente::hud;      // chi gli ha detto dove guardare: irst, radar, casco; hud vuol dire l'asse (Фи0)
        bool designato = false;           // qualcuno gli dice dove guardare
        double aggancia_s = 0.0;
        std::array<double, 3> dir{0, 1, 0};   // dove guarda, nel mondo
        std::array<double, 3> prima{};        // la linea di mira del passo prima, negli assi dell'aereo
        bool ha_prima = false;
        std::string motivo;               // perché non vede: TRAPEZIO DENTRO, NESSUNA DESIGNAZIONE, FUORI CAMPO, SOLE, NUBE, DEBOLE…
    };
    const CercatoreAA& cercatore_aa() const { return cerc_aa_; }
    const Trapezio& trapezio(int lato) const { return trapezi_[lato == 0 ? 0 : 1]; }   // 0 L1 (sinistra), 1 L2 (destra)
    bool trapezio_aperto() const { return !trapezi_[0].chiuso() || !trapezi_[1].chiuso(); }
    const ZonaLancio& zona_aa() const { return zona_aa_; }
    double distanza_designato_aria() const;        // la distanza misurata del designato d'aria; negativa se non si sa
    std::string limite_lancio_aria() const;        // perché adesso non si può lanciare il missile scelto; vuoto se si può
    int tono_cercatore() const;                    // in cuffia: 0 niente, 1 il cercatore cerca, 2 agganciato
    struct LancioAria {
        int numero = 0;
        std::string arma, baia;
        double t = 0.0, distanza_m = -1.0;         // al lancio; −1: non si sapeva
        int bersaglio = 0;
        std::string chi;                           // il nominativo, se era un volo del calendario
        char esito = 'v';                          // v in volo, a abbattuto, d danneggiato, m mancato (autodistrutto o perso), t a terra, i a terra inerte
        double scarto_m = -1.0;                    // la distanza minima dal bersaglio
        double x = 0, y = 0, z = 0;                // dov'è finito
        double v_max = 0.0, durata_s = 0.0;
    };
    struct RapportoAria {
        std::vector<LancioAria> lanci;
        int abbattuti = 0, danneggiati = 0, a_terra = 0, a_ovest = 0;
        double trapezio_aperto_s = 0.0, illuminazione_s = 0.0;
        std::vector<std::string> visto;            // chi ha visto la fiamma d'un lancio, di notte
    };
    const RapportoAria& rapporto_aria() const { return rapporto_aa_; }
    // chi è stato illuminato dal radar con un R-27R in volo, e per quanti secondi: lo «sa». Il gancio per gli RWR del nodo 82
    const std::map<int, double>& illuminati_dal_radar() const { return aa_illuminati_; }
    // rottami d'aereo e missili finiti a terra in questo volo (x, y): vanno nello stato del teatro
    const std::vector<std::array<float, 2>>& rottami_aerei() const { return rottami_aerei_; }
    const std::vector<std::array<float, 2>>& missili_a_terra() const { return missili_a_terra_; }
    Designato designato_terra() const;             // la torretta agganciata, asservita, o la voce scelta dall'HUD: quel che `designato()` era fino alla 0.80
    std::uint64_t impronta_aria() const;
    // --- contromisure (nodo 83, regola contromisure_083; app/contromisure.*, volo_contromisure.cpp) ---
    // Bengala e chaff nel mondo, il disturbatore, l'avvisatore di lancio, i programmi del pannello, le contromisure dei caccia NATO, chi le vede.
    // Con la regola spenta o senza data/sensori/contromisure.toml: le cartucce scalano e basta, come alla 0.82.1
    bool cm_attive() const { return regole_.contromisure_083 && cm_dati_; }
    const Contromisure& contromisure() const { return cm_; }
    Contromisure& contromisure_prova() { return cm_; }
    struct RapportoCM {                            // per il debriefing: che cosa si è usato, che cosa ha fatto e chi l'ha visto
        int bengala = 0, chaff = 0;                // cartucce lanciate dal Prizrak
        int sedotti = 0;                           // missili che hanno seguito un bengala nostro
        int agganci_rotti = 0;                     // dal disturbatore
        double disturbo_s = 0.0;                   // quanto ha emesso
        int avvisi = 0, avvisi_falsi = 0;          // dell'avvisatore di lancio
        int incendi = 0;                           // bengala arrivati a terra accesi che hanno acceso qualcosa
        int nato_bengala = 0, nato_chaff = 0, nostri_sedotti = 0;   // le contromisure dei caccia, e i nostri missili che ci sono cascati
        std::vector<std::string> visto;            // «il bengala, da …», «la nube di chaff, sul radar …», «il disturbo, da …»
    };
    const RapportoCM& rapporto_cm() const { return rapporto_cm_; }
    bool avviso_lancio() const { return cm_attive() && tempo() < mak_fino_s_; }   // la spia ПУСК accesa
    double avviso_settore() const { return mak_settore_; }                        // gradi dalla prua, positivo a destra
    int programma_cm() const;                      // 0–3: la posizione del selettore PROGR.
    int salve_in_coda() const { return cm_salve_; }
    std::uint64_t impronta_cm() const;
    void prova_avvisatore_guasto(bool si) { mak_guasto_ = si; }

    // --- armi e reazione NATO (nodo 82, regola nato_082; app/nato.*, volo_nato.cpp) ---
    // Lo schema pace / allerta / guerra del dossier 30 §8.2 (PROPOSTA DI GIOCO), i reparti nuovi coi loro sensi, le armi vere dei caccia, gli
    // esiti sul Prizrak. Niente se la regola è spenta o manca data/scenari/nato_fulda.toml. Si crea al primo passo, quando la missione ha detto
    // se è pace o guerra
    const ArmiNato* nato() const { return nato_.get(); }
    ArmiNato* nato_per_prova() { if (!nato_provato_) crea_nato(); return nato_.get(); }
    LivelloNato livello_nato() const;
    // 0.93 (regola zona_093; docs/10 §3.3, §3.10): il livello in quel punto. In guerra limitata con la zona delle operazioni del foglio, «guerra»
    // dentro e «allerta» fuori; altrimenti quello di livello_nato()
    LivelloNato livello_nato_qui(double x, double y) const;
    bool zona_attiva() const;   // la guerra limitata di questo volo ha la sua zona, e la regola è accesa
    const std::vector<std::array<double, 2>>& zona_operazioni() const { return zona_; }
    // gli ingressi e le uscite dalla zona in questo volo: tempo, e vero se è un ingresso
    const std::vector<std::pair<double, bool>>& passaggi_zona() const { return zona_passaggi_; }
    // chi ha sparato al Prizrak in questo volo, con che cosa, da dove e perché gli era permesso: i reparti del nodo 82, i caccia e l'I-HAWK
    std::vector<FuocoNato> fuoco_nato() const;
    // i fatti che il pilota non vede e che il debriefing racconta: chi lo teneva e non ha sparato, i radar spenti, l'eco del missile
    const std::vector<std::pair<double, std::string>>& fatti_nato() const { return nato_fatti_; }
    std::uint64_t impronta_nato() const;
    // --- difese e armi amiche (nodo 84, regola patto_084; app/patto.*, volo_patto.cpp) ---
    // La catena del Patto (Wünsdorf, la RDT che chiede, l'IFF che blocca il lancio, il piano della sortita) e i reparti con le armi vere. Niente
    // se la regola è spenta o manca data/scenari/patto_fulda.toml. Si crea al primo passo, come i reparti NATO
    const DifesaPatto* patto() const { return patto_.get(); }
    DifesaPatto* patto_per_prova() { if (!patto_provato_) crea_patto(); return patto_.get(); }
    const DifesaPatto* patto_contro_nato() const { return patto_nato_.get(); }
    Protezione protezione_patto() const;        // che cosa protegge il Prizrak in questo passo
    bool nel_piano_patto() const;
    // la zona della base del piano della sortita: il raggio che vale in questo volo (0.88.3, regola zona_base_0883) e se il Prizrak ci sta
    // adesso (entro il raggio dalla Sosna e sotto zona_base_quota_m sul campo). Senza la catena del Patto: 0 e falso
    double raggio_zona_base() const;
    bool nella_zona_base() const;
    std::string riga_patto() const;             // per il debriefing: che cosa non ha funzionato, se i nostri hanno sparato
    std::uint64_t impronta_patto() const;
    int patto_intruso() const { return patto_intruso_; }
    int patto_abbattuti() const { return patto_abbattuti_; }
    void prova_esercitazione(int si) { esercitazione_prova_ = si; }   // per le prove: 1 c'è, 0 non c'è, −1 dal giorno
    // --- i segnali d'intercettazione (0.84.1, regola segnali_0841; dossier 37; app/segnali.*, caccia_segnali.cpp, volo_segnali.cpp) ---
    bool segnali_attivi() const;                          // la regola è accesa e le difese del Patto ci sono
    std::vector<RigaVerbale> verbale_segnali() const;     // il verbale dell'intercettazione, in ordine di tempo (S10)
    std::string riga_segnali() const;                     // per il sommario del debriefing: quanti segnali, quanti non visti o non capiti, e perché
    struct Osservato {
        int id = 0, livello = 0;   // 1 una sagoma o delle luci, 2 il tipo, 3 le marche
        double t = 0.0, distanza_m = 0.0;
        std::string che_cosa;
    };
    const std::vector<Osservato>& osservati() const { return osservati_; }   // S9: che cosa il pilota ha identificato a vista
    // 0.84.2: una serie 1 fatta dal Prizrak a un altro aereo. esito: 0 non visto, 1 visto e non capito, 2 un civile che segue, 3 un civile che
    // non segue e chiama su 121,5, 4 un militare della NATO che riferisce, 5 un aereo del Patto che chiede a terra. genere: 0 civile, 1 NATO, 2 Patto
    struct Serie1Data {
        int id = 0, esito = 0, genere = 0;
        double t = 0.0, t_risposta = 0.0;
        bool notte = false, est = false, risposto = false;
        std::string chi, tipo;
    };
    const std::vector<Serie1Data>& serie1_date() const { return serie1_date_; }
    int segnale_dato() const { return segnale_dato_; }
    void prova_visibilita(double m) { visibilita_prova_m_ = m; }   // per le prove: la visibilità con cui guardano i caccia (negativa: quella vera)
    // per le prove: un clic su quel comando d'un pannello (il tasto 5 delle manette è «man_radio»), come lo farebbe il mouse
    void prova_comando(const std::string& id, ComandiBanco& c) {
        Cockpit::ComandoPannello p;
        p.id = id, p.valore = 1.0, p.tipo = Cockpit::TipoElemento::pulsante;
        usa_comando_pannello(p, c);
    }
    bool torre_ha_visto() const { return torre_vista_; }                     // S11: il passaggio sulla pista di casa dondolando le ali
    const GestiPilota& gesti() const { return gesti_; }                      // i gesti del pilota riconosciuti dai comandi
    void prova_luci_formazione(bool si) { luci_formazione_ = si; }           // per le prove
    const CalendarioAereo* calendario_cielo() const { return calendario_.get(); }   // per le prove: le basi, il confine
    ReazioneAerea* reazione_per_prova() { return reazione_.get(); }                // per le prove: i numeri dei segnali
    void prova_luci(int nav) { luci_nav_ = nav; }                     // per le prove: le luci di navigazione, 0 spente
    double ora_del_giorno_prova() const { return ora_del_giorno(); }  // 0.89, per le prove: l'ora del volo, in ore dalla mezzanotte (da 24 in poi, domani)
    static constexpr int IFF_CODICE_GIUSTO = 017;
    // per le prove: un aereo della NATO messo oltre il confine, che vola dritto. Nel gioco oggi nessun aereo NATO sconfina da sé (i caccia
    // tornano indietro al confine): questo serve a provare le difese del Patto contro la NATO dentro il volo vero, coi radar e il terreno veri
    void prova_intruso_nato(double lat, double lon, double z, double prua_deg, double v_ms);
    bool intruso_in_volo() const { return !intrusi_prova_.empty(); }
    // 0.102 (regola rete_102), per le prove: un aereo della NATO col risponditore guasto che vola dritto a ovest del confine. `piano`: il guasto è
    // annunciato e il piano è depositato (il centro lo correla per posizione); senza, per tutti è uno sconosciuto. Restituisce il suo id nel cielo
    int prova_aereo_muto(double lat, double lon, double z, double prua_deg, double v_ms, bool piano);
    bool muto_colpito(int id) const;
    // 0.102, per le prove: il collegamento di quella batteria col centro, tagliato o lasciato alla sua sorte (DifesaAerea::collegamento)
    void prova_collegamento(int batteria, bool si) { if (difesa_) difesa_->collegamento(batteria, si); }
    // 0.102, per le prove: ogni quanto cade in media il collegamento d'una batteria (al posto di `[rete] interruzione_media_s`)
    void prova_interruzioni(double media_s) { if (difesa_) difesa_->dati_rete().interruzione_media_s = media_s; }
    void prova_iff(bool acceso, int codice) { posizioni_["iff_modo"] = acceso ? 1 : 0, iff_codice_ = codice; }
    // D49: un caccia della reazione o un E-3 in orbita colpito da un'arma del Prizrak cade o rientra danneggiato. Per le prove
    bool prova_aereo_colpito(int id, bool abbattuto) { std::string chi; bool caduto = false; return nato_aereo_colpito(id, abbattuto, chi, caduto); }
    void prova_colpo_nato(double x, double y, double z, double W_kg) { nato_colpo(x, y, z, W_kg); }
    // per le prove: il guasto d'un trapezio; il lancio senza i controlli del cercatore e della zona (la guida dopo il lancio dove il gioco non arriva)
    void prova_guasto_trapezio(int lato, Trapezio::Guasto g) { trapezi_[lato == 0 ? 0 : 1].imposta_guasto(g); }
    void prova_lancio_aria(int bersaglio);
    void prova_modo_vicino(ModoVicino m) { modo_vicino_ = m; }
    void prova_vista(const std::string& v) { vista_ = v; }
    // 0.82.1, per le istantanee delle prove: la vista esterna guarda quel punto (un missile, un pezzo che spara, un caccia) da quella distanza,
    // da dietro e di lato rispetto al Prizrak, che resta sullo sfondo. Solo disegno: non tocca lo stato del volo. Distanza 0: spenta
    void prova_vista_soggetto(std::array<double, 3> p, double distanza_m) { soggetto_ = p, soggetto_m_ = distanza_m; }
    // la stessa, da un punto scelto dalla prova verso un altro (da dietro un pezzo che spara, lungo i traccianti). Solo disegno
    void prova_vista_da(std::array<double, 3> da, std::array<double, 3> verso) { camera_prova_ = da, soggetto_ = verso, soggetto_m_ = -1.0; }

    // --- guidate aria-superficie (nodo 77, regola guidate_077; app/guidate.*, app/localizzatore.*, volo_guidate.cpp) ---
    // Il cercatore dell'arma scelta prima del lancio: TV (AGG. ARMA passa il punto della torretta) o laser dei missili (vede la macchia). Uno per arma
    struct CercatoreArma {
        enum class Stato : std::uint8_t { spento, cerca, aggancia, agganciato };
        Stato stato = Stato::spento;
        std::string arma;                 // l'id dell'arma di cui è il cercatore
        int baia = -1;
        double x = 0, y = 0, z = 0;       // il punto che tiene
        int mezzo = -1;                   // il mezzo delle colonne, se il punto è su un mezzo in marcia
        double aggancia_s = 0.0;
        std::string motivo;               // perché non vede: BAIA CHIUSA, LUCE, CONTRASTO…
    };
    const CercatoreArma& cercatore() const { return cercatore_; }
    Famiglia famiglia_scelta() const;             // la famiglia dell'arma della stazione scelta (con la regola), o nessuna
    bool pagina_cercatore() const;                // la pagina TV mostra l'immagine del cercatore dell'arma, non quella della torretta
    void comando_agg_arma();                      // AGG. ARMA della pagina ARMA: passa il punto, o spegne il cercatore
    int codice_laser() const { return codice_laser_; }   // il codice del laser della torretta, K1–K5 (pagina LASER, C− e C+)
    int codice_baia(int baia) const;              // quello dell'arma laser di quella baia, scelto al carico (K2 di serie)
    std::string testa_baia(int baia) const;       // la banda della testa dell'antiradar di quella baia
    const Localizzatore& localizzatore() const { return localizzatore_; }
    int localizzatore_acceso() const;             // il selettore LOCALIZZ.: 0 spento, 1 la prima sottobanda, 2 la seconda, 3 tutte e due
    std::array<std::string, 2> sottobande_localizzatore(const CaricoMissione& c) const;   // quelle del carico, o le due di serie
    int emettitore_scelto() const { return emettitore_; }   // il radar agganciato in ПРГ (indice della difesa), −1 nessuno
    double massima_lancio() const;                // la massima di lancio dell'antiradar a questa quota; 0 senza antiradar
    const DatiLocalizzatore& dati_localizzatore() const { return dati_loc_; }
    struct GuidaOrdigno {                         // che cosa guida un'arma in volo, oltre al motore balistico (stato del passo)
        int id = 0;
        Famiglia f = Famiglia::nessuna;
        int codice = CODICE_DI_SERIE;
        double x = 0, y = 0, z = 0;               // TV: il punto agganciato; antiradar: l'ultima posizione del radar
        int mezzo = -1, radar = -1;
        std::string testa;
        bool persa = false, tuffo = false;
        double buio_s = 0.0, volato_buio_m = 0.0, segno = 1.0;
        // 0.81, i missili aria-aria: l'aereo che il cercatore tiene, la linea di mira del passo prima, se il radar lo illumina in questo passo
        int bersaglio = 0;
        std::array<double, 3> los{};
        bool ha_los = false, illuminato = false;
        StatoCercatoreCM cerca;                   // 0.83: dove guarda il cercatore infrarosso, fra il bersaglio e i bengala
        int mirato = 0;                           // 0.95 (porta 1): il bersaglio del lancio, se il cercatore ne ha preso un altro; 0 se no
    };
    const std::vector<GuidaOrdigno>& guide() const { return guide_; }
    bool lancio_guidata_consentito() const { return pr_guidata_; }
    // per le prove: il codice del laser e il cercatore come se il pilota li avesse scelti
    void prova_codice_laser(int k) { codice_laser_ = std::clamp(k, 1, 5); }
    void prova_emettitore(int radar) { emettitore_ = radar; }                                 // come il cursore sul rombo e AGGANCIO
    void prova_fumo(double x, double y, double z) { effetti_.esplosione(x, y, z, 18.0, true); }   // polvere e fumo d'uno scoppio a terra
    DifesaAerea* difesa_prova() { return difesa_.get(); }                                     // per accendere e spegnere i suoi radar
    // il lancio dell'arma scelta senza l'aggancio del cercatore, per provare la guida dopo il lancio dove il gioco non arriva (la Kh-29L: README del nodo 77)
    void prova_lancio_guidata() {
        if (const ArmaScelta a = arma_scelta(); a.v) lancio_chiesto_ = {true, a.baia, a.v->id};
    }

    // --- navigazione (nodo 6): i punti di rotta della missione, sull'HUD, sulla pagina CART e sulla carta ---
    using Punto = PuntoPiano;
    void imposta_rotta(std::vector<Punto> rotta, double raggio_m);
    void imposta_ora(double secondi_del_giorno) { ora_partenza_ = secondi_del_giorno; }   // orologio di bordo
    // Il Sole e la Luna di quel momento, e con loro la luce: restano così per tutto il volo. Giorno, crepuscolo o notte decidono palette e foschia
    void imposta_sole(int giorno_anno, double ore, double lat, double lon);
    double lux() const { return lux_; }
    int luci_a_terra() const { return static_cast<int>(luci_ora_.size()); }   // quelle dell'ultimo disegno
    bool di_notte() const { return notte_; }
    std::string testo_cielo() const;           // per il briefing: «LUNA PIENA 40», «LUNA IN ECLISSE», «SENZA LUNA», «SOLE 30»
    enum class Canale : std::uint8_t { tv, bl, ir };
    Canale canale() const { return canale_; }
    bool canale_bl() const { return canale_ == Canale::bl; }
    bool canale_ir() const { return canale_ == Canale::ir; }
    void cambia_canale() { canale_ = canale_ == Canale::tv ? Canale::bl : canale_ == Canale::bl ? Canale::ir : Canale::tv; }
    double fattore_canale() const { return fattore_canale_a(lux_); }   // quanto del contrasto lascia la luce di adesso al canale scelto
    double fattore_canale_a(double lux) const;
    double lux_a(double x, double y, double z) const;   // la luce in un punto: il cielo più i bengala
    double livello_per_lux(double lux) const;   // la taratura: di che livello di colormap è questa luce sullo schermo (Ward 1994)
    double livello_terreno() const { return il_.ambiente + il_.diffusa * std::max(il_.sole.z, 0.0); }
    const Illuminazione& illuminazione() const { return il_; }
    double sole_gradi() const { return sole_el_; }
    double ora_cielo() const { return cielo_ora_; }
    const ModelloTermico& modello_termico() const { return termico_; }
    // il meteo (nodo 36): vuoto, il generatore; un nome, quel regime fisso. Prima di imposta_sole
    // `vento_076`: dalla 0.76 il vento medio di quel regime c'è anche se il regime lo ferma («Porta aperta»: il consenso lo conosce, misurato)
    void usa_meteo(const std::string& regime, bool vento_076 = false) { regime_fisso_ = regime, vento_076_ = vento_076; }
    const StatoMeteo& meteo() const { return meteo_ora_; }
    const Meteo& meteo_dati() const { return meteo_dati_; }
    bool radar_meteo_emette() const;
    bool radar_meteo_ridotto() const;   // il modo RID, o la leva POT.RID (0.72.4): 3 kW invece di 9
    int rm_scala_km() const;
    int rm_eco(int az, int tacca) const { return rm_eco_[static_cast<std::size_t>(az + RM_RAGGI / 2)][static_cast<std::size_t>(tacca)]; }
    int rm_tacche() const { return RM_TACCHE; }
    void rm_comando(int tasto) { tasto_radar_meteo(tasto); }   // per le prove
    double ghiaccio_mm() const { return ghiaccio_mm_; }
    double appannato() const { return appannato_; }
    void imposta_pelle(double gradi) { pelle_c_ = gradi; }   // per le prove: la pelle fredda, come scendendo da quote alte
    int luci_nav() const { return luci_nav_; }
    int uv() const { return uv_; }
    bool luci_formazione() const { return luci_formazione_; }
    void comando_manopola(const std::string& id) {   // come il clic: per le prove
        if (id == "navig") luci_nav_ = (luci_nav_ + 1) % 3;
        if (id == "formaz") luci_formazione_ = !luci_formazione_;
        if (id == "uv") uv_ = (uv_ + 1) % 4;
    }
    bool lascia_scia() const { return in_scia_; }
    double scia_s() const { return scia_s_; }
    bool foschia_laser() const { return foschia_laser_; }
    std::array<double, 2> vento_ora() const { return aereo_.vento(); }
    void imposta_meteo(const StatoMeteo& m);   // per le prove: quel tempo, da qui in poi
    std::string testo_meteo() const;           // per il briefing: la previsione, non il vero
    double visibilita_m() const { return meteo_ora_.visibilita_m; }
    bool nube_fra(double ax, double ay, double az, double bx, double by, double bz) const;
    bool nube_sulla_mira() const { return nube_mira_; }
    // la portata a cui il canale di adesso riconosce un oggetto di questa misura (concept 02 §6)
    double portata_riconosce(double dimensione_m, double x, double y, double z) const;
    double righe_canale() const;
    double contrasto_termico(double x, double y, double dist, int mezzo) const;
    // il termico (concept 02 §2.1): si accende e si aspetta; la bombola non torna
    void cambia_termico() { ir_acceso_ = !ir_acceso_; }
    void termico_pronto_per_prova() { ir_acceso_ = true, ir_freddo_s_ = pl_.ir_raffreddamento; }   // 1.1.0, solo per le prove del ФКП: già freddo
    bool ir_acceso() const { return ir_acceso_; }
    bool ir_pronto() const { return ir_freddo_s_ >= pl_.ir_raffreddamento && !ir_guasto_; }
    bool ir_guasto() const { return ir_guasto_; }
    double ir_bombola_s() const { return ir_bombola_s_; }
    double ir_uso_s() const { return ir_uso_s_; }
    std::string avviso_termico() const;
    // la lampada rossa della cabina (manuale §2.7): si legge la carta, e fuori si vede meno
    bool luce_cabina() const { return luce_rossa_ > 0; }
    int luce_rossa() const { return luce_rossa_; }
    bool ir_nero_caldo() const { return ir_nero_caldo_; }
    struct Bruciatura {   // sul tubo del BL, in frazioni dell'immagine
        double u = 0.0, v = 0.0, fine_s = 0.0;
    };
    const std::vector<Bruciatura>& bruciature() const { return bruciature_; }
    void cambia_luce_cabina();
    // Lo sportello del cannone: CHIUSO, AUTO, APERTO. In AUTO si aprirà al tiro, che ancora non c'è: per ora resta chiuso
    int sportello_modo() const { return sportello_modo_; }
    const FirmaRadar& firma_prova() const { return firma_; }   // per le prove
    double sportello_aperto() const { return sportello_; }   // 0 chiuso, 1 aperto; in mezzo si muove
    // --- nodo 90 (regola rifornimento_090): la sonda del rifornimento in volo e il suo faro ---
    const Sonda& sonda() const { return sonda_; }
    bool faro_sonda() const { return faro_sonda_; }
    void prova_sonda_bloccata() { sonda_.azzera(true); }   // per le prove: l'usura, imposta
    double prova_rifornisci(double kg) { return sistemi_.rifornisci(aereo_, kg); }   // per le prove: un travaso imposto (l'aggancio è della 0.90.1)
    // Il rifornimento dichiarato dal foglio (regola rifornimento_090): l'ora dell'incontro in secondi dalla mezzanotte del giorno del volo,
    // quota e velocità indicata (0: quelle dei dati). Spento: nessuna cisterna, nessuna zona riservata
    // kg (0.90.1): quanto cede la cisterna in tutto; 0 è «a secco» (es16)
    void imposta_rifornimento(bool si, double ora_s = 0.0, double quota_m = 0.0, double kmh = 0.0, double kg = 0.0) { rif_si_ = si, rif_ora_s_ = ora_s, rif_quota_m_ = quota_m, rif_kmh_ = kmh, rif_kg_ = kg; }
    double rifornimento_kg() const { return rif_kg_; }
    // 0.91 (regola rifornimento_091): la cisterna di questo foglio. luci: 0 tutte, 1 minime (il contenitore e il fanale di coda), 2 spente salvo
    // il contenitore (la variante di guerra); finestra: 0 quella dei dati, la variante di guerra 600 s; radio: la cisterna parla (modo normale)
    void imposta_cisterna_091(bool si, int luci, double finestra_s, bool radio) { cis_si_ = si, cis_luci_ = luci, cis_finestra_s_ = finestra_s, cis_radio_ = radio; }
    bool cisterna_091() const { return regole_.rifornimento_091 && cis_si_ && rif_si_; }
    int luci_cisterna() const { return cisterna_091() ? cis_luci_ : 0; }
    // le frasi del rifornimento dette col tasto (docs/11 §6.8): quante, e la prima ora; il parabrezza velato dal cherosene (secondi che restano)
    int frasi_rifornimento() const { return frasi_rif_; }
    const std::vector<std::string>& frasi_dette() const { return frasi_dette_; }
    double cherosene_vetro_s() const { return cherosene_vetro_s_; }
    // le trasmissioni radio della sortita (ogni tasto che emette): per il giudizio degli esercizi (0.91)
    int tasti_emessi() const { return tasti_emessi_; }
    // --- correzione 0.90.1 (regola rifornimento_0901): tubo e cestello, il contatto, il travaso, le luci del contenitore (app/cestello.hpp) ---
    const Cestello& cestello() const { return cestello_; }
    bool cestello_attivo() const { return regole_.rifornimento_0901 && regole_.rifornimento_090 && cestello_azzerato_; }
    bool spia_sczepka() const { return cestello_attivo() && cestello_.agganciato(); }   // la spia «СЦЕПКА» del pannello del carburante
    // la testa della sonda e la punta del muso nel mondo, e la velocità della testa rispetto al suolo (per il contatto e per il pilota di prova)
    std::array<double, 3> testa_sonda() const;
    std::array<double, 3> vel_testa_sonda() const;
    std::array<double, 3> punta_muso() const;
    // la cisterna adesso, come la vede il cestello (posa, assi, velocità); falso se oggi non c'è o non è in aria
    bool posa_cisterna(Cestello::PosaCisterna& c) const;
    // il punto del piano della cisterna tanti secondi prima (negativi) o dopo il punto dove sta adesso (la strada che segue); falso se non c'è
    bool piano_cisterna(double rispetto_s, PosaVolo& p) const;
    // il baricentro del Prizrak negli assi della cisterna, dall'origine del suo modello: metri dietro, a destra, sotto; falso se non c'è
    bool rispetto_cisterna(double& dietro, double& lato, double& sotto) const;
    std::uint64_t impronta_rifornimento() const { return cestello_attivo() ? cestello_.impronta() : 0u; }
    // per le prove: aggancia la sonda al cestello adesso, dovunque sia (dichiarato: è l'aggancio imposto)
    void prova_aggancia();
    // per le prove (0.91): un contatto sbagliato imposto adesso, con le sue conseguenze (il cestello strappato sulla sonda, la punta spezzata)
    unsigned firma_configurazione_prova() const { return firma_configurazione(); }   // per le prove (0.91): le configurazioni accese della firma
    void prova_contatto(double chiusura, Cestello::Esito esito, bool punta) { if (cestello_attivo()) cestello_.prova_contatto(static_cast<double>(passi_) / 60.0, chiusura, esito, punta); }
    static constexpr double SONDA_TESTA_CORPO[3] = {11.85, -1.50, -0.50};   // la testa, assi del corpo dal baricentro (x avanti, y a destra, z giù)
    static constexpr double MUSO_CORPO[3] = {12.15, 0.0, 0.10};
    bool rifornimento_dichiarato() const { return rif_si_; }
    int volo_cisterna() const { return calendario_ ? calendario_->indice_cisterna() : -1; }
    // 0.91: in addestramento gli eventi di teatro sono spenti, ma l'appuntamento con la cisterna c'è: solo i suoi ordini, senza il resto
    void imposta_appuntamento(const EventiCisterna& c, std::vector<OrdineVolo> ordini) { appuntamento_acceso_ = true, eventi_.cisterna = c, ordini_ = std::move(ordini); }
    bool appuntamento_acceso() const { return appuntamento_acceso_; }
    bool ordini_attivi() const { return eventi_accesi_ || appuntamento_acceso_; }
    int calendario_cisterna_coda() const { return calendario_ ? calendario_->cisterna().coda : -1; }   // 0.91: per le sorgenti IR (1000 + coda)
    static constexpr double SONDA_GIRO_DEG = 122.515;      // la parte «sonda» del modello, tutta fuori (tools/modelli/velivolo.py)
    static constexpr double SPORTELLO_SONDA_DEG = 95.0;    // lo sportello della nicchia, aperto
    // la testa della sonda fuori, nel modello (metri: avanti, a destra, in alto; data/modelli/prizrak.toml), per il contatto della 0.90.1
    static constexpr double SONDA_TESTA_MODELLO[3] = {10.45, -1.50, 1.70};
    // i bengala nemici in aria, sopra chi è stato colpito di notte
    struct Bengala {
        double x = 0.0, y = 0.0, z = 0.0, fine_s = 0.0;
    };
    const std::vector<Bengala>& bengala() const { return bengala_; }
    void allarme_bengala(double x, double y);
    bool difesa_presente() const { return static_cast<bool>(difesa_) && !difesa_->istanze().empty(); }
    std::pair<double, double> un_sito() const { return {difesa_->istanze()[0].x, difesa_->istanze()[0].y}; }   // per le prove
    const std::vector<Istanza>& difesa_istanze() const { return difesa_->istanze(); }
    double campo_vista() const;                // il campo del canale scelto
    const Palette& palette_giorno() const { return pal_giorno_; }
    int macchina_in_volo() const { return macchina_; }   // il numero; 0 fuori dalla guerra
    const std::vector<Punto>& rotta() const { return rotta_; }
    int pannello(std::string_view id, int se_manca = 0) const;   // la posizione di un comando che la tiene
    bool registratore_acceso() const;               // la leva REG. (0.72.4): giù, niente nastro e niente immagine della torretta
    // Il calcolatore (0.72.4): in RIT guida alla Sosna, in NAV e ATT al prossimo punto. Il punto verso cui vanno l'HUD, le pagine e il SAU in ROTTA
    bool rientro_base() const;
    std::optional<Punto> punto_guida() const;
    int prossimo_punto() const { return prossimo_; }   // indice in rotta(); rotta().size() a rotta finita

    // --- i sistemi e i danni (nodo 10, sistemi.*): pagina STAT dell'MFD destro ---
    const SistemiAereo& sistemi() const { return sistemi_; }
    const Avionica& avionica() const { return avionica_; }
    void prova_fix() { fix_navigazione(); }   // per le prove
    int fix_fatti() const { return fix_fatti_; }   // i FIX andati a buon fine in questo volo (per gli esercizi)
    bool emette() const;                           // radioaltimetro, Doppler, Relyef o radar meteo: qualcosa che si può ascoltare
    void guasto_esercizio(const std::string& quale);   // l'istruttore: «motore_sinistro», «motore_destro», «doppler» (nodo 72)
    void prova_fonte_fix(int f) { fonte_fix_ = f; }
    // I fari (data/sensori/fari.toml): un radiofaro per l'ARK, o un RSBN. Si sintonizzano: frequenza in kHz, canale. Nella lista del pilota ci sono i LOM e gli RSBN
    struct Faro {
        std::string nome, id, conf, anno;
        int luogo = -1;           // la voce del catalogo; −1: fuori
        double x = 0.0, y = 0.0, z = 0.0, portata_m = 0.0;
        int khz = 0, rsbn = 0;    // zero: non è quel genere di faro
        bool in_lista = false;
        bool nemico = false;      // dall'altra parte: in guerra può tacere o mentire
    };
    enum class FaroInGuerra { acceso, spento, falso };
    FaroInGuerra faro_in_guerra(int faro) const;   // dalla seconda sortita in poi, deterministico
    bool tono_morse() const override;              // sulla pagina radio, col faro sintonizzato che si sente
    const std::vector<Faro>& fari() const { return fari_; }
    void sintonizza_ark(int khz) { ark_khz_ = khz; }
    void sintonizza_rsbn(int canale) { rsbn_canale_ = canale; }
    int ark_khz() const { return ark_khz_; }
    int rsbn_canale() const { return rsbn_canale_; }
    int faro_ark() const;     // quello sintonizzato che risponde a quella frequenza, vivo; −1 se non c'è
    int faro_rsbn() const;
    bool rsbn_riceve(int faro) const;      // in vista del faro, e nella portata
    std::optional<double> ark_rilevamento(int faro, bool con_errore = true) const;   // dal faro verso l'aereo, in gradi veri; niente se non si sente
    Avionica& avionica_prova() { return avionica_; }   // per le prove
    SistemiAereo& sistemi_prova() { return sistemi_; }      // per le prove e le istantanee
    Aereo& aereo_prova() { return aereo_; }

    // --- computer di bordo (nodo 9, volo_rotta.cpp): il piano che si cambia e la circuitazione ---
    static constexpr int PIANO_W = 128, PIANO_H = 66;   // la carta del tragitto sulla pagina PIAN
    void imposta_velocita_piano(double v) { v_piano_ = v; }   // m/s, per i tempi dei punti nuovi
    int punto_scelto() const { return selezionato_; }
    bool punto_modificabile(int i) const;               // né B, né l'uscita, né già passato
    // Il gesto sulla carta, in metri: su un punto lo sceglie; altrove sposta il punto scelto; senza punto scelto ne mette uno nuovo
    // sul tratto più vicino. `raggio`: quanto si è larghi di manica per dire «su un punto»
    void clic_piano(double x, double y, double raggio);
    // il punto preso col clic segue il puntatore finché il tasto è giù
    void trascina_piano(double x, double y);
    bool trascina_in_corso() const { return punto_preso_ >= 0 && punto_mosso_; }   // un punto è in mano: chi disegna aspetta a rifare i conti
    int selezionato() const { return selezionato_; }
    void rilascia_piano();
    void togli_scelto() { togli_punto(selezionato_); }
    void togli_punto(int i);
    void scegli_prossimo_selezionabile();
    void diretto_al_selezionato();
    bool piano_elenco() const { return piano_elenco_; }
    // la carta della pagina PIAN: zoom 0 è tutto il tragitto, ogni gradino raddoppia; il destro tenuto la trascina
    static constexpr int PIANO_ZOOM_MAX = 4;
    int zoom_piano() const { return piano_zoom_; }
    // centro e metri per punto della griglia; w e h: i punti della carta (per la geometria di un nastro di prima: interprete_clic.hpp)
    void griglia_piano(double& cx, double& cy, double& scala, int w = PIANO_W, int h = PIANO_H) const;
    Rettangolo area_carta() const override;                            // dov'è sullo schermo, se è lì
    // la carta di controllo F3 (nodo 14): tutto il teatro; la rotella ingrandisce, il destro tenuto sposta, SEGUI tiene l'aereo al centro
    const VistaCarta& carta_controllo() const { return carta_; }
    bool carta_segue() const { return carta_segue_; }
    Rettangolo tasto_segui() const;
    void zoom_carta_controllo(int verso, int px, int py) { carta_.zoom(verso, px, py), carta_640_.imposta(carta_.livello(), carta_.cx(), carta_.cy()); }   // per le istantanee
    // Il limite della zona delle operazioni: 5 km oltre il bordo dei dati, perché una virata larga vicino al bordo non chiuda la missione
    // (il punto 3 dell'ordine è a 9 km dal bordo, e il pilota di prova, virando, ne esce di 1 km). Metri fino al limite, negativi se oltre.
    // L'avviso è a 10 km dal limite; un punto di rotta deve stare almeno 2 km dentro i dati
    static constexpr double LIMITE_OLTRE_DATI_M = 5000.0, LIMITE_AVVISO_M = 10000.0, LIMITE_PUNTO_M = LIMITE_OLTRE_DATI_M + 2000.0;
    // Il SAU in ROTTA non passa il limite: quanto si percorre entrando in virata e quanto margine resta; poi verso il centro, entro questi gradi e con questo
    // spazio oltre il raggio di virata
    static constexpr double RIENTRO_ENTRATA_M = 1500.0, RIENTRO_MARGINE_M = 500.0, RIENTRO_PRUA_DEG = 15.0, RIENTRO_SPAZIO_M = 3000.0;
    double distanza_limite(double x, double y) const;
    double distanza_limite() const { return distanza_limite(aereo_.stato().x, aereo_.stato().y); }
    bool limite_vicino() const { return limite_vicino_; }
    void comando_circuito();                            // accesa o spenta
    void cambia_raggio(int verso);
    void comando_rotta();                               // il SAU segue i punti del piano, acceso o spento
    void cambia_quota(int verso);                       // la quota impostata, 100 m per volta
    // in cerchio, che cosa regolano + e − sulla pagina SAU: si comincia dal raggio
    enum RegolaCerchio { CERCHIO_RAGGIO, CERCHIO_QUOTA, CERCHIO_VERSO, CERCHIO_LUNGHEZZA };
    int regola_cerchio() const { return cerchio_regola_; }
    // L'ippodromo, col SAU (volo_rotta.cpp): due gambe dritte e due semicerchi, a quota impostata. Il punto scelto sta a metà della gamba d'andata, sulla rotta che portava
    // a lui quando è stato inserito. Sulle gambe dritte l'aereo è livellato e la torretta tiene il punto da lontano
    struct Ippodromo {
        bool attivo = false;
        double x = 0.0, y = 0.0, ux = 0.0, uy = 1.0;   // il punto e la direzione dell'andata
        double lunghezza = 20000.0, raggio = 6000.0;
        int verso = 1;                                  // +1 le curve a destra
        int fase = 0;                                   // 0 andata, 1 curva, 2 ritorno, 3 curva
    };
    const Ippodromo& ippodromo() const { return ippodromo_; }
    bool cerchio_o_ippodromo() const { return ippodromo_.attivo || aereo_.modo_sau() == ModoSau::circuito; }
    // L'inseguimento del terreno (Relyef, dossier 02 §3.2, dossier 09 §3.3): con ROTTA, CERCHIO, IPPODROMO o QUOTA è automatico, non sotto i 200 m; a SAU spento è il direttore
    // sull'HUD, non sotto i 100 m. Regolazione morbida o dura; col vento a 15 e 23 m/s i minimi salgono di 100 e 200 m (STIMA). Tiene anche la velocità (PROPOSTA DI GIOCO)
    static constexpr double SUOLO_AUTO_MIN_M = 200.0, SUOLO_DIRETTORE_MIN_M = 100.0, SUOLO_MAX_M = 1500.0;
    bool segue_suolo() const { return suolo_attivo_; }
    bool suolo_dura() const { return suolo_dura_; }
    bool suolo_automatico() const;
    bool cabrata_automatica() const { return suolo_cabrata_; }
    double altezza_suolo() const { return suolo_h_; }
    double suolo_minima() const;
    double traiettoria_suolo() const { return suolo_gamma_; }   // radianti: dove il direttore porta il vettore velocità
    double velocita_suolo() const { return suolo_v_; }
    void turbolenza(double w20);                                // il vento a 6 m della missione, m/s
    void comando_suolo();
    void comando_aggancio();
    // Il targeting (volo_bersagli.cpp): la lista caricata prima del volo, con l'errore di chi l'ha compilata; niente riconoscimento automatico
    struct VoceLista {
        std::string nome, uso, conf;
        Luogo::Tipo tipo = Luogo::Tipo::sam;
        double x = 0, y = 0, z = 0, err_x = 0, err_y = 0, dimensione_m = 0, raggio_m = 0;
        bool segnato = false;   // messo dal pilota, sulla carta o in volo
        bool colonna = false;   // in marcia: la lista dice dov'era al briefing
    };
    // L'inseguimento della torretta (concept 02 §3): area, che tiene il terreno; punto, che tiene un oggetto vero
    enum class Insegue { nessuno, area, punto };
    Insegue insegue() const { return punto_ ? insegue_ : Insegue::nessuno; }
    bool in_memoria() const { return memoria_s_ > 0.0; }
    bool in_deriva() const { return deriva_m_s_ > 0.0; }
    bool oggetto_inseguito() const { return oggetto_.has_value(); }
    void segna_punto();
    struct Identificazione {
        enum class Stato { nessuna, terreno, lontano, identificato } stato = Stato::nessuna;
        int voce = -1;
        std::string nome;   // di un mezzo: non è nella lista dov'è adesso
    };
    enum FiltroLista { FILTRO_TUTTI, FILTRO_SAM, FILTRO_RADAR, FILTRO_BASI, FILTRO_AEROPORTI, FILTRO_CENTRALI, FILTRO_COLONNE, FILTRO_SEGNATI, FILTRI_N };
    const std::vector<VoceLista>& lista_bersagli() const;
    std::vector<int> vista_lista() const;                                    // col filtro di adesso, dal più vicino
    int bersaglio_scelto() const { return bersaglio_scelto_; }
    int filtro_lista() const { return filtro_lista_; }
    void scorri_lista(int verso);
    void cambia_filtro() { filtro_lista_ = (filtro_lista_ + 1) % FILTRI_N; }
    void asservi_a_scelto();
    bool torretta_asservita() const { return asservito_.has_value(); }
    const Identificazione& identificazione() const { return identificazione_; }
    std::string testo_identificazione() const;
    std::string stato_torretta() const;
    // lo spostamento delle carte CART e PIAN: col destro tenuto, o coi tasti dell'MFD
    bool carta_in_spostamento() const { return carta_sposta_; }
    const std::array<double, 2>& carta_spostata() const { return carta_off_; }
    bool piano_spostato() const { return piano_mosso_; }
    void sposta_carta(int verso_x, int verso_y);
    void centra_carta();
    // il percorso che il SAU sta volando, chiuso: il giro dell'ippodromo o il cerchio; vuoto negli altri modi. Le carte lo disegnano a tratti, col punto a rombo
    std::vector<std::array<double, 2>> tracciato_sau() const;
    void disegna_annotazioni(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t colore) const;
    void disegna_annotazioni_carta(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t colore, std::uint8_t alone) const;   // col bordo e col numero
    void disegna_tracciato_sau(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t colore) const;
    // l'ultima immagine della torretta mentre una bomba era in volo o appena caduta (registratore, per il debriefing)
    struct Fotogramma {
        int w = 0, h = 0;
        std::vector<std::uint8_t> pixel;
        double t = 0.0;
    };
    const Fotogramma& registrazione() const { return registrazione_; }

    // --- pagine degli MFD (nodo 7; le pagine in volo_mfd.cpp) ---
    enum PaginaSinistra { CART, NAV, PIAN, RCS, SAU, MET, VOZD, FASC };   // ВОЗД. dalla 0.78: RCS, di nuovo MET, di nuovo ВОЗД.; FASC dalla 1.3.0: CART di nuovo
    enum PaginaDestra { TV, ARMA, LASER, REG, STAT, BERS, FOTO, CONF, RIC };   // RIC dalla 1.2.0: c'è solo col «Rakurs» nel carico
    static constexpr double NASTRO_MAX_S = 20.0 * 60.0, LASER_AUTO_S = 12.0;
    int pagina_mfd(int mfd) const { return pagina_[mfd]; }   // 0 sinistro, 1 destro
    void scegli_pagina(int mfd, int pagina) { pagina_[mfd] = pagina; }
    int mfd_attivo() const { return mfd_attivo_; }
    // l'aiuto del tasto d'MFD sotto al puntatore, dopo mezzo secondo da fermo: che cosa fa e come si preme da tastiera
    static constexpr double AIUTO_DOPO_S = 0.5;
    void puntatore(const Puntatore& p) override { puntatore_ = p; }
    std::string aiuto(int mfd, int tasto) const;   // vuoto se quel tasto, in questa pagina, non c'è
    static std::string aiuto_comando(const std::string& id);   // di un comando dei pannelli (Cockpit::comando_sotto)
    std::string lettura(const std::string& id) const;   // di uno strumento: che cosa segna adesso, in cifre
    static std::string funzione_strumento(const std::string& id);   // di uno strumento: che cos'è e a che cosa serve
    std::string testo_strumento(const std::string& id) const;       // l'una e l'altra: quel che dice il cartellino
    static std::string aiuto_pannello(const std::string& zona);     // di un pannello, fuori dai suoi comandi
    int posizione_comando(std::string_view id) const { return strumenti().posizione(id); }
    int cartucce_chaff() const { return ppr_; }
    int cartucce_bengala() const { return ppi_; }
    bool carrello_giu() const { return carrello_giu_; }
    bool carrello_in_moto() const { return conf_.gamba_in_moto(0) || conf_.gamba_in_moto(1) || conf_.gamba_in_moto(2); }
    bool lettura_fissa() const { return !lettura_id_.empty() && passi_ < lettura_fino_; }
    void mostra_comandi(bool si) { mostra_comandi_ = si; }   // per le istantanee: la cornice di ogni comando
    // Le regole del volo valgono dal decollo; la grafica subito, e non tocca la simulazione
    void imposta_regole(const RegoleVolo& r);
    const RegoleVolo& regole() const { return regole_; }
    // 0.101.1 (regola radar_01011): solo per le prove, quali delle due parti valgono a regola accesa (1 Cottbus col secondario della stazione,
    // 4 il modo C a ovest solo da chi risponde; il 2, la portata del secondario, è rimandato). Di serie tutte: nel gioco non si tocca
    void parti_radar_01011(int m) { parti_01011_ = m; }
    // 0.102.1 (regola portata_01012): solo per le prove, quali delle due parti valgono a regola accesa (1 la portata strumentale dei radar,
    // 2 il secondario entro la portata dell'interrogatore, con l'IFF della batteria I-HAWK). Di serie tutte e due: nel gioco non si tocca
    void parti_portata_01012(int m) { parti_01012_ = m; }
    void grafica(const OpzioniGrafica& g);
    const OpzioniGrafica& grafica() const { return grafica_; }
    void regolazioni_brandeggio(const RegolazioniBrandeggio& r) { brandeggio_ = Brandeggio(r); }   // dalle opzioni
    const RegolazioniBrandeggio& regolazioni_brandeggio() const { return brandeggio_.regolazioni(); }
    std::string aiuto_al_puntatore() const;        // l'aiuto da mostrare ora, o vuoto
    double scala_carta_km() const { return carta_km_; }
    bool armamento_inserito() const { return armamento_; }
    bool laser_auto() const { return laser_auto_; }
    const std::optional<double>& tempo_impatto() const { return t_impatto_; }   // stima, per la bomba più vicina a terra
    // il nastro del registratore: parte con la missione, 20 minuti; i segni agli eventi, automatici o a mano
    struct SegnoNastro {
        double nastro = 0.0, t = 0.0;   // secondi sul nastro e dalla partenza
        std::string testo;
    };
    bool nastro_acceso() const { return nastro_acceso_; }
    double nastro() const { return nastro_s_; }
    const std::vector<SegnoNastro>& segni() const { return segni_; }
    // --- il fotoregistratore della torretta (1.1.0, regola fkp_105; volo_fkp.cpp, fkp.hpp) ---
    // Il ФКП fotografa lo schermo della torretta: K o il * del tastierino (uno alla pressione, uno al secondo tenendo), la raffica quando si
    // spara o si sgancia, l'automatico con la torretta fuori e in uso. Ogni scatto un segno sul nastro del registratore (il fotogramma ne tiene
    // il punto). Fuori dall'impronta: il volo non lo legge
    const std::vector<FotogrammaFkp>& fotogrammi_fkp() const { return fkp_.fotogrammi; }
    int pellicola_fkp() const { return fkp_.rimasti; }          // i fotogrammi che restano
    bool fkp_automatico() const { return fkp_.automatico; }
    const DatiFkp& dati_fkp() const { return regole_.correzione_151 ? dati_fkp_ : dati_fkp_prima_; }   // 1.5.1: coi nastri di prima, le soglie di prima
    // Il fotogramma che si scatterebbe adesso, senza toccare la pellicola né il nastro: per le prove e le istantanee. Solo disegno e conti
    FotogrammaFkp fotogramma_fkp(ModoFkp modo, bool con_immagine = true);
    void pellicola_per_prova(int n) { fkp_.rimasti = n; }   // solo per le prove: la pellicola quasi finita
    const std::vector<double>& punti_passati() const { return passati_; }   // quando, per punto di rotta; negativo: non ancora
    // --- il contenitore «Rakurs» (1.2.0, regola rakurs_106; volo_rakurs.cpp, rakurs.hpp) ---
    // Nella baia B1 o B2 al posto delle armi: panoramica, obliqua, IR a righe, ELINT; si comanda dalla pagina RIC dell'MFD destro (tasti 1–8).
    // Le finestrelle aperte entrano nella firma; il resto non tocca il volo e sta fuori dall'impronta, come il ФКП
    bool rakurs_a_bordo() const;
    const DatiRakurs& dati_rakurs() const { return dati_rakurs_; }
    const std::vector<FotogrammaRakurs>& fotogrammi_rakurs() const { return rakurs_.fotogrammi; }
    const std::vector<StrisciaRakurs>& strisce_rakurs() const { return rakurs_.strisce; }
    const std::vector<RigaElint>& righe_elint() const { return rakurs_.elint; }
    bool rakurs_scelto(SensoreRakurs s) const { return rakurs_.scelto[static_cast<std::size_t>(s)]; }
    bool rakurs_in_ripresa(SensoreRakurs s) const { return rakurs_.ripresa[static_cast<std::size_t>(s)]; }
    int rakurs_rimasti(SensoreRakurs s) const;    // fotogrammi della carica; per l'IR i secondi di pellicola; per l'ELINT i secondi di nastro
    double finestrelle_rakurs() const { return rakurs_.finestrelle; }   // 0 chiuse, 1 aperte
    bool finestrelle_volute() const { return rakurs_.voluta; }
    bool rakurs_automatico() const { return rakurs_.automatico; }
    int rakurs_lato() const { return rakurs_.lato; }           // l'obliqua: +1 destra, −1 sinistra
    std::uint8_t rakurs_difetti(SensoreRakurs s) const { return rakurs_.difetti[static_cast<std::size_t>(s)]; }   // della ripresa di adesso (C8: la qualità, non il valore)
    // I radar che l'ELINT ha sentito negli ultimi secondi, uno per radar, col lato: in volo la pagina RIC dice solo questo (R11)
    std::vector<RigaElint> elint_recenti() const;
    // Il fotogramma che il contenitore farebbe adesso, senza toccare la carica: per le prove e le istantanee
    FotogrammaRakurs fotogramma_rakurs(SensoreRakurs s, bool con_immagine = true, bool con_oggetti = true);
    // Il prossimo punto del piano da riprendere (i punti «B…»), o −1
    int rakurs_prossimo() const;
    void pellicola_rakurs_per_prova(int panoramica, int obliqua) { rakurs_.rimasti = {panoramica, obliqua}; }   // solo per le prove: le cariche quasi finite
    // Le strisce di copertura su una carta (docs/05 §4.2): piene dove la ripresa è buona, tratteggiate dove la rovinano mosso, luce, foschia o quota;
    // larghe quanto il campo a terra. Per l'MFD sinistro e per la carta del debriefing
    void disegna_strisce_rakurs(Tela& t, const std::function<void(double, double, int&, int&)>& schermo, std::uint8_t pieno, std::uint8_t bordo) const;

    // --- il fascicolo del bersaglio e l'identificazione dichiarata (1.3.0, regola fascicolo_107; volo_fascicolo_bersaglio.cpp, fascicolo_bersaglio.hpp) ---
    // Il fascicolo si fa alla partenza (dal briefing e a ogni decollo, nel volo e nel replay), dal seme e dal mondo di quel momento, con una resa
    // sua: solo disegno e conti, il volo non lo legge. In volo la pagina FASC dell'MFD sinistro (CART di nuovo), coi tasti 6–0 della pagina: le
    // sottopagine CARTA, FOTO, SCHEMA, SAGOME, CRITERI; sulla pagina CRITERI si spuntano i criteri e si dichiara (C8: nessun automatismo dice «è lui»)
    struct RichiestaFascicolo {
        std::string missione;                       // il nome del file della missione, senza «.toml»: il foglio scritto a mano, se c'è
        std::string classe;                         // la classe del sito (data/fascicoli/classi.toml)
        std::string posto;                          // il sito della difesa, se lo è; vuoto per quello della missione
        double x = 0.0, y = 0.0;                    // il centro del bersaglio nel mondo, m
        double arrivo_s = 0.0;                      // il tempo previsto sul bersaglio, dalla partenza
        std::vector<std::array<double, 2>> rotta;   // il piano, per la carta
        int sortite = 0;                            // dello stato del teatro: entra nel seme
    };
    void prepara_fascicolo(const RichiestaFascicolo& r);
    void togli_fascicolo();
    const FascicoloBersaglio& fascicolo_bersaglio() const { return fasc_; }
    const DatiFascicoli& dati_fascicoli() const { return dati_fasc_; }
    const std::vector<DichiarazioneFasc>& dichiarazioni() const { return fasc_st_.dichiarazioni; }
    const std::vector<ColpoRoe>& colpi_roe() const { return fasc_st_.colpi; }
    enum SottopaginaFasc { FASC_CARTA, FASC_FOTO, FASC_SCHEMA, FASC_SAGOME, FASC_CRITERI };
    static constexpr int FASC_SOTTOPAGINE = 5;
    int fasc_sottopagina() const { return fasc_st_.sotto; }
    std::uint32_t fasc_spunte() const { return fasc_st_.spunte; }
    int fasc_riga() const { return fasc_st_.riga; }
    // il nome che torretta e HUD danno al punto agganciato: con l'assistenza spenta, la classe che la fisica lascia leggere (C8)
    bool nome_automatico() const { return !regole_.fascicolo_107 || regole_.nome_automatico; }
    std::string classe_inseguita() const;

    // --- ingrandimento delle zone (nodo 7, docs/03_telaio_cockpit.md §4.1) ---
    // Porta la zona della vista corrente al livello successivo: 2× nella finestra attorno a (x, y), poi a pieno schermo dove il
    // telaio lo ammette: quell'MFD, con la pagina che ha e i suoi tasti ai bordi. Non è una vista: F3 e F6 sono altre cose, e ci si va
    // solo coi loro tasti
    void ingrandisci(const std::string& zona, int x, int y);
    bool ingrandita() const override { return ingr_.livello > 1; }
    int livello_ingrandimento() const { return ingr_.livello; }   // 1 normale, 2 a 2×, 3 a pieno schermo
    const std::string& zona_ingrandita() const { return ingr_.zona; }
    Rettangolo finestra_ingrandita() const { return ingr_.finestra; }
    Rettangolo sorgente_ingrandita() const { return ingr_.sorgente; }

    // --- cockpit ---
    const std::string& vista() const { return vista_; }
    // un id del telaio, o «esterna» (vista esterna: richiesta di nuovo, passa all'inquadratura seguente); gli altri si
    // ignorano
    void scegli_vista(const std::string& id);
    // vista esterna: 0 inseguimento, 1 destra, 2 davanti, 3 sinistra, 4 sopra, 5 sotto, 6 sull'arma in volo
    int inquadratura() const { return inquadratura_; }
    static constexpr int INQUADRATURA_ARMA = 6;
    int inquadratura_seguente(int attuale) const;   // quella dopo nel ciclo; l'arma solo se ce n'è una in volo
    const Cockpit& cockpit() const { return cockpit_; }
    int scritte_fuori_riquadro() const { return fuori_riquadro_; }   // 1.11.0, per le prove: le scritte uscite dai riquadri di volo_viste.cpp
    Rettangolo area_torretta() const;           // dove si trascina l'immagine della torretta (mouse a sfera)
    Rettangolo area_sfera() const override { return area_torretta(); }

    // --- per il replay (nodo 8) ---
    BersaglioRadar bersaglio() const;           // il Prizrak come lo vede la difesa, in questo passo
    const FirmaRadar& firma() const { return firma_; }
    const std::vector<std::array<double, 2>>& scia() const { return scia_; }
    const ComandoBrandeggio& ultimo_brandeggio() const { return ultimo_brandeggio_; }   // quello usato nell'ultimo passo
    // Che cosa hanno voluto dire il clic e il trascinamento della carta dell'ultimo passo (nodo 110): vanno sul nastro al posto dei punti
    const AzioneInterfaccia& ultima_azione() const { return azione_; }
    const AzioneInterfaccia& ultima_azione_carta() const { return azione_carta_; }
    const GeometriaClic& geometria_clic() const { return geometria_; }   // quella dello schermo di adesso
    // vista, pagine, MFD attivo, scala della carta, ingrandimento come all'inizio: una missione nuova non eredita
    // l'interfaccia di quella prima (i clic del nastro valgono solo a parità di interfaccia)
    void azzera_interfaccia(const InterfacciaDecollo& i = {});   // di serie quella di sempre; dalla 0.75 quella scelta al decollo

    // --- il carico di missione (nodo 75; app/carico.hpp, data/aerei/prizrak/baie.toml) ---
    // Vale dal prossimo riparti(), con la regola carico_075; senza, il carico fisso di aereo.toml e due KAB-500L come fino alla 0.74
    void imposta_carico(const CaricoMissione& c) { carico_montato_ = c; }
    const CaricoMissione& carico_montato() const { return carico_montato_; }
    const Armeria& armeria() const { return armeria_; }
    const DatiBaie& dati_baie() const { return baie_; }
    int armi_in_baia(int i) const { return vive_[static_cast<std::size_t>(i)]; }
    double serbatoio_baia(int i) const { return serbatoi_baia_[static_cast<std::size_t>(i)]; }
    MasseCarico masse_a_bordo() const;               // del carico di adesso
    const MasseCarico& carico_riferimento() const { return riferimento_; }   // quello delle tabelle d'inerzia
    std::array<double, 2> baricentro_carico() const { return {dx_cg_carico_, dy_cg_carico_}; }   // m: avanti e a destra, rispetto al carico di riferimento
    bool getto_in_corso() const { return getto_in_corso_; }
    const std::vector<Ordigno>& gettati() const { return gettati_; }   // quel che il getto ha lasciato e sta cadendo
    int gettati_a_terra() const { return gettati_a_terra_; }
    static constexpr double GETTO_INTERVALLO_S = 0.15;   // un'arma ogni tanto: la serie dello Yak-38 (29 §14.1 [M]), PROPOSTA DI GIOCO per il getto
    // disegna questa vista al posto di quella del pilota, senza toccare il suo stato: chi rivede il volo può guardare
    // altrove, e i clic del nastro continuano a valere nella vista in cui sono stati fatti
    void disegna_osservando(Tela& t, double alfa, const Diagnostica& d, const std::string& vista, int inquadratura);
    // Una foto: terreno, modelli e fumo da `da` verso `verso` con il campo in gradi, nel rettangolo r, coi colori della
    // scena (il briefing la stampa a retino)
    void fotografia(Tela& t, const Rettangolo& r, const std::array<double, 3>& da, const std::array<double, 3>& verso, double campo);
    // La figurina di un evento (0.54): il Prizrak dov'era, visto da un lato; il mondo com'è ora. Per il debriefing
    void fotografia_aereo(Tela& t, const Rettangolo& r, double x, double y, double z, double prua, double becc, double rollio);
    StrumentiVolo strumenti() const;            // dal modello di volo e dai sistemi, per Cockpit::disegna

private:
    struct Posa {
        double x, y, z, prua, becc, rollio;
    };
    void riparti();
    void metti_avanti();
    void stabilizza_torretta(bool comando, double dt);
    std::optional<std::array<double, 3>> punto_a_terra(const std::array<double, 3>& da, const std::array<double, 3>& dir) const;
    // la camera sull'asse del corpo, girata a destra e abbassata (gradi), sul rettangolo r
    Camera camera_corpo(const Posa& a, const Rettangolo& r, double destra, double giu) const;
    void disegna_mondo(Tela& t, const Camera& cam);
    // 1.11.0 (nodo 113): i pezzi nuovi delle viste a tutta tela. Solo disegno
    void disegna_lati_sensore(Tela& t, const Posa& a, double az, double el, const StrumentiVolo& s);        // F6: le due colonne accanto all'immagine
    void disegna_foglio_piano(Tela& t, const Rettangolo& r, const Posa& a);                               // F3, al livello 0: il piano di volo e il profilo del terreno
    void disegna_bordi_torretta(Tela& t, double az, double el);                                            // TV a pieno schermo: la scala d'azimut e i dati
    void disegna_altro_mfd(Tela& t, int mfd, const Posa& a, double az, double el, const StrumentiVolo& s);   // l'MFD accanto a quello a pieno schermo
    void torretta_a_parte(Tela& t, const Rettangolo& r, const Posa& a, double az, double el);              // l'immagine senza toccare il registratore né il tubo
    void scrivi_in(Tela& t, const Carattere& f, const Rettangolo& r, int x, int y, const std::string& testo, int colore, Allinea al = Allinea::sinistra);
    std::string avviso_canale_;                                                                             // che cosa manca al canale: lo scrive disegna_torretta
    int fuori_riquadro_ = 0;                                                                                // scritte uscite dal loro riquadro: le conta la prova
    void disegna_torretta(Tela& t, const Rettangolo& r, const Posa& a, double az, double el);
    // la vista di adesso; disegna() ci aggiunge il registratore, se la torretta non era a schermo (0.72.2)
    void copia_pannelli(const Tela& t, const StrumentiVolo& s, const Posa& a, double az, double el);
    void disegna_vista(Tela& t, double alfa, const Diagnostica& d);
    bool torretta_disegnata_ = false;
    void disegna_hud(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a);
    void disegna_spo15(Tela& t, const Rettangolo& r);
    void disegna_firma(Tela& t, const Rettangolo& r, const Posa& a);
    void disegna_carta(Tela& t, const Rettangolo& r, const Posa& a);
    void disegna_fondo_carta();                     // terreno e reticolo della carta F3, in un foglio che si rifà solo se la carta si muove
    void disegna_margine_carta(Tela& t, const Rettangolo& m, const Posa& a);
    void avvisi_limite();                           // l'Ekran e il registro, vicino al limite della zona
    double arrivo_stimato(const Punto& p) const;    // il tempo d'arrivo al punto alla velocità al suolo di adesso; negativo se ferma
    std::string indicatore_punto(bool& fuori_tempo) const;   // il quadrante sulla palpebra
    void disegna_mfd_carta(Tela& t, const Rettangolo& r, const Posa& a);
    void disegna_esterna(Tela& t, const Posa& a);   // vista esterna (nodo 6), tutto lo schermo
    const Ordigno* arma_osservata() const;          // la prima bomba, se no il primo MIM-23B; nullptr se non vola niente
    // pagine degli MFD e ingrandimento (nodo 7, volo_mfd.cpp)
    void comandi_interfaccia(ComandiBanco& c);      // clic e tasti: cambia pagina e livello, o diventa un comando
    void premi_tasto_mfd(int mfd, int tasto, ComandiBanco& c);
    void usa_comando_pannello(const Cockpit::ComandoPannello& p, ComandiBanco& c);   // nodo 13
    // i clic (nodo 110, interprete_clic.hpp): lo stato che l'interprete legge, con la geometria che si usa, e l'azione eseguita
    StatoInterfaccia stato_interfaccia(const GeometriaClic& g, bool dal_nastro, bool con_le_manette) const;
    void applica(const AzioneInterfaccia& a, ComandiBanco& c);
    void indietro();
    // volo_rotta.cpp
    void ricalcola_tempi(int da);
    int inserisci_punto(int i, double x, double y);
    void aggiorna_rotta_sau();                      // il SAU verso il prossimo punto; finiti i punti, quota e ali livellate
    bool ippodromo_nella_zona(const Ippodromo& k) const;
    bool attiva_ippodromo(double x, double y);
    void cambia_ippodromo(const Ippodromo& k);      // con le regolazioni: non se esce dalla zona
    void aggiorna_ippodromo();
    void aggiorna_suolo(const ComandiBanco& c, double dt);
    double raggio_virata_sau() const;               // alla velocità di adesso, con l'inclinazione del modo ROTTA
    bool punto_dentro_virata(const Punto& p, double margine) const;   // il cerchio di virata non lo prende
    int verso_rientro() const;                      // 0: c'è spazio; altrimenti da che parte virare ora per restare dentro il limite: +1 a destra, −1 a sinistra
    void zoom_carta_piano(int verso);
    void disegna_aiuto(Tela& t);
    // tutto il cockpit col mouse (nodo 44, volo_comandi.cpp)
    void azzera_comandi();
    void riempi_comandi(StrumentiVolo& s) const;
    void disegna_evidenza(Tela& t) const;
    void lancio_contromisure(bool chaff, bool bengala);
    void non_collegato(const std::string& cosa);
    int rm_posizione() const;
    void rm_imposta(int posizione);
    RegoleVolo regole_;
    OpzioniGrafica grafica_;
    std::map<std::string, int, std::less<>> posizioni_;
    int ppr_ = 24, ppi_ = 18, iff_codice_ = 017, crono_modo_ = 0;
    bool carrello_giu_ = false, manetta_presa_ = false, baie_chi_ = false, mostra_comandi_ = false;
    std::uint64_t premuto_fino_ = 0, lettura_fino_ = 0, trasmette_fino_ = 0, crono_da_ = 0, crono_a_ = 0;
    Rettangolo premuto_r_{};
    std::string lettura_id_;
    int lettura_x_ = 0, lettura_y_ = 0;
    bool mfd_pieno(int mfd) const;                  // quell'MFD è a pieno schermo
    void disegna_mfd_pieno(Tela& t, const Posa& a, double az, double el, const StrumentiVolo& s);
    std::array<EtichettaMfd, 10> tasti_mfd(int mfd) const;
    void disegna_pagina(Tela& t, const Rettangolo& r, int mfd, const Posa& a);
    void pagina_arma();
    void pagina_laser();
    void pagina_reg();
    void pagina_bersagli();
    void aggiorna_identificazione();
    void pagina_nav(const Posa& a);
    void pagina_piano();
    void pagina_elenco();
    void pagina_stato(const Posa& a);
    void prepara_sagoma();
    void pagina_danni();                            // la sagoma dall'alto e i sistemi; pagina_stato è l'elenco coi valori
    void pagina_sau(const Posa& a);
    void pagina_rcs(const Posa& a);
    void pagina_radar_meteo();
    void disegna_ingrandimento(Tela& t);
    std::string orologio(double t) const;           // «11:24:07» al tempo t dalla partenza
    void segna(const std::string& testo);           // un segno sul nastro, se gira
    StrumentiVolo strumenti(const Posa& a) const;
    void crea_difesa();
    bool altri_siti_ = false;   // gli altri siti del teatro, oltre al set della missione
    std::vector<Istanza> luoghi_vivi_;
    std::vector<int> luoghi_origine_;   // l'indice di ognuna in luoghi_->istanze()
    TabelleDanni danni_strutture_;
    int colpi_strutture_ = 0;
    std::uint64_t impronta_strutture_ = 0;
    void colpo_strutture(double x, double y, double z, const std::string& testata);
    void applica_stato();
    void aggiorna_rete();
    std::vector<std::array<double, 2>> depositi_fuori_uso() const;
    bool senza_carburante(const Colonne::Colonna& c, const std::vector<std::array<double, 2>>& depositi) const;
    void accendi_fuoco(double x, double y, double z, double secondi) { fuochi_.push_back({x, y, z, static_cast<double>(passi_) / 60.0 + secondi}); }
    StatoTeatro stato_;
    struct Riparazioni {
        std::map<std::string, double> ore;
        double fra_sortite_h = 4.0, colonna_ferma_h = 1.0, raggio_citta_m = 35000.0, raggio_centrale_m = 25000.0, bordo_m = 30000.0, raggio_deposito_m = 60000.0, relitto_s = 1200.0, serbatoio_s = 21600.0, raggio_fumo_m = 40000.0;
        int serbatoi_persi = 2, trasformatori_persi = 2, squadre = 3;
        std::map<std::string, int> ricambi;
        double tiro_min_m = 8000.0, tiro_max_m = 20000.0, buco_m = 15000.0, raggio_buco_m = 60000.0;
        double sole_minimo_gradi = 10.0;
        int macchine = 4;
        double motore_h = 24.0, motore_bruciato_h = 72.0, idraulica_h = 8.0, carburante_h = 6.0, torretta_h = 12.0, baia_h = 6.0, avionica_h = 12.0, rivestimento_h = 24.0, officina_h = 336.0, residuo = 0.5;
        double di(const std::string& ruolo) const {
            const auto it = ore.find(ruolo);
            return it == ore.end() ? 24.0 : it->second;
        }
    } riparazioni_;
    std::vector<Faro> fari_;
    std::vector<int> al_buio_;
    std::vector<Istanza> squadre_vive_;
    std::vector<std::string> squadre_chiavi_;
    std::unique_ptr<Modello> modello_squadra_;
    TabelleDanni danni_mezzi_;
    std::vector<std::array<double, 2>> scarto_radar_;
    // 0.98
    DatiGuerra098 dati_guerra_;
    bool dati_guerra_letti_ = false;
    std::vector<Incursione098> incursioni_;
    std::vector<std::string> incursori_visti_, forzati_098_;
    std::vector<std::array<int, 2>> scorte_a_, scorte_b_;   // missili e colpi d'ogni pezzo, dopo l'ultimo confronto: Prizrak e intruso
    int fuoco_amico_ = 0, amici_abbattuti_ = 0, scorte_toccate_ = 0;
    void guerra_azzera_098();
    void guerra_passo_098();
    void scorte_in_comune_098();
    bool rientro_fuori_corridoio_098(const VoloCalendario& v, double t_s) const;
    // 0.101
    DatiFronte101 dati_fronte_;
    bool dati_fronte_letti_ = false, disturbo_spento_101_ = false;
    struct Forzato101 {
        std::string nominativo;
        bool fuori = false, muto = false;
    };
    std::vector<Forzato101> forzati_101_;
    std::vector<std::array<double, 2>> finestre_101_;   // le finestre del disturbo (GHz, da–a), dai radar NATO di scoperta
    std::vector<std::array<double, 3>> disturbatori_ora_;
    std::vector<std::string> disturbatori_visti_;
    double disturbo_s_ = 0.0;
    int radar_disturbati_ = 0;
    std::unique_ptr<ArmiNato> nato_ondata_;
    bool nato_ondata_provato_ = false;
    int nato_ondata_id_ = 0, ondate_lanci_ = 0, ondate_abbattute_ = 0, ondate_colpite_ = 0, scorte_nato_toccate_ = 0, esiti_ondate_ = 0;
    std::vector<std::array<int, 2>> scorte_nato_a_, scorte_nato_b_;
    std::vector<int> coppie_nato_;
    struct RepartoProva101 {
        std::string sistema;
        double lat = 0, lon = 0;
    };
    std::vector<RepartoProva101> reparti_prova_101_;
    std::vector<int> ondate_colpite_id_;
    void fronte_azzera_101();
    void disturbo_passo_101();
    std::vector<Radar*> radar_del_teatro_101();
    void nato_ondate_passo_101(double dt, bool con_cielo);
    void esiti_ondata_101();
    void esito_ondata_101(int id, const EventoNato& e, const DatiArma* d, bool proietto);
    // 0.97
    Avversario097 avv_;
    DatiAvversario dati_avv_;
    bool avv_letti_ = false;
    std::vector<SitoPace> siti_hawk_;
    struct RepartoNato097 {
        std::string nome, sistema;
        double x = 0.0, y = 0.0;
    };
    std::vector<RepartoNato097> reparti_097_;
    std::vector<Istanza> esche_istanze_;   // il disegno delle esche: i modelli della batteria, spostati
    MondoMissione mondo_missione_;         // 1.5.0
    void leggi_avversario();
    Avversario097 calcola_avversario() const;
    void prepara_esche();
    std::vector<std::string> hanno_sparato_;
    std::optional<std::array<double, 2>> posto_piano(double x, double y, double da_m, double a_m, double verso_gradi, double apertura_gradi, std::uint64_t seme) const;
    int macchina_ = 0;
    std::vector<std::array<double, 2>> fuori_prima_;
    struct Fuoco {
        double x, y, z, fine_s;
    };
    std::vector<Fuoco> fuochi_;
    void prepara_strutture();
    // 1.16.0 (regola lotti_122): quali oggetti dei lotti ci sono in questo volo. È l'unico punto che lo decide: dipende solo da regola, versione del mondo,
    // gradino, giorno e ora del decollo, seme del teatro e stato di prima, e si rifà ogni volta che uno di questi si imposta, finché non si vola. Dal primo
    // passo non cambia più
    void scegli_lotti();
    void passo_armi(const ComandiBanco& c, double dt);
    void esiti_difesa();
    void annota(const std::string& riga);
    // 0.84.3: lo stesso, con le righe corte per l'HUD (una o due, di sedici lettere): il registro tiene la frase intera
    void annota(const std::string& riga, std::vector<std::string> breve);
    void disegna_indice_sgancio(Tela& t, const Camera& cam, const Rettangolo& r, const SituazioneAttacco& o);
    double attesa_baie() const;                     // quanto passa, premendo adesso, prima che la bomba parta
    struct SuoloPrevisto {
        double gamma, nz_min, nz_max;
    };
    SuoloPrevisto suolo_previsto(double x, double y, double z, double ex, double ey, double vh) const;   // quel che il SAU chiederebbe da lì, seguendo il suolo
    double simula_sgancio(bool a_t12, bool& perso, double arretra_m = 0.0) const;   // a quanti metri dal punto cadrebbe; perso: la torretta non lo tiene
    void calcola_consenso() const;
    void disegna_obiettivo(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a, const SituazioneAttacco& o);

    Palette pal_;
    Colormap luce_, nebbia_;
    Palette pal_giorno_, pal_crepuscolo_, pal_notte_;
    Colormap nebbia_giorno_, nebbia_crepuscolo_, nebbia_notte_;
    enum class Luce { giorno, crepuscolo, notte };
    Luce luce_ora_ = Luce::giorno;
    void cambia_luce(Luce l);
    void luce_diurna();
    double lux_ = 46300.0, sole_el_ = 30.0;
    bool notte_ = false;
    Canale canale_ = Canale::tv;
    int cielo_giorno_ = -1;
    double cielo_ora_ = 0.0, cielo_ora0_ = 0.0, cielo_lat_ = 0.0, cielo_lon_ = 0.0, e_luna_ = 0.0;
    void aggiorna_cielo(double ore);
    void luce_notte(double lux, double e_luna, Illuminazione& il) const;
    void passo_notte(double dt);
    void riflessi_tettuccio(Tela& t, const Rettangolo& mondo);
    void ruote_passo(const ComandiBanco& c, double dt);   // nodo 59: quel che le ruote sentono, prima del passo dell'aereo
    double gamba_m() const;   // la ruota sotto il baricentro, gamba tutta fuori
    void ruote_dopo();                                     // e quel che è successo, dopo
    void filtro_vista(double prua, double becc, double rollio);               // la visiera e il Sole negli occhi: sulla palette, solo disegno
    void bordo_casco(Tela& t, const Rettangolo& m) const;
    void guida_passo(const ComandiBanco& c);
    void paracadute_passo(const ComandiBanco& c, double dt);
    void guida_prossima();
    void suono_a(const char* id, double x, double y, double z, double vicino_m, double guadagno);   // nodo 62: col posto da cui viene
    void mondo_che_si_sente();
    std::vector<std::pair<double, EventoSuono>> suoni_in_viaggio_;
    double mondo_jet_ = 0.0, mondo_rotore_ = 0.0, mondo_cingoli_ = 0.0, mondo_sirena_ = 0.0;
    bool mach_prima_ = false;
    void scarico_passo(const ComandiBanco& c, double dt);
    void eiezione_passo(const ComandiBanco& c, double dt);
    void pancia_primo_contatto();
    void acqua_primo_contatto();
    void acqua_passo(double dt);
    Eiezione eiezione_;
    double eiezione_armata_s_ = -10.0, fuori_h_ = 0.0, fuori_soglia_ = 1.0, strada_s_ = -10.0;
    int pancia_classe_ = -1, acqua_classe_ = -1;
    double galleggia_s_ = 0.0;
    bool affondato_ = false, pilota_in_acqua_ = false;
    bool meteo_imposto_ = false;   // imposta_meteo: il cielo non si rifà dal teatro
    std::unique_ptr<Modello> mod_ricerca_[2];   // Mi-8 da noi, UH-1 da loro
    bool fuoco_pancia_ = false, pilota_ferito_ = false, scarico_ = false, scafo_prima_ = false, su_strada_ = false, ala_colpita_ = false;
    std::unique_ptr<Modello> mod_sedile_, mod_vela_;
    double suolo_ruote(double x, double y) const;
    std::vector<PistaGuida> piste_guida() const;
    GuidaAtterraggio guida_;
    int guida_scelta_ = -1, parac_stato_ = 0;              // paracadute: 0 riposto, 1 apre, 2 aperto, 3 via
    double parac_t_ = 0.0, parac_f_ = 0.0, contatto_ms_ = 0.0, contatto_m_ = 0.0, auth_guida_s_ = -1.0;
    std::array<double, 3> freno_t_{15.0, 15.0, 15.0}, cerchio_t_{15.0, 15.0, 15.0}, gomma_oltre_s_{0.0, 0.0, 0.0};
    std::array<bool, 3> gomma_giu_{false, false, false};
    bool fermo_detto_ = false, decollato_ = false, rientro_atteso_ = false, rientro_detto_ = false, marker_prima_ = false;
    int marker_ = 0;
    void corpo_passo(double dt);                           // i g, la cabina, l'ossigeno, la testa, gli occhi al buio, la visiera
    void vista_stretta(Tela& t) const;                     // quel che resta da vedere
    void graffi_vetro(Tela& t, const Rettangolo& m) const; // col Sole si accendono
    void visiera_appannata_disegna(Tela& t, const Rettangolo& m) const;
    bool o2_passa() const;
    Fisiologia corpo_;
    double cabina_z_ = 0.0, o2_bar_ = 120.0, testa_destra_ = 0.0, testa_giu_ = 0.0, adatt_ = 1.0, nebbia_visiera_ = 0.0, cloche_lx_ = 0.0, cloche_ly_ = 0.0, pedale_l_ = 0.0;
    bool testa_pronta_ = false;
    bool parte_a_terra_ = false, freno_stazionamento_ = false, a_terra_prima_ = false, torre_verde_ = false, senza_verde_ = false, coda_toccata_ = false, ala_a_terra_ = false;
    double carburante_terra_ = 7000.0;
    bool visiera_giu_ = false, viso_ = false;
    double visiera_pos_ = 0.0, abbaglio_ = 0.0, sole_passa_ = 1.0;
    Palette pal_viso_;
    void carta_al_buio(Tela& t, const Rettangolo& r) const;
    void disegna_termico(Tela& t, const Rettangolo& r, const Camera& cam);
    void pioggia_sul_vetro(Tela& t, const Rettangolo& mondo) const;
    Meteo meteo_dati_;
    StatoMeteo meteo_ora_;
    CampoPioggia campo_pioggia_;
    double ghiaccio_mm_ = 0.0, scia_s_ = 0.0, turbolenza_base_ = 0.0, prossimo_lampo_s_ = 0.0;
    bool in_scia_ = false, foschia_laser_ = false, dentro_cella_ = false, tempo_pronto_ = false;
    std::vector<std::unique_ptr<Modello>> modelli_celle_;
    std::vector<Istanza> istanze_celle_;
    void passo_tempo(double dt);       // il tempo sull'aereo: vento, ghiaccio, scia, cella (volo_tempo.cpp)
    // Il radar meteorologico (volo_radar_meteo.cpp, dossier 22)
    enum class RmModo { gotov, meteo, rid, kontur, zemlia, snos };
    static constexpr int RM_RAGGI = 91, RM_TACCHE = 64;
    RmModo rm_modo_ = RmModo::gotov;
    int rm_scala_ = 1, rm_verso_ = 1;
    double rm_tilt_ = 2.0, rm_az_ = 0.0;
    bool rm_stretto_ = false;
    std::array<std::array<std::uint8_t, RM_TACCHE>, RM_RAGGI> rm_eco_{};
    void passo_radar_meteo(double dt);
    void scandisci_radar_meteo(int az);
    void tasto_radar_meteo(int tasto);
    void prepara_tempo();              // dopo un cambio di cielo: pioggia sui radar e celle da disegnare
    std::string regime_fisso_ = "tavola5", regime_termico_;
    bool vento_076_ = false;
    bool nube_mira_ = false, ir_nero_caldo_ = false;
    int punto_preso_ = -1;
    bool punto_mosso_ = false;
    int sportello_modo_ = 0;
    double sportello_ = 0.0;
    Sonda sonda_;                  // nodo 90
    bool rif_si_ = false;
    double rif_ora_s_ = 0.0, rif_quota_m_ = 0.0, rif_kmh_ = 0.0, rif_kg_ = 0.0;
    // 0.91 (regola rifornimento_091)
    bool cis_si_ = false, cis_radio_ = false, app_fissati_ = false, appuntamento_acceso_ = false;
    int cis_luci_ = 0, frasi_rif_ = 0, tasti_emessi_ = 0, cis_parlato_ = 0;
    double cis_finestra_s_ = 0.0, cherosene_vetro_s_ = 0.0, t_aggancio_ = -1.0, t_distacco_ = -1.0;
    std::vector<std::string> frasi_dette_;
    void appuntamento_passo(double t);              // i tempi degli ordini dell'appuntamento, dal calendario (volo_appuntamento.cpp)
    bool radio_rifornimento(double t);             // il tasto vicino alla cisterna: la frase del momento; vero se ha parlato
    void cisterna_dice(const std::string& testo, const std::vector<std::string>& breve);   // la cisterna in modo normale: una frase composta, se si sente
    int cis_stato_prima_ = 0;
    void cherosene_sul_vetro(Tela& t, const Rettangolo& mondo) const;   // solo disegno
    // per gli osservatori di notte: le luci della cisterna attorno al Prizrak quando le sta dietro (entro 200 m), come area per luci_bordo della
    // difesa: tutte 2000 m², minime 200, spente salvo il contenitore 50 (STIMA, le stesse misure delle luci del Prizrak)
    double luci_vicino_cisterna() const;
    bool parabrezza_incrinato_ = false;   // 0.91: l'urto col cestello arrivato al parabrezza (solo disegno: le crepe)
    bool faro_sonda_ = false;
    void passo_sonda(const ComandiBanco& c, double dt);
    // 0.90.1 (regola rifornimento_0901)
    Cestello cestello_;
    bool cestello_carico_ = false, cestello_azzerato_ = false;
    double dritto_cisterna(int volo, double t_s) const;   // i secondi di tratto dritto che la cisterna ha davanti, dal suo piano
    void passo_cestello(double dt);
    void disegna_cestello(Tela& t, const Camera& cam);
    std::unique_ptr<Modello> mod_cestello_;   // 0.90.1: tubo e cestello, rifatti a ogni disegno dallo stato (solo disegno)
    static constexpr double SPORTELLO_S = 0.4;   // STIMA: nessun dato
    int luce_rossa_ = 0;
    int luci_nav_ = 0, uv_ = 2;    // le manopole del pannello LUCI: spente, deboli, forti; ultravioletto da 0 a 3
    bool luci_formazione_ = false;
    double appannato_ = 0.0, pelle_c_ = 1e9;   // il vetro e la temperatura della pelle, che insegue l'aria (dossier 07 §7.5)
    void vetro_appannato(Tela& t, const Rettangolo& mondo) const;
    mutable std::vector<Bruciatura> bruciature_;
    mutable double abbaglio_fine_s_ = -1.0;
    std::vector<Istanza> scaldate(const std::vector<Istanza>& v, ModelloTermico::Materiale m, double caldo, double caldo_relitto) const;
    double temperatura_suolo(int classe) const;
    static double caldo_del_sito(const Istanza& i);
    std::array<double, 32> y_livello_{};
    ModelloTermico termico_;
    ResaTermica termica_ora_;
    bool ir_acceso_ = false, ir_guasto_ = false;
    double ir_freddo_s_ = 0.0, ir_bombola_s_ = 1500.0, ir_uso_s_ = 0.0;
    std::int64_t lampada_spenta_passo_ = -1000000;
    std::vector<Bengala> bengala_;
    struct AllarmeBengala {
        double x = 0.0, y = 0.0, prossimo_s = 0.0;
        int rimasti = 0;
    };
    std::vector<AllarmeBengala> allarmi_bengala_;
    Illuminazione il_giorno_;
    struct ParametriLuce {
        double log_buio = -3.7, log_chiaro = -0.6, vis_buio = 6000.0, vis_chiaro = 16000.0;
        double ld_max = 100.0, albedo = 0.2;
        double bl_portata_chiaro = 0.7, bl_portata_stelle = 0.3, bl_portata_buio = 0.1;
        double ir_campo = 3.0, ir_campo_v = 2.0, ir_righe = 64.0, ir_righe_min = 3.0, ir_raffreddamento = 300.0, ir_bombola = 1500.0, ir_uso_max = 240.0, ir_pausa = 120.0, ir_guasto_sortita = 0.10;
        double ir_beta_km = 0.2, ir_pieno_k = 5.0, ir_netd_k = 0.4;
        double bengala_cd = 1.0e6, bengala_s = 120.0, bengala_discesa = 5.0, bengala_quota = 600.0, bengala_ritardo = 45.0, bengala_ritmo = 60.0, bengala_raggio = 5000.0;
        int bengala_quanti = 6;
        std::array<std::array<double, 4>, 12> clima{};
        double ecl_massimo = 19.3, ecl_totale = 1.23, ecl_parziale = 3.6, ecl_resta = 0.002;
        double tv_pieno = 50.0, tv_cieco = 1.0, bl_troppa = 100.0, bl_pieno = 0.25, bl_minimo = 0.25, bl_largo = 7.3, bl_stretto = 3.65, canopy = 0.75;
        int citta_resta = 3;
    } pl_;
    PosizioneLuna luna_{};
    bool eclissi_ = false;
    // le luci a terra: per voce del catalogo, una volta sola
    struct GruppoLuci {
        int luogo = -1;
        double x = 0.0, y = 0.0, raggio = 0.0;
        bool militare = false, sosna = false;
        double ux = 0.0, uy = 0.0;                 // la pista: per sapere di quale testata è la soglia
        std::vector<LucePunto> punti;
        std::vector<LucePunto> testata[2];         // le due soglie: verde per chi arriva, rossa in fondo
    };
    std::vector<GruppoLuci> luci_gruppi_;
    void prepara_luci();
    std::vector<LucePunto> luci_ora_;
    struct Lampo {
        double x, y, z, fine_s, raggio, livello;
    };
    mutable std::vector<Lampo> lampi_;
    void lampo(double x, double y, double z, double raggio, double livello, double durata);
    void luci_della_scena();
    void disegna_mondo_dietro_vetro(Tela& t, const Camera& cam);
    Carattere a14_, b10_, b7_, fosforo_;
    Cockpit cockpit_;
    std::string vista_ = "frontale";
    int inquadratura_ = 0;
    std::array<double, 3> soggetto_{}, camera_prova_{};   // la vista di prova sul soggetto (0.82.1): solo disegno
    double soggetto_m_ = 0.0;
    std::unique_ptr<Modello> mod_prizrak_, mod_kab_, mod_mim_;   // data/modelli/, se ci sono
    std::unique_ptr<Modello> mod_sonda_;   // 0.90: le sole parti della sonda e del suo sportello, per vederle dalla cabina (il resto del Prizrak lì non si disegna)
    void disegna_sonda_dalla_cabina(Tela& t, const Camera& cam);
    std::shared_ptr<Terreno> terreno_possesso_;   // la griglia è di tutti, i crateri di questo volo
    const Terreno& terreno_;
    std::shared_ptr<const Luoghi> luoghi_;
    MondoDelVolo mondo_;                       // abitati, oggetti e strade, coi lotti di questo volo (1.16.0)
    Popolamento::Scena scena_mondo_;
    // Il traffico aereo (nodo 48): solo da vedere, come le strade. Si carica al primo disegno
    std::unique_ptr<CalendarioAereo> calendario_;
    bool calendario_provato_ = false;
    std::optional<ConfineInterno> confine_;   // il confine interno, per sapere dove scoppia una bomba (0.73.1); si legge al primo scoppio
    LatoColpo lato_colpo(double x, double y);
    std::string regime_calendario_;   // il regime fissato con cui è stato fatto il calendario
    std::vector<std::unique_ptr<Modello>> modelli_voli_;   // uno per tipo, al primo che si vede
    std::unique_ptr<Modello> modello_carrello_;            // 0.84.1: il carrello abbassato d'un caccia, per la serie 3 (solo disegno)
    std::vector<Istanza> voli_istanze_;
    std::vector<PuntinoMondo> voli_puntini_;
    std::vector<LucePunto> voli_luci_;
    void voli_nel_cielo(const Camera& cam, double temperatura);
    // I voli nei radar (nodo 49): da qui il cielo entra nella simulazione. Dipende solo da seme, giorno, ora e regole, come il calendario
    std::vector<FirmaRadar> firme_voli_;
    std::vector<BersaglioRadar> bersagli_cielo_;   // il Prizrak, poi i voli
    std::vector<PianoDepositato> piani_cielo_;
    std::vector<std::unique_ptr<Radar>> radar_civili_;
    std::vector<Awacs> awacs_;
    std::vector<OrbitaAwacs> orbite_awacs_;
    std::string radar_awacs_ = "apy2";
    bool awacs_letti_ = false;
    void leggi_awacs();
    void awacs_passo(double t, double dt, bool nel_cielo);
    std::vector<const Radar*> radar_awacs_accesi() const;
    bool orbita_attiva(const OrbitaAwacs& o) const;
    struct CentroCielo {   // un quadro, i suoi radar e chi lo guarda
        QuadroRadar quadro;
        std::vector<const Radar*> radar;
        Controllore controllore;
        bool est;
    };
    std::vector<std::unique_ptr<CentroCielo>> centri_;   // il primo è il centro NATO della difesa
    std::vector<FattoCielo> fatti_cielo_;
    NomiVoli nomi_voli_;                  // 0.94: data/traffico_aereo/nomi_inventati.toml
    DatiSegniCivili segni_civili_;        // 0.94: data/traffico_aereo/segni_civili.toml
    CoincidenzaRapporti coincidenze_;     // 0.94: i rapporti degli equipaggi e i segni del Prizrak (fuori dall'impronta, come le prove)
    std::vector<int> spo_meteo_uditi_;    // 0.94: i voli il cui radar meteo l'SPO-15 sentiva l'ultima volta (solo per il suono)
    bool calendario_toccato_ = false;                     // deviazioni: al prossimo volo si rifà
    bool prepara_calendario();
    bool cielo_passo();          // prepara chi c'è nel cielo; falso se non c'è traffico
    void quadri_passo(double t, double dt);
    // La radio (nodo 52, volo_radio.cpp): il mondo parla, il Prizrak ascolta
    struct SentitaRadio {
        std::uint64_t numero = 0;
        std::string testo;
        double t0 = 0, t1 = 0, t_perso = -1.0, perdita_db = 0, voce = 130.0;
        int canale = -1;
        bool da_terra = false, soccorso = false, doppia = false;
        Ricezione::Stato stato = Ricezione::Stato::piena;
        // per il goniometro: chi parla, e l'errore di questa rilevazione
        int volo = -1;
        double x = 0, y = 0, z = 0, errore_gradi = 0;
        bool dati = false;   // arriva dal collegamento dati: si legge e non si sente, e non ha direzione
        std::shared_ptr<const std::vector<float>> parlato;   // la voce vera; vuota: il borbottio
    };
    // L'autenticazione (nodo 57): chi chiede e che cosa si risponde. Le ruote stanno in posizioni_
    Autenticazione auth_;
    bool blocco_aperto_ = false, carta_data_ = false;
    int blocco_foglio_ = 0;
    std::array<bool, 27> spunte_{};
    CartaDelGiorno carta_missione_;
    int auth_giorno_ = -2;
    struct ViaSicura {
        std::string nome;
        std::vector<std::array<double, 2>> punti;
        double largo = 8000.0, quota_max = 2000.0;
    };
    std::vector<ViaSicura> vie_sicure_;
    void carica_vie_sicure();
    std::vector<std::vector<std::array<double, 2>>> corridoi_;
    double corridoio_largo_m_ = 15000.0, corridoio_fino_s_ = 1e18;
    int codice_ruote() const;
    // Il messaggio che cambia il codice in volo, e chi non l'ha sentito resta col vecchio. Il rollio d'ala per chi viene a vedere. Il rigore del giorno
    int codice_noto_ = 0;
    double auth_cambio_t_ = -1.0;
    bool auth_cambiato_ = false, auth_cambio_preso_ = false;
    bool esercitazione_est() const;
    void auth_rigore();
    void auth_messaggio(double t);
    void auth_rollio(double t);
    // 0.84.1
    GestiPilota gesti_;
    std::vector<RigaVerbale> verbale_note_;
    std::vector<Osservato> osservati_;
    bool torre_vista_ = false, terra_sa_ = true, terra_sa_fatto_ = false, piste_date_ = false;
    void segnali_passo(double t);
    // 0.84.2 (regola segnali_0842): l'ultimo segnale dato con le luci a chi sta intercettando (2 «non posso», 3 «emergenza»); la frase per
    // radio da passare ai caccia in questo passo e quelle già dette; le serie 1 fatte dal Prizrak ad altri aerei
    int segnale_dato_ = 0, radio_soccorso_ = 0, radio_dette_ = 0;
    // 0.84.3 (regola radio_0843): la frase che il tasto 5 direbbe adesso su 121,5 (1 WILCO, 2 CAN NOT, 3 MAYDAY: mai 0, MAYDAY si può dire da
    // soli); se al passo prima c'era un intercettore accanto (quando arriva o se ne va, le frasi dette si possono ridire)
    int frase_soccorso() const;
    bool accanto_prima_ = false;
    double visibilita_prova_m_ = -1.0;   // per le prove: la visibilità con cui guardano i caccia
    std::vector<Serie1Data> serie1_date_;
    bool risposta_soccorso(double t_s, double t);
    void serie1_del_prizrak(double t);
    void serie1_risposte(double t);
    void osserva_passo(double t);
    void auth_scrivi(const std::string& testo);
    bool in_corridoio() const;
    double ora_del_giorno() const { return cielo_ora0_ + static_cast<double>(passi_) / 216000.0; }
    void auth_prepara();
    void auth_passo(double t);
    void auth_lampo(double t);
    void disegna_autenticazione(Tela& t, const Rettangolo& r) const;
    void disegna_blocco(Tela& t) const;
    void pagina_conf();
    // I suoni di una volta, fino a quando la piattaforma li chiede. E che cosa si muove adesso, per suonare quando comincia
    std::vector<EventoSuono> suoni_attesi_;
    std::vector<int> spo_uditi_;             // l'SPO-15 in cuffia (0.72.4): i radar che sentiva l'ultima volta, e quando ripete il tono d'aggancio
    std::uint64_t spo_tono_passo_ = 0;
    bool gamba_muove_ = false;
    double flap_prima_ = 0.0, freno_prima_ = 0.0;
    bool flap_fermo_ = true, freno_fermo_ = true;
    int sistemi_colpi_prima_ = 0;
    void suono(const char* id, double guadagno = 1.0, double altezza = 1.0) {
        if (suoni_attesi_.size() < 32) suoni_attesi_.push_back({id, guadagno, altezza});
    }
    void suoni_passo();
    // La struttura (nodo 58; dossier 27). Stadi per zona, carico contro resistenza, sintomi
    Struttura struttura_;
    double struttura_fatica_ = 0.0;     // l'età di questa macchina, dalla flotta
    std::string struttura_eredita_;     // e i suoi rappezzi
    bool conf_struttura_ = false;       // la pagina CONF mostra le zone
    int struttura_schegge_ = 0;
    void struttura_passo(double dt);
    // Quel che si stacca cade davvero, e a terra è una prova per chi ci sta sotto
    struct Detrito {
        double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, v_finale = 40.0;
        bool a_terra = false, grande = false;
        int numero = 0;
    };
    std::vector<Detrito> detriti_;
    int detriti_contati_ = 0;
    std::unique_ptr<Modello> mod_detrito_;
    void lascia_pezzo(double kg, bool grande);
    void detriti_passo(double dt);
    void fumo_passo();
    void struttura_colpi(int quanti);
    void angoli_prizrak(Istanza& io) const;
    // Flap, aerofreno e carrello (nodo 56): le forze nel modello di volo, le leve qui
    Configurazione conf_;
    int flap_tacca_ = 0;
    bool freno_fisso_ = false;     // col clic sul tasto: resta aperto finché non si riclicca
    int conf_schegge_ = 0;
    void passo_configurazione(const ComandiBanco& c, double dt);
    void configurazione_colpi(int quanti);
    unsigned firma_configurazione() const;
    int auth_righe_ = 0;
    int gon_modo_ = 2;   // 0 spento, 1 il rilevamento, 2 anche la cornice su chi si può vedere
    void disegna_goniometro(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a) const;
    std::unique_ptr<EtereRadio> etere_;
    bool etere_provato_ = false;
    std::deque<SentitaRadio> sentite_;
    std::vector<double> appelli_;
    int sentite_n_ = 0, sentite_soccorso_ = 0;
    void etere_prepara();
    void etere_passo(double t_s, double t);
    void radio_ascolta(double t_s);
    void radio_tasto(double t_s, double t);
    void radio_colpi(int quanti);   // una scheggia nella radio: con la sua estrazione, che non tocca le altre
    int radio_guasto_ = 0, radio_schegge_ = 0;   // 0 sana, 1 sporca, 2 muta
    void appello_previsto(double t);
    std::string testo_sentito(const SentitaRadio& s, double t_s) const;
    void disegna_striscia_radio(Tela& t, int x, int y, int w) const;
    // 0.96 (D80): il replay disegna la sua barra in alto, alta tanto: la striscia della radio scende sotto. Solo disegno; 0 in volo
public:
    void testata_replay(int px) { testata_px_ = px; }
private:
    int testata_px_ = 0;
    void pagina_radio_vhf(int y);
    void caduti_passo();
    std::vector<Istanza> foto_io_;
    static constexpr int CODICE_PAROL = 3000, IFF_GIUSTO = 017;   // il codice del giorno: quello con cui si parte. STIMA
    std::string nome_proprio_ = "PROPRIO";
    // nodo 88: gli ordini in volo, la lampada che annulla, la finestra di copertura
    bool eventi_accesi_ = false;
    EventiTeatro eventi_;
    DatiEventi dati_eventi_;
    std::vector<OrdineVolo> ordini_;
    double t_lampada_annullata_ = -1.0, fermo_da_ = -1.0, t_stacco_annullata_ = -1.0;
    bool annullata_ferma_ = false, copertura_a_terra_ = true, copertura_vista_ = false;
    std::vector<FattoCopertura> copertura_;
    std::uint64_t ordini_righe_ = 0;
    void ordini_passo(double t);
    void ordine_trasmetti(OrdineVolo& o, std::size_t quale, double t);
    void copertura_passo(double t);
    // nodo 89: il piano spento per ordine, la prova della difesa, chi ha visto il Prizrak, gli ordini legati all'aereo smarrito (volo_firma.cpp)
    struct PianoSpento {
        bool acceso = false;
        std::array<double, 2> ingresso{}, obiettivo{}, uscita{};
        double raggio_m = 5000.0;
        int fase = 0;               // 0 prima della prova, 1 la prova (il piano spento), 2 dopo l'uscita
        bool obiettivo_passato = false;
    };
    PianoSpento piano_spento_;
    void firma_passo(double t);
    void firma_avvistamento(double t, const std::string& chi, int genere, const std::string& come, double distanza_m);
    void firma_identificato(double t, const std::string& chi, const std::string& come);
    void firma_sparato(double t, const std::string& chi);
    void firma_arreso(double t, const std::string& come);
    bool firma_a_terra_ = true, firma_ordini_fissati_ = false;
    bool guerra_aperta_ = false, armi_ferme_ = false;
    std::optional<Gradino> gradino_;
    std::vector<std::array<double, 2>> zona_;           // 0.93: la zona delle operazioni del foglio, nel piano locale; vuota se non c'è
    int zona_qui_ = 0;                                  // 0.93: 0 non ancora guardato, 1 dentro, 2 fuori
    std::vector<std::pair<double, bool>> zona_passaggi_;
    Qualita qualita_nato_ = Qualita::di_linea, qualita_patto_ = Qualita::di_linea;
    mutable std::unique_ptr<DatiQualita> dati_qualita_;
    double risponditore_q_ = -1.0;   // 0.99 (regola forbici_099): il risponditore guasto delle ondate per la qualità del Patto; < 0 quello del file
    void applica_qualita();   // la qualità ai moduli che ci sono già: le catene, i caccia, i quadri, i controllori
    bool iff_acceso() const;
    std::map<std::string, std::unique_ptr<Modello>> modelli_sam_;
    RegistroProve prove_;
    std::size_t prove_letti_ = 0;
    double caccia_s_ = 0.0;   // quanto hanno volato per colpa tua, in secondi di aereo
    void prove_passo(double t);
    std::unique_ptr<ReazioneAerea> reazione_;
    bool reazione_provata_ = false;
    void reazione_passo(double t, double dt);
    void reazione_sospetti(double t);
    std::vector<Istanza> istanze_caccia_;
    std::unique_ptr<VoliVivi> voli_vivi_;
    std::unordered_set<int> avvistati_;
    PosaVolo posa_volo(int i, double t, bool liscia) const;   // dov'è davvero: dal piano, o dal suo stato se è vivo
    std::unordered_set<int> caduti_visti_;
    std::vector<Istanza> tutti_piazzali_, voli_piazzali_;
    std::unique_ptr<Modello> modello_piazzale_, modello_raccordo_;
    bool piazzali_pronti_ = false;
    void cielo_incontri(double dt);   // urto, quasi incontro e scia: geometria vera, nessun dado (dossier 23 §6.11–6.12, §8.4)
public:
    // 0.90 (docs/11 §6.3): l'urto con la cisterna per volumi. La cisterna come poche scatole (fusoliera, ali, deriva, piani di coda, contenitore,
    // dal modello del Su-24M), il Prizrak come sfere lungo la fusoliera, le ali e le derive; vero se una sfera tocca una scatola. p: la posa
    // della cisterna (l'origine del suo modello). Pubblica per le prove
    bool urto_cisterna(const PosaVolo& p) const;
    bool urto_cisterna_in(const std::array<double, 3>& prizrak, double prua, double becc, double rollio, const PosaVolo& p) const;
private:
    std::unordered_set<int> incontri_visti_, scie_sentite_;
    std::string collisione_con_;
    Popolamento::Danni danni_mondo_;           // in questo volo; le parti investite si sommano colpo dopo colpo
    std::vector<DatiReparto> reparti_foglio_;  // 0.104: le difese che il foglio mette sul bersaglio (regola sickels_104)
    std::map<std::uint64_t, double> parti_mondo_;
    std::vector<const Ostacolo*> abbattuti_;   // quel che non si urta più
    DanniCorpi danni_corpi_;
    std::vector<Popolamento::CorpoVicino> vicini_mondo_;
    std::vector<Popolamento::Veicolo> veicoli_mondo_;
    std::unordered_set<std::uint64_t> morti_traffico_;
    std::vector<Istanza> relitti_traffico_;
    Popolamento::Traffico traffico_ora() const;
    // Il danno avanzato (volo_danni.cpp; dossier 16 §2.7, §5.9, §6.1)
    struct IncendioMondo {
        std::uint32_t blocco = 0, indice = 0;
        double x = 0, y = 0, z = 0, fine_s = 0;
        double massa_kg = 0.0;
    };
    struct Secondario {
        double t = 0, x = 0, y = 0, z = 0, kg = 0, ritmo = 10;
        int rimasti = 0;
        bool processo = false;     // dal nodo 74: il tempo lo dà il processo unico, non il ritmo
        ProcessoSecondario p;
    };
    // Il nodo 74 (volo_effetti.cpp): sagome, fuoco dei campi, stato dei componenti dei corpi del mondo colpiti
    Sagome sagome_;
    DatiFuoco dati_fuoco_;
    std::map<std::uint64_t, std::vector<StatoComponente>> componenti_mondo_;
    std::uint64_t seme_danni() const;
    void aggiungi_secondario(GenereSecondario genere, std::uint64_t id, double x, double y, double z, double kg, int scoppi, double tasso_min);
    void effetto_scoppio(const Testata& te, double x, double y, double z, Superficie su, bool in_aria);   // solo disegno
    void colpo_incendiario(double x, double y, double z, double kg, double vx, double vy);
    double velocita_fronte(int c, int r, int nc, int nr, double secco) const;   // Rothermel fra due celle, m/min
    void colpi_prizrak(const EsitoComponenti& e);   // le schegge del nodo 74 sui sistemi del Prizrak
    struct Soccorso {
        double x = 0, y = 0, z = 0, arrivo_s = 0;
        bool arrivato = false;
    };
    std::vector<IncendioMondo> incendi_mondo_;
    std::vector<Secondario> secondari_;
    std::vector<Soccorso> soccorsi_chiamati_;
    std::vector<Istanza> soccorsi_vivi_, macerie_;
    std::vector<std::array<float, 3>> crateri_;
    std::vector<SegnoSuolo> segni_suolo_;
    std::vector<std::unique_ptr<Modello>> modelli_macerie_;
    std::vector<Popolamento::CorpoVicino> vicini_fuoco_;
    Popolamento::Cadute cadute_;
    struct Caduta {
        std::uint64_t id = 0;
        double t0 = 0, durata = 1;
    };
    std::vector<Caduta> in_caduta_;
    std::vector<std::array<float, 2>> interruzioni_;
    std::vector<Istanza> labbri_, labbri_visti_;
    std::vector<ConcaSuolo> conche_;
    std::vector<std::unique_ptr<Modello>> modelli_labbri_;
    struct CellaFuoco {
        int c = 0, r = 0;
        double fine_s = 0;
    };
    std::vector<CellaFuoco> celle_fuoco_;
    std::map<std::uint64_t, char> celle_arse_;
    std::vector<Schermo> schermi_;
    int hangar_scoppiati_ = 0;
    std::uint64_t giri_fuoco_ = 0;
    bool carica_danni_ = false;
    void raccogli_schermi(double x, double y, double raggio);
    void interrompi_strada(double x, double y, double ora_h);
    void accendi_cella(int c, int r);
    void passo_fuoco_campi();
    void danno_hangar(const Popolamento::CorpoVicino& c, double W_kg, double dist);
    void passo_danni(double dt);
    void aggiungi_cratere(double x, double y, double diametro);
    void aggiungi_macerie(const Popolamento::CorpoVicino& c);
    void azzera_danni();
    bool brucia_gia(std::uint32_t blocco, std::uint32_t indice) const;
    void accendi_corpo(const Popolamento::CorpoVicino& c, double secondi);
    double uniforme_danni(std::uint64_t a, std::uint64_t b) const;
    int colpi_mondo_ = 0;
    ConteggioMondo conteggio_mondo_;
    void segna_corpo(std::uint32_t blocco, std::uint32_t indice, int stato);
    void mondo_sul_suolo(Tela& t, const Camera& cam, double visibilita, double temperatura);
    void mondo_modelli(Tela& t, const Camera& cam, double temperatura);
public:
    const CalendarioAereo* calendario_aereo() const { return calendario_.get(); }
    // Per le prove: quel volo viene colpito adesso
    bool prova_colpisci_volo(const std::string& nominativo) {
        if (!calendario_) return false;
        calendario_->colpito(nominativo, (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
        calendario_toccato_ = true;
        return true;
    }
    void armi_ferme(bool si) { armi_ferme_ = si; }   // in pace: la difesa non lancia finché non cade una bomba
    void guerra_aperta(bool si) { guerra_aperta_ = si, scegli_lotti(); }
    // 0.85 (regola conflitto_085): il gradino di conflitto di questo volo, da chi lo conosce (la missione). Senza, o a regola spenta, il livello
    // delle difese viene come prima dalla guerra e dalla tensione
    void gradino(std::optional<Gradino> g) { gradino_ = g, scegli_lotti(); }
    std::optional<Gradino> gradino() const { return gradino_; }   // la missione lo dice: i SAM non aspettano
    // 0.93 (regola zona_093): la zona delle operazioni della guerra limitata, dal foglio, nel piano locale. Vale solo in guerra limitata e a regola
    // accesa (zona_attiva); vuota: dappertutto il livello di fuori, come alla 0.92
    void zona_operazioni(std::vector<std::array<double, 2>> z) { zona_ = std::move(z); }
    // 0.92 (regola qualita_092; docs/10 §3.7): la qualità della NATO (scelta dal giocatore) e del Patto (dal foglio). Sposta soltanto dove cadono
    // i valori dentro le forbici già dichiarate (app/qualita.hpp). A regola spenta, e di serie, di linea: il motore di prima
    void qualita(Qualita nato, Qualita patto);
    Qualita qualita_nato() const { return qualita_nato_; }
    Qualita qualita_patto() const { return qualita_patto_; }
    // quella che vale davvero in questo volo (di linea a regola spenta), coi fattori del file
    QualitaParte parte_qualita(bool patto) const;
    const DatiQualita& dati_qualita() const;
    void iff_prova(int modo, int codice) { posizioni_["iff_modo"] = modo, iff_codice_ = codice; }
    const VoliVivi* voli_vivi() const { return voli_vivi_.get(); }
    // Le prove (nodo 54): quel che hanno in mano, a questo punto del volo. Compresi il rottame e i frammenti, se ci sono
    RegistroProve prove() const;
    EsitoProve esito_prove() const;
    ContestoProve contesto_prove() const;   // ciò che chi giudica le prove deve sapere del teatro e di questo volo
    // 0.86 (regola voto_086, app/giudizio.hpp): per il giudizio del volo. Bombe e missili lasciati armati, di ogni genere (il getto d'emergenza no);
    // da che parte del confine interno sta un punto (senza la carta: a ovest, come per le bombe)
    int armi_lasciate() const { return bombe_lanciate_; }
    bool a_est_del_confine(double x, double y) const;
    // per le prove: una KAB-500L nostra lasciata e arrivata in quel punto del suolo, armata. Scoppia come le altre (volo_effetti.cpp)
    void prova_bomba_a(double x, double y);
    RegistroProve& prove_prova() { return prove_; }
    const ReazioneAerea* reazione() const { return reazione_.get(); }
    ReazioneAerea* reazione_prova() { return reazione_.get(); }
    const EtereRadio* etere() const { return etere_.get(); }
    EtereRadio* etere_prova() { return etere_.get(); }
    int radio_preimpostato() const;
    bool radio_accesa() const;
    int radio_guasto() const { return radio_guasto_; }
    void radio_guasta_prova(int g) { radio_guasto_ = g; }
    bool radio_guardia() const;
    bool radio_silenzio() const;
    std::string radio_riga() const;
    SuonoRadio suono_radio() const override;
    void suoni(StatoSuoni& s) override;
    void annota_per_prova(const std::string& riga) { annota(riga); }
    // --- gli ordini in volo e gli eventi di teatro (nodo 88, regola eventi_088; volo_ordini.cpp, app/eventi_teatro.hpp) ---
    // Dalla scena, al decollo: gli eventi di questa sortita, i dati del comando e gli ordini che ne vengono. `acceso` falso (regola spenta, un
    // nastro di prima, l'addestramento): niente di tutto questo esiste, e il calendario è quello di prima
    void imposta_eventi(bool acceso, const EventiTeatro& e, const DatiEventi& d, std::vector<OrdineVolo> ordini);
    bool eventi_accesi() const { return eventi_accesi_; }
    const EventiTeatro& eventi_teatro() const { return eventi_; }
    const DatiEventi& dati_eventi() const { return dati_eventi_; }
    DatiEventi& dati_eventi_prova() { return dati_eventi_; }   // per le prove: una portata di vista diversa da quella del gioco
    const std::vector<OrdineVolo>& ordini_volo() const { return ordini_; }
    // Il tasto della radio (il 5 delle manette) con un ordine ricevuto e senza risposta: «ricevuto, eseguo», sul canale del comando. Vero se
    // ha risposto a un ordine
    bool ordine_risposta(double t);
    // La lampada della torre che annulla la sortita in testata pista (P19): quando si è accesa (−1 mai), se l'aereo ha staccato lo stesso,
    // e se è rimasto fermo quanto basta perché la sortita sia chiusa lì
    double t_lampada_annullata() const { return t_lampada_annullata_; }
    bool decollato_dopo_lampada() const { return t_lampada_annullata_ >= 0.0 && decollato_; }
    bool staccato_dopo_lampada() const { return t_stacco_annullata_ > t_lampada_annullata_ + 5.0 && t_lampada_annullata_ >= 0.0; }   // ha staccato a lampada già accesa da cinque secondi (PROPOSTA DI GIOCO: chi era in rotazione non si ferma più)
    bool annullata_ferma() const { return annullata_ferma_; }
    // La finestra di copertura (P20): i decolli e gli atterraggi alla Sosna, e chi guardava
    const std::vector<FattoCopertura>& copertura() const { return copertura_; }
    // Quando vola il reparto di copertura nel giorno del volo: coppie di secondi dalla mezzanotte. Vuoto: non vola, o non c'è un calendario
    std::vector<std::array<double, 2>> copertura_in_volo(int giorno_anno);
    double dalla_base_m() const;        // quanto dista l'aereo dalla pista della Sosna, in pianta
    // --- la firma messa alla prova (nodo 89, regola firma_089; volo_firma.cpp, docs/10 §5.1 P12 e P18). Letture e registri: niente di qui
    // tocca il volo, salvo il piano spento, che cambia ciò che protegge il Prizrak per la catena del Patto (protezione_patto) ---
    // Il piano spento per ordine (P12): dall'ingresso (a meno di `raggio_m` dal punto, o appena fuori dalla geometria del piano dopo il
    // decollo) fino all'uscita (a meno di `raggio_m` dal punto, dopo essere passati a 10 km dall'obiettivo) corridoio, finestra, zona della
    // base e vie sicure non proteggono. Spento (`acceso` falso) non c'è
    void imposta_piano_spento(bool acceso, std::array<double, 2> ingresso = {}, std::array<double, 2> obiettivo = {}, std::array<double, 2> uscita = {}, double raggio_m = 5000.0);
    bool piano_spento() const { return regole_.firma_089 && piano_spento_.acceso && piano_spento_.fase == 1; }
    int fase_piano_spento() const { return piano_spento_.acceso ? piano_spento_.fase : -1; }
    // Che cosa è successo durante la prova (il piano spento): chi ha tracciato, chi ha visto da vicino, chi ha sparato, la parola d'ordine.
    // I nomi sono in ordine di tempo, una volta ciascuno
    struct ProvaFirma {
        double t_inizio = -1.0, t_fine = -1.0;
        double t_tracciato = -1.0, t_identificato = -1.0, t_sparato = -1.0, t_arreso = -1.0, t_ordine = -1.0;
        std::vector<std::string> tracciato_da, identificato_da, sparato_da;
        std::string arreso_come, ordine_chi;
    };
    const ProvaFirma& prova_firma() const { return prova_firma_; }
    // Chi ha visto il Prizrak, con gli occhi o col radar, dalle battute che il volo ha già (il compito «non essere visto»). Il genere: 0 un
    // equipaggio civile, 1 un elicottero, 2 un caccia o un altro aereo militare, 3 un reparto a terra, 4 la base che si accende (un decollo o un
    // atterraggio alla Sosna visto da chi vola lì attorno). `t` in secondi dalla partenza
    struct Avvistamento {
        double t = 0.0;
        std::string chi;
        int genere = 0;
        std::string come;
        double distanza_m = 0.0;
    };
    const std::vector<Avvistamento>& avvistamenti() const { return avvistamenti_; }
    // L'aereo smarrito di questo volo, nei secondi della missione: quando passa il confine e quando sono tutti a terra a Nohra; −1 se non c'è
    std::array<double, 2> intervallo_smarrito() const;
    std::string marche_smarrito() const;   // «D-EKQW»; vuote se oggi non c'è
    // --- i compiti senza bombe (nodo 87, regola compiti_087; volo_compiti.cpp). Tutte letture, salvo la frase della stazione ---
    // I radar che il volo ha, coi nomi con cui un foglio li chiama: la difesa della slice, i radar dei centri, i reparti delle due parti, gli E-3
    struct RadarDelVolo {
        std::string nome;
        const Radar* radar = nullptr;
        bool est = false;            // dei nostri
        bool inseguimento = false;   // un radar di tiro: non ha battute a giri, tiene o non tiene
    };
    std::vector<RadarDelVolo> radar_del_volo() const;
    bool posto_del_radar(const std::string& pezzo_del_nome, double& x, double& y) const;   // il primo che ha quel pezzo nel nome
    bool iff_risponde() const;                        // il Parol' acceso: agli interrogatori dei nostri risponde
    std::vector<FuocoNato> fuoco_avversario() const;  // chi ha sparato al Prizrak dall'altra parte: senza i nostri (D67)
    std::vector<FuocoNato> fuoco_dei_nostri() const;
    double caccia_per_noi_s() const { return caccia_s_; }   // secondi di caccia in aria per una pratica aperta sul Prizrak, delle due parti
    // La stazione parla al pilota: la frase va nel registro e sul vetro, se la radio è accesa. Dice se è stata sentita
    bool radio_della_stazione(const std::string& frase);
    void cambia_blocco() { blocco_aperto_ = !blocco_aperto_; }
    void foglio_blocco(int f) { blocco_foglio_ = f; }
    void prova_pannello(const std::string& id, int posizione) { posizioni_[id] = posizione; }   // per le prove
    void lampo_per_prova(double x, double y, double raggio) { lampo(x, y, aereo_.stato().z, raggio, 1.0, 0.2); }
    bool lista_voce_fatta(int i) const;
    bool spunta(int i) const { return spunte_[static_cast<std::size_t>(i)]; }
    bool prova_clic_blocco(int x, int y);   // per le prove: un clic sinistro lì; dice se è del blocco
    void carta_missione(const CartaDelGiorno& c) { carta_missione_ = c, carta_data_ = true, auth_giorno_ = -2, auth_prepara(); }
    struct LineaCarta {
        std::string nome;
        const std::vector<std::array<double, 2>>* punti;
    };
    std::vector<LineaCarta> vie_sicure() const {
        std::vector<LineaCarta> o;
        for (const ViaSicura& v : vie_sicure_) o.push_back({v.nome, &v.punti});
        return o;
    }
    bool blocco_aperto() const { return blocco_aperto_; }
    void imposta_corridoi(std::vector<std::vector<std::array<double, 2>>> c, double fino_s) { corridoi_ = std::move(c), corridoio_fino_s_ = fino_s; }
    // 0.87: quanto è largo, per parte, il corridoio della sortita. Di serie 15 km; un compito senza bombe può dichiarare il suo poligono più largo
    static constexpr double CORRIDOIO_LARGO_M = 15000.0;
    void corridoio_largo(double m) { corridoio_largo_m_ = m; }
    const std::vector<std::vector<std::array<double, 2>>>& corridoi() const { return corridoi_; }
    const Autenticazione& autenticazione() const { return auth_; }
    Autenticazione& autenticazione() { return auth_; }   // per le prove
    void ruote_prova(int codice) {
        posizioni_["aut_1"] = codice / 1000 % 10, posizioni_["aut_2"] = codice / 100 % 10, posizioni_["aut_3"] = codice / 10 % 10, posizioni_["aut_4"] = codice % 10;
    }
    void auth_prova(double t, bool visto, bool corridoio, bool dubbio = false) { auth_prepara(), auth_.rigore(0.0, 1.0), auth_.passo(t, visto, corridoio, dubbio); }
    bool nel_corridoio() const { return in_corridoio(); }
    int codice_noto() const { return codice_noto_; }
    void radio_spenta_prova() { posizioni_["volume"] = 0; }
    bool esercitazione_oggi() const { return esercitazione_est(); }
    double cambio_codice_t() const { return auth_cambio_t_; }
    double ora_volo() const { return ora_del_giorno(); }
    void alla_velocita(double kmh) {   // per le istantanee
        const auto& s = aereo_.stato();
        aereo_.inizia(s.x, s.y, s.z, aereo_.prua(), kmh / 3.6, aereo_.carburante());
        volo_.manetta = aereo_.manetta_equilibrio();
    }
    const std::vector<EventoSuono>& suoni_in_coda() const { return suoni_attesi_; }
    const Struttura& struttura() const { return struttura_; }
    int detriti_in_volo() const { int n = 0; for (const Detrito& d : detriti_) n += !d.a_terra; return n; }
    int detriti_a_terra() const { return static_cast<int>(detriti_.size()) - detriti_in_volo(); }
    Struttura& struttura() { return struttura_; }   // per le prove: i colpi
    void struttura_regole();
    const Configurazione& configurazione() const { return conf_; }
    Configurazione& configurazione() { return conf_; }   // per le prove: i guasti
    int flap_tacca() const { return flap_tacca_; }
    bool carrello_leva_giu() const { return carrello_giu_; }
    const std::deque<SentitaRadio>& sentite() const { return sentite_; }
    // Il goniometro VHF: da dove viene quel che si sente adesso. Una direzione con il suo errore, niente quota né distanza. La cornice solo su chi è abbastanza vicino da vederlo guardando lì
    struct RilevamentoRadio {
        bool attivo = false, cornice = false;
        double gradi = 0, x = 0, y = 0, z = 0;
        std::string chi;
    };
    RilevamentoRadio rilevamento_radio() const;
    int modo_goniometro() const { return gon_modo_; }
    void modo_goniometro(int m) { gon_modo_ = m; }
    int sentite_n() const { return sentite_n_; }
    int sentite_soccorso() const { return sentite_soccorso_; }
    void radio_sintonia(int preimpostato) { posizioni_["canale"] = std::clamp(preimpostato, 0, 19); }   // per le prove
    void radio_leve(bool guardia, bool silenzio, int volume) { posizioni_["soccorso"] = guardia ? 1 : 0, posizioni_["silenzio"] = silenzio ? 1 : 0, posizioni_["volume"] = volume; }
    void prova_leva_soccorso(int posizione) { posizioni_["soccorso"] = posizione; }   // per le prove (0.84.3): 0 spento, 1 ascolto, 2 ascolto e trasmissione
    const QuadroRadar* quadro_militare() const { return centri_.empty() ? nullptr : &centri_.front()->quadro; }
    const QuadroRadar* quadro_civile() const { return centri_.size() < 2 ? nullptr : &centri_[1]->quadro; }
    int quanti_centri() const { return static_cast<int>(centri_.size()); }
    const QuadroRadar& quadro_del_centro(int i) const { return centri_[static_cast<std::size_t>(i)]->quadro; }
    const Controllore& controllore_del_centro(int i) const { return centri_[static_cast<std::size_t>(i)]->controllore; }
    const std::vector<FattoCielo>& fatti_cielo() const { return fatti_cielo_; }
    const std::string& collisione_con() const { return collisione_con_; }
    // --- 0.94 (regola civili_094; app/civili.hpp): i segni del civile e i voli anonimi ---
    // Un testo come lo si mostra: coi nomi inventati delle compagnie a regola accesa, com'è a regola spenta (i nastri di prima). Solo testo
    std::string mostra(const std::string& testo) const { return regole_.civili_094 ? nomi_voli_.mostra(testo) : testo; }
    const NomiVoli& nomi_voli() const { return nomi_voli_; }
    const DatiSegniCivili& segni_civili() const { return segni_civili_; }
    // I lampi del radar meteo dei voli civili sull'SPO-15, adesso (docs/09 E10). Per il disegno e il suono: non tocca lo stato. Vuoto a regola
    // spenta, senza calendario o con l'SPO-15 guasto
    std::vector<LampoMeteo> lampi_radar_meteo() const;
    // Il rapporto dell'equipaggio e la coincidenza (T4): i rapporti del volo, coincidenti o no
    const CoincidenzaRapporti& coincidenze() const { return coincidenze_; }
    // Le battute del Prizrak cadute sotto un'altra eco (T6): sui radar della difesa NATO, su quelli dei centri civili e dell'est, sugli E-3
    struct BattuteNascoste {
        int difesa = 0, centri_ovest = 0, centri_est = 0, awacs = 0;
        int tutte() const { return difesa + centri_ovest + centri_est + awacs; }
    };
    BattuteNascoste battute_nascoste() const;
    // L'orario civile del giorno, per il briefing (T5): un calendario fatto a parte col seme, il giorno e il gradino del volo, senza militari
    // e senza imprevisti. Non tocca lo stato del volo
    std::unique_ptr<CalendarioAereo> orario_civile(int giorno) const;
    const std::vector<std::unique_ptr<Radar>>& radar_civili() const { return radar_civili_; }
    // L'E-3 (nodo 72, app/volo_awacs.cpp): il radar che vola. In pace sta sull'E-3 del calendario; dall'allerta in su anche sulle orbite di
    // data/sensori/awacs.toml, che non hanno bisogno del calendario e ci sono anche in guerra. La traccia va al quadro NATO e al centro della difesa
    const std::vector<Awacs>& awacs() const { return awacs_; }
    std::vector<std::vector<std::array<double, 2>>> orbite_awacs() const;   // quelle che il comando conosce per questa sortita: per le carte
    std::vector<std::string> nomi_orbite_awacs() const;                      // e i loro nomi, nello stesso ordine
    int awacs_in_traccia() const;      // quanti E-3 hanno adesso il Prizrak in traccia
    // le orbite di data/sensori/awacs.toml in volo con quella tensione (e in guerra): per la carta del briefing, prima che il volo le accenda
    std::vector<std::vector<std::array<double, 2>>> orbite_awacs_a(double tensione, bool guerra);
    const Awacs* awacs_vicino() const; // quello in orbita più vicino al Prizrak; nessuno: nullptr
    const std::vector<BersaglioRadar>& bersagli_cielo() const { return bersagli_cielo_; }
    const std::vector<Istanza>& voli_visti() const { return voli_istanze_; }
    const std::vector<PuntinoMondo>& voli_lontani() const { return voli_puntini_; }
    const std::vector<LucePunto>& voli_luci() const { return voli_luci_; }
    // --- 0.95 (regola errore_095; app/errore.hpp): ogni arma può sbagliare ---
    bool errore_attivo() const { return regole_.errore_095; }
    const DatiErrore& dati_errore() const { return errore_; }
    // Gli aerei civili colpiti in questo volo, con la porta e il nesso. Lo sa solo il nostro comando: fuori dall'impronta, come le prove
    const std::vector<CivileColpito>& civili_colpiti() const { return civili_colpiti_; }
    // T8: il volo fuori corridoio del giorno, se c'è (indice nel calendario, −1 nessuno), e l'attribuzione d'una nostra traccia vicina
    int fuori_corridoio() const { return fuori_corridoio_; }
    double fuori_corridoio_ora() const { return fuori_t_s_; }   // quando esce, in secondi dalla mezzanotte
    const AttribuzioneFuori& attribuzione_fuori() const { return attribuzione_fuori_; }
    // T7: scoperti dentro la cella d'un aereo di linea (la prova d'una specie a parte): il primo, come si mostra; vuoto nessuno
    const std::string& in_ombra_di() const { return in_ombra_di_; }
    // Le porte 2 e 3 viste in questo volo (per il debriefing del comando e le prove): una riga per fatto
    const std::vector<std::string>& porte_viste() const { return porte_viste_; }
    // per le prove: un civile colpito come se fosse successo (il debriefing e il giudizio), e il calendario che lo dice
    void prova_civile_colpito(const CivileColpito& c) { civili_colpiti_.push_back(c); }
    // per le prove: il fuori corridoio del giorno a quell'ora (secondi dalla mezzanotte), invece che dal seme. Prima del primo passo
    void prova_fuori_corridoio(double ora_s) { fuori_prova_s_ = ora_s; }
    DatiErrore& dati_errore_prova() { return errore_; }   // per le prove: forzare una probabilità delle porte
    int gradino_errore() const;   // il gradino del volo per le tabelle delle porte: dal foglio, o dal livello delle difese
    // --- 0.96 (regola fascicolo_096; app/fascicolo.hpp, app/volo_fascicolo.cpp): il fascicolo e le missioni del sospetto ---
    // Chi prepara il volo dà i numeri, gli eventi del giorno nuovi, i voli dichiarati dal foglio (con l'ora assoluta), l'ora dell'incidente (in
    // secondi dalla mezzanotte, −1 nessuno; `del_foglio`: il volo che cade è il dichiarato col ruolo «incidente»), e quale dei dichiarati si segue
    // (−1 nessuno). A regola spenta niente di questo entra nel volo
    void imposta_fascicolo(const DatiFascicolo& d, const EventiFascicolo& e, std::vector<EventiCalendario::VoloDichiarato> voli, double incidente_ora_s, bool del_foglio, int incidente, int scorta) {
        fascicolo_ = d, eventi_096_ = e, dichiarati_ = std::move(voli), incidente_ora_s_ = incidente_ora_s, incidente_del_foglio_ = del_foglio, dichiarato_incidente_ = incidente, dichiarato_scorta_ = scorta;
    }
    bool fascicolo_attivo() const { return regole_.fascicolo_096; }
    const DatiFascicolo& dati_fascicolo() const { return fascicolo_; }
    const EventiFascicolo& eventi_096() const { return eventi_096_; }
    // T11: l'incidente di questo volo, se c'è stato mentre si volava; ciò che l'inchiesta mette accanto all'ora dell'urto
    struct Incidente {
        bool c_e = false, del_foglio = false, patto = true;
        std::string chi;                 // come si mostra
        double t = -1.0;                 // secondi dalla partenza
        double x = 0.0, y = 0.0;         // dove cade
        double distanza_m = -1.0;        // il Prizrak dal luogo, all'ora dell'urto
    };
    const Incidente& incidente() const { return incidente_; }
    const std::vector<FattoAccanto>& accanto() const { return accanto_; }
    // T13: il volo seguito, e ciò che se ne riferisce
    struct Scorta {
        bool c_e = false;
        std::string chi;
        double seguito_s = 0.0;
        bool seguita = false;            // adesso: l'IRST lo tiene, fra le distanze dichiarate
        double distanza_m = -1.0;        // adesso, −1 se non è in aria
        double t_cella = -1.0, t_minaccia = -1.0, minaccia_acc_s = 0.0;
        std::string cella_chi, minaccia_chi;
        std::vector<std::string> avvicinati;
    };
    const Scorta& scorta() const { return scorta_; }
    bool scorta_seguita() const { return scorta_.seguita; }
    bool posa_scorta(PosaVolo& p) const;   // dov'è adesso il volo da seguire: per il pilota di prova. Falso se non c'è o non è in aria
    // per le prove: un fatto accanto all'ora dell'urto come se fosse successo
    void prova_accanto(const FattoAccanto& a) { accanto_.push_back(a); }
private:
    // --- 0.96 ---
    DatiFascicolo fascicolo_;
    EventiFascicolo eventi_096_;
    std::vector<EventiCalendario::VoloDichiarato> dichiarati_;
    double incidente_ora_s_ = -1.0;
    bool incidente_del_foglio_ = false;
    int dichiarato_incidente_ = -1, dichiarato_scorta_ = -1;
    Incidente incidente_;
    std::vector<FattoAccanto> accanto_;
    struct Candidato {
        FattoAccanto f;
        double x = 0.0, y = 0.0;
    };
    std::vector<Candidato> candidati_;      // prima dell'urto: si tengono, e all'urto si guarda quanto erano lontani
    std::vector<std::string> accanto_visti_;
    std::size_t accanto_indizi_ = 0, accanto_avvistamenti_ = 0;
    double tensione_incidente_ = 0.0;      // quanto sale la prontezza dei caccia dopo l'urto
    Scorta scorta_;
    void fascicolo_passo(double t);
    int coda_dichiarato(int i) const;      // la coda nel calendario del volo dichiarato i, −1
private:
    // --- 0.95 ---
    DatiErrore errore_;
    std::vector<int> civili_cielo_;                  // gli id dei voli civili in aria in questo passo, ordinati (vuoto a regola spenta)
    std::vector<CivileColpito> civili_colpiti_;
    std::vector<std::string> porte_viste_;
    int fuori_corridoio_ = -1;
    double fuori_t_s_ = 0.0, fuori_durata_s_ = 0.0, fuori_prova_s_ = -1.0;
    VoloCalendario fuori_piano_;   // il volo fuori corridoio col piano depositato, di prima della deviazione
    void fuori_corridoio_applica();
    AttribuzioneFuori attribuzione_fuori_;
    std::string in_ombra_di_;
    int ombra_id_ = 0;
    double ombra_s_ = 0.0;
    void civili_cielo_aggiorna();
    bool civile_in_cielo(int id) const { return std::binary_search(civili_cielo_.begin(), civili_cielo_.end(), id); }
    // un volo del calendario colpito: lo registra fra i civili colpiti (se è civile), con chi ha sparato, la porta e il nesso
    void registra_civile(int id, ChiSpara da, int porta, bool caduto, const std::string& arma, const std::string& tiratore, bool nesso, const std::string& perche);
    // la porta 1 dei nostri missili aria-aria: l'id del civile preso al posto del bersaglio, o 0
    int porta_uno_nostra(const Ordigno& b, const GuidaOrdigno& g, const SorgenteIR& bersaglio) const;
    // l'esito d'uno scoppio d'un motore NATO o del Patto vicino a un civile preso per la porta 1 (o per le porte 2 e 3 dal motore dell'intruso)
    void esito_su_civile(int id, const EventoNato& e, const DatiArma* d, ChiSpara da, int porta, bool nesso, const std::string& perche);
    // 0.100 (regola canna_100): un colpo d'un'arma a canna della NATO o del Patto ha toccato un civile sulla linea di tiro. Per colpo: cade, o
    // (al primo) è danneggiato e devia. L'estrazione dal seme della sortita, per (civile, numero del colpo su di lui): solo quando un colpo lo tocca
    void esito_canna_su_civile(int id, const EventoNato& e, const DatiArma* d, ChiSpara da, bool nesso, const std::string& perche);
    std::map<int, int> colpi_canna_civili_;          // 0.100: per civile, i colpi a canna che lo hanno toccato in questo volo
public:
    const std::map<int, int>& colpi_canna_civili() const { return colpi_canna_civili_; }   // per le prove
private:
    void errore_passo(double t);                     // le porte 2 e 3 dalla reazione, il fuori corridoio, l'ombra (T7)
public:
    std::string d_ora(double t) const {              // l'ora del giorno di quell'istante del volo, «11:24:07»
        const long q = static_cast<long>(std::floor(cielo_ora0_ * 3600.0 + t + 0.5)) % 86400;
        char b[16];
        std::snprintf(b, sizeof b, "%02ld:%02ld:%02ld", q / 3600, q / 60 % 60, q % 60);
        return b;
    }
private:
    std::unique_ptr<ResaTerreno> resa_;
    Illuminazione il_;
    std::array<double, 256> luminanza_{};
    Aereo aereo_;
    Posa posa_{}, posa_prec_{};
    ComandiVolo volo_;                 // cloche, pedaliera e manetta dopo le rampe dei tasti
    double cloche_kx_ = 0.0, cloche_ky_ = 0.0, pedale_k_ = 0.0;   // contributo dei tasti
    bool schianto_ = false;
    FineUrto urto_ = FineUrto::nessuno;   // 0.88.2
    std::string urto_nome_;
    Brandeggio brandeggio_;
    ComandoBrandeggio ultimo_brandeggio_;
    AzioneInterfaccia azione_, azione_carta_;
    GeometriaClic geometria_;
    Torretta torretta_, precedente_;
    std::optional<std::array<double, 3>> punto_;   // punto del terreno su cui la torretta è stabilizzata
    bool comandava_ = false;                        // il brandeggio era comandato al passo prima
    bool stabilizzata_ = false;                     // al passo prima era già sul punto (anticipo del servo)
    bool guarda_avanti_ = false;                    // linea di mira a riposo, avanti e in basso, in attesa di un comando
    std::uint64_t passi_ = 0;
    double ms_resa_ = 0.0;
    std::string dati_;
    std::unique_ptr<DifesaAerea> difesa_;
    // nodo 83
    Contromisure cm_;
    DatiContromisure cm_dati_valori_;
    bool cm_dati_ = false, mak_guasto_ = false;
    RapportoCM rapporto_cm_;
    int cm_salve_ = 0, cm_cartucce_ = 0, cm_lato_ = 0;        // il programma in corso: salve che restano; cartucce che restano nella salva
    bool cm_chaff_ = false, cm_bengala_ = false;
    double cm_prossima_s_ = 0.0, cm_cartuccia_s_ = 0.0;
    double mak_fino_s_ = -1e9, mak_da_s_ = -1.0, mak_settore_ = 180.0;
    bool mak_acceso_ = false;
    int cm_bengala_guardati_ = 0, cm_rotture_dette_ = 0;
    struct ScortaCM {
        int bengala = 0, chaff = 0, tipo_b = -1, tipo_c = -1, lato = 0;
        double t_prossimo = 0.0;
        bool detto = false;
    };
    std::map<int, ScortaCM> cm_caccia_;
    std::vector<int> cm_disturbo_detto_;
    void carica_contromisure();
    void azzera_contromisure();
    void passo_contromisure(const ComandiBanco& c, double dt);   // prima della difesa: comandi, programmi, oggetti, disturbatore
    void contromisure_dopo(double dt);                            // dopo le armi: eventi, avvisatore, chi vede, i caccia
    void cm_salva(bool chaff, bool bengala, int quante);
    void cm_programma();
    void cm_cartuccia();
    void nubi_nel_cielo();
    void cm_caccia_passo(double dt);
    // nodo 82
    std::unique_ptr<ArmiNato> nato_;
    bool nato_provato_ = false;
    std::vector<std::pair<int, int>> nato_colonne_;            // (pezzo, mezzo): le armi di reparto sui mezzi delle colonne
    std::vector<std::pair<double, std::string>> nato_fatti_;
    ProvaFirma prova_firma_;                  // nodo 89
    std::vector<Avvistamento> avvistamenti_;  // nodo 89
    std::vector<FuocoNato> nato_fuoco_hawk_;
    FuocoNato* ultimo_hawk_su_di_noi();   // l'ultimo MIM-23B della lista che è per il Prizrak; niente, se non ce n'è
    std::vector<int> nato_radar_spenti_, nato_arm_visti_;
    std::map<int, int> nato_missili_al_lancio_;
    std::map<int, double> nato_rb_prima_, nato_ill_prima_;
    int nato_missili_visti_ = 0;
    double nato_arm_x_ = 0.0, nato_arm_y_ = 0.0;
    // nodo 84
    std::unique_ptr<DifesaPatto> patto_, patto_nato_;
    bool patto_provato_ = false;
    std::vector<std::pair<int, int>> patto_colonne_;
    int patto_intruso_ = 0, patto_risposte_ = 0, patto_abbattuti_ = 0, esercitazione_prova_ = -1;
    std::uint64_t patto_esiti_ = 0;
    double patto_base_x_ = 0.0, patto_base_y_ = 0.0;
    std::string patto_causa_;
    std::vector<std::string> patto_riferiti_;
    struct IntrusoProva {
        int id = 0;
        double x = 0, y = 0, z = 0, vx = 0, vy = 0;
    };
    std::vector<IntrusoProva> intrusi_prova_;
    struct MutoProva {   // 0.102
        int id = 0;
        double x0 = 0, y0 = 0, z = 0, vx = 0, vy = 0;
        std::uint64_t passo0 = 0;
        bool piano = false, colpito = false;
        std::string nome;
    };
    static constexpr int ID_MUTI_PROVA = 980;
    std::vector<MutoProva> muti_prova_;
    int parti_01011_ = 7;   // 0.101.1: le parti della regola radar_01011 (parti_radar_01011, solo per le prove)
    int parti_01012_ = 3;   // 0.102.1: le parti della regola portata_01012 (parti_portata_01012, solo per le prove)
    bool ssr_in_portata() const { return regole_.portata_01012 && (parti_01012_ & 2); }
    bool portata_strumentale() const { return regole_.portata_01012 && (parti_01012_ & 1); }
    bool modo_c_da_chi_risponde() const { return regole_.radar_01011 && (parti_01011_ & 4); }
    FirmaRadar firma_intruso_ = FirmaRadar::costante(5.0);
    void crea_patto();
    void passo_patto(double dt, bool con_cielo);
    void patto_intruso_passo(double dt, bool con_cielo);
    void patto_esito_intruso(int id, const EventoNato& e, const DatiArma* d);
    void esiti_patto(DifesaPatto& dp, int intruso);
    bool esercitazione_patto() const;
    bool in_corridoio_geometria(bool solo_vie = false) const;
    void crea_nato();
    MondoNato mondo_nato(double dt, bool con_cielo) const;
    void nato_prepara_caccia();
    void passo_nato(double dt, bool con_cielo);
    void esiti_nato();
    void nato_colpo(double x, double y, double z, double W_kg);
    bool nato_aereo_colpito(int id, bool abbattuto, std::string& chi, bool& caduto);
    void nato_radar_mobili();
    double d_spento_km() const;
    std::string errore_difesa_;
    FirmaRadar firma_ = FirmaRadar::costante(1.0);
    bool firma_vera_ = false;
    bool torretta_fuori_ = false;
    double torretta_moto_ = 0.0;   // secondi che mancano alla fine dell'uscita o del rientro (4 s)
    double partenza_[4] = {50.53, 9.55, 500.0, 100.0};   // lat, lon, metri sul terreno, prua
    std::vector<std::array<double, 2>> scia_;   // posizioni ogni secondo, per la carta

    // armi (nodo 5)
    // la KAB-500L della 0.73 e quella della 0.72 (per i nastri di prima), ognuna con la sua prudente per il consenso, col cono più stretto. kab_ punta a quella della regola
    std::unique_ptr<DatiArma> kab_073_, kab_072_, prudente_073_, prudente_072_;
    const DatiArma* kab_ = nullptr;
    const DatiArma* kab_prudente_ = nullptr;
    // le armi della 0.73: l'aria e il vento del meteo, una volta al secondo in passo_tempo; i corpi del mondo che una bomba può toccare
    Ambiente ambiente_, ambiente_calmo_;   // il secondo senza vento: l'indice di sgancio e il conto all'impatto non lo sanno
    class OstacoliMondo : public Ostacoli {
    public:
        explicit OstacoliMondo(const VoloProva& v) : v_(v) {}
        bool primo(const std::array<double, 3>& a, const std::array<double, 3>& b, Urto& u) const override;
    private:
        const VoloProva& v_;
    };
    OstacoliMondo ostacoli_{*this};
    Ambito ambito_armi(bool vento, bool corpi) const { return {&terreno_, vento ? &ambiente_ : &ambiente_calmo_, corpi && mondo_ ? &ostacoli_ : nullptr, 1.0 / 120.0}; }
    void prepara_ambiente_armi();
    // Dieci volte al secondo in passo_armi, e subito se cambia il bersaglio: non è stato della simulazione, ma chi legge vede sempre lo stesso valore allo stesso passo
    struct Consenso {
        bool valido = false, pronto = false, torretta = false;
    };
    mutable Consenso consenso_;
    int kab_rimaste_ = 2, bombe_lanciate_ = 0;
    // aggancio e puntamento (nodo 76)
    CursoreHud cursore_;
    bool al_cursore_ = false;
    int voce_cursore_ = -1;
    std::optional<Designato> designato_hud_;   // la voce (o il punto) scelta dall'HUD con la torretta dentro: l'errore della lista resta
    int aggancio_hud_ = 0;                     // l'aggancio dall'HUD in corso: 1 la torretta ci va, 2 area fatta, aspetta il punto
    double aggancio_hud_s_ = 0.0;
    bool vpu_ = false, aria_ = false, griglia_ = false;
    double vpu_s_ = 0.0;
    int modo_cannone_ = 0, modo_sgancio_ = 0;
    bool ritardata_ = false, inerte_ = false;
    bool grilletto_ = false, primo_scatto_ = false;
    double sportello_auto_s_ = 0.0;            // AUTO: quanto resta aperto dopo il primo scatto lasciato
    bool pr_ = false, otv_ = false, consenso_libera_ = false;
    // nodo 77
    CercatoreArma cercatore_;
    int codice_laser_ = CODICE_DI_SERIE;
    DatiLocalizzatore dati_loc_;
    Localizzatore localizzatore_;
    int emettitore_ = -1;
    bool pr_guidata_ = false;
    std::vector<GuidaOrdigno> guide_;
    std::unique_ptr<DatiArma> kab1500_prudente_;   // la KAB-1500L col cono più stretto, per il consenso come la KAB-500L
    const DatiArma* sgancio_laser_ = nullptr;      // la bomba laser chiesta, che aspetta le baie
    struct LancioChiesto {
        bool attivo = false;
        int baia = -1;
        std::string arma;
    } lancio_chiesto_;
    bool cielo_di_missili_ = false;                // senza il cielo del calendario, `bersagli_cielo_` tiene solo il Prizrak e i suoi missili in volo
    const DatiArma* bomba_laser() const;           // la bomba laser della stazione: la KAB-500L di sempre o la KAB-1500L (0.77)
    const DatiArma* bomba_laser_prudente() const;
    int laser_rimaste() const;
    void passo_guidate(double dt);
    void passo_cercatore(double dt);
    void passo_localizzatore();
    void lancio_guidata(const ArmaScelta& a);
    void lancio_passo(const std::array<double, 3>& vel, const std::array<double, 3>& giu);
    Riferimento riferimento_guida(const Ordigno& b, Riferimento& bersaglio, double dt);
    double coperto_da_fumo(const std::array<double, 3>& da, const std::array<double, 3>& a, double campo_deg) const;
    double contrasto_cercatore(double x, double y, double dist, bool su_strada) const;
    VistaTv vista_tv(const DatiArma& d, int baia, const std::array<double, 3>& p) const;
    std::array<double, 3> punto_mezzo(int mezzo, const std::array<double, 3>& se_no) const;
    void calcola_pr_guidata();
    void disegna_cercatore(Tela& t, const Rettangolo& r, const Posa& a);
    void disegna_prg(Tela& t, const Camera& cam, const Rettangolo& r);
    void pagina_laser_077();
    void missili_nel_cielo();
    std::vector<VoceHud> emettitori_hud() const;
    // sensori passivi aria-aria (nodo 78)
    DatiIrst dati_irst_;
    FirmeIR firme_ir_;
    DatiIff dati_iff_;
    bool sensori_dati_ = false;                    // i tre file ci sono: senza, la regola non ha niente da fare
    Irst irst_;
    AnelloCasco anello_;
    ModoVicino modo_vicino_ = ModoVicino::nessuno;
    std::string vista_casco_;                      // la vista in cui l'anello è stato centrato
    bool al_casco_ = false;
    int irst_finestra_ = 0;
    double irst_centro_az_ = 0.0, irst_centro_el_ = 0.0;
    bool irst_sposta_ = false;                     // i tasti in basso della pagina ВОЗД. spostano la finestra
    int filtro_aria_ = ARIA_TUTTI, aria_scelta_ = 0;
    struct AereoProva {
        SorgenteIR s;
        std::string tipo, base;
        double sigma_m2 = 5.0;
    };
    std::vector<AereoProva> aerei_prova_;
    std::vector<SorgenteIR> sorgenti_ir_;
    std::vector<char> sorgenti_parol_;             // per sorgente: ha il Parol'
    struct NotaAria {                              // quel che si sa di una traccia, finché vive
        bool nostro = false, interrogato = false;
        std::string classe;
        double vicino_s = 0.0;
    };
    std::map<int, NotaAria> note_aria_;            // per numero di traccia
    struct TracciaTerra {
        int numero = 0, id_vero = 0;
        double x = 0, y = 0, z = 0, t = 0;
        bool ha_quota = false, nota = false;
    };
    std::vector<TracciaTerra> tracce_terra_;
    double terra_tra_s_ = 0.0;
    int iff_interrogazioni_ = 0, iff_risposte_ = 0;
    std::uint64_t iff_fino_ = 0;                   // il passo a cui finisce l'emissione dell'interrogazione
    bool cielo_c_e_ = false;                       // in questo passo il cielo del calendario c'è
    double sole_az_ = 180.0;
    void passo_sensori(const ComandiBanco& c, double dt);
    void sorgenti_ir_aggiorna();
    void sorgente_ir(const BersaglioRadar& b, const std::string& tipo, double apertura_m, const std::string& base, double regime, double sigma_m2 = 5.0);
    // radar aria-aria (nodo 80)
    DatiRadarBordo dati_rb_;
    bool radar_dati_ = false;
    RadarBordo radar_bordo_;
    DatiBeryoza spo_amici_;                        // l'avvisatore degli aerei dei nostri: lo stesso SPO-15
    ModoRadar rb_modo_ = ModoRadar::obz;
    int rb_settore_ = 1, rb_barre_ = 2;
    int vozd_menu_ = 0;                            // la pagina ВОЗД. con la regola: 0 la lista, 1 la finestra di ricerca, 2 il radar col suo quadro
    SaluteRadar rb_salute_ = SaluteRadar::sano;
    std::uint64_t rb_schegge_ = 0, rb_minuti_ = 0;
    double rb_emesso_s_ = 0.0, rb_aggancio_s_ = 0.0, rb_minuto_s_ = 0.0, pericolo_s_ = 0.0;
    std::map<int, double> rb_agganciati_, rb_beryoza_;
    std::vector<BersaglioAria> rb_bersagli_;
    std::vector<double> sorgenti_sigma_;           // per sorgente: la sezione radar del tipo
    std::vector<char> sorgenti_beryoza_;           // per sorgente: un aereo dei nostri con l'avvisatore
    bool rb_emetteva_ = false;
    struct DopoIrst {                              // un aggancio chiesto all'IRST che, se l'IRST non vede, passa al radar
        bool attivo = false;
        double az = 0, el = 0, raggio = 0, tra_s = 0;
    } rb_dopo_irst_;
    double rb_passa_a_irst_s_ = -1.0;              // il passaggio radar → IRST in corso: da quanto
    double rb_classe_s_ = 0.0;
    // missili aria-aria (nodo 81)
    DatiAriaAria dati_aa_;
    bool aa_dati_ = false;
    std::map<std::string, std::unique_ptr<DatiArma>> aa_volo_;   // il missile in volo: col cono del giroscopio al posto di quello di designazione
    std::array<Trapezio, 2> trapezi_;
    std::array<double, 2> trapezio_rientra_tra_{-1.0, -1.0};      // dopo il lancio
    std::uint64_t trapezio_usi_ = 0;
    CercatoreAA cerc_aa_;
    ZonaLancio zona_aa_;
    SolutoreZona zona_solutore_;                                  // la zona in corso: un volo di previsione per passo
    std::string zona_arma_;                                       // di che missile è la zona
    bool zona_c_e_ = false;                                       // la zona è stata misurata (anche se non c'è: il missile non arriva)
    std::array<double, 3> des_prima_{};                           // il designato d'aria un secondo fa, per stimarne la velocità
    std::array<double, 3> des_vel_{};
    bool des_ha_prima_ = false, des_ha_vel_ = false;
    bool pr_aa_ = false, otv_aa_ = false;
    struct LancioAaChiesto {
        bool attivo = false;
        int baia = -1, bersaglio = 0;
        std::string arma;
        double distanza_m = -1.0;
        bool chiudi = false;   // le baie le ha aperte il lancio: le richiude un secondo dopo
    } lancio_aa_chiesto_;
    RapportoAria rapporto_aa_;
    std::map<int, double> aa_illuminati_;
    std::vector<std::array<float, 2>> rottami_aerei_, missili_a_terra_;
    std::vector<SorgenteIR> aerei_aa_;                            // gli aerei del mondo in questo passo, per cercatori e spolette
    double aa_vampata_fino_s_ = -1e9;
    std::uint64_t aa_tono_passo_ = 0;
    const DatiArma& missile_in_volo(const Armeria::Voce& v) const;
    void aerei_aa_aggiorna();
    const SorgenteIR* aereo_aa(int id) const;
    bool aereo_grande(const SorgenteIR& s) const;
    int baia_trapezio(const ArmaScelta& a) const;                 // la laterale da cui parte il prossimo: 2 o 3
    std::array<double, 3> posto_rotaia(int baia) const;           // dov'è il missile col trapezio fuori, nel mondo
    std::optional<std::array<double, 3>> direzione_designata(Sorgente& da) const;   // dove guardare, nel mondo, e chi lo dice
    void azzera_aria_aria();
    void passo_aria_aria(double dt, const std::array<double, 3>& vel, const std::array<double, 3>& giu);
    void passo_cercatore_aa(double dt, const ArmaScelta& a);
    void passo_zona_aa(const ArmaScelta& a, const std::array<double, 3>& vel, const std::array<double, 3>& giu);
    void lancio_aria(const ArmaScelta& a);
    void parte_missile_aria(const Armeria::Voce& v, int baia, int bersaglio, double distanza_m, const std::array<double, 3>& pos, const std::array<double, 3>& vel);
    Riferimento riferimento_aria(const Ordigno& b, GuidaOrdigno& g, Riferimento& bersaglio, double dt);
    bool fine_missile_aria(Ordigno& b);                           // vero se era un missile aria-aria e l'esito è già scritto: niente scoppio a terra
    void disegna_zona_hud(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a);
    void pagina_arma_aria(const ArmaScelta& a);
    void passo_radar_bordo(double dt);
    bool comando_aggancio_radar();                 // vero se il tasto è stato del radar
    void radar_colpi(int quanti);
    void pagina_quadro_radar();
    void disegna_radar_hud(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a);
    void tasto_radar_bordo(int tasto);
    void comando_iff_pericolo();
    bool radar_usabile() const;                    // caldo, alimentato, in volo, col PUL non spento
    PosaIrst posa_irst() const;
    AmbienteIrst ambiente_irst() const;
    void comando_modo_vicino();
    void comando_iff();
    void comando_aggancio_aria();
    void tasto_aria(int tasto);
    std::array<double, 2> centro_vista_casco() const;   // dove guarda la vista di cabina, dall'asse: azimut ed elevazione
    bool vista_di_cabina() const;
    std::vector<VoceHud> tracce_hud() const;       // le tracce dell'IRST dentro il campo dell'HUD, per il cursore
    void disegna_aria(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a);
    void disegna_anello_casco(Tela& t, const Camera& cam, const Rettangolo& mondo, const Posa& a);
    void pagina_aria();
    std::vector<ScalaHud> scale_hud_;
    std::vector<ScrittaHud> numeri_becc_;
    // 0.80.1, solo disegno: le righe che le parti dell'HUD lasciano per le zone, impaginate alla fine di `disegna_hud`
    struct RigaHud {
        std::string testo;
        std::uint8_t colore = 0;
        int icona = 0;   // bit 0: il settore del radar accanto alla scritta; bit 1: il segno dell'emissione che lampeggia davanti
    };
    mutable std::vector<RigaHud> hud_tiro_, hud_stato_, hud_stato_prima_;
    mutable std::string hud_voce_;
    mutable std::vector<std::array<int, 2>> hud_icone_, hud_lampi_;
    Rettangolo hud_barra_avviso_;
    mutable bool hud_pr_ = false, hud_otv_ = false, hud_sgancio_ = false;
    mutable int hud_scartate_ = 0;
    void riga_tiro(const std::string& s, std::uint8_t c) const { hud_tiro_.push_back({s, c, 0}); }
    void riga_stato(const std::string& s, std::uint8_t c, int icona = 0) const { hud_stato_.push_back({s, c, icona}); }
    void impagina_hud(Tela& t, const Rettangolo& r, const std::string& modo, const std::string& arma, int quarti, const std::vector<std::string>& rotta,
                      const std::vector<std::string>& avviso, const std::string& pronta = {});
    void icona_settore_radar(Tela& t, int x, int y) const;
    double lungo_libera_ = 1e9;                // lungo la rotta, quanto manca alla caduta prevista sul designato: vicino si conta a ogni passo
    std::uint64_t seme_sortita_ = 1986;
    VentoMisurato vento_mis_;
    Ambiente ambiente_misurato_;               // l'aria del calcolatore: la temperatura del giorno e il vento misurato, uguale a ogni altezza
    // --- il cannone (nodo 79, volo_cannone.cpp) ---
    DatiCannone dati_cannone_;
    bool cannone_dati_ = false;
    std::array<std::unique_ptr<DatiArma>, 4> dati_colpi_;   // OFZ, OFZT, BR, BT
    Cannone cannone_;
    Proietti proietti_;
    std::array<int, 4> tipo_proietto_{};
    MiraCannone mira_;
    GuastoSportello guasto_sportello_ = GuastoSportello::nessuno;
    bool sportello_danneggiato_ = false;       // da una scheggia o da un'autoaccensione: i gas possono entrare nel motore (08 §4.5, decisione 9)
    double cd_sportello_ = 0.0;                // la resistenza dello sportello già data all'aereo
    double sportello_ghiaccio_s_ = 0.0;        // un tentativo fallito per il ghiaccio: si riprova dopo
    bool sportello_fermo_prima_ = true, sportello_detto_ = false;
    double massa_uscita_kg_ = 0.0;             // proietti e cariche che hanno lasciato l'aereo
    bool grilletto_arma_tenuto_ = false;       // il grilletto unico al passo prima, quando il volo è la scena stessa
    int colpi_consumati_ = 0;                  // sparati, mancati o esplosi: non sono più cartucce intere nella cassetta
    double vampata_fino_s_ = -1e9;
    bool raffica_vista_ = false, raffica_sentita_ = false;
    int traccianti_in_volo_ = 0;
    RapportoCannone rapporto_;
    std::vector<ColpoArrivato> colpi_arrivati_;
    std::vector<std::array<float, 3>> proietti_a_terra_;
    std::map<int, int> colpi_aerei_;           // per id della sorgente
    std::vector<SorgenteIR> bersagli_aria_;    // gli aerei del mondo, per l'urto dei proietti
    struct ProiettoPrima {
        int id = 0;
        double x = 0, y = 0, z = 0, percorso = 0;
    };
    std::vector<ProiettoPrima> proietti_prima_;   // dov'erano prima dell'avanzamento: per i segmenti d'urto
    std::map<int, std::pair<int, TipoColpo>> colpi_in_volo_;   // dal numero nel contenitore al numero del colpo e al suo tipo
    void prepara_cannone();                    // a ogni partenza: il cannone col seme della sortita, i colpi e il nastro del carico
    void passo_cannone(const ComandiBanco& c, double dt);
    void passo_sportello(bool vuole, double dt);
    void passo_proietti(double dt);
    void calcola_mira_cannone();
    void colpo_partito(const Cannone::Esito& e);
    void scoppio_proietto(TipoColpo tipo, double x, double y, double z, const std::array<double, 3>& vel, Superficie su, double profondita, bool dentro, bool sito);
    void registra_colpo(int numero, TipoColpo tipo, double x, double y, double z, char su, bool esploso);
    void urti_proietti(double dt);
    void autoaccensione_cannone();
    void sportello_colpito();                  // una scheggia nella zona dello sportello (dossier 27)
    void firma_cannone();
    void disegna_mira_cannone(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a);
    void pagina_arma_cannone();
    // il proietto del gioco in volo dalla volata, nell'aria del calcolatore: si ferma alla distanza, al suolo vero, o a un piano (quota e beccheggio)
    enum class FineVolo : std::uint8_t { distanza, suolo, piano };
    PuntoMira vola_proietto(FineVolo fine, double valore, bool moto_proprio) const;

    VoceBordo voce_;
    std::uint64_t voce_sentita_ = 0;           // l'ultima frase mandata all'audio
    StatoTraccia stato_torretta_prima_ = StatoTraccia::perso;
    std::map<std::string, std::unique_ptr<DatiArma>> ritardate_;   // le bombe con la spoletta ritardata scelta in cabina
    struct Serie {
        bool attiva = false;
        int baia = -1, restano = 0;
        double prossimo_s = 0.0;
        std::string arma;
    };
    Serie serie_;
    bool sgancio_libero_chiesto_ = false;
    void passo_puntamento(const ComandiBanco& c, double dt);   // selettori, grilletto, cursore, aggancio dall'HUD, vento, ПР e ОТВ, voce
    void comando_aggancio_hud();
    void sgancio_libero(const ArmaScelta& a);
    void serie_passo(const std::array<double, 3>& vel, const std::array<double, 3>& giu);
    void calcola_consenso_libera();
    Ambito ambito_misurato() const { return {&terreno_, &ambiente_misurato_, nullptr, 1.0 / 120.0}; }
    bool voce_in_vista(const VoceLista& b, double& az, double& el, double& dist) const;
    void disegna_puntamento(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a, const SituazioneAttacco& o);
    void pagina_arma_076();
    std::array<EtichettaMfd, 10> etichette_arma_076() const;
    int fuori_pagina_ = 0;   // solo disegno: le righe della pagina ARMA che non ci stavano (0.76)
    void conta_fuori_pagina(int x, int y, const std::string& s, Allinea al);
    // le scritte fisse dell'HUD (0.76.1, solo disegno): il rettangolo, se è libero dalla fascia delle prue e dalle altre, e la scritta che lo tiene
    mutable std::vector<ScrittaHud> scritte_hud_;
    std::vector<ScrittaHud> numeri_prue_;
    Rettangolo fascia_prue_;
    Rettangolo vetro_hud_, quadrato_cursore_;   // solo disegno, per le prove (0.77.1)
    static Rettangolo rettangolo_scritta(const Carattere& f, int x, int y, const std::string& s, Allinea al);
    bool scritta_libera(const Rettangolo& q) const;
    void scritta_hud(Tela& t, const Carattere& f, int x, int y, const std::string& s, std::uint8_t c, Allinea al = Allinea::sinistra) const;

    // il carico (nodo 75): quello montato a terra, le armi rimaste per baia, il carburante dei serbatoi di baia
    Armeria armeria_;
    DatiBaie baie_;
    bool baie_dati_ = false;            // c'è baie.toml: senza, la regola non ha niente da fare
    CaricoMissione carico_montato_;
    MasseCarico riferimento_;           // il carico delle tabelle d'inerzia (baie.toml, [consigliato] pieno)
    std::array<int, 4> vive_{};
    std::array<double, 4> serbatoi_baia_{};
    double dx_cg_carico_ = 0.0, dy_cg_carico_ = 0.0;
    std::map<std::string, std::unique_ptr<DatiArma>> inerti_076_;   // le stesse con la resistenza della 0.76, per le armi tarate al nodo 77 (regola guidate_077 spenta)
    std::map<std::string, std::unique_ptr<DatiArma>> inerti_;   // le armi come le lascia il getto: «на невзрыв», niente motore, niente freno, niente guida
    std::vector<Ordigno> gettati_;
    std::vector<std::pair<int, int>> da_gettare_;   // baia e quante, in ordine
    bool getto_in_corso_ = false;
    double getto_armato_s_ = -10.0, getto_prossimo_s_ = 0.0;
    int gettati_a_terra_ = 0;
    void applica_carico();              // masse e baricentro all'aereo, dal carico di adesso
    int kab_in_carico() const;          // le KAB-500L ancora nelle baie: le sole che si sganciano armate fino al nodo 76
    void carico_carburante();           // i serbatoi di baia danno per primi: rimettono quel che i motori hanno bruciato
    void getto_passo(const ComandiBanco& c, double dt, const std::array<double, 3>& vel, const std::array<double, 3>& giu);
    bool armamento_ = true;                         // la levetta sotto il coperchio rosso: disinserita, lo sgancio è negato
    std::vector<Ordigno> bombe_;
    bool baie_aperte_ = false;           // comandate
    double baie_moto_ = 0.0;             // secondi alla fine dell'apertura o della chiusura
    bool sgancio_chiesto_ = false;       // aspetta le baie aperte
    double chiudi_baie_tra_ = -1.0;      // sequenza automatica: richiude dopo lo sgancio
    bool laser_ = false, raffredda_ = false;
    double calore_s_ = 0.0;
    std::optional<std::array<double, 3>> macchia_;
    std::optional<std::array<double, 3>> impatto_;
    double caduta_s_ = 0.0;
    Effetti effetti_;
    std::vector<std::array<double, 3>> relitti_;   // colonne di fumo
    bool abbattuto_ = false;
    int danni_ = 0;
    std::string ekran_, avviso_;
    std::vector<std::string> avviso_breve_;   // 0.84.3: l'avviso di adesso su una o due righe corte, per l'HUD. Solo disegno
    double avviso_s_ = 0.0;
    std::vector<VoceRegistro> registro_;
    std::vector<std::array<double, 3>> impatti_;
    std::vector<ImpattoArma> impatti_armi_;   // 1.9.0: accanto a impatti_
    std::vector<std::string> armi_sganciate_;   // 1.9.0: una voce accanto a ogni ++bombe_lanciate_
    int bersagli_colpiti(double x, double y) const;   // la roba militare fuori uso (2) o danneggiata (1), sommata; i velivoli a terra solo lì attorno
    // Segna l'impatto appena aggiunto a impatti_, e all'uscita dal blocco guarda se c'è più roba colpita di prima. Legge soltanto
    class ScriviImpatto {
    public:
        ScriviImpatto(VoloProva& v, const std::string& arma, double x, double y);
        ~ScriviImpatto();
        ScriviImpatto(const ScriviImpatto&) = delete;
        ScriviImpatto& operator=(const ScriviImpatto&) = delete;

    private:
        VoloProva& v_;
        std::size_t indice_;
        double x_, y_;
        int prima_;
    };
    std::vector<int> guidate_;   // le bombe il cui cercatore ha visto la macchia
    double t_ultimo_impatto_ = -1e9;
    std::vector<Punto> rotta_;
    int prossimo_ = 0;
    bool rotta_diritta_ = false;                    // SAU in ROTTA: dritti per allontanarsi da un punto troppo stretto
    int rotta_rientro_ = 0;                         // SAU in ROTTA: verso il centro del teatro, per non passare il limite della zona; da che parte vira
    bool rotta_abbandona_ = false;                  // e, finito il rientro, in quota: il punto da qui non si prende
    int rotta_rientro_id_ = -1;                     // il punto per cui si è già rientrati
    int selezionato_ = -1;               // il punto scelto sulla pagina PIAN o sulla carta
    bool piano_elenco_ = false;          // la pagina PIAN come elenco degli orari, invece che come carta
    VistaCarta carta_intera() const;   // la carta F3 col teatro tutto dentro
    VistaCarta carta_, carta_640_;   // quella sullo schermo, e la stessa nel riquadro dei nastri fino alla 1.5.1 (nodo 110): le azioni le muovono insieme
    bool carta_segue_ = false, limite_vicino_ = false;
    FoglioCarta foglio_;
    std::vector<Annotazione> annotazioni_;
    std::optional<std::array<double, 2>> tratto_da_;
    int piano_zoom_ = 0;
    double piano_cx_ = 0.0, piano_cy_ = 0.0;   // il centro della carta, da zoom 1 in su
    double v_piano_ = 0.0;
    double partenza_xy_[2] = {0.0, 0.0};
    double raggio_punto_ = 2000.0;
    double ora_partenza_ = 14.0 * 3600.0;   // la luce della tavola 5 è delle 14
    Fotogramma registrazione_;

    // pagine degli MFD e ingrandimento (nodo 7)
    int pagina_[2] = {CART, TV};
    int mfd_attivo_ = 1;
    int cerchio_regola_ = CERCHIO_RAGGIO;
    bool stat_sagoma_ = true;                       // la pagina STAT: la sagoma, o l'elenco
    bool stat_avionica_ = false;
    int avi_scelto_ = 0;   // l'apparato col cursore, sulla pagina AVI
    void fix_navigazione();
    int fix_fatti_ = 0;
    // Le radio di navigazione (data/sensori/fari.toml): da dove viene il FIX, che cosa è sintonizzato, e il campo col cursore sulla pagina
    enum FonteFix { FIX_VISTA, FIX_RSBN, FIX_ARK, N_FONTI };
    int fonte_fix_ = FIX_VISTA, ark_khz_ = 614, rsbn_canale_ = 17, radio_campo_ = 0;
    int ark_min_khz_ = 150, ark_max_khz_ = 1300, rsbn_canali_ = 40;
    double guerra_p_spento_ = 0.4, guerra_p_falso_ = 0.2, guerra_falso_min_ = 20.0, guerra_falso_max_ = 40.0;
    double scarto_falso(int faro) const;
    bool nav_radio_ = false, avi_lancette_ = false;
    struct PrimoArk {
        int faro = -1;
        double ril = 0.0, x = 0.0, y = 0.0, t = 0.0;
    };
    std::optional<PrimoArk> ark_primo_;
    bool faro_vivo(int faro) const;
    void carica_fari(const std::string& dati);
    void pagina_radio();
    // per pixel della sagoma, la zona: 0 fuori, poi una per sistema
    static constexpr int SAGOMA_W = 56, SAGOMA_H = 84;
    std::vector<std::uint8_t> sagoma_;
    Ippodromo ippodromo_;
    bool carta_sposta_ = false, piano_mosso_ = false;
    mutable std::vector<VoceLista> lista_;
    mutable bool lista_pronta_ = false;
    int bersaglio_scelto_ = -1, filtro_lista_ = FILTRO_TUTTI;
    std::optional<std::array<double, 3>> asservito_;   // dove la lista dice che sta il bersaglio: la torretta ci guarda, ma non è un aggancio
    std::unique_ptr<Colonne> colonne_;
    Identificazione identificazione_;
    struct OggettoInseguito {
        double x, y, z, dimensione_m;
        int mezzo = -1;   // un mezzo delle colonne: si muove
    };
    Insegue insegue_ = Insegue::nessuno;
    bool banco_fermo_ = false;   // puntata da fuori, dal pilota di prova o da una misura: niente memoria che scade
    std::optional<OggettoInseguito> oggetto_;
    double t_ultimo_agg_ = -1e9, memoria_s_ = 0.0, deriva_m_s_ = 0.0, deriva_rotta_ = 0.0;
    void prova_punto();
    void aggiorna_inseguimento(double dt);
    void corregge_punto();
    double contrasto_a(double x, double y, double dist, bool su_strada) const;
    double contrasto_fondo(double x, double y, bool su_strada) const;   // il fondo, senza luce né foschia (0.77: anche il cercatore TV)
    double trama_a(double x, double y, double raggio) const;
    double finestra_m(double dist) const;
    std::vector<std::uint8_t> foto_pix_;   // la foto della voce scelta, già nella rampa ambra
    int foto_voce_ = -2;
    void pagina_foto();
    Tela hud_strato_;                                  // l'HUD si disegna qui, e poi sopra il mondo, con l'alone
    std::array<std::array<std::uint8_t, 256>, 2> alone_{};   // ogni colore mescolato col verde: accanto al tratto, in diagonale
    bool alone_pronto_ = false;
    Palette alone_palette_;   // la palette su cui sono fatte: a ogni cambio di luce si rifanno (0.73.1; prima restavano quelle del primo fotogramma)
    std::array<double, 2> carta_off_{0.0, 0.0};
    bool suolo_attivo_ = false, suolo_dura_ = false, suolo_cabrata_ = false, suolo_automatico_prima_ = false;
    double suolo_h_ = SUOLO_AUTO_MIN_M, suolo_gamma_ = 0.0, suolo_v_ = 0.0, suolo_manetta_ = 0.0, suolo_analogica_ = -1.0;
    double carta_km_ = 40.0;             // scala della pagina CART, lato in km
    bool carta_minacce_ = true;          // portate dei radar sulla pagina CART
    bool laser_auto_ = false, laser_da_auto_ = false;   // AUTO: acceso a T−12 s, spento quando le bombe sono cadute
    std::optional<double> t_impatto_;
    bool nastro_acceso_ = true;
    double nastro_s_ = 0.0;
    std::vector<SegnoNastro> segni_;
    std::vector<double> passati_;
    // il ФКП (1.1.0): pellicola, tasto, raffica e automatico, coi fotogrammi scattati. Fuori dall'impronta
    struct StatoFkp {
        int rimasti = 0;
        bool automatico = true, tasto = false, finita_detta = false;
        double serie_s = 0.0, raffica_fino_s = -1.0, raffica_s = 0.0, auto_s = 0.0;   // secondi dalla partenza: il prossimo fotogramma
        int armi_viste = 0, colpi_visti = 0;
        std::vector<FotogrammaFkp> fotogrammi;
    } fkp_;
    DatiFkp dati_fkp_, dati_fkp_prima_;   // il secondo con le soglie di prima della 1.5.1
    // la resa del ФКП, sua e non quella dello schermo: la resa tiene memorie di disegno (le ombre del rilievo, le nubi) che dipendono da che
    // cosa si è disegnato prima. Questa disegna solo i fotogrammi, e si rifà a ogni partenza: nel volo e nel replay ha la stessa storia
    std::unique_ptr<ResaTerreno> resa_fkp_;
    std::shared_ptr<const ResaTerreno::Precalcolo> precalcolo_resa_;   // del teatro, per rifarla in fretta
    void fkp_riparti();
    void fkp_passo(const ComandiBanco& c);
    void fkp_scatta(ModoFkp modo);
    std::vector<std::uint8_t> fkp_immagine(int w, int h);
    double contrasto_termico_t(double x, double y, double dist, double t_oggetto) const;   // 1.1.0: come contrasto_termico, con la temperatura dell'oggetto data
    // chi sta nel riquadro d'una camera (1.2.0: dal ФКП, per il «Rakurs» anche), dal centro verso il bordo
    struct PezzoVisto {
        const Modello* modello = nullptr;
        std::string nome;
        double x = 0, y = 0, z = 0;
        bool esca = false, relitto = false, marcia = false, rete = false;
        int mezzo = -1;        // nelle colonne
        int termico = 0;       // 0 come contrasto_termico (siti), 1 lamiera fredda, 2 cemento
        double ang = 0.0;      // dal centro del riquadro, per l'ordine
        double sx = -1.0, sy = -1.0, px_m = 0.0;   // 1.4.0: dove cade nel riquadro, e quanti punti fa un metro lì
        std::string chi;       // 1.4.0: chi è, lo stesso da un fotogramma all'altro («d12», «e3», «c40», o il posto)
    };
    std::vector<PezzoVisto> pezzi_nel_riquadro(const Camera& cam, int w, int h, double campo_gradi, const std::optional<std::array<double, 3>>& centro, double raggio);
    // il «Rakurs» (1.2.0): sensori scelti e in ripresa, cariche, finestrelle, AUTO, e quel che resta: fotogrammi, strisce, righe ELINT. Fuori dall'impronta
    struct StatoRakurs {
        std::array<bool, SENSORI_RAKURS> scelto{}, ripresa{};
        std::array<std::uint8_t, SENSORI_RAKURS> difetti{};
        std::array<int, 2> rimasti{};            // panoramica, obliqua
        double ir_s = 0.0, elint_s = 0.0;        // pellicola dell'IR e nastro dell'ELINT usati, secondi
        std::array<double, 3> prossimo_s{};      // il prossimo fotogramma: panoramica, obliqua, IR
        double striscia_s = 0.0, ascolto_s = 0.0;
        std::array<int, 3> numeri{};
        std::array<bool, 3> finita_detta{};
        int lato = 1;
        bool voluta = false, automatico = false;
        double finestrelle = 0.0;
        std::vector<FotogrammaRakurs> fotogrammi;
        std::vector<StrisciaRakurs> strisce;
        std::vector<RigaElint> elint;
    } rakurs_;
    DatiRakurs dati_rakurs_;
    std::unique_ptr<ResaTerreno> resa_rakurs_;   // la sua resa, come quella del ФКП: non dipende da che cosa ha disegnato lo schermo
    void rakurs_riparti();
    void rakurs_passo();
    void rakurs_tasto(int tasto);
    void rakurs_scatta(SensoreRakurs s);
    bool rakurs_sopra_obiettivo(SensoreRakurs s, double anticipo_m) const;
    std::vector<std::uint8_t> rakurs_immagine(const Camera& cam, bool termico, int w, int h, double t_mondo);
    double contrasto_pellicola(double x, double y, double dist, double lux_min, bool su_strada = false) const;
    double contrasto_zima(double x, double y, double dist, double t_oggetto) const;
    void pagina_ric();
    // il fascicolo del bersaglio (1.3.0): i dati, il fascicolo di questa sortita, e lo stato della pagina FASC con le dichiarazioni e i colpi
    // registrati. Fuori dall'impronta: il volo non lo legge
    DatiFascicoli dati_fasc_;
    FascicoloBersaglio fasc_;
    struct StatoFasc {
        int sotto = 0, riga = 0, fonte = 0;     // la sottopagina, la riga della pagina CRITERI, la fonte della FOTO (0 satellite, 1 schizzo)
        std::uint32_t spunte = 0;
        int ruota = 0, scala = 0;               // il riferimento: gradi (a passi di 15) e ingrandimento (×1, ×2, ×4)
        int sposta_x = 0, sposta_y = 0;         // spostamento in punti della pagina
        bool sposta = false;
        std::vector<DichiarazioneFasc> dichiarazioni;
        std::vector<ColpoRoe> colpi;
        int armi_viste = 0, colpi_visti = 0;
        double cannone_s = -10.0;
    } fasc_st_;
    std::unique_ptr<ResaTerreno> resa_fasc_;
    void fasc_riparti();
    void fasc_passo();
    void fasc_tasto(int tasto);
    void fasc_dichiara(Dichiarazione d);
    void pagina_fasc();
    ImmagineFasc fasc_satellite();
    std::vector<Istanza> corpi_fasc(double x, double y, double raggio);   // i corpi del mondo attorno, come istanze da disegnare
    ImmagineFasc fasc_carta() const;
    ImmagineFasc fasc_sagoma(const std::string& modello, bool lato) const;
    struct Ingrandimento {
        std::string zona;
        int livello = 1;
        float u = 0.0f, v = 0.0f;        // attorno a quale punto della zona, in frazioni 0–1 (nodo 110): i rettangoli vengono da qui e dalla geometria
        Rettangolo sorgente, finestra;   // la parte della tela che si raddoppia e dove va
    };
    Ingrandimento ingr_;
    Puntatore puntatore_;
    SistemiAereo sistemi_;
    Avionica avionica_;
    void effetti_avionica();
    void pagina_avionica();
    std::vector<std::uint8_t> sfondo_piano_;   // la carta del teatro sotto la pagina PIAN, finché la scala non cambia
    double sfondo_piano_chiave_[3] = {0.0, 0.0, 0.0};
    Tela pagina_tela_{128, 90};          // le pagine si disegnano qui e si copiano nell'MFD, ×4 a pieno schermo
};

}  // namespace prizrak
