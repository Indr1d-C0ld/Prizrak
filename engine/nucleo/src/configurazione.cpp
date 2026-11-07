#include "nucleo/configurazione.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {
constexpr double GRADI = std::numbers::pi / 180.0;
constexpr double G0 = 9.80665;

double interpola(const std::vector<std::array<double, 2>>& t, double x) {
    if (t.empty()) return 1.0;
    if (x <= t.front()[0]) return t.front()[1];
    if (x >= t.back()[0]) return t.back()[1];
    for (std::size_t i = 1; i < t.size(); ++i)
        if (x <= t[i][0]) return t[i - 1][1] + (t[i][1] - t[i - 1][1]) * (x - t[i - 1][0]) / (t[i][0] - t[i - 1][0]);
    return t.back()[1];
}

std::vector<std::array<double, 2>> coppie(const toml::node_view<const toml::node>& n, std::vector<std::array<double, 2>> di_serie) {
    const auto* a = n.as_array();
    if (!a) return di_serie;
    std::vector<std::array<double, 2>> o;
    for (const auto& e : *a)
        if (const auto* c = e.as_array(); c && c->size() == 2) o.push_back({(*c)[0].value_or(0.0), (*c)[1].value_or(0.0)});
    return o;
}
}  // namespace

DatiConfigurazione DatiConfigurazione::carica(const std::string& percorso) {
    DatiConfigurazione d;
    if (!std::filesystem::exists(percorso)) return d;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    const toml::node_view<const toml::node> r{t};
    d.baricentro_x = r["baricentro_x_m"].value_or(d.baricentro_x);
    const auto f = r["flap"];
    if (const auto* a = f["tacche_deg"].as_array()) {
        d.flap_tacche.clear();
        for (const auto& e : *a) d.flap_tacche.push_back(e.value_or(0.0));
    }
    d.flap_t = f["t_corsa_s"].value_or(d.flap_t);
    d.flap_dcl = f["dcl_pieno"].value_or(d.flap_dcl);
    d.flap_dcd = f["dcd_pieno"].value_or(d.flap_dcd);
    d.flap_dcm = f["dcm_pieno"].value_or(d.flap_dcm);
    d.flap_dcll = f["dcll_asimmetria"].value_or(d.flap_dcll);
    d.flap_y = f["y_m"].value_or(d.flap_y);
    d.flap_limite = coppie(f["limite_kmh"], d.flap_limite);
    d.flap_danno = f["danno_oltre"].value_or(d.flap_danno);
    d.flap_strappo = f["strappo_oltre"].value_or(d.flap_strappo);
    const auto q = r["aerofreno"];
    d.af_area = q["area_m2"].value_or(d.af_area);
    d.af_corda = q["corda_m"].value_or(d.af_corda);
    d.af_x = q["cerniera_x_m"].value_or(d.af_x);
    d.af_z = q["cerniera_z_sopra_cg_m"].value_or(d.af_z);
    d.af_max = q["delta_max_deg"].value_or(d.af_max);
    d.af_t_ap = q["t_apertura_s"].value_or(d.af_t_ap);
    d.af_t_ch = q["t_chiusura_s"].value_or(d.af_t_ch);
    d.af_t_ferma = q["t_chiusura_ferma_s"].value_or(d.af_t_ferma);
    d.af_cn50 = q["cn50"].value_or(d.af_cn50);
    d.af_esp = q["cn_esp"].value_or(d.af_esp);
    d.af_q_b = q["q_blowback_pa"].value_or(d.af_q_b);
    d.af_alfa_chiude = q["alfa_chiude_deg"].value_or(d.af_alfa_chiude);
    d.af_alfa_riapre = q["alfa_riapre_deg"].value_or(d.af_alfa_riapre);
    d.af_f_alfa = coppie(q["fattore_alfa"], d.af_f_alfa);
    d.af_f_mach = coppie(q["fattore_mach"], d.af_f_mach);
    d.af_coda = q["coda_efficacia_max"].value_or(d.af_coda);
    d.af_buffet = q["buffet_g_rms"].value_or(d.af_buffet);
    d.af_buffet_max = q["buffet_max_g"].value_or(d.af_buffet_max);
    d.af_strappo_q = q["strappo_q_pa"].value_or(d.af_strappo_q);
    d.af_vano = q["vano_dcd"].value_or(d.af_vano);
    const auto c = r["carrello"];
    d.cr_t_portello = c["t_portello_s"].value_or(d.cr_t_portello);
    d.cr_t_scende = c["t_scende_s"].value_or(d.cr_t_scende);
    d.cr_t_blocco = c["t_blocco_s"].value_or(d.cr_t_blocco);
    d.cr_t_sale = c["t_sale_s"].value_or(d.cr_t_sale);
    d.cr_v_rientro = c["v_comando_rientro_kmh"].value_or(d.cr_v_rientro);
    d.cr_v_estratto = c["v_estratto_kmh"].value_or(d.cr_v_estratto);
    d.cr_incastra = c["v_rientro_incastra"].value_or(d.cr_incastra);
    d.cr_mach = c["mach_carichi"].value_or(d.cr_mach);
    d.cr_v_picco = c["v_rottura_picco_kmh"].value_or(d.cr_v_picco);
    if (const auto* a = c["v_portelli_kmh"].as_array(); a && a->size() == 2) d.cr_v_port0 = (*a)[0].value_or(d.cr_v_port0), d.cr_v_port1 = (*a)[1].value_or(d.cr_v_port1);
    d.cr_v_gamba = c["v_gamba_kmh"].value_or(d.cr_v_gamba);
    d.cr_dq_vano = c["dq_vano"].value_or(d.cr_dq_vano);
    if (const auto* a = c["emergenza_kmh"].as_array(); a && a->size() == 2) d.em_v0 = (*a)[0].value_or(d.em_v0), d.em_v1 = (*a)[1].value_or(d.em_v1);
    d.em_t = c["emergenza_t_s"].value_or(d.em_t);
    d.em_rit = c["emergenza_ritardo_principali_s"].value_or(d.em_rit);
    d.em_p = c["emergenza_p"].value_or(d.em_p);
    d.em_p_fuori = c["emergenza_p_fuori"].value_or(d.em_p_fuori);
    d.em_p_tent = c["emergenza_p_tentativo"].value_or(d.em_p_tent);
    const auto su = r["suolo"];
    d.su_mu_rot = su["mu_rotolamento"].value_or(d.su_mu_rot);
    d.su_mu_freni = su["mu_freni"].value_or(d.su_mu_freni);
    d.su_mu_lat = su["mu_laterale"].value_or(d.su_mu_lat);
    d.su_mu_rot_erba = su["mu_rotolamento_erba"].value_or(d.su_mu_rot_erba);
    d.su_mu_freni_erba = su["mu_freni_erba"].value_or(d.su_mu_freni_erba);
    d.su_mu_lat_erba = su["mu_laterale_erba"].value_or(d.su_mu_lat_erba);
    d.su_freno = su["freno_n"].value_or(d.su_freno);
    if (const auto* a = su["sterzo_deg"].as_array(); a && a->size() == 2) d.su_sterzo0 = (*a)[0].value_or(d.su_sterzo0), d.su_sterzo1 = (*a)[1].value_or(d.su_sterzo1);
    if (const auto* a = su["sterzo_kmh"].as_array(); a && a->size() == 2) d.su_v0 = (*a)[0].value_or(d.su_v0), d.su_v1 = (*a)[1].value_or(d.su_v1);
    d.su_rottura = su["contatto_rottura_m_s"].value_or(d.su_rottura);
    d.su_erba_kmh = su["fuori_pista_rottura_kmh"].value_or(d.su_erba_kmh);
    if (const auto* a = c["gamba"].as_array(); a && a->size() == 3) {
        d.gambe.clear();
        for (const auto& e : *a) {
            const toml::node_view<const toml::node> g{e};
            Gamba q2;
            q2.nome = g["nome"].value_or(std::string{});
            q2.x = g["x_m"].value_or(q2.x), q2.y = g["y_m"].value_or(q2.y), q2.z = g["z_m"].value_or(q2.z);
            q2.dq = g["dq"].value_or(q2.dq), q2.dq_portello = g["dq_portello"].value_or(q2.dq_portello), q2.dq_traverso = g["dq_traverso"].value_or(q2.dq_traverso);
            q2.k = g["k_n_m"].value_or(q2.k), q2.c = g["c_n_s_m"].value_or(q2.c);
            d.gambe.push_back(std::move(q2));
        }
    }
    return d;
}

double Configurazione::v_eff(const AriaConfigurazione& a) const {
    // i carichi su gambe e portelli crescono con q e anche col Mach: la prova NASA sul T-38 [A]
    return a.ias_kmh * std::sqrt(1.0 + d_.cr_mach * std::max(0.0, a.mach - 0.45));
}

bool Configurazione::gamba_in_moto(int i) const {
    switch (gambe_[i].stato) {
        case StatoGamba::apre: case StatoGamba::scende: case StatoGamba::blocco: case StatoGamba::sblocco: case StatoGamba::sale: case StatoGamba::chiude: return true;
        default: return false;
    }
}

bool Configurazione::carrello_fuori() const {
    for (const Gamba& g : gambe_)
        if (g.g > 0.02 || g.p > 0.02 || g.portello_perso) return true;
    return false;
}

void Configurazione::passo_flap(const ComandiConfigurazione& c, const AriaConfigurazione& a, double dt) {
    const int tacca = std::clamp(c.flap_tacca, 0, static_cast<int>(d_.flap_tacche.size()) - 1);
    const double voluto = d_.flap_tacche[static_cast<std::size_t>(tacca)];
    const double concesso = interpola(d_.flap_limite, a.ias_kmh);
    const double fattore = a.impianti >= 2 ? 1.0 : a.impianti == 1 ? 0.5 : 0.0;
    const double corsa = d_.flap_tacche.back() / std::max(d_.flap_t, 0.1);
    for (int i = 0; i < 2; ++i) {
        Flap& f = flap_[i];
        if (f.strappato) continue;
        if (!f.bloccato && fattore > 0.0) {
            const double verso = std::min(voluto, concesso);
            const double passo = corsa * fattore * dt;
            f.delta += std::clamp(verso - f.delta, -passo, passo);
        }
        // Se non cede, l'aria gli fa male. Il limite della posizione in cui sta, non di quella voluta
        if (f.delta < 2.0) {
            f.oltre_s = 0.0;
            continue;
        }
        double limite = d_.flap_limite.back()[0];
        for (const auto& p : d_.flap_limite)
            if (f.delta >= p[1]) {
                limite = p[0];
                break;
            }
        if (a.ias_kmh > limite * d_.flap_strappo) {
            f.strappato = true;
            f.delta = 0.0;
            fatti_.push_back(i == 0 ? "FLAP SINISTRO STRAPPATO" : "FLAP DESTRO STRAPPATO");
            ++pezzi_;
        } else if (a.ias_kmh > limite * d_.flap_danno) {
            f.oltre_s += dt;
            if (f.oltre_s > 1.0 && !f.bloccato) {
                f.bloccato = true;
                fatti_.push_back(i == 0 ? "FLAP SINISTRO BLOCCATO: TROPPO VELOCI" : "FLAP DESTRO BLOCCATO: TROPPO VELOCI");
            }
        } else {
            f.oltre_s = 0.0;
        }
    }
}

void Configurazione::passo_aerofreno(const ComandiConfigurazione& c, const AriaConfigurazione& a, double dt) {
    Aerofreno& f = af_;
    if (f.strappato) return;
    if (f.bloccato) {
        if (a.q > d_.af_strappo_q && f.delta > 1.0) {
            f.strappato = true;
            f.delta = 0.0;
            fatti_.push_back("AEROFRENO STRAPPATO");
            ++pezzi_;
        }
        return;
    }
    // Si chiude da solo: l'aria che lo spinge, l'incidenza alta, senza idraulica o senza corrente. Nessuna logica per il carrello (§A4)
    if (a.alfa >= d_.af_alfa_chiude) f.alfa_chiuso = true;
    if (a.alfa <= d_.af_alfa_riapre) f.alfa_chiuso = false;
    const bool puo = c.aerofreno && a.impianti > 0 && a.corrente && !f.alfa_chiuso;
    const double forza = a.impianti >= 2 ? 1.0 : 0.7;   // STIMA: con un impianto solo, meno pressione
    const double lim = a.q > 1.0 ? d_.af_max * std::min(1.0, std::pow(d_.af_q_b * forza / a.q, 1.0 / d_.af_esp)) : d_.af_max;
    const double verso = puo ? std::min(d_.af_max, lim) : 0.0;
    if (verso > f.delta) {
        const double passo = d_.af_max / d_.af_t_ap * (a.impianti >= 2 ? 1.0 : 0.5) * dt;
        f.delta = std::min(f.delta + passo, verso);
    } else {
        const double t = a.q >= 2000.0 ? d_.af_t_ch : d_.af_t_ferma;
        f.delta = std::max(f.delta - d_.af_max / t * dt, verso);
    }
}

void Configurazione::passo_gamba(int i, const ComandiConfigurazione& c, const AriaConfigurazione& a, double dt) {
    Gamba& g = gambe_[i];
    const auto nome = [&](const char* cosa) { return "GAMBA " + d_.gambe[static_cast<std::size_t>(i)].nome + ": " + cosa; };
    if (g.stato == StatoGamba::strappata) return;
    const double v = v_eff(a);
    // i portelli aperti soffrono fra i 550 e i 650: il primo se ne va a 650
    if (g.p > 0.02 && !g.portello_perso && v > d_.cr_v_port0) {
        g.danno_portello += (v - d_.cr_v_port0) / std::max(d_.cr_v_port1 - d_.cr_v_port0, 1.0) * dt;
        if (v >= d_.cr_v_port1 || g.danno_portello >= 1.0) {
            g.portello_perso = true;
            g.p = 0.0;
            fatti_.push_back(nome("PORTELLO PERSO"));
            ++pezzi_;
        }
    }
    // Colpita, cresce col vento mentre è fuori: la stessa legge delle cricche della struttura, con un carico V/V_gamba. STIMA
    if (g.cricca > 0.0 && g.g > 0.02) {
        const double l = v / d_.cr_v_gamba;
        g.cricca += 0.05 * l * l * l * std::sqrt(g.cricca) * dt;
    }
    // la gamba regge fin qui
    if (g.g > 0.02 && (v > d_.cr_v_gamba || g.cricca >= 1.0)) {
        g.stato = StatoGamba::strappata;
        g.g = 0.0;
        g.portello_perso = true;
        fatti_.push_back(nome("STRAPPATA"));
        ++pezzi_;
        return;
    }
    const double idr = a.impianti >= 2 ? 1.0 : a.impianti == 1 ? 1.5 : 1e9;   // più lento con un impianto solo; senza, fermo
    g.t += dt;
    const auto cambia = [&](StatoGamba s) { g.stato = s, g.t = 0.0; };
    switch (g.stato) {
        case StatoGamba::su:
            g.g = 0.0, g.p = 0.0;
            if (c.carrello_giu && a.impianti > 0) cambia(StatoGamba::apre);
            break;
        case StatoGamba::apre:
            if (!c.carrello_giu) {
                cambia(StatoGamba::chiude);
                break;
            }
            g.p = std::min(1.0, g.p + dt / (d_.cr_t_portello * idr));
            if (g.p >= 1.0) {
                // estrarre oltre il picco: l'impianto non ce la fa, resta dov'è
                if (v > d_.cr_v_picco) {
                    cambia(StatoGamba::incastrata);
                    fatti_.push_back(nome("TROPPO VELOCI PER ESTRARLA, INCASTRATA"));
                    idraulica_ceduta_ = true;   // la prova del T-38: a 1,31 volte il limite cede l'impianto che spinge
                } else {
                    cambia(StatoGamba::scende);
                }
            }
            break;
        case StatoGamba::scende:
            if (g.em) {
                if (a.t < g.em_da) break;
                g.g = std::min(1.0, g.g + dt / d_.em_t);
                g.p = 1.0;
            } else {
                if (!c.carrello_giu) {
                    cambia(StatoGamba::sale);
                    break;
                }
                g.g = std::min(1.0, g.g + dt / (d_.cr_t_scende * idr));
            }
            if (g.g >= 1.0) cambia(StatoGamba::blocco);
            break;
        case StatoGamba::blocco:
            if (g.t >= d_.cr_t_blocco) {
                cambia(StatoGamba::giu);
            }
            break;
        case StatoGamba::giu:
            // bloccata giù: il portello si richiude, per quanto può
            g.g = 1.0;
            if (!g.em) g.p = std::max(0.0, g.p - dt / d_.cr_t_portello);
            if (!c.carrello_giu && !g.em && a.impianti > 0) cambia(StatoGamba::sblocco);
            break;
        case StatoGamba::sblocco:
            g.p = std::min(1.0, g.p + dt / d_.cr_t_portello);
            if (g.t >= d_.cr_t_blocco) cambia(StatoGamba::sale);
            break;
        case StatoGamba::sale: {
            if (c.carrello_giu) {
                cambia(StatoGamba::scende);
                break;
            }
            // oltre il limite sale sempre più piano; oltre il 15% si ferma finché non si rallenta [MiG-21 art. 49]
            if (v > d_.cr_v_rientro * d_.cr_incastra) break;
            const double piano = std::max(1.0, (v / d_.cr_v_rientro) * (v / d_.cr_v_rientro));
            g.g = std::max(0.0, g.g - dt / (d_.cr_t_sale * idr * piano));
            if (g.g <= 0.0) cambia(StatoGamba::chiude);
            break;
        }
        case StatoGamba::chiude:
            g.p = std::max(0.0, g.p - dt / (d_.cr_t_portello * idr));
            if (c.carrello_giu && a.impianti > 0) cambia(StatoGamba::apre);
            else if (g.p <= 0.0) cambia(StatoGamba::su);
            break;
        case StatoGamba::pendente:
            // sganciata, senza blocco: resta fuori e fa la sua parte. Si può provare a rimetterla dentro
            g.g = std::min(1.0, g.g + dt / d_.em_t);
            g.p = 1.0;
            break;
        case StatoGamba::incastrata:
            // si è rallentato: riprende
            if (v <= d_.cr_v_rientro && a.impianti > 0) cambia(c.carrello_giu ? StatoGamba::scende : StatoGamba::sale);
            break;
        case StatoGamba::strappata:
            break;
    }
}

void Configurazione::forze(const AriaConfigurazione& a) {
    ContributoAero& o = uscita_;
    o = {};
    // i flap: la portanza e il loro momento al centro; l'asimmetria fa rollio e, con la resistenza, imbardata
    const double d0 = std::max(d_.flap_tacche.back(), 1.0);
    const double fs = flap_[0].strappato ? 0.0 : flap_[0].delta / d0, fd = flap_[1].strappato ? 0.0 : flap_[1].delta / d0;
    o.dcl = d_.flap_dcl * (fs + fd) / 2.0;
    o.dcm = d_.flap_dcm * (fs + fd) / 2.0;
    o.dcd = d_.flap_dcd * (fs * fs + fd * fd) / 2.0;
    o.dcll = -d_.flap_dcll * (fd - fs);   // il destro più giù alza l'ala destra: rollio a sinistra
    for (int i = 0; i < 2; ++i)
        if (flap_[i].strappato) o.dcd += d_.flap_dcd * 0.25;   // STIMA: quel che resta del bordo d'uscita
    o.dcd += af_.strappato ? d_.af_vano : 0.0;
    // l'aerofreno: una forza normale al pannello, al centro del pannello
    if (af_.delta > 0.0) {
        const double dl = af_.delta * GRADI;
        const double cn = d_.af_cn50 * std::pow(af_.delta / d_.af_max, d_.af_esp) * interpola(d_.af_f_alfa, a.alfa) * interpola(d_.af_f_mach, a.mach);
        const double n = cn * d_.af_area;
        const double xc = d_.baricentro_x - d_.af_x - d_.af_corda / 2.0 * std::cos(dl), zc = -d_.af_z - d_.af_corda / 2.0 * std::sin(dl);
        const double fx = -n * std::sin(dl), fz = n * std::cos(dl);
        o.fx_q += fx, o.fz_q += fz;
        o.m_q += zc * fx - xc * fz;
        o.coda = 1.0 - d_.af_coda * std::min(af_.delta / d_.af_max, 1.0);
        // il prurito: 10 Hz, proporzionale a q e all'apertura. MiG-21, «prurito»
        const double ampiezza = std::min(d_.af_buffet * a.q / 30000.0 * af_.delta / d_.af_max, d_.af_buffet_max) * std::numbers::sqrt2;
        o.fz_n = a.massa * G0 * ampiezza * std::sin(2.0 * std::numbers::pi * 10.0 * a.t);
    }
    // le gambe: ognuna la sua resistenza, dov'è. Da qui, da sola, la derapata di una gamba sola
    for (int i = 0; i < 3; ++i) {
        const Gamba& g = gambe_[i];
        const DatiConfigurazione::Gamba& q = d_.gambe[static_cast<std::size_t>(i)];
        double dq = g.g * q.dq + g.p * q.dq_portello;
        if (g.stato == StatoGamba::incastrata) dq = std::max(dq, g.g * q.dq_traverso);
        if (g.portello_perso) dq += d_.cr_dq_vano;
        if (dq <= 0.0) continue;
        const double z = q.z * g.g;   // rientrando, il braccio si accorcia
        o.fx_q -= dq;
        o.m_q += z * -dq;
        o.n_q += q.y * dq;
    }
}

void Configurazione::passo(const ComandiConfigurazione& c, const AriaConfigurazione& a, double dt) {
    // Tutto dentro e nessun comando: non si fa nemmeno il conto. Di serie il volo resta bit per bit quello di prima
    if (riposo_ && c.flap_tacca == 0 && !c.aerofreno && !c.carrello_giu) return;
    passo_flap(c, a, dt);
    passo_aerofreno(c, a, dt);
    for (int i = 0; i < 3; ++i) passo_gamba(i, c, a, dt);
    forze(a);
    riposo_ = !carrello_fuori() && af_.delta <= 0.0 && flap_[0].delta <= 0.0 && flap_[1].delta <= 0.0 && !c.aerofreno && !c.carrello_giu && c.flap_tacca == 0 && !af_.strappato &&
              !flap_[0].strappato && !flap_[1].strappato && !af_.bloccato && !flap_[0].bloccato && !flap_[1].bloccato;
    for (const Gamba& g : gambe_) riposo_ = riposo_ && g.stato == StatoGamba::su;
    if (riposo_) uscita_ = {};
}

bool Configurazione::emergenza(const AriaConfigurazione& a, const std::array<double, 3>& u) {
    if (tentativi_ >= 3) {
        fatti_.push_back("CARRELLO D'EMERGENZA: TENTATIVI FINITI");
        return false;
    }
    ++tentativi_;
    bombola_ = true;
    riposo_ = false;
    const bool nel_campo = a.ias_kmh >= d_.em_v0 && a.ias_kmh <= d_.em_v1;
    const bool g_alterni = a.nz >= 2.0 || a.nz <= 0.0;
    const double p = (nel_campo ? d_.em_p : d_.em_p_fuori) + (tentativi_ - 1 + (g_alterni ? 1 : 0)) * d_.em_p_tent;
    int libere = 0;
    for (int i = 0; i < 3; ++i) {
        Gamba& g = gambe_[i];
        if (g.stato != StatoGamba::su && g.stato != StatoGamba::apre && g.stato != StatoGamba::chiude && g.stato != StatoGamba::sale) continue;
        if (u[static_cast<std::size_t>(i)] >= p) continue;
        g.stato = StatoGamba::scende;
        g.em = true;
        g.p = 1.0;
        g.t = 0.0;
        // prima l'anteriore
        g.em_da = a.t + (i == 0 ? 0.0 : d_.em_rit);
        ++libere;
    }
    fatti_.push_back("CARRELLO D'EMERGENZA: " + std::to_string(libere) + (libere == 1 ? " GAMBA SBLOCCATA" : " GAMBE SBLOCCATE"));
    return true;
}

void Configurazione::colpo(int quale, double u) {
    riposo_ = false;
    if (quale == 0 || quale == 1) {
        Flap& f = flap_[quale];
        const char* lato = quale == 0 ? "SINISTRO" : "DESTRO";
        if (f.strappato) return;
        if (u < 0.3) {
            f.strappato = true;
            f.delta = 0.0;
            fatti_.push_back(std::string("FLAP ") + lato + " STRAPPATO");
            ++pezzi_;
        } else {
            f.bloccato = true;
            fatti_.push_back(std::string("FLAP ") + lato + " BLOCCATO");
        }
    } else if (quale == 2) {
        if (af_.strappato) return;
        if (u < 0.3) {
            af_.strappato = true;
            af_.delta = 0.0;
            fatti_.push_back("AEROFRENO STRAPPATO");
            ++pezzi_;
        } else {
            af_.bloccato = true;
            fatti_.push_back("AEROFRENO BLOCCATO");
        }
    } else if (quale >= 3 && quale <= 5) {
        Gamba& g = gambe_[quale - 3];
        const std::string nome = "GAMBA " + d_.gambe[static_cast<std::size_t>(quale - 3)].nome;
        if (g.stato == StatoGamba::strappata) return;
        if (g.stato == StatoGamba::su) {
            // il gancio rotto: la gamba viene giù da sola, e fuori fa la sua resistenza. È il guasto di una gamba sola
            g.stato = StatoGamba::pendente;
            fatti_.push_back(nome + ": GANCIO ROTTO, È FUORI");
        } else if (u < 0.5) {
            g.stato = StatoGamba::incastrata;
            fatti_.push_back(nome + ": INCASTRATA");
        } else {
            // a stadi: non si strappa subito, comincia a cedere. Regge finché il vento non la finisce
            g.cricca = std::max(g.cricca, 0.05 + 0.4 * u);
            fatti_.push_back(nome + ": COLPITA, GIOCO NELL'ATTACCO");
        }
    }
}

void Configurazione::tutto_giu() {
    for (Gamba& g : gambe_) g.stato = StatoGamba::giu, g.g = 1.0, g.p = 0.0;
    riposo_ = false;
    forze({});
}

void Configurazione::gamba_cede(int i, const char* perche) {
    Gamba& g = gambe_[i];
    if (g.stato == StatoGamba::strappata) return;
    g.stato = StatoGamba::strappata;
    g.g = 0.0;
    g.portello_perso = true;
    fatti_.push_back("GAMBA " + d_.gambe[static_cast<std::size_t>(i)].nome + ": " + perche);
    ++pezzi_;
}

std::uint64_t Configurazione::impronta() const {
    if (riposo_) return 0;
    std::uint64_t h = 1469598103934665603ull;
    const auto mescola = [&h](double v) { h = (h ^ std::bit_cast<std::uint64_t>(v)) * 1099511628211ull; };
    mescola(flap_[0].delta), mescola(flap_[1].delta), mescola(af_.delta);
    for (const Gamba& g : gambe_) mescola(g.g), mescola(g.p);
    return h;
}

}  // namespace prizrak
