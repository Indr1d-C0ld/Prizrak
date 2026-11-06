#pragma once
// Il traffico aereo del teatro (nodo 48; dossier 23 §1–§2, progetto docs/06_progetto_mondo_vivo.md §3.1 e §3.2): ogni aereo vola perché ha un orario.
// Il calendario di un giorno nasce da seme e data, tutto insieme: code fisse, rotazioni coerenti, scali, ritardi che si propagano. Un volo sul piano non ha stato:
// dove sta si calcola dall'ora, così chi è lontano non costa niente, e quando ci arrivi è dov'è. Per ora non entra nella simulazione: radar e collisioni vengono col nodo 49.

#include <array>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace prizrak {

class Terreno;

enum class GenereVolo : std::uint8_t { linea, charter, cargo, posta, trasferimento, generale };

struct TipoAereo {
    std::string id, modello;
    double tas_ms = 0, livello_min_m = 0, livello_max_m = 0, salita_ms = 0, discesa_ms = 0, vat_ms = 0, scalo_s = 0, sigma_m2 = 10.0;
    bool modo_c = true;   // il transponder dà la quota; i piccoli spesso no
    bool risponde_est = false;   // anche agli interrogatori sovietici: i tipi dell'est
};

struct AeroportoRete {
    std::string id, nome;
    double x = 0, y = 0, z = 0, pista_deg = 0;
    bool lontano = false;   // fuori dal teatro
    bool fissato = false;   // non un aeroporto: l'ingresso di chi viene da lontano, già in quota
    bool noto_est = false;  // chi ci va vola sopra la RDT, e il piano passa di là
};

struct RadarCivile {
    std::string nome, file, centro;
    double x = 0, y = 0, z = 0;   // z: il suolo
};

struct CentroRete {
    std::string nome;
    bool militare = false, est = false;
};

struct PosaVolo {
    double x = 0, y = 0, z = 0, prua = 0, beccheggio = 0, rollio = 0, velocita = 0, vz = 0;
    bool a_terra = false, faro = false;   // il faro d'atterraggio: sotto i 10 000 piedi
};

struct VoloCalendario {
    std::string nominativo;     // «CLIPPER 630»
    int coda = 0, tipo = 0, da = 0, a = 0;
    int codice_ssr = -1;        // quello che risponde al radar secondario, il numero in ottale come si legge
    bool transponder_guasto = false, noto_est = false;
    GenereVolo genere = GenereVolo::linea;
    double t_partenza = 0, t_arrivo = 0;   // secondi dall'inizio del giorno chiesto: negativi ieri, oltre 86400 domani
    double ritardo_s = 0;
    bool decolla = true, atterra = true;   // no se viene o va oltre il bordo, già in quota
    bool oggi = true;   // del giorno chiesto, e non la coda di ieri o l'inizio di domani
    struct Punto {
        double t, x, y, z;
    };
    std::vector<Punto> punti;   // in ordine di tempo: si interpola fra loro
    bool attivo(double t) const { return t >= t_partenza && t < t_arrivo; }
    PosaVolo posa(double t) const;
    PosaVolo posa_liscia(double t) const;   // per il disegno: gli angoli delle aerovie diventano virate
    // Un controllore lo sposta: vira di quei gradi per quel tempo, poi torna sul piano e arriva più tardi. Falso se è troppo tardi per farlo
    bool devia(double t, double gradi, double durata_s);
    bool passa_entro(double x, double y, double raggio, double t0, double t1) const;   // sul tratto volato fra quei due istanti
};

class CalendarioAereo {
public:
    static CalendarioAereo carica(const std::string& file, const Terreno& terreno);   // lancia std::runtime_error
    // Il giorno: dell'anno, come per il Sole: 1 è il 1° gennaio 1986, un mercoledì. Scala: la regola del traffico.
    // Ci sono anche la coda di ieri e l'inizio di domani: gli aerei restano gli stessi a cavallo della mezzanotte
    void genera(int giorno_anno, std::uint64_t seme, double scala = 1.0);

    const std::vector<VoloCalendario>& voli() const { return voli_; }
    const std::vector<TipoAereo>& tipi() const { return tipi_; }
    const std::vector<AeroportoRete>& aeroporti() const { return aeroporti_; }
    int giorno() const { return giorno_; }
    std::uint64_t seme() const { return seme_; }
    double scala() const { return scala_; }
    int code() const { return code_; }
    const std::vector<RadarCivile>& radar_civili() const { return radar_civili_; }
    const std::vector<CentroRete>& centri() const { return centri_; }
    bool a_est(double x, double y) const;   // dall'altra parte del confine interno
    bool devia(const std::string& nominativo, double t, double gradi, double durata_s);
    std::uint64_t impronta() const;   // del calendario: per le prove
    int indice_aeroporto(const std::string& id) const;

private:
    struct Servizio {
        int da = 0, a = 0;
        std::vector<std::array<double, 2>> via;   // x, y
        GenereVolo genere = GenereVolo::linea;
        std::string compagnia, sigla, gruppo;
        int numero = 0, quanti = 0, giorni = 0;   // giorni: 0 tutti, 1 feriali, 2 tutti meno il sabato
        std::vector<int> tipi;
        std::vector<double> partenze;   // secondi dall'inizio del giorno
        double quota_max_m = 1e9;
        bool ritorno = false;
    };
    struct Coda {
        int id, tipo;
        std::string compagnia;
        int dove;
        double pronto;   // da quando può ripartire, in secondi dall'inizio del suo giorno: lo scalo accorciato al massimo
    };
    void genera_giorno(int giorno_anno, int quale, std::vector<Coda>& flotta);
    void prepara_volo(VoloCalendario& v, const Servizio& s, bool al_contrario, std::uint64_t h) const;
    std::vector<RadarCivile> radar_civili_;
    std::vector<CentroRete> centri_;
    std::vector<std::array<double, 2>> poligono_est_;
    double transponder_guasto_ = 0.005;
    std::vector<TipoAereo> tipi_;
    std::vector<AeroportoRete> aeroporti_;
    std::vector<Servizio> servizi_;
    std::vector<VoloCalendario> voli_;
    std::array<double, 24> profilo_{};
    double ritardo_p_ = 0.08, ritardo_max_s_ = 2700.0, assorbe_ = 0.4, sabato_ = 0.8, domenica_ = 0.7;
    int giorno_ = -1, code_ = 0;
    std::uint64_t seme_ = 0;
    double scala_ = 1.0;
};

}  // namespace prizrak
