// Armi e reazione NATO nel volo (nodo 82, regola nato_082; docs/07_progetto_armi_e_balistica.md §6, dossier 30; app/nato.*): VoloProva tiene
// ArmiNato e lo fa avanzare a passo fisso. Qui il mondo del passo (il Prizrak come lo vedono radar, occhi e cercatori; i caccia in aria), gli
// eventi che diventano effetti, righe del registro, danni e prove, e i ganci verso la difesa, i caccia, le colonne e il calendario:
// l'autodifesa del sito attaccato, i radar che tacciono contro la Kh-58, l'eco del missile e la fiamma fra le prove (B9), gli aerei colpiti che
// cadono o rientrano (D49). Niente di qui tocca lo stato quando la regola è spenta. Il disegno (volo_prova.cpp) legge soltanto.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>

#include "nato.hpp"
#include "testo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr int ID_MISSILI = 900;   // come in volo_guidate.cpp: le eco dei missili del Prizrak nel cielo
}  // namespace

LivelloNato VoloProva::livello_nato() const {
    // la missione di guerra o il teatro in guerra aperta è guerra; da «allerta» in su della tensione del teatro, allerta. Un volo senza missione
    // (le scene di prova: armi non ferme, nessuna guerra dichiarata) resta in pace per i reparti del nodo 82; l'I-HAWK lì fa come ha sempre fatto
    if (regole_.conflitto_085 && gradino_) {
        // 0.85: lo dice il gradino (docs/10 §3.10). Il mondo già in guerra aperta è guerra, qualunque gradino dica il foglio; la guerra limitata dà
        // dappertutto il livello di fuori dalla zona, cioè allerta (la zona è del nodo 93); in guerra fredda la tensione del teatro conta come prima
        if (stato_.guerra_aperta) return LivelloNato::guerra;
        const LivelloNato l = livello_del_gradino(*gradino_);
        if (l != LivelloNato::pace) return l;
        return stato_.tensione >= (nato_ ? nato_->dati().schema.tensione_allerta : 1.0) ? LivelloNato::allerta : LivelloNato::pace;
    }
    if (guerra_aperta_ || stato_.guerra_aperta) return LivelloNato::guerra;
    return stato_.tensione >= (nato_ ? nato_->dati().schema.tensione_allerta : 1.0) ? LivelloNato::allerta : LivelloNato::pace;
}

bool VoloProva::zona_attiva() const {
    return regole_.zona_093 && regole_.conflitto_085 && gradino_ && *gradino_ == Gradino::guerra_limitata && zona_.size() >= 3 && !stato_.guerra_aperta;
}

LivelloNato VoloProva::livello_nato_qui(double x, double y) const {
    const LivelloNato l = livello_nato();
    // 0.93: dentro la zona le regole di guerra, fuori quelle della crisi (docs/10 §3.3). Solo la guerra limitata con la zona: il resto come prima
    if (l == LivelloNato::allerta && zona_attiva()) return dentro_zona(zona_, x, y) ? LivelloNato::guerra : LivelloNato::allerta;
    return l;
}

void VoloProva::crea_nato() {
    nato_provato_ = true;
    zona_qui_ = 0;
    zona_passaggi_.clear();
    nato_.reset();
    nato_colonne_.clear();
    nato_fatti_.clear();
    nato_fuoco_hawk_.clear();
    nato_radar_spenti_.clear();
    nato_arm_visti_.clear();
    nato_rb_prima_.clear(), nato_ill_prima_.clear();
    nato_missili_visti_ = 0;
    if (!regole_.nato_082 || !difesa_ || !std::filesystem::exists(dati_ + "/scenari/nato_fulda.toml")) return;
    try {
        const bool sensori = regole_.sensori_078 && sensori_dati_;
        // 0.97 (regola avversario_097): i reparti mobili dispersi in crisi, le batterie non pronte accese dopo che ci hanno scoperti. Senza, lo scenario
        SchieramentoNato sch;
        sch.spostati = avv_.reparti, sch.tutte_pronte = avv_.pronte;
        const bool con_sch = !sch.spostati.empty() || sch.tutte_pronte;
        nato_ = std::make_unique<ArmiNato>(dati_, terreno_, difesa_->seme(), livello_nato(), regole_.effetti_074 && !sagome_.vuoto() ? &sagome_ : nullptr, sensori ? &firme_ir_ : nullptr,
                                           sensori ? &dati_irst_ : nullptr, "nato_fulda.toml", con_sch ? &sch : nullptr);
        // 0.104 (regola sickels_104): le difese che il foglio mette sul bersaglio, solo in questo volo, dopo quelle dello scenario. Senza
        // reparti nel foglio niente cambia. Un sistema che lo scenario non ha: niente armi NATO, come per uno scenario sbagliato
        if (regole_.sickels_104)
            for (const DatiReparto& r : reparti_foglio_) nato_->aggiungi_reparto(r, livello_nato());
    } catch (const std::exception& e) {
        errore_difesa_ = e.what();
        nato_.reset();
        return;
    }
    applica_qualita();   // 0.92: la qualità della NATO allo schema e ai pezzi (di linea a regola spenta)
    // 0.93 (regola zona_093): la zona delle operazioni allo schema, che la usa anche per l'I-HAWK. Senza zona attiva niente cambia
    if (zona_attiva()) nato_->schema().zona(zona_);
    const DatiNato& d = nato_->dati();
    difesa_->schema_nato(&nato_->schema());
    difesa_->eco_sbagliata(d.eco_vicina_m, d.p_eco_sbagliata);
    if (colonne_) {
        colonne_->calibro_leggero(d.calibro_leggero_m);
        // le armi di reparto delle colonne NATO (30 §6.2): la 12,7 dei carri, il 25 mm dei Bradley, le armi individuali di chi va in camion. Un
        // pezzo per arma e per colonna, sul primo mezzo che la porta: rispondono solo se la colonna è attaccata
        const auto& cc = colonne_->colonne();
        const auto& mm = colonne_->mezzi();
        for (int i = 0; i < static_cast<int>(cc.size()); ++i) {
            const auto& c = cc[static_cast<std::size_t>(i)];
            if (c.fazione != "nato") continue;
            bool fatto[3] = {false, false, false};
            for (int k = c.primo; k < c.primo + c.quanti; ++k) {
                const auto& m = mm[static_cast<std::size_t>(k)];
                const bool bradley = m.ruolo == "cingolato" && (m.nome.find("M2") != std::string::npos || m.nome.find("Bradley") != std::string::npos);
                const int quale = m.ruolo == "carro" ? 0 : bradley ? 1 : m.ruolo == "camion" ? 2 : 0;
                static const char* const SISTEMA[3] = {"m2", "m242", "mg3"};
                if (fatto[quale] || !d.sistema(SISTEMA[quale])) continue;
                fatto[quale] = true;
                const Istanza& ist = colonne_->istanze()[static_cast<std::size_t>(k)];
                nato_colonne_.push_back({nato_->aggiungi_pezzo(SISTEMA[quale], ist.x, ist.y, c.nome + " (" + d.sistema(SISTEMA[quale])->nome + ")"), k});
            }
        }
    }
}

// Il mondo di questo passo, come lo vedono i sensi della NATO
MondoNato VoloProva::mondo_nato(double dt, bool con_cielo) const {
    MondoNato m;
    m.t = tempo(), m.dt = dt;
    m.prizrak = bersaglio();
    m.firma = &firma_;
    m.tutti = con_cielo ? &bersagli_cielo_ : nullptr;
    const auto& s = aereo_.stato();
    const auto avanti = aereo_.verso_mondo({1, 0, 0});
    m.ir.id = 1;
    m.ir.x = s.x, m.ir.y = s.y, m.ir.z = s.z;
    m.ir.vx = m.prizrak.vx, m.ir.vy = m.prizrak.vy, m.ir.vz = m.prizrak.vz;
    m.ir.avanti = {avanti[0], avanti[1], avanti[2]};
    // il regime dei motori per la firma infrarossa: 0 ridotto, 1 militare, 2 postbruciatore (STIMA: dai giri, e dalla fiamma)
    m.ir.regime = volo_.postbruciatore ? 2.0 : std::clamp((aereo_.giri() - 0.6) / 0.4, 0.0, 1.0);
    m.ir.apertura_m = 14.0;
    m.lux = lux_a(s.x, s.y, s.z);
    m.visibilita_m = meteo_ora_.visibilita_m;
    m.notte = notte_;
    m.postbruciatore = volo_.postbruciatore;
    m.luci_m2 = luci_formazione_ || luci_nav_ > 0 ? 200.0 : 0.0;   // come una fiammella: di notte le luci accese non chiedono contrasto (STIMA, come le batterie)
    m.nube = [this](double ax, double ay, double az, double bx, double by, double bz) { return nube_fra(ax, ay, az, bx, by, bz); };
    if (regole_.sensori_078 && sensori_dati_) m.aria = ambiente_irst();
    m.aria.terreno = &terreno_;
    m.ambito = ambito_armi(true, false);
    m.danni = regole_.danni;
    // 0.95 (regola errore_095, porta 1): i voli civili in aria e i numeri delle porte. A regola spenta nullptr, come prima
    if (regole_.errore_095) m.errore = &errore_, m.civili = &civili_cielo_;
    m.canna = regole_.errore_095 && regole_.canna_100;   // 0.100: la porta 1 delle armi a canna
    // 0.83: i bengala e il disturbatore; la velocità minima di guida e il soffio con la durata (D56)
    if (cm_attive()) {
        m.cm = &cm_;
        m.regola_083 = true;
        m.v_guida_min_mach = cm_.dati().v_guida_min_mach, m.jarrett_kg = cm_.dati().jarrett_kg;
    }
    return m;
}

// Prima che i caccia si muovano: chi è agganciato o illuminato dal radar del Prizrak in questo passo, e i missili che gli arrivano
void VoloProva::nato_prepara_caccia() {
    if (!reazione_) return;
    if (!nato_provato_) crea_nato();
    if (!nato_) {
        reazione_->nato_082(false);
        return;
    }
    const DatiNato& d = nato_->dati();
    reazione_->nato_082(true, d.rwr_reazione_s, d.evasione_g, d.evasione_s, d.missile_visto_m, d.missile_visto_notte_m);
    // «chi è agganciato lo sa» (il gancio dei nodi 80 e 81): chi ha visto crescere i suoi secondi dall'ultimo passo è agganciato adesso
    std::vector<int> ora;
    for (const auto& [id, sec] : rb_agganciati_)
        if (sec > nato_rb_prima_[id]) ora.push_back(id);
    for (const auto& [id, sec] : aa_illuminati_)
        if (sec > nato_ill_prima_[id] && std::find(ora.begin(), ora.end(), id) == ora.end()) ora.push_back(id);
    nato_rb_prima_ = rb_agganciati_, nato_ill_prima_ = aa_illuminati_;
    // un aggancio su un caccia è un'emissione registrata dal suo avvisatore: una prova (grado 4, come ogni emissione), una volta per aereo
    for (const int id : ora)
        if (const auto* c = reazione_->trova(id); c && !c->patto)
            prove_.aggiungi(4, ParteProva::nato, tempo(), "rwr:caccia:" + c->nominativo, "l'avvisatore di " + c->nominativo + " ha registrato un radar di tiro che non è in nessun libro");
    reazione_->agganciati(std::move(ora));
    // i missili aria-aria in volo, col loro bersaglio: per chi li vede arrivare, e per l'autodifesa di chi ne è il bersaglio
    std::vector<MissileVisto> visti;
    for (const GuidaOrdigno& g : guide_) {
        if (g.f != Famiglia::aria_ir && g.f != Famiglia::aria_sar) continue;
        const auto b = std::find_if(bombe_.begin(), bombe_.end(), [&g](const Ordigno& o) { return o.id == g.id; });
        if (b == bombe_.end()) continue;
        double motore = 0.0;
        for (const auto& f : b->d->fasi) motore += f.durata;
        visti.push_back({g.bersaglio, b->x, b->y, b->z, b->t - b->d->ritardo_accensione < motore, g.f == Famiglia::aria_sar});
        // un lancio contro un caccia: lui e il gregario hanno il diritto di rispondere (30 §8.1)
        if (const auto* c = reazione_->trova(g.bersaglio); c && !c->patto)
            for (const auto& q : reazione_->caccia())
                if (q->pratica == c->pratica && !q->patto) nato_->schema().attacco_a_caccia(tempo(), q->id);
    }
    reazione_->missili_visti(std::move(visti));
}

void VoloProva::passo_nato(double dt, bool con_cielo) {
    if (!nato_provato_) crea_nato();
    if (!nato_) return;
    const double t = tempo();
    // 0.93 (regola zona_093): entrando e uscendo dalla zona delle operazioni cambia il permesso di sparare di tutti, e il registro lo dice
    if (nato_->schema().con_zona()) {
        const bool dentro = nato_->schema().in_zona(aereo_.stato().x, aereo_.stato().y);
        const int ora = dentro ? 1 : 2;
        if (zona_qui_ != 0 && zona_qui_ != ora) {
            zona_passaggi_.push_back({t, dentro});
            if (dentro) {
                annota("ZONA DELLE OPERAZIONI: DENTRO, REGOLE DI GUERRA");
                nato_fatti_.push_back({t, "entrato nella zona delle operazioni: dentro valgono le regole di guerra (la NATO in WEAPONS FREE, il Patto spara agli ignoti fuori dal piano)"});
            } else {
                annota("ZONA DELLE OPERAZIONI: FUORI, REGOLE DI CRISI");
                nato_fatti_.push_back({t, "uscito dalla zona delle operazioni: fuori valgono le regole della crisi (la NATO in allerta, il Patto aspetta l'ordine)"});
            }
        }
        zona_qui_ = ora;
    }
    // le armi di reparto seguono i loro mezzi
    if (colonne_ && passi_ % 60 == 45)
        for (const auto& [pezzo, mezzo] : nato_colonne_) {
            PezzoNato& p = nato_->pezzo(pezzo);
            const Istanza& ist = colonne_->istanze()[static_cast<std::size_t>(mezzo)];
            p.x = ist.x, p.y = ist.y, p.z = ist.z;
            if (colonne_->mezzi()[static_cast<std::size_t>(mezzo)].distrutto) p.stato = StatoPezzo::fuori_uso;
        }
    MondoNato m = mondo_nato(dt, con_cielo);
    // i caccia NATO in aria, con le loro armi (30 §2.1): chi ha il permesso spara, e gli altri gli fanno posto
    std::vector<CacciaNato> caccia;
    if (reazione_ && calendario_) {
        for (const auto& c : reazione_->caccia()) {
            if (c->patto || c->fase == ReazioneAerea::Fase::in_attesa || c->fase == ReazioneAerea::Fase::decollo) continue;
            CacciaNato q;
            q.id = c->id, q.nominativo = c->nominativo;
            q.tipo = calendario_->tipi()[static_cast<std::size_t>(c->tipo)].id;
            q.sito = c->sito >= 0 ? reazione_->siti()[static_cast<std::size_t>(c->sito)].id : std::string();
            q.x = c->x, q.y = c->y, q.z = c->z, q.prua = c->prua;
            q.vx = std::sin(c->prua * G) * c->v, q.vy = std::cos(c->prua * G) * c->v, q.vz = c->vz;
            q.radar = c->radar.get();
            q.vede = c->fase == ReazioneAerea::Fase::scorta;
            q.identificato = c->identificato;
            q.rientra = c->fase == ReazioneAerea::Fase::rientro;
            if (c->identificato && c->pratica >= 0 && reazione_->per_il_prizrak(c->pratica)) nato_->schema().identificato_a_vista(t);
            caccia.push_back(std::move(q));
        }
        bool libero = false;
        for (const CacciaNato& c : caccia) {
            if (c.rientra) continue;
            Permesso perm;
            nato_->fuoco_caccia(c, m, &perm);
            libero = libero || perm.si;
        }
        reazione_->fuoco_nato(libero);
    }
    m.caccia = &caccia;
    nato_->passo(m);
    nato_radar_mobili();
    // --- B9: l'eco del missile e la fiamma entrano fra le prove ---
    if (passi_ % 60 == 20) {
        if (const int n = difesa_->missili_visti(); n > nato_missili_visti_) {
            nato_missili_visti_ = n;
            prove_.aggiungi(3, ParteProva::nato, t, "occhi:missile:" + std::to_string(n), "un missile in volo visto da una batteria: la fiamma, o il fumo della scia");
            nato_fatti_.push_back({t, "un missile in volo è stato visto da una batteria"});
        }
        for (const BersaglioRadar& b : bersagli_cielo_) {
            if (b.id < ID_MISSILI || b.id >= ID_MISSILI + 100) continue;
            for (const auto& r : difesa_->radar())
                if (r->acceso() && r->traccia(b.id) && prove_.aggiungi(3, ParteProva::nato, t, "radar:missile:" + r->dati().nome + ":" + std::to_string(b.id), "l'eco d'un missile che si stacca dalla traccia, sul radar " + r->dati().nome))
                    nato_fatti_.push_back({t, "l'eco d'un missile sul radar " + r->dati().nome});
        }
    }
    // --- i radar contro la Kh-58: chi vede il lancio lo dice, e i radar entro la distanza tacciono per un poco (STIMA dichiarate nello scenario) ---
    for (const GuidaOrdigno& g : guide_) {
        if (g.f != Famiglia::antiradar || std::find(nato_arm_visti_.begin(), nato_arm_visti_.end(), g.id) != nato_arm_visti_.end()) continue;
        const auto b = std::find_if(bombe_.begin(), bombe_.end(), [&g](const Ordigno& o) { return o.id == g.id; });
        if (b == bombe_.end()) continue;
        // visto: un radar tiene la sua eco, o qualcuno ha visto un missile da quando è partito
        auto base = nato_missili_al_lancio_.find(g.id);
        if (base == nato_missili_al_lancio_.end()) base = nato_missili_al_lancio_.emplace(g.id, difesa_->missili_visti()).first;
        bool visto = difesa_->missili_visti() > base->second;
        for (const auto& r : difesa_->radar())
            if (r->acceso() && r->traccia(ID_MISSILI + g.id % 100)) visto = true;
        for (const Radar* r : nato_->radar_accesi())
            if (r->traccia(ID_MISSILI + g.id % 100)) visto = true;
        if (!visto) continue;
        nato_arm_visti_.push_back(g.id);
        nato_->antiradar_lanciata(t, b->x, b->y, b->z, true);
        nato_arm_x_ = b->x, nato_arm_y_ = b->y;
        nato_fatti_.push_back({t, "lancio antiradar visto: i radar entro " + numero(d_spento_km(), 0) + " km tacciono fra " + numero(nato_->dati().schema.radar_spento_dopo_s, 0) + " s"});
    }
    const bool tace = nato_->radar_spenti_per_arm(t);
    if (tace && nato_radar_spenti_.empty()) {
        // spegne i radar accesi dei siti entro la distanza (il gancio del nodo 77: DifesaAerea::accendi_radar)
        const auto& rr = difesa_->radar();
        for (std::size_t i = 0; i < rr.size(); ++i)
            if (rr[i]->acceso() && std::hypot(rr[i]->x() - nato_arm_x_, rr[i]->y() - nato_arm_y_) <= nato_->dati().schema.radar_spento_entro_m) {
                difesa_->accendi_radar(static_cast<int>(i), false);
                nato_radar_spenti_.push_back(static_cast<int>(i));
            }
        if (!nato_radar_spenti_.empty()) nato_fatti_.push_back({t, "i radar della difesa tacciono: " + std::to_string(nato_radar_spenti_.size()) + " spenti contro l'antiradar"});
    } else if (!tace && !nato_radar_spenti_.empty()) {
        for (const int i : nato_radar_spenti_) difesa_->accendi_radar(i, true);
        nato_fatti_.push_back({t, "i radar della difesa si riaccendono"});
        nato_radar_spenti_.clear();
    }
    esiti_nato();
}

// I radar che si muovono o che il nodo 82 ha aggiunto: la Beryoza sente anche loro (la stessa fisica dei radar dei siti)
void VoloProva::nato_radar_mobili() {
    std::vector<const Radar*> r = reazione_ ? reazione_->radar_accesi() : std::vector<const Radar*>{};
    if (nato_)
        for (const Radar* q : nato_->radar_accesi()) r.push_back(q);
    if (patto_)   // 0.84: l'SPO-15 sente anche i radar dei nostri
        for (const Radar* q : patto_->armi().radar_accesi()) r.push_back(q);
    difesa_->radar_mobili(std::move(r));
}

double VoloProva::d_spento_km() const { return nato_ ? nato_->dati().schema.radar_spento_entro_m / 1000.0 : 0.0; }

// Un colpo del Prizrak a terra, a ovest del confine o su cose della NATO: per lo schema è un attacco (chi è vicino ha l'autodifesa, gli altri
// passano a TIGHT col ritardo); per i pezzi del nodo 82 è uno scoppio
void VoloProva::nato_colpo(double x, double y, double z, double W_kg) {
    if (!nato_provato_) crea_nato();
    if (!nato_ || lato_colpo(x, y).est) return;
    const bool primo = !nato_->schema().c_e_stato_un_attacco();
    nato_->colpo_a_terra(tempo(), x, y, z, W_kg);
    if (primo && nato_->schema().livello() != LivelloNato::guerra) {
        const double fra = nato_->schema().t_altri_tight() - tempo();
        nato_fatti_.push_back({tempo(), std::string("attacco su forze NATO: chi è colpito risponde subito; gli altri siti a WEAPONS TIGHT fra ") + numero(fra / 60.0, 1) + " min"});
    }
}

// D49: un aereo che non è un volo del calendario colpito da un'arma del Prizrak. Un caccia della reazione o un E-3 in orbita: cade, o rientra
// danneggiato. Vero se era uno di loro; `chi` il suo nome, `caduto` se è venuto giù
bool VoloProva::nato_aereo_colpito(int id, bool abbattuto, std::string& chi, bool& caduto) {
    caduto = false;
    if (!regole_.nato_082) return false;
    const double t = tempo();
    if (reazione_)
        if (const auto* c = reazione_->trova(id)) {
            chi = c->nominativo;
            const bool patto = c->patto;
            if (!patto && nato_) {
                // lui e il gregario sono stati attaccati
                for (const auto& q : reazione_->caccia())
                    if (q->pratica == c->pratica && !q->patto) nato_->schema().attacco_a_caccia(t, q->id);
            }
            const double x = c->x, y = c->y, z = c->z;
            if (reazione_->colpito(id, abbattuto, t)) {
                nato_radar_mobili();   // il suo radar non c'è più: la Beryoza non deve tenerne il puntatore
                caduto = abbattuto;
                if (abbattuto) effetti_.esplosione(x, y, z, 14.0, false);
                return true;
            }
            return false;
        }
    if (id >= 600 && id < 700 && static_cast<std::size_t>(id - 600) < awacs_.size()) {
        Awacs& a = awacs_[static_cast<std::size_t>(id - 600)];
        if (a.volo >= 0 || !a.in_orbita) return false;
        chi = "E-3 " + a.nome;
        a.fuori = true;
        a.in_orbita = false;
        a.radar->accendi(false);
        caduto = abbattuto;
        fatti_cielo_.push_back({FattoCielo::Tipo::caccia, t, chi, abbattuto ? "colpito: cade" : "colpito: lascia l'orbita e rientra, il radar è spento", id});
        if (abbattuto) effetti_.esplosione(a.x, a.y, a.z, 18.0, false);
        return true;
    }
    return false;
}

void VoloProva::esiti_nato() {
    const double t = tempo();
    for (const EventoNato& e : nato_->eventi()) {
        switch (e.tipo) {
            case TipoEventoNato::lancio:
                for (int i = 0; i < 4; ++i) effetti_.scia(e.x + i * 1.5, e.y, e.z + 1.0);
                suono_a("esplosione_grande", e.x, e.y, e.z, 2000.0, 0.8);
                lampo(e.x, e.y, e.z, 1200.0, 12.0, 0.8);
                annota("LANCIO " + e.arma + " DA " + e.chi);
                nato_fatti_.push_back({t, e.chi + " lancia un " + e.arma + " da " + numero(e.distanza / 1000.0, 1) + " km: " + e.perche});
                break;
            case TipoEventoNato::raffica:
                effetti_.fiamma(e.x, e.y, e.z);
                suono_a("esplosione", e.x, e.y, e.z, 800.0, 0.4);
                annota("FUOCO DA " + e.chi + " · " + e.arma);
                nato_fatti_.push_back({t, e.chi + " apre il fuoco con " + e.arma + " da " + numero(e.distanza / 1000.0, 1) + " km: " + e.perche});
                break;
            case TipoEventoNato::scoppio:
                effetti_.esplosione(e.x, e.y, e.z, 6.0, false);
                suono_a("esplosione", e.x, e.y, e.z, 2000.0, 0.9);
                lampo(e.x, e.y, e.z, 1200.0, 10.0, 0.25);
                if (e.terzo != 0) esito_su_civile(e.terzo, e, nato_->arma_per_nome(e.arma), e.categoria == CategoriaNato::caccia ? ChiSpara::caccia_nato : ChiSpara::difesa_nato, 1, true,
                                                  "l'arma era partita contro di noi e ha preso l'eco o la sorgente più grossa vicino a noi");
                else if (e.distanza < 1000.0) annota("SCOPPIO " + e.arma + " A " + numero(e.distanza, 0) + " M");
                break;
            case TipoEventoNato::eco_terzo:   // 0.95: la porta 1, per il debriefing
                nato_fatti_.push_back({t, e.chi + ": " + e.arma + ", " + e.perche});
                porte_viste_.push_back("Porta 1 (" + d_ora(t) + "): " + e.chi + ", " + e.arma + ": " + e.perche + ".");
                break;
            case TipoEventoNato::colpo_proietto:
                effetti_.esplosione(e.x, e.y, e.z, 1.5, false);
                if (e.terzo != 0)   // 0.100 (porta 1 delle armi a canna): la raffica era per noi. Nesso
                    esito_canna_su_civile(e.terzo, e, nato_->arma_per_nome(e.arma), e.categoria == CategoriaNato::caccia ? ChiSpara::caccia_nato : ChiSpara::difesa_nato, true,
                                          "la raffica era diretta a noi e un colpo ha preso un aereo che stava sulla linea di tiro");
                break;
            case TipoEventoNato::abbattuto:
                if (regole_.danni >= 1) {
                    annota("TI AVREBBERO ABBATTUTO");
                    break;
                }
                abbattuto_ = schianto_ = true;
                ekran_ = "ABBATTUTO";
                annota("ABBATTUTO DA " + e.arma + " · " + e.chi);
                segna("ABBATTUTO");
                nato_fatti_.push_back({t, "abbattuto da " + e.chi + " con " + e.arma + ": " + e.perche});
                break;
            case TipoEventoNato::danneggiato: {
                if (regole_.danni >= 2) break;
                ++danni_;
                const int prima = sistemi_.colpi();
                if (e.colpi >= 0 && static_cast<std::size_t>(e.colpi) < nato_->colpi_prizrak().size()) colpi_prizrak(nato_->colpi_prizrak()[static_cast<std::size_t>(e.colpi)]);   // i colpi per componente (nodo 74)
                else sistemi_.scoppio(std::max(e.distanza, 5.0), aereo_);
                if (regole_.guasti_avionica) {
                    avionica_.colpi(sistemi_.colpi() - prima);
                    radio_colpi(sistemi_.colpi() - prima);
                    if (radar_c_e()) radar_colpi(sistemi_.colpi() - prima);
                    configurazione_colpi(sistemi_.colpi() - prima);
                }
                struttura_colpi(sistemi_.colpi() - prima);
                annota("COLPITI: " + e.arma + " · " + e.chi);
                break;
            }
            case TipoEventoNato::mancato:
                if (e.distanza < 3000.0) annota(e.arma + ": " + (e.perche.empty() ? std::string("mancato") : e.perche));
                break;
            case TipoEventoNato::riferito:
                // «lo si segue e non si spara»: un fatto da riferire alla rete, non un bersaglio. Per chi indaga è una traccia registrata in più
                prove_.aggiungi(e.categoria == CategoriaNato::sam ? 3 : 1, ParteProva::nato, t, std::string(e.categoria == CategoriaNato::sam ? "radar:" : "occhi:") + "nato:" + e.chi, e.chi + " lo tiene e lo riferisce alla rete");
                nato_fatti_.push_back({t, e.chi + " lo tiene a " + numero(e.distanza / 1000.0, 1) + " km e non spara: " + e.perche});
                break;
            case TipoEventoNato::radar_spento:
                nato_fatti_.push_back({t, e.chi + ": radar spenti, " + e.perche});
                break;
            case TipoEventoNato::radar_acceso: nato_fatti_.push_back({t, e.chi + ": radar riaccesi"}); break;
            case TipoEventoNato::a_secco:
                nato_fatti_.push_back({t, e.chi + ": " + e.perche});
                if (e.categoria == CategoriaNato::caccia && reazione_)
                    for (const auto& c : reazione_->caccia())
                        if (c->nominativo == e.chi) {
                            reazione_->rientra(c->id, t, "scorte finite: rientra");
                            break;
                        }
                break;
            case TipoEventoNato::guida_persa: nato_fatti_.push_back({t, e.arma + " di " + e.chi + ": " + e.perche}); break;
            case TipoEventoNato::sedotto:
                ++rapporto_cm_.sedotti;
                nato_fatti_.push_back({t, e.arma + " di " + e.chi + ": " + e.perche + ", a " + numero(e.distanza, 0) + " m dal Prizrak"});
                break;
            case TipoEventoNato::fuori_uso:
                relitti_.push_back({e.x, e.y, e.z});
                effetti_.esplosione(e.x, e.y, e.z, 8.0, true);
                accendi_fuoco(e.x, e.y, e.z, riparazioni_.relitto_s);
                annota("FUORI USO: " + e.chi + " (" + numero(e.distanza, 0) + " M)");
                break;
            default: break;
        }
    }
    nato_->eventi().clear();
    // i lanci dell'I-HAWK col loro perché: nella stessa lista di chi ha sparato
    // 0.82.1 (D54, regola correzioni_0821): con due lanci nello stesso passo se ne scriveva uno per passo, tutti e due col lanciatore dell'ultimo
    // missile. Ora uno per lancio, ognuno col suo missile: il k-esimo dalla fine della lista è il k-esimo lancio che manca
    while (difesa_->missili_lanciati() > static_cast<int>(nato_fuoco_hawk_.size())) {
        const int mancano = difesa_->missili_lanciati() - static_cast<int>(nato_fuoco_hawk_.size());
        const std::size_t dalla_fine = regole_.correzioni_0821 ? static_cast<std::size_t>(mancano) : 1u;
        FuocoNato f;
        f.t = t;
        f.arma = "MIM-23B";
        f.perche = difesa_->perche_ultimo_lancio();
        f.numero = regole_.correzioni_0821 ? static_cast<int>(nato_fuoco_hawk_.size()) + 1 : difesa_->missili_lanciati();
        if (difesa_->missili().size() >= dalla_fine) {
            const auto& mi = difesa_->missili()[difesa_->missili().size() - dalla_fine];
            if (mi.lanciatore >= 0) {
                const auto& el = difesa_->elementi()[static_cast<std::size_t>(mi.lanciatore)];
                f.chi = (el.posto.empty() ? std::string("batteria I-HAWK della missione") : "batteria I-HAWK di " + el.posto) + ", " + el.nome;
                f.x = difesa_->istanze()[el.istanza].x, f.y = difesa_->istanze()[el.istanza].y, f.z = difesa_->istanze()[el.istanza].z;
                f.distanza_m = std::hypot(std::hypot(f.x - aereo_.stato().x, f.y - aereo_.stato().y), f.z - aereo_.stato().z);
            }
        }
        f.esito = "vedi il registro";
        // 0.102 (regola rete_102): un lancio contro un altro aereo sta nella lista, e dice che non era per noi (il fatto l'ha già scritto il collegamento)
        f.su_altro = regole_.rete_102 && difesa_->missili().size() >= dalla_fine && difesa_->missili()[difesa_->missili().size() - dalla_fine].voluto;
        if (f.su_altro) f.esito = "contro un altro aereo";
        else nato_fatti_.push_back({t, f.chi + " lancia un MIM-23B da " + numero(f.distanza_m / 1000.0, 1) + " km: " + f.perche});
        nato_fuoco_hawk_.push_back(std::move(f));
        if (!regole_.correzioni_0821) break;   // come alla 0.82.0: uno per passo
    }
    // scie e fiamme dei missili in volo; i traccianti dei cannoni (solo effetti: il disegno li legge)
    for (const MissileNato& q : nato_->missili()) {
        double combustione = 0.0;
        for (const auto& f : q.d->fasi) combustione += f.durata;
        if (q.o.t - q.d->ritardo_accensione < combustione) {
            effetti_.fiamma(q.o.x, q.o.y, q.o.z);
            if (passi_ % 2 == 0 && q.d->fumo != "ridotto") effetti_.scia(q.o.x, q.o.y, q.o.z);
        }
    }
    for (const auto& c : nato_->proietti().colpi())
        if ((passi_ + c.id) % 3 == 0 && c.t < 3.0) effetti_.fiamma(c.x, c.y, c.z);
}

FuocoNato* VoloProva::ultimo_hawk_su_di_noi() {
    // 1.9.0 (regola autodifesa_190): lo scoppio e le schegge su di noi non sono del missile partito dopo contro un altro aereo
    for (auto f = nato_fuoco_hawk_.rbegin(); f != nato_fuoco_hawk_.rend(); ++f)
        if (!f->su_altro || !regole_.autodifesa_190) return &*f;
    return nullptr;
}

std::vector<FuocoNato> VoloProva::fuoco_nato() const {
    std::vector<FuocoNato> r = nato_fuoco_hawk_;
    if (nato_) r.insert(r.end(), nato_->fuoco().begin(), nato_->fuoco().end());
    if (patto_) r.insert(r.end(), patto_->armi().fuoco().begin(), patto_->armi().fuoco().end());   // 0.84: anche i nostri, col perché
    std::stable_sort(r.begin(), r.end(), [](const FuocoNato& a, const FuocoNato& b) { return a.t < b.t; });
    return r;
}

std::uint64_t VoloProva::impronta_nato() const { return (nato_ ? nato_->impronta() : 0u) ^ (nato_ondata_ ? nato_ondata_->impronta() * 37u : 0u); }   // 0.101: le difese contro le ondate

}  // namespace prizrak
