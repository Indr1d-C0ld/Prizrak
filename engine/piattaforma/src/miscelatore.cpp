#include "miscelatore.hpp"

#include <algorithm>
#include <cmath>

namespace prizrak {

void Miscelatore::suona(const EventoSuono& e) {
    const auto it = banca_.find(e.id);
    if (it == banca_.end() || voci_.size() >= 24) return;
    voci_.push_back({&it->second, 0.0, e.guadagno, e.altezza});
}

void Miscelatore::anello(const std::string& id, double gain, double altezza) {
    const auto it = banca_.find(id);
    if (it == banca_.end() || it->second.empty()) return;
    Anello& a = anelli_[id];
    a.c = &it->second;
    a.voluto = gain, a.altezza_voluta = altezza;
}

void Miscelatore::stato(const StatoSuoni& s) {
    const double g = s.attivo ? 1.0 : 0.0;
    // Tutto a orecchio: si regolano sentendoli. In cabina il motore è un rombo basso e il vento conta; da fuori il fischio
    anello("motore_cabina", g * (s.in_cabina ? 0.15 + 0.35 * s.giri : 0.0), 0.75 + 0.5 * s.giri);
    anello("motore_fuori", g * (s.in_cabina ? 0.0 : 0.1 + 0.45 * s.giri), 0.7 + 0.6 * s.giri);
    anello("postbruciatore", g * s.postbruciatore * (s.in_cabina ? 0.3 : 0.7), 1.0);
    anello("vento", g * s.vento * (s.in_cabina ? 0.35 : 0.5), 0.8 + 0.5 * s.vento);
    anello("respiro", g * (s.in_cabina ? 0.1 + 0.3 * s.respiro : 0.0), 1.0 + 0.5 * s.respiro);
}

void Miscelatore::mescola(float* uscita, int n) {
    for (auto& [id, a] : anelli_) {
        if (!a.c || a.c->empty()) continue;
        const auto dim = static_cast<double>(a.c->size());
        for (int i = 0; i < n; ++i) {
            a.gain += (a.voluto - a.gain) * 0.0008;   // senza scatti
            a.altezza += (a.altezza_voluta - a.altezza) * 0.0008;
            if (a.gain < 1e-4) continue;
            const auto k = static_cast<std::size_t>(a.pos);
            const double f = a.pos - static_cast<double>(k);
            const double v = (*a.c)[k] * (1.0 - f) + (*a.c)[k + 1 < a.c->size() ? k + 1 : 0] * f;
            uscita[i] += static_cast<float>(v * a.gain * volume_);
            a.pos += a.altezza;
            if (a.pos >= dim) a.pos -= dim;
        }
    }
    for (Voce& v : voci_) {
        const auto dim = static_cast<double>(v.c->size());
        for (int i = 0; i < n && v.pos < dim - 1.0; ++i) {
            const auto k = static_cast<std::size_t>(v.pos);
            const double f = v.pos - static_cast<double>(k);
            uscita[i] += static_cast<float>(((*v.c)[k] * (1.0 - f) + (*v.c)[k + 1] * f) * v.gain * volume_);
            v.pos += v.altezza;
        }
    }
    voci_.erase(std::remove_if(voci_.begin(), voci_.end(), [](const Voce& v) { return v.pos >= static_cast<double>(v.c->size()) - 1.0; }), voci_.end());
}

}  // namespace prizrak
