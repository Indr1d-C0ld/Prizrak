#include "irst.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#include "nucleo/radar.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;

// fra −1 e 1, dal seme, dalla traccia e da che cosa (splitmix64): l'errore di quella traccia finché vive
double scarto(std::uint64_t seme, int numero, std::uint64_t quale) {
    std::uint64_t z = seme ^ (static_cast<std::uint64_t>(numero + 1) * 0x9E3779B97F4A7C15ull) ^ (quale * 0xBF58476D1CE4E5B9ull) ^ 0x0780175Full;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) / 9007199254740992.0 * 2.0 - 1.0;
}

double punto3(const std::array<double, 3>& a, const std::array<double, 3>& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// il versore di una direzione data dall'asse dell'aereo (azimut a destra, elevazione in su), negli assi del corpo: avanti, destra, giù
std::array<double, 3> versore_corpo(double az, double el) {
    const double ce = std::cos(el * G);
    return {ce * std::cos(az * G), ce * std::sin(az * G), -std::sin(el * G)};
}

// l'angolo fra due direzioni date dall'asse, in gradi
double fra(double az1, double el1, double az2, double el2) {
    return std::acos(std::clamp(punto3(versore_corpo(az1, el1), versore_corpo(az2, el2)), -1.0, 1.0)) / G;
}

std::array<double, 3> nel_mondo(const PosaIrst& p, const std::array<double, 3>& c) {
    return {p.avanti[0] * c[0] + p.destra[0] * c[1] + p.giu[0] * c[2], p.avanti[1] * c[0] + p.destra[1] * c[1] + p.giu[1] * c[2],
            p.avanti[2] * c[0] + p.destra[2] * c[1] + p.giu[2] * c[2]};
}

// una direzione del mondo vista dall'asse dell'aereo: azimut ed elevazione in gradi
void angoli(const PosaIrst& p, const std::array<double, 3>& d, double& az, double& el) {
    const double a = punto3(d, p.avanti), b = punto3(d, p.destra), c = punto3(d, p.giu);
    az = std::atan2(b, a) / G;
    el = std::asin(std::clamp(-c, -1.0, 1.0)) / G;
}

toml::table leggi(const std::string& percorso, const char* chi) {
    try {
        return toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(std::string(chi) + ": " + percorso + ": " + std::string(e.description()));
    }
}

std::vector<double> numeri(const toml::node_view<const toml::node>& n) {
    std::vector<double> r;
    if (const auto* a = n.as_array())
        for (const auto& e : *a) r.push_back(e.value_or(0.0));
    return r;
}
std::vector<std::string> nomi(const toml::node_view<const toml::node>& n) {
    std::vector<std::string> r;
    if (const auto* a = n.as_array())
        for (const auto& e : *a) r.push_back(e.value_or(std::string{}));
    return r;
}
}  // namespace

// --- la firma ---

FirmeIR FirmeIR::carica(const std::string& percorso) {
    const toml::table t = leggi(percorso, "firma IR");
    FirmeIR f;
    if (const auto* a = t["classe"].as_array())
        for (const auto& e : *a) {
            const auto* c = e.as_table();
            if (!c) continue;
            const toml::table& q = *c;
            ClasseIR k;
            k.id = q["id"].value_or(std::string{});
            k.nome = q["nome"].value_or(std::string{});
            k.filtro = q["filtro"].value_or(std::string("altri"));
            k.tipi = nomi(q["tipi"]);
            const auto* m = q["motore"].as_array();
            if (!m || m->size() != 3) throw std::runtime_error("firma IR: " + percorso + ": la classe " + k.id + " vuole tre righe di motore");
            for (std::size_t i = 0; i < 3; ++i) {
                const std::vector<double> riga = numeri(toml::node_view<const toml::node>((*m)[i]));
                if (riga.size() != 3) throw std::runtime_error("firma IR: " + percorso + ": la classe " + k.id + " vuole tre regimi per aspetto");
                for (std::size_t j = 0; j < 3; ++j) k.motore[i][j] = riga[j];
            }
            const std::vector<double> pelle = numeri(q["pelle"]);
            if (pelle.size() != 3) throw std::runtime_error("firma IR: " + percorso + ": la classe " + k.id + " vuole tre valori di pelle");
            for (std::size_t j = 0; j < 3; ++j) k.pelle[j] = pelle[j];
            if (k.id.empty()) throw std::runtime_error("firma IR: " + percorso + ": una classe senza id");
            f.classi.push_back(std::move(k));
        }
    if (f.classi.empty()) throw std::runtime_error("firma IR: " + percorso + ": nessuna classe");
    f.di_serie = f.classe(t["di_serie"].value_or(std::string{}));
    if (f.di_serie < 0) throw std::runtime_error("firma IR: " + percorso + ": classe di serie sconosciuta");
    RegimiIR& r = f.regimi;
    r.crociera = t["regime"]["crociera"].value_or(r.crociera);
    r.salita = t["regime"]["salita"].value_or(r.salita);
    r.discesa = t["regime"]["discesa"].value_or(r.discesa);
    r.caccia_decollo = t["regime"]["caccia_decollo"].value_or(r.caccia_decollo);
    r.caccia_vettore = t["regime"]["caccia_vettore"].value_or(r.caccia_vettore);
    r.caccia_scorta = t["regime"]["caccia_scorta"].value_or(r.caccia_scorta);
    return f;
}

int FirmeIR::classe(const std::string& id) const {
    for (std::size_t i = 0; i < classi.size(); ++i)
        if (classi[i].id == id) return static_cast<int>(i);
    return -1;
}

int FirmeIR::classe_di(const std::string& tipo) const {
    for (std::size_t i = 0; i < classi.size(); ++i)
        if (std::find(classi[i].tipi.begin(), classi[i].tipi.end(), tipo) != classi[i].tipi.end()) return static_cast<int>(i);
    return di_serie;
}

double FirmeIR::intensita(int classe, double aspetto_deg, double regime, double mach) const {
    const ClasseIR& k = classi[static_cast<std::size_t>(std::clamp(classe, 0, static_cast<int>(classi.size()) - 1))];
    // per aspetto: motore al regime (in linea retta fra i tre) più la pelle alla velocità
    const double r = std::clamp(regime, 0.0, 2.0);
    const std::size_t r0 = r < 1.0 ? 0 : 1;
    const double fr = r - static_cast<double>(r0);
    // la pelle: il corpo nero alla temperatura di parete, T_w = T_a·(1 + 0,17·M²), riferito a Mach 0,9 (06 §5.1)
    const auto caldo = [](double m) { const double q = 1.0 + 0.17 * m * m; return q * q * q * q - 1.0; };
    const double pelle = caldo(std::max(mach, 0.0)) / caldo(0.9);
    const auto a_quel = [&](std::size_t aspetto) { return k.motore[aspetto][r0] + (k.motore[aspetto][r0 + 1] - k.motore[aspetto][r0]) * fr + k.pelle[aspetto] * pelle; };
    // 0° fronte, 90° fianco, 180° coda
    const double a = std::clamp(std::abs(aspetto_deg), 0.0, 180.0);
    if (a <= 90.0) return a_quel(2) + (a_quel(1) - a_quel(2)) * a / 90.0;
    return a_quel(1) + (a_quel(0) - a_quel(1)) * (a - 90.0) / 90.0;
}

double mach_a(double v_m_s, double quota_m) {
    const double t = std::max(288.15 - 0.0065 * std::max(quota_m, 0.0), 216.65);
    return v_m_s / (340.294 * std::sqrt(t / 288.15));
}

// --- i dati dell'IRST ---

DatiIrst DatiIrst::carica(const std::string& percorso) {
    const toml::table t = leggi(percorso, "IRST");
    DatiIrst d;
    d.az_max_deg = t["az_max_deg"].value_or(d.az_max_deg);
    d.el_min_deg = t["el_min_deg"].value_or(d.el_min_deg);
    d.el_max_deg = t["el_max_deg"].value_or(d.el_max_deg);
    d.maschera_az_deg = numeri(t["maschera_az_deg"]);
    d.maschera_el_deg = numeri(t["maschera_el_deg"]);
    if (d.maschera_az_deg.size() != d.maschera_el_deg.size()) throw std::runtime_error("IRST: " + percorso + ": la maschera vuole tanti azimut quante elevazioni");
    if (const auto* a = t["finestra"].as_array())
        for (const auto& e : *a)
            if (const auto* f = e.as_table()) d.finestre.push_back({(*f)["nome"].value_or(std::string{}), (*f)["az_deg"].value_or(120.0), (*f)["el_deg"].value_or(75.0), (*f)["ciclo_s"].value_or(18.0)});
    if (d.finestre.empty()) throw std::runtime_error("IRST: " + percorso + ": nessuna finestra di ricerca");
    for (const auto& f : d.finestre)
        if (f.nome.empty() || f.az_deg <= 0.0 || f.el_deg <= 0.0 || f.ciclo_s < 0.1) throw std::runtime_error("IRST: " + percorso + ": finestra senza nome, vuota o senza ciclo");
    // toml++ mette nell'ultima [[finestra]] le chiavi scritte dopo: i passi si leggono da lì, o dalla radice
    const auto ultima = t["finestra"][d.finestre.size() - 1];
    d.passo_az_deg = ultima["passo_az_deg"].value_or(t["passo_az_deg"].value_or(d.passo_az_deg));
    d.passo_el_deg = ultima["passo_el_deg"].value_or(t["passo_el_deg"].value_or(d.passo_el_deg));
    const auto s = t["scoperta"];
    d.portata_coda_km = s["portata_coda_km"].value_or(d.portata_coda_km);
    d.portata_fronte_km = s["portata_fronte_km"].value_or(d.portata_fronte_km);
    d.intensita_rif_w_sr = s["intensita_rif_w_sr"].value_or(d.intensita_rif_w_sr);
    d.quota_rif_m = s["quota_rif_m"].value_or(d.quota_rif_m);
    d.visibilita_rif_m = s["visibilita_rif_m"].value_or(d.visibilita_rif_m);
    d.aggancio_frazione = s["aggancio_frazione"].value_or(d.aggancio_frazione);
    d.fondo_terra = s["fondo_terra"].value_or(d.fondo_terra);
    d.fondo_da_deg = s["fondo_da_deg"].value_or(d.fondo_da_deg);
    d.fondo_a_deg = s["fondo_a_deg"].value_or(d.fondo_a_deg);
    d.tracce_max = s["tracce_max"].value_or(d.tracce_max);
    const auto a = t["aria"];
    d.molecolare_suolo = a["molecolare_suolo"].value_or(d.molecolare_suolo);
    d.molecolare_scala_m = a["molecolare_scala_m"].value_or(d.molecolare_scala_m);
    d.molecolare_quota = a["molecolare_quota"].value_or(d.molecolare_quota);
    d.aerosol_scala_m = a["aerosol_scala_m"].value_or(d.aerosol_scala_m);
    d.lambda_um = a["lambda_um"].value_or(d.lambda_um);
    d.pioggia_base = a["pioggia_base"].value_or(d.pioggia_base);
    d.pioggia_per_mm_h = a["pioggia_per_mm_h"].value_or(d.pioggia_per_mm_h);
    d.pioggia_max = a["pioggia_max"].value_or(d.pioggia_max);
    const auto i = t["inseguimento"];
    d.velocita_deg_s = i["velocita_deg_s"].value_or(d.velocita_deg_s);
    d.memoria_s = i["memoria_s"].value_or(d.memoria_s);
    d.precisione_ang_primi = i["precisione_ang_primi"].value_or(d.precisione_ang_primi);
    d.passaggio_casco_s = i["passaggio_casco_s"].value_or(d.passaggio_casco_s);
    const auto l = t["laser"];
    d.laser_min_m = l["min_m"].value_or(d.laser_min_m);
    d.laser_max_aria_m = l["max_aria_m"].value_or(d.laser_max_aria_m);
    d.laser_max_terra_m = l["max_terra_m"].value_or(d.laser_max_terra_m);
    d.laser_precisione_m = l["precisione_m"].value_or(d.laser_precisione_m);
    const auto f = t["falsi"];
    d.sole_cieco_deg = f["sole_cieco_deg"].value_or(d.sole_cieco_deg);
    d.sole_falso_deg = f["sole_falso_deg"].value_or(d.sole_falso_deg);
    d.nubi_per_ciclo = f["nubi_per_ciclo"].value_or(d.nubi_per_ciclo);
    d.nubi_sole_min_deg = f["nubi_sole_min_deg"].value_or(d.nubi_sole_min_deg);
    d.nubi_distanza_m = f["nubi_distanza_m"].value_or(d.nubi_distanza_m);
    d.durata_cicli = f["durata_cicli"].value_or(d.durata_cicli);
    const auto v = t["vicino"];
    d.vs_larghezza_deg = v["vs_larghezza_deg"].value_or(d.vs_larghezza_deg);
    d.vs_el_min_deg = v["vs_el_min_deg"].value_or(d.vs_el_min_deg);
    d.vs_el_max_deg = v["vs_el_max_deg"].value_or(d.vs_el_max_deg);
    d.vs_aggancio_min_s = v["vs_aggancio_min_s"].value_or(d.vs_aggancio_min_s);
    d.vs_aggancio_max_s = v["vs_aggancio_max_s"].value_or(d.vs_aggancio_max_s);
    d.vs_soglia = v["vs_soglia"].value_or(d.vs_soglia);
    d.opt_raggio_deg = v["opt_raggio_deg"].value_or(d.opt_raggio_deg);
    d.opt_aggancio_s = v["opt_aggancio_s"].value_or(d.opt_aggancio_s);
    d.anello_raggio_deg = v["anello_raggio_deg"].value_or(d.anello_raggio_deg);
    const auto c = t["casco"];
    d.casco_az_max_deg = c["az_max_deg"].value_or(d.casco_az_max_deg);
    d.casco_el_min_deg = c["el_min_deg"].value_or(d.casco_el_min_deg);
    d.casco_el_max_deg = c["el_max_deg"].value_or(d.casco_el_max_deg);
    d.casco_velocita_deg_s = c["velocita_deg_s"].value_or(d.casco_velocita_deg_s);
    d.casco_vista_az_deg = c["vista_az_deg"].value_or(d.casco_vista_az_deg);
    d.casco_vista_el_deg = c["vista_el_deg"].value_or(d.casco_vista_el_deg);
    const auto id = t["identifica"];
    d.identifica_irst_m = id["irst_m"].value_or(d.identifica_irst_m);
    d.identifica_irst_s = id["irst_s"].value_or(d.identifica_irst_s);
    d.occhio_per_apertura = id["occhio_per_apertura"].value_or(d.occhio_per_apertura);
    const auto te = t["da_terra"];
    d.terra_ogni_s = te["ogni_s"].value_or(d.terra_ogni_s);
    d.terra_scade_s = te["scade_s"].value_or(d.terra_scade_s);
    d.terra_proprio_m = te["proprio_m"].value_or(d.terra_proprio_m);
    if (d.aggancio_frazione <= 0.0 || d.aggancio_frazione > 1.0) throw std::runtime_error("IRST: " + percorso + ": aggancio_frazione fuori da 0–1");
    if (d.portata_coda_km <= 0.0 || d.intensita_rif_w_sr <= 0.0) throw std::runtime_error("IRST: " + percorso + ": portata o intensità di riferimento nulle");
    return d;
}

double DatiIrst::estinzione_km(double quota_m, double visibilita_m, double pioggia_mm_h) const {
    const double h = std::max(quota_m, 0.0), v = std::max(visibilita_m / 1000.0, 0.05);
    const double molecolare = molecolare_suolo * std::exp(-h / molecolare_scala_m) + molecolare_quota;
    // Kruse (06 §5.2): β = 3,912/V · (0,55/λ)^q
    const double q = v > 50.0 ? 1.6 : v > 6.0 ? 1.3 : 0.585 * std::cbrt(v);
    const double aerosol = 3.912 / v * std::pow(0.55 / lambda_um, q) * std::exp(-h / aerosol_scala_m);
    const double pioggia = pioggia_mm_h > 0.0 ? std::min(pioggia_base + pioggia_per_mm_h * pioggia_mm_h, pioggia_max) : 0.0;
    return molecolare + aerosol + pioggia;
}

double DatiIrst::soglia() const {
    const double beta = estinzione_km(quota_rif_m, visibilita_rif_m, 0.0);
    return intensita_rif_w_sr * std::exp(-beta * portata_coda_km) / (portata_coda_km * portata_coda_km);
}

double DatiIrst::portata_km(double intensita_w_sr, double estinzione, double k) const {
    const double e0 = soglia() * k;
    const auto resta = [&](double r) { return intensita_w_sr * std::exp(-estinzione * r) / (r * r) - e0; };
    double a = 0.01, b = 1000.0;
    if (resta(a) <= 0.0) return 0.0;
    for (int i = 0; i < 60; ++i) {
        const double m = 0.5 * (a + b);
        (resta(m) > 0.0 ? a : b) = m;
    }
    return 0.5 * (a + b);
}

double DatiIrst::el_min_a(double az_deg) const {
    const double a = std::abs(az_deg);
    double m = el_min_deg;
    if (!maschera_az_deg.empty()) {
        if (a <= maschera_az_deg.front()) m = maschera_el_deg.front();
        else if (a < maschera_az_deg.back())
            for (std::size_t i = 1; i < maschera_az_deg.size(); ++i)
                if (a <= maschera_az_deg[i]) {
                    const double f = (a - maschera_az_deg[i - 1]) / (maschera_az_deg[i] - maschera_az_deg[i - 1]);
                    m = maschera_el_deg[i - 1] + (maschera_el_deg[i] - maschera_el_deg[i - 1]) * f;
                    break;
                }
    }
    return std::max(m, el_min_deg);
}

const char* testo_motivo(MotivoIrst m) {
    switch (m) {
        case MotivoIrst::vede: return "VEDE";
        case MotivoIrst::fuori_campo: return "FUORI CAMPO";
        case MotivoIrst::cellula: return "CELLULA";
        case MotivoIrst::terreno: return "TERRENO";
        case MotivoIrst::nube: return "NUBE";
        case MotivoIrst::sole: return "SOLE";
        case MotivoIrst::debole: return "DEBOLE";
    }
    return "";
}

// --- l'IRST ---

void Irst::imposta(const DatiIrst& d, const FirmeIR& f, std::uint64_t seme) {
    d_ = d, f_ = f, seme_ = seme;
    caso_ = Casuale(seme ^ 0x0780F1A5ull);
    falsi_ = 0;
    prossimo_ = 1;
    azzera();
}

void Irst::azzera() {
    tracce_.clear();
    agganciata_ = 0;
    fase_ = 0.0;
    richiesta_ = {};
    sosta_vs_.clear();
    ha_prima_ = false;
    esito_ = EsitoIrst::niente;
    finestra_ora_ = {};
}

VistaIrst Irst::vede(const PosaIrst& p, const SorgenteIR& s, const AmbienteIrst& a) const {
    VistaIrst v;
    const double dx = s.x - p.pos[0], dy = s.y - p.pos[1], dz = s.z - p.pos[2];
    v.distanza_m = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (v.distanza_m < 1.0) return v;
    const std::array<double, 3> d{dx / v.distanza_m, dy / v.distanza_m, dz / v.distanza_m};
    angoli(p, d, v.az, v.el);
    if (std::abs(v.az) > d_.az_max_deg || v.el > d_.el_max_deg || v.el < d_.el_min_deg) return v;
    if (v.el < d_.el_min_a(v.az)) {
        v.motivo = MotivoIrst::cellula;
        return v;
    }
    if (a.terreno && !Radar::linea_di_vista(*a.terreno, p.pos[0], p.pos[1], p.pos[2], s.x, s.y, s.z)) {
        v.motivo = MotivoIrst::terreno;
        return v;
    }
    if (a.nube && a.nube(p.pos[0], p.pos[1], p.pos[2], s.x, s.y, s.z)) {
        v.motivo = MotivoIrst::nube;
        return v;
    }
    if (a.sole_su && std::acos(std::clamp(punto3(d, a.sole), -1.0, 1.0)) / G < d_.sole_cieco_deg) {
        v.motivo = MotivoIrst::sole;
        return v;
    }
    // l'aspetto: l'angolo fra il muso del bersaglio e la linea verso chi guarda
    const double aspetto = std::acos(std::clamp(-punto3(s.avanti, d), -1.0, 1.0)) / G;
    const double vel = std::sqrt(s.vx * s.vx + s.vy * s.vy + s.vz * s.vz);
    v.intensita = f_.intensita(s.classe, aspetto, s.regime, mach_a(vel, s.z));
    // l'aria lungo la linea: ai due capi e a metà (Simpson), con la pioggia dove c'è
    const auto beta = [&](double f) {
        const double x = p.pos[0] + dx * f, y = p.pos[1] + dy * f, z = p.pos[2] + dz * f;
        return d_.estinzione_km(z, a.visibilita_m, a.pioggia ? a.pioggia(x, y, z) : 0.0);
    };
    v.estinzione = (beta(0.0) + 4.0 * beta(0.5) + beta(1.0)) / 6.0;
    const double r_km = v.distanza_m / 1000.0;
    const double e = v.intensita * std::exp(-v.estinzione * r_km) / (r_km * r_km);
    // il fondo: cielo freddo sopra l'orizzonte, terreno caldo sotto (06 §5.3)
    const double el_mondo = std::asin(std::clamp(d[2], -1.0, 1.0)) / G;
    const double sotto = d_.fondo_da_deg > d_.fondo_a_deg ? std::clamp((d_.fondo_da_deg - el_mondo) / (d_.fondo_da_deg - d_.fondo_a_deg), 0.0, 1.0) : (el_mondo < d_.fondo_da_deg ? 1.0 : 0.0);
    v.rapporto = e / (d_.soglia() * (1.0 + (d_.fondo_terra - 1.0) * sotto));
    v.motivo = v.rapporto >= 1.0 ? MotivoIrst::vede : MotivoIrst::debole;
    return v;
}

const TracciaIrst* Irst::agganciata() const {
    if (agganciata_ == 0) return nullptr;
    for (const auto& t : tracce_)
        if (t.numero == agganciata_) return &t;
    return nullptr;
}

void Irst::chiedi_aggancio(double az, double el, double raggio_deg, double tra_s, double k_soglia) {
    richiesta_ = {true, az, el, raggio_deg, std::max(tra_s, 0.0), k_soglia};
}

bool Irst::chiedi_aggancio_traccia(int numero, const PosaIrst& p) {
    for (const auto& t : tracce_)
        if (t.numero == numero) {
            double az = 0, el = 0;
            angoli(p, t.dir, az, el);
            // la finestra d'aggancio è 3° × 3° [M]: mezza diagonale
            chiedi_aggancio(az, el, 1.5 * std::numbers::sqrt2, d_.opt_aggancio_s);
            return true;
        }
    return false;
}

void Irst::lascia() {
    for (auto& t : tracce_)
        if (t.numero == agganciata_) t.stato = StatoTraccia::insegue, t.distanza_m = -1.0, t.vista_nel_ciclo = true;
    agganciata_ = 0;
    richiesta_ = {};
    sosta_vs_.clear();
    ha_prima_ = false;
}

void Irst::misura(TracciaIrst& t, const PosaIrst& p, const SorgenteIR& s, const VistaIrst& v, const ComandoIrst& c) {
    // gli angoli con l'errore dell'apparato, 5' [M]: uno per traccia, fisso finché vive
    const double e = d_.precisione_ang_primi / 60.0;
    t.az = v.az + e * scarto(seme_, t.numero, 1), t.el = v.el + e * scarto(seme_, t.numero, 2);
    t.dir = nel_mondo(p, versore_corpo(t.az, t.el));
    t.rapporto = v.rapporto;
    t.eta_s = 0.0;
    t.vero = s.id;
    // il telemetro laser misura solo dentro la sua portata, e solo in aggancio [M]: altrimenti la traccia ha la direzione sola
    const bool laser = t.stato == StatoTraccia::agganciato && c.laser && v.distanza_m >= d_.laser_min_m && v.distanza_m <= d_.laser_max_aria_m;
    t.distanza_m = laser ? v.distanza_m + d_.laser_precisione_m * scarto(seme_, t.numero, 3) : -1.0;
}

void Irst::vista_in_scansione(const PosaIrst& p, const SorgenteIR& s, const VistaIrst& v, const ComandoIrst& c) {
    for (auto& t : tracce_)
        if (t.vero == s.id) {
            if (t.numero == agganciata_) return;
            t.stato = StatoTraccia::insegue;
            t.vista_nel_ciclo = true;
            misura(t, p, s, v, c);
            return;
        }
    if (static_cast<int>(tracce_.size()) >= d_.tracce_max) {
        // piena: la più debole fra quelle vere della scansione lascia il posto, se questa è più forte
        auto debole = tracce_.end();
        for (auto it = tracce_.begin(); it != tracce_.end(); ++it)
            if (it->numero != agganciata_ && (debole == tracce_.end() || it->rapporto < debole->rapporto)) debole = it;
        if (debole == tracce_.end() || debole->rapporto >= v.rapporto) return;
        tracce_.erase(debole);
    }
    TracciaIrst t;
    t.numero = prossimo_++;
    t.stato = StatoTraccia::insegue;
    misura(t, p, s, v, c);
    tracce_.push_back(t);
}

void Irst::fine_ciclo(const PosaIrst& p, const AmbienteIrst& a, const std::array<double, 4>& f) {
    // chi non si è visto in questo giro va in memoria; un falso dura i suoi giri e poi non c'è più
    for (auto& t : tracce_) {
        if (t.numero == agganciata_) continue;
        if (!t.vista_nel_ciclo && t.stato == StatoTraccia::insegue) t.stato = StatoTraccia::memoria, t.eta_s = 0.0;
        t.vista_nel_ciclo = false;
    }
    if (!a.sole_su) return;
    const auto falso = [&](double az, double el) {
        if (static_cast<int>(tracce_.size()) >= d_.tracce_max) return;
        TracciaIrst t;
        t.numero = prossimo_++;
        t.vero = -1;
        t.stato = StatoTraccia::insegue;
        t.az = az, t.el = el;
        t.dir = nel_mondo(p, versore_corpo(az, el));
        t.rapporto = 1.0;
        // dura i suoi giri: al prossimo non viene rivisto (durata_cicli = 1), o resiste qualche giro in più
        t.vista_nel_ciclo = d_.durata_cicli >= 1.5;
        tracce_.push_back(t);
        ++falsi_;
    };
    // il Sole dentro la finestra, o appena fuori: una traccia dove sta lui, se una nube non lo copre
    double saz = 0, sel = 0;
    angoli(p, a.sole, saz, sel);
    const double m = d_.sole_falso_deg;
    const double ja = caso_.uniforme(-0.5, 0.5), je = caso_.uniforme(-0.5, 0.5);
    if (punto3(a.sole, p.avanti) > 0.0 && saz >= f[0] - m && saz <= f[1] + m && sel >= f[2] - m && sel <= f[3] + m) {
        const bool coperto = a.nube && a.nube(p.pos[0], p.pos[1], p.pos[2], p.pos[0] + a.sole[0] * d_.nubi_distanza_m, p.pos[1] + a.sole[1] * d_.nubi_distanza_m, p.pos[2] + a.sole[2] * d_.nubi_distanza_m);
        if (!coperto) falso(std::clamp(saz, f[0], f[1]) + ja, std::clamp(sel, f[2], f[3]) + je);
    }
    // le nubi illuminate: tante quante la copertura e il pezzo di cielo guardato, dove la linea di vista trova davvero una nube
    if (a.sole_el_deg < d_.nubi_sole_min_deg || a.copertura <= 0.0 || !a.nube) return;
    const double campo = 2.0 * d_.az_max_deg * (d_.el_max_deg - d_.el_min_deg);
    const double attesi = d_.nubi_per_ciclo * a.copertura * (f[1] - f[0]) * (f[3] - f[2]) / campo;
    const int quanti = static_cast<int>(std::floor(attesi + caso_.uniforme()));
    for (int i = 0; i < quanti; ++i) {
        const double az = caso_.uniforme(f[0], f[1]), el = caso_.uniforme(f[2], f[3]);
        if (el < d_.el_min_a(az)) continue;
        const std::array<double, 3> d = nel_mondo(p, versore_corpo(az, el));
        if (a.nube(p.pos[0], p.pos[1], p.pos[2], p.pos[0] + d[0] * d_.nubi_distanza_m, p.pos[1] + d[1] * d_.nubi_distanza_m, p.pos[2] + d[2] * d_.nubi_distanza_m)) falso(az, el);
    }
}

void Irst::passo_agganciata(double dt, const PosaIrst& p, const ComandoIrst& c, const std::vector<SorgenteIR>& sorgenti, const AmbienteIrst& a) {
    auto it = std::find_if(tracce_.begin(), tracce_.end(), [this](const TracciaIrst& t) { return t.numero == agganciata_; });
    if (it == tracce_.end()) {
        agganciata_ = 0;
        return;
    }
    TracciaIrst& t = *it;
    const SorgenteIR* s = nullptr;
    for (const auto& q : sorgenti)
        if (q.id == t.vero) s = &q;
    bool tiene = false;
    if (s) {
        const VistaIrst v = vede(p, *s, a);
        // la velocità della linea di mira rispetto all'aereo: oltre il limite la testa non le sta dietro
        const bool nel_campo = v.motivo != MotivoIrst::fuori_campo && v.motivo != MotivoIrst::cellula;
        const double corsa = ha_prima_ && nel_campo && dt > 0.0 ? fra(az_prima_, el_prima_, v.az, v.el) / dt : 0.0;
        az_prima_ = v.az, el_prima_ = v.el, ha_prima_ = nel_campo;
        tiene = v.vede() && corsa <= d_.velocita_deg_s;
        // dalla memoria si riprende solo se è ancora vicino a dove la si teneva (STIMA: 3°)
        if (tiene && t.stato == StatoTraccia::memoria) {
            double az = 0, el = 0;
            angoli(p, t.dir, az, el);
            tiene = fra(az, el, v.az, v.el) <= 3.0;
        }
        if (tiene) {
            t.stato = StatoTraccia::agganciato;
            misura(t, p, *s, v, c);
        }
    }
    if (tiene) return;
    if (t.stato != StatoTraccia::memoria) t.stato = StatoTraccia::memoria, t.eta_s = 0.0;
    t.eta_s += dt;
    t.distanza_m = -1.0;
    if (t.eta_s > d_.memoria_s) {
        tracce_.erase(it);
        agganciata_ = 0;
        ha_prima_ = false;
        esito_ = EsitoIrst::perso;
    }
}

void Irst::passo(double dt, const PosaIrst& p, const ComandoIrst& c, const std::vector<SorgenteIR>& sorgenti, const AmbienteIrst& a) {
    if (!c.acceso) {
        if (!tracce_.empty() || richiesta_.attiva || agganciata_ != 0) azzera();
        return;
    }
    const auto aggancia = [&](const SorgenteIR& s, const VistaIrst& v) {
        // un bersaglio solo: gli altri si perdono. Se era già una traccia della scansione tiene il suo numero
        TracciaIrst t;
        t.numero = 0;
        for (const auto& q : tracce_)
            if (q.vero == s.id) t = q;
        if (t.numero == 0) t.numero = prossimo_++;
        t.stato = StatoTraccia::agganciato;
        misura(t, p, s, v, c);
        tracce_.assign(1, t);
        agganciata_ = t.numero;
        az_prima_ = v.az, el_prima_ = v.el, ha_prima_ = true;
        richiesta_ = {};
        sosta_vs_.clear();
        esito_ = EsitoIrst::agganciato;
    };
    if (agganciata_ != 0) {
        passo_agganciata(dt, p, c, sorgenti, a);
        return;
    }
    // un aggancio chiesto: allo scadere del suo tempo, il bersaglio più vicino alla direzione chiesta fra quelli che si vedono abbastanza forte
    if (richiesta_.attiva && (richiesta_.tra_s -= dt) <= 0.0) {
        const SorgenteIR* meglio = nullptr;
        VistaIrst v_meglio;
        double d_meglio = richiesta_.raggio;
        for (const auto& s : sorgenti) {
            const VistaIrst v = vede(p, s, a);
            if (!v.vede() || v.rapporto < d_.soglia_aggancio() * richiesta_.k) continue;
            const double d = fra(richiesta_.az, richiesta_.el, v.az, v.el);
            if (d <= d_meglio && (!meglio || d < d_meglio - 1e-9)) meglio = &s, v_meglio = v, d_meglio = d;
        }
        richiesta_ = {};
        if (meglio) {
            aggancia(*meglio, v_meglio);
            return;
        }
        esito_ = EsitoIrst::nessun_bersaglio;
    }
    // le tracce della scansione invecchiano; in memoria durano quel che dura la memoria
    for (auto& t : tracce_) t.eta_s += dt;
    std::erase_if(tracce_, [this](const TracciaIrst& t) { return t.stato == StatoTraccia::memoria && t.eta_s > d_.memoria_s; });

    if (c.vs) {
        // ВС (33 §3.3): la fascia verticale davanti all'aereo; chi ci sta dentro abbastanza a lungo viene agganciato da solo
        if (!tracce_.empty()) tracce_.clear();
        fase_ = 0.0;
        const double mezza = d_.vs_larghezza_deg / 2.0;
        finestra_ora_ = {-mezza, mezza, d_.vs_el_min_deg, d_.vs_el_max_deg};
        std::map<int, double> sosta;
        const double soglia = d_.soglia_aggancio() * d_.vs_soglia;
        for (const auto& s : sorgenti) {
            const VistaIrst v = vede(p, s, a);
            if (!v.vede() || std::abs(v.az) > mezza || v.el < d_.vs_el_min_deg || v.el > d_.vs_el_max_deg || v.rapporto < soglia) continue;
            const auto prima = sosta_vs_.find(s.id);
            const double da = (prima == sosta_vs_.end() ? 0.0 : prima->second) + dt;
            // 1 s col segnale forte (quattro volte la soglia), 3 s alla soglia
            const double forte = std::clamp(std::log(v.rapporto / soglia) / std::log(4.0), 0.0, 1.0);
            if (da >= d_.vs_aggancio_max_s - (d_.vs_aggancio_max_s - d_.vs_aggancio_min_s) * forte) {
                aggancia(s, v);
                return;
            }
            sosta[s.id] = da;
        }
        sosta_vs_ = std::move(sosta);
        return;
    }
    sosta_vs_.clear();

    // la finestra di ricerca, tutta dentro il campo
    const FinestraIrst& w = d_.finestre[static_cast<std::size_t>(std::clamp(c.finestra, 0, static_cast<int>(d_.finestre.size()) - 1))];
    const double mezza_az = std::min(w.az_deg / 2.0, d_.az_max_deg), mezza_el = std::min(w.el_deg / 2.0, (d_.el_max_deg - d_.el_min_deg) / 2.0);
    const double caz = std::clamp(c.centro_az, -d_.az_max_deg + mezza_az, d_.az_max_deg - mezza_az);
    const double cel = std::clamp(c.centro_el, d_.el_min_deg + mezza_el, d_.el_max_deg - mezza_el);
    const std::array<double, 4> f{caz - mezza_az, caz + mezza_az, cel - mezza_el, cel + mezza_el};
    finestra_ora_ = f;
    // la scansione passa da sinistra a destra una volta per ciclo: ogni sorgente si guarda quando la barra le passa sopra
    const double dopo = fase_ + dt / w.ciclo_s;
    const auto giro = [&](double da, double a_fase) {
        for (const auto& s : sorgenti) {
            const double dx = s.x - p.pos[0], dy = s.y - p.pos[1], dz = s.z - p.pos[2], n = std::sqrt(dx * dx + dy * dy + dz * dz);
            if (n < 1.0) continue;
            double az = 0, el = 0;
            angoli(p, {dx / n, dy / n, dz / n}, az, el);
            if (az < f[0] || az > f[1] || el < f[2] || el > f[3]) continue;
            const double q = (az - f[0]) / (f[1] - f[0]);
            if (q <= da || q > a_fase) continue;
            const VistaIrst v = vede(p, s, a);
            if (v.vede()) vista_in_scansione(p, s, v, c);
        }
    };
    // (da, a]: il primo giro parte da prima dello zero, perché chi sta sul bordo sinistro si veda
    giro(fase_ <= 0.0 ? -1.0 : fase_, std::min(dopo, 1.0));
    if (dopo >= 1.0) {
        fine_ciclo(p, a, f);
        fase_ = dopo - 1.0;
        giro(-1.0, fase_);
    } else {
        fase_ = dopo;
    }
}

// --- il casco ---

void AnelloCasco::centra(double vista_az, double vista_el, const DatiIrst& d) {
    az = std::clamp(vista_az, -d.casco_az_max_deg, d.casco_az_max_deg);
    el = std::clamp(vista_el, d.casco_el_min_deg, d.casco_el_max_deg);
}

void AnelloCasco::muovi(const ComandoBrandeggio& c, double dt, double vista_az, double vista_el, const DatiIrst& d) {
    // un campo del brandeggio sono 10°, come per il cursore dell'HUD; ma la linea di mira del casco non va oltre i 20°/s [M]
    const double corsa = d.casco_velocita_deg_s * dt;
    az += std::clamp((c.vel_x * dt + c.passo_x) * CursoreHud::GRADI_PER_CAMPO, -corsa, corsa);
    el += std::clamp((c.vel_y * dt + c.passo_y) * CursoreHud::GRADI_PER_CAMPO, -corsa, corsa);
    // dentro i limiti veri del casco e dentro la vista in cui si è; una vista che guarda oltre i limiti lascia l'anello sul limite
    const auto dentro = [](double v, double centro, double mezzo, double basso, double alto) {
        double lo = std::max(basso, centro - mezzo), hi = std::min(alto, centro + mezzo);
        if (lo > hi) {
            if (centro > alto) lo = hi;
            else hi = lo;
        }
        return std::clamp(v, lo, hi);
    };
    az = dentro(az, vista_az, d.casco_vista_az_deg, -d.casco_az_max_deg, d.casco_az_max_deg);
    el = dentro(el, vista_el, d.casco_vista_el_deg, d.casco_el_min_deg, d.casco_el_max_deg);
}

// --- il Parol' ---

DatiIff DatiIff::carica(const std::string& percorso) {
    const toml::table t = leggi(percorso, "IFF");
    DatiIff d;
    d.durata_s = t["interrogazione"]["durata_s"].value_or(d.durata_s);
    d.portata_m = t["interrogazione"]["portata_m"].value_or(d.portata_m);
    d.campo_deg = t["interrogazione"]["campo_deg"].value_or(d.campo_deg);
    d.basi = nomi(t["risponde"]["basi"]);
    d.tipi = nomi(t["risponde"]["tipi"]);
    return d;
}

bool DatiIff::ha_parol(const std::string& tipo, const std::string& base) const {
    return std::find(tipi.begin(), tipi.end(), tipo) != tipi.end() && std::find(basi.begin(), basi.end(), base) != basi.end();
}

const char* nome_modo_vicino(ModoVicino m) {
    switch (m) {
        case ModoVicino::nessuno: return "";
        case ModoVicino::vs: return "ВС";
        case ModoVicino::opt: return "ОПТ";
        case ModoVicino::shlem: return "ШЛЕМ";
        case ModoVicino::fi0: return "Фи0";
    }
    return "";
}

}  // namespace prizrak
