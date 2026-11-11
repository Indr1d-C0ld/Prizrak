#pragma once
// Chi si alza per una traccia che nessuno sa dire chi sia (nodo 53; dossier 23 §3.8–§3.10, §3.13, §3.15, §4.5, §4.6). Dalle due parti la stessa catena, con regole diverse: una traccia sconosciuta sul
// quadro, un ordine, un decollo, la guida da terra sulla traccia e non sul vero, il radar di bordo, gli occhi. La NATO identifica e scorta, e in pace non spara mai (weapons hold). Il Patto, a casa sua,
// avvisa con i razzi, poi una raffica, poi spara, e non insegue oltre confine: lo decide un sovietico, con i suoi tempi. Nessuna balistica qui dentro: chi spara vede un esito.
// Deterministico: le estrazioni vengono dal seme e dal numero della pratica.

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include "nucleo/radar.hpp"
#include "quadro_radar.hpp"
#include "radio.hpp"
#include "traffico_aereo.hpp"

namespace prizrak {

class Terreno;

struct SitoAllarme {
    std::string id, nominativo, radar;
    std::string radar_prima;   // quello che aveva fino alla 0.72.5: per i nastri di prima
    int base = -1, tipo = -1;
    bool patto = false, lento = false;
    double pronto_s = 300.0, pronto_notte_s = 300.0, separazione_s = 15.0, autonomia_s = 5400.0;
};

// Quel che il centro sa: una traccia sul suo quadro, non il vero. id_vero serve solo a sapere che cosa c'è da vedere quando ci si arriva
struct Sospetto {
    int numero = 0, id_vero = 0;
    double x = 0, y = 0, z = 0, vx = 0, vy = 0, t_prima = 0;
    bool ha_quota = false;
};

// Un SAM d'armata: un radar di tiro, delle rampe, una regola. Dossier 13 §4.2, §8.5
struct SitoSam {
    std::string id, nome, radar;
    std::vector<std::string> modelli;
    double x = 0, y = 0, z = 0, portata_m = 25000.0, minima_m = 4000.0, quota_min_m = 20.0, quota_max_m = 8000.0, missile_ms = 600.0, p_colpo = 0.4;
    int missili = 6;
};

struct FattoCaccia {
    enum class Tipo : std::uint8_t { ordine, decollo, radar, in_vista, identificato, razzi, raffica, fuoco, colpito, confine, niente, rientro, avvicinamento, sam_radar, sam_lancio, sam_colpito, sam_mancato, scorta, rwr, missile_visto, danneggiato, abbattuto, scorte } tipo = Tipo::ordine;
    double t = 0;
    std::string chi, testo;
    int id_vero = 0;
};

// 0.82: un missile del Prizrak in volo contro un aereo, come lo può vedere chi gli sta davanti: la fiamma finché il motore brucia, il fumo della scia
struct MissileVisto {
    int bersaglio = 0;
    double x = 0, y = 0, z = 0;
    bool fiamma = false, semiattivo = false;
};

struct FraseCaccia {
    std::string canale;
    bool da_terra = false;
    double x = 0, y = 0, z = 0;
    std::string testo;
    EventoRadio evento = EventoRadio::gci;
};

class ReazioneAerea {
public:
    enum class Fase : std::uint8_t { in_attesa, decollo, vettore, scorta, rientro };
    struct Caccia {
        std::string nominativo;
        int sito = -1, tipo = -1, id = 0, pratica = -1;
        bool capo = true, patto = false;
        Fase fase = Fase::in_attesa;
        double x = 0, y = 0, z = 0, prua = 0, rollio = 0, beccheggio = 0, v = 0, vz = 0;
        double t_via = 0, t_fine = 0;
        double t_vista = -1.0, t_vicino = -1.0, t_perso = -1.0;
        bool contatto_radar = false, identificato = false;
        std::unique_ptr<Radar> radar;
        // 0.82 (regola nato_082): l'avvisatore radar, la manovra evasiva, il danno
        double t_rwr = -1.0, t_evade_fino = -1.0, evade_prua = 0.0;
        bool rwr_detto = false, missile_detto = false, danneggiato = false;
    };

    static ReazioneAerea carica(const std::string& file, const std::string& cartella_radar, const Terreno& terreno, const CalendarioAereo& calendario, std::uint64_t seme, bool radar_veri = true);   // radar_veri falso: i radar di prima della 0.72.6, per i nastri di allora

    // Una volta al secondo: che cosa c'è sui quadri delle due parti
    void sospetti(double t, const std::vector<Sospetto>& ovest, const std::vector<Sospetto>& est, bool notte);
    // A ogni passo: si muovono, guardano. tutti: quel che c'è nel cielo; il Prizrak è il primo, con id 1
    void passo(double t, double dt, const std::vector<BersaglioRadar>& tutti, const FirmaRadar& firma, double visibilita_m, bool notte, bool bersaglio_acceso);
    void guerra(bool si) { guerra_ = si; }         // in guerra i SAM non aspettano: §8.5, 4c
    const std::vector<SitoSam>& sam() const { return sam_; }
    int avvicinamenti() const { return avvicinamenti_; }   // tracce di pochi km oltre il confine: si contano e basta. Dossier 23 §3.7
    void corridoio(bool si) { corridoio_ = si; }   // una missione col corridoio concordato: la difesa dell'est lascia passare, e resta scritto

    const std::vector<std::unique_ptr<Caccia>>& caccia() const { return caccia_; }
    const std::vector<SitoAllarme>& siti() const { return siti_; }
    std::vector<FattoCaccia>& fatti() { return fatti_; }     // da consumare
    std::vector<FraseCaccia>& frasi() { return frasi_; }     // da consumare
    double caccia_patto_vicino(double x, double y, double z) const;   // la distanza dal più vicino del Patto che lo sta guardando; altrimenti molto
    void richiama_prizrak(double t);                                   // è dei nostri: chi è in aria torna a casa, e la pratica si chiude
    bool per_il_prizrak(int pratica) const { return pratiche_[static_cast<std::size_t>(pratica)].id_vero == 1; }
    bool del_patto(const std::string& chi) const;   // quel nominativo è dalla parte del Patto
    void tensione(double t) { tensione_ = t; }      // dopo i fatti: più coppie pronte, decisioni più in fretta. Dossier 23 §8.1, STIMA
    int colpi() { const int n = colpi_; colpi_ = 0; return n; }   // quanti sono andati a segno da l'ultima volta: da consumare
    int pratiche() const { return static_cast<int>(pratiche_.size()); }
    std::vector<const Radar*> radar_accesi() const;
    std::uint64_t impronta() const;
    // --- 0.82 (regola nato_082; dossier 30 §8.2, docs/09 D43 e D49) ---
    // I caccia NATO hanno un avvisatore radar: chi è agganciato o illuminato dal radar del Prizrak lo sa, lo riferisce e manovra per difendersi; chi
    // vede arrivare un missile (la fiamma, il fumo, l'avviso del gregario) rompe la formazione. Le armi e il permesso di usarle stanno in app/nato.*
    void nato_082(bool si, double rwr_reazione_s = 2.0, double evasione_g = 6.0, double evasione_s = 12.0, double visto_m = 6000.0, double visto_notte_m = 12000.0) {
        nato_082_ = si, rwr_reazione_s_ = rwr_reazione_s, evasione_g_ = evasione_g, evasione_s_ = evasione_s, visto_m_ = visto_m, visto_notte_m_ = visto_notte_m;
    }
    void agganciati(std::vector<int> id) { agganciati_ = std::move(id); }          // dal radar del Prizrak, in questo passo
    void missili_visti(std::vector<MissileVisto> m) { missili_ = std::move(m); }   // i missili del Prizrak in volo, in questo passo
    void fuoco_nato(bool si) { fuoco_nato_ = si; }                                 // lo schema permette ai caccia NATO di sparare: il capo si mette in coda
    // D49: un caccia della reazione colpito cade, o rientra danneggiato. Falso se quell'id non è un caccia in aria
    bool colpito(int id, bool abbattuto, double t);
    void rientra(int id, double t, const std::string& perche);                    // scorte finite, o un ordine
    const Caccia* trova(int id) const;
    // 0.82.1 (regola correzioni_0821, D52): quando il quadro perde una traccia e la ritrova con un altro numero lì vicino, la pratica passa al numero
    // nuovo e la coppia in aria resta sua; una velocità di traccia impossibile (una traccia appena nata fra due radar) non si insegue
    void correzioni_0821(bool si) { correzioni_0821_ = si; }
    // --- 0.84 (regola patto_084; dossier 32 §4, §6; app/patto.*) ---
    // Le armi del Patto hanno la traiettoria vera: i SAM d'armata astratti di qui (un tempo e un esito) tacciono, li fa app/patto; e il caccia
    // che ha esaurito i segnali (razzi, raffica) non estrae più un esito: riceve l'ordine, e le sue armi vere le spara app/patto. La sequenza
    // resta quella del nodo 53: avvicinamento, identificazione a vista, permesso, razzi, raffica, e solo dopo il fuoco
    void patto_084(bool si) { patto_084_ = si; }
    std::vector<int> ordinati_patto() const;   // i caccia del Patto la cui pratica sul Prizrak è arrivata all'ordine di fuoco, e sono lì

private:
    struct Pratica {
        int numero = 0, id_vero = 0, sito = -1;
        bool patto = false, aperta = true, fatta = false, in_aria = false;
        double t_ordine = 0, t_visto = 0, t_gci = 0, t_avviso = -1.0, t_permesso = -1.0;
        double x = 0, y = 0, z = 0, vx = 0, vy = 0;
        bool ha_quota = false;
        int avvisi = 0;
        bool fuoco_ordinato = false;   // 0.84
    };
    void guarda(bool patto, double t, const std::vector<Sospetto>& lista, bool notte);
    void scegli_sito(Pratica& p, double t, bool notte);
    void gci(Pratica& p, double t);
    void muovi(Caccia& c, double hdg_voluto, double z_voluta, double v_voluta, double bank_max, double dt);
    double caso(std::uint64_t a, std::uint64_t b) const;

    const Terreno* terreno_ = nullptr;
    const CalendarioAereo* calendario_ = nullptr;
    std::string cartella_radar_;
    std::uint64_t seme_ = 0;
    std::vector<SitoAllarme> siti_;
    std::vector<Pratica> pratiche_;
    std::vector<std::unique_ptr<Caccia>> caccia_;
    struct RadarSam {
        std::unique_ptr<Radar> radar;
        int bersaglio = 0, lanciati = 0, sito = -1;
        double t_acceso = -1.0, t_agganciato = -1.0, t_lancio = -1.0, t_arrivo = -1.0, t_prossimo = 0.0;
    };
    std::vector<RadarSam> radar_sam_;
    void passo_sam(double t, double dt, const std::vector<BersaglioRadar>& tutti, const FirmaRadar& firma);
    std::vector<SitoSam> sam_;
    bool guerra_ = false;
    int avvicinamenti_ = 0;
    std::vector<int> avvicinati_;
    std::vector<FattoCaccia> fatti_;
    std::vector<FraseCaccia> frasi_;
    int colpi_ = 0, prossimo_id_ = 700;
    bool corridoio_ = false;
    double tensione_ = 0.0;
    bool nato_082_ = false, fuoco_nato_ = false, correzioni_0821_ = false, patto_084_ = false;
    double rwr_reazione_s_ = 2.0, evasione_g_ = 6.0, evasione_s_ = 12.0, visto_m_ = 6000.0, visto_notte_m_ = 12000.0;
    std::vector<int> agganciati_;
    std::vector<MissileVisto> missili_;
    bool evade(Caccia& c, const Pratica& p, double t, double dt, const std::vector<BersaglioRadar>& tutti, bool notte, double v_lavoro);
};

}  // namespace prizrak
