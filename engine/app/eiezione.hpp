#pragma once
// L'eiezione (nodo 61; dossier 24 §B1, §B2, §P3). Il K-36DM è zero-zero: due stadi, poi il timer della vela. Traiettoria in fisica; le lesioni dalla tabella, col caso che passa chi chiama.
// Grado di verità: spinte e timer [A] FCT; resistenza e riempimento STIMA; percentuali della tabella in parte Lewis e FCT, in parte STIMA.

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace prizrak {

class Eiezione {
public:
    enum class Esito { in_corso, illeso, ferito, morto };

    // v e asse del sedile nel mondo (x est, y nord, z su); q in Pa; kmh indicati
    void parti(const std::array<double, 3>& p, const std::array<double, 3>& v, const std::array<double, 3>& asse, double q, double kmh, double nz, double rollio_rate, double suolo, double t) {
        p_ = p, v_ = v, asse_ = asse;
        q_ = q, nz_ = nz, rollio_ = rollio_rate, t0_ = t, t_ = 0.0;
        partita_ = true;
        // il timer sotto i 1500 m, dalla velocità equivalente; sopra, 4 s fissi
        static constexpr std::array<std::array<double, 2>, 5> T{{{680.0, 0.65}, {741.0, 1.0}, {926.0, 1.8}, {1111.0, 2.2}, {1278.0, 2.5}}};
        double r = 2.5;
        if (kmh <= T[0][0]) {
            r = T[0][1];
        } else {
            for (std::size_t i = 1; i < T.size(); ++i)
                if (kmh <= T[i][0]) {
                    r = T[i - 1][1] + (T[i][1] - T[i - 1][1]) * (kmh - T[i - 1][0]) / (T[i][0] - T[i - 1][0]);
                    break;
                }
        }
        if (p[2] - suolo > 1500.0) r = 4.0;
        timer_ = 0.6 + r;
    }

    // Vero se è toccato terra adesso. u: quattro numeri in [0,1)
    bool passo(double dt, double suolo, const std::array<double, 3>& u) {
        if (!partita_ || a_terra_) return false;
        const double prima = t_;
        t_ += dt;
        // i due stadi: 0,2 s fino a +18 m/s, poi 0,4 s fino ad altri +12 m/s, lungo il sedile
        const double spinta = t_ <= 0.2 ? 18.0 / 0.2 : t_ <= 0.6 ? 12.0 / 0.4 : 0.0;
        for (int i = 0; i < 3; ++i) v_[static_cast<std::size_t>(i)] += asse_[static_cast<std::size_t>(i)] * spinta * dt;
        // la vela si riempie in 1,6 s; prima il sedile e le astine
        const double f = std::clamp((t_ - timer_) / 1.6, 0.0, 1.0);
        const double cda = 0.858 + (50.0 - 0.858) * f * f, massa = t_ > timer_ + 1.0 ? 110.0 : 203.0;
        const double rho = 1.225 * std::exp(-std::max(p_[2], 0.0) / 8500.0), vel = std::sqrt(v_[0] * v_[0] + v_[1] * v_[1] + v_[2] * v_[2]);
        const double k = 0.5 * rho * cda * vel / massa;
        for (int i = 0; i < 3; ++i) v_[static_cast<std::size_t>(i)] -= v_[static_cast<std::size_t>(i)] * std::min(k * dt, 0.9);
        v_[2] -= 9.80665 * dt;
        for (int i = 0; i < 3; ++i) p_[static_cast<std::size_t>(i)] += v_[static_cast<std::size_t>(i)] * dt;
        (void)prima;
        if (margine_ < 0.0 && t_ > 0.6 && std::abs(v_[2]) < 10.0 && f > 0.5) margine_ = p_[2] - suolo;
        if (p_[2] > suolo) return false;
        p_[2] = suolo;
        a_terra_ = true;
        vz_finale_ = std::abs(v_[2]);
        // la tabella del dossier: la classe peggiore; rollio forte, una classe in meno
        const double m = margine_;
        int classe = m > 50.0 && q_ < 20000.0 && std::abs(nz_) < 3.0 ? 0 : m > 15.0 && q_ < 30000.0 ? 1 : m >= 0.0 && q_ < 58000.0 && m > 15.0 ? 2 : m >= 0.0 && q_ < 92000.0 && m > 15.0 ? 3 : m >= 0.0 ? 4 : 5;
        if (std::abs(rollio_) > 5.0 && classe < 5) ++classe;
        static constexpr std::array<double, 6> MORTE{0.01, 0.04, 0.08, 0.25, 0.60, 0.76}, FERITE{0.33, 0.35, 0.50, 0.60, 0.8, 0.9};
        classe_ = classe;
        double pm = MORTE[static_cast<std::size_t>(classe)];
        if (vz_finale_ >= 10.0) pm = std::max(pm, 0.9);     // arrivato senza vela
        if (u[2] < 0.02) pm = std::max(pm, 0.9);            // guasto del sedile: Shaw, 2%
        esito_ = u[0] < pm ? Esito::morto : u[1] < FERITE[static_cast<std::size_t>(classe)] ? Esito::ferito : Esito::illeso;
        return true;
    }

    bool partita() const { return partita_; }
    bool a_terra() const { return a_terra_; }
    const std::array<double, 3>& posizione() const { return p_; }
    const std::array<double, 3>& velocita() const { return v_; }
    double vela() const { return std::clamp((t_ - timer_) / 1.6, 0.0, 1.0); }
    double tempo() const { return t_; }
    double margine() const { return margine_; }
    double vz_finale() const { return vz_finale_; }
    int classe() const { return classe_; }
    Esito esito() const { return esito_; }
    void in_acqua(double u_ferito, double u_freddo) {   // dossier 24 §P3: +10% di ferite, +5% di morte da freddo sotto i 10 °C. Ottobre: STIMA
        if (esito_ == Esito::illeso && u_ferito < 0.10) esito_ = Esito::ferito;
        if (esito_ != Esito::morto && u_freddo < 0.05) esito_ = Esito::morto;
    }

private:
    std::array<double, 3> p_{}, v_{}, asse_{0.0, 0.0, 1.0};
    double q_ = 0.0, nz_ = 1.0, rollio_ = 0.0, t0_ = 0.0, t_ = 0.0, timer_ = 0.0, margine_ = -1.0, vz_finale_ = 0.0;
    int classe_ = 0;
    bool partita_ = false, a_terra_ = false;
    Esito esito_ = Esito::in_corso;
};

}  // namespace prizrak
