#include "grafica/effetti.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace prizrak {

double Effetti::caso() {
    std::uint64_t z = seme_ + ++n_ * 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

void Effetti::esplosione(double x, double y, double z, double raggio, bool a_terra) {
    // la palla di fuoco: un nucleo e qualche lobo che si allargano in mezzo secondo e scorrono lungo la rampa
    for (int i = 0; i < 7; ++i) {
        const double a = caso() * 2.0 * std::numbers::pi, e = (caso() - 0.3) * 1.2, v = raggio * (i == 0 ? 0.0 : 1.2 + caso());
        Particella p;
        p.tipo = TipoParticella::fuoco;
        p.x = x;
        p.y = y;
        p.z = z + (a_terra ? raggio * 0.3 : 0.0);
        p.vx = v * std::cos(a) * std::cos(e);
        p.vy = v * std::sin(a) * std::cos(e);
        p.vz = v * std::sin(e) + (a_terra ? raggio * 0.6 : 0.0);
        p.durata = 0.6 + 0.5 * caso();
        p.r0 = raggio * (i == 0 ? 0.6 : 0.35);
        p.r1 = raggio * (i == 0 ? 1.1 : 0.7);
        p_.push_back(p);
    }
    // il fumo: grigio scuro, sale e si allarga per mezzo minuto (a terra anche polvere e terra sollevate)
    const int n = a_terra ? 9 : 5;
    for (int i = 0; i < n; ++i) {
        Particella p;
        p.tipo = TipoParticella::fumo;
        p.x = x + (caso() - 0.5) * raggio;
        p.y = y + (caso() - 0.5) * raggio;
        p.z = z + caso() * raggio * (a_terra ? 1.2 : 0.6);
        p.vz = a_terra ? 2.0 + 3.0 * caso() : 0.5;
        p.durata = (a_terra ? 25.0 : 15.0) + 10.0 * caso();
        p.r0 = raggio * 0.5;
        p.r1 = raggio * (a_terra ? 3.0 : 2.0);
        p.densita = a_terra ? 0.95 : 0.8;
        p_.push_back(p);
    }
}

void Effetti::scia(double x, double y, double z) {
    Particella p;
    p.tipo = TipoParticella::scia;
    p.x = x;
    p.y = y;
    p.z = z;
    p.durata = 20.0 + 10.0 * caso();   // la scia del mantenimento resta visibile (dossier 16 §7.2: 20–60 s)
    p.r0 = 3.0;
    p.r1 = 18.0;
    p.densita = 0.8;
    p_.push_back(p);
}

void Effetti::fiamma(double x, double y, double z) {
    Particella p;
    p.tipo = TipoParticella::fiamma;
    p.x = x;
    p.y = y;
    p.z = z;
    // Un passo e mezzo: la scena la rimette a ogni passo finché il motore brucia. Con un passo giusto (fino alla 0.82.0) moriva nel passo() dello stesso
    // passo in cui nasceva, prima di qualunque disegno: fiamme dei missili e traccianti non si vedevano mai (0.82.1). Solo disegno: chi legge le
    // particelle per la simulazione (il fumo davanti al cercatore TV) salta le fiamme
    p.durata = 1.5 / 60.0;
    p.r0 = p.r1 = 2.0;
    p_.push_back(p);
}

void Effetti::colonna(double x, double y, double z) {
    Particella p;
    p.tipo = TipoParticella::fumo;
    p.x = x + (caso() - 0.5) * 4.0;
    p.y = y + (caso() - 0.5) * 4.0;
    p.z = z + 2.0;
    p.vz = 4.0 + 2.0 * caso();
    p.durata = 30.0 + 10.0 * caso();
    p.r0 = 3.0;
    p.r1 = 30.0;
    p.densita = 0.9;
    p_.push_back(p);
}

void Effetti::passo(double dt) {
    for (auto& p : p_) {
        p.t += dt;
        if (p.tipo == TipoParticella::fuoco) {
            // la palla di fuoco rallenta subito
            const double k = std::exp(-4.0 * dt);
            p.vx *= k;
            p.vy *= k;
            p.vz *= k;
        } else if (p.tipo != TipoParticella::fiamma) {
            // il fumo prende il vento
            p.vx += (vento_x - p.vx) * 0.5 * dt;
            p.vy += (vento_y - p.vy) * 0.5 * dt;
        }
        p.x += p.vx * dt;
        p.y += p.vy * dt;
        p.z += p.vz * dt;
    }
    std::erase_if(p_, [](const Particella& p) { return p.t >= p.durata; });
}

}  // namespace prizrak
