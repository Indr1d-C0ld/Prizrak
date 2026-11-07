#pragma once
// Il miscelatore (nodo 58): i suoni brevi, una volta, e gli anelli che seguono il motore e il vento. Fuori dalla simulazione: niente da qui entra nell'impronta. Senza SDL: si prova da solo.

#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace prizrak {

struct EventoSuono {
    std::string id;
    double guadagno = 1.0, altezza = 1.0;
};

// Ogni immagine, lo stato di quel che suona di continuo; e i suoni di una volta dall'ultima
struct StatoSuoni {
    bool attivo = false;
    double giri = 0.0, postbruciatore = 0.0, vento = 0.0, respiro = 0.0;   // 0–1
    bool in_cabina = true;
    std::vector<EventoSuono> eventi;
};

class Miscelatore {
public:
    void carica(const std::string& id, std::vector<float> campioni) { banca_[id] = std::move(campioni); }
    bool ha(const std::string& id) const { return banca_.count(id) != 0; }
    std::size_t quanti() const { return banca_.size(); }
    void suona(const EventoSuono& e);
    void stato(const StatoSuoni& s);
    void mescola(float* uscita, int n);   // somma a quel che c'è
    void volume(double v) { volume_ = v; }
    int voci_attive() const { return static_cast<int>(voci_.size()); }

private:
    struct Voce {
        const std::vector<float>* c = nullptr;
        double pos = 0.0, gain = 1.0, altezza = 1.0;
    };
    struct Anello {
        const std::vector<float>* c = nullptr;
        double pos = 0.0, gain = 0.0, voluto = 0.0, altezza = 1.0, altezza_voluta = 1.0;
    };
    std::map<std::string, std::vector<float>> banca_;
    std::vector<Voce> voci_;
    std::map<std::string, Anello> anelli_;
    double volume_ = 1.0;
    void anello(const std::string& id, double gain, double altezza);
};

}  // namespace prizrak
