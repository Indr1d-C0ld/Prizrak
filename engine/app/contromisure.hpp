#pragma once
// Le contromisure (nodo 83, regola contromisure_083; docs/07_progetto_armi_e_balistica.md §6, dossier 31 §6 e §4.6, 06 §6, 02 §4 e §7).
// Bengala e nubi di chaff come oggetti del mondo, di chiunque li lanci; il cercatore infrarosso che punta il baricentro d'intensità nel suo
// campo; il disturbatore di bordo come macchina a stati sui radar che agganciano; l'avvisatore di lancio. Qui le regole del gioco, senza stato
// del volo, perché si provino da sole; VoloProva le fa avanzare a passo fisso (volo_contromisure.cpp).
// Al livello di gioco del piano 07 §2: baricentro d'intensità, RCS della nube, rapporto fra disturbo e segnale come soglia. Nessuna tecnica di
// disturbo oltre il nome e l'effetto in gioco, nessun dettaglio di cercatori o di contro-contromisure oltre la classe.
// Niente dadi dove basta la geometria (31 §6.3): il solo caso è il rifiuto dei cercatori di classe 3 e la riuscita d'un ciclo del disturbo,
// estratti dal seme. Il chaff non ha codice suo sui radar: la nube è un'eco nel cielo, e la cella, il notch e la traccia M su N di
// nucleo/radar fanno il resto. Dati in data/sensori/contromisure.toml.

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "aria_aria.hpp"
#include "irst.hpp"
#include "nucleo/armi.hpp"
#include "nucleo/radar.hpp"

namespace prizrak {

class Terreno;

struct DatiBengala {
    std::string id, nome;
    double massa_g = 84.0, composizione_g = 50.0, durata_s = 3.5, intensita_w_sr = 2500.0, salita_s = 0.15, espulsione_m_s = 30.0, cd_area_m2 = 0.00056, quota_max_m = 12000.0;
};
struct DatiNube {
    std::string id, nome;
    std::vector<double> f_ghz, sigma_m2;
    double fioritura_s = 0.3, tau_s = 0.3, caduta_m_s = 0.3, dispersione_s = 240.0, fine_s = 900.0;
    FirmaRadar firma = FirmaRadar::costante(1.0);
};
struct DatiDifesaRadar {
    std::string radar;
    double js_cattura_db = 0.0;
    std::array<double, 2> riacquisizione_s{2.0, 10.0};
};
struct DatiDisturbatore {
    std::string nome = "Gardeniya";
    double f_min_ghz = 8.0, f_max_ghz = 12.0, erp_w = 200.0, riscaldamento_s = 60.0, trascina_s = 3.0, riprova_s = 5.0, larghezza_db = 3.0, js_cattura_db = 0.0;
    std::array<double, 2> riacquisizione_s{2.0, 10.0};
    std::vector<std::string> home_on_jam;
    std::vector<DatiDifesaRadar> radar;
    const DatiDifesaRadar* difesa(const std::string& nome_radar) const;
    bool hoj(const std::string& arma) const;
};
struct DatiAvvisatore {
    std::string nome = "Mak-UL";
    double portata_m = 9000.0, coda_deg = 100.0, el_min_deg = -20.0, ritardo_s = 0.5, tiene_s = 4.0;
    bool bengala_falsi = true;
};
struct DatiClasseCercatore {
    std::string arma;
    int classe = 2;
    double p_rifiuto = 0.0;
};
struct DatiProgramma {
    int salve = 1;
    double intervallo_s = 0.0;
};
struct DatiCaricoCM {
    std::string tipo, bengala, chaff;
    int n_bengala = 0, n_chaff = 0;
};
struct DatiContromisure {
    std::vector<DatiBengala> bengala;
    std::vector<DatiNube> chaff;
    std::array<double, 3> vantaggio{1.0, 2.5, 2.5};
    std::vector<DatiClasseCercatore> cercatori;
    DatiDisturbatore disturbatore;
    DatiAvvisatore avvisatore;
    std::vector<DatiProgramma> programmi;
    std::vector<DatiCaricoCM> carichi;
    double visto_notte_m = 30000.0, visto_giorno_m = 5000.0, quota_incendio_m = 450.0, quota_fattore = 0.4;
    double fra_cartucce_s = 0.1, caccia_fra_lanci_s = 1.0, caccia_entro_m = 8000.0;
    bool automatico = true;
    double v_guida_min_mach = 1.0, jarrett_kg = 3175.0;
    int tipo_bengala(const std::string& id) const;   // −1 se manca
    int tipo_chaff(const std::string& id) const;
    const DatiClasseCercatore* cercatore(const std::string& arma) const;
    const DatiCaricoCM* carico(const std::string& tipo) const;
    static DatiContromisure carica(const std::string& percorso);   // lancia std::runtime_error
};

// D56: la distanza a cui valutare il soffio d'una carica di W kg di TNT scoppiata a d metri: a pari picco la durata conta (16 §2.5), e la
// distanza di danno d'una carica piccola si accorcia del fattore di Jarrett (16 §2.6). Chi chiama passa questa distanza alla legge del picco
double distanza_soffio_jarrett(double d_m, double W_kg, double jarrett_kg);

// Un bengala in aria. `di_chi`: l'id dell'aereo che l'ha lanciato (1 il Prizrak)
struct BengalaCM {
    int id = 0, di_chi = 0, tipo = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, t = 0;
    double sul_suolo_al_lancio = 0.0;
};
// Una nube di chaff
struct NubeCM {
    int id = 0, di_chi = 0, tipo = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0, t = 0;
};
enum class TipoEventoCM : std::uint8_t { bengala_a_terra, bengala_spento, nube_finita };
struct EventoCM {
    TipoEventoCM tipo = TipoEventoCM::bengala_spento;
    int id = 0, di_chi = 0;
    double x = 0, y = 0, z = 0;
};

// Quel che un cercatore infrarosso in volo sta guardando: lo tiene chi tiene il missile
struct StatoCercatoreCM {
    bool ha = false;
    std::array<double, 3> guarda{0, 1, 0};   // la direzione, nel mondo
    bool sedotto = false;                    // sta seguendo un bengala e il bersaglio è fuori dal campo
    bool detto = false;                      // già scritto nel registro
};
struct VistaCM {
    bool vede = false;       // c'è qualcosa nel campo
    bool sedotto = false;    // e non è il bersaglio
    Riferimento rif;         // dove punta: il baricentro
    double frazione = 0.0;   // quanta parte dell'intensità nel campo è dei bengala
    int bengala = 0;         // quanti ne ha nel campo
};

enum class StatoDisturbo : std::uint8_t { spento, riscalda, attesa, emette };
const char* nome_stato(StatoDisturbo s);
// Un radar che in questo passo tiene il Prizrak agganciato, come lo vede il disturbatore
struct RadarAgganciato {
    const Radar* radar = nullptr;
    double sigma_m2 = 1.0;   // la firma del Prizrak verso quel radar, adesso
};
enum class FaseDisturbo : std::uint8_t { libero, trascina, rotto, resiste };
struct RadarDisturbato {
    const Radar* radar = nullptr;
    FaseDisturbo fase = FaseDisturbo::libero;
    double fino = 0.0, js_db = 0.0;
    std::uint64_t cicli = 0;
    int rotture = 0;
};

class Contromisure {
public:
    using Vento = std::function<std::array<double, 2>(double, double, double)>;
    void imposta(const DatiContromisure& d, std::uint64_t seme);
    const DatiContromisure& dati() const { return d_; }
    void seme(std::uint64_t s) { seme_ = s; }
    // --- bengala e chaff nel mondo ---
    // `lato`: il versore dell'espulsione (perpendicolare alla fusoliera). Sopra la quota massima il bengala non si accende: 0
    int lancia_bengala(int tipo, int di_chi, const std::array<double, 3>& pos, const std::array<double, 3>& vel, const std::array<double, 3>& lato, double sul_suolo);
    int lancia_chaff(int tipo, int di_chi, const std::array<double, 3>& pos, const std::array<double, 3>& vel);
    void passo(double dt, const Terreno* terreno, const Vento& vento);
    const std::vector<BengalaCM>& bengala() const { return bengala_; }
    const std::vector<NubeCM>& nubi() const { return nubi_; }
    std::vector<EventoCM>& eventi() { return eventi_; }   // da consumare
    double intensita(const BengalaCM& b) const;           // W/sr adesso, in 3–5 µm
    double frazione_eco(const NubeCM& n) const;           // quanta parte dell'eco piena fa adesso: fioritura e dispersione
    const FirmaRadar& firma(const NubeCM& n) const { return d_.chaff[static_cast<std::size_t>(n.tipo)].firma; }
    int lanciati_bengala() const { return n_bengala_; }
    int lanciate_nubi() const { return n_nubi_; }

    // --- il cercatore infrarosso contro i bengala (31 §6.3) ---
    // Il bersaglio come lo vede il cercatore senza contromisure (`vista`, da vede_ir) e i bengala che ci sono: dove guarda adesso. `chiave`:
    // il numero del missile, per l'estrazione del rifiuto (classe 3)
    VistaCM cercatore(const std::string& arma, const DatiMissileAA& m, const DatiIrst& aria, const std::array<double, 3>& pos, StatoCercatoreCM& st, const VistaCercatore& vista,
                      const Riferimento& bersaglio, const AmbienteIrst& a, std::uint64_t chiave) const;

    // --- il disturbatore ---
    void comando_disturbo(int posizione);   // 0 spento, 1 attesa, 2 inganno: il selettore
    void guasto_disturbo(bool si) { guasto_ = si; }
    StatoDisturbo stato_disturbo() const { return stato_; }
    bool emette() const { return emette_ora_; }   // in questo passo ripete un radar che lo illumina in banda
    // Un passo: i radar che tengono il Prizrak agganciato in questo passo. Chi è in banda viene ripetuto: l'aggancio cade o resiste
    void passo_disturbo(double t, double dt, double px, double py, double pz, const std::vector<RadarAgganciato>& radar);
    // Quel radar tiene ancora, per un'arma di quel tipo? Falso se il suo aggancio è rotto; ma chi punta la sorgente del disturbo (home-on-jam)
    // tiene lo stesso finché il disturbatore emette
    bool tiene(const Radar* r, const std::string& arma) const;
    bool rotto(const Radar* r) const;
    const std::vector<RadarDisturbato>& disturbati() const { return disturbati_; }
    int rotture() const { return rotture_; }
    double emesso_s() const { return emesso_s_; }
    // il rapporto J/S in dB contro quel radar a quella distanza con quella firma (06 §6.4, autoprotezione, ripetitore: il J/S grezzo)
    double js_db(const DatiRadar& r, double distanza_m, double sigma_m2) const;
    double burn_through_m(const DatiRadar& r, double sigma_m2) const;   // dove J/S vale la soglia di quel radar

    // --- l'avvisatore di lancio ---
    // Una fiamma (un motore a razzo che brucia, o un bengala altrui) in quel punto: la vede? `avanti`, `giu`: gli assi dell'aereo nel mondo
    bool avvisatore_vede(const std::array<double, 3>& pos, const std::array<double, 3>& avanti, const std::array<double, 3>& giu, const std::array<double, 3>& fiamma, double* settore_deg = nullptr) const;

    std::uint64_t impronta() const;
    double caso(std::uint64_t a, std::uint64_t b) const;

private:
    DatiContromisure d_;
    std::uint64_t seme_ = 1986;
    std::vector<BengalaCM> bengala_;
    std::vector<NubeCM> nubi_;
    std::vector<EventoCM> eventi_;
    int n_bengala_ = 0, n_nubi_ = 0;
    StatoDisturbo stato_ = StatoDisturbo::spento;
    double caldo_s_ = 0.0, emesso_s_ = 0.0, t_ = 0.0;
    int voluto_ = 0;
    bool guasto_ = false, emette_ora_ = false;
    std::vector<RadarDisturbato> disturbati_;
    int rotture_ = 0;
};

}  // namespace prizrak
