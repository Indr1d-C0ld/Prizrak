#pragma once
// Il miscelatore (nodo 58): i suoni brevi, una volta, e gli anelli che seguono il motore e il vento. Fuori dalla simulazione: niente da qui entra nell'impronta. Senza SDL: si prova da solo.

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace prizrak {

struct EventoSuono {
    std::string id;
    double guadagno = 1.0, altezza = 1.0, pan = 0.0;   // pan: −1 a sinistra, 1 a destra
    bool ovattato = false;                             // da dentro la cabina: si sentono i bassi
};

// Ogni immagine, lo stato di quel che suona di continuo; e i suoni di una volta dall'ultima
struct StatoSuoni {
    bool attivo = false;
    double giri = 0.0, postbruciatore = 0.0, vento = 0.0, respiro = 0.0;   // 0–1
    double rotolamento = 0.0, pioggia = 0.0, rotore = 0.0, jet = 0.0, cingoli = 0.0, sirena = 0.0;   // 0–1, anche il mondo intorno
    bool in_cabina = true;
    std::vector<EventoSuono> eventi;
};

class Miscelatore {
public:
    static constexpr int FREQUENZA = 44100;
    // campioni interlacciati se canali è 2
    void carica(const std::string& id, std::vector<float> campioni, int canali = 1) { banca_[id] = {std::move(campioni), canali}; }
    bool ha(const std::string& id) const { return banca_.count(id) != 0; }
    std::size_t quanti() const { return banca_.size(); }
    void suona(const EventoSuono& e);
    void stato(const StatoSuoni& s);
    // n coppie sinistra e destra: somma a quel che c'è, poi il limitatore: mai oltre 1, e senza spigoli
    void mescola(float* uscita, int n);
    void volume(double v) { volume_ = v; }
    // Il brano che deve suonare, ogni immagine: se cambia sfuma nell'altro. Vuoto: sfuma nel silenzio. Non passa dal volume degli effetti
    void musica(const std::string& id, bool anello, double volume);
    int voci_attive() const { return static_cast<int>(voci_.size()); }

private:
    struct Campione {
        std::vector<float> dati;
        int canali = 1;
        std::size_t passi() const { return dati.size() / static_cast<std::size_t>(canali); }
    };
    struct Voce {
        const Campione* c = nullptr;
        double pos = 0.0, gain = 1.0, altezza = 1.0, pan = 0.0, lp_s = 0.0, lp_d = 0.0;
        bool ovattato = false;
    };
    struct Anello {
        const Campione* c = nullptr;
        double pos = 0.0, gain = 0.0, voluto = 0.0, altezza = 1.0, altezza_voluta = 1.0;
    };
    struct Brano {
        const Campione* c = nullptr;
        double pos = 0.0, gain = 0.0, voluto = 0.0;
        bool anello = true;
        std::string id;
    };
    Brano brani_[2];
    int brano_davanti_ = 0;
    std::map<std::string, Campione> banca_;
    std::vector<Voce> voci_;
    std::map<std::string, Anello> anelli_;
    double volume_ = 1.0, riduzione_ = 1.0;
    void anello(const std::string& id, double gain, double altezza);
};

}  // namespace prizrak
