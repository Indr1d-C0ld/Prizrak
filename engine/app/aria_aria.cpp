#include "aria_aria.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr double G0 = 9.80665;

double punto3(const std::array<double, 3>& a, const std::array<double, 3>& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
}  // namespace

FamigliaAA famiglia_aa(const DatiArma& d) {
    if (d.tipo != TipoArma::missile || d.famiglia != "aria_aria") return FamigliaAA::nessuna;
    if (d.guida == TipoGuida::ir) return FamigliaAA::ir;
    if (d.guida == TipoGuida::sar) return FamigliaAA::sar;
    return FamigliaAA::nessuna;
}

const DatiMissileAA* DatiAriaAria::trova(const std::string& id) const {
    for (const auto& m : missili)
        if (m.id == id) return &m;
    return nullptr;
}

DatiAriaAria DatiAriaAria::carica(const std::string& p) {
    toml::table t;
    try {
        t = toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(p + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    DatiAriaAria d;
    d.rollio_max_deg = t["baia"]["rollio_max_deg"].value_or(d.rollio_max_deg);
    d.mach_max = t["baia"]["mach_max"].value_or(d.mach_max);
    const auto tr = t["trapezio"];
    d.trapezio.porta_s = tr["porta_s"].value_or(d.trapezio.porta_s);
    d.trapezio.uscita_s = tr["uscita_s"].value_or(d.trapezio.uscita_s);
    d.trapezio.rientro_s = tr["rientro_s"].value_or(d.trapezio.rientro_s);
    d.trapezio.chiusura_s = tr["chiusura_s"].value_or(d.trapezio.chiusura_s);
    d.trapezio.dopo_lancio_s = tr["dopo_lancio_s"].value_or(d.trapezio.dopo_lancio_s);
    d.trapezio.attesa_s = tr["attesa_s"].value_or(d.trapezio.attesa_s);
    d.trapezio.lento = tr["lento"].value_or(d.trapezio.lento);
    d.trapezio.p_guasto = tr["p_guasto"].value_or(d.trapezio.p_guasto);
    d.trapezio.rotaia_m_s = tr["rotaia_m_s"].value_or(d.trapezio.rotaia_m_s);
    d.eiettore_m_s = t["eiettore"]["velocita_m_s"].value_or(d.eiettore_m_s);
    d.p_mancata_accensione = t["eiettore"]["p_mancata_accensione"].value_or(d.p_mancata_accensione);
    d.zona_ogni_passi = static_cast<int>(t["zona"]["ogni_passi"].value_or(60));
    d.zona_passo_s = t["zona"]["passo_s"].value_or(d.zona_passo_s);
    d.manovra_g = t["zona"]["manovra_g"].value_or(d.manovra_g);
    d.margine = t["zona"]["margine"].value_or(d.margine);
    d.danno_per_raggio = t["esito"]["danno_per_raggio"].value_or(d.danno_per_raggio);
    if (const auto* ms = t["missile"].as_array())
        for (const auto& n : *ms)
            if (const auto* q = n.as_table()) {
                DatiMissileAA m;
                m.id = (*q)["id"].value_or(std::string{});
                m.portata_coda_km = (*q)["portata_coda_km"].value_or(m.portata_coda_km);
                m.campo_deg = (*q)["campo_deg"].value_or(m.campo_deg);
                m.giroscopio_deg = (*q)["giroscopio_deg"].value_or(m.giroscopio_deg);
                m.aggancio_s = (*q)["aggancio_s"].value_or(m.aggancio_s);
                m.sole_deg = (*q)["sole_deg"].value_or(m.sole_deg);
                m.fondo_terra = (*q)["fondo_terra"].value_or(m.fondo_terra);
                m.tieni_casco = (*q)["tieni_casco"].value_or(false);
                m.g_lancio_max = (*q)["g_lancio_max"].value_or(m.g_lancio_max);
                m.rollio_max_deg_s = (*q)["rollio_max_deg_s"].value_or(m.rollio_max_deg_s);
                m.letale_m = (*q)["letale_m"].value_or(m.letale_m);
                m.fattore_grandi = (*q)["fattore_grandi"].value_or(m.fattore_grandi);
                m.scala_km = (*q)["scala_km"].value_or(m.scala_km);
                m.memoria_s = (*q)["memoria_s"].value_or(m.memoria_s);
                if (m.id.empty()) throw std::runtime_error(p + ": un [[missile]] senza id");
                if (!(m.giroscopio_deg > 0.0) || !(m.g_lancio_max > 0.0) || !(m.letale_m > 0.0) || !(m.scala_km > 0.0))
                    throw std::runtime_error(p + ": [[missile]] " + m.id + ": giroscopio, carico al lancio, raggio letale e scala devono essere positivi");
                d.missili.push_back(std::move(m));
            }
    if (d.missili.empty()) throw std::runtime_error(p + ": nessun [[missile]]");
    if (d.zona_ogni_passi < 3 || !(d.zona_passo_s > 0.0) || !(d.margine > 0.5) || d.margine > 1.0) throw std::runtime_error(p + ": [zona] fuori campo");
    if (!(d.trapezio.porta_s > 0.0) || !(d.trapezio.uscita_s > 0.0) || !(d.trapezio.rientro_s > 0.0) || !(d.trapezio.chiusura_s > 0.0))
        throw std::runtime_error(p + ": [trapezio]: i tempi devono essere positivi");
    return d;
}

const char* testo_motivo(MotivoCercatore m) {
    switch (m) {
        case MotivoCercatore::vede: return "";
        case MotivoCercatore::fuori_campo: return "FUORI CAMPO";
        case MotivoCercatore::terreno: return "TERRENO";
        case MotivoCercatore::nube: return "NUBE";
        case MotivoCercatore::sole: return "SOLE";
        default: return "DEBOLE";
    }
}

namespace {
// la soglia in W/sr/km², dalla portata d'aggancio in coda nelle condizioni di riferimento dell'IRST (quota media, tempo buono)
double soglia_ir(const DatiMissileAA& m, const DatiIrst& aria) {
    const double r = std::max(m.portata_coda_km, 0.1);
    return aria.intensita_rif_w_sr * std::exp(-aria.estinzione_km(aria.quota_rif_m, aria.visibilita_rif_m, 0.0) * r) / (r * r);
}
}  // namespace

VistaCercatore vede_ir(const DatiMissileAA& m, const FirmeIR& firme, const DatiIrst& aria, const std::array<double, 3>& pos, const std::array<double, 3>& asse,
                       double limite_deg, const SorgenteIR& s, const AmbienteIrst& a) {
    VistaCercatore v;
    const double dx = s.x - pos[0], dy = s.y - pos[1], dz = s.z - pos[2];
    v.distanza_m = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (v.distanza_m < 1.0) return v;
    const std::array<double, 3> d{dx / v.distanza_m, dy / v.distanza_m, dz / v.distanza_m};
    v.fuori_asse_deg = std::acos(std::clamp(punto3(d, asse), -1.0, 1.0)) / G;
    if (v.fuori_asse_deg > limite_deg) return v;
    if (a.terreno && !Radar::linea_di_vista(*a.terreno, pos[0], pos[1], pos[2], s.x, s.y, s.z)) {
        v.motivo = MotivoCercatore::terreno;
        return v;
    }
    if (a.nube && a.nube(pos[0], pos[1], pos[2], s.x, s.y, s.z)) {
        v.motivo = MotivoCercatore::nube;
        return v;
    }
    if (a.sole_su && std::acos(std::clamp(punto3(d, a.sole), -1.0, 1.0)) / G < m.sole_deg) {
        v.motivo = MotivoCercatore::sole;
        return v;
    }
    // l'aspetto e l'intensità, come li vede l'IRST (firma_ir.toml)
    const double aspetto = std::acos(std::clamp(-punto3(s.avanti, d), -1.0, 1.0)) / G;
    const double vel = std::sqrt(s.vx * s.vx + s.vy * s.vy + s.vz * s.vz);
    const double intensita = firme.intensita(s.classe, aspetto, s.regime, mach_a(vel, s.z));
    const auto beta = [&](double f) { return aria.estinzione_km(pos[2] + dz * f, a.visibilita_m, a.pioggia ? a.pioggia(pos[0] + dx * f, pos[1] + dy * f, pos[2] + dz * f) : 0.0); };
    const double estinzione = (beta(0.0) + 4.0 * beta(0.5) + beta(1.0)) / 6.0;
    const double r_km = v.distanza_m / 1000.0;
    const double e = intensita * std::exp(-estinzione * r_km) / (r_km * r_km);
    // il fondo: cielo freddo sopra l'orizzonte, terreno caldo sotto (06 §5.3), con la stessa rampa dell'IRST
    const double el_mondo = std::asin(std::clamp(d[2], -1.0, 1.0)) / G;
    const double sotto = aria.fondo_da_deg > aria.fondo_a_deg ? std::clamp((aria.fondo_da_deg - el_mondo) / (aria.fondo_da_deg - aria.fondo_a_deg), 0.0, 1.0)
                                                              : (el_mondo < aria.fondo_da_deg ? 1.0 : 0.0);
    v.rapporto = e / (soglia_ir(m, aria) * (1.0 + (m.fondo_terra - 1.0) * sotto));
    v.motivo = v.rapporto >= 1.0 ? MotivoCercatore::vede : MotivoCercatore::debole;
    return v;
}

double rapporto_ir_punto(const DatiMissileAA& m, const DatiIrst& aria, const std::array<double, 3>& pos, const std::array<double, 3>& punto, double intensita_w_sr,
                         const AmbienteIrst& a) {
    // la stessa legge di `vede_ir`, per una sorgente che è un punto con la sua intensità (un bengala): niente aspetto, niente Sole
    const double dx = punto[0] - pos[0], dy = punto[1] - pos[1], dz = punto[2] - pos[2];
    const double r = std::sqrt(dx * dx + dy * dy + dz * dz);
    if (r < 1.0) return 0.0;
    const auto beta = [&](double f) { return aria.estinzione_km(pos[2] + dz * f, a.visibilita_m, a.pioggia ? a.pioggia(pos[0] + dx * f, pos[1] + dy * f, pos[2] + dz * f) : 0.0); };
    const double estinzione = (beta(0.0) + 4.0 * beta(0.5) + beta(1.0)) / 6.0;
    const double r_km = r / 1000.0;
    const double e = intensita_w_sr * std::exp(-estinzione * r_km) / (r_km * r_km);
    const double el_mondo = std::asin(std::clamp(dz / r, -1.0, 1.0)) / G;
    const double sotto = aria.fondo_da_deg > aria.fondo_a_deg ? std::clamp((aria.fondo_da_deg - el_mondo) / (aria.fondo_da_deg - aria.fondo_a_deg), 0.0, 1.0)
                                                              : (el_mondo < aria.fondo_da_deg ? 1.0 : 0.0);
    return e / (soglia_ir(m, aria) * (1.0 + (m.fondo_terra - 1.0) * sotto));
}

double portata_aggancio_ir_km(const DatiMissileAA& m, const DatiIrst& aria, double intensita_w_sr) {
    // I·e^(−βR)/R² = soglia, per bisezione
    const double beta = aria.estinzione_km(aria.quota_rif_m, aria.visibilita_rif_m, 0.0), soglia = soglia_ir(m, aria);
    double lo = 0.01, hi = 500.0;
    for (int i = 0; i < 60; ++i) {
        const double r = 0.5 * (lo + hi);
        (intensita_w_sr * std::exp(-beta * r) / (r * r) >= soglia ? lo : hi) = r;
    }
    return lo;
}

const char* Trapezio::nome_stato(Stato s) {
    switch (s) {
        case Stato::dentro: return "DENTRO";
        case Stato::porta_apre: return "PORTA";
        case Stato::esce: return "ESCE";
        case Stato::fuori: return "FUORI";
        case Stato::rientra: return "RIENTRA";
        default: return "CHIUDE";
    }
}

void Trapezio::passo(double dt, const DatiTrapezio& d) {
    const double k = guasto_ == Guasto::lento ? d.lento : 1.0;
    const bool vuole = voluto_fuori_ && guasto_ != Guasto::bloccato_dentro;
    const bool torna = !voluto_fuori_ && guasto_ != Guasto::bloccato_fuori;
    switch (stato_) {
        case Stato::dentro:
            if (vuole) stato_ = Stato::porta_apre;
            break;
        case Stato::porta_apre:
            if (!vuole) {
                stato_ = Stato::porta_chiude;
                break;
            }
            porta_ = std::min(1.0, porta_ + dt / (d.porta_s * k));
            if (porta_ >= 1.0) stato_ = Stato::esce;
            break;
        case Stato::esce:
            if (torna) {
                stato_ = Stato::rientra;
                break;
            }
            uscita_ = std::min(1.0, uscita_ + dt / (d.uscita_s * k));
            if (uscita_ >= 1.0) stato_ = Stato::fuori, fuori_da_s_ = 0.0;
            break;
        case Stato::fuori:
            fuori_da_s_ += dt;
            if (torna) stato_ = Stato::rientra;
            break;
        case Stato::rientra:
            if (vuole) {
                stato_ = Stato::esce;
                break;
            }
            uscita_ = std::max(0.0, uscita_ - dt / (d.rientro_s * k));
            if (uscita_ <= 0.0) stato_ = Stato::porta_chiude;
            break;
        case Stato::porta_chiude:
            if (vuole) {
                stato_ = Stato::porta_apre;
                break;
            }
            porta_ = std::max(0.0, porta_ - dt / (d.chiusura_s * k));
            if (porta_ <= 0.0) stato_ = Stato::dentro;
            break;
    }
    if (stato_ != Stato::dentro) aperto_s_ += dt;
}

std::string limite_lancio(const DatiArma& d, const DatiMissileAA& m, const DatiAriaAria& da, const StatoLancio& s) {
    if (!s.armamento) return "ARM. DISINSERITO";
    if (s.a_terra) return "CARRELLO COMPRESSO";
    if (s.quota_m < d.quota_min) return "QUOTA SOTTO " + numero(d.quota_min, 0) + " M";
    if (s.quota_m > d.quota_max) return "QUOTA SOPRA " + numero(d.quota_max, 0) + " M";
    if (std::abs(s.rollio_deg) > da.rollio_max_deg) return "INCLINATO OLTRE " + numero(da.rollio_max_deg, 0) + "°";
    if (s.mach > da.mach_max) return "MACH OLTRE " + numero(da.mach_max, 1);
    if (s.nz > m.g_lancio_max) return "CARICO OLTRE " + numero(m.g_lancio_max, 0) + " G";
    if (m.rollio_max_deg_s > 0.0 && std::abs(s.rollio_deg_s) > m.rollio_max_deg_s) return "ROLLIO OLTRE " + numero(m.rollio_max_deg_s, 0) + "°/S";
    return {};
}

EsitoVoloAA vola_missile(const DatiArma& d, const std::array<double, 3>& pos, const std::array<double, 3>& vel, const std::array<double, 3>& pos_b,
                         const std::array<double, 3>& vel_b, double manovra_g, const Ambito& amb, double passo_s, double v_guida_min_mach) {
    EsitoVoloAA e;
    double motore = d.ritardo_accensione;
    for (const auto& f : d.fasi) motore += f.durata;
    bool lento = false;
    Ordigno o;
    o.d = &d;
    o.id = 1;
    o.x = pos[0], o.y = pos[1], o.z = pos[2];
    o.vx = vel[0], o.vy = vel[1], o.vz = vel[2];
    o.massa = d.massa;
    Ambito a = amb;
    a.ostacoli = nullptr;
    a.sottopasso = passo_s;
    std::array<double, 3> pb = pos_b, vb = vel_b;
    const double vo = std::hypot(vb[0], vb[1]);
    // il bersaglio che manovra: vira in orizzontale, a carico costante, verso la direzione che lo allontana dal missile, e poi va dritto
    const double omega = manovra_g > 1.0 && vo > 1.0 ? G0 * std::sqrt(manovra_g * manovra_g - 1.0) / vo : 0.0;
    const int n = static_cast<int>(std::ceil((d.tempo_max + 2.0) / passo_s));
    for (int i = 0; i < n && o.esito == EsitoOrdigno::in_volo; ++i) {
        if (omega > 0.0) {
            const double ex = pb[0] - o.x, ey = pb[1] - o.y, en = std::hypot(ex, ey);
            if (en > 1.0) {
                const double voluta = std::atan2(ex, ey), ora = std::atan2(vb[0], vb[1]);
                double delta = std::remainder(voluta - ora, 2.0 * std::numbers::pi);
                delta = std::clamp(delta, -omega * passo_s, omega * passo_s);
                const double nuova = ora + delta;
                vb[0] = std::sin(nuova) * vo, vb[1] = std::cos(nuova) * vo;
            }
        }
        pb[0] += vb[0] * passo_s, pb[1] += vb[1] * passo_s, pb[2] += vb[2] * passo_s;
        const Riferimento r{true, pb[0], pb[1], pb[2], vb[0], vb[1], vb[2]};
        // 0.83 (D56): a motore spento e sotto la velocità minima non guida più, e da lì va dritto
        if (v_guida_min_mach > 0.0 && !lento && o.t > motore && std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz) < v_guida_min_mach * isa(o.z).a) lento = true;
        Riferimento guida = r;
        guida.valido = !lento;
        Balistica::avanza(o, passo_s, guida, r, a);
        e.v_max = std::max(e.v_max, std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz));
        // la distanza minima anche prima che la spoletta sia armata (il motore balistico la conta solo da armata)
        const double dd = std::sqrt((o.x - pb[0]) * (o.x - pb[0]) + (o.y - pb[1]) * (o.y - pb[1]) + (o.z - pb[2]) * (o.z - pb[2]));
        if (dd < e.distanza_minima) {
            e.distanza_minima = dd;
            if (dd <= d.sp.raggio * 3.0 && o.t < d.sp.armamento_s) e.armato = false;
        }
    }
    e.colpito = o.esito == EsitoOrdigno::esploso_prossimita;
    e.distanza_minima = std::min(e.distanza_minima, o.distanza_minima);
    e.t = o.t;
    e.v_fine = std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz);
    e.percorso = o.percorso;
    return e;
}

double limite_zona(int quale, const DatiArma& d, const DatiAriaAria& da, const std::array<double, 3>& pos, const std::array<double, 3>& vel,
                   const std::array<double, 3>& dir, const std::array<double, 3>& vel_b, const Ambito& amb) {
    const auto arriva = [&](double r, double g) {
        return vola_missile(d, pos, vel, {pos[0] + dir[0] * r, pos[1] + dir[1] * r, pos[2] + dir[2] * r}, vel_b, g, amb, da.zona_passo_s, da.v_guida_min_mach).colpito;
    };
    const double lo = std::max(d.portata_min, 100.0), hi = std::max(d.portata_max, lo);
    if (quale == 2) {
        // Dр мин: la più piccola da cui il missile arriva armato; mai sotto la minima dichiarata
        if (arriva(lo, 0.0)) return lo;
        double no = lo, si = 0.0;
        for (double r = lo * 1.4; r <= hi; r *= 1.4)
            if (arriva(r, 0.0)) {
                si = r;
                break;
            } else {
                no = r;
            }
        if (si <= 0.0) return 0.0;   // non arriva da nessuna parte: nessuna zona
        for (int i = 0; i < 6; ++i) {
            const double m = 0.5 * (no + si);
            (arriva(m, 0.0) ? si : no) = m;
        }
        return std::min(si / da.margine, hi);
    }
    // Dр макс (bersaglio che va dritto) e Dр2 макс (che vira via): la più grande da cui il missile arriva; mai oltre la massima dichiarata
    const double g = quale == 1 ? da.manovra_g : 0.0;
    if (arriva(hi, g)) return hi;
    double si = 0.0, no = hi;
    for (double r = hi * 0.75; r >= lo; r *= 0.75)
        if (arriva(r, g)) {
            si = r;
            break;
        } else {
            no = r;
        }
    if (si <= 0.0) return 0.0;
    for (int i = 0; i < 6; ++i) {
        const double m = 0.5 * (no + si);
        (arriva(m, g) ? si : no) = m;
    }
    return std::max(si * da.margine, lo);
}

ZonaLancio calcola_zona(const DatiArma& d, const DatiAriaAria& da, const std::array<double, 3>& pos, const std::array<double, 3>& vel,
                        const std::array<double, 3>& dir, const std::array<double, 3>& vel_b, const Ambito& amb) {
    ZonaLancio z;
    z.max_m = limite_zona(0, d, da, pos, vel, dir, vel_b, amb);
    z.max2_m = z.max_m > 0.0 ? std::min(limite_zona(1, d, da, pos, vel, dir, vel_b, amb), z.max_m) : 0.0;
    z.min_m = z.max_m > 0.0 ? limite_zona(2, d, da, pos, vel, dir, vel_b, amb) : 0.0;
    z.valida = z.max_m > 0.0 && z.min_m > 0.0 && z.min_m <= z.max_m;
    return z;
}

void SolutoreZona::avvia(const std::array<double, 3>& pos, const std::array<double, 3>& vel, const std::array<double, 3>& dir, const std::array<double, 3>& vel_b) {
    pos_ = pos, vel_ = vel, dir_ = dir, vel_b_ = vel_b;
    in_corso_ = true;
    quale_ = 0, fase_ = 0, iter_ = 0, voli_ = 0;
    limiti_ = {};
}

void SolutoreZona::limite_fatto(double valore, const DatiArma& d) {
    limiti_[static_cast<std::size_t>(quale_)] = valore;
    // senza una massima non c'è zona: gli altri due limiti non si cercano
    if (quale_ == 2 || (quale_ == 0 && valore <= 0.0)) {
        zona_ = {};
        zona_.max_m = limiti_[0], zona_.max2_m = std::min(limiti_[1], limiti_[0]), zona_.min_m = limiti_[2];
        zona_.valida = zona_.max_m > 0.0 && zona_.min_m > 0.0 && zona_.min_m <= zona_.max_m;
        in_corso_ = false;
        return;
    }
    ++quale_;
    fase_ = 0, iter_ = 0;
    (void)d;
}

bool SolutoreZona::passo(const DatiArma& d, const DatiAriaAria& da, const Ambito& amb) {
    // gli stessi passi di `limite_zona`, uno per chiamata
    if (!in_corso_) return false;
    const double lo = std::max(d.portata_min, 100.0), hi = std::max(d.portata_max, lo);
    const bool minima = quale_ == 2;
    if (fase_ == 0) r_ = minima ? lo : hi;
    const double g = quale_ == 1 ? da.manovra_g : 0.0;
    const bool ok = vola_missile(d, pos_, vel_, {pos_[0] + dir_[0] * r_, pos_[1] + dir_[1] * r_, pos_[2] + dir_[2] * r_}, vel_b_, g, amb, da.zona_passo_s, da.v_guida_min_mach).colpito;
    ++voli_;
    const double k = minima ? 1.4 : 0.75;
    const auto fuori = [&](double r) { return minima ? r > hi : r < lo; };
    if (fase_ == 0) {
        if (ok) {
            limite_fatto(r_, d);
        } else {
            no_ = r_, r_ *= k, fase_ = 1;
            if (fuori(r_)) limite_fatto(0.0, d);
        }
    } else if (fase_ == 1) {
        if (ok) {
            si_ = r_, fase_ = 2, iter_ = 0, r_ = 0.5 * (no_ + si_);
        } else {
            no_ = r_, r_ *= k;
            if (fuori(r_)) limite_fatto(0.0, d);
        }
    } else {
        (ok ? si_ : no_) = r_;
        if (++iter_ >= 6) limite_fatto(minima ? std::min(si_ / da.margine, hi) : std::max(si_ * da.margine, lo), d);
        else r_ = 0.5 * (no_ + si_);
    }
    return !in_corso_;
}

double p_abbattuto(const DatiArma& d, const DatiMissileAA& m, const DatiAriaAria& da, double distanza_m, bool grande) {
    const double r1 = m.letale_m, r2 = std::max(d.sp.raggio * da.danno_per_raggio, r1);
    double p = distanza_m <= r1 ? 1.0 : distanza_m >= r2 ? 0.0 : (r2 - distanza_m) / (r2 - r1);
    if (grande) p *= m.fattore_grandi;
    return p;
}

EsitoAereo esito_aereo(const DatiArma& d, const DatiMissileAA& m, const DatiAriaAria& da, double distanza_m, bool grande, double caso) {
    if (caso < p_abbattuto(d, m, da, distanza_m, grande)) return EsitoAereo::abbattuto;
    return distanza_m <= std::max(d.sp.raggio * da.danno_per_raggio, m.letale_m) ? EsitoAereo::danneggiato : EsitoAereo::mancato;
}

}  // namespace prizrak
