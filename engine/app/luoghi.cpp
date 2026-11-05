#include "luoghi.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <numbers>
#include <stdexcept>

#include "nucleo/terreno.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
constexpr double OSTACOLO_MIN_M = 25.0;   // ciò che è più basso sta sotto ogni quota di volo sensata, e l'urto non si calcola
constexpr double TRATTO_M = 300.0;        // la lunghezza del modello della pista
constexpr double G = std::numbers::pi / 180.0;
}  // namespace

std::shared_ptr<const Luoghi> Luoghi::carica(const std::string& dati, const Terreno& terreno) {
    auto out = std::make_shared<Luoghi>();
    const std::string percorso = dati + "/luoghi/luoghi.toml";
    if (!std::filesystem::exists(percorso)) return out;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    Luoghi& d = *out;
    const auto modello = [&](const std::string& nome) {
        auto& m = d.modelli_[nome];
        if (!m) m = std::make_unique<Modello>(Modello::carica(dati + "/modelli/" + nome + ".toml"));
        return m.get();
    };
    const auto metti = [&](const std::string& nome, double x, double y, double z, double prua) {
        const Modello* m = modello(nome);
        Istanza i;
        i.modello = m;
        i.x = x, i.y = y, i.z = z, i.prua = prua;
        d.istanze_.push_back(std::move(i));
        // l'altezza e la larghezza vere dal modello, per l'urto
        float zmax = 0.0f, rmax = 0.0f;
        for (std::size_t k = 0; k + 2 < m->vertici.size(); k += 3) {
            zmax = std::max(zmax, m->vertici[k + 2]);
            rmax = std::max(rmax, std::hypot(m->vertici[k], m->vertici[k + 1]));
        }
        if (zmax >= OSTACOLO_MIN_M) d.ostacoli_.push_back({x, y, rmax, z + zmax});
    };
    const auto* lista = t["luogo"].as_array();
    if (!lista) throw std::runtime_error(percorso + ": manca [[luogo]]");
    for (const auto& n : *lista) {
        const auto* s = n.as_table();
        if (!s) continue;
        Luogo l;
        l.nome = (*s)["nome"].value_or(std::string{});
        l.fazione = (*s)["fazione"].value_or(std::string{});
        l.uso = (*s)["uso"].value_or(std::string{});
        l.combustibile = (*s)["combustibile"].value_or(std::string{});
        l.conf = (*s)["conf"].value_or(std::string{});
        l.fonte = (*s)["fonte"].value_or(std::string{});
        const std::string tipo = (*s)["tipo"].value_or(std::string{});
        l.tipo = tipo == "aeroporto" ? Luogo::Tipo::aeroporto : tipo == "centrale" ? Luogo::Tipo::centrale : tipo == "base" ? Luogo::Tipo::base
                 : tipo == "radar" ? Luogo::Tipo::radar : tipo == "sam" ? Luogo::Tipo::sam : Luogo::Tipo::citta;
        l.rango = (*s)["rango"].value_or(3);
        l.lat = (*s)["lat"].value_or(0.0);
        l.lon = (*s)["lon"].value_or(0.0);
        terreno.metri(l.lat, l.lon, l.x, l.y);
        l.pista_prua = (*s)["pista_prua"].value_or(0.0);
        l.pista_m = (*s)["pista_m"].value_or(0.0);
        l.mw = (*s)["mw"].value_or(0);
        l.in_rete = (*s)["in_rete"].value_or(0);
        l.chiusa = (*s)["chiusa"].value_or(0);
        // la pianta c'è solo se si sa dove sta il sito; di un reparto noto solo per la sua città non si mette niente nel mondo
        if (const std::string pianta = (*s)["pianta"].value_or(std::string{}); !pianta.empty()) {
            const auto* el = t["piante"][pianta]["elementi"].as_array();
            if (!el) throw std::runtime_error(percorso + ": pianta sconosciuta per " + l.nome + ": " + pianta);
            for (const auto& e : *el) {
                const auto* et = e.as_table();
                if (!et) continue;
                const double x = l.x + (*et)["x"].value_or(0.0), y = l.y + (*et)["y"].value_or(0.0);
                metti((*et)["modello"].value_or(std::string{}), x, y, terreno.quota(x, y), 0.0);
            }
        }
        if (l.pista_m > 0.0) {
            // a tratti, ognuno sulla quota più alta sotto di lui: il terreno del DSM non è piano, e sopra non deve spuntare
            const double ux = std::sin(l.pista_prua * G), uy = std::cos(l.pista_prua * G);
            const int n_tratti = std::max(static_cast<int>(std::round(l.pista_m / TRATTO_M)), 1);
            for (int k = 0; k < n_tratti; ++k) {
                const double lungo = (k + 0.5 - n_tratti / 2.0) * TRATTO_M;
                const double x = l.x + ux * lungo, y = l.y + uy * lungo;
                double z = -1e9;
                for (const double a : {-140.0, 0.0, 140.0})
                    for (const double b : {-20.0, 20.0}) z = std::max(z, terreno.quota(x + ux * a + uy * b, y + uy * a - ux * b));
                metti("pista_tratto", x, y, z, l.pista_prua);
            }
            // gli edifici di fianco alla pista, dal lato destro della sua direzione: STIMA
            if (l.rango <= 2) {
                const double dx = uy * 350.0, dy = -ux * 350.0;
                metti("torre_controllo", l.x + dx, l.y + dy, terreno.quota(l.x + dx, l.y + dy), l.pista_prua);
                for (const double a : {-200.0, 0.0, 200.0}) {
                    const double x = l.x + dx * 1.3 + ux * (a + 300.0), y = l.y + dy * 1.3 + uy * (a + 300.0);
                    metti("hangar", x, y, terreno.quota(x, y), l.pista_prua);
                }
            }
        }
        d.luoghi_.push_back(std::move(l));
    }
    return out;
}

void disegna_simbolo(Tela& t, const Luogo& l, int px, int py, std::uint8_t colore) {
    switch (l.tipo) {
        case Luogo::Tipo::citta:
            t.cornice(px - 1, py - 1, 3, 3, colore);
            break;
        case Luogo::Tipo::aeroporto: {
            const double pr = (l.pista_m > 0.0 ? l.pista_prua : 90.0) * G;
            const int dx = static_cast<int>(std::lround(std::sin(pr) * 5.0)), dy = static_cast<int>(std::lround(std::cos(pr) * 5.0));
            t.linea(px - dx, py + dy, px + dx, py - dy, colore);
            t.linea(px - dy / 2, py - dx / 2, px + dy / 2, py + dx / 2, colore);
            break;
        }
        case Luogo::Tipo::centrale:
            t.linea_verticale(px, py - 6, py, colore);
            t.linea_orizzontale(px - 2, px + 2, py, colore);
            break;
        case Luogo::Tipo::base:
            t.linea_verticale(px, py - 6, py, colore);
            t.rettangolo_pieno(px, py - 6, 4, 3, colore);
            break;
        case Luogo::Tipo::radar:
            t.linea(px - 3, py - 4, px, py - 1, colore);
            t.linea(px + 3, py - 4, px, py - 1, colore);
            t.linea_verticale(px, py - 1, py + 2, colore);
            break;
        case Luogo::Tipo::sam:
            t.linea_verticale(px, py - 5, py + 2, colore);
            t.linea(px - 2, py - 3, px, py - 5, colore);
            t.linea(px + 2, py - 3, px, py - 5, colore);
            break;
    }
}

const Ostacolo* Luoghi::urta(double x, double y, double z) const {
    for (const auto& o : ostacoli_)
        if (z < o.cima && std::abs(x - o.x) < o.raggio && std::abs(y - o.y) < o.raggio && std::hypot(x - o.x, y - o.y) < o.raggio) return &o;
    return nullptr;
}

double Luoghi::cima(double x, double y, double margine) const {
    double c = -std::numeric_limits<double>::infinity();
    for (const auto& o : ostacoli_) {
        const double m = o.raggio + margine;
        if (std::abs(x - o.x) < m && std::abs(y - o.y) < m) c = std::max(c, o.cima);
    }
    return c;
}

}  // namespace prizrak
