#pragma once
// Lo stato del teatro fra una missione e l'altra: che cosa è fuori uso, da quando, e quanto ci vuole a rimetterlo a posto (dossier 16 §6.7). Quel che si rompe resta rotto: non
// è più una partita a sé. Tempi di riparazione: data/danni/riparazioni.toml, STIMA. Sta nel nastro, così un replay riparte dallo stesso mondo.

#include <array>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace prizrak {

struct StatoTeatro {
    enum class Genere { elemento, struttura, mezzo };
    struct Perdita {
        Genere genere = Genere::elemento;
        std::string chiave;   // elemento: il nome; struttura e mezzo: l'indice
        std::string posto;    // elemento: il sito; struttura: la voce del catalogo; mezzo: la colonna
        std::string ruolo;    // il ruolo dell'elemento, il genere della struttura, il ruolo del mezzo
        double ora_h = 0.0, ripara_h = 0.0;
        double fatto_h = 0.0;      // il lavoro già fatto
        bool in_lavoro = false;    // c'è una squadra, o il parco lo sta rimpiazzando
    };
    // Le macchine: poche, sperimentali. Una perdita è per sempre; il rivestimento rappezzato sul campo non torna buono finché non va in officina
    struct Macchina {
        int numero = 1;
        bool persa = false;
        double pronta_h = 0.0, sigma = 1.0, sigma_fino_h = 0.0;
        double fatica = 0.0;   // l'indice di Miner: si vede sulla scheda (dossier 27)
        std::string struttura; // i rappezzi e quel che è sfuggito all'ispezione: Struttura::dopo_il_volo
    };
    // Una batteria spostata: da dov'era nel catalogo, e quel che ne sa l'intelligence
    struct Spostamento {
        std::string posto;
        double dx = 0.0, dy = 0.0, noto_dx = 0.0, noto_dy = 0.0;
    };
    double ora_h = 0.0;     // le ore di guerra passate
    double inizio_h = 0.0;  // l'ora della prima sortita, dalla mezzanotte del 17 ottobre 1986
    int sortite = 0;
    std::vector<Perdita> perdite;
    std::vector<Macchina> flotta;   // vuota: non è ancora partito nessuno
    int squadre = 3;
    std::map<std::string, int> ricambi;   // per gruppo; un gruppo che non c'è non finisce mai
    std::vector<Spostamento> spostati;
    static std::string gruppo_ricambi(const std::string& ruolo);   // vuoto: si rimedia sul posto
    const Spostamento* spostamento(const std::string& posto) const;
    std::map<std::uint64_t, int> corpi;   // i corpi del mondo danneggiati: blocco << 32 | indice → 2 grave, 3 crollato. In guerra nessuno li ricostruisce (dossier 16 §5.1)
    std::vector<std::array<float, 3>> crateri;   // x, y, diametro: restano. Col diametro negativo è una bruciatura di bosco o di campo, di quel raggio
    // i proietti del cannone rimasti a terra (0.79, 08 §4.7): x, y e quanti in quel gruppo di cento metri. Frammenti e inesplosi da 30 × 165: restano
    // dove sono caduti, come i crateri, e chi li trova ha una prova
    std::vector<std::array<float, 3>> proietti;
    // i rottami degli aerei abbattuti e i resti dei missili aria-aria (0.81, 08 §6.2): x, y. Restano dove sono caduti; chi li trova ha una prova
    std::vector<std::array<float, 2>> rottami, missili;
    std::vector<std::array<float, 3>> strade_interrotte;   // x, y, l'ora della guerra in cui è successo: il genio le libera in qualche ora (dossier 16 §5.5)
    std::map<std::string, double> ritardi_h;   // le ore che ogni colonna ha perso: ferma per un attacco, o senza carburante

    // Quel che resta dopo: quanto stanno all'erta (cala col tempo), i punti sulla carta, e le ultime notizie. Dossier 23 §8.1
    double tensione = 0.0;
    int serie = 0;
    bool guerra_aperta = false;   // è saltato tutto: cielo chiuso, oscuramento, armi libere. O ci si è partiti, o ci si è arrivati dalla tensione
    std::vector<std::string> notizie;
    // Dove si cerca un rottame o un pilota: i voli di ricerca restano due giorni. Dossier 24 §P6
    struct Ricerca {
        float x = 0.0f, y = 0.0f, ora_h = 0.0f;
        bool ovest = false;
    };
    std::vector<Ricerca> ricerche;
    // 0.95 (regola errore_095, T2): l'ora del teatro in cui un aereo civile è stato colpito (−1 mai), e se c'era il nesso con noi. Nei giorni dopo
    // il traffico cambia: aerovie spostate dal confine, controllori più attenti. Solo dalla 0.95: i nastri di prima non la scrivono
    double civile_h = -1.0;
    bool civile_nesso = false;
    // 0.97 (regola avversario_097; concept 05 §6.4): l'ora del teatro (come orologio_h) della fine dell'ultimo volo di guerra fredda o di crisi in
    // cui la NATO ha avuto una nostra prova dal grado 3 in su; −1 mai. Nei giorni dopo l'avversario reagisce (app/avversario.hpp). Solo dalla 0.97
    double scoperti_h = -1.0;

    bool vuoto() const { return sortite == 0 && perdite.empty() && corpi.empty() && crateri.empty() && strade_interrotte.empty(); }
    bool perso(Genere g, const std::string& chiave) const;
    int macchina_pronta() const;   // la prima pronta, −1 se non ce n'è
    int macchine_rimaste() const;
    bool senza_macchine() const { return !flotta.empty() && macchine_rimaste() == 0; }
    double orologio_h() const { return inizio_h + ora_h; }   // dalla mezzanotte del 17 ottobre
    int strutture_perse(const std::string& luogo) const;   // di quel luogo del catalogo; i pezzi leggeri non contano
    void aggiungi(Perdita p);
    // Passa il tempo: le squadre libere prendono un lavoro, prima i radar; quel che è finito torna a posto. Restituisce quanti pezzi sono tornati
    int avanza(double ore);
    std::string in_testo() const;
    static StatoTeatro da_testo(const std::string& testo);
};

}  // namespace prizrak
