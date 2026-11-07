#pragma once
// Il corpo del pilota: quel che i g e la quota gli fanno (dossier 28). Deterministico: lo stato viene dal volo, il caso lo passa chi chiama.
// Quel che esce da qui è vista (solo disegno) e, svenuto o ipossico, comandi che non rispondono: quello è simulazione.
// Numeri veri: USAF, 4,1 g rilassato e rapido, 5,17 g graduale; tuta +1,5 g; G-LOC mai prima di 5 s, 9,65 s di media a ≥ 7 g; tempo utile di coscienza FAA.
// STIMA: la legge a ritardo, la fatica, le soglie che ne vengono (grigio da 5,6, buio da 6,5, svenimento da 7,6 g: 7 g a lungo, 9 g in nove secondi).

#include <algorithm>
#include <array>
#include <cmath>

namespace prizrak {

class Fisiologia {
public:
    void azzera() { *this = Fisiologia{}; }

    // nz in g; quota in cabina, m; ossigeno che arriva alla maschera; u in [0,1): quanto dura uno svenimento. Vero se è svenuto adesso
    bool passo(double nz, double quota_cabina, bool ossigeno, double u, double t, double dt) {
        // il sangue non scende subito: 5 s a salire, 2 a tornare
        const double tau = nz > g_ ? RISERVA_S : RITORNO_S;
        g_ += (nz - g_) * (1.0 - std::exp(-dt / tau));
        sopra_s_ = g_ > SOGLIA_MINIMA ? sopra_s_ + dt : 0.0;
        // lo sforzo costa: sopra i 5 g la soglia scende, e torna in un minuto sotto i 3
        if (g_ > 5.0) fatica_ = std::min(fatica_ + (g_ - 5.0) / 90.0 * dt, 1.5);
        else if (g_ < 3.0) fatica_ = std::max(fatica_ - dt / 60.0, 0.0);
        rosso_ += ((nz < -1.5 ? std::min((-nz - 1.5) / 1.5, 1.0) : 0.0) - rosso_) * (1.0 - std::exp(-dt / RITORNO_S));
        // l'aria
        if (ossigeno) dose_ = std::max(dose_ - dt / 15.0, 0.0);
        else if (quota_cabina < QUOTA_INNOCUA) dose_ = std::max(dose_ - dt / 60.0, 0.0);
        else dose_ = std::min(dose_ + dt / tempo_utile(quota_cabina), 1.2);

        bool appena = false;
        if (!svenuto_ && ((g_ >= 7.6 - fatica_ && sopra_s_ >= 5.0) || dose_ >= 1.0)) {
            svenuto_ = appena = true;
            per_ipossia_ = dose_ >= 1.0;
            fine_s_ = t + 10.0 + 5.0 * std::clamp(u, 0.0, 1.0);
            risveglio_ = 0.0;
        } else if (svenuto_ && t >= fine_s_ && g_ < 4.0 && dose_ < 0.8) {
            svenuto_ = false;
            risveglio_ = 1.0;
        }
        risveglio_ = std::max(risveglio_ - dt / 4.0, 0.0);
        return appena;
    }

    // Tempo utile di coscienza, s: la tabella FAA, fra un punto e l'altro in logaritmo. Sotto i 3000 m non conta
    static double tempo_utile(double z) {
        static constexpr std::array<std::array<double, 2>, 6> T{{{3000.0, 86400.0}, {4000.0, 7200.0}, {5486.0, 1500.0}, {7620.0, 240.0}, {9144.0, 90.0}, {12192.0, 17.0}}};
        if (z <= T.front()[0]) return T.front()[1];
        for (std::size_t i = 1; i < T.size(); ++i)
            if (z <= T[i][0]) {
                const double f = (z - T[i - 1][0]) / (T[i][0] - T[i - 1][0]);
                return std::exp(std::log(T[i - 1][1]) + (std::log(T[i][1]) - std::log(T[i - 1][1])) * f);
            }
        return 17.0 * std::max(0.5, 1.0 - (z - 12192.0) / 6000.0);
    }

    double g_sentiti() const { return g_; }
    double fatica() const { return fatica_; }
    double grigio() const { return std::clamp((g_ - (5.6 - fatica_)) / 0.9, 0.0, 1.0); }   // i colori se ne vanno, poi la vista si stringe
    double buio() const { return svenuto_ ? 1.0 : std::max(std::clamp((g_ - (6.5 - fatica_)) / 0.9, 0.0, 1.0), risveglio_); }   // non si vede più: si sente ancora
    double rosso() const { return rosso_; }                 // col carico negativo
    double ipossia() const { return std::clamp((dose_ - 0.25) / 0.75, 0.0, 1.0); }
    double dose_aria() const { return dose_; }
    bool svenuto() const { return svenuto_; }
    bool per_ipossia() const { return per_ipossia_; }

private:
    static constexpr double RISERVA_S = 5.0, RITORNO_S = 2.0, SOGLIA_MINIMA = 4.7, QUOTA_INNOCUA = 3000.0;
    double g_ = 1.0, fatica_ = 0.0, sopra_s_ = 0.0, rosso_ = 0.0, dose_ = 0.0, fine_s_ = 0.0, risveglio_ = 0.0;
    bool svenuto_ = false, per_ipossia_ = false;
};

}  // namespace prizrak
