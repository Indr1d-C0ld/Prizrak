// Le contromisure nel volo (nodo 83, regola contromisure_083; docs/07_progetto_armi_e_balistica.md §6, dossier 31 §6, 06 §6, 02 §4 e §7;
// app/contromisure.*): VoloProva tiene Contromisure e lo fa avanzare a passo fisso. Qui i comandi e i programmi del pannello, le cartucce che
// escono davvero, le nubi di chaff messe fra gli echi del cielo (la cella, il notch e la traccia dei radar fanno il resto), il disturbatore
// coi radar che lo agganciano, l'avvisatore di lancio, le contromisure dei caccia NATO contro i missili del Prizrak, e la catena di chi vede
// che cosa: ogni contromisura è anche un segnale (31 §6.6), e finisce fra le prove e nel debriefing. Niente di qui gira con la regola spenta.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>

#include "contromisure.hpp"
#include "testo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr int ID_NUBI = 300;   // gli echi delle nubi di chaff nel cielo: sotto i voli (1000), i caccia (700), gli E-3 (600) e i missili (900)
using Vet = std::array<double, 3>;

Vet versore(const Vet& a) {
    const double n = std::max(std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), 1e-9);
    return {a[0] / n, a[1] / n, a[2] / n};
}
double brucia_s(const DatiArma& d) {
    double s = 0.0;
    for (const auto& f : d.fasi) s += f.durata;
    return s;
}
}  // namespace

void VoloProva::carica_contromisure() {
    cm_dati_ = false;
    const std::string f = dati_ + "/sensori/contromisure.toml";
    if (!std::filesystem::exists(f)) return;
    cm_dati_valori_ = DatiContromisure::carica(f);
    cm_dati_ = true;
}

void VoloProva::azzera_contromisure() {
    cm_.imposta(cm_dati_valori_, 1986);
    rapporto_cm_ = {};
    cm_salve_ = cm_cartucce_ = cm_lato_ = 0;
    cm_chaff_ = cm_bengala_ = false;
    cm_prossima_s_ = cm_cartuccia_s_ = 0.0;
    mak_fino_s_ = -1e9, mak_da_s_ = -1.0, mak_settore_ = 180.0;
    mak_acceso_ = false;
    cm_bengala_guardati_ = cm_rotture_dette_ = 0;
    cm_caccia_.clear();
    cm_disturbo_detto_.clear();
}

int VoloProva::programma_cm() const { return std::clamp(pannello("progr", 1), 0, std::max(static_cast<int>(cm_dati_valori_.programmi.size()) - 1, 0)); }

std::uint64_t VoloProva::impronta_cm() const { return cm_attive() ? cm_.impronta() : 0u; }

void VoloProva::cm_programma() {
    cm_salve_ = cm_.dati().programmi[static_cast<std::size_t>(programma_cm())].salve;
    cm_prossima_s_ = tempo();
}

// Una salva: tante cartucce, una ogni decimo di secondo. La prima esce subito
void VoloProva::cm_salva(bool chaff, bool bengala, int quante) {
    if (aereo_.a_terra()) {
        annota("CONTROMISURE: A TERRA I LANCIATORI SONO BLOCCATI");
        return;
    }
    if ((!chaff || ppr_ == 0) && (!bengala || ppi_ == 0)) {
        annota("CONTROMISURE: CARTUCCE FINITE");
        cm_salve_ = 0;
        return;
    }
    cm_chaff_ = chaff, cm_bengala_ = bengala;
    cm_cartucce_ = std::max(quante, 1);
    cm_cartuccia_s_ = tempo();
}

void VoloProva::cm_cartuccia() {
    const auto& s = aereo_.stato();
    const BersaglioRadar p = bersaglio();
    const Vet dietro = aereo_.verso_mondo({-6.0, 0.0, 0.0});
    const Vet pos{s.x + dietro[0], s.y + dietro[1], s.z + dietro[2]}, vel{p.vx, p.vy, p.vz};
    if (cm_chaff_ && ppr_ > 0) {
        --ppr_;
        ++rapporto_cm_.chaff;
        cm_.lancia_chaff(std::max(cm_.dati().tipo_chaff("ppr26"), 0), 1, pos, vel);
    }
    if (cm_bengala_ && ppi_ > 0) {
        --ppi_;
        ++rapporto_cm_.bengala;
        // i lanciatori sono a filo del dorso (02 §7): verso l'alto, una a sinistra e una a destra
        const double lato = (cm_lato_++ % 2 == 0) ? -0.5 : 0.5;
        const Vet su = versore({-p.giu[0] + lato * p.destra[0], -p.giu[1] + lato * p.destra[1], -p.giu[2] + lato * p.destra[2]});
        if (cm_.lancia_bengala(std::max(cm_.dati().tipo_bengala("ppi26"), 0), 1, pos, vel, su, s.z - terreno_.quota(s.x, s.y)) == 0) annota("BENGALA: TROPPO IN ALTO, NON SI ACCENDE");
    }
}

void VoloProva::nubi_nel_cielo() {
    // la nube è un'eco grande dove prima non c'era niente (31 §6.6): la vedono i radar che la illuminano, se il loro filtro Doppler la lascia passare
    for (const NubeCM& n : cm_.nubi()) {
        BersaglioRadar q;
        q.id = ID_NUBI + n.id % 100;
        q.x = n.x, q.y = n.y, q.z = n.z, q.vx = n.vx, q.vy = n.vy, q.vz = n.vz;
        q.pioggia = &campo_pioggia_;
        q.firma = &cm_.firma(n);
        q.moltiplica_sigma = std::max(cm_.frazione_eco(n), 1e-4);
        q.portata_strumentale = portata_strumentale();   // 0.102.1: oltre lo schermo, nessuna eco
        q.con_storia = false;
        bersagli_cielo_.push_back(q);
    }
}

void VoloProva::passo_contromisure(const ComandiBanco& c, double dt) {
    const double t = tempo();
    cm_.seme(difesa_ ? difesa_->seme() : 1986);
    // --- il pulsante LANCIO e il suo tasto: parte il programma scelto ---
    if (c.contromisure) cm_programma();
    static constexpr int SALVE[4] = {1, 2, 4, 8};
    if (cm_salve_ > 0 && cm_cartucce_ == 0 && t >= cm_prossima_s_) {
        const DatiProgramma& g = cm_.dati().programmi[static_cast<std::size_t>(programma_cm())];
        --cm_salve_;
        cm_prossima_s_ = t + g.intervallo_s;
        cm_salva(true, true, SALVE[std::clamp(pannello("salva", 1), 0, 3)]);
    }
    bool uscite = false;
    while (cm_cartucce_ > 0 && t >= cm_cartuccia_s_) {
        cm_cartuccia();
        --cm_cartucce_;
        cm_cartuccia_s_ += cm_.dati().fra_cartucce_s;
        uscite = true;
        if (ppr_ == 0 && ppi_ == 0) cm_cartucce_ = cm_salve_ = 0;
    }
    if (uscite && cm_cartucce_ == 0) annota("CONTROMISURE: PPR " + std::to_string(ppr_) + ", PPI " + std::to_string(ppi_));
    // --- bengala e nubi nel mondo: cadono, bruciano, vanno col vento ---
    const bool vento = regole_.vento;
    cm_.passo(dt, &terreno_, [this, vento](double x, double y, double z) {
        return vento ? meteo_ora_.vento_a(std::max(z - terreno_.quota(x, y), 0.0)) : std::array<double, 2>{0.0, 0.0};
    });
    // --- il disturbatore: chi tiene il Prizrak agganciato in questo passo, coi radar di tiro e quelli dei caccia ---
    cm_.comando_disturbo(pannello("disturbo", 0));
    std::vector<RadarAgganciato> rr;
    const BersaglioRadar p = bersaglio();
    const auto guarda = [&](const Radar* r, bool agganciato) {
        if (r && r->acceso() && agganciato) rr.push_back({r, r->stima(p, firma_, terreno_).sigma});
    };
    if (difesa_)
        for (const auto& r : difesa_->radar()) guarda(r.get(), r->dati().tipo == TipoRadar::inseguimento && r->emette_su(p.id));
    if (nato_)
        for (const Radar* r : nato_->radar_accesi()) guarda(r, r->dati().tipo == TipoRadar::inseguimento && r->emette_su(p.id));
    if (reazione_)
        for (const auto& q : reazione_->caccia())
            if (!q->patto && q->radar) guarda(q->radar.get(), q->radar->traccia(p.id));
    cm_.passo_disturbo(t, dt, p.x, p.y, p.z, rr);
    if (difesa_) {
        difesa_->contromisure(&cm_);
        if (cm_.emette()) {
            EmissioneBordo e;
            e.f_ghz = 0.5 * (cm_.dati().disturbatore.f_min_ghz + cm_.dati().disturbatore.f_max_ghz), e.potenza_w = cm_.dati().disturbatore.erp_w, e.perdite_db = 0.0;
            difesa_->disturbo(std::move(e));
        } else {
            difesa_->disturbo(std::nullopt);
        }
    }
}

void VoloProva::contromisure_dopo(double dt) {
    const double t = tempo();
    const BersaglioRadar p = bersaglio();
    const Vet qui{p.x, p.y, p.z};
    const auto libera = [&](const Vet& a, const Vet& b) { return Radar::linea_di_vista(terreno_, a[0], a[1], a[2], b[0], b[1], b[2]) && !nube_fra(a[0], a[1], a[2], b[0], b[1], b[2]); };
    // --- quel che è finito: un bengala che arriva a terra acceso può accendere la vegetazione (31 §4.6) ---
    for (const EventoCM& e : cm_.eventi()) {
        if (e.tipo != TipoEventoCM::bengala_a_terra) continue;
        const double lato = terreno_.lato();
        const int c = static_cast<int>((e.x - terreno_.x(0)) / lato + 0.5), r = static_cast<int>((terreno_.y(0) - e.y) / lato + 0.5);
        const bool dentro = c >= 0 && r >= 0 && c < terreno_.colonne() && r < terreno_.righe();
        // brucia se lì c'è qualcosa che brucia (i modelli di combustibile del nodo 74) e non piove; poi il fronte lo porta Rothermel, col suo secco
        if (!dentro || !dati_fuoco_.di(static_cast<int>(terreno_.suolo_cella(c, r))) || meteo_ora_.pioggia_mm_h > 0.0) {
            nato_fatti_.push_back({t, "un bengala arriva a terra acceso e si spegne: lì non c'è niente che bruci, o piove"});
            continue;
        }
        accendi_cella(c, r);
        if (e.di_chi == 1) ++rapporto_cm_.incendi;
        const bool est = lato_colpo(e.x, e.y).est;
        prove_.aggiungi(2, est ? ParteProva::patto : ParteProva::nato, t, std::string(est ? "est_" : "") + "incendio:bengala:" + std::to_string(e.id), "un incendio dove è caduto un bengala acceso");
        nato_fatti_.push_back({t, "un bengala arriva a terra acceso: la vegetazione prende fuoco"});
        if (e.di_chi == 1) rapporto_cm_.visto.push_back("un incendio acceso da un bengala arrivato a terra");
    }
    cm_.eventi().clear();
    // --- la fiamma dei bengala (solo effetti: il disegno li legge) ---
    for (const BengalaCM& b : cm_.bengala()) {
        effetti_.fiamma(b.x, b.y, b.z);
        if ((passi_ + static_cast<std::uint64_t>(b.id)) % 3 == 0) effetti_.scia(b.x, b.y, b.z);
    }
    // --- chi vede i bengala del Prizrak (31 §6.6): di notte a decine di chilometri, di giorno la scia. Geometria, niente dadi; una volta per bengala ---
    for (const BengalaCM& b : cm_.bengala()) {
        if (b.di_chi != 1 || b.id <= cm_bengala_guardati_ || b.t < 0.5) continue;
        cm_bengala_guardati_ = b.id;
        const double limite = notte_ ? std::min(cm_.dati().visto_notte_m, 2.0 * meteo_ora_.visibilita_m) : std::min(cm_.dati().visto_giorno_m, meteo_ora_.visibilita_m);
        const Vet fiamma{b.x, b.y, b.z};
        const auto vede = [&](const std::string& nome, const Vet& da) {
            if (nome.empty() || std::hypot(std::hypot(da[0] - b.x, da[1] - b.y), da[2] - b.z) > limite || !libera(da, fiamma)) return;
            if (!prove_.aggiungi(2, ParteProva::nato, t, "occhi:bengala:" + nome, std::string(notte_ ? "un bengala nel cielo di notte" : "la scia bianca d'un bengala") + ", visto da " + nome)) return;
            nato_fatti_.push_back({t, nome + " vede " + (notte_ ? "un bengala nel cielo di notte" : "la scia d'un bengala") + ": allerta"});
            if (rapporto_cm_.visto.size() < 24) rapporto_cm_.visto.push_back("un bengala, da " + nome);
            if (difesa_) difesa_->allerta_da_fuori(t);
        };
        if (difesa_)
            for (int k = 0; k < difesa_->batterie(); ++k) {
                const auto c = difesa_->centro_batteria(k);
                vede(difesa_->nome_batteria(k), {c[0], c[1], terreno_.quota(c[0], c[1]) + 3.0});
            }
        if (nato_)
            for (const PezzoNato& q : nato_->pezzi())
                if (q.stato == StatoPezzo::in_posizione) vede(q.nome, {q.x, q.y, q.z + 3.0});
        if (reazione_)
            for (const auto& q : reazione_->caccia())
                if (!q->patto && q->fase != ReazioneAerea::Fase::in_attesa && q->fase != ReazioneAerea::Fase::decollo) vede(q->nominativo, {q->x, q->y, q->z});
    }
    // --- l'avvisatore di lancio: la fiamma d'un motore a razzo nel suo campo e nella sua portata. A motore spento non vede niente ---
    {
        bool vero = false, falso = false;
        double settore = 180.0, s_falso = 180.0;
        const auto fiamma = [&](const Vet& f, bool& esito, double& dove) {
            double q = 0.0;
            if (!esito && cm_.avvisatore_vede(qui, p.avanti, p.giu, f, &q) && libera(qui, f)) esito = true, dove = q;
        };
        const auto brucia = [](const Ordigno& o) { return o.t >= o.d->ritardo_accensione && o.t - o.d->ritardo_accensione < brucia_s(*o.d); };
        if (nato_)
            for (const MissileNato& q : nato_->missili())
                if (brucia(q.o)) fiamma({q.o.x, q.o.y, q.o.z}, vero, settore);
        if (patto_)   // 0.84: anche la fiamma d'un missile dei nostri
            for (const MissileNato& q : patto_->armi().missili())
                if (brucia(q.o)) fiamma({q.o.x, q.o.y, q.o.z}, vero, settore);
        if (difesa_)
            for (const MissileHawk& q : difesa_->missili())
                if (brucia(q.o)) fiamma({q.o.x, q.o.y, q.o.z}, vero, settore);
        if (cm_.dati().avvisatore.bengala_falsi)
            for (const BengalaCM& b : cm_.bengala())
                if (b.di_chi != 1) fiamma({b.x, b.y, b.z}, falso, s_falso);
        if ((vero || falso) && !mak_guasto_) {
            if (mak_da_s_ < 0.0) mak_da_s_ = t;
            if (t - mak_da_s_ >= cm_.dati().avvisatore.ritardo_s) {
                mak_settore_ = vero ? settore : s_falso;
                mak_fino_s_ = t + cm_.dati().avvisatore.tiene_s;
                if (!mak_acceso_) {
                    mak_acceso_ = true;
                    ++(vero ? rapporto_cm_.avvisi : rapporto_cm_.avvisi_falsi);
                    const char* dove = std::abs(mak_settore_) > 135.0 ? "IN CODA" : mak_settore_ > 0.0 ? "A DESTRA" : "A SINISTRA";
                    annota(std::string("PUSK: LANCIO ") + dove);
                    voce_.chiedi(Frase::lancio_visto, t);
                    // PROGR. 4: i bengala partono da sé (sul MiG-29 il programma lo sceglie la direzione della minaccia, 02 §4.4 [M])
                    if (cm_.dati().automatico && programma_cm() == 3 && cm_salve_ == 0 && cm_cartucce_ == 0 && ppi_ > 0) {
                        static constexpr int SALVE[4] = {1, 2, 4, 8};
                        cm_salva(false, true, SALVE[std::clamp(pannello("salva", 1), 0, 3)]);
                    }
                }
            }
        } else {
            mak_da_s_ = -1.0;
            if (t >= mak_fino_s_) mak_acceso_ = false;
        }
    }
    // --- la nube di chaff sui radar: un'eco nuova, registrata (31 §6.6). Una volta al secondo ---
    if (passi_ % 60 == 40 && !cm_.nubi().empty()) {
        const auto sul_radar = [&](const Radar* r, int id) {
            if (!r || !r->acceso() || !r->traccia(id)) return;
            if (!prove_.aggiungi(3, ParteProva::nato, t, "radar:chaff:" + r->dati().nome, "un'eco grande e quasi ferma dove prima non c'era niente, sul radar " + r->dati().nome + ": chaff")) return;
            nato_fatti_.push_back({t, "una nube di chaff fa traccia sul radar " + r->dati().nome});
            if (rapporto_cm_.visto.size() < 24) rapporto_cm_.visto.push_back("una nube di chaff, sul radar " + r->dati().nome);
        };
        for (const NubeCM& n : cm_.nubi()) {
            if (n.di_chi != 1) continue;
            const int id = ID_NUBI + n.id % 100;
            if (difesa_)
                for (const auto& r : difesa_->radar()) sul_radar(r.get(), id);
            if (nato_)
                for (const Radar* r : nato_->radar_accesi()) sul_radar(r, id);
        }
    }
    // --- il disturbatore: chi lo ha addosso vede la striscia nella sua direzione, chi ascolta lo sente e lo riconosce (06 §6.4) ---
    rapporto_cm_.agganci_rotti = cm_.rotture();
    rapporto_cm_.disturbo_s = cm_.emesso_s();
    if (cm_.rotture() > cm_rotture_dette_) {
        cm_rotture_dette_ = cm_.rotture();
        for (const RadarDisturbato& q : cm_.disturbati())
            if (q.fase == FaseDisturbo::rotto) nato_fatti_.push_back({t, "il disturbatore rompe l'aggancio del radar " + q.radar->dati().nome + " (J/S " + numero(q.js_db, 0) + " dB)"});
    }
    for (std::size_t i = 0; i < cm_.disturbati().size(); ++i) {
        if (std::find(cm_disturbo_detto_.begin(), cm_disturbo_detto_.end(), static_cast<int>(i)) != cm_disturbo_detto_.end()) continue;
        cm_disturbo_detto_.push_back(static_cast<int>(i));
        const std::string nome = cm_.disturbati()[i].radar->dati().nome;
        if (prove_.aggiungi(4, ParteProva::nato, t, "disturbo:radar:" + nome, "la striscia d'un disturbatore nella direzione della traccia, sul radar " + nome)) {
            nato_fatti_.push_back({t, "il radar " + nome + " vede il disturbo: sa in che direzione sei"});
            if (rapporto_cm_.visto.size() < 24) rapporto_cm_.visto.push_back("il disturbo, sul radar " + nome);
        }
    }
    if (difesa_ && passi_ % 60 == 10)
        for (const Ascoltatore& a : difesa_->ascoltatori())
            if (a.disturbo_identificato && prove_.aggiungi(4, ParteProva::nato, t, "esm:disturbo:" + a.nome, "un ripetitore d'inganno in banda X, sentito e riconosciuto da " + a.nome)) {
                nato_fatti_.push_back({t, a.nome + " sente il disturbatore e lo riconosce"});
                if (rapporto_cm_.visto.size() < 24) rapporto_cm_.visto.push_back("il disturbo, da " + a.nome);
            }
    cm_caccia_passo(dt);
    // --- l'IRST agganciato su un aereo che lancia bengala: è un cercatore di classe II anche lui. Se un bengala altrui vale più dell'aereo
    // (diviso il vantaggio della classe) e si è staccato da lui di più del campo d'aggancio, l'IRST è rimasto sul bengala: aggancio perso ---
    if (regole_.sensori_078 && sensori_dati_ && !cm_.bengala().empty())
        if (const TracciaIrst* tr = irst_.agganciata(); tr && tr->vero > 0 && tr->stato == StatoTraccia::agganciato)
            if (const SorgenteIR* s = aereo_aa(tr->vero)) {
                const Vet a{s->x - p.x, s->y - p.y, s->z - p.z};
                const double da = std::max(std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), 1.0);
                const Vet ua{a[0] / da, a[1] / da, a[2] / da};
                const double aspetto = std::acos(std::clamp(-(s->avanti[0] * ua[0] + s->avanti[1] * ua[1] + s->avanti[2] * ua[2]), -1.0, 1.0)) / G;
                const double i_aereo = firme_ir_.intensita(s->classe, aspetto, s->regime, mach_a(std::sqrt(s->vx * s->vx + s->vy * s->vy + s->vz * s->vz), s->z));
                for (const BengalaCM& b : cm_.bengala()) {
                    if (b.di_chi == 1) continue;
                    const Vet q{b.x - p.x, b.y - p.y, b.z - p.z};
                    const double db = std::max(std::sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]), 1.0);
                    const double fra = std::acos(std::clamp((q[0] * ua[0] + q[1] * ua[1] + q[2] * ua[2]) / db, -1.0, 1.0)) / G;
                    if (fra < dati_irst_.opt_raggio_deg && fra > 0.4 && cm_.intensita(b) / (db * db) / cm_.dati().vantaggio[1] >= i_aereo / (da * da)) {
                        irst_.lascia();
                        annota("IRST: AGGANCIO PERSO SU UN BENGALA");
                        voce_.chiedi(Frase::aggancio_perso, t);
                        break;
                    }
                }
            }
}

// I caccia NATO col missile del Prizrak in arrivo: bengala e chaff dalle loro scorte, uno ogni tanto finché lo vedono vicino (31 §6.1)
void VoloProva::cm_caccia_passo(double) {
    if (!reazione_ || !calendario_) return;
    const double t = tempo();
    for (const GuidaOrdigno& g : guide_) {
        if (g.f != Famiglia::aria_ir && g.f != Famiglia::aria_sar) continue;
        const auto* c = reazione_->trova(g.bersaglio);
        if (!c || c->patto) continue;
        const auto b = std::find_if(bombe_.begin(), bombe_.end(), [&g](const Ordigno& o) { return o.id == g.id; });
        if (b == bombe_.end()) continue;
        if (std::hypot(std::hypot(b->x - c->x, b->y - c->y), b->z - c->z) > cm_.dati().caccia_entro_m) continue;
        if (!c->missile_detto && t >= c->t_evade_fino) continue;   // non lo ha visto e non sta manovrando: non sa di averlo addosso
        auto it = cm_caccia_.find(c->id);
        if (it == cm_caccia_.end()) {
            ScortaCM s;
            if (const DatiCaricoCM* k = cm_.dati().carico(calendario_->tipi()[static_cast<std::size_t>(c->tipo)].id)) {
                s.bengala = k->n_bengala, s.chaff = k->n_chaff;
                s.tipo_b = cm_.dati().tipo_bengala(k->bengala), s.tipo_c = cm_.dati().tipo_chaff(k->chaff);
            }
            it = cm_caccia_.emplace(c->id, s).first;
        }
        ScortaCM& s = it->second;
        if (t < s.t_prossimo || (s.bengala <= 0 && s.chaff <= 0)) continue;
        s.t_prossimo = t + cm_.dati().caccia_fra_lanci_s;
        const double pr = c->prua * G;
        const Vet pos{c->x, c->y, c->z - 1.0}, vel{std::sin(pr) * c->v, std::cos(pr) * c->v, c->vz};
        if (s.bengala > 0 && s.tipo_b >= 0) {
            const double lato = (s.lato++ % 2 == 0) ? -0.5 : 0.5;
            --s.bengala;
            ++rapporto_cm_.nato_bengala;
            cm_.lancia_bengala(s.tipo_b, c->id, pos, vel, versore({lato * std::cos(pr), -lato * std::sin(pr), -1.0}), c->z - terreno_.quota(c->x, c->y));
        }
        if (s.chaff > 0 && s.tipo_c >= 0) {
            --s.chaff;
            ++rapporto_cm_.nato_chaff;
            cm_.lancia_chaff(s.tipo_c, c->id, pos, vel);
        }
        if (!s.detto) {
            s.detto = true;
            fatti_cielo_.push_back({FattoCielo::Tipo::caccia, t, c->nominativo, "lancia bengala e chaff contro il missile", c->id});
        }
    }
}

}  // namespace prizrak
