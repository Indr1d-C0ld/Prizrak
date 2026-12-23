// I sensori passivi aria-aria nel volo (nodo 78, regola sensori_078; docs/08_progetto_puntamento_e_cannone.md §3, §5.1–§5.3, §6.1, §7 e la riga 78
// del §8). L'IRST sul modello dell'OLS-27 (app/irst.*) acceso dalla leva IRST della console destra: cerca nella sua finestra, tiene le tracce,
// aggancia un bersaglio solo e ne misura la distanza col telemetro laser dentro la sua portata. I modi di combattimento vicino col tasto ` in
// ciclo: ВС (la fascia verticale, aggancio da solo), ОПТ (il cerchio sull'asse o sul cursore), ШЛЕМ (l'anello del casco, spostato dal brandeggio
// dentro la vista fissa), Фи0 (solo il cercatore del missile: senza missili aria-aria fino al nodo 81 dice che non c'è). La lista aria con le
// tracce ricevute da terra e la pagina ВОЗД. dell'MFD sinistro; il tipo resta ignoto finché non si identifica, e l'oggetto vero non si mostra
// mai. L'interrogazione IFF Parol' col tasto /: risponde solo chi lo ha, chi non risponde resta ignoto, e l'interrogazione emette.
// In questo nodo si designa e si misura: nessun lancio. IRST e casco non emettono; il laser nel 1986 non lo sente nessuno.

#include <algorithm>
#include <cmath>
#include <numbers>
#include <set>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr int NUMERO_TERRA = 10000;   // da qui in su le tracce ricevute da terra
constexpr double STESSA_DIREZIONE_DEG = 3.0;   // una traccia di terra entro tanto da una dell'IRST è la stessa (STIMA)
constexpr int RIGHE_ARIA = 6;

std::string segno2(double v) {
    const int n = static_cast<int>(std::lround(v));
    char b[8];
    std::snprintf(b, sizeof b, "%+03d", std::clamp(n, -99, 99));
    return b;
}
const char* sigla_classe(const std::string& c) { return c == "caccia" ? "CAC" : c == "grandi" ? "GRA" : c == "elicotteri" ? "ELI" : c == "altri" ? "ALT" : "---"; }
}  // namespace

bool VoloProva::irst_acceso() const { return regole_.sensori_078 && sensori_dati_ && pannello("irst", 0) != 0 && avionica_.bus(); }

bool VoloProva::vista_di_cabina() const { return vista_ == "frontale" || vista_ == "alta" || vista_ == "fianco_s" || vista_ == "fianco_d"; }

std::array<double, 2> VoloProva::centro_vista_casco() const {
    // Qui lo schermo entra nella simulazione, e solo qui: l'anello parte dal centro della vista. Un nastro prima della 1.8.0 lo ha volato con le
    // viste della tela 640 × 480 (regola tela_960)
    if (!regole_.tela_960)
        if (const auto* v = geometria_nastro_640().vista(vista_)) return {v->sguardo_destra, -v->sguardo_giu};
    const auto [destra, giu] = cockpit_.sguardo(vista_);
    return {destra, -giu};
}

bool VoloProva::casco_attivo() const {
    return regole_.sensori_078 && sensori_dati_ && modo_vicino_ == ModoVicino::shlem && vista_di_cabina();
}

PosaIrst VoloProva::posa_irst() const {
    const auto& s = aereo_.stato();
    return {{s.x, s.y, s.z}, aereo_.verso_mondo({1, 0, 0}), aereo_.verso_mondo({0, 1, 0}), aereo_.verso_mondo({0, 0, 1})};
}

AmbienteIrst VoloProva::ambiente_irst() const {
    AmbienteIrst a;
    a.visibilita_m = meteo_ora_.visibilita_m;
    // la pioggia sta sotto le nubi: sotto la base dello strato più basso, o sotto i 3000 m se non ce ne sono (STIMA)
    double tetto = 3000.0;
    for (const StratoNube& n : meteo_ora_.strati) tetto = std::min(tetto, n.base);
    if (!meteo_ora_.strati.empty()) tetto = std::max(tetto, 300.0);
    a.pioggia = [this, tetto](double x, double y, double z) { return z < tetto ? campo_pioggia_.mm_h_a(x, y) : 0.0; };
    a.nube = [this](double ax, double ay, double az, double bx, double by, double bz) { return nube_fra(ax, ay, az, bx, by, bz); };
    a.sole_su = sole_el_ > 0.0;
    const double e = sole_el_ * G, z = sole_az_ * G;
    a.sole = {std::sin(z) * std::cos(e), std::cos(z) * std::cos(e), std::sin(e)};
    a.sole_el_deg = sole_el_;
    a.copertura = meteo_ora_.copertura();
    a.terreno = &terreno_;
    return a;
}

void VoloProva::aggiungi_aereo_prova(const SorgenteIR& s, const std::string& tipo, const std::string& base, double sigma_m2) {
    AereoProva a{s, tipo, base, sigma_m2};
    if (sensori_dati_) a.s.classe = firme_ir_.classe_di(tipo);
    aerei_prova_.push_back(std::move(a));
}

void VoloProva::sorgente_ir(const BersaglioRadar& b, const std::string& tipo, double apertura_m, const std::string& base, double regime, double sigma_m2) {
    // 0.80: per il radar di bordo, la sezione radar del tipo; e se è un aereo dei nostri con l'avvisatore
    sorgenti_sigma_.push_back(sigma_m2);
    sorgenti_beryoza_.push_back(!base.empty() && std::find(dati_rb_.beryoza_tipi.begin(), dati_rb_.beryoza_tipi.end(), tipo) != dati_rb_.beryoza_tipi.end() ? 1 : 0);
    SorgenteIR s;
    s.id = b.id;
    s.x = b.x, s.y = b.y, s.z = b.z, s.vx = b.vx, s.vy = b.vy, s.vz = b.vz;
    s.avanti = b.avanti;
    s.classe = firme_ir_.classe_di(tipo);
    s.regime = regime;
    s.apertura_m = apertura_m;
    sorgenti_ir_.push_back(s);
    sorgenti_parol_.push_back(dati_iff_.ha_parol(tipo, base) ? 1 : 0);
}

void VoloProva::sorgenti_ir_aggiorna() {
    // Gli aerei del mondo come sorgenti infrarosse: i voli del calendario in aria, i caccia decollati, gli E-3 in orbita. Gli stessi che vedono i
    // radar (cielo_passo), con la classe del loro tipo e il regime ricavato dal volo
    sorgenti_ir_.clear();
    sorgenti_parol_.clear();
    sorgenti_sigma_.clear();
    sorgenti_beryoza_.clear();
    const RegimiIR& rg = firme_ir_.regimi;
    if (cielo_c_e_ && calendario_) {
        const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
        const auto& voli = calendario_->voli();
        const auto& tipi = calendario_->tipi();
        const auto& basi = calendario_->basi();
        for (std::size_t n = 0; n < voli.size(); ++n) {
            const VoloCalendario& v = voli[n];
            if (!v.attivo(t_s)) continue;
            const PosaVolo p = posa_volo(static_cast<int>(n), t_s, true);
            if (p.a_terra) continue;
            const TipoAereo& tipo = tipi[static_cast<std::size_t>(v.tipo)];
            BersaglioRadar b;
            b.id = 1000 + v.coda;
            b.x = p.x, b.y = p.y, b.z = p.z;
            const double pr = p.prua * G, vo = std::sqrt(std::max(p.velocita * p.velocita - p.vz * p.vz, 0.0));
            b.vx = std::sin(pr) * vo, b.vy = std::cos(pr) * vo, b.vz = p.vz;
            b.avanti = {std::sin(pr), std::cos(pr), 0.0};
            const std::string base = v.patto && v.base >= 0 && v.base < static_cast<int>(basi.size()) ? basi[static_cast<std::size_t>(v.base)].id
                                     : v.patto && v.base >= static_cast<int>(basi.size()) ? calendario_->base_di(v.base).id : std::string();   // 0.88: una base riservata (la Sosna)
            sorgente_ir(b, tipo.id, tipo.apertura_m, base, p.vz > 1.5 ? rg.salita : p.vz < -1.5 ? rg.discesa : rg.crociera, tipo.sigma_m2);
        }
        if (reazione_)
            for (const auto& c : reazione_->caccia()) {
                if (c->fase == ReazioneAerea::Fase::in_attesa) continue;
                const TipoAereo& tipo = tipi[static_cast<std::size_t>(c->tipo)];
                BersaglioRadar b;
                b.id = c->id;
                b.x = c->x, b.y = c->y, b.z = c->z;
                const double pr = c->prua * G;
                b.vx = std::sin(pr) * c->v, b.vy = std::cos(pr) * c->v, b.vz = c->vz;
                b.avanti = {std::sin(pr), std::cos(pr), 0.0};
                std::string base;
                if (c->patto && c->sito >= 0 && c->sito < static_cast<int>(reazione_->siti().size()))
                    if (const int q = reazione_->siti()[static_cast<std::size_t>(c->sito)].base; q >= 0 && q < static_cast<int>(basi.size())) base = basi[static_cast<std::size_t>(q)].id;
                const double regime = c->fase == ReazioneAerea::Fase::decollo ? rg.caccia_decollo : c->fase == ReazioneAerea::Fase::vettore ? rg.caccia_vettore : rg.caccia_scorta;
                sorgente_ir(b, tipo.id, tipo.apertura_m, base, regime, tipo.sigma_m2);
            }
    }
    // gli E-3 delle orbite di awacs.toml (quelli del calendario sono già fra i voli)
    for (std::size_t i = 0; i < awacs_.size(); ++i) {
        const Awacs& w = awacs_[i];
        if (w.volo >= 0 || !w.in_orbita) continue;
        BersaglioRadar b;
        b.id = 600 + static_cast<int>(i);
        b.x = w.x, b.y = w.y, b.z = w.z;
        const double pr = w.prua * G;
        b.vx = std::sin(pr) * 170.0, b.vy = std::cos(pr) * 170.0;
        b.avanti = {std::sin(pr), std::cos(pr), 0.0};
        sorgente_ir(b, "E3", 44.4, "", rg.crociera, 100.0);   // la sezione radar dell'E-3 di data/traffico_aereo/militari.toml
    }
    for (const AereoProva& a : aerei_prova_) {
        sorgenti_ir_.push_back(a.s);
        sorgenti_parol_.push_back(dati_iff_.ha_parol(a.tipo, a.base) ? 1 : 0);
        sorgenti_sigma_.push_back(a.sigma_m2);
        sorgenti_beryoza_.push_back(!a.base.empty() && std::find(dati_rb_.beryoza_tipi.begin(), dati_rb_.beryoza_tipi.end(), a.tipo) != dati_rb_.beryoza_tipi.end() ? 1 : 0);
    }
}

void VoloProva::comando_modo_vicino() {
    // ` in ciclo (08 §5.5): niente, ВС, ОПТ, ШЛЕМ, Фи0. Cambiando modo si lascia quel che si teneva
    modo_vicino_ = static_cast<ModoVicino>((static_cast<int>(modo_vicino_) + 1) % 5);
    irst_.lascia();
    const bool spento = !irst_acceso();
    switch (modo_vicino_) {
        case ModoVicino::nessuno: annota("COMBATTIMENTO VICINO: SPENTO"); break;
        case ModoVicino::vs: annota(std::string("ВС: FASCIA VERTICALE") + (spento ? " · IRST SPENTO" : "")); break;
        case ModoVicino::opt:
            cursore_.az = cursore_.el = 0.0;   // il cerchio parte dall'asse
            annota(std::string("ОПТ: CERCHIO SULL'ASSE") + (spento ? " · IRST SPENTO" : ""));
            break;
        case ModoVicino::shlem: {
            const auto c = centro_vista_casco();
            anello_.centra(c[0], c[1], dati_irst_);
            vista_casco_ = vista_;
            annota(std::string("ШЛЕМ: ANELLO DEL CASCO") + (spento ? " · IRST SPENTO" : ""));
            break;
        }
        // 0.81: con un missile infrarosso sulla stazione scelta il suo cercatore guarda sull'asse; senza, come alla 0.80
        case ModoVicino::fi0: annota(famiglia_aa_scelta() == FamigliaAA::ir ? "ФИ0: IL CERCATORE GUARDA SULL'ASSE" : "ФИ0: NESSUN CERCATORE"); break;
    }
}

void VoloProva::comando_iff() {
    // L'interrogazione Parol' (dossier 02 §6.2, 32 §7.3): un treno d'impulsi in avanti. Risponde solo chi ha il Parol'; chi non risponde resta
    // ignoto, non diventa nemico. Emette (08 §6.1): per la sua durata lo sentono gli ascoltatori della difesa
    if (!avionica_.bus()) {
        annota("IFF: SENZA CORRENTE");
        return;
    }
    if (!iff_acceso()) {
        annota("IFF SPENTO: NESSUNA INTERROGAZIONE");
        return;
    }
    ++iff_interrogazioni_;
    iff_fino_ = passi_ + static_cast<std::uint64_t>(std::lround(dati_iff_.durata_s * 60.0));
    const PosaIrst p = posa_irst();
    const auto nel_cono = [&](double x, double y, double z) {
        const double dx = x - p.pos[0], dy = y - p.pos[1], dz = z - p.pos[2], n = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (n < 1.0 || n > dati_iff_.portata_m) return false;
        return std::acos(std::clamp((dx * p.avanti[0] + dy * p.avanti[1] + dz * p.avanti[2]) / n, -1.0, 1.0)) / G <= dati_iff_.campo_deg;
    };
    std::set<int> rispondono;
    for (std::size_t i = 0; i < sorgenti_ir_.size(); ++i) {
        const SorgenteIR& s = sorgenti_ir_[i];
        if (sorgenti_parol_[i] && nel_cono(s.x, s.y, s.z) && Radar::linea_di_vista(terreno_, p.pos[0], p.pos[1], p.pos[2], s.x, s.y, s.z)) rispondono.insert(s.id);
    }
    int marche = 0, interrogate = 0;
    const auto segna_traccia = [&](int numero, int vero) {
        NotaAria& n = note_aria_[numero];
        n.interrogato = true;
        ++interrogate;
        if (rispondono.count(vero) && !n.nostro) n.nostro = true, ++marche;
        else if (rispondono.count(vero)) ++marche;
    };
    for (const TracciaIrst& t : irst_.tracce())
        if (std::acos(std::clamp(t.dir[0] * p.avanti[0] + t.dir[1] * p.avanti[1] + t.dir[2] * p.avanti[2], -1.0, 1.0)) / G <= dati_iff_.campo_deg) segna_traccia(t.numero, t.vero);
    for (const TracciaTerra& g : tracce_terra_)
        if (nel_cono(g.x, g.y, g.ha_quota ? g.z : p.pos[2])) segna_traccia(g.numero, g.id_vero);
    if (radar_c_e())   // 0.80: anche le tracce del radar hanno la loro marca
        for (const TracciaBordo& t : radar_bordo_.tracce())
            if (nel_cono(t.x, t.y, t.z)) segna_traccia(t.numero, t.vero);
    iff_risposte_ += marche;
    annota("IFF: INTERROGAZIONE " + std::to_string(iff_interrogazioni_) + " · TRACCE " + std::to_string(interrogate) + " · RISPOSTE " + std::to_string(marche) + " · EMETTE");
}

std::vector<VoceHud> VoloProva::tracce_hud() const {
    std::vector<VoceHud> r;
    if (radar_c_e())   // 0.80: le tracce e gli echi del radar
        for (const TracciaBordo& t : radar_bordo_.tracce()) {
            const auto c = aereo_.verso_corpo(t.dir);
            if (c[0] < 0.1) continue;
            VoceHud v;
            v.voce = t.numero;
            v.az = std::atan2(c[1], c[0]) / G, v.el = std::asin(std::clamp(-c[2], -1.0, 1.0)) / G;
            v.distanza_m = t.distanza_m;
            v.genere = Genere::aria;
            if (std::abs(v.az) <= CursoreHud::AZ_MAX + SOTTO_CURSORE_DEG && v.el >= CursoreHud::EL_MIN && v.el <= CursoreHud::EL_MAX + SOTTO_CURSORE_DEG) r.push_back(v);
        }
    if (!irst_acceso()) return r;
    for (const TracciaIrst& t : irst_.tracce()) {
        const auto c = aereo_.verso_corpo(t.dir);
        if (c[0] < 0.1) continue;
        VoceHud v;
        v.voce = t.numero;
        v.az = std::atan2(c[1], c[0]) / G, v.el = std::asin(std::clamp(-c[2], -1.0, 1.0)) / G;
        v.distanza_m = t.distanza_m > 0.0 ? t.distanza_m : 1e9;
        v.genere = Genere::aria;
        if (std::abs(v.az) <= CursoreHud::AZ_MAX + SOTTO_CURSORE_DEG && v.el >= CursoreHud::EL_MIN && v.el <= CursoreHud::EL_MAX + SOTTO_CURSORE_DEG) r.push_back(v);
    }
    return r;
}

void VoloProva::comando_aggancio_aria() {
    // AGGANCIO in ATT-VOZ (08 §5.1 punto 3, §5.3): secondo il modo, il cerchio di ОПТ, l'anello del casco o la traccia sotto il cursore dell'HUD
    // vanno all'IRST. Con un bersaglio già agganciato, o un aggancio in corso, il tasto lo lascia. Mai verso terra: l'IRST e il casco non designano a terra
    if (comando_aggancio_radar()) return;   // 0.80: il radar, quando tocca a lui
    if (irst_.agganciata() || irst_.in_aggancio()) {
        irst_.lascia();
        annota("IRST: AGGANCIO LASCIATO");
        return;
    }
    if (modo_vicino_ == ModoVicino::fi0) {
        annota(famiglia_aa_scelta() == FamigliaAA::ir ? "ФИ0: IL CERCATORE AGGANCIA DA SÉ, COL TRAPEZIO FUORI" : "ФИ0: NESSUN CERCATORE");
        return;
    }
    if (!irst_acceso()) {
        annota("AGGANCIO: IRST SPENTO");
        return;
    }
    const DatiIrst& d = dati_irst_;
    switch (modo_vicino_) {
        case ModoVicino::vs: annota("ВС: AGGANCIA DA SOLO NELLA FASCIA"); break;
        case ModoVicino::opt: {
            const bool al_cursore = cursore_attivo();
            irst_.chiedi_aggancio(al_cursore ? cursore_.az : 0.0, al_cursore ? cursore_.el : 0.0, d.opt_raggio_deg, d.opt_aggancio_s);
            break;
        }
        case ModoVicino::shlem: {
            if (!vista_di_cabina()) {
                annota("ШЛЕМ: SOLO NELLE VISTE DI CABINA");
                break;
            }
            // dal casco all'IRST: il passaggio fra sensori dello stesso genere, col suo tempo (08 §3.5)
            const PassaggioSensori ps = passaggio(Sorgente::casco, Sorgente::irst, Genere::aria, true);
            if (!ps.possibile) {
                annota("ШЛЕМ: " + ps.motivo);
                break;
            }
            irst_.chiedi_aggancio(anello_.az, anello_.el, d.anello_raggio_deg, d.passaggio_casco_s);
            break;
        }
        default:
            if (voce_cursore_ > 0 && irst_.chiedi_aggancio_traccia(voce_cursore_, posa_irst())) aria_scelta_ = voce_cursore_;
            else annota("AGGANCIO: NESSUNA TRACCIA SOTTO IL CURSORE");
            break;
    }
}

void VoloProva::passo_sensori(const ComandiBanco& c, double dt) {
    // gli aerei di prova vanno dritti
    for (AereoProva& a : aerei_prova_) a.s.x += a.s.vx * dt, a.s.y += a.s.vy * dt, a.s.z += a.s.vz * dt;
    const bool acceso = irst_acceso();
    if (acceso || c.iff || pul() > 0) sorgenti_ir_aggiorna();   // 0.80: anche per il radar
    else if (!sorgenti_ir_.empty()) sorgenti_ir_.clear(), sorgenti_parol_.clear();
    if (c.modo_vicino) comando_modo_vicino();
    // l'anello del casco torna al centro quando si cambia vista: non c'è lo sguardo libero (decisione 8)
    if (modo_vicino_ == ModoVicino::shlem && vista_di_cabina() && vista_ != vista_casco_) {
        const auto q = centro_vista_casco();
        anello_.centra(q[0], q[1], dati_irst_);
        vista_casco_ = vista_;
    }
    // le tracce ricevute da terra (Lazur'/Biryuza, 02 §6.3): in sola ricezione. I quadri militari dell'est, senza la propria traccia
    if ((terra_tra_s_ -= dt) <= 0.0) {
        terra_tra_s_ = dati_irst_.terra_ogni_s;
        tracce_terra_.clear();
        const auto& s = aereo_.stato();
        if (cielo_c_e_ && avionica_.bus())
            for (std::size_t i = 0; i < centri_.size(); ++i) {
                if (!centri_[i]->est || !centri_[i]->quadro.militare()) continue;
                for (const TracciaQuadro& q : centri_[i]->quadro.tracce()) {
                    if (std::hypot(q.x - s.x, q.y - s.y) < dati_irst_.terra_proprio_m) continue;
                    tracce_terra_.push_back({NUMERO_TERRA + static_cast<int>(i) * 1000 + q.numero % 1000, q.id_vero, q.x, q.y, q.z, tempo(), q.ha_quota, q.stato == Correlazione::correlata});
                }
            }
    }
    if (c.iff) comando_iff();

    ComandoIrst k;
    k.acceso = acceso;
    k.finestra = irst_finestra_;
    k.centro_az = irst_centro_az_, k.centro_el = irst_centro_el_;
    k.vs = modo_vicino_ == ModoVicino::vs;
    const PosaIrst p = posa_irst();
    irst_.passo(dt, p, k, sorgenti_ir_, ambiente_irst());
    switch (irst_.esito()) {
        case EsitoIrst::agganciato:
            annota(std::string("IRST: AGGANCIATO") + (modo_vicino_ != ModoVicino::nessuno ? std::string(" · ") + nome_modo_vicino(modo_vicino_) : std::string()));
            if (const TracciaIrst* t = irst_.agganciata()) aria_scelta_ = t->numero;
            rb_dopo_irst_ = {};
            break;
        case EsitoIrst::nessun_bersaglio:
            // 0.80: prima il sensore zitto; se non vede, il radar (se c'è ed è pronto): da lì si emette
            if (rb_dopo_irst_.attivo && rb_passa_a_irst_s_ < 0.0 && radar_usabile() && radar_bordo_.chiedi_aggancio(rb_dopo_irst_.az, rb_dopo_irst_.el, rb_dopo_irst_.raggio, rb_dopo_irst_.tra_s)) annota("IRST: NON LO VEDE · AL RADAR");
            else annota("IRST: NESSUN BERSAGLIO LÌ");
            rb_dopo_irst_ = {};
            break;
        case EsitoIrst::perso:
            annota("IRST: AGGANCIO PERSO");
            voce_.chiedi(Frase::aggancio_perso, tempo());
            break;
        case EsitoIrst::niente: break;
    }
    // quel che si sa di una traccia vive con lei
    std::erase_if(note_aria_, [this](const auto& n) {
        if (n.first > 5000 && n.first < NUMERO_TERRA) return std::none_of(radar_bordo_.tracce().begin(), radar_bordo_.tracce().end(), [&n](const TracciaBordo& t) { return t.numero == n.first; });   // 0.80: del radar
        if (n.first >= NUMERO_TERRA) return std::none_of(tracce_terra_.begin(), tracce_terra_.end(), [&n](const TracciaTerra& g) { return g.numero == n.first; });
        return std::none_of(irst_.tracce().begin(), irst_.tracce().end(), [&n](const TracciaIrst& t) { return t.numero == n.first; });
    });
    // riconoscere la classe, mai il tipo (PROPOSTA DI GIOCO): l'IRST agganciato da vicino, dentro la portata del laser; l'occhio, di giorno
    for (const TracciaIrst& t : irst_.tracce()) {
        if (t.falso()) continue;
        const SorgenteIR* s = nullptr;
        for (const SorgenteIR& q : sorgenti_ir_)
            if (q.id == t.vero) s = &q;
        if (!s) continue;
        NotaAria* n = nullptr;
        if (const auto it = note_aria_.find(t.numero); it != note_aria_.end()) n = &it->second;
        if (n && !n->classe.empty()) continue;
        const std::string& classe = firme_ir_.classi[static_cast<std::size_t>(s->classe)].filtro;
        const double dist = std::sqrt((s->x - p.pos[0]) * (s->x - p.pos[0]) + (s->y - p.pos[1]) * (s->y - p.pos[1]) + (s->z - p.pos[2]) * (s->z - p.pos[2]));
        if (t.stato == StatoTraccia::agganciato && t.distanza_m > 0.0 && t.distanza_m <= dati_irst_.identifica_irst_m) {
            NotaAria& q = note_aria_[t.numero];
            if ((q.vicino_s += dt) >= dati_irst_.identifica_irst_s) q.classe = classe;
        } else if (sole_el_ > 0.0 && t.stato != StatoTraccia::memoria && t.eta_s < 1.0 && dist <= dati_irst_.occhio_per_apertura * s->apertura_m) {
            note_aria_[t.numero].classe = classe;
        }
    }
    passo_radar_bordo(dt);   // 0.80: il radar aria-aria, sugli stessi aerei
}

std::vector<VoloProva::VoceAria> VoloProva::lista_aria(int filtro) const {
    std::vector<VoceAria> r;
    if (!regole_.sensori_078 || !sensori_dati_) return r;
    const auto& s = aereo_.stato();
    const auto angoli = [&](const std::array<double, 3>& d, VoceAria& v) {
        const auto c = aereo_.verso_corpo(d);
        v.az = std::atan2(c[1], c[0]) / G, v.el = std::asin(std::clamp(-c[2], -1.0, 1.0)) / G;
        v.davanti = c[0] > 0.0;
    };
    const auto nota = [&](VoceAria& v, int numero) {
        if (const auto it = note_aria_.find(numero); it != note_aria_.end()) {
            if (it->second.nostro) v.identita = 'N';
            v.interrogato = v.interrogato || it->second.interrogato;
            if (v.classe.empty()) v.classe = it->second.classe;
        }
    };
    std::vector<std::array<double, 3>> direzioni;
    for (const TracciaIrst& t : irst_.tracce()) {
        VoceAria v;
        v.numero = t.numero;
        v.irst = true;
        v.stato = t.stato;
        angoli(t.dir, v);
        if (t.distanza_m > 0.0) v.distanza_m = t.distanza_m, v.distanza = Distanza::misurata;
        nota(v, t.numero);
        r.push_back(v);
        direzioni.push_back(t.dir);
    }
    const std::size_t dell_irst = r.size();
    for (const TracciaTerra& g : tracce_terra_) {
        const double dx = g.x - s.x, dy = g.y - s.y, dz = (g.ha_quota ? g.z : s.z) - s.z, n = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
        const std::array<double, 3> d{dx / n, dy / n, dz / n};
        // la stessa di una dell'IRST, se sta nella stessa direzione: allora la traccia di terra le dà una distanza stimata e il piano noto
        VoceAria* stessa = nullptr;
        for (std::size_t i = 0; i < dell_irst && !stessa; ++i)
            if (std::acos(std::clamp(d[0] * direzioni[i][0] + d[1] * direzioni[i][1] + d[2] * direzioni[i][2], -1.0, 1.0)) / G <= STESSA_DIREZIONE_DEG && !r[i].terra) stessa = &r[i];
        if (stessa) {
            stessa->terra = true;
            if (stessa->distanza == Distanza::assente) stessa->distanza_m = n, stessa->distanza = Distanza::stimata;
            if (g.nota && stessa->identita == '?') stessa->identita = 'P';
            nota(*stessa, g.numero);
            continue;
        }
        VoceAria v;
        v.numero = g.numero;
        v.terra = true;
        v.stato = StatoTraccia::insegue;
        angoli(d, v);
        v.distanza_m = n, v.distanza = Distanza::stimata;
        if (g.nota) v.identita = 'P';
        nota(v, g.numero);
        r.push_back(v);
    }
    // 0.80: le tracce e gli echi del radar, distinte per sorgente: hanno la distanza e la velocità d'avvicinamento
    if (radar_c_e())
        for (const TracciaBordo& t : radar_bordo_.tracce()) {
            VoceAria v;
            v.numero = t.numero;
            v.radar = true;
            v.stato = t.stato;
            angoli(t.dir, v);
            v.distanza_m = t.distanza_m, v.distanza = Distanza::misurata;
            v.chiusura_m_s = t.chiusura_m_s, v.qualita = t.qualita;
            nota(v, t.numero);
            r.push_back(v);
        }
    if (filtro != ARIA_TUTTI)
        std::erase_if(r, [filtro](const VoceAria& v) {
            switch (filtro) {
                case ARIA_CACCIA: return v.classe != "caccia";
                case ARIA_GRANDI: return v.classe != "grandi";
                case ARIA_ELICOTTERI: return v.classe != "elicotteri";
                case ARIA_SCONOSCIUTI: return v.identita != '?';
                default: return false;
            }
        });
    return r;
}

std::optional<Traccia> VoloProva::traccia_aria() const {
    // 0.80: il radar agganciato viene prima (08 §4.4): ha la distanza anche lontano
    if (const TracciaBordo* b = radar_c_e() ? radar_bordo_.agganciata() : nullptr) {
        Traccia t;
        t.sorgente = Sorgente::radar;
        t.genere = Genere::aria;
        t.stato = b->stato;
        t.x = b->x, t.y = b->y, t.z = b->z, t.vx = b->vx, t.vy = b->vy;
        t.distanza = Distanza::misurata;
        t.errore_m = dati_rb_.precisione_m;
        t.qualita = b->qualita;
        t.eta_s = b->eta_s;
        t.oggetto = true;
        return t;
    }
    const TracciaIrst* a = irst_.agganciata();
    if (!a) return std::nullopt;
    const auto& s = aereo_.stato();
    Traccia t;
    t.sorgente = Sorgente::irst;
    t.genere = Genere::aria;
    t.stato = a->stato;
    const double d = a->distanza_m > 0.0 ? a->distanza_m : 1.0;   // senza distanza la posizione è solo una direzione, a un metro
    t.x = s.x + a->dir[0] * d, t.y = s.y + a->dir[1] * d, t.z = s.z + a->dir[2] * d;
    t.distanza = a->distanza_m > 0.0 ? Distanza::misurata : Distanza::assente;
    t.errore_m = a->distanza_m > 0.0 ? dati_irst_.laser_precisione_m : 0.0;
    t.qualita = std::clamp(a->rapporto / dati_irst_.soglia_aggancio(), 0.0, 1.0) * (a->stato == StatoTraccia::memoria ? 0.5 * std::clamp(1.0 - a->eta_s / dati_irst_.memoria_s, 0.0, 1.0) : 1.0);
    t.eta_s = a->eta_s;
    t.oggetto = !a->falso();
    return t;
}

Designato VoloProva::designato_aria() const {
    // 0.81 (D36): la stessa cosa di `designato()`, vista da chi vuole un bersaglio d'aria (volo_puntamento.cpp, `designato_unico`)
    return designato_unico(true);
}

void VoloProva::tasto_aria(int tasto) {
    // I tasti in basso della pagina ВОЗД.: FIL il filtro, SET la finestra dell'IRST, SEL la traccia dopo, AGG aggancia la scelta o lascia, FIN
    // sposta la finestra (allora i primi quattro sono sinistra, destra, su, giù)
    const DatiIrst& d = dati_irst_;
    // 0.80: MEN gira fra i tre menu (lista, finestra di ricerca, radar); il centro della ricerca è comune ai due sensori, dentro i limiti dell'IRST
    const bool rb = radar_c_e();
    if (rb && tasto == 9) {
        vozd_menu_ = (vozd_menu_ + 1) % 3;
        irst_sposta_ = vozd_menu_ == 1;
        return;
    }
    if (rb && vozd_menu_ == 2) {
        tasto_radar_bordo(tasto);
        return;
    }
    const double az_max = d.az_max_deg, el_min = d.el_min_deg;
    if (irst_sposta_) {
        if (tasto == 5) irst_centro_az_ = std::max(irst_centro_az_ - d.passo_az_deg, -az_max);
        if (tasto == 6) irst_centro_az_ = std::min(irst_centro_az_ + d.passo_az_deg, az_max);
        if (tasto == 7) irst_centro_el_ = std::min(irst_centro_el_ + d.passo_el_deg, d.el_max_deg);
        if (tasto == 8) irst_centro_el_ = std::max(irst_centro_el_ - d.passo_el_deg, el_min);
        if (tasto == 9) irst_sposta_ = false;
        return;
    }
    if (tasto == 5) filtro_aria_ = (filtro_aria_ + 1) % ARIA_FILTRI;
    if (tasto == 6) irst_finestra_ = (irst_finestra_ + 1) % static_cast<int>(d.finestre.size());
    if (tasto == 7) {
        const auto lista = lista_aria();
        if (lista.empty()) {
            aria_scelta_ = 0;
        } else {
            std::size_t i = 0;
            while (i < lista.size() && lista[i].numero != aria_scelta_) ++i;
            aria_scelta_ = lista[i < lista.size() ? (i + 1) % lista.size() : 0].numero;
        }
    }
    if (tasto == 8) {
        if (rb && (radar_bordo_.agganciata() || radar_bordo_.in_aggancio())) {
            radar_bordo_.lascia();
            rb_passa_a_irst_s_ = -1.0;
            annota("RADAR: AGGANCIO LASCIATO");
            return;
        }
        if (irst_.agganciata() || irst_.in_aggancio()) {
            irst_.lascia();
            annota("IRST: AGGANCIO LASCIATO");
            return;
        }
        const auto lista = lista_aria(ARIA_TUTTI);
        const auto it = std::find_if(lista.begin(), lista.end(), [this](const VoceAria& v) { return v.numero == aria_scelta_; });
        if (rb && it != lista.end() && it->radar) {   // 0.80: una traccia del radar si aggancia col radar
            if (!radar_bordo_.chiedi_aggancio_traccia(it->numero, posa_irst())) annota("AGGANCIO: RADAR NON PRONTO");
            return;
        }
        if (!irst_acceso()) {
            annota("AGGANCIO: IRST SPENTO");
            return;
        }
        if (it == lista.end()) {
            annota("AGGANCIO: NESSUNA TRACCIA SCELTA");
        } else if (it->irst) {
            irst_.chiedi_aggancio_traccia(it->numero, posa_irst());
        } else if (!it->davanti || std::abs(it->az) > d.az_max_deg || it->el < d.el_min_a(it->az) || it->el > d.el_max_deg) {
            annota("AGGANCIO: LA TRACCIA È FUORI DAL CAMPO DELL'IRST");
        } else {
            // una traccia di terra asserve l'IRST: guarda lì, dentro l'errore di chi l'ha data (STIMA 3°)
            irst_.chiedi_aggancio(it->az, it->el, STESSA_DIREZIONE_DEG, d.opt_aggancio_s);
        }
    }
    if (tasto == 9) irst_sposta_ = true;
}

void VoloProva::pagina_aria() {
    // La pagina ВОЗД. (08 §5.2, §3.6): la lista aria col filtro, lo stato dell'IRST (finestra e suo centro, scansione, aggancio, laser), le
    // interrogazioni IFF. Per riga: numero, sorgente (I IRST, З terra, И tutte e due), identità (? ignoto, N nostro, P piano noto), classe se
    // riconosciuta, azimut ed elevazione dall'asse, distanza in km (misurata dal laser, o stimata da terra con la З). L'oggetto vero non c'è mai
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) {
        conta_fuori_pagina(x, y, s, al);
        fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al);
    };
    if (radar_c_e() && vozd_menu_ == 2) {   // 0.80: nel menu del radar la pagina mostra il suo quadro
        pagina_quadro_radar();
        return;
    }
    t.riempi(static_cast<std::uint8_t>(C));
    static constexpr const char* FILTRI[ARIA_FILTRI] = {"TUTTI", "CACCIA", "GRANDI", "ELICOTT.", "SCONOSC."};
    const bool acceso = irst_acceso();
    const TracciaIrst* agg = irst_.agganciata();
    scrivi(3, 3, std::string("ВОЗД. ") + FILTRI[std::clamp(filtro_aria_, 0, ARIA_FILTRI - 1)], 6);
    std::string stato = "IRST SP";
    if (acceso) stato = agg ? (agg->stato == StatoTraccia::memoria ? "IRST MEM" : "IRST AGG") : irst_.in_aggancio() ? "IRST ..." : modo_vicino_ == ModoVicino::vs ? "IRST ВС" : "IRST CER";
    scrivi(125, 3, stato, acceso ? 7 : 3, Allinea::destra);
    t.linea_orizzontale(3, 124, 12, static_cast<std::uint8_t>(C + 3));
    // la finestra e il suo centro; il laser quando misura
    const DatiIrst& d = dati_irst_;
    const FinestraIrst& w = d.finestre[static_cast<std::size_t>(std::clamp(irst_finestra_, 0, static_cast<int>(d.finestre.size()) - 1))];
    scrivi(3, 14, w.nome.substr(0, 7) + " A" + segno2(irst_centro_az_) + " E" + segno2(irst_centro_el_), irst_sposta_ ? 7 : 5);
    scrivi(125, 14, agg && agg->distanza_m > 0.0 ? "Л " + numero(agg->distanza_m / 1000.0, 2) : std::string("Л --"), agg && agg->distanza_m > 0.0 ? 7 : 3, Allinea::destra);
    // la barra della scansione
    if (acceso && !agg && modo_vicino_ != ModoVicino::vs) t.linea_orizzontale(3, 3 + static_cast<int>(std::lround(irst_.fase() * 121.0)), 23, static_cast<std::uint8_t>(C + 5));
    const auto lista = lista_aria();
    std::size_t scelta = lista.size();
    for (std::size_t i = 0; i < lista.size(); ++i)
        if (lista[i].numero == aria_scelta_) scelta = i;
    const std::size_t da = scelta < lista.size() && scelta >= RIGHE_ARIA ? scelta - RIGHE_ARIA + 1 : 0;
    if (lista.empty()) scrivi(64, 40, acceso ? "NESSUNA TRACCIA" : "IRST SPENTO", 4, Allinea::centro);
    for (std::size_t k = 0; k < RIGHE_ARIA && da + k < lista.size(); ++k) {
        const VoceAria& v = lista[da + k];
        const int y = 26 + static_cast<int>(k) * 9;
        if (da + k == scelta) t.rettangolo_pieno(2, y - 1, 124, 9, static_cast<std::uint8_t>(C + 2));
        const int g = v.stato == StatoTraccia::agganciato ? 7 : v.stato == StatoTraccia::memoria ? 3 : 5;
        scrivi(3, y, std::to_string(v.numero % 100 / 10) + std::to_string(v.numero % 10), g);
        scrivi(17, y, v.radar ? "Р" : v.irst && v.terra ? "И" : v.irst ? "I" : "З", g);
        scrivi(26, y, std::string(1, v.identita), v.identita == 'N' ? 7 : g);
        scrivi(35, y, sigla_classe(v.classe), g);
        scrivi(59, y, v.davanti ? segno2(v.az) : std::string("<->"), g);
        scrivi(80, y, v.davanti ? segno2(v.el) : std::string(""), g);
        if (v.distanza == Distanza::misurata) scrivi(125, y, numero(v.distanza_m / 1000.0, 1), 7, Allinea::destra);
        else if (v.distanza == Distanza::stimata) scrivi(125, y, numero(v.distanza_m / 1000.0, 0) + "З", g, Allinea::destra);
        else scrivi(125, y, "--", 3, Allinea::destra);
    }
    // in fondo: quante tracce, e l'IFF
    // 0.80: col radar acceso, accanto al conto, il suo stato: ГОТ zitto, ИЗЛ emette
    if (pul() > 0) scrivi(3, 81, "T" + std::to_string(lista.size()) + " Р:" + (radar_bordo_.emette() ? "ИЗЛ" : radar_bordo_.caldo() ? "ГОТ" : "..."), radar_bordo_.emette() ? 7 : 5);
    else scrivi(3, 81, "TR " + std::to_string(lista.size()), 5);
    scrivi(125, 81, "IFF " + std::to_string(iff_interrogazioni_) + "/" + std::to_string(iff_risposte_) + (iff_emette() ? " EM" : ""), iff_emette() ? 7 : 5, Allinea::destra);
}

void VoloProva::disegna_aria(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a) {
    // ATT-VOZ (08 §5.1), solo disegno: le tracce dell'IRST come segni piccoli, il cursore, la marca del bersaglio agganciato (o la freccia se è
    // fuori dal vetro), la fascia di ВС o il cerchio di ОПТ, la distanza quando c'è con la sua sorgente (Л laser, З da terra). Niente scala delle
    // zone di lancio: è del nodo 81
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), chiaro = static_cast<std::uint8_t>(blocco::HUD + 7);
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    const auto proietta = [&](const std::array<double, 3>& p, int& sx, int& sy) {
        const V3 q = cam.in_camera({p[0], p[1], p[2]});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    const auto dal_corpo = [&](double az, double el, int& sx, int& sy) {
        const double ce = std::cos(el * G);
        const auto d = corpo_a_mondo(a.prua, a.becc, a.rollio, {ce * std::cos(az * G), ce * std::sin(az * G), -std::sin(el * G)});
        return proietta({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0}, sx, sy);
    };
    const auto cerchio = [&](int x, int y, double raggio, std::uint8_t col) {
        const int n = std::max(16, static_cast<int>(raggio * 3.0));
        for (int k = 0; k < n; ++k) {
            const double an = k * 2.0 * std::numbers::pi / n;
            t.pixel(x + static_cast<int>(std::lround(raggio * std::cos(an))), y + static_cast<int>(std::lround(raggio * std::sin(an))), col);
        }
    };
    const DatiIrst& d = dati_irst_;
    t.imposta_ritaglio(r);
    // quanti punti fa un grado, sull'asse
    int ax = cx, ay = cy, bx = cx, by = cy;
    dal_corpo(0.0, 0.0, ax, ay);
    dal_corpo(1.0, 0.0, bx, by);
    const double px_grado = std::max(std::hypot(bx - ax, by - ay), 1.0);
    const bool acceso = irst_acceso();
    const TracciaIrst* agg = irst_.agganciata();
    if (modo_vicino_ == ModoVicino::vs) {
        // la fascia verticale: due linee a ±1,5°, da −10° in su (fino a +50°, oltre il vetro)
        for (const double lato : {-0.5, 0.5}) {
            int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
            if (dal_corpo(lato * d.vs_larghezza_deg, d.vs_el_min_deg, x0, y0) && dal_corpo(lato * d.vs_larghezza_deg, std::min(d.vs_el_max_deg, 40.0), x1, y1)) t.linea(x0, y0, x1, y1, verde);
        }
        int x0 = 0, y0 = 0, x1 = 0, y1 = 0;
        if (dal_corpo(-0.5 * d.vs_larghezza_deg, d.vs_el_min_deg, x0, y0) && dal_corpo(0.5 * d.vs_larghezza_deg, d.vs_el_min_deg, x1, y1)) t.linea(x0, y0, x1, y1, verde);
    }
    if (cursore_attivo()) {
        int sx = cx, sy = cy;
        if (dal_corpo(cursore_.az, cursore_.el, sx, sy)) {
            sx = std::clamp(sx, r.x + 7, r.x + r.w - 8), sy = std::clamp(sy, r.y + 7, r.y + r.h - 8);
            quadrato_cursore_ = {sx - 7, sy - 7, 15, 15};
            const std::uint8_t col = voce_cursore_ > 0 ? chiaro : verde;
            if (modo_vicino_ == ModoVicino::opt) {
                cerchio(sx, sy, d.opt_raggio_deg * px_grado, col);   // ОПТ: il cerchio di 2,5°
                t.pixel(sx, sy, col);
            } else {
                for (const int ox : {-1, 1})
                    for (const int oy : {-1, 1}) {
                        t.linea_orizzontale(std::min(sx + ox * 7, sx + ox * 3), std::max(sx + ox * 7, sx + ox * 3), sy + oy * 7, col);
                        t.linea_verticale(sx + ox * 7, std::min(sy + oy * 7, sy + oy * 3), std::max(sy + oy * 7, sy + oy * 3), col);
                    }
                if (al_cursore_) t.pixel(sx, sy, col);
            }
        }
    } else if (modo_vicino_ == ModoVicino::opt) {
        cerchio(ax, ay, d.opt_raggio_deg * px_grado, verde);   // fuori dalla vista frontale il cerchio resta sull'asse
    }
    // le tracce della scansione: un segno piccolo dove l'IRST le ha viste
    if (acceso)
        for (const TracciaIrst& q : irst_.tracce()) {
            if (agg && q.numero == agg->numero) continue;
            int sx = 0, sy = 0;
            if (!proietta({a.x + q.dir[0] * 1000.0, a.y + q.dir[1] * 1000.0, a.z + q.dir[2] * 1000.0}, sx, sy)) continue;
            if (sx < r.x + 4 || sx >= r.x + r.w - 4 || sy < r.y + 4 || sy >= r.y + r.h - 4) continue;
            const std::uint8_t col = q.stato == StatoTraccia::memoria ? verde : chiaro;
            t.linea_orizzontale(sx - 3, sx + 3, sy, col);
            t.linea_verticale(sx, sy - 3, sy - 1, col);
        }
    // il bersaglio agganciato: un cerchio con quattro tacche; in memoria lampeggia; fuori dal vetro una freccia con l'angolo dall'asse
    if (agg && (agg->stato != StatoTraccia::memoria || (passi_ / 8) % 2 == 0)) {
        int sx = cx, sy = cy;
        const bool davanti = proietta({a.x + agg->dir[0] * 1000.0, a.y + agg->dir[1] * 1000.0, a.z + agg->dir[2] * 1000.0}, sx, sy);
        if (davanti && sx >= r.x + 10 && sx < r.x + r.w - 10 && sy >= r.y + 10 && sy < r.y + r.h - 10) {
            cerchio(sx, sy, 7.0, chiaro);
            t.linea_orizzontale(sx - 12, sx - 9, sy, chiaro);
            t.linea_orizzontale(sx + 9, sx + 12, sy, chiaro);
            t.linea_verticale(sx, sy - 12, sy - 9, chiaro);
            t.linea_verticale(sx, sy + 9, sy + 12, chiaro);
            if (agg->distanza_m > 0.0) t.rettangolo_pieno(sx - 1, sy - 1, 3, 3, chiaro);   // il laser misura
        } else {
            const auto c = aereo_.verso_corpo(agg->dir);
            double fx = c[1], fy = c[2];
            const double n = std::max(std::hypot(fx, fy), 1e-6);
            fx /= n, fy /= n;
            const int x0 = cx + static_cast<int>(std::lround(fx * 26.0)), y0 = cy + static_cast<int>(std::lround(fy * 26.0));
            const int x1 = cx + static_cast<int>(std::lround(fx * 46.0)), y1 = cy + static_cast<int>(std::lround(fy * 46.0));
            t.linea(x0, y0, x1, y1, chiaro);
            t.linea(x1, y1, x1 - static_cast<int>(std::lround(fx * 5.0 - fy * 4.0)), y1 - static_cast<int>(std::lround(fy * 5.0 + fx * 4.0)), chiaro);
            t.linea(x1, y1, x1 - static_cast<int>(std::lround(fx * 5.0 + fy * 4.0)), y1 - static_cast<int>(std::lround(fy * 5.0 - fx * 4.0)), chiaro);
        }
    }
    disegna_radar_hud(t, cam, r, a);   // 0.80
    disegna_zona_hud(t, cam, r, a);    // 0.81: la scala della distanza con la zona di lancio, il trapezio e il cercatore
    t.imposta_ritaglio(r);
    // la distanza e la sua sorgente: una riga della zona del tiro, in basso a sinistra, dopo quella del radar se c'è (0.80.1: con IRST e radar
    // agganciati insieme si leggono tutte e due; fino alla 0.80.0 quella dell'IRST spariva). Con la mira del cannone la distanza è già nella sua riga
    const bool col_radar = radar_c_e() && radar_bordo_.agganciata();
    if (agg && !(cannone_attivo() && mira_.attiva)) {
        std::string riga = col_radar ? "" : "D --";
        if (agg->distanza_m > 0.0) riga = "D " + numero(agg->distanza_m / 1000.0, 2) + " Л";
        else
            for (const VoceAria& v : lista_aria(ARIA_TUTTI))
                if (v.numero == agg->numero && v.distanza == Distanza::stimata) riga = "D " + numero(v.distanza_m / 1000.0, 0) + " З";
        if (!riga.empty()) riga_tiro(riga, chiaro);
    }
    t.togli_ritaglio();
}

void VoloProva::disegna_anello_casco(Tela& t, const Camera& cam, const Rettangolo& mondo, const Posa& a) {
    // L'anello del casco (08 §5.3): un anello luminoso davanti all'occhio destro, collimato, nelle sole viste di cabina; nessuna immagine.
    // Sta dove lo ha portato il brandeggio, dall'asse dell'aereo. Solo disegno
    if (!casco_attivo()) return;
    const double ce = std::cos(anello_.el * G);
    const auto d = corpo_a_mondo(a.prua, a.becc, a.rollio, {ce * std::cos(anello_.az * G), ce * std::sin(anello_.az * G), -std::sin(anello_.el * G)});
    const V3 q = cam.in_camera({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0});
    if (q.z < 1.0) return;
    const int sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z)), sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
    const double raggio = std::max(dati_irst_.anello_raggio_deg * G * cam.focale(), 6.0);
    const auto col = static_cast<std::uint8_t>(blocco::HUD + (irst_.agganciata() ? 7 : 6));
    t.imposta_ritaglio(mondo);
    const int n = std::max(24, static_cast<int>(raggio * 4.0));
    for (int k = 0; k < n; ++k) {
        const double an = k * 2.0 * std::numbers::pi / n;
        t.pixel(sx + static_cast<int>(std::lround(raggio * std::cos(an))), sy + static_cast<int>(std::lround(raggio * std::sin(an))), col);
    }
    t.pixel(sx, sy, col);
    t.togli_ritaglio();
}

}  // namespace prizrak
