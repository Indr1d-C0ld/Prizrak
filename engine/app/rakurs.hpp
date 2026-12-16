#pragma once
// Il contenitore da ricognizione «Rakurs» (nodo 106, 1.2.0, regola rakurs_106; docs/05 §2.2, §2.3, §3, §4.1, §4.2; dossier 40 §2.2–§2.5, §3,
// §9.2 R6–R13; dossier 18 §3.2–3.3, §3.8, §10). FINZIONE dichiarata, con un modello vero per ogni parte: la panoramica dell'AP-402M, l'obliqua
// dell'AFA-42/100, l'IR a righe dello Zima, l'ELINT del Tangazh. Qui i pezzi senza stato del volo, perché si provino da soli:
//  - DatiRakurs: i numeri di data/sensori/rakurs.toml, ognuno con la sua natura;
//  - le formule della pellicola e della striscia: la coppia di linee GRD = D / (f · R), la cadenza dei fotogrammi, la larghezza della striscia;
//  - il fotogramma del contenitore, con l'annotazione a margine (R12) e la fisica del nodo 105 (fkp.hpp);
//  - l'ELINT: la riga sulla pellicola e l'analisi a terra (R11), con l'ellisse che si stringe con le passate.
// Il volo (lo stato, i tasti della pagina RIC, le strisce, i fotogrammi) sta in volo_rakurs.cpp. Niente di questo entra nell'impronta del volo,
// tranne ciò che il contenitore fa davvero all'aereo: la massa (carico.cpp) e le finestrelle aperte nella firma radar.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "fkp.hpp"

namespace prizrak {

enum class SensoreRakurs : std::uint8_t { panoramica, obliqua, ir, elint };
inline constexpr int SENSORI_RAKURS = 4;
const char* nome_sensore(SensoreRakurs s);        // «PANORAMICA»
const char* sigla_sensore(SensoreRakurs s);       // «PAN», per la pagina RIC

struct DatiRakurs {
    double massa_kg = 750.0;
    // le finestrelle
    double apertura_s = 1.0, rcs_inferiore = 2.5;
    // una macchina a pellicola (panoramica e obliqua)
    struct Pellicola {
        double focale_mm = 90.5, diaframma = 3.5, campo_deg = 160.0, utile_deg = 60.0, striscia_quota = 10.0, linee_mm = 25.0;
        int fotogrammi = 800;
        double quota_min = 150.0, quota_max = 2000.0, posa_s = 0.001, compensazione = 0.95, vh_max = 2.0;
        double lux_min = 6300.0, sole_min_deg = 5.0, copertura_quota = 0.75, sovrapposizione = 0.15, intervallo_min_s = 0.25;
        double depressione_deg = 0.0, rateo_max_deg_s = 0.0;   // solo l'obliqua
        int w = 256, h = 56;
    };
    Pellicola panoramica, obliqua;
    struct IrRighe {
        double ifov_mrad = 1.5, utile_deg = 60.0, quota_min = 200.0, quota_max = 1000.0, pellicola_s = 900.0, righe_s = 1000.0, sensibilita = 0.6, immagine_s = 2.0;
        int w = 256, h = 56;
    } ir;
    struct Elint {
        double f_min_ghz = 2.0, f_max_ghz = 18.0, sensibilita_dbm = -70.0, guadagno_dbi = 6.0, perdite_db = 3.0, settore_deg = 27.5, el_deg = 25.0;
        double nastro_h = 7.5, ascolto_s = 1.0, elenco_s = 10.0, analisi_h_per_h = 8.0;
        // l'analisi a terra
        double semiasse_max_km = 30.0, semiasse_min_km = 10.0, base_piena_km = 50.0, minimo_km = 2.0, rapporto_assi = 0.5, lati = 0.5, pausa_s = 60.0;
    } elint;

    DatiRakurs();   // i valori di rakurs.toml, anche senza il file
    static DatiRakurs carica(const std::string& file);   // senza il file, i valori di serie; lancia std::runtime_error se è rovinato
};

// --- le formule ---
// La coppia di linee al suolo, perpendicolare alla vista, d'una macchina a pellicola: D / (f · R), con f in metri e R in linee/mm (dossier 18 §10.1)
double grd_pellicola(double distanza_m, double focale_mm, double linee_mm);
// La coppia di righe d'un IR a righe: 2 · IFOV · D (come grd_perpendicolare del ФКП)
double grd_righe(double distanza_m, double ifov_mrad);
// Ogni quanti secondi scatta una macchina che copre `copertura_m` lungo la rotta, con quella sovrapposizione, a quella velocità al suolo.
// Mai più in fretta del suo ciclo
double intervallo_fotogrammi(double copertura_m, double sovrapposizione, double v_suolo, double intervallo_min_s);
// Quanto copre lungo la rotta un fotogramma dell'obliqua, alla distanza obliqua `d` con quel campo: 2 · d · tan(campo/2)
double copertura_obliqua(double distanza_m, double campo_deg);
// Le due distanze di traverso (dal piede dell'aereo) dove stanno il bordo vicino e quello lontano dell'obliqua, su terreno piano: H / tan(dep ± campo/2)
std::array<double, 2> traverso_obliqua(double quota_m, double depressione_deg, double campo_deg);

// Perché una ripresa vale poco: la quota fuori dal campo, la luce sotto la soglia, il mosso più grande della coppia di linee, la foschia (contrasto
// sotto 0,1), una nube in mezzo, il rateo dell'obliqua oltre il limite, la V/H oltre la compensazione o lo specchio. È la qualità della ripresa, non il
// valore di ciò che si è visto (C8): in volo la pagina RIC e le strisce lo dicono. Per l'IR al posto della foschia il calore che non si stacca dal suolo
// (il crossover)
enum DifettoRakurs : std::uint8_t { D_QUOTA = 1, D_LUCE = 2, D_MOSSO = 4, D_FOSCHIA = 8, D_NUBE = 16, D_RATEO = 32, D_VH = 64, D_TERMICO = 128 };
std::string difetti_testo(std::uint8_t d);        // «QUOTA, LUCE»; vuoto se niente
inline constexpr double CONTRASTO_FOSCHIA = 0.1;  // sotto, la striscia è tratteggiata per foschia (PROPOSTA DI GIOCO)
inline constexpr double CONTRASTO_TERMICO = 0.05; // e per l'IR: 0,4 K fra un mezzo fermo e il suolo, col rivelatore dello Zima (PROPOSTA DI GIOCO)

// Un fotogramma del contenitore: i numeri della fisica, gli oggetti con la lettura accanto alla verità, l'annotazione a margine (R12) e la stampa
struct FotogrammaRakurs {
    SensoreRakurs sensore = SensoreRakurs::panoramica;
    int numero = 0;                    // 1 il primo della sua carica
    double t = 0.0;                    // secondi dalla partenza
    std::uint64_t passo = 0;
    // l'annotazione a margine (R12): ora, numero, posizione, quota; un segno ogni cinque fotogrammi
    double x = 0, y = 0, quota_m = 0.0, quota_suolo_m = 0.0, prua = 0.0;
    int lato = 0;                      // l'obliqua: +1 destra, −1 sinistra
    // la fisica, al centro del fotogramma
    bool cielo = false;
    double cx = 0, cy = 0;             // dove il centro tocca il terreno
    double distanza_m = 0.0, depressione_gradi = 0.0, lux = 0.0, vh = 0.0, rateo_deg_s = 0.0;
    double grd_perp_m = 0.0, grd_suolo_m = 0.0, mosso_m = 0.0, contrasto = 0.0, grd_m = 0.0;
    int grado = 0;
    std::uint8_t difetti = 0;
    std::vector<OggettoFkp> oggetti;
    int oggetti_tutti = 0;
    int w = 0, h = 0;
    std::vector<std::uint8_t> grigi;   // w × h, 0–15; per l'IR il caldo è chiaro
    CameraScatto camera;               // 1.4.0: per il tavolo luminoso
    bool segno_cinque() const { return numero % 5 == 0; }
};

// Un tratto di striscia sulla carta: dove era l'aereo, la prua, i due bordi di traverso (negativo a sinistra) e se la ripresa era buona
struct StrisciaRakurs {
    SensoreRakurs sensore = SensoreRakurs::panoramica;
    double t = 0.0, x = 0.0, y = 0.0, prua = 0.0;
    double da_m = 0.0, a_m = 0.0;      // di traverso: da… a…, metri, positivo a destra
    std::uint8_t difetti = 0;
    bool buona() const { return difetti == 0; }
};

// Una riga della pellicola ELINT: un radar sentito in quel secondo. In volo se ne vede solo il lato (R11)
struct RigaElint {
    int radar = -1;                    // chi è davvero (indice nella difesa, o −1 per un radar che vola): l'analisi a terra, non il pilota
    std::string nome;                  // la verità
    double t = 0.0;
    double x = 0.0, y = 0.0, prua = 0.0;   // l'aereo
    double rx = 0.0, ry = 0.0;         // il radar, la verità
    double f_ghz = 0.0;
    std::string regime;                // la ripetizione: «BASSA», «MEDIA», «ALTA», «CONTINUA»
    int lato = 1;                      // +1 destra, −1 sinistra
    double livello_db = 0.0;           // sopra la soglia
};

// L'analisi a terra d'un radar sentito (R11): le passate, la base, i lati, l'ellisse. Al debriefing, non in volo
struct AnalisiElint {
    int radar = -1;
    std::string nome, regime;
    double f_ghz = 0.0;
    int righe = 0, passate = 0;
    bool due_lati = false;
    double base_km = 0.0;              // la passata più lunga
    double ex = 0.0, ey = 0.0;         // il centro dell'ellisse
    double a_km = 0.0, b_km = 0.0, asse_gradi = 0.0;   // semiassi, e l'asse lungo da nord in senso orario
    double rx = 0.0, ry = 0.0;         // la verità
    double t_primo = 0.0, t_ultimo = 0.0;
    bool dentro() const;               // la verità sta nell'ellisse
};
// Le righe ELINT d'una sortita in analisi: una voce per radar, in ordine di prima riga. Deterministica: lo scarto del centro viene dal seme
std::vector<AnalisiElint> analisi_elint(const std::vector<RigaElint>& righe, const DatiRakurs& d, std::uint64_t seme);
// Il regime di ripetizione dal tipo d'elaborazione del radar (dossier 06 §3.3): i numeri esatti dei radar veri mancano (restano riservati, 06 §0)
std::string regime_ripetizione(int elaborazione, bool su_aereo);   // elaborazione: 0 nessuna, 1 mti, 2 pd, 3 cw (nucleo/radar.hpp)

}  // namespace prizrak
