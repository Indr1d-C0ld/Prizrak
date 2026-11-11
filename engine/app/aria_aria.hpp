#pragma once
// I missili aria-aria del Prizrak nella catena d'aggancio (nodo 81, regola aria_aria_081; docs/08_progetto_puntamento_e_cannone.md §3.1–§3.6,
// §5.1–§5.6, §6, §7 e la riga 81 del §8; dossier 29 §4, §13 e 33 §3.3–§3.6). R-27R dalla baia principale con l'eiettore AKU-470; R-73 e R-60M
// dalle baie laterali sul trapezio a rotaia, che è FINZIONE dichiarata (parte dell'aereo inventato). Qui le regole del gioco, senza stato del
// volo, perché si provino da sole: che cosa vede un cercatore infrarosso (la stessa legge di contrasto dell'IRST, con la sua soglia), il
// trapezio coi suoi tempi e i suoi guasti, i limiti di lancio, la zona di lancio misurata facendo volare il missile del gioco (come l'indice di
// sgancio con la bomba e la mira col proietto), l'esito sull'aereo. Al livello di gioco del piano 07 §2: punto materiale con spinta e
// resistenza, la navigazione proporzionale che c'è (nucleo/armi), soglie e tempi dei dossier. Nessuna legge di guida più fine, nessun dettaglio di
// cercatori, spolette o testate oltre ciò che serve al comportamento in gioco. VoloProva tiene lo stato e lo fa avanzare a passo fisso
// (volo_aria_aria.cpp). Dati in data/sensori/aria_aria.toml.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "irst.hpp"
#include "nucleo/armi.hpp"

namespace prizrak {

enum class FamigliaAA : std::uint8_t { nessuna, ir, sar };
FamigliaAA famiglia_aa(const DatiArma& d);   // un missile della famiglia aria_aria: infrarosso o semiattivo

struct DatiMissileAA {
    std::string id;
    double portata_coda_km = 0.0, campo_deg = 2.0, giroscopio_deg = 45.0, aggancio_s = 0.3, sole_deg = 5.0, fondo_terra = 2.0;
    bool tieni_casco = false;
    double g_lancio_max = 7.0, rollio_max_deg_s = 0.0, letale_m = 3.0, fattore_grandi = 1.0, scala_km = 20.0, memoria_s = 2.0;
};
struct DatiTrapezio {
    double porta_s = 0.5, uscita_s = 0.7, rientro_s = 0.9, chiusura_s = 0.5, dopo_lancio_s = 0.3, attesa_s = 12.0, lento = 3.0, p_guasto = 0.005, rotaia_m_s = 0.0;
};
struct DatiAriaAria {
    double rollio_max_deg = 30.0, mach_max = 1.2;
    DatiTrapezio trapezio;
    double eiettore_m_s = 6.0, p_mancata_accensione = 0.0;
    int zona_ogni_passi = 60;
    double zona_passo_s = 1.0 / 60.0, manovra_g = 6.0, margine = 0.97;
    double danno_per_raggio = 1.2;
    double v_guida_min_mach = 0.0;   // 0.83 (D56): sotto, a motore spento, il missile non guida più. 0: nessun limite, come alla 0.82.1. Lo dà il volo con la regola
    std::vector<DatiMissileAA> missili;
    const DatiMissileAA* trova(const std::string& id) const;
    static DatiAriaAria carica(const std::string& percorso);   // lancia std::runtime_error
};

// --- il cercatore infrarosso ---
// Perché non vede, come lo scrive la pagina ARMA
enum class MotivoCercatore : std::uint8_t { vede, fuori_campo, terreno, nube, sole, debole };
const char* testo_motivo(MotivoCercatore m);
struct VistaCercatore {
    MotivoCercatore motivo = MotivoCercatore::fuori_campo;
    double fuori_asse_deg = 0.0, distanza_m = 0.0, rapporto = 0.0;   // rapporto: segnale su soglia, da 1 in su aggancia
    bool vede() const { return motivo == MotivoCercatore::vede; }
};
// Che cosa vede il cercatore da quel punto, con quell'asse (versore) e quel limite fuori asse: lo stesso contrasto dell'IRST (06 §5.3), E = I·τ/R²
// contro una soglia tarata sulla portata d'aggancio in coda del missile nelle condizioni di riferimento dell'IRST. Sole, nubi, terreno, fondo caldo
VistaCercatore vede_ir(const DatiMissileAA& m, const FirmeIR& firme, const DatiIrst& aria, const std::array<double, 3>& pos, const std::array<double, 3>& asse,
                       double limite_deg, const SorgenteIR& s, const AmbienteIrst& a);
// 0.83: quanto vale per quel cercatore una sorgente che è un punto con la sua intensità (un bengala), in volte la soglia: la stessa legge di
// contrasto, senza aspetto e senza Sole. Chi chiama guarda da sé campo, terreno e nubi
double rapporto_ir_punto(const DatiMissileAA& m, const DatiIrst& aria, const std::array<double, 3>& pos, const std::array<double, 3>& punto, double intensita_w_sr,
                         const AmbienteIrst& a);
// fin dove aggancia quell'intensità nelle condizioni di riferimento, contro il cielo (per le prove e per il manuale)
double portata_aggancio_ir_km(const DatiMissileAA& m, const DatiIrst& aria, double intensita_w_sr);

// --- il trapezio a rotaia delle baie laterali (FINZIONE dichiarata) ---
class Trapezio {
public:
    enum class Stato : std::uint8_t { dentro, porta_apre, esce, fuori, rientra, porta_chiude };
    enum class Guasto : std::uint8_t { nessuno, lento, bloccato_dentro, bloccato_fuori };
    void azzera() { *this = {}; }
    void chiedi(bool fuori) { voluto_fuori_ = fuori; }
    bool voluto_fuori() const { return voluto_fuori_; }
    void passo(double dt, const DatiTrapezio& d);
    Stato stato() const { return stato_; }
    bool fuori() const { return stato_ == Stato::fuori; }              // il missile è nel flusso libero: il cercatore vede
    bool chiuso() const { return stato_ == Stato::dentro; }
    double porta() const { return porta_; }                            // 0 chiusa, 1 aperta
    double uscita() const { return uscita_; }                          // 0 dentro, 1 fuori
    double aperto_s() const { return aperto_s_; }                      // da quanto la porta non è chiusa, in tutto
    double fuori_da_s() const { return fuori_da_s_; }                  // da quanto è fuori, questa volta
    Guasto guasto() const { return guasto_; }
    void imposta_guasto(Guasto g) { guasto_ = g; }
    static const char* nome_stato(Stato s);

private:
    Stato stato_ = Stato::dentro;
    Guasto guasto_ = Guasto::nessuno;
    bool voluto_fuori_ = false;
    double porta_ = 0.0, uscita_ = 0.0, aperto_s_ = 0.0, fuori_da_s_ = 0.0;
};

// --- i limiti di lancio (29 §4.1, §13.5) ---
struct StatoLancio {
    double nz = 1.0, rollio_deg = 0.0, rollio_deg_s = 0.0, mach = 0.8, quota_m = 5000.0;
    bool armamento = true, a_terra = false;
};
// vuoto se si può; se no il perché, come lo scrive l'Ekran
std::string limite_lancio(const DatiArma& d, const DatiMissileAA& m, const DatiAriaAria& da, const StatoLancio& s);

// --- il volo di previsione e la zona di lancio (33 §3.6) ---
struct EsitoVoloAA {
    bool colpito = false;        // la spoletta di prossimità è scattata
    bool armato = true;          // falso: è arrivato al bersaglio prima che la spoletta fosse armata
    double t = 0.0, distanza_minima = 1e18, v_fine = 0.0, v_max = 0.0, percorso = 0.0;
};
// Il missile del gioco fatto volare da quel punto con quella velocità (già con l'espulsione, se c'è) contro un bersaglio che va dritto, o che dal
// lancio vira via a `manovra_g` in orizzontale finché non lo ha in coda. Il cercatore tiene sempre: è la previsione del calcolatore
EsitoVoloAA vola_missile(const DatiArma& d, const std::array<double, 3>& pos, const std::array<double, 3>& vel, const std::array<double, 3>& pos_b,
                         const std::array<double, 3>& vel_b, double manovra_g, const Ambito& amb, double passo_s, double v_guida_min_mach = 0.0);
struct ZonaLancio {
    bool valida = false;
    double max_m = 0.0, max2_m = 0.0, min_m = 0.0;   // Dр макс, Dр2 макс, Dр мин
};
// Un limite della zona per volta (0 Dр макс, 1 Dр2 макс, 2 Dр мин): il bersaglio sta lungo `dir` (versore) dal lanciatore, alla distanza cercata,
// con quella velocità. Dentro i limiti dichiarati del missile (portata_min e portata_max del suo file): la zona non li allarga mai
double limite_zona(int quale, const DatiArma& d, const DatiAriaAria& da, const std::array<double, 3>& pos, const std::array<double, 3>& vel,
                   const std::array<double, 3>& dir, const std::array<double, 3>& vel_b, const Ambito& amb);
ZonaLancio calcola_zona(const DatiArma& d, const DatiAriaAria& da, const std::array<double, 3>& pos, const std::array<double, 3>& vel,
                        const std::array<double, 3>& dir, const std::array<double, 3>& vel_b, const Ambito& amb);
// La stessa zona, un volo di previsione per chiamata: nel passo della simulazione se ne fa uno solo, e la zona esce dopo una trentina di passi
// senza fermare il gioco. Le condizioni sono quelle di quando è partita; il risultato è lo stesso di `calcola_zona`, numero per numero
class SolutoreZona {
public:
    void avvia(const std::array<double, 3>& pos, const std::array<double, 3>& vel, const std::array<double, 3>& dir, const std::array<double, 3>& vel_b);
    bool in_corso() const { return in_corso_; }
    bool passo(const DatiArma& d, const DatiAriaAria& da, const Ambito& amb);   // un volo; vero quando la zona è finita
    void ferma() { in_corso_ = false; }
    const ZonaLancio& esito() const { return zona_; }
    int voli() const { return voli_; }   // quanti ne ha fatti l'ultima zona

private:
    void limite_fatto(double valore, const DatiArma& d);
    std::array<double, 3> pos_{}, vel_{}, dir_{}, vel_b_{};
    bool in_corso_ = false;
    int quale_ = 0, fase_ = 0, iter_ = 0, voli_ = 0;
    double si_ = 0.0, no_ = 0.0, r_ = 0.0;
    std::array<double, 3> limiti_{};
    ZonaLancio zona_;
};

// --- l'esito sull'aereo ---
enum class EsitoAereo : std::uint8_t { mancato, danneggiato, abbattuto };
// `caso`: fra 0 e 1, dal seme della sortita e dal numero del missile; `grande`: un trasporto, un E-3, un rifornitore
EsitoAereo esito_aereo(const DatiArma& d, const DatiMissileAA& m, const DatiAriaAria& da, double distanza_m, bool grande, double caso);
// la probabilità di caduta a quella distanza (per le prove e per il manuale)
double p_abbattuto(const DatiArma& d, const DatiMissileAA& m, const DatiAriaAria& da, double distanza_m, bool grande);

}  // namespace prizrak
