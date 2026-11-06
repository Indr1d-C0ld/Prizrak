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
    p.velocita = std::hypot(ds, dz) / dt;
    p.vz = dz / dt;
    p.a_terra = (decolla && i == 0) || (atterra && i + 2 == punti.size());
    // l'assetto: la traiettoria e un po' di incidenza
    p.beccheggio = p.a_terra ? 0.0 : std::atan2(dz, std::max(ds, 1.0)) / G_RAD + 2.0;
    p.faro = p.z < 10000.0 * FT;
    return p;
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
    for (VoloCalendario& v : voli_)
        if (v.attivo(t) && v.nominativo == nominativo) return v.devia(t, gradi, durata_s);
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
            if (k.lontano) k.z = 100.0;   // oltre il bordo non c'è terreno: non conta, là sopra si è in quota
            c.aeroporti_.push_back(std::move(k));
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
    constexpr double FINALE_M = 18000.0, SALITA_DRITTA_M = 8000.0, CORSA_M = 1500.0;   // la corsa, in decollo e in atterraggio: STIMA
    v.decolla = !da.fissato, v.atterra = !a.fissato;
    const double pa = da.pista_deg * G_RAD, pf = a.pista_deg * G_RAD;
    strada.push_back({da.x, da.y});
    if (!da.fissato) strada.push_back({da.x + std::sin(pa) * SALITA_DRITTA_M, da.y + std::cos(pa) * SALITA_DRITTA_M});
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
    const double z_finale = a.fissato ? livello : std::min(z1 + (FINALE_M - CORSA_M) * std::tan(3.0 * G_RAD), livello);
    const double giu_lungo = a.fissato ? lunga : lunga - FINALE_M;   // dove comincia il finale
    const double corsa = da.fissato ? 0.0 : CORSA_M;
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
    const double d_cima = corsa + d_sale, inizio_giu = giu_lungo - d_giu, tocca = a.fissato ? lunga : lunga - CORSA_M;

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
    double t = v.t_partenza;
    for (std::size_t i = 0; i < stacchi.size(); ++i) {
        const P p = punto_a(stacchi[i]);
        if (i > 0) t += (stacchi[i] - stacchi[i - 1]) / v_a(0.5 * (stacchi[i] + stacchi[i - 1]));
        v.punti.push_back({t, p.x, p.y, quota_a(stacchi[i])});
    }
    v.t_arrivo = t;
}

void CalendarioAereo::genera(int giorno_anno, std::uint64_t seme, double scala) {
    giorno_ = giorno_anno, seme_ = seme, scala_ = scala;
    voli_.clear();
    code_ = 0;
    // Il giorno e i suoi vicini: chi è partito ieri sera vola ancora, e una missione può passare la mezzanotte
    std::vector<Coda> flotta;
    for (const int quale : {-1, 0, 1}) {
        genera_giorno(giorno_anno + quale, quale, flotta);
        for (Coda& c : flotta) c.pronto -= 86400.0;
    }
    std::sort(voli_.begin(), voli_.end(), [](const VoloCalendario& a, const VoloCalendario& b) { return a.t_partenza != b.t_partenza ? a.t_partenza < b.t_partenza : a.nominativo < b.nominativo; });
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
        Coda* scelta = nullptr;
        if (!da.fissato)
            for (Coda& c : flotta)
                if (c.dove == v.da && c.compagnia == s.compagnia && c.pronto <= partenza + ATTESA_MAX_S && std::find(s.tipi.begin(), s.tipi.end(), c.tipo) != s.tipi.end() && (!scelta || c.pronto < scelta->pronto)) scelta = &c;
        if (scelta) {
            // il ritardo si propaga: la parte che lo scalo non assorbe resta sul volo dopo
            ritardo = std::max(ritardo, scelta->pronto - partenza);
        } else {
            const int tipo = s.tipi[static_cast<std::size_t>(uniforme(r.h, 1) * static_cast<double>(s.tipi.size())) % s.tipi.size()];
            flotta.push_back({code_++, tipo, s.compagnia, v.da, 0.0});
            scelta = &flotta.back();
        }
        v.tipo = scelta->tipo;
        v.coda = scelta->id;
        v.ritardo_s = ritardo;
        v.transponder_guasto = uniforme(r.h, 8) < transponder_guasto_;
        v.noto_est = da.noto_est || aeroporti_[static_cast<std::size_t>(v.a)].noto_est;
        // STIMA: un blocco per compagnia e rotta, in ottale. Chi vola a vista dice 7000
        v.codice_ssr = s.genere == GenereVolo::generale ? 7000 : 2000 + 100 * static_cast<int>(uniforme(s.numero, v.da) * 5.0) * 2 + 10 * static_cast<int>(uniforme(r.h, 6) * 8.0) + static_cast<int>(uniforme(r.h, 7) * 8.0);
        v.t_partenza = partenza + ritardo;
        prepara_volo(v, s, r.contrario, r.h);
        scelta->dove = v.a;
        scelta->pronto = v.t_arrivo + tipi_[static_cast<std::size_t>(v.tipo)].scalo_s * (1.0 - assorbe_);
        if (quale != 0) {
            // ieri e domani contano solo per quel che tocca oggi
            if (quale < 0 && v.t_arrivo < 86400.0) continue;
            if (quale > 0 && v.t_partenza > 43200.0) continue;
            v.t_partenza += scarto, v.t_arrivo += scarto;
            for (auto& q : v.punti) q.t += scarto;
        }
        v.oggi = quale == 0;
        voli_.push_back(std::move(v));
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
