#pragma once
// Il radar aria-aria del Prizrak (nodo 80, regola radar_080; docs/08_progetto_puntamento_e_cannone.md §3.1–§3.6, §4.4, §5, §6.1, §7 e la riga 80
// del §8), sul modello dell'N010 «Zhuk» per tutto il periodo: anacronismo dichiarato (decisione 7). Al livello di gioco del piano 07 §2: la stessa
// equazione calibrata dei radar del mondo (nucleo/radar: K_r, Swerling 1, linea di vista, pioggia), con le portate, i settori e i tempi dei dossier
// 02 §3 e 33 §3. Niente elaborazione del segnale, niente contromisure (nodo 83), nessun modo aria-superficie.
// Scoperta a barre nel settore scelto (ОБЗ: echi; СНП: fino a 10 tracce con la loro qualità), inseguimento continuo di un bersaglio solo (РНП),
// memoria e perdita. In coda e guardando in basso vede meno lontano; chi vola al traverso cade nella tacca Doppler; il terreno copre.
// Qui niente disegno e niente stato del volo: VoloProva dà la posa, i bersagli e l'aria e fa avanzare a passo fisso; le estrazioni vengono da un
// generatore a contatore (seme della sortita, bersaglio, quadro): il nastro rifà tutto uguale. Dati in data/radar/prizrak_radar.toml.
// Emette: lobo principale dove guarda, lobi laterali altrove (guadagno_verso), per gli ascoltatori della difesa e per gli avvisatori degli aerei.

#include <algorithm>
#include <array>
#include <cstdint>
#include <deque>
#include <map>
#include <string>
#include <vector>

#include "aggancio.hpp"
#include "irst.hpp"
#include "nucleo/radar.hpp"

namespace prizrak {

struct SettoreRadar {
    std::string nome;
    double az_deg = 50.0;
};

struct DatiRadarBordo {
    DatiRadar eq;   // l'equazione comune: portata di riferimento, σ di riferimento, Pfa, tacca Doppler, banda, potenza, guadagno, lobi laterali
    double az_max_deg = 90.0, el_min_deg = -40.0, el_max_deg = 56.0;
    std::vector<SettoreRadar> settori;
    int settore_di_serie = 1;
    std::vector<int> barre{1, 2, 4};
    int barre_di_serie = 2;   // indice in barre
    double passo_barra_deg = 2.5, fascio_deg = 3.5, velocita_scansione_deg_s = 60.0, inversione_s = 0.15;
    double coda = 0.5, basso = 0.6, basso_da_deg = 0.0, basso_a_deg = -2.0, aggancio_frazione = 0.7, guasto_portata = 0.7;
    double potenza_ridotta = 1.0 / 3.0;
    int tracce_max = 10, echi_max = 24, m = 2, n = 3;
    double memoria_s = 3.0, aggancio_s = 1.5, aggancio_traccia_s = 1.0, da_irst_s = 0.5, a_irst_s = 0.75, da_casco_s = 0.75;
    double velocita_deg_s = 60.0, precisione_m = 10.0, precisione_ang_deg = 0.25, scansione_m = 150.0, scansione_ang_deg = 1.0;
    double vs_larghezza_deg = 3.0, vs_el_min_deg = -10.0, vs_el_max_deg = 50.0, vs_aggancio_min_s = 1.0, vs_aggancio_max_s = 3.0, vs_ciclo_s = 2.5;
    double opt_raggio_deg = 2.5;
    double riscaldamento_s = 30.0, classe_s = 2.0;
    double dietro_db = -40.0, perdite_db = 3.0;
    double mtbf_h = 50.0, p_scheggia = 0.05;
    double scale_km[3] = {20.0, 40.0, 80.0};
    std::vector<std::string> beryoza_tipi;
    static DatiRadarBordo carica(const std::string& percorso);   // lancia std::runtime_error

    double soglia_aggancio() const { const double f = aggancio_frazione; return 1.0 / (f * f * f * f); }   // quante volte la SNR di scoperta
    // la portata (Pd 0,5) su quella σ: di fronte o in coda, in alto o in basso, a piena potenza o ridotta; k moltiplica la SNR chiesta
    double portata_km(double sigma_m2, bool in_coda, double in_basso, bool ridotta, double k = 1.0) const;
    double quadro_s(int settore, int barre_i) const;   // il tempo di un quadro con quel settore e quelle barre
    double mezzo_settore(int settore) const;
    int quante_barre(int barre_i) const { return barre[static_cast<std::size_t>(std::clamp(barre_i, 0, static_cast<int>(barre.size()) - 1))]; }
};

// Un aereo del mondo come lo vede il radar: posizione, velocità, sezione radar del tipo
struct BersaglioAria {
    int id = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
    double sigma_m2 = 5.0;
};

enum class ModoRadar : std::uint8_t { obz, snp };                                   // scelto dal pilota
enum class StatoRadar : std::uint8_t { spento, riscalda, pronto, scoperta, aggancia, rnp };
const char* nome_modo_radar(ModoRadar m);     // ОБЗ, СНП
const char* nome_stato_radar(StatoRadar s);

struct ComandoRadar {
    int leva = 0;              // PUL: 0 spento, 1 ГОТ (caldo e zitto: emette solo per un aggancio chiesto), 2 ИЗЛ (cerca ed emette)
    bool alimentato = true;    // la corrente, l'apparato non fuori uso, in volo
    bool degradato = false;    // a tratti: vede meno lontano
    ModoRadar modo = ModoRadar::obz;
    int settore = 1, barre = 2;
    double centro_az = 0.0, centro_el = 0.0;
    bool ridotta = false;      // POT.RID
    bool vs = false;           // ВС: la fascia verticale
    // 0.81 (D45, regola aria_aria_081): la scansione è riferita all'orizzonte e alla prua, non all'asse dell'aereo: col muso su o in virata il
    // settore resta dove il pilota lo ha messo. I limiti meccanici dell'antenna restano quelli, dall'asse (`vede`)
    bool stabilizzato = false;
};

enum class MotivoRadar : std::uint8_t { vede, fuori_campo, terreno, notch, debole };
const char* testo_motivo(MotivoRadar m);
struct VistaRadar {
    MotivoRadar motivo = MotivoRadar::fuori_campo;
    double az = 0, el = 0, distanza_m = 0;
    double snr = 0.0, rapporto = 0.0;   // rapporto: SNR su quella di scoperta (Pd 0,5); da 1 in su si tiene
    double pd = 0.0, chiusura_m_s = 0.0, sigma = 0.0, in_basso = 0.0;
    bool in_coda = false;
    bool vede() const { return motivo == MotivoRadar::vede; }
};

struct TracciaBordo {
    int numero = 0;
    int vero = 0;                         // l'id del bersaglio. Mai mostrato al pilota
    StatoTraccia stato = StatoTraccia::cerca;   // cerca: un'eco della scoperta; insegue: traccia di СНП; agganciato, memoria: РНП
    std::array<double, 3> dir{0, 1, 0};   // nel mondo, all'ultima misura
    double az = 0, el = 0, distanza_m = 0, chiusura_m_s = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0;   // stimati; la velocità solo dopo due battute, o in РНП
    bool ha_velocita = false;
    double eta_s = 0.0, rapporto = 0.0, qualita = 0.0;
    double t_misura = 0.0;
    std::deque<bool> esiti;
    bool vista_nel_quadro = true;
};

enum class EsitoRadar : std::uint8_t { niente, agganciato, nessun_bersaglio, perso };

class RadarBordo {
public:
    void imposta(const DatiRadarBordo& d, std::uint64_t seme);
    void azzera();
    VistaRadar vede(const PosaIrst& p, const std::array<double, 3>& vel, const BersaglioAria& b, const AmbienteIrst& a, const ComandoRadar& c) const;
    void passo(double dt, const PosaIrst& p, const std::array<double, 3>& vel, const ComandoRadar& c, const std::vector<BersaglioAria>& bersagli, const AmbienteIrst& a);
    bool chiedi_aggancio(double az, double el, double raggio_deg, double tra_s, double k_soglia = 1.0);   // falso se non è pronto
    bool chiedi_aggancio_traccia(int numero, const PosaIrst& p);
    void lascia();
    const std::vector<TracciaBordo>& tracce() const { return tracce_; }
    const TracciaBordo* agganciata() const;   // AGGANCIATO o MEMORIA
    bool in_aggancio() const { return richiesta_.attiva; }
    EsitoRadar esito() { const EsitoRadar e = esito_; esito_ = EsitoRadar::niente; return e; }
    StatoRadar stato() const { return stato_; }
    bool caldo() const { return caldo_s_ >= d_.riscaldamento_s; }
    double caldo_s() const { return caldo_s_; }
    bool emette() const { return stato_ == StatoRadar::scoperta || stato_ == StatoRadar::aggancia || stato_ == StatoRadar::rnp; }
    double fase() const { return fase_; }
    std::uint64_t quadri() const { return quadri_; }
    std::array<double, 4> settore_ora() const { return settore_ora_; }   // az0, az1, el0, el1 dall'asse
    // il guadagno dell'antenna verso quel punto, in dBi: il lobo principale dove il fascio guarda (il settore spazzato, o il bersaglio tenuto),
    // i lobi laterali nel resto del semispazio davanti, quasi niente dietro
    double guadagno_verso(const PosaIrst& p, double x, double y, double z) const;
    const DatiRadarBordo& dati() const { return d_; }
    std::uint64_t impronta() const;

private:
    struct Richiesta {
        bool attiva = false;
        double az = 0, el = 0, raggio = 0, tra_s = 0, k = 1.0;
    };
    void misura(TracciaBordo& t, const PosaIrst& p, const BersaglioAria& b, const VistaRadar& v, bool continua);
    void battuta(const PosaIrst& p, const BersaglioAria& b, const VistaRadar& v, const ComandoRadar& c);
    void fine_quadro(const ComandoRadar& c);
    void passo_agganciata(double dt, const PosaIrst& p, const std::array<double, 3>& vel, const ComandoRadar& c, const std::vector<BersaglioAria>& bersagli, const AmbienteIrst& a);
    void aggancia(const PosaIrst& p, const BersaglioAria& b, const VistaRadar& v);
    double pericolo(const TracciaBordo& t) const;   // più basso, più pericoloso: il tempo che manca, o la distanza
    DatiRadarBordo d_;
    std::uint64_t seme_ = 1986;
    std::vector<TracciaBordo> tracce_;
    int agganciata_ = 0, prossimo_ = 5001;
    double fase_ = 0.0, caldo_s_ = 0.0, t_ = 0.0;
    std::uint64_t quadri_ = 0;
    std::array<double, 4> settore_ora_{};
    Richiesta richiesta_;
    std::map<int, double> sosta_vs_;
    double az_prima_ = 0, el_prima_ = 0;
    bool ha_prima_ = false;
    StatoRadar stato_ = StatoRadar::spento;
    EsitoRadar esito_ = EsitoRadar::niente;
    double snr_rif_ = 1.0, k_r_ = 0.0;
    bool stab_ = false;        // l'ultimo comando: per `guadagno_verso`
};

}  // namespace prizrak
