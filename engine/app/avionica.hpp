#pragma once
// L'avionica del Prizrak come sistema (nodo 29; dossier 16 §4.2: «sani → a tratti → spenti», coi bus alimentati): due generatori, uno per motore, una batteria, e gli apparati che ne dipendono. Una
// scheggia può colpirli come colpisce il resto, con la sua estrazione, che non tocca quella dei sistemi di SistemiAereo. Valori in data/danni/prizrak.toml, [avionica]: tutto STIMA [B].

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/volo.hpp"

namespace prizrak {

struct DatiAvionica {
    enum { N = 20 };
    double p_colpo = 0.2;              // ogni colpo di scheggia ha questa probabilità di prendere anche un apparato
    std::array<double, N> pesi{0.08, 0.08, 0.09, 0.09, 0.05, 0.06, 0.07, 0.06, 0.06, 0.06, 0.06, 0.03, 0.03, 0.04, 0.03, 0.04, 0.04, 0.03, 0.02, 0.01};
    double batteria_s = 1200.0;
    double deriva_m_s = 3.0;           // l'inerziale a tratti: quanto si allontana da dove crede di essere
    double spento_tratti = 0.3;        // a tratti: la frazione di tempo in cui non risponde
    double allineamento_s = 5.0;       // senza corrente per tanto, l'inerziale perde l'allineamento
    double correzione_max_m = 10000.0; // FIX: più di tanto, il calcolatore la rifiuta
    double strumento_tau_s = 15.0;     // pitot o statica mezzi ostruiti
    double giroscopio_deriva = 0.3;    // gradi al secondo, il KPP a tratti
    double bussola_deriva = 0.5;       // gradi al secondo, la bussola a tratti
    double deriva_doppler_m_s = 1.0, deriva_sana_m_s = 0.5, deriva_stimata_m_s = 5.0;
    double rsbn_portata_m = 350000.0, rsbn_errore_gradi = 0.2, rsbn_errore_m = 200.0, ark_errore_gradi = 1.75, ark_angolo_min_gradi = 30.0, ark_memoria_s = 300.0;
    static DatiAvionica carica(const std::string& percorso);   // la sezione [avionica]; se manca, questi valori
};

class Avionica {
public:
    // Dopo il Doppler quelli che non hanno bisogno dei bus e non hanno interruttore: gli strumenti a lancette e chi li alimenta
    enum Apparato : std::uint8_t { gen1, gen2, inerziale, calcolatore, radioaltimetro, relyef, sau, hud, mfd_sinistro, mfd_destro, spo15, rsbn, ark, doppler, radar_meteo, pitot, statica, giroscopio, accelerometro, bussola };
    static constexpr int N_INTERRUTTORI = radar_meteo + 1;
    static constexpr int N = DatiAvionica::N;
    enum class Stato : std::uint8_t { sano, a_tratti, spento };

    explicit Avionica(DatiAvionica d = {}, std::uint64_t seme = 1986) : d_(d), seme_(seme) {}

    void azzera();
    void semina(std::uint64_t seme) { seme_ = seme; }   // prima di azzera: la sortita (0.72.6)
    void colpi(int quanti);            // quanti colpi di scheggia sono arrivati: alcuni prendono un apparato
    void colpisci(Apparato a);         // un colpo a quell'apparato: sano → a tratti → spento; un generatore si ferma subito
    void passo(const Aereo& aereo, double dt);
    // Il ghiaccio sul tubo di Pitot: finché c'è, l'anemometro ritarda come a tratti; sciolto torna giusto (dossier 07 §7.5)
    void pitot_ghiacciato(bool si) { pitot_ghiaccio_ = si; }
    bool pitot_ghiacciato() const { return pitot_ghiaccio_; }

    Stato stato(Apparato a) const { return stato_[a]; }
    bool generatore(int i) const { return vivo_[static_cast<std::size_t>(i)]; }
    bool bus() const { return vivo_[0] || vivo_[1]; }              // la corrente dei generatori
    bool su_batteria() const { return !bus() && batteria_inserita_ && batteria_s_ > 0.0; }
    bool comandi_vivi() const { return bus() || su_batteria(); }   // l'aereo è a comandi elettrici: senza niente, le superfici stanno ferme
    bool batteria_inserita() const { return batteria_inserita_; }
    void interruttore_batteria();
    double batteria_s() const { return batteria_s_; }
    bool funziona(Apparato a) const { return bus() && inserito_[a] && stato_[a] != Stato::spento && acceso_[a]; }
    // gli interruttori (dossier 02 §6.6): ogni apparato si spegne a mano. L'inerziale riacceso ha perso l'allineamento
    void interruttore(Apparato a);
    bool inserito(Apparato a) const { return inserito_[a]; }
    bool allineamento_perso() const { return allineamento_perso_; }
    bool integra() const { return !toccata_; }

    double errore_nav_x() const { return ex_; }
    double errore_nav_y() const { return ey_; }
    double errore_nav_m() const;
    // a stima: senza inerziale si va avanti con Doppler e bussola, e si sbaglia di più. Senza neanche quelli, non si sa dove si è
    bool nav_a_stima() const { return !funziona(inerziale) && funziona(doppler) && stato_[bussola] != Stato::spento; }
    bool nav_persa() const { return !funziona(inerziale) && !nav_a_stima(); }
    const DatiAvionica& dati() const { return d_; }
    void correggi(double ex, double ey) { ex_ = ex, ey_ = ey; }   // un punto noto: la deriva riparte da qui
    double correzione_max_m() const { return d_.correzione_max_m; }
    // Quel che leggono gli strumenti: da sani il vero, esatto. Pitot e presa statica ostruiti ritardano o si bloccano, e così l'HUD, che ha le stesse prese
    double velocita_letta(double vera) const { return stato_[pitot] == Stato::sano ? vera : v_; }
    double mach_letto(double vero, double v_vera) const { return stato_[pitot] == Stato::sano || v_vera <= 1.0 ? vero : vero * v_ / v_vera; }
    double quota_letta(double vera) const { return stato_[statica] == Stato::sano ? vera : h_; }
    double variometro_letto(double vero) const { return stato_[statica] == Stato::sano ? vero : vz_; }
    double kpp_beccheggio(double vero) const { return stato_[giroscopio] == Stato::sano ? vero : becc_; }
    double kpp_rollio(double vero) const { return stato_[giroscopio] == Stato::sano ? vero : roll_; }
    double g_letti(double veri) const { return stato_[accelerometro] == Stato::sano ? veri : g_; }
    double bussola_letta(double vera) const { return stato_[bussola] == Stato::sano ? vera : prua_; }
    bool dati_aria_persi() const { return stato_[pitot] == Stato::spento || stato_[statica] == Stato::spento; }

    std::string ekran() const;         // la riga più grave; vuota se è tutto a posto
    bool grave() const;                // spia PERICOLO
    bool attenzione() const;           // spia ATTENZIONE
    std::vector<std::string> messaggi();
    std::uint64_t impronta() const;    // 0 se non è mai successo niente

private:
    bool pitot_ghiaccio_ = false;
    double estrai();
    DatiAvionica d_;
    std::uint64_t seme_, contatore_ = 0, passi_ = 0;
    std::array<Stato, N> stato_{};
    std::array<bool, N> acceso_ = [] {
        std::array<bool, N> a{};
        a.fill(true);
        return a;
    }();
    std::array<bool, N> inserito_ = [] {
        std::array<bool, N> a{};
        a.fill(true);
        return a;
    }();
    std::array<bool, 2> vivo_{true, true};
    double batteria_s_ = 1200.0, senza_s_ = 0.0, ex_ = 0.0, ey_ = 0.0;
    double v_ = 0.0, h_ = 0.0, vz_ = 0.0, becc_ = 0.0, roll_ = 0.0, g_ = 1.0, gira_ = 0.0, prua_ = 0.0, gira_bussola_ = 0.0;
    bool allineamento_perso_ = false;
    bool toccata_ = false, batteria_inserita_ = true;
    std::vector<std::string> messaggi_;
};

}  // namespace prizrak
