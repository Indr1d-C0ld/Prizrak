#include "meteo.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>
#include "toml.hpp"

namespace prizrak {

namespace {
double estrai(std::uint64_t seme, std::uint64_t a, std::uint64_t b) {   // 0..1, deterministico
    std::uint64_t h = seme ^ (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xBF58476D1CE4E5B9ull);
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
    h ^= h >> 31;
    return static_cast<double>(h >> 11) / 9007199254740992.0;
}
}  // namespace

Meteo Meteo::carica(const std::string& percorso) {
    Meteo m;
    if (!std::filesystem::exists(percorso)) return m;
    const toml::table t = toml::parse_file(percorso);
    m.seme_ = static_cast<std::uint64_t>(t["seme"].value_or(1986));
    m.suolo_m_ = t["suolo_m"].value_or(m.suolo_m_);
    m.nebbia_m_ = t["nebbia_m"].value_or(m.nebbia_m_);
    m.nebbia_cima_m_ = t["nebbia_cima_m"].value_or(m.nebbia_cima_m_);
    const auto coppia = [](const toml::node_view<const toml::node> n, double k = 1.0) {
        Coppia c;
        if (const auto* a = n.as_array(); a && a->size() == 2) c = {a->get(0)->value_or(0.0) * k, a->get(1)->value_or(0.0) * k};
        else if (n) c.da = c.a = n.value_or(0.0) * k;
        return c;
    };
    const auto* lista = t["regime"].as_array();
    if (!lista) throw std::runtime_error(percorso + ": nessun [[regime]]");
    for (const auto& q : *lista) {
        const auto* tb = q.as_table();
        if (!tb) continue;
        const toml::node_view<const toml::node> v{*tb};
        Regime r;
        r.nome = v["nome"].value_or(std::string{});
        r.durata_h = v["durata_h"].value_or(24.0);
        r.generato = v["generato"].value_or(true);
        r.nebbia_notte = v["nebbia_notte"].value_or(false);
        r.visibilita = coppia(v["visibilita_km"], 1000.0);
        r.pioggia = coppia(v["pioggia_mm_h"]);
        r.pioggia_ore = v["pioggia_ore"].value_or(1.0);
        r.vento = coppia(v["vento_m_s"]);
        if (const auto* d = v["dopo"].as_array())
            for (const auto& x : *d) r.nomi_dopo.push_back(x.value_or(std::string{}));
        if (const auto* d = v["pesi"].as_array())
            for (const auto& x : *d) r.pesi.push_back(x.value_or(1.0));
        r.pesi.resize(r.nomi_dopo.size(), 1.0);
        if (const auto* d = v["strato"].as_array())
            for (const auto& x : *d) {
                const toml::node_view<const toml::node> w{x};
                Strato s;
                s.base = coppia(w["base_m"]);
                s.cima = coppia(w["cima_m"]);
                s.copertura = coppia(w["ottavi"], 1.0 / 8.0);
                s.scala = w["scala_m"].value_or(s.scala);
                r.strati.push_back(s);
            }
        m.regimi_.push_back(std::move(r));
    }
    for (auto& r : m.regimi_)
        for (const auto& n : r.nomi_dopo) {
            const auto it = std::find_if(m.regimi_.begin(), m.regimi_.end(), [&](const Regime& x) { return x.nome == n; });
            if (it == m.regimi_.end()) throw std::runtime_error(percorso + ": regime sconosciuto: " + n);
            r.dopo.push_back(static_cast<int>(it - m.regimi_.begin()));
        }
    // la successione di tutto l'anno: durate fra metà e una volta e mezzo la media
    int ora_r = 0;
    while (ora_r < static_cast<int>(m.regimi_.size()) && !m.regimi_[static_cast<std::size_t>(ora_r)].generato) ++ora_r;
    if (ora_r >= static_cast<int>(m.regimi_.size())) throw std::runtime_error(percorso + ": nessun regime generato");
    double h = 0.0;
    for (std::uint64_t k = 0; h < 370.0 * 24.0; ++k) {
        const Regime& r = m.regimi_[static_cast<std::size_t>(ora_r)];
        const double durata = std::max(1.0, r.durata_h * (0.5 + estrai(m.seme_, k, 1)));
        m.tratti_.push_back({h, h + durata, ora_r});
        h += durata;
        if (r.dopo.empty()) throw std::runtime_error(percorso + ": il regime " + r.nome + " non ha seguiti");
        double somma = 0.0;
        for (const double p : r.pesi) somma += p;
        double u = estrai(m.seme_, k, 2) * somma;
        std::size_t i = 0;
        while (i + 1 < r.pesi.size() && u > r.pesi[i]) u -= r.pesi[i++];
        ora_r = r.dopo[i];
    }
    return m;
}

StatoMeteo Meteo::stato(const Regime& r, double f, double ora_giorno, double tempo_h) const {
    StatoMeteo s;
    s.regime = r.nome;
    s.visibilita_m = r.visibilita.at(f);
    s.pioggia_mm_h = std::max(r.pioggia.at(f), 0.0);
    if (r.pioggia_ore < 1.0 && estrai(seme_, static_cast<std::uint64_t>(tempo_h), 7) > r.pioggia_ore) s.pioggia_mm_h = 0.0;
    s.vento_m_s = r.vento.at(f);
    for (const Strato& q : r.strati) {
        StratoNube n;
        n.base = suolo_m_ + q.base.at(f), n.cima = suolo_m_ + q.cima.at(f);
        n.copertura = q.copertura.at(f);
        n.scala = q.scala;
        // le nubi vanno col vento: verso est, tre volte quello al suolo (STIMA)
        n.scarto_x = -3.0 * s.vento_m_s * tempo_h * 3600.0;
        if (n.copertura > 0.0) s.strati.push_back(n);
    }
    // la nebbia di radiazione: dopo mezzanotte nelle notti serene, finché il Sole non la scioglie (dossier 07 §3.4). Sta nelle valli, a banchi: colline e cielo restano fuori, e dall'alto si vede bianca sotto
    if (r.nebbia_notte && ora_giorno >= 1.0 && ora_giorno < 9.5) {
        StratoNube n;
        n.base = suolo_m_ - 600.0, n.cima = suolo_m_ + nebbia_cima_m_;
        n.copertura = 0.55;
        n.scala = 4000.0;
        s.strati.push_back(n);
        s.visibilita_m = std::min(s.visibilita_m, nebbia_m_);
        s.nebbia = true;
    }
    return s;
}

StatoMeteo Meteo::a(int giorno_anno, double ora) const {
    if (tratti_.empty()) return {};
    const double h = (giorno_anno - 1) * 24.0 + ora;
    const auto it = std::upper_bound(tratti_.begin(), tratti_.end(), h, [](double v, const Tratto& t) { return v < t.fine_h; });
    const Tratto& t = it == tratti_.end() ? tratti_.back() : *it;
    const double f = std::clamp((h - t.inizio_h) / std::max(t.fine_h - t.inizio_h, 1e-6), 0.0, 1.0);
    return stato(regimi_[static_cast<std::size_t>(t.regime)], f, std::fmod(ora + 24.0, 24.0), h);
}

bool Meteo::ha_regime(const std::string& nome) const {
    return std::any_of(regimi_.begin(), regimi_.end(), [&](const Regime& r) { return r.nome == nome; });
}

StatoMeteo Meteo::fisso(const std::string& regime) const {
    for (const Regime& r : regimi_)
        if (r.nome == regime) return stato(r, 0.5, 12.0, 0.0);
    throw std::runtime_error("meteo: regime sconosciuto: " + regime);
}

std::string Meteo::previsione(int giorno_anno, double ora, const StatoMeteo& vero) const {
    // base delle nubi sbagliata di una classe nel 20% dei casi, visibilità nel 25% (dossier 07 §3.8, a 6 ore)
    const std::uint64_t k = static_cast<std::uint64_t>(giorno_anno) * 100 + static_cast<std::uint64_t>(ora);
    const auto intero = [](double v) { return std::to_string(static_cast<int>(std::lround(v))); };
    std::string testo;
    if (vero.strati.empty()) {
        testo = "sereno,";
    } else {
        const StratoNube& n = vero.strati.front();
        double base = n.base - suolo_m_;
        if (estrai(seme_, k, 3) < 0.2) base *= estrai(seme_, k, 4) < 0.5 ? 0.6 : 1.5;
        testo = intero(vero.copertura() * 8.0) + "/8 di nubi, base " + intero(std::max(std::round(base / 50.0) * 50.0, 0.0)) + " m,";
    }
    double vis = vero.visibilita_m / 1000.0;
    if (estrai(seme_, k, 5) < 0.25) vis *= estrai(seme_, k, 6) < 0.5 ? 0.6 : 1.6;
    testo += " visibilità " + intero(std::max(vis, 1.0)) + " km,";
    if (vero.pioggia_mm_h > 0.0) testo += " pioggia,";
    if (vero.nebbia) testo += " nebbia nelle valli,";
    return testo + " vento " + intero(vero.vento_m_s) + " m/s.";
}

}  // namespace prizrak
