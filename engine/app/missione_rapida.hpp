#pragma once
// La partita veloce (nodo 64; visione §10.8): una missione da un seme e da pochi parametri. Stesso seme e stessi parametri, stessa missione: basta il codice.
// Scrive un file di missione come quelli di data/missioni, che si gioca, si rivede e si apre nell'editor come gli altri. Nessun numero casuale fuori dal seme.

#include <cstdint>
#include <string>
#include <vector>

#include "conflitto.hpp"

namespace prizrak {

class Luoghi;
class Terreno;

struct ParametriRapida {
    enum Tipo { tipo_a_caso, batteria, radar, centro, colonna, sito, N_TIPI };
    enum Ora { ora_a_caso, alba, giorno, tramonto, notte, N_ORE };
    int tipo = tipo_a_caso, ora = ora_a_caso;
    // 0.85: il gradino di conflitto al posto di «pace o guerra». La pace di prima è la guerra fredda, la guerra di prima la convenzionale
    Gradino gradino = Gradino::guerra_fredda;
    bool in_volo = false, teatro_acceso = true;
    bool guerra() const { return guerra_del_gradino(gradino); }
    // La partita veloce sa fare solo attacchi: in guerra fredda e in crisi non si colpisce, e la schermata non genera (i codici di prima si rileggono lo stesso)
    bool offerta() const { return guerra(); }
    std::uint32_t seme = 1986;

    // «R-B3PNA-0007C2»: tipo, ora, situazione, partenza, teatro, poi il seme in base 36. La situazione è P, C, L, G (guerra fredda, crisi, guerra
    // limitata, guerra convenzionale): fino alla 0.84.3 c'erano solo P (pace) e G (guerra), che si leggono come prima
    // 0.92 (regola qualita_092): la qualità della NATO. Nel codice è una lettera dopo il teatro, A, E o S («R-B3GBAE-0007C2»), solo se non è
    // di linea: un codice di linea è quello di prima, e un codice di prima (14 lettere) si legge di linea. Il nome della missione e il
    // protocollo vengono dal codice senza la lettera (codice_base): la qualità non cambia il foglio né la carta del giorno, solo l'avversario
    Qualita avversario = Qualita::di_linea;
    // 0.101.1 (D86): la qualità del Patto, che va nel foglio ([conflitto] qualita_patto). Nel codice è una «P» seguita da A, E o S, dopo la
    // lettera della NATO se c'è («R-B3GBAPS-0007C2», «R-B3GBAEPA-0007C2»), solo se non è di linea: i codici di prima si leggono di linea
    Qualita patto = Qualita::di_linea;
    std::string codice() const;
    std::string codice_base() const;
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
