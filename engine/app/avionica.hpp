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
    enum { N = 11 };
    double p_colpo = 0.2;              // ogni colpo di scheggia ha questa probabilità di prendere anche un apparato
    std::array<double, N> pesi{0.10, 0.10, 0.12, 0.12, 0.06, 0.08, 0.10, 0.08, 0.08, 0.08, 0.08};
    double batteria_s = 1200.0;
    double giri_generatore = 0.10;     // sotto, il generatore non regge
    double deriva_m_s = 3.0;           // l'inerziale a tratti: quanto si allontana da dove crede di essere
    double spento_tratti = 0.3;        // a tratti: la frazione di tempo in cui non risponde
    double allineamento_s = 5.0;       // senza corrente per tanto, l'inerziale perde l'allineamento
    static DatiAvionica carica(const std::string& percorso);   // la sezione [avionica]; se manca, questi valori
};

class Avionica {
public:
    enum Apparato : std::uint8_t { gen1, gen2, inerziale, calcolatore, radioaltimetro, relyef, sau, hud, mfd_sinistro, mfd_destro, spo15 };
    static constexpr int N = DatiAvionica::N;
    enum class Stato : std::uint8_t { sano, a_tratti, spento };

    explicit Avionica(DatiAvionica d = {}, std::uint64_t seme = 1986) : d_(d), seme_(seme) {}

    void azzera();
    void colpi(int quanti);            // quanti colpi di scheggia sono arrivati: alcuni prendono un apparato
    void colpisci(Apparato a);         // un colpo a quell'apparato: sano → a tratti → spento; un generatore si ferma subito
    void passo(const Aereo& aereo, double dt);

    Stato stato(Apparato a) const { return stato_[a]; }
    bool generatore(int i) const { return vivo_[static_cast<std::size_t>(i)]; }
    bool bus() const { return vivo_[0] || vivo_[1]; }              // la corrente dei generatori
    bool su_batteria() const { return !bus() && batteria_s_ > 0.0; }
    bool comandi_vivi() const { return bus() || batteria_s_ > 0.0; }   // l'aereo è a comandi elettrici: senza niente, le superfici stanno ferme
    double batteria_s() const { return batteria_s_; }
    bool funziona(Apparato a) const { return bus() && stato_[a] != Stato::spento && acceso_[a]; }
    bool integra() const { return !toccata_; }

    double errore_nav_x() const { return ex_; }
    double errore_nav_y() const { return ey_; }
    double errore_nav_m() const;
    bool nav_persa() const { return !funziona(inerziale); }

    std::string ekran() const;         // la riga più grave; vuota se è tutto a posto
    bool grave() const;                // spia PERICOLO
    bool attenzione() const;           // spia ATTENZIONE
    std::vector<std::string> messaggi();
    std::uint64_t impronta() const;    // 0 se non è mai successo niente

private:
    double estrai();
    DatiAvionica d_;
    std::uint64_t seme_, contatore_ = 0, passi_ = 0;
    std::array<Stato, N> stato_{};
    std::array<bool, N> acceso_ = [] {
        std::array<bool, N> a{};
        a.fill(true);
        return a;
    }();
    std::array<bool, 2> vivo_{true, true};
    double batteria_s_ = 1200.0, senza_s_ = 0.0, ex_ = 0.0, ey_ = 0.0;
    bool toccata_ = false;
    std::vector<std::string> messaggi_;
};

}  // namespace prizrak
