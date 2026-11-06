#pragma once
// Armi (nodo 5): missili e bombe come punti materiali a 3 gradi di libertà (dossier 06 §7; data/armi, formato in
// data/armi/FORMATO.md; formule in tools/armi/README.md). Resistenza dal Cd per Mach con l'ISA, spinta a fasi, guida
// in navigazione proporzionale con limite di g: semiattiva (serve l'illuminatore sul bersaglio) o laser (serve la
// macchia nel cono del cercatore). Spoletta di prossimità valutata sul punto di massimo avvicinamento dentro il passo;
// impatto col terreno. Vulnerabilità a tabelle (data/danni). Deterministico.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/volo.hpp"   // Tabella1D

namespace prizrak {

class Terreno;

enum class TipoArma : std::uint8_t { missile, bomba_guidata, bomba };
enum class TipoGuida : std::uint8_t { nessuna, sar, laser, comando };

struct DatiArma {
    std::string nome;
    TipoArma tipo = TipoArma::missile;
    double massa = 600.0, massa_vuota = 450.0, diametro = 0.37, lunghezza = 5.0;
    Tabella1D cd;   // per Mach
    struct Fase {
        double durata = 0.0, spinta = 0.0;
    };
    std::vector<Fase> fasi;
    TipoGuida guida = TipoGuida::nessuna;
    double navigazione = 4.0, g_max = 20.0, cono = 45.0, ritardo = 0.5;
    double finezza_max = 0.0;   // portanza su resistenza massima: la portanza costa resistenza indotta; 0: niente, come prima
    double portata_min = 0.0, portata_max = 40000.0, quota_min = 0.0, quota_max = 20000.0, tempo_max = 80.0;
    // La finestra di sgancio (bombe guidate): per tempo di caduta senza guida, quanto si può sganciare prima del punto balistico (corto,
    // negativo) o dopo (lungo) e di lato, in metri dell'indice di sgancio. Misurata con sganci veri; senza laser, ± balistico
    struct Finestra {
        Tabella1D corto, lungo, laterale;
        double balistico = 0.0;
        double velocita = 0.0;   // m/s al suolo della misura: più piano la bomba arriva meno lontano; 0: non conta
        struct Limiti {
            double corto, lungo, laterale;
        };
        Limiti limiti(double caduta, double v_suolo) const;
    };
    Finestra finestra;
    std::string testata = "frammentazione", spoletta = "prossimita";
    double esplosivo = 30.0, raggio_spoletta = 15.0;

    static DatiArma carica(const std::string& percorso);   // lancia std::runtime_error
};

// La sovrappressione incidente di uno scoppio emisferico al suolo, in kPa, a R metri da W kg di TNT: Kingery-Bulmash nella forma di Swisdak (dossier 16 §2.4). Vicino resta al valore di Z = 0,2
double sovrappressione_kpa(double W_kg, double R_m);

// Probabilità di distruzione e di danno contro una testata, per distanza (data/danni)
struct Vulnerabilita {
    std::string testata;
    Tabella1D p_distruzione, p_danno;
};
// Un file di vulnerabilità: per il Prizrak le tabelle stanno alla radice; per un sito, una sezione per ruolo
struct TabelleDanni {
    std::vector<std::pair<std::string, std::vector<Vulnerabilita>>> per_ruolo;   // ruolo "" = il file intero
    static TabelleDanni carica(const std::string& percorso);
    const Vulnerabilita* contro(const std::string& ruolo, const std::string& testata) const;
};

enum class EsitoOrdigno : std::uint8_t { in_volo, esploso_prossimita, esploso_impatto, perso };

// Un missile o una bomba in volo
struct Ordigno {
    const DatiArma* d = nullptr;
    int id = 0, bersaglio = -1;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
    double t = 0.0, massa = 0.0;
    EsitoOrdigno esito = EsitoOrdigno::in_volo;
    bool guidato = false;              // il cercatore vede quello che deve vedere in questo passo
    double distanza_minima = 1e18;     // dal bersaglio (missili)
    double ex = 0, ey = 0, ez = 0;     // dove è esploso
};

// Ciò che il cercatore vede in un passo: il punto da inseguire (bersaglio o macchia laser) con la sua velocità
struct Riferimento {
    bool valido = false;                 // illuminatore acceso sul bersaglio, o macchia laser accesa
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, vz = 0;
};

class Balistica {
public:
    // Avanza di dt in sotto-passi da 1/240 s. `bersaglio` serve per la spoletta di prossimità (missili); `rif` per la
    // guida (il bersaglio stesso per la semiattiva, la macchia laser per la KAB).
    // `sottopasso`: 0 quello del volo vero; più largo, per le previsioni
    static void avanza(Ordigno& o, double dt, const Riferimento& rif, const Riferimento& bersaglio, const Terreno& terreno, double sottopasso = 0.0);
    // Punto d'impatto di una bomba lasciata cadere senza guida da questo stato (per l'indice di sgancio)
    static std::array<double, 3> impatto_balistico(const DatiArma& d, std::array<double, 3> pos, std::array<double, 3> vel,
                                                   const Terreno& terreno, double* tempo = nullptr);
};

}  // namespace prizrak
