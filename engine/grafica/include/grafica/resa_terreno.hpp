#pragma once
// Resa software del terreno (tavola 5, «Gouraud a retino con texture leggera»): triangoli della griglia con z-buffer
// e attributi corretti in prospettiva; per pixel il materiale dalla classe del suolo con la grana dei campi e delle
// chiome, la luce dalla colormap a 32 livelli e la foschia da quella a 16, entrambe col retino Bayer 4×4; il cielo a
// fasce secondo l'elevazione. Blocchi di 32 celle con il passo che cresce con la distanza e «gonne» verticali contro
// le crepe tra blocchi di dettaglio diverso; ritaglio sul piano vicino per volare bassi.

#include <algorithm>
#include <array>
#include <functional>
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

// Il canale termico (concept 02 §2.1, dossier 10 §2.9): non si filtra il colore, si ridisegna la scena con la temperatura al posto dell'indice. Chi legge la tela ne fa l'immagine
struct ResaTermica {
    std::array<double, 8> suolo{};   // °C, per classe del suolo
    double cielo = -20.0, aria = 10.0;
    double beta_m = 2e-4;            // l'attenuazione del percorso, per metro
    static std::uint8_t indice(double gradi) { return static_cast<std::uint8_t>(std::clamp((gradi + 30.0) * 2.5, 0.0, 255.0)); }
    static double gradi(std::uint8_t indice) { return indice / 2.5 - 30.0; }
};

// Uno strato di nubi: un piano sotto, uno sopra, e dove c'è e dove no lo dice un rumore fisso che va col vento. Chi simula e chi disegna leggono lo stesso campo.
// Lo scarto è quanto il vento ha portato il campo, verso est e verso nord: dalla 0.73.1 anche verso nord (prima solo verso ovest)
struct StratoNube {
    double base = 0.0, cima = 0.0, copertura = 0.0, scala = 5000.0, scarto_x = 0.0, scarto_y = 0.0;
    // 0 fuori, 1 dentro, in mezzo il bordo
    double densita(double x, double y) const;
    bool copre(double x, double y) const { return densita(x, y) > 0.0; }
};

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
    // Il tempo che si vede, lo stesso del radar meteo (nodo 70): le torri dei temporali, dalle loro celle, e la pioggia al suolo in mm/h, dalle chiazze e dalle celle
    struct Torre {
        double x = 0, y = 0, raggio = 0, base = 0, cima = 0, forza = 1, vento_x = 1, vento_y = 0;
    };
    std::vector<Torre> torri;
    std::function<double(double, double)> pioggia_mm;   // vuota: non piove da nessuna parte
    bool stelle = false;
    bool luna_su = false, luna_eclissi = false;
    V3 luna{0, 0, 1};
    double luna_fase = 0.0;       // 0 piena, 180 nuova
    double livello_fumo = -1.0;   // il fumo non è una luce: di notte si vede quanto il terreno. Negativo: non si tocca
    // le ombre lunghe: del rilievo quando la sorgente è bassa, e dei modelli (quanto del retino scuriscono, 0: niente)
    bool ombre_rilievo = false;
    bool nubi_piene = true;       // i cumuli col volume; spento, piatti come prima: costa meno
    double ombre_modelli = 0.0;
    // il Sole vero, anche quando la luce è la Luna: il suo disco e il rosso dell'orizzonte attorno a lui
    V3 sole_vero{0, 0, 1};
    bool sole_disco = false;
    double rosso = 0.0;
    const ResaTermica* termico = nullptr;
    std::vector<StratoNube> nubi;
};

// Una luce a terra: un punto emissivo, fuori dalla colormap della luce (dossier 14 §10.4)
struct LucePunto {
    float x = 0, y = 0, z = 0;
    std::uint8_t colore = 0;
    std::uint8_t lato = 0;   // in pixel; 0: secondo la distanza
};

// Un pezzo di strada da disegnare sul suolo, e un edificio da lontano (grafica/popolamento.hpp)
struct PezzoStrada {
    float ax, ay, az, bx, by, bz, largo;
    std::uint8_t genere;   // 0 autostrada, 1 statale, 2 secondaria, 3 ferrovia
};
// Un segno sul suolo, visto da sopra: un cerchio pieno, che copre del tutto o a retino. Crateri e bruciature (dossier 16 §8.5)
struct SegnoSuolo {
    float x = 0, y = 0, z = 0, raggio = 0;
    std::uint8_t colore = 0;
    std::uint8_t copre = 16;   // di 16
    bool luce = true;          // false: colore fisso, come il nero del fondo
};
// La conca di un cratere: quanto sta sotto il piano del suolo disegnato. Il piano è (x, y, z) con la pendenza (gx, gy)
struct ConcaSuolo {
    double x = 0, y = 0, z = 0, gx = 0, gy = 0, diametro = 0;
    int c = 0, r = 0;   // la cella, per l'ombra del rilievo
};
struct PuntinoMondo {
    double x = 0, y = 0, z = 0;
    float alto = 0, largo = 0;
    std::uint8_t colore = 0;
    bool fisso = false;
};

class ResaTerreno {
public:
    // Normali e scatole dei blocchi: non cambiano col terreno, e sul teatro intero costano quasi un secondo. Chi crea più scene sullo stesso terreno le condivide
    struct Precalcolo {
        std::vector<float> nx, ny, nz;   // normali dei vertici della griglia
        std::vector<std::pair<double, double>> scatole;   // quota minima e massima di ogni blocco
        int blocchi_c = 0;
        double quota_bordo = 0.0, quota_massima = 0.0;
    };
    static std::shared_ptr<const Precalcolo> precalcola(const Terreno& t);
    ResaTerreno(const Terreno& t, const Colormap& luce, const Colormap& nebbia, std::shared_ptr<const Precalcolo> precalcolo = nullptr);

    void disegna(Tela& tela, const Camera& cam, const Illuminazione& il);
    // Dopo disegna() e prima di disegna_istanze(): le ombre dei modelli sul suolo, a retino, senza scrivere nello z-buffer
    void disegna_ombre(Tela& tela, const Camera& cam, const std::vector<Istanza>& istanze) const;
    // La quota del suolo come lo disegna questa camera: col passo del suo blocco, sui due triangoli della cella. Da vicino è la maglia del terreno
    double quota_disegnata(double x, double y, const Camera& cam) const;
    // Un oggetto posato a terra, come si disegna (0.70): sul suolo disegnato e non su quello vero; un mezzo inclinato col pendio, una struttura
    // all'angolo più basso, interrata a monte come una fondazione. Chi non sta sul suolo resta com'è. Solo aspetto: la simulazione non lo vede
    Istanza posata(const Istanza& ist, const Camera& cam) const;
    // Dopo disegna() e prima dei modelli: le strade sul suolo, senza scrivere nello z-buffer. temperatura: per il canale termico
    void disegna_strade(Tela& tela, const Camera& cam, const std::vector<PezzoStrada>& pezzi, double temperatura) const;
    // Dopo disegna() e prima dei modelli: crateri e bruciature, dal più largo al più stretto
    void disegna_segni(Tela& tela, const Camera& cam, const std::vector<SegnoSuolo>& segni, double temperatura) const;
    void disegna_conche(Tela& tela, const Camera& cam, const std::vector<ConcaSuolo>& conche, std::uint8_t terra, double temperatura) const;
    // Dopo disegna(): gli edifici troppo lontani per avere una forma, una macchiolina alta come loro, nello z-buffer
    void disegna_puntini(Tela& tela, const Camera& cam, const std::vector<PuntinoMondo>& puntini, double temperatura);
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
    int riquadri_massimi = 8;        // in quanti pezzi si divide una fascia per il lungo: solo il tempo cambia, non i pixel (1.8.0)

private:
    struct Vertice;   // nello spazio della camera, con gli attributi
    struct Rete;      // i blocchi visibili coi loro vertici, comuni a tutti i riquadri
    struct Banda {    // un riquadro della vista, disegnato da un thread, e la fascia orizzontale (o verticale) di cui è un pezzo
        Rettangolo r, fascia;
        int blocchi = 0, triangoli = 0;
    };
    void prepara_rete(const Camera& cam, Rete& rete) const;
    void disegna_banda(Tela& tela, const Camera& cam, Banda& banda, const Rete& rete) const;
    void disegna_cielo(Tela& tela, const Camera& cam, const Rettangolo& r) const;
    void disegna_oltre(Tela& tela, const Camera& cam, const Rettangolo& r) const;
    void disegna_astri(Tela& tela, const Camera& cam) const;
    void disegna_nubi(Tela& tela, const Camera& cam, const Rettangolo& r) const;
    void disegna_torri(Tela& tela, const Camera& cam, const Rettangolo& r) const;
    void disegna_pioggia(Tela& tela, const Camera& cam, const Rettangolo& r) const;
    double piu_luce(double x, double y, double z) const;
    bool in_ombra(int c, int r) const;
    void triangolo(Tela& tela, const Camera& cam, const Vertice& a, const Vertice& b, const Vertice& c, Banda& banda) const;
    void rasterizza(Tela& tela, const Camera& cam, const Vertice* v, Banda& banda) const;

    const Terreno& t_;
    const Colormap& luce_;
    const Colormap& nebbia_;
    std::shared_ptr<const Precalcolo> pre_;
    mutable std::vector<float> zbuf_;   // 1/w della tela intera (righe disgiunte per fascia)
    // I triangoli delle istanze già sullo schermo, in ordine: si rasterizzano dopo, a fasce di righe in parallelo. Ogni pixel si calcola da solo,
    // e l'ordine dei triangoli è lo stesso in ogni fascia: l'immagine è quella che si avrebbe disegnandoli uno per uno (0.72.3)
    struct TriangoloSchermo {
        double sx[3], sy[3], iw[3], kk;
        int x0, x1, y0, y1;
        std::uint8_t colore;
    };
    std::vector<TriangoloSchermo> triangoli_;
    void rasterizza_triangoli(Tela& tela, const Rettangolo& vv);
    void triangoli_istanze(const Camera& cam, const std::vector<Istanza>& istanze, std::size_t da, std::size_t fino, double tempo, std::vector<TriangoloSchermo>& fuori) const;
    Illuminazione il_;
    Statistiche stat_;
    // quali vertici sono all'ombra del rilievo, calcolati quando servono: finché la sorgente non si sposta valgono
    mutable std::vector<std::uint8_t> ombra_;
    struct CacheNubi;
    mutable std::shared_ptr<CacheNubi> cache_nubi_;   // il rilievo dei cumuli, a tessere: solo disegno
    std::uint8_t ombra_giro_ = 0;
    V3 ombra_luce_{0, 0, 0};
};

}  // namespace prizrak
