#include "traffico_aereo.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "conflitto.hpp"
#include "nucleo/terreno.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double ATTESA_MAX_S = 1200.0;   // quanto un volo aspetta un aereo in arrivo, prima di prenderne un altro: STIMA
constexpr double KT = 0.51444, FT = 0.3048, FTMIN = FT / 60.0, G_RAD = std::numbers::pi / 180.0;

double uniforme(std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

double ora_in_secondi(const std::string& s) {
    if (s.size() != 5 || s[2] != ':') throw std::runtime_error("traffico aereo: ora sbagliata «" + s + "»");
    return (std::stoi(s.substr(0, 2)) * 60 + std::stoi(s.substr(3, 2))) * 60.0;
}

GenereVolo genere_da(const std::string& s) {
    if (s == "linea") return GenereVolo::linea;
    if (s == "charter") return GenereVolo::charter;
    if (s == "cargo") return GenereVolo::cargo;
    if (s == "posta") return GenereVolo::posta;
    if (s == "trasferimento") return GenereVolo::trasferimento;
    if (s == "generale") return GenereVolo::generale;
    throw std::runtime_error("traffico aereo: genere sconosciuto «" + s + "»");
}

constexpr double RACCORDO_M = 560.0, PIAZZOLE_M = 700.0;   // quanto di lato alla pista stanno il raccordo e la fila delle piazzole. STIMA: dietro gli edifici del catalogo dei luoghi

}  // namespace

PosaVolo VoloCalendario::posa(double t) const {
    PosaVolo p;
    if (punti.size() < 2) return p;
    const auto dopo = std::upper_bound(punti.begin(), punti.end(), t, [](double q, const Punto& k) { return q < k.t; });
    const std::size_t i = dopo == punti.begin() ? 0 : std::min(static_cast<std::size_t>(dopo - punti.begin()) - 1, punti.size() - 2);
    const Punto& a = punti[i];
    const Punto& b = punti[i + 1];
    const double dt = std::max(b.t - a.t, 1e-6), f = std::clamp((t - a.t) / dt, 0.0, 1.0);
    p.x = a.x + (b.x - a.x) * f, p.y = a.y + (b.y - a.y) * f, p.z = a.z + (b.z - a.z) * f;
    const double dx = b.x - a.x, dy = b.y - a.y, ds = std::hypot(dx, dy), dz = b.z - a.z;
    p.prua = std::fmod(std::atan2(dx, dy) / G_RAD + 360.0, 360.0);
    // fermo al punto d'attesa: guarda dove andava, o dove andrà
    if (ds < 1.0) {
        bool trovata = false;
        for (std::size_t j = i; j > 0 && !trovata; --j)
            if (const double qx = punti[j].x - punti[j - 1].x, qy = punti[j].y - punti[j - 1].y; std::hypot(qx, qy) >= 1.0) {
                p.prua = std::fmod(std::atan2(qx, qy) / G_RAD + 360.0, 360.0);
                trovata = true;
            }
    }
    p.velocita = std::hypot(ds, dz) / dt;
    p.vz = dz / dt;
    p.a_terra = (decolla && static_cast<int>(i) < terra_testa) || (atterra && static_cast<int>(i) + 1 + terra_coda >= static_cast<int>(punti.size()));
    // l'assetto: la traiettoria e un po' di incidenza
    p.beccheggio = p.a_terra ? 0.0 : std::atan2(dz, std::max(ds, 1.0)) / G_RAD + 2.0;
    p.faro = p.z < 10000.0 * FT;
    return p;
}

int VoloCalendario::codice_a(double t) const {
    if (transponder_guasto || (colpito && t >= t_colpito)) return -1;
    if (t >= t_imprevisto && (imprevisto == Imprevisto::rientro || imprevisto == Imprevisto::motore || imprevisto == Imprevisto::medico)) return 7700;
    return codice_ssr;
}

const char* nome_imprevisto(Imprevisto i) {
    switch (i) {
        case Imprevisto::niente: return "niente";
        case Imprevisto::guasto_a_terra: return "guasto a terra";
        case Imprevisto::riattaccata: return "riattaccata";
        case Imprevisto::rientro: return "rientro dopo il decollo";
        case Imprevisto::motore: return "motore spento";
        case Imprevisto::medico: return "emergenza medica";
        case Imprevisto::uccello: return "uccello";
        case Imprevisto::radio_persa: return "radio persa";
        case Imprevisto::nebbia: return "nebbia a destinazione";
    }
    return "?";
}

double VoloCalendario::livello() const {
    double m = 0.0;
    for (const Punto& k : punti) m = std::max(m, k.z);
    return m;
}

bool VoloCalendario::cambia_livello(double da_z, double a_z) {
    constexpr double PENDENZA_MAX = 0.14;   // 8°: oltre non è una linea. STIMA
    for (std::size_t i = 0; i + 1 < punti.size(); ++i) {
        const bool a0 = std::abs(punti[i].z - da_z) < 1.0, a1 = std::abs(punti[i + 1].z - da_z) < 1.0;
        if (a0 == a1) continue;
        const double z0 = a0 ? a_z : punti[i].z, z1 = a1 ? a_z : punti[i + 1].z;
        if (std::abs(z1 - z0) > PENDENZA_MAX * std::hypot(punti[i + 1].x - punti[i].x, punti[i + 1].y - punti[i].y)) return false;
    }
    for (Punto& k : punti)
        if (std::abs(k.z - da_z) < 1.0) k.z = a_z;
    return true;
}

double VoloCalendario::attendi(double z_pila, double durata_s, double velocita) {
    // Sulla discesa, dove passa per la quota della sua pila: un circuito da 4 minuti, a destra, fino a far passare il tempo. Dossier 23 §1.2
    for (std::size_t i = punti.size() - 1; i > 0; --i) {
        const Punto a = punti[i - 1], b = punti[i];
        if (!(a.z >= z_pila && b.z < z_pila)) continue;
        const double f = (a.z - z_pila) / std::max(a.z - b.z, 1.0), t0 = a.t + (b.t - a.t) * f, x0 = a.x + (b.x - a.x) * f, y0 = a.y + (b.y - a.y) * f;
        const double l = std::max(std::hypot(b.x - a.x, b.y - a.y), 1.0), ax = (b.x - a.x) / l, ay = (b.y - a.y) / l, dx = ay, dy = -ax;
        const double tratto = velocita * 60.0, largo = velocita * 60.0 * 2.0 / std::numbers::pi;
        const double giro_s = 2.0 * (tratto + largo) / velocita;
        const int giri = std::max(static_cast<int>(std::lround(durata_s / giro_s)), 1);
        std::vector<Punto> dentro;
        double t = t0;
        for (int g = 0; g < giri; ++g) {
            dentro.push_back({t += tratto / velocita, x0 + ax * tratto, y0 + ay * tratto, z_pila});
            dentro.push_back({t += largo / velocita, x0 + ax * tratto + dx * largo, y0 + ay * tratto + dy * largo, z_pila});
            dentro.push_back({t += tratto / velocita, x0 + dx * largo, y0 + dy * largo, z_pila});
            dentro.push_back({t += largo / velocita, x0, y0, z_pila});
        }
        const double piu = t - t0;
        for (std::size_t k = i; k < punti.size(); ++k) punti[k].t += piu;
        dentro.insert(dentro.begin(), Punto{t0, x0, y0, z_pila});
        punti.insert(punti.begin() + static_cast<std::ptrdiff_t>(i), dentro.begin(), dentro.end());
        t_arrivo += piu, t_contatto += piu, attesa_s += piu;
        return piu;
    }
    return 0.0;
}

bool VoloCalendario::riattacca(double t_g, double vf) {
    // Sul finale, ai minimi: motori, salita a 3000–5000 ft, nuovo vettoramento: +10–15 minuti. Dossier 23 §4.1. Si rifà lo stesso finale
    if (!atterra || t_g <= t_stacco || t_g >= t_contatto) return false;
    const PosaVolo p = posa(t_g);
    std::size_t i = 0;
    while (i + 1 < punti.size() && punti[i + 1].t <= t_g) ++i;
    if (i < 1) return false;
    const Punto inizio_finale = punti[i];
    const double pr = p.prua * G_RAD, ax = std::sin(pr), ay = std::cos(pr), dx = std::cos(pr), dy = -std::sin(pr);
    const double v = vf * 1.5, su = 1000.0;
    std::vector<Punto> giro;
    double t = t_g;
    const double fuori = 12000.0, lato = 8000.0, indietro = 12000.0 + std::hypot(inizio_finale.x - p.x, inizio_finale.y - p.y);
    giro.push_back({t, p.x, p.y, p.z});
    giro.push_back({t += fuori / v, p.x + ax * fuori, p.y + ay * fuori, p.z + su});
    giro.push_back({t += lato / v, p.x + ax * fuori + dx * lato, p.y + ay * fuori + dy * lato, p.z + su});
    giro.push_back({t += indietro / v, p.x + ax * fuori + dx * lato - ax * indietro, p.y + ay * fuori + dy * lato - ay * indietro, p.z + su});
    giro.push_back({t += (lato + 3000.0) / v, inizio_finale.x, inizio_finale.y, inizio_finale.z});
    const double piu = t - inizio_finale.t;
    for (std::size_t k = i + 1; k < punti.size(); ++k) punti[k].t += piu;
    punti.insert(punti.begin() + static_cast<std::ptrdiff_t>(i) + 1, giro.begin(), giro.end());
    t_arrivo += piu, t_contatto += piu;
    t_riattacca = t_g;
    return true;
}

PosaVolo VoloCalendario::posa_liscia(double t) const {
    PosaVolo p = posa(t);
    const double tau = std::min({10.0, t - t_partenza, t_arrivo - t});
    if (p.a_terra || tau < 1.0) return p;
    const PosaVolo a = posa(t - tau), b = posa(t + tau);
    const double x0 = p.x, y0 = p.y;
    p.x = 0.25 * a.x + 0.5 * p.x + 0.25 * b.x, p.y = 0.25 * a.y + 0.5 * p.y + 0.25 * b.y, p.z = 0.25 * a.z + 0.5 * p.z + 0.25 * b.z;
    p.prua = std::fmod(std::atan2(b.x - a.x, b.y - a.y) / G_RAD + 360.0, 360.0);
    // la virata: dalla velocità angolare, senza esagerare come non esagera una linea
    const double giro = std::remainder(std::atan2(b.x - x0, b.y - y0) - std::atan2(x0 - a.x, y0 - a.y), 2.0 * std::numbers::pi) / tau;
    p.rollio = std::clamp(std::atan(p.velocita * giro / 9.80665) / G_RAD, -25.0, 25.0);
    if (colpito && t >= t_colpito) {
        // il relitto: si avvita, col muso che cade
        p.rollio = std::fmod((t - t_colpito) * 45.0, 360.0);
        p.beccheggio = -std::min((t - t_colpito) * 4.0, 60.0);
        p.prua = std::fmod(p.prua + (t - t_colpito) * 20.0, 360.0);
        p.faro = false;
    }
    return p;
}

bool VoloCalendario::devia(double t, double gradi, double durata_s) {
    const double ritorno = t + 2.0 * durata_s;   // il punto del piano dove torna
    constexpr double MARGINE_S = 300.0;
    if (!attivo(t) || ritorno > t_arrivo - MARGINE_S) return false;
    const PosaVolo p = posa(t), q = posa(ritorno);
    if (p.a_terra) return false;
    const double h = (p.prua + gradi) * G_RAD, v = std::hypot(p.velocita, 0.0);
    const double x1 = p.x + std::sin(h) * v * durata_s, y1 = p.y + std::cos(h) * v * durata_s;
    const double torna_s = std::hypot(q.x - x1, q.y - y1) / std::max(v, 1.0);
    const double dopo = durata_s + torna_s - (ritorno - t);   // quanto arriva più tardi
    std::vector<Punto> nuovi;
    for (const Punto& k : punti)
        if (k.t <= t) nuovi.push_back(k);
    nuovi.push_back({t, p.x, p.y, p.z});
    nuovi.push_back({t + durata_s, x1, y1, p.z});
    nuovi.push_back({t + durata_s + torna_s, q.x, q.y, q.z});
    for (const Punto& k : punti)
        if (k.t > ritorno) nuovi.push_back({k.t + dopo, k.x, k.y, k.z});
    punti = std::move(nuovi);
    t_arrivo += dopo;
    return true;
}

bool CalendarioAereo::devia(const std::string& nominativo, double t, double gradi, double durata_s) {
    for (VoloCalendario& v : voli_) {
        if (!v.attivo(t) || v.nominativo != nominativo) continue;
        const double prima = v.t_arrivo;
        if (!v.devia(t, gradi, durata_s)) return false;
        // il ritardo arriva al volo dopo della stessa coda, se lo scalo non basta ad assorbirlo: dossier 23 §8.4
        const double scalo_min = tipi_[static_cast<std::size_t>(v.tipo)].scalo_s * (1.0 - assorbe_);
        if (v.fermo_fino < v.t_arrivo) v.fermo_fino = v.t_arrivo;
        for (VoloCalendario& d : voli_)
            if (d.coda == v.coda && d.t_partenza > prima && d.t_partenza < v.t_arrivo + scalo_min) {
                const double piu = v.t_arrivo + scalo_min - d.t_partenza;
                d.t_partenza += piu, d.t_arrivo += piu, d.t_stacco += piu, d.t_contatto += piu, d.fermo_fino += piu, d.ritardo_s += piu, d.t_al_punto += piu, d.t_via += piu;
                if (d.t_riattacca > 0.0) d.t_riattacca += piu;
                d.t_imprevisto += piu;
                for (auto& q : d.punti) q.t += piu;
                v.fermo_fino = d.t_partenza;
                break;
            }
        return true;
    }
    return false;
}

void CalendarioAereo::correggi_basi(bool si) {
    basi_corrette_ = si;
    for (BaseMilitare& b : basi_) {
        if (!b.ha_corretta) continue;
        b.corretta = si;
        if (si) b.x = b.x_c, b.y = b.y_c, b.z = b.z_c, b.pista_deg = b.pista_c;
        else b.x = b.x_0, b.y = b.y_0, b.z = b.z_0, b.pista_deg = b.pista_0;
    }
}

double CalendarioAereo::dal_confine(double x, double y) const {
    double d = 1e12;
    for (std::size_t n = 0; n + 1 < confine_.size(); ++n) {
        const auto& a = confine_[n];
        const auto& b = confine_[n + 1];
        const double ux = b[0] - a[0], uy = b[1] - a[1], l2 = ux * ux + uy * uy;
        const double f = l2 > 0.0 ? std::clamp(((x - a[0]) * ux + (y - a[1]) * uy) / l2, 0.0, 1.0) : 0.0;
        d = std::min(d, std::hypot(x - a[0] - ux * f, y - a[1] - uy * f));
    }
    return d;
}

bool CalendarioAereo::a_est(double x, double y) const {
    if (poligono_est_.size() < 3) return false;
    bool dentro = false;
    for (std::size_t i = 0, j = poligono_est_.size() - 1; i < poligono_est_.size(); j = i++) {
        const auto& a = poligono_est_[i];
        const auto& b = poligono_est_[j];
        if ((a[1] > y) != (b[1] > y) && x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]) dentro = !dentro;
    }
    return dentro;
}

ConfineInterno ConfineInterno::carica(const std::string& file, const Terreno& terreno) {
    toml::table radice;
    try {
        radice = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    ConfineInterno c;
    if (const auto* l = radice["confine"]["linea"].as_array()) {
        for (const auto& n : *l) {
            const auto* q = n.as_array();
            if (!q || q->size() != 2) throw std::runtime_error(file + ": [confine] linea");
            double x = 0, y = 0;
            terreno.metri((*q)[0].value_or(0.0), (*q)[1].value_or(0.0), x, y);
            c.linea.push_back({x, y});
        }
        c.poligono_est = c.linea;
        if (!c.poligono_est.empty()) {
            constexpr double LONTANO = 2.0e6;   // come in CalendarioAereo::carica
            const auto primo = c.poligono_est.front(), ultimo = c.poligono_est.back();
            c.poligono_est.insert(c.poligono_est.begin(), {primo[0], primo[1] + LONTANO});
            c.poligono_est.insert(c.poligono_est.begin(), {primo[0] + LONTANO, primo[1] + LONTANO});
            c.poligono_est.push_back({ultimo[0], ultimo[1] - LONTANO});
            c.poligono_est.push_back({ultimo[0] + LONTANO, ultimo[1] - LONTANO});
        }
    }
    return c;
}

bool ConfineInterno::a_est(double x, double y) const {
    if (poligono_est.size() < 3) return false;
    bool dentro = false;
    for (std::size_t i = 0, j = poligono_est.size() - 1; i < poligono_est.size(); j = i++) {
        const auto& a = poligono_est[i];
        const auto& b = poligono_est[j];
        if ((a[1] > y) != (b[1] > y) && x < (b[0] - a[0]) * (y - a[1]) / (b[1] - a[1]) + a[0]) dentro = !dentro;
    }
    return dentro;
}

double ConfineInterno::distanza(double x, double y) const {
    double d = 1e18;
    for (std::size_t i = 0; i + 1 < linea.size(); ++i) {
        const double ax = linea[i][0], ay = linea[i][1], bx = linea[i + 1][0] - ax, by = linea[i + 1][1] - ay;
        const double l2 = bx * bx + by * by, s = l2 > 0.0 ? std::clamp(((x - ax) * bx + (y - ay) * by) / l2, 0.0, 1.0) : 0.0;
        d = std::min(d, std::hypot(x - ax - s * bx, y - ay - s * by));
    }
    return d;
}

void VoloCalendario::cade(double t, const Suolo& suolo) {
    const PosaVolo p = posa(t);
    std::vector<Punto> nuovi;
    for (const Punto& k : punti)
        if (k.t <= t) nuovi.push_back(k);
    nuovi.push_back({t, p.x, p.y, p.z});
    // STIME: la resistenza mangia la velocità in avanti in 20 s; il relitto scende a 90 m/s, e gira mentre cade
    constexpr double DT = 2.0, TAU_AVANTI = 20.0, TAU_GIU = 8.0, GIU_MS = -90.0, GIRO_G = 25.0;
    const double pr = p.prua * G_RAD;
    const double av = std::sqrt(std::max(p.velocita * p.velocita - p.vz * p.vz, 0.0));
    double x = p.x, y = p.y, z = p.z, vx = std::sin(pr) * av, vy = std::cos(pr) * av, vz = p.vz, q = t;
    for (int i = 0; i < 600; ++i) {
        const double giro = GIRO_G * G_RAD * DT, c = std::cos(giro), s = std::sin(giro), wx = vx * c + vy * s, wy = vy * c - vx * s;
        const double f = std::exp(-DT / TAU_AVANTI);
        vx = wx * f, vy = wy * f;
        vz += (GIU_MS - vz) * (1.0 - std::exp(-DT / TAU_GIU));
        x += vx * DT, y += vy * DT, z += vz * DT;
        q += DT;
        const double s0 = suolo ? suolo(x, y) : 0.0;
        if (z <= s0) {
            nuovi.push_back({q, x, y, s0});
            break;
        }
        nuovi.push_back({q, x, y, z});
    }
    if (nuovi.back().t <= t) nuovi.push_back({t + 1.0, p.x, p.y, p.z});
    punti = std::move(nuovi);
    colpito = true;
    t_colpito = t;
    decolla = false, atterra = false, terra_testa = 0, terra_coda = 0;
    t_arrivo = t_contatto = fermo_fino = punti.back().t;
    imprevisto = Imprevisto::niente;
}

bool VoloCalendario::passa_entro(double x, double y, double raggio, double t0, double t1) const {
    const double a = std::max(t0, t_partenza), b = std::min(t1, t_arrivo);
    for (double t = a; t < b; t += 20.0) {
        const PosaVolo q = posa(t);
        if (std::hypot(q.x - x, q.y - y) <= raggio) return true;
    }
    return false;
}

int CalendarioAereo::indice_aeroporto(const std::string& id) const {
    for (std::size_t i = 0; i < aeroporti_.size(); ++i)
        if (aeroporti_[i].id == id) return static_cast<int>(i);
    throw std::runtime_error("traffico aereo: aeroporto sconosciuto «" + id + "»");
}

CalendarioAereo CalendarioAereo::carica(const std::string& file, const Terreno& terreno) {
    toml::table radice;
    try {
        radice = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    CalendarioAereo c;
    c.terreno_ = &terreno;
    if (const auto* r = radice["regole"].as_table()) {
        c.ritardo_p_ = (*r)["ritardo_probabilita"].value_or(c.ritardo_p_);
        c.ritardo_max_s_ = (*r)["ritardo_max_min"].value_or(45.0) * 60.0;
        c.assorbe_ = (*r)["assorbe"].value_or(c.assorbe_);
        if (const auto* f = (*r)["fine_settimana"].as_array(); f && f->size() == 2) c.sabato_ = (*f)[0].value_or(c.sabato_), c.domenica_ = (*f)[1].value_or(c.domenica_);
        const auto* pr = (*r)["profilo"].as_array();
        if (!pr || pr->size() != 24) throw std::runtime_error(file + ": [regole] profilo: servono 24 valori");
        for (std::size_t i = 0; i < 24; ++i) c.profilo_[i] = (*pr)[i].value_or(0.0);
    }
    std::map<std::string, int> tipo_di;
    const auto leggi_tipi = [&](const toml::table& r) {
        const auto* a = r["tipo"].as_array();
        if (!a) return;
        for (const auto& n : *a) {
            const auto& t = *n.as_table();
            TipoAereo k;
            k.id = t["id"].value_or(std::string{});
            k.modello = t["modello"].value_or(std::string{});
            k.tas_ms = t["tas_kt"].value_or(0.0) * KT;
            if (const auto* fl = t["fl"].as_array(); fl && fl->size() == 2) k.livello_min_m = (*fl)[0].value_or(0.0) * 100.0 * FT, k.livello_max_m = (*fl)[1].value_or(0.0) * 100.0 * FT;
            k.salita_ms = t["salita_ft_min"].value_or(1000.0) * FTMIN;
            k.discesa_ms = t["discesa_ft_min"].value_or(1500.0) * FTMIN;
            k.vat_ms = t["vat_kt"].value_or(130.0) * KT;
            k.scalo_s = t["scalo_min"].value_or(40.0) * 60.0;
            k.sigma_m2 = t["sigma_m2"].value_or(k.sigma_m2);
            k.modo_c = t["modo_c"].value_or(k.modo_c);
            k.risponde_est = t["risponde_est"].value_or(k.risponde_est);
            k.massa_kg = t["massa_t"].value_or(k.massa_kg / 1000.0) * 1000.0;
            k.apertura_m = t["apertura_m"].value_or(k.apertura_m);
            k.elicottero = t["elicottero"].value_or(false);
            tipo_di[k.id] = static_cast<int>(c.tipi_.size());
            c.tipi_.push_back(std::move(k));
        }
    };
    leggi_tipi(radice);
    if (const auto* a = radice["aeroporto"].as_array())
        for (const auto& n : *a) {
            const auto& t = *n.as_table();
            AeroportoRete k;
            k.id = t["id"].value_or(std::string{});
            k.nome = t["nome"].value_or(std::string{});
            terreno.metri(t["lat"].value_or(0.0), t["lon"].value_or(0.0), k.x, k.y);
            k.z = terreno.quota(k.x, k.y);
            k.pista_deg = t["pista"].value_or(0.0);
            k.lontano = t["lontano"].value_or(false);
            k.fissato = t["fissato"].value_or(false);
            k.noto_est = t["noto_est"].value_or(false);
            k.grande = t["grande"].value_or(false);
            k.pista_m = t["pista_m"].value_or(k.pista_m);
            k.corsa_m = std::clamp(0.4 * k.pista_m, 400.0, 1500.0);   // STIMA: sta dentro la pista che si vede
            if (k.lontano) k.z = 100.0;   // oltre il bordo non c'è terreno: non conta, là sopra si è in quota
            c.aeroporti_.push_back(std::move(k));
        }
    c.piazzali_.reserve(c.aeroporti_.size());
    for (const AeroportoRete& a : c.aeroporti_) c.piazzali_.push_back(c.costruisci_piazzale(a));
    // gli alternati: dopo che tutti gli aeroporti ci sono
    if (const auto* a = radice["aeroporto"].as_array())
        for (std::size_t i = 0; i < a->size(); ++i)
            if (const auto* l = (*(*a)[i].as_table())["alternati"].as_array())
                for (const auto& n : *l) c.aeroporti_[i].alternati.push_back(c.indice_aeroporto(n.value_or(std::string{})));
    if (const auto* t = radice["imprevisti"].as_table()) {
        c.tassi_.non_operato = (*t)["non_operato"].value_or(c.tassi_.non_operato);
        c.tassi_.guasto_a_terra = (*t)["guasto_a_terra"].value_or(c.tassi_.guasto_a_terra);
        c.tassi_.riattaccata = (*t)["riattaccata"].value_or(c.tassi_.riattaccata);
        c.tassi_.rientro = (*t)["rientro"].value_or(c.tassi_.rientro);
        c.tassi_.motore_ora = (*t)["motore_ora"].value_or(c.tassi_.motore_ora);
        c.tassi_.medico = (*t)["medico"].value_or(c.tassi_.medico);
        c.tassi_.uccello = (*t)["uccello"].value_or(c.tassi_.uccello);
        c.tassi_.radio_persa = (*t)["radio_persa"].value_or(c.tassi_.radio_persa);
        if (const auto* g = (*t)["attesa_grandi"].as_array(); g && g->size() == 3)
            for (std::size_t i = 0; i < 3; ++i) c.tassi_.attesa_grandi[i] = (*g)[i].value_or(c.tassi_.attesa_grandi[i]);
    }
    c.transponder_guasto_ = radice["regole"]["transponder_guasto"].value_or(c.transponder_guasto_);
    if (const auto* a = radice["centro"].as_array())
        for (const auto& n : *a) {
            const auto& t = *n.as_table();
            c.centri_.push_back({t["nome"].value_or(std::string{}), t["militare"].value_or(false), t["est"].value_or(false)});
        }
    if (const auto* a = radice["radar"].as_array())
        for (const auto& n : *a) {
            const auto& t = *n.as_table();
            RadarCivile k;
            k.nome = t["nome"].value_or(std::string{});
            k.file = t["file"].value_or(std::string{});
            k.centro = t["centro"].value_or(std::string{});
            k.interrogatore = t["interrogatore"].value_or(std::string{});
            if (!k.interrogatore.empty() && k.interrogatore != "sovietico" && k.interrogatore != "icao")
                throw std::runtime_error(file + ": [[radar]] " + k.nome + ": interrogatore «" + k.interrogatore + "» sconosciuto (sovietico, icao)");
            terreno.metri(t["lat"].value_or(0.0), t["lon"].value_or(0.0), k.x, k.y);
            k.z = t["quota_m"].value_or(terreno.quota(k.x, k.y));
            c.radar_civili_.push_back(std::move(k));
        }
    if (const auto* l = radice["confine"]["linea"].as_array()) {
        // chiuso verso est, molto lontano: il punto è di là se sta dentro
        for (const auto& n : *l) {
            const auto* q = n.as_array();
            if (!q || q->size() != 2) throw std::runtime_error(file + ": [confine] linea");
            double x = 0, y = 0;
            terreno.metri((*q)[0].value_or(0.0), (*q)[1].value_or(0.0), x, y);
            c.poligono_est_.push_back({x, y});
        }
        c.confine_ = c.poligono_est_;
        if (!c.poligono_est_.empty()) {
            constexpr double LONTANO = 2.0e6;
            const auto primo = c.poligono_est_.front(), ultimo = c.poligono_est_.back();
            c.poligono_est_.insert(c.poligono_est_.begin(), {primo[0], primo[1] + LONTANO});
            c.poligono_est_.insert(c.poligono_est_.begin(), {primo[0] + LONTANO, primo[1] + LONTANO});
            c.poligono_est_.push_back({ultimo[0], ultimo[1] - LONTANO});
            c.poligono_est_.push_back({ultimo[0] + LONTANO, ultimo[1] - LONTANO});
        }
    }
    std::map<std::string, std::array<double, 2>> punti;
    if (const auto* p = radice["punti"].as_table())
        for (const auto& [k, v] : *p) {
            const auto* q = v.as_array();
            if (!q || q->size() != 2) throw std::runtime_error(file + ": [punti] " + std::string(k.str()));
            double x = 0, y = 0;
            terreno.metri((*q)[0].value_or(0.0), (*q)[1].value_or(0.0), x, y);
            punti[std::string(k.str())] = {x, y};
            c.punti_nominati_.push_back({std::string(k.str()), x, y});
        }
    if (const auto* a = radice["servizio"].as_array())
        for (const auto& n : *a) {
            const auto& t = *n.as_table();
            Servizio s;
            s.da = c.indice_aeroporto(t["da"].value_or(std::string{}));
            s.a = c.indice_aeroporto(t["a"].value_or(std::string{}));
            if (const auto* v = t["via"].as_array())
                for (const auto& q : *v) {
                    const std::string nome = q.value_or(std::string{});
                    const auto it = punti.find(nome);
                    if (it == punti.end()) throw std::runtime_error(file + ": punto sconosciuto «" + nome + "»");
                    s.via.push_back(it->second);
                }
            s.genere = genere_da(t["genere"].value_or(std::string{"linea"}));
            s.compagnia = t["compagnia"].value_or(std::string{});
            s.sigla = t["sigla"].value_or(std::string{});
            s.numero = t["numero"].value_or(0);
            s.quanti = t["quanti"].value_or(0);
            const std::string g = t["giorni"].value_or(std::string{"tutti"});
            s.giorni = g == "feriali" ? 1 : g == "exsab" ? 2 : 0;
            if (const auto* v = t["tipi"].as_array())
                for (const auto& q : *v) {
                    const std::string id = q.value_or(std::string{});
                    const auto it = tipo_di.find(id);
                    if (it == tipo_di.end()) throw std::runtime_error(file + ": tipo sconosciuto «" + id + "»");
                    s.tipi.push_back(it->second);
                }
            if (s.tipi.empty()) throw std::runtime_error(file + ": un servizio senza tipi");
            if (const auto* v = t["partenze"].as_array())
                for (const auto& q : *v) s.partenze.push_back(ora_in_secondi(q.value_or(std::string{})));
            s.quota_max_m = t["quota_max_ft"].value_or(1e9 / FT) * FT;
            s.ritorno = t["ritorno"].value_or(false);
            c.servizi_.push_back(std::move(s));
        }
    // I militari, se ci sono: stanno accanto, in un file loro
    // 0.93 (regola zona_093): il cielo civile per gradino, PROPOSTA DI GIOCO
    if (const auto f = std::filesystem::path(file).replace_filename("cielo_gradini.toml"); std::filesystem::exists(f)) {
        toml::table q;
        try {
            q = toml::parse_file(f.string());
        } catch (const toml::parse_error& e) {
            throw std::runtime_error(f.string() + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
        }
        DatiCielo& d = c.cielo_;
        d.ci_sono = true;
        d.crisi_confine_km = q["crisi"]["confine_km"].value_or(d.crisi_confine_km);
        d.crisi_quota_min_m = q["crisi"]["quota_min_ft"].value_or(d.crisi_quota_min_m / 0.3048) * 0.3048;
        d.crisi_charter = q["crisi"]["charter_a_terra"].value_or(d.crisi_charter);
        d.crisi_generale = q["crisi"]["generale_a_terra"].value_or(d.crisi_generale);
        d.limitata_margine_km = q["guerra_limitata"]["margine_zona_km"].value_or(d.limitata_margine_km);
        d.limitata_resta = q["guerra_limitata"]["linea_in_aria"].value_or(d.limitata_resta);
        for (const double p : {d.crisi_charter, d.crisi_generale, d.limitata_resta})
            if (p < 0.0 || p > 1.0) throw std::runtime_error(f.string() + ": le frazioni stanno fra 0 e 1");
    }
    if (const auto f = std::filesystem::path(file).replace_filename("militari.toml"); std::filesystem::exists(f)) {
        toml::table m;
        try {
            m = toml::parse_file(f.string());
        } catch (const toml::parse_error& e) {
            throw std::runtime_error(f.string() + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
        }
        leggi_tipi(m);
        // 0.97 (regola avversario_097): quanto addestramento NATO resta in crisi, e quali missioni lo sono. STIMA
        if (const auto* q = m["avversario_097"].as_table()) {
            c.avv_.addestramento_resta = (*q)["crisi_addestramento_resta"].value_or(c.avv_.addestramento_resta);
            if (c.avv_.addestramento_resta < 0.0 || c.avv_.addestramento_resta > 1.0) throw std::runtime_error(f.string() + ": crisi_addestramento_resta sta fra 0 e 1");
            if (const auto* l = (*q)["addestramento"].as_array())
                for (const auto& n : *l) c.avv_.addestramento.push_back(n.value_or(std::string{}));
        }
        for (const char* quali : {"base", "base_riservata"})
          if (const auto* a = m[quali].as_array())
            for (const auto& n : *a) {
                const auto& t = *n.as_table();
                BaseMilitare b;
                b.id = t["id"].value_or(std::string{});
                b.nome = t["nome"].value_or(std::string{});
                terreno.metri(t["lat"].value_or(0.0), t["lon"].value_or(0.0), b.x, b.y);
                b.z = terreno.quota(b.x, b.y);
                b.pista_deg = t["pista"].value_or(0.0);
                b.patto = t["patto"].value_or(false);
                b.x_0 = b.x, b.y_0 = b.y, b.z_0 = b.z, b.pista_0 = b.pista_deg;
                if (t.contains("lat_0842")) {
                    b.ha_corretta = true;
                    terreno.metri(t["lat_0842"].value_or(0.0), t["lon_0842"].value_or(0.0), b.x_c, b.y_c);
                    b.z_c = terreno.quota(b.x_c, b.y_c);
                    b.pista_c = t["pista_0842"].value_or(b.pista_deg);
                }
                // nodo 88: una base riservata (la Sosna) sta a parte: i suoi voli la conoscono, chi scorre le basi no
                (std::string(quali) == "base" ? c.basi_ : c.basi_riservate_).push_back(std::move(b));
            }
        // 0.90: la cisterna del rifornimento in volo
        if (const auto* q = m["rifornimento"].as_table()) {
            DatiRifornimento& r = c.rif_;
            r.ci_sono = true;
            r.base = (*q)["base"].value_or(r.base), r.tipo = (*q)["tipo"].value_or(r.tipo), r.nominativo = (*q)["nominativo"].value_or(r.nominativo);
            const auto coppia = [&](const char* k, double& a, double& b) {
                if (const auto* l = (*q)[k].as_array(); l && l->size() == 2) a = (*l)[0].value_or(a), b = (*l)[1].value_or(b);
            };
            coppia("zona_lat", r.lat0, r.lat1), coppia("zona_lon", r.lon0, r.lon1);
            coppia("circuito_lon", r.c_lon_ovest, r.c_lon_est), coppia("circuito_lat", r.c_lat_sud, r.c_lat_nord);
            coppia("ingresso", r.ingresso_lat, r.ingresso_lon), coppia("riserva_m", r.riserva_bassa_m, r.riserva_alta_m);
            r.quota_m = (*q)["quota_m"].value_or(r.quota_m), r.velocita_kmh = (*q)["velocita_kmh"].value_or(r.velocita_kmh);
            r.trasferta_m = (*q)["trasferta_m"].value_or(r.trasferta_m), r.finestra_s = (*q)["finestra_s"].value_or(r.finestra_s);
            r.riserva_margine_s = (*q)["riserva_margine_s"].value_or(r.riserva_margine_s), r.pavimento_m = (*q)["pavimento_m"].value_or(r.pavimento_m);
            terreno.metri(r.lat0, r.lon0, r.x0, r.y0);
            terreno.metri(r.lat1, r.lon1, r.x1, r.y1);
        }
        for (const char* quali : {"missione", "missione_evento"})
          if (const auto* a = m[quali].as_array())
            for (const auto& n : *a) {
                const auto& t = *n.as_table();
                MissioneMilitare k;
                k.id = t["id"].value_or(std::string{});
                const std::string q = t["tipo"].value_or(std::string{"area"});
                k.tipo = q == "confine" ? MissioneMilitare::Tipo::confine : q == "orbita" ? MissioneMilitare::Tipo::orbita : q == "trasferta" ? MissioneMilitare::Tipo::trasferta
                       : q == "attacco" ? MissioneMilitare::Tipo::attacco : MissioneMilitare::Tipo::area;
                if (const auto* l = t["basi"].as_array())
                    for (const auto& b : *l) k.basi.push_back(c.indice_base(b.value_or(std::string{})));
                if (const auto* l = t["aerei"].as_array())
                    for (const auto& b : *l) {
                        const std::string id = b.value_or(std::string{});
                        const auto it = tipo_di.find(id);
                        if (it == tipo_di.end()) throw std::runtime_error(f.string() + ": tipo sconosciuto «" + id + "»");
                        k.tipi.push_back(it->second);
                    }
                if (const auto* l = t["nominativi"].as_array())
                    for (const auto& b : *l) k.nominativi.push_back(b.value_or(std::string{}));
                if (k.basi.empty() || k.tipi.empty() || k.nominativi.empty()) throw std::runtime_error(f.string() + ": missione «" + k.id + "» incompleta");
                if (const auto dest = t["a"].value<std::string>()) k.a = c.indice_base(*dest);
                k.formazioni = t["formazioni"].value_or(k.formazioni);
                if (const auto* o = t["ore"].as_array(); o && o->size() == 2) k.ora0 = (*o)[0].value_or(k.ora0), k.ora1 = (*o)[1].value_or(k.ora1);
                if (const auto* o = t["ore_inverno"].as_array(); o && o->size() == 2) k.inverno0 = (*o)[0].value_or(k.ora0), k.inverno1 = (*o)[1].value_or(k.ora1);
                k.giorni = t["giorni"].value_or(std::string{"feriali"}) == "tutti" ? 0 : 1;
                k.turno = t["turno"].value_or(1.0);
                k.pausa = t["pausa"].value_or(false);
                k.guasti = t["guasti"].value_or(true);
                k.radio = t["radio"].value_or(std::string{});
                k.aerei = t["aerei_formazione"].value_or(1);
                k.scarto_s = t["scarto_s"].value_or(k.scarto_s);
                k.lato_m = t["lato_m"].value_or(k.lato_m);
                k.agl_m = t["quota_agl_m"].value_or(0.0);
                k.quota_m = t["quota_m"].value_or(0.0);
                k.transito_m = t["transito_m"].value_or(0.0);
                k.tratto_min = t["tratto_min"].value_or(k.tratto_min);
                if (const auto* z = t["zona"].as_array(); z && z->size() == 4) k.lat0 = (*z)[0].value_or(0.0), k.lon0 = (*z)[1].value_or(0.0), k.lat1 = (*z)[2].value_or(0.0), k.lon1 = (*z)[3].value_or(0.0);
                if (const auto* z = t["fascia_lat"].as_array(); z && z->size() == 2) k.fascia0 = (*z)[0].value_or(0.0), k.fascia1 = (*z)[1].value_or(0.0);
                if (const auto* z = t["fascia_lon"].as_array(); z && z->size() == 2) k.fascia_lon0 = (*z)[0].value_or(-180.0), k.fascia_lon1 = (*z)[1].value_or(180.0);
                if (const auto* v = t["via"].as_array())
                    for (const auto& q2 : *v) {
                        const auto* w = q2.as_array();
                        if (!w || w->size() != 2) continue;
                        double x = 0, y = 0;
                        terreno.metri((*w)[0].value_or(0.0), (*w)[1].value_or(0.0), x, y);
                        k.via.push_back({x, y});
                    }
                // nodo 88: le missioni d'un evento di teatro (il reparto di copertura, l'allarme generale) si generano solo a evento acceso
                k.evento = t["evento"].value_or(std::string{});
                // 0.101: le basi e la quota del cielo di guerra della 0.101 (letti sempre, usati solo con EventiCalendario::avversario 4)
                if (const auto* l = t["basi_101"].as_array())
                    for (const auto& b : *l) {
                        const int i = c.indice_base(b.value_or(std::string{}));
                        if (i < 0) throw std::runtime_error(f.string() + ": missione «" + k.id + "»: base_101 sconosciuta");
                        k.basi_101.push_back(i);
                    }
                k.quota_m_101 = t["quota_m_101"].value_or(0.0);
                if (const auto* o = t["ore_101"].as_array(); o && o->size() == 2) k.ora0_101 = (*o)[0].value_or(-1.0), k.ora1_101 = (*o)[1].value_or(-1.0);
                k.solo_101 = t["solo_101"].value_or(false);
                (std::string(quali) == "missione" ? c.missioni_ : c.missioni_eventi_).push_back(std::move(k));
            }
    }
    return c;
}

int CalendarioAereo::indice_base(const std::string& id) const {
    for (std::size_t i = 0; i < basi_.size(); ++i)
        if (basi_[i].id == id) return static_cast<int>(i);
    for (std::size_t i = 0; i < basi_riservate_.size(); ++i)   // nodo 88: dopo quelle di sempre
        if (basi_riservate_[i].id == id) return static_cast<int>(basi_.size() + i);
    throw std::runtime_error("traffico aereo: base sconosciuta «" + id + "»");
}

int CalendarioAereo::indice_tipo(const std::string& id) const {
    for (std::size_t i = 0; i < tipi_.size(); ++i)
        if (tipi_[i].id == id) return static_cast<int>(i);
    throw std::runtime_error("traffico aereo: tipo sconosciuto «" + id + "»");
}

void CalendarioAereo::prepara_volo(VoloCalendario& v, const Servizio& s, bool al_contrario, std::uint64_t h) const {
    const TipoAereo& k = tipi_[static_cast<std::size_t>(v.tipo)];
    const AeroportoRete& da = aeroporti_[static_cast<std::size_t>(v.da)];
    const AeroportoRete& a = aeroporti_[static_cast<std::size_t>(v.a)];
    // Il tracciato: la pista, le aerovie, il finale a tre gradi. Chi viene da lontano è già in quota
    struct P {
        double x, y;
    };
    std::vector<P> strada;
    constexpr double FINALE_M = 18000.0, SALITA_DRITTA_M = 8000.0;
    v.decolla = !da.fissato, v.atterra = !a.fissato;
    const double pa = da.pista_deg * G_RAD, pf = a.pista_deg * G_RAD;
    // la corsa parte dalla testata, e si stacca al centro della pista: i dati hanno il centro, non le testate
    if (da.fissato) strada.push_back({da.x, da.y});
    else {
        strada.push_back({da.x - std::sin(pa) * da.corsa_m, da.y - std::cos(pa) * da.corsa_m});
        strada.push_back({da.x + std::sin(pa) * SALITA_DRITTA_M, da.y + std::cos(pa) * SALITA_DRITTA_M});
    }
    std::vector<std::array<double, 2>> via = s.via;
    if (al_contrario) std::reverse(via.begin(), via.end());
    for (const auto& q : via) strada.push_back({q[0], q[1]});
    if (!a.fissato) strada.push_back({a.x - std::sin(pf) * FINALE_M, a.y - std::cos(pf) * FINALE_M});
    strada.push_back({a.x, a.y});

    double lunga = 0.0;
    std::vector<double> d(strada.size(), 0.0);
    for (std::size_t i = 1; i < strada.size(); ++i) d[i] = lunga += std::hypot(strada[i].x - strada[i - 1].x, strada[i].y - strada[i - 1].y);

    // il livello: del tipo, nella sua fascia, sotto il tetto della rotta. Verso est dispari, verso ovest pari: la regola semicircolare a blocchi di 1000 m di fatto
    const double fascia = k.livello_min_m + (k.livello_max_m - k.livello_min_m) * uniforme(h, 3);
    const bool est = a.x > da.x;
    const double livello_ft = std::round(fascia / FT / 2000.0) * 2000.0 + (est ? 1000.0 : 0.0);
    double livello = std::min(std::max(livello_ft * FT, 900.0), s.quota_max_m);
    if (s.quota_max_m < 1500.0)
        livello = s.quota_max_m;   // l'aviazione generale: bassa e basta
    else if (s.quota_max_m < 3100.0)
        // il corridoio: verso Berlino migliaia dispari, verso Francoforte pari (dossier 23 §1.5)
        livello = (est ? (uniforme(h, 5) < 0.5 ? 7000.0 : 9000.0) : 8000.0) * FT;
    const double z0 = da.fissato ? livello : da.z, z1 = a.fissato ? livello : a.z;

    // velocità per fasi: sale più lento, scende quasi come in crociera. STIMA dalle tabelle del dossier 23 §2.8
    const double v_salita = k.tas_ms * 0.72, v_crociera = livello < 3500.0 ? std::min(k.tas_ms, 150.0) : k.tas_ms, v_discesa = k.tas_ms * 0.78, v_finale = k.vat_ms * 1.1;
    // il finale è a tre gradi; la discesa arriva sul suo inizio. Chi vola basso lo comincia dalla sua quota
    double cima = livello;
    const double z_finale = a.fissato ? livello : std::min(z1 + (FINALE_M - a.corsa_m) * std::tan(3.0 * G_RAD), livello);
    const double giu_lungo = a.fissato ? lunga : lunga - FINALE_M;   // dove comincia il finale
    const double corsa = da.fissato ? 0.0 : da.corsa_m;
    double d_sale = da.fissato ? 0.0 : (cima - z0) / k.salita_ms * v_salita;
    double d_giu = a.fissato ? 0.0 : (cima - z_finale) / k.discesa_ms * v_discesa;
    const double utile = giu_lungo - corsa;
    if (d_sale + d_giu > utile && !da.fissato && !a.fissato) {
        // la tratta è corta: non arriva al livello
        const double r = utile / (d_sale + d_giu);
        cima = std::max(z0 + (cima - z0) * r, z_finale);
        d_sale = (cima - z0) / k.salita_ms * v_salita;
        d_giu = (cima - z_finale) / k.discesa_ms * v_discesa;
    }
    const double d_cima = corsa + d_sale, inizio_giu = giu_lungo - d_giu, tocca = a.fissato ? lunga : lunga - a.corsa_m;

    // tutti gli stacchi lungo la strada, in ordine: i vertici, la corsa, la cima, l'inizio della discesa, il finale, il contatto
    std::vector<double> stacchi = d;
    for (const double q : {corsa, d_cima, inizio_giu, giu_lungo, tocca}) stacchi.push_back(q);
    std::sort(stacchi.begin(), stacchi.end());
    stacchi.erase(std::unique(stacchi.begin(), stacchi.end(), [](double p, double q) { return std::abs(p - q) < 1.0; }), stacchi.end());

    const auto punto_a = [&](double q) {
        std::size_t i = 1;
        while (i + 1 < d.size() && d[i] < q) ++i;
        const double f = d[i] > d[i - 1] ? std::clamp((q - d[i - 1]) / (d[i] - d[i - 1]), 0.0, 1.0) : 0.0;
        return P{strada[i - 1].x + (strada[i].x - strada[i - 1].x) * f, strada[i - 1].y + (strada[i].y - strada[i - 1].y) * f};
    };
    const auto quota_a = [&](double q) {
        if (q < corsa) return z0;
        if (!da.fissato && q < d_cima) return z0 + (cima - z0) * (q - corsa) / std::max(d_sale, 1.0);
        if (a.fissato || q <= inizio_giu) return cima;
        if (q < giu_lungo) return cima + (z_finale - cima) * (q - inizio_giu) / std::max(d_giu, 1.0);
        if (q < tocca) return z_finale + (z1 - z_finale) * (q - giu_lungo) / (tocca - giu_lungo);
        return z1;
    };
    const auto v_a = [&](double q) {
        if (q < corsa) return 0.5 * v_salita;   // la media di una corsa che accelera
        if (!da.fissato && q < d_cima) return v_salita;
        if (a.fissato || q < inizio_giu) return v_crociera;
        if (q < giu_lungo) return v_discesa;
        return q < tocca ? v_finale : 0.5 * v_finale;
    };
    v.punti.clear();
    // A terra: dalla piazzola al punto d'attesa, poi in testata quando tocca. Dossier 23 §8.4: 5–10 minuti ai grandi, a 15–25 kt. Sui piccoli meno, STIMA
    constexpr double TAXI_MS = 10.0;
    double t = v.t_partenza;
    v.terra_testa = 0;
    if (!da.fissato) {
        // Dalla piazzola al raccordo, lungo il raccordo fino alla testata, poi al punto d'attesa. Quando tocca, in pista
        double px = 0, py = 0;
        piazzola(v.coda, da, px, py);
        const double destra_x = std::cos(pa), destra_y = -std::sin(pa), ax = std::sin(pa), ay = std::cos(pa);
        const double lungo = (px - da.x) * ax + (py - da.y) * ay;
        const P testata = strada.front(), ingresso{da.x + destra_x * RACCORDO_M + ax * lungo, da.y + destra_y * RACCORDO_M + ay * lungo};
        const P in_fondo{testata.x + destra_x * RACCORDO_M, testata.y + destra_y * RACCORDO_M}, attesa{testata.x + destra_x * 150.0, testata.y + destra_y * 150.0};
        const double rullaggio = (da.grande ? 300.0 + 300.0 * uniforme(h, 9) : 120.0 + 120.0 * uniforme(h, 9)) + v_attesa_pista_;
        const double inizio = t;
        v.punti.push_back({t, px, py, su_cemento(da, px, py)});
        int tratti = a_terra_fino(v.punti, t, da, ingresso.x, ingresso.y, TAXI_MS);
        tratti += a_terra_fino(v.punti, t, da, in_fondo.x, in_fondo.y, TAXI_MS);
        tratti += a_terra_fino(v.punti, t, da, attesa.x, attesa.y, TAXI_MS);
        const double t3 = t, via_s = std::max(inizio + rullaggio, t3 + 20.0);
        v.punti.push_back({via_s - 15.0, attesa.x, attesa.y, v.punti.back().z});
        v.t_al_punto = t3, v.t_via = via_s;
        t = via_s;
        v.terra_testa = tratti + 3;   // il rullaggio, la sosta, l'ingresso in pista e la corsa
    }
    for (std::size_t i = 0; i < stacchi.size(); ++i) {
        const P p = punto_a(stacchi[i]);
        if (i > 0) t += (stacchi[i] - stacchi[i - 1]) / v_a(0.5 * (stacchi[i] + stacchi[i - 1]));
        v.punti.push_back({t, p.x, p.y, quota_a(stacchi[i])});
        if (!da.fissato && std::abs(stacchi[i] - corsa) < 1.0) v.t_stacco = t;
        if (!a.fissato && std::abs(stacchi[i] - tocca) < 1.0) v.t_contatto = t;
    }
    v.t_arrivo = t;
    v.terra_coda = 0;
    if (!a.fissato) aggiungi_rullaggio_finale(v, a, t);
    // chi passa di là ha un piano che l'est conosce: Aeroflot, Interflug, chi attraversa. §1.7
    if (!v.noto_est)
        for (const auto& q : v.punti)
            if (a_est(q.x, q.y)) {
                v.noto_est = true;
                break;
            }
}

void CalendarioAereo::piazzola(int coda, const AeroportoRete& a, double& x, double& y) const {
    // STIMA: una fila di piazzole a lato della pista, 70 m l'una, dietro il raccordo. Stessa coda, stessa piazzola: arriva dove poi riparte. Le piante vere dei piazzali non si sono trovate
    const int quante = piazzole(a.grande);
    const double pr = a.pista_deg * G_RAD, destra_x = std::cos(pr), destra_y = -std::sin(pr), fila = 70.0 * (numero_piazzola(coda, a.grande) - 1 - quante / 2);
    x = a.x + destra_x * PIAZZOLE_M + std::sin(pr) * fila;
    y = a.y + destra_y * PIAZZOLE_M + std::cos(pr) * fila;
}

void CalendarioAereo::aggiungi_rullaggio_finale(VoloCalendario& v, const AeroportoRete& a, double t_centro) const {
    // Finisce la corsa, esce oltre la metà della pista (davanti alla torre non si taglia), raggiunge il raccordo e di lì la sua piazzola. Il rullaggio dà anche il tempo minimo
    double px = 0, py = 0;
    piazzola(v.coda, a, px, py);
    const double pr = a.pista_deg * G_RAD, ax = std::sin(pr), ay = std::cos(pr), dx = std::cos(pr), dy = -std::sin(pr);
    const double uscita = std::min(800.0, a.pista_m / 2.0 - 50.0);
    const double lungo = (px - a.x) * ax + (py - a.y) * ay;
    constexpr double TAXI_MS = 10.0, FRENA_MS = 20.0;
    double t = t_centro + uscita / FRENA_MS;
    v.punti.push_back({t, a.x + ax * uscita, a.y + ay * uscita, a.z});
    int tratti = 2;   // la corsa e il pezzo fino all'uscita
    tratti += a_terra_fino(v.punti, t, a, a.x + ax * uscita + dx * RACCORDO_M, a.y + ay * uscita + dy * RACCORDO_M, TAXI_MS);
    tratti += a_terra_fino(v.punti, t, a, a.x + ax * lungo + dx * RACCORDO_M, a.y + ay * lungo + dy * RACCORDO_M, TAXI_MS);
    tratti += a_terra_fino(v.punti, t, a, px, py, TAXI_MS);
    v.t_arrivo = t;
    v.terra_coda = tratti;
}

std::vector<CalendarioAereo::TrattoPiazzale> CalendarioAereo::costruisci_piazzale(const AeroportoRete& a) const {
    std::vector<TrattoPiazzale> f;
    if (a.fissato || a.lontano) return f;
    const double pr = a.pista_deg * G_RAD, ax = std::sin(pr), ay = std::cos(pr), dx = std::cos(pr), dy = -std::sin(pr);
    const double fila = 70.0 * piazzole(a.grande);
    constexpr double TRATTO_M = 300.0, CENTRO_PIAZZALE_M = (RACCORDO_M + PIAZZOLE_M) / 2.0;
    const double r0 = -fila / 2.0 - 60.0, r1 = fila / 2.0 + 60.0;
    for (double q = r0 + TRATTO_M / 2.0; q - TRATTO_M / 2.0 < r1; q += TRATTO_M)
        f.push_back({a.x + ax * q + dx * CENTRO_PIAZZALE_M, a.y + ay * q + dy * CENTRO_PIAZZALE_M, a.z, a.pista_deg, false});
    // il raccordo dalla fila alle due teste, e i pezzi di traverso fino alla pista
    const double da = -a.corsa_m, uscita = std::min(800.0, a.pista_m / 2.0 - 50.0);
    for (double q = da - TRATTO_M / 2.0; q < std::max(uscita, r1) + TRATTO_M / 2.0; q += TRATTO_M) {
        if (q - TRATTO_M / 2.0 > r0 && q + TRATTO_M / 2.0 < r1) continue;
        f.push_back({a.x + ax * q + dx * RACCORDO_M, a.y + ay * q + dy * RACCORDO_M, a.z, a.pista_deg, true});
    }
    for (const double q : {da, uscita})
        for (double l = TRATTO_M / 2.0 - 20.0; l < RACCORDO_M; l += TRATTO_M)
            f.push_back({a.x + ax * q + dx * l, a.y + ay * q + dy * l, a.z, a.pista_deg + 90.0, true});
    // ogni tratto sulla quota più alta sotto di lui, come la pista del catalogo: sopra il cemento non deve spuntare il terreno
    if (terreno_)
        for (TrattoPiazzale& k : f) {
            const double q = k.prua * G_RAD, kx = std::sin(q), ky = std::cos(q), l = 150.0, w = k.raccordo ? 12.5 : 150.0;
            for (const double u : {-l, 0.0, l})
                for (const double e : {-w, 0.0, w}) k.z = std::max(k.z, terreno_->quota(k.x + kx * u + ky * e, k.y + ky * u - kx * e));
        }
    return f;
}

double CalendarioAereo::su_cemento(const AeroportoRete& a, double x, double y) const {
    const auto i = static_cast<std::size_t>(&a - aeroporti_.data());
    if (i >= piazzali_.size()) return a.z;
    // quello col cemento più alto, dove due si toccano
    double z = -1e9;
    for (const TrattoPiazzale& k : piazzali_[i]) {
        const double q = k.prua * G_RAD, kx = std::sin(q), ky = std::cos(q), l = (x - k.x) * kx + (y - k.y) * ky, e = (x - k.x) * ky - (y - k.y) * kx;
        if (std::abs(l) <= 150.0 && std::abs(e) <= (k.raccordo ? 12.5 : 150.0)) z = std::max(z, k.z);
    }
    return z > -1e8 ? z : a.z;
}

int CalendarioAereo::a_terra_fino(std::vector<VoloCalendario::Punto>& punti, double& t, const AeroportoRete& a, double x1, double y1, double v_ms) const {
    constexpr double PASSO_M = 150.0;
    const VoloCalendario::Punto da = punti.back();
    const double d = std::hypot(x1 - da.x, y1 - da.y);
    const int n = std::max(static_cast<int>(std::ceil(d / PASSO_M)), 1);
    for (int i = 1; i <= n; ++i) {
        const double f = static_cast<double>(i) / n, x = da.x + (x1 - da.x) * f, y = da.y + (y1 - da.y) * f;
        punti.push_back({t + d * f / v_ms, x, y, su_cemento(a, x, y)});
    }
    t += d / v_ms;
    return n;
}

void CalendarioAereo::chiudi_su(VoloCalendario& v, double t, int aeroporto) const {
    const AeroportoRete& a = aeroporti_[static_cast<std::size_t>(aeroporto)];
    const TipoAereo& k = tipi_[static_cast<std::size_t>(v.tipo)];
    constexpr double FINALE_M = 18000.0;
    const double CORSA_M = a.corsa_m;
    const PosaVolo p = v.posa(t);
    std::vector<VoloCalendario::Punto> nuovi;
    for (const auto& q : v.punti)
        if (q.t <= t) nuovi.push_back(q);
    nuovi.push_back({t, p.x, p.y, p.z});
    const double pf = a.pista_deg * G_RAD, fx = a.x - std::sin(pf) * FINALE_M, fy = a.y - std::cos(pf) * FINALE_M;
    const double z_f = a.z + (FINALE_M - CORSA_M) * std::tan(3.0 * G_RAD), l = std::max(p.z, z_f);
    const double vc = l < 3500.0 ? std::min(k.tas_ms, 150.0) : k.tas_ms * 0.78, vf = k.vat_ms * 1.1;
    const double dist = std::max(std::hypot(fx - p.x, fy - p.y), 1.0), giu = std::min((l - z_f) / k.discesa_ms * vc, dist);
    double tt = t;
    if (dist > giu + 1.0) {
        const double f = (dist - giu) / dist;
        nuovi.push_back({tt += (dist - giu) / vc, p.x + (fx - p.x) * f, p.y + (fy - p.y) * f, l});
    }
    nuovi.push_back({tt += giu / vc, fx, fy, z_f});
    v.punti = std::move(nuovi);
    const double tocca_x = a.x - std::sin(pf) * CORSA_M, tocca_y = a.y - std::cos(pf) * CORSA_M;
    v.punti.push_back({tt += (FINALE_M - CORSA_M) / vf, tocca_x, tocca_y, a.z});
    v.t_contatto = tt;
    v.punti.push_back({tt += CORSA_M / (0.5 * vf), a.x, a.y, a.z});
    v.a = aeroporto;
    v.atterra = true;
    v.t_arrivo = tt;
    aggiungi_rullaggio_finale(v, a, tt);
}

void CalendarioAereo::colpito(const std::string& nominativo, double t, const VoloCalendario::Suolo& suolo) {
    int coda = -1;
    for (VoloCalendario& v : voli_)
        if (v.attivo(t) && v.nominativo == nominativo) {
            coda = v.coda;
            v.cade(t, suolo);
            break;
        }
    if (coda < 0) return;
    // quell'aereo non vola più: i voli dopo non ci sono
    for (VoloCalendario& v : voli_)
        if (v.coda == coda && v.t_partenza > t) {
            v.colpito = true;
            v.t_colpito = v.t_partenza;
            v.t_arrivo = v.fermo_fino = v.t_partenza;
        }
}

bool CalendarioAereo::rientra_dritto(const std::string& nominativo, double t) {
    for (VoloCalendario& v : voli_)
        if (v.attivo(t) && v.nominativo == nominativo && !v.colpito && v.genere == GenereVolo::militare) {
            const PosaVolo p = v.posa(t);
            if (p.a_terra || (v.atterra && t >= v.t_contatto - 120.0)) return false;
            abort_militare(v, t);
            return true;
        }
    return false;
}

int CalendarioAereo::danneggiato(const std::string& nominativo, double t, bool devia) {
    for (VoloCalendario& v : voli_)
        if (v.attivo(t) && v.nominativo == nominativo && !v.colpito) {
            v.imprevisto = Imprevisto::motore;
            v.t_imprevisto = t;
            if (!devia) return -1;
            // 0.82 (D49): il campo più vicino dalla sua parte, e ci atterra. Chi è già in finale o a terra resta dov'è
            const PosaVolo p = v.posa(t);
            if (p.a_terra || (v.atterra && t >= v.t_contatto - 120.0)) return -1;
            const bool est = a_est(p.x, p.y);
            int scelto = -1;
            double meglio = 1e30;
            for (std::size_t k = 0; k < aeroporti_.size(); ++k) {
                const AeroportoRete& a = aeroporti_[k];
                if (a.fissato || a.lontano || a_est(a.x, a.y) != est) continue;
                const double d = std::hypot(a.x - p.x, a.y - p.y);
                if (d < meglio) meglio = d, scelto = static_cast<int>(k);
            }
            if (scelto < 0) return -1;
            const int coda = v.coda;
            const double partiva = v.t_partenza;
            chiudi_su(v, t, scelto);
            // quell'aereo è fermo su un altro campo: i voli dopo non ci sono (come per chi è caduto)
            for (VoloCalendario& w : voli_)
                if (w.coda == coda && w.t_partenza > partiva && &w != &v) {
                    w.colpito = true;
                    w.t_colpito = w.t_partenza;
                    w.t_arrivo = w.fermo_fino = w.t_partenza;
                }
            return scelto;
        }
    return -1;
}

void CalendarioAereo::separa_livelli() {
    // In crociera ognuno ha la sua aerovia e il suo livello, ma due possono incrociarsi. Un controllore li avrebbe separati prima: 5 NM o 1000 ft (2000 sopra FL290). Dossier 23 §1.2
    constexpr double PASSO_S = 30.0, VEDE_M = 12000.0, FL290 = 8839.0, MILLE = 304.8;
    double t0 = 1e30, t1 = -1e30;
    for (const auto& v : voli_) t0 = std::min(t0, v.t_partenza), t1 = std::max(t1, v.t_arrivo);
    struct Qui {
        VoloCalendario* v;
        double x, y, z;
    };
    std::vector<Qui> attivi;
    std::size_t primo = 0;
    for (double t = t0; t < t1; t += PASSO_S) {
        attivi.clear();
        while (primo < voli_.size() && voli_[primo].t_arrivo < t - 14400.0) ++primo;
        for (std::size_t i = primo; i < voli_.size() && voli_[i].t_partenza <= t; ++i) {
            VoloCalendario& v = voli_[i];
            if (!v.attivo(t) || v.genere == GenereVolo::militare) continue;   // i militari stanno sulle loro frequenze: li coordina il controllore militare col civile (§1.7)
            const PosaVolo p = v.posa(t);
            if (!p.a_terra && std::abs(p.vz) < 0.5 && p.z > 1500.0) attivi.push_back({&v, p.x, p.y, p.z});
        }
        for (std::size_t i = 0; i < attivi.size(); ++i)
            for (std::size_t j = i + 1; j < attivi.size(); ++j) {
                Qui& a = attivi[i];
                Qui& b = attivi[j];
                if (std::abs(a.z - b.z) >= (std::max(a.z, b.z) > FL290 ? 2.0 : 1.0) * MILLE * 0.95 || std::hypot(a.x - b.x, a.y - b.y) > VEDE_M) continue;
                // il secondo partito sale di due livelli, così resta nella sua metà. Nel corridoio non si può: lì resta al controllore
                if (b.z < 3100.0 || std::abs(b.z - b.v->livello()) > 1.0) continue;   // e solo la sua crociera, non una pila
                const double nuovo = b.z + 2.0 * (b.z > FL290 ? 2.0 : 1.0) * MILLE;
                if (!b.v->cambia_livello(b.z, nuovo)) continue;
                b.z = nuovo;
                ++separati_;
            }
    }
}

void CalendarioAereo::genera(int giorno_anno, std::uint64_t seme, double scala, double imprevisti, const SottoMinimi& sotto_minimi, double militari) {
    giorno_ = giorno_anno, seme_ = seme, scala_ = scala, imprevisti_x_ = imprevisti, sotto_minimi_ = sotto_minimi, militari_x_ = militari;
    voli_.clear();
    code_ = 0;
    separati_ = 0;
    effetto_avv_ = {};
    // Il giorno e i suoi vicini: chi è partito ieri sera vola ancora, e una missione può passare la mezzanotte
    std::vector<Coda> flotta;
    // 0.98 (regola avversario_098): col teatro in guerra aperta il cielo di pace è chiuso, come dalla 0.55: niente civili, niente voli di pace,
    // niente eventi. Restano solo le missioni di guerra, qui sotto
    const bool solo_guerra = eventi_.avversario == 3 || eventi_.avversario == 4;   // 0.101: 4, il cielo di guerra della 0.101
    for (const int quale : {-1, 0, 1}) {
        if (solo_guerra) break;
        genera_giorno(giorno_anno + quale, quale, flotta);
        if (militari > 0.0) genera_militari(giorno_anno + quale, quale, missioni_, 0, seme_, militari_x_, eventi_, voli_, code_);
        for (Coda& c : flotta) c.pronto -= 86400.0;
    }
    const auto per_ora = [](const VoloCalendario& a, const VoloCalendario& b) { return a.t_partenza != b.t_partenza ? a.t_partenza < b.t_partenza : a.nominativo < b.nominativo; };
    std::sort(voli_.begin(), voli_.end(), per_ora);
    separa_livelli();
    // nodo 88: i voli degli eventi di teatro, dopo tutti gli altri e dopo la separazione dei livelli (che guarda solo i civili, ma conta il
    // tempo dal primo volo che c'è): prendono le code che restano, e quelli di sempre non cambiano d'un numero né d'un livello. Poi si
    // rimettono in ordine d'orario senza scambiare fra loro quelli che c'erano
    if (militari > 0.0 && !solo_guerra && (eventi_.copertura || eventi_.allarme_generale)) {
        for (const int quale : {-1, 0, 1}) genera_militari(giorno_anno + quale, quale, missioni_eventi_, SALE_EVENTI, seme_, militari_x_, eventi_, voli_, code_);
        std::stable_sort(voli_.begin(), voli_.end(), per_ora);
    }
    // 0.89 (regola firma_089): l'aereo smarrito e gli elicotteri, dopo tutti gli altri come gli eventi del nodo 88: quelli di sempre non cambiano
    code_smarrito_ = {-1, -1, -1};
    tempi_smarrito_ = {};
    if (militari > 0.0 && !solo_guerra && eventi_.smarrito) {
        genera_smarrito(voli_, code_);
        std::stable_sort(voli_.begin(), voli_.end(), per_ora);
    }
    // 0.90 (regola rifornimento_090): la zona riservata, poi la cisterna, dopo tutti gli altri. Senza un foglio col rifornimento niente cambia
    cisterna_ = {};
    if (militari > 0.0 && !solo_guerra && eventi_.rifornimento && rif_.ci_sono) {
        riserva_zona();
        genera_cisterna(voli_, code_);
        std::stable_sort(voli_.begin(), voli_.end(), per_ora);
    }
    // 0.96 (regola fascicolo_096): i voli dichiarati dal foglio, dopo tutti gli altri. Senza, niente cambia
    code_dichiarati_.clear();
    if (militari > 0.0 && !solo_guerra && !eventi_.dichiarati.empty()) {
        genera_dichiarati(voli_, code_);
        std::stable_sort(voli_.begin(), voli_.end(), per_ora);
    }
    // 0.97 (regola avversario_097): le missioni di crisi, dopo tutti gli altri voli e con la loro serie: quelli di sempre non cambiano d'un numero.
    // L'addestramento rimasto a terra l'ha già tolto genera_militari, consumando le code come se volasse
    if (militari > 0.0 && eventi_.avversario == 1) {
        const std::size_t prima = voli_.size();
        for (const int quale : {-1, 0, 1}) genera_militari(giorno_anno + quale, quale, missioni_eventi_, SALE_097, seme_, militari_x_, eventi_, voli_, code_);
        effetto_avv_.nuovi = static_cast<int>(voli_.size() - prima);
        std::stable_sort(voli_.begin(), voli_.end(), per_ora);
    }
    // 0.98 (regola avversario_098): le missioni di guerra, dopo tutti gli altri voli e con la loro serie: quelli di sempre non cambiano d'un numero.
    // In guerra limitata le «guerra_limitata» (solo quelle la cui via sta nella zona), col teatro in guerra aperta le «guerra»
    if (militari > 0.0 && (eventi_.avversario == 2 || eventi_.avversario == 3 || eventi_.avversario == 4)) {
        const std::size_t prima = voli_.size();
        for (const int quale : {-1, 0, 1}) genera_militari(giorno_anno + quale, quale, missioni_eventi_, SALE_098, seme_, militari_x_, eventi_, voli_, code_);
        // 0.101 (regola fronte_101): col cielo di guerra della 0.101, dopo tutti: le missioni che volano solo lì (DISTURBO_2), con la loro serie
        if (eventi_.avversario == 4)
            for (const int quale : {-1, 0, 1}) genera_militari(giorno_anno + quale, quale, missioni_eventi_, SALE_101, seme_, militari_x_, eventi_, voli_, code_);
        effetto_avv_.guerra = static_cast<int>(voli_.size() - prima);
        std::stable_sort(voli_.begin(), voli_.end(), per_ora);
    }
    // 0.93 (regola zona_093): il cielo civile del gradino, per ultimo. Senza (eventi_.cielo < 0) niente cambia
    effetto_cielo_ = {};
    if (eventi_.cielo >= 1 && cielo_.ci_sono) cielo_del_gradino();
}

// --- 0.93: il cielo civile per gradino (docs/10 §4.3, PROPOSTA DI GIOCO; le fonti non dicono come sarebbe cambiato) ---
// Tutto il calendario si genera come sempre, con le stesse estrazioni; poi si toglie chi non vola e si alza chi in crisi deve stare più in alto
// vicino al confine. Chi resta a terra ci resta con tutti i suoi voli dopo, lo stesso giorno: l'aereo è fermo dov'è. Si decide per aereo (la
// coda), con un'estrazione sua dal seme e dalla coda, che non tocca nessun'altra. I militari non si toccano: che cosa fanno è dei nodi 97 e 98
void CalendarioAereo::cielo_del_gradino() {
    constexpr std::uint64_t SALE_CIELO = 0xC1E1093ull;
    const bool crisi = eventi_.cielo == 1;
    const auto& z = eventi_.zona;
    const double margine = cielo_.limitata_margine_km * 1000.0;
    // il tratto passa dentro la zona, o a meno del margine dal suo bordo? Si guardano i punti e otto punti per tratto
    const auto vicino_zona = [&](double x, double y) {
        if (z.size() < 3) return false;
        if (dentro_zona(z, x, y)) return true;
        for (std::size_t i = 0, j = z.size() - 1; i < z.size(); j = i++) {
            const double ax = z[j][0], ay = z[j][1], bx = z[i][0], by = z[i][1];
            const double lx = bx - ax, ly = by - ay, l2 = std::max(lx * lx + ly * ly, 1.0);
            const double f = std::clamp(((x - ax) * lx + (y - ay) * ly) / l2, 0.0, 1.0);
            if (std::hypot(x - (ax + lx * f), y - (ay + ly * f)) < margine) return true;
        }
        return false;
    };
    const auto passa = [](const VoloCalendario& v, const auto& prova) {
        for (std::size_t i = 0; i < v.punti.size(); ++i) {
            const auto& p = v.punti[i];
            if (prova(p.x, p.y, p.z)) return true;
            if (i + 1 < v.punti.size()) {
                const auto& q = v.punti[i + 1];
                for (int k = 1; k < 8; ++k) {
                    const double f = k / 8.0;
                    if (prova(p.x + (q.x - p.x) * f, p.y + (q.y - p.y) * f, p.z + (q.z - p.z) * f)) return true;
                }
            }
        }
        return false;
    };
    const double confine_m = cielo_.crisi_confine_km * 1000.0, quota_min = cielo_.crisi_quota_min_m;
    // in crociera sotto la quota minima, vicino al confine. Le salite e le discese degli aeroporti vicini al confine restano: le aerovie sono
    // quelle della crociera (§4.3, «alzate»)
    double crociera = 0.0;
    const auto basso_al_confine = [&](double x, double y, double zz) { return std::abs(zz - crociera) < 1.0 && zz < quota_min - 1.0 && dal_confine(x, y) < confine_m; };
    std::unordered_map<int, bool> a_terra;   // la coda: da qui in poi resta a terra
    std::vector<VoloCalendario> restano;
    restano.reserve(voli_.size());
    for (VoloCalendario& v : voli_) {
        if (v.genere == GenereVolo::militare) {
            restano.push_back(std::move(v));
            continue;
        }
        bool via = a_terra.count(v.coda) > 0;
        const double u = uniforme(seme_ ^ SALE_CIELO, static_cast<std::uint64_t>(v.coda) + 1);
        const bool corridoio = v.noto_est && !v.patto;   // i voli occidentali per Berlino Ovest: nei corridoi
        if (!via && crisi) {
            crociera = v.livello();
            if (v.genere == GenereVolo::generale) via = u < cielo_.crisi_generale;
            else if (v.genere == GenereVolo::charter && u < cielo_.crisi_charter) via = true;
            if (!via && !v.patto && !corridoio && passa(v, basso_al_confine)) {
                // le aerovie a ridosso del confine: si sale, se si può; se no resta a terra (chiusa)
                const TipoAereo& k = tipi_[static_cast<std::size_t>(v.tipo)];
                VoloCalendario alzato = v;
                const bool su = k.livello_max_m >= quota_min && crociera < quota_min && crociera > 1500.0 && alzato.cambia_livello(crociera, quota_min);
                crociera = quota_min;
                if (su && !passa(alzato, basso_al_confine)) {
                    v = std::move(alzato);
                    ++effetto_cielo_.alzati;
                } else {
                    via = true;
                    ++effetto_cielo_.confine;
                }
            }
        }
        if (!via && !crisi) {
            if (z.size() >= 3 && passa(v, [&](double x, double y, double) { return vicino_zona(x, y); })) {
                via = true;
                ++effetto_cielo_.zona;
                if (corridoio) ++effetto_cielo_.corridoi;
            } else if (v.genere == GenereVolo::generale || v.genere == GenereVolo::charter) {
                via = true;
            } else if (!v.patto && !corridoio && u >= cielo_.limitata_resta) {
                via = true;
            }
        }
        if (via) {
            a_terra[v.coda] = true;
            ++effetto_cielo_.a_terra;
            continue;
        }
        restano.push_back(std::move(v));
    }
    voli_ = std::move(restano);
}

// --- 0.90: la cisterna del rifornimento in volo (docs/11 §3, §4; PROPOSTA DI GIOCO) ---

int CalendarioAereo::indice_cisterna() const {
    if (cisterna_.coda < 0) return -1;
    for (std::size_t i = 0; i < voli_.size(); ++i)
        if (voli_[i].coda == cisterna_.coda && voli_[i].missione == "RIFORNIMENTO") return static_cast<int>(i);
    return -1;
}

bool CalendarioAereo::nella_riserva(double x, double y, double z, double t) const {
    if (cisterna_.riserva0 < 0.0) return false;
    return x >= rif_.x0 && x <= rif_.x1 && y >= rif_.y0 && y <= rif_.y1 && z >= rif_.riserva_bassa_m && z <= rif_.riserva_alta_m && t >= cisterna_.riserva0 && t <= cisterna_.riserva1;
}

// Nessun altro volo militare nel riquadro fra 2000 e 6000 m nell'ora del rifornimento (docs/11 §4.4): chi ci passerebbe, in quel tratto, sale
// sopra la fascia (o scende sotto, se ci volava più vicino). Si guardano i punti e la metà d'ogni tratto; i voli che non entrano non si toccano
// d'un bit. I civili non ci passano sotto i 6000 m (nessuna aerovia lì): restano come sono, e la prova lo conta
void CalendarioAereo::riserva_zona() {
    const double t0 = eventi_.rif_ora_s - rif_.riserva_margine_s, t1 = eventi_.rif_ora_s + rif_.finestra_s + rif_.riserva_margine_s;
    cisterna_.riserva0 = t0, cisterna_.riserva1 = t1;
    const double margine = 300.0;   // m: chi sale, sale oltre la fascia di tanto
    const auto dentro = [&](double x, double y, double z, double t) {
        return x >= rif_.x0 && x <= rif_.x1 && y >= rif_.y0 && y <= rif_.y1 && z >= rif_.riserva_bassa_m && z <= rif_.riserva_alta_m && t >= t0 && t <= t1;
    };
    for (VoloCalendario& v : voli_) {
        if (v.genere != GenereVolo::militare || v.punti.size() < 2 || v.t_arrivo < t0 || v.t_partenza > t1) continue;
        std::vector<char> sposta(v.punti.size(), 0);
        for (std::size_t i = 0; i < v.punti.size(); ++i) {
            const auto& p = v.punti[i];
            if (dentro(p.x, p.y, p.z, p.t)) sposta[i] = 1;
            if (i + 1 < v.punti.size()) {
                const auto& q = v.punti[i + 1];
                for (int k = 1; k < 4; ++k) {
                    const double f = k / 4.0;
                    if (dentro(p.x + (q.x - p.x) * f, p.y + (q.y - p.y) * f, p.z + (q.z - p.z) * f, p.t + (q.t - p.t) * f)) sposta[i] = sposta[i + 1] = 1;
                }
            }
        }
        bool tocca = false;
        for (std::size_t i = 0; i < v.punti.size(); ++i)
            if (sposta[i]) {
                auto& p = v.punti[i];
                const double alto = rif_.riserva_alta_m + margine, basso = rif_.riserva_bassa_m - margine;
                p.z = std::abs(p.z - alto) <= std::abs(p.z - basso) || !terreno_ || terreno_->quota(p.x, p.y) + 300.0 > basso ? alto : basso;
                tocca = true;
            }
        if (tocca) ++cisterna_.spostati;
    }
}

// La cisterna: un Su-24M di Brand. Decolla tanto prima che arrivi al circuito all'ora dell'incontro, sale alla quota di trasferta verso il
// teatro, entra da est e scende alla quota del rifornimento; gira il circuito nord-sud con le virate a sinistra per tutta la finestra; poi torna
// a Brand. La velocità del circuito è quella indicata del foglio, resa vera con l'aria tipo alla quota (il vento non c'è nel calendario: è una
// semplificazione dichiarata). Un volo come gli altri: senza stato, dall'ora
void CalendarioAereo::genera_cisterna(std::vector<VoloCalendario>& dove, int& code) {
    const DatiRifornimento& r = rif_;
    const int tipo = indice_tipo(r.tipo), base = indice_base(r.base);
    const BaseMilitare& brand = base_di(base);
    const double quota = std::max(eventi_.rif_quota_m > 0.0 ? eventi_.rif_quota_m : r.quota_m, r.pavimento_m);
    const double ias = (eventi_.rif_kmh > 0.0 ? eventi_.rif_kmh : r.velocita_kmh) / 3.6;
    const double rho = 1.225 * std::pow(1.0 - 2.25577e-5 * quota, 4.2559);   // ISA, troposfera
    const double tas = ias * std::sqrt(1.225 / rho);
    const double v_trasf = std::max(tipi_[static_cast<std::size_t>(tipo)].tas_ms, tas);
    double xo = 0, yo = 0, xe = 0, ye = 0, xs = 0, ys = 0, xn = 0, yn = 0, xi = 0, yi = 0;
    terreno_->metri(r.c_lat_sud, r.c_lon_ovest, xo, ys);
    terreno_->metri(r.c_lat_nord, r.c_lon_est, xe, yn);
    terreno_->metri(r.ingresso_lat, r.ingresso_lon, xi, yi);
    (void)xs, (void)xn;
    const double raggio = std::abs(xe - xo) / 2.0;
    VoloCalendario v;
    v.genere = GenereVolo::militare;
    v.missione = "RIFORNIMENTO";
    v.tipo = tipo, v.base = base, v.patto = true, v.noto_est = true, v.da = v.a = 0;
    v.coda = code++;
    v.codice_ssr = 6000 + (v.coda % 8) * 100 + (v.coda % 64);
    v.nominativo = r.nominativo;
    v.radio = "";   // a basso profilo: silenzio (docs/11 §6.8)
    v.decolla = v.atterra = false;
    // all'indietro dall'incontro: il punto d'incontro è il capo sud del tratto est, a quota; prima la discesa dall'ingresso, prima ancora la trasferta
    const double t_inc = eventi_.rif_ora_s;
    const double d_disc = std::hypot(xe - xi, ys - yi), t_disc = d_disc / tas;
    const double d_trasf = std::hypot(xi - brand.x, yi - brand.y), t_trasf = d_trasf / v_trasf;
    const double t_decollo = t_inc - t_disc - t_trasf - 240.0;   // più quattro minuti di salita (STIMA)
    // 0.91 (regola rifornimento_091): un guasto a terra a Brand e la cisterna non decolla. I tempi restano, per chi li legge (il comando)
    cisterna_.decollo = t_decollo, cisterna_.luci = eventi_.rif_luci;
    if (eventi_.rif_non_parte) {
        cisterna_.non_parte = true, cisterna_.incontro = t_inc, cisterna_.fine = t_inc + (eventi_.rif_finestra_s > 0.0 ? eventi_.rif_finestra_s : r.finestra_s), cisterna_.quota_m = quota, cisterna_.tas_ms = tas;
        return;
    }
    v.punti.push_back({t_decollo, brand.x, brand.y, brand.z + 300.0});
    // salita a 6000 m nei primi 40 km, verso l'ingresso
    const double ux = (xi - brand.x) / std::max(d_trasf, 1.0), uy = (yi - brand.y) / std::max(d_trasf, 1.0);
    v.punti.push_back({t_decollo + 240.0, brand.x + ux * 40000.0, brand.y + uy * 40000.0, r.trasferta_m});
    v.punti.push_back({t_inc - t_disc, xi, yi, r.trasferta_m});
    v.punti.push_back({t_inc, xe, ys, quota});
    // il circuito: su a nord sul tratto est, virata a sinistra, giù a sud sul tratto ovest, virata a sinistra; finché dura la finestra
    double t = t_inc;
    const double t_fine = t_inc + (eventi_.rif_finestra_s > 0.0 ? eventi_.rif_finestra_s : r.finestra_s);   // 0.91: la variante di guerra aspetta meno
    const double cx = (xo + xe) / 2.0;
    const auto tratto = [&](double x, double y0, double y1) {
        const double l = std::abs(y1 - y0);
        const int n = std::max(1, static_cast<int>(std::ceil(l / 1500.0)));
        for (int i = 1; i <= n; ++i) {
            const double f = static_cast<double>(i) / n;
            v.punti.push_back({t + l * f / tas, x, y0 + (y1 - y0) * f, quota});
        }
        t += l / tas;
    };
    const auto virata = [&](double cy, bool a_nord) {
        // mezzo giro a sinistra attorno a (cx, cy), da est a ovest se a nord, da ovest a est se a sud: 12 punti
        for (int i = 1; i <= 12; ++i) {
            const double a = std::numbers::pi * i / 12.0;
            const double x = a_nord ? cx + raggio * std::cos(a) : cx - raggio * std::cos(a);
            const double y = a_nord ? cy + raggio * std::sin(a) : cy - raggio * std::sin(a);
            v.punti.push_back({t + raggio * std::numbers::pi * i / 12.0 / tas, x, y, quota});
        }
        t += raggio * std::numbers::pi / tas;
    };
    for (int giro = 0; giro < 20 && t < t_fine; ++giro) {
        tratto(xe, ys, yn);
        virata(yn, true);
        tratto(xo, yn, ys);
        virata(ys, false);
    }
    // il rientro: dal capo sud del tratto est verso l'ingresso salendo, poi a Brand
    v.punti.push_back({t + d_disc / tas, xi, yi, r.trasferta_m});
    t += d_disc / tas;
    v.punti.push_back({t + d_trasf / v_trasf, brand.x, brand.y, brand.z + 300.0});
    v.t_partenza = v.t_stacco = v.punti.front().t;
    v.t_arrivo = v.t_contatto = v.fermo_fino = v.punti.back().t;
    cisterna_.coda = v.coda, cisterna_.incontro = t_inc, cisterna_.fine = t, cisterna_.quota_m = quota, cisterna_.tas_ms = tas;
    // 0.91: un guasto in trasferta, a quella frazione fra la fine della salita e l'ingresso nel teatro: da lì dritto a Brand (abort_militare)
    if (eventi_.rif_rientra >= 0.0) {
        const double t0 = t_decollo + 240.0, t1 = t_inc - t_disc;
        const double tg = t0 + (t1 - t0) * std::clamp(eventi_.rif_rientra, 0.0, 1.0);
        abort_militare(v, tg);
        v.t_partenza = v.t_stacco = v.punti.front().t;
        v.t_contatto = std::min(v.t_contatto, v.t_arrivo);
        cisterna_.guasto = tg;
    }
    dove.push_back(std::move(v));
}

// 0.89 (regola firma_089; docs/10 §5.1 P18, dossier 35 §11, dossier 23 §4.5): un aereo da turismo dell'ovest passa il confine della Turingia e
// si perde; il Mi-24 e il Mi-8 di Nohra decollano, lo raggiungono e lo portano a terra a Nohra. Tutto dal seme e dall'ora, come ogni volo del
// calendario: senza stato, c'è anche se nessuno è lì a vederlo. Le quote, i tempi e il vagare sono STIMA o PROPOSTA DI GIOCO (eventi_teatro.toml)
void CalendarioAereo::genera_smarrito(std::vector<VoloCalendario>& dove, int& code) {
    const EventiCalendario& e = eventi_;
    const int t_ga = indice_tipo("C172"), t_m24 = indice_tipo("MI24"), t_m8 = indice_tipo("MI8"), nb = indice_base("NOHRA");
    if (t_ga < 0 || t_m24 < 0 || t_m8 < 0 || nb < 0 || !terreno_) return;
    const BaseMilitare& nohra = basi_[static_cast<std::size_t>(nb)];
    const double vg = std::max(tipi_[static_cast<std::size_t>(t_ga)].tas_ms, 30.0);
    const double vh = std::max(std::min(tipi_[static_cast<std::size_t>(t_m24)].tas_ms, tipi_[static_cast<std::size_t>(t_m8)].tas_ms) * 0.9, 30.0);
    const std::uint64_t h = seme_ ^ 0x5A4A11F089ull ^ (static_cast<std::uint64_t>(giorno_) << 20) ^ static_cast<std::uint64_t>(e.smarrito_u * 1.0e9);
    const auto quota = [&](double x, double y) { return std::max(e.smarrito_quota_m, terreno_->quota(x, y) + 500.0); };
    double cx = 0.0, cy = 0.0;
    terreno_->metri(e.smarrito_lat, e.smarrito_lon, cx, cy);
    // dove vaga: dentro la Turingia, a est del confine e a ovest di Nohra (un riquadro: STIMA)
    double x_min = 0.0, y_min = 0.0, x_max = 0.0, y_max = 0.0;
    terreno_->metri(50.70, 10.30, x_min, y_min);
    terreno_->metri(51.30, 11.10, x_max, y_max);
    // --- l'aereo: viene da 25 km a ovest del confine, passa all'ora dell'evento, e poi vaga a tratti di 6–12 km ---
    std::vector<std::array<double, 3>> via;   // x, y, tempo
    const double prua0 = (80.0 + 20.0 * uniforme(h, 1)) * G_RAD;
    via.push_back({cx - std::sin(prua0) * 25000.0, cy - std::cos(prua0) * 25000.0, e.smarrito_ora_s - 25000.0 / vg});
    via.push_back({cx, cy, e.smarrito_ora_s});
    double prua = prua0;
    for (int i = 0; i < 60 && via.back()[2] < e.smarrito_ora_s + 7200.0; ++i) {
        const double l = 6000.0 + 6000.0 * uniforme(h, 10 + 3 * static_cast<std::uint64_t>(i));
        prua += (uniforme(h, 11 + 3 * static_cast<std::uint64_t>(i)) - 0.5) * 140.0 * G_RAD;
        double nx = via.back()[0] + std::sin(prua) * l, ny = via.back()[1] + std::cos(prua) * l;
        if (nx < x_min || nx > x_max || ny < y_min || ny > y_max || !a_est(nx, ny)) {
            // fuori dal riquadro, o di nuovo verso ovest: gira verso il mezzo del riquadro
            prua = std::atan2((x_min + x_max) * 0.5 - via.back()[0], (y_min + y_max) * 0.5 - via.back()[1]) + (uniforme(h, 12 + 3 * static_cast<std::uint64_t>(i)) - 0.5) * 60.0 * G_RAD;
            nx = via.back()[0] + std::sin(prua) * l, ny = via.back()[1] + std::cos(prua) * l;
        }
        via.push_back({nx, ny, via.back()[2] + l / vg});
    }
    const auto dove_e = [&via](double t) {
        for (std::size_t i = 0; i + 1 < via.size(); ++i)
            if (t <= via[i + 1][2]) {
                const double f = std::clamp((t - via[i][2]) / std::max(via[i + 1][2] - via[i][2], 1e-6), 0.0, 1.0);
                return std::array<double, 2>{via[i][0] + (via[i + 1][0] - via[i][0]) * f, via[i][1] + (via[i + 1][1] - via[i][1]) * f};
            }
        return std::array<double, 2>{via.back()[0], via.back()[1]};
    };
    // --- gli elicotteri: decollano tanto dopo il passaggio del confine, e vanno dove l'aereo sarà quando ci arrivano ---
    const double t_decollo = e.smarrito_ora_s + e.smarrito_decollo_s, t_su = t_decollo + 30.0;
    double t_inc = -1.0;
    for (double t = t_su; t < via.back()[2]; t += 10.0) {
        const auto q = dove_e(t);
        if (std::hypot(q[0] - nohra.x, q[1] - nohra.y) / vh <= t - t_su) {
            t_inc = t;
            break;
        }
    }
    if (t_inc < 0.0) t_inc = via.back()[2];
    const auto p_inc = dove_e(t_inc);
    // --- da lì a Nohra, insieme: il finale da 5 km sull'asse della pista, a 3°, il contatto, la corsa ---
    const double pd = nohra.pista_deg * G_RAD, ax = std::sin(pd), ay = std::cos(pd);
    const double fx = nohra.x - ax * 5000.0, fy = nohra.y - ay * 5000.0;
    VoloCalendario g;
    g.genere = GenereVolo::generale;
    g.tipo = t_ga, g.coda = code++, g.da = g.a = 0;
    g.codice_ssr = -1;   // STIMA: senza transponder, come molti piccoli del 1986 (TipoAereo::modo_c: «i piccoli spesso no»)
    g.decolla = false, g.atterra = true;
    {
        // marche tedesche inventate: D-E e tre lettere dal seme (nessuna marca vera: docs/10 §9.2)
        char m[8];
        std::snprintf(m, sizeof m, "D-E%c%c%c", static_cast<char>('A' + static_cast<int>(uniforme(h, 2) * 26.0) % 26), static_cast<char>('A' + static_cast<int>(uniforme(h, 3) * 26.0) % 26),
                      static_cast<char>('A' + static_cast<int>(uniforme(h, 4) * 26.0) % 26));
        g.nominativo = m;
    }
    g.missione = "SMARRITO";
    const auto passa = [&](VoloCalendario& v, double x0, double y0, double z0, double x1, double y1, double z1, double t0, double vel, bool sul_suolo) {
        const double d = std::hypot(x1 - x0, y1 - y0);
        const int n = std::max(static_cast<int>(std::ceil(d / 1500.0)), 1);
        for (int i = 1; i <= n; ++i) {
            const double f = static_cast<double>(i) / n, qx = x0 + (x1 - x0) * f, qy = y0 + (y1 - y0) * f;
            v.punti.push_back({t0 + d * f / vel, qx, qy, sul_suolo ? quota(qx, qy) : z0 + (z1 - z0) * f});
        }
        return t0 + d / vel;
    };
    g.punti.push_back({via[0][2], via[0][0], via[0][1], quota(via[0][0], via[0][1])});
    for (std::size_t i = 1; i < via.size() && via[i - 1][2] < t_inc; ++i) {
        const bool ultimo = via[i][2] >= t_inc;
        const double x1 = ultimo ? p_inc[0] : via[i][0], y1 = ultimo ? p_inc[1] : via[i][1];
        passa(g, g.punti.back().x, g.punti.back().y, 0.0, x1, y1, 0.0, g.punti.back().t, vg, true);
    }
    const double z_inc = g.punti.back().z;
    const std::size_t da_qui = g.punti.size() - 1;   // da qui volano insieme
    const double zf = nohra.z + 5000.0 * std::tan(3.0 * G_RAD);
    double t = passa(g, g.punti.back().x, g.punti.back().y, z_inc, fx, fy, zf, g.punti.back().t, vg, false);
    t = passa(g, fx, fy, zf, nohra.x - ax * 200.0, nohra.y - ay * 200.0, nohra.z, t, vg * 0.85, false);
    g.t_contatto = t;
    g.punti.push_back({t + 300.0 / 15.0, nohra.x + ax * 100.0, nohra.y + ay * 100.0, nohra.z});
    g.terra_coda = 1;
    g.t_partenza = g.t_stacco = g.punti.front().t;
    g.t_arrivo = g.fermo_fino = g.punti.back().t;
    // --- i due elicotteri: un Mi-24 davanti a sinistra, un Mi-8 dietro a destra (STIMA) ---
    std::array<VoloCalendario, 2> eli;
    for (int k = 0; k < 2; ++k) {
        VoloCalendario& v = eli[static_cast<std::size_t>(k)];
        v.genere = GenereVolo::militare;
        v.missione = "SCORTA_SMARRITO";
        v.base = nb, v.patto = true, v.noto_est = true, v.da = v.a = 0;
        v.tipo = k == 0 ? t_m24 : t_m8;
        v.coda = code++;
        v.codice_ssr = 6000 + (v.coda % 8) * 100 + (v.coda % 64);
        char b[8];
        std::snprintf(b, sizeof b, "%03d", 341 + k);   // inventati, accanto al numero del sito d'allarme di Nohra (militari.toml)
        v.nominativo = b;
        v.decolla = v.atterra = false;
        const double lato = k == 0 ? -150.0 : 150.0, avanti = k == 0 ? 60.0 : -120.0;
        v.punti.push_back({t_decollo, nohra.x + lato, nohra.y, nohra.z});
        v.punti.push_back({t_su, nohra.x + lato, nohra.y, nohra.z + 120.0});
        // dove sta accanto all'aereo, lungo il suo cammino
        const auto accanto = [&](std::size_t i) {
            const auto& a = g.punti[i];
            const auto& b2 = g.punti[std::min(i + 1, g.punti.size() - 1)];
            const auto& a0 = g.punti[i > 0 ? i - 1 : 0];
            double dx = b2.x - a0.x, dy = b2.y - a0.y;
            const double l = std::max(std::hypot(dx, dy), 1.0);
            dx /= l, dy /= l;
            return std::array<double, 3>{a.x + dx * avanti + dy * lato, a.y + dy * avanti - dx * lato, a.z};
        };
        const auto q0 = accanto(da_qui);
        passa(v, nohra.x + lato, nohra.y, nohra.z + 120.0, q0[0], q0[1], q0[2], t_su, vh, false);
        v.punti.back().t = std::max(v.punti.back().t, g.punti[da_qui].t);
        for (std::size_t i = da_qui + 1; i + 1 < g.punti.size(); ++i) {
            const auto q = accanto(i);
            v.punti.push_back({std::max(g.punti[i].t, v.punti.back().t + 1.0), q[0], q[1], i + 2 >= g.punti.size() ? nohra.z + 30.0 : q[2]});
        }
        v.punti.push_back({g.t_contatto + 40.0 + 10.0 * k, nohra.x + lato * 2.0, nohra.y - 150.0, nohra.z + 10.0});
        v.punti.push_back({g.t_contatto + 70.0 + 10.0 * k, nohra.x + lato * 2.0, nohra.y - 150.0, nohra.z});
        v.t_partenza = v.punti.front().t, v.t_stacco = t_su;
        v.t_arrivo = v.fermo_fino = v.t_contatto = v.punti.back().t;
    }
    code_smarrito_ = {g.coda, eli[0].coda, eli[1].coda};
    tempi_smarrito_.confine = e.smarrito_ora_s, tempi_smarrito_.decollo = t_decollo, tempi_smarrito_.incontro = t_inc;
    tempi_smarrito_.a_terra = std::max({g.t_arrivo, eli[0].t_arrivo, eli[1].t_arrivo});
    dove.push_back(std::move(g));
    for (auto& v : eli) dove.push_back(std::move(v));
}

// 0.96 (regola fascicolo_096): un volo dichiarato dal foglio. Già in quota al primo punto, dritto da un punto all'altro alla velocità vera del
// tipo; dopo l'ultimo, se c'è una base, il finale da 5 km sull'asse della pista a 3°, il contatto e la corsa, come l'aereo smarrito a Nohra.
// Nessuna estrazione: tutto viene dal foglio
void CalendarioAereo::genera_dichiarati(std::vector<VoloCalendario>& dove, int& code) {
    for (const EventiCalendario::VoloDichiarato& d : eventi_.dichiarati) {
        const int tipo = indice_tipo(d.tipo);
        if (tipo < 0 || d.via.empty() || !terreno_) {
            code_dichiarati_.push_back(-1);
            continue;
        }
        const double vel = std::max(tipi_[static_cast<std::size_t>(tipo)].tas_ms, 40.0);
        VoloCalendario v;
        v.genere = GenereVolo::militare;
        v.missione = d.missione, v.nominativo = d.nominativo;
        v.tipo = tipo, v.coda = code++, v.da = v.a = 0, v.base = 0;   // una base c'è sempre: chi ha un guasto ne cerca una
        v.patto = d.patto, v.noto_est = d.patto;
        v.codice_ssr = 6000 + (v.coda % 8) * 100 + (v.coda % 64);
        v.decolla = false, v.atterra = false;
        const auto passa = [&](double x1, double y1, double z1, double vel1) {
            const auto q = v.punti.back();
            const double l = std::hypot(x1 - q.x, y1 - q.y);
            const int n = std::max(static_cast<int>(std::ceil(l / 1500.0)), 1);
            for (int i = 1; i <= n; ++i) {
                const double f = static_cast<double>(i) / n;
                v.punti.push_back({q.t + l * f / vel1, q.x + (x1 - q.x) * f, q.y + (y1 - q.y) * f, q.z + (z1 - q.z) * f});
            }
        };
        double x = 0.0, y = 0.0;
        terreno_->metri(d.via[0][0], d.via[0][1], x, y);
        v.punti.push_back({d.ora_s, x, y, std::max(d.quota_m, terreno_->quota(x, y) + 300.0)});
        for (std::size_t i = 1; i < d.via.size(); ++i) {
            terreno_->metri(d.via[i][0], d.via[i][1], x, y);
            passa(x, y, std::max(d.quota_m, terreno_->quota(x, y) + 300.0), vel);
        }
        const int b = d.atterra.empty() ? -1 : indice_base(d.atterra);
        if (b >= 0) {
            const BaseMilitare& base = basi_[static_cast<std::size_t>(b)];
            const double pd = base.pista_deg * G_RAD, ax = std::sin(pd), ay = std::cos(pd);
            passa(base.x - ax * 5000.0, base.y - ay * 5000.0, base.z + 5000.0 * std::tan(3.0 * G_RAD), vel);
            passa(base.x - ax * 200.0, base.y - ay * 200.0, base.z, vel * 0.85);
            v.t_contatto = v.punti.back().t;
            v.punti.push_back({v.t_contatto + 600.0 / 15.0, base.x + ax * 400.0, base.y + ay * 400.0, base.z});
            v.terra_coda = 1, v.atterra = true, v.base = b;
        }
        v.t_partenza = v.t_stacco = v.punti.front().t;
        v.t_arrivo = v.fermo_fino = v.punti.back().t;
        if (!v.atterra) v.t_contatto = v.t_arrivo;
        code_dichiarati_.push_back(v.coda);
        dove.push_back(std::move(v));
    }
}

void CalendarioAereo::genera_giorno(int giorno_anno, int quale, std::vector<Coda>& flotta) {
    const std::uint64_t seme = seme_;
    const double scala = scala_;
    const double scarto = quale * 86400.0;
    const int settimana = ((giorno_anno + 2) % 7 + 7) % 7;   // 0 domenica. Il 1° gennaio 1986, giorno 1, è un mercoledì
    const bool sabato = settimana == 6, domenica = settimana == 0;
    const double estate = giorno_anno > 150 && giorno_anno < 275 ? 1.0 : 0.0;
    const double fattore_giorno = (sabato ? sabato_ : domenica ? domenica_ : 1.0) * scala;

    // Prima gli orari, senza ancora chi li vola
    struct Riga {
        const Servizio* s;
        bool contrario;
        double t;
        int numero;
        std::uint64_t h;
    };
    std::vector<Riga> righe;
    for (std::size_t n = 0; n < servizi_.size(); ++n) {
        const Servizio& s = servizi_[n];
        if (s.giorni == 1 && (sabato || domenica)) continue;
        if (s.giorni == 2 && sabato) continue;
        const std::uint64_t base = seme ^ (static_cast<std::uint64_t>(giorno_anno) << 20) ^ (static_cast<std::uint64_t>(n) * 2654435761ull);
        std::vector<double> ore = s.partenze;
        if (ore.empty()) {
            double quanti = s.quanti * fattore_giorno;
            if (s.genere == GenereVolo::charter) quanti *= estate > 0.5 ? 1.3 : 0.6;
            // dal profilo orario: la cumulata, e tanti punti in essa quanti sono i voli
            double somma = 0.0;
            for (const double q : profilo_) somma += q;
            const int m = static_cast<int>(quanti) + (uniforme(base, 77) < quanti - std::floor(quanti) ? 1 : 0);
            for (int i = 0; i < m; ++i) {
                double u = (i + uniforme(base, static_cast<std::uint64_t>(i) + 100)) / std::max(m, 1) * somma, t = 0.0;
                for (int ora = 0; ora < 24; ++ora) {
                    if (u <= profilo_[static_cast<std::size_t>(ora)]) {
                        t = (ora + u / std::max(profilo_[static_cast<std::size_t>(ora)], 1e-9)) * 3600.0;
                        break;
                    }
                    u -= profilo_[static_cast<std::size_t>(ora)];
                    t = 86400.0 - 60.0;
                }
                ore.push_back(t);
            }
        } else if (fattore_giorno < 0.999) {
            // chi ha un orario vola sempre, salvo sparire proporzionalmente con la regola del traffico
            std::vector<double> restano;
            for (std::size_t i = 0; i < ore.size(); ++i)
                if (uniforme(base, i + 300) < std::min(scala, 1.0) || scala >= 1.0) restano.push_back(ore[i]);
            ore = std::move(restano);
        }
        for (std::size_t i = 0; i < ore.size(); ++i) {
            const std::uint64_t h = base ^ (i * 0x100000001B3ull);
            righe.push_back({&s, false, ore[i], s.numero + static_cast<int>(i) * 2, h});
            if (s.ritorno) {
                // il ritorno: dopo il blocco e lo scalo, cioè un'ora e mezza per tratte brevi, con lo stesso numero più uno
                const double blocco = std::hypot(aeroporti_[static_cast<std::size_t>(s.a)].x - aeroporti_[static_cast<std::size_t>(s.da)].x, aeroporti_[static_cast<std::size_t>(s.a)].y - aeroporti_[static_cast<std::size_t>(s.da)].y) / tipi_[static_cast<std::size_t>(s.tipi.front())].tas_ms + 900.0;
                const double scalo = tipi_[static_cast<std::size_t>(s.tipi.front())].scalo_s;
                righe.push_back({&s, true, ore[i] + blocco + scalo, s.numero + static_cast<int>(i) * 2 + 1, h ^ 0xABCDEFull});
            }
        }
    }
    std::sort(righe.begin(), righe.end(), [](const Riga& a, const Riga& b) { return a.t != b.t ? a.t < b.t : a.numero < b.numero; });

    // Poi chi li vola: un aereo della compagnia e del tipo che stia già lì ed è pronto, o uno nuovo. Così l'arrivo di un volo è la partenza del seguente
    voli_.reserve(voli_.size() + righe.size());
    std::vector<std::vector<double>> decolli(aeroporti_.size()), arrivi(aeroporti_.size());
    const auto prenota = [](std::vector<double>& fila, double t, double intervallo) {
        // la prima finestra libera da lì in poi
        auto it = std::lower_bound(fila.begin(), fila.end(), t - intervallo);
        while (it != fila.end() && *it < t + intervallo) {
            t = *it + intervallo;
            ++it;
        }
        fila.insert(std::lower_bound(fila.begin(), fila.end(), t), t);
        return t;
    };
    for (const Riga& r : righe) {
        VoloCalendario v;
        const Servizio& s = *r.s;
        v.da = r.contrario ? s.a : s.da;
        v.a = r.contrario ? s.da : s.a;
        v.genere = s.genere;
        v.nominativo = s.compagnia + " " + std::to_string(r.numero);
        double partenza = r.t;
        double ritardo = uniforme(r.h, 2) < ritardo_p_ ? uniforme(r.h, 4) * ritardo_max_s_ : 0.0;
        const AeroportoRete& da = aeroporti_[static_cast<std::size_t>(v.da)];
        const AeroportoRete& arrivo = aeroporti_[static_cast<std::size_t>(v.a)];
        const int voleva = v.a;
        // Non operato, o guasto a terra: dossier 23 §4.1
        const double x = imprevisti_x_;
        if (uniforme(r.h, 20) < tassi_.non_operato * x) continue;
        if (!da.fissato && uniforme(r.h, 21) < tassi_.guasto_a_terra * x) {
            ritardo += 1800.0 + 5400.0 * uniforme(r.h, 22);
            v.imprevisto = Imprevisto::guasto_a_terra;
            v.t_imprevisto = partenza;
        }
        Coda* scelta = nullptr;
        if (!da.fissato)
            for (Coda& c : flotta)
                if (c.dove == v.da && c.compagnia == s.compagnia && c.pronto <= partenza + ATTESA_MAX_S && std::find(s.tipi.begin(), s.tipi.end(), c.tipo) != s.tipi.end() && (!scelta || c.pronto < scelta->pronto)) scelta = &c;
        if (scelta) {
            // il ritardo si propaga: la parte che lo scalo non assorbe resta sul volo dopo
            ritardo = std::max(ritardo, scelta->pronto - partenza);
        } else {
            const int tipo = s.tipi[static_cast<std::size_t>(uniforme(r.h, 1) * static_cast<double>(s.tipi.size())) % s.tipi.size()];
            flotta.push_back({code_++, tipo, s.compagnia, v.da, 0.0, -1});
            scelta = &flotta.back();
        }
        v.tipo = scelta->tipo;
        v.coda = scelta->id;
        v.ritardo_s = ritardo;
        v.transponder_guasto = uniforme(r.h, 8) < transponder_guasto_;
        v.noto_est = da.noto_est || arrivo.noto_est;
        // STIMA: un blocco per compagnia e rotta, in ottale. Chi vola a vista dice 7000
        v.codice_ssr = s.genere == GenereVolo::generale ? 7000 : 2000 + 100 * static_cast<int>(uniforme(s.numero, v.da) * 5.0) * 2 + 10 * static_cast<int>(uniforme(r.h, 6) * 8.0) + static_cast<int>(uniforme(r.h, 7) * 8.0);
        v.t_partenza = partenza + ritardo;
        const TipoAereo& tipo_volo = tipi_[static_cast<std::size_t>(v.tipo)];
        // la pista: un decollo ogni tanto, e chi arriva aspetta. Prima una prova per sapere quando ci arriva
        v_attesa_pista_ = 0.0;
        prepara_volo(v, s, r.contrario, r.h);
        if (!da.fissato) {
            const double vuole = v.t_stacco, libera = prenota(decolli[v.da], vuole, da.grande ? 75.0 : 150.0);
            if (libera > vuole) {
                v_attesa_pista_ = libera - vuole;
                prepara_volo(v, s, r.contrario, r.h);
            }
        }
        // Gli imprevisti in volo. Ogni volo ne ha uno al massimo: si guarda in ordine di gravità
        const double blocco_h = (v.t_arrivo - v.t_partenza) / 3600.0;
        double fuori_servizio_s = 0.0;
        const double t_su = v.t_stacco + 300.0 + 600.0 * uniforme(r.h, 23);
        const auto alternato = [&](const AeroportoRete& q, int quale_non) {
            for (const int k : q.alternati)
                if (k != quale_non) return k;
            return v.da;
        };
        if (v.decolla && t_su < v.t_arrivo - 900.0 && uniforme(r.h, 24) < tassi_.motore_ora * blocco_h * x) {
            v.imprevisto = Imprevisto::motore, v.t_imprevisto = t_su;
            chiudi_su(v, t_su, v.da);
            fuori_servizio_s = 1e9;
        } else if (v.decolla && t_su < v.t_arrivo - 900.0 && uniforme(r.h, 25) < tassi_.rientro * x) {
            v.imprevisto = Imprevisto::rientro, v.t_imprevisto = t_su;
            chiudi_su(v, t_su, v.da);
            fuori_servizio_s = 3600.0 + 3600.0 * uniforme(r.h, 26);
        } else if (v.atterra && !arrivo.alternati.empty() && uniforme(r.h, 27) < tassi_.medico * x) {
            v.imprevisto = Imprevisto::medico, v.t_imprevisto = 0.5 * (v.t_stacco + v.t_contatto);
            chiudi_su(v, v.t_imprevisto, alternato(arrivo, v.da));
        } else if (uniforme(r.h, 28) < tassi_.uccello * x) {
            v.imprevisto = Imprevisto::uccello, v.t_imprevisto = v.t_stacco;
            fuori_servizio_s = 3600.0 + 7200.0 * uniforme(r.h, 29);   // l'ispezione all'arrivo
        } else if (uniforme(r.h, 30) < tassi_.radio_persa * x) {
            v.imprevisto = Imprevisto::radio_persa, v.t_imprevisto = 0.5 * (v.t_partenza + v.t_arrivo);   // niente cambia: continua piano e quota
        }
        // All'arrivo: sotto i minimi, attesa e poi alternato; se no la pila, la pista, a volte la riattaccata
        const bool in_pista = v.atterra && v.imprevisto != Imprevisto::motore && v.imprevisto != Imprevisto::rientro && v.imprevisto != Imprevisto::medico;
        if (in_pista) {
            const AeroportoRete& q = aeroporti_[static_cast<std::size_t>(v.a)];
            const double vf = tipo_volo.vat_ms * 1.1, v_pila = std::min(118.0, tipo_volo.tas_ms * 0.7);
            const double z_pila = std::min(q.z + 1500.0 + 305.0 * (v.coda % 5), v.livello() - 150.0);
            if (sotto_minimi_ && sotto_minimi_(v.a, v.t_contatto + static_cast<double>(quale) * 86400.0)) {
                v.attendi(z_pila, 600.0 + 1200.0 * uniforme(r.h, 31), v_pila);
                v.imprevisto = Imprevisto::nebbia, v.t_imprevisto = v.t_contatto;
                chiudi_su(v, v.t_contatto - 300.0, alternato(q, v.da));
            } else {
                double in_pila = 0.0;
                if (q.grande) {
                    const double u = uniforme(r.h, 32), a0 = tassi_.attesa_grandi[0], a1 = tassi_.attesa_grandi[1];
                    if (u >= a0 + a1) in_pila = 900.0 + 900.0 * uniforme(r.h, 33);
                    else if (u >= a0) in_pila = 300.0 + 300.0 * uniforme(r.h, 33);
                }
                const double vuole = v.t_contatto + in_pila, libera = prenota(arrivi[v.a], vuole, q.grande ? 90.0 : 150.0);
                in_pila += libera - vuole;
                if (in_pila > 30.0) v.attendi(z_pila, in_pila, v_pila);
                if (uniforme(r.h, 34) < tassi_.riattaccata * x && v.riattacca(v.t_contatto - 900.0 / vf, vf)) {
                    v.imprevisto = Imprevisto::riattaccata, v.t_imprevisto = v.t_contatto;
                }
            }
        }
        // il volo di prima resta alla piazzola fino a questo, se è lì
        if (scelta->ultimo >= 0 && scelta->ultimo < static_cast<int>(voli_.size())) voli_[static_cast<std::size_t>(scelta->ultimo)].fermo_fino = v.t_partenza + scarto;
        scelta->dove = v.a;
        scelta->pronto = v.t_arrivo + tipo_volo.scalo_s * (1.0 - assorbe_) + fuori_servizio_s;
        v.fermo_fino = v.t_arrivo;
        scelta->ultimo = -1;
        if (quale != 0) {
            // ieri e domani contano solo per quel che tocca oggi
            if (quale < 0 && v.t_arrivo < 86400.0) continue;
            if (quale > 0 && v.t_partenza > 43200.0) continue;
            v.t_partenza += scarto, v.t_arrivo += scarto, v.t_stacco += scarto, v.t_contatto += scarto, v.t_imprevisto += scarto, v.t_al_punto += scarto, v.t_via += scarto;
            if (v.t_riattacca > 0.0) v.t_riattacca += scarto;
            for (auto& q : v.punti) q.t += scarto;
        }
        v.oggi = quale == 0;
        v.fermo_fino = v.t_arrivo;
        scelta->ultimo = static_cast<int>(voli_.size());
        const bool dirottato = v.atterra && v.a != voleva && v.imprevisto != Imprevisto::motore && v.imprevisto != Imprevisto::rientro;
        const VoloCalendario finito = v;
        voli_.push_back(std::move(v));
        // Chi è finito all'alternato torna a casa a vuoto, appena là si atterra: chi aspettava quell'aereo aspetta. Dossier 23 §4.1, §8.4
        if (dirottato && !aeroporti_[static_cast<std::size_t>(finito.a)].fissato) {
            VoloCalendario w;
            w.da = finito.a, w.a = voleva;
            w.genere = GenereVolo::trasferimento;
            w.coda = finito.coda, w.tipo = finito.tipo;
            w.nominativo = s.compagnia + " " + std::to_string(9000 + finito.coda % 1000);
            w.codice_ssr = finito.codice_ssr;
            w.noto_est = finito.noto_est;
            const double scalo = tipo_volo.scalo_s * (1.0 - assorbe_);
            double via = finito.t_arrivo - scarto + scalo;
            const double blocco = std::hypot(aeroporti_[static_cast<std::size_t>(w.a)].x - aeroporti_[static_cast<std::size_t>(w.da)].x, aeroporti_[static_cast<std::size_t>(w.a)].y - aeroporti_[static_cast<std::size_t>(w.da)].y) / tipo_volo.tas_ms + 1200.0;
            for (int i = 0; i < 96 && sotto_minimi_ && sotto_minimi_(w.a, via + blocco + scarto); ++i) via += 900.0;
            w.t_partenza = via;
            Servizio ritorno;
            ritorno.da = w.da, ritorno.a = w.a, ritorno.genere = w.genere, ritorno.compagnia = s.compagnia;
            ritorno.quota_max_m = s.quota_max_m;
            v_attesa_pista_ = 0.0;
            prepara_volo(w, ritorno, false, r.h ^ 0x5A5A5A5Aull);
            for (int i = 0; i < 96 && sotto_minimi_ && sotto_minimi_(w.a, w.t_contatto + scarto); ++i) {
                w.t_partenza += 900.0;
                prepara_volo(w, ritorno, false, r.h ^ 0x5A5A5A5Aull);
            }
            voli_[static_cast<std::size_t>(scelta->ultimo)].fermo_fino = w.t_partenza + scarto;
            scelta->dove = w.a;
            scelta->pronto = w.t_arrivo + scalo + fuori_servizio_s;
            w.fermo_fino = w.t_arrivo;
            if (quale != 0) {
                w.t_partenza += scarto, w.t_arrivo += scarto, w.t_stacco += scarto, w.t_contatto += scarto, w.t_al_punto += scarto, w.t_via += scarto;
                for (auto& q : w.punti) q.t += scarto;
                w.fermo_fino = w.t_arrivo;
            }
            w.oggi = quale == 0;
            scelta->ultimo = static_cast<int>(voli_.size());
            voli_.push_back(std::move(w));
        }
    }
}

void CalendarioAereo::prepara_militare(VoloCalendario& v, const MissioneMilitare& m, std::uint64_t h) const {
    const BaseMilitare& b = base_di(v.base);
    const TipoAereo& k = tipi_[static_cast<std::size_t>(v.tipo)];
    const double pr = b.pista_deg * G_RAD, ax = std::sin(pr), ay = std::cos(pr);
    const double vel = k.tas_ms, z_aria = m.quota_m > 0.0 ? m.quota_m : m.transito_m > 0.0 ? m.transito_m : 0.0;
    double t = v.t_partenza, x = b.x, y = b.y, z = b.z;
    v.punti.clear();
    v.punti.push_back({t, x, y, z});
    v.terra_testa = v.terra_coda = 0;
    // sul suolo, seguendolo con un po' di margine su quel che sta davanti. Il piano ha un punto ogni 1,5 km
    const auto sul_suolo = [&](double qx, double qy) {
        double q = 0.0;
        if (terreno_) {
            q = terreno_->quota(qx, qy);
            for (const double r : {-1000.0, 1000.0}) q = std::max(q, terreno_->quota(qx + r, qy) * 0.5 + q * 0.5);
        }
        return q + m.agl_m;
    };
    const auto vola = [&](double x1, double y1, double z1, double v1, bool basso) {
        const double d = std::hypot(x1 - x, y1 - y);
        const double passo_m = k.elicottero ? 500.0 : 1500.0;
        const int n = std::max(static_cast<int>(std::ceil(d / passo_m)), 1);
        const double z0 = z;
        for (int i = 1; i <= n; ++i) {
            const double f = static_cast<double>(i) / n, qx = x + (x1 - x) * f, qy = y + (y1 - y) * f;
            const double zq = basso ? sul_suolo(qx, qy) : z0 + (z1 - z0) * f;
            v.punti.push_back({t + d * f / v1, qx, qy, zq});
        }
        t += d / v1;
        x = x1, y = y1, z = basso ? v.punti.back().z : z1;
    };
    // Il decollo: una corsa sulla pista, o un elicottero che si alza
    if (k.elicottero) {
        v.decolla = v.atterra = false;
        const double z1 = m.agl_m > 0.0 ? sul_suolo(b.x, b.y) : b.z + 100.0;
        v.punti.push_back({t += 30.0, x, y, z1});
        z = z1;
    } else {
        v.decolla = v.atterra = true;
        constexpr double CORSA_M = 900.0;
        vola(x + ax * CORSA_M, y + ay * CORSA_M, z, 0.5 * vel, false);
        v.terra_testa = 1;
        v.t_stacco = t;
        // sale dritto: il transito, o quanto basta per il suolo davanti
        const double z1 = z_aria > 0.0 ? b.z + std::max(z_aria - b.z, 300.0) : b.z + 600.0;
        const double lontano = std::max((z1 - z) / 0.15, 3000.0);
        vola(x + ax * lontano, y + ay * lontano, z1, vel * 0.8, false);
    }
    const bool basso = m.agl_m > 0.0;
    const double v_lavoro = basso && !k.elicottero ? std::min(vel, 216.0) : vel;   // 420 kt al suolo: §3.3
    const auto chi = [&](double qx, double qy) { return basso ? sul_suolo(qx, qy) : (m.quota_m > 0.0 ? m.quota_m : z); };
    const auto verso_basso = [&](double qx, double qy) {
        // scende dal transito all'inizio del tratto basso, poi segue
        if (!basso) {
            vola(qx, qy, chi(qx, qy), v_lavoro, false);
            return;
        }
        if (!k.elicottero && z_aria > 0.0) {
            const double d = std::hypot(qx - x, qy - y), giu = std::max((z - sul_suolo(qx, qy)) / 0.1, 3000.0);
            if (d > giu) vola(x + (qx - x) * (d - giu) / d, y + (qy - y) * (d - giu) / d, z, vel, false);
            vola(qx, qy, sul_suolo(qx, qy), vel, false);
            return;
        }
        vola(qx, qy, 0.0, v_lavoro, true);
    };
    const double t_fine = v.t_partenza + m.tratto_min * 60.0;
    int passo = 0;
    if (m.tipo == MissioneMilitare::Tipo::area) {
        // dentro il rettangolo, da un punto a caso a un altro, finché c'è tempo
        const auto a_caso = [&](int i, double& qx, double& qy) {
            if (!terreno_) return;
            terreno_->metri(m.lat0 + (m.lat1 - m.lat0) * uniforme(h, 100 + 2 * static_cast<std::uint64_t>(i)), m.lon0 + (m.lon1 - m.lon0) * uniforme(h, 101 + 2 * static_cast<std::uint64_t>(i)), qx, qy);
        };
        double qx = x, qy = y;
        a_caso(0, qx, qy);
        verso_basso(qx, qy);
        const double t0 = t;
        while (t - t0 < m.tratto_min * 60.0 && passo < 40) {
            a_caso(++passo, qx, qy);
            vola(qx, qy, chi(qx, qy), v_lavoro, basso);
        }
    } else if (m.tipo == MissioneMilitare::Tipo::confine) {
        // lungo il confine, di qua: fino in fondo e ritorno, finché dura il turno
        std::vector<std::array<double, 2>> linea;
        const double dentro = 1000.0 + 2000.0 * uniforme(h, 7);
        // la linea fitta, ogni 2 km, e per ogni punto il più vicino di qua a quella distanza: il confine fa dei gomiti, e dritti non si sta dentro
        const auto di_qua = [&](double qx, double qy) {
            static constexpr std::array<std::array<double, 2>, 5> VERSI{{{-1.0, 0.0}, {-0.7, 0.7}, {-0.7, -0.7}, {0.0, 1.0}, {0.0, -1.0}}};
            for (double r = dentro; r < 12000.0; r += 1000.0)
                for (const auto& d : VERSI)
                    if (!a_est(qx + d[0] * r, qy + d[1] * r)) return std::array<double, 2>{qx + d[0] * r, qy + d[1] * r};
            return std::array<double, 2>{qx - 12000.0, qy};
        };
        for (std::size_t n = 0; n + 1 < confine_.size() && terreno_; ++n) {
            const auto& a = confine_[n];
            const auto& e = confine_[n + 1];
            double lat = 0, lon = 0;
            terreno_->gradi(a[0], a[1], lat, lon);
            if (lat < m.fascia0 || lat > m.fascia1 || lon < m.fascia_lon0 || lon > m.fascia_lon1) continue;
            const double l = std::hypot(e[0] - a[0], e[1] - a[1]);
            const int quanti = std::max(static_cast<int>(l / 2000.0), 1);
            for (int w = 0; w < quanti; ++w) {
                const double f = static_cast<double>(w) / quanti;
                const auto q = di_qua(a[0] + (e[0] - a[0]) * f, a[1] + (e[1] - a[1]) * f);
                // i gomiti stretti si tagliano: fra un punto e l'altro si deve restare di qua
                bool libero = true;
                if (!linea.empty())
                    for (const double g : {0.25, 0.5, 0.75})
                        if (a_est(linea.back()[0] + (q[0] - linea.back()[0]) * g, linea.back()[1] + (q[1] - linea.back()[1]) * g)) libero = false;
                if (libero) linea.push_back(q);
            }
        }
        if (linea.size() >= 2) {
            // ci si arriva dal punto più vicino alla base, e di lì si riparte per tornare: dritti, si passerebbe di là
            std::size_t i = 0;
            for (std::size_t q = 1; q < linea.size(); ++q)
                if (std::hypot(linea[q][0] - x, linea[q][1] - y) < std::hypot(linea[i][0] - x, linea[i][1] - y)) i = q;
            const std::size_t casa = i;
            int verso = uniforme(h, 9) < 0.5 ? 1 : -1;
            verso_basso(linea[i][0], linea[i][1]);
            const double a_meta = t + (t_fine - t) * 0.5;
            bool torna = false;
            while (passo < 400) {
                if (!torna && t >= a_meta) {
                    torna = true;
                    verso = casa > i ? 1 : -1;
                }
                if (torna && i == casa) break;
                if (!torna && ((verso > 0 && i + 1 >= linea.size()) || (verso < 0 && i == 0))) verso = -verso;
                i = static_cast<std::size_t>(static_cast<int>(i) + verso);
                vola(linea[i][0], linea[i][1], 0.0, v_lavoro, basso);
                ++passo;
            }
        }
    } else if (m.tipo == MissioneMilitare::Tipo::orbita && m.via.size() >= 2) {
        vola(m.via[0][0], m.via[0][1], m.quota_m, vel, false);
        while (t < t_fine && passo < 200) {
            ++passo;
            const auto& q = m.via[static_cast<std::size_t>(passo) % m.via.size()];
            vola(q[0], q[1], m.quota_m, vel, false);
        }
    } else if (m.tipo == MissioneMilitare::Tipo::attacco && !m.via.empty()) {
        // 0.98: un pacchetto o un'ondata. Fino al primo punto in transito, poi giù e bassi lungo la via fino al bersaglio (l'ultimo punto); di lì
        // indietro per la stessa via, il corridoio, fino al primo punto, e a casa
        verso_basso(m.via[0][0], m.via[0][1]);
        for (std::size_t i = 1; i < m.via.size(); ++i) vola(m.via[i][0], m.via[i][1], chi(m.via[i][0], m.via[i][1]), v_lavoro, basso);
        v.t_sul_bersaglio = t;
        for (std::size_t i = m.via.size() - 1; i-- > 0;) vola(m.via[i][0], m.via[i][1], chi(m.via[i][0], m.via[i][1]), v_lavoro, basso);
    } else if (m.tipo == MissioneMilitare::Tipo::trasferta && m.a >= 0) {
        const BaseMilitare& d = base_di(m.a);
        const double l = std::hypot(d.x - x, d.y - y);
        if (l > 40000.0) vola(x + (d.x - x) * (l - 30000.0) / l, y + (d.y - y) * (l - 30000.0) / l, m.quota_m, vel, false);
    }
    // Il ritorno: alla sua base, o a quella dove doveva arrivare, per il suo asse
    const BaseMilitare& d = m.tipo == MissioneMilitare::Tipo::trasferta && m.a >= 0 ? base_di(m.a) : b;
    if (k.elicottero) {
        vola(d.x, d.y, 0.0, vel, true);
        v.punti.push_back({t += 30.0, d.x, d.y, d.z});
        v.t_contatto = t;
    } else {
        const double pd = d.pista_deg * G_RAD, dx = std::sin(pd), dy = std::cos(pd);
        constexpr double FINALE_M = 12000.0, CORSA_M = 900.0;
        const double zf = d.z + FINALE_M * std::tan(3.0 * G_RAD);
        const double f_x = d.x - dx * FINALE_M, f_y = d.y - dy * FINALE_M;
        // chi era basso risale, e torna in alto
        if (basso) {
            const double l = std::max(std::hypot(f_x - x, f_y - y), 1.0), su = std::min(z_aria > 0.0 ? 15000.0 : 5000.0, l * 0.5);
            const double h_su = z_aria > 0.0 ? z_aria : z + 300.0;
            vola(x + (f_x - x) * su / l, y + (f_y - y) * su / l, std::max(h_su, z + 150.0), vel * 0.8, false);
        }
        vola(f_x, f_y, std::max(zf, 0.0), vel * 0.8, false);
        vola(d.x - dx * 100.0, d.y - dy * 100.0, d.z, k.vat_ms * 1.1, false);
        v.t_contatto = t;
        vola(d.x + dx * CORSA_M, d.y + dy * CORSA_M, d.z, 0.5 * k.vat_ms, false);
        v.terra_coda = 1;
    }
    v.t_arrivo = v.fermo_fino = t;
}

void CalendarioAereo::abort_militare(VoloCalendario& v, double t) const {
    const BaseMilitare& d = base_di(v.base);
    const TipoAereo& k = tipi_[static_cast<std::size_t>(v.tipo)];
    const PosaVolo p = v.posa(t);
    std::vector<VoloCalendario::Punto> nuovi;
    for (const auto& q : v.punti)
        if (q.t <= t) nuovi.push_back(q);
    nuovi.push_back({t, p.x, p.y, p.z});
    const double pd = d.pista_deg * G_RAD, dx = std::sin(pd), dy = std::cos(pd), vel = std::max(k.tas_ms * 0.8, 40.0);
    double tt = t;
    if (k.elicottero) {
        const double l = std::hypot(d.x - p.x, d.y - p.y);
        nuovi.push_back({tt += l / vel, d.x, d.y, d.z + 60.0});
        nuovi.push_back({tt += 30.0, d.x, d.y, d.z});
        v.t_contatto = tt;
        v.terra_coda = 0;
    } else {
        constexpr double FINALE_M = 12000.0, CORSA_M = 900.0;
        const double fx = d.x - dx * FINALE_M, fy = d.y - dy * FINALE_M, zf = d.z + FINALE_M * std::tan(3.0 * G_RAD), z_alto = std::max(p.z, zf + 300.0);
        const double l = std::hypot(fx - p.x, fy - p.y);
        // risale e torna: chi ha un guasto non sta basso
        const double su = std::min(5000.0, l * 0.3);
        if (l > 1.0) nuovi.push_back({tt += su / vel, p.x + (fx - p.x) * su / l, p.y + (fy - p.y) * su / l, z_alto});
        nuovi.push_back({tt += std::max(l - su, 1.0) / vel, fx, fy, zf});
        nuovi.push_back({tt += FINALE_M / (k.vat_ms * 1.1), d.x - dx * 100.0, d.y - dy * 100.0, d.z});
        v.t_contatto = tt;
        nuovi.push_back({tt += CORSA_M / (0.5 * k.vat_ms), d.x + dx * CORSA_M, d.y + dy * CORSA_M, d.z});
        v.terra_coda = 1;
    }
    v.punti = std::move(nuovi);
    v.t_arrivo = v.fermo_fino = tt;
    v.imprevisto = Imprevisto::rientro;
    v.t_imprevisto = t;
}

std::vector<std::array<double, 2>> CalendarioAereo::via_evento(const std::string& id) const {
    for (const MissioneMilitare& m : missioni_eventi_)
        if (m.id == id) return m.via;
    return {};
}

std::vector<std::vector<std::array<double, 2>>> CalendarioAereo::vie_missione(const std::string& id) const {
    std::vector<std::vector<std::array<double, 2>>> v;
    for (const MissioneMilitare& m : missioni_)
        if (m.id == id && !m.via.empty()) v.push_back(m.via);
    return v;
}

void CalendarioAereo::genera_militari(int giorno_anno, int quale, const std::vector<MissioneMilitare>& lista, std::uint64_t sale, std::uint64_t seme, double militari,
                                      const EventiCalendario& eventi, std::vector<VoloCalendario>& dove, int& code) const {
    const double scarto = quale * 86400.0;
    const int settimana = ((giorno_anno + 2) % 7 + 7) % 7;
    const bool feriale = settimana != 0 && settimana != 6;
    const bool inverno = giorno_anno < 91 || giorno_anno > 304;     // l'ora legale del 1986, più o meno: gli orari sovietici d'inverno, STIMA
    const bool pausa_estiva = giorno_anno >= 121 && giorno_anno <= 304;   // dal 1/5/1986, maggio–ottobre, 12:30–13:30: §3.5
    const double autunno = giorno_anno >= 244 && giorno_anno <= 304 ? 1.25 : 1.0;   // le manovre: nel §3.17 ×2–3, qui prudente perché non si conoscono le aree. STIMA
    for (std::size_t n = 0; n < lista.size(); ++n) {
        // 0.101 (regola fronte_101): col cielo di guerra della 0.101 la missione con basi e quota sue (i Mi-8PPA) parte da lì e vola lì. Le
        // estrazioni sono le stesse (una base per una base), e così le code: gli altri voli non cambiano
        MissioneMilitare m101;
        // 0.101: le missioni del solo cielo di guerra della 0.101 volano nella loro chiamata (SALE_101), dopo tutti gli altri voli: le code degli
        // altri non cambiano
        if (lista[n].solo_101 != (sale == SALE_101)) continue;
        if (lista[n].solo_101 && eventi.avversario != 4) continue;
        const bool con_101 = eventi.avversario == 4 && (!lista[n].basi_101.empty() || lista[n].quota_m_101 > 0.0 || lista[n].ora0_101 >= 0.0);
        if (con_101) {
            m101 = lista[n];
            if (!m101.basi_101.empty()) m101.basi = m101.basi_101;
            if (m101.quota_m_101 > 0.0) m101.quota_m = m101.quota_m_101;
            if (m101.ora0_101 >= 0.0) m101.ora0 = m101.ora0_101, m101.ora1 = m101.ora1_101, m101.inverno0 = m101.inverno1 = -1.0;
        }
        const MissioneMilitare& m = con_101 ? m101 : lista[n];
        if (m.giorni == 1 && !feriale) continue;
        // nodo 88: una missione d'evento vola solo col suo evento; l'allarme generale è di quel giorno e non del giorno prima o dopo
        const bool allarme = m.evento == "allarme_generale";
        if (m.evento == "copertura" && !eventi.copertura) continue;
        if (allarme && (!eventi.allarme_generale || quale != 0)) continue;
        // 0.97: le missioni di crisi volano solo nella loro chiamata (sale SALE_097), e solo in crisi; in quella chiamata nient'altro
        const bool crisi_097 = m.evento == "crisi";
        if (crisi_097 != (sale == SALE_097)) continue;
        if (crisi_097 && eventi.avversario != 1) continue;
        // 0.98: le missioni di guerra volano solo nella loro chiamata (sale SALE_098): le «guerra_limitata» in guerra limitata, con la via dentro
        // la zona (se il foglio ne ha una); le «guerra» col teatro in guerra aperta
        const bool limitata_098 = m.evento == "guerra_limitata", guerra_098 = m.evento == "guerra";
        if (!m.solo_101 && (limitata_098 || guerra_098) != (sale == SALE_098)) continue;
        if (limitata_098 && eventi.avversario != 2) continue;
        if (guerra_098 && eventi.avversario != 3 && eventi.avversario != 4) continue;
        if (limitata_098 && eventi.zona.size() >= 3 &&
            std::any_of(m.via.begin(), m.via.end(), [&](const std::array<double, 2>& q) { return !dentro_zona(eventi.zona, q[0], q[1]); }))
            continue;
        if (!m.evento.empty() && m.evento != "copertura" && !allarme && !crisi_097 && !limitata_098 && !guerra_098) continue;
        // 0.97: in crisi meno addestramento NATO. Una formazione resta a terra con un'estrazione sua (h ^ SALE_097): le altre non cambiano, e le
        // code si consumano come se volasse
        const bool addestra_097 = sale == 0 && eventi.avversario == 1 && std::find(avv_.addestramento.begin(), avv_.addestramento.end(), m.id) != avv_.addestramento.end();
        const std::uint64_t base_h = seme ^ sale ^ (static_cast<std::uint64_t>(giorno_anno) << 24) ^ ((n + 1) * 0x9E3779B97F4A7C15ull);
        for (std::size_t q = 0; q < m.basi.size(); ++q) {
            const std::uint64_t h0 = base_h ^ ((q + 1) * 0xC2B2AE3D27D4EB4Full);
            if (uniforme(h0, 1) >= m.turno) continue;   // quel reparto oggi fa parco
            const double quante = m.formazioni * militari * (allarme ? 1.0 : autunno) / static_cast<double>(m.basi.size());
            const int f_n = static_cast<int>(quante) + (uniforme(h0, 2) < quante - std::floor(quante) ? 1 : 0);
            const double o0 = inverno && m.inverno0 >= 0.0 ? m.inverno0 : m.ora0, o1 = inverno && m.inverno1 >= 0.0 ? m.inverno1 : m.ora1;
            for (int f = 0; f < f_n; ++f) {
                const std::uint64_t h = h0 ^ (static_cast<std::uint64_t>(f + 1) * 0x100000001B3ull);
                double via = (o0 + (o1 - o0) * (f + uniforme(h, 3)) / std::max(f_n, 1)) * 3600.0;
                if (allarme) via += eventi.allarme_ora_s;   // le sue ore sono ore dopo l'inizio dell'allarme
                // la pausa di mezzogiorno: chi cadrebbe lì decolla prima, così il tratto basso le sta fuori
                if (m.pausa && pausa_estiva && via > 11.0 * 3600.0 && via < 13.5 * 3600.0) via = 13.5 * 3600.0 + (via - 11.0 * 3600.0) / 2.0;
                const int tipo = m.tipi[static_cast<std::size_t>(uniforme(h, 4) * static_cast<double>(m.tipi.size())) % m.tipi.size()];
                const std::string& sigla = m.nominativi[static_cast<std::size_t>(uniforme(h, 5) * static_cast<double>(m.nominativi.size())) % m.nominativi.size()];
                const bool patto = base_di(m.basi[q]).patto;
                const int numero = 10 + static_cast<int>(uniforme(h, 6) * 80.0);
                const bool parco_097 = addestra_097 && uniforme(h ^ SALE_097, 97) >= avv_.addestramento_resta;
                VoloCalendario capo;
                for (int a = 0; a < m.aerei; ++a) {
                    VoloCalendario v;
                    v.genere = GenereVolo::militare;
                    v.missione = m.id;
                    v.radio = m.radio;
                    v.base = m.basi[q];
                    v.patto = patto;
                    v.tipo = m.tipi.size() >= static_cast<std::size_t>(m.aerei) ? m.tipi[static_cast<std::size_t>(a)] : tipo;
                    v.coda = code++;
                    v.noto_est = patto;
                    v.da = v.a = 0;
                    v.codice_ssr = patto ? 6000 + (v.coda % 8) * 100 + (v.coda % 64) : 7500 + (v.coda % 8) * 10 + (v.coda / 8) % 8;   // Rhein OAT 7500–7577: §5.3. Il Patto: STIMA
                    // il Patto: un numero di tre cifre; la NATO: parola più capo 01, gregario 02
                    if (patto) {
                        char b[8];
                        std::snprintf(b, sizeof b, "%03d", (std::atoi(sigla.c_str()) + numero + a) % 1000);
                        v.nominativo = b;
                    } else {
                        char b[8];
                        std::snprintf(b, sizeof b, "%02d", a + 1);
                        v.nominativo = sigla + " " + std::to_string(numero) + b;
                    }
                    if (a == 0) {
                        v.t_partenza = via;
                        prepara_militare(v, m, h);
                        // 1–3 abort in volo su 100 sortite NATO (§4.2, STIMA). Il gregario lo accompagna: stesso piano. Vale anche per il Patto, x2–3 senza dati (§3.14): si lascia uguale
                        constexpr double P_ABORT = 0.02;
                        if (m.guasti && uniforme(h, 40) < P_ABORT * imprevisti_x_) abort_militare(v, v.t_partenza + (v.t_arrivo - v.t_partenza) * (0.3 + 0.4 * uniforme(h, 41)));
                        capo = v;
                    } else {
                        // il gregario: lo stesso piano, un po' dopo e di lato. Dossier 23 §3.3: 1,5 NM al lato; §3.14: 1'20" fra un decollo e l'altro
                        const auto spost = uniforme(h, 10 + static_cast<std::uint64_t>(a)) < 0.5 ? -1.0 : 1.0;
                        const double piu = m.scarto_s * a, lato = m.lato_m * spost * ((a + 1) / 2);
                        const double pr = base_di(v.base).pista_deg * G_RAD;
                        v.t_partenza = capo.t_partenza + piu, v.t_arrivo = capo.t_arrivo + piu, v.t_stacco = capo.t_stacco + piu, v.t_contatto = capo.t_contatto + piu, v.fermo_fino = v.t_arrivo;
                        if (capo.t_sul_bersaglio >= 0.0) v.t_sul_bersaglio = capo.t_sul_bersaglio + piu;   // 0.98
                        v.decolla = capo.decolla, v.atterra = capo.atterra, v.terra_testa = capo.terra_testa, v.terra_coda = capo.terra_coda;
                        v.punti = capo.punti;
                        const std::size_t ultimi = v.punti.size();
                        for (std::size_t q2 = 0; q2 < ultimi; ++q2) {
                            auto& w = v.punti[q2];
                            w.t += piu;
                            // a terra sta sulla pista: di lato solo in aria, gradualmente
                            const double f = std::min({1.0, static_cast<double>(q2) / 4.0, static_cast<double>(ultimi - 1 - q2) / 4.0});
                            w.x += std::cos(pr) * lato * f, w.y += -std::sin(pr) * lato * f;
                        }
                    }
                    if (quale != 0) {
                        // ieri e domani contano solo per quel che tocca oggi
                        if (quale < 0 && v.t_arrivo < 86400.0) continue;
                        if (quale > 0 && v.t_partenza > 43200.0) continue;
                    }
                    v.t_partenza += scarto, v.t_arrivo += scarto, v.t_stacco += scarto, v.t_contatto += scarto, v.fermo_fino += scarto;
                    for (auto& w : v.punti) w.t += scarto;
                    if (v.t_sul_bersaglio >= 0.0) v.t_sul_bersaglio += scarto;   // 0.98
                    v.oggi = quale == 0;
                    if (parco_097) {
                        ++effetto_avv_.a_terra;
                        continue;
                    }
                    dove.push_back(std::move(v));
                }
            }
        }
    }
}

std::vector<std::array<double, 2>> CalendarioAereo::in_volo(const std::string& missione, int giorno_anno, std::uint64_t seme, double militari) const {
    // gli stessi voli che `genera` metterebbe nel cielo di quel giorno (anche la coda di ieri e l'inizio di domani), senza toccare il calendario
    std::vector<VoloCalendario> voli;
    int code = 0;
    EventiCalendario e;
    e.copertura = true;
    for (const int quale : {-1, 0, 1}) genera_militari(giorno_anno + quale, quale, missioni_eventi_, SALE_EVENTI, seme, militari, e, voli, code);
    std::vector<std::array<double, 2>> r;
    for (const VoloCalendario& v : voli)
        if (v.missione == missione && v.t_contatto > v.t_stacco) r.push_back({v.t_stacco, v.t_contatto});
    std::sort(r.begin(), r.end());
    std::vector<std::array<double, 2>> fuse;
    for (const auto& q : r) {
        if (!fuse.empty() && q[0] <= fuse.back()[1]) fuse.back()[1] = std::max(fuse.back()[1], q[1]);
        else fuse.push_back(q);
    }
    return fuse;
}

std::uint64_t CalendarioAereo::impronta() const {
    std::uint64_t h = 1469598103934665603ull;
    const auto m = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    for (const VoloCalendario& v : voli_) {
        m(static_cast<std::uint64_t>(v.coda));
        m(static_cast<std::uint64_t>(v.tipo));
        m(static_cast<std::uint64_t>(v.codice_ssr));
        m(static_cast<std::uint64_t>(std::llround(v.t_partenza)));
        m(static_cast<std::uint64_t>(std::llround(v.t_arrivo)));
        for (const char c : v.nominativo) m(static_cast<unsigned char>(c));
    }
    return h;
}

}  // namespace prizrak
