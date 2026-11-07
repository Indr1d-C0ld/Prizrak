#include "traffico_aereo.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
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
    if (const auto* a = radice["tipo"].as_array())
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
            tipo_di[k.id] = static_cast<int>(c.tipi_.size());
            c.tipi_.push_back(std::move(k));
        }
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
    return c;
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
            if (!v.attivo(t)) continue;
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

void CalendarioAereo::genera(int giorno_anno, std::uint64_t seme, double scala, double imprevisti, const SottoMinimi& sotto_minimi) {
    giorno_ = giorno_anno, seme_ = seme, scala_ = scala, imprevisti_x_ = imprevisti, sotto_minimi_ = sotto_minimi;
    voli_.clear();
    code_ = 0;
    separati_ = 0;
    // Il giorno e i suoi vicini: chi è partito ieri sera vola ancora, e una missione può passare la mezzanotte
    std::vector<Coda> flotta;
    for (const int quale : {-1, 0, 1}) {
        genera_giorno(giorno_anno + quale, quale, flotta);
        for (Coda& c : flotta) c.pronto -= 86400.0;
    }
    std::sort(voli_.begin(), voli_.end(), [](const VoloCalendario& a, const VoloCalendario& b) { return a.t_partenza != b.t_partenza ? a.t_partenza < b.t_partenza : a.nominativo < b.nominativo; });
    separa_livelli();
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
