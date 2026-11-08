#pragma once
// Flap, aerofreno e carrello in volo (nodo 56; dossier 25 Parte P, dati in data/aerei/prizrak/configurazione.toml). Ogni forza sta nella sua posizione vera: i momenti
// vengono da soli. Una gamba fuori da sola dà la sua imbardata senza che nessuno l'abbia scritta. Niente numeri casuali qui dentro: chi guasta passa i suoi, dal seme.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

// Quel che le superfici aggiungono al modello di volo: coefficienti, e forze e momenti da moltiplicare per q. Tutti zero: non cambia niente
struct ContributoAero {
    double dcl = 0.0, dcd = 0.0, dcm = 0.0, dcll = 0.0;   // CL, CD, Cm, Cl di rollio
    double coda = 1.0;                                     // fattore sull'efficacia dell'equilibratore
    double effetto_suolo = 1.0;                            // vicino al suolo l'ala porta di più: dossier 09 §1.7
    double fx_q = 0.0, fy_q = 0.0, fz_q = 0.0;             // m²: forza = q × questo, assi corpo
    double l_q = 0.0, m_q = 0.0, n_q = 0.0;                // m³: momento = q × questo
    double fz_n = 0.0;                                     // N: il buffet, già in forza
    // la struttura (nodo 58): fattori di stabilità e di comando, massa persa, baricentro. Di serie non cambiano niente
    double f_cnb = 1.0, f_cnr = 1.0, f_cndr = 1.0, f_clda = 1.0, f_clp = 1.0;
    double dm = 0.0, dx_cg = 0.0;                          // kg in meno; metri, positivo in avanti
    double dy_cg = 0.0;                                    // il carico di una baia sola (nodo 75): metri, positivo a destra
};

struct DatiConfigurazione {
    double baricentro_x = 12.28;
    // flap
    std::vector<double> flap_tacche{0.0, 10.0, 20.0, 30.0};
    double flap_t = 6.0, flap_dcl = 0.14, flap_dcd = 0.024, flap_dcm = -0.018, flap_dcll = 0.020, flap_y = 4.0;
    std::vector<std::array<double, 2>> flap_limite{{500.0, 30.0}, {600.0, 20.0}, {700.0, 10.0}, {800.0, 0.0}};
    double flap_danno = 1.25, flap_strappo = 1.5;
    // aerofreno
    double af_area = 2.6, af_corda = 1.9, af_x = 10.5, af_z = 1.2, af_max = 50.0, af_t_ap = 3.0, af_t_ch = 2.0, af_t_ferma = 8.0;
    double af_cn50 = 1.15, af_esp = 0.7, af_q_b = 47300.0, af_alfa_chiude = 15.0, af_alfa_riapre = 12.0;
    std::vector<std::array<double, 2>> af_f_alfa{{8.0, 1.0}, {20.0, 0.6}}, af_f_mach{{0.9, 1.0}, {1.2, 0.8}};
    double af_coda = 0.04, af_buffet = 0.02, af_buffet_max = 0.06, af_strappo_q = 95000.0, af_vano = 0.006;
    // carrello
    double cr_t_portello = 1.5, cr_t_scende = 5.5, cr_t_blocco = 0.5, cr_t_sale = 6.0;
    double cr_v_rientro = 500.0, cr_v_estratto = 550.0, cr_incastra = 1.15, cr_mach = 1.05, cr_v_picco = 650.0, cr_v_port0 = 550.0, cr_v_port1 = 650.0, cr_v_gamba = 800.0;
    double cr_dq_vano = 0.05;
    double em_v0 = 280.0, em_v1 = 450.0, em_t = 10.0, em_rit = 2.0, em_p = 0.7, em_p_fuori = 0.3, em_p_tent = 0.2;
    struct Gamba {
        std::string nome;
        double x = 0.0, y = 0.0, z = 2.0, dq = 0.5, dq_portello = 0.1, dq_traverso = 1.0;
        double k = 4.0e5, c = 6.3e4;   // N/m, N/(m/s): a terra
    };
    std::vector<Gamba> gambe{{"ANTERIORE", 7.4, 0.0, 2.0, 0.25, 0.10, 0.6, 1.8e5, 3.0e4}, {"SINISTRA", -1.6, -2.2, 2.0, 0.55, 0.15, 1.8}, {"DESTRA", -1.6, 2.2, 2.0, 0.55, 0.15, 1.8}};
    // a terra
    double su_mu_rot = 0.03, su_mu_freni = 0.5, su_mu_lat = 0.7, su_mu_rot_erba = 0.08, su_mu_freni_erba = 0.3, su_mu_lat_erba = 0.45;
    double su_freno = 120000.0, su_sterzo0 = 31.0, su_sterzo1 = 8.0, su_v0 = 50.0, su_v1 = 250.0, su_rottura = 4.5, su_erba_kmh = 180.0;

    static DatiConfigurazione carica(const std::string& percorso);   // lancia std::runtime_error; un file che manca: i valori di serie
};

struct ComandiConfigurazione {
    int flap_tacca = 0;
    bool aerofreno = false, carrello_giu = false;
};

// L'aria e l'aereo in questo passo
struct AriaConfigurazione {
    double q = 0.0, ias_kmh = 0.0, mach = 0.0, alfa = 0.0, nz = 1.0, massa = 21650.0, t = 0.0;
    int impianti = 2;          // idraulici: 2 tutto, 1 a metà velocità, 0 fermi
    bool corrente = true;
};

enum class StatoGamba : std::uint8_t { su, apre, scende, blocco, giu, sblocco, sale, chiude, pendente, incastrata, strappata };

class Configurazione {
public:
    Configurazione() = default;
    explicit Configurazione(DatiConfigurazione d) : d_(std::move(d)) {}

    void passo(const ComandiConfigurazione& c, const AriaConfigurazione& a, double dt);
    const ContributoAero& contributo() const { return uscita_; }
    bool a_riposo() const { return riposo_; }   // tutto dentro, niente di rotto: non tocca né la simulazione né l'impronta
    std::uint64_t impronta() const;

    // La bombola: una volta. Vero se l'ha usata adesso. Serve la velocità giusta, e con g alterni si sblocca meglio: u è il numero estratto da chi chiama, in [0,1)
    bool emergenza(const AriaConfigurazione& a, const std::array<double, 3>& u);
    int tentativi_emergenza() const { return tentativi_; }

    // Una scheggia in una delle superfici. quale: 0–1 i flap, 2 l'aerofreno, 3–5 le gambe; u decide come
    void colpo(int quale, double u);

    // --- per gli strumenti, le prove e il disegno ---
    double flap(int lato) const { return flap_[lato].delta; }   // 0 sinistro, 1 destro; gradi
    bool flap_bloccato(int lato) const { return flap_[lato].bloccato; }
    bool flap_strappato(int lato) const { return flap_[lato].strappato; }
    double aerofreno() const { return af_.delta; }              // gradi
    bool aerofreno_bloccato() const { return af_.bloccato; }
    bool aerofreno_strappato() const { return af_.strappato; }
    double gamba(int i) const { return gambe_[i].g; }           // 0 dentro, 1 fuori
    double cricca_gamba(int i) const { return gambe_[i].cricca; }
    double portello(int i) const { return gambe_[i].p; }
    StatoGamba stato_gamba(int i) const { return gambe_[i].stato; }
    bool portello_perso(int i) const { return gambe_[i].portello_perso; }
    bool gamba_bloccata_giu(int i) const { return gambe_[i].stato == StatoGamba::giu; }
    void tutto_giu();     // sul piazzale: fuori e bloccate, da subito
    void gamba_cede(int i, const char* perche);   // un atterraggio troppo duro, un fuori pista
    bool gamba_in_moto(int i) const;
    bool carrello_fuori() const;     // la firma: qualcosa di aperto sotto
    const DatiConfigurazione& dati() const { return d_; }

    // Quel che è successo in questo passo, in parole: chi chiama lo annota e lo svuota. Un pezzo caduto lo dice in pezzi_caduti
    std::vector<std::string>& fatti() { return fatti_; }
    int& pezzi_caduti() { return pezzi_; }
    bool& idraulica_ceduta() { return idraulica_ceduta_; }   // estraendo oltre il picco: un impianto comincia a perdere. Chi chiama lo dice ai sistemi e lo spegne

private:
    struct Flap {
        double delta = 0.0, oltre_s = 0.0;
        bool bloccato = false, strappato = false;
    };
    struct Aerofreno {
        double delta = 0.0;
        bool bloccato = false, strappato = false, alfa_chiuso = false;
    };
    struct Gamba {
        StatoGamba stato = StatoGamba::su;
        double g = 0.0, p = 0.0, t = 0.0, danno_portello = 0.0;
        bool portello_perso = false, em = false;
        double cricca = 0.0;   // una gamba colpita peggiora nel vento, poi si stacca (dossier 27)
        double em_da = 0.0;
    };
    void passo_flap(const ComandiConfigurazione& c, const AriaConfigurazione& a, double dt);
    void passo_aerofreno(const ComandiConfigurazione& c, const AriaConfigurazione& a, double dt);
    void passo_gamba(int i, const ComandiConfigurazione& c, const AriaConfigurazione& a, double dt);
    void forze(const AriaConfigurazione& a);
    double v_eff(const AriaConfigurazione& a) const;

    DatiConfigurazione d_;
    Flap flap_[2];
    Aerofreno af_;
    Gamba gambe_[3];
    ContributoAero uscita_;
    bool riposo_ = true, bombola_ = false;
    int tentativi_ = 0, pezzi_ = 0;
    bool idraulica_ceduta_ = false;
    std::vector<std::string> fatti_;
};

}  // namespace prizrak
