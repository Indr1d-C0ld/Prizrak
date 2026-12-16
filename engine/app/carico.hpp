#pragma once
// Il carico di missione e l'interfaccia al decollo (nodo 75; dossier 29 §13, dossier 21 §10, docs/08_progetto_puntamento_e_cannone.md
// §4.3 e §7). Quattro baie interne (B1, B2 principali, L1, L2 laterali; niente piloni), le armi di data/armi che hanno `per_baia`,
// disponibili dalla loro data di servizio rispetto a quella della missione; il serbatoio di baia; le cartucce del cannone col loro nastro;
// le scelte che servono ai nodi dopo, solo come dati (codice laser, testa delle antiradar). Ne vengono massa, baricentro e inerzie per il
// modello di volo. Dati in data/aerei/prizrak/baie.toml. Carico e interfaccia vanno sul nastro in testo, righe chiave=valore, come le
// regole: un nastro si rivede col carico con cui è stato volato

#include <array>
#include <compare>
#include <optional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "nucleo/armi.hpp"

namespace prizrak {

struct Data {
    int anno = 1986, mese = 10, giorno = 17;
    auto operator<=>(const Data&) const = default;
};
// «17 ottobre 1986»; se non si legge, il 17 ottobre 1986 (il giorno di tutte le missioni del gioco)
Data data_da_testo(const std::string& s);
// «1984-04-14», «1984-04» o «1984»: dove si sa solo l'anno vale dal primo gennaio (dossier 21 §10.1). Vuota o illeggibile: nessuna
std::optional<Data> data_servizio(const std::string& s);

struct DatiBaia {
    std::string nome;
    bool principale = true;
    double x = 12.6, y = 0.0, z = 0.6;   // x dal muso, y a destra, z in basso dal baricentro
    std::array<double, 3> misure{5.0, 1.6, 0.95};
    double massimo = 1600.0;
};

struct DatiBaie {
    double baricentro_x = 12.28;
    std::vector<DatiBaia> baie;   // B1, B2, L1, L2
    double eiettore_missili = 120.0, trave_multipla = 60.0, trapezio = 34.0;
    int trave_oltre = 3;
    double guscio = 150.0, carburante = 1450.0;   // il serbatoio di baia
    std::vector<int> colpi{0, 50, 100, 150};
    double cartuccia = 0.832;
    std::array<double, 3> cassetta{9.5, -0.5, 0.0};
    std::string cannone_dal = "1984-04-14";
    std::vector<std::string> nastri{"misto", "alto_esplosivo", "perforante", "traccianti"};
    int codici_laser = 5;
    std::vector<std::string> teste_kh58{"A", "A'", "B", "C"};
    std::array<std::string, 4> consigliato;
    int consigliati_colpi = 150;
    double rakurs = 750.0;   // 1.2.0 (nodo 106): la massa del contenitore «Rakurs», da data/sensori/rakurs.toml (la mette VoloProva)
    std::string consigliato_nastro = "misto";
    int indice(const std::string& baia) const;   // −1 se non c'è
    static DatiBaie carica(const std::string& percorso);   // lancia std::runtime_error
};

// Le armi che possono stare in una baia: quelle di data/armi con `per_baia`, in ordine di nome del file. Quelle con `fuori_dal_carico` restano
// nell'armeria (dati, modelli, nastri di prima) ma `armi_per_baia` non le offre
struct Armeria {
    struct Voce {
        std::string id;          // il nome del file senza estensione: kab500l
        DatiArma d;
        std::optional<Data> dal;
        bool principale = true;  // B: baie principali; L: laterali
        int per_baia = 1;        // quante ne stanno al più, per ingombro (dossier 29 §13.2)
    };
    std::vector<Voce> armi;
    const Voce* trova(const std::string& id) const;
    static Armeria carica(const std::string& cartella_armi);   // lancia std::runtime_error
};

struct CaricoBaia {
    std::string arma;        // l'id dell'arma; vuoto: niente arma
    int quante = 0;
    bool serbatoio = false;  // il serbatoio di baia, solo nelle principali
    int codice = 2;          // il codice laser, K1–K5, per le armi a guida laser: di serie K2, quello della pagina LASER
    std::string testa;       // la banda della testa, per le antiradar
    bool rakurs = false;     // 1.2.0 (nodo 106, regola rakurs_106): il contenitore da ricognizione «Rakurs», solo in una principale, al posto delle armi
    bool vuota() const { return !serbatoio && !rakurs && (arma.empty() || quante <= 0); }
    bool operator==(const CaricoBaia&) const = default;
};

struct CaricoMissione {
    std::array<CaricoBaia, 4> baie{};
    int colpi = 0;
    std::string nastro = "misto";
    // le due sottobande del localizzatore montate a terra (nodo 77), «A,C»; vuoto: quelle di serie di data/sensori/localizzatore.toml
    std::string localizzatore;
    bool operator==(const CaricoMissione&) const = default;
    std::string in_testo() const;
    // quel che non si capisce resta di serie (baie vuote, niente colpi): poi lo controlla `verifica`
    static CaricoMissione da_testo(const std::string& testo);
};

// quante armi di quel tipo stanno in quella baia: per ingombro e per peso. 0: non ci va
int massimo_in_baia(const Armeria::Voce& v, const DatiBaia& b, const DatiBaie& d);
bool in_servizio(const Armeria::Voce& v, Data quando);
bool cannone_in_servizio(const DatiBaie& d, Data quando);
// gli id delle armi che si possono mettere in quella baia alla data, in ordine
std::vector<std::string> armi_per_baia(const Armeria& a, const DatiBaie& d, int baia, Data quando);
// la massa di una baia: le armi che ci sono ancora (`vive`), più gli adattatori del carico montato a terra, più il serbatoio
double massa_baia(const CaricoBaia& montato, int vive, double carburante_serbatoio, const Armeria& a, const DatiBaie& d);
// Il carico è valido? Vuoto: sì; se no la causa. Con `quando` controlla anche le date (la schermata); il nastro no: si rivede come fu
std::string verifica(const CaricoMissione& c, const Armeria& a, const DatiBaie& d, std::optional<Data> quando);
// 1.2.0: in quale baia è il «Rakurs»; −1 se non c'è
int baia_rakurs(const CaricoMissione& c);
// il carico consigliato di serie, con quel che alla data non c'è ancora tolto
CaricoMissione carico_consigliato(const Armeria& a, const DatiBaie& d, Data quando);

// 0.86 (regola voto_086; docs/10 §3.4, decisione U7; PROPOSTA DI GIOCO): il carico di serie per gradino. In guerra fredda e in crisi niente
// armi: le baie vuote e nessun colpo (il serbatoio di baia è ammesso, ma lo sceglie il pilota: uno solo sbilancia l'aereo di lato, due pesano
// 3200 kg); in guerra limitata e convenzionale quello dell'ordine
CaricoMissione carico_per_gradino(const CaricoMissione& dell_ordine, Gradino g);
// Il carico sta nelle regole della notte? Vuoto: sì; se no l'avviso per la schermata. In guerra fredda niente armi; in crisi sono ammessi i
// missili aria-aria d'autodifesa. Non impedisce niente: ne risponde il voto, se l'arma si usa
std::string avviso_carico(const CaricoMissione& c, Gradino g, const Armeria& a);

// Massa e momenti del carico per il modello di volo, rispetto al baricentro di progetto, assi corpo (x avanti, y destra, z giù)
struct MasseCarico {
    double massa = 0.0;
    double sx = 0.0, sy = 0.0, sz = 0.0;              // momenti statici, kg·m
    double ixx = 0.0, iyy = 0.0, izz = 0.0, ixz = 0.0;   // come masse puntiformi, kg·m²
};
// `vive`: le armi rimaste per baia; `serbatoi`: il carburante dei serbatoi di baia
// `trattenuto_kg` (0.79): bossoli e maglie dei colpi sparati, che restano nella cassetta
MasseCarico masse_carico(const CaricoMissione& montato, const std::array<int, 4>& vive, const std::array<double, 4>& serbatoi, int colpi,
                         const Armeria& a, const DatiBaie& d, double trattenuto_kg = 0.0);

// L'interfaccia al decollo (concept 02, manuale capitolo 2): da che cosa parte la cabina. Di serie quella di sempre
struct InterfacciaDecollo {
    int pagina_s = 0, pagina_d = 0;   // VoloProva::PaginaSinistra (CART…) e PaginaDestra (TV…)
    int mfd_attivo = 1;
    int carta_km = 40;                // 10, 20, 40, 80
    bool minacce = true;
    int goniometro = 2;               // 0 spento, 1 il rilevamento, 2 anche la cornice
    std::string vista = "frontale";
    bool operator==(const InterfacciaDecollo&) const = default;
    bool di_serie() const { return *this == InterfacciaDecollo{}; }
    std::string in_testo() const;
    static InterfacciaDecollo da_testo(const std::string& testo);   // quel che non capisce o è fuori campo resta di serie
};
inline constexpr std::array<const char*, 6> PAGINE_SINISTRA{"CART", "NAV", "PIAN", "RCS", "SAU", "MET"};
inline constexpr std::array<const char*, 8> PAGINE_DESTRA{"TV", "ARMA", "LASER", "REG", "STAT", "BERS", "FOTO", "CONF"};
inline constexpr std::array<const char*, 7> VISTE_DECOLLO{"frontale", "alta", "carta", "sensore", "basso", "console_s", "console_d"};

}  // namespace prizrak
