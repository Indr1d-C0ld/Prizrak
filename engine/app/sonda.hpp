#pragma once
// La sonda del rifornimento in volo del Prizrak (nodo 90, regola rifornimento_090; progetto docs/11 §5.1, decisione R5-A): sul muso a sinistra,
// in una nicchia davanti al parabrezza chiusa da uno sportello. Esce in due tempi, prima lo sportello e poi la sonda; rientra al contrario. La
// muove l'idraulica: con un impianto solo va a metà velocità, senza nessuno resta dov'è (come gli attuatori di volo). Sopra i 700 km/h
// indicati con lo sportello aperto c'è un avviso; sopra gli 800 lo sportello si deforma e non si chiude più fino a terra (come lo sportello
// del cannone). Un guasto per usura, raro, la tiene dentro per tutta la sortita. Tutti i numeri sono STIMA (docs/11 §5.1 e §10.3), scritti qui.
// Deterministica: avanza col passo; l'unica estrazione (l'usura) la fa chi la crea, dal seme della sortita.

#include <algorithm>
#include <string>
#include <vector>

namespace prizrak {

struct DatiSonda {
    double sportello_s = 1.5;      // lo sportello, aperto o chiuso (STIMA)
    double fuori_s = 5.0;          // dalla leva alla sonda tutta fuori, sportello compreso (STIMA del dossier 34 §8.2: 4–6 s)
    double dentro_s = 7.0;         // dalla leva alla sonda dentro e sportello chiuso (dossier 34 §8.2: 6–8 s, STIMA)
    double avviso_kmh = 700.0;     // velocità indicata massima a sonda fuori (STIMA del dossier 34 §8.2)
    double deforma_kmh = 800.0;    // oltre, lo sportello aperto si deforma e non si chiude più (STIMA)
    double cda_sportello_m2 = 0.02, cda_sonda_m2 = 0.03;   // insieme 0,05 m² a sonda fuori: l'ordine dello sportello del cannone più il tubo (STIMA)
    double p_usura = 0.01;         // per sortita: la sonda non esce (STIMA, come l'usura dello sportello del cannone)
    double giro_deg = 0.0;         // di quanto ruota la parte «sonda» del modello, tutta fuori: lo legge chi carica il modello
};

class Sonda {
public:
    explicit Sonda(DatiSonda d = {}) : d_(d) {}
    const DatiSonda& dati() const { return d_; }
    void giro(double gradi) { d_.giro_deg = gradi; }
    void azzera(bool bloccata_dentro = false) {
        voluta_ = false, sportello_ = braccio_ = 0.0, deformato_ = troppo_ = false, bloccata_ = bloccata_dentro;
        cestello_sopra_ = punta_spezzata_ = false;
        fatti_.clear();
    }
    // 0.91 (regola rifornimento_091; docs/11 §6.5): il cestello strappato che resta sulla sonda. La sonda non rientra più, fino a terra
    void cestello_sulla_sonda() { cestello_sopra_ = true, voluta_ = true; }
    void spezza_punta() { punta_spezzata_ = true; }
    bool cestello_sopra() const { return cestello_sopra_; }
    bool punta_spezzata() const { return punta_spezzata_; }
    // La leva: fuori o dentro. Vero se la leva si è mossa
    void leva(bool fuori) {
        if (cestello_sopra_ && !fuori) {   // 0.91: la leva si muove, la sonda col cestello sopra no
            fatti_.push_back("SONDA: NON RIENTRA, CESTELLO SULLA SONDA");
            return;
        }
        if (fuori == voluta_) return;
        voluta_ = fuori;
        fatti_.push_back(fuori ? (bloccata_ ? "SONDA: NON ESCE, BLOCCATA" : "SONDA: FUORI") : "SONDA: DENTRO");
    }
    void cambia_leva() { leva(!voluta_); }
    // Un passo. impianti: quanti impianti idraulici funzionano (0–2); ias in km/h; corrente: il bus che alimenta le valvole
    void passo(double dt, int impianti, double ias_kmh, bool corrente) {
        const double v = corrente ? std::clamp(impianti, 0, 2) / 2.0 : 0.0;
        const double t_braccio_fuori = d_.fuori_s - d_.sportello_s, t_braccio_dentro = d_.dentro_s - d_.sportello_s;
        if (voluta_ && !bloccata_) {
            if (sportello_ < 1.0) sportello_ = std::min(1.0, sportello_ + v * dt / d_.sportello_s);
            else braccio_ = std::min(1.0, braccio_ + v * dt / t_braccio_fuori);
        } else {
            if (braccio_ > 0.0) braccio_ = std::max(0.0, braccio_ - v * dt / t_braccio_dentro);
            else if (!deformato_) sportello_ = std::max(0.0, sportello_ - v * dt / d_.sportello_s);
        }
        // i limiti di velocità: l'avviso una volta per ogni superamento; lo sportello che si deforma per sempre
        const bool aperto = sportello_ > 0.0;
        const bool oltre = aperto && ias_kmh > d_.avviso_kmh;
        if (oltre && !troppo_) fatti_.push_back("SONDA: TROPPO VELOCI");
        troppo_ = oltre;
        if (aperto && ias_kmh > d_.deforma_kmh && !deformato_) {
            deformato_ = true;
            fatti_.push_back("SPORTELLO SONDA DEFORMATO");
        }
    }
    bool voluta() const { return voluta_; }
    double sportello() const { return sportello_; }   // 0 chiuso, 1 aperto
    double braccio() const { return braccio_; }       // 0 dentro, 1 fuori
    bool fuori() const { return braccio_ >= 1.0; }
    bool aperta() const { return sportello_ > 0.0; }  // per la firma: anche lo sportello aperto con la sonda ancora dentro
    bool deformato() const { return deformato_; }
    bool bloccata() const { return bloccata_; }
    bool troppo_veloci() const { return troppo_; }
    double cda_m2() const { return d_.cda_sportello_m2 * sportello_ + d_.cda_sonda_m2 * braccio_; }
    std::vector<std::string>& fatti() { return fatti_; }

private:
    DatiSonda d_;
    bool voluta_ = false, deformato_ = false, troppo_ = false, bloccata_ = false, cestello_sopra_ = false, punta_spezzata_ = false;
    double sportello_ = 0.0, braccio_ = 0.0;
    std::vector<std::string> fatti_;
};

}  // namespace prizrak
