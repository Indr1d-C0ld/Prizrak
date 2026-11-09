#include "localizzatore.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include "nucleo/radar.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;

// fra −1 e 1, dal seme, dal radar e da che cosa (splitmix64): l'errore di quel radar per tutta la sortita
double scarto(std::uint64_t seme, int indice, std::uint64_t quale) {
    std::uint64_t z = seme ^ (static_cast<std::uint64_t>(indice + 1) * 0x9E3779B97F4A7C15ull) ^ (quale * 0xBF58476D1CE4E5B9ull) ^ 0x0770C0DEull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) / 9007199254740992.0 * 2.0 - 1.0;
}

double punto3(const std::array<double, 3>& a, const std::array<double, 3>& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
}  // namespace

DatiLocalizzatore DatiLocalizzatore::carica(const std::string& percorso) {
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error("localizzatore: " + percorso + ": " + std::string(e.description()));
    }
    DatiLocalizzatore d;
    if (const auto* a = t["sottobanda"].as_array())
        for (const auto& e : *a)
            if (const auto* b = e.as_table()) d.bande.push_back({(*b)["nome"].value_or(std::string{}), (*b)["f_min_ghz"].value_or(0.0), (*b)["f_max_ghz"].value_or(0.0)});
    if (const auto* s = t["di_serie"].as_array(); s && s->size() == 2)
        for (std::size_t i = 0; i < 2; ++i) d.di_serie[i] = (*s)[i].value_or(d.di_serie[i]);
    d.campo_az_deg = t["campo_az_deg"].value_or(d.campo_az_deg);
    d.el_min_deg = t["el_min_deg"].value_or(d.el_min_deg);
    d.el_max_deg = t["el_max_deg"].value_or(d.el_max_deg);
    d.errore_deg = t["errore_deg"].value_or(d.errore_deg);
    d.sensibilita_dbm = t["sensibilita_dbm"].value_or(d.sensibilita_dbm);
    d.guadagno_dbi = t["guadagno_dbi"].value_or(d.guadagno_dbi);
    d.perdite_db = t["perdite_db"].value_or(d.perdite_db);
    d.portata_max_m = t["portata_max_m"].value_or(d.portata_max_m);
    d.stima_s = t["stima_distanza"]["dopo_s"].value_or(d.stima_s);
    d.stima_deg = t["stima_distanza"]["rilievo_deg"].value_or(d.stima_deg);
    d.stima_errore = t["stima_distanza"]["errore"].value_or(d.stima_errore);
    if (d.bande.empty()) throw std::runtime_error("localizzatore: " + percorso + ": nessuna sottobanda");
    for (const auto& b : d.bande)
        if (b.nome.empty() || b.f_max <= b.f_min) throw std::runtime_error("localizzatore: " + percorso + ": sottobanda senza nome o vuota");
    for (const auto& n : d.di_serie)
        if (!trova_banda(d.bande, n)) throw std::runtime_error("localizzatore: " + percorso + ": sottobanda di serie sconosciuta " + n);
    return d;
}

const Emettitore* Localizzatore::trova(int indice) const {
    for (const auto& e : sentiti_)
        if (e.indice == indice) return &e;
    return nullptr;
}

void Localizzatore::passo(double dt, const std::array<double, 3>& pos, const std::array<double, 3>& avanti, const std::array<double, 3>& destra,
                          const std::array<double, 3>& giu, const std::array<std::string, 2>& sottobande, int acceso, const std::vector<RadarSentibile>& radar,
                          const Terreno& terreno) {
    std::vector<Emettitore> ora;
    std::vector<Traccia> tracce;
    if (acceso > 0)
        for (const RadarSentibile& r : radar) {
            if (!r.acceso) continue;
            // la sottobanda: la prima delle accese che lo copre
            std::string banda;
            for (int k = 0; k < 2; ++k)
                if ((acceso & (1 << k)) && copre(d_.bande, sottobande[static_cast<std::size_t>(k)], r.f_ghz)) {
                    banda = sottobande[static_cast<std::size_t>(k)];
                    break;
                }
            if (banda.empty()) continue;
            const std::array<double, 3> v{r.x - pos[0], r.y - pos[1], r.z - pos[2]};
            const double dist = std::max(std::sqrt(punto3(v, v)), 1.0);
            if (dist > d_.portata_max_m) continue;
            const double fx = punto3(v, avanti) / dist, fy = punto3(v, destra) / dist, fz = punto3(v, giu) / dist;
            if (fx <= 0.0) continue;
            const double az = std::atan2(fy, fx) / G, el = std::atan2(-fz, fx) / G;
            if (std::abs(az) > d_.campo_az_deg || el < d_.el_min_deg || el > d_.el_max_deg) continue;
            if (!Radar::linea_di_vista(terreno, r.x, r.y, r.z, pos[0], pos[1], pos[2])) continue;
            // la potenza che arriva, come la Beryoza (dossier 06 §6.1): il lobo principale solo se il radar guarda noi, se no i lobi laterali
            const double lambda = 0.299792458 / r.f_ghz;
            const double pr = 10.0 * std::log10(std::max(r.potenza_kw, 1e-6) * 1e6) + r.guadagno_dbi + d_.guadagno_dbi - d_.perdite_db +
                              20.0 * std::log10(lambda / (4.0 * std::numbers::pi * dist)) + (r.su_di_noi ? 0.0 : r.lobi_laterali_db);
            if (pr < d_.sensibilita_dbm) continue;
            Emettitore e;
            e.indice = r.indice;
            e.az = az + d_.errore_deg * scarto(seme_, r.indice, 1);
            e.el = el + d_.errore_deg * scarto(seme_, r.indice, 2);
            e.x = r.x, e.y = r.y, e.z = r.z;
            e.f_ghz = r.f_ghz;
            e.banda = banda;
            e.tipo = r.onda_continua ? 'X' : 0;   // la stessa libreria della Beryoza: riconosce l'onda continua dell'HAWK, il resto resta senza lettera
            // la distanza: dalla lista, se è una voce nota; se no dal rilievo che cambia, dopo un po' e se l'aereo si è spostato abbastanza di traverso
            const double rilevamento = std::atan2(v[0], v[1]) / G;
            const auto it = std::find_if(tracce_.begin(), tracce_.end(), [&](const Traccia& q) { return q.indice == r.indice; });
            Traccia q = it != tracce_.end() ? *it : Traccia{r.indice, 0.0, rilevamento};
            q.s += dt;
            tracce.push_back(q);
            e.sentito_s = q.s;
            if (r.dist_lista_m > 0.0) e.distanza_m = r.dist_lista_m;
            else if (q.s >= d_.stima_s && std::abs(std::remainder(rilevamento - q.rilevamento_0, 360.0)) >= d_.stima_deg)
                e.distanza_m = dist * (1.0 + d_.stima_errore * scarto(seme_, r.indice, 3));
            ora.push_back(e);
        }
    sentiti_ = std::move(ora);
    tracce_ = std::move(tracce);
}

}  // namespace prizrak
