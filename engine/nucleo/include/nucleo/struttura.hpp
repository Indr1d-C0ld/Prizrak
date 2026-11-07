#pragma once
// La struttura del T-6S (nodo 58; dossier 27, dati in data/aerei/prizrak/struttura.toml). Otto zone, ognuna a stadi: sana, deformata, cricca, una via persa, ceduta. Carico contro resistenza,
// cricche che crescono, flutter che cresce con la rigidezza persa, temperatura, fatica. Ogni processo ha un solo numero estratto dal seme: H += h·dt, e l'evento scatta a H ≥ −ln u. Niente
// estrazioni per passo, niente dipendenza dai fotogrammi; e nessun guasto senza una variabile che lo guidi, sempre con un sintomo prima. Il modo in cui le zone si rompono non tocca armi né guida.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/configurazione.hpp"

namespace prizrak {

enum class ZonaStruttura : std::uint8_t { ala_int_s, ala_int_d, ala_est_s, ala_est_d, deriva_s, deriva_d, fusoliera, coda };
inline constexpr int N_ZONE_STRUTTURA = 8;
enum class Stadio : std::uint8_t { sana, deformata, cricca, via_persa, ceduta };

struct DatiStruttura {
    double n_lim = 7.0, massa_d = 21650.0, massa_ali = 2600.0, p_max = 3.5, snervamento = 1.2, u_med = 1.60, u_sigma = 0.05;
    double q_lim = 88000.0, beta_rif = 6.0, q_flutter = 116000.0, flutter_trans = 0.8, flutter_e = 1.5, fuoco_t = 900.0, fuoco_tau = 45.0;
    double cricca_c = 0.015, cricca_m = 3.0, cricca_r = 0.35, via_r = 0.6, isteresi = 0.25, difetto_p = 0.005;
    double m_ala_int = 1100.0, m_ala_est = 420.0, m_deriva = 180.0, m_coda = 500.0;
    // la riparazione dopo il volo, in ore; e quanti danni nascosti sfuggono all'ispezione. STIMA
    double ore_deformata = 24.0, ore_cricca = 72.0, ore_via = 168.0, ore_ceduta = 720.0, p_sfugge = 0.2, rappezzo = 0.95;
    std::vector<double> fatica_n{0.41, 0.53, 0.65, 0.76, 0.88, 1.0}, fatica_cicli{290000.0, 71000.0, 16000.0, 4000.0, 1800.0, 1200.0};
    static DatiStruttura carica(const std::string& percorso);   // un file che manca: i valori di serie
};

struct AriaStruttura {
    double nz = 1.0, massa = 21650.0, p = 0.0, q = 0.0, beta = 0.0, alfa = 0.0, mach = 0.0, t = 0.0;
    bool fuoco[2] = {false, false};   // motore in fiamme, dalla sua parte
};

// Le regole: realistico di serie. Si regolano dalle opzioni; indistruttibile è un preset, non un guasto del gioco
struct RegoleStruttura {
    double u = 1.0;             // moltiplica la resistenza all'ultimate
    double fatica = 1.0, cricca = 1.0, flutter = 1.0;
    bool attiva = true, difetti = true;
};

class Struttura {
public:
    Struttura() = default;
    Struttura(DatiStruttura d, std::uint64_t seme) : d_(std::move(d)), seme_(seme) { azzera(0.0); }

    void azzera(double fatica_iniziale);
    void regole(const RegoleStruttura& r) { r_ = r; }
    const RegoleStruttura& regole() const { return r_; }
    void passo(const AriaStruttura& a, double dt);

    // Quel che le zone rotte fanno al volo: si somma al contributo di flap e carrello
    void aggiungi_a(ContributoAero& c) const;
    double massa_persa() const { return massa_persa_; }
    double dx_baricentro() const { return dx_cg_; }
    bool a_riposo() const { return riposo_; }

    // Una scheggia in una zona. e: quanto ha fatto male, 0–1
    void colpo(ZonaStruttura z, double e);
    void cedi_per_prova(ZonaStruttura z) { riposo_ = false, cede(static_cast<int>(z)); }   // le istantanee e le prove
    Stadio stadio(ZonaStruttura z) const { return zone_[static_cast<int>(z)].stadio; }
    double carico(ZonaStruttura z) const { return zone_[static_cast<int>(z)].lambda; }
    double cricca(ZonaStruttura z) const { return zone_[static_cast<int>(z)].a; }
    double resistenza(ZonaStruttura z) const;
    double temperatura(ZonaStruttura z) const { return zone_[static_cast<int>(z)].t_c; }
    double flutter(ZonaStruttura z) const { return zone_[static_cast<int>(z)].fl; }
    double fatica() const { return d_fatica_; }          // l'indice di Miner: 1 è la fine della vita a fatica
    double vibrazione_g() const { return vibrazione_; }   // il sintomo: ampiezza, per la cabina
    double vibrazione_hz() const { return vibrazione_hz_; }
    bool sovraccarico() const { return sovraccarico_; }   // la spia
    double limite_g(double massa) const;                  // massa × n costante: il fly-by-wire lo rispetta
    std::uint64_t impronta() const;
    const DatiStruttura& dati() const { return d_; }

    // Dopo il volo. L'ispezione trova quasi tutto, e quel che si trova si ripara in tanto tempo. Quel che sfugge o è stato rappezzato resta sulla macchina: una riga di testo sulla flotta
    double ore_riparazione() const;
    std::string dopo_il_volo(double u) const;       // u, in [0,1): dal seme del chiamante, per ciò che sfugge
    void riprendi(const std::string& testo);        // prima del volo
    bool perduta() const;                           // ala interna o fusoliera cedute: non si ripara

    std::vector<std::string>& fatti() { return fatti_; }
    int& pezzi_caduti() { return pezzi_; }
    bool& serbatoio_ala_rotto() { return serbatoio_rotto_; }   // una catena: l'ala che cede apre il serbatoio. Chi chiama lo dice ai sistemi

private:
    struct Zona {
        Stadio stadio = Stadio::sana;
        double lambda = 0.0, a = 0.0, h_def = 0.0, h_cricca = 0.0, t_c = 15.0, fl = 0.0, u = 1.6, u_def = 1.0, u_cri = 1.0, r_vecchio = 1.0;
        bool scricchiolato = false, colpo_secco = false;
    };
    double hash01(int zona, int canale, int n) const;
    double carico_zona(int i, const AriaStruttura& a) const;
    void cambia(int i, Stadio s, const char* cosa);
    void cede(int i);
    void fatica_passo(double nz);

    DatiStruttura d_;
    std::uint64_t seme_ = 1986;
    RegoleStruttura r_;
    std::array<Zona, N_ZONE_STRUTTURA> zone_{};
    double massa_persa_ = 0.0, dx_cg_ = 0.0, vibrazione_ = 0.0, vibrazione_hz_ = 0.0, d_fatica_ = 0.0, t_scossone_ = -1e9;
    double nz_estremo_ = 1.0, nz_opposto_ = 1.0;
    int verso_ = 1;
    bool riposo_ = true, sovraccarico_ = false, serbatoio_rotto_ = false;
    int pezzi_ = 0;
    std::vector<std::string> fatti_;
};

}  // namespace prizrak
