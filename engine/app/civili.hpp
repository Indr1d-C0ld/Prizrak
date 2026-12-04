#pragma once
// I segni del civile e i voli anonimi (nodo 94, regola civili_094; docs/10_progetto_missioni_traffico_conflitto.md §4.1 T3–T6, §4.2, §4.5;
// dossier 36 §3.3–§3.4 e §8.1–§8.2, dossier 23 §6.1 e §6.13, dossier 22). Cinque pezzi, ciascuno senza stato del volo, perché si provino da soli:
//  - NomiVoli: come si MOSTRANO le compagnie del traffico civile (data/traffico_aereo/nomi_inventati.toml). La chiave interna resta il nominativo
//    di rete.toml: ordinamenti, flotte e confronti del calendario non cambiano. Solo testo;
//  - DatiSegniCivili: i numeri di data/traffico_aereo/segni_civili.toml, ognuno con la sua natura;
//  - lampi_radar_meteo: che cosa l'SPO-15 sente, adesso, dei radar meteo degli aerei di linea (E10). Una funzione pura della posizione dei voli,
//    del seme e dell'ora: la chiama il disegno del pannello e il suono, mai il passo, e non tocca lo stato;
//  - CoincidenzaRapporti: il rapporto dell'equipaggio è una riga di routine, e diventa prova di grado 5 solo se cade vicino (nel tempo e nello
//    spazio) a una traccia ignota del Prizrak o a un allarme per lui (T4). Fuori dall'impronta, come tutte le prove;
//  - traffico_previsto: quanti voli civili dice l'orario per ora e per aerovia vicino alla rotta (T5), per il briefing. Nel disegno.

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "traffico_aereo.hpp"

namespace prizrak {

struct DatiBeryoza;

class NomiVoli {
public:
    struct Voce {
        std::string vero, nome, compagnia, paese, sigla_vera, sigla;
    };
    // Senza file: nessun nome nuovo, e mostra() restituisce il testo com'è. Lancia std::runtime_error se il file c'è ed è sbagliato
    static NomiVoli carica(const std::string& file);
    // Ogni nominativo vero del file, come parola intera (le lettere accanto non devono essere lettere), diventa quello inventato
    std::string mostra(const std::string& testo) const;
    const std::vector<Voce>& voci() const { return voci_; }
    bool vuoto() const { return voci_.empty(); }

private:
    std::vector<Voce> voci_;   // i nomi più lunghi prima: «AIR FRANCE» non lo prende un eventuale «AIR»
};

struct DatiSegniCivili {
    // il radar meteo sull'SPO-15
    struct TipoRadarMeteo {
        std::vector<std::string> tipi;
        double kw = 10.0, settore_deg = 90.0;
        std::array<double, 2> periodo_s{4.0, 8.0};
    };
    double f_ghz = 9.36, guadagno_db = 34.0, lobi_db = -25.0, fascio_el_deg = 4.0, settore_deg = 90.0, lampo_s = 0.15;
    std::array<double, 2> inclinazione_deg{-4.0, 0.0}, periodo_s{4.0, 8.0};
    double acceso_sereno = 0.3, acceso_nubi = 0.6, acceso_temporali = 1.0, quota_min_m = 300.0;
    std::vector<TipoRadarMeteo> tipi_radar_meteo;
    // la coincidenza del rapporto
    double finestra_s = 900.0, distanza_m = 40000.0;
    // i segni per il Patto
    double patto_quota_m = 1500.0;
    bool un_piano_un_eco = true;
    // il traffico previsto
    double previsto_vicino_m = 25000.0;
    int previsto_aerovie = 4;
    // Senza file: i valori qui sopra. Lancia std::runtime_error se il file c'è ed è sbagliato
    static DatiSegniCivili carica(const std::string& file);
    const TipoRadarMeteo* radar_meteo(const std::string& tipo) const;   // nullptr: quel tipo non ce l'ha
};

// Un lampo sull'SPO-15: da quale volo del calendario, in che direzione rispetto alla prua del Prizrak (gradi, positivo a destra), quanti dB
// sopra la soglia, se dal fascio o dai lobi laterali
struct LampoMeteo {
    int volo = -1;
    double rilevamento = 0.0, livello_db = 0.0, distanza_m = 0.0;
    bool lobo = false;
};

// Il tempo, per il radar meteo: 0 sereno, 1 nubi o pioggia, 2 temporali
int tempo_per_radar_meteo(double copertura, double pioggia_mm_h, bool celle);

// Il ricevitore: chi lo porta, dove, verso dove guarda; se il suo radar emette (la metà davanti è cieca, dossier 02 §4.1)
struct Ricevitore {
    double x = 0, y = 0, z = 0, prua_deg = 0;
    bool radar_emette = false;
};

// Chi ha il radar meteo acceso oggi, la sua passata e la sua inclinazione: dal seme e dalla coda dell'aereo, non dall'ordine dei voli
struct RadarMeteoVolo {
    bool acceso = false;
    double periodo_s = 6.0, fase_s = 0.0, inclinazione_deg = -2.0;
};
RadarMeteoVolo radar_meteo_del_volo(const DatiSegniCivili& d, const DatiSegniCivili::TipoRadarMeteo& t, std::uint64_t seme, int coda, int giorno, int tempo);

// I lampi di adesso. `posa`: la posa del volo i all'istante t_s (quella che il mondo usa); `vede`: la linea di vista fra due punti (il terreno)
std::vector<LampoMeteo> lampi_radar_meteo(const DatiSegniCivili& d, const DatiBeryoza& spo, const CalendarioAereo& cal, const std::function<PosaVolo(int)>& posa, double t_s,
                                          const Ricevitore& r, std::uint64_t seme, int tempo, const std::function<bool(double, double, double, double, double, double)>& vede = {});

// Il rapporto dell'equipaggio e la regola della coincidenza (T4)
class CoincidenzaRapporti {
public:
    struct Rapporto {
        double t = 0, x = 0, y = 0;
        std::string chi, testo;   // il centro che l'ha ricevuto, la riga
        bool coincide = false;
        std::string con;          // con che cosa coincide
    };
    void imposta(double finestra_s, double distanza_m) { finestra_s_ = finestra_s, distanza_m_ = distanza_m; }
    // un segno del Prizrak: una traccia ignota su un quadro, un allarme per lui. Uno ogni dieci secondi per chi basta
    void segno(double t, double x, double y, const std::string& che_cosa);
    void rapporto(double t, double x, double y, const std::string& chi, const std::string& testo);
    // quelli diventati prove adesso (una volta sola ciascuno)
    std::vector<Rapporto> nuovi_coincidenti();
    const std::vector<Rapporto>& rapporti() const { return rapporti_; }
    int isolati() const;

private:
    struct Segno {
        double t, x, y;
        std::string che_cosa;
    };
    double finestra_s_ = 900.0, distanza_m_ = 40000.0;
    std::vector<Segno> segni_;
    std::vector<Rapporto> rapporti_;
    std::vector<bool> detti_;
};

// Il traffico che l'orario promette (T5): per ogni ora della sortita quanti voli civili sono in aria nel teatro, e le aerovie vicine alla rotta
// coi loro voli per ora. Le ore sono quelle scritte nell'orario: i ritardi non si sanno
struct TrafficoPrevisto {
    struct Aerovia {
        std::string nome;   // «FUL–MAS»
        std::vector<int> per_ora;
        int voli = 0;
    };
    int ora0 = 0;                 // la prima ora (0–23)
    std::vector<int> in_aria;     // per ora, da ora0
    std::vector<Aerovia> aerovie;
};
TrafficoPrevisto traffico_previsto(const CalendarioAereo& cal, const std::vector<std::array<double, 2>>& rotta, double t0_s, double t1_s, double vicino_m, int quante);
// Le righe per il briefing, a matita: le divide il disegno, sulla larghezza del foglio
// 0.95 (D80): `alle` scrive l'ora come «ALLE 11: 58 VOLI» (e per le aerovie «ALLE 11: 2»), che si legge; falso, come alla 0.94 («11H 58»)
std::vector<std::string> righe_traffico_previsto(const TrafficoPrevisto& p, bool alle = false);

}  // namespace prizrak
