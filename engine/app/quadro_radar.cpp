#include "quadro_radar.hpp"

#include <algorithm>
#include <cmath>
#include <utility>

namespace prizrak {

namespace {

constexpr double STESSA_TRACCIA_M = 6000.0;   // STIMA: la cella a 200 km (dossier 23 §6.14) più l'errore
constexpr double PERDITA_S = 40.0;            // STIMA: tre giri
constexpr double PIANO_M = 60000.0;           // STIMA: quanto un volo può stare lontano dal suo piano, ed essere lui
constexpr double CORRELA_MIN_S = 60.0, CORRELA_PIU_S = 120.0;   // 1–3 minuti: dossier 23 §3.10, STIMA
constexpr int CODICE_VFR = 7000;
constexpr int ID_PRIZRAK = 1;

double uniforme(std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

}  // namespace

QuadroRadar::QuadroRadar(std::string nome, bool militare, std::uint64_t seme) : nome_(std::move(nome)), militare_(militare), seme_(seme) {}

void QuadroRadar::aggiorna(double t, const std::vector<const Radar*>& radar, const std::vector<PianoDepositato>& piani) {
    const double dt = t_ >= 0.0 ? t - t_ : 0.0;
    t_ = t;
    arrivate_.clear();
    for (const Radar* r : radar)
        if (r->acceso()) r->tracce(arrivate_);
    // Le tracce dei radar si fondono per vicinanza: un'identità non c'è. Stesso codice, o nessun codice tutte e due
    for (const TracciaRadar& a : arrivate_) {
        TracciaQuadro* q = nullptr;
        double meglio = STESSA_TRACCIA_M;
        for (TracciaQuadro& k : tracce_) {
            if (k.codice != a.codice) continue;
            const double salto = a.t - k.t_ultima, d = std::hypot(k.x + k.vx * salto - a.x, k.y + k.vy * salto - a.y);
            if (d < meglio) meglio = d, q = &k;
        }
        if (!q) {
            TracciaQuadro n;
            n.numero = ++ultimo_;
            n.t_prima = n.t_ultima = a.t;
            n.x = a.x, n.y = a.y;
            n.codice = a.codice;
            n.t_decide = t + (militare_ ? CORRELA_MIN_S + CORRELA_PIU_S * uniforme(seme_, static_cast<std::uint64_t>(n.numero)) : 0.0);
            tracce_.push_back(std::move(n));
            q = &tracce_.back();
        }
        if (a.t >= q->t_ultima) {
            q->x = a.x, q->y = a.y, q->vx = a.vx, q->vy = a.vy, q->t_ultima = a.t;
            q->id_vero = a.id;
            if (a.ha_quota) q->z = a.z, q->ha_quota = true;
        }
    }
    std::erase_if(tracce_, [t](const TracciaQuadro& k) { return t - k.t_ultima > PERDITA_S; });
    for (TracciaQuadro& k : tracce_) {
        if (k.stato == Correlazione::in_corso && t >= k.t_decide) {
            k.stato = k.codice == CODICE_VFR ? Correlazione::vfr : Correlazione::sconosciuta;
            if (k.codice >= 0 && k.codice != CODICE_VFR)
                for (const PianoDepositato& p : piani)
                    if (p.codice == k.codice && std::hypot(p.x - k.x, p.y - k.y) < PIANO_M) {
                        k.stato = Correlazione::correlata;
                        k.nominativo = *p.nominativo;
                        break;
                    }
        }
        if (k.id_vero == ID_PRIZRAK) {
            prizrak_visto_ = true;
            if (k.stato == Correlazione::sconosciuta) prizrak_sconosciuto_s_ += dt;
        }
    }
}

int QuadroRadar::quante(Correlazione c) const {
    return static_cast<int>(std::count_if(tracce_.begin(), tracce_.end(), [c](const TracciaQuadro& k) { return k.stato == c; }));
}

std::uint64_t QuadroRadar::impronta() const {
    std::uint64_t h = static_cast<std::uint64_t>(ultimo_);
    for (const TracciaQuadro& k : tracce_) h = (h ^ (static_cast<std::uint64_t>(k.numero) << 3) ^ static_cast<std::uint64_t>(k.stato)) * 1099511628211ull;
    return h;
}

}  // namespace prizrak
