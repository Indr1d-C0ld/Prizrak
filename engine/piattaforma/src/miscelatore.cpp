#include "miscelatore.hpp"

#include <algorithm>
#include <cmath>

namespace prizrak {

void Miscelatore::suona(const EventoSuono& e) {
    const auto it = banca_.find(e.id);
    if (it == banca_.end() || voci_.size() >= 24) return;
    voci_.push_back({&it->second, 0.0, e.guadagno, e.altezza, e.pan, 0.0, 0.0, e.ovattato});
}

void Miscelatore::anello(const std::string& id, double gain, double altezza) {
    const auto it = banca_.find(id);
    if (it == banca_.end() || it->second.dati.empty()) return;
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
    anello("respiro", g * (s.in_cabina ? 0.1 + 0.1 * s.respiro : 0.0), 1.0 + 0.3 * s.respiro);
    anello("respiro_forte", g * (s.in_cabina ? 0.45 * s.respiro : 0.0), 1.0);
    // le ruote si sentono dalla struttura, la pioggia sul vetro. Il mondo da fuori si sente, da dentro poco e solo vicino
    anello("rotolamento", g * s.rotolamento * 0.5, 0.7 + 0.6 * s.rotolamento);
    anello("pioggia", g * s.pioggia * (s.in_cabina ? 0.35 : 0.2), 1.0);
    const double mondo = s.in_cabina ? 0.2 : 0.7;
    anello("rotore", g * s.rotore * mondo, 1.0);
    anello("jet_lontano", g * s.jet * mondo, 1.0);
    anello("cingoli", g * s.cingoli * mondo, 1.0);
    anello("sirena", g * s.sirena * mondo, 1.0);
}

namespace {
// due canali da un campione, in un punto fra due
inline void leggi(const std::vector<float>& d, int canali, std::size_t k, std::size_t k2, double f, double& s, double& r) {
    if (canali == 1) {
        s = r = d[k] * (1.0 - f) + d[k2] * f;
    } else {
        s = d[2 * k] * (1.0 - f) + d[2 * k2] * f;
        r = d[2 * k + 1] * (1.0 - f) + d[2 * k2 + 1] * f;
    }
}
}  // namespace

void Miscelatore::musica(const std::string& id, bool anello, double volume) {
    Brano& d = brani_[brano_davanti_];
    if (id == d.id) {
        d.voluto = id.empty() ? 0.0 : volume;
        return;
    }
    const auto it = banca_.find(id);
    d.voluto = 0.0;   // sfuma
    brano_davanti_ = 1 - brano_davanti_;
    Brano& nuovo = brani_[brano_davanti_];
    nuovo.id = id, nuovo.c = it == banca_.end() ? nullptr : &it->second, nuovo.pos = 0.0, nuovo.gain = 0.0, nuovo.voluto = volume, nuovo.anello = anello;
}

void Miscelatore::mescola(float* uscita, int n) {
    for (Brano& b : brani_) {
        if (!b.c || b.c->dati.empty()) continue;
        const std::size_t dim = b.c->passi();
        const bool due = b.c->canali == 2;
        for (int i = 0; i < n; ++i) {
            // due secondi e mezzo di dissolvenza
            const double passo = 1.0 / (2.5 * FREQUENZA);
            b.gain = b.gain < b.voluto ? std::min(b.gain + passo, b.voluto) : std::max(b.gain - passo, b.voluto);
            if (b.gain <= 0.0 && b.voluto <= 0.0) break;
            const auto k = static_cast<std::size_t>(b.pos);
            if (k >= dim) {
                if (!b.anello) break;
                b.pos = 0.0;
                continue;
            }
            const float l = b.c->dati[due ? 2 * k : k], r = b.c->dati[due ? 2 * k + 1 : k];
            uscita[2 * i] += static_cast<float>(l * b.gain);
            uscita[2 * i + 1] += static_cast<float>(r * b.gain);
            b.pos += 1.0;
        }
    }
    for (auto& [id, a] : anelli_) {
        if (!a.c || a.c->dati.empty()) continue;
        const std::size_t dim = a.c->passi();
        for (int i = 0; i < n; ++i) {
            a.gain += (a.voluto - a.gain) * 0.0004;   // senza scatti
            a.altezza += (a.altezza_voluta - a.altezza) * 0.0004;
            if (a.gain < 1e-4) continue;
            const auto k = static_cast<std::size_t>(a.pos);
            double l = 0.0, r = 0.0;
            leggi(a.c->dati, a.c->canali, k, k + 1 < dim ? k + 1 : 0, a.pos - static_cast<double>(k), l, r);
            uscita[2 * i] += static_cast<float>(l * a.gain * volume_);
            uscita[2 * i + 1] += static_cast<float>(r * a.gain * volume_);
            a.pos += a.altezza;
            if (a.pos >= static_cast<double>(dim)) a.pos -= static_cast<double>(dim);
        }
    }
    for (Voce& v : voci_) {
        const auto dim = static_cast<double>(v.c->passi());
        const double gs = std::sqrt(std::clamp(1.0 - v.pan, 0.0, 2.0)), gd = std::sqrt(std::clamp(1.0 + v.pan, 0.0, 2.0));   // potenza costante: al centro resta com'è
        for (int i = 0; i < n && v.pos < dim - 1.0; ++i) {
            const auto k = static_cast<std::size_t>(v.pos);
            double l = 0.0, r = 0.0;
            leggi(v.c->dati, v.c->canali, k, k + 1, v.pos - static_cast<double>(k), l, r);
            if (v.ovattato) {
                // la cabina si mangia gli alti: un polo a circa 500 Hz
                v.lp_s += (l - v.lp_s) * 0.07, v.lp_d += (r - v.lp_d) * 0.07;
                l = v.lp_s, r = v.lp_d;
            }
            uscita[2 * i] += static_cast<float>(l * gs * v.gain * volume_);
            uscita[2 * i + 1] += static_cast<float>(r * gd * v.gain * volume_);
            v.pos += v.altezza;
        }
    }
    voci_.erase(std::remove_if(voci_.begin(), voci_.end(), [](const Voce& v) { return v.pos >= static_cast<double>(v.c->passi()) - 1.0; }), voci_.end());
    // Il limitatore: scende subito, risale in un quinto di secondo
    for (int i = 0; i < n; ++i) {
        const double picco = std::max(std::abs(uscita[2 * i]), std::abs(uscita[2 * i + 1]));
        const double voluta = picco * riduzione_ > 0.95 ? 0.95 / picco : riduzione_ + (1.0 - riduzione_) * 0.0001;
        riduzione_ = std::min(voluta, 1.0);
        uscita[2 * i] = static_cast<float>(uscita[2 * i] * riduzione_);
        uscita[2 * i + 1] = static_cast<float>(uscita[2 * i + 1] * riduzione_);
    }
}

}  // namespace prizrak
