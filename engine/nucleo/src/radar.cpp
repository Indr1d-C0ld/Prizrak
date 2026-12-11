#include "nucleo/radar.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {

constexpr double GRADI = std::numbers::pi / 180.0;
constexpr double RAGGIO_EFFICACE = 4.0 / 3.0 * 6'371'000.0;   // terra di raggio 4/3 (dossier 06 §2.1)

[[noreturn]] void errore(const std::string& p, const std::string& cosa) { throw std::runtime_error(p + ": " + cosa); }

toml::table leggi(const std::string& p) {
    try {
        return toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
}

std::vector<double> vettore(const toml::node* n, const std::string& p, const std::string& k) {
    const auto* a = n ? n->as_array() : nullptr;
    if (!a) errore(p, "manca «" + k + "»");
    std::vector<double> v;
    for (const auto& e : *a) v.push_back(e.value<double>().value_or(0.0));
    return v;
}

// generatore a contatore: lo stesso numero per la stessa quadrupla, in qualunque ordine si valuti
double uniforme(std::uint64_t seme, std::uint64_t a, std::uint64_t b, std::uint64_t c) {
    std::uint64_t z = seme ^ (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full) ^ (c * 0x165667B19E3779F9ull);
    for (int i = 0; i < 2; ++i) {
        z += 0x9E3779B97F4A7C15ull;
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        z ^= z >> 31;
    }
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

// posizione e peso d'interpolazione lineare su un asse crescente
void posizione(const std::vector<double>& ax, double v, std::size_t& i, double& t) {
    if (ax.size() < 2 || v <= ax.front()) { i = 0; t = 0.0; return; }
    if (v >= ax.back()) { i = ax.size() - 2; t = 1.0; return; }
    i = static_cast<std::size_t>(std::upper_bound(ax.begin(), ax.end(), v) - ax.begin()) - 1;
    t = (v - ax[i]) / (ax[i + 1] - ax[i]);
}

}  // namespace

// --- calibrazione ---

double snr_richiesto_sw1(double pd, double pfa) { return std::log(pfa) / std::log(pd) - 1.0; }

double gamma_pioggia_db_km(double f, double mm_h) {
    // la tabella del dossier 06 §2.5: fra due righe si interpola sul logaritmo della frequenza
    static constexpr double F[] = {0.75, 1.3, 3.0, 5.5, 10.0, 15.0}, K[] = {2.5e-5, 3.5e-5, 1.39e-4, 3.9e-4, 0.0122, 0.0448}, A[] = {0.959, 0.998, 1.232, 1.650, 1.257, 1.123};
    if (mm_h <= 0.0) return 0.0;
    int i = 0;
    while (i < 4 && f > F[i + 1]) ++i;
    const double t = std::clamp(std::log(f / F[i]) / std::log(F[i + 1] / F[i]), 0.0, 1.0);
    return std::exp(std::log(K[i]) * (1.0 - t) + std::log(K[i + 1]) * t) * std::pow(mm_h, A[i] * (1.0 - t) + A[i + 1] * t);
}

double CampoPioggia::attenuazione_db(double ax, double ay, double bx, double by, double f) const {
    const double km = std::hypot(bx - ax, by - ay) / 1000.0;
    double db = 2.0 * gamma_pioggia_db_km(f, mm_h) * km;
    for (const Nucleo& n : nuclei) {
        // il tratto dentro il nucleo: la corda del cerchio
        const double ux = bx - ax, uy = by - ay, l2 = std::max(ux * ux + uy * uy, 1.0);
        const double t = std::clamp(((n.x - ax) * ux + (n.y - ay) * uy) / l2, 0.0, 1.0);
        const double dx = ax + ux * t - n.x, dy = ay + uy * t - n.y, d2 = dx * dx + dy * dy;
        if (d2 >= n.raggio * n.raggio) continue;
        const double corda = 2.0 * std::sqrt(n.raggio * n.raggio - d2) / 1000.0;
        db += 2.0 * gamma_pioggia_db_km(f, n.mm_h) * std::min(corda, km);
    }
    return db;
}

double CampoPioggia::mm_h_a(double x, double y) const {
    double r = mm_h;
    for (const Nucleo& n : nuclei)
        if (std::hypot(x - n.x, y - n.y) < n.raggio) r = std::max(r, n.mm_h);
    return r;
}

namespace {
// La SNR col percorso nella pioggia: attenuazione a due vie, e l'eco della pioggia attorno al bersaglio, che la lavorazione Doppler toglie solo in parte perché la pioggia si muove.
// η = 7·10⁻¹² f⁴ R^1,6 (dossier 06 §3.1 [M]); il volume è quello della cella di risoluzione: fascio circolare e 150 m in distanza, un impulso di 1 µs: STIMA [B]
double snr_nella_pioggia(double snr, double sigma, double r, const DatiRadar& d, const CampoPioggia& q, double ax, double ay, double bx, double by) {
    double s = snr * std::pow(10.0, -q.attenuazione_db(ax, ay, bx, by, d.f_ghz) / 10.0);
    const double mm = q.mm_h_a(bx, by);
    if (mm <= 0.0 || s <= 0.0) return s;
    const double f2 = d.f_ghz * d.f_ghz, eta = 7e-12 * f2 * f2 * std::pow(mm, 1.6);
    const double lato = r * std::max(d.fascio_az, 0.3) * 0.0174533;
    const double eco = eta * 0.785 * lato * lato * 150.0;
    const double toglie = d.elaborazione == Elaborazione::nessuna ? 1.0 : d.elaborazione == Elaborazione::mti ? 100.0 : 1000.0;   // STIMA [B]: 20 dB l'MTI, 30 il Doppler e l'onda continua
    const double sc = sigma * toglie / std::max(eco, 1e-12);
    return 1.0 / (1.0 / s + 1.0 / std::max(sc, 1e-12));
}
}  // namespace

double pd_sw1(double snr, double pfa) { return snr <= 0.0 ? 0.0 : std::pow(pfa, 1.0 / (1.0 + snr)); }

double DatiRadar::k_r() const {
    const double r = r_rif_km * 1000.0;
    return snr_richiesto_sw1(pd_rif, pfa) * r * r * r * r / sigma_rif;
}

DatiRadar DatiRadar::carica(const std::string& p) {
    const toml::table t = leggi(p);
    DatiRadar d;
    auto num = [&](const char* k, double& v) {
        if (const auto x = t[k].value<double>()) v = *x;
        else errore(p, std::string("manca «") + k + "»");
    };
    d.nome = t["nome"].value_or(std::string{"?"});
    d.banda = t["banda"].value_or(std::string{"?"});
    num("f_ghz", d.f_ghz);
    num("r_rif_km", d.r_rif_km);
    num("sigma_rif_m2", d.sigma_rif);
    num("pd_rif", d.pd_rif);
    num("pfa", d.pfa);
    const std::string tipo = t["tipo"].value_or(std::string{"rotante"});
    d.tipo = tipo == "settore" ? TipoRadar::settore : tipo == "inseguimento" ? TipoRadar::inseguimento : TipoRadar::rotante;
    d.giri_min = t["giri_min"].value_or(d.giri_min);
    d.settore_deg = t["settore_deg"].value_or(d.settore_deg);
    d.el_min = t["el_min_deg"].value_or(d.el_min);
    d.el_max = t["el_max_deg"].value_or(d.el_max);
    d.fascio_az = t["fascio_az_deg"].value_or(d.fascio_az);
    const std::string el = t["elaborazione"].value_or(std::string{"mti"});
    d.elaborazione = el == "nessuna" ? Elaborazione::nessuna : el == "pd" ? Elaborazione::pd : el == "cw" ? Elaborazione::cw
                                                                                                         : Elaborazione::mti;
    d.v_min = t["v_min_ms"].value_or(d.v_min);
    d.h_antenna = t["h_antenna_m"].value_or(d.h_antenna);
    d.risoluzione_m = t["risoluzione_m"].value_or(d.risoluzione_m);
    d.fascio_el = t["fascio_el_deg"].value_or(d.fascio_el);
    d.ssr_km = t["ssr_km"].value_or(d.ssr_km);
    d.ssr_portata_km = t["ssr_portata_km"].value_or(d.ssr_portata_km);
    d.portata_strumentale_km = t["portata_strumentale_km"].value_or(d.portata_strumentale_km);
    d.interrogatore_sovietico = t["interrogatore"].value_or(std::string{"icao"}) == "sovietico";
    d.falsi_per_ora = t["falsi_per_ora"].value_or(d.falsi_per_ora);
    if (const auto* mn = t["m_di_n"].as_array(); mn && mn->size() == 2) {
        d.m = static_cast<int>((*mn)[0].value<double>().value_or(2.0));
        d.n = static_cast<int>((*mn)[1].value<double>().value_or(3.0));
    }
    d.potenza_picco_kw = t["potenza_picco_kw"].value_or(d.potenza_picco_kw);
    d.lobi_laterali_db = t["lobi_laterali_db"].value_or(d.lobi_laterali_db);
    d.guadagno_dbi = t["guadagno_dbi"].value_or(d.guadagno_dbi);
    if (d.pd_rif <= 0.0 || d.pd_rif >= 1.0 || d.pfa <= 0.0 || d.pfa >= 1.0 || d.r_rif_km <= 0.0 || d.sigma_rif <= 0.0)
        errore(p, "calibrazione fuori campo (0 < pd_rif, pfa < 1; portata e σ positive)");
    if (d.m < 1 || d.n < d.m) errore(p, "m_di_n: serve 1 ≤ m ≤ n");
    return d;
}

// --- firma ---

FirmaRadar FirmaRadar::carica(const std::string& p) {
    const toml::table t = leggi(p);
    FirmaRadar f;
    f.bande_ = vettore(t.get("bande_ghz"), p, "bande_ghz");
    f.az_ = vettore(t.get("az_deg"), p, "az_deg");
    f.el_ = vettore(t.get("el_deg"), p, "el_deg");
    const auto* b = t["base_dbsm"].as_array();
    if (!b || b->size() != f.bande_.size()) errore(p, "base_dbsm: serve una tabella per banda");
    for (const auto& banda : *b) {
        const auto* righe = banda.as_array();
        if (!righe || righe->size() != f.el_.size()) errore(p, "base_dbsm: serve una riga per elevazione");
        for (const auto& r : *righe) {
            const auto* c = r.as_array();
            if (!c || c->size() != f.az_.size()) errore(p, "base_dbsm: serve un valore per azimut");
            for (const auto& v : *c) f.base_.push_back(v.value<double>().value_or(-40.0));
        }
    }
    if (const auto* pk = t["picchi"].as_array())
        for (const auto& n : *pk) {
            const auto* x = n.as_table();
            if (!x) continue;
            Picco pc{(*x)["az_deg"].value_or(90.0), (*x)["larghezza_deg"].value_or(1.5), (*x)["el_larghezza_deg"].value_or(8.0),
                     vettore(x->get("dbsm"), p, "picchi.dbsm")};
            if (pc.db.size() != f.bande_.size()) errore(p, "picchi: serve un valore per banda");
            f.picchi_.push_back(std::move(pc));
        }
    if (const auto* cf = t["configurazioni"].as_array())
        for (const auto& n : *cf) {
            const auto* x = n.as_table();
            if (!x) continue;
            const auto az = vettore(x->get("az_deg"), p, "configurazioni.az_deg");
            const auto el = vettore(x->get("el_deg"), p, "configurazioni.el_deg");
            const std::string nome = (*x)["nome"].value_or(std::string{"?"});
            auto it = std::find(f.nomi_conf_.begin(), f.nomi_conf_.end(), nome);
            if (it == f.nomi_conf_.end()) it = f.nomi_conf_.insert(f.nomi_conf_.end(), nome);
            Configurazione c{static_cast<int>(it - f.nomi_conf_.begin()), az.at(0), az.at(1), el.at(0), el.at(1),
                             vettore(x->get("db"), p, "configurazioni.db")};
            if (c.db.size() != f.bande_.size()) errore(p, "configurazioni: serve un valore per banda");
            f.conf_.push_back(std::move(c));
        }
    return f;
}

FirmaRadar FirmaRadar::costante(double sigma_m2) {
    FirmaRadar f;
    f.bande_ = {1.0};
    f.az_ = {0.0, 180.0};
    f.el_ = {-90.0, 90.0};
    f.base_.assign(4, 10.0 * std::log10(sigma_m2));
    return f;
}

FirmaRadar FirmaRadar::per_bande(const std::vector<double>& f_ghz, const std::vector<double>& sigma_m2) {
    FirmaRadar f;
    f.bande_ = f_ghz;
    f.az_ = {0.0, 180.0};
    f.el_ = {-90.0, 90.0};
    for (const double s : sigma_m2)
        for (int i = 0; i < 4; ++i) f.base_.push_back(10.0 * std::log10(s));
    return f;
}

int FirmaRadar::indice_configurazione(const std::string& nome) const {
    for (std::size_t i = 0; i < nomi_conf_.size(); ++i)
        if (nomi_conf_[i] == nome) return static_cast<int>(i);
    return -1;
}

double FirmaRadar::sigma_banda(std::size_t b, double az, double el, unsigned conf) const {
    // base in dBsm: Catmull-Rom in azimut con estensione speculare ai bordi (v(−1) = v(1), v(n) = v(n−2)), lineare in
    // elevazione (dossier 06 §4.4; tools/radar/README.md)
    std::size_t i = 0, j = 0;
    double ti = 0, tj = 0;
    posizione(el_, el, i, ti);
    posizione(az_, az, j, tj);
    const std::size_t na = az_.size(), base = b * el_.size() * na;
    auto V = [&](std::size_t r, long c) {
        if (c < 0) c = -c;
        if (c >= static_cast<long>(na)) c = 2 * static_cast<long>(na) - 2 - c;
        return base_[base + r * na + static_cast<std::size_t>(c)];
    };
    auto riga = [&](std::size_t r) {
        if (na < 2) return V(r, 0);
        const long k = static_cast<long>(j);
        const double p0 = V(r, k - 1), p1 = V(r, k), p2 = V(r, k + 1), p3 = V(r, k + 2), t = tj;
        return 0.5 * (2 * p1 + (-p0 + p2) * t + (2 * p0 - 5 * p1 + 4 * p2 - p3) * t * t + (-p0 + 3 * p1 - 3 * p2 + p3) * t * t * t);
    };
    const double db = el_.size() < 2 ? riga(0) : riga(i) * (1 - ti) + riga(i + 1) * ti;
    double s = std::pow(10.0, db / 10.0);
    for (const auto& p : picchi_) {
        const double a = (az - p.az) / p.larghezza, e = el / p.el_larghezza;
        s += std::pow(10.0, p.db[b] / 10.0) * std::exp(-0.5 * (a * a + e * e));
    }
    unsigned fatte = 0;   // le configurazioni che hanno già la loro riga
    for (const auto& c : conf_) {
        if (prima_riga_ && (fatte >> c.nome) & 1u) continue;
        if ((conf >> c.nome) & 1u && az >= c.az0 && az <= c.az1 && el >= c.el0 && el <= c.el1) {
            s *= std::pow(10.0, c.db[b] / 10.0);
            fatte |= 1u << c.nome;
        }
    }
    return s;
}

double FirmaRadar::sigma(double f_ghz, double az_deg, double el_deg, unsigned conf) const {
    double az = std::fmod(std::abs(az_deg), 360.0);
    if (az > 180.0) az = 360.0 - az;
    const double el = std::clamp(el_deg, -90.0, 90.0);
    if (bande_.size() == 1 || f_ghz <= bande_.front()) return sigma_banda(0, az, el, conf);
    if (f_ghz >= bande_.back()) return sigma_banda(bande_.size() - 1, az, el, conf);
    // interpolazione in dB e in log f tra le due bande vicine (dossier 06 §4.4)
    const auto k = static_cast<std::size_t>(std::upper_bound(bande_.begin(), bande_.end(), f_ghz) - bande_.begin()) - 1;
    const double t = std::log10(f_ghz / bande_[k]) / std::log10(bande_[k + 1] / bande_[k]);
    const double a = 10.0 * std::log10(sigma_banda(k, az, el, conf)), b = 10.0 * std::log10(sigma_banda(k + 1, az, el, conf));
    return std::pow(10.0, (a + (b - a) * t) / 10.0);
}

// --- radar ---

Radar::Radar(DatiRadar d, int id, double x, double y, double z_suolo, double prua_settore)
    : d_(std::move(d)), id_(id), x_(x), y_(y), z_(z_suolo + d_.h_antenna), prua_settore_(prua_settore) {
    k_r_ = d_.k_r();
    antenna_ = std::fmod(id * 47.0, 360.0);   // fasi diverse per radar diversi, deterministiche
}

Radar::Stato& Radar::stato(int id) {
    for (auto& s : stati_)
        if (s.id == id) return s;
    stati_.push_back({});
    stati_.back().id = id;
    return stati_.back();
}

bool Radar::traccia_senza_risposta() const {
    return std::any_of(stati_.begin(), stati_.end(), [](const Stato& s) { return s.traccia && s.codice < 0 && !s.annunciato; });
}

int Radar::senza_risposta_vicina() const {
    int id = 0;
    double meglio = 1e30;
    for (const Stato& s : stati_) {
        if (!s.traccia || s.codice >= 0 || s.annunciato) continue;
        const double d = std::hypot(s.ultima.x - x_, s.ultima.y - y_);
        if (d < meglio) meglio = d, id = s.id;
    }
    return id;
}

int Radar::senza_risposta_vicina(const std::function<bool(int)>& salta) const {
    if (!salta) return senza_risposta_vicina();
    int id = 0;
    double meglio = 1e30;
    for (const Stato& s : stati_) {
        if (!s.traccia || s.codice >= 0 || s.annunciato || salta(s.id)) continue;
        const double d = std::hypot(s.ultima.x - x_, s.ultima.y - y_);
        if (d < meglio) meglio = d, id = s.id;
    }
    return id;
}

const TracciaRadar* Radar::traccia_di(int id) const {
    for (const Stato& s : stati_)
        if (s.id == id && s.traccia) return &s.ultima;
    return nullptr;
}

void Radar::tracce(std::vector<TracciaRadar>& fuori) const {
    for (const Stato& s : stati_)
        if (s.traccia && s.ultima.t >= 0.0) fuori.push_back(s.ultima);
}

int Radar::nascoste(int id) const {
    for (const Stato& s : stati_)
        if (s.id == id) return s.nascoste;
    return 0;
}

bool Radar::traccia(int id) const {
    for (const auto& s : stati_)
        if (s.id == id) return acceso_ && s.traccia;   // spento (o distrutto) non traccia
    return false;
}

bool Radar::emette_su(int id) const { return acceso_ && d_.tipo == TipoRadar::inseguimento && inseguito_ == id; }

const std::vector<Passaggio>& Radar::storia(int id) const {
    static const std::vector<Passaggio> vuota;
    for (const auto& s : stati_)
        if (s.id == id) return s.storia;
    return vuota;
}

bool Radar::linea_di_vista(const Terreno& t, double xa, double ya, double za, double xb, double yb, double zb) {
    const double d = std::hypot(xb - xa, yb - ya);
    const int n = std::max(2, static_cast<int>(d / (t.lato() * 0.75)));
    for (int i = 1; i < n; ++i) {
        const double s = static_cast<double>(i) / n;
        const double d1 = s * d, d2 = d - d1;
        const double linea = za + (zb - za) * s;
        const double rigonfio = d1 * d2 / (2.0 * RAGGIO_EFFICACE);   // la Terra curva si alza in mezzo
        if (t.quota_griglia(xa + (xb - xa) * s, ya + (yb - ya) * s) + rigonfio > linea) return false;
    }
    // I crateri sono più piccoli del passo: si guardano a parte, solo quelli che la linea attraversa
    const double dx = xb - xa, dy = yb - ya, n2 = std::max(dx * dx + dy * dy, 1.0);
    for (const Terreno::Timbro& k : t.timbri()) {
        const double giro = 1.5 * k.diametro;
        const double s0 = ((k.x - xa) * dx + (k.y - ya) * dy) / n2, mezzo = std::sqrt(n2);
        if (std::hypot(xa + dx * s0 - k.x, ya + dy * s0 - k.y) > giro) continue;
        const double da = std::max(s0 - giro / mezzo, 0.0), a = std::min(s0 + giro / mezzo, 1.0);
        const int passi = std::max(static_cast<int>((a - da) * mezzo / (k.diametro / 16.0)), 1);
        for (int i = 0; i <= passi; ++i) {
            const double s = da + (a - da) * i / passi;
            const double d1 = s * d, rigonfio = d1 * (d - d1) / (2.0 * RAGGIO_EFFICACE);
            if (t.quota(xa + dx * s, ya + dy * s) + rigonfio > za + (zb - za) * s) return false;
        }
    }
    return true;
}

Passaggio Radar::stima(const BersaglioRadar& b, const FirmaRadar& firma, const Terreno& terreno) const {
    Passaggio p;
    p.x = b.x;
    p.y = b.y;
    const double dx = b.x - x_, dy = b.y - y_, dz = b.z - z_;
    const double r = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
    p.distanza = r;
    const double el_radar = std::asin(dz / r) / GRADI;
    p.visibile = el_radar >= d_.el_min && el_radar <= d_.el_max && linea_di_vista(terreno, x_, y_, z_, b.x, b.y, b.z);
    // aspetto: la direzione dal bersaglio al radar negli assi dell'aereo
    const double ux = -dx / r, uy = -dy / r, uz = -dz / r;
    const double bx = ux * b.avanti[0] + uy * b.avanti[1] + uz * b.avanti[2];
    const double by = ux * b.destra[0] + uy * b.destra[1] + uz * b.destra[2];
    const double bz = ux * b.giu[0] + uy * b.giu[1] + uz * b.giu[2];
    const double az = std::atan2(by, bx) / GRADI, el = std::asin(std::clamp(-bz, -1.0, 1.0)) / GRADI;
    p.sigma = (b.firma ? *b.firma : firma).sigma(d_.f_ghz, az, el, b.configurazioni) * b.moltiplica_sigma;
    // notch Doppler o velocità cieca: la velocità radiale sotto la soglia non passa il filtro
    const double vr = (b.vx * dx + b.vy * dy + b.vz * dz) / r;
    p.nel_notch = d_.elaborazione != Elaborazione::nessuna && std::abs(vr) < d_.v_min;
    if (p.visibile && !p.nel_notch) {
        p.snr = k_r_ * p.sigma / (r * r * r * r);
        if (b.pioggia) p.snr = snr_nella_pioggia(p.snr, p.sigma, r, d_, *b.pioggia, x_, y_, b.x, b.y);
        if (!disturbi_.empty()) p.disturbo = disturbo_verso(b.x, b.y, b.z), p.snr /= 1.0 + p.disturbo;   // 0.101
        p.pd = pd_sw1(p.snr, d_.pfa);
    }
    // chi risponde al secondario si vede anche senza eco, e anche di traverso: dossier 23 §6.7
    constexpr double PD_SSR = 0.98;   // STIMA
    if (p.visibile && risposta(b) >= 0 && r <= d_.ssr_km * 1000.0) p.pd = std::max(p.pd, PD_SSR);
    // 0.102.1 (regola portata_01012): oltre la portata strumentale lo schermo non mostra niente, né l'eco né la risposta (dossier 04 §0, 39 §6)
    if (oltre_lo_schermo(b, r)) p.pd = 0.0;
    return p;
}

std::vector<Radar::RaggioBolla> Radar::bolla(const BersaglioRadar& b, const FirmaRadar& firma, const Terreno& terreno, int raggi,
                                             double pd) const {
    std::vector<RaggioBolla> out;
    out.reserve(static_cast<std::size_t>(raggi));
    for (int k = 0; k < raggi; ++k) out.push_back(raggio_bolla(b, firma, terreno, k, raggi, pd));
    return out;
}

Radar::RaggioBolla Radar::raggio_bolla(const BersaglioRadar& b, const FirmaRadar& firma, const Terreno& terreno, int k, int raggi,
                                       double pd) const {
    RaggioBolla q;
    q.az = 360.0 * k / raggi;
    const double snr_soglia = snr_richiesto_sw1(pd, d_.pfa);
    BersaglioRadar c = b;
    // l'elevazione dipende solo dalla distanza: sopra il radar scende allontanandosi, sotto il radar sale verso lo zero
    const double dz_b = b.z - z_;
    double el_dentro = 0.0, el_fuori = 1e12;
    if (dz_b > 0.0) {
        if (d_.el_max < 0.0) return q;
        if (d_.el_max > 0.0 && d_.el_max < 90.0) el_dentro = dz_b / std::tan(d_.el_max * GRADI);
        if (d_.el_min > 0.0) el_fuori = dz_b / std::tan(d_.el_min * GRADI);
    } else if (dz_b < 0.0) {
        if (d_.el_min > 0.0) return q;
        if (d_.el_min < 0.0 && d_.el_min > -90.0) el_dentro = -dz_b / std::tan(-d_.el_min * GRADI);
        if (d_.el_max < 0.0) el_fuori = -dz_b / std::tan(-d_.el_max * GRADI);
    }
    auto a_distanza = [&](double az, double r) {
        c.x = x_ + r * std::sin(az * GRADI);
        c.y = y_ + r * std::cos(az * GRADI);
    };
    // la SNR del bersaglio dove si trova ora `c`, senza terreno: come in stima, per il solo aspetto
    auto snr = [&] {
        const double dx = c.x - x_, dy = c.y - y_, dz = c.z - z_;
        const double r = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
        const double ux = -dx / r, uy = -dy / r, uz = -dz / r;
        const double bx = ux * c.avanti[0] + uy * c.avanti[1] + uz * c.avanti[2];
        const double by = ux * c.destra[0] + uy * c.destra[1] + uz * c.destra[2];
        const double bz = ux * c.giu[0] + uy * c.giu[1] + uz * c.giu[2];
        const double sigma = firma.sigma(d_.f_ghz, std::atan2(by, bx) / GRADI, std::asin(std::clamp(-bz, -1.0, 1.0)) / GRADI, c.configurazioni) * c.moltiplica_sigma;
        const double secco = k_r_ * sigma / (r * r * r * r);
        const double s = c.pioggia ? snr_nella_pioggia(secco, sigma, r, d_, *c.pioggia, x_, y_, c.x, c.y) : secco;
        return disturbi_.empty() ? s : s / (1.0 + disturbo_verso(c.x, c.y, c.z));   // 0.101
    };
    if (d_.tipo == TipoRadar::settore && std::abs(std::remainder(q.az - prua_settore_, 360.0)) > d_.settore_deg / 2) return q;
    // il notch dipende dalla direzione, quasi non dalla distanza: si guarda a 20 km
    a_distanza(q.az, 20000.0);
    {
        const double dx = c.x - x_, dy = c.y - y_, dz = c.z - z_;
        const double r = std::sqrt(dx * dx + dy * dy + dz * dz);
        const double vr = (c.vx * dx + c.vy * dy + c.vz * dz) / r;
        if (d_.elaborazione != Elaborazione::nessuna && std::abs(vr) < d_.v_min) {
            q.notch = true;
            return q;
        }
    }
    // la distanza a cui la SNR scende alla soglia: la si raddoppia finché non la si passa, poi per bisezione
    double lo = 500.0, hi = 2000.0;
    for (a_distanza(q.az, hi); hi < 800000.0 && snr() > snr_soglia; a_distanza(q.az, hi)) lo = hi, hi *= 2.0;
    a_distanza(q.az, lo);
    if (snr() < snr_soglia) return q;
    for (int i = 0; i < 9; ++i) {
        const double m = 0.5 * (lo + hi);
        a_distanza(q.az, m);
        (snr() > snr_soglia ? lo : hi) = m;
    }
    // 0.102.1 (regola portata_01012): la bolla si ferma allo schermo (la distanza in piano: per la bolla basta)
    if (b.portata_strumentale && d_.portata_strumentale_km > 0.0) lo = std::min(lo, d_.portata_strumentale_km * 1000.0);
    // i limiti di elevazione tagliano un intervallo di distanze, uguale in tutte le direzioni (la quota è costante)
    const double r_soglia = lo;
    const double r0 = std::max(el_dentro, 1.0), r1 = std::min(r_soglia, el_fuori);
    if (r1 <= r0) return q;
    // il terreno: se il bersaglio è sopra il radar, dal primo punto nascosto in poi è nascosto tutto; se è sotto (un radar
    // su un crinale) può essere nascosto da vicino e visibile da lontano. Si campiona, poi si raffinano i due bordi
    const auto visibile = [&](double r) {
        a_distanza(q.az, r);
        return linea_di_vista(terreno, x_, y_, z_, c.x, c.y, c.z);
    };
    constexpr int CAMPIONI = 12;
    const auto campione = [&](int i) { return r0 + (r1 - r0) * i / CAMPIONI; };
    int primo = 0;
    while (primo <= CAMPIONI && !visibile(campione(primo))) ++primo;
    if (primo > CAMPIONI) {
        q.mascherato = true;
        return q;
    }
    int ultimo = primo;
    while (ultimo < CAMPIONI && visibile(campione(ultimo + 1))) ++ultimo;
    double dentro = campione(primo), fuori = campione(ultimo);
    if (primo > 0) {
        double nas = campione(primo - 1);
        for (int i = 0; i < 5; ++i) {
            const double m = 0.5 * (nas + dentro);
            (visibile(m) ? dentro : nas) = m;
        }
    }
    if (ultimo < CAMPIONI) {
        double nas = campione(ultimo + 1);
        for (int i = 0; i < 6; ++i) {
            const double m = 0.5 * (fuori + nas);
            (visibile(m) ? fuori : nas) = m;
        }
        q.mascherato = true;
    }
    q.dentro = dentro;
    q.r = fuori;
    return q;
}

int Radar::chi_copre(const BersaglioRadar& b, const Passaggio& p, const FirmaRadar& firma, const Terreno& terreno, const std::vector<BersaglioRadar>& tutti) const {
    // La cella: fascio e distanza, per i 3D anche l'elevazione. Chi separa col Doppler vuole anche la stessa velocità radiale: dossier 23 §6.14
    constexpr double CELLA_DOPPLER_MS = 10.0;   // STIMA
    const auto radiale = [&](const BersaglioRadar& q, double r) { return (q.vx * (q.x - x_) + q.vy * (q.y - y_) + q.vz * (q.z - z_)) / std::max(r, 1.0); };
    const bool col_doppler = d_.elaborazione == Elaborazione::pd || d_.elaborazione == Elaborazione::cw;
    const double az_b = std::atan2(b.x - x_, b.y - y_) / GRADI, el_b = std::asin(std::clamp((b.z - z_) / p.distanza, -1.0, 1.0)) / GRADI, vr_b = radiale(b, p.distanza);
    for (const BersaglioRadar& c : tutti) {
        if (c.id == b.id) continue;
        const double r = std::sqrt((c.x - x_) * (c.x - x_) + (c.y - y_) * (c.y - y_) + (c.z - z_) * (c.z - z_));
        if (d_.elaborazione != Elaborazione::cw && std::abs(r - p.distanza) > d_.risoluzione_m) continue;
        if (std::abs(std::remainder(std::atan2(c.x - x_, c.y - y_) / GRADI - az_b, 360.0)) > d_.fascio_az) continue;
        if (d_.fascio_el > 0.0 && std::abs(std::asin(std::clamp((c.z - z_) / std::max(r, 1.0), -1.0, 1.0)) / GRADI - el_b) > d_.fascio_el) continue;
        if (col_doppler && std::abs(radiale(c, r) - vr_b) > CELLA_DOPPLER_MS) continue;
        const Passaggio q = stima(c, firma, terreno);
        if (q.visibile && !q.nel_notch && q.snr > p.snr) return c.id;
    }
    return 0;
}

void Radar::valuta(double t, const BersaglioRadar& b, const FirmaRadar& firma, const Terreno& terreno, std::uint64_t seme, const std::vector<BersaglioRadar>* tutti) {
    Stato& s = stato(b.id);
    ++s.scansioni;
    s.codice = risposta(b);
    s.annunciato = b.annunciato;
    Passaggio p = stima(b, firma, terreno);
    // 0.102.1 (regola portata_01012): oltre la portata del suo interrogatore il radar non riceve la risposta (la Pd l'ha già guardata in stima)
    if (b.ssr_in_portata) {
        // 0.102.1: con l'IFF di batteria le risposte sono quelle dell'interrogatore dell'altro radar, entro la sua portata e finché è acceso
        if (iff_da_) {
            const double ix = b.x - iff_da_->x_, iy = b.y - iff_da_->y_, iz = b.z - iff_da_->z_;
            if (!iff_da_->acceso_ || std::sqrt(ix * ix + iy * iy + iz * iz) > iff_da_->d_.ssr_regola_km() * 1000.0) s.codice = -1;
        } else if (p.distanza > d_.ssr_regola_km() * 1000.0) {
            s.codice = -1;
        }
    }
    p.t = t;
    p.scoperto = uniforme(seme, static_cast<std::uint64_t>(id_), static_cast<std::uint64_t>(b.id), s.scansioni) < p.pd;
    // Vicino a uno più grosso, un'eco sola: a volte ne escono due, il «ghost»: STIMA 5–10% per giro, dossier 23 §6.14. Chi risponde al secondario non si perde
    constexpr double PD_DUE_ECHI = 0.075;
    constexpr std::uint64_t ALTRA_ESTRAZIONE = 1ull << 40;
    if (p.scoperto && tutti && tutti->size() > 1 && s.codice < 0)
        if (const int chi = chi_copre(b, p, firma, terreno, *tutti); chi != 0 && uniforme(seme, static_cast<std::uint64_t>(id_), static_cast<std::uint64_t>(b.id), s.scansioni + ALTRA_ESTRAZIONE) >= PD_DUE_ECHI) {
            p.scoperto = false;
            p.nascosto_da = chi;
            ++s.nascoste;
        }
    aggiorna_esiti(s, p.scoperto);
    if (b.con_storia && s.storia.size() < 20000) s.storia.push_back(p);
    // 0.98.2 (regola modo_c_0982): a un radar dell'est la quota del modo C la dà solo chi risponde al suo interrogatore
    // 0.101.1 (regola radar_01011): anche a ovest, la quota del modo C solo a chi il risponditore risponde
    // (i radar dell'est restano della 0.98.2, regola modo_c_0982; questa bandiera guarda solo quelli con l'interrogatore occidentale)
    const bool modo_c = b.modo_c && (s.codice >= 0 || (d_.interrogatore_sovietico ? b.modo_c_a_tutti : !b.modo_c_da_chi_risponde));
    if (p.scoperto) battuta(s, t, b.x, b.y, b.z, p.distanza, modo_c, s.codice, seme);
}

void Radar::aggiorna_esiti(Stato& s, bool preso) {
    s.esiti.push_back(preso);
    while (static_cast<int>(s.esiti.size()) > d_.n) s.esiti.pop_front();
    const int presi = static_cast<int>(std::count(s.esiti.begin(), s.esiti.end(), true));
    if (!s.traccia && presi >= d_.m) s.traccia = true;
    if (s.traccia && presi == 0) s.traccia = false;
}

void Radar::battuta(Stato& s, double t, double x, double y, double z, double distanza, bool modo_c, int codice, std::uint64_t seme) {
    // la battuta, con l'errore dell'apparato: un quarto di cella. La velocità viene dalle battute, come per chi guarda lo schermo
    const auto errore = [&](std::uint64_t quale) { return 2.0 * uniforme(seme, static_cast<std::uint64_t>(id_), static_cast<std::uint64_t>(s.id), s.scansioni + (quale << 41)) - 1.0; };
    const double az = std::atan2(x - x_, y - y_) + errore(1) * 0.25 * d_.fascio_az * GRADI, dist = std::hypot(x - x_, y - y_) + errore(2) * 0.25 * d_.risoluzione_m;
    const double xe = x_ + dist * std::sin(az), ye = y_ + dist * std::cos(az);
    TracciaRadar& u = s.ultima;
    if (u.t >= 0.0 && t > u.t) {
        const double a = u.vx == 0.0 && u.vy == 0.0 ? 1.0 : 0.5;
        u.vx += a * ((xe - u.x) / (t - u.t) - u.vx), u.vy += a * ((ye - u.y) / (t - u.t) - u.vy);
    }
    u.id = s.id, u.x = xe, u.y = ye, u.t = t, u.codice = codice;
    u.incertezza_m = std::max(0.25 * d_.fascio_az * GRADI * dist, 0.25 * d_.risoluzione_m);
    // la quota la dice il modo C, o un 3D con il suo errore (mezzo fascio a quella distanza)
    u.ha_quota = modo_c || d_.fascio_el > 0.0;
    u.z = modo_c ? z : z + errore(3) * 0.25 * d_.fascio_el * GRADI * distanza;
}

void Radar::passo_falsi(double t, double prima, double giro, const Terreno&, std::uint64_t seme) {
    // Un eco senza nessuno dietro: stormi, inversioni, propagazione anomala. Non tornano quasi mai due giri nello stesso punto, ma qualcuno fa traccia e dura: dossier 23 §6.7, JAL 1628
    constexpr std::uint64_t ESTRAI = 1ull << 50;
    constexpr double PRESO = 0.7, V_MIN = 15.0, V_PIU = 35.0, VITA_MIN_S = 30.0, VITA_PIU_S = 150.0;
    const auto u = [&](std::uint64_t k) { return uniforme(seme, static_cast<std::uint64_t>(id_), giri_ + ESTRAI, k); };
    if (antenna_ < prima) {
        ++giri_;
        if (u(0) < d_.falsi_per_ora * (60.0 / d_.giri_min) / 3600.0) {
            Falso f;
            f.id = -1000 - static_cast<int>(giri_);
            const double az = u(1) * 2.0 * std::numbers::pi, r = 15000.0 + u(2) * (d_.r_rif_km * 700.0 - 15000.0), rotta = u(3) * 2.0 * std::numbers::pi, v = V_MIN + u(4) * V_PIU;
            f.x0 = x_ + r * std::sin(az), f.y0 = y_ + r * std::cos(az), f.z = 500.0 + u(5) * 6000.0;
            f.vx = v * std::sin(rotta), f.vy = v * std::cos(rotta);
            f.t0 = t, f.fine = t + VITA_MIN_S + u(6) * VITA_PIU_S;
            falsi_.push_back(f);
        }
    }
    for (const Falso& f : falsi_) {
        const double x = f.x0 + f.vx * (t - f.t0), y = f.y0 + f.vy * (t - f.t0);
        double rilevamento = std::atan2(x - x_, y - y_) / GRADI;
        if (rilevamento < 0) rilevamento += 360.0;
        if (std::fmod(rilevamento - prima + 360.0, 360.0) >= giro) continue;
        Stato& s = stato(f.id);
        ++s.scansioni;
        const bool preso = uniforme(seme, static_cast<std::uint64_t>(id_), static_cast<std::uint64_t>(-f.id), s.scansioni + ESTRAI) < PRESO;
        aggiorna_esiti(s, preso);
        if (preso) battuta(s, t, x, y, f.z, std::hypot(x - x_, y - y_), false, -1, seme);
    }
    // finito il suo tempo sparisce, e con lui la traccia
    std::erase_if(stati_, [&](const Stato& s) { return s.id < 0 && std::none_of(falsi_.begin(), falsi_.end(), [&](const Falso& f) { return f.id == s.id && t <= f.fine; }); });
    std::erase_if(falsi_, [t](const Falso& f) { return t > f.fine; });
}

void Radar::passo(double t, double dt, const std::vector<BersaglioRadar>& bersagli, const FirmaRadar& firma,
                  const Terreno& terreno, std::uint64_t seme) {
    if (!acceso_) return;
    if (d_.tipo == TipoRadar::inseguimento) {
        // l'illuminatore valuta il bersaglio puntato quattro volte al secondo
        const double prima = antenna_;
        antenna_ = std::fmod(antenna_ + 360.0 * 4.0 * dt, 360.0);
        if (antenna_ >= prima) return;
        if (cella_a_ >= cella_da_) {
            std::vector<BersaglioRadar> cella;
            for (const auto& b : bersagli)
                if (b.id == inseguito_ || (b.id >= cella_da_ && b.id <= cella_a_)) cella.push_back(b);
            for (const auto& b : cella)
                if (b.id == inseguito_) valuta(t, b, firma, terreno, seme, &cella);
            return;
        }
        for (const auto& b : bersagli)
            if (b.id == inseguito_) valuta(t, b, firma, terreno, seme);
        return;
    }
    const double giro = 360.0 * d_.giri_min / 60.0 * dt;
    const double prima = antenna_;
    antenna_ = std::fmod(antenna_ + giro, 360.0);
    if (falsi_attivi_) passo_falsi(t, prima, giro, terreno, seme);
    for (const auto& b : bersagli) {
        double rilevamento = std::atan2(b.x - x_, b.y - y_) / GRADI;
        if (rilevamento < 0) rilevamento += 360.0;
        if (d_.tipo == TipoRadar::settore) {
            const double fuori = std::abs(std::remainder(rilevamento - prua_settore_, 360.0));
            if (fuori > d_.settore_deg / 2) continue;
        }
        const double avanzato = std::fmod(rilevamento - prima + 360.0, 360.0);
        if (avanzato < giro) valuta(t, b, firma, terreno, seme, &bersagli);   // il fascio è passato sul bersaglio
    }
}

double Radar::disturbo_verso(double bx, double by, double) const {
    constexpr double K_BOLTZMANN = 1.380649e-23, T0 = 290.0, C = 299792458.0;
    const double lambda = C / (d_.f_ghz * 1e9);
    const double tx = bx - x_, ty = by - y_;
    const double az_t = std::atan2(tx, ty) / GRADI;
    double jn = 0.0;
    for (const DisturboRadar& q : disturbi_) {
        const double jx = q.x - x_, jy = q.y - y_, jz = q.z - z_;
        const double rj = std::max(std::sqrt(jx * jx + jy * jy + jz * jz), 100.0);
        // il lobo principale copre bersaglio e disturbatore insieme se in azimut fra le due direzioni c'è meno di mezzo fascio (il fascio in
        // elevazione dei radar di scoperta è largo: un disturbatore basso e un bersaglio alto nella stessa direzione stanno nello stesso lobo)
        const bool principale = std::abs(std::remainder(std::atan2(jx, jy) / GRADI - az_t, 360.0)) <= 0.5 * d_.fascio_az;
        const double g_r = std::pow(10.0, (d_.guadagno_dbi + (principale ? 0.0 : d_.lobi_laterali_db)) / 10.0);
        const double n = K_BOLTZMANN * T0 * std::pow(10.0, q.rumore_db / 10.0);
        jn += q.presenza * q.erp_w * g_r * lambda * lambda / (16.0 * std::numbers::pi * std::numbers::pi * rj * rj * q.banda_hz * n);
    }
    return jn;
}

std::uint64_t Radar::impronta() const {
    std::uint64_t h = std::bit_cast<std::uint64_t>(antenna_) ^ static_cast<std::uint64_t>(id_);
    for (const auto& s : stati_) {
        h = (h ^ s.scansioni) * 1099511628211ull;
        h = (h ^ (s.traccia ? 1u : 0u)) * 1099511628211ull;
        for (const bool e : s.esiti) h = (h ^ (e ? 3u : 5u)) * 1099511628211ull;
    }
    return h;
}

}  // namespace prizrak
