#pragma once
// Le colonne di mezzi in marcia (data/scenari/colonne_fulda.toml, tools/mezzi/colonne.py): una legge del tempo lungo la strada, finché qualcosa non le ferma.
// I reparti vengono dal catalogo; destinazioni, composizione e orari sono PROPOSTA DI GIOCO. Non sparano; guardano il cielo con DifesaAerea::osserva_colonne.

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "danni_mondo.hpp"
#include "grafica/modello.hpp"
#include "nucleo/armi.hpp"

namespace prizrak {

class Terreno;

class Colonne {
public:
    struct Colonna {
        std::string nome, fazione;
        double partenza_s = 0, v_m_s = 0, intervallo_m = 0;
        std::vector<std::array<double, 2>> punti;
        std::vector<double> lungo;       // la strada fatta a ogni punto
        double ferma_a_m = -1.0;         // la testa, se si è fermata
        double blocco_m = 1e18;          // dove la strada è interrotta: un ponte
        int primo = 0, quanti = 0;       // i suoi mezzi in mezzi(), dalla testa
    };
    struct Mezzo {
        std::string ruolo, nome, modello;   // modello: il file, come lo scrive la colonna (1.16.1, per app/campagna.hpp)
        int colonna = 0, posto = 0;
        double dimensione_m = 0, vx = 0, vy = 0;
        bool distrutto = false, danneggiato = false;
        std::vector<StatoComponente> componenti;   // dal nodo 74
        bool immobilizzato = false;                // 0.82 (D37): fermo o senza armi per un colpo leggero alle parti esterne, ma intero: non è un relitto
    };
    struct Esito {
        int mezzo;
        bool distrutto;
        bool fuoco = false, munizioni = false;   // dal nodo 74: il carburante acceso, le munizioni colpite
        bool immobilizzato = false;              // 0.82 (D37)
    };

    // Senza il file non ci sono colonne. Lancia std::runtime_error se c'è ed è sbagliato
    Colonne(const std::string& dati, const Terreno& terreno, std::uint64_t seme);

    void aggiorna(double t);                 // mette ogni mezzo dove sta a quell'ora
    // lo stato del teatro: un mezzo perso prima di questo volo, una colonna ferma, le ore già passate dall'inizio
    void segna_distrutto(int mezzo);
    void ferma(int colonna);
    void imposta_ritardo(double s) { ritardo_s_ = s; aggiorna(0.0); }
    void blocca(double x, double y);   // un ponte fuori uso lì: chi non l'ha ancora passato si ferma lì
    bool bloccata(int colonna, double t) const;
    double ore_perse(int colonna, double t) const;   // ferma: quanto è indietro rispetto a dove sarebbe
    void ritarda(int colonna, double s) { colonne_[static_cast<std::size_t>(colonna)].partenza_s += s; }
    double fatta_m(int colonna, double t) const;                // la strada fatta dalla testa, al tempo t del volo
    std::array<double, 2> testa(int colonna, double t) const;   // dove sta la testa
    std::vector<Esito> colpo(double x, double y, double z, const std::string& testata);
    // Con la carica e le classi, come tutto il mondo
    std::vector<Esito> colpo(double x, double y, double z, const std::string& testata, double W_kg, const DanniCorpi& classi, const std::vector<Schermo>& schermi);
    // Dal nodo 74 (regola effetti_074): la testata intera, con le schegge sulla sagoma a componenti del ruolo
    std::vector<Esito> colpo(const ScoppioSchegge& s, const DanniCorpi& classi, const std::vector<Schermo>& schermi, const Sagome& sagome);
    // Macerie o un cratere su una strada: chi non è ancora passato si ferma lì, se la strada è la sua, entro quei metri
    void interrompi(double x, double y, double metri);
    const std::vector<Colonna>& colonne() const { return colonne_; }
    const std::vector<Mezzo>& mezzi() const { return mezzi_; }
    const std::vector<Istanza>& istanze() const { return istanze_; }
    std::uint64_t impronta() const;          // 0 finché nessuna è stata colpita: da sole non cambiano il volo
    // 0.82 (D37, regola nato_082): un corazzato (carro, cingolato) messo fuori uso solo nei componenti (cingoli, ottiche, armi) da una testata
    // più piccola di questo calibro è IMMOBILIZZATO, non relitto: resta dov'è, intero, e la sua colonna si ferma. Un colpo più grosso, il soffio
    // o la perdita del mezzo (equipaggio, munizioni) fanno il relitto come prima. 0: spento, come alla 0.81
    void calibro_leggero(double m) { calibro_leggero_m_ = m; }
    int immobilizzati() const;

private:
    const Terreno& terreno_;
    std::map<std::string, std::unique_ptr<Modello>> modelli_;
    std::vector<Colonna> colonne_;
    std::vector<Mezzo> mezzi_;
    std::vector<Istanza> istanze_;
    TabelleDanni danni_;
    std::uint64_t seme_ = 0;
    int colpi_ = 0;
    double t_ = 0, ritardo_s_ = 0;
    double calibro_leggero_m_ = 0.0;
};

}  // namespace prizrak
