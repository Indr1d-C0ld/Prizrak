#include "danni_mondo.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>

#include "nucleo/armi.hpp"
#include "toml.hpp"

namespace prizrak {

DanniCorpi DanniCorpi::carica(const std::string& percorso) {
    DanniCorpi d;
    if (!std::filesystem::exists(percorso)) return d;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    if (const auto* lista = t["classe"].as_array())
        for (const auto& n : *lista) {
            const auto* s = n.as_table();
            if (!s) continue;
            ClasseCorpo k;
            k.nome = (*s)["nome"].value_or(std::string{});
            k.categoria = (*s)["categoria"].value_or(std::string{});
            k.densita_min = (*s)["densita_min"].value_or(0.0);
            k.densita_max = (*s)["densita_max"].value_or(1e18);
            k.massa_min = (*s)["massa_min"].value_or(0.0);
            k.alto_max = (*s)["alto_max"].value_or(1e18);
            k.snello = (*s)["snello"].value_or(false);
            k.lieve = (*s)["lieve"].value_or(1e5);
            k.grave = (*s)["grave"].value_or(1e5);
            k.crollo = (*s)["crollo"].value_or(1e5);
            if (const auto* a = (*s)["nomi"].as_array())
                for (const auto& v : *a) k.nomi.push_back(v.value_or(std::string{}));
            d.classi_.push_back(std::move(k));
        }
    return d;
}

const ClasseCorpo* DanniCorpi::classe(const CorpoFisico& c) const {
    const double densita = c.massa_kg / std::max(c.volume_m3, 1e-6);
    const bool snello = c.alto_m >= 4.0 * std::max(2.0 * c.largo_m, 0.1);
    for (const ClasseCorpo& k : classi_) {
        if (!k.categoria.empty() && k.categoria != c.categoria) continue;
        if (densita < k.densita_min || densita > k.densita_max || c.massa_kg < k.massa_min || c.alto_m > k.alto_max) continue;
        if (k.snello && !snello) continue;
        if (!k.nomi.empty() && std::none_of(k.nomi.begin(), k.nomi.end(), [&](const std::string& n) { return c.nome.find(n) != std::string::npos; })) continue;
        return &k;
    }
    return nullptr;
}

namespace {
// A che distanza la pressione scende a quel valore: bisezione, la curva è monotona
double raggio_di(double W, double kpa) {
    double a = 0.1, b = 3000.0;
    for (int i = 0; i < 40; ++i) {
        const double m = std::sqrt(a * b);
        (sovrappressione_kpa(W, m) > kpa ? a : b) = m;
    }
    return a;
}
// La parte di una sfera di raggio r che sta entro la portata: una calotta, liscia fra 0 e 1
double parte_investita(double portata, double dal_bordo, double r) {
    const double f = std::clamp((portata - dal_bordo) / std::max(2.0 * r, 0.1), 0.0, 1.0);
    return f * f * (3.0 - 2.0 * f);
}
}  // namespace

EsitoCorpo DanniCorpi::esito(const ClasseCorpo& k, const CorpoFisico& c, double W, double d, double var) {
    EsitoCorpo e;
    if (W <= 0.0) return e;
    const double dal_bordo = std::max(d - c.largo_m, 0.0);
    const double p = sovrappressione_kpa(W, std::max(dal_bordo, 0.5));
    if (p < k.lieve * var) return e;
    e.stato = StatoCorpo::lieve;
    // Il raggio della sfera con lo stesso volume dice quanto è grande il corpo rispetto a ciò che la bomba raggiunge: una casa viene giù tutta, una torre d'uffici perde un angolo
    const double r = std::cbrt(0.75 * std::max(c.volume_m3, 1e-3) / 3.141592653589793);
    const bool snello = c.alto_m >= 4.0 * std::max(2.0 * c.largo_m, 0.1);
    const double grave = snello && p >= k.grave * var ? 1.0 : parte_investita(raggio_di(W, k.grave * var), dal_bordo, r);
    e.parte = snello && p >= k.crollo * var ? 1.0 : parte_investita(raggio_di(W, k.crollo * var), dal_bordo, r);
    if (grave >= 0.05 || e.parte >= 0.05) e.stato = StatoCorpo::grave;
    if (e.parte >= 0.5) e.stato = StatoCorpo::crollato;
    return e;
}

}  // namespace prizrak
