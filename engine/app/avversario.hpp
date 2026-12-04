#pragma once
// L'avversario in pace e in crisi (nodo 97, regola avversario_097; docs/10_progetto_missioni_traffico_conflitto.md §3.5, §8.1 riga 97; concept
// docs/05_concept_ricognizione.md §5.2, §5.3, §6.4; dossier 18 §5.3 e §11.5, dossier 23 §3.4–§3.17). Qui i pezzi senza stato del volo, perché si
// provino da soli:
//  - DatiAvversario: i numeri di data/scenari/avversario_097.toml, ognuno con la sua natura (STIMA o PROPOSTA DI GIOCO);
//  - la DISPERSIONE in crisi: un reparto mobile lascia il suo sito di pace la prima notte della crisi e poi cambia posto di notte, con una
//    probabilità per notte; ogni posto nasce dal seme del teatro, dal nome del reparto e dal numero della notte. Il reparto resta un reparto vero:
//    la sua posizione di adesso è una sola, e le difese la usano;
//  - l'INFORMAZIONE che il comando ha di quei reparti (il fascicolo del bersaglio): di quando è, da che fonte, e quindi dove li crede. Un reparto
//    è «fuori dal sito noto» se la posizione di adesso non è quella dell'informazione;
//  - «DOPO CHE CI HA SCOPERTI» (05 §6.4): nei giorni dopo un volo in cui la NATO ha avuto una nostra traccia registrata, in guerra fredda i SAM non
//    pronti si accendono, le attività si coprono (l'informazione invecchia) e compaiono le esche; in crisi la dispersione accelera.
// Tutto deterministico: funzioni del seme e del tempo del teatro, nessuna estrazione in più per ciò che c'era già.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "conflitto.hpp"

namespace prizrak {

struct DatiAvversario {
    // --- la crisi ---
    std::array<int, 2> crisi_giorni{2, 6};      // da quanti giorni dura la crisi al giorno di riferimento: STIMA (PROPOSTA DI GIOCO: è cominciata prima)
    int giorno_riferimento = 290;               // il 17 ottobre 1986, giorno della campagna
    double ora_spostamento = 2.0;               // a che ora della notte un reparto cambia posto: STIMA
    double p_notte = 0.5;                       // 05 §5.3: «bersaglio mobile spostato», crisi 50 %: STIMA
    double p_notte_scoperti = 0.85;             // dispersione accelerata dopo che ci ha scoperti: STIMA
    std::array<double, 2> hawk_km{3.0, 10.0};   // quanto lontano dal sito di pace si mette una batteria I-HAWK: STIMA
    std::array<double, 2> lunga_km{3.0, 10.0};  // i SAM a lungo raggio mobili (il Patriot): STIMA
    std::array<double, 2> corta_km{1.0, 4.0};   // il corto raggio, dalla posizione di schieramento: STIMA
    std::vector<std::string> mobili;            // i sistemi di nato_fulda.toml che si spostano; il Nike no (siti fissi)
    std::vector<std::string> lunghi;            // fra i mobili, quelli a lungo raggio
    double p_esca = 0.2;                        // 05 §5.3: «esca al posto del vero», crisi 20 %: STIMA
    double p_esca_scoperti = 0.4;
    // --- l'informazione del comando sulle difese (05 §5.2) ---
    std::array<double, 2> info_fredda_giorni{3.0, 20.0};   // satellite a pellicola, 3–20 giorni: STIMA
    std::array<double, 2> info_crisi_ore{10.0, 60.0};      // in crisi si guarda di più: ELINT e foto oblique, ore o giorni. STIMA
    std::string fonte_fredda = "FOTO SATELLITE", fonte_crisi = "ELINT E FOTO";
    // --- dopo che ci ha scoperti (05 §6.4; dossier 18 §11.5) ---
    int scoperti_grado = 3;            // la NATO ha una prova almeno di questo grado (3: traccia registrata): PROPOSTA DI GIOCO
    double scoperti_giorni = 7.0;      // per quanti giorni dopo dura la reazione: STIMA
    double coperte_x = 2.0;            // guerra fredda: attività coperte, l'informazione utile è più vecchia di tanto: PROPOSTA DI GIOCO
    bool pronte = true;                // guerra fredda: i SAM non pronti in pace si accendono («radar accesi più a lungo»)
    double p_esca_fredda = 0.5;        // guerra fredda: una batteria porta un'esca accanto a sé, il giorno dopo: STIMA
    std::array<double, 2> esca_fredda_km{2.0, 5.0};
    double esca_dopo_h = 24.0;         // l'esca arriva tanto dopo che ci hanno scoperti: STIMA
    static DatiAvversario carica(const std::string& file);   // lancia std::runtime_error; senza file, i valori di qui
    bool mobile(const std::string& sistema) const;
    bool lungo(const std::string& sistema) const;
};

// Dove sta un reparto mobile in crisi a un'ora del teatro (ore dalla mezzanotte del giorno 0 dell'anno, cioè giorno × 24 + ora): −1 al suo sito di
// pace (la crisi non era ancora cominciata), n ≥ 0 al posto preso la notte n della crisi (la notte 0 è quella in cui lascia il sito di pace).
// `scoperti_t`: l'ora del teatro, nella stessa scala, in cui la NATO ci ha scoperti (< 0 mai): dalle notti dopo si sposta più spesso
struct CrisiTeatro {
    double inizio_t = 0.0;   // l'ora della prima notte (la dispersione)
    static CrisiTeatro di(const DatiAvversario& d, std::uint64_t seme, int giorno_volo);
};
int posizione_reparto(const DatiAvversario& d, const CrisiTeatro& c, std::uint64_t seme, const std::string& chi, double t, double scoperti_t);
// Il seme del posto n di quel reparto: per scegliere il punto (VoloProva::posto_piano)
std::uint64_t seme_posto(std::uint64_t seme, const std::string& chi, int n);
// L'età dell'informazione sulle difese per il volo di quel giorno, in ore; e se la reazione a una scoperta la copre (guerra fredda)
double eta_informazione_h(const DatiAvversario& d, std::uint64_t seme, int giorno_volo, Gradino g, bool coperte);
// La batteria lascia un'esca al sito di pace quando se ne va (crisi), o ne porta una accanto (guerra fredda, dopo la scoperta)
bool lascia_esca(const DatiAvversario& d, std::uint64_t seme, const std::string& chi, bool scoperti);
bool porta_esca(const DatiAvversario& d, std::uint64_t seme, const std::string& chi, double scoperti_t);
// La data d'un'ora del teatro, «GG.MM» (1986)
std::string data_teatro(double t);

}  // namespace prizrak
