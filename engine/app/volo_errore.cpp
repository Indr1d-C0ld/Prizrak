// Ogni arma può sbagliare nel volo (nodo 95, regola errore_095; app/errore.hpp; docs/10 §4.4, §4.5, T1, T2, T7, T8): i voli civili in aria per le
// porte; la porta 1 dei nostri missili aria-aria; l'esito d'uno scoppio vicino a un civile preso per errore; le porte 2 e 3 lette dalla reazione;
// il fuori corridoio del giorno e l'attribuzione delle nostre tracce; scoperti dentro la cella d'un aereo di linea. A regola spenta niente di qui
// tocca lo stato: civili_cielo_ resta vuoto, e senza civili vicini non si estrae niente.

#include <algorithm>
#include <cmath>

#include "caccia.hpp"
#include "eventi_teatro.hpp"
#include "nato.hpp"
#include "nucleo/testate.hpp"
#include "quadro_radar.hpp"
#include "testo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr int ID_VOLI = 1000;
}  // namespace

int VoloProva::gradino_errore() const {
    if (gradino_) return static_cast<int>(*gradino_);
    switch (livello_nato()) {
        case LivelloNato::pace: return static_cast<int>(Gradino::guerra_fredda);
        case LivelloNato::allerta: return static_cast<int>(Gradino::crisi);
        case LivelloNato::guerra: return static_cast<int>(Gradino::guerra_convenzionale);
    }
    return 0;
}

void VoloProva::civili_cielo_aggiorna() {
    civili_cielo_.clear();
    if (!regole_.errore_095 || !cielo_c_e_ || !calendario_) return;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    std::vector<int> in_aria;
    for (const BersaglioRadar& b : bersagli_cielo_)
        if (b.id >= ID_VOLI) in_aria.push_back(b.id);
    std::sort(in_aria.begin(), in_aria.end());
    for (const VoloCalendario& v : calendario_->voli()) {
        if (v.genere == GenereVolo::militare || v.colpito || !v.attivo(t_s)) continue;
        const int id = ID_VOLI + v.coda;
        if (std::binary_search(in_aria.begin(), in_aria.end(), id)) civili_cielo_.push_back(id);
    }
    std::sort(civili_cielo_.begin(), civili_cielo_.end());
    civili_cielo_.erase(std::unique(civili_cielo_.begin(), civili_cielo_.end()), civili_cielo_.end());
}

void VoloProva::registra_civile(int id, ChiSpara da, int porta, bool caduto, const std::string& arma, const std::string& tiratore, bool nesso, const std::string& perche) {
    if (!regole_.errore_095 || !calendario_ || id < ID_VOLI) return;
    // 0.100: lo stesso aereo (la coda) fa più voli nel giorno; quello colpito è quello in aria adesso (o appena caduto). Fino alla 0.99 si
    // prendeva l'ultimo volo della coda, e il debriefing poteva nominare il volo dopo
    const double t_ora = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    const VoloCalendario* v = nullptr;
    for (const VoloCalendario& q : calendario_->voli())
        if (ID_VOLI + q.coda == id && (!regole_.canna_100 || !v || q.colpito || q.attivo(t_ora))) {
            v = &q;
            if (regole_.canna_100 && (q.colpito || q.attivo(t_ora))) break;
        }
    if (!v || v->genere == GenereVolo::militare) return;
    for (CivileColpito& c : civili_colpiti_)
        if (c.chi == mostra(v->nominativo)) {   // lo stesso volo, colpito di nuovo: si tiene il caso peggiore
            c.caduto = c.caduto || caduto;
            if (da == ChiSpara::noi || (nesso && !c.nesso)) c.da = da, c.porta = porta, c.nesso = nesso, c.perche = perche, c.arma = arma, c.tiratore = tiratore;
            return;
        }
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    const PosaVolo p = v->posa(t_s);
    CivileColpito c;
    c.t = tempo(), c.chi = mostra(v->nominativo), c.arma = arma, c.tiratore = tiratore, c.da = da, c.porta = porta, c.caduto = caduto, c.nesso = nesso, c.perche = perche;
    c.x = p.x, c.y = p.y;
    civili_colpiti_.push_back(std::move(c));
    // il comando lo sa: nel registro del volo una riga, senza conti
    if (da == ChiSpara::noi) annota(std::string("AEREO CIVILE ") + (caduto ? "ABBATTUTO" : "COLPITO") + ": " + mostra(v->nominativo));
}

int VoloProva::porta_uno_nostra(const Ordigno& b, const GuidaOrdigno& g, const SorgenteIR& bersaglio) const {
    if (!regole_.errore_095 || civili_cielo_.empty() || g.mirato != 0) return 0;
    int terzo = 0;
    double p = 0.0;
    if (g.f == Famiglia::aria_sar) {
        // semiattivo: illumina il nostro radar di bordo; il cercatore prende l'eco più grossa nella cella illuminata
        const auto& s = aereo_.stato();
        terzo = terzo_nella_cella(errore_, {s.x, s.y, s.z}, {bersaglio.x, bersaglio.y, bersaglio.z}, bersagli_cielo_, civili_cielo_);
        p = errore_.p_cella;
    } else {
        terzo = terzo_nel_campo(errore_, {b.x, b.y, b.z}, {b.vx, b.vy, b.vz}, bersagli_cielo_, civili_cielo_);
        p = errore_.p_campo;
    }
    if (terzo == 0 || terzo == g.bersaglio) return 0;
    return caso_errore(seme_sortita_, 0x9501u, static_cast<std::uint64_t>(b.id), static_cast<std::uint64_t>(terzo)) < p ? terzo : 0;
}

void VoloProva::esito_su_civile(int id, const EventoNato& e, const DatiArma* d, ChiSpara da, int porta, bool nesso, const std::string& perche) {
    if (!calendario_ || id < ID_VOLI) return;
    // come per gli aerei colpiti del nodo 81: la distanza di scoppio contro il raggio della spoletta; dentro una parte cade, fino al raggio può
    // cadere o restare danneggiato e deviare. Senza i dati dell'arma: entro 8 m cade (come l'eco sbagliata dell'I-HAWK, STIMA)
    const double raggio = d ? std::max(d->sp.raggio, 1.0) : 16.0, r1 = d ? raggio * 0.5 : 8.0;
    if (e.distanza > raggio) return;
    const double pa = e.distanza <= r1 ? 1.0 : (raggio - e.distanza) / (raggio - r1);
    const bool abbattuto = caso_errore(seme_sortita_, 0x9520u, static_cast<std::uint64_t>(id), static_cast<std::uint64_t>(e.t * 60.0)) < pa;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    std::string chi;
    for (const auto& vc : calendario_->voli())
        if (ID_VOLI + vc.coda == id && vc.attivo(t_s)) {
            chi = vc.nominativo;
            if (abbattuto) calendario_->colpito(vc.nominativo, t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
            else calendario_->danneggiato(vc.nominativo, t_s, true);
            calendario_toccato_ = true;
            break;
        }
    if (chi.empty()) return;
    if (abbattuto) {
        effetti_.esplosione(e.x, e.y, e.z, 14.0, false);
        rottami_aerei_.push_back({static_cast<float>(e.x), static_cast<float>(e.y)});
    }
    nato_fatti_.push_back({tempo(), e.chi + " con " + e.arma + ": " + mostra(chi) + (abbattuto ? " abbattuto" : " colpito") + ", scoppio a " + numero(e.distanza, 0) + " m"});
    registra_civile(id, da, porta, abbattuto, e.arma, e.chi, nesso, perche);
}

// 0.100 (regola canna_100): un colpo d'un'arma a canna su un civile. La stessa regola del nostro cannone sugli aerei grandi (gsh301.toml): per
// colpo esplosivo canna_p_esplosivo che cada, la metà senza esplosivo; il primo colpo che non basta lo danneggia, e il volo devia al campo più
// vicino. Il nesso, le conseguenze e la scala del dopo come per i missili (registra_civile, porta 1)
void VoloProva::esito_canna_su_civile(int id, const EventoNato& e, const DatiArma* d, ChiSpara da, bool nesso, const std::string& perche) {
    if (!regole_.errore_095 || !regole_.canna_100 || !calendario_ || id < ID_VOLI) return;
    const int n = ++colpi_canna_civili_[id];
    const bool esplosivo = d && Testata::di(*d).w_aria > 0.0;
    const double p = errore_.canna_p_esplosivo * (esplosivo ? 1.0 : errore_.canna_fattore_inerte);
    const bool abbattuto = caso_errore(seme_sortita_, 0x10A0u, static_cast<std::uint64_t>(id), static_cast<std::uint64_t>(n)) < p;
    if (!abbattuto && n > 1) return;   // già danneggiato: un altro colpo che non basta non cambia niente
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    std::string chi;
    for (const auto& vc : calendario_->voli())
        if (ID_VOLI + vc.coda == id && vc.attivo(t_s)) {
            chi = vc.nominativo;
            if (abbattuto) calendario_->colpito(vc.nominativo, t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
            else calendario_->danneggiato(vc.nominativo, t_s, true);
            calendario_toccato_ = true;
            break;
        }
    if (chi.empty()) return;
    if (abbattuto) {
        effetti_.esplosione(e.x, e.y, e.z, 14.0, false);
        rottami_aerei_.push_back({static_cast<float>(e.x), static_cast<float>(e.y)});
    }
    nato_fatti_.push_back({tempo(), e.chi + " con " + e.arma + ": " + mostra(chi) + (abbattuto ? " abbattuto" : " colpito") + ", sulla linea di tiro"});
    if (n == 1) porte_viste_.push_back("Porta 1 (" + d_ora(tempo()) + "): " + e.chi + ", " + e.arma + ": un colpo della raffica ha preso " + mostra(chi) + ", che stava sulla linea di tiro.");
    registra_civile(id, da, 1, abbattuto, e.arma, e.chi, nesso, perche);
}

// Una volta al secondo (la chiama la parte del passo che gira a passi_ % 60 == 0, dopo le prove)
void VoloProva::errore_passo(double t) {
    if (!regole_.errore_095 || !calendario_) return;
    // --- T8: il volo fuori corridoio non sta dove dice il suo piano. Chi lo correla a est se ne accorge: lontano dal piano depositato più della
    // distanza con cui un piano spiega un'eco muta (15 km, MUTO_M del nodo 49), la sua eco torna in esame, e diventa sconosciuta ---
    if (fuori_corridoio_ >= 0) {
        const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(fuori_corridoio_)];
        const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
        if (v.attivo(t_s) && t_s >= fuori_t_s_) {
            const PosaVolo p = v.posa(t_s), q = fuori_piano_.posa(t_s);
            if (std::hypot(p.x - q.x, p.y - q.y) > 15000.0)
                for (auto& c : centri_)
                    if (c->est) c->quadro.rimetti_in_esame(1000 + v.coda, t);
        }
    }
    // --- T8: l'attribuzione d'una nostra traccia vicina al volo fuori corridoio, una volta. La parte che lo vede (l'est: i corridoi passano
    // sopra la RDT) mette la traccia sul civile, o su un complice ---
    if (fuori_corridoio_ >= 0 && !attribuzione_fuori_.c_e) {
        const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(fuori_corridoio_)];
        const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
        if (t_s >= fuori_t_s_ && t_s <= fuori_t_s_ + 2.0 * fuori_durata_s_ + errore_.fuori_margine_s && v.attivo(t_s)) {
            const PosaVolo p = v.posa(t_s);
            bool vicina = false;
            for (auto& c : centri_) {
                if (!c->est) continue;
                for (const TracciaQuadro& k : c->quadro.tracce())
                    if (k.id_vero == 1 && std::hypot(k.x - p.x, k.y - p.y) <= errore_.fuori_vicino_m) vicina = true;
            }
            if (vicina) {
                attribuzione_fuori_.c_e = true, attribuzione_fuori_.t = t, attribuzione_fuori_.volo = mostra(v.nominativo);
                attribuzione_fuori_.complice = caso_errore(seme_sortita_, 0x9580u, static_cast<std::uint64_t>(v.coda), 1) < errore_.fuori_complice;
                if (attribuzione_fuori_.complice) {
                    prove_.aggiungi(5, ParteProva::patto, t, "est_complice:" + v.nominativo, "una traccia ignota accanto al volo fuori corridoio " + mostra(v.nominativo) + ": per l'est un complice");
                    porte_viste_.push_back("Fuori corridoio: l'est mette la nostra traccia accanto a " + mostra(v.nominativo) + " e la legge come quella d'un complice.");
                } else {
                    // la traccia è «sua»: le prove dell'est su tracce e quadri di quei minuti non pesano più contro di noi
                    prove_.attribuisci_al_civile(ParteProva::patto, fuori_t_s_ - cielo_ora0_ * 3600.0 - 60.0, t + 1.0);
                    porte_viste_.push_back("Fuori corridoio: l'est attribuisce la nostra traccia a " + mostra(v.nominativo) + ", che era fuori dal corridoio.");
                }
            }
        }
    }
    // --- T7: scoperti dentro la cella d'un aereo di linea. Una volta al secondo: una traccia del Prizrak su un quadro mentre lo stesso civile gli
    // sta entro la cella da almeno `ombra_s` secondi di fila (chi gli passa accanto per caso non è in ombra; chi ci resta, sì). La prova d'una
    // specie a parte, una volta sola ---
    if (in_ombra_di_.empty()) {
        const auto& s = aereo_.stato();
        int vicino = 0;
        for (const int id : civili_cielo_)
            for (const BersaglioRadar& b : bersagli_cielo_)
                if (b.id == id && std::hypot(b.x - s.x, b.y - s.y, b.z - s.z) <= errore_.schermo_m) vicino = id;
        if (vicino != 0 && vicino == ombra_id_) ombra_s_ += 1.0;
        else ombra_id_ = vicino, ombra_s_ = vicino != 0 ? 1.0 : 0.0;
        if (vicino != 0 && ombra_s_ >= errore_.ombra_s) {
            const QuadroRadar* chi = nullptr;
            bool est = false;
            for (auto& c : centri_)
                for (const TracciaQuadro& k : c->quadro.tracce())
                    if (k.id_vero == 1 && !chi) chi = &c->quadro, est = c->est;
            if (chi) {
                for (const VoloCalendario& v : calendario_->voli())
                    if (ID_VOLI + v.coda == vicino) in_ombra_di_ = mostra(v.nominativo);
                prove_.aggiungi(8, est ? ParteProva::patto : ParteProva::nato, t, std::string(est ? "est_" : "") + "schermo:" + in_ombra_di_,
                                "una traccia ignota dentro la cella di " + in_ombra_di_ + ": qualcuno ha usato dei passeggeri come schermo");
                porte_viste_.push_back("Scoperti dentro la cella di " + in_ombra_di_ + " (" + chi->nome() + "): la prova d'una specie a parte, la negabilità al livello più basso.");
            }
        }
    }
}

// T8 (regola errore_095): il fuori corridoio del giorno. Del giorno: dipende dal seme del teatro e dalla data, non dalla sortita; un volo d'un
// corridoio di Berlino, in aria sopra la RDT a quell'ora, vira fuori per maltempo o errore e torna sul piano. Estratto dalla serie del genere 6
void VoloProva::fuori_corridoio_applica() {
    fuori_corridoio_ = -1;
    if (!regole_.errore_095 || !calendario_) return;
    const int g = gradino_errore();
    const std::uint64_t seme = difesa_ ? difesa_->seme() : 1986;
    const bool forzato = fuori_prova_s_ >= 0.0;
    const double p = errore_.p_fuori_corridoio[static_cast<std::size_t>(std::clamp(g, 0, N_GRADINI - 1))];
    if (!forzato && (p <= 0.0 || caso_evento(seme, cielo_giorno_, 0, GenereEventoTeatro::fuori_corridoio, 0) >= p)) return;
    const double u1 = caso_evento(seme, cielo_giorno_, 0, GenereEventoTeatro::fuori_corridoio, 1), u2 = caso_evento(seme, cielo_giorno_, 0, GenereEventoTeatro::fuori_corridoio, 2);
    const double u3 = caso_evento(seme, cielo_giorno_, 0, GenereEventoTeatro::fuori_corridoio, 3), u4 = caso_evento(seme, cielo_giorno_, 0, GenereEventoTeatro::fuori_corridoio, 4);
    const double ora = forzato ? fuori_prova_s_ : (errore_.fuori_ore[0] + (errore_.fuori_ore[1] - errore_.fuori_ore[0]) * u1) * 3600.0;
    const auto& aeroporti = calendario_->aeroporti();
    const auto del_corridoio = [&](int a) {
        return a >= 0 && a < static_cast<int>(aeroporti.size()) && std::find(dati_eventi_.corridoi.begin(), dati_eventi_.corridoi.end(), aeroporti[static_cast<std::size_t>(a)].id) != dati_eventi_.corridoi.end();
    };
    const auto& voli = calendario_->voli();
    for (std::size_t i = 0; i < voli.size(); ++i) {
        const VoloCalendario& v = voli[i];
        if (v.patto || v.genere == GenereVolo::militare || !v.attivo(ora) || !(del_corridoio(v.da) || del_corridoio(v.a))) continue;
        // il primo istante, nell'ora dopo quella estratta, in cui è in crociera sopra la RDT (nel teatro, dentro il corridoio)
        double quando = -1.0;
        for (double t = ora; t <= ora + 3600.0 && quando < 0.0; t += 30.0) {
            if (!v.attivo(t) || !v.attivo(t + 900.0)) break;
            const PosaVolo q = v.posa(t);
            // dentro la RDT di almeno 30 km da ogni parte: nel mezzo del corridoio, non al passaggio del confine (PROPOSTA DI GIOCO)
            bool dentro = !q.a_terra && q.z >= 2000.0 && calendario_->a_est(q.x, q.y);
            for (int a = 0; a < 8 && dentro; ++a) dentro = calendario_->a_est(q.x + std::sin(a * 0.7854) * 30000.0, q.y + std::cos(a * 0.7854) * 30000.0);
            if (dentro) quando = t;
        }
        if (quando < 0.0) continue;
        const double gradi = (errore_.fuori_gradi[0] + (errore_.fuori_gradi[1] - errore_.fuori_gradi[0]) * u2) * (u3 < 0.5 ? -1.0 : 1.0);
        const double durata = errore_.fuori_s[0] + (errore_.fuori_s[1] - errore_.fuori_s[0]) * u4;
        const std::string nominativo = v.nominativo;
        fuori_piano_ = v;
        if (calendario_->devia(nominativo, quando, gradi, durata)) {
            fuori_corridoio_ = static_cast<int>(i), fuori_t_s_ = quando, fuori_durata_s_ = durata;
            break;
        }
    }
}

}  // namespace prizrak
