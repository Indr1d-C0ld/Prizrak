#pragma once
// Il tempo del teatro (dossier 07 §3): un solo stato fisico, da cui viene tutto il resto. Regimi sinottici che si succedono con durate casuali, tarati sulle frequenze di ERA5 a Fulda
// (dossier 07 §2.2), da data/scenari/meteo.toml. Dipende solo dal giorno, dall'ora e dal seme: un volo si rivede col suo tempo, e due sortite alla stessa ora trovano lo stesso cielo.
// Non c'è ancora la geografia dei fronti: lo stato vale per tutto il teatro.

#include <array>
#include <cstdint>
#include <string>
#include <vector>

#include "grafica/resa_terreno.hpp"

namespace prizrak {

struct StatoMeteo {
    std::string regime;
    std::vector<StratoNube> strati;
    double visibilita_m = 45000.0, pioggia_mm_h = 0.0, vento_m_s = 4.0;
    bool nebbia = false;
    double copertura() const {   // la frazione di cielo coperta, dagli strati insieme
        double libero = 1.0;
        for (const auto& s : strati) libero *= 1.0 - s.copertura;
        return 1.0 - libero;
    }
};

class Meteo {
public:
    static Meteo carica(const std::string& percorso);   // lancia std::runtime_error se il file è sbagliato; senza file, sempre sereno
    StatoMeteo a(int giorno_anno, double ora) const;
    StatoMeteo fisso(const std::string& regime) const;  // il regime a metà della sua vita, sempre uguale: per le missioni che lo fissano
    bool ha_regime(const std::string& nome) const;
    // la previsione del briefing (dossier 07 §3.8): lo stato vero, con l'errore d'epoca a 6 ore. Una riga
    std::string previsione(int giorno_anno, double ora, const StatoMeteo& vero) const;

private:
    struct Coppia {
        double da = 0.0, a = 0.0;
        double at(double f) const { return da + (a - da) * f; }
    };
    struct Strato {
        Coppia base, cima, copertura;
        double scala = 5000.0;
    };
    struct Regime {
        std::string nome;
        double durata_h = 24.0;
        bool generato = true, nebbia_notte = false;
        std::vector<int> dopo;
        std::vector<double> pesi;
        std::vector<std::string> nomi_dopo;
        std::vector<Strato> strati;
        Coppia visibilita, pioggia, vento;
        double pioggia_ore = 1.0;   // in quante ore piove, per la pioviggine a tratti
    };
    struct Tratto {
        double inizio_h = 0.0, fine_h = 0.0;
        int regime = 0;
    };
    StatoMeteo stato(const Regime& r, double f, double ora_giorno, double tempo_h) const;
    std::vector<Regime> regimi_;
    std::vector<Tratto> tratti_;
    double suolo_m_ = 350.0, nebbia_m_ = 6000.0, nebbia_cima_m_ = 120.0;
    std::uint64_t seme_ = 1986;
};

}  // namespace prizrak
