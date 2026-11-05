#pragma once
// Lo stato del teatro fra una missione e l'altra: che cosa è fuori uso, da quando, e quanto ci vuole a rimetterlo a posto (dossier 16 §6.7). Quel che si rompe resta rotto: non
// è più una partita a sé. Tempi di riparazione: data/danni/riparazioni.toml, STIMA. Sta nel nastro, così un replay riparte dallo stesso mondo.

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
    };
    double ora_h = 0.0;   // le ore di guerra passate
    int sortite = 0;
    std::vector<Perdita> perdite;
    std::map<std::string, double> ritardi_h;   // le ore che ogni colonna ha perso: ferma per un attacco, o senza carburante

    bool vuoto() const { return sortite == 0 && perdite.empty(); }
    bool perso(Genere g, const std::string& chiave) const;
    int strutture_perse(const std::string& luogo) const;   // di quel luogo del catalogo; i pezzi leggeri non contano
    void aggiungi(Perdita p);
    // passa il tempo, e quel che è stato riparato torna a posto. Restituisce quanti pezzi sono tornati
    int avanza(double ore);
    std::string in_testo() const;
    static StatoTeatro da_testo(const std::string& testo);
};

}  // namespace prizrak
