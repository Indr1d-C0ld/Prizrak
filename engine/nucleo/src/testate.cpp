#include "nucleo/testate.hpp"

#include <algorithm>
#include <cmath>

#include "nucleo/armi.hpp"

namespace prizrak {

TipoTestata tipo_testata(const std::string& n) {
    if (n == "scoppio") return TipoTestata::scoppio;
    if (n == "frammentazione") return TipoTestata::frammentazione;
    if (n == "penetrante") return TipoTestata::penetrante;
    if (n == "perforante") return TipoTestata::perforante;
    if (n == "barre") return TipoTestata::barre;
    if (n == "incendiaria") return TipoTestata::incendiaria;
    if (n == "combustibile_aria") return TipoTestata::combustibile_aria;
    return TipoTestata::nessuna;
}

double fattore_fisher(double c, double m) {
    if (c <= 0.0) return 0.0;
    return 0.6 + 0.4 / (1.0 + 2.0 * std::max(m, 0.0) / c);
}

double gurney_cilindro(double radice_2e_km_s, double m_su_c) { return 1000.0 * radice_2e_km_s / std::sqrt(std::max(m_su_c, 0.0) + 0.5); }

double mott_ma(double b, double t, double d) {
    if (t <= 0.0 || d <= 0.0) return 0.0;
    return b * std::pow(t, 5.0 / 6.0) * std::cbrt(d) * (1.0 + t / d);
}

std::vector<ClasseSchegge> quantili_mott(double n0, double ma, int k) {
    std::vector<ClasseSchegge> v;
    if (n0 < 1.0 || ma <= 0.0 || k < 1) return v;
    for (int j = 0; j < k; ++j) {
        const double a = std::pow(n0, static_cast<double>(j) / k), b = std::pow(n0, static_cast<double>(j + 1) / k);
        const double posto = std::sqrt(a * b), radice = ma * std::log(n0 / posto);
        v.push_back({radice * radice, b - a + (j == 0 ? 1.0 : 0.0)});
    }
    return v;
}

double velocita_scheggia(double v0, double m, double x, double rho) {
    if (m <= 0.0) return 0.0;
    const double l = 2.0 * std::cbrt(m) / (std::max(rho, 1e-6) * K_FORMA_SCHEGGE);
    return v0 * std::exp(-std::max(x, 0.0) / l);
}

namespace {
// Tabelle V e VII di [THOR47], come nel dossier 31 §2.2: c₁, α₁, β₁, γ₁ del limite; c, α, β, γ, λ della velocità residua.
// Unità della fonte: pollici, grani, ft/s
struct CoeffThor {
    double c1, a1, b1, g1, c, a, b, g, l;
};
constexpr CoeffThor THOR[] = {
    {4.608, 0.906, -0.359, 1.286, 4.520, 0.889, -0.352, 1.262, 0.019},    // acciaio omogeneo dolce
    {4.685, 0.906, -0.359, 1.286, 4.596, 0.889, -0.352, 1.262, 0.019},    // acciaio omogeneo duro
    {4.276, 0.903, -0.339, 1.098, 4.872, 1.029, -0.386, 1.251, -0.139},   // alluminio 2024
    {4.753, 1.325, -0.431, 1.643, 3.960, 1.103, -0.359, 1.369, 0.167},    // titanio
    {4.226, 1.004, -0.406, 0.966, 4.596, 1.092, -0.442, 1.050, -0.087},   // magnesio
    {5.178, 1.191, -0.603, 1.747, 2.931, 0.674, -0.341, 0.989, 0.434},    // acciaio cementato
};
constexpr double GRANI_G = 15.432, MM_POLLICE = 25.4, M_PIEDE = 0.3048;
double secante(double gradi) { return 1.0 / std::cos(std::clamp(gradi, 0.0, 89.0) * 3.14159265358979323846 / 180.0); }
}  // namespace

double thor_v50(Metallo m, double e_mm, double massa_g, double ob) {
    if (ob > 70.0) return 1e9;   // rimbalza (31 §2.4)
    if (e_mm <= 0.0) return 0.0;
    const CoeffThor& k = THOR[static_cast<int>(m)];
    const double e = e_mm / MM_POLLICE, gr = std::max(massa_g, 1e-6) * GRANI_G;
    return std::pow(10.0, k.c1) * std::pow(e, k.a1) * std::pow(gr, k.b1) * std::pow(secante(ob), k.g1) * M_PIEDE;
}

double thor_residua(Metallo m, double e_mm, double massa_g, double v, double ob) {
    if (v <= thor_v50(m, e_mm, massa_g, ob)) return 0.0;
    if (e_mm <= 0.0) return v;
    const CoeffThor& k = THOR[static_cast<int>(m)];
    const double e = e_mm / MM_POLLICE, gr = std::max(massa_g, 1e-6) * GRANI_G, vs = v / M_PIEDE;
    const double perdita = std::pow(10.0, k.c) * std::pow(e, k.a) * std::pow(gr, k.b) * std::pow(secante(ob), k.g) * std::pow(vs, k.l);
    return std::max(vs - perdita, 0.0) * M_PIEDE;
}

double thor_spessore_mm(Metallo m, double massa_g, double v, double ob) {
    if (ob > 70.0 || v <= 0.0) return 0.0;
    const CoeffThor& k = THOR[static_cast<int>(m)];
    const double gr = std::max(massa_g, 1e-6) * GRANI_G;
    const double base = std::pow(10.0, k.c1) * std::pow(gr, k.b1) * std::pow(secante(ob), k.g1) * M_PIEDE;
    return std::pow(v / base, 1.0 / k.a1) * MM_POLLICE;
}

double fattore_acciaio(const std::string& m) {
    // dossier 31 §2.3: [A] per i metalli (THOR), [M] per calcestruzzo e mattoni (FM 5-103), [B] per il resto
    if (m == "acciaio_duro") return 0.95;
    if (m == "alluminio") return 2.1;
    if (m == "calcestruzzo_armato") return 4.5;
    if (m == "calcestruzzo" || m == "mattoni" || m == "pietra") return 6.0;
    if (m == "legno") return 11.0;
    if (m == "terra") return 13.0;
    if (m == "terra_satura") return 26.0;
    if (m == "neve") return 60.0;
    if (m == "vetro") return 3.0;
    return 1.0;
}

double sovrappressione_sachs_kpa(double W, double R, double p0) {
    const double s = std::max(p0, 1.0) / 101.325;
    return s * sovrappressione_kpa(W, R * std::cbrt(s));
}

Nube nube_combustibile(double kg) {
    const double f = std::cbrt(std::max(kg, 0.0) / 34.0);
    return {18.0 * f, 2.4 * f};
}

double pressione_combustibile_kpa(double W, const Nube& n, double R) {
    const double r = 0.5 * n.diametro_m;
    if (R <= r) return PRESSIONE_NUBE_KPA;
    // dove lo scoppio di W kg darebbe la pressione della nube: da lì in fuori la curva è quella (bisezione, la curva è monotona)
    double a = 0.01, b = 500.0;
    for (int i = 0; i < 50; ++i) {
        const double m = std::sqrt(a * b);
        (sovrappressione_kpa(W, m) > PRESSIONE_NUBE_KPA ? a : b) = m;
    }
    return std::min(sovrappressione_kpa(W, R - r + a), PRESSIONE_NUBE_KPA);
}

double rothermel_eta_m(double r) {
    if (r >= 1.0) return 0.0;
    r = std::max(r, 0.0);
    return std::max(0.0, 1.0 - 2.59 * r + 5.11 * r * r - 3.52 * r * r * r);
}

double rothermel_beta_ottimo(double sigma) { return 3.348 * std::pow(sigma, -0.8189); }

double rothermel_phi_w(double sigma, double beta_rapporto, double u) {
    if (u <= 0.0) return 0.0;
    const double c = 7.47 * std::exp(-0.133 * std::pow(sigma, 0.55)), b = 0.02526 * std::pow(sigma, 0.54), e = 0.715 * std::exp(-3.59e-4 * sigma);
    return c * std::pow(u * 196.85, b) * std::pow(std::max(beta_rapporto, 1e-6), -e);
}

double rothermel_phi_s(double beta, double t) { return t <= 0.0 ? 0.0 : 5.275 * std::pow(std::max(beta, 1e-6), -0.3) * t * t; }

double velocita_fuoco_m_min(const ModelloFuoco& m, double umidita, double vento, double pendio) {
    const double eta = rothermel_eta_m(umidita / m.estinzione), eta_rif = rothermel_eta_m(0.08 / m.estinzione);
    if (eta <= 0.0 || eta_rif <= 0.0) return 0.0;
    const double br = m.beta() / rothermel_beta_ottimo(m.sigma_ft);
    const double phi = rothermel_phi_w(m.sigma_ft, br, vento) + rothermel_phi_s(m.beta(), pendio);
    const double phi_rif = rothermel_phi_w(m.sigma_ft, br, 8.0 / 3.6);
    return m.velocita_m_min * (eta / eta_rif) * (1.0 + phi) / (1.0 + phi_rif);
}

double normale_inversa(double p) {
    // Acklam (2003): errore relativo sotto 1,2·10⁻⁹, più che abbastanza per un tempo di gioco
    static constexpr double a[] = {-3.969683028665376e+01, 2.209460984245205e+02, -2.759285104469687e+02, 1.383577518672690e+02, -3.066479806614716e+01, 2.506628277459239e+00};
    static constexpr double b[] = {-5.447609879822406e+01, 1.615858368580409e+02, -1.556989798598866e+02, 6.680131188771972e+01, -1.328068155288572e+01};
    static constexpr double c[] = {-7.784894002430293e-03, -3.223964580411365e-01, -2.400758277161838e+00, -2.549732539343734e+00, 4.374664141464968e+00, 2.938163982698783e+00};
    static constexpr double d[] = {7.784695709041462e-03, 3.224671290700398e-01, 2.445134137142996e+00, 3.754408661907416e+00};
    p = std::clamp(p, 1e-12, 1.0 - 1e-12);
    const auto coda = [&](double q) { return (((((c[0] * q + c[1]) * q + c[2]) * q + c[3]) * q + c[4]) * q + c[5]) / ((((d[0] * q + d[1]) * q + d[2]) * q + d[3]) * q + 1.0); };
    if (p < 0.02425) return coda(std::sqrt(-2.0 * std::log(p)));
    if (p > 1.0 - 0.02425) return -coda(std::sqrt(-2.0 * std::log(1.0 - p)));
    const double q = p - 0.5, r = q * q;
    return (((((a[0] * r + a[1]) * r + a[2]) * r + a[3]) * r + a[4]) * r + a[5]) * q / (((((b[0] * r + b[1]) * r + b[2]) * r + b[3]) * r + b[4]) * r + 1.0);
}

double tempo_lognormale(double mediana, double decimo, double u) {
    const double sigma = std::log(mediana / std::max(decimo, 1e-6)) / 1.2815515655446004;
    return mediana * std::exp(sigma * normale_inversa(u));
}

int poisson_da(double lambda, double u) {
    if (lambda <= 0.0) return 0;
    if (lambda > 40.0) return std::max(0, static_cast<int>(std::lround(lambda + std::sqrt(lambda) * normale_inversa(u))));
    int k = 0;
    double p = std::exp(-lambda), somma = p;
    while (u > somma && k < 200) {
        ++k;
        p *= lambda / k;
        somma += p;
    }
    return k;
}

Testata Testata::di(const DatiArma& d) {
    Testata t;
    t.tipo = tipo_testata(d.testata);
    t.diametro_m = d.diametro;
    t.esplosivo_kg = d.esplosivo_vero;
    t.involucro_kg = d.involucro > 0.0 ? d.involucro : std::max(d.massa_testata - d.esplosivo_vero, 0.0);
    const double c = t.esplosivo_kg, m = t.involucro_kg, f = fattore_fisher(c, m);
    // RE: detta dal file, oppure quella che dà il TNT della 0.73, così che il soffio non cambi (16 §2.2: 1,0 le FAB, 1,1 missili e KAB,
    // 1,25 le penetranti alluminizzate, STIMA)
    if (d.re > 0.0 && c > 0.0) {
        t.re = d.re;
        t.w_aria = c * d.re * f;
    } else {
        t.re = c > 0.0 && d.esplosivo > 0.0 ? d.esplosivo / (c * f) : 1.0;
        t.w_aria = d.esplosivo;
    }
    t.w_cratere = c > 0.0 ? c * t.re : d.esplosivo / 0.72;   // senza correzione d'involucro; senza esplosivo vero, Fisher di una bomba d'uso generale
    if (t.tipo == TipoTestata::combustibile_aria) t.w_cratere = 0.1 * d.esplosivo;   // «cratere piccolo» (16 §2.2): STIMA [B]
    if (t.tipo == TipoTestata::incendiaria) {
        t.incendiario_kg = d.massa_testata > 0.0 ? d.massa_testata : 0.5 * d.massa;
        t.w_cratere = 0.0;
    }
    if (t.tipo == TipoTestata::barre) {
        // l'anello di barre dell'R-73 taglia la struttura entro circa 3,5 m [A] (16 §2.12); le altre in proporzione al raggio cubico (STIMA)
        t.raggio_barre_m = 3.5 * std::cbrt(std::max(c, 0.1) / 2.45);
        return t;
    }
    const bool frammenti = t.tipo == TipoTestata::scoppio || t.tipo == TipoTestata::frammentazione || t.tipo == TipoTestata::penetrante;
    if (frammenti && c > 0.0 && m > 0.0) {
        // Gurney col TNT se il file non dice altro (16 §2.2: riempimenti sovietici TNT, TGA, A-IX-2, [B]); Mott col B del TNT (3,8) o della
        // Composizione B (2,70) secondo l'esplosivo. Parete: dal file, o il 4% del diametro (FAB-500 12–18 mm su 400), l'8% per le penetranti,
        // il 15% per i proietti: STIMA [B]
        const double g = d.gurney_km_s > 0.0 ? d.gurney_km_s : 2.44;
        t.v0 = gurney_cilindro(g, m / c);
        const double parete = d.parete_mm > 0.0 ? d.parete_mm / 1000.0 : d.diametro * (d.diametro < 0.1 ? 0.15 : t.tipo == TipoTestata::penetrante ? 0.08 : 0.04);
        t.ma = mott_ma(g >= 2.6 ? 2.70 : 3.8, parete, std::max(d.diametro - 2.0 * parete, 0.2 * d.diametro));
        if (t.ma > 0.0) t.n0 = m / (2.0 * t.ma * t.ma);
    }
    return t;
}

}  // namespace prizrak
