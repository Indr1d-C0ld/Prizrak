#pragma once
// La partita veloce (nodo 64; visione §10.8): una missione da un seme e da pochi parametri. Stesso seme e stessi parametri, stessa missione: basta il codice.
// Scrive un file di missione come quelli di data/missioni, che si gioca, si rivede e si apre nell'editor come gli altri. Nessun numero casuale fuori dal seme.

#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

class Luoghi;
class Terreno;

struct ParametriRapida {
    enum Tipo { tipo_a_caso, batteria, radar, centro, colonna, sito, N_TIPI };
    enum Ora { ora_a_caso, alba, giorno, tramonto, notte, N_ORE };
    int tipo = tipo_a_caso, ora = ora_a_caso;
    bool guerra = false, in_volo = false, teatro_acceso = true;
    std::uint32_t seme = 1986;

    // «R-B3PNA-0007C2»: tipo, ora, guerra, partenza, teatro, poi il seme in base 36
    std::string codice() const;
    static bool da_codice(const std::string& c, ParametriRapida& p);
    static const char* nome_tipo(int t);
    static const char* nome_ora(int o);
};

// Un bersaglio vero del teatro, dalla parte della NATO: per la partita veloce e per l'editor. Gli obiettivi sono quelli del file di missione
struct Bersaglio {
    std::string nome, riga_obiettivi, sommario, compito1, compito2, nome_primari;
    std::string posto, colonna, luogo;
    std::vector<std::string> primari, secondari;
    int mezzi = 0, strutture = 0, tipo = 0;
    double x = 0, y = 0, lat = 0, lon = 0;
};
// Il punto 2 dell'ordine per quel bersaglio: «2. Compito: …», a capo fra le parole, poi la finestra
std::vector<std::string> righe_compito(const Bersaglio& b);
// Quelli di un tipo (ParametriRapida::batteria … sito), a ovest del confine del gioco, sempre nello stesso ordine
std::vector<Bersaglio> bersagli_teatro(int tipo, const std::string& dati, const Terreno& terreno, const Luoghi& luoghi);

// Il bersaglio scelto e il testo del file. Lancia std::runtime_error se nel teatro non c'è niente di quel tipo
struct MissioneRapida {
    std::string nome, toml, bersaglio;
    int tipo = 0;
};
MissioneRapida genera_rapida(const ParametriRapida& p, const std::string& dati, const Terreno& terreno, const Luoghi& luoghi);

}  // namespace prizrak
