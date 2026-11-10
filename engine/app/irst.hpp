#pragma once
// I sensori passivi aria-aria del Prizrak (nodo 78, regola sensori_078; docs/08_progetto_puntamento_e_cannone.md §3, §5.1–§5.3, §6.1): la firma
// infrarossa degli aerei del mondo, l'IRST sul modello dell'OLS-27 (un sistema solo, coi suoi limiti: dossier 33 §3.2, 02 §2), l'anello del casco
// senza sguardo libero (33 §3.4, decisione 8) e chi risponde al Parol' (32 §7.3). Al livello di gioco del piano 07 §2: soglie, campi e tempi dei
// dossier. La scoperta è per contrasto (06 §5.3): E = I·τ(R)/R² contro una soglia tarata sulla portata dichiarata. Le nubi sulla linea di vista
// accecano, pioggia e foschia accorciano, Sole e nubi illuminate danno falsi bersagli (numeri STIMA, estratti dal generatore col seme).
// Qui niente disegno e niente stato del volo: VoloProva dà la posa, le sorgenti e l'aria, e fa avanzare a passo fisso; il nastro rifà tutto uguale.
// Dati in data/sensori/irst.toml, firma_ir.toml e iff_parol.toml. Non emette (il telemetro laser sì, ma nel 1986 non lo sente nessuno).

#include <array>
#include <cstdint>
#include <functional>
#include <map>
#include <string>
#include <vector>

#include "aggancio.hpp"
#include "nucleo/brandeggio.hpp"
#include "nucleo/casuale.hpp"

namespace prizrak {

class Terreno;

// --- la firma infrarossa (data/sensori/firma_ir.toml) ---

struct ClasseIR {
    std::string id, nome, filtro;   // filtro: caccia, grandi, elicotteri, altri
    std::vector<std::string> tipi;
    std::array<std::array<double, 3>, 3> motore{};   // [coda, fianco, fronte][ridotto, militare, postbruciatore], W/sr
    std::array<double, 3> pelle{};                   // coda, fianco, fronte a Mach 0,9, W/sr
};
struct RegimiIR {
    double crociera = 0.6, salita = 1.0, discesa = 0.0, caccia_decollo = 2.0, caccia_vettore = 1.0, caccia_scorta = 0.6;
};
struct FirmeIR {
    std::vector<ClasseIR> classi;
    int di_serie = 0;
    RegimiIR regimi;
    static FirmeIR carica(const std::string& percorso);   // lancia std::runtime_error
    int classe_di(const std::string& tipo) const;         // l'indice della classe di quel tipo; quella di serie se non c'è
    int classe(const std::string& id) const;              // per id; −1
    // W/sr verso chi guarda. aspetto: 0° chi guarda è davanti al muso (fronte), 90° di fianco, 180° dietro (coda); regime: 0 ridotto, 1 militare,
    // 2 postbruciatore, anche a metà
    double intensita(int classe, double aspetto_deg, double regime, double mach) const;
};
double mach_a(double v_m_s, double quota_m);   // atmosfera tipo

// --- l'IRST (data/sensori/irst.toml) ---

struct FinestraIrst {
    std::string nome;
    double az_deg = 120.0, el_deg = 75.0, ciclo_s = 18.0;
};
struct DatiIrst {
    double az_max_deg = 60.0, el_min_deg = -15.0, el_max_deg = 60.0;
    std::vector<double> maschera_az_deg, maschera_el_deg;
    std::vector<FinestraIrst> finestre;
    double passo_az_deg = 10.0, passo_el_deg = 5.0;
    double portata_coda_km = 50.0, portata_fronte_km = 15.0, intensita_rif_w_sr = 1000.0, quota_rif_m = 5000.0, visibilita_rif_m = 30000.0;
    double aggancio_frazione = 0.7, fondo_terra = 2.5, fondo_da_deg = 0.0, fondo_a_deg = -3.0;
    int tracce_max = 10;
    double molecolare_suolo = 0.08, molecolare_scala_m = 3000.0, molecolare_quota = 0.01, aerosol_scala_m = 1500.0, lambda_um = 4.0;
    double pioggia_base = 0.3, pioggia_per_mm_h = 0.07, pioggia_max = 1.0;
    double velocita_deg_s = 25.0, memoria_s = 3.0, precisione_ang_primi = 5.0, passaggio_casco_s = 0.75;
    double laser_min_m = 300.0, laser_max_aria_m = 3000.0, laser_max_terra_m = 5000.0, laser_precisione_m = 10.0;
    double sole_cieco_deg = 4.0, sole_falso_deg = 8.0, nubi_per_ciclo = 1.5, nubi_sole_min_deg = 5.0, nubi_distanza_m = 60000.0, durata_cicli = 1.0;
    double vs_larghezza_deg = 3.0, vs_el_min_deg = -10.0, vs_el_max_deg = 50.0, vs_aggancio_min_s = 1.0, vs_aggancio_max_s = 3.0, vs_soglia = 1.2;
    double opt_raggio_deg = 2.5, opt_aggancio_s = 0.3, anello_raggio_deg = 2.5;
    double casco_az_max_deg = 60.0, casco_el_min_deg = -15.0, casco_el_max_deg = 60.0, casco_velocita_deg_s = 20.0, casco_vista_az_deg = 24.0, casco_vista_el_deg = 14.0;
    double identifica_irst_m = 3000.0, identifica_irst_s = 2.0, occhio_per_apertura = 200.0;
    double terra_ogni_s = 10.0, terra_scade_s = 30.0, terra_proprio_m = 3000.0;
    static DatiIrst carica(const std::string& percorso);   // lancia std::runtime_error

    // l'estinzione in 1/km a quella quota, con quella visibilità e quella pioggia (06 §5.2)
    double estinzione_km(double quota_m, double visibilita_m, double pioggia_mm_h) const;
    // la soglia di scoperta in W/sr/km², dalla portata in coda nelle condizioni di riferimento
    double soglia() const;
    // fin dove si scopre quell'intensità con quell'estinzione; k moltiplica la soglia (aggancio, fondo)
    double portata_km(double intensita_w_sr, double estinzione, double k = 1.0) const;
    double soglia_aggancio() const { return 1.0 / (aggancio_frazione * aggancio_frazione); }   // quante volte la soglia: il 70% della portata, senza l'aria
    double el_min_a(double az_deg) const;   // il limite in basso a quell'azimut, con quel che copre il muso
};

// Un aereo del mondo come sorgente infrarossa: lo dà VoloProva dal calendario, dai caccia e dagli E-3
struct SorgenteIR {
    int id = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
    std::array<double, 3> avanti{0, 1, 0};
    int classe = 0;
    double regime = 0.6;
    double apertura_m = 30.0;
};
struct PosaIrst {
    std::array<double, 3> pos{}, avanti{0, 1, 0}, destra{1, 0, 0}, giu{0, 0, -1};
};
// L'aria e la luce di questo passo
struct AmbienteIrst {
    double visibilita_m = 45000.0;
    std::function<double(double, double, double)> pioggia;                              // mm/h in quel punto; vuota: asciutto
    std::function<bool(double, double, double, double, double, double)> nube;           // una nube fra i due punti; vuota: sereno
    bool sole_su = false;
    std::array<double, 3> sole{0, 0, 1};   // verso il Sole, nel mondo
    double sole_el_deg = 0.0, copertura = 0.0;
    const Terreno* terreno = nullptr;      // per la linea di vista; nullptr: niente rilievi
};
struct ComandoIrst {
    bool acceso = false;
    int finestra = 0;
    double centro_az = 0.0, centro_el = 0.0;   // della finestra, gradi dall'asse
    bool laser = true;
    bool vs = false;                           // ВС: la fascia verticale al posto della finestra
};

// Perché non vede, come lo scrive la pagina
enum class MotivoIrst : std::uint8_t { vede, fuori_campo, cellula, terreno, nube, sole, debole };
const char* testo_motivo(MotivoIrst m);
struct VistaIrst {
    MotivoIrst motivo = MotivoIrst::fuori_campo;
    double az = 0, el = 0, distanza_m = 0;   // dall'asse dell'aereo, gradi
    double rapporto = 0.0;                   // segnale su soglia: da 1 in su si scopre
    double intensita = 0.0, estinzione = 0.0;
    bool vede() const { return motivo == MotivoIrst::vede; }
};

struct TracciaIrst {
    int numero = 0;
    int vero = -1;                       // l'id della sorgente; −1: un falso. Mai mostrato al pilota
    StatoTraccia stato = StatoTraccia::insegue;
    std::array<double, 3> dir{0, 1, 0};  // nel mondo, all'ultima misura
    double az = 0, el = 0;               // dall'asse, all'ultima misura
    double eta_s = 0.0, rapporto = 0.0;
    double distanza_m = -1.0;            // dal telemetro laser; −1: la direzione sola
    bool vista_nel_ciclo = true;
    bool falso() const { return vero < 0; }
};

enum class EsitoIrst : std::uint8_t { niente, agganciato, nessun_bersaglio, perso };

class Irst {
public:
    void imposta(const DatiIrst& d, const FirmeIR& f, std::uint64_t seme);
    void azzera();
    // Quel che l'IRST vede di una sorgente adesso: campo, cellula, terreno, nubi, Sole, contrasto
    VistaIrst vede(const PosaIrst& p, const SorgenteIR& s, const AmbienteIrst& a) const;
    // Un passo della simulazione
    void passo(double dt, const PosaIrst& p, const ComandoIrst& c, const std::vector<SorgenteIR>& sorgenti, const AmbienteIrst& a);
    // Aggancio su una direzione (dall'asse, gradi) dentro quel raggio, dopo quel tempo: ОПТ, il casco, la voce della lista. Lo decide il passo
    void chiedi_aggancio(double az, double el, double raggio_deg, double tra_s, double k_soglia = 1.0);
    bool chiedi_aggancio_traccia(int numero, const PosaIrst& p);   // su una traccia della scansione: falso se non c'è
    void lascia();
    const std::vector<TracciaIrst>& tracce() const { return tracce_; }
    const TracciaIrst* agganciata() const;   // AGGANCIATO o MEMORIA
    bool in_aggancio() const { return richiesta_.attiva; }
    EsitoIrst esito() { const EsitoIrst e = esito_; esito_ = EsitoIrst::niente; return e; }   // da consumare
    double fase() const { return fase_; }   // della scansione, 0–1
    std::array<double, 4> finestra_ora() const { return finestra_ora_; }   // az0, az1, el0, el1 dell'ultimo passo
    int falsi() const { return falsi_; }    // quanti falsi ha fatto finora: per le prove
    const DatiIrst& dati() const { return d_; }
    const FirmeIR& firme() const { return f_; }

private:
    struct Richiesta {
        bool attiva = false;
        double az = 0, el = 0, raggio = 0, tra_s = 0, k = 1.0;
    };
    void misura(TracciaIrst& t, const PosaIrst& p, const SorgenteIR& s, const VistaIrst& v, const ComandoIrst& c);
    void passo_agganciata(double dt, const PosaIrst& p, const ComandoIrst& c, const std::vector<SorgenteIR>& sorgenti, const AmbienteIrst& a);
    void fine_ciclo(const PosaIrst& p, const AmbienteIrst& a, const std::array<double, 4>& f);
    void vista_in_scansione(const PosaIrst& p, const SorgenteIR& s, const VistaIrst& v, const ComandoIrst& c);
    DatiIrst d_;
    FirmeIR f_;
    std::uint64_t seme_ = 1986;
    Casuale caso_{1986};
    std::vector<TracciaIrst> tracce_;
    int agganciata_ = 0;        // il numero della traccia agganciata; 0 nessuna
    int prossimo_ = 1;
    double fase_ = 0.0;
    std::array<double, 4> finestra_ora_{};
    Richiesta richiesta_;
    std::map<int, double> sosta_vs_;   // ВС: da quanto ogni sorgente sta nella fascia
    double az_prima_ = 0, el_prima_ = 0;
    bool ha_prima_ = false;
    EsitoIrst esito_ = EsitoIrst::niente;
    int falsi_ = 0;
};

// --- il casco (33 §3.4): l'anello, in gradi dall'asse dell'aereo ---
struct AnelloCasco {
    double az = 0.0, el = 0.0;
    // al centro della vista fissa, dentro i limiti veri del casco
    void centra(double vista_az, double vista_el, const DatiIrst& d);
    // il comando di brandeggio lo sposta, a non più di 20°/s, dentro i limiti del casco e dentro la vista
    void muovi(const ComandoBrandeggio& c, double dt, double vista_az, double vista_el, const DatiIrst& d);
};

// --- chi risponde al Parol' (data/sensori/iff_parol.toml, dossier 32 §7.3) ---
struct DatiIff {
    double durata_s = 1.0, portata_m = 80000.0, campo_deg = 60.0;
    std::vector<std::string> basi, tipi;
    static DatiIff carica(const std::string& percorso);   // lancia std::runtime_error
    bool ha_parol(const std::string& tipo, const std::string& base) const;   // un reparto sovietico con un tipo che lo ha
};

// I modi di combattimento vicino, nel ciclo del tasto (08 §5.5)
enum class ModoVicino : std::uint8_t { nessuno, vs, opt, shlem, fi0 };
const char* nome_modo_vicino(ModoVicino m);   // ВС, ОПТ, ШЛЕМ, Фи0

}  // namespace prizrak
