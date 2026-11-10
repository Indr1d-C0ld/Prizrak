#include "radar_bordo.hpp"

#include <cmath>
#include <numbers>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;

std::uint64_t mescola(std::uint64_t z) {
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
// fra 0 e 1, dal seme, dal bersaglio e dal quadro: non dipende dall'ordine in cui si guardano i bersagli
double uniforme(std::uint64_t seme, int id, std::uint64_t quadro) {
    const std::uint64_t z = mescola(seme ^ (static_cast<std::uint64_t>(id + 7) * 0x9E3779B97F4A7C15ull) ^ mescola(quadro + 0x08000080ull));
    return static_cast<double>(z >> 11) / 9007199254740992.0;
}
// fra −1 e 1: l'errore di quella traccia finché vive
double scarto(std::uint64_t seme, int numero, std::uint64_t quale) { return uniforme(seme ^ 0x5CA270ull, numero, quale) * 2.0 - 1.0; }

double punto3(const std::array<double, 3>& a, const std::array<double, 3>& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
std::array<double, 3> versore_corpo(double az, double el) {
    const double ce = std::cos(el * G);
    return {ce * std::cos(az * G), ce * std::sin(az * G), -std::sin(el * G)};
}
double fra(double az1, double el1, double az2, double el2) {
    return std::acos(std::clamp(punto3(versore_corpo(az1, el1), versore_corpo(az2, el2)), -1.0, 1.0)) / G;
}
std::array<double, 3> nel_mondo(const PosaIrst& p, const std::array<double, 3>& c) {
    return {p.avanti[0] * c[0] + p.destra[0] * c[1] + p.giu[0] * c[2], p.avanti[1] * c[0] + p.destra[1] * c[1] + p.giu[1] * c[2],
            p.avanti[2] * c[0] + p.destra[2] * c[1] + p.giu[2] * c[2]};
}
void angoli(const PosaIrst& p, const std::array<double, 3>& d, double& az, double& el) {
    const double a = punto3(d, p.avanti), b = punto3(d, p.destra), c = punto3(d, p.giu);
    az = std::atan2(b, a) / G;
    el = std::asin(std::clamp(-c, -1.0, 1.0)) / G;
}
// 0.81 (D45): gli angoli della scansione stabilizzata: l'azimut dalla prua, in pianta, e l'elevazione dall'orizzonte. Col muso quasi verticale
// la prua non c'è: allora quelli dall'asse
void angoli_scansione(const PosaIrst& p, const std::array<double, 3>& d, bool stabilizzato, double& az, double& el) {
    const double no = std::hypot(p.avanti[0], p.avanti[1]);
    if (!stabilizzato || no < 0.2) {
        angoli(p, d, az, el);
        return;
    }
    const double prua = std::atan2(p.avanti[0], p.avanti[1]), verso_lui = std::atan2(d[0], d[1]);
    az = std::remainder(verso_lui - prua, 2.0 * std::numbers::pi) / G;
    el = std::asin(std::clamp(d[2], -1.0, 1.0)) / G;
}
bool verso(const PosaIrst& p, double x, double y, double z, std::array<double, 3>& d, double& r) {
    const double dx = x - p.pos[0], dy = y - p.pos[1], dz = z - p.pos[2];
    r = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (r < 1.0) return false;
    d = {dx / r, dy / r, dz / r};
    return true;
}
}  // namespace

const char* nome_modo_radar(ModoRadar m) { return m == ModoRadar::obz ? "ОБЗ" : "СНП"; }

const char* nome_stato_radar(StatoRadar s) {
    switch (s) {
        case StatoRadar::spento: return "SPENTO";
        case StatoRadar::riscalda: return "SI SCALDA";
        case StatoRadar::pronto: return "ГОТ";
        case StatoRadar::scoperta: return "SCOPERTA";
        case StatoRadar::aggancia: return "AGGANCIA";
        case StatoRadar::rnp: return "РНП";
    }
    return "";
}

const char* testo_motivo(MotivoRadar m) {
    switch (m) {
        case MotivoRadar::vede: return "VEDE";
        case MotivoRadar::fuori_campo: return "FUORI CAMPO";
        case MotivoRadar::terreno: return "TERRENO";
        case MotivoRadar::notch: return "TRAVERSO";
        case MotivoRadar::debole: return "DEBOLE";
    }
    return "";
}

DatiRadarBordo DatiRadarBordo::carica(const std::string& percorso) {
    DatiRadarBordo d;
    d.eq = DatiRadar::carica(percorso);
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error("radar di bordo: " + percorso + ": " + std::string(e.description()));
    }
    const auto an = t["antenna"];
    d.az_max_deg = an["az_max_deg"].value_or(d.az_max_deg);
    d.el_min_deg = an["el_min_deg"].value_or(d.el_min_deg);
    d.el_max_deg = an["el_max_deg"].value_or(d.el_max_deg);
    d.fascio_deg = an["fascio_deg"].value_or(d.fascio_deg);
    const auto sc = t["scansione"];
    if (const auto* a = sc["settori_deg"].as_array()) {
        const auto* nomi = sc["settori_nomi"].as_array();
        for (std::size_t i = 0; i < a->size(); ++i)
            d.settori.push_back({nomi && i < nomi->size() ? (*nomi)[i].value_or(std::string{}) : std::string{}, (*a)[i].value_or(50.0)});
    }
    if (d.settori.empty()) throw std::runtime_error("radar di bordo: " + percorso + ": nessun settore di scansione");
    for (const auto& s : d.settori)
        if (s.nome.empty() || s.az_deg <= 0.0) throw std::runtime_error("radar di bordo: " + percorso + ": settore senza nome o vuoto");
    d.settore_di_serie = std::clamp(static_cast<int>(sc["settore_di_serie"].value_or(1)), 0, static_cast<int>(d.settori.size()) - 1);
    if (const auto* a = sc["barre"].as_array()) {
        d.barre.clear();
        for (const auto& e : *a) d.barre.push_back(static_cast<int>(e.value_or(1)));
    }
    if (d.barre.empty()) throw std::runtime_error("radar di bordo: " + percorso + ": nessuna scelta di barre");
    for (const int b : d.barre)
        if (b < 1 || b > 8) throw std::runtime_error("radar di bordo: " + percorso + ": barre fuori da 1–8");
    d.barre_di_serie = std::clamp(static_cast<int>(sc["barre_di_serie"].value_or(2)), 0, static_cast<int>(d.barre.size()) - 1);
    d.passo_barra_deg = sc["passo_barra_deg"].value_or(d.passo_barra_deg);
    d.velocita_scansione_deg_s = sc["velocita_deg_s"].value_or(d.velocita_scansione_deg_s);
    d.inversione_s = sc["inversione_s"].value_or(d.inversione_s);
    const auto po = t["portata"];
    d.coda = po["coda"].value_or(d.coda);
    d.basso = po["basso"].value_or(d.basso);
    d.basso_da_deg = po["basso_da_deg"].value_or(d.basso_da_deg);
    d.basso_a_deg = po["basso_a_deg"].value_or(d.basso_a_deg);
    d.aggancio_frazione = po["aggancio_frazione"].value_or(d.aggancio_frazione);
    d.potenza_ridotta = po["potenza_ridotta"].value_or(d.potenza_ridotta);
    const auto tr = t["tracce"];
    d.tracce_max = tr["tracce_max"].value_or(d.tracce_max);
    d.echi_max = tr["echi_max"].value_or(d.echi_max);
    d.m = tr["apre_m"].value_or(d.m);
    d.n = tr["apre_n"].value_or(d.n);
    d.memoria_s = tr["memoria_s"].value_or(d.memoria_s);
    d.velocita_deg_s = tr["velocita_deg_s"].value_or(d.velocita_deg_s);
    d.precisione_m = tr["precisione_m"].value_or(d.precisione_m);
    d.precisione_ang_deg = tr["precisione_ang_deg"].value_or(d.precisione_ang_deg);
    d.scansione_m = tr["scansione_m"].value_or(d.scansione_m);
    d.scansione_ang_deg = tr["scansione_ang_deg"].value_or(d.scansione_ang_deg);
    d.classe_s = tr["classe_s"].value_or(d.classe_s);
    const auto te = t["tempi"];
    d.aggancio_s = te["aggancio_s"].value_or(d.aggancio_s);
    d.aggancio_traccia_s = te["aggancio_traccia_s"].value_or(d.aggancio_traccia_s);
    d.da_irst_s = te["da_irst_s"].value_or(d.da_irst_s);
    d.a_irst_s = te["a_irst_s"].value_or(d.a_irst_s);
    d.da_casco_s = te["da_casco_s"].value_or(d.da_casco_s);
    d.riscaldamento_s = te["riscaldamento_s"].value_or(d.riscaldamento_s);
    const auto vi = t["vicino"];
    d.vs_larghezza_deg = vi["vs_larghezza_deg"].value_or(d.vs_larghezza_deg);
    d.vs_el_min_deg = vi["vs_el_min_deg"].value_or(d.vs_el_min_deg);
    d.vs_el_max_deg = vi["vs_el_max_deg"].value_or(d.vs_el_max_deg);
    d.vs_aggancio_min_s = vi["vs_aggancio_min_s"].value_or(d.vs_aggancio_min_s);
    d.vs_aggancio_max_s = vi["vs_aggancio_max_s"].value_or(d.vs_aggancio_max_s);
    d.vs_ciclo_s = vi["vs_ciclo_s"].value_or(d.vs_ciclo_s);
    d.opt_raggio_deg = vi["opt_raggio_deg"].value_or(d.opt_raggio_deg);
    const auto em = t["emissione"];
    d.dietro_db = em["dietro_db"].value_or(d.dietro_db);
    d.perdite_db = em["perdite_db"].value_or(d.perdite_db);
    if (const auto* a = em["beryoza_tipi"].as_array())
        for (const auto& e : *a) d.beryoza_tipi.push_back(e.value_or(std::string{}));
    const auto gu = t["guasti"];
    d.mtbf_h = gu["mtbf_h"].value_or(d.mtbf_h);
    d.p_scheggia = gu["p_scheggia"].value_or(d.p_scheggia);
    d.guasto_portata = gu["portata_a_tratti"].value_or(d.guasto_portata);
    if (const auto* a = t["quadro"]["scale_km"].as_array(); a && a->size() == 3)
        for (std::size_t i = 0; i < 3; ++i) d.scale_km[i] = (*a)[i].value_or(d.scale_km[i]);
    if (d.aggancio_frazione <= 0.0 || d.aggancio_frazione > 1.0) throw std::runtime_error("radar di bordo: " + percorso + ": aggancio_frazione fuori da 0–1");
    if (d.coda <= 0.0 || d.coda > 1.0 || d.basso <= 0.0 || d.basso > 1.0) throw std::runtime_error("radar di bordo: " + percorso + ": coda o basso fuori da 0–1");
    if (d.velocita_scansione_deg_s <= 0.0 || d.passo_barra_deg <= 0.0 || d.fascio_deg <= 0.0) throw std::runtime_error("radar di bordo: " + percorso + ": scansione senza velocità, passo o fascio");
    if (d.m < 1 || d.n < d.m) throw std::runtime_error("radar di bordo: " + percorso + ": apre_m su apre_n senza senso");
    return d;
}

double DatiRadarBordo::portata_km(double sigma_m2, bool in_coda, double in_basso, bool ridotta, double k) const {
    const double fb = 1.0 + (basso - 1.0) * std::clamp(in_basso, 0.0, 1.0), fc = in_coda ? coda : 1.0;
    const double g = fb * fb * fb * fb * fc * fc * fc * fc * (ridotta ? potenza_ridotta : 1.0);
    const double snr = snr_richiesto_sw1(eq.pd_rif, eq.pfa) * k;
    return std::pow(eq.k_r() * sigma_m2 * g / snr, 0.25) / 1000.0;
}

double DatiRadarBordo::mezzo_settore(int settore) const {
    const SettoreRadar& s = settori[static_cast<std::size_t>(std::clamp(settore, 0, static_cast<int>(settori.size()) - 1))];
    return std::min(s.az_deg / 2.0, az_max_deg);
}

double DatiRadarBordo::quadro_s(int settore, int barre_i) const {
    return quante_barre(barre_i) * (2.0 * mezzo_settore(settore) / velocita_scansione_deg_s + inversione_s);
}

void RadarBordo::imposta(const DatiRadarBordo& d, std::uint64_t seme) {
    d_ = d, seme_ = seme;
    k_r_ = d_.eq.k_r();
    snr_rif_ = snr_richiesto_sw1(d_.eq.pd_rif, d_.eq.pfa);
    prossimo_ = 5001;
    caldo_s_ = 0.0, t_ = 0.0, quadri_ = 0;
    stato_ = StatoRadar::spento;
    azzera();
}

void RadarBordo::azzera() {
    tracce_.clear();
    agganciata_ = 0;
    fase_ = 0.0;
    richiesta_ = {};
    sosta_vs_.clear();
    ha_prima_ = false;
    esito_ = EsitoRadar::niente;
    settore_ora_ = {};
}

VistaRadar RadarBordo::vede(const PosaIrst& p, const std::array<double, 3>& vel, const BersaglioAria& b, const AmbienteIrst& a, const ComandoRadar& c) const {
    VistaRadar v;
    std::array<double, 3> d{};
    if (!verso(p, b.x, b.y, b.z, d, v.distanza_m)) return v;
    angoli(p, d, v.az, v.el);
    if (std::abs(v.az) > d_.az_max_deg || v.el > d_.el_max_deg || v.el < d_.el_min_deg) return v;
    v.sigma = b.sigma_m2;
    // la velocità del bersaglio lungo la linea di vista, rispetto al terreno (06 §3.4): positiva se si allontana
    const double vr = b.vx * d[0] + b.vy * d[1] + b.vz * d[2];
    v.in_coda = vr > 0.0;
    v.chiusura_m_s = -((b.vx - vel[0]) * d[0] + (b.vy - vel[1]) * d[1] + (b.vz - vel[2]) * d[2]);
    // guardando in basso il terreno sta dietro il bersaglio: la portata scende (02 §3.8)
    const double el_mondo = std::asin(std::clamp(d[2], -1.0, 1.0)) / G;
    v.in_basso = d_.basso_da_deg > d_.basso_a_deg ? std::clamp((d_.basso_da_deg - el_mondo) / (d_.basso_da_deg - d_.basso_a_deg), 0.0, 1.0) : (el_mondo < d_.basso_da_deg ? 1.0 : 0.0);
    if (a.terreno && !Radar::linea_di_vista(*a.terreno, p.pos[0], p.pos[1], p.pos[2], b.x, b.y, b.z)) {
        v.motivo = MotivoRadar::terreno;
        return v;
    }
    // la tacca Doppler: chi vola al traverso ha la velocità del terreno dietro di lui, e il filtro lo toglie
    if (d_.eq.elaborazione != Elaborazione::nessuna && std::abs(vr) < d_.eq.v_min) {
        v.motivo = MotivoRadar::notch;
        return v;
    }
    const double fb = 1.0 + (d_.basso - 1.0) * v.in_basso, fc = v.in_coda ? d_.coda : 1.0, fg = c.degradato ? d_.guasto_portata : 1.0;
    double g = fb * fb * fb * fb * fc * fc * fc * fc * fg * fg * fg * fg * (c.ridotta ? d_.potenza_ridotta : 1.0);
    if (a.pioggia) {
        // la pioggia lungo la linea, andata e ritorno (06 §2.5): ai due capi e a metà
        const auto mm = [&](double f) { return a.pioggia(p.pos[0] + (b.x - p.pos[0]) * f, p.pos[1] + (b.y - p.pos[1]) * f, p.pos[2] + (b.z - p.pos[2]) * f); };
        const double media = (mm(0.0) + 4.0 * mm(0.5) + mm(1.0)) / 6.0;
        if (media > 0.0) g *= std::pow(10.0, -2.0 * gamma_pioggia_db_km(d_.eq.f_ghz, media) * v.distanza_m / 1000.0 / 10.0);
    }
    const double r = v.distanza_m;
    v.snr = k_r_ * v.sigma * g / (r * r * r * r);
    v.rapporto = v.snr / snr_rif_;
    v.pd = pd_sw1(v.snr, d_.eq.pfa);
    v.motivo = v.rapporto >= 1.0 ? MotivoRadar::vede : MotivoRadar::debole;
    return v;
}

const TracciaBordo* RadarBordo::agganciata() const {
    if (agganciata_ == 0) return nullptr;
    for (const auto& t : tracce_)
        if (t.numero == agganciata_) return &t;
    return nullptr;
}

bool RadarBordo::chiedi_aggancio(double az, double el, double raggio_deg, double tra_s, double k_soglia) {
    if (!caldo() || stato_ == StatoRadar::spento || stato_ == StatoRadar::riscalda) return false;
    richiesta_ = {true, az, el, raggio_deg, std::max(tra_s, 0.0), k_soglia};
    return true;
}

bool RadarBordo::chiedi_aggancio_traccia(int numero, const PosaIrst& p) {
    for (const auto& t : tracce_)
        if (t.numero == numero) {
            // dove dovrebbe essere adesso: l'ultima battuta portata avanti con la sua velocità
            const double e = t.ha_velocita ? t.eta_s : 0.0;
            std::array<double, 3> d{};
            double r = 0, az = 0, el = 0;
            if (!verso(p, t.x + t.vx * e, t.y + t.vy * e, t.z, d, r)) return false;
            angoli(p, d, az, el);
            return chiedi_aggancio(az, el, d_.fascio_deg, d_.aggancio_traccia_s);
        }
    return false;
}

void RadarBordo::lascia() {
    if (agganciata_ != 0) std::erase_if(tracce_, [this](const TracciaBordo& t) { return t.numero == agganciata_; });
    agganciata_ = 0;
    richiesta_ = {};
    sosta_vs_.clear();
    ha_prima_ = false;
}

void RadarBordo::misura(TracciaBordo& t, const PosaIrst& p, const BersaglioAria& b, const VistaRadar& v, bool continua) {
    // l'errore dell'apparato, uno per traccia, fisso finché vive: in РНП ±10 m e un quarto di grado, nella scoperta la cella
    const double ea = continua ? d_.precisione_ang_deg : d_.scansione_ang_deg, em = continua ? d_.precisione_m : d_.scansione_m;
    t.az = v.az + ea * scarto(seme_, t.numero, 1), t.el = v.el + ea * scarto(seme_, t.numero, 2);
    t.dir = nel_mondo(p, versore_corpo(t.az, t.el));
    t.distanza_m = std::max(v.distanza_m + em * scarto(seme_, t.numero, 3), 1.0);
    const double x = p.pos[0] + t.dir[0] * t.distanza_m, y = p.pos[1] + t.dir[1] * t.distanza_m, z = p.pos[2] + t.dir[2] * t.distanza_m;
    if (continua) {
        t.vx = b.vx, t.vy = b.vy, t.ha_velocita = true;   // in inseguimento continuo la velocità si misura
    } else if (t.t_misura > 0.0 && t_ - t.t_misura > 0.2) {
        t.vx = (x - t.x) / (t_ - t.t_misura), t.vy = (y - t.y) / (t_ - t.t_misura), t.ha_velocita = true;   // nella scansione: da due battute
    }
    t.x = x, t.y = y, t.z = z;
    t.chiusura_m_s = v.chiusura_m_s;
    t.rapporto = v.rapporto;
    t.eta_s = 0.0;
    t.t_misura = t_;
    t.vero = b.id;
}

double RadarBordo::pericolo(const TracciaBordo& t) const {
    // «il più pericoloso» [M]: chi arriva prima; chi non si avvicina viene dopo, per distanza (la legge è STIMA)
    return t.chiusura_m_s > 1.0 ? t.distanza_m / t.chiusura_m_s : 1e6 + t.distanza_m;
}

void RadarBordo::battuta(const PosaIrst& p, const BersaglioAria& b, const VistaRadar& v, const ComandoRadar& c) {
    std::size_t i = tracce_.size();
    for (std::size_t k = 0; k < tracce_.size(); ++k)
        if (tracce_[k].vero == b.id) i = k;
    if (i < tracce_.size() && tracce_[i].numero == agganciata_) return;
    if (i == tracce_.size()) {
        if (static_cast<int>(tracce_.size()) >= d_.echi_max + d_.tracce_max) return;
        TracciaBordo n;
        n.numero = prossimo_++;
        n.stato = StatoTraccia::cerca;
        tracce_.push_back(n);
    }
    TracciaBordo& t = tracce_[i];
    misura(t, p, b, v, false);
    t.vista_nel_quadro = true;
    t.esiti.push_back(true);
    while (static_cast<int>(t.esiti.size()) > d_.n) t.esiti.pop_front();
    const int colpi = static_cast<int>(std::count(t.esiti.begin(), t.esiti.end(), true));
    t.qualita = static_cast<double>(colpi) / d_.n;
    if (c.modo == ModoRadar::obz) {
        t.stato = StatoTraccia::cerca;
        return;
    }
    // СНП: la traccia si apre con M battute su N; ce ne stanno dieci, le più pericolose
    if (t.stato == StatoTraccia::memoria) t.stato = StatoTraccia::insegue;
    if (t.stato == StatoTraccia::insegue || colpi < d_.m) return;
    TracciaBordo* ultima = nullptr;
    int aperte = 0;
    for (auto& q : tracce_)
        if (q.stato == StatoTraccia::insegue || q.stato == StatoTraccia::memoria) {
            ++aperte;
            if (!ultima || pericolo(q) > pericolo(*ultima)) ultima = &q;
        }
    if (aperte < d_.tracce_max) {
        t.stato = StatoTraccia::insegue;
    } else if (ultima && pericolo(t) < pericolo(*ultima)) {
        ultima->stato = StatoTraccia::cerca;
        t.stato = StatoTraccia::insegue;
    }
}

void RadarBordo::fine_quadro(const ComandoRadar& c) {
    for (auto& t : tracce_) {
        if (t.numero == agganciata_) continue;
        if (!t.vista_nel_quadro) {
            t.esiti.push_back(false);
            while (static_cast<int>(t.esiti.size()) > d_.n) t.esiti.pop_front();
            t.qualita = static_cast<double>(std::count(t.esiti.begin(), t.esiti.end(), true)) / d_.n;
            if (t.stato == StatoTraccia::insegue && c.modo == ModoRadar::snp) t.stato = StatoTraccia::memoria;
            else if (t.stato != StatoTraccia::memoria && c.modo == ModoRadar::obz) t.stato = StatoTraccia::perso;   // in ОБЗ un'eco dura un quadro
            if (std::none_of(t.esiti.begin(), t.esiti.end(), [](bool b) { return b; })) t.stato = StatoTraccia::perso;
        }
        if (c.modo == ModoRadar::obz && t.stato != StatoTraccia::perso) t.stato = StatoTraccia::cerca;
        t.vista_nel_quadro = false;
    }
    std::erase_if(tracce_, [this](const TracciaBordo& t) { return t.numero != agganciata_ && t.stato == StatoTraccia::perso; });
    ++quadri_;
}

void RadarBordo::aggancia(const PosaIrst& p, const BersaglioAria& b, const VistaRadar& v) {
    // un bersaglio solo: gli altri si perdono [M]. Se era già una traccia tiene il suo numero
    TracciaBordo t;
    for (const auto& q : tracce_)
        if (q.vero == b.id) t = q;
    if (t.numero == 0) t.numero = prossimo_++;
    t.stato = StatoTraccia::agganciato;
    t.qualita = 1.0;
    misura(t, p, b, v, true);
    tracce_.assign(1, t);
    agganciata_ = t.numero;
    az_prima_ = v.az, el_prima_ = v.el, ha_prima_ = true;
    richiesta_ = {};
    sosta_vs_.clear();
    esito_ = EsitoRadar::agganciato;
    stato_ = StatoRadar::rnp;
}

void RadarBordo::passo_agganciata(double dt, const PosaIrst& p, const std::array<double, 3>& vel, const ComandoRadar& c, const std::vector<BersaglioAria>& bersagli, const AmbienteIrst& a) {
    auto it = std::find_if(tracce_.begin(), tracce_.end(), [this](const TracciaBordo& t) { return t.numero == agganciata_; });
    if (it == tracce_.end()) {
        agganciata_ = 0;
        return;
    }
    TracciaBordo& t = *it;
    const BersaglioAria* b = nullptr;
    for (const auto& q : bersagli)
        if (q.id == t.vero) b = &q;
    bool tiene = false;
    if (b) {
        const VistaRadar v = vede(p, vel, *b, a, c);
        const bool nel_campo = v.motivo != MotivoRadar::fuori_campo;
        const double corsa = ha_prima_ && nel_campo && dt > 0.0 ? fra(az_prima_, el_prima_, v.az, v.el) / dt : 0.0;
        az_prima_ = v.az, el_prima_ = v.el, ha_prima_ = nel_campo;
        tiene = v.vede() && corsa <= d_.velocita_deg_s;
        // dalla memoria si riprende solo se è ancora vicino a dove lo si teneva (STIMA: un fascio)
        if (tiene && t.stato == StatoTraccia::memoria) {
            double az = 0, el = 0;
            angoli(p, t.dir, az, el);
            tiene = fra(az, el, v.az, v.el) <= d_.fascio_deg;
        }
        if (tiene) {
            t.stato = StatoTraccia::agganciato;
            t.qualita = std::clamp(v.rapporto / d_.soglia_aggancio(), 0.3, 1.0);
            misura(t, p, *b, v, true);
        }
    }
    if (tiene) return;
    if (t.stato != StatoTraccia::memoria) t.stato = StatoTraccia::memoria, t.eta_s = 0.0;
    t.eta_s += dt;
    t.qualita = 0.5 * std::clamp(1.0 - t.eta_s / d_.memoria_s, 0.0, 1.0);
    if (t.eta_s > d_.memoria_s) {
        tracce_.erase(it);
        agganciata_ = 0;
        ha_prima_ = false;
        esito_ = EsitoRadar::perso;
    }
}

void RadarBordo::passo(double dt, const PosaIrst& p, const std::array<double, 3>& vel, const ComandoRadar& c, const std::vector<BersaglioAria>& bersagli, const AmbienteIrst& a) {
    t_ += dt;
    if (!c.alimentato || c.leva == 0) {
        if (stato_ != StatoRadar::spento) {
            const bool teneva = agganciata_ != 0;
            azzera();
            if (teneva) esito_ = EsitoRadar::perso;
        }
        caldo_s_ = 0.0;
        stato_ = StatoRadar::spento;
        return;
    }
    if (caldo_s_ < d_.riscaldamento_s) {
        caldo_s_ += dt;
        stato_ = StatoRadar::riscalda;
        return;
    }
    if (agganciata_ != 0) {
        stato_ = StatoRadar::rnp;
        passo_agganciata(dt, p, vel, c, bersagli, a);
        return;
    }
    // un aggancio chiesto: l'antenna va sul punto, e allo scadere prende il bersaglio più vicino alla direzione chiesta fra quelli abbastanza forti
    if (richiesta_.attiva) {
        stato_ = StatoRadar::aggancia;
        if ((richiesta_.tra_s -= dt) > 0.0) return;
        const BersaglioAria* meglio = nullptr;
        VistaRadar v_meglio;
        double d_meglio = richiesta_.raggio;
        for (const auto& b : bersagli) {
            const VistaRadar v = vede(p, vel, b, a, c);
            if (!v.vede() || v.rapporto < d_.soglia_aggancio() * richiesta_.k) continue;
            const double d = fra(richiesta_.az, richiesta_.el, v.az, v.el);
            if (d <= d_meglio && (!meglio || d < d_meglio - 1e-9)) meglio = &b, v_meglio = v, d_meglio = d;
        }
        richiesta_ = {};
        if (meglio) {
            aggancia(p, *meglio, v_meglio);
            return;
        }
        esito_ = EsitoRadar::nessun_bersaglio;
    }
    if (c.leva == 1) {
        // ГОТ: caldo e zitto. Non cerca: aspetta che gli si dica dove agganciare
        if (!tracce_.empty()) tracce_.clear();
        fase_ = 0.0;
        settore_ora_ = {};
        sosta_vs_.clear();
        stato_ = StatoRadar::pronto;
        return;
    }
    stato_ = StatoRadar::scoperta;
    for (auto& t : tracce_) t.eta_s += dt;

    if (c.vs) {
        // ВС (33 §3.3): la fascia verticale davanti all'aereo; chi ci resta abbastanza a lungo viene agganciato da solo
        if (!tracce_.empty()) tracce_.clear();
        fase_ = 0.0;
        const double mezza = d_.vs_larghezza_deg / 2.0, e0 = std::max(d_.vs_el_min_deg, d_.el_min_deg), e1 = std::min(d_.vs_el_max_deg, d_.el_max_deg);
        settore_ora_ = {-mezza, mezza, e0, e1};
        std::map<int, double> sosta;
        const double soglia = d_.soglia_aggancio();
        for (const auto& b : bersagli) {
            const VistaRadar v = vede(p, vel, b, a, c);
            if (!v.vede() || std::abs(v.az) > mezza || v.el < e0 || v.el > e1 || v.rapporto < soglia) continue;
            const auto prima = sosta_vs_.find(b.id);
            const double da = (prima == sosta_vs_.end() ? 0.0 : prima->second) + dt;
            const double forte = std::clamp(std::log(v.rapporto / soglia) / std::log(4.0), 0.0, 1.0);
            if (da >= d_.vs_aggancio_max_s - (d_.vs_aggancio_max_s - d_.vs_aggancio_min_s) * forte) {
                aggancia(p, b, v);
                return;
            }
            sosta[b.id] = da;
        }
        sosta_vs_ = std::move(sosta);
        return;
    }
    sosta_vs_.clear();

    // il settore, tutto dentro i limiti dell'antenna; le barre una sopra l'altra attorno al centro
    const int nb = d_.quante_barre(c.barre);
    const double mezza = d_.mezzo_settore(c.settore), alto = (nb - 1) * d_.passo_barra_deg + d_.fascio_deg;
    const double caz = std::clamp(c.centro_az, -d_.az_max_deg + mezza, d_.az_max_deg - mezza);
    const double cel = std::clamp(c.centro_el, d_.el_min_deg + alto / 2.0, d_.el_max_deg - alto / 2.0);
    const std::array<double, 4> f{caz - mezza, caz + mezza, cel - alto / 2.0, cel + alto / 2.0};
    if (f != settore_ora_ && settore_ora_ != std::array<double, 4>{}) fase_ = 0.0;   // settore cambiato: il quadro ricomincia
    settore_ora_ = f;
    stab_ = c.stabilizzato;
    const double dopo = fase_ + dt / d_.quadro_s(c.settore, c.barre);
    const auto giro = [&](double da, double a_fase) {
        for (const auto& b : bersagli) {
            std::array<double, 3> d{};
            double r = 0, az = 0, el = 0;
            if (!verso(p, b.x, b.y, b.z, d, r)) continue;
            angoli_scansione(p, d, c.stabilizzato, az, el);   // 0.81: dall'orizzonte e dalla prua, se stabilizzato
            if (az < f[0] || az > f[1] || el < f[2] || el > f[3]) continue;
            // il fascio va avanti e indietro, una barra per corsa, dal basso in alto
            const int k = std::clamp(static_cast<int>((el - f[2]) / alto * nb), 0, nb - 1);
            double q = (az - f[0]) / (f[1] - f[0]);
            if (k % 2 == 1) q = 1.0 - q;
            const double ph = (k + q) / nb;
            if (ph <= da || ph > a_fase) continue;
            const VistaRadar v = vede(p, vel, b, a, c);
            if (v.motivo != MotivoRadar::vede && v.motivo != MotivoRadar::debole) continue;
            if (uniforme(seme_, b.id, quadri_) < v.pd) battuta(p, b, v, c);
        }
    };
    giro(fase_ <= 0.0 ? -1.0 : fase_, std::min(dopo, 1.0));
    if (dopo >= 1.0) {
        fine_quadro(c);
        fase_ = dopo - 1.0;
        giro(-1.0, fase_);
    } else {
        fase_ = dopo;
    }
}

double RadarBordo::guadagno_verso(const PosaIrst& p, double x, double y, double z) const {
    std::array<double, 3> d{};
    double r = 0, az = 0, el = 0;
    const double g = d_.eq.guadagno_dbi;
    if (!verso(p, x, y, z, d, r)) return g;
    if (punto3(d, p.avanti) < 0.0) return g + d_.dietro_db;
    angoli(p, d, az, el);
    bool lobo = false;
    if (stato_ == StatoRadar::rnp) {
        if (const TracciaBordo* t = agganciata()) lobo = std::acos(std::clamp(punto3(d, t->dir), -1.0, 1.0)) / G <= d_.fascio_deg;
    } else if (stato_ == StatoRadar::aggancia) {
        lobo = fra(richiesta_.az, richiesta_.el, az, el) <= richiesta_.raggio + d_.fascio_deg;
    } else if (stato_ == StatoRadar::scoperta) {
        const double m = d_.fascio_deg / 2.0;
        if (stab_) angoli_scansione(p, d, true, az, el);
        lobo = az >= settore_ora_[0] - m && az <= settore_ora_[1] + m && el >= settore_ora_[2] - m && el <= settore_ora_[3] + m;
    }
    return lobo ? g : g + d_.eq.lobi_laterali_db;
}

std::uint64_t RadarBordo::impronta() const {
    std::uint64_t h = 1469598103934665603ull;
    const auto mix = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    mix(quadri_), mix(static_cast<std::uint64_t>(stato_)), mix(static_cast<std::uint64_t>(agganciata_));
    for (const auto& t : tracce_) {
        mix(static_cast<std::uint64_t>(t.numero)), mix(static_cast<std::uint64_t>(t.vero + 100000)), mix(static_cast<std::uint64_t>(t.stato));
        mix(static_cast<std::uint64_t>(std::llround(t.distanza_m * 100.0)));
    }
    return h;
}

}  // namespace prizrak
