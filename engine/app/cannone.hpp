#pragma once
// Il cannone GSh-301 del Prizrak (nodo 79, regola cannone_079; docs/08_progetto_puntamento_e_cannone.md §4, dossier 29 §3 e 33 §5). Un modello
// di gioco, al livello del piano 07 §2: la cadenza, i tre modi del sistema di tiro (ОТСЕЧКА, АВТ, УЧЕБ.), il conto dei colpi e del nastro colpo per
// colpo, l'indice di calore della canna con l'acqua, la pausa automatica, l'autoaccensione, l'usura, le mancate accensioni e il nastro inceppato.
// Qui niente disegno e niente stato del volo: VoloProva dice a ogni passo se il grilletto è tenuto e se si può sparare, e riceve il colpo che
// parte (al più uno per passo: a 1500 colpi al minuto sono 0,04 s, e il passo è 1/60 s). Le estrazioni vengono da un generatore a contatore col
// seme della sortita, un canale per ogni cosa: mai dall'orologio. Dati in data/armi/gsh301.toml: ogni numero ha lì la sua fonte o la scritta STIMA.

#include <algorithm>
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

enum class ModoCannone : std::uint8_t { otsechka, avt, ucheb };   // nell'ordine del selettore (VoloProva::modo_cannone)
enum class TipoColpo : std::uint8_t { ofz, ofzt, br, bt };
const char* nome_colpo(TipoColpo t);   // OFZ, OFZT, BR, BT
const char* file_colpo(TipoColpo t);   // ofz30gsh …: il file di data/armi

struct DatiCannone {
    std::string nome = "GSh-301";
    double cadenza_colpi_min = 1500.0, primo_colpo_s = 0.05;
    int raffica_otsechka = 15, raffica_ucheb = 7;
    double frazione_avt = 0.75, fra_raffiche_s = 3.0;
    // il calore (08 §4.2)
    double calore_colpo = 1.0, raffredda_acqua = 4.0, raffredda_secco = 1.0, soglia_acqua = 15.0;
    double acqua_l = 0.7, acqua_per_indice_l = 0.006;
    double soglia_pausa = 40.0, pausa_min_s = 2.0, pausa_max_s = 4.0;
    double soglia_caldo = 30.0;   // la voce «CANNONE CALDO»
    double soglia_autoaccensione = 60.0, autoaccensione_per_indice = 0.01, autoaccensione_p_max = 0.5, autoaccensione_min_s = 5.0, autoaccensione_max_s = 40.0;
    double soglia_usura = 35.0;
    int colpi_canna_deformata = 75;
    // la dispersione: l'80% dei colpi dentro un cerchio di questo diametro, canna nuova; la canna deformata la raddoppia
    double dispersione_80_mrad = 5.0, dispersione_usata = 2.0;
    // i guasti (08 §4.6)
    double p_mancata = 0.002, mancata_s = 0.1, p_inceppato = 0.002, p_vibrazioni = 0.01;
    int mancate_max = 3, raffica_vibrazioni = 25;
    // dove sta e come spinge (33 §5.4, 21 §10.3): la volata negli assi del corpo dal baricentro (x avanti, y destra, z giù)
    std::array<double, 3> volata_m{4.78, -1.1, -0.5};
    double carica_kg = 0.117, beta_gas = 1.5;
    // le distanze della mira (33 §5.5, 08 §4.4)
    double croce_max_m = 1200.0, tiro_terra_min_m = 1200.0, tiro_terra_max_m = 1800.0, otv_m = 400.0, base_m = 20.0, senza_distanza_m = 600.0;
    // lo sportello (08 §4.5)
    double sportello_cda_m2 = 0.03, sportello_lento_s = 1.5, p_usura_sportello = 0.005, ghiaccio_mm = 2.0, p_ghiaccio = 0.5;
    // che cosa si vede e si sente (08 §6.1)
    double vampata_m2 = 2000.0, vampata_s = 1.0, rumore_m = 4000.0, tracciante_m2 = 100.0;
    // i proietti sugli aerei (STIMA): la probabilità che un colpo a segno abbatta
    double p_ofz_caccia = 0.35, p_ofz_grandi = 0.12, fattore_perforante = 0.5, raggio_aereo = 0.2, aria_min_m = 200.0;
    double p_fuoco_ofz = 0.02, p_gas_motore = 0.05, bt_mm_a_700 = 20.0, p_bt_mezzo = 0.3;
    static DatiCannone carica(const std::string& percorso);   // lancia std::runtime_error
    double intervallo_s() const { return 60.0 / cadenza_colpi_min; }
    double sigma_rad(double fattore) const;   // lo scarto tipo per asse, dalla dispersione all'80%
};

// La sequenza di un nastro (08 §4.3): misto, alto_esplosivo, perforante, traccianti. Un nome che non c'è: misto
std::vector<TipoColpo> sequenza_nastro(const std::string& nastro);

class Cannone {
public:
    enum Canale : std::uint64_t { c_dispersione_a = 1, c_dispersione_b, c_mancata, c_inceppato, c_pausa, c_autoaccensione, c_autoaccensione_t, c_vibrazioni, c_vibrazioni_quale, c_sportello, c_sportello_quale, c_ghiaccio, c_autoaccensione_motore, c_colpo_aereo };
    // Che cosa è successo in questo passo
    struct Esito {
        bool sparato = false;
        TipoColpo tipo = TipoColpo::ofz;
        int numero = 0;                   // del colpo nella sortita, da 1
        double dev_a = 0.0, dev_b = 0.0;  // lo scarto dalla linea della canna, radianti: a destra e in su
        bool mancata = false, inceppato = false, fermo_per_mancate = false;
        bool inizio_raffica = false, fine_raffica = false;
        int colpi_raffica = 0;            // alla fine di una raffica: quanti
        bool pausa_iniziata = false, acqua_finita = false, caldo = false, un_quarto = false;
        bool autoaccensione = false;      // il colpo in camera è esploso adesso
        bool vibrazioni = false;          // una raffica lunga ha scosso l'avionica
    };

    void imposta(const DatiCannone& d, std::uint64_t seme, int colpi, const std::string& nastro);
    // Un passo. `grilletto`: tenuto; `puo`: armamento, ВПУ pronto, sportello aperto, in volo; `logica`: il sistema di tiro (calcolatore) funziona,
    // e allora ci sono i 3 s fra le raffiche, i 3/4 dell'automatico e la pausa a canna calda
    Esito passo(double dt, bool grilletto, bool puo, ModoCannone modo, bool logica);

    int colpi() const { return colpi_; }
    int dotazione() const { return dotazione_; }
    int sparati() const { return sparati_; }
    int raffiche() const { return raffiche_; }
    TipoColpo prossimo() const;                 // il colpo in camera
    const std::vector<TipoColpo>& sequenza() const { return sequenza_; }
    double indice() const { return indice_; }   // il calore della canna
    double indice_massimo() const { return indice_max_; }
    double acqua_l() const { return acqua_; }
    int usura() const { return usura_; }        // i colpi tirati a canna calda
    bool canna_deformata() const { return usura_ >= d_.colpi_canna_deformata; }
    double fattore_dispersione() const;         // 1 nuova, fino a dispersione_usata deformata
    bool in_raffica() const { return in_raffica_; }
    bool in_pausa() const { return pausa_s_ > 0.0; }
    double pausa_s() const { return pausa_s_; }
    double blocco_s() const { return blocco_s_; }   // quanto manca ai 3 s dall'ultima raffica
    bool inceppato() const { return inceppato_; }
    bool fermo() const { return inceppato_ || mancate_ >= d_.mancate_max || esploso_; }
    int mancate() const { return mancate_; }
    bool autoaccensione_in_arrivo() const { return autoaccensione_tra_ >= 0.0; }
    bool esploso() const { return esploso_; }
    const DatiCannone& dati() const { return d_; }
    // Un'estrazione in [0, 1) dal seme della sortita: il canale e il suo contatore. Per chi sta attorno al cannone (sportello, ghiaccio, urti)
    double estrai(Canale c);
    std::uint64_t impronta() const;   // lo stato in un numero, per le prove di determinismo
    // per le prove
    void prova_indice(double c) { indice_ = c, indice_max_ = std::max(indice_max_, c); }
    void prova_acqua(double l) { acqua_ = l; }
    void prova_probabilita(double mancata, double inceppato) { d_.p_mancata = mancata, d_.p_inceppato = inceppato; }

private:
    void fine_raffica(Esito& e, bool logica);
    DatiCannone d_;
    std::uint64_t seme_ = 1986;
    std::array<std::uint64_t, 16> contatori_{};
    std::vector<TipoColpo> sequenza_{TipoColpo::ofz, TipoColpo::ofz, TipoColpo::br};
    int dotazione_ = 0, colpi_ = 0, sparati_ = 0, raffiche_ = 0, mancate_ = 0, usura_ = 0;
    double indice_ = 0.0, indice_max_ = 0.0, acqua_ = 0.7;
    bool in_raffica_ = false, grilletto_prima_ = false, serve_rilascio_ = false, inceppato_ = false, esploso_ = false;
    bool detto_acqua_ = false, detto_caldo_ = false, detto_quarto_ = false;
    int colpi_raffica_ = 0, colpi_pressione_ = 0;
    double prossimo_s_ = 0.0, blocco_s_ = 0.0, pausa_s_ = 0.0, autoaccensione_tra_ = -1.0, picco_raffica_ = 0.0;
};

}  // namespace prizrak
