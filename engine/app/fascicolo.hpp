#pragma once
// Il fascicolo e le missioni del sospetto (nodo 96, regola fascicolo_096; docs/10_progetto_missioni_traffico_conflitto.md §4.1 T9–T13, §4.6,
// §5.1 P3, §5.3; dossier 35 P3, dossier 36 T9–T13). Qui i pezzi senza stato del volo, perché si provino da soli:
//  - DatiFascicolo: i numeri di data/scenari/fascicolo_096.toml, ognuno con la sua natura (STIMA o PROPOSTA DI GIOCO);
//  - gli eventi del giorno nuovi, dalla loro serie (genere 7, l'incidente con allerta; genere 8, il volo dell'est verso Berlino Ovest): una
//    funzione pura del seme del teatro e della data, come gli altri eventi di teatro;
//  - il fascicolo (T12): il debriefing dei giorni dopo, a versioni (che cosa dice l'occidente, che cosa dice l'est, che cosa dicono i terzi,
//    che cosa sa il nostro comando). Ogni riga nasce da un fatto o da una prova del volo, e lo dice. È disegno e testo: si compone dai fatti già
//    raccolti, non entra nello stato e non cambia il giudizio. Lo stesso seme e lo stesso volo danno lo stesso fascicolo.
// Mai: un aereo di linea come bersaglio, un conto dei morti, un premio per chi la fa franca, un riferimento ai disastri veri, un nome vero.

#include <array>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "prove.hpp"

namespace prizrak {

struct DatiFascicolo {
    // --- T11: l'incidente con allerta, evento del giorno (genere 7). Un trasporto militare del calendario cade da solo ---
    std::array<double, N_GRADINI> p_incidente{0.002, 0.002, 0.0, 0.0};   // per giorno: guerra fredda, crisi, guerra limitata, guerra convenzionale
    std::array<double, 2> incidente_ore{8.0, 20.0};                        // a che ora, dalla mezzanotte
    std::vector<std::string> incidente_missioni{"TRASPORTO_SOV", "TRASPORTO_USA"};   // chi può cadere: le missioni di trasporto di militari.toml
    // l'inchiesta: che cosa mette accanto all'ora dell'urto
    double prima_s = 300.0, dopo_s = 1800.0;   // la finestra attorno all'ora dell'urto
    double raggio_m = 20000.0;                 // un'eco o un testimone entro tanto dal luogo dell'urto
    // l'allerta che sale per le catene che già sanno farlo: il centro NATO all'erta (come per il militare col guasto, nodo 51) se l'urto è entro
    // `settore_m` dal Prizrak; la prontezza dei caccia delle due parti, che legge la tensione (caccia.cpp: soglie 1 e 2), sale di tanto
    double settore_m = 150000.0, tensione = 1.0;
    double avviso_dopo_s = 60.0;               // il comando lo dice a chi è in volo, e lo richiama
    // --- T9: un volo dell'est cambia rotta verso Berlino Ovest (genere 8). Spostato al 1986 e detto: i casi veri sono del 1982. Forma ridotta:
    // fuori dal teatro, nessun volo nuovo; resta un fatto del giorno, sulla matita del briefing e nel fascicolo ---
    std::array<double, N_GRADINI> p_tempelhof{0.002, 0.003, 0.0, 0.0};
    std::array<double, 2> tempelhof_ore{7.0, 20.0};
    // --- T13: segui e riferisci ---
    double segui_min_m = 2000.0, segui_max_m = 30000.0;   // seguito: l'IRST lo tiene, e sta fra queste distanze
    double vicino_m = 10000.0;                            // chi passa entro tanto dall'aereo seguito, mentre lo si segue, va nel rapporto
    double minaccia_m = 8000.0, minaccia_s = 60.0;       // un'eco ignota dell'est entro tanto dall'aereo seguito per tanto: presi per la minaccia
    // Senza file: i valori qui sopra. Lancia std::runtime_error se il file c'è ed è sbagliato
    static DatiFascicolo carica(const std::string& file);
};

// Gli eventi del giorno della 0.96, dalla loro serie: quelli di prima, per uno stesso seme, non cambiano
struct EventiFascicolo {
    bool incidente = false;
    double incidente_ora_s = 0.0, incidente_u = 0.0;   // secondi dalla mezzanotte; u sceglie il volo fra quelli in aria
    bool tempelhof = false;
    double tempelhof_ora_s = 0.0;
    bool operator==(const EventiFascicolo&) const = default;
};
EventiFascicolo genera_eventi_096(const DatiFascicolo& d, std::uint64_t seme_teatro, int giorno, Gradino g);

// Ciò che l'inchiesta d'un incidente mette accanto all'ora dell'urto: un'eco del Prizrak non correlata vicino al luogo, un'emissione sentita, un
// testimone. Lo raccoglie il volo (volo_fascicolo.cpp), una volta al secondo
struct FattoAccanto {
    enum class Genere : std::uint8_t { eco, emissione, testimone };
    Genere genere = Genere::eco;
    double t = 0.0;            // secondi dalla partenza
    std::string chi;           // il quadro, l'ascoltatore, l'equipaggio
    double distanza_m = 0.0;   // del Prizrak dal luogo dell'urto, in quel momento
};
const char* nome_genere_accanto(FattoAccanto::Genere g);

// I fatti del volo che il fascicolo legge. Li raccoglie chi chiude il volo; le prove li riempiono anche a mano
struct FattiFascicolo {
    std::uint64_t seme = 1986;   // del teatro, col nome della missione: sceglie fra le forme delle frasi
    bool guerra = false;         // a guerra aperta nessuno chiede conto: il fascicolo dice come sarebbe andata in pace
    EsitoProve esito;            // le conseguenze a giorni, con la loro fonte (RegistroProve::giudica e la scala del dopo)
    std::vector<Indizio> indizi;
    std::function<std::string(double)> orologio;   // «22:14» al tempo t dalla partenza
    // T11
    bool incidente = false, incidente_del_foglio = false;
    std::string incidente_chi;       // il volo caduto, come si mostra
    bool incidente_patto = true;     // di chi è: dell'est o dell'ovest
    double incidente_t = 0.0;        // secondi dalla partenza
    double incidente_distanza_m = -1.0;   // il Prizrak dal luogo, all'ora dell'urto
    std::string incidente_luogo;     // «a 23 km a est della base»
    std::vector<FattoAccanto> accanto;
    // T13
    bool scorta = false;
    std::string scorta_chi;
    double seguito_s = 0.0, chiesto_s = 0.0;
    double t_cella = -1.0;           // la prima volta dentro la sua cella; −1 mai
    std::string cella_chi;           // quale radar le avrebbe unite
    double t_minaccia = -1.0;        // la prima volta presi per la minaccia; −1 mai
    std::string minaccia_chi;
    std::vector<std::string> avvicinati;   // chi gli si è avvicinato mentre lo si seguiva («203 a 6 km alle 22:31»)
    // T9 e T10
    bool tempelhof = false;
    double tempelhof_t = 0.0;        // secondi dalla partenza (negativi: prima del decollo)
    int rapporti_isolati = 0, rapporti_coincidenti = 0;
    // P3
    bool sorvolo = false;
};

// Una riga del fascicolo: di quale versione, quanti giorni dopo, chi parla, che cosa dice, da che cosa nasce
struct RigaFascicolo {
    enum class Parte : std::uint8_t { ovest, est, terzi, comando };
    Parte parte = Parte::ovest;
    double giorno = 1.0;
    std::string chi, testo, fonte;
};
const char* nome_parte_fascicolo(RigaFascicolo::Parte p);   // «CHE COSA DICE L'OCCIDENTE»
std::vector<RigaFascicolo> componi_fascicolo(const FattiFascicolo& f);

// P3 «Il volo che non c'è stato» (PROPOSTA DI GIOCO): il voto del sorvolo negabile si dà sui giorni dopo, da ciò che l'occidente dice o tace.
// Piena e dubbi: tace, il volo non c'è stato; sospetto: parla fra sé; attribuita: una nota di protesta; crisi, o una prova dal grado 6 in mano
// all'occidente: il volo c'è stato (fallita). La frase per il debriefing
std::string ovest_dice(Negabilita n, bool prova_dal_sei);

// L'esito di T11 «Non essere la spiegazione»: nessuna cosa accanto all'ora dell'urto, l'inchiesta conclude ciò che è vero
bool spiegazione_pulita(const std::vector<FattoAccanto>& accanto);

}  // namespace prizrak
