#pragma once
// Il tubo e il cestello del contenitore UPAZ, il contatto, il travaso e il distacco (correzione 0.90.1, regola rifornimento_0901; progetto
// docs/11 §6.1–§6.6, decisioni R4-A e R6-A). Due oggetti del mondo legati alla finestra di coda del contenitore, con uno stato nel passo: quanto
// tubo è fuori, dove sta la bocca del cestello rispetto all'equilibrio e con che velocità, se è sulla sonda. L'operatore della cisterna è una
// macchina a stati semplice: svolge il tubo sul tratto dritto quando il Prizrak è vicino, lo riavvolge prima della virata, chiude dopo tre
// tentativi falliti di fila o a travaso finito. Le luci del contenitore vengono dallo stato.
//
// Livello di gioco (docs/07 §2): l'equilibrio dai numeri NASA d'un altro contenitore, un oscillatore smorzato attorno a lui spinto dalla
// turbolenza di Dryden (col seme suo), dall'onda di prua del Prizrak e da una lieve corrente dietro il contenitore; tutti i numeri stanno in
// data/aerei/cisterne/upaz.toml, riga per riga col grado di confidenza. Deterministico: avanza col passo; ogni estrazione è una funzione del
// seme della sortita, del numero del tentativo e d'un contatore. Il disegno legge soltanto.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/volo.hpp"

namespace prizrak {

struct DatiUpaz {
    // il tubo e il tamburo
    double tubo_m = 28.0;              // tubo svolto [M]
    double corsa_m = 14.0;             // la zona di travaso, corsa del tubo [M, una fonte]
    double verde_margine_m = 2.0;      // il verde lascia tanto ai due capi della corsa (STIMA)
    double sfila_m = 1.0;              // oltre il tubo tutto fuori, quanto si tende prima che il cestello si sfili dalla sonda (STIMA)
    double svolgi_ms = 1.4, riavvolgi_ms = 1.4;   // il tubo esce e rientra in 20 s (STIMA)
    double tamburo_ms = 2.5;           // il tamburo segue il ricevitore fino a tanto [M, una fonte]
    double interrompe_ms = 3.0;        // oltre, interrompe [M, due fonti]
    // l'equilibrio: il tubo pende sotto la linea del volo da 19° a 10° fra 170 e 250 nodi indicati [A, NASA, altro contenitore]
    double angolo_lento_deg = 19.0, angolo_veloce_deg = 10.0, nodi_lento = 170.0, nodi_veloce = 250.0;
    double periodo_s = 3.0, smorzamento = 0.7;   // l'oscillatore (STIMA): l'UPAZ fu disegnato per stabilizzare il cestello
    // la finestra di coda nel modello della cisterna (data/modelli/unita/u322_su_24m_upaz.toml): x avanti, y a destra, z in alto
    double coda_x = -3.0, coda_y = 0.0, coda_z = 0.278;
    // il cestello
    double massa_kg = 40.0;            // [M] (solo per il manuale)
    double bocca_m = 0.6;              // STIMA: il diametro non è noto
    double presa_m = 0.3;              // il raggio di presa (STIMA, dalla bocca)
    double portata_m = 1.5;            // più lontano dall'asse del cestello un passaggio non è un tentativo (STIMA)
    double riarma_m = 2.0;             // dopo un tentativo, si torna indietro di tanto prima del prossimo (STIMA)
    // le chiusure (docs/11 §6.4): sotto 0,7 incompleta; 0,7–2,5 buona; 2,5–4 il tubo frusta una volta su quattro; oltre 4, o di traverso oltre 1, niente
    double incompleta_ms = 0.7, buona_ms = 2.5, frusta_ms = 4.0, traverso_ms = 1.0, p_frusta = 0.25;
    double chiusura_nominale_ms = 1.5; // [M, una fonte]
    // il livello indulgente (R6-A, regola rifornimento_aiuto): presa doppia, forbice 0,4–3,5 m/s (PROPOSTA DI GIOCO)
    double aiuto_presa = 2.0, aiuto_incompleta_ms = 0.4, aiuto_buona_ms = 3.5;
    // le spinte (STIMA)
    double onda_m = 0.5, onda_raggio_m = 4.0, onda_su = 0.5;   // l'onda di prua del ricevitore: spostamento massimo, raggio, parte in su
    double scia_ms = 0.5;              // la corrente verso il basso dietro il contenitore
    // il travaso
    double portata_lmin = 1600.0;      // [M]
    double densita_kgl = 0.8;          // TS-1 (STIMA)
    double rallenta_kg = 500.0, portata_min = 0.2;   // negli ultimi 500 kg il ricevitore accetta meno (STIMA)
    // l'operatore (PROPOSTA DI GIOCO)
    int tentativi = 3;                 // falliti di fila, poi chiude
    double vicino_m = 2000.0;          // svolge quando il ricevitore è più vicino di tanto
    double dritto_s = 40.0;            // svolge solo con tanto tratto dritto davanti
    double rossa_s = 25.0;             // prima della virata la rossa: non agganciare, o stacca
    double stacca_s = 10.0;            // e poi interrompe da sé
    double pavimento_m = 2000.0;       // sotto non svolge (R2)
    // 0.91 (regola rifornimento_091; docs/11 §6.5, R7-A): i contatti sbagliati, rari e dichiarati. Tutte STIMA
    double p_punta = 1.0 / 3.0;        // troppo forte (oltre 4 m/s) o di traverso: la punta della sonda si spezza una volta su tre
    double p_cherosene_vetro = 0.05;   // a ogni distacco: il cherosene sul parabrezza
    double p_cherosene_presa = 0.01;   // a ogni distacco, raro: il cherosene nella presa del motore sinistro (pompaggio)
    double cherosene_vetro_s = 180.0;  // per quanto il parabrezza resta velato
    double pompaggio_s = 2.0;          // quanto dura il pompaggio (motore_pompaggio)
    double urto_muso_m = 0.7;          // il cestello che tocca il muso: più vicino di tanto alla punta, fuori dalla presa
    double p_parabrezza = 0.1;         // l'urto col cestello sul muso arriva al parabrezza (raro)
    double strappato_firma = 1.5;      // il cestello rimasto sulla sonda: il traliccio, ×1,5 sulla sonda fuori

    static DatiUpaz carica(const std::string& percorso);   // lancia std::runtime_error
};

class Cestello {
public:
    enum class Stato : std::uint8_t { dentro, svolge, pronto, agganciato, riavvolge };
    enum class Luce : std::uint8_t { spente, verde_lampeggia, verde, gialla, rossa };
    enum class Esito : std::uint8_t { aggancio, incompleto, frusta, troppo_veloce, di_traverso, fuori_presa };
    struct Tentativo {
        double t = 0.0;            // s della missione
        double chiusura = 0.0;     // m/s lungo l'asse del cestello
        double traverso = 0.0;     // m/s di traverso
        double scarto = 0.0;       // m dal centro della bocca
        Esito esito = Esito::aggancio;
        bool aiuto = false;
    };
    // La cisterna in questo passo: dove sta l'origine del suo modello, i suoi assi (corpo: avanti, a destra, in giù) nel piano locale, la
    // velocità rispetto al suolo e quella dell'aria; la velocità indicata; se è nella sua finestra; quanti secondi di tratto dritto ha davanti
    struct PosaCisterna {
        std::array<double, 3> pos{}, avanti{}, destra{}, giu{}, vel{}, aria{};   // aria: la velocità rispetto all'aria (vel meno il vento)
        double tas = 0.0, ias = 0.0;
        bool finestra = false;
        double dritto_s = 0.0;
        double h_suolo = 4000.0;
    };
    // La sonda del Prizrak: la testa e la sua velocità, la punta del muso (per l'onda di prua), se è fuori
    struct SondaRicevitore {
        std::array<double, 3> testa{}, vel{}, muso{};
        bool fuori = false;
    };

    explicit Cestello(DatiUpaz d = {}) : d_(d) {}
    const DatiUpaz& dati() const { return d_; }
    void dati(const DatiUpaz& d) { d_ = d; }
    // 0.91 (regola rifornimento_091): i contatti sbagliati con le loro conseguenze (a regola spenta la frusta è «niente aggancio», come alla
    // 0.90.1), e i guasti della cisterna che il cestello vede: il tubo che non si svolge, la valvola che non apre, la giunzione che perde, una
    // luce spenta (0 verde, 1 gialla, 2 rossa; −1 nessuna)
    void regola_091(bool r, bool tubo = false, bool valvola = false, bool giunzione = false, int luce_spenta = -1) {
        r091_ = r, tubo_bloccato_ = r && tubo, valvola_ = r && valvola, giunzione_ = r && giunzione, luce_spenta_ = r ? luce_spenta : -1;
    }
    bool strappato() const { return strappato_; }            // il cestello è rimasto sulla sonda
    bool punta_spezzata() const { return punta_spezzata_; }
    int luce_spenta() const { return luce_spenta_; }
    bool valvola_guasta() const { return valvola_; }
    int urti_muso() const { return urti_muso_; }
    // all'inizio della sortita: il seme delle estrazioni e della turbolenza del cestello; w20 il vento a 6 m (0: aria calma)
    void azzera(std::uint64_t seme, double w20);

    // Un passo. t: secondi della missione; aiuto: la regola rifornimento_aiuto; spazio_kg: quanto entra ancora nei serbatoi; kg_da_dare: quanto
    // l'operatore deve cedere in tutto (0: «a secco»). Restituisce i kg che la sonda manda in questo passo (chi chiama li mette nei serbatoi)
    double passo(double t, double dt, const PosaCisterna& c, const SondaRicevitore& s, bool aiuto, double spazio_kg, double kg_da_dare, double distanza_m);
    void ricevuti(double kg) { kg_dati_ += kg, kg_tentativo_ += kg; }   // quel che è entrato davvero

    Stato stato() const { return stato_; }
    bool agganciato() const { return stato_ == Stato::agganciato; }
    bool fuori() const { return tubo_ > 0.0; }
    double tubo() const { return tubo_; }                     // m di tubo fuori
    double corda() const { return corda_; }                   // m dalla finestra di coda alla bocca
    const std::array<double, 3>& bocca() const { return bocca_; }
    const std::array<double, 3>& uscita() const { return uscita_; }   // la finestra di coda, nel mondo
    const std::array<double, 3>& asse() const { return asse_; }       // dalla bocca verso la finestra (avanti)
    const std::array<double, 3>& vel_bocca() const { return vel_bocca_; }
    // la freccia del tubo, perpendicolare alla corda, per il disegno (in giù nel mondo)
    double freccia_m() const;
    Luce luce(double t) const;                                // lampeggia col tempo della missione: solo disegno
    Luce luce_ferma() const { return luce_; }
    bool rossa_fissa() const { return chiuso_; }
    bool chiuso() const { return chiuso_; }                   // per oggi è finita
    int agganci() const { return agganci_; }
    int tentativi() const { return static_cast<int>(tentativi_.size()); }
    int falliti_di_fila() const { return falliti_; }
    const std::vector<Tentativo>& storia() const { return tentativi_; }
    double kg_dati() const { return kg_dati_; }
    double secondi_agganciato() const { return s_agganciato_; }
    double secondi_fuori_verde() const { return s_fuori_verde_; }   // agganciato ma non nel verde
    double ultima_chiusura() const { return ultima_chiusura_; }
    double ultimo_distacco_ms() const { return distacco_ms_; }      // la velocità d'arretramento all'ultimo distacco
    int distacchi() const { return distacchi_; }
    std::vector<std::string>& fatti() { return fatti_; }
    std::uint64_t impronta() const;

    // per le prove: aggancia adesso (la sonda deve essere sulla bocca: la si porta lì)
    void prova_aggancia(double t, const SondaRicevitore& s);
    // per le prove (0.91): un contatto imposto, con la chiusura e l'esito dati, e la punta spezzata se `punta` (le conseguenze sono quelle del passo)
    void prova_contatto(double t, double chiusura, Esito esito, bool punta);
    // per le prove: lo spostamento della bocca dall'equilibrio, laterale e verticale (m)
    std::array<double, 2> scarto() const { return {sy_, sz_}; }

private:
    void sgancia(double t, double v_corda, const char* perche);
    double caso(std::uint64_t k) const;

    DatiUpaz d_;
    Stato stato_ = Stato::dentro;
    Luce luce_ = Luce::spente;
    bool chiuso_ = false, armato_ = true, primo_ = true, riparti_ = false;
    // 0.91
    bool r091_ = false, tubo_bloccato_ = false, valvola_ = false, giunzione_ = false, strappato_ = false, punta_spezzata_ = false, giunzione_detta_ = false, urto_armato_ = true;
    int luce_spenta_ = -1, urti_muso_ = 0;
    double tubo_ = 0.0, corda_ = 0.0, corda_prima_ = 0.0;
    double sy_ = 0.0, sz_ = 0.0, vy_ = 0.0, vz_ = 0.0;   // la bocca rispetto all'equilibrio, laterale e in su (m, m/s)
    double lungo_prima_ = -1e9;
    std::array<double, 3> bocca_{}, bocca_prima_{}, vel_bocca_{}, uscita_{}, asse_{1, 0, 0}, lato_{1, 0, 0}, su_{0, 0, 1};
    Turbolenza tu_;
    std::uint64_t seme_ = 0;
    std::uint64_t contatore_ = 0;
    int agganci_ = 0, falliti_ = 0, distacchi_ = 0;
    std::vector<Tentativo> tentativi_;
    double kg_dati_ = 0.0, kg_tentativo_ = 0.0, s_agganciato_ = 0.0, s_fuori_verde_ = 0.0, ultima_chiusura_ = 0.0, distacco_ms_ = 0.0;
    std::vector<std::string> fatti_;
};

const char* nome_esito(Cestello::Esito e);

}  // namespace prizrak
