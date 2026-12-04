#include "civili.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <numbers>
#include <stdexcept>

#include "difesa.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;

toml::table leggi(const std::string& file) {
    try {
        return toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": " + std::string(e.description()));
    }
}

bool lettera(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || static_cast<unsigned char>(c) >= 0x80; }

double uniforme(std::uint64_t a, std::uint64_t b, std::uint64_t c) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full) ^ (c * 0x165667B19E3779F9ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

std::array<double, 2> coppia(const toml::node_view<const toml::node>& n, std::array<double, 2> prima) {
    if (const auto* a = n.as_array(); a && a->size() >= 2) {
        prima[0] = (*a)[0].value<double>().value_or(prima[0]);
        prima[1] = (*a)[1].value<double>().value_or(prima[1]);
    }
    return prima;
}

double dal_tratto(double px, double py, double ax, double ay, double bx, double by) {
    const double vx = bx - ax, vy = by - ay, l2 = vx * vx + vy * vy;
    const double u = l2 > 0.0 ? std::clamp(((px - ax) * vx + (py - ay) * vy) / l2, 0.0, 1.0) : 0.0;
    return std::hypot(px - (ax + u * vx), py - (ay + u * vy));
}

double fra_tratti(const std::array<double, 2>& a, const std::array<double, 2>& b, const std::array<double, 2>& c, const std::array<double, 2>& d) {
    const auto lato = [](const std::array<double, 2>& p, const std::array<double, 2>& q, const std::array<double, 2>& r) { return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0]); };
    const double d1 = lato(a, b, c), d2 = lato(a, b, d), d3 = lato(c, d, a), d4 = lato(c, d, b);
    if (((d1 > 0) != (d2 > 0)) && ((d3 > 0) != (d4 > 0))) return 0.0;
    return std::min({dal_tratto(a[0], a[1], c[0], c[1], d[0], d[1]), dal_tratto(b[0], b[1], c[0], c[1], d[0], d[1]), dal_tratto(c[0], c[1], a[0], a[1], b[0], b[1]),
                     dal_tratto(d[0], d[1], a[0], a[1], b[0], b[1])});
}

}  // namespace

// --- i nomi ---

NomiVoli NomiVoli::carica(const std::string& file) {
    NomiVoli n;
    if (!std::filesystem::exists(file)) return n;
    const toml::table t = leggi(file);
    if (const auto* a = t["compagnia"].as_array())
        for (const auto& e : *a) {
            const auto* q = e.as_table();
            if (!q) continue;
            Voce v;
            v.vero = (*q)["vero"].value_or(std::string{});
            v.nome = (*q)["nome"].value_or(std::string{});
            v.compagnia = (*q)["compagnia"].value_or(std::string{});
            v.paese = (*q)["paese"].value_or(std::string{});
            v.sigla_vera = (*q)["sigla_vera"].value_or(std::string{});
            v.sigla = (*q)["sigla"].value_or(std::string{});
            if (v.vero.empty() || v.nome.empty()) throw std::runtime_error(file + ": una [[compagnia]] senza «vero» o «nome»");
            n.voci_.push_back(std::move(v));
        }
    std::stable_sort(n.voci_.begin(), n.voci_.end(), [](const Voce& a, const Voce& b) { return a.vero.size() > b.vero.size(); });
    return n;
}

std::string NomiVoli::mostra(const std::string& testo) const {
    if (voci_.empty()) return testo;
    std::string out;
    out.reserve(testo.size() + 16);
    for (std::size_t i = 0; i < testo.size();) {
        bool preso = false;
        if (i == 0 || !lettera(testo[i - 1]))
            for (const Voce& v : voci_) {
                const std::size_t n = v.vero.size();
                if (testo.compare(i, n, v.vero) != 0 || (i + n < testo.size() && lettera(testo[i + n]))) continue;
                out += v.nome;
                i += n;
                preso = true;
                break;
            }
        if (!preso) out += testo[i++];
    }
    return out;
}

// --- i numeri ---

DatiSegniCivili DatiSegniCivili::carica(const std::string& file) {
    DatiSegniCivili d;
    if (!std::filesystem::exists(file)) return d;
    const toml::table t = leggi(file);
    if (const auto* r = t["radar_meteo"].as_table()) {
        const auto& q = *r;
        d.f_ghz = q["f_ghz"].value_or(d.f_ghz);
        d.guadagno_db = q["guadagno_db"].value_or(d.guadagno_db);
        d.lobi_db = q["lobi_db"].value_or(d.lobi_db);
        d.fascio_el_deg = q["fascio_el_deg"].value_or(d.fascio_el_deg);
        d.inclinazione_deg = coppia(q["inclinazione_deg"], d.inclinazione_deg);
        d.settore_deg = q["settore_deg"].value_or(d.settore_deg);
        d.periodo_s = coppia(q["periodo_s"], d.periodo_s);
        d.lampo_s = q["lampo_s"].value_or(d.lampo_s);
        d.acceso_sereno = q["acceso_sereno"].value_or(d.acceso_sereno);
        d.acceso_nubi = q["acceso_nubi"].value_or(d.acceso_nubi);
        d.acceso_temporali = q["acceso_temporali"].value_or(d.acceso_temporali);
        d.quota_min_m = q["quota_min_m"].value_or(d.quota_min_m);
        if (const auto* a = q["tipo"].as_array())
            for (const auto& e : *a) {
                const auto* x = e.as_table();
                if (!x) continue;
                TipoRadarMeteo k;
                k.settore_deg = d.settore_deg, k.periodo_s = d.periodo_s;
                if (const auto* l = (*x)["tipi"].as_array())
                    for (const auto& s : *l)
                        if (const auto v = s.value<std::string>()) k.tipi.push_back(*v);
                k.kw = (*x)["kw"].value_or(k.kw);
                k.settore_deg = (*x)["settore_deg"].value_or(k.settore_deg);
                k.periodo_s = coppia((*x)["periodo_s"], k.periodo_s);
                d.tipi_radar_meteo.push_back(std::move(k));
            }
    }
    if (const auto* c = t["coincidenza"].as_table()) {
        d.finestra_s = (*c)["finestra_s"].value_or(d.finestra_s);
        d.distanza_m = (*c)["distanza_km"].value_or(d.distanza_m / 1000.0) * 1000.0;
    }
    if (const auto* p = t["patto"].as_table()) {
        d.patto_quota_m = (*p)["quota_m"].value_or(d.patto_quota_m);
        d.un_piano_un_eco = (*p)["un_piano_un_eco"].value_or(d.un_piano_un_eco);
    }
    if (const auto* p = t["previsto"].as_table()) {
        d.previsto_vicino_m = (*p)["vicino_km"].value_or(d.previsto_vicino_m / 1000.0) * 1000.0;
        d.previsto_aerovie = (*p)["aerovie"].value_or(d.previsto_aerovie);
    }
    return d;
}

const DatiSegniCivili::TipoRadarMeteo* DatiSegniCivili::radar_meteo(const std::string& tipo) const {
    for (const auto& k : tipi_radar_meteo)
        if (std::find(k.tipi.begin(), k.tipi.end(), tipo) != k.tipi.end()) return &k;
    return nullptr;
}

// --- il radar meteo sull'SPO-15 ---

int tempo_per_radar_meteo(double copertura, double pioggia_mm_h, bool celle) {
    if (celle) return 2;
    return copertura >= 0.5 || pioggia_mm_h > 0.0 ? 1 : 0;
}

RadarMeteoVolo radar_meteo_del_volo(const DatiSegniCivili& d, const DatiSegniCivili::TipoRadarMeteo& t, std::uint64_t seme, int coda, int giorno, int tempo) {
    // un sale suo: non tocca nessun'altra estrazione del mondo
    constexpr std::uint64_t SALE = 0x0E10094ull;
    const std::uint64_t a = seme ^ SALE, b = static_cast<std::uint64_t>(coda) + 1, c = static_cast<std::uint64_t>(giorno + 1000);
    RadarMeteoVolo r;
    const double p = tempo >= 2 ? d.acceso_temporali : tempo == 1 ? d.acceso_nubi : d.acceso_sereno;
    r.acceso = uniforme(a, b, c * 4 + 0) < p;
    r.periodo_s = t.periodo_s[0] + (t.periodo_s[1] - t.periodo_s[0]) * uniforme(a, b, c * 4 + 1);
    r.fase_s = r.periodo_s * uniforme(a, b, c * 4 + 2);
    r.inclinazione_deg = d.inclinazione_deg[0] + (d.inclinazione_deg[1] - d.inclinazione_deg[0]) * uniforme(a, b, c * 4 + 3);
    return r;
}

std::vector<LampoMeteo> lampi_radar_meteo(const DatiSegniCivili& d, const DatiBeryoza& spo, const CalendarioAereo& cal, const std::function<PosaVolo(int)>& posa, double t_s,
                                          const Ricevitore& r, std::uint64_t seme, int tempo, const std::function<bool(double, double, double, double, double, double)>& vede) {
    std::vector<LampoMeteo> out;
    if (d.f_ghz < spo.f_min_ghz || d.f_ghz > spo.f_max_ghz) return out;   // fuori dalla banda dell'apparato: niente
    constexpr double C = 299792458.0;
    const double perdita_1m = 20.0 * std::log10(4.0 * std::numbers::pi * d.f_ghz * 1e9 / C);
    const auto& voli = cal.voli();
    for (std::size_t i = 0; i < voli.size(); ++i) {
        const VoloCalendario& v = voli[i];
        if (v.genere == GenereVolo::militare || v.colpito || !v.attivo(t_s)) continue;
        // spento a terra, in decollo e in atterraggio (STIMA)
        if (t_s < v.t_stacco + 60.0 || (v.atterra && t_s > v.t_contatto - 60.0)) continue;
        const DatiSegniCivili::TipoRadarMeteo* k = d.radar_meteo(cal.tipi()[static_cast<std::size_t>(v.tipo)].id);
        if (!k) continue;
        const PosaVolo p = posa(static_cast<int>(i));
        if (p.a_terra || p.z < d.quota_min_m) continue;
        const double dx = r.x - p.x, dy = r.y - p.y, dz = r.z - p.z, oriz = std::hypot(dx, dy), dist = std::hypot(oriz, dz);
        if (dist > 300000.0 || dist < 1.0) continue;
        const RadarMeteoVolo rm = radar_meteo_del_volo(d, *k, seme, v.coda, cal.giorno(), tempo);
        if (!rm.acceso) continue;
        // davanti a lui, dentro il settore della scansione
        if (std::abs(std::remainder(std::atan2(dx, dy) / G - p.prua, 360.0)) > k->settore_deg) continue;
        // la passata: il fascio è su di noi per un istante a ogni ciclo
        if (std::fmod(t_s + rm.fase_s, rm.periodo_s) >= d.lampo_s) continue;
        const double el = std::atan2(dz, oriz) / G;
        const bool fascio = std::abs(el - rm.inclinazione_deg) <= d.fascio_el_deg / 2.0;
        const double ricevuto = 10.0 * std::log10(k->kw * 1e6) + d.guadagno_db + (fascio ? 0.0 : d.lobi_db) + spo.guadagno_dbi - spo.perdite_db - perdita_1m - 20.0 * std::log10(dist);
        const double livello = ricevuto - spo.sensibilita_dbm;
        if (livello < 0.0) continue;
        // le antenne dell'SPO-15 coprono una fascia d'elevazione
        const double el_noi = -el;
        if (el_noi < spo.el_min_deg || el_noi > spo.el_max_deg) continue;
        const double ril = std::remainder(std::atan2(p.x - r.x, p.y - r.y) / G - r.prua_deg, 360.0);
        if (r.radar_emette && std::abs(ril) < 90.0) continue;
        if (vede && !vede(p.x, p.y, p.z, r.x, r.y, r.z)) continue;
        out.push_back({static_cast<int>(i), ril, livello, dist, !fascio});
    }
    return out;
}

// --- il rapporto e la coincidenza ---

void CoincidenzaRapporti::segno(double t, double x, double y, const std::string& che_cosa) {
    // uno ogni dieci secondi per chi basta: si guardano gli ultimi
    for (std::size_t i = segni_.size(), n = 0; i > 0 && n < 64; --i, ++n)
        if (segni_[i - 1].che_cosa == che_cosa && std::abs(t - segni_[i - 1].t) < 10.0) return;
    segni_.push_back({t, x, y, che_cosa});
}

void CoincidenzaRapporti::rapporto(double t, double x, double y, const std::string& chi, const std::string& testo) {
    rapporti_.push_back({t, x, y, chi, testo, false, {}});
    detti_.push_back(false);
}

std::vector<CoincidenzaRapporti::Rapporto> CoincidenzaRapporti::nuovi_coincidenti() {
    std::vector<Rapporto> out;
    for (std::size_t i = 0; i < rapporti_.size(); ++i) {
        Rapporto& r = rapporti_[i];
        if (r.coincide) continue;
        for (const Segno& s : segni_)
            if (std::abs(s.t - r.t) <= finestra_s_ && std::hypot(s.x - r.x, s.y - r.y) <= distanza_m_) {
                r.coincide = true;
                r.con = s.che_cosa;
                break;
            }
        if (r.coincide && !detti_[i]) {
            detti_[i] = true;
            out.push_back(r);
        }
    }
    return out;
}

int CoincidenzaRapporti::isolati() const {
    return static_cast<int>(std::count_if(rapporti_.begin(), rapporti_.end(), [](const Rapporto& r) { return !r.coincide; }));
}

// --- il traffico previsto ---

TrafficoPrevisto traffico_previsto(const CalendarioAereo& cal, const std::vector<std::array<double, 2>>& rotta, double t0_s, double t1_s, double vicino_m, int quante) {
    TrafficoPrevisto p;
    const int h0 = static_cast<int>(std::floor(t0_s / 3600.0)), h1 = static_cast<int>(std::floor(std::max(t1_s, t0_s) / 3600.0));
    p.ora0 = ((h0 % 24) + 24) % 24;
    p.in_aria.assign(static_cast<std::size_t>(h1 - h0 + 1), 0);
    // i punti con un nome: radiofari e aeroporti. Un vertice del piano è «sul» punto se ci sta a meno di 3 km
    struct Nome {
        std::string n;
        double x, y;
    };
    std::vector<Nome> nomi;
    for (const auto& q : cal.punti_nominati()) nomi.push_back({q.nome, q.x, q.y});
    for (const auto& a : cal.aeroporti())
        if (!a.fissato) nomi.push_back({a.id, a.x, a.y});
    const auto nome_di = [&](double x, double y) -> int {
        int meglio = -1;
        double d = 3000.0;
        for (std::size_t k = 0; k < nomi.size(); ++k)
            if (const double q = std::hypot(nomi[k].x - x, nomi[k].y - y); q < d) d = q, meglio = static_cast<int>(k);
        return meglio;
    };
    std::map<std::string, TrafficoPrevisto::Aerovia> vie;
    for (const VoloCalendario& v : cal.voli()) {
        if (v.genere == GenereVolo::militare || v.punti.empty()) continue;
        // l'orario: il volo com'è scritto, senza il suo ritardo
        const double da = v.t_partenza - v.ritardo_s, a = v.t_arrivo - v.ritardo_s;
        for (int h = h0; h <= h1; ++h)
            if (da < (h + 1) * 3600.0 && a > h * 3600.0) ++p.in_aria[static_cast<std::size_t>(h - h0)];
        if (rotta.size() < 2 || a < t0_s || da > t1_s) continue;
        int prima = -1;
        double t_prima = 0.0;
        for (const auto& q : v.punti) {
            const int k = nome_di(q.x, q.y);
            if (k < 0 || k == prima) continue;
            if (prima >= 0) {
                const std::array<double, 2> A{nomi[static_cast<std::size_t>(prima)].x, nomi[static_cast<std::size_t>(prima)].y}, B{nomi[static_cast<std::size_t>(k)].x, nomi[static_cast<std::size_t>(k)].y};
                double dmin = 1e18;
                for (std::size_t j = 0; j + 1 < rotta.size(); ++j) dmin = std::min(dmin, fra_tratti(A, B, rotta[j], rotta[j + 1]));
                const double tm = 0.5 * (t_prima + q.t) - v.ritardo_s;
                if (dmin <= vicino_m && tm >= t0_s && tm <= t1_s) {
                    const std::string& n1 = nomi[static_cast<std::size_t>(prima)].n;
                    const std::string& n2 = nomi[static_cast<std::size_t>(k)].n;
                    const std::string nome = n1 < n2 ? n1 + "–" + n2 : n2 + "–" + n1;
                    auto& w = vie[nome];
                    w.nome = nome;
                    if (w.per_ora.empty()) w.per_ora.assign(p.in_aria.size(), 0);
                    const int h = std::clamp(static_cast<int>(std::floor(tm / 3600.0)) - h0, 0, static_cast<int>(p.in_aria.size()) - 1);
                    ++w.per_ora[static_cast<std::size_t>(h)];
                    ++w.voli;
                }
            }
            prima = k, t_prima = q.t;
        }
    }
    for (auto& [n, w] : vie) p.aerovie.push_back(std::move(w));
    std::stable_sort(p.aerovie.begin(), p.aerovie.end(), [](const auto& a, const auto& b) { return a.voli > b.voli; });
    if (static_cast<int>(p.aerovie.size()) > quante) p.aerovie.resize(static_cast<std::size_t>(std::max(quante, 0)));
    return p;
}

std::vector<std::string> righe_traffico_previsto(const TrafficoPrevisto& p, bool alle) {
    // a matita, in maiuscolo: chi va a capo è il disegno, sulla larghezza del foglio
    const auto ora = [&](std::size_t i) { return std::to_string((p.ora0 + static_cast<int>(i)) % 24) + "H"; };
    const auto alle_ore = [&](std::size_t i) { return "ALLE " + std::to_string((p.ora0 + static_cast<int>(i)) % 24) + ": "; };
    std::vector<std::string> r;
    r.push_back("TRAFFICO CIVILE DALL'ORARIO (I RITARDI NON SI SANNO):");
    if (alle) {
        // 0.95 (D80): «ALLE 11: 58 VOLI, ALLE 12: 61» si legge; «11H 58» no
        std::string aria = "IN ARIA NEL TEATRO";
        for (std::size_t i = 0; i < p.in_aria.size(); ++i) aria += std::string(i ? ", " : ": ") + alle_ore(i) + std::to_string(p.in_aria[i]) + (i == 0 ? " VOLI" : "");
        r.push_back(aria + ".");
    } else {
        std::string aria = "IN ARIA NEL TEATRO:";
        for (std::size_t i = 0; i < p.in_aria.size(); ++i) aria += (i ? ", " : " ") + ora(i) + " " + std::to_string(p.in_aria[i]);
        r.push_back(aria + ".");
    }
    if (p.aerovie.empty()) {
        r.push_back("NESSUNA AEROVIA VICINO ALLA ROTTA.");
        return r;
    }
    std::string vie = alle ? "SULLE AEROVIE VICINO ALLA ROTTA:" : "VICINO ALLA ROTTA:";
    for (std::size_t k = 0; k < p.aerovie.size(); ++k) {
        const auto& w = p.aerovie[k];
        vie += (k ? "; " : " ") + w.nome;
        bool primo = true;
        for (std::size_t i = 0; i < w.per_ora.size(); ++i)
            if (w.per_ora[i] > 0) {
                if (alle) vie += std::string(primo ? " " : ", ") + alle_ore(i) + std::to_string(w.per_ora[i]) + (primo ? " VOLI" : "");
                else vie += (primo ? " " : ", ") + ora(i) + " " + std::to_string(w.per_ora[i]);
                primo = false;
            }
    }
    r.push_back(vie + ".");
    return r;
}

}  // namespace prizrak
