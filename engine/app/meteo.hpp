#pragma once
// Il tempo del teatro (dossier 07 §3): un solo stato fisico, da cui viene tutto il resto. Regimi sinottici che si succedono con durate casuali, tarati sulle frequenze di ERA5 a Fulda
// (dossier 07 §2.2), da data/scenari/meteo.toml. Dipende solo dal giorno, dall'ora e dal seme: un volo si rivede col suo tempo, e due sortite alla stessa ora trovano lo stesso cielo.
// Non c'è ancora la geografia dei fronti: lo stato vale per tutto il teatro.

#include <array>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "grafica/resa_terreno.hpp"

namespace prizrak {

// Una cella temporalesca (dossier 07 §3.7): nasce, va col vento di 3 km, muore. Il raggio è quello del nucleo di pioggia
struct CellaMeteo {
    double x0 = 0, y0 = 0, nascita_h = 0, vita_h = 0.75, raggio_m = 5000, base_m = 1000, cima_m = 10000, dbz = 50, ve = 0, vn = 0;
    double vive(double h) const {   // da 0 a 1 e di nuovo a 0: una campana, nella sua vita
        const double f = (h - nascita_h) / vita_h;
        return f <= 0.0 || f >= 1.0 ? 0.0 : std::sin(3.141592653589793 * f);
    }
    double x(double h) const { return x0 + ve * (h - nascita_h) * 3600.0; }
    double y(double h) const { return y0 + vn * (h - nascita_h) * 3600.0; }
};

struct StatoMeteo {
    std::string regime;
    std::vector<StratoNube> strati;
    double visibilita_m = 45000.0, pioggia_mm_h = 0.0, vento_m_s = 4.0;
    bool nebbia = false;
    bool vento_medio = true;   // falso: il regime ha le raffiche, ma l'aria non si sposta
    double vento_da_gradi = 270.0, umidita_quota = 0.3, tempo_h = 0.0, getto_m_s = 25.0, getto_m = 10500.0, giro_gradi = 30.0;
    std::vector<CellaMeteo> celle;
    // Il vento a quella quota sul suolo: verso est e verso nord, m/s
    std::array<double, 2> vento_a(double h_suolo) const;
    // La pioggia in un punto, mm/h, e la riflettività in dBZ a quella quota: le chiazze dello strato, più le celle. Marshall-Palmer, Z = 200 R^1,6
    double pioggia_a(double x, double y) const;
    double dbz_a(double x, double y, double z) const;
    // Quale cella copre quel punto: nullptr se nessuna
    const CellaMeteo* cella_a(double x, double y, double z) const;
    double copertura() const {   // la frazione di cielo coperta, dagli strati insieme
        double libero = 1.0;
        for (const auto& s : strati) libero *= 1.0 - s.copertura;
        return 1.0 - libero;
    }
};

// La nebbia di radiazione sta nelle valli, a banchi (dossier 07 §3.4). C'è la nebbia nel teatro: c'è anche lì? Dipende dal giorno, dal posto e da quanto è basso. Lo stato resta uno solo: questa è la sua geografia, per ora per chi deve sapere se in un aeroporto si atterra. STIMA
bool nebbia_locale(int giorno_anno, double x, double y, double z_suolo);
// La temperatura media in aria, °C: Meiningen 1981–1990, fra gennaio e luglio secondo il giorno dell'anno (dossier 07 §2.6)
double temperatura_aria(int giorno_anno, double z_m);
// Il criterio di Schmidt-Appleman (dossier 07 §4.1): se a quella temperatura, quota e umidità sull'acqua (da 0 a 1) un motore con quel rendimento lascia la scia
bool scia_si_forma(double t_c, double z_m, double umidita, double eta);
// L'estinzione a 1,06 µm, 1/km, dalla visibilità: Kruse modificata da Kim (dossier 07 §7.1)
double estinzione_laser_km(double visibilita_km);

class Meteo {
public:
    static Meteo carica(const std::string& percorso);   // lancia std::runtime_error se il file è sbagliato; senza file, sempre sereno
    // col_vento (regola correzioni_0731): le nubi vanno col vento a metà dello strato, nella sua direzione. Spento: tre volte il vento al suolo, sempre verso ovest, come fino alla 0.73.0
    StatoMeteo a(int giorno_anno, double ora, bool col_vento = true) const;
    StatoMeteo fisso(const std::string& regime) const;  // il regime a metà della sua vita, sempre uguale e fermo: senza celle e con le nubi immobili, come fino alla 0.73.0
    // il regime a metà della sua vita per le missioni che lo fissano, ma l'orologio va (0.73.1): le nubi vanno col vento, e le celle del regime nascono e muoiono come nel tempo del teatro
    StatoMeteo fisso(const std::string& regime, int giorno_anno, double ora) const;
    bool ha_regime(const std::string& nome) const;
    std::vector<std::string> nomi_regimi() const;   // nell'ordine del file: per l'editor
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
        Coppia visibilita, pioggia, vento, vento_da, celle_ora;
        double umidita_quota = 0.3;
        bool vento_medio = true;
        double pioggia_ore = 1.0;   // in quante ore piove, per la pioviggine a tratti
    };
    struct Tratto {
        double inizio_h = 0.0, fine_h = 0.0;
        int regime = 0;
    };
    StatoMeteo stato(const Regime& r, double f, double ora_giorno, double tempo_h, bool col_vento) const;
    void aggiungi_celle(StatoMeteo& s, const Regime& r, double f, int giorno_anno, double tempo_h) const;
    std::vector<Regime> regimi_;
    std::vector<Tratto> tratti_;
    double suolo_m_ = 350.0, nebbia_m_ = 6000.0, nebbia_cima_m_ = 120.0;
    double getto_m_s_ = 25.0, getto_m_ = 10500.0, giro_gradi_ = 30.0;
    std::uint64_t seme_ = 1986;
};

}  // namespace prizrak
