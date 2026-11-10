#include "nucleo/volo.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double G0 = 9.80665;
constexpr double GRADI = std::numbers::pi / 180.0;
constexpr double SOTTOPASSO = 1.0 / 120.0;   // dossier 09 §1.3

[[noreturn]] void errore(const std::string& percorso, const std::string& cosa) {
    throw std::runtime_error(percorso + ": " + cosa);
}

std::vector<double> vettore(const toml::node_view<const toml::node>& n, const std::string& percorso, const std::string& chiave) {
    const auto* a = n.as_array();
    if (!a) errore(percorso, "manca la tabella «" + chiave + "»");
    std::vector<double> v;
    for (const auto& e : *a) {
        const auto x = e.value<double>();
        if (!x) errore(percorso, "«" + chiave + "»: valori non numerici");
        v.push_back(*x);
    }
    return v;
}

double numero(const toml::node_view<const toml::node>& n, const std::string& percorso, const std::string& chiave) {
    const auto x = n.value<double>();
    if (!x) errore(percorso, "manca il valore «" + chiave + "»");
    return *x;
}

Tabella1D tabella(const toml::node_view<const toml::node>& x, const toml::node_view<const toml::node>& y,
                  const std::string& percorso, const std::string& chiave) {
    Tabella1D t{vettore(x, percorso, chiave + " (ingresso)"), vettore(y, percorso, chiave)};
    if (t.x.size() != t.y.size() || t.x.empty()) errore(percorso, "«" + chiave + "»: ingressi e valori di lunghezza diversa");
    if (!std::is_sorted(t.x.begin(), t.x.end())) errore(percorso, "«" + chiave + "»: ingressi non crescenti");
    return t;
}

Tabella2D tabella2(const toml::node_view<const toml::node>& righe, const toml::node_view<const toml::node>& colonne,
                   const toml::node_view<const toml::node>& valori, const std::string& percorso, const std::string& chiave) {
    Tabella2D t{vettore(righe, percorso, chiave + " (righe)"), vettore(colonne, percorso, chiave + " (colonne)"), {}};
    const auto* a = valori.as_array();
    if (!a || a->size() != t.righe.size()) errore(percorso, "«" + chiave + "»: servono " + std::to_string(t.righe.size()) + " righe");
    for (const auto& r : *a) {
        const auto* ra = r.as_array();
        if (!ra || ra->size() != t.colonne.size()) errore(percorso, "«" + chiave + "»: riga di lunghezza sbagliata");
        for (const auto& e : *ra) t.valori.push_back(e.value<double>().value_or(0.0));
    }
    return t;
}

}  // namespace

// --- atmosfera ---

Aria isa(double quota) {
    const double h = std::clamp(quota, -500.0, 20000.0);
    constexpr double R = 287.053;
    Aria a;
    if (h <= 11000.0) {
        a.t = 288.15 - 0.0065 * h;
        a.p = 101325.0 * std::pow(a.t / 288.15, 5.25588);
    } else {
        a.t = 216.65;
        a.p = 22632.06 * std::exp(-G0 * (h - 11000.0) / (R * 216.65));
    }
    a.rho = a.p / (R * a.t);
    a.a = std::sqrt(1.4 * R * a.t);
    return a;
}

// --- tabelle ---

double Tabella1D::operator()(double v) const {
    if (x.empty()) return 0.0;
    if (v <= x.front()) return y.front();
    if (v >= x.back()) return y.back();
    const auto i = static_cast<std::size_t>(std::upper_bound(x.begin(), x.end(), v) - x.begin()) - 1;
    const double t = (v - x[i]) / (x[i + 1] - x[i]);
    return y[i] + (y[i + 1] - y[i]) * t;
}

double Tabella2D::operator()(double r, double c) const {
    auto posizione = [](const std::vector<double>& ax, double v, std::size_t& i, double& t) {
        if (v <= ax.front()) { i = 0; t = 0.0; return; }
        if (v >= ax.back()) { i = ax.size() - 2; t = 1.0; return; }
        i = static_cast<std::size_t>(std::upper_bound(ax.begin(), ax.end(), v) - ax.begin()) - 1;
        t = (v - ax[i]) / (ax[i + 1] - ax[i]);
    };
    if (righe.size() < 2 || colonne.size() < 2) return valori.empty() ? 0.0 : valori.front();
    std::size_t i = 0, j = 0;
    double ti = 0, tj = 0;
    posizione(righe, r, i, ti);
    posizione(colonne, c, j, tj);
    const std::size_t nc = colonne.size();
    auto V = [&](std::size_t a, std::size_t b) { return valori[a * nc + b]; };
    return (V(i, j) * (1 - tj) + V(i, j + 1) * tj) * (1 - ti) + (V(i + 1, j) * (1 - tj) + V(i + 1, j + 1) * tj) * ti;
}

// --- dati ---

DatiAereo DatiAereo::carica(const std::string& p) {
    toml::table t;
    try {
        t = toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    const toml::node_view<const toml::node> r{t};
    DatiAereo d;
    d.nome = r["nome"].value_or(std::string{"?"});
    d.superficie = numero(r["riferimenti"]["superficie_m2"], p, "superficie_m2");
    d.apertura = numero(r["riferimenti"]["apertura_m"], p, "apertura_m");
    d.corda = numero(r["riferimenti"]["corda_media_m"], p, "corda_media_m");
    const auto m = r["masse"];
    d.vuoto = numero(m["vuoto_kg"], p, "vuoto_kg");
    d.pilota = numero(m["pilota_kg"], p, "pilota_kg");
    d.carburante_massimo = numero(m["carburante_massimo_kg"], p, "carburante_massimo_kg");
    d.carico = numero(m["carico_kg"], p, "carico_kg");
    d.ixx = tabella(m["masse_kg"], m["ixx"], p, "ixx");
    d.iyy = tabella(m["masse_kg"], m["iyy"], p, "iyy");
    d.izz = tabella(m["masse_kg"], m["izz"], p, "izz");
    d.ixz = tabella(m["masse_kg"], m["ixz"], p, "ixz");
    const auto pt = r["aero"]["portanza"];
    d.cl_alfa = tabella(pt["alfa_deg"], pt["cl"], p, "cl");
    d.cl_mach = tabella(pt["mach"], pt["fattore_mach"], p, "fattore_mach");
    d.cl_q = numero(pt["cl_q"], p, "cl_q");
    d.cl_de = numero(pt["cl_de"], p, "cl_de");
    const auto rs = r["aero"]["resistenza"];
    d.cd0 = numero(rs["cd0"], p, "cd0");
    d.cd_onda = tabella(rs["mach"], rs["dcd_onda"], p, "dcd_onda");
    d.k_sub = numero(rs["k_subsonico"], p, "k_subsonico");
    d.cl_rottura = numero(rs["cl_rottura"], p, "cl_rottura");
    d.k_alto = numero(rs["k_alto"], p, "k_alto");
    d.allungamento = numero(rs["allungamento"], p, "allungamento");
    d.freccia_ba = numero(rs["freccia_bordo_attacco_deg"], p, "freccia_bordo_attacco_deg");
    d.cd_alto = tabella(rs["alfa_alto_deg"], rs["cd_alto"], p, "cd_alto");
    const auto b = r["aero"]["beccheggio"];
    d.cm0 = numero(b["cm0"], p, "cm0");
    d.cm_alfa = numero(b["cm_alfa"], p, "cm_alfa");
    d.cm_alfa_super = numero(b["cm_alfa_supersonico"], p, "cm_alfa_supersonico");
    d.cm_q = numero(b["cm_q"], p, "cm_q");
    d.cm_alfa_punto = numero(b["cm_alfa_punto"], p, "cm_alfa_punto");
    d.cm_de = numero(b["cm_de"], p, "cm_de");
    const auto l = r["aero"]["laterale"];
    d.cy_beta = numero(l["cy_beta"], p, "cy_beta");
    d.cy_dr = numero(l["cy_dr"], p, "cy_dr");
    d.cl_beta = tabella(l["alfa_deg"], l["cl_beta"], p, "cl_beta");
    d.cn_beta = tabella(l["alfa_deg"], l["cn_beta"], p, "cn_beta");
    d.cl_p = numero(l["cl_p"], p, "cl_p");
    d.cl_r = numero(l["cl_r"], p, "cl_r");
    d.cl_da = numero(l["cl_da"], p, "cl_da");
    d.cl_dr = numero(l["cl_dr"], p, "cl_dr");
    d.cn_p = numero(l["cn_p"], p, "cn_p");
    d.cn_r = numero(l["cn_r"], p, "cn_r");
    d.cn_da = numero(l["cn_da"], p, "cn_da");
    d.cn_dr = numero(l["cn_dr"], p, "cn_dr");
    const auto mo = r["motore"];
    d.motori = static_cast<int>(numero(mo["numero"], p, "numero"));
    d.spinta_secco = numero(mo["spinta_secco_kgf"], p, "spinta_secco_kgf");
    d.spinta_pb = numero(mo["spinta_postbruciatore_kgf"], p, "spinta_postbruciatore_kgf");
    d.minimo = numero(mo["minimo_frazione"], p, "minimo_frazione");
    d.lapse_secco = tabella2(mo["quote_km"], mo["lapse_mach"], mo["lapse_secco"], p, "lapse_secco");
    d.lapse_pb = tabella2(mo["quote_km"], mo["lapse_mach"], mo["lapse_postbruciatore"], p, "lapse_postbruciatore");
    d.tempo_minimo_massimale = numero(mo["tempo_minimo_massimale_s"], p, "tempo_minimo_massimale_s");
    d.pb_ritardo = numero(mo["postbruciatore_ritardo_s"], p, "postbruciatore_ritardo_s");
    d.pb_salita = numero(mo["postbruciatore_salita_s"], p, "postbruciatore_salita_s");
    d.consumo_secco = numero(mo["consumo_secco"], p, "consumo_secco");
    d.consumo_pb = numero(mo["consumo_postbruciatore"], p, "consumo_postbruciatore");
    return d;
}

LeggiVolo LeggiVolo::carica(const std::string& p) {
    toml::table t;
    try {
        t = toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    const toml::node_view<const toml::node> r{t};
    LeggiVolo l;
    auto v = [&](const char* sez, const char* k, double& dove) { dove = r[sez][k].value_or(dove); };
    v("limiti", "alfa_deg", l.alfa_max);
    v("limiti", "nz_max", l.nz_max);
    v("limiti", "nz_min", l.nz_min);
    v("limiti", "rollio_max_deg_s", l.p_max);
    v("superfici", "equilibratore_min_deg", l.de_min);
    v("superfici", "equilibratore_max_deg", l.de_max);
    v("superfici", "alettoni_deg", l.da_max);
    v("superfici", "timone_deg", l.dr_max);
    v("superfici", "attuatore_tau_s", l.attuatore_tau);
    v("superfici", "attuatore_vel_deg_s", l.attuatore_vel);
    v("guadagni", "q_riferimento_pa", l.q_rif);
    v("guadagni", "q_minimo_pa", l.q_min);
    v("beccheggio", "kq", l.kq);
    v("beccheggio", "kp_nz", l.kp_nz);
    v("beccheggio", "ki_nz", l.ki_nz);
    v("beccheggio", "k_alfa", l.k_alfa);
    v("rollio", "kp", l.kp_rollio);
    v("imbardata", "k_beta", l.k_beta);
    v("imbardata", "k_r", l.k_r);
    v("sau", "k_rollio", l.sau_k_rollio);
    v("sau", "k_gamma", l.sau_k_gamma);
    v("sau", "k_quota", l.sau_k_quota);
    v("sau", "k_vz", l.sau_k_vz);
    v("sau", "soglia_cloche", l.sau_soglia);
    v("sau", "k_suolo", l.sau_k_suolo);
    v("sau", "rollio_max", l.sau_rollio_max);
    v("sau", "rollio_rotta", l.sau_rollio_rotta);
    v("sau", "k_rotta", l.sau_k_rotta);
    return l;
}

// --- aereo ---

namespace {

// matrice NED → corpo dal quaternione (q0 scalare)
struct Dcm {
    double m[3][3];
    explicit Dcm(const std::array<double, 4>& q) {
        const double a = q[0], b = q[1], c = q[2], d = q[3];
        m[0][0] = 1 - 2 * (c * c + d * d); m[0][1] = 2 * (b * c + a * d);     m[0][2] = 2 * (b * d - a * c);
        m[1][0] = 2 * (b * c - a * d);     m[1][1] = 1 - 2 * (b * b + d * d); m[1][2] = 2 * (c * d + a * b);
        m[2][0] = 2 * (b * d + a * c);     m[2][1] = 2 * (c * d - a * b);     m[2][2] = 1 - 2 * (b * b + c * c);
    }
};

std::array<double, 4> quaternione(double psi, double theta, double phi) {
    const double cy = std::cos(psi / 2), sy = std::sin(psi / 2), cp = std::cos(theta / 2), sp = std::sin(theta / 2);
    const double cr = std::cos(phi / 2), sr = std::sin(phi / 2);
    return {cr * cp * cy + sr * sp * sy, sr * cp * cy - cr * sp * sy, cr * sp * cy + sr * cp * sy, cr * cp * sy - sr * sp * cy};
}

struct Forze {
    double fx, fy, fz, l, m, n;   // N, N·m, assi corpo
    double alfa, beta, mach, qbar, v;
};

}  // namespace

Aereo::Aereo(DatiAereo dati, LeggiVolo leggi) : d_(std::move(dati)), l_(leggi) {}

namespace {
// coefficienti e forze aerodinamiche più la spinta, per uno stato e le superfici date
Forze forze_aereo(const DatiAereo& d, const StatoVolo& s, double de, double da, double dr, double spinta, const ContributoAero& ca_, double imbardata = 0.0,
                  double cd_extra = 0.0) {
    Forze f{};
    const double v = std::max(std::sqrt(s.u * s.u + s.v * s.v + s.w * s.w), 1.0);
    const Aria aria = isa(s.z);
    f.v = v;
    f.alfa = std::atan2(s.w, s.u);
    f.beta = std::asin(std::clamp(s.v / v, -1.0, 1.0));
    f.mach = v / aria.a;
    f.qbar = 0.5 * aria.rho * v * v;
    const double ad = f.alfa / GRADI;
    const double ph = s.p * d.apertura / (2 * v), qh = s.qr * d.corda / (2 * v), rh = s.r * d.apertura / (2 * v);
    const double de_r = de * GRADI, da_r = da * GRADI, dr_r = dr * GRADI;

    const double cl = (d.cl_alfa(ad) * d.cl_mach(f.mach) + d.cl_q * qh + d.cl_de * de_r) * ca_.effetto_suolo + ca_.dcl;
    double k;
    const double acl = std::abs(cl);
    const double k_sub = acl <= d.cl_rottura ? d.k_sub
                                             : d.k_sub + (d.k_alto - d.k_sub) * std::min(1.0, (acl - d.cl_rottura) / (1.05 - d.cl_rottura));
    if (f.mach <= 0.95) {
        k = k_sub;
    } else {
        const double m = std::max(f.mach, 1.05), r = std::sqrt(m * m - 1.0);
        const double k_sup = d.allungamento * (m * m - 1.0) * std::cos(d.freccia_ba * GRADI) / (4.0 * d.allungamento * r - 2.0);
        const double t = std::clamp((f.mach - 0.95) / 0.10, 0.0, 1.0);
        k = k_sub + (k_sup - k_sub) * t;
    }
    double cd = d.cd0 + cd_extra + ca_.dcd + d.cd_onda(f.mach) + k * cl * cl;
    if (std::abs(ad) > 25.0) cd = std::max(cd, d.cd_alto(std::abs(ad)));
    const double cy = d.cy_beta * f.beta + d.cy_dr * dr_r;
    const double t_sup = std::clamp((f.mach - 0.9) / 0.2, 0.0, 1.0);
    const double cma = d.cm_alfa + (d.cm_alfa_super - d.cm_alfa) * t_sup;
    const double cm = d.cm0 + cma * f.alfa + d.cm_q * qh + d.cm_de * de_r * ca_.coda + ca_.dcm - cl * ca_.dx_cg / d.corda;
    double cll = d.cl_beta(ad) * f.beta + d.cl_p * ph * ca_.f_clp + d.cl_r * rh + d.cl_da * da_r * ca_.f_clda + d.cl_dr * dr_r + ca_.dcll;
    if (ca_.dy_cg != 0.0) cll += cl * ca_.dy_cg / d.apertura;   // la portanza passa a sinistra del baricentro spostato a destra: rolla a destra
    const double cn = d.cn_beta(ad) * f.beta * ca_.f_cnb + d.cn_p * ph + d.cn_r * rh * ca_.f_cnr + d.cn_da * da_r + d.cn_dr * dr_r * ca_.f_cndr;

    const double ca = std::cos(f.alfa), sa = std::sin(f.alfa);
    const double qs = f.qbar * d.superficie;
    f.fx = qs * (-cd * ca + cl * sa) + spinta + f.qbar * ca_.fx_q;
    f.fy = qs * cy + f.qbar * ca_.fy_q;
    f.fz = qs * (-cd * sa - cl * ca) + f.qbar * ca_.fz_q + ca_.fz_n;
    f.l = qs * d.apertura * cll + f.qbar * ca_.l_q;
    f.m = qs * d.corda * cm + f.qbar * ca_.m_q;
    f.n = qs * d.apertura * cn + imbardata + f.qbar * ca_.n_q;
    return f;
}
}  // namespace

ContattoSuolo contatto_ruote(const Configurazione& conf, double suolo_z, double v_kmh, double pedaliera, double freno, bool pista, bool idraulica) {
    const DatiConfigurazione& d = conf.dati();
    ContattoSuolo q;
    q.suolo_z = suolo_z;
    q.mu_rot = pista ? d.su_mu_rot : d.su_mu_rot_erba;
    q.mu_lat = pista ? d.su_mu_lat : d.su_mu_lat_erba;
    q.mu_freno = pista ? d.su_mu_freni : d.su_mu_freni_erba;
    const double v = std::abs(v_kmh);
    const double t1 = std::clamp((v - d.su_v0) / 30.0, 0.0, 1.0), t2 = std::clamp((v - d.su_v1) / 30.0, 0.0, 1.0);
    const double corsa = (d.su_sterzo0 + (d.su_sterzo1 - d.su_sterzo0) * t1) * (1.0 - t2);
    for (int i = 0; i < 3; ++i) {
        GambaSuolo& g = q.gambe[static_cast<std::size_t>(i)];
        const auto& dg = d.gambe[static_cast<std::size_t>(i)];
        g.x = dg.x, g.y = dg.y, g.z = dg.z, g.k = dg.k, g.c = dg.c;
        g.fuori = conf.gamba_bloccata_giu(i);
        q.attivo = true;
        if (dg.y == 0.0) {
            if (idraulica) g.sterzo = pedaliera * corsa;
        } else {
            const double scarica = std::clamp(((dg.y < 0.0 ? pedaliera : -pedaliera) - 0.25) / 0.75, 0.0, 1.0);
            g.freno_n = d.su_freno * freno * (1.0 - scarica);
        }
    }
    return q;
}

void Aereo::ruote(const StatoVolo& s, double& fx, double& fy, double& fz, double& l, double& m, double& n) const {
    const Dcm c(s.q);
    for (const GambaSuolo& g : contatto_.gambe) {
        if (!g.fuori) continue;
        // dov'è la ruota: corpo → NED → su
        const double rd = c.m[0][2] * g.x + c.m[1][2] * g.y + c.m[2][2] * g.z;
        const double p = contatto_.suolo_z - (s.z - rd);   // quanto è dentro il suolo
        if (p <= 0.0) continue;
        // la sua velocità: del corpo, più la rotazione, più il vento: rispetto al suolo
        const double ux = s.u + s.qr * g.z - s.r * g.y, uy = s.v + s.r * g.x - s.p * g.z, uz = s.w + s.p * g.y - s.qr * g.x;
        const double vn = c.m[0][0] * ux + c.m[1][0] * uy + c.m[2][0] * uz + vento_n_;
        const double ve = c.m[0][1] * ux + c.m[1][1] * uy + c.m[2][1] * uz + vento_e_;
        const double vd = c.m[0][2] * ux + c.m[1][2] * uy + c.m[2][2] * uz;
        const double N = std::max(0.0, g.k * p + g.c * vd);
        // dove punta: l'asse del corpo girato dallo sterzo, sul piano orizzontale
        const double cs = std::cos(g.sterzo * GRADI), ss = std::sin(g.sterzo * GRADI);
        double hn = c.m[0][0] * cs + c.m[1][0] * ss, he = c.m[0][1] * cs + c.m[1][1] * ss;
        const double hh = std::max(std::hypot(hn, he), 1e-6);
        hn /= hh, he /= hh;
        const double ln = -he, le = hn;
        const double vlon = vn * hn + ve * he, vlat = vn * ln + ve * le;
        // fermo la gomma tiene di più che strisciando
        const double mu_f = std::abs(vlon) < 0.5 ? 0.9 : contatto_.mu_freno;
        const double lim_lon = (contatto_.mu_rot + g.mu_extra) * N + std::min(g.freno_n, mu_f * N), lim_lat = contatto_.mu_lat * N;
        const double flon = std::clamp(-vlon * (g.freno_n > 0.0 ? 1.0e6 : 1.0e5), -lim_lon, lim_lon), flat = std::clamp(-vlat * 6.0e4, -lim_lat, lim_lat);
        const double fn = flon * hn + flat * ln, fe = flon * he + flat * le, fd = -N;
        const double bx = c.m[0][0] * fn + c.m[0][1] * fe + c.m[0][2] * fd;
        const double by = c.m[1][0] * fn + c.m[1][1] * fe + c.m[1][2] * fd;
        const double bz = c.m[2][0] * fn + c.m[2][1] * fe + c.m[2][2] * fd;
        fx += bx, fy += by, fz += bz;
        l += g.y * bz - g.z * by;
        m += g.z * bx - g.x * bz;
        n += g.x * by - g.y * bx;
    }
    // lo scafo: nessuna ruota, l'attrito contro la velocità. Gli sbilanciamenti fanno imbardata e rollio da soli
    if (contatto_.scafo_attivo)
    for (const GambaSuolo& g : contatto_.scafo) {
        const double rd = c.m[0][2] * g.x + c.m[1][2] * g.y + c.m[2][2] * g.z;
        const double p = contatto_.suolo_z - (s.z - rd);
        if (p <= 0.0) continue;
        const double ux = s.u + s.qr * g.z - s.r * g.y, uy = s.v + s.r * g.x - s.p * g.z, uz = s.w + s.p * g.y - s.qr * g.x;
        const double vn = c.m[0][0] * ux + c.m[1][0] * uy + c.m[2][0] * uz + vento_n_;
        const double ve = c.m[0][1] * ux + c.m[1][1] * uy + c.m[2][1] * uz + vento_e_;
        const double vd = c.m[0][2] * ux + c.m[1][2] * uy + c.m[2][2] * uz;
        const double N = std::max(0.0, g.k * p + g.c * vd);
        const double sp = std::hypot(vn, ve), F = contatto_.mu_scafo * N * std::min(sp / 0.5, 1.0);
        const double fn = sp > 1e-6 ? -F * vn / sp : 0.0, fe = sp > 1e-6 ? -F * ve / sp : 0.0, fd = -N;
        const double bx = c.m[0][0] * fn + c.m[0][1] * fe + c.m[0][2] * fd;
        const double by = c.m[1][0] * fn + c.m[1][1] * fe + c.m[1][2] * fd;
        const double bz = c.m[2][0] * fn + c.m[2][1] * fe + c.m[2][2] * fd;
        fx += bx, fy += by, fz += bz;
        l += g.y * bz - g.z * by;
        m += g.z * bx - g.x * bz;
        n += g.x * by - g.y * bx;
    }
}

double Aereo::velocita_suolo() const {
    const auto v = verso_mondo({s_.u, s_.v, s_.w});
    return std::hypot(v[0] + vento_e_, v[1] + vento_n_);
}

void Aereo::inizia_a_terra(double x, double y, double z_suolo, double prua_deg, double carburante_kg, double baricentro_m) {
    inizia(x, y, z_suolo + baricentro_m, prua_deg, 80.0, carburante_kg);
    s_.u = s_.v = s_.w = 0.0;
    s_.q = quaternione(prua_deg * GRADI, 0.0, 0.0);
    de_ = da_ = dr_ = 0.0;
    a_terra_ = true;
    for (Motore& m : motori_) m.n2 = 0.0, m.spinta = 0.0;
    spinta_ = d_.motori * d_.spinta_secco * G0 * d_.lapse_secco(z_suolo / 1000.0, 0.0) * d_.minimo;
    for (Motore& m : motori_) m.spinta = spinta_ / 2.0;
    manetta_equilibrio_ = 0.0;
    calcola_uscite();
}

Aereo::Derivate Aereo::derivate(const StatoVolo& s) const {
    Forze f = forze_aereo(d_, in_aria(s), de_, da_, dr_, spinta_, contributo_, imbardata_motori_, cd_extra_ + cd_regola_);
    if (contatto_.attivo) ruote(s, f.fx, f.fy, f.fz, f.l, f.m, f.n);
    if (esterna_.attiva) f.fx += esterna_.fx, f.fy += esterna_.fy, f.fz += esterna_.fz, f.l += esterna_.l, f.m += esterna_.m, f.n += esterna_.n;   // il rinculo (nodo 79)
    const Dcm c(s.q);
    const double m = massa_;
    const double gx = G0 * c.m[0][2], gy = G0 * c.m[1][2], gz = G0 * c.m[2][2];
    Derivate o{};
    o.du = s.r * s.v - s.qr * s.w + f.fx / m + gx;
    o.dv = s.p * s.w - s.r * s.u + f.fy / m + gy;
    o.dw = s.qr * s.u - s.p * s.v + f.fz / m + gz;
    const double gam = ixx_ * izz_ - ixz_ * ixz_;
    const double p = s.p, q = s.qr, r = s.r;
    o.dp = (izz_ * f.l + ixz_ * f.n + ixz_ * (ixx_ - iyy_ + izz_) * p * q - (izz_ * (izz_ - iyy_) + ixz_ * ixz_) * q * r) / gam + scia_dp_;
    o.dqr = (f.m + (izz_ - ixx_) * p * r - ixz_ * (p * p - r * r)) / iyy_;
    o.dr = (ixz_ * f.l + ixx_ * f.n + (ixx_ * (ixx_ - iyy_) + ixz_ * ixz_) * p * q - ixz_ * (ixx_ - iyy_ + izz_) * q * r) / gam;
    const auto& qq = s.q;
    o.dq0 = -0.5 * (qq[1] * p + qq[2] * q + qq[3] * r);
    o.dq1 = 0.5 * (qq[0] * p + qq[2] * r - qq[3] * q);
    o.dq2 = 0.5 * (qq[0] * q + qq[3] * p - qq[1] * r);
    o.dq3 = 0.5 * (qq[0] * r + qq[1] * q - qq[2] * p);
    // velocità nel NED = Cᵀ · (u, v, w); nel piano locale x = est, y = nord, z = su
    const double vn = c.m[0][0] * s.u + c.m[1][0] * s.v + c.m[2][0] * s.w;
    const double ve = c.m[0][1] * s.u + c.m[1][1] * s.v + c.m[2][1] * s.w;
    const double vd = c.m[0][2] * s.u + c.m[1][2] * s.v + c.m[2][2] * s.w;
    o.dx = ve + vento_e_;
    o.dy = vn + vento_n_;
    o.dz = -vd;
    return o;
}

void Aereo::inizia(double x, double y, double z, double prua_deg, double velocita, double carburante_kg) {
    zavorra_ = 0.0;
    contributo_ = {};   // si riparte tutto dentro: l'equilibrio qui sotto non deve sentire il volo di prima
    contatto_ = {};
    a_terra_ = scafo_terra_ = false;
    carburante_ = std::clamp(carburante_kg, 0.0, d_.carburante_massimo);
    aggiorna_masse();
    const Aria aria = isa(z);
    const double qbar = 0.5 * aria.rho * velocita * velocita;
    const double cl_voluto = massa_ * G0 / (qbar * d_.superficie);
    const double mach = velocita / aria.a;
    // α di equilibrio per bisezione su CL(α)
    double a0 = -5.0, a1 = 22.0;
    for (int i = 0; i < 50; ++i) {
        const double am = (a0 + a1) / 2;
        (d_.cl_alfa(am) * d_.cl_mach(mach) < cl_voluto ? a0 : a1) = am;
    }
    const double alfa = (a0 + a1) / 2 * GRADI;
    s_ = {};
    s_.x = x; s_.y = y; s_.z = z;
    s_.u = velocita * std::cos(alfa);
    s_.w = velocita * std::sin(alfa);
    s_.q = quaternione(prua_deg * GRADI, alfa, 0.0);
    de_ = -(d_.cm0 + d_.cm_alfa * alfa) / d_.cm_de / GRADI;
    da_ = dr_ = 0.0;
    int_nz_ = 0.0;
    sau_ = ModoSau::spento;
    sau_gamma_attivo_ = false;
    turb_.azzera();
    // manetta d'equilibrio: spinta = resistenza
    for (Motore& mo : motori_) mo = {};
    impianti_ = 2;
    cd_extra_ = imbardata_motori_ = 0.0;
    esterna_ = {};
    fattore_spinta_ = 1.0;
    spinta_ = 0.0;
    const Forze f = forze_aereo(d_, s_, de_, 0.0, 0.0, 0.0, contributo_);
    const double resistenza = -f.fx;
    const double massimale = d_.motori * d_.spinta_secco * G0 * d_.lapse_secco(z / 1000.0, mach);
    const double n2 = std::clamp((resistenza / massimale - d_.minimo) / (1.0 - d_.minimo), 0.0, 1.0);
    manetta_equilibrio_ = n2;
    for (Motore& mo : motori_) mo.n2 = n2;
    spinta_ = massimale * (d_.minimo + (1.0 - d_.minimo) * n2);
    for (Motore& mo : motori_) mo.spinta = spinta_ / 2.0;
    calcola_uscite();
}

void Aereo::sau_circuito(double x, double y, double raggio, int verso) {
    circuito_ = {x, y, raggio, verso};
    const bool teneva = sau_ == ModoSau::quota || sau_ == ModoSau::rotta || sau_ == ModoSau::circuito;
    const double q = sau_quota_;
    sau(ModoSau::circuito);
    if (teneva) sau_quota_ = q;
}

void Aereo::sau_rotta(double x, double y) {
    rotta_x_ = x, rotta_y_ = y;
    if (sau_ == ModoSau::rotta) return;
    const bool teneva = sau_ == ModoSau::quota || sau_ == ModoSau::circuito;
    const double q = sau_quota_;
    sau(ModoSau::rotta);
    if (teneva) sau_quota_ = q;
}

void Aereo::sau(ModoSau m) {
    sau_ = m;
    sau_quota_ = s_.z;
    int_nz_ = 0.0;
}

void Aereo::leggi_di_controllo(const ComandiVolo& c, double h) {
    // lo sforzo del pilota scollega i modi d'assetto (dossier 09 §3.3), anche l'inseguimento del terreno: scelta dell'utente, per poter sempre riprendere l'aereo
    if (sau_ != ModoSau::spento && (std::abs(c.cloche_x) > l_.sau_soglia || std::abs(c.cloche_y) > l_.sau_soglia))
        sau_ = ModoSau::spento;
    // Sulle ruote il comando di volo non cerca un carico: la cloche muove gli equilibratori, la pedaliera il timone. Dossier 25 §C
    if (contatto_.attivo && (a_terra_ || scafo_terra_)) {
        sau_ = ModoSau::spento;
        int_nz_ = 0.0;
        const auto muovi = [&](double& x, double cmd) {
            if (impianti_ <= 0) return;
            const double passo = (cmd - x) * (1.0 - std::exp(-h / l_.attuatore_tau));
            const double vel = impianti_ == 1 ? 0.5 * l_.attuatore_vel : l_.attuatore_vel;
            x += std::clamp(passo, -vel * h, vel * h);
        };
        // in beccheggio chiede un rateo, non una superficie: fino a 5°/s a cloche tutta tirata (dossier 25 §C3, 3 °/s). Lasciata, tiene l'assetto: senza, un aereo instabile scappa su fino alla coda. STIMA il guadagno
        muovi(de_, std::clamp(8.0 * (s_.qr / GRADI - 5.0 * c.cloche_y), l_.de_min, l_.de_max));
        muovi(da_, c.cloche_x * l_.da_max);
        muovi(dr_, c.pedaliera * l_.dr_max);
        return;
    }
    const Forze f = forze_aereo(d_, in_aria(s_), de_, da_, dr_, spinta_, contributo_);
    const double v = std::max(f.v, 50.0);
    const double theta = beccheggio() * GRADI, phi = rollio() * GRADI;
    const double pmax = l_.p_max * GRADI;
    double nz_cmd, p_cmd;
    if (sau_ == ModoSau::spento) {
        nz_cmd = c.cloche_y >= 0 ? 1.0 + c.cloche_y * (l_.nz_max - 1.0) : 1.0 - c.cloche_y * (l_.nz_min - 1.0);
        p_cmd = c.cloche_x * pmax;
    } else {
        // ali livellate, o l'inclinazione del cerchio; poi la traiettoria a zero (orizzonte) o la quota tenuta
        double phi_cmd = 0.0;
        if (sau_ == ModoSau::circuito) {
            // la rotta voluta è la tangente al cerchio, piegata dentro o fuori se si è fuori raggio; l'inclinazione è quella di
            // una virata coordinata a quel raggio, più la correzione dell'errore di rotta
            auto vm = verso_mondo({s_.u, s_.v, s_.w});
            vm[0] += vento_e_, vm[1] += vento_n_;   // la rotta sul terreno
            const double dx = s_.x - circuito_.x, dy = s_.y - circuito_.y;
            const double verso = circuito_.verso >= 0 ? 1.0 : -1.0;
            const double vh = std::max(std::hypot(vm[0], vm[1]), 50.0);
            // un raggio più stretto di quanto si può volare a questa velocità non si raggiunge: al limite d'inclinazione verrebbe un
            // cerchio spostato, che non converge. Si punta al più stretto volabile, con un margine per le correzioni
            const double r_volabile = vh * vh / (G0 * std::tan(0.9 * l_.sau_rollio_max * GRADI));
            const double dist = std::max(std::hypot(dx, dy), 1.0), r = std::max(circuito_.raggio, r_volabile);
            const double rotta_ora = std::atan2(vm[0], vm[1]);
            const double dentro = std::atan(1.5 * (dist - r) / r);   // saturato a 90° lontano dal cerchio: si punta il centro
            const double voluta = std::atan2(dx, dy) + verso * (std::numbers::pi / 2.0 + dentro);
            const double errore = std::remainder(voluta - rotta_ora, 2.0 * std::numbers::pi);
            const double lim = l_.sau_rollio_max * GRADI;
            phi_cmd = std::clamp(verso * std::atan(vh * vh / (G0 * r)) + l_.sau_k_rotta * errore, -lim, lim);
        }
        if (sau_ == ModoSau::rotta) {
            // dritti al punto: l'inclinazione viene dall'errore di rotta, fino al limite
            auto vm = verso_mondo({s_.u, s_.v, s_.w});
            vm[0] += vento_e_, vm[1] += vento_n_;   // la rotta sul terreno: il SAU corregge da solo la deriva
            const double errore = std::remainder(std::atan2(rotta_x_ - s_.x, rotta_y_ - s_.y) - std::atan2(vm[0], vm[1]), 2.0 * std::numbers::pi);
            const double lim = l_.sau_rollio_rotta * GRADI;
            phi_cmd = std::clamp(l_.sau_k_rotta * errore, -lim, lim);
        }
        p_cmd = std::clamp(l_.sau_k_rollio * (phi_cmd - phi), -pmax * 0.5, pmax * 0.5);
        const double gamma = std::asin(std::clamp(velocita_verticale() / v, -1.0, 1.0));
        const double base = std::abs(phi) < 75.0 * GRADI ? 1.0 / std::max(std::cos(phi), 0.3) : 0.5;
        if (sau_ == ModoSau::orizzonte) nz_cmd = base - l_.sau_k_gamma * gamma;
        else if (sau_gamma_attivo_) nz_cmd = std::clamp(base + l_.sau_k_suolo * (sau_gamma_ - gamma) * v / G0 / std::max(std::cos(phi), 0.3), sau_nz_min_, sau_nz_max_);
        else nz_cmd = base + std::clamp(l_.sau_k_quota * (sau_quota_ - s_.z), -1.0, 1.0) - l_.sau_k_vz * velocita_verticale();   // limitato: i cambi di quota sono salite morbide
        nz_cmd = std::clamp(nz_cmd, 0.0, 4.0);
    }
    nz_cmd = std::clamp(nz_cmd, l_.nz_min, std::min(l_.nz_max, limite_massa_));
    // beccheggio: anello interno sulla velocità di beccheggio, esterno sul fattore di carico con integrale
    const double ks = std::clamp(l_.q_rif / std::max(f.qbar, l_.q_min), 0.2, 6.0);
    const double err = nz_cmd - nz_;
    const double cc = std::cos(theta) * std::cos(phi);
    double q_cmd = G0 / v * (nz_cmd - cc + l_.kp_nz * err + int_nz_);
    // limitatore di α (OPR): non più della velocità che porta α al limite partendo dalla curvatura attuale
    const double alfa_d = f.alfa / GRADI;
    const double q_lim = G0 / v * (nz_ - cc) + l_.k_alfa * (l_.alfa_max - alfa_d) * GRADI;
    const bool limitato = q_cmd > q_lim;
    if (limitato) q_cmd = q_lim;
    limite_alfa_ = alfa_d > l_.alfa_max - 0.5;
    limite_g_ = nz_ > l_.nz_max - 0.2 || nz_ < l_.nz_min + 0.2;
    const double de_cmd = l_.kq * ks * (s_.qr - q_cmd) / GRADI;
    // integrale con anti-windup: fermo se il limitatore taglia o se l'equilibratore è a fondo corsa nel verso dell'errore
    const bool saturo = (de_cmd <= l_.de_min && err > 0) || (de_cmd >= l_.de_max && err < 0);
    // integrazione condizionata: solo vicino al comando, così le tirate brusche non caricano l'integrale
    if (!(limitato && err > 0) && !saturo && std::abs(err) < 0.5)
        int_nz_ = std::clamp(int_nz_ + l_.ki_nz * err * h, -1.5, 1.5);
    const double da_cmd = l_.kp_rollio * ks * (p_cmd - s_.p) / GRADI;
    const double r_coord = G0 * std::sin(phi) * std::cos(theta) / v;
    const double dr_cmd = (l_.k_beta * ks * f.beta + l_.k_r * ks * (r_coord - s_.r)) / GRADI + c.pedaliera * l_.dr_max;
    // attuatori del primo ordine con velocità limitata
    auto attuatore = [&](double& x, double cmd, double lo, double hi) {
        // l'idraulica: con un impianto solo la metà della velocità, senza nessuno la superficie resta dov'è (dossier 09 §3.4)
        if (impianti_ <= 0) return;
        const double t = std::clamp(cmd, lo, hi);
        const double passo = (t - x) * (1.0 - std::exp(-h / l_.attuatore_tau));
        const double vel = impianti_ == 1 ? 0.5 * l_.attuatore_vel : l_.attuatore_vel;
        x += std::clamp(passo, -vel * h, vel * h);
    };
    attuatore(de_, de_cmd, l_.de_min, l_.de_max);
    attuatore(da_, da_cmd, -l_.da_max, l_.da_max);
    attuatore(dr_, dr_cmd, -l_.dr_max, l_.dr_max);
}

void Aereo::aggiorna_motore(const ComandiVolo& c, double h) {
    // due motori con lo stesso comando, ognuno col suo stato: da spento va in autorotazione (dossier 09 §4.2), e la spinta diversa
    // dà imbardata (§8.6). Da sani i due sono identici, e il volo è quello di un motore solo moltiplicato per due
    constexpr double Y_MOTORE = 1.1;                                  // m, STIMA del dossier
    constexpr double AREA_AUTOROTAZIONE = 0.4, AREA_GRIPPATO = 0.8;   // m², per motore
    const Aria aria = isa(s_.z);
    const double hk = s_.z / 1000.0;
    const double secco = d_.spinta_secco * d_.lapse_secco(hk, mach_);   // kgf per motore al massimale
    const double pieno = d_.spinta_pb * d_.lapse_pb(hk, mach_);
    const double theta = aria.t / 288.15 * (1.0 + 0.2 * mach_ * mach_);
    const double v2 = s_.u * s_.u + s_.v * s_.v + s_.w * s_.w, qbar = 0.5 * aria.rho * v2;
    double kg_h = 0.0;
    spinta_ = 0.0;
    imbardata_motori_ = 0.0;
    for (int i = 0; i < 2; ++i) {
        Motore& mo = motori_[i];
        double voluto = carburante_ <= 0.0 ? 0.0 : (c.postbruciatore ? 1.0 : std::clamp(c.manetta, 0.0, 1.0));
        if (mo.n2_max < voluto) voluto = mo.n2_max;
        double tau = d_.tempo_minimo_massimale / 3.0 * (1.0 + std::max(s_.z, 0.0) / 11000.0);
        if (!mo.acceso) {
            // i giri cadono verso l'autorotazione, 15–25% secondo la pressione dinamica; grippato, a zero
            voluto = mo.grippato ? 0.0 : 0.15 + 0.10 * std::min(qbar / 40000.0, 1.0);
            tau = 3.0;
        } else if (voluto < mo.n2) {
            tau /= 1.5;
        }
        mo.n2 += (voluto - mo.n2) * (1.0 - std::exp(-h / tau));
        if (mo.acceso && c.postbruciatore && mo.n2 > 0.97 && carburante_ > 0.0) {
            mo.pb_attesa += h;
            if (mo.pb_attesa >= d_.pb_ritardo) mo.pb = std::min(1.0, mo.pb + h / d_.pb_salita);
        } else {
            mo.pb_attesa = 0.0;
            mo.pb = std::max(0.0, mo.pb - h / 0.5);
        }
        if (!mo.acceso) {
            mo.spinta = -qbar * (mo.grippato ? AREA_GRIPPATO : AREA_AUTOROTAZIONE);
        } else {
            const double rel = d_.minimo + (1.0 - d_.minimo) * mo.n2;   // spinta relativa a secco
            const double kgf = carburante_ > 0.0 ? secco * rel + (pieno - secco * rel) * mo.pb : 0.0;
            mo.spinta = kgf * G0 * fattore_spinta_ * regola_spinta_;
            // il pompaggio: per un attimo il flusso si rovescia, e la spinta crolla
            if (mo.pompaggio_s > 0.0) {
                mo.spinta *= 0.2;
                mo.pompaggio_s -= h;
            }
            // consumo (forma di Mattingly, dossier 09 §4.2)
            const double fx = rel > 0.7 ? 0.893 + 1.19 * (rel - 0.7) * (rel - 0.7) : 0.893 + 0.8 * (0.7 - rel) * (0.7 - rel);
            const double tsfc_s = d_.consumo_secco * (0.9 + 0.3 * mach_) / 0.9 * std::sqrt(theta) * fx;
            const double tsfc_pb = d_.consumo_pb * (1.6 + 0.27 * mach_) / 1.6 * std::sqrt(theta);
            kg_h += secco * rel * tsfc_s * (1.0 - mo.pb) + kgf * tsfc_pb * mo.pb;
        }
        spinta_ += mo.spinta;
        imbardata_motori_ += (i == 0 ? Y_MOTORE : -Y_MOTORE) * mo.spinta;   // il sinistro spinge il muso a destra
    }
    carburante_ = std::max(0.0, carburante_ - kg_h * regola_consumo_ / 3600.0 * h);
}

void Aereo::calcola_uscite() {
    const Forze f = forze_aereo(d_, in_aria(s_), de_, da_, dr_, spinta_, contributo_, imbardata_motori_, cd_extra_ + cd_regola_);
    alfa_ = f.alfa / GRADI;
    beta_ = f.beta / GRADI;
    mach_ = f.mach;
    double fz = f.fz;
    if (contatto_.attivo) {   // quel che si sente sul sedile, anche sulle ruote
        double a = 0.0, b = 0.0, e = 0.0, g = 0.0, h = 0.0;
        ruote(s_, a, b, fz, e, g, h);
    }
    nz_ = -fz / (massa_ * G0);
}

void Aereo::scia(double u, double v, double w, double differenza_ali) {
    scia_u_ = u, scia_v_ = v, scia_w_ = w;
    // Le due semiali in aria diversa: ½ρV·(S/2)·CLα·Δw·(b/4)/Ixx. STIMA a strisce, CLα 3,5 per radiante; l'ala più in su ha più portanza e si alza
    constexpr double CL_ALFA = 3.5;
    const double vel = std::sqrt(s_.u * s_.u + s_.v * s_.v + s_.w * s_.w);
    scia_dp_ = differenza_ali == 0.0 || ixx_ <= 0.0 ? 0.0 : -0.5 * isa(s_.z).rho * vel * (d_.superficie / 2.0) * CL_ALFA * differenza_ali * (d_.apertura / 4.0) / ixx_;
}

void Aereo::passo(const ComandiVolo& c, double dt) {
    const int n = std::max(1, static_cast<int>(std::lround(dt / SOTTOPASSO)));
    const double h = dt / n;
    for (int k = 0; k < n; ++k) {
        if (turb_.attiva()) turb_.avanza(h_suolo_, std::sqrt(s_.u * s_.u + s_.v * s_.v + s_.w * s_.w), h);
        leggi_di_controllo(c, h);
        aggiorna_motore(c, h);
        // RK4 sul corpo rigido, superfici e spinta costanti nel sotto-passo
        auto somma = [](const StatoVolo& s, const Derivate& d, double a) {
            StatoVolo o = s;
            o.x += d.dx * a; o.y += d.dy * a; o.z += d.dz * a;
            o.u += d.du * a; o.v += d.dv * a; o.w += d.dw * a;
            o.q[0] += d.dq0 * a; o.q[1] += d.dq1 * a; o.q[2] += d.dq2 * a; o.q[3] += d.dq3 * a;
            o.p += d.dp * a; o.qr += d.dqr * a; o.r += d.dr * a;
            return o;
        };
        const Derivate k1 = derivate(s_);
        const Derivate k2 = derivate(somma(s_, k1, h / 2));
        const Derivate k3 = derivate(somma(s_, k2, h / 2));
        const Derivate k4 = derivate(somma(s_, k3, h));
        auto media = [&](double Derivate::*m) { return (k1.*m + 2 * k2.*m + 2 * k3.*m + k4.*m) / 6.0; };
        const Derivate dm{media(&Derivate::dx), media(&Derivate::dy), media(&Derivate::dz), media(&Derivate::du),
                          media(&Derivate::dv), media(&Derivate::dw), media(&Derivate::dq0), media(&Derivate::dq1),
                          media(&Derivate::dq2), media(&Derivate::dq3), media(&Derivate::dp), media(&Derivate::dqr),
                          media(&Derivate::dr)};
        s_ = somma(s_, dm, h);
        if (contatto_.attivo) {
            a_terra_ = false;
            const Dcm cq(s_.q);
            for (std::size_t g = 0; g < contatto_.gambe.size(); ++g) {
                const GambaSuolo& q = contatto_.gambe[g];
                carico_[g] = 0.0;
                if (!q.fuori) continue;
                const double rd = cq.m[0][2] * q.x + cq.m[1][2] * q.y + cq.m[2][2] * q.z;
                const double p = contatto_.suolo_z - (s_.z - rd);
                if (p > 0.0) a_terra_ = true, carico_[g] = q.k * p;
            }
            scafo_terra_ = false;
            if (contatto_.scafo_attivo)
            for (const GambaSuolo& q : contatto_.scafo) {
                const double rd = cq.m[0][2] * q.x + cq.m[1][2] * q.y + cq.m[2][2] * q.z;
                if (contatto_.suolo_z - (s_.z - rd) > 0.0) scafo_terra_ = true;
            }
        } else {
            a_terra_ = scafo_terra_ = false;
        }
        const double nq = std::sqrt(s_.q[0] * s_.q[0] + s_.q[1] * s_.q[1] + s_.q[2] * s_.q[2] + s_.q[3] * s_.q[3]);
        for (auto& e : s_.q) e /= nq;
        aggiorna_masse();
        calcola_uscite();
    }
}

double Aereo::prua() const {
    const auto& q = s_.q;
    const double psi = std::atan2(2 * (q[0] * q[3] + q[1] * q[2]), 1 - 2 * (q[2] * q[2] + q[3] * q[3])) / GRADI;
    return psi < 0 ? psi + 360.0 : psi;
}

double Aereo::beccheggio() const {
    const auto& q = s_.q;
    return std::asin(std::clamp(2 * (q[0] * q[2] - q[3] * q[1]), -1.0, 1.0)) / GRADI;
}

double Aereo::rollio() const {
    const auto& q = s_.q;
    return std::atan2(2 * (q[0] * q[1] + q[2] * q[3]), 1 - 2 * (q[1] * q[1] + q[2] * q[2])) / GRADI;
}

double Aereo::velocita() const { return std::sqrt(s_.u * s_.u + s_.v * s_.v + s_.w * s_.w); }

double Aereo::velocita_indicata() const { return velocita() * std::sqrt(isa(s_.z).rho / 1.225); }

double Aereo::velocita_verticale() const {
    const Dcm c(s_.q);
    return -(c.m[0][2] * s_.u + c.m[1][2] * s_.v + c.m[2][2] * s_.w);
}

std::array<double, 3> Aereo::verso_mondo(const std::array<double, 3>& b) const {
    const Dcm c(s_.q);
    const double n = c.m[0][0] * b[0] + c.m[1][0] * b[1] + c.m[2][0] * b[2];
    const double e = c.m[0][1] * b[0] + c.m[1][1] * b[1] + c.m[2][1] * b[2];
    const double d = c.m[0][2] * b[0] + c.m[1][2] * b[1] + c.m[2][2] * b[2];
    return {e, n, -d};
}

std::array<double, 3> Aereo::verso_corpo(const std::array<double, 3>& w) const {
    const Dcm c(s_.q);
    const double n = w[1], e = w[0], d = -w[2];
    return {c.m[0][0] * n + c.m[0][1] * e + c.m[0][2] * d, c.m[1][0] * n + c.m[1][1] * e + c.m[1][2] * d,
            c.m[2][0] * n + c.m[2][1] * e + c.m[2][2] * d};
}

void Aereo::aggiorna_masse() {
    if (!missione_.attivo) {
        massa_ = d_.vuoto + d_.pilota + d_.carico + carburante_ + zavorra_ + contributo_.dm;
        ixx_ = d_.ixx(massa_); iyy_ = d_.iyy(massa_); izz_ = d_.izz(massa_); ixz_ = d_.ixz(massa_);
        return;
    }
    massa_ = d_.vuoto + d_.pilota + missione_.massa + carburante_ + zavorra_ + contributo_.dm;
    const double m = massa_ - missione_.massa + missione_.riferimento;
    ixx_ = d_.ixx(m) + missione_.dixx; iyy_ = d_.iyy(m) + missione_.diyy; izz_ = d_.izz(m) + missione_.dizz; ixz_ = d_.ixz(m) + missione_.dixz;
}

std::uint64_t Aereo::impronta() const {
    std::uint64_t h = 1469598103934665603ull;
    for (const double v : {s_.x, s_.y, s_.z, s_.u, s_.v, s_.w, s_.q[0], s_.q[1], s_.q[2], s_.q[3], s_.p, s_.qr, s_.r,
                           carburante_, giri(), de_}) {
        h ^= std::bit_cast<std::uint64_t>(v);
        h *= 1099511628211ull;
    }
    if (turb_.attiva()) h ^= std::bit_cast<std::uint64_t>(turb_.w);
    return h;
}

void Turbolenza::azzera() {
    g_ = Casuale(seme_);
    u = v = w = 0.0;
    xv_[0] = xv_[1] = xw_[0] = xw_[1] = 0.0;
}

double Turbolenza::gauss() {
    const double a = std::max(g_.uniforme(), 1e-300), b = g_.uniforme();
    return std::sqrt(-2.0 * std::log(a)) * std::cos(2.0 * std::numbers::pi * b);
}

Turbolenza::Scale Turbolenza::scale(double h_suolo) const {
    constexpr double PIEDE = 0.3048, BASSO = 1000.0, ALTO = 2000.0, L_ALTO = 1750.0;
    const double hf = std::max(h_suolo / PIEDE, 30.0), sw = 0.1 * w20_;
    const auto basso = [&](double x) {
        const double f = 0.177 + 0.000823 * x;
        return Scale{sw / std::pow(f, 0.4), sw, x / std::pow(f, 1.2), x};
    };
    Scale k{};
    if (hf <= BASSO) k = basso(hf);
    else {
        const double m = std::min((hf - BASSO) / (ALTO - BASSO), 1.0);
        const Scale b = basso(BASSO);
        k = {b.sigma_u, b.sigma_w, b.l_u + (L_ALTO - b.l_u) * m, b.l_w + (L_ALTO - b.l_w) * m};
    }
    k.l_u *= PIEDE, k.l_w *= PIEDE;
    return k;
}

void Turbolenza::avanza(double h_suolo, double velocita, double dt) {
    const Scale k = scale(h_suolo);
    const double vv = std::max(velocita, 50.0);
    // u, primo ordine: varianza esatta. v e w, la forma del dossier 07 §3.5, con guadagno σ·√τ: dà σ² di varianza con rumore di varianza 1/dt
    const double a = std::exp(-dt * vv / k.l_u);
    u = a * u + k.sigma_u * std::sqrt(1.0 - a * a) * gauss();
    const auto secondo = [&](double* x, double sigma, double l) {
        const double tau = std::max(l / vv, 8.0 * dt), e = gauss() / std::sqrt(dt);
        x[1] += dt * (e - 2.0 * tau * x[1] - x[0]) / (tau * tau);
        x[0] += dt * x[1];
        return sigma * std::sqrt(tau) * (x[0] + std::sqrt(3.0) * tau * x[1]);
    };
    v = secondo(xv_, k.sigma_u, k.l_u);
    w = secondo(xw_, k.sigma_w, k.l_w);
}

}  // namespace prizrak
