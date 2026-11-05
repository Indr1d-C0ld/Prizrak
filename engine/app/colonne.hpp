#pragma once
// Le colonne di mezzi in marcia (data/scenari/colonne_fulda.toml, tools/mezzi/colonne.py): una legge del tempo lungo la strada, finché qualcosa non le ferma.
// I reparti vengono dal catalogo; destinazioni, composizione e orari sono PROPOSTA DI GIOCO. Non sparano e non vedono: ancora bersagli e basta.

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <string>
#include <vector>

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
        int primo = 0, quanti = 0;       // i suoi mezzi in mezzi(), dalla testa
    };
    struct Mezzo {
        std::string ruolo, nome;
        int colonna = 0, posto = 0;
        double dimensione_m = 0, vx = 0, vy = 0;
        bool distrutto = false, danneggiato = false;
    };
    struct Esito {
        int mezzo;
        bool distrutto;
    };

    // Senza il file non ci sono colonne. Lancia std::runtime_error se c'è ed è sbagliato
    Colonne(const std::string& dati, const Terreno& terreno, std::uint64_t seme);

    void aggiorna(double t);                 // mette ogni mezzo dove sta a quell'ora
    std::vector<Esito> colpo(double x, double y, double z, const std::string& testata);
    const std::vector<Colonna>& colonne() const { return colonne_; }
    const std::vector<Mezzo>& mezzi() const { return mezzi_; }
    const std::vector<Istanza>& istanze() const { return istanze_; }
    std::uint64_t impronta() const;          // 0 finché nessuna è stata colpita: da sole non cambiano il volo

private:
    const Terreno& terreno_;
    std::map<std::string, std::unique_ptr<Modello>> modelli_;
    std::vector<Colonna> colonne_;
    std::vector<Mezzo> mezzi_;
    std::vector<Istanza> istanze_;
    TabelleDanni danni_;
    std::uint64_t seme_ = 0;
    int colpi_ = 0;
    double t_ = 0;
};

}  // namespace prizrak
