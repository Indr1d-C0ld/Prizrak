#include "rakurs.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <numbers>
#include <stdexcept>

#include "nucleo/casuale.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;

void leggi_pellicola(const toml::table* q, DatiRakurs::Pellicola& p, const std::string& file, const char* nome) {
    if (!q) return;
    const auto& t = *q;
    p.focale_mm = t["focale_mm"].value_or(p.focale_mm);
    p.diaframma = t["diaframma"].value_or(p.diaframma);
    p.campo_deg = t["campo_deg"].value_or(p.campo_deg);
    p.utile_deg = t["utile_deg"].value_or(p.utile_deg);
    p.striscia_quota = t["striscia_quota"].value_or(p.striscia_quota);
    p.linee_mm = t["linee_mm"].value_or(p.linee_mm);
    p.fotogrammi = t["fotogrammi"].value_or(p.fotogrammi);
    if (const auto* a = t["quota_m"].as_array(); a && a->size() == 2) p.quota_min = (*a)[0].value_or(p.quota_min), p.quota_max = (*a)[1].value_or(p.quota_max);
    p.posa_s = t["posa_s"].value_or(p.posa_s);
    p.compensazione = t["compensazione"].value_or(p.compensazione);
    p.vh_max = t["vh_max"].value_or(p.vh_max);
    p.lux_min = t["lux_min"].value_or(p.lux_min);
    p.sole_min_deg = t["sole_min_deg"].value_or(p.sole_min_deg);
    p.copertura_quota = t["copertura_quota"].value_or(p.copertura_quota);
    p.sovrapposizione = t["sovrapposizione"].value_or(p.sovrapposizione);
    p.intervallo_min_s = t["intervallo_min_s"].value_or(p.intervallo_min_s);
    p.depressione_deg = t["depressione_deg"].value_or(p.depressione_deg);
    p.rateo_max_deg_s = t["rateo_max_deg_s"].value_or(p.rateo_max_deg_s);
    if (const auto* a = t["immagine"].as_array(); a && a->size() == 2) p.w = (*a)[0].value_or(p.w), p.h = (*a)[1].value_or(p.h);
    if (p.focale_mm <= 0.0 || p.linee_mm <= 0.0 || p.fotogrammi < 1 || p.quota_min >= p.quota_max || p.w < 8 || p.h < 8 || p.w > 512 || p.h > 512 || p.sovrapposizione < 0.0 || p.sovrapposizione >= 1.0)
        throw std::runtime_error(file + ": [" + nome + "] ha un numero fuori campo");
}

}  // namespace

const char* nome_sensore(SensoreRakurs s) {
    switch (s) {
        case SensoreRakurs::obliqua: return "OBLIQUA";
        case SensoreRakurs::ir: return "IR A RIGHE";
        case SensoreRakurs::elint: return "ELINT";
        default: return "PANORAMICA";
    }
}

const char* sigla_sensore(SensoreRakurs s) {
    switch (s) {
        case SensoreRakurs::obliqua: return "OBL";
        case SensoreRakurs::ir: return "IR";
        case SensoreRakurs::elint: return "ELI";
        default: return "PAN";
    }
}

DatiRakurs::DatiRakurs() {
    obliqua.focale_mm = 1000.0, obliqua.diaframma = 7.0, obliqua.campo_deg = 17.0, obliqua.utile_deg = 8.5, obliqua.striscia_quota = 0.0, obliqua.linee_mm = 20.0;
    obliqua.fotogrammi = 250, obliqua.quota_min = 3000.0, obliqua.quota_max = 15000.0, obliqua.posa_s = 0.002, obliqua.compensazione = 0.95, obliqua.vh_max = 0.0;
    obliqua.lux_min = 12600.0, obliqua.sole_min_deg = 12.0, obliqua.copertura_quota = 0.0, obliqua.sovrapposizione = 0.6, obliqua.intervallo_min_s = 1.0;
    obliqua.depressione_deg = 15.0, obliqua.rateo_max_deg_s = 0.5, obliqua.w = 128, obliqua.h = 128;
}

DatiRakurs DatiRakurs::carica(const std::string& file) {
    DatiRakurs d;
    if (!std::filesystem::exists(file)) return d;
    toml::table t;
    try {
        t = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": " + std::string(e.description()));
    }
    d.massa_kg = t["contenitore"]["massa_kg"].value_or(d.massa_kg);
    d.apertura_s = t["finestrelle"]["apertura_s"].value_or(d.apertura_s);
    d.rcs_inferiore = t["finestrelle"]["rcs_inferiore"].value_or(d.rcs_inferiore);
    leggi_pellicola(t["panoramica"].as_table(), d.panoramica, file, "panoramica");
    leggi_pellicola(t["obliqua"].as_table(), d.obliqua, file, "obliqua");
    // l'utile dell'obliqua è il suo mezzo campo: lo scrive la carica, non il file
    d.obliqua.utile_deg = d.obliqua.campo_deg / 2.0;
    if (const auto* q = t["ir_righe"].as_table()) {
        auto& p = d.ir;
        const auto& r = *q;
        p.ifov_mrad = r["ifov_mrad"].value_or(p.ifov_mrad);
        p.utile_deg = r["utile_deg"].value_or(p.utile_deg);
        if (const auto* a = r["quota_m"].as_array(); a && a->size() == 2) p.quota_min = (*a)[0].value_or(p.quota_min), p.quota_max = (*a)[1].value_or(p.quota_max);
        p.pellicola_s = r["pellicola_s"].value_or(p.pellicola_s);
        p.righe_s = r["righe_s"].value_or(p.righe_s);
        p.sensibilita = r["sensibilita"].value_or(p.sensibilita);
        p.immagine_s = r["immagine_s"].value_or(p.immagine_s);
        if (const auto* a = r["immagine"].as_array(); a && a->size() == 2) p.w = (*a)[0].value_or(p.w), p.h = (*a)[1].value_or(p.h);
        if (p.ifov_mrad <= 0.0 || p.righe_s <= 0.0 || p.immagine_s <= 0.0 || p.quota_min >= p.quota_max || p.w < 8 || p.h < 8 || p.w > 512 || p.h > 512)
            throw std::runtime_error(file + ": [ir_righe] ha un numero fuori campo");
    }
    if (const auto* q = t["elint"].as_table()) {
        auto& e = d.elint;
        const auto& r = *q;
        if (const auto* a = r["banda_ghz"].as_array(); a && a->size() == 2) e.f_min_ghz = (*a)[0].value_or(e.f_min_ghz), e.f_max_ghz = (*a)[1].value_or(e.f_max_ghz);
        e.sensibilita_dbm = r["sensibilita_dbm"].value_or(e.sensibilita_dbm);
        e.guadagno_dbi = r["guadagno_dbi"].value_or(e.guadagno_dbi);
        e.perdite_db = r["perdite_db"].value_or(e.perdite_db);
        e.settore_deg = r["settore_deg"].value_or(e.settore_deg);
        e.el_deg = r["el_deg"].value_or(e.el_deg);
        e.nastro_h = r["nastro_h"].value_or(e.nastro_h);
        e.ascolto_s = r["ascolto_s"].value_or(e.ascolto_s);
        e.elenco_s = r["elenco_s"].value_or(e.elenco_s);
        e.analisi_h_per_h = r["analisi_h_per_h"].value_or(e.analisi_h_per_h);
        if (const auto* s = r["analisi"].as_table()) {
            const auto& a = *s;
            e.semiasse_max_km = a["semiasse_max_km"].value_or(e.semiasse_max_km);
            e.semiasse_min_km = a["semiasse_min_km"].value_or(e.semiasse_min_km);
            e.base_piena_km = a["base_piena_km"].value_or(e.base_piena_km);
            e.minimo_km = a["minimo_km"].value_or(e.minimo_km);
            e.rapporto_assi = a["rapporto_assi"].value_or(e.rapporto_assi);
            e.lati = a["lati"].value_or(e.lati);
            e.pausa_s = a["pausa_s"].value_or(e.pausa_s);
        }
        if (e.f_min_ghz >= e.f_max_ghz || e.ascolto_s <= 0.0 || e.semiasse_min_km > e.semiasse_max_km || e.minimo_km <= 0.0 || e.base_piena_km <= 0.0)
            throw std::runtime_error(file + ": [elint] ha un numero fuori campo");
    }
    if (d.massa_kg <= 0.0 || d.apertura_s < 0.0) throw std::runtime_error(file + ": [contenitore] o [finestrelle] fuori campo");
    return d;
}

double grd_pellicola(double distanza_m, double focale_mm, double linee_mm) { return distanza_m / (focale_mm * 1e-3 * linee_mm * 1e3); }

double grd_righe(double distanza_m, double ifov_mrad) { return 2.0 * ifov_mrad * 1e-3 * distanza_m; }

double intervallo_fotogrammi(double copertura_m, double sovrapposizione, double v_suolo, double intervallo_min_s) {
    if (v_suolo < 1.0) return 1e9;
    return std::max(copertura_m * (1.0 - sovrapposizione) / v_suolo, intervallo_min_s);
}

double copertura_obliqua(double distanza_m, double campo_deg) { return 2.0 * distanza_m * std::tan(campo_deg * 0.5 * G); }

std::array<double, 2> traverso_obliqua(double quota_m, double depressione_deg, double campo_deg) {
    const double vicino = std::min(depressione_deg + campo_deg * 0.5, 89.0), lontano = std::max(depressione_deg - campo_deg * 0.5, 0.5);
    return {quota_m / std::tan(vicino * G), quota_m / std::tan(lontano * G)};
}

std::string difetti_testo(std::uint8_t d) {
    static constexpr std::pair<std::uint8_t, const char*> N[] = {{D_QUOTA, "QUOTA"}, {D_LUCE, "LUCE"}, {D_MOSSO, "MOSSO"}, {D_FOSCHIA, "FOSCHIA"},
                                                                 {D_NUBE, "NUBE"}, {D_RATEO, "RATEO"}, {D_VH, "V/H"}, {D_TERMICO, "TERMICO"}};
    std::string s;
    for (const auto& [b, n] : N)
        if (d & b) s += (s.empty() ? "" : ", ") + std::string(n);
    return s;
}

std::string regime_ripetizione(int elaborazione, bool su_aereo) {
    // dossier 06 §3.3: bassa 0,25–4 kHz per la scoperta; media e alta per i caccia a impulsi Doppler. L'onda continua non ha impulsi
    if (elaborazione == 3) return "CONTINUA";
    if (elaborazione == 2) return su_aereo ? "MEDIA/ALTA" : "MEDIA";
    return "BASSA";
}

bool AnalisiElint::dentro() const {
    if (a_km <= 0.0 || b_km <= 0.0) return false;
    const double dx = (rx - ex) / 1000.0, dy = (ry - ey) / 1000.0, c = std::cos(asse_gradi * G), s = std::sin(asse_gradi * G);
    // l'asse lungo va verso (sin, cos) da nord in senso orario
    const double u = dx * s + dy * c, v = dx * c - dy * s;
    return (u * u) / (a_km * a_km) + (v * v) / (b_km * b_km) <= 1.0;
}

std::vector<AnalisiElint> analisi_elint(const std::vector<RigaElint>& righe, const DatiRakurs& d, std::uint64_t seme) {
    const DatiRakurs::Elint& e = d.elint;
    // le righe per radar, in ordine di prima riga: un radar che vola si conosce per nome
    std::vector<std::pair<std::string, std::vector<const RigaElint*>>> gruppi;
    std::map<std::string, std::size_t> dove;
    for (const RigaElint& r : righe) {
        // un radar d'un reparto, che non sta nella difesa, si conosce dal nome e dal posto (a 2 km)
        const std::string chiave = r.radar >= 0 ? "#" + std::to_string(r.radar) : r.nome + "@" + std::to_string(std::lround(r.rx / 2000.0)) + "," + std::to_string(std::lround(r.ry / 2000.0));
        auto it = dove.find(chiave);
        if (it == dove.end()) it = dove.emplace(chiave, gruppi.size()).first, gruppi.push_back({chiave, {}});
        gruppi[it->second].second.push_back(&r);
    }
    std::vector<AnalisiElint> o;
    for (std::size_t k = 0; k < gruppi.size(); ++k) {
        const auto& v = gruppi[k].second;
        AnalisiElint a;
        const RigaElint& p = *v.front();
        a.radar = p.radar, a.nome = p.nome, a.regime = p.regime, a.f_ghz = p.f_ghz;
        a.righe = static_cast<int>(v.size());
        a.rx = v.back()->rx, a.ry = v.back()->ry;
        a.t_primo = p.t, a.t_ultimo = v.back()->t;
        // le passate: un silenzio più lungo di pausa_s ne chiude una. La base: la strada fatta mentre lo si sentiva. La prua della passata più lunga
        bool destra = false, sinistra = false;
        double base = 0.0, base_max = 0.0, prua_x = 0.0, prua_y = 0.0, migliore_x = 0.0, migliore_y = 1.0;
        a.passate = 1;
        for (std::size_t i = 0; i < v.size(); ++i) {
            const RigaElint& r = *v[i];
            (r.lato > 0 ? destra : sinistra) = true;
            if (i > 0) {
                const RigaElint& q = *v[i - 1];
                if (r.t - q.t > e.pausa_s) {
                    ++a.passate;
                    base = prua_x = prua_y = 0.0;
                } else {
                    base += std::hypot(r.x - q.x, r.y - q.y);
                }
            }
            prua_x += std::sin(r.prua * G), prua_y += std::cos(r.prua * G);
            if (base >= base_max) base_max = base, migliore_x = prua_x, migliore_y = prua_y;
        }
        a.due_lati = destra && sinistra;
        a.base_km = base_max / 1000.0;
        const double f = std::clamp(a.base_km / e.base_piena_km, 0.0, 1.0);
        double semi = e.semiasse_max_km - (e.semiasse_max_km - e.semiasse_min_km) * f;
        semi /= std::sqrt(static_cast<double>(a.passate));
        if (a.due_lati) semi *= e.lati;
        a.a_km = std::max(semi, e.minimo_km);
        a.b_km = a.a_km * e.rapporto_assi;
        // l'asse lungo di traverso alla rotta della passata migliore: la distanza è ciò che si sa peggio
        a.asse_gradi = std::fmod(std::atan2(migliore_x, migliore_y) / G + 90.0 + 360.0, 180.0);
        // il centro: la verità spostata dentro l'ellisse, fino a sette decimi dei semiassi (PROPOSTA DI GIOCO), dal seme della sortita
        Casuale c(seme ^ 0xE11E7ull ^ (static_cast<std::uint64_t>(k + 1) * 0x9E3779B97F4A7C15ull) ^ static_cast<std::uint64_t>(a.radar + 7));
        const double u = (c.uniforme() * 2.0 - 1.0) * 0.7, w = (c.uniforme() * 2.0 - 1.0) * 0.7;
        const double s = std::sin(a.asse_gradi * G), co = std::cos(a.asse_gradi * G);
        a.ex = a.rx + (u * a.a_km * s + w * a.b_km * co) * 1000.0;
        a.ey = a.ry + (u * a.a_km * co - w * a.b_km * s) * 1000.0;
        o.push_back(std::move(a));
    }
    return o;
}

}  // namespace prizrak
