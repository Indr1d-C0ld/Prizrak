// Armi e reazione NATO (nodo 82, regola nato_082): le armi in volo, i loro esiti sul Prizrak e le armi dei caccia. Vedi nato.hpp.
// Livello di gioco (docs/07 §2): i missili sono punti materiali del motore balistico del nodo 73, con la navigazione proporzionale che c'è; qui si
// decide soltanto se chi li guida vede ancora il bersaglio. I proietti sono quelli del contenitore del nodo 73. Gli effetti sono quelli del nodo 74.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "nato.hpp"

#include "contromisure.hpp"
#include "errore.hpp"
#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr double G0 = 9.80665;
using V3 = std::array<double, 3>;

double norma(const V3& a) { return std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]); }
V3 versore(const V3& a) {
    const double n = std::max(norma(a), 1e-9);
    return {a[0] / n, a[1] / n, a[2] / n};
}
double punto(const V3& a, const V3& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }

// La distanza minima dall'origine del segmento a → b (il moto relativo al bersaglio dentro il passo), e dove
double minima(const V3& a, const V3& b, double* dove = nullptr) {
    const V3 d{b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const double dd = punto(d, d);
    const double f = dd > 0.0 ? std::clamp(-punto(a, d) / dd, 0.0, 1.0) : 0.0;
    if (dove) *dove = f;
    return norma({a[0] + d[0] * f, a[1] + d[1] * f, a[2] + d[2] * f});
}

// Il tempo di volo di un proietto fino a quella distanza, in aria tipo a quella quota: lo stesso punto materiale con la resistenza per Mach
// del nucleo, in linea retta (per l'anticipo di chi mira; il colpo vero lo fa volare il contenitore dei proietti)
double tempo_proietto(const DatiArma& d, double v0, double distanza, double quota) {
    const Aria aria = isa(std::max(quota, 0.0));
    const double area = std::numbers::pi * d.diametro * d.diametro / 4.0;
    double v = v0, s = 0.0, t = 0.0;
    const double h = 1.0 / 120.0;
    while (s < distanza && t < d.tempo_max && v > 50.0) {
        v -= 0.5 * aria.rho * v * v * area * d.cd(v / aria.a) / d.massa * h;
        s += v * h;
        t += h;
    }
    return s < distanza ? t + (distanza - s) / std::max(v, 50.0) : t;
}

}  // namespace

// --- i cercatori infrarossi ---

VistaCercatore ArmiNato::vista_cercatore(const std::string& id, const V3& pos, const V3& asse, const MondoNato& m) const {
    const DatiMissileAA* c = dati_.cercatore(id);
    const DatiArma* d = arma(id);
    if (!c || !d || !firme_ || !irst_) return {};
    SorgenteIR s = m.ir;
    if (const int k = firme_->classe(dati_.classe_ir_prizrak); k >= 0 && !m.altro) s.classe = k;
    VistaCercatore v = vede_ir(*c, *firme_, *irst_, pos, asse, d->cono, s, m.aria);
    if (v.vede() && d->aspetto == "coda") {
        // solo di coda (Redeye): il cercatore deve guardare gli scarichi. Aspetto: 0° davanti al muso, 180° dietro; serve almeno il traverso posteriore
        const V3 verso = versore({s.x - pos[0], s.y - pos[1], s.z - pos[2]});
        const double aspetto = std::acos(std::clamp(-punto(s.avanti, verso), -1.0, 1.0)) / G;
        if (aspetto < 110.0) v.motivo = MotivoCercatore::fuori_campo;   // STIMA: dal quarto posteriore in poi
    }
    return v;
}

bool ArmiNato::cercatore_vede(const std::string& id, const V3& pos, const V3& asse, const MondoNato& m, double* rapporto) const {
    const VistaCercatore v = vista_cercatore(id, pos, asse, m);
    if (rapporto) *rapporto = v.rapporto;
    return v.vede();
}

// --- il lancio da terra ---

void ArmiNato::lancia(int k, const DatiSistema& s, const MondoNato& m, const Permesso& perm) {
    PezzoNato& p = pezzi_[static_cast<std::size_t>(k)];
    const DatiArma& d = *armi_.at(s.arma);
    const BersaglioRadar& b = m.prizrak;
    const V3 da{p.x, p.y, p.z + 2.5};
    // puntamento della rampa verso il punto d'incontro stimato, come il lanciatore dell'I-HAWK (tools/armi/README.md, STIMA [B])
    const double v_media = s.categoria == CategoriaNato::sam ? 700.0 : 450.0;
    double mx = b.x, my = b.y, mz = b.z, t_stima = norma({b.x - da[0], b.y - da[1], b.z - da[2]}) / v_media;
    for (int i = 0; i < 3; ++i) {
        mx = b.x + b.vx * t_stima, my = b.y + b.vy * t_stima, mz = b.z + b.vz * t_stima;
        t_stima = norma({mx - da[0], my - da[1], mz - da[2]}) / v_media;
    }
    const double az = std::atan2(mx - da[0], my - da[1]);
    const double el = std::max(std::atan2(mz - da[2], std::hypot(mx - da[0], my - da[1])) / G + 5.0, s.el_lancio_min_deg) * G;
    const double v = d.v_lancio > 0.0 ? d.v_lancio : 30.0;
    const int id = prova_lancio(s.arma, da, {v * std::cos(el) * std::sin(az), v * std::cos(el) * std::cos(az), v * std::sin(el)}, k, 0, p.nome);
    MissileNato& q = missili_.back();
    const double dist = norma({b.x - da[0], b.y - da[1], b.z - da[2]});
    fuoco_.push_back({m.t, p.nome, d.nome, perm.perche, "in volo", p.x, p.y, p.z, dist, 0, id});
    q.fuoco = static_cast<int>(fuoco_.size()) - 1;
    --p.pronti;
    ++p.lanciati;
    p.t_prossimo = m.t + s.tra_colpi_s;
    p.fase = FasePezzo::fuoco, p.t_fase = m.t;
    p.t_tiene = m.t;   // il prossimo conta la reazione da qui («primo tiro 8–10 s, successivi 2–6 s»: lo fa tra_colpi_s)
    p.reazione = 0.0;
    eventi_.push_back({TipoEventoNato::lancio, m.t, da[0], da[1], da[2], dist, p.nome, d.nome, perm.perche, -1, s.categoria});
    if (p.pronti == 0 && p.riserva > 0 && p.t_ricarica < 0.0) p.t_ricarica = m.t + s.ricarica_s;
}

int ArmiNato::prova_lancio(const std::string& id, const V3& pos, const V3& vel, int pezzo, int caccia, const std::string& chi) {
    const DatiArma& d = *armi_.at(id);
    MissileNato q;
    q.d = &d;
    q.o.d = &d;
    q.o.id = prossimo_missile_++;
    q.o.bersaglio = 1;
    q.o.massa = d.massa;
    q.o.x = pos[0], q.o.y = pos[1], q.o.z = pos[2];
    q.o.vx = vel[0], q.o.vy = vel[1], q.o.vz = vel[2];
    q.o.seme = seme_ ^ static_cast<std::uint64_t>(q.o.id);
    q.arma = id;
    q.pezzo = pezzo, q.caccia = caccia, q.chi = chi;
    missili_.push_back(q);
    return q.o.id;
}

// Chi guida vede ancora? Il cercatore infrarosso con la sua legge di contrasto; il radar del caccia che illumina; il radar o l'occhio di chi punta
// 0.95 (regola errore_095, porta 1; docs/10 §4.4): un aereo civile nella cella di chi illumina o insegue, o nel campo del cercatore infrarosso,
// insieme al bersaglio. L'eco o la sorgente più grossa vince con la sua probabilità, estratta una volta per (missile, civile) dal seme: senza
// civili nella cella o nel campo non si estrae niente. Cambia soltanto chi il cercatore segue; la guida resta quella dell'arma
void ArmiNato::porta_uno(MissileNato& q, const MondoNato& m) {
    if (!m.errore || !m.civili || !m.tutti || m.civili->empty() || q.terzo != 0 || q.perso || q.o.t < q.d->ritardo) return;
    const DatiArma& d = *q.d;
    const BersaglioRadar& b = m.prizrak;
    int terzo = 0;
    double p = 0.0;
    if (d.guida == TipoGuida::ir) {
        terzo = terzo_nel_campo(*m.errore, {q.o.x, q.o.y, q.o.z}, {q.o.vx, q.o.vy, q.o.vz}, *m.tutti, *m.civili);
        p = m.errore->p_campo;
    } else if (d.guida == TipoGuida::sar || d.guida == TipoGuida::comando_sar || d.guida == TipoGuida::comando) {
        // chi illumina o insegue: il radar del caccia che ha lanciato, o il radar di tiro del pezzo
        bool c_e = false;
        V3 da{};
        if (q.pezzo >= 0) {
            const PezzoNato& k = pezzi_[static_cast<std::size_t>(q.pezzo)];
            da = {k.x, k.y, k.z + 5.0}, c_e = true;
        } else if (m.caccia) {
            for (const CacciaNato& c : *m.caccia)
                if (c.id == q.caccia) da = {c.x, c.y, c.z}, c_e = true;
        }
        if (c_e) terzo = terzo_nella_cella(*m.errore, da, {b.x, b.y, b.z}, *m.tutti, *m.civili);
        p = m.errore->p_cella;
    }
    if (terzo == 0 || terzo == b.id) return;
    if (caso_errore(seme_, m.altro ? 0x9512u : 0x9511u, static_cast<std::uint64_t>(q.o.id), static_cast<std::uint64_t>(terzo)) >= p) return;
    q.terzo = terzo;
    EventoNato e{TipoEventoNato::eco_terzo, m.t, q.o.x, q.o.y, q.o.z, norma({b.x - q.o.x, b.y - q.o.y, b.z - q.o.z}), q.chi, d.nome,
                 d.guida == TipoGuida::ir ? "il cercatore prende la sorgente più grossa nel suo campo" : "il radar prende l'eco più grossa nella sua cella", -1, CategoriaNato::sam};
    e.terzo = terzo;
    eventi_.push_back(std::move(e));
}

bool ArmiNato::riferimento(MissileNato& q, const MondoNato& m, Riferimento& rif, const BersaglioRadar& b) {
    const DatiArma& d = *q.d;
    rif = {false, b.x, b.y, b.z, b.vx, b.vy, b.vz};
    if (q.perso || d.guida == TipoGuida::nessuna) return false;
    bool vede = false;
    switch (d.guida) {
        case TipoGuida::ir: {
            if (q.terzo != 0) {
                // 0.95: la sorgente più grossa riempie il campo: il cercatore la tiene finché è a portata
                vede = norma({b.x - q.o.x, b.y - q.o.y, b.z - q.o.z}) <= 2.0 * (m.errore ? m.errore->portata_ir_m : 8000.0);
                break;
            }
            const V3 v = versore({q.o.vx, q.o.vy, q.o.vz});
            const DatiMissileAA* c = m.cm ? dati_.cercatore(q.arma) : nullptr;
            if (c && irst_) {
                // 0.83: il cercatore punta il baricentro d'intensità nel suo campo: il bersaglio e i bengala che ci sono (31 §6.3)
                const VistaCercatore vista = vista_cercatore(q.arma, {q.o.x, q.o.y, q.o.z}, v, m);
                const VistaCM cm = m.cm->cercatore(q.arma, *c, *irst_, {q.o.x, q.o.y, q.o.z}, q.cerca, vista, rif, m.aria, static_cast<std::uint64_t>(q.o.id));
                vede = cm.vede;
                if (cm.vede) rif = cm.rif;
                if (cm.sedotto && !q.cerca.detto) {
                    q.cerca.detto = true;
                    eventi_.push_back({TipoEventoNato::sedotto, m.t, q.o.x, q.o.y, q.o.z, norma({b.x - q.o.x, b.y - q.o.y, b.z - q.o.z}), q.chi, d.nome, "il cercatore segue un bengala", -1, CategoriaNato::sam});
                }
                break;
            }
            vede = cercatore_vede(q.arma, {q.o.x, q.o.y, q.o.z}, v, m);
            break;
        }
        case TipoGuida::sar:
            // semiattivo: serve l'eco del bersaglio illuminato. L'illuminatore è il radar del caccia che ha lanciato, che deve tenere la traccia.
            // 0.83: se il disturbatore gli ha rotto l'aggancio l'eco non c'è; chi punta la sorgente del disturbo continua finché quello emette
            if (m.caccia)
                for (const CacciaNato& c : *m.caccia)
                    if (c.id == q.caccia && c.radar && c.radar->acceso() && c.radar->traccia(m.prizrak.id) && (!m.cm || m.cm->tiene(c.radar, q.arma))) vede = true;   // 0.95: illumina il suo bersaglio, anche se il cercatore ne segue un altro
            // 0.84: un semiattivo lanciato da terra (Buk, Kub): illumina il radar di tiro del pezzo, che deve tenere il bersaglio. Nessun pezzo NATO
            // di questo motore lancia un semiattivo (l'I-HAWK sta in difesa.cpp)
            if (q.pezzo >= 0) {
                const PezzoNato& p = pezzi_[static_cast<std::size_t>(q.pezzo)];
                vede = p.stato == StatoPezzo::in_posizione && p.tiene_ora;
            }
            break;
        case TipoGuida::comando_sar:
        case TipoGuida::comando_vista:
        case TipoGuida::comando:
            // a comando: chi punta da terra deve tenere il bersaglio (il radar d'inseguimento, o l'ottica)
            if (q.pezzo >= 0) {
                const PezzoNato& p = pezzi_[static_cast<std::size_t>(q.pezzo)];
                vede = p.stato == StatoPezzo::in_posizione && p.tiene_ora;
            }
            break;
        default: break;
    }
    if (m.prova_guida && d.guida != TipoGuida::ir) vede = true;
    // 0.83 (D56): a motore spento e sotto la velocità minima le alette non danno più il carico: non guida più
    if (m.regola_083 && m.v_guida_min_mach > 0.0 && !q.perso) {
        double motore = d.ritardo_accensione;
        for (const auto& f : d.fasi) motore += f.durata;
        if (q.o.t > motore && norma({q.o.vx, q.o.vy, q.o.vz}) < m.v_guida_min_mach * isa(q.o.z).a) {
            q.perso = true;
            eventi_.push_back({TipoEventoNato::guida_persa, m.t, q.o.x, q.o.y, q.o.z, q.d_min, q.chi, d.nome, "troppo lento per guidare", -1, CategoriaNato::sam});
            rif.valido = false;
            return false;
        }
    }
    if (vede) {
        q.senza_guida_s = 0.0;
    } else {
        q.senza_guida_s += m.dt;
        // oltre la memoria dell'arma (l'autopilota dell'AIM-7M; per le altre mezzo secondo di rumore, STIMA) è perso, e va dritto fino alla fine
        if (q.senza_guida_s > std::max(d.memoria, 0.5) && q.o.t >= d.ritardo) {
            q.perso = true;
            eventi_.push_back({TipoEventoNato::guida_persa, m.t, q.o.x, q.o.y, q.o.z, q.d_min, q.chi, d.nome, "chi lo guidava ha perso il bersaglio", -1, CategoriaNato::sam});
        }
    }
    rif.valido = vede;
    return vede;
}
// (rif, se il cercatore è stato portato via, è il baricentro dei bengala: la spoletta lavora sempre sull'aereo vero)

void ArmiNato::passo_missili(const MondoNato& m) {
    const Sagoma* g = sagome_ ? sagome_->trova("prizrak") : nullptr;
    const double r_colpo0 = std::sqrt((g ? g->area_m2 : 45.0) / std::numbers::pi);   // la sagoma come un disco: chi ci passa dentro l'ha toccato
    for (MissileNato& q : missili_) {
        const DatiArma& d = *q.d;
        // 0.95 (regola errore_095, porta 1): chi il cercatore segue. Di serie, e senza civili vicini, il bersaglio di questo motore come prima
        porta_uno(q, m);
        BersaglioRadar terzo;
        if (q.terzo != 0 && m.tutti)
            for (const BersaglioRadar& c : *m.tutti)
                if (c.id == q.terzo) terzo = c;
        if (q.terzo != 0 && terzo.id == 0 && !q.perso) {
            q.perso = true;   // il civile non c'è più (atterrato, caduto): il missile va dritto
            eventi_.push_back({TipoEventoNato::guida_persa, m.t, q.o.x, q.o.y, q.o.z, q.d_min, q.chi, d.nome, "il suo bersaglio non c'è più", -1, CategoriaNato::sam});
        }
        const BersaglioRadar& b = q.terzo != 0 && terzo.id != 0 ? terzo : m.prizrak;
        const double r_colpo = q.terzo != 0 ? 20.0 : r_colpo0;   // un aereo di linea: STIMA, mezza apertura alare
        const Riferimento bersaglio{true, b.x, b.y, b.z, b.vx, b.vy, b.vz};
        const V3 prima{q.o.x - (b.x - b.vx * m.dt), q.o.y - (b.y - b.vy * m.dt), q.o.z - (b.z - b.vz * m.dt)};
        const V3 vel_prima{q.o.vx, q.o.vy, q.o.vz};
        Riferimento rif;
        riferimento(q, m, rif, b);
        Balistica::avanza(q.o, m.dt, rif, bersaglio, m.ambito);
        q.guidato = q.o.guidato;
        const bool scoppiato_vicino = q.o.esito == EsitoOrdigno::esploso_prossimita;
        const V3 dopo = scoppiato_vicino ? V3{q.o.ex - b.x, q.o.ey - b.y, q.o.ez - b.z} : V3{q.o.x - b.x, q.o.y - b.y, q.o.z - b.z};
        double f = 0.0;
        const double dm = scoppiato_vicino ? q.o.distanza_minima : minima(prima, dopo, &f);
        q.d_min = std::min(q.d_min, dm);
        FuocoNato* fu = q.fuoco >= 0 ? &fuoco_[static_cast<std::size_t>(q.fuoco)] : nullptr;
        const CategoriaNato cat = q.pezzo >= 0 ? dati_.sistemi[static_cast<std::size_t>(pezzi_[static_cast<std::size_t>(q.pezzo)].sistema)].categoria : CategoriaNato::caccia;
        if (q.o.esito == EsitoOrdigno::in_volo) {
            // la spoletta a impatto (Stinger, Redeye): o tocca o passa
            if (d.sp.tipo == TipoSpoletta::impatto && q.o.t >= d.sp.armamento_s && dm <= r_colpo) {
                const V3 h{b.x + prima[0] + (dopo[0] - prima[0]) * f, b.y + prima[1] + (dopo[1] - prima[1]) * f, b.z + prima[2] + (dopo[2] - prima[2]) * f};
                q.o.esito = EsitoOrdigno::esploso_impatto;
                q.o.ex = h[0], q.o.ey = h[1], q.o.ez = h[2];
                eventi_.push_back({TipoEventoNato::scoppio, m.t, h[0], h[1], h[2], dm, q.chi, d.nome, fu ? fu->perche : std::string(), -1, cat, q.terzo});
                if (q.terzo == 0) colpo_diretto(d, h, {vel_prima[0] - b.vx, vel_prima[1] - b.vy, vel_prima[2] - b.vz}, m, q.fuoco, static_cast<std::uint64_t>(q.o.id));
            }
            continue;
        }
        if (scoppiato_vicino) {
            eventi_.push_back({TipoEventoNato::scoppio, m.t, q.o.ex, q.o.ey, q.o.ez, dm, q.chi, d.nome, fu ? fu->perche : std::string(), -1, cat, q.terzo});
            if (q.terzo == 0) esito_scoppio(q, m);
            else if (fu) fu->esito = "scoppiato vicino a un altro aereo";
            continue;
        }
        // finito senza toccarlo: a terra, autodistrutto o perso
        if (q.o.esito == EsitoOrdigno::autodistrutto || q.o.esito == EsitoOrdigno::esploso_impatto)
            eventi_.push_back({TipoEventoNato::scoppio, m.t, q.o.esito == EsitoOrdigno::esploso_impatto ? q.o.ex : q.o.x, q.o.esito == EsitoOrdigno::esploso_impatto ? q.o.ey : q.o.y,
                               q.o.esito == EsitoOrdigno::esploso_impatto ? q.o.ez : q.o.z, q.d_min, q.chi, d.nome, std::string(), -1, cat});
        char testo[96];
        std::snprintf(testo, sizeof testo, "%s di %.0f m", q.perso ? "guida persa, mancato" : "mancato", q.d_min);
        if (fu) fu->esito = testo;
        eventi_.push_back({TipoEventoNato::mancato, m.t, q.o.x, q.o.y, q.o.z, q.d_min, q.chi, d.nome, testo, -1, cat});
    }
    std::erase_if(missili_, [](const MissileNato& q) { return q.o.esito != EsitoOrdigno::in_volo; });
}

void ArmiNato::esito_scoppio(MissileNato& q, const MondoNato& m) {
    const DatiArma& d = *q.d;
    const BersaglioRadar& b = m.prizrak;
    const Sagoma* g = sagome_ ? sagome_->trova("prizrak") : nullptr;
    FuocoNato* fu = q.fuoco >= 0 ? &fuoco_[static_cast<std::size_t>(q.fuoco)] : nullptr;
    char testo[96];
    std::snprintf(testo, sizeof testo, "scoppio a %.0f m", q.o.distanza_minima);
    if (fu) fu->esito = testo;
    if (m.danni >= 2 || m.altro) return;   // 0.84: su un altro aereo l'esito lo decide chi legge l'evento di scoppio
    if (!g) {
        // senza le sagome del nodo 74: un danno generico, come il colpo dei caccia di prima
        eventi_.push_back({TipoEventoNato::danneggiato, m.t, b.x, b.y, b.z, q.o.distanza_minima, q.chi, d.nome, fu ? fu->perche : std::string(), -1, CategoriaNato::sam});
        return;
    }
    // le schegge della testata sulla sagoma del Prizrak, con la fascia piegata dalla velocità relativa: come il MIM-23B (difesa.cpp)
    ScoppioSchegge s;
    s.x = q.o.ex, s.y = q.o.ey, s.z = q.o.ez;
    s.asse = {q.o.vx - b.vx, q.o.vy - b.vy, q.o.vz - b.vz};
    s.v_asse = norma(s.asse);
    s.rho = isa(q.o.ez).rho;
    s.testata = Testata::di(d);
    ColpiSchegge c = schegge_su(s, *g, b.x, b.y, b.z, g->area_m2, false);
    // il soffio: conta solo per le testate grosse (Nike Hercules), che a decine di metri rompono un aereo anche senza schegge. Soglie del dossier 16
    // §2.5 per un aereo all'aperto: 10–15 kPa pannelli e tettuccio, 30–50 kPa distrutto; in quota con la correzione di Sachs (16 §2.3). STIMA: 40 e 12
    // 0.83 (D56): a pari picco conta la durata (16 §2.5): per una carica piccola la distanza si allunga del fattore di Jarrett (16 §2.6), e
    // l'AIM-9 a 4 m non «rompe» più l'aereo col soffio: lo fanno, se mai, le sue schegge
    const double d_soffio = m.regola_083 ? distanza_soffio_jarrett(std::max(q.o.distanza_minima, 1.0), s.testata.w_aria, m.jarrett_kg) : std::max(q.o.distanza_minima, 1.0);
    const double soffio = sovrappressione_sachs_kpa(s.testata.w_aria, d_soffio, isa(q.o.ez).p / 1000.0);
    if (soffio >= 40.0) {
        if (fu) fu->esito = std::string(testo) + ": il soffio lo rompe";
        eventi_.push_back({TipoEventoNato::abbattuto, m.t, b.x, b.y, b.z, q.o.distanza_minima, q.chi, d.nome, fu ? fu->perche : std::string(), -1, CategoriaNato::sam});
        return;
    }
    if (soffio >= 12.0) {
        c.lambda.resize(g->componenti.size(), 0.0);
        for (std::size_t i = 0; i < g->componenti.size(); ++i)
            if (g->componenti[i].sistema == "struttura") c.lambda[i] += 2.0;   // pannelli e tettuccio: due colpi alla cellula
    }
    danno_prizrak(c, &s.testata, q.o.distanza_minima, m, q.fuoco, static_cast<std::uint64_t>(q.o.id), d.nome, {q.o.ex, q.o.ey, q.o.ez});
}

// Un colpo che ha toccato l'aereo: la testata (se c'è) scoppia sulla pelle, e il corpo del colpo entra
void ArmiNato::colpo_diretto(const DatiArma& d, const V3& h, const V3& vel, const MondoNato& m, int fuoco, std::uint64_t n) {
    if (m.danni >= 2 || m.altro) return;
    const BersaglioRadar& b = m.prizrak;
    const Sagoma* g = sagome_ ? sagome_->trova("prizrak") : nullptr;
    FuocoNato* fu = fuoco >= 0 ? &fuoco_[static_cast<std::size_t>(fuoco)] : nullptr;
    if (!g) {
        eventi_.push_back({TipoEventoNato::danneggiato, m.t, b.x, b.y, b.z, 0.0, fu ? fu->chi : std::string(), d.nome, fu ? fu->perche : std::string(), -1, CategoriaNato::shorad});
        return;
    }
    ColpiSchegge c;
    const Testata te = Testata::di(d);
    if (te.schegge()) {
        ScoppioSchegge s;
        const V3 verso = versore({h[0] - b.x, h[1] - b.y, h[2] - b.z});
        s.x = b.x + verso[0] * 0.5, s.y = b.y + verso[1] * 0.5, s.z = b.z + verso[2] * 0.5;   // sulla pelle: a mezzo metro dal centro della sagoma
        s.asse = vel;
        s.v_asse = norma(vel);
        s.rho = isa(b.z).rho;
        s.testata = te;
        c = schegge_su(s, *g, b.x, b.y, b.z, g->area_m2, false);
    }
    // il corpo del colpo: un colpo sulla sagoma, che trova un componente con la probabilità della sua parte d'area
    c.lambda.resize(g->componenti.size(), 0.0);
    for (std::size_t i = 0; i < g->componenti.size(); ++i) c.lambda[i] += g->componenti[i].parte;
    c.sulla_pelle += 1.0;
    c.v_max = std::max(c.v_max, norma(vel));
    danno_prizrak(c, nullptr, 0.0, m, fuoco, n, d.nome, h);
}

// Una palla da 7,62 mm della «nuvola» delle armi individuali: fa danno solo se trova qualcosa, la metà delle volte passa senza toccare niente (STIMA)
void ArmiNato::colpo_palla(const DatiCannoneNato& cn, const V3& vel, const MondoNato& m, int fuoco, std::uint64_t n) {
    if (m.danni >= 2) return;
    const BersaglioRadar& b = m.prizrak;
    const Sagoma* g = sagome_ ? sagome_->trova("prizrak") : nullptr;
    if (!g) return;
    ColpiSchegge c;
    c.lambda.resize(g->componenti.size(), 0.0);
    for (std::size_t i = 0; i < g->componenti.size(); ++i) c.lambda[i] = 0.5 * g->componenti[i].parte;
    c.sulla_pelle = 1.0;
    c.v_max = norma(vel);
    danno_prizrak(c, nullptr, 0.0, m, fuoco, n, cn.nome, {b.x, b.y, b.z});
}

void ArmiNato::danno_prizrak(const ColpiSchegge& c, const Testata* te, double distanza, const MondoNato& m, int fuoco, std::uint64_t n, const std::string& arma_nome, const V3& dove) {
    const BersaglioRadar& b = m.prizrak;
    const Sagoma* g = sagome_->trova("prizrak");
    FuocoNato* fu = fuoco >= 0 ? &fuoco_[static_cast<std::size_t>(fuoco)] : nullptr;
    EsitoComponenti es = sagome_->applica(*g, c, stati_prizrak_, seme_, 9100 + n, 1);
    // le barre continue tagliano la struttura dentro il loro anello (16 §2.12): STIMA 0,8, come per il MIM-23B
    if (te && te->raggio_barre_m > 0.0 && distanza <= te->raggio_barre_m && caso(0xBA44ull, n) < 0.8) es.distrutto = true;
    const std::string chi = fu ? fu->chi : std::string(), perche = fu ? fu->perche : std::string();
    const CategoriaNato cat = CategoriaNato::sam;
    if (fu && es.totale > 0) ++fu->a_segno;
    if (es.distrutto) {
        if (fu) fu->esito = "abbattuto";
        eventi_.push_back({TipoEventoNato::abbattuto, m.t, b.x, b.y, b.z, distanza, chi, arma_nome, perche, -1, cat});
    } else if (es.totale > 0) {
        colpi_prizrak_.push_back(es);
        if (fu) fu->esito = "a segno: " + std::to_string(fu->a_segno) + (fu->a_segno == 1 ? " colpo" : " colpi") + " sui sistemi";
        eventi_.push_back({TipoEventoNato::danneggiato, m.t, dove[0], dove[1], dove[2], distanza, chi, arma_nome, perche, static_cast<int>(colpi_prizrak_.size()) - 1, cat});
    } else if (fu && fu->a_segno == 0 && fu->numero == 0) {
        fu->esito = "sulla pelle, senza danno";
    }
}

// --- i cannoni ---

// Dove mirare: il punto in cui il bersaglio sarà quando il colpo ci arriva, col tempo di volo del proietto del gioco e la sua caduta
V3 ArmiNato::mira(const V3& da, const V3& vel_da, const DatiArma& d, const MondoNato& m) const {
    const BersaglioRadar& b = m.prizrak;
    const V3 vr{b.vx - vel_da[0], b.vy - vel_da[1], b.vz - vel_da[2]};   // rispetto a chi spara: la sua velocità va già nel colpo
    double t = 0.0;
    V3 a{b.x - da[0], b.y - da[1], b.z - da[2]};
    for (int i = 0; i < 3; ++i) {
        a = {b.x + vr[0] * t - da[0], b.y + vr[1] * t - da[1], b.z + vr[2] * t - da[2]};
        t = tempo_proietto(d, d.v0, norma(a), 0.5 * (da[2] + b.z));
    }
    a[2] += 0.5 * G0 * t * t;
    return versore(a);
}

void ArmiNato::spara(V3 bocca, V3 vel_bocca, const DatiCannoneNato& c, const MondoNato& m, std::array<double, 2> errore, int quanti, std::uint64_t chi, int fuoco) {
    const DatiArma& d = *armi_.at(c.proietto);
    const V3 dir = mira(bocca, vel_bocca, d, m);
    // una base attorno alla linea di mira
    V3 destra = versore({dir[1], -dir[0], 0.0});
    if (norma({dir[1], -dir[0], 0.0}) < 1e-6) destra = {1.0, 0.0, 0.0};
    const V3 su{destra[1] * dir[2] - destra[2] * dir[1], destra[2] * dir[0] - destra[0] * dir[2], destra[0] * dir[1] - destra[1] * dir[0]};
    const double sigma = c.dispersione_mrad * 1e-3 / 2.0 / 1.794;   // dal diametro del cerchio dell'80% alla deviazione per asse
    for (int i = 0; i < quanti; ++i) {
        const std::uint64_t n = colpi_++;
        const auto campana = [&](std::uint64_t q) { return (caso(0xC010ull + chi, n * 8u + q) + caso(0xC010ull + chi, n * 8u + q + 2) + caso(0xC010ull + chi, n * 8u + q + 4) - 1.5) * 2.0; };
        const double ex = errore[0] + sigma * campana(0), ey = errore[1] + sigma * campana(1);
        const V3 v = versore({dir[0] + destra[0] * ex + su[0] * ey, dir[1] + destra[1] * ex + su[1] * ey, dir[2] + destra[2] * ex + su[2] * ey});
        const int id = proietti_.spara(tipo_proietto_.at(c.id), bocca, {v[0] * d.v0 + vel_bocca[0], v[1] * d.v0 + vel_bocca[1], v[2] * d.v0 + vel_bocca[2]});
        di_chi_[id] = {fuoco, c.id};
    }
}

// 0.100 (regola canna_100, porta 1 delle armi a canna; docs/09 D81): un colpo diretto al bersaglio di questo motore tocca anche un volo civile
// del calendario che sta sulla sua strada, con la balistica e la dispersione che l'arma ha già. Nel passo vince il primo che il colpo incontra.
// I civili si guardano solo se stanno nel riquadro dei proietti in volo, allargato del margine: senza civili lì non si controlla niente, e ogni
// colpo fa ciò che faceva. Nessuna estrazione qui: l'esito sul civile lo decide chi legge l'evento (VoloProva), dal seme della sortita
void ArmiNato::passo_proietti(const MondoNato& m) {
    if (proietti_.in_volo() == 0) return;
    const BersaglioRadar& b = m.prizrak;
    const Sagoma* g = sagome_ ? sagome_->trova("prizrak") : nullptr;
    const double r_colpo = std::sqrt((g ? g->area_m2 : 45.0) / std::numbers::pi);
    std::vector<ColpoProietto> arrivati;
    proietti_.avanza(m.dt, m.ambito, arrivati);
    for (const ColpoProietto& a : arrivati) di_chi_.erase(a.id);
    // i civili vicini ai proietti in volo (0.100)
    std::vector<const BersaglioRadar*> civili;
    if (m.canna && m.errore && m.civili && m.tutti && !m.civili->empty() && proietti_.in_volo() > 0) {
        const double mg = m.errore->canna_margine_m;
        double x0 = 1e300, x1 = -1e300, y0 = 1e300, y1 = -1e300, z0 = 1e300, z1 = -1e300;
        for (const auto& c : proietti_.colpi())
            x0 = std::min(x0, c.x), x1 = std::max(x1, c.x), y0 = std::min(y0, c.y), y1 = std::max(y1, c.y), z0 = std::min(z0, c.z), z1 = std::max(z1, c.z);
        for (const BersaglioRadar& q : *m.tutti)
            if (q.id != b.id && q.x >= x0 - mg && q.x <= x1 + mg && q.y >= y0 - mg && q.y <= y1 + mg && q.z >= z0 - mg && q.z <= z1 + mg &&
                std::binary_search(m.civili->begin(), m.civili->end(), q.id))
                civili.push_back(&q);
        if (!civili.empty()) ++passi_civile_canna_;
    }
    struct Preso {
        int id;
        V3 h, vel;
        int terzo;   // 0.100: il civile toccato; 0 il bersaglio
    };
    std::vector<Preso> presi;
    for (const auto& c : proietti_.colpi()) {
        double f_meglio = 2.0;
        Preso p{c.id, {}, {}, 0};
        if (std::abs(c.x - b.x) <= 400.0 && std::abs(c.y - b.y) <= 400.0 && std::abs(c.z - b.z) <= 400.0) {
            const V3 dopo{c.x - b.x, c.y - b.y, c.z - b.z};
            const V3 prima{c.x - c.vx * m.dt - (b.x - b.vx * m.dt), c.y - c.vy * m.dt - (b.y - b.vy * m.dt), c.z - c.vz * m.dt - (b.z - b.vz * m.dt)};
            double f = 0.0;
            if (minima(prima, dopo, &f) <= r_colpo) {
                f_meglio = f;
                p.h = {b.x + prima[0] + (dopo[0] - prima[0]) * f, b.y + prima[1] + (dopo[1] - prima[1]) * f, b.z + prima[2] + (dopo[2] - prima[2]) * f};
                p.vel = {c.vx - b.vx, c.vy - b.vy, c.vz - b.vz};
            }
        }
        for (const BersaglioRadar* q : civili) {
            const double mg = m.errore->canna_margine_m;
            if (std::abs(c.x - q->x) > mg || std::abs(c.y - q->y) > mg || std::abs(c.z - q->z) > mg) continue;
            ++controlli_canna_;
            const V3 dopo{c.x - q->x, c.y - q->y, c.z - q->z};
            const V3 prima{c.x - c.vx * m.dt - (q->x - q->vx * m.dt), c.y - c.vy * m.dt - (q->y - q->vy * m.dt), c.z - c.vz * m.dt - (q->z - q->vz * m.dt)};
            double f = 0.0;
            if (minima(prima, dopo, &f) > m.errore->canna_raggio_m || f >= f_meglio) continue;
            f_meglio = f;
            p.terzo = q->id;
            p.h = {q->x + prima[0] + (dopo[0] - prima[0]) * f, q->y + prima[1] + (dopo[1] - prima[1]) * f, q->z + prima[2] + (dopo[2] - prima[2]) * f};
            p.vel = {c.vx - q->vx, c.vy - q->vy, c.vz - q->vz};
        }
        if (f_meglio <= 1.0) presi.push_back(p);
    }
    for (const Preso& q : presi) {
        const auto chi = di_chi_.find(q.id);
        const int fuoco = chi == di_chi_.end() ? -1 : chi->second.first;
        const DatiCannoneNato* cn = chi == di_chi_.end() ? nullptr : cannone(chi->second.second);
        proietti_.togli(q.id);
        if (chi != di_chi_.end()) di_chi_.erase(chi);
        if (!cn) continue;
        const DatiArma& d = *armi_.at(cn->proietto);
        const FuocoNato* fu = fuoco >= 0 ? &fuoco_[static_cast<std::size_t>(fuoco)] : nullptr;
        if (q.terzo != 0) {
            // 0.100: un civile sulla linea di tiro. Chi sparava: un pezzo a terra (il cannone è l'arma d'un sistema) o un caccia
            const bool da_terra = std::any_of(dati_.sistemi.begin(), dati_.sistemi.end(), [&](const DatiSistema& s) { return s.cannone && s.arma == cn->id; });
            EventoNato e{TipoEventoNato::colpo_proietto, m.t, q.h[0], q.h[1], q.h[2], 0.0, fu ? fu->chi : std::string(), d.nome, fu ? fu->perche : std::string(), -1,
                         da_terra ? CategoriaNato::shorad : CategoriaNato::caccia};
            e.terzo = q.terzo;
            eventi_.push_back(std::move(e));
            continue;
        }
        eventi_.push_back({TipoEventoNato::colpo_proietto, m.t, q.h[0], q.h[1], q.h[2], 0.0, fu ? fu->chi : std::string(), d.nome, fu ? fu->perche : std::string(), -1, CategoriaNato::shorad});
        colpo_diretto(d, q.h, q.vel, m, fuoco, 0x100000ull + static_cast<std::uint64_t>(q.id));
    }
}

// --- i caccia ---

ScorteCaccia& ArmiNato::scorte(const CacciaNato& c) {
    const auto it = scorte_.find(c.id);
    if (it != scorte_.end()) return it->second;
    ScorteCaccia s;
    if (const DatiCaricoCaccia* k = dati_.carico(c.tipo, c.sito)) {
        s.sar = k->n_sar, s.ir = k->n_ir, s.colpi = k->colpi;
        s.arma_sar = k->sar, s.arma_ir = k->ir, s.cannone = k->cannone;
    }
    return scorte_[c.id] = s;
}

ArmaCaccia ArmiNato::scegli_arma(const CacciaNato& c, const MondoNato& m) {
    const ScorteCaccia& s = scorte(c);
    const BersaglioRadar& b = m.prizrak;
    const V3 a{b.x - c.x, b.y - c.y, b.z - c.z};
    const double dist = norma(a);
    const V3 muso = versore({c.vx, c.vy, c.vz});
    const double fuori = std::acos(std::clamp(punto(muso, versore(a)), -1.0, 1.0)) / G;
    const double sul_terreno = b.z - terreno_.quota(b.x, b.y);
    // la portata vera cala in basso (30 §3.2: 70 km frontali in quota, meno di 30 km a bassa quota [B]): un fattore lineare con la quota di chi
    // lancia, da 0,4 al suolo a 1 a 9000 m. STIMA: la zona vera la farebbe il volo del missile, come per il Prizrak (nodo 81)
    const double quota_f = std::clamp(0.4 + 0.6 * c.z / 9000.0, 0.4, 1.0);
    if (s.sar > 0 && !s.arma_sar.empty()) {
        const DatiArma& d = *armi_.at(s.arma_sar);
        if (c.radar && c.radar->acceso() && c.radar->traccia(b.id) && (!m.cm || m.cm->tiene(c.radar, s.arma_sar)) && dist >= d.portata_min && dist <= d.portata_max * quota_f && sul_terreno >= d.quota_min && fuori <= d.cono) return ArmaCaccia::sar;
    }
    if (s.ir > 0 && !s.arma_ir.empty()) {
        const DatiArma& d = *armi_.at(s.arma_ir);
        if (dist >= d.portata_min && dist <= d.portata_max * quota_f && fuori <= d.cono && cercatore_vede(s.arma_ir, {c.x, c.y, c.z}, versore(a), m)) return ArmaCaccia::ir;
    }
    if (s.colpi > 0 && !s.cannone.empty()) {
        const DatiCannoneNato& cn = cannoni_.at(s.cannone);
        if (dist <= cn.portata_utile_m && fuori <= 8.0 && c.vede) return ArmaCaccia::cannone;   // il cannone è fisso: serve il muso sul bersaglio, e vederlo
    }
    return ArmaCaccia::nessuna;
}

bool ArmiNato::fuoco_caccia(const CacciaNato& c, const MondoNato& m, Permesso* detto) {
    ScorteCaccia& s = scorte(c);
    const BersaglioRadar& b = m.prizrak;
    const V3 da{c.x, c.y, c.z}, vel{c.vx, c.vy, c.vz};
    const V3 a{b.x - c.x, b.y - c.y, b.z - c.z};
    const double dist = norma(a);
    // la raffica in corso
    if (s.colpi_raffica > 0) {
        const DatiCannoneNato& cn = cannoni_.at(s.cannone);
        const double fuori = std::acos(std::clamp(punto(versore(vel), versore(a)), -1.0, 1.0)) / G;
        s.resto_colpi += cn.cadenza_colpi_min / 60.0 * m.dt;
        int n = std::min({static_cast<int>(s.resto_colpi), s.colpi_raffica, s.colpi});
        s.resto_colpi -= n;
        if (fuori > 12.0 || dist > cn.portata_utile_m * 1.3) s.colpi_raffica = 0, n = 0;
        if (n > 0) {
            spara({c.x + versore(vel)[0] * 8.0, c.y + versore(vel)[1] * 8.0, c.z + versore(vel)[2] * 8.0}, vel, cn, m, s.errore, n, 0x10000ull + static_cast<std::uint64_t>(c.id), s.fuoco);
            s.colpi -= n, s.colpi_raffica -= n;
        }
        if (s.colpi_raffica == 0 || s.colpi == 0) s.colpi_raffica = 0, s.t_prossimo = m.t + cn.fra_raffiche_s;
        return n > 0;
    }
    const std::array<double, 2> dove{m.prizrak.x, m.prizrak.y};   // 0.93: con la zona decide dov'è il bersaglio
    const Permesso perm = permesso_caccia_ ? permesso_caccia_(c, m) : schema_.puo_sparare(CategoriaNato::caccia, m.t, c.x, c.y, c.vede && c.identificato, c.id, &dove);
    if (detto) *detto = perm;
    if (!perm.si || m.t < s.t_prossimo) return false;
    const ArmaCaccia arma_scelta = scegli_arma(c, m);
    if (arma_scelta == ArmaCaccia::nessuna) {
        if (s.sar + s.ir + s.colpi == 0 && !s.a_secco_detto) {
            s.a_secco_detto = true;
            eventi_.push_back({TipoEventoNato::a_secco, m.t, c.x, c.y, c.z, dist, c.nominativo, "armi", "scorte finite: rientra", -1, CategoriaNato::caccia});
        }
        return false;
    }
    if (arma_scelta == ArmaCaccia::cannone) {
        const DatiCannoneNato& cn = cannoni_.at(s.cannone);
        ++s.raffiche;
        const auto campana = [&](std::uint64_t q) {
            const std::uint64_t n = static_cast<std::uint64_t>(s.raffiche) * 8u + q, k = 0xCA00ull + static_cast<std::uint64_t>(c.id);
            return (caso(k, n) + caso(k, n + 3) + caso(k, n + 6) - 1.5) * 2.0;
        };
        constexpr double ERRORE_PILOTA_MRAD = 4.0;   // STIMA: la mira di un pilota col collimatore a calcolo, per raffica
        s.errore = {campana(0) * ERRORE_PILOTA_MRAD * 1e-3, campana(1) * ERRORE_PILOTA_MRAD * 1e-3};
        s.colpi_raffica = std::min(cn.raffica, s.colpi);
        s.resto_colpi = -cn.avvio_s * cn.cadenza_colpi_min / 60.0;
        fuoco_.push_back({m.t, c.nominativo, cn.nome, perm.perche, "nessun colpo a segno", c.x, c.y, c.z, dist, s.colpi_raffica, 0});
        s.fuoco = static_cast<int>(fuoco_.size()) - 1;
        eventi_.push_back({TipoEventoNato::raffica, m.t, c.x, c.y, c.z, dist, c.nominativo, cn.nome, perm.perche, -1, CategoriaNato::caccia});
        return true;
    }
    const bool sar = arma_scelta == ArmaCaccia::sar;
    const std::string& id_arma = sar ? s.arma_sar : s.arma_ir;
    const DatiArma& d = *armi_.at(id_arma);
    // il semiattivo è espulso verso il basso e si accende sotto l'aereo; l'infrarosso lascia la rotaia
    const int id = prova_lancio(id_arma, {da[0], da[1], da[2] - 1.5}, {vel[0], vel[1], vel[2] - (sar ? 4.0 : 0.0)}, -1, c.id, c.nominativo);
    MissileNato& q = missili_.back();
    fuoco_.push_back({m.t, c.nominativo, d.nome, perm.perche, "in volo", c.x, c.y, c.z, dist, 0, id});
    q.fuoco = static_cast<int>(fuoco_.size()) - 1;
    (sar ? s.sar : s.ir) -= 1;
    s.t_prossimo = m.t + (sar ? 6.0 : 3.0);   // STIMA: fra due lanci, il tempo di valutare il primo
    eventi_.push_back({TipoEventoNato::lancio, m.t, c.x, c.y, c.z, dist, c.nominativo, d.nome, perm.perche, -1, CategoriaNato::caccia});
    return true;
}

}  // namespace prizrak
