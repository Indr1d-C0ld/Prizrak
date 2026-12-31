#pragma once
// La telemetria di una sortita (nodo 121; docs/17_progetto_obiettivi_e_statistiche.md §2.7): i campioni del volo, uno al secondo, gli eventi e, radar per radar, da
// quando a quando ci ha tenuti in traccia. Sta accanto al nastro in un file `.tel`, per rivederla nel quaderno senza rigiocare il volo.
//
// È una copia comoda, mai una fonte: si rifà dal nastro, uguale byte per byte, e nessun voto, obiettivo, statistica o riga del libretto la legge. Chi la raccoglie
// (`RaccoltaTelemetria`) guarda soltanto: non entra nell'impronta, non chiede numeri a caso e non cambia niente del volo.
//
// Ogni campo sta in 16 bit, col suo passo e il suo zero scritti nel file. Il passo è una parte DISPARI dell'unità che si mostra (0,2 m; 0,04 km/h): così il numero
// arrotondato due volte, qui e sullo schermo, è lo stesso che si avrebbe dal valore intero, e la telemetria non contraddice mai la riga del libretto.

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "traffico_aereo.hpp"

namespace prizrak {

class Missione;
class Terreno;
class VoloProva;
struct CampioneVolo;

enum class CampoTel : std::uint8_t { x, y, quota, sul_suolo, vi, mach, vario, carico, incidenza, rollio, beccheggio, prua, giri, pb, carburante, tracce, illuminato, beryoza };
inline constexpr int N_CAMPI_TEL = 18;

struct DatiCampoTel {
    const char* sigla;      // nel file e in testa al .csv
    const char* unita;
    double passo, zero;     // valore = zero + passo · (codice − PRIMO)
    int decimali;           // quanti se ne mostrano
};
const DatiCampoTel& dati_campo(CampoTel c);

enum class EventoTel : std::uint8_t { inizio, decollo, atterraggio, schianto, oltre, di_qua, sgancio, visto, illuminato, fine };
inline constexpr int N_EVENTI_TEL = 10;

struct TelemetriaVolo {
    // I codici dei 16 bit: 0 il valore non c'è, 1 è più basso della portata, 65535 più alto. Un valore tagliato vale il suo limite, e chi lo mostra lo dice
    static constexpr std::uint16_t ASSENTE = 0, SOTTO = 1, PRIMO = 2, ULTIMO = 65534, SOPRA = 65535;
    static constexpr int VERSIONE = 1;

    // di quale nastro è
    std::uint64_t impronta = 0, seme = 0;
    std::uint32_t passi = 0;
    std::string missione;
    double passo_s = 1.0 / 60.0;   // un passo della simulazione; il campione i è al passo 60·i + 1

    struct CampoLetto {
        double passo = 1.0, zero = 0.0;
        std::vector<std::uint16_t> codici;
    };
    std::array<CampoLetto, N_CAMPI_TEL> campi;
    struct Evento {
        std::uint32_t passo = 0;
        EventoTel tipo = EventoTel::inizio;
        std::string nome;           // l'arma, il radar
        bool operator==(const Evento&) const = default;
    };
    std::vector<Evento> eventi;     // in ordine di tempo
    struct Tratto {
        std::uint32_t da = 0, a = 0;   // il primo e l'ultimo passo, compresi
        bool operator==(const Tratto&) const = default;
    };
    struct RadarTel {
        std::string nome;           // come nel debriefing
        std::vector<Tratto> traccia, tiro;
        bool operator==(const RadarTel&) const = default;
    };
    std::vector<RadarTel> radar;    // solo quelli che ci hanno avuti, nell'ordine del debriefing

    TelemetriaVolo();
    int campioni() const { return static_cast<int>(campi[0].codici.size()); }
    bool vuota() const { return campioni() == 0; }
    std::optional<double> valore(CampoTel c, int i) const;   // niente se non c'è
    int taglio(CampoTel c, int i) const;                     // −1 o +1: fuori dalla portata
    double tempo(int i) const { return (60.0 * i + 1.0) * passo_s; }
    double secondi(std::uint32_t passo) const { return passo * passo_s; }
    double durata() const { return secondi(passi); }
    int campione_a(std::uint32_t passo) const;               // il più vicino
    double secondi_di(const std::vector<Tratto>& v) const;
    std::string chiave() const;                              // la stessa della riga `S` del libretto

    void aggiungi(const CampioneVolo& q);
    std::vector<std::uint8_t> in_byte() const;
};

// Com'è andata a leggere un file, e perché non si usa
struct LetturaTel {
    enum class Stato : std::uint8_t { buona, manca, illeggibile, estranea, futura, rovinata, di_altro };
    Stato stato = Stato::manca;
    TelemetriaVolo t;               // solo se è buona
    bool buona() const { return stato == Stato::buona; }
};
LetturaTel tel_da_byte(const std::vector<std::uint8_t>& byte, const std::string& chiave = {});   // con una chiave: dev'essere la sua. Non lancia mai
LetturaTel leggi_tel(const std::string& file, const std::string& chiave = {});
std::string perche_non_si_usa(LetturaTel::Stato s);

std::string file_tel(const std::string& nastro);   // lo stesso nome, con .tel
std::string file_csv(const std::string& nastro);
// Su un file provvisorio e poi il cambio di nome: o tutto il file, o quello di prima. Falso, e `perche`, se non ci si riesce
bool scrivi_intero(const std::string& file, const char* dati, std::size_t n, std::string* perche = nullptr);
bool salva_tel(const TelemetriaVolo& t, const std::string& file, std::string* perche = nullptr);
bool salva_csv(const TelemetriaVolo& t, const std::string& file, std::string* perche = nullptr);
std::string in_csv(const TelemetriaVolo& t);

const char* nome_evento(EventoTel e);              // «SGANCIO»
std::string evento_in_chiaro(const TelemetriaVolo::Evento& e);   // «SGANCIO KAB-500L»
// Il consumo: i chili usciti dai serbatoi nei sessanta secondi prima del campione. Niente nel primo minuto: non si inventa
std::optional<double> consumo_al_minuto(const TelemetriaVolo& t, int i);

// Chi la raccoglie. La scena lo chiama dopo ogni passo della missione, come ContaVolo
class RaccoltaTelemetria {
public:
    void azzera(const std::string& dati, const Terreno& terreno);   // a ogni decollo
    void raccolta(bool si) { accesa_ = si; }                        // per le prove e le misure
    void passo(const Missione& m, const VoloProva& v);
    const ConfineInterno& confine() const { return confine_; }
    // Il volo com'è adesso. L'impronta e i passi sono quelli del nastro
    TelemetriaVolo finita(std::uint64_t impronta, std::uint32_t passi, std::uint64_t seme, const std::string& missione, double passo_s) const;

private:
    struct RadarAperto {
        TelemetriaVolo::RadarTel r;
        double secondi = 0.0;       // quanti ne aveva al passo prima
        bool tiro = false;
    };
    void evento(EventoTel tipo, std::uint32_t passo, const std::string& nome = {}) { t_.eventi.push_back({passo, tipo, nome}); }

    TelemetriaVolo t_;
    std::vector<RadarAperto> radar_;
    ConfineInterno confine_;
    std::uint32_t passi_ = 0, in_aria_da_ = 0;
    bool terra_ = false, oltre_ = false, schianto_ = false, accesa_ = true;
    std::size_t armi_ = 0;
};

}  // namespace prizrak
