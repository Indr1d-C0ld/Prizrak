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
    m.getto_m_s_ = t["getto_m_s"].value_or(m.getto_m_s_);
    m.getto_m_ = t["getto_m"].value_or(m.getto_m_);
    m.giro_gradi_ = t["giro_gradi"].value_or(m.giro_gradi_);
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
        r.vento_da = coppia(v["vento_da_gradi"]);
        r.celle_ora = coppia(v["celle_ora"]);
        r.umidita_quota = v["umidita_quota"].value_or(r.umidita_quota);
        r.vento_medio = v["vento_medio"].value_or(true);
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

StatoMeteo Meteo::stato(const Regime& r, double f, double ora_giorno, double tempo_h, bool col_vento) const {
    StatoMeteo s;
    s.regime = r.nome;
    s.visibilita_m = r.visibilita.at(f);
    s.pioggia_mm_h = std::max(r.pioggia.at(f), 0.0);
    if (r.pioggia_ore < 1.0 && estrai(seme_, static_cast<std::uint64_t>(tempo_h), 7) > r.pioggia_ore) s.pioggia_mm_h = 0.0;
    s.vento_m_s = r.vento.at(f);
    s.vento_da_gradi = r.vento_da.at(f);
    s.vento_medio = r.vento_medio;
    s.umidita_quota = r.umidita_quota;
    s.tempo_h = tempo_h;
    s.getto_m_s = getto_m_s_, s.getto_m = getto_m_, s.giro_gradi = giro_gradi_;
    for (const Strato& q : r.strati) {
        StratoNube n;
        n.base = suolo_m_ + q.base.at(f), n.cima = suolo_m_ + q.cima.at(f);
        n.copertura = q.copertura.at(f);
        n.scala = q.scala;
        if (col_vento) {
            // le nubi vanno col vento che c'è a metà dello strato, nella sua direzione (0.73.1). Chi simula e chi disegna leggono lo stesso campo
            const auto v = s.vento_a(0.5 * (q.base.at(f) + q.cima.at(f)));
            n.scarto_x = v[0] * tempo_h * 3600.0, n.scarto_y = v[1] * tempo_h * 3600.0;
        } else {
            // fino alla 0.73.0: tre volte il vento al suolo (STIMA), e sempre verso ovest, qualunque fosse la direzione
            n.scarto_x = -3.0 * s.vento_m_s * tempo_h * 3600.0;
        }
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

StatoMeteo Meteo::a(int giorno_anno, double ora, bool col_vento) const {
    if (tratti_.empty()) return {};
    const double h = (giorno_anno - 1) * 24.0 + ora;
    const auto it = std::upper_bound(tratti_.begin(), tratti_.end(), h, [](double v, const Tratto& t) { return v < t.fine_h; });
    const Tratto& t = it == tratti_.end() ? tratti_.back() : *it;
    const double f = std::clamp((h - t.inizio_h) / std::max(t.fine_h - t.inizio_h, 1e-6), 0.0, 1.0);
    const Regime& r = regimi_[static_cast<std::size_t>(t.regime)];
    StatoMeteo o = stato(r, f, std::fmod(ora + 24.0, 24.0), h, col_vento);
    aggiungi_celle(o, r, f, giorno_anno, h);
    return o;
}

void Meteo::aggiungi_celle(StatoMeteo& s, const Regime& r, double f, int giorno_anno, double h) const {
    // La stagione: in luglio tutte, d'inverno un ottavo (dossier 07 §2.2 e §3.7; STIMA [B]). Ogni ora del teatro ha le sue, dal seme: nascono a caso nel riquadro, vivono fra mezz'ora e un'ora
    const double c = std::cos(2.0 * 3.141592653589793 * (giorno_anno - 196) / 365.0), stagione = 0.12 + 0.88 * std::max(c, 0.0) * std::max(c, 0.0);
    const double per_ora = r.celle_ora.at(f) * stagione;
    if (per_ora <= 0.0) return;
    const auto corre = s.vento_a(3000.0);   // la cella va col vento di 3 km
    for (int ora = static_cast<int>(h) - 1; ora <= static_cast<int>(h); ++ora) {
        const auto k = static_cast<std::uint64_t>(std::max(ora, 0)) + 100000u;
        const double intere = std::floor(per_ora);
        const int quante = static_cast<int>(intere) + (estrai(seme_, k, 20) < per_ora - intere ? 1 : 0);
        for (int i = 0; i < quante; ++i) {
            const auto q = static_cast<std::uint64_t>(i);
            CellaMeteo m;
            m.nascita_h = ora + estrai(seme_, k + q * 7u, 21);
            m.vita_h = 0.5 + 0.5 * estrai(seme_, k + q * 7u, 22);
            if (h <= m.nascita_h || h >= m.nascita_h + m.vita_h) continue;
            m.x0 = -180000.0 + 360000.0 * estrai(seme_, k + q * 7u, 23);
            m.y0 = -183000.0 + 366000.0 * estrai(seme_, k + q * 7u, 24);
            m.raggio_m = 2500.0 + 7500.0 * estrai(seme_, k + q * 7u, 25);       // diametro 5–20 km
            m.base_m = 500.0 + 1000.0 * estrai(seme_, k + q * 7u, 26);
            m.cima_m = 8000.0 + 4000.0 * estrai(seme_, k + q * 7u, 27);
            m.dbz = 45.0 + 15.0 * estrai(seme_, k + q * 7u, 28);                // STIMA [B]: un temporale forte
            m.ve = corre[0], m.vn = corre[1];
            s.celle.push_back(m);
        }
    }
}

std::array<double, 2> StatoMeteo::vento_a(double h) const {
    if (!vento_medio) return {0.0, 0.0};
    const double a = std::max(h, 6.0), vicino = vento_m_s * std::pow(std::min(a, 1000.0) / 6.0, 0.143);   // Hellmann, terreno aperto (STIMA [B])
    double v = vicino;
    if (a > 1000.0) {
        const double f = std::min((a - 1000.0) / std::max(getto_m - 1000.0, 1.0), 1.0), getto = getto_m_s * std::clamp(vento_m_s / 4.0, 0.6, 1.6);
        v = vicino + (getto - vicino) * f;
    }
    const double da = (vento_da_gradi + giro_gradi * std::min(a / getto_m, 1.0)) * 3.141592653589793 / 180.0;
    return {-v * std::sin(da), -v * std::cos(da)};
}

namespace {
// Una macchia dolce, da 0 a 1, sul piano: interpolazione di valori da un reticolo
double chiazza(double x, double y, double lato) {
    const double fx = x / lato, fy = y / lato, ax = std::floor(fx), ay = std::floor(fy), u = fx - ax, v = fy - ay;
    const auto nodo = [](double i, double j) { return estrai(1986, static_cast<std::uint64_t>(static_cast<std::int64_t>(i) + 100000), static_cast<std::uint64_t>(static_cast<std::int64_t>(j) + 100000)); };
    const double su = u * u * (3 - 2 * u), sv = v * v * (3 - 2 * v);
    return (nodo(ax, ay) * (1 - su) + nodo(ax + 1, ay) * su) * (1 - sv) + (nodo(ax, ay + 1) * (1 - su) + nodo(ax + 1, ay + 1) * su) * sv;
}
double mm_da_dbz(double dbz) { return std::pow(std::pow(10.0, dbz / 10.0) / 200.0, 1.0 / 1.6); }
double dbz_da_mm(double r) { return r <= 0.0 ? -30.0 : 10.0 * std::log10(200.0 * std::pow(r, 1.6)); }
}  // namespace

double StatoMeteo::pioggia_a(double x, double y) const {
    double r = 0.0;
    if (pioggia_mm_h > 0.0) {
        // lo strato piove a chiazze di una trentina di km, che vanno col vento di 3 km; la media resta quella del regime
        const auto corre = vento_a(3000.0);
        const double n = chiazza(x - corre[0] * tempo_h * 3600.0, y - corre[1] * tempo_h * 3600.0, 30000.0);
        r = pioggia_mm_h * std::clamp(2.2 * n - 0.1, 0.0, 2.0);
    }
    for (const CellaMeteo& c : celle) {
        const double f = c.vive(tempo_h);
        if (f <= 0.0) continue;
        const double d = std::hypot(x - c.x(tempo_h), y - c.y(tempo_h)) / std::max(c.raggio_m * (0.5 + 0.5 * f), 1.0);
        if (d < 2.0) r = std::max(r, mm_da_dbz(c.dbz - 20.0 * (1.0 - f) - 12.0 * d * d));   // giovane o morente rende 20 dB meno (STIMA [B])
    }
    return r;
}

double StatoMeteo::dbz_a(double x, double y, double z) const {
    double dbz = -30.0;
    if (pioggia_mm_h > 0.0) {
        double cima = 0.0;
        for (const StratoNube& n : strati) cima = std::max(cima, n.cima);
        if (z <= cima) {
            const auto corre = vento_a(3000.0);
            const double n = chiazza(x - corre[0] * tempo_h * 3600.0, y - corre[1] * tempo_h * 3600.0, 30000.0);
            dbz = dbz_da_mm(pioggia_mm_h * std::clamp(2.2 * n - 0.1, 0.0, 2.0));
        }
    }
    for (const CellaMeteo& c : celle) {
        const double f = c.vive(tempo_h);
        if (f <= 0.0 || z > c.cima_m) continue;
        const double d = std::hypot(x - c.x(tempo_h), y - c.y(tempo_h)) / std::max(c.raggio_m * (0.5 + 0.5 * f), 1.0);
        // in alto è ghiaccio, e rende meno: 10 dB sopra i 2/3 della cima (STIMA [B])
        const double alto = z > c.cima_m * 0.66 ? 10.0 : 0.0;
        if (d < 2.0) dbz = std::max(dbz, c.dbz - 20.0 * (1.0 - f) - 12.0 * d * d - alto);
    }
    return dbz;
}

const CellaMeteo* StatoMeteo::cella_a(double x, double y, double z) const {
    for (const CellaMeteo& c : celle) {
        const double f = c.vive(tempo_h);
        if (f <= 0.1 || z > c.cima_m || z < c.base_m * 0.5) continue;
        if (std::hypot(x - c.x(tempo_h), y - c.y(tempo_h)) < c.raggio_m * (0.5 + 0.5 * f)) return &c;
    }
    return nullptr;
}

double temperatura_aria(int giorno_anno, double z) {
    // quote in km; al suolo STIMA [B], gli altri livelli sono la tabella del dossier
    static constexpr double Z[] = {0.0, 1.5, 3.0, 5.5, 9.0, 10.4, 11.8};
    static constexpr double GEN[] = {-1.0, -3.7, -10.9, -26.5, -51.2, -57.2, -59.6};
    static constexpr double LUG[] = {17.0, 9.5, 1.0, -14.3, -41.2, -49.3, -52.8};
    const double km = std::clamp(z / 1000.0, 0.0, 11.8);
    int i = 0;
    while (i < 5 && km > Z[i + 1]) ++i;
    const double f = (km - Z[i]) / (Z[i + 1] - Z[i]);
    const double estate = 0.5 + 0.5 * std::cos(2.0 * 3.141592653589793 * (giorno_anno - 196) / 365.0);
    const double g = GEN[i] + (GEN[i + 1] - GEN[i]) * f, l = LUG[i] + (LUG[i + 1] - LUG[i]) * f;
    return g + (l - g) * estate;
}

bool scia_si_forma(double t_c, double z, double u, double eta) {
    const double p = z < 11000.0 ? 101325.0 * std::pow(1.0 - 2.25577e-5 * z, 5.25588) : 22632.0 * std::exp(-(z - 11000.0) / 6341.6);
    const double G = 1.25 * 1004.0 * p / (0.622 * 43.2e6 * (1.0 - eta));
    if (G <= 0.053) return false;
    const double l = std::log(G - 0.053), t_lm = -46.46 + 9.43 * l + 0.72 * l * l;
    if (t_c >= t_lm) return false;
    const auto e_l = [](double c) {
        const double T = c + 273.15;
        return 100.0 * std::exp(-6096.9385 / T + 16.635794 - 2.711193e-2 * T + 1.673952e-5 * T * T + 2.433502 * std::log(T));
    };
    // la soglia con quell'umidità: la retta di mescolamento tocca la curva a U · e_L
    double a = t_lm - 40.0, b = t_lm;
    const double e_m = e_l(t_lm);
    for (int i = 0; i < 30; ++i) {
        const double m = 0.5 * (a + b);
        (e_m - G * (t_lm - m) - std::clamp(u, 0.0, 1.0) * e_l(m) > 0.0 ? b : a) = m;
    }
    return t_c <= 0.5 * (a + b);
}

double estinzione_laser_km(double v) {
    const double q = v > 50.0 ? 1.6 : v > 6.0 ? 1.3 : v > 1.0 ? 0.16 * v + 0.34 : v > 0.5 ? v - 0.5 : 0.0;
    return 3.912 / std::max(v, 0.01) * std::pow(1.06 / 0.55, -q);
}

std::vector<std::string> Meteo::nomi_regimi() const {
    std::vector<std::string> r;
    for (const Regime& g : regimi_) r.push_back(g.nome);
    return r;
}

bool Meteo::ha_regime(const std::string& nome) const {
    return std::any_of(regimi_.begin(), regimi_.end(), [&](const Regime& r) { return r.nome == nome; });
}

StatoMeteo Meteo::fisso(const std::string& regime) const {
    for (const Regime& r : regimi_)
        if (r.nome == regime) return stato(r, 0.5, 12.0, 0.0, false);
    throw std::runtime_error("meteo: regime sconosciuto: " + regime);
}

StatoMeteo Meteo::fisso(const std::string& regime, int giorno_anno, double ora) const {
    // i valori restano quelli di metà vita, e il mezzogiorno (niente nebbia della notte); passa solo il tempo, per ciò che si muove
    const double h = (giorno_anno - 1) * 24.0 + ora;
    for (const Regime& r : regimi_)
        if (r.nome == regime) {
            StatoMeteo o = stato(r, 0.5, 12.0, h, true);
            aggiungi_celle(o, r, 0.5, giorno_anno, h);
            return o;
        }
    throw std::runtime_error("meteo: regime sconosciuto: " + regime);
}

std::string Meteo::previsione(int giorno_anno, double ora, const StatoMeteo& vero) const {
    // base delle nubi sbagliata di una classe nel 20% dei casi, visibilità nel 25% (dossier 07 §3.8, a 6 ore)
    const std::uint64_t k = static_cast<std::uint64_t>(giorno_anno) * 100 + static_cast<std::uint64_t>(ora);
    const auto intero = [](double v) { return std::to_string(static_cast<int>(std::lround(v))); };
    std::string testo;
    // 0.73.1: la base è quella più bassa (НГО, dossier 07 §3.8), non quella del primo strato del file, che nel prefrontale è lo strato alto.
    // La nebbia delle valli non è una nube: ha la sua voce, e non entra né nella base né negli ottavi. Solo testo del briefing
    const std::size_t nubi = vero.strati.size() - (vero.nebbia && !vero.strati.empty() ? 1 : 0);   // la nebbia è sempre l'ultimo strato
    if (nubi == 0) {
        testo = "sereno,";
    } else {
        double base = 1e9, libero = 1.0;
        for (std::size_t i = 0; i < nubi; ++i) base = std::min(base, vero.strati[i].base - suolo_m_), libero *= 1.0 - vero.strati[i].copertura;
        if (estrai(seme_, k, 3) < 0.2) base *= estrai(seme_, k, 4) < 0.5 ? 0.6 : 1.5;
        testo = intero((1.0 - libero) * 8.0) + "/8 di nubi, base " + intero(std::max(std::round(base / 50.0) * 50.0, 0.0)) + " m,";
    }
    double vis = vero.visibilita_m / 1000.0;
    if (estrai(seme_, k, 5) < 0.25) vis *= estrai(seme_, k, 6) < 0.5 ? 0.6 : 1.6;
    testo += " visibilità " + intero(std::max(vis, 1.0)) + " km,";
    if (vero.pioggia_mm_h > 0.0) testo += " pioggia,";
    if (vero.nebbia) testo += " nebbia nelle valli,";
    return testo + " vento " + intero(vero.vento_m_s) + " m/s.";
}

bool nebbia_locale(int giorno_anno, double x, double y, double z_suolo) {
    // rumore a valori su una griglia di 60 km, nuovo ogni giorno. Sotto i 200 m la nebbia è più probabile, sopra i 600 m quasi mai: STIMA
    constexpr double CELLA_M = 60000.0, SOGLIA = 0.5;
    const auto nodo = [giorno_anno](std::int64_t i, std::int64_t j) {
        std::uint64_t z = static_cast<std::uint64_t>(i) * 0x9E3779B97F4A7C15ull ^ static_cast<std::uint64_t>(j) * 0xC2B2AE3D27D4EB4Full ^ static_cast<std::uint64_t>(giorno_anno) * 0x165667B19E3779F9ull;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return static_cast<double>((z ^ (z >> 31)) >> 11) * 0x1.0p-53;
    };
    const double u = x / CELLA_M, v = y / CELLA_M, fu = std::floor(u), fv = std::floor(v), a = u - fu, b = v - fv;
    const auto i = static_cast<std::int64_t>(fu), j = static_cast<std::int64_t>(fv);
    const double f = (nodo(i, j) * (1.0 - a) + nodo(i + 1, j) * a) * (1.0 - b) + (nodo(i, j + 1) * (1.0 - a) + nodo(i + 1, j + 1) * a) * b;
    return f + (200.0 - z_suolo) / 1000.0 > SOGLIA;
}

}  // namespace prizrak
