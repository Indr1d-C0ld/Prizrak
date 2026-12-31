#include "danni_mondo.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>

#include "grafica/modello.hpp"
#include "nucleo/armi.hpp"
#include "toml.hpp"

namespace prizrak {

std::string genere_struttura(const std::string& m) {
    if (m == "blocco_caserma" || m == "hangar" || m == "sala_macchine" || m == "torre_controllo") return "edificio";
    if (m == "radome" || m == "torre_guardia" || m == "rampa_s75" || m == "cabina_fan_song") return "leggero";
    if (m == "serbatoio") return "serbatoio";
    if (m == "trasformatore") return "trasformatore";
    if (m == "portale_at") return "leggero";
    if (m == "ponte_stradale") return "ponte";
    if (m == "ricovero_gama") return "rinforzato";
    if (m.starts_with("ciminiera") || m.starts_with("torre_")) return "torre";
    return {};
}

CorpoFisico corpo_del_modello(const Modello& m) {
    float largo = 0.0f, alto = 0.0f;
    for (std::size_t i = 0; i + 2 < m.vertici.size(); i += 3) {
        largo = std::max({largo, std::abs(m.vertici[i]), std::abs(m.vertici[i + 1])});
        alto = std::max(alto, m.vertici[i + 2]);
    }
    return {m.nome, m.categoria, m.massa_kg, m.volume_m3, alto, largo};
}

double sagoma_di(const CorpoFisico& c) { return std::cbrt(std::max(c.volume_m3, 0.01) * std::max(c.volume_m3, 0.01)); }

bool schermato(const std::vector<Schermo>& schermi, double ax, double ay, double az, double bx, double by, double bz) {
    const double ux = bx - ax, uy = by - ay, n2 = ux * ux + uy * uy;
    if (n2 < 1.0) return false;
    for (const Schermo& s : schermi) {
        const double t = ((s.x - ax) * ux + (s.y - ay) * uy) / n2;
        if (t <= 0.02 || t >= 0.98) continue;   // chi sta ai capi è lo scoppio stesso, o il bersaglio
        const double dx = ax + ux * t - s.x, dy = ay + uy * t - s.y;
        if (dx * dx + dy * dy > static_cast<double>(s.raggio) * s.raggio) continue;
        // lontano dai capi quanto il suo ingombro: un edificio non scherma sé stesso
        const double dal_bersaglio = std::hypot(bx - s.x, by - s.y), dallo_scoppio = std::hypot(ax - s.x, ay - s.y);
        if (dal_bersaglio <= s.raggio + 0.5 || dallo_scoppio <= s.raggio + 0.5) continue;
        if (az + (bz - az) * t < s.cima) return true;
    }
    return false;
}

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
            k.schegge = (*s)["schegge"].value_or(false);
            k.brucia = (*s)["brucia"].value_or(false);
            if (const auto* a = (*s)["nomi"].as_array())
                for (const auto& v : *a) k.nomi.push_back(v.value_or(std::string{}));
            d.classi_.push_back(std::move(k));
        }
    if (const auto* lista = t["cottura"].as_array())
        for (const auto& n : *lista) {
            const auto* s = n.as_table();
            if (!s) continue;
            CotturaCorpo c;
            c.kg = (*s)["kg"].value_or(0.0);
            c.scoppi = (*s)["scoppi"].value_or(0);
            c.ritmo_s = (*s)["ritmo_s"].value_or(10.0);
            if (const auto* a = (*s)["nomi"].as_array())
                for (const auto& v : *a) c.nomi.push_back(v.value_or(std::string{}));
            d.cotture_.push_back(std::move(c));
        }
    return d;
}

const CotturaCorpo* DanniCorpi::cottura(const std::string& nome) const {
    for (const CotturaCorpo& c : cotture_)
        if (std::any_of(c.nomi.begin(), c.nomi.end(), [&](const std::string& n) { return nome.find(n) != std::string::npos; })) return &c;
    return nullptr;
}

double DanniCorpi::p_schegge(double W, double d, double sagoma) {
    // Le schegge da almeno 10 g: 6500 per la KAB-500L, in proporzione alla carica (dossier 16 §2.7), il 65% nella fascia laterale di ±15°. Densità n(R) = N / (4π R² f), f = 0,26.
    // Oltre 200 m una da 10 g non basta più. Una su quattro di quelle che arrivano mette fuori uso: STIMA [B]
    if (d > 400.0) return 0.0;
    const double n = 6500.0 * W / 159.0 * 0.65, r = std::max(d, 3.0);
    const double densita = n / (4.0 * 3.141592653589793 * r * r * 0.26) * (d > 200.0 ? 0.1 : 1.0);
    return 1.0 - std::exp(-densita * sagoma * 0.25);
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

double DanniCorpi::diametro_cratere_profondo(double W, double h, double f) {
    if (W <= 0.0) return 0.0;
    const double r = std::cbrt(W), l = std::max(h, 0.0) / r;
    double k = 0.8;
    if (l > 1.0) return 0.0;
    if (l <= 0.45) k = 0.8 + 0.55 * (l / 0.45);
    else k = 1.35 * (1.0 - ((l - 0.45) / 0.55) * ((l - 0.45) / 0.55));
    return k * r * f;
}

EsitoCorpo DanniCorpi::esito_pressione(const ClasseCorpo& k, double p, double var) {
    EsitoCorpo e;
    if (p < k.lieve * var) return e;
    e.stato = StatoCorpo::lieve;
    if (p >= k.grave * var) e.stato = StatoCorpo::grave;
    if (p >= k.crollo * var) e.stato = StatoCorpo::crollato, e.parte = 1.0;
    return e;
}

EsitoColpo DanniCorpi::valuta(const ScoppioSchegge& s, const ClasseCorpo& k, const CorpoFisico& c, double bx, double by, double bz, double var, bool riparo,
                              const Sagome& sagome, const Sagoma* g, std::vector<StatoComponente>& stati, std::uint64_t seme, std::uint64_t oggetto, std::uint64_t evento) {
    EsitoColpo e;
    const double d = std::sqrt((bx - s.x) * (bx - s.x) + (by - s.y) * (by - s.y) + (bz - s.z) * (bz - s.z));
    const Testata& t = s.testata;
    if (t.tipo == TipoTestata::combustibile_aria) {
        // la nube copre il corpo: conta la pressione al suo bordo vicino (16 §2.11)
        const double p = pressione_combustibile_kpa(t.w_aria, nube_combustibile(t.esplosivo_kg), std::max(d - c.largo_m, 0.0));
        e.soffio = esito_pressione(k, riparo ? 0.5 * p : p, var);
    } else if (t.tipo != TipoTestata::incendiaria) {
        e.soffio = esito(k, c, t.w_aria, d, var);
    }
    if (g && t.schegge()) {
        const ColpiSchegge cs = schegge_su(s, *g, bx, by, bz, g->area_m2 > 0.0 ? g->area_m2 : sagoma_di(c), riparo);
        e.componenti = sagome.applica(*g, cs, stati, seme, oggetto, evento);
    }
    return e;
}

}  // namespace prizrak
