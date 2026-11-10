#pragma once
// Le guidate aria-superficie nella catena d'aggancio (nodo 77, regola guidate_077; docs/08_progetto_puntamento_e_cannone.md §3.7, dossier 29 §5 e
// 33 §2.4–2.6). Qui le regole del gioco, senza stato del volo, perché si provino da sole: che famiglia è un'arma, quando un cercatore TV vede il
// punto che la torretta gli passa, che cosa vede un cercatore dalla baia aperta (misurato sulla geometria della baia), i codici laser, le bande
// delle teste antiradar, la massima di lancio della Kh-58 e la memoria dopo che il radar tace. Cercatori, guida e memoria sono soglie e tempi dei
// dossier, al livello di gioco del piano 07 §2: non modelli di sistemi veri. VoloProva tiene lo stato e lo fa avanzare a passo fisso (volo_guidate.cpp)

#include <array>
#include <string>
#include <vector>

#include "aggancio.hpp"
#include "carico.hpp"
#include "nucleo/armi.hpp"

namespace prizrak {

// Come si aggancia un'arma (08 §3.7): TV prima del lancio sull'immagine del cercatore; laser durante la caduta (le KAB) o prima del lancio col
// laser acceso (i missili); antiradar prima del lancio dal localizzatore. Le altre non sono di questo nodo
enum class Famiglia : std::uint8_t { nessuna, tv, laser_dopo, laser_prima, antiradar, aria_ir, aria_sar };   // le ultime due dal nodo 81 (app/aria_aria.*): `famiglia()` non le dà mai
Famiglia famiglia(const DatiArma& d);
bool e_missile(const DatiArma& d);   // ha un motore: si lancia dall'eiettore AKU-58 (Kh-29, Kh-58)

// --- TV (Kh-29T, KAB-500Kr), 08 §3.7.1 ---
inline constexpr double AGGANCIO_TV_S = 1.5;            // 1–2 s per prendere il punto (STIMA, 33 §6)
inline constexpr double CONTRASTO_TV = 0.2, CONTRASTO_KR = 0.15;   // contrasto minimo del Tubus e del Krym [M] (29 §5.1, §5.4)
inline constexpr double COPERTO_MAX = 0.4;              // fumo e polvere oltre il 40% del campo: perso (29 §5.1, Kr [M]; lo stesso per la T, STIMA)
inline constexpr double CIECA_KR_M = 100.0;             // la KAB-500Kr è cieca negli ultimi 100 m [M]
inline constexpr double VISIBILITA_RIF_M = 10000.0;     // le portate d'aggancio valgono con 10 km di visibilità [M]
// la salita programmata della Kh-29T: comincia a 0,8 s [A]/[M] (`ritardo_guida_s`); quanto dura e quanto sale non è pubblicato (STIMA)
inline constexpr double SALITA_KH29T_S = 1.5, SALITA_KH29T_FRAZ = 0.08;
// il campo del cercatore, per l'immagine della pagina TV: Kh-29T 2,1° × 2,8° in inseguimento [A]/[M]; Kr 3,2° in diagonale [M], cioè 2,56° × 1,92°
std::array<double, 2> campo_cercatore_deg(const DatiArma& d);
// fin dove il cercatore aggancia, con quella visibilità: Kr 15–17 km con 10 km [M] (`distanza_aggancio_m`); la T la portata massima di lancio
double portata_aggancio_tv(const DatiArma& d, double visibilita_m);

struct VistaTv {
    double lux = 0.0;                  // la luce del giorno sul bersaglio (senza bengala: niente scorciatoie di notte)
    double contrasto = 0.0;            // del punto sul suo sfondo, con la foschia
    double fuori_asse_deg = 0.0;       // fra l'asse dell'arma (quello dell'aereo, prima del lancio) e il punto
    double distanza_m = 0.0;
    double visibilita_m = 10000.0;
    double coperto = 0.0;              // quanto del campo coprono fumo e polvere, 0–1
    bool nube = false;                 // una nube sulla linea
    bool baia_aperta = false;          // del tutto
    bool dalla_baia = false;           // il punto è nell'apertura della baia, vista dal cercatore
    bool torretta_punto = false;       // la torretta tiene il PUNTO (o, per la Kr, anche l'AREA)
};
// Il cercatore vede il punto? Se no, perché, come lo scrive la pagina: BAIA CHIUSA, FUORI DALLA BAIA, LUCE, CONTRASTO, CARDANO, PORTATA, NUBE, FUMO
struct EsitoCercatore {
    bool vede = false;
    std::string motivo;
};
EsitoCercatore vede_tv(const DatiArma& d, const VistaTv& v, bool prima_del_lancio);

// --- La baia (decisione 13 del progetto 08) ---
// Che cosa vede un cercatore dentro la baia aperta: la linea che esce dalla testa dell'arma deve passare il piano delle porte dentro l'apertura.
// L'arma sta con l'asse a metà dell'altezza della baia (STIMA: dove baie.toml ne mette il centro) e a poppa (PROPOSTA DI GIOCO: la trave o
// l'AKU-58 sono montati indietro perché il cercatore veda in avanti). `dir`: la direzione negli assi dell'aereo (x avanti, y destra, z giù), versore
bool vista_dalla_baia(const DatiBaia& b, double lunghezza_arma, const std::array<double, 3>& dir);
// gli angoli sotto l'asse dell'aereo da cui si vede, dritto avanti e di lato (per il manuale e la pagina): il minimo
double minimo_avanti_deg(const DatiBaia& b, double lunghezza_arma);
double minimo_lato_deg(const DatiBaia& b);

// --- Laser (08 §3.7.2) ---
// Cinque cadenze (33 §2.4 [M]): K1–K5. Codice sbagliato, niente macchia (concept 02 §6). Di serie K2 per tutti
inline constexpr int CODICE_DI_SERIE = 2;
inline bool vede_codice(int arma, int laser) { return arma == laser; }

// --- Antiradar (08 §3.7.3) ---
// Le sottobande del cercatore PRGS-58 e del localizzatore (data/sensori/localizzatore.toml): A, A', B, C su 1,2–11 GHz
struct Sottobanda {
    std::string nome;
    double f_min = 0.0, f_max = 0.0;   // GHz
};
const Sottobanda* trova_banda(const std::vector<Sottobanda>& bande, const std::string& nome);
bool copre(const std::vector<Sottobanda>& bande, const std::string& nome, double f_ghz);
// La massima di lancio della Kh-58 per quota sul terreno: 40 km da 200 m, 70 km da 5 km [M] (29 §5.5). I 100 km da 10 km [M] il missile del gioco
// non li fa (la batteria di 200 s finisce prima, README del nodo 77): sopra i 5 km resta 70 (STIMA). La minima è quella del file
double massima_kh58_m(double quota_m);
inline constexpr double MEMORIA_ERRORE_DEG = 2.5, MEMORIA_ERRORE_FRAZ = 0.01;   // oltre la memoria: 2–3° più l'1% del volato al buio (STIMA, 08 §3.7.3)
// il profilo della Kh-58: sale a SALITA_KH58_DEG finché il radar è TUFFO_KH58_DEG sotto la rotta, poi picchia in navigazione proporzionale (29 §5.5 [A]
// il profilo; gli angoli STIMA, tarati al nodo 77 sulle portate [M]). Il tuffo resta dentro il cono di 30° del cercatore
inline constexpr double SALITA_KH58_DEG = 20.0, TUFFO_KH58_DEG = 27.0;
// il modo ПРГ dell'HUD: il localizzatore sente fino a −47°, il vetro dell'HUD finisce 12,4° sotto l'asse (misura sulla cabina). Un radar più in basso
// si disegna sul bordo, a −11,5°, col suo quadrato tutto dentro, e lì lo prende il cursore (PROPOSTA DI GIOCO). Dalla 0.77.1 è anche il limite
// basso del cursore in ogni modo (CursoreHud::EL_MIN_VETRO): un numero solo
inline constexpr double PRG_EL_MIN_DEG = CursoreHud::EL_MIN_VETRO;
// dove punta un'antiradar al buio, oltre la memoria: l'ultimo punto spostato di lato di un errore che cresce (`segno`: −1 o 1 dal seme dell'arma)
std::array<double, 3> punto_al_buio(const std::array<double, 3>& ultimo, const std::array<double, 3>& da, double volato_al_buio_m, double segno);

}  // namespace prizrak
