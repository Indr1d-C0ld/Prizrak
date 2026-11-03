#include "nucleo/torretta.hpp"

#include <algorithm>
#include <bit>
#include <cmath>

namespace prizrak {

namespace {
// Un asse del servo: velocità desiderata verso l'obiettivo, limitata dalla velocità massima e da quella da cui si
// riesce ancora a frenare (v² = 2 a d), poi cambiata al più di acc_max · dt.
void servo(double& pos, double& vel, double obiettivo, const LimitiTorretta& l, double dt, double anticipo = 0.0) {
    const double err = obiettivo - pos;
    const double v_des = std::clamp(
        anticipo + std::copysign(std::min({l.vel_max, std::abs(err) / l.tau, std::sqrt(2.0 * l.acc_max * std::abs(err))}), err),
        -l.vel_max, l.vel_max);
    vel += std::clamp(v_des - vel, -l.acc_max * dt, l.acc_max * dt);
    if (std::abs(vel * dt) > std::abs(err) && vel * err >= 0.0) vel = err / dt;   // l'ultimo passo non supera
    pos += vel * dt;
}
}  // namespace

void Torretta::aggiorna(const ComandoBrandeggio& c, double dt) {
    const double k = campo_deg();
    const auto rateo = [&](double v) { return std::clamp(v * k, -l_.vel_max, l_.vel_max); };
    const double az_voluto = az_ob_ + rateo(c.vel_x) * dt + c.passo_x * k;
    const double el_voluto = el_ob_ + rateo(c.vel_y) * dt + c.passo_y * k;
    az_ob_ = std::clamp(az_voluto, l_.az_min, l_.az_max);
    el_ob_ = std::clamp(el_voluto, l_.el_min, l_.el_max);
    al_limite_ = az_ob_ != az_voluto || el_ob_ != el_voluto;
    servo(az_, vaz_, az_ob_, l_, dt, anticipo_az_);
    servo(el_, vel_, el_ob_, l_, dt, anticipo_el_);
    anticipo_az_ = anticipo_el_ = 0.0;
}

void Torretta::stabilizza(double az, double el, double dt) {
    const double a = std::clamp(az, l_.az_min, l_.az_max), e = std::clamp(el, l_.el_min, l_.el_max);
    anticipo_az_ = std::clamp((a - az_ob_) / dt, -l_.vel_max, l_.vel_max);
    anticipo_el_ = std::clamp((e - el_ob_) / dt, -l_.vel_max, l_.vel_max);
    az_ob_ = a;
    el_ob_ = e;
}

void Torretta::punta(double az, double el) {
    az_ob_ = std::clamp(az, l_.az_min, l_.az_max);
    el_ob_ = std::clamp(el, l_.el_min, l_.el_max);
}

std::uint64_t Torretta::impronta() const {
    std::uint64_t h = 1469598103934665603ull;   // FNV-1a sui bit degli stati
    for (const double v : {az_, el_, az_ob_, el_ob_, vaz_, vel_}) {
        h ^= std::bit_cast<std::uint64_t>(v);
        h *= 1099511628211ull;
    }
    return h ^ static_cast<std::uint64_t>(campo_);
}

}  // namespace prizrak
