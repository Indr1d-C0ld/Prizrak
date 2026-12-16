#pragma once
// Il tipo di missione «ricognizione» (nodo 109, 1.5.0, regola ricognizione_109; docs/05 §6.3, §8.1, §9, §10, §12; dossier 18 §2.1, §11.1, §11.5;
// dossier 08 §4.9; decisioni C5, C8 e C13 dell'utente). Qui i pezzi senza stato del volo, perché si provino da soli:
//  - DatiRicognizione: la sezione [ricognizione] del foglio della missione. Gli EEI (gli elementi d'informazione da raccogliere), ognuno col suo
//    compito (rilevare, riconoscere, identificare, contare, ascoltare), i modelli o il radar che riguarda e il suo peso; le soglie del voto; la
//    traccia che il centro di controllo può tenere prima che la missione fallisca; e il mondo di quella sola missione (la batteria spostata, le
//    esche), che non tocca il mondo delle altre;
//  - il giudizio d'una sortita di ricognizione: il valore dell'informazione del nodo 108 portato sugli EEI, il livello «visti», la traccia
//    tenuta; ne escono l'esito e il voto, con le soglie dichiarate (PROPOSTA DI GIOCO).
// Le missioni d'attacco non passano di qui: il loro esito e il loro voto restano quelli di prima.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "rakurs.hpp"
#include "tavolo_luminoso.hpp"

namespace prizrak {

// Il compito d'un EEI (docs/05 §8.1, dossier 18 §11.1): fin dove va letto. «Contare» è riconoscere e dire quanti sono, esche comprese;
// «ascoltare» è l'ELINT: il radar sentito e messo in un'ellisse
enum class CompitoEei : std::uint8_t { rilevare, riconoscere, identificare, contare, ascoltare };
const char* nome_compito(CompitoEei c);          // «RICONOSCERE»
bool compito_da_chiave(const std::string& k, CompitoEei& c);
int livello_del_compito(CompitoEei c);           // il livello di lettura (LetturaFkp) che il compito chiede: 1, 2 o 3; 0 per l'ascolto

struct Eei {
    std::string nome;                  // «La batteria, ritrovata»
    CompitoEei compito = CompitoEei::riconoscere;
    std::vector<std::string> modelli;  // i modelli dello schema del fascicolo che la voce chiede; vuoto: tutti
    std::string radar;                 // per l'ascolto: una parte del nome del radar com'è nella difesa («CWAR», «TPS-43E»)
    std::string categoria;             // una delle quattro del fronte (dossier 18 §2.1): nucleari, aeroporti, difese, riserve
    double peso = 0.0;                 // 0: quello della categoria (data/sensori/tavolo.toml)
    // identificare: vale anche la dichiarazione del pilota in volo sulla pagina FASC (decisione C8). «È lui» giusta: copertura piena, qualità i
    // criteri spuntati su quelli del fascicolo; sbagliata o un'esca presa per il vero: −1. Vale la migliore fra dichiarazione e foto
    bool dichiarata = false;
    bool operator==(const Eei&) const = default;
};

// Una batteria del foglio spostata solo in questa missione: verso (gradi da nord) e metri
struct SpostamentoMissione {
    std::string posto = "missione";
    double verso_gradi = 0.0, metri = 0.0;
    std::array<double, 2> dxy() const;   // est, nord
    bool operator==(const SpostamentoMissione&) const = default;
};

struct DatiRicognizione {
    bool attivo = false;
    std::string tipo;                  // «sorvolo_negabile», «ascolto», «obliqua»… (docs/05 §9): per dirlo
    std::vector<Eei> eei;
    double traccia_massima_s = 0.0;    // il centro di controllo tiene una traccia per più di tanto: la missione fallisce. 0: nessun limite
    std::array<double, 3> soglie{0.8, 0.5, 0.25};   // la parte del valore pieno per il 5, il 4 (e la riuscita), il 3 (PROPOSTA DI GIOCO)
    double ellisse_buona_km = 2.0;     // l'ascolto: un'ellisse col semiasse lungo fin qui vale la qualità piena (PROPOSTA DI GIOCO)
    // il mondo di questa missione (regola ricognizione_109): solo qui, non nelle altre
    std::vector<SpostamentoMissione> sposta;
    std::vector<std::string> esche;    // gli elementi della batteria della missione che sono esche fredde (per nome: «lanciatore A3»)
    bool operator==(const DatiRicognizione&) const = default;

    // la sezione [ricognizione] la legge DatiMissione::carica (missione.cpp)
    std::string in_toml() const;       // la sezione, riscritta come carica() la rilegge (l'editor)
};

// Una riga del giudizio: un EEI
struct RigaEei {
    std::string nome;
    CompitoEei compito = CompitoEei::riconoscere;
    double copertura = 0.0, qualita = 0.0, giustezza = 0.0, peso = 0.0, nuovo = 1.0, esche = 1.0, valore = 0.0;
    int pezzi = 0, coperti = 0;
    int esche_viste = 0, esche_dette = 0;   // contare: le esche del mondo che si leggevano, e quelle dette esca
    bool sentito = false, dentro = false;   // ascoltare: c'è un'ellisse, e la verità ci sta dentro
    bool da_dichiarazione = false;          // identificare: il valore viene dalla dichiarazione in volo
    double ellisse_km = 0.0;
    std::string perche;                // a parole, per il debriefing
};

struct GiudizioRicognizione {
    bool c_e = false;
    std::vector<RigaEei> righe;
    double fuori = 0.0;                // la riga delle esche prese per vere e delle marche senza oggetto, col suo peso (nodo 108)
    double somma = 0.0, tempestivita = 1.0, politico = 1.0, totale = 0.0, pieno = 0.0, parte = 0.0;
    Visti visti = Visti::no;
    double traccia_s = 0.0, traccia_massima_s = 0.0;
    bool tracciato_oltre = false;      // il centro di controllo ha tenuto una traccia oltre la soglia della missione
    bool visti_fallisce = false;       // in guerra fredda e in crisi: identificati a vista o fotografati
    bool aereo_perso = false;
    int esito = 0;                     // EsitoMissione: 1 riuscita, 2 parziale, 3 fallita
    int voto_base = 0;
    std::vector<std::string> righe_testo() const;   // per il debriefing
};

// Che cosa serve al giudizio, raccolto dalla scena alla fine del volo e dopo il tavolo
struct FattiRicognizione {
    const DatiRicognizione* dati = nullptr;
    // il valore del nodo 108 calcolato al livello di ciascun compito (1, 2, 3): le voci per modello, la tempestività, il politico, la riga fuori
    std::array<ValoreInformazione, 3> valore;
    std::vector<AnalisiElint> elint;
    // le esche del mondo che le foto lasciavano leggere, e quelle dette esca dal pilota o dall'interprete, per modello imitato
    std::vector<std::pair<std::string, int>> esche_viste, esche_dette;
    double fascicolo_x = 0.0, fascicolo_y = 0.0;     // dov'è davvero il bersaglio del fascicolo
    double fascicolo_fx = 0.0, fascicolo_fy = 0.0;   // dove il fascicolo lo mette
    bool fascicolo_spostato = false;                 // il fascicolo dice il posto vecchio: un'ellisse che lo smentisce vale il doppio
    Visti visti = Visti::no;
    Gradino gradino = Gradino::guerra_fredda;
    double traccia_s = 0.0;
    bool aereo_perso = false;
    // le dichiarazioni del pilota in volo (pagina FASC): la verità e i criteri spuntati
    struct Detta {
        int verita = 0;                // Verita: 0 giusta, 1 sbagliata, 2 esca per vera, 3 vero per esca, 4 non confermato
        bool e_lui = false;
        int criteri = 0, criteri_tutti = 0;
    };
    std::vector<Detta> dichiarazioni;
};

GiudizioRicognizione giudica_ricognizione(const FattiRicognizione& f, const DatiTavolo& d);

}  // namespace prizrak
