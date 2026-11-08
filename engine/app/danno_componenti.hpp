#pragma once
// Il danno a componenti (nodo 74; dossier 16 §3.1, §4, 27 §4, 31 §5): un bersaglio è una sagoma con una pelle e dei componenti dietro, ognuno
// con la sua parte dell'area esposta, la sua protezione in mm d'acciaio equivalente e la sua probabilità di essere perso se colpito, P(k|h).
// Le schegge di uno scoppio arrivano per classi di Mott (nucleo/testate.hpp) dentro e fuori dalla fascia laterale; THOR dice quali passano
// la pelle e la protezione; i colpi si contano con una Poisson rovesciata e si applicano uno alla volta: sano → danneggiato → perso, e un
// componente già danneggiato si perde col doppio della probabilità (31 §5.1). Ogni estrazione è un hash del seme, dell'oggetto, del
// componente, del colpo e del canale: niente dipende dal passo o dall'ordine. I numeri stanno in data/danni/sagome.toml, tutti STIMA.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "nucleo/testate.hpp"

namespace prizrak {

// Che cosa fa la perdita di un componente: M-kill, F-kill, K-kill (16 §3.1), o un sistema dell'aereo (SistemiAereo)
enum class EffettoComponente : std::uint8_t { niente, mobilita, armi, sensori, equipaggio, carburante, munizioni, struttura, pilota, sistema };
enum class StatoComponente : std::uint8_t { sano, danneggiato, perso };

struct Componente {
    std::string nome;
    double parte = 0.0;          // la parte dell'area esposta dietro cui sta
    double protezione_mm = 0.0;  // dopo la pelle, mm d'acciaio dolce equivalente
    double p_kh = 0.3;           // P(k|h): un colpo che arriva lo fa perdere
    bool esterno = false;        // sta fuori dalla pelle: cingoli, antenne, ottiche
    EffettoComponente effetto = EffettoComponente::niente;
    std::string combustibile;    // per i serbatoi: gasolio, benzina, jp4, jp8, cherosene
    std::string sistema;         // per l'aereo in volo: il nome del sistema di SistemiAereo
};

struct Sagoma {
    std::string nome;
    double area_m2 = 0.0;        // area media esposta; 0: dal volume del corpo (sagoma_di)
    double estensione_m = 0.0;   // ingombro, per quanto della fascia di schegge lo prende; 0: dalla radice dell'area
    Metallo pelle = Metallo::acciaio_dolce;
    double pelle_mm = 0.0;
    double efficacia = 1.0;      // taratura: la parte dei colpi sulla pelle che raggiunge davvero qualcosa (solo l'aereo in volo, vedi il file)
    std::vector<Componente> componenti;
};

// Le schegge che arrivano a un bersaglio: per componente, i colpi attesi λ; più la velocità della scheggia più veloce che arriva (per l'innesco)
struct ColpiSchegge {
    std::vector<double> lambda;
    double sulla_pelle = 0.0;   // colpi attesi sulla sagoma, passino o no
    double v_max = 0.0;         // m/s, dopo la pelle
};

// Uno scoppio come lo vedono le schegge
struct ScoppioSchegge {
    double x = 0, y = 0, z = 0;
    std::array<double, 3> asse{0.0, 0.0, -1.0};   // il verso del moto dell'ordigno rispetto al bersaglio
    double v_asse = 0.0;                          // quanto: si somma alla velocità di Gurney e piega la fascia in avanti
    double rho = 1.225;                           // densità dell'aria
    Testata testata;
};
inline constexpr double FASCIA_GRADI = 15.0;   // ±15° attorno alla normale all'asse (16 §2.7) [M]
inline constexpr double NELLA_FASCIA = 0.65;   // 60–70% delle schegge (16 §2.7) [M]
inline constexpr int CLASSI_SCHEGGE = 16;      // i quantili di Mott (16 §3.1 propone 32–256 raggi: qui per classi di massa, senza direzione)
inline constexpr double SOGLIA_J = 79.0;       // l'energia minima per mettere fuori uso un componente o una persona (16 §2.7) [M]

// Le schegge sul bersaglio in (bx, by, bz). `area`: quella esposta; `riparo`: dietro un muro passano solo per sbaglio (16 §2.5)
ColpiSchegge schegge_su(const ScoppioSchegge& s, const Sagoma& g, double bx, double by, double bz, double area_m2, bool riparo);

// Come finisce: K, fuori uso (M o F), danneggiato, fuoco acceso, munizioni colpite; e quante volte ogni componente è stato colpito
struct EsitoComponenti {
    bool distrutto = false, fuori_uso = false, danneggiato = false, fuoco = false, munizioni = false;
    std::vector<int> colpi;   // per componente
    int totale = 0;
};

class Sagome {
public:
    static Sagome carica(const std::string& percorso);   // lancia std::runtime_error; senza file nessuna sagoma, e il danno resta quello di prima
    const Sagoma* trova(const std::string& nome) const;
    // la sagoma di un ruolo (sito, colonna) o di una classe di data/danni/corpi.toml
    const Sagoma* di_ruolo(const std::string& ruolo) const;
    // L'innesco di un serbatoio forato (31 §4.2): per combustibile, velocità della scheggia; `incendiaria` per i colpi API, HEI e termite
    double p_innesco(const std::string& combustibile, double v_m_s, bool incendiaria) const;
    bool vuoto() const { return sagome_.empty(); }
    // Applica i colpi agli stati (uno per componente; si allungano se servono). `seme`, `oggetto` e `evento` fanno gli hash delle estrazioni
    EsitoComponenti applica(const Sagoma& g, const ColpiSchegge& c, std::vector<StatoComponente>& stati, std::uint64_t seme, std::uint64_t oggetto, std::uint64_t evento) const;

private:
    std::vector<Sagoma> sagome_;
    std::vector<std::pair<std::string, std::string>> ruoli_;
    std::vector<std::string> combustibili_;
    std::vector<std::array<double, 3>> innesco_;   // per combustibile: scheggia lenta, scheggia veloce, incendiaria
    double v_veloce_ = 1000.0;
};

// Un numero da 0 a 1 da quattro interi (splitmix), per tutte le estrazioni del danno
double uniforme_danno(std::uint64_t a, std::uint64_t b, std::uint64_t c, std::uint64_t d);

// Il processo unico delle esplosioni secondarie e delle cotture (31 §4.7, PROPOSTA DI GIOCO): ogni oggetto che brucia con munizioni o
// carburante ha un tasso; il prossimo evento viene dal tempo del precedente e da un u per oggetto e numero d'evento, quindi non dipende
// dal passo né dall'ordine. Il primo scoppio di una testata nel fuoco è lognormale (mediana 3 min, 10% a 90 s, 31 §4.4)
enum class GenereSecondario : std::uint8_t { deposito, mezzo, serbatoio, testata };
struct ProcessoSecondario {
    GenereSecondario genere = GenereSecondario::deposito;
    std::uint64_t id = 0;     // l'oggetto
    int n = 0;                // eventi già avvenuti
    double inizio_s = 0.0;    // quando ha preso fuoco
    double tasso_min = 0.1;   // eventi al minuto, dopo il primo
    int massimo = 1;
    // il tempo dell'evento numero n, dal tempo dell'evento prima (o dall'inizio del fuoco)
    double prossimo(double dopo_s, std::uint64_t seme) const;
};

// Il fuoco nei campi e nei boschi (data/danni/fuoco.toml): un modello di Anderson per tipo di suolo (gli indici di Suolo, nucleo/terreno.hpp)
struct DatiFuoco {
    std::array<ModelloFuoco, 8> modelli{};
    std::array<bool, 8> presente{}, bosco{};
    double umidita_minima = 0.05, umidita_massima = 0.25, umidita_pioggia = 0.40, riduzione_aperto = 0.4, riduzione_bosco = 0.15;
    static DatiFuoco carica(const std::string& percorso);   // senza file nessun modello: il fronte non avanza
    const ModelloFuoco* di(int suolo) const { return suolo >= 0 && suolo < 8 && presente[static_cast<std::size_t>(suolo)] ? &modelli[static_cast<std::size_t>(suolo)] : nullptr; }
    // l'umidità del combustibile morto: dalla stagione (secco da 0 a 1) e dalla pioggia
    double umidita(double secco, bool piove) const { return piove ? umidita_pioggia : umidita_minima + (umidita_massima - umidita_minima) * (1.0 - secco); }
    double riduzione(int suolo) const { return suolo >= 0 && suolo < 8 && bosco[static_cast<std::size_t>(suolo)] ? riduzione_bosco : riduzione_aperto; }
};

}  // namespace prizrak
