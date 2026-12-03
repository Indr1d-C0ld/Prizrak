// Il rifornimento in volo, seconda metà (correzione 0.90.1, regola rifornimento_0901; progetto docs/11 §6): il cestello della cisterna nel
// volo. Il tubo, il cestello, il contatto e il travaso stanno in app/cestello.hpp; qui la cisterna vista dal cestello (posa, assi, velocità,
// il tratto dritto che ha davanti), la sonda vista dal cestello (la testa, la sua velocità, la punta del muso), gli avvisi e il disegno del tubo
// e del cestello. Con la regola spenta niente di qui gira.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <numbers>
#include <string>

#include "grafica/camera.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
using A3 = std::array<double, 3>;
}

A3 VoloProva::testa_sonda() const {
    const auto& s = aereo_.stato();
    const auto o = aereo_.verso_mondo({SONDA_TESTA_CORPO[0], SONDA_TESTA_CORPO[1], SONDA_TESTA_CORPO[2]});
    return {s.x + o[0], s.y + o[1], s.z + o[2]};
}

A3 VoloProva::punta_muso() const {
    const auto& s = aereo_.stato();
    const auto o = aereo_.verso_mondo({MUSO_CORPO[0], MUSO_CORPO[1], MUSO_CORPO[2]});
    return {s.x + o[0], s.y + o[1], s.z + o[2]};
}

A3 VoloProva::vel_testa_sonda() const {
    // la velocità del baricentro rispetto al suolo, più la rotazione: ω × r negli assi del corpo
    const auto& s = aereo_.stato();
    const double rx = SONDA_TESTA_CORPO[0], ry = SONDA_TESTA_CORPO[1], rz = SONDA_TESTA_CORPO[2];
    const A3 c{s.u + s.qr * rz - s.r * ry, s.v + s.r * rx - s.p * rz, s.w + s.p * ry - s.qr * rx};
    const auto w = aereo_.verso_mondo(c);
    const auto vento = aereo_.vento();
    return {w[0] + vento[0], w[1] + vento[1], w[2]};
}

double VoloProva::dritto_cisterna(int volo, double t_s) const {
    // dal piano, dal punto dove la cisterna sta (la strada che segue): quanti secondi prima che la prua cambi di più di 2°; la cisterna viva
    // comincia a virare prima, perché punta un punto 12 s avanti. In virata (oltre 10° d'inclinazione) zero
    const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(volo)];
    double tau = t_s;
    if (voli_vivi_) voli_vivi_->tempo_piano(volo, tau);
    const double p0 = v.posa(tau).prua;
    double k = 0.0;
    for (; k <= 180.0; k += 1.0)
        if (tau + k > v.t_arrivo || std::abs(std::remainder(v.posa(tau + k).prua - p0, 360.0)) > 2.0) break;
    PosaVolo p;
    if (voli_vivi_ && voli_vivi_->posa(volo, p) && std::abs(p.rollio) > 10.0) return 0.0;
    return std::max(0.0, k - 13.0);
}

bool VoloProva::posa_cisterna(Cestello::PosaCisterna& c) const {
    if (!calendario_) return false;
    const int ic = calendario_->indice_cisterna();
    if (ic < 0) return false;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(ic)];
    if (!v.attivo(t_s)) return false;
    const PosaVolo p = posa_volo(ic, t_s, false);
    if (p.a_terra) return false;
    c.pos = {p.x, p.y, p.z};
    c.avanti = corpo_a_mondo(p.prua, p.beccheggio, p.rollio, {1, 0, 0});
    c.destra = corpo_a_mondo(p.prua, p.beccheggio, p.rollio, {0, 1, 0});
    c.giu = corpo_a_mondo(p.prua, p.beccheggio, p.rollio, {0, 0, 1});
    if (!voli_vivi_ || !voli_vivi_->velocita(ic, c.vel, c.aria)) {
        const double pr = p.prua * std::numbers::pi / 180.0, vh = std::sqrt(std::max(p.velocita * p.velocita - p.vz * p.vz, 0.0));
        c.vel = {std::sin(pr) * vh, std::cos(pr) * vh, p.vz};
        c.aria = c.vel;
    }
    c.tas = std::sqrt(c.aria[0] * c.aria[0] + c.aria[1] * c.aria[1] + c.aria[2] * c.aria[2]);
    c.ias = c.tas * std::sqrt(isa(p.z).rho / 1.225);
    const auto& tc = calendario_->cisterna();
    c.finestra = t_s >= tc.incontro && t_s <= tc.fine;
    c.dritto_s = dritto_cisterna(ic, t_s);
    c.h_suolo = p.z - terreno_.quota(p.x, p.y);
    return true;
}

bool VoloProva::piano_cisterna(double rispetto_s, PosaVolo& p) const {
    if (!calendario_) return false;
    const int ic = calendario_->indice_cisterna();
    if (ic < 0) return false;
    double tau = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    if (voli_vivi_) voli_vivi_->tempo_piano(ic, tau);
    p = calendario_->voli()[static_cast<std::size_t>(ic)].posa(tau + rispetto_s);
    return true;
}

bool VoloProva::rispetto_cisterna(double& dietro, double& lato, double& sotto) const {
    if (!regole_.rifornimento_0901 || !regole_.rifornimento_090) return false;
    Cestello::PosaCisterna c;
    if (!posa_cisterna(c)) return false;
    const auto& s = aereo_.stato();
    const A3 d{s.x - c.pos[0], s.y - c.pos[1], s.z - c.pos[2]};
    dietro = -(d[0] * c.avanti[0] + d[1] * c.avanti[1] + d[2] * c.avanti[2]);
    lato = d[0] * c.destra[0] + d[1] * c.destra[1] + d[2] * c.destra[2];
    sotto = d[0] * c.giu[0] + d[1] * c.giu[1] + d[2] * c.giu[2];
    return true;
}

void VoloProva::passo_cestello(double dt) {
    if (cherosene_vetro_s_ > 0.0) cherosene_vetro_s_ = std::max(0.0, cherosene_vetro_s_ - dt);   // 0.91: il velo si dirada
    if (!regole_.rifornimento_0901 || !regole_.rifornimento_090 || !calendario_ || calendario_->indice_cisterna() < 0) return;
    if (!cestello_carico_) {
        cestello_carico_ = true;
        cestello_.dati(DatiUpaz::carica(dati_ + "/aerei/cisterne/upaz.toml"));
    }
    if (!cestello_azzerato_) {
        // la prima volta della sortita che c'è una cisterna: le estrazioni e la turbolenza del cestello e della cisterna, coi loro semi
        cestello_azzerato_ = true;
        // 0.91 (regola rifornimento_091): i contatti sbagliati con le conseguenze, e i guasti del giorno che il cestello vede
        const EventiCisterna& g = eventi_.cisterna;
        const bool c091 = cisterna_091() && ordini_attivi() && g.c_e;
        cestello_.regola_091(regole_.rifornimento_091, c091 && g.guasto == GuastoCisterna::tubo, c091 && g.guasto == GuastoCisterna::valvola, c091 && g.guasto == GuastoCisterna::giunzione,
                             c091 && g.guasto == GuastoCisterna::luce ? g.luce : -1);
        cestello_.azzera(seme_sortita_ ^ 0xCE57E110ull, aereo_.turbolenza().w20());
    }
    if (voli_vivi_ && !voli_vivi_->cisterna_accesa()) voli_vivi_->cisterna_0901(true, seme_sortita_, aereo_.turbolenza().w20());
    Cestello::PosaCisterna c;
    if (!posa_cisterna(c)) return;
    // il vento alla quota della cisterna, una volta al secondo, per la sua guida (va con la regola del vento come quello del Prizrak)
    if (voli_vivi_ && passi_ % 60 == 0) {
        const auto w = regole_.vento ? meteo_ora_.vento_a(c.h_suolo) : std::array<double, 2>{0.0, 0.0};
        voli_vivi_->vento_cisterna(w[0], w[1]);
    }
    Cestello::SondaRicevitore s;
    s.testa = testa_sonda(), s.vel = vel_testa_sonda(), s.muso = punta_muso(), s.fuori = sonda_.fuori();
    const auto& q = aereo_.stato();
    const double distanza = std::sqrt((q.x - c.pos[0]) * (q.x - c.pos[0]) + (q.y - c.pos[1]) * (q.y - c.pos[1]) + (q.z - c.pos[2]) * (q.z - c.pos[2]));
    const double kg = cestello_.passo(static_cast<double>(passi_) / 60.0, dt, c, s, regole_.rifornimento_aiuto, sistemi_.spazio_serbatoi(), rif_kg_, distanza);
    if (kg > 0.0) cestello_.ricevuti(sistemi_.rifornisci(aereo_, kg));
    const double t_ora = static_cast<double>(passi_) / 60.0;
    // 0.91: la cisterna in modo normale dice quando il tubo è fuori (docs/11 §6.8, frasi composte)
    if (const int st = static_cast<int>(cestello_.stato()); st != cis_stato_prima_) {
        if (cestello_.stato() == Cestello::Stato::pronto && cis_stato_prima_ == static_cast<int>(Cestello::Stato::svolge))
            cisterna_dice("TUBO FUORI, AVVICINAMENTO AUTORIZZATO", {"CISTERNA: TUBO", "FUORI, AVANTI"});
        cis_stato_prima_ = st;
    }
    for (const std::string& f : cestello_.fatti()) {
        char b[96];
        if (f == "TRAVASO FINITO") {
            std::snprintf(b, sizeof b, "TRAVASO FINITO, PASSATI %.0f KG", cestello_.kg_dati());
            cisterna_dice(b, {"CISTERNA:", "TRAVASO FINITO"});
        }
        if (f.rfind("CESTELLO: INTERROTTO", 0) == 0) cisterna_dice("РАСЦЕП!", {"CISTERNA:", "RASCEP!"});
        // 0.91: i tempi per le frasi della radio
        if (f == "СЦЕПКА") t_aggancio_ = t_ora;
        if (f == "DISTACCO" || f.rfind("CESTELLO: INTERROTTO", 0) == 0) t_distacco_ = t_ora;
        // 0.91 (regola rifornimento_091; docs/11 §6.5): i contatti sbagliati e i guasti, con le loro conseguenze
        if (f == "CESTELLO STRAPPATO: RESTA SULLA SONDA") {
            sonda_.cestello_sulla_sonda();
            annota(f, {"CESTELLO", "SULLA SONDA"});
            continue;
        }
        if (f == "SONDA: PUNTA SPEZZATA") {
            sonda_.spezza_punta();
            annota(f, {"SONDA: PUNTA", "SPEZZATA"});
            continue;
        }
        if (f == "CHEROSENE SUL PARABREZZA" || f == "CHEROSENE DALLA GIUNZIONE") {
            cherosene_vetro_s_ = cestello_.dati().cherosene_vetro_s;
            annota(f, {"CHEROSENE SUL", "PARABREZZA"});
            continue;
        }
        if (f == "CHEROSENE NELLA PRESA") {
            aereo_.motore_pompaggio(0, cestello_.dati().pompaggio_s);   // la sonda sta a sinistra: la presa sinistra
            annota("CHEROSENE NELLA PRESA SINISTRA: POMPAGGIO", {"CHEROSENE NELLA", "PRESA: POMPAGGIO"});
            continue;
        }
        if (f.rfind("URTO COL CESTELLO", 0) == 0) {
            sistemi_.colpisci(SistemiAereo::Sistema::rivestimento, aereo_);
            if (f.find("PARABREZZA") != std::string::npos) parabrezza_incrinato_ = true;
            annota(f, {"URTO COL", f.find("PARABREZZA") != std::string::npos ? "CESTELLO: VETRO" : "CESTELLO: MUSO"});
            continue;
        }
        if (f.rfind("CISTERNA: CESTELLO PERSO", 0) == 0) {
            annota(f, {"CISTERNA:", "HA CHIUSO"});
            continue;
        }
        if (f == "СЦЕПКА") {
            std::snprintf(b, sizeof b, "СЦЕПКА: AGGANCIATI, CHIUSURA %.1f M/S", cestello_.ultima_chiusura());
            std::string r = b;
            std::replace(r.begin(), r.end(), '.', ',');
            annota(r, {"СЦЕПКА"});
        } else if (f == "DISTACCO") {
            std::snprintf(b, sizeof b, "DISTACCO, ARRETRANDO A %.1f M/S", std::abs(cestello_.ultimo_distacco_ms()));
            std::string r = b;
            std::replace(r.begin(), r.end(), '.', ',');
            annota(r, {"DISTACCO"});
        } else if (f == "TRAVASO FINITO") {
            std::snprintf(b, sizeof b, "TRAVASO FINITO: PASSATI %.0f KG", cestello_.kg_dati());
            annota(b, {"TRAVASO FINITO"});
        } else if (f.rfind("CESTELLO: NIENTE AGGANCIO", 0) == 0) {
            const auto& t = cestello_.storia().back();
            if (t.esito == Cestello::Esito::troppo_veloce || t.esito == Cestello::Esito::frusta) annota(f, {"SONDA:", "TROPPO VELOCI"});
            else annota(f, {"NIENTE AGGANCIO"});
        } else if (f.rfind("CESTELLO: INTERROTTO", 0) == 0) {
            annota(f, {"CESTELLO:", "INTERROTTO"});
        } else if (f.rfind("CISTERNA:", 0) == 0) {
            annota(f, {"CISTERNA:", "HA CHIUSO"});
        } else {
            annota(f);
        }
    }
    cestello_.fatti().clear();
}

void VoloProva::prova_aggancia() {
    if (!cestello_attivo()) return;
    Cestello::SondaRicevitore s;
    s.testa = testa_sonda(), s.vel = vel_testa_sonda(), s.muso = punta_muso(), s.fuori = true;
    cestello_.prova_aggancia(static_cast<double>(passi_) / 60.0, s);
}

// Il tubo e il cestello dallo stato: un modello rifatto a ogni disegno, posato sulla finestra di coda del contenitore. Il tubo è una spezzata
// che pende con la sua freccia; il cestello un tronco di cono a otto facce, la bocca larga indietro (0,6 m, STIMA). Solo disegno
void VoloProva::disegna_cestello(Tela& t, const Camera& cam) {
    // 0.91: il cestello strappato resta sulla sonda: si disegna lì, la bocca indietro verso il pilota, con un mozzicone di tubo strappato
    const bool sulla_sonda = cestello_attivo() && sonda_.cestello_sopra();
    if (!cestello_attivo() || (!cestello_.fuori() && !sulla_sonda) || !resa_) return;
    if (!mod_cestello_) {
        const std::string f = dati_ + "/modelli/unita/u322_su_24m_upaz.toml";
        if (!std::filesystem::exists(f)) return;
        const Modello m = Modello::carica(f);
        mod_cestello_ = std::make_unique<Modello>();
        mod_cestello_->nome = "tubo e cestello", mod_cestello_->categoria = "velivolo", mod_cestello_->materiali = m.materiali;
        mod_cestello_->chiuso = false;
    }
    Modello& m = *mod_cestello_;
    int metallo = 0, chiaro = 0;
    for (std::size_t i = 0; i < m.materiali.size(); ++i) {
        if (m.materiali[i].nome == "metallo") metallo = static_cast<int>(i);
        if (m.materiali[i].nome == "contenitore") chiaro = static_cast<int>(i);
    }
    m.vertici.clear(), m.facce.clear(), m.materiale_faccia.clear();
    A3 o = cestello_.uscita(), b = cestello_.bocca(), a = cestello_.asse();
    if (sulla_sonda) {
        a = aereo_.verso_mondo({1.0, 0.0, 0.0});
        const A3 tt = testa_sonda();
        b = {tt[0] - a[0] * 0.3, tt[1] - a[1] * 0.3, tt[2] - a[2] * 0.3};
        o = {b[0] + a[0] * 2.4, b[1] + a[1] * 2.4, b[2] + a[2] * 2.4 + 0.3};   // il tubo strappato: un metro e mezzo davanti all'attacco
    }
    // nel modello: x a nord, y a est, z in su (prua 0)
    const auto vertice = [&m, &o](const A3& p) {
        m.vertici.push_back(static_cast<float>(p[1] - o[1])), m.vertici.push_back(static_cast<float>(p[0] - o[0])), m.vertici.push_back(static_cast<float>(p[2] - o[2]));
        return static_cast<int>(m.vertici.size() / 3 - 1);
    };
    const auto unita = [](A3 p) {
        const double n = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]);
        return n > 1e-9 ? A3{p[0] / n, p[1] / n, p[2] / n} : A3{0, 0, 1};
    };
    const auto vett = [](const A3& p, const A3& q) { return A3{p[1] * q[2] - p[2] * q[1], p[2] * q[0] - p[0] * q[2], p[0] * q[1] - p[1] * q[0]}; };
    // il cestello: la bocca e l'attacco, 0,9 m più avanti
    const double lungo = 0.9, r0 = cestello_.dati().bocca_m / 2.0, r1 = 0.12;
    const A3 att{b[0] + a[0] * lungo, b[1] + a[1] * lungo, b[2] + a[2] * lungo};
    const auto anello = [&](const A3& c, const A3& ax, double r, int n) {
        const A3 e1 = unita(vett(ax, A3{0, 0, 1})), e2 = vett(e1, ax);
        std::vector<int> k;
        for (int i = 0; i < n; ++i) {
            const double g = 2.0 * std::numbers::pi * (i + 0.5) / n;
            k.push_back(vertice({c[0] + (e1[0] * std::cos(g) + e2[0] * std::sin(g)) * r, c[1] + (e1[1] * std::cos(g) + e2[1] * std::sin(g)) * r, c[2] + (e1[2] * std::cos(g) + e2[2] * std::sin(g)) * r}));
        }
        return k;
    };
    const std::vector<int> bocca = anello(b, a, r0, 8), testa = anello(att, a, r1, 8);
    for (std::size_t i = 0; i < 8; ++i) {
        m.facce.push_back({bocca[i], bocca[(i + 1) % 8], testa[(i + 1) % 8], testa[i]});
        m.materiale_faccia.push_back(i % 2 ? metallo : chiaro);   // il traliccio: strisce alterne
    }
    // il tubo: dalla finestra all'attacco, con la sua freccia verso il basso, in otto tratti a sezione quadrata di 12 cm
    const A3 corda{att[0] - o[0], att[1] - o[1], att[2] - o[2]};
    const A3 asse_tubo = unita(corda);
    const A3 giu = unita(vett(vett(corda, A3{0, 0, -1}), corda));
    const double freccia = sulla_sonda ? 0.0 : cestello_.freccia_m();
    std::vector<int> prima;
    for (int k = 0; k <= 8; ++k) {
        const double u = k / 8.0, f = 4.0 * freccia * u * (1.0 - u);
        const A3 c{o[0] + corda[0] * u + giu[0] * f, o[1] + corda[1] * u + giu[1] * f, o[2] + corda[2] * u + giu[2] * f};
        const std::vector<int> q = anello(c, asse_tubo, 0.06, 4);
        if (!prima.empty())
            for (std::size_t i = 0; i < 4; ++i) {
                m.facce.push_back({prima[i], prima[(i + 1) % 4], q[(i + 1) % 4], q[i]});
                m.materiale_faccia.push_back(metallo);
            }
        prima = q;
    }
    m.raggio = static_cast<float>((sulla_sonda ? 3.0 : cestello_.corda()) + 2.0);
    Istanza io;
    io.modello = &m;
    io.x = o[0], io.y = o[1], io.z = o[2];
    resa_->disegna_istanze(t, cam, std::vector<Istanza>{std::move(io)}, 0.0);
}

}  // namespace prizrak
