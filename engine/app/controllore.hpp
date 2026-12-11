#pragma once
// Chi guarda il quadro (nodo 50; dossier 23 §1.8, §6.7, §8.1): la prima delle menti del progetto (docs/06_progetto_mondo_vivo.md §3.3). Una persona, con un quadro davanti e il suo carico:
// un'eco ignota non è un allarme, è normale. A volte ci fa caso; se ci fa caso, a volte avvisa chi ha in frequenza e lo sposta; a volte chiama i militari. Tutto con le stime del §6.7.
// Non sa chi c'è dietro l'eco: può essere il Prizrak, un eco falso, un volo col transponder rotto. Deterministico: ogni estrazione viene dal suo seme.

#include <cstdint>
#include <string>
#include <unordered_set>
#include <vector>

#include "quadro_radar.hpp"

namespace prizrak {

// Un fatto da ricordare, per il debriefing e per la radio che verrà. id_vero: chi c'era davvero dietro, che il controllore non sa
struct FattoCielo {
    enum class Tipo : std::uint8_t { notata, avviso, deviazione, chiamata, separa, rapporto, incontro, appello, tasto, caccia } tipo = Tipo::notata;
    double t = 0.0;
    std::string chi, testo;
    int id_vero = 0;
};

struct Deviazione {
    std::string nominativo;
    double verso_gradi = 30.0;   // positivo a destra
    double durata_s = 180.0;
    bool ignoto = false;         // per un'eco che non risponde: lì il controllore dice dov'è
    double eco_x = 0.0, eco_y = 0.0;
    std::string per_chi;         // per un altro volo
};

class Controllore {
public:
    Controllore(std::string nome, bool militare, std::uint64_t seme);
    // Una volta al secondo. In servizio: dalla fonte del 1972, il militare in sala solo di giorno e nei feriali: di notte chiamare costa di più
    void passo(double t, double dt, const QuadroRadar& quadro, bool militari_in_sala);

    std::vector<FattoCielo>& fatti() { return fatti_; }             // da consumare
    std::vector<Deviazione>& deviazioni() { return deviazioni_; }   // da consumare
    // Un equipaggio dice di aver visto qualcosa: lo cerca sul quadro e a volte passa la notizia ai militari. Dossier 23 §6.10
    void rapporto(double t, const std::string& chi, int id_vero);
    int separazioni() const { return separazioni_; }
    bool chiamata_arrivata(double t);                               // una chiamata ai militari che arriva adesso: 2–10 minuti dopo averci fatto caso
    int notate() const { return notate_; }
    int notate_false() const { return notate_false_; }
    int notato_prizrak() const { return notato_prizrak_; }
    // 0.102.1 (regola controllore_01021): le echi senza risposta che ha lasciato stare perché erano voli noti con la risposta persa
    int noti_senza_risposta() const { return noti_senza_risposta_; }
    std::uint64_t impronta() const;
    // 0.92 (regola qualita_092): l'attenzione (dove sta fra il settore scarico e quello carico) e la chiamata ai militari (2–10 minuti) dentro le
    // loro forbici. Di serie di linea
    void qualita(const QualitaParte& q) { qualita_ = q; }

private:
    std::string nome_;
    bool militare_;
    QualitaParte qualita_;
    std::uint64_t seme_;
    std::unordered_set<int> viste_;
    std::unordered_set<int> note_;   // 0.102.1: i voli noti con la risposta persa, contati una volta
    int noti_senza_risposta_ = 0;
    std::vector<double> chiamate_;
    std::vector<FattoCielo> fatti_;
    std::vector<Deviazione> deviazioni_;
    int notate_ = 0, notate_false_ = 0, notato_prizrak_ = 0, separazioni_ = 0;
    std::unordered_set<std::uint64_t> coppie_;   // due voli già separati: una volta sola
};

}  // namespace prizrak
