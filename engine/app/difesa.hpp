#pragma once
// La difesa aerea della slice (nodi 4 e 5): siti con i loro modelli (data/siti, data/modelli), radar ai ruoli
// (data/radar), catena d'ingaggio dell'I-HAWK (scoperta, valutazione, acquisizione dell'HPI, aggancio, pronto al
// lancio) coi tempi dello scenario (data/scenari), i MIM-23B dai lanciatori della sezione (data/armi/mim23b.toml),
// guidati finché il loro HPI illumina il Prizrak, l'esito sul Prizrak (data/danni/prizrak.toml), i danni al sito per
// ruolo (data/danni/sito_ihawk.toml) e ciò che riceve l'avvisatore SPO-15 «Beryoza» del Prizrak.
// Deterministica: avanza col passo della simulazione, estrazioni dal seme dello scenario.

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "grafica/modello.hpp"
#include "nucleo/armi.hpp"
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

// Ciò che è successo in un passo, per gli effetti e per la scena
enum class TipoEvento : std::uint8_t { lancio, scoppio, abbattuto, danneggiato, distrutto_elemento, danneggiato_elemento };
struct EventoDifesa {
    TipoEvento tipo = TipoEvento::lancio;
    double x = 0, y = 0, z = 0;
    double distanza = 0.0;   // scoppio: distanza dal Prizrak
    int elemento = -1;       // per gli elementi del sito: indice in elementi()
};

// Un elemento di un sito, col suo stato di danno
struct ElementoSito {
    std::size_t istanza = 0;
    int radar = -1;            // indice in radar(), o −1
    std::string ruolo, nome;
    int sezione = -1;          // lanciatori: l'elemento HPI della loro sezione (il più vicino)
    int missili = 0;           // lanciatori: missili sulle rotaie
    bool distrutto = false, danneggiato = false;
};

// Un MIM-23B in volo, con l'HPI che lo guida
struct MissileHawk {
    Ordigno o;
    int hpi = -1;              // indice in radar()
    int lanciatore = -1;       // indice in elementi()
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
    const std::vector<ElementoSito>& elementi() const { return elementi_; }
    const std::vector<MissileHawk>& missili() const { return missili_; }   // in volo
    const std::vector<EventoDifesa>& eventi() const { return eventi_; }    // dall'ultima volta che si sono consumati
    void consuma_eventi() { eventi_.clear(); }
    int missili_lanciati() const { return lanciati_; }
    // Un'arma esplosa sul terreno (x, y, z): danni agli elementi dei siti per ruolo e per distanza (data/danni). Un
    // radar fuori uso si spegne; l'HPI fuori uso non illumina più e la sua sezione non ingaggia; un lanciatore fuori
    // uso non lancia; senza BCC la batteria non valuta. Gli eventi si aggiungono a eventi().
    void colpo(double x, double y, double z, const std::string& testata);
    StatoBatteria stato_batteria() const { return stato_; }
    double tempo_nello_stato() const { return t_ - t_stato_; }
    bool tracciato() const;   // almeno un radar ha la traccia del Prizrak
    std::uint64_t seme() const { return seme_; }
    std::uint64_t impronta() const;

private:
    void cambia(StatoBatteria s);
    void lancia(double t, const BersaglioRadar& p);
    bool fuori_uso(const std::string& ruolo) const;   // c'è almeno un elemento di quel ruolo e sono tutti distrutti

    const Terreno& terreno_;
    std::map<std::string, std::unique_ptr<Modello>> modelli_;
    std::vector<Istanza> istanze_;
    std::vector<std::unique_ptr<Radar>> radar_;
    std::vector<ElementoSito> elementi_;
    std::unique_ptr<DatiArma> hawk_;
    TabelleDanni danni_prizrak_, danni_sito_;
    std::vector<MissileHawk> missili_;
    std::vector<EventoDifesa> eventi_;
    int lanciati_ = 0, colpi_ = 0;
    double t_ultimo_lancio_ = -1e9, intervallo_lanci_s_ = 5.0;
    DatiBeryoza beryoza_;
    std::vector<Contatto> contatti_;
    std::uint64_t seme_ = 1986;
    double t_ = 0.0, t_stato_ = 0.0, t_ultima_traccia_ = -1e9;
    StatoBatteria stato_ = StatoBatteria::riposo;
    double valutazione_s_ = 15.0, acquisizione_max_s_ = 15.0, lancio_dopo_s_ = 6.0, perdita_s_ = 10.0;
    int hpi_ = -1;               // l'HPI assegnato (indice in radar_)
};

}  // namespace prizrak
