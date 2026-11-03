#pragma once
// La difesa aerea della slice (nodo 4): siti con i loro modelli (data/siti, data/modelli), radar ai ruoli
// (data/radar), catena d'ingaggio dell'I-HAWK (scoperta, valutazione, acquisizione dell'HPI, aggancio, pronto al
// lancio) coi tempi dello scenario (data/scenari), e ciò che riceve l'avvisatore SPO-15 «Beryoza» del Prizrak.
// Deterministica: avanza col passo della simulazione, estrazioni dal seme dello scenario.

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/modello.hpp"
#include "nucleo/radar.hpp"

namespace prizrak {

class Terreno;

enum class StatoBatteria : std::uint8_t { riposo, scoperta, valutazione, acquisizione, aggancio, lancio };
const char* nome_stato(StatoBatteria s);

// Avvisatore SPO-15 (dossier 02 §4.1; data/sensori/spo15.toml se c'è)
struct DatiBeryoza {
    double f_min_ghz = 4.4, f_max_ghz = 10.0;
    double sensibilita_dbm = -45.0;      // impulsi
    double sensibilita_cw_dbm = -60.0;   // onda continua (integrazione lunga)
    double guadagno_dbi = 0.0, perdite_db = 3.0;
    double el_min_deg = -30.0;
    double dinamica_db = 30.0, passo_db = 2.0;
    double el_max_deg = 30.0;
    static DatiBeryoza carica(const std::string& percorso);
};

// Una minaccia come la mostra la Beryoza in questo passo
struct Contatto {
    int radar = 0;
    double rilevamento = 0.0;   // gradi rispetto alla prua, positivo a destra (con l'errore dell'apparato)
    double livello_db = 0.0;    // sopra la soglia
    bool aggancio = false;      // illuminatore in inseguimento su di noi
    char tipo = 0;              // lettera della libreria (П З Х Н F С) o 0
};

class DifesaAerea {
public:
    // cartella dati e file dello scenario; lancia std::runtime_error se mancano i file
    DifesaAerea(const std::string& dati, const std::string& scenario, const Terreno& terreno);

    void passo(double t, double dt, const BersaglioRadar& prizrak, const FirmaRadar& firma, double prua_prizrak,
               double rollio_prizrak);

    const std::vector<Istanza>& istanze() const { return istanze_; }
    const std::vector<std::unique_ptr<Radar>>& radar() const { return radar_; }
    const std::vector<Contatto>& beryoza() const { return contatti_; }
    StatoBatteria stato_batteria() const { return stato_; }
    double tempo_nello_stato() const { return t_ - t_stato_; }
    bool tracciato() const;   // almeno un radar ha la traccia del Prizrak
    std::uint64_t seme() const { return seme_; }
    std::uint64_t impronta() const;

private:
    struct Elemento {
        std::size_t istanza;
        int radar = -1;          // indice in radar_
        std::string ruolo;
    };
    void cambia(StatoBatteria s);

    const Terreno& terreno_;
    std::map<std::string, std::unique_ptr<Modello>> modelli_;
    std::vector<Istanza> istanze_;
    std::vector<std::unique_ptr<Radar>> radar_;
    std::vector<Elemento> elementi_;
    DatiBeryoza beryoza_;
    std::vector<Contatto> contatti_;
    std::uint64_t seme_ = 1986;
    double t_ = 0.0, t_stato_ = 0.0, t_ultima_traccia_ = -1e9;
    StatoBatteria stato_ = StatoBatteria::riposo;
    double valutazione_s_ = 15.0, acquisizione_max_s_ = 15.0, lancio_dopo_s_ = 6.0, perdita_s_ = 10.0;
    int hpi_ = -1;               // l'HPI assegnato (indice in radar_)
};

}  // namespace prizrak
