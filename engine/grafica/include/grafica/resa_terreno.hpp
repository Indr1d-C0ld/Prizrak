#pragma once
// Resa software del terreno (tavola 5, «Gouraud a retino con texture leggera»): triangoli della griglia con z-buffer
// e attributi corretti in prospettiva; per pixel il materiale dalla classe del suolo con la grana dei campi e delle
// chiome, la luce dalla colormap a 32 livelli e la foschia da quella a 16, entrambe col retino Bayer 4×4; il cielo a
// fasce secondo l'elevazione. Blocchi di 32 celle con il passo che cresce con la distanza e «gonne» verticali contro
// le crepe tra blocchi di dettaglio diverso; ritaglio sul piano vicino per volare bassi.

#include <memory>
#include <cstdint>
#include <utility>
#include <vector>

#include "grafica/camera.hpp"
#include "grafica/effetti.hpp"
#include "grafica/modello.hpp"
#include "grafica/palette.hpp"
#include "nucleo/terreno.hpp"

namespace prizrak {

struct Illuminazione {
    V3 sole{0.0, -0.6, 0.8};      // verso la sorgente (Sole o Luna), unitario
    double ambiente = 9.0;        // livelli di colormap
    double diffusa = 19.0;
    double visibilita = 45000.0;  // m: a questa distanza la foschia è piena
    // la notte: stelle, Luna, e quel che illumina attorno a sé. Di giorno tutto vuoto, e la resa è quella di sempre
    struct LuceDinamica {
        V3 p{0, 0, 0};
        double raggio = 0.0, livello = 0.0;
    };
    std::vector<LuceDinamica> dinamiche;
    bool stelle = false;
    bool luna_su = false, luna_eclissi = false;
    V3 luna{0, 0, 1};
    double luna_fase = 0.0;       // 0 piena, 180 nuova
    double livello_fumo = -1.0;   // il fumo non è una luce: di notte si vede quanto il terreno. Negativo: non si tocca
};

// Una luce a terra: un punto emissivo, fuori dalla colormap della luce (dossier 14 §10.4)
struct LucePunto {
    float x = 0, y = 0, z = 0;
    std::uint8_t colore = 0;
};

class ResaTerreno {
public:
    // Normali e scatole dei blocchi: non cambiano col terreno, e sul teatro intero costano quasi un secondo. Chi crea più scene sullo stesso terreno le condivide
    struct Precalcolo {
        std::vector<float> nx, ny, nz;   // normali dei vertici della griglia
        std::vector<std::pair<double, double>> scatole;   // quota minima e massima di ogni blocco
        int blocchi_c = 0;
        double quota_bordo = 0.0;
    };
    static std::shared_ptr<const Precalcolo> precalcola(const Terreno& t);
    ResaTerreno(const Terreno& t, const Colormap& luce, const Colormap& nebbia, std::shared_ptr<const Precalcolo> precalcolo = nullptr);

    void disegna(Tela& tela, const Camera& cam, const Illuminazione& il);
    // Dopo disegna(), con la stessa camera: i modelli a facce piatte nello stesso z-buffer (tempo in s per le antenne)
    void disegna_istanze(Tela& tela, const Camera& cam, const std::vector<Istanza>& istanze, double tempo);
    // Dopo disegna_istanze(), con la stessa camera: fuoco e fumo come dischi a retino, dietro il terreno e i modelli
    // che li coprono (lo z-buffer si legge, non si scrive), dal più lontano al più vicino, con la foschia
    void disegna_particelle(Tela& tela, const Camera& cam, const std::vector<Particella>& particelle) const;
    // Dopo disegna(), con la stessa camera: le luci a terra, dietro quel che le copre
    void disegna_luci(Tela& tela, const Camera& cam, const std::vector<LucePunto>& luci) const;

    struct Statistiche {
        int blocchi = 0, triangoli = 0;
    };
    const Statistiche& statistiche() const { return stat_; }
    double pixel_per_cella = 10.0;   // dettaglio: passo più largo finché una cella resta sotto questi pixel
    int fasce_massime = 20;          // fasce orizzontali disegnate in parallelo

private:
    struct Vertice;   // nello spazio della camera, con gli attributi
    struct Banda {    // una fascia orizzontale della vista, disegnata da un thread
        Rettangolo r;
        int blocchi = 0, triangoli = 0;
    };
    void disegna_banda(Tela& tela, const Camera& cam, Banda& banda) const;
    void disegna_cielo(Tela& tela, const Camera& cam, const Rettangolo& r) const;
    void disegna_oltre(Tela& tela, const Camera& cam, const Rettangolo& r) const;
    void disegna_astri(Tela& tela, const Camera& cam) const;
    double piu_luce(double x, double y, double z) const;
    void triangolo(Tela& tela, const Camera& cam, const Vertice& a, const Vertice& b, const Vertice& c, Banda& banda) const;
    void rasterizza(Tela& tela, const Camera& cam, const Vertice* v, Banda& banda) const;

    const Terreno& t_;
    const Colormap& luce_;
    const Colormap& nebbia_;
    std::shared_ptr<const Precalcolo> pre_;
    mutable std::vector<float> zbuf_;   // 1/w della tela intera (righe disgiunte per fascia)
    Illuminazione il_;
    Statistiche stat_;
};

}  // namespace prizrak
