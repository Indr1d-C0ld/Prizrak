#pragma once
// Modelli 3D a facce piatte (data/modelli/<nome>.toml, formato in data/modelli/FORMATO.md): poligoni convessi con un
// materiale della palette (vernice e gradino, o indice fisso) e parti mobili che ruotano attorno a un perno (antenne
// rotanti, brandeggio dell'HPI, elevazione dei lanciatori). Si disegnano nello z-buffer del terreno (ResaTerreno).

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace prizrak {

// Indice della palette per una rampa della scena o una vernice, con il gradino da 0 a 15 come nelle tavole
// (tools/stile/palette.py, indice); −1 se il nome non esiste
int indice_rampa(std::string_view nome, int gradino16);

struct Modello {
    struct Materiale {
        std::string nome;
        std::uint8_t indice = 0;   // colore di base (o fisso)
        bool fisso = false;        // colore fisso: niente luce, solo la foschia
    };
    struct Parte {
        std::string nome;
        float perno[3]{}, asse[3]{0, 0, 1};
        int prima = 0, ultima = -1;   // facce
        double giri_min = 0.0;        // 0: angolo comandato
        bool nascosta = false;        // ad angolo zero è dentro: non si disegna (carrello, portelli, aerofreno)
    };
    std::string nome, categoria;
    std::vector<float> vertici;             // x, y, z
    std::vector<std::vector<int>> facce;    // indici dei vertici
    std::vector<int> materiale_faccia;
    std::vector<Materiale> materiali;
    std::vector<Parte> parti;
    float raggio = 0.0f;                    // raggio della sfera che lo contiene (per lo scarto)
    float impronta[4]{};                    // x0, x1, y0, y1: il rettangolo sul suolo, per posarlo
    double massa_kg = 0.0, volume_m3 = 0.0; // il corpo: dal blocco [corpo] del file, per il modello di danno (tools/modelli/corpi.py)
    bool chiuso = false;                    // superficie chiusa e orientata (tools/modelli/verifica.py): le facce di spalle non si disegnano

    static Modello carica(const std::string& percorso);   // lancia std::runtime_error
    int parte(std::string_view chi) const;                // −1 se manca
};

// Un modello messo nel mondo
struct Istanza {
    const Modello* modello = nullptr;
    double x = 0, y = 0, z = 0;   // origine del modello (al suolo)
    double prua = 0;              // gradi dal nord, senso orario (l'asse x del modello verso la prua)
    double beccheggio = 0, rollio = 0;   // gradi, per i velivoli e le armi in volo (muso su, ala destra giù)
    std::vector<double> angoli;   // gradi, uno per parte (le parti a giri continui li calcolano dal tempo)
    std::vector<double> corse;    // metri verso l'alto del modello, uno per parte, dopo la rotazione: lo stelo di una gamba che si schiaccia
    bool relitto = false;         // distrutto: schiacciato, inclinato, annerito, antenne ferme
    float resta = 0.45f;          // del relitto: quanto ne resta in altezza
    float luce = 1.0f;            // meno di 1: annerito dal fumo, senza essere un relitto
    double temperatura = 10.0, caldo = 0.0;   // per il canale termico: °C della scocca e kelvin in più del motore, dietro
};

}  // namespace prizrak
