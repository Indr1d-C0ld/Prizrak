#pragma once
// Il bilancio termico delle superfici (dossier 07 §6.2 e §6.3): ogni classe di materiale si integra per quattro giorni a passi di un minuto, e si tiene l'ultimo giorno ogni dieci minuti.
// Il crossover non è scritto da nessuna parte: viene da sé dalle curve (§6.7). Modello [B] del dossier, 1D, a cielo sereno: il meteo in volo non c'è ancora.

#include <array>
#include <cmath>
#include <numbers>

#include "sole.hpp"

namespace prizrak {

class ModelloTermico {
public:
    enum Materiale : int { erba, suolo_secco, asfalto, cemento, acqua, corazza, lamiera, N };
    struct Clima {
        double t_min = 6.4, t_max = 12.5, umidita = 0.86, vento = 3.4;   // °C, 0–1, m/s: Fulda in ottobre (dossier 07 §2.2)
        double copertura = 0.0;   // 0–1: taglia il Sole di giorno e il raffreddamento di notte (§6.2), e l'aria cambia meno (§6.5: da 13 a 5 K)
    };

    void calcola(int giorno_anno, double lat, double lon, const Clima& c) {
        clima_ = c;
        constexpr double DT = 60.0;
        constexpr int STRATI = 12, PASSI_GIORNO = 1440, GIORNI = 4;
        constexpr double SPESSORE = 0.03;
        struct Solido { double alfa, eps, k, rho, c; };
        const Solido SOLIDI[3] = {{0.75, 0.92, 0.3, 1600.0, 800.0}, {0.90, 0.95, 0.75, 2300.0, 920.0}, {0.65, 0.92, 1.4, 2300.0, 880.0}};
        const double media = (c.t_min + c.t_max) / 2.0;
        std::array<std::array<double, STRATI>, 3> strati{};
        for (auto& s : strati) s.fill(media + K0);
        double t_erba = media + K0, t_acqua = media + K0, t_corazza = media + K0, t_lamiera = media + K0, t_sotto = media + K0;
        const double h = 5.7 + 3.8 * c.vento;
        for (int g = 0; g < GIORNI; ++g)
            for (int n = 0; n < PASSI_GIORNO; ++n) {
                const double ora = n * DT / 3600.0;
                const double ta = aria(ora) + K0;
                const double ss = std::sin(posizione_sole(giorno_anno + g - GIORNI + 1, ora, lat, lon).el_gradi * std::numbers::pi / 180.0);
                const double sole = (ss > 0.01 ? 1098.0 * ss * std::exp(-0.057 / ss) : 0.0) * (1.0 - 0.75 * std::pow(c.copertura, 3.4));   // Haurwitz, Kasten e Czeplak
                const double e = c.umidita * saturazione(ta - K0);
                const double cielo = std::min(1.24 * std::pow(e / ta, 1.0 / 7.0) * (1.0 + 0.22 * c.copertura * c.copertura), 1.0) * SIGMA * ta * ta * ta * ta;   // Brutsaert, Bolz
                const auto netta = [&](double t, double al, double ep) { return al * sole + ep * cielo - ep * SIGMA * t * t * t * t; };
                // i solidi: l'equazione del calore in uno strato
                for (int m = 0; m < 3; ++m) {
                    const Solido& q = SOLIDI[m];
                    auto& s = strati[static_cast<std::size_t>(m)];
                    auto nuovo = s;
                    const double a = q.k / (q.rho * q.c), r = a * DT / (SPESSORE * SPESSORE);
                    const double flusso = netta(s[0], q.alfa, q.eps) - h * (s[0] - ta) - q.k * (s[0] - s[1]) / SPESSORE;
                    nuovo[0] = s[0] + flusso * DT / (q.rho * q.c * SPESSORE / 2.0);
                    for (int i = 1; i + 1 < STRATI; ++i) nuovo[static_cast<std::size_t>(i)] = s[static_cast<std::size_t>(i)] + r * (s[static_cast<std::size_t>(i - 1)] - 2.0 * s[static_cast<std::size_t>(i)] + s[static_cast<std::size_t>(i + 1)]);
                    s = nuovo;
                }
                // l'erba: poca capacità, evapora di giorno, e scambia col suolo sotto (STIME [B] del dossier)
                {
                    const double rn = netta(t_erba, 0.78, 0.975);
                    const double le = rn > 0.0 ? 0.75 * rn : 0.0;
                    t_erba += (rn - le - h * (t_erba - ta) - 5.0 * (t_erba - t_sotto)) * DT / 2.0e4;
                    t_sotto += (t_erba - t_sotto) * DT / (6.0 * 3600.0);
                }
                // l'acqua: uno strato rimescolato, con l'evaporazione di massa
                {
                    const double qs = 0.622 * saturazione(t_acqua - K0) / 1013.0, qa = 0.622 * e / 1013.0;
                    const double le = 1.2 * 2.5e6 * 1.3e-3 * c.vento * (qs - qa);
                    t_acqua += (netta(t_acqua, 0.94, 0.98) - h * (t_acqua - ta) - le) * DT / (1000.0 * 4186.0 * 2.0);
                }
                // i metalli: un nodo solo. La lamiera scambia anche sotto, la corazza no
                t_corazza += (netta(t_corazza, 0.85, 0.90) - h * (t_corazza - ta)) * DT / (7850.0 * 490.0 * 0.025);
                t_lamiera += (netta(t_lamiera, 0.85, 0.90) - 2.0 * h * (t_lamiera - ta)) * DT / (7850.0 * 490.0 * 0.002);
                if (g == GIORNI - 1 && n % 10 == 0) {
                    auto& r = tavola_[static_cast<std::size_t>(n / 10)];
                    r[erba] = t_erba - K0, r[suolo_secco] = strati[0][0] - K0, r[asfalto] = strati[1][0] - K0, r[cemento] = strati[2][0] - K0;
                    r[acqua] = t_acqua - K0, r[corazza] = t_corazza - K0, r[lamiera] = t_lamiera - K0;
                }
            }
    }

    double temperatura(Materiale m, double ora) const {
        const double q = std::fmod(std::fmod(ora, 24.0) + 24.0, 24.0) * 6.0;
        const int i = static_cast<int>(q);
        const auto& a = tavola_[static_cast<std::size_t>(i % 144)];
        const auto& b = tavola_[static_cast<std::size_t>((i + 1) % 144)];
        return a[m] + (b[m] - a[m]) * (q - i);
    }
    // massima alle 14:30, minima alle 02:30 (STIMA)
    double aria(double ora) const {
        return (clima_.t_min + clima_.t_max) / 2.0 + (clima_.t_max - clima_.t_min) / 2.0 * (1.0 - 0.62 * clima_.copertura) * std::cos(2.0 * std::numbers::pi * (ora - 14.5) / 24.0);
    }
    // quanto è freddo il cielo sereno, come temperatura efficace (dossier 07 §6.5: 20–30 K sotto l'aria)
    double cielo(double ora) const {
        const double ta = aria(ora) + K0, ep = std::min(1.24 * std::pow(clima_.umidita * saturazione(ta - K0) / ta, 1.0 / 7.0) * (1.0 + 0.22 * clima_.copertura * clima_.copertura), 1.0);
        return ta * std::pow(ep, 0.25) - K0;
    }

private:
    static constexpr double K0 = 273.15, SIGMA = 5.670e-8;
    static double saturazione(double gradi) { return 6.11 * std::exp(17.27 * gradi / (gradi + 237.3)); }   // hPa
    Clima clima_;
    std::array<std::array<double, N>, 144> tavola_{};
};

}  // namespace prizrak
