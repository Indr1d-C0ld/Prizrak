#pragma once
// La guida per atterrare (nodo 60; dossier 25 §E1, §E2, §E7, §P6). Pura geometria: dove sei rispetto a una pista, il sentiero da 2°40′, il localizzatore, i marker a 4000 e 1050 m
// e la korobochka. La stazione PRMG è solo ricezione: la distanza non si misura, è quella dell'inerziale (dossier 25 §E7).

#include <algorithm>
#include <array>
#include <cmath>
#include <string>

namespace prizrak {

struct PistaGuida {
    std::string nome;
    double x = 0.0, y = 0.0, z = 0.0, prua = 0.0, lunghezza = 2500.0;   // il centro della pista
    bool prmg = false;      // barre sull'HUD: solo sulle basi del Patto. Altrove la vista e il cerchio di direzione
    bool nostra = false;    // la Sosna
    bool amica = false;     // del Patto
};

struct LetturaGuida {
    double lungo = 0.0, lato = 0.0, quota = 0.0;   // dalla soglia: metri prima di arrivarci, a destra, sopra
    double course = 0.0, sentiero = 0.0;           // gradi: positivo, sei a destra; positivo, sei alto
    int marker = 0;                                // 1 esterno, 2 interno
};

class GuidaAtterraggio {
public:
    static constexpr double SENTIERO = 2.0 + 40.0 / 60.0, SOGLIA_M = 15.0;
    enum class Fase { spenta, virata1, virata2, virata3, virata4, finale };

    void spegni() { fase_ = Fase::spenta, agganciata_ = false; }
    void scegli(const PistaGuida& p, double x, double y) {
        p_ = p;
        agganciata_ = false;
        const LetturaGuida l = leggi(x, y, p.z);
        if (l.lungo > 0.0 && std::abs(l.lato) < 4000.0) fase_ = l.lungo > 12000.0 ? Fase::virata4 : Fase::finale;
        else if (l.lungo > 0.0) fase_ = Fase::virata3;
        else fase_ = Fase::virata2;
    }
    Fase fase() const { return fase_; }
    bool accesa() const { return fase_ != Fase::spenta; }
    const PistaGuida& pista() const { return p_; }
    bool agganciata() const { return agganciata_; }

    LetturaGuida leggi(double x, double y, double z) const {
        const double g = std::acos(-1.0) / 180.0, ux = std::sin(p_.prua * g), uy = std::cos(p_.prua * g);
        const double sx = p_.x - ux * p_.lunghezza / 2.0, sy = p_.y - uy * p_.lunghezza / 2.0;
        LetturaGuida l;
        l.lungo = -((x - sx) * ux + (y - sy) * uy);
        l.lato = (x - sx) * uy - (y - sy) * ux;
        l.quota = z - p_.z;
        // il localizzatore sta in fondo alla pista; il sentiero passa a 15 m sopra la soglia
        l.course = std::atan2(l.lato, l.lungo + p_.lunghezza) / g;
        l.sentiero = std::atan2(l.quota - SOGLIA_M, std::max(l.lungo, 1.0)) / g - SENTIERO;
        if (std::abs(l.lungo - 4000.0) < 150.0 && std::abs(l.lato) < 500.0) l.marker = 1;
        if (std::abs(l.lungo - 1050.0) < 100.0 && std::abs(l.lato) < 500.0) l.marker = 2;
        return l;
    }

    // Il punto della korobochka verso cui andare: lungo e di lato dalla soglia. 7 km di larghezza, 12 km di finale da 600 m, 5 km oltre la pista (dossier 25 §E2; larghezza STIMA)
    std::array<double, 2> punto_mondo(Fase f) const {
        const double g = std::acos(-1.0) / 180.0, ux = std::sin(p_.prua * g), uy = std::cos(p_.prua * g);
        const double sx = p_.x - ux * p_.lunghezza / 2.0, sy = p_.y - uy * p_.lunghezza / 2.0;
        double a = 12000.0, b = 0.0;
        switch (f) {
            case Fase::virata1: a = -(p_.lunghezza + 5000.0), b = 0.0; break;
            case Fase::virata2: a = -(p_.lunghezza + 5000.0), b = -7000.0; break;
            case Fase::virata3: a = 12000.0, b = -7000.0; break;
            case Fase::virata4: a = 12000.0, b = 0.0; break;
            default: a = 0.0, b = 0.0; break;
        }
        return {sx - ux * a + uy * b, sy - uy * a - ux * b};
    }

    // Un passo: la fase avanza quando ci sei; il PRMG si aggancia dentro la sua finestra: fra 8,3 e 35 km, ±1,5 km, sotto i 1130 m, prua ±60° (MiG-29 [M])
    void passo(double x, double y, double z, double prua, bool in_aria) {
        if (fase_ == Fase::spenta) return;
        const LetturaGuida l = leggi(x, y, z);
        if (fase_ != Fase::finale) {
            const auto q = punto_mondo(fase_);
            if (std::hypot(q[0] - x, q[1] - y) < 2000.0) fase_ = fase_ == Fase::virata1 ? Fase::virata2 : fase_ == Fase::virata2 ? Fase::virata3 : fase_ == Fase::virata3 ? Fase::virata4 : Fase::finale;
        } else if (in_aria && l.lungo < -p_.lunghezza) {
            // passato oltre: si riattacca, e si rifà il giro
            fase_ = Fase::virata1;
            agganciata_ = false;
        }
        const double scarto_prua = std::abs(std::remainder(prua - p_.prua, 360.0));
        if (!p_.prmg) {
            agganciata_ = false;
        } else if (!agganciata_) {
            agganciata_ = fase_ == Fase::finale && l.lungo > 300.0 && l.lungo <= 35000.0 && std::abs(l.lato) <= 1500.0 && l.quota <= 1130.0 && scarto_prua <= 60.0;
        } else if (l.lungo < -200.0 || scarto_prua > 90.0 || std::abs(l.course) > 12.0) {
            agganciata_ = false;
        }
    }

private:
    PistaGuida p_;
    Fase fase_ = Fase::spenta;
    bool agganciata_ = false;
};

// Le velocità per massa, km/h indicati: finale, soglia, contatto (dossier 25 §E3)
inline std::array<double, 3> velocita_atterraggio(double massa, double superficie) {
    const auto v = [&](double cl) { return std::sqrt(2.0 * massa * 9.80665 / (1.225 * superficie * cl)) * 3.6; };
    return {v(0.60), v(0.66), v(0.75)};
}

}  // namespace prizrak
