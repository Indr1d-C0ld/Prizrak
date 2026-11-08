#pragma once
// Il mondo fuori dai bersagli: abitati, oggetti singoli e strade di tutto il teatro (data/mondo, da tools/mondo/genera.py). Sono solo da vedere: niente qui entra nella
// simulazione, che resta deterministica senza. Ciò che è alto 25 m o più sta anche in data/mondo/ostacoli.bin, e quello lo legge Luoghi.
// Le case si generano quando servono, un blocco alla volta, con un seme per cella: il mondo è uguale a ogni partita (dossier 15 §16.1).

#include <array>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "grafica/modello.hpp"
#include "grafica/resa_terreno.hpp"

namespace prizrak {

class Terreno;
class Camera;

class Popolamento {
public:
    // Senza data/mondo/mondo.bin il mondo è vuoto; lancia std::runtime_error se il file è sbagliato
    static std::shared_ptr<Popolamento> carica(const std::string& dati, const Terreno& terreno);

    // Quel che si vede da questa camera in questa foschia: tre liste, che si riusano da un fotogramma all'altro
    struct Scena {
        std::vector<Istanza> modelli, vicini;   // vicini: i pochi con l'ombra
        std::vector<PuntinoMondo> puntini;
        std::vector<PezzoStrada> strade;
        std::vector<LucePunto> luci;   // fari e fanali di chi è vicino
    };
    // Quel che è danneggiato in questo volo: per blocco e per corpo. 1 lieve, 2 grave, 3 crollato. Sta nel volo, non qui: il mondo è di tutti i voli
    using Danni = std::unordered_map<std::uint32_t, std::unordered_map<std::uint32_t, std::uint8_t>>;
    // Il traffico (data/mondo/traffico.toml): una legge del tempo lungo ogni strada, senza stato. fattore: quanti ce ne sono ora rispetto all'ora di punta. morti: chi è stato colpito
    struct Traffico {
        double t_s = 0.0, fattore = 0.0, fattore_treni = 0.0;
        const std::unordered_set<std::uint64_t>* morti = nullptr;
        bool luci = false;
        const std::vector<std::array<float, 2>>* interruzioni = nullptr;   // strade interrotte: il traffico lì non passa, e devia
    };
    // cadute: chi sta venendo giù in questo momento, da 0 a 1; la chiave è blocco << 32 | indice
    using Cadute = std::unordered_map<std::uint64_t, float>;
    void raccogli(const Camera& cam, double visibilita, double temperatura, const Danni* danni, const Traffico* traffico, const Cadute* cadute, Scena& s);
    struct Veicolo {
        std::uint64_t id = 0;
        float x = 0, y = 0, z = 0, prua = 0;
        const Modello* modello = nullptr;
        const std::string* file = nullptr;
        float alto = 0, largo = 0;
    };
    void veicoli_vicini(double x, double y, double raggio, const Traffico& tr, std::vector<Veicolo>& fuori);
    const Modello* modello_di(const std::string& parte) const;   // il primo che ha quelle parole nel nome del file

    // I corpi attorno a un punto, con un numero che li distingue e resta uguale da un volo all'altro
    struct CorpoVicino {
        std::uint32_t blocco = 0, indice = 0;
        float x = 0, y = 0, z = 0;
        const Modello* modello = nullptr;
        const std::string* file = nullptr;   // il modello sotto data/modelli, senza .toml
        float alto = 0, largo = 0;
        float prua = 0;
    };
    void corpi_vicini(double x, double y, double raggio, std::vector<CorpoVicino>& fuori);
    bool corpo(std::uint32_t blocco, std::uint32_t indice, CorpoVicino& c);   // falso se non c'è
    // Il primo corpo con dei muri che contiene quel punto: per la bomba che ci entra. Falso se è aria
    bool dentro_un_corpo(double x, double y, double z, const Danni* danni);
    // Il primo corpo con dei muri che il segmento a → b tocca (0.73): la frazione del segmento, la faccia (il tetto o una parete) e la base del corpo.
    // Le stesse scatole di dentro_un_corpo, con il tetto all'85% dell'altezza. Falso se il segmento non tocca niente
    struct UrtoCorpo {
        double f = 1.0, base = 0.0;
        bool tetto = true;
    };
    bool urto_corpo(const std::array<double, 3>& a, const std::array<double, 3>& b, const Danni* danni, UrtoCorpo& u);
    // Quanti modelli e fin dove, dalle opzioni: 1 è il di serie. Solo il disegno
    void dettaglio(double f) { dettaglio_ = f; }
    // Una strada entro quei metri: la sua larghezza, 0 se non ce n'è
    float strada_vicina(double x, double y, double metri);

    // Per le prove e per chi disegna carte: quanto c'è
    std::size_t quanti_punti() const { return n_punti_; }
    std::size_t quante_celle() const { return n_celle_; }
    std::size_t quanti_pezzi_di_strada() const { return n_pezzi_; }
    std::size_t quanti_modelli() const { return modelli_.size(); }
    // Le cose di un blocco, generate dal suo seme: la prova del determinismo le confronta
    struct Cosa {
        std::uint16_t modello = 0;
        std::uint8_t prua = 0;
        float x = 0, y = 0, z = 0;
    };
    const std::vector<Cosa>& cose_del_blocco(int bc, int br);
    int blocchi_c() const { return bc_; }
    int blocchi_r() const { return br_; }
    const std::string& nome_modello(std::uint16_t i) const { return modelli_[i].nome; }

private:
    struct Pezzo {
        float ax, ay, bx, by;
        float az, bz;
        std::uint8_t genere;   // col 16 se sta nella RDT
        std::uint32_t linea;
        float s0;              // i metri fatti dall'inizio della linea
    };
    struct Blocco {
        std::vector<std::uint32_t> celle;
        std::vector<Cosa> punti;      // fissi, dal file; la quota al primo uso
        std::vector<Cosa> generate;   // dalle celle, al primo uso
        std::vector<Pezzo> strade;
        float altezza = 0.0f;         // la più alta dei punti fissi
        bool quote = false, fatte = false;
        std::uint32_t usato = 0;
    };
    struct ModelloMondo {
        std::string nome;
        std::unique_ptr<Modello> pieno, medio, basso;
        float raggio = 0.0f, altezza = 0.0f, largo = 0.0f;   // largo: l'ingombro in pianta dal centro, per la macchiolina
        std::uint8_t colore = 0;
        bool fisso = false;
    };
    struct Flusso {
        int genere = 0;
        bool rdt = false;
        double v = 20.0, passo_m = 1000.0;
        int vagoni = 0;
        std::uint16_t vagone = 0;
        std::vector<std::pair<std::uint16_t, double>> voci;
        double totale = 0.0;
    };
    // chi sta su quel pezzo di strada, in quell'istante; fn(id, modello, x, y, z, prua in gradi)
    template <typename F>
    void veicoli_del_pezzo(const Pezzo& z, double t_s, double fattore, double fattore_treni, F&& fn) const;
    struct Ricetta {
        int posti = 0;
        double pieno = 0.0;
        std::vector<std::pair<std::uint16_t, double>> voci;
        double totale = 0.0;
    };
    Blocco* blocco(int bc, int br) { return bc < 0 || br < 0 || bc >= bc_ || br >= br_ ? nullptr : &blocchi_[static_cast<std::size_t>(br) * bc_ + bc]; }
    void prepara_punti(Blocco& b);
    void genera_celle(Blocco& b);
    float quota_sotto(double x, double y, double raggio) const;

    const Terreno* t_ = nullptr;
    std::vector<ModelloMondo> modelli_;
    std::vector<Blocco> blocchi_;
    double dettaglio_ = 1.0;
    std::vector<Ricetta> ricette_;
    std::vector<Flusso> flussi_;
    std::vector<int> ordine_;
    std::vector<std::pair<double, int>> vicini_;
    int bc_ = 0, br_ = 0;
    double x0_ = 0, y0_ = 0, lato_ = 90.0;
    std::size_t n_punti_ = 0, n_celle_ = 0, n_pezzi_ = 0;
    std::uint32_t giro_ = 0;
    int generati_ = 0;
};

}  // namespace prizrak
