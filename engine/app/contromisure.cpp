// Le contromisure (nodo 83, regola contromisure_083): vedi contromisure.hpp.

#include "contromisure.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nucleo/terreno.hpp"
#include "nucleo/volo.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr double G0 = 9.80665;
using V3 = std::array<double, 3>;

double punto(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
double norma(const V3& a) { return std::sqrt(punto(a, a)); }
V3 versore(const V3& a) {
    const double n = std::max(norma(a), 1e-9);
    return {a[0] / n, a[1] / n, a[2] / n};
}
double angolo_deg(const V3& a, const V3& b) { return std::acos(std::clamp(punto(a, b), -1.0, 1.0)) / G; }

double uniforme(std::uint64_t seme, std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = seme ^ (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

std::vector<double> numeri(const toml::node_view<const toml::node>& n) {
    std::vector<double> v;
    if (const auto* a = n.as_array())
        for (const auto& e : *a) v.push_back(e.value_or(0.0));
    return v;
}
}  // namespace

const DatiDifesaRadar* DatiDisturbatore::difesa(const std::string& nome_radar) const {
    for (const auto& r : radar)
        if (r.radar == nome_radar) return &r;
    return nullptr;
}
bool DatiDisturbatore::hoj(const std::string& arma) const { return std::find(home_on_jam.begin(), home_on_jam.end(), arma) != home_on_jam.end(); }

int DatiContromisure::tipo_bengala(const std::string& id) const {
    for (std::size_t i = 0; i < bengala.size(); ++i)
        if (bengala[i].id == id) return static_cast<int>(i);
    return -1;
}
int DatiContromisure::tipo_chaff(const std::string& id) const {
    for (std::size_t i = 0; i < chaff.size(); ++i)
        if (chaff[i].id == id) return static_cast<int>(i);
    return -1;
}
const DatiClasseCercatore* DatiContromisure::cercatore(const std::string& arma) const {
    for (const auto& c : cercatori)
        if (c.arma == arma) return &c;
    return nullptr;
}
const DatiCaricoCM* DatiContromisure::carico(const std::string& tipo) const {
    for (const auto& c : carichi)
        if (c.tipo == tipo) return &c;
    return nullptr;
}

DatiContromisure DatiContromisure::carica(const std::string& p) {
    toml::table tt;
    try {
        tt = toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(p + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    const toml::table& t = tt;
    DatiContromisure d;
    if (const auto* a = t["bengala"].as_array())
        for (const auto& n : *a)
            if (const auto* q = n.as_table()) {
                DatiBengala b;
                b.id = (*q)["id"].value_or(std::string{});
                b.nome = (*q)["nome"].value_or(b.id);
                b.massa_g = (*q)["massa_g"].value_or(b.massa_g);
                b.composizione_g = (*q)["composizione_g"].value_or(b.composizione_g);
                b.durata_s = (*q)["durata_s"].value_or(b.durata_s);
                b.intensita_w_sr = (*q)["intensita_w_sr"].value_or(b.intensita_w_sr);
                b.salita_s = (*q)["salita_s"].value_or(b.salita_s);
                b.espulsione_m_s = (*q)["espulsione_m_s"].value_or(b.espulsione_m_s);
                b.cd_area_m2 = (*q)["cd_area_m2"].value_or(b.cd_area_m2);
                b.quota_max_m = (*q)["quota_max_m"].value_or(b.quota_max_m);
                if (b.id.empty() || !(b.durata_s > 0.0) || !(b.massa_g > b.composizione_g) || !(b.composizione_g > 0.0) || !(b.intensita_w_sr > 0.0) || !(b.cd_area_m2 > 0.0) || !(b.salita_s > 0.0))
                    throw std::runtime_error(p + ": [[bengala]] " + b.id + ": id, durata, masse, intensità, salita e Cd·A devono essere positivi, e la massa più della composizione");
                d.bengala.push_back(std::move(b));
            }
    if (const auto* a = t["chaff"].as_array())
        for (const auto& n : *a)
            if (const auto* q = n.as_table()) {
                DatiNube c;
                c.id = (*q)["id"].value_or(std::string{});
                c.nome = (*q)["nome"].value_or(c.id);
                c.f_ghz = numeri((*q)["f_ghz"]);
                c.sigma_m2 = numeri((*q)["sigma_m2"]);
                c.fioritura_s = (*q)["fioritura_s"].value_or(c.fioritura_s);
                c.tau_s = (*q)["tau_s"].value_or(c.tau_s);
                c.caduta_m_s = (*q)["caduta_m_s"].value_or(c.caduta_m_s);
                c.dispersione_s = (*q)["dispersione_s"].value_or(c.dispersione_s);
                c.fine_s = (*q)["fine_s"].value_or(c.fine_s);
                if (c.id.empty() || c.f_ghz.empty() || c.f_ghz.size() != c.sigma_m2.size() || !std::is_sorted(c.f_ghz.begin(), c.f_ghz.end()) || !(c.tau_s > 0.0) || !(c.fioritura_s > 0.0) || !(c.dispersione_s > 0.0) ||
                    std::any_of(c.sigma_m2.begin(), c.sigma_m2.end(), [](double s) { return !(s > 0.0); }))
                    throw std::runtime_error(p + ": [[chaff]] " + c.id + ": servono le bande in ordine con un'eco positiva per banda, e tempi positivi");
                c.firma = FirmaRadar::per_bande(c.f_ghz, c.sigma_m2);
                d.chaff.push_back(std::move(c));
            }
    if (d.bengala.empty() || d.chaff.empty()) throw std::runtime_error(p + ": servono almeno un [[bengala]] e un [[chaff]]");
    const auto bv = t["bengala_visto"];
    d.visto_notte_m = bv["notte_m"].value_or(d.visto_notte_m);
    d.visto_giorno_m = bv["giorno_m"].value_or(d.visto_giorno_m);
    d.quota_incendio_m = bv["quota_incendio_m"].value_or(d.quota_incendio_m);
    d.quota_fattore = bv["quota_fattore"].value_or(d.quota_fattore);
    if (const auto v = numeri(t["classe"]["vantaggio"]); v.size() == 3) d.vantaggio = {v[0], v[1], v[2]};
    for (const double v : d.vantaggio)
        if (!(v > 0.0)) throw std::runtime_error(p + ": [classe] vantaggio: tre numeri positivi");
    if (const auto* a = t["cercatore"].as_array())
        for (const auto& n : *a)
            if (const auto* q = n.as_table()) {
                DatiClasseCercatore c;
                c.arma = (*q)["arma"].value_or(std::string{});
                c.classe = static_cast<int>((*q)["classe"].value_or(2));
                c.p_rifiuto = (*q)["p_rifiuto"].value_or(0.0);
                if (c.arma.empty() || c.classe < 1 || c.classe > 3 || c.p_rifiuto < 0.0 || c.p_rifiuto > 1.0) throw std::runtime_error(p + ": [[cercatore]] " + c.arma + ": classe 1, 2 o 3; p_rifiuto fra 0 e 1");
                d.cercatori.push_back(std::move(c));
            }
    const auto di = t["disturbatore"];
    DatiDisturbatore& j = d.disturbatore;
    j.nome = di["nome"].value_or(j.nome);
    j.f_min_ghz = di["f_min_ghz"].value_or(j.f_min_ghz);
    j.f_max_ghz = di["f_max_ghz"].value_or(j.f_max_ghz);
    j.erp_w = di["erp_w"].value_or(j.erp_w);
    j.riscaldamento_s = di["riscaldamento_s"].value_or(j.riscaldamento_s);
    j.trascina_s = di["trascina_s"].value_or(j.trascina_s);
    j.riprova_s = di["riprova_s"].value_or(j.riprova_s);
    j.larghezza_db = di["larghezza_db"].value_or(j.larghezza_db);
    j.js_cattura_db = di["js_cattura_db"].value_or(j.js_cattura_db);
    if (const auto v = numeri(di["riacquisizione_s"]); v.size() == 2) j.riacquisizione_s = {v[0], v[1]};
    if (const auto* a = di["home_on_jam"].as_array())
        for (const auto& e : *a) j.home_on_jam.push_back(e.value_or(std::string{}));
    if (const auto* a = di["radar"].as_array())
        for (const auto& n : *a)
            if (const auto* q = n.as_table()) {
                DatiDifesaRadar r;
                r.radar = (*q)["radar"].value_or(std::string{});
                r.js_cattura_db = (*q)["js_cattura_db"].value_or(j.js_cattura_db);
                r.riacquisizione_s = j.riacquisizione_s;
                if (const auto v = numeri((*q)["riacquisizione_s"]); v.size() == 2) r.riacquisizione_s = {v[0], v[1]};
                if (r.radar.empty()) throw std::runtime_error(p + ": un [[disturbatore.radar]] senza nome");
                j.radar.push_back(std::move(r));
            }
    if (!(j.erp_w > 0.0) || !(j.f_max_ghz > j.f_min_ghz) || !(j.larghezza_db > 0.0) || !(j.trascina_s > 0.0) || !(j.riprova_s > 0.0)) throw std::runtime_error(p + ": [disturbatore] fuori campo");
    const auto av = t["avvisatore"];
    d.avvisatore.nome = av["nome"].value_or(d.avvisatore.nome);
    d.avvisatore.portata_m = av["portata_m"].value_or(d.avvisatore.portata_m);
    d.avvisatore.coda_deg = av["coda_deg"].value_or(d.avvisatore.coda_deg);
    d.avvisatore.el_min_deg = av["el_min_deg"].value_or(d.avvisatore.el_min_deg);
    d.avvisatore.ritardo_s = av["ritardo_s"].value_or(d.avvisatore.ritardo_s);
    d.avvisatore.tiene_s = av["tiene_s"].value_or(d.avvisatore.tiene_s);
    d.avvisatore.bengala_falsi = av["bengala_falsi"].value_or(d.avvisatore.bengala_falsi);
    if (const auto* a = t["programma"].as_array())
        for (const auto& n : *a)
            if (const auto* q = n.as_table()) {
                DatiProgramma g;
                g.salve = static_cast<int>((*q)["salve"].value_or(1));
                g.intervallo_s = (*q)["intervallo_s"].value_or(0.0);
                if (g.salve < 1 || g.intervallo_s < 0.0) throw std::runtime_error(p + ": [[programma]]: almeno una salva, intervallo non negativo");
                d.programmi.push_back(g);
            }
    if (d.programmi.empty()) d.programmi.push_back({});
    d.fra_cartucce_s = t["lancio"]["fra_cartucce_s"].value_or(d.fra_cartucce_s);
    d.automatico = t["lancio"]["automatico"].value_or(d.automatico);
    if (const auto* a = t["carico"].as_array())
        for (const auto& n : *a)
            if (const auto* q = n.as_table()) {
                DatiCaricoCM c;
                c.tipo = (*q)["tipo"].value_or(std::string{});
                c.bengala = (*q)["bengala"].value_or(std::string{});
                c.chaff = (*q)["chaff"].value_or(std::string{});
                c.n_bengala = static_cast<int>((*q)["n_bengala"].value_or(0));
                c.n_chaff = static_cast<int>((*q)["n_chaff"].value_or(0));
                if (c.tipo.empty() || (c.n_bengala > 0 && d.tipo_bengala(c.bengala) < 0) || (c.n_chaff > 0 && d.tipo_chaff(c.chaff) < 0)) throw std::runtime_error(p + ": [[carico]] " + c.tipo + ": bengala o chaff che non ci sono");
                d.carichi.push_back(std::move(c));
            }
    d.caccia_fra_lanci_s = t["caccia"]["fra_lanci_s"].value_or(d.caccia_fra_lanci_s);
    d.caccia_entro_m = t["caccia"]["entro_m"].value_or(d.caccia_entro_m);
    d.v_guida_min_mach = t["guida"]["v_min_mach"].value_or(d.v_guida_min_mach);
    d.jarrett_kg = t["soffio"]["jarrett_kg"].value_or(d.jarrett_kg);
    return d;
}

double distanza_soffio_jarrett(double d_m, double W_kg, double jarrett_kg) {
    if (!(W_kg > 0.0) || !(jarrett_kg > 0.0)) return d_m;
    const double q = jarrett_kg / W_kg;
    return d_m * std::pow(1.0 + q * q, 1.0 / 6.0);
}

const char* nome_stato(StatoDisturbo s) {
    switch (s) {
        case StatoDisturbo::spento: return "SPENTO";
        case StatoDisturbo::riscalda: return "SI SCALDA";
        case StatoDisturbo::attesa: return "PRONTO";
        default: return "EMETTE";
    }
}

void Contromisure::imposta(const DatiContromisure& d, std::uint64_t seme) {
    *this = {};
    d_ = d, seme_ = seme;
}

double Contromisure::caso(std::uint64_t a, std::uint64_t b) const { return uniforme(seme_, 0x83C0000000ull + a, b); }

int Contromisure::lancia_bengala(int tipo, int di_chi, const V3& pos, const V3& vel, const V3& lato, double sul_suolo) {
    if (tipo < 0 || tipo >= static_cast<int>(d_.bengala.size())) return 0;
    const DatiBengala& d = d_.bengala[static_cast<std::size_t>(tipo)];
    ++n_bengala_;
    if (pos[2] > d.quota_max_m) return 0;   // sopra la sua quota non si accende: la cartuccia è spesa lo stesso
    BengalaCM b;
    b.id = n_bengala_, b.di_chi = di_chi, b.tipo = tipo;
    b.x = pos[0], b.y = pos[1], b.z = pos[2];
    b.vx = vel[0] + lato[0] * d.espulsione_m_s, b.vy = vel[1] + lato[1] * d.espulsione_m_s, b.vz = vel[2] + lato[2] * d.espulsione_m_s;
    b.sul_suolo_al_lancio = sul_suolo;
    bengala_.push_back(b);
    return b.id;
}

int Contromisure::lancia_chaff(int tipo, int di_chi, const V3& pos, const V3& vel) {
    if (tipo < 0 || tipo >= static_cast<int>(d_.chaff.size())) return 0;
    ++n_nubi_;
    NubeCM n;
    n.id = n_nubi_, n.di_chi = di_chi, n.tipo = tipo;
    n.x = pos[0], n.y = pos[1], n.z = pos[2], n.vx = vel[0], n.vy = vel[1], n.vz = vel[2];
    nubi_.push_back(n);
    return n.id;
}

void Contromisure::passo(double dt, const Terreno* terreno, const Vento& vento) {
    for (BengalaCM& b : bengala_) {
        const DatiBengala& d = d_.bengala[static_cast<std::size_t>(b.tipo)];
        // corpo tozzo che brucia: la massa cala, la resistenza lo ferma in un secondo o due, poi cade (31 §6.2)
        const double massa = (d.massa_g - d.composizione_g * std::min(b.t / d.durata_s, 1.0)) / 1000.0;
        const double v = std::sqrt(b.vx * b.vx + b.vy * b.vy + b.vz * b.vz);
        const double k = std::min(0.5 * isa(b.z).rho * d.cd_area_m2 * v / massa * dt, 0.9);
        b.vx -= k * b.vx, b.vy -= k * b.vy, b.vz -= k * b.vz;
        b.vz -= G0 * dt;
        b.x += b.vx * dt, b.y += b.vy * dt, b.z += b.vz * dt;
        b.t += dt;
    }
    for (std::size_t i = 0; i < bengala_.size();) {
        const BengalaCM& b = bengala_[i];
        const DatiBengala& d = d_.bengala[static_cast<std::size_t>(b.tipo)];
        const bool a_terra = terreno && b.z <= terreno->quota(b.x, b.y);
        if (a_terra || b.t >= d.durata_s) {
            eventi_.push_back({a_terra && b.t < d.durata_s ? TipoEventoCM::bengala_a_terra : TipoEventoCM::bengala_spento, b.id, b.di_chi, b.x, b.y, b.z});
            bengala_.erase(bengala_.begin() + static_cast<std::ptrdiff_t>(i));
        } else ++i;
    }
    for (NubeCM& n : nubi_) {
        const DatiNube& d = d_.chaff[static_cast<std::size_t>(n.tipo)];
        const std::array<double, 2> w = vento ? vento(n.x, n.y, n.z) : std::array<double, 2>{0.0, 0.0};
        const double a = 1.0 - std::exp(-dt / d.tau_s);
        n.vx += (w[0] - n.vx) * a, n.vy += (w[1] - n.vy) * a, n.vz += (-d.caduta_m_s - n.vz) * a;
        n.x += n.vx * dt, n.y += n.vy * dt, n.z += n.vz * dt;
        n.t += dt;
    }
    for (std::size_t i = 0; i < nubi_.size();) {
        const NubeCM& n = nubi_[i];
        const DatiNube& d = d_.chaff[static_cast<std::size_t>(n.tipo)];
        if (n.t >= d.fine_s || (terreno && n.z <= terreno->quota(n.x, n.y))) {
            eventi_.push_back({TipoEventoCM::nube_finita, n.id, n.di_chi, n.x, n.y, n.z});
            nubi_.erase(nubi_.begin() + static_cast<std::ptrdiff_t>(i));
        } else ++i;
    }
}

double Contromisure::intensita(const BengalaCM& b) const {
    const DatiBengala& d = d_.bengala[static_cast<std::size_t>(b.tipo)];
    if (b.t >= d.durata_s) return 0.0;
    return d.intensita_w_sr * std::min(b.t / d.salita_s, 1.0) * (1.0 - d_.quota_fattore * std::clamp(b.z / 12000.0, 0.0, 1.0));
}

double Contromisure::frazione_eco(const NubeCM& n) const {
    const DatiNube& d = d_.chaff[static_cast<std::size_t>(n.tipo)];
    return std::min(n.t / d.fioritura_s, 1.0) * std::exp(-n.t / d.dispersione_s);
}

VistaCM Contromisure::cercatore(const std::string& arma, const DatiMissileAA& m, const DatiIrst& aria, const V3& pos, StatoCercatoreCM& st, const VistaCercatore& vista, const Riferimento& bersaglio,
                                const AmbienteIrst& a, std::uint64_t chiave) const {
    VistaCM r;
    const DatiClasseCercatore* c = d_.cercatore(arma);
    const int classe = c ? c->classe : 2;
    const double vantaggio = d_.vantaggio[static_cast<std::size_t>(classe - 1)];
    const V3 verso_b = versore({bersaglio.x - pos[0], bersaglio.y - pos[1], bersaglio.z - pos[2]});
    if (!st.ha) st.guarda = verso_b, st.ha = true;
    // i bengala nel campo istantaneo, pesati con la banda del cercatore (la stessa legge di contrasto del bersaglio)
    double somma = 0.0, somma_b = 0.0;
    V3 dir{0, 0, 0}, p{0, 0, 0}, v{0, 0, 0};
    for (const BengalaCM& b : bengala_) {
        const double i = intensita(b);
        if (i <= 0.0) continue;
        const V3 qui{b.x, b.y, b.z};
        const V3 verso = versore({b.x - pos[0], b.y - pos[1], b.z - pos[2]});
        if (angolo_deg(verso, st.guarda) > m.campo_deg) continue;
        const double w0 = rapporto_ir_punto(m, aria, pos, qui, i, a);
        if (w0 < 1.0) continue;   // sotto la soglia non lo vede
        if (a.nube && a.nube(pos[0], pos[1], pos[2], b.x, b.y, b.z)) continue;
        // classe 3: lo riconosce e lo scarta, con la sua probabilità: un'estrazione per missile e per bengala
        if (classe == 3 && c && caso(0x3000 + chiave, static_cast<std::uint64_t>(b.id)) < c->p_rifiuto) continue;
        const double w = w0 / vantaggio;
        somma += w, somma_b += w;
        for (int k = 0; k < 3; ++k) dir[static_cast<std::size_t>(k)] += w * verso[static_cast<std::size_t>(k)], p[static_cast<std::size_t>(k)] += w * qui[static_cast<std::size_t>(k)];
        v[0] += w * b.vx, v[1] += w * b.vy, v[2] += w * b.vz;
        ++r.bengala;
    }
    // il bersaglio: nel campo se sta vicino a dove il cercatore guarda; senza bengala in mezzo e senza essere stato portato via lo segue e basta
    const bool nel_campo = vista.vede() && (angolo_deg(verso_b, st.guarda) <= m.campo_deg || (!st.sedotto && r.bengala == 0));
    if (nel_campo) {
        const double w = vista.rapporto;
        somma += w;
        for (int k = 0; k < 3; ++k) dir[static_cast<std::size_t>(k)] += w * verso_b[static_cast<std::size_t>(k)];
        p[0] += w * bersaglio.x, p[1] += w * bersaglio.y, p[2] += w * bersaglio.z;
        v[0] += w * bersaglio.vx, v[1] += w * bersaglio.vy, v[2] += w * bersaglio.vz;
    }
    if (!(somma > 0.0)) return r;   // niente nel campo: resta a guardare dove guardava
    r.vede = true;
    r.frazione = somma_b / somma;
    st.guarda = versore(dir);
    r.rif = {true, p[0] / somma, p[1] / somma, p[2] / somma, v[0] / somma, v[1] / somma, v[2] / somma};
    // portato via: il bersaglio non è più nel campo attorno al baricentro
    st.sedotto = r.bengala > 0 && (!nel_campo || angolo_deg(verso_b, st.guarda) > m.campo_deg);
    r.sedotto = st.sedotto;
    return r;
}

// --- il disturbatore ---

void Contromisure::comando_disturbo(int posizione) { voluto_ = std::clamp(posizione, 0, 2); }

double Contromisure::js_db(const DatiRadar& r, double distanza_m, double sigma_m2) const {
    // autoprotezione, ripetitore: J/S = ERP_j · 4π · R² / (P_t · G_t · σ) (06 §6.4, il J/S grezzo)
    const double pg = r.potenza_picco_kw * 1000.0 * std::pow(10.0, r.guadagno_dbi / 10.0);
    return 10.0 * std::log10(d_.disturbatore.erp_w * 4.0 * std::numbers::pi * distanza_m * distanza_m / std::max(pg * sigma_m2, 1e-30));
}

double Contromisure::burn_through_m(const DatiRadar& r, double sigma_m2) const {
    const DatiDifesaRadar* q = d_.disturbatore.difesa(r.nome);
    const double soglia = std::pow(10.0, (q ? q->js_cattura_db : d_.disturbatore.js_cattura_db) / 10.0);
    const double pg = r.potenza_picco_kw * 1000.0 * std::pow(10.0, r.guadagno_dbi / 10.0);
    return std::sqrt(soglia * pg * sigma_m2 / (d_.disturbatore.erp_w * 4.0 * std::numbers::pi));
}

void Contromisure::passo_disturbo(double t, double dt, double px, double py, double pz, const std::vector<RadarAgganciato>& radar) {
    const DatiDisturbatore& j = d_.disturbatore;
    t_ = t;
    if (voluto_ == 0 || guasto_) {
        stato_ = StatoDisturbo::spento;
        caldo_s_ = 0.0;
    } else if (caldo_s_ < j.riscaldamento_s) {
        stato_ = StatoDisturbo::riscalda;
        caldo_s_ += dt;
    } else {
        stato_ = StatoDisturbo::attesa;
    }
    const bool pronto = stato_ == StatoDisturbo::attesa && voluto_ == 2;
    emette_ora_ = false;
    std::vector<const Radar*> ripetuti;
    if (pronto)
        for (const RadarAgganciato& a : radar) {
            if (!a.radar || !a.radar->acceso()) continue;
            const DatiRadar& dr = a.radar->dati();
            if (dr.f_ghz < j.f_min_ghz || dr.f_ghz > j.f_max_ghz) continue;   // fuori banda non lo sente e non lo ripete
            emette_ora_ = true;
            ripetuti.push_back(a.radar);
            auto it = std::find_if(disturbati_.begin(), disturbati_.end(), [&a](const RadarDisturbato& q) { return q.radar == a.radar; });
            if (it == disturbati_.end()) {
                disturbati_.push_back({a.radar});
                it = disturbati_.end() - 1;
            }
            const double dx = a.radar->x() - px, dy = a.radar->y() - py, dz = a.radar->z() - pz;
            it->js_db = js_db(dr, std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0), std::max(a.sigma_m2, 1e-6));
            if (it->fase == FaseDisturbo::libero) {
                // un ciclo: riesce con una logistica di (J/S − soglia), non con un dado arbitrario (06 §6.3). Sotto la soglia è il burn-through
                const DatiDifesaRadar* q = j.difesa(dr.nome);
                const double soglia = q ? q->js_cattura_db : j.js_cattura_db;
                const double prob = 1.0 / (1.0 + std::exp(-(it->js_db - soglia) / j.larghezza_db));
                ++it->cicli;
                const std::uint64_t quale = static_cast<std::uint64_t>(it - disturbati_.begin());
                if (caso(0xD000 + quale, it->cicli) < prob) it->fase = FaseDisturbo::trascina, it->fino = t + j.trascina_s;
                else it->fase = FaseDisturbo::resiste, it->fino = t + j.riprova_s;
            }
        }
    for (std::size_t i = 0; i < disturbati_.size(); ++i) {
        RadarDisturbato& q = disturbati_[i];
        const bool ripetuto = std::find(ripetuti.begin(), ripetuti.end(), q.radar) != ripetuti.end();
        switch (q.fase) {
            case FaseDisturbo::trascina:
                if (!ripetuto) q.fase = FaseDisturbo::libero;   // spento a metà, o il radar ha lasciato: il trascinamento non finisce
                else if (t >= q.fino) {
                    const DatiDifesaRadar* dr = j.difesa(q.radar->dati().nome);
                    const std::array<double, 2> ra = dr ? dr->riacquisizione_s : j.riacquisizione_s;
                    q.fase = FaseDisturbo::rotto;
                    q.fino = t + ra[0] + (ra[1] - ra[0]) * caso(0xE000 + i, q.cicli);
                    ++q.rotture, ++rotture_;
                }
                break;
            case FaseDisturbo::rotto:
            case FaseDisturbo::resiste:
                if (t >= q.fino) q.fase = FaseDisturbo::libero;
                break;
            default: break;
        }
    }
    if (emette_ora_) stato_ = StatoDisturbo::emette, emesso_s_ += dt;
}

bool Contromisure::rotto(const Radar* r) const {
    for (const RadarDisturbato& q : disturbati_)
        if (q.radar == r) return q.fase == FaseDisturbo::rotto && t_ < q.fino;
    return false;
}

bool Contromisure::tiene(const Radar* r, const std::string& arma) const {
    if (!rotto(r)) return true;
    // l'aggancio è rotto, ma chi punta la sorgente del disturbo ha un bersaglio migliore finché il disturbatore emette (06 §6.5)
    return d_.disturbatore.hoj(arma) && voluto_ == 2 && (stato_ == StatoDisturbo::attesa || stato_ == StatoDisturbo::emette);
}

bool Contromisure::avvisatore_vede(const V3& pos, const V3& avanti, const V3& giu, const V3& fiamma, double* settore_deg) const {
    const DatiAvvisatore& a = d_.avvisatore;
    const V3 d{fiamma[0] - pos[0], fiamma[1] - pos[1], fiamma[2] - pos[2]};
    const double r = norma(d);
    if (r > a.portata_m || r < 1.0) return false;
    const V3 u = versore(d);
    if (angolo_deg(u, {-avanti[0], -avanti[1], -avanti[2]}) > a.coda_deg) return false;
    if (std::asin(std::clamp(-punto(u, giu), -1.0, 1.0)) / G < a.el_min_deg) return false;
    if (settore_deg) {
        const V3 destra{giu[1] * avanti[2] - giu[2] * avanti[1], giu[2] * avanti[0] - giu[0] * avanti[2], giu[0] * avanti[1] - giu[1] * avanti[0]};
        *settore_deg = std::atan2(punto(u, destra), punto(u, avanti)) / G;
    }
    return true;
}

std::uint64_t Contromisure::impronta() const {
    // zero finché non è stato lanciato niente e il disturbatore non ha mai emesso: chi non le usa non cambia l'impronta
    if (n_bengala_ == 0 && n_nubi_ == 0 && emesso_s_ == 0.0) return 0;
    std::uint64_t h = 1469598103934665603ull;
    const auto mescola = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    mescola(static_cast<std::uint64_t>(n_bengala_) | (static_cast<std::uint64_t>(n_nubi_) << 24) | (static_cast<std::uint64_t>(rotture_) << 48));
    for (const auto& b : bengala_) mescola(std::bit_cast<std::uint64_t>(b.x + b.y + b.z));
    for (const auto& n : nubi_) mescola(std::bit_cast<std::uint64_t>(n.x + n.y + n.z));
    mescola(std::bit_cast<std::uint64_t>(emesso_s_));
    for (const auto& q : disturbati_) mescola(static_cast<std::uint64_t>(q.fase) | (q.cicli << 8));
    return h;
}

}  // namespace prizrak
