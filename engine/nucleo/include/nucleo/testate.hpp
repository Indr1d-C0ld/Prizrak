#pragma once
// Gli effetti delle testate (nodo 74): le leggi pubbliche del dossier 16 e del 31, al dettaglio di un gioco (docs/07 §2). Scoppio di
// Kingery-Bulmash (armi.hpp) con la correzione di Fisher e di Sachs; schegge con la velocità di Gurney, le masse di Mott prese per quantili
// (nessun numero casuale), il rallentamento in aria e la perforazione delle equazioni THOR, con lo spessore equivalente in acciaio per gli
// altri materiali; la nube del combustibile-aria; l'incendiaria; il fuoco nei campi di Rothermel; il tempo di cottura di una testata nel
// fuoco. Funzioni pure, senza stato: il caso, dove serve, lo porta il chiamante come un numero da 0 a 1 tratto dal seme.
// Le cariche cave non ci sono (registro di docs/07 §7, 8/11/2026).

#include <cstdint>
#include <string>
#include <vector>

namespace prizrak {

struct DatiArma;

enum class TipoTestata : std::uint8_t { nessuna, scoppio, frammentazione, penetrante, perforante, barre, incendiaria, combustibile_aria };
TipoTestata tipo_testata(const std::string& nome);   // i nomi di data/armi/FORMATO.md; illuminante, fotografica, inerte e carica_cava: nessuna

// Correzione di Fisher per l'energia spesa a rompere il corpo (dossier 16 §2.2): W_eff = C·(0,6 + 0,4/(1 + 2M/C)), qui il fattore
double fattore_fisher(double esplosivo_kg, double involucro_kg);
// Velocità iniziale delle schegge di Gurney per un cilindro (dossier 16 §2.7), m/s: √(2E) in km/s, rapporto M/C
double gurney_cilindro(double radice_2e_km_s, double m_su_c);
// Parametro di Mott M_A in kg^½ (dossier 16 §2.7): B, spessore della parete e diametro interno in m
double mott_ma(double b, double parete_m, double diametro_m);

// Una classe di schegge: la massa che la rappresenta e quante ne conta
struct ClasseSchegge {
    double massa_kg = 0.0, numero = 0.0;
};
// Le masse di Mott per quantili (dossier 31 §2.1 a): la scheggia di posto i ha √m_i = M_A·ln(N0/i). Le classi dividono i posti da 1 a N0
// in `k` tratti di uguale ampiezza logaritmica; ognuna pesa il numero di posti che copre e prende la massa a metà, in media geometrica
std::vector<ClasseSchegge> quantili_mott(double n0, double ma, int k);

// Rallentamento in aria (dossier 16 §2.7): v(x) = v0·exp(−x/L), L = 2m/(Cd·ρ·A), A = k·m^(2/3), Cd = 1
inline constexpr double K_FORMA_SCHEGGE = 0.0047;   // m²/kg^(2/3): fra 0,0045 e 0,005 del 16, schegge naturali (31 §2.1 b) [B]
double velocita_scheggia(double v0, double massa_kg, double x_m, double rho);

// THOR (Project THOR, rapporto 47, 1961; dossier 31 §2.2) per schegge compatte d'acciaio
enum class Metallo : std::uint8_t { acciaio_dolce, acciaio_duro, alluminio, titanio, magnesio, cementato };
// Il limite balistico V50 in m/s: spessore in mm, massa in g, obliquità in gradi (oltre 70° rimbalza: V50 infinito)
double thor_v50(Metallo m, double spessore_mm, double massa_g, double obliquita_gradi = 0.0);
// La velocità residua dopo la lastra, m/s; 0 se non la passa
double thor_residua(Metallo m, double spessore_mm, double massa_g, double v_m_s, double obliquita_gradi = 0.0);
// Lo spessore che una scheggia passa a quella velocità, mm (V50 rovesciato)
double thor_spessore_mm(Metallo m, double massa_g, double v_m_s, double obliquita_gradi = 0.0);
// Le schegge naturali delle bombe sono meno compatte dei cilindri di THOR: perforano circa il 20% in meno (31 §2.2, PROPOSTA DI GIOCO).
// Lo spessore da passare si moltiplica per questo
inline constexpr double SCHEGGE_NATURALI = 1.25;
// Fattore d'equivalenza in acciaio dolce (31 §2.3): mm del materiale per 1 mm d'acciaio. Materiali: acciaio, acciaio_duro, alluminio,
// calcestruzzo_armato, calcestruzzo, mattoni, pietra, legno, terra, terra_satura, neve, vetro. Un nome sconosciuto vale come acciaio
double fattore_acciaio(const std::string& materiale);

// La sovrappressione in quota di Sachs (dossier 16 §2.3): ΔP = P0·f(Z·(P0/101,3)^(1/3)), con f quella del livello del mare
double sovrappressione_sachs_kpa(double W_kg, double R_m, double p0_kpa);

// La nube del combustibile-aria (dossier 16 §2.11). La BLU-73, 34 kg, fa 18 × 2,4 m [M]; a forma fissa si scala col volume, cioè ogni
// misura con la radice cubica della massa (CALCOLO; il 16 dà 40–45 m per 193 kg scalando l'area: correzione del nodo 74)
struct Nube {
    double diametro_m = 0.0, alto_m = 0.0;
};
Nube nube_combustibile(double combustibile_kg);
inline constexpr double PRESSIONE_NUBE_KPA = 1800.0;   // Chapman-Jouguet di una miscela idrocarburo-aria, 1,5–2 MPa [M] (16 §2.11)
// La pressione a R m dal centro della nube: uguale dentro, poi cala come uno scoppio di W kg di TNT che parte dal bordo
double pressione_combustibile_kpa(double W_kg, const Nube& n, double R_m);

// Rothermel (USDA 1972; dossier 31 §4.6) nella forma ridotta. Smorzamento per umidità: r = umidità del morto / umidità d'estinzione
double rothermel_eta_m(double r);
// Vento: σ in ft⁻¹, β/β_op, vento a mezza fiamma in m/s (la formula lo vuole in ft/min)
double rothermel_phi_w(double sigma_ft, double beta_su_ottimo, double u_m_s);
// Pendio: compattezza β e tangente del pendio
double rothermel_phi_s(double beta, double tan_pendio);
// La compattezza ottima β_op = 3,348·σ^(−0,8189) [A]
double rothermel_beta_ottimo(double sigma_ft);
// Un modello di combustibile di Anderson (1982), con la velocità del dossier 31 §4.6 all'8% e col vento di 8 km/h a mezza fiamma
struct ModelloFuoco {
    int numero = 0;
    double velocita_m_min = 0.0, estinzione = 0.25, sigma_ft = 2000.0, carico_lb_ft2 = 0.1, altezza_ft = 1.0;
    double beta() const { return carico_lb_ft2 / (altezza_ft * 32.0); }   // densità delle particelle 32 lb/ft³ [A]
};
// La velocità del fronte, m/min: umidità del morto (frazione), vento a mezza fiamma nella direzione del fronte (m/s, negativo controvento) e
// tangente del pendio in salita. Sopra l'umidità d'estinzione il fuoco non avanza
double velocita_fuoco_m_min(const ModelloFuoco& m, double umidita, double vento_m_s, double tan_pendio);

// Il tempo di cottura di una testata avvolta da un incendio (31 §4.4, STIMA ancorata alla Forrestal): lognormale con mediana e decimo dati.
// u fra 0 e 1, tratto dal seme: lo stesso u, lo stesso tempo
double tempo_lognormale(double mediana_s, double decimo_s, double u);
// Il quantile della normale (Acklam), per u in (0, 1)
double normale_inversa(double u);
// Quanti colpi da una media λ, rovesciando la Poisson con u: niente estrazioni a ogni colpo
int poisson_da(double lambda, double u);

// Una testata, come la vede il danno: dalla sezione [testata] di un'arma
struct Testata {
    TipoTestata tipo = TipoTestata::nessuna;
    double esplosivo_kg = 0.0, involucro_kg = 0.0, re = 1.0;
    double w_aria = 0.0, w_cratere = 0.0;      // kg di TNT: soffio e cratere (16 §2.2)
    double v0 = 0.0, ma = 0.0, n0 = 0.0;       // schegge: Gurney (m/s), Mott (kg^½ e numero)
    double diametro_m = 0.4;
    double incendiario_kg = 0.0;               // il riempimento delle incendiarie
    double raggio_barre_m = 0.0;               // l'anello delle barre continue
    // `w_vecchio`: il TNT che la 0.73 dava alla stessa arma (massa_esplosivo_kg). Se l'arma non dice `re`, la RE si ricava da quello, così che
    // W_aria resti uguale; se lo dice, W_aria = C·RE·Fisher. Senza esplosivo vero il W resta quello vecchio
    static Testata di(const DatiArma& d);
    bool schegge() const { return n0 > 0.0 && v0 > 0.0; }
};

}  // namespace prizrak
