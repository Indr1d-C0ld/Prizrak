#include "cestello.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <numbers>
#include <stdexcept>
#include <toml.hpp>

namespace prizrak {

namespace {
using V = std::array<double, 3>;
V piu(const V& a, const V& b) { return {a[0] + b[0], a[1] + b[1], a[2] + b[2]}; }
V meno(const V& a, const V& b) { return {a[0] - b[0], a[1] - b[1], a[2] - b[2]}; }
V per(const V& a, double k) { return {a[0] * k, a[1] * k, a[2] * k}; }
double punto(const V& a, const V& b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
double norma(const V& a) { return std::sqrt(punto(a, a)); }
V unita(const V& a, const V& se_nullo) {
    const double n = norma(a);
    return n > 1e-9 ? per(a, 1.0 / n) : se_nullo;
}
V vettoriale(const V& a, const V& b) { return {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]}; }
}  // namespace

const char* nome_esito(Cestello::Esito e) {
    switch (e) {
        case Cestello::Esito::aggancio: return "aggancio";
        case Cestello::Esito::incompleto: return "chiusura troppo lenta";
        case Cestello::Esito::frusta: return "il tubo ha frustato";
        case Cestello::Esito::troppo_veloce: return "chiusura troppo forte";
        case Cestello::Esito::di_traverso: return "di traverso";
        case Cestello::Esito::fuori_presa: return "fuori dalla bocca";
    }
    return "?";
}

DatiUpaz DatiUpaz::carica(const std::string& percorso) {
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    DatiUpaz d;
    const auto leggi = [&t](const char* sezione, const char* chiave, double& v) { v = t[sezione][chiave].value_or(v); };
    leggi("tubo", "svolto_m", d.tubo_m), leggi("tubo", "corsa_m", d.corsa_m), leggi("tubo", "verde_margine_m", d.verde_margine_m), leggi("tubo", "sfila_m", d.sfila_m);
    leggi("tubo", "svolgi_ms", d.svolgi_ms), leggi("tubo", "riavvolgi_ms", d.riavvolgi_ms), leggi("tubo", "tamburo_ms", d.tamburo_ms), leggi("tubo", "interrompe_ms", d.interrompe_ms);
    leggi("equilibrio", "angolo_lento_deg", d.angolo_lento_deg), leggi("equilibrio", "angolo_veloce_deg", d.angolo_veloce_deg);
    leggi("equilibrio", "nodi_lento", d.nodi_lento), leggi("equilibrio", "nodi_veloce", d.nodi_veloce);
    leggi("equilibrio", "periodo_s", d.periodo_s), leggi("equilibrio", "smorzamento", d.smorzamento);
    leggi("contenitore", "coda_x", d.coda_x), leggi("contenitore", "coda_y", d.coda_y), leggi("contenitore", "coda_z", d.coda_z);
    leggi("cestello", "massa_kg", d.massa_kg), leggi("cestello", "bocca_m", d.bocca_m), leggi("cestello", "presa_m", d.presa_m), leggi("cestello", "portata_m", d.portata_m), leggi("cestello", "riarma_m", d.riarma_m);
    leggi("chiusura", "incompleta_ms", d.incompleta_ms), leggi("chiusura", "buona_ms", d.buona_ms), leggi("chiusura", "frusta_ms", d.frusta_ms);
    leggi("chiusura", "traverso_ms", d.traverso_ms), leggi("chiusura", "p_frusta", d.p_frusta), leggi("chiusura", "nominale_ms", d.chiusura_nominale_ms);
    leggi("aiuto", "presa_per", d.aiuto_presa), leggi("aiuto", "incompleta_ms", d.aiuto_incompleta_ms), leggi("aiuto", "buona_ms", d.aiuto_buona_ms);
    leggi("spinte", "onda_m", d.onda_m), leggi("spinte", "onda_raggio_m", d.onda_raggio_m), leggi("spinte", "onda_su", d.onda_su), leggi("spinte", "scia_ms", d.scia_ms);
    leggi("travaso", "portata_lmin", d.portata_lmin), leggi("travaso", "densita_kgl", d.densita_kgl), leggi("travaso", "rallenta_kg", d.rallenta_kg), leggi("travaso", "portata_min", d.portata_min);
    double n = d.tentativi;
    leggi("operatore", "tentativi", n);
    d.tentativi = static_cast<int>(n);
    leggi("operatore", "vicino_m", d.vicino_m), leggi("operatore", "dritto_s", d.dritto_s), leggi("operatore", "rossa_s", d.rossa_s), leggi("operatore", "stacca_s", d.stacca_s);
    leggi("operatore", "pavimento_m", d.pavimento_m);
    // 0.91: i contatti sbagliati
    leggi("contatti_sbagliati", "p_punta", d.p_punta), leggi("contatti_sbagliati", "p_cherosene_vetro", d.p_cherosene_vetro), leggi("contatti_sbagliati", "p_cherosene_presa", d.p_cherosene_presa);
    leggi("contatti_sbagliati", "cherosene_vetro_s", d.cherosene_vetro_s), leggi("contatti_sbagliati", "pompaggio_s", d.pompaggio_s), leggi("contatti_sbagliati", "urto_muso_m", d.urto_muso_m);
    leggi("contatti_sbagliati", "p_parabrezza", d.p_parabrezza), leggi("contatti_sbagliati", "strappato_firma", d.strappato_firma);
    if (d.tubo_m <= d.corsa_m || d.periodo_s <= 0.0 || d.presa_m <= 0.0 || d.tentativi < 1) throw std::runtime_error(percorso + ": valori fuori campo");
    return d;
}

void Cestello::azzera(std::uint64_t seme, double w20) {
    const DatiUpaz d = d_;
    const bool r = r091_, tb = tubo_bloccato_, va = valvola_, gi = giunzione_;
    const int lu = luce_spenta_;
    *this = Cestello(d);
    regola_091(r, tb, va, gi, lu);   // 0.91: i guasti del giorno restano, la sortita riparte
    seme_ = seme;
    tu_.imposta(w20, seme ^ 0xC35E11E0ull);
}

double Cestello::caso(std::uint64_t k) const {
    // il seme della sortita, il numero del tentativo e il contatore (docs/11 §6.4 e §8)
    std::uint64_t z = seme_ ^ (static_cast<std::uint64_t>(tentativi_.size() + 1) * 0x9E3779B97F4A7C15ull) ^ (contatore_ * 0xBF58476D1CE4E5B9ull) ^ k;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

double Cestello::freccia_m() const {
    // la freccia del tubo: 4,5 m tutto fuori e libero [M, una fonte]; teso sulla sonda molto meno (STIMA). Solo disegno
    if (tubo_ <= 0.0) return 0.0;
    const double f = tubo_ / d_.tubo_m;
    return (stato_ == Stato::agganciato ? 1.0 : 4.5) * f * f;
}

Cestello::Luce Cestello::luce(double t) const {
    if (luce_ != Luce::verde_lampeggia) return luce_;
    return std::fmod(std::max(t, 0.0), 1.0) < 0.5 ? Luce::verde : Luce::spente;
}

void Cestello::sgancia(double, double v_corda, const char* perche) {
    stato_ = Stato::pronto;
    distacco_ms_ = v_corda;
    ++distacchi_;
    armato_ = false;
    lungo_prima_ = -1e9;
    riparti_ = true;   // la bocca resta dov'è: l'oscillatore riparte da lì, fermo, attorno all'equilibrio del tubo di adesso
    fatti_.push_back(perche);
    // 0.91 (docs/11 §6.5): al distacco, raramente, il cherosene sul parabrezza; più raramente nella presa. Dal seme, dal tentativo e dal contatore
    if (r091_) {
        if (caso(3) < d_.p_cherosene_vetro) fatti_.push_back("CHEROSENE SUL PARABREZZA");
        if (caso(4) < d_.p_cherosene_presa) fatti_.push_back("CHEROSENE NELLA PRESA");
    }
}

double Cestello::passo(double t, double dt, const PosaCisterna& c, const SondaRicevitore& s, bool aiuto, double spazio_kg, double kg_da_dare, double distanza_m) {
    double kg = 0.0;
    // la finestra di coda e gli assi dell'aria: il tubo pende nella corrente, sotto la linea del volo
    uscita_ = piu(piu(c.pos, per(c.avanti, d_.coda_x)), piu(per(c.destra, d_.coda_y), per(c.giu, -d_.coda_z)));
    const V su_mondo{0.0, 0.0, 1.0};
    const V f = unita(c.aria, c.avanti);
    lato_ = unita(vettoriale(f, su_mondo), c.destra);
    su_ = unita(vettoriale(lato_, f), su_mondo);
    const double v_aria = std::max(norma(c.aria), 50.0);
    const double nodi = c.ias / 0.514444;
    const double frazione = std::clamp((nodi - d_.nodi_lento) / (d_.nodi_veloce - d_.nodi_lento), 0.0, 1.0);
    const double th = (d_.angolo_lento_deg + (d_.angolo_veloce_deg - d_.angolo_lento_deg) * frazione) * std::numbers::pi / 180.0;
    const bool alta = c.pos[2] >= d_.pavimento_m;
    const bool dritto = c.dritto_s >= d_.rossa_s;

    // l'operatore
    if (kg_da_dare > 0.0 && !chiuso_ && stato_ == Stato::agganciato && (kg_dati_ >= kg_da_dare - 0.01 || spazio_kg < 0.5)) {
        chiuso_ = true;
        fatti_.push_back("TRAVASO FINITO");
    }
    switch (stato_) {
        case Stato::dentro:
            // 0.91: il tubo che non si svolge (guasto del giorno): resta dentro, e le luci spente
            if (!chiuso_ && !tubo_bloccato_ && c.finestra && alta && distanza_m < d_.vicino_m && c.dritto_s >= d_.dritto_s) stato_ = Stato::svolge;
            break;
        case Stato::svolge:
            tubo_ = std::min(d_.tubo_m, tubo_ + d_.svolgi_ms * dt);
            if (!c.finestra || !dritto || chiuso_) stato_ = Stato::riavvolge;
            else if (tubo_ >= d_.tubo_m) stato_ = Stato::pronto;
            break;
        case Stato::pronto:
            if (tubo_ < d_.tubo_m) tubo_ = std::min(d_.tubo_m, tubo_ + d_.tamburo_ms * dt);   // dopo un distacco il tamburo lo ridà tutto
            if (!c.finestra || !dritto || chiuso_) stato_ = Stato::riavvolge;
            break;
        case Stato::riavvolge:
            tubo_ = std::max(0.0, tubo_ - d_.riavvolgi_ms * dt);
            if (tubo_ <= 0.0) stato_ = Stato::dentro;
            break;
        case Stato::agganciato: break;
    }

    if (stato_ == Stato::agganciato) {
        // sulla sonda: la bocca è la testa; il tamburo tiene il tubo teso seguendo il ricevitore avanti e indietro
        bocca_ = s.testa;
        vel_bocca_ = s.vel;
        corda_ = norma(meno(uscita_, bocca_));
        const double v_corda = (corda_ - corda_prima_) / dt;
        corda_prima_ = corda_;
        tubo_ = std::min(corda_, d_.tubo_m);
        asse_ = unita(meno(uscita_, bocca_), f);
        s_agganciato_ += dt;
        const bool verde = corda_ >= d_.tubo_m - d_.corsa_m + d_.verde_margine_m && corda_ <= d_.tubo_m - d_.verde_margine_m;
        if (!verde) s_fuori_verde_ += dt;
        luce_ = chiuso_ || c.dritto_s < d_.rossa_s ? Luce::rossa : verde ? Luce::verde : Luce::gialla;
        if (!s.fuori) sgancia(t, v_corda, "CESTELLO: SONDA RIENTRATA");
        else if (corda_ >= d_.tubo_m + d_.sfila_m || v_corda > d_.interrompe_ms) sgancia(t, v_corda, "DISTACCO");
        else if (-v_corda > d_.interrompe_ms) sgancia(t, v_corda, "CESTELLO: INTERROTTO, TROPPO VELOCI IN AVANTI");
        else if (corda_ <= d_.tubo_m - d_.corsa_m) sgancia(t, v_corda, "CESTELLO: INTERROTTO, TUBO TUTTO DENTRO");
        else if (!c.finestra || c.dritto_s < d_.stacca_s) sgancia(t, v_corda, "CESTELLO: INTERROTTO, LA CISTERNA VIRA");
        else if (kg_da_dare > kg_dati_ && !chiuso_ && !valvola_) {   // 0.91: la valvola che non apre, «СЦЕПКА» accesa e niente travaso
            // il travaso: 1600 l/min, meno negli ultimi 500 kg che il ricevitore può prendere
            const double portata = d_.portata_lmin * d_.densita_kgl / 60.0 * std::clamp(spazio_kg / d_.rallenta_kg, d_.portata_min, 1.0);
            kg = std::max(0.0, std::min({portata * dt, kg_da_dare - kg_dati_, spazio_kg}));
            // 0.91: la giunzione che perde, in travaso: il cherosene vela il parabrezza (il difetto del Su-24M, dossier 34 §2.3)
            if (giunzione_ && kg > 0.0 && !giunzione_detta_) giunzione_detta_ = true, fatti_.push_back("CHEROSENE DALLA GIUNZIONE");
        }
        if (stato_ == Stato::pronto) {
            if (!c.finestra || c.dritto_s < d_.rossa_s || chiuso_) stato_ = Stato::riavvolge;
        }
        if (stato_ == Stato::agganciato) return kg;
    }

    // libero: l'equilibrio, e la bocca che oscilla attorno a lui
    const V equilibrio = piu(uscita_, piu(per(f, -tubo_ * std::cos(th)), per(su_, -tubo_ * std::sin(th))));
    if (riparti_) {
        sy_ = punto(meno(bocca_, equilibrio), lato_), sz_ = punto(meno(bocca_, equilibrio), su_), vy_ = vz_ = 0.0;
        riparti_ = false;
    }
    double fy = 0.0, fz = -tubo_ * d_.scia_ms / v_aria;   // la corrente verso il basso dietro il contenitore
    if (tu_.attiva()) {
        tu_.avanza(c.h_suolo, v_aria, dt);
        fy += tubo_ * tu_.v / v_aria, fz -= tubo_ * tu_.w / v_aria;   // w in giù negli assi del corpo
    }
    // l'onda di prua del ricevitore: vicino al muso il cestello è spinto via e in su
    if (!primo_ && tubo_ > 0.0) {
        const V dm = meno(bocca_, s.muso);
        const double dist = norma(dm);
        if (dist < d_.onda_raggio_m) {
            const double k = d_.onda_m * (1.0 - dist / d_.onda_raggio_m) * (1.0 - dist / d_.onda_raggio_m);
            const double py = punto(dm, lato_), pz = punto(dm, su_), n = std::max(std::hypot(py, pz), 0.05);
            fy += k * py / n, fz += k * (pz / n + d_.onda_su);
        }
    }
    const double w = 2.0 * std::numbers::pi / d_.periodo_s;
    vy_ += (-w * w * (sy_ - fy) - 2.0 * d_.smorzamento * w * vy_) * dt, sy_ += vy_ * dt;
    vz_ += (-w * w * (sz_ - fz) - 2.0 * d_.smorzamento * w * vz_) * dt, sz_ += vz_ * dt;
    bocca_prima_ = bocca_;
    bocca_ = piu(equilibrio, piu(per(lato_, sy_), per(su_, sz_)));
    vel_bocca_ = primo_ ? c.vel : per(meno(bocca_, bocca_prima_), 1.0 / dt);
    primo_ = false;
    asse_ = unita(meno(uscita_, bocca_), f);
    corda_ = norma(meno(uscita_, bocca_));

    // le luci, fuori dal contatto (docs/11 §6.6, R4-A): verde lampeggiante «pronto», rossa «non agganciare» e fissa a fine attività
    if (stato_ == Stato::pronto) luce_ = tubo_ >= d_.tubo_m ? Luce::verde_lampeggia : Luce::gialla;
    else if (stato_ == Stato::riavvolge) luce_ = Luce::rossa;
    else if (stato_ == Stato::dentro) luce_ = chiuso_ && c.finestra ? Luce::rossa : Luce::spente;
    else luce_ = Luce::spente;

    // 0.91 (docs/11 §6.5): il cestello che urta il muso fuori dalla sonda (avvicinamento troppo alto o di lato): un colpo al rivestimento,
    // raramente al parabrezza. Una volta, poi ci si deve allontanare di 3 m perché possa ricapitare
    if (r091_ && tubo_ > 0.0 && stato_ != Stato::agganciato) {
        const double dm = norma(meno(bocca_, s.muso)), dt_testa = norma(meno(bocca_, s.testa));
        if (dm > 3.0) urto_armato_ = true;
        if (urto_armato_ && dm < d_.urto_muso_m && dt_testa > d_.presa_m) {
            urto_armato_ = false;
            ++urti_muso_;
            ++contatore_;
            fatti_.push_back(caso(5) < d_.p_parabrezza ? "URTO COL CESTELLO: MUSO E PARABREZZA" : "URTO COL CESTELLO SUL MUSO");
        }
    }
    // il contatto: la testa passa la bocca andando avanti, vicino all'asse
    if (tubo_ > 0.0 && !punta_spezzata_) {   // 0.91: con la punta spezzata non si aggancia più
        const V rel = meno(s.testa, bocca_);
        const double lungo = punto(rel, asse_);
        const double radiale = norma(meno(rel, per(asse_, lungo)));
        if (lungo < -d_.riarma_m) armato_ = true;
        if (stato_ == Stato::pronto && s.fuori && armato_ && lungo_prima_ < 0.0 && lungo >= 0.0 && radiale <= d_.portata_m) {
            armato_ = false;
            const V vrel = meno(s.vel, vel_bocca_);
            Tentativo q;
            q.t = t, q.chiusura = punto(vrel, asse_), q.traverso = norma(meno(vrel, per(asse_, q.chiusura))), q.scarto = radiale, q.aiuto = aiuto;
            const double presa = d_.presa_m * (aiuto ? d_.aiuto_presa : 1.0);
            const double lenta = aiuto ? d_.aiuto_incompleta_ms : d_.incompleta_ms, buona = aiuto ? d_.aiuto_buona_ms : d_.buona_ms;
            if (radiale > presa) q.esito = Esito::fuori_presa;
            else if (q.traverso > d_.traverso_ms) q.esito = Esito::di_traverso;
            else if (q.chiusura < lenta) q.esito = Esito::incompleto;
            else if (q.chiusura <= buona) q.esito = Esito::aggancio;
            else if (q.chiusura <= d_.frusta_ms) q.esito = caso(1) < d_.p_frusta ? Esito::frusta : Esito::aggancio;
            else q.esito = Esito::troppo_veloce;
            ++contatore_;
            tentativi_.push_back(q);
            if (q.esito == Esito::aggancio) {
                stato_ = Stato::agganciato;
                ++agganci_;
                falliti_ = 0;
                ultima_chiusura_ = q.chiusura;
                kg_tentativo_ = 0.0;
                bocca_ = s.testa;
                corda_ = corda_prima_ = norma(meno(uscita_, bocca_));
                luce_ = Luce::gialla;
                fatti_.push_back("СЦЕПКА");
            } else if (r091_ && q.esito == Esito::frusta) {
                // 0.91 (docs/11 §6.5, R7-A): il tubo frusta e il cestello si strappa, e resta sulla sonda. La cisterna non rifornisce più nessuno: il
                // tubo senza cestello rientra
                strappato_ = true, chiuso_ = true;
                stato_ = Stato::riavvolge;
                ++distacchi_;
                fatti_.push_back("CESTELLO STRAPPATO: RESTA SULLA SONDA");
                fatti_.push_back("CISTERNA: CESTELLO PERSO, PER OGGI È FINITA");
            } else {
                ++falliti_;
                fatti_.push_back(std::string("CESTELLO: NIENTE AGGANCIO, ") + nome_esito(q.esito));
                // 0.91: troppo forte o di traverso, la punta della sonda si spezza una volta su tre
                if (r091_ && (q.esito == Esito::troppo_veloce || q.esito == Esito::di_traverso) && caso(2) < d_.p_punta) {
                    punta_spezzata_ = true;
                    fatti_.push_back("SONDA: PUNTA SPEZZATA");
                }
                if (falliti_ >= d_.tentativi) {
                    chiuso_ = true;
                    stato_ = Stato::riavvolge;
                    fatti_.push_back("CISTERNA: TRE TENTATIVI FALLITI, PER OGGI È FINITA");
                }
            }
        }
        lungo_prima_ = lungo;
    } else {
        lungo_prima_ = -1e9;
    }
    return kg;
}

void Cestello::prova_contatto(double t, double chiusura, Esito esito, bool punta) {
    Tentativo q;
    q.t = t, q.chiusura = chiusura, q.esito = esito;
    ++contatore_;
    tentativi_.push_back(q);
    armato_ = false;
    if (r091_ && esito == Esito::frusta) {
        strappato_ = true, chiuso_ = true;
        stato_ = Stato::riavvolge;
        ++distacchi_;
        fatti_.push_back("CESTELLO STRAPPATO: RESTA SULLA SONDA");
        fatti_.push_back("CISTERNA: CESTELLO PERSO, PER OGGI È FINITA");
        return;
    }
    ++falliti_;
    fatti_.push_back(std::string("CESTELLO: NIENTE AGGANCIO, ") + nome_esito(esito));
    if (r091_ && punta && (esito == Esito::troppo_veloce || esito == Esito::di_traverso)) {
        punta_spezzata_ = true;
        fatti_.push_back("SONDA: PUNTA SPEZZATA");
    }
}

void Cestello::prova_aggancia(double t, const SondaRicevitore& s) {
    Tentativo q;
    q.t = t, q.chiusura = d_.chiusura_nominale_ms;
    tentativi_.push_back(q);
    stato_ = Stato::agganciato;
    tubo_ = d_.tubo_m;
    ++agganci_;
    falliti_ = 0;
    ultima_chiusura_ = q.chiusura;
    bocca_ = s.testa;
    corda_ = corda_prima_ = norma(meno(uscita_, bocca_));
    fatti_.push_back("СЦЕПКА");
}

std::uint64_t Cestello::impronta() const {
    if (stato_ == Stato::dentro && tubo_ <= 0.0 && tentativi_.empty() && !chiuso_) return 0u;
    std::uint64_t h = 1469598103934665603ull;
    const auto mix = [&h](double v) { h = (h ^ std::bit_cast<std::uint64_t>(v)) * 1099511628211ull; };
    mix(static_cast<double>(stato_)), mix(tubo_), mix(sy_), mix(sz_), mix(vy_), mix(vz_), mix(bocca_[0]), mix(bocca_[1]), mix(bocca_[2]);
    mix(static_cast<double>(agganci_ + 16 * falliti_ + 256 * static_cast<int>(tentativi_.size()) + 65536 * distacchi_)), mix(kg_dati_), mix(chiuso_ ? 1.0 : 0.0);
    if (strappato_ || punta_spezzata_ || urti_muso_ > 0) mix(static_cast<double>((strappato_ ? 1 : 0) + (punta_spezzata_ ? 2 : 0) + 4 * urti_muso_));   // 0.91: solo se è successo
    return h;
}

}  // namespace prizrak
