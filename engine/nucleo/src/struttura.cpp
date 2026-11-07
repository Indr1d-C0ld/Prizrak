#include "nucleo/struttura.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {
constexpr const char* NOMI[N_ZONE_STRUTTURA] = {"ALA SINISTRA, RADICE", "ALA DESTRA, RADICE", "ALA SINISTRA, ESTERNA", "ALA DESTRA, ESTERNA", "DERIVA SINISTRA", "DERIVA DESTRA", "FUSOLIERA", "CODA"};
constexpr double GRADI = std::numbers::pi / 180.0;
inline bool ala_int(int i) { return i <= 1; }
inline bool ala_est(int i) { return i == 2 || i == 3; }
inline bool deriva(int i) { return i == 4 || i == 5; }
inline bool fusoliera(int i) { return i == 6; }
inline bool coda(int i) { return i == 7; }
inline int lato(int i) { return i % 2 == 0 ? -1 : 1; }
}  // namespace

DatiStruttura DatiStruttura::carica(const std::string& percorso) {
    DatiStruttura d;
    if (!std::filesystem::exists(percorso)) return d;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    d.n_lim = t["n_limite"].value_or(d.n_lim), d.massa_d = t["massa_progetto_kg"].value_or(d.massa_d), d.massa_ali = t["massa_ali_kg"].value_or(d.massa_ali);
    d.p_max = t["p_max_rad_s"].value_or(d.p_max), d.snervamento = t["snervamento"].value_or(d.snervamento), d.u_med = t["u_mediana"].value_or(d.u_med), d.u_sigma = t["u_sigma"].value_or(d.u_sigma);
    d.q_lim = t["q_limite_pa"].value_or(d.q_lim), d.beta_rif = t["beta_rif_deg"].value_or(d.beta_rif), d.q_flutter = t["q_flutter_pa"].value_or(d.q_flutter);
    d.flutter_trans = t["flutter_transonico"].value_or(d.flutter_trans), d.flutter_e = t["flutter_e_s"].value_or(d.flutter_e);
    d.fuoco_t = t["fuoco_t_c"].value_or(d.fuoco_t), d.fuoco_tau = t["fuoco_tau_s"].value_or(d.fuoco_tau);
    d.cricca_c = t["cricca_c"].value_or(d.cricca_c), d.cricca_m = t["cricca_m"].value_or(d.cricca_m), d.cricca_r = t["cricca_r"].value_or(d.cricca_r), d.via_r = t["via_persa_r"].value_or(d.via_r);
    d.isteresi = t["isteresi_g"].value_or(d.isteresi), d.difetto_p = t["difetto_p"].value_or(d.difetto_p);
    d.m_ala_int = t["masse_perse_kg"]["ala_int"].value_or(d.m_ala_int), d.m_ala_est = t["masse_perse_kg"]["ala_est"].value_or(d.m_ala_est), d.m_deriva = t["masse_perse_kg"]["deriva"].value_or(d.m_deriva), d.m_coda = t["masse_perse_kg"]["coda"].value_or(d.m_coda);
    d.ore_deformata = t["riparazione"]["deformata_h"].value_or(d.ore_deformata), d.ore_cricca = t["riparazione"]["cricca_h"].value_or(d.ore_cricca), d.ore_via = t["riparazione"]["via_h"].value_or(d.ore_via), d.ore_ceduta = t["riparazione"]["ceduta_h"].value_or(d.ore_ceduta);
    d.p_sfugge = t["riparazione"]["p_sfugge"].value_or(d.p_sfugge), d.rappezzo = t["riparazione"]["rappezzo"].value_or(d.rappezzo);
    const auto lista = [&](const char* k, std::vector<double>& v) {
        if (const auto* a = t[k].as_array()) {
            v.clear();
            for (const auto& e : *a) v.push_back(e.value_or(0.0));
        }
    };
    lista("fatica_n", d.fatica_n), lista("fatica_cicli", d.fatica_cicli);
    return d;
}

double Struttura::hash01(int zona, int canale, int n) const {
    std::uint64_t z = (seme_ * 0x9E3779B97F4A7C15ull) ^ (static_cast<std::uint64_t>(zona + 1) * 0xC2B2AE3D27D4EB4Full) ^ (static_cast<std::uint64_t>(canale + 1) * 0x165667B19E3779F9ull) ^ (static_cast<std::uint64_t>(n + 1) * 0x27D4EB2F165667C5ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return std::clamp(static_cast<double>(z >> 11) * 0x1.0p-53, 1e-12, 1.0 - 1e-12);
}

void Struttura::azzera(double fatica_iniziale) {
    d_fatica_ = fatica_iniziale;
    massa_persa_ = dx_cg_ = vibrazione_ = vibrazione_hz_ = 0.0;
    nz_estremo_ = nz_opposto_ = 1.0;
    verso_ = 1;
    t_scossone_ = -1e9;
    riposo_ = true;
    sovraccarico_ = serbatoio_rotto_ = false;
    pezzi_ = 0;
    fatti_.clear();
    for (int i = 0; i < N_ZONE_STRUTTURA; ++i) {
        Zona& z = zone_[static_cast<std::size_t>(i)];
        z = {};
        // la dispersione vera di quel pezzo: lognormale, Box-Muller su due estrazioni di quella zona
        const double u1 = hash01(i, 0, 0), u2 = hash01(i, 1, 0);
        z.u = d_.u_med * std::exp(d_.u_sigma * std::sqrt(-2.0 * std::log(u1)) * std::cos(2.0 * std::numbers::pi * u2));
        z.u_def = hash01(i, 2, 0), z.u_cri = hash01(i, 3, 0);
        // un difetto nascosto: una zona fuori disegno, come i longheroni dell'F-15. Si scopre sotto carico, coi suoi sintomi, non da fermo
        if (r_.attiva && r_.difetti && hash01(i, 4, 0) < d_.difetto_p) {
            z.stadio = Stadio::cricca;
            z.a = 0.05;
            riposo_ = false;
        }
    }
}

double Struttura::limite_g(double massa) const {
    // massa × n costante: da pesanti meno g. Sotto la massa di progetto il limite resta quello (MIL-A-8861B)
    return r_.attiva ? std::min(d_.n_lim, d_.n_lim * d_.massa_d / std::max(massa, 1.0)) : 1e9;
}

double Struttura::resistenza(ZonaStruttura zi) const {
    const Zona& z = zone_[static_cast<int>(zi)];
    if (z.stadio == Stadio::ceduta) return 0.0;
    double r = z.r_vecchio / std::sqrt(1.0 + z.a / d_.cricca_r);
    if (z.stadio == Stadio::via_persa) r *= d_.via_r;
    // il caldo: 7075 quasi integro fino a 200 °C, 0,3 a 300 °C [M]
    if (z.t_c > 200.0) r *= std::max(0.3, 1.0 - 0.7 * (z.t_c - 200.0) / 100.0);
    return r;
}

double Struttura::carico_zona(int i, const AriaStruttura& a) const {
    if (fusoliera(i)) return (std::abs(a.nz) / d_.n_lim) * a.massa / d_.massa_d * 0.8;   // il troncone centrale: regge più delle ali. STIMA
    if (coda(i)) return std::max(a.q * std::abs(a.beta) / (d_.q_lim * d_.beta_rif), (std::abs(a.nz) / d_.n_lim) * 0.6);   // porta le derive e gli ugelli
    if (deriva(i)) {
        // q·|β|, più il rimbalzo oltre i 24° d'incidenza: il buffet delle derive (NASA TM-110336)
        const double buffet = a.alfa > 24.0 ? 0.3 * a.q / d_.q_lim : 0.0;
        return a.q * std::abs(a.beta) / (d_.q_lim * d_.beta_rif) + buffet;
    }
    const double b = (std::abs(a.nz) / d_.n_lim) * std::max(a.massa - d_.massa_ali, 1.0) / std::max(d_.massa_d - d_.massa_ali, 1.0) * (1.0 + 0.25 * std::abs(a.p) / d_.p_max);
    // da negativi la struttura regge meno: −3 g su +7,5
    const double verso = a.nz < 0.0 ? 2.2 : 1.0;
    // all'esterno il momento è minore
    return b * verso * (ala_est(i) ? 0.75 : 1.0);
}

void Struttura::cambia(int i, Stadio s, const char* cosa) {
    zone_[static_cast<std::size_t>(i)].stadio = s;
    riposo_ = false;
    fatti_.push_back(std::string(NOMI[i]) + ": " + cosa);
}

void Struttura::cede(int i) {
    Zona& z = zone_[static_cast<std::size_t>(i)];
    if (z.stadio == Stadio::ceduta) return;
    cambia(i, Stadio::ceduta, deriva(i) || coda(i) ? "PERSA" : ala_est(i) ? "PERSA, UN PEZZO" : "CEDUTA");
    z.fl = 0.0;
    ++pezzi_;
    massa_persa_ += ala_int(i) ? d_.m_ala_int : ala_est(i) ? d_.m_ala_est : coda(i) ? d_.m_coda : fusoliera(i) ? 0.0 : d_.m_deriva;
    // il baricentro: quel che se ne va sta dietro di lui, e l'aereo si appesantisce davanti. STIMA: braccio 2 m per le ali, 7 per le derive
    dx_cg_ += (ala_int(i) ? d_.m_ala_int * 1.0 : ala_est(i) ? d_.m_ala_est * 2.0 : coda(i) ? d_.m_coda * 8.0 : fusoliera(i) ? 0.0 : d_.m_deriva * 7.0) / d_.massa_d;
    // l'ala si porta dietro il serbatoio. La catena del dossier 16 §4.3
    if (ala_int(i) || ala_est(i) || fusoliera(i)) serbatoio_rotto_ = true;
    // chi cede per un lato scarica sull'altra deriva
}

void Struttura::fatica_passo(double nz) {
    // Solo i punti di svolta, con isteresi: un ciclo si conta quando il carico si inverte davvero. Rainflow povero, O(1)
    if (verso_ > 0) {
        if (nz > nz_estremo_) nz_estremo_ = nz;
        if (nz < nz_estremo_ - d_.isteresi) {
            const double ampiezza = std::abs(nz_estremo_) / d_.n_lim;
            for (std::size_t k = 0; k < d_.fatica_n.size() && k < d_.fatica_cicli.size(); ++k)
                if (ampiezza >= d_.fatica_n[k] && (k + 1 == d_.fatica_n.size() || ampiezza < d_.fatica_n[k + 1])) d_fatica_ += r_.fatica / d_.fatica_cicli[k];
            verso_ = -1;
            nz_opposto_ = nz;
        }
    } else {
        if (nz < nz_opposto_) nz_opposto_ = nz;
        if (nz > nz_opposto_ + d_.isteresi) {
            verso_ = 1;
            nz_estremo_ = nz;
        }
    }
}

void Struttura::passo(const AriaStruttura& a, double dt) {
    if (!r_.attiva) return;
    fatica_passo(a.nz);
    double vib = 0.0, vib_hz = 0.0;
    bool spia = false;
    for (int i = 0; i < N_ZONE_STRUTTURA; ++i) {
        Zona& z = zone_[static_cast<std::size_t>(i)];
        if (z.stadio == Stadio::ceduta) continue;
        // il caldo: chi è sopra un motore in fiamme
        const bool scaldata = coda(i) ? a.fuoco[0] || a.fuoco[1] : (deriva(i) || ala_int(i)) && !fusoliera(i) && a.fuoco[lato(i) < 0 ? 0 : 1];
        z.t_c += ((scaldata ? d_.fuoco_t : 15.0) - z.t_c) / d_.fuoco_tau * dt;
        if (scaldata && z.t_c > 200.0) riposo_ = false;
        const double l = carico_zona(i, a);
        z.lambda = l;
        const double r = resistenza(static_cast<ZonaStruttura>(i));
        // la rottura: oltre l'ultimate di quel pezzo, senza scampo. Il sintomo c'è stato prima
        if (l >= z.u * r * r_.u) {
            cede(i);
            continue;
        }
        const double rel = l / r;
        if (rel > 0.9 && !z.scricchiolato) {
            z.scricchiolato = true;
            fatti_.push_back(std::string(NOMI[i]) + ": SCRICCHIOLA");
        }
        if (rel < 0.8) z.scricchiolato = z.colpo_secco = false;
        if (rel > 1.0) {
            spia = true;
            if (!z.colpo_secco) {
                z.colpo_secco = true;
                fatti_.push_back(std::string(NOMI[i]) + ": SOVRACCARICO, UN COLPO SECCO");
            }
        }
        // sana → deformata: oltre lo snervamento, più si insiste e prima succede
        if (z.stadio == Stadio::sana && rel > d_.snervamento) {
            z.h_def += (rel - d_.snervamento) * 6.0 * dt;
            if (z.h_def >= -std::log(z.u_def)) cambia(i, Stadio::deformata, "DEFORMATA");
        }
        // deformata → cricca: sotto carico
        if (z.stadio == Stadio::deformata && rel > 0.9) {
            z.h_cricca += (rel - 0.9) * 1.5 * dt;
            if (z.h_cricca >= -std::log(z.u_cri)) {
                cambia(i, Stadio::cricca, "UNA CRICCA");
                z.a = std::max(z.a, 0.02);
            }
        }
        // cricca → una via persa: cresce col carico. K ∝ σ√a
        if (z.stadio == Stadio::cricca || z.stadio == Stadio::via_persa) {
            z.a += d_.cricca_c * r_.cricca * std::pow(std::max(l, 0.05), d_.cricca_m) * std::sqrt(std::max(z.a, 0.001)) * dt;
            if (z.stadio == Stadio::cricca && z.a > 0.35) cambia(i, Stadio::via_persa, "UNA VIA DI CARICO PERSA");
            if (z.stadio == Stadio::via_persa && z.a > 1.2) {
                cede(i);
                continue;
            }
            // lo scossone a ogni tirata
            if (rel > 0.5 && a.t - t_scossone_ > 2.0) {
                vib = std::max(vib, 0.03 + 0.08 * z.a);
                vib_hz = 4.0;
            }
        }
        // il flutter: q_flutter segue la rigidezza che resta, meno in transonico. Il caso dell'F-117
        if (ala_est(i) || deriva(i)) {
            const double tr = a.mach > 0.85 && a.mach < 1.1 ? d_.flutter_trans : 1.0;
            const double rig = z.stadio == Stadio::via_persa ? 0.6 : z.stadio == Stadio::cricca ? 0.8 : z.stadio == Stadio::deformata ? 0.92 : 1.0;
            const double qf = d_.q_flutter * rig * tr * r_.flutter;
            if (a.q > qf) {
                z.fl = std::max(z.fl, 0.02) * std::exp(dt / d_.flutter_e * (1.0 + (a.q - qf) / qf * 5.0));
                vib = std::max(vib, 0.05 + 0.5 * std::min(z.fl, 1.0));
                vib_hz = 12.0;
                if (z.fl >= 1.0) {
                    fatti_.push_back(std::string(NOMI[i]) + ": FLUTTER");
                    cede(i);
                    continue;
                }
            } else {
                z.fl *= std::exp(-dt / 0.5);
            }
        }
        if (z.stadio == Stadio::deformata) vib = std::max(vib, 0.01), vib_hz = std::max(vib_hz, 3.0);
    }
    vibrazione_ = vib, vibrazione_hz_ = vib_hz, sovraccarico_ = spia;
    if (spia) riposo_ = false;
}

void Struttura::aggiungi_a(ContributoAero& c) const {
    if (riposo_) return;
    constexpr double S = 62.0;
    for (int i = 0; i < N_ZONE_STRUTTURA; ++i) {
        const Zona& z = zone_[static_cast<std::size_t>(i)];
        const double l = static_cast<double>(lato(i));
        if (z.stadio == Stadio::sana) continue;
        // deformata: uno scarto sul trim e un po' di resistenza; più va avanti, più pesa
        const double scarto = z.stadio == Stadio::deformata ? 0.001 : z.stadio == Stadio::cricca ? 0.0025 : z.stadio == Stadio::via_persa ? 0.006 : 0.0;
        if (scarto > 0.0) {
            c.dcd += scarto;
            if (!deriva(i)) c.dcll += l * scarto;   // da quella parte porta meno: rolla verso lì
            continue;
        }
        // ceduta: quel che è andato non porta, non comanda e non stabilizza
        if (ala_int(i)) {
            c.dcl -= 0.45, c.dcll += l * 0.16, c.dcd += 0.06, c.f_clda *= 0.3, c.f_clp *= 0.6;
        } else if (ala_est(i)) {
            c.dcl -= 0.12, c.dcll += l * 0.05, c.dcd += 0.015, c.f_clda *= 0.55, c.f_clp *= 0.8;
        } else if (deriva(i)) {
            c.f_cnb *= 0.55, c.f_cnr *= 0.6, c.f_cndr *= 0.5, c.dcd += 0.002;
        } else if (coda(i)) {
            // via le derive, e il momento dei motori non ha più dove scaricarsi
            c.f_cnb *= 0.25, c.f_cnr *= 0.3, c.f_cndr *= 0.1, c.dcd += 0.01, c.coda *= 0.7;
        }
    }
    c.dm -= massa_persa_;
    c.dx_cg += dx_cg_;
    (void)S;
}

void Struttura::colpo(ZonaStruttura zi, double e) {
    if (!r_.attiva) return;
    const int i = static_cast<int>(zi);
    Zona& z = zone_[static_cast<std::size_t>(i)];
    if (z.stadio == Stadio::ceduta) return;
    riposo_ = false;
    z.a = std::max(z.a, 0.03 + 0.3 * e);
    if (e > 0.85) {
        cambia(i, Stadio::via_persa, "COLPITA, UNA VIA DI CARICO PERSA");
    } else if (z.stadio == Stadio::sana || z.stadio == Stadio::deformata) {
        cambia(i, Stadio::cricca, "COLPITA, UNA CRICCA");
    }
}

bool Struttura::perduta() const {
    return zone_[0].stadio == Stadio::ceduta || zone_[1].stadio == Stadio::ceduta || zone_[6].stadio == Stadio::ceduta;
}

double Struttura::ore_riparazione() const {
    double ore = 0.0;
    for (const Zona& z : zone_) {
        const double h = z.stadio == Stadio::deformata ? d_.ore_deformata : z.stadio == Stadio::cricca ? d_.ore_cricca : z.stadio == Stadio::via_persa ? d_.ore_via : z.stadio == Stadio::ceduta ? d_.ore_ceduta : 0.0;
        ore = std::max(ore, h);   // le squadre lavorano insieme
    }
    return ore;
}

std::string Struttura::dopo_il_volo(double u) const {
    // Riga per riga: i rappezzi reggono un po' meno, e ogni tanto una cricca sfugge all'ispezione e resta lì
    std::string o;
    double w = u;
    for (int i = 0; i < N_ZONE_STRUTTURA; ++i) {
        const Zona& z = zone_[static_cast<std::size_t>(i)];
        w = std::fmod(w * 7.13 + 0.317, 1.0);
        double r = z.r_vecchio, a = 0.0;
        int stadio = 0;
        if (z.stadio != Stadio::sana) {
            r = std::min(r, d_.rappezzo);
            if (z.stadio == Stadio::cricca && w < d_.p_sfugge) stadio = static_cast<int>(Stadio::cricca), a = z.a;
        }
        if (r >= 1.0 && stadio == 0) continue;
        char b[64];
        std::snprintf(b, sizeof b, "%d,%d,%.4f,%.3f;", i, stadio, a, r);
        o += b;
    }
    return o;
}

void Struttura::riprendi(const std::string& testo) {
    std::size_t p = 0;
    while (p < testo.size()) {
        const std::size_t q = testo.find(';', p);
        if (q == std::string::npos) break;
        int i = -1, st = 0;
        double a = 0.0, r = 1.0;
        if (std::sscanf(testo.substr(p, q - p).c_str(), "%d,%d,%lf,%lf", &i, &st, &a, &r) == 4 && i >= 0 && i < N_ZONE_STRUTTURA) {
            Zona& z = zone_[static_cast<std::size_t>(i)];
            z.stadio = static_cast<Stadio>(st), z.a = a, z.r_vecchio = r;
            riposo_ = false;
        }
        p = q + 1;
    }
}

std::uint64_t Struttura::impronta() const {
    if (riposo_) return 0;
    std::uint64_t h = 1469598103934665603ull;
    for (const Zona& z : zone_) h = (h ^ static_cast<std::uint64_t>(z.stadio) ^ std::bit_cast<std::uint64_t>(z.a)) * 1099511628211ull;
    return h;
}

}  // namespace prizrak
