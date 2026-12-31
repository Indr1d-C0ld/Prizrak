#pragma once
// La campagna da una versione del gioco all'altra (1.16.1, D118): che cosa c'è in teatro.txt oltre allo stato, chi lo legge e che cosa ne resta quando
// il teatro è cambiato. Niente di qui entra nella simulazione o nella testa di un nastro: lì va StatoTeatro::in_testo, che non cambia.
//
// Il file:
//   1.16.1                                          la versione, da sola: le versioni fino alla 1.16.0 guardano solo questa riga, e scartano il resto
//   Z|1|<somma>|<impronta del catalogo>             la somma è di tutti i byte dopo questa riga: un file troncato o rovinato si riconosce
//   T|… e le altre righe di StatoTeatro::in_testo
//   ZS|chiave|luogo|modello|x|y|dx|dy|sola          una per struttura fuori uso: chi è, oltre al suo indice nel catalogo
//   ZM|chiave|colonna|posto|modello                 una per mezzo di colonna
//
// Uno stato dice «la struttura 1234»: un indice nel catalogo di chi l'ha scritto. Se l'impronta del catalogo è la stessa vale così com'è; se no si cerca
// la stessa cosa nel catalogo di adesso: stesso luogo, stesso modello, stessa posizione, o stesso posto dentro il luogo se il luogo intero si è spostato.
// Nel dubbio la riga si lascia fuori e si conta: meglio un ponte riparato che una chiesa rotta al suo posto.
//
// Le versioni dalla 0.84.0 alla 1.16.0 non scrivevano né somma né identità, ma avevano tutte lo stesso catalogo (CATALOGO_0840). Chi un giorno lo cambia
// trova una prova che non passa (prove_campagna_1161.cpp), e scritto lì che cosa fare per non perdere le strutture di quei salvataggi.

#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "stato_teatro.hpp"

namespace prizrak {

class Colonne;
class DifesaAerea;
class Luoghi;
class Terreno;

// Di che cosa parlano le righe di uno stato, in questa versione dei dati
struct CatalogoTeatro {
    struct Struttura {
        std::string luogo, modello;
        double x = 0.0, y = 0.0, dx = 0.0, dy = 0.0;   // nel teatro, e dal centro del suo luogo
    };
    struct Mezzo {
        std::string colonna, modello, ruolo;   // il ruolo come sta in una perdita: carro, cingolato, camion_colonna
        int posto = 0;                         // nella colonna, dalla testa
    };
    struct Elemento {
        std::string nome, posto, ruolo;
    };
    std::vector<Struttura> strutture;   // nell'ordine di Luoghi::istanze
    std::vector<Mezzo> mezzi;           // nell'ordine di Colonne::mezzi
    std::vector<Elemento> elementi;     // con tutti i siti accesi
    std::set<std::string> colonne, batterie;
    double ovest = 0.0, sud = 0.0, est = 0.0, nord = 0.0;   // il terreno

    std::uint64_t impronta() const;   // delle strutture e dei mezzi, che stanno per indice
};
// La difesa dev'essere quella con tutti i siti accesi (VoloProva::imposta_altri_siti), se servono gli elementi
CatalogoTeatro catalogo_teatro(const Luoghi& luoghi, const Colonne* colonne, const DifesaAerea* difesa, const Terreno& terreno);

inline constexpr std::uint64_t CATALOGO_0840 = 0xF7DB107C4C10B0EDull;             // l'impronta del catalogo dalla 0.84.0 alla 1.16.0
inline constexpr const char* PRIMA_CAMPAGNA = "0.84.0";       // la versione più vecchia da cui una guerra continua: prima il catalogo era un altro
inline constexpr const char* ULTIMA_SENZA_SOMMA = "1.16.0";   // fin qui il file era versione e stato, e basta

struct Campagna {
    enum class Esito {
        nessuna,    // un teatro intatto: niente da dire
        stessa,     // scritta da questa versione
        continua,   // da una versione di prima, tutta
        in_parte,   // da una versione di prima, meno `lasciate` cose che qui non ci sono, o non si è sicuri
        da_parte    // non si legge: rovinata, più vecchia di PRIMA_CAMPAGNA o di una versione futura
    };
    Esito esito = Esito::nessuna;
    StatoTeatro stato;       // vuoto se è da parte
    std::string versione;    // di chi l'ha scritta; vuota se non si capisce
    int lasciate = 0;
    std::string perche;      // per la riga di diagnostica: che cosa non andava
    bool da_conservare() const { return esito == Esito::in_parte || esito == Esito::da_parte; }
};

std::string scrivi_campagna(const StatoTeatro& s, const std::string& versione, const CatalogoTeatro& c);
Campagna leggi_campagna(std::string testo, const std::string& questa_versione, const CatalogoTeatro& c);

// Una riga per la scheda degli ordini; vuota se non c'è niente da dire. `copia`: dov'è il file di prima, vuoto se non si è riusciti a copiarlo
std::string avviso_campagna(const Campagna& c, const std::string& copia);

bool leggi_file(const std::string& file, std::string& contenuto);   // falso se non si legge (o non è un file)

// La copia di un file che non si è letto per intero: «teatro_1.16.0.txt», o «teatro_illeggibile.txt», accanto. Se c'è già con lo stesso contenuto non si
// riscrive; con un contenuto diverso (un'altra guerra, della stessa versione) si aggiunge un numero: «teatro_1.16.0_2.txt». Il nome, o vuoto se non riesce
std::string conserva_campagna(const std::string& cartella, const std::string& contenuto, const std::string& versione);

}  // namespace prizrak
