#include "difesa.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {

constexpr double GRADI = std::numbers::pi / 180.0;
constexpr double LAMPO_S = 0.15;                // la spia d'azimut resta accesa almeno 125 ms (dossier 02 §4.1)

[[noreturn]] void errore(const std::string& p, const std::string& cosa) { throw std::runtime_error(p + ": " + cosa); }

toml::table leggi(const std::string& p) {
    try {
        return toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
}

double scarto(std::uint64_t seme, std::uint64_t a, std::uint64_t b) {   // −1..1, deterministico
    std::uint64_t z = seme ^ (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-52 - 1.0;
}

}  // namespace

const char* nome_stato(StatoBatteria s) {
    switch (s) {
        case StatoBatteria::riposo: return "RIPOSO";
        case StatoBatteria::scoperta: return "SCOPERTA";
        case StatoBatteria::valutazione: return "VALUTAZIONE";
        case StatoBatteria::acquisizione: return "ACQUISIZIONE";
        case StatoBatteria::aggancio: return "AGGANCIO";
        case StatoBatteria::lancio: return "PRONTA AL LANCIO";
    }
    return "?";
}

DatiBeryoza DatiBeryoza::carica(const std::string& p) {
    const toml::table t = leggi(p);
    DatiBeryoza d;
    if (const auto* b = t["banda_ghz"].as_array(); b && b->size() >= 2) {
        d.f_min_ghz = (*b)[0].value<double>().value_or(d.f_min_ghz);
        d.f_max_ghz = (*b)[b->size() - 1].value<double>().value_or(d.f_max_ghz);
    }
    d.sensibilita_dbm = t["sensibilita_dbm"].value_or(d.sensibilita_dbm);
    d.sensibilita_cw_dbm = t["sensibilita_cw_dbm"].value_or(d.sensibilita_cw_dbm);
    d.guadagno_dbi = t["guadagno_dbi"].value_or(d.guadagno_dbi);
    d.perdite_db = t["perdite_db"].value_or(d.perdite_db);
    d.dinamica_db = t["dinamica_db"].value_or(d.dinamica_db);
    d.passo_db = t["passo_potenza_db"].value_or(d.passo_db);
    d.el_min_deg = t["el_min_deg"].value_or(d.el_min_deg);
    d.el_max_deg = t["el_max_deg"].value_or(d.el_max_deg);
    return d;
}

DifesaAerea::DifesaAerea(const std::string& dati, const std::string& scenario, const Terreno& terreno) : terreno_(terreno) {
    const toml::table sc = leggi(scenario);
    seme_ = static_cast<std::uint64_t>(sc["seme"].value_or(1986));
    std::map<std::string, std::string> radar_per_ruolo;
    if (const auto* r = sc["radar_per_ruolo"].as_table())
        for (const auto& [k, v] : *r) radar_per_ruolo[std::string(k.str())] = v.value_or(std::string{});
    if (const auto* c = sc["catena_ihawk"].as_table()) {
        valutazione_s_ = (*c)["valutazione_s"].value_or(valutazione_s_);
        acquisizione_max_s_ = (*c)["acquisizione_max_s"].value_or(acquisizione_max_s_);
        lancio_dopo_s_ = (*c)["lancio_dopo_aggancio_s"].value_or(lancio_dopo_s_);
        perdita_s_ = (*c)["perdita_s"].value_or(perdita_s_);
    }
    const auto* siti = sc["siti"].as_array();
    if (!siti) errore(scenario, "manca [[siti]]");
    for (const auto& n : *siti) {
        const auto* s = n.as_table();
        if (!s) continue;
        const std::string nome_sito = (*s)["sito"].value_or(std::string{});
        double cx = 0, cy = 0;
        terreno_.metri((*s)["lat"].value_or(0.0), (*s)["lon"].value_or(0.0), cx, cy);
        const std::string ps = dati + "/siti/" + nome_sito + ".toml";
        const toml::table st = leggi(ps);
        const auto* el = st["elementi"].as_array();
        if (!el) errore(ps, "manca [[elementi]]");
        for (const auto& e : *el) {
            const auto* x = e.as_table();
            if (!x) continue;
            const std::string mod = (*x)["modello"].value_or(std::string{});
            if (!modelli_.contains(mod))
                modelli_[mod] = std::make_unique<Modello>(Modello::carica(dati + "/modelli/" + mod + ".toml"));
            Istanza ist;
            ist.modello = modelli_[mod].get();
            ist.x = cx + (*x)["x"].value_or(0.0);
            ist.y = cy + (*x)["y"].value_or(0.0);
            ist.z = terreno_.quota(ist.x, ist.y);
            ist.prua = (*x)["prua"].value_or(0.0);
            ist.angoli.assign(ist.modello->parti.size(), 0.0);
            Elemento el_{istanze_.size(), -1, (*x)["ruolo"].value_or(std::string{})};
            if (const auto it = radar_per_ruolo.find(el_.ruolo); it != radar_per_ruolo.end()) {
                const int id = static_cast<int>(radar_.size()) + 1;
                radar_.push_back(std::make_unique<Radar>(DatiRadar::carica(dati + "/radar/" + it->second + ".toml"), id, ist.x,
                                                         ist.y, ist.z));
                el_.radar = static_cast<int>(radar_.size()) - 1;
            }
            istanze_.push_back(std::move(ist));
            elementi_.push_back(el_);
        }
    }
    const std::string spo = dati + "/sensori/spo15.toml";
    if (std::filesystem::exists(spo)) beryoza_ = DatiBeryoza::carica(spo);
}

void DifesaAerea::cambia(StatoBatteria s) {
    stato_ = s;
    t_stato_ = t_;
}

bool DifesaAerea::tracciato() const {
    return std::any_of(radar_.begin(), radar_.end(), [](const auto& r) { return r->traccia(1); });
}

void DifesaAerea::passo(double t, double dt, const BersaglioRadar& p, const FirmaRadar& firma, double prua_prizrak,
                        double rollio_prizrak) {
    t_ = t;
    const std::vector<BersaglioRadar> bersagli{p};
    for (auto& r : radar_) r->passo(t, dt, bersagli, firma, terreno_, seme_);

    // catena d'ingaggio dell'I-HAWK (dossier 04 §2.3): PAR e CWAR scoprono, l'ICC valuta, l'HPI acquisisce e aggancia
    bool scoperto = false;
    int hpi_libero = -1;
    for (const auto& e : elementi_) {
        if (e.radar < 0) continue;
        const Radar& r = *radar_[static_cast<std::size_t>(e.radar)];
        if ((e.ruolo == "par" || e.ruolo == "cwar") && r.traccia(p.id)) scoperto = true;
        if (e.ruolo == "hpi" && hpi_libero < 0) hpi_libero = e.radar;
    }
    const bool hpi_traccia = hpi_ >= 0 && radar_[static_cast<std::size_t>(hpi_)]->traccia(p.id);
    if (scoperto || hpi_traccia) t_ultima_traccia_ = t;
    const double nello_stato = t - t_stato_;
    auto rinuncia = [&] {
        if (hpi_ >= 0) radar_[static_cast<std::size_t>(hpi_)]->insegui(-1);
        hpi_ = -1;
        cambia(StatoBatteria::riposo);
    };
    switch (stato_) {
        case StatoBatteria::riposo:
        case StatoBatteria::scoperta:
            if (scoperto) cambia(StatoBatteria::valutazione);
            break;
        case StatoBatteria::valutazione:
            if (t - t_ultima_traccia_ > perdita_s_) rinuncia();
            else if (nello_stato >= valutazione_s_ && hpi_libero >= 0) {
                hpi_ = hpi_libero;
                radar_[static_cast<std::size_t>(hpi_)]->insegui(p.id);
                cambia(StatoBatteria::acquisizione);
            }
            break;
        case StatoBatteria::acquisizione:
            if (hpi_traccia) cambia(StatoBatteria::aggancio);
            else if (nello_stato > acquisizione_max_s_) {
                if (t - t_ultima_traccia_ > perdita_s_) rinuncia();
                else cambia(StatoBatteria::acquisizione);   // ritenta
            }
            break;
        case StatoBatteria::aggancio:
        case StatoBatteria::lancio:
            if (!hpi_traccia) cambia(StatoBatteria::acquisizione);
            else if (stato_ == StatoBatteria::aggancio && nello_stato >= lancio_dopo_s_) cambia(StatoBatteria::lancio);
            break;
    }

    // l'HPI si brandeggia verso il bersaglio che illumina (parte mobile del modello)
    for (const auto& e : elementi_) {
        if (e.radar < 0 || e.ruolo != "hpi") continue;
        Istanza& ist = istanze_[e.istanza];
        if (radar_[static_cast<std::size_t>(e.radar)]->emette_su(p.id) && !ist.angoli.empty()) {
            const double rilev = std::atan2(p.x - ist.x, p.y - ist.y) / GRADI;
            ist.angoli[0] = std::remainder(rilev - ist.prua, 360.0);
        }
    }

    // Beryoza: radar in banda, lobo principale sul Prizrak (o lobi laterali se forti), linea di vista
    contatti_.clear();
    for (std::size_t i = 0; i < radar_.size(); ++i) {
        const Radar& r = *radar_[i];
        const DatiRadar& d = r.dati();
        if (!r.acceso() || d.f_ghz < beryoza_.f_min_ghz || d.f_ghz > beryoza_.f_max_ghz) continue;
        const double dx = r.x() - p.x, dy = r.y() - p.y, dz = r.z() - p.z;
        const double dist = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
        const double el = std::asin(dz / dist) / GRADI;
        if (el > beryoza_.el_max_deg + std::abs(rollio_prizrak) || el < beryoza_.el_min_deg - std::abs(rollio_prizrak)) continue;
        if (!Radar::linea_di_vista(terreno_, r.x(), r.y(), r.z(), p.x, p.y, p.z)) continue;
        bool principale;
        if (d.tipo == TipoRadar::inseguimento) {
            principale = r.emette_su(p.id);
            if (!principale) continue;   // l'illuminatore spento o puntato altrove non si sente
        } else {
            const double verso_p = std::fmod(std::atan2(p.x - r.x(), p.y - r.y()) / GRADI + 360.0, 360.0);
            const double dietro = std::fmod(r.antenna() - verso_p + 360.0, 360.0);   // quanto il fascio è già passato
            principale = dietro < 360.0 * d.giri_min / 60.0 * LAMPO_S + d.fascio_az / 2.0 || dietro > 360.0 - d.fascio_az / 2.0;
        }
        const double lambda = 0.299792458 / d.f_ghz;
        // potenza ricevuta (dossier 06 §6.1): Pt + Gt + Gr − perdite + 20·log10(λ / 4πR), più i lobi laterali se il
        // fascio non è su di noi; soglia diversa per l'onda continua
        const double pr = 10.0 * std::log10(d.potenza_picco_kw * 1e6) + d.guadagno_dbi + beryoza_.guadagno_dbi - beryoza_.perdite_db +
                          20.0 * std::log10(lambda / (4.0 * std::numbers::pi * dist)) + (principale ? 0.0 : d.lobi_laterali_db);
        const double soglia = d.elaborazione == Elaborazione::cw ? beryoza_.sensibilita_cw_dbm : beryoza_.sensibilita_dbm;
        const double livello = pr - soglia;
        if (livello <= 0.0) continue;
        Contatto c;
        c.radar = static_cast<int>(i);
        const double vero = std::remainder(std::atan2(dx, dy) / GRADI - prua_prizrak, 360.0);
        // precisione dell'apparato: ±10° davanti entro ±50°, ±20° oltre, ±45° dietro; l'errore cambia piano
        const double precisione = std::abs(vero) <= 50.0 ? 10.0 : std::abs(vero) <= 110.0 ? 20.0 : 45.0;
        c.rilevamento = vero + precisione * scarto(seme_, i + 1, static_cast<std::uint64_t>(t * 2.0));
        c.livello_db = std::min(livello, beryoza_.dinamica_db);
        c.aggancio = r.emette_su(p.id);
        c.tipo = d.elaborazione == Elaborazione::cw ? 'X' : 0;
        contatti_.push_back(c);
    }
}

std::uint64_t DifesaAerea::impronta() const {
    std::uint64_t h = static_cast<std::uint64_t>(stato_) * 0x9E3779B97F4A7C15ull;
    for (const auto& r : radar_) h = (h ^ r->impronta()) * 1099511628211ull;
    return h;
}

}  // namespace prizrak
