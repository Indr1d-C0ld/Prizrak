// Il fascicolo e le missioni del sospetto nel volo (nodo 96, regola fascicolo_096; app/fascicolo.hpp; docs/10 §4.6 T11 e T13, §5.3). Una volta al
// secondo, dopo le prove: l'incidente con allerta (un trasporto che cade da solo all'ora dell'evento, l'allerta che sale per le catene che già
// sanno farlo), ciò che un'inchiesta metterebbe accanto all'ora dell'urto, e il volo da seguire (seguito, dentro la sua cella, presi per la
// minaccia, chi gli si avvicina). A regola spenta niente di qui gira; senza un incidente né un volo da seguire non si tocca lo stato del volo:
// tutto il resto sono letture (quadri, prove, avvistamenti, IRST, radar).

#include <algorithm>
#include <cmath>

#include "caccia.hpp"
#include "difesa.hpp"
#include "quadro_radar.hpp"
#include "testo.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr int ID_VOLI = 1000;
constexpr double GR = 0.017453292519943295;
// le prove che sono un'emissione sentita da qualcuno: radar e radioaltimetro, avvisatori, l'IFF, la radio, la risposta ai segnali per radio
bool emissione(const std::string& chiave) {
    for (const char* p : {"elint", "est_elint", "est_iff", "radio", "segnali:radio", "est_segnali:radio"})
        if (chiave.rfind(p, 0) == 0) return true;
    return false;
}
}  // namespace

int VoloProva::coda_dichiarato(int i) const {
    if (!calendario_ || i < 0 || i >= static_cast<int>(calendario_->code_dichiarati().size())) return -1;
    return calendario_->code_dichiarati()[static_cast<std::size_t>(i)];
}

bool VoloProva::posa_scorta(PosaVolo& p) const {
    if (!regole_.fascicolo_096 || !calendario_ || dichiarato_scorta_ < 0) return false;
    const int coda = coda_dichiarato(dichiarato_scorta_);
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    const auto& voli = calendario_->voli();
    for (std::size_t n = 0; n < voli.size(); ++n)
        if (voli[n].coda == coda && voli[n].attivo(t_s)) {
            p = posa_volo(static_cast<int>(n), t_s, false);
            return !p.a_terra;
        }
    return false;
}

void VoloProva::fascicolo_passo(double t) {
    if (!regole_.fascicolo_096 || !calendario_) return;
    const auto& s = aereo_.stato();
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    const auto& voli = calendario_->voli();
    const DatiFascicolo& d = fascicolo_;

    // --- T11: l'incidente con allerta. All'ora dell'evento il volo cade da solo: quello dichiarato dal foglio, o uno dei trasporti del calendario
    // in aria a quell'ora (scelto dal seme dell'evento). Una volta sola ---
    if (!incidente_.c_e && incidente_ora_s_ >= 0.0 && t_s >= incidente_ora_s_) {
        int scelto = -1;
        if (incidente_del_foglio_) {
            const int coda = coda_dichiarato(dichiarato_incidente_);
            for (std::size_t n = 0; n < voli.size(); ++n)
                if (voli[n].coda == coda && voli[n].attivo(t_s) && !voli[n].colpito) scelto = static_cast<int>(n);
        } else {
            std::vector<int> in_aria;
            for (std::size_t n = 0; n < voli.size(); ++n) {
                const VoloCalendario& v = voli[n];
                if (v.genere != GenereVolo::militare || v.colpito || !v.attivo(t_s)) continue;
                if (std::find(d.incidente_missioni.begin(), d.incidente_missioni.end(), v.missione) == d.incidente_missioni.end()) continue;
                if (!posa_volo(static_cast<int>(n), t_s, false).a_terra) in_aria.push_back(static_cast<int>(n));
            }
            if (!in_aria.empty()) scelto = in_aria[std::min(static_cast<std::size_t>(eventi_096_.incidente_u * static_cast<double>(in_aria.size())), in_aria.size() - 1)];
        }
        if (scelto < 0) {
            incidente_ora_s_ = -1.0;   // nessuno in aria a quell'ora: oggi non succede
        } else {
            const VoloCalendario& v = voli[static_cast<std::size_t>(scelto)];
            const PosaVolo p = posa_volo(scelto, t_s, false);
            incidente_.c_e = true, incidente_.del_foglio = incidente_del_foglio_, incidente_.patto = v.patto;
            incidente_.chi = mostra(v.nominativo), incidente_.t = t, incidente_.x = p.x, incidente_.y = p.y;
            incidente_.distanza_m = std::hypot(p.x - s.x, p.y - s.y);
            calendario_->colpito(std::string(v.nominativo), t_s, [this](double qx, double qy) { return terreno_.quota(qx, qy); });
            calendario_toccato_ = true;
            // l'allerta sale per le catene che già lo sanno fare: il centro NATO all'erta (come per il militare col guasto, §8.2) se l'urto è nel
            // settore; la prontezza dei caccia delle due parti, che legge la tensione
            if (difesa_ && incidente_.distanza_m <= d.settore_m) difesa_->allerta_da_fuori(t);
            tensione_incidente_ = d.tensione;
            if (reazione_) reazione_->tensione(stato_.tensione + tensione_incidente_);
            // ciò che c'era prima dell'urto: entro il raggio, se è un'eco o un testimone; un'emissione sentita conta comunque
            for (const Candidato& c : candidati_) {
                const double dist = std::hypot(c.x - p.x, c.y - p.y);
                if (c.f.genere != FattoAccanto::Genere::emissione && dist > d.raggio_m) continue;
                FattoAccanto f = c.f;
                f.distanza_m = dist;
                accanto_.push_back(f);
                accanto_visti_.push_back(std::to_string(static_cast<int>(f.genere)) + f.chi);
            }
            candidati_.clear();
        }
    }
    // --- ciò che un'inchiesta mette accanto all'ora dell'urto. Prima dell'urto si tiene tutto (il luogo non si sa ancora); dopo, solo ciò che sta
    // entro il raggio, fino a `dopo_s`. Ogni cosa una volta: la prima eco d'un quadro, la prima prova d'una fonte, il primo testimone ---
    const bool prima = !incidente_.c_e && incidente_ora_s_ >= 0.0 && t_s >= incidente_ora_s_ - d.prima_s;
    const bool dopo = incidente_.c_e && t <= incidente_.t + d.dopo_s;
    if (prima || dopo) {
        const auto aggiungi = [&](FattoAccanto::Genere g, const std::string& chi) {
            const std::string k = std::to_string(static_cast<int>(g)) + chi;
            if (std::find(accanto_visti_.begin(), accanto_visti_.end(), k) != accanto_visti_.end()) return;
            FattoAccanto f;
            f.genere = g, f.t = t, f.chi = chi;
            if (prima) {
                // prima dell'urto ogni cosa si tiene la prima volta; all'urto, se era lontana, la stessa cosa può ancora contare dopo
                for (const Candidato& c : candidati_)
                    if (c.f.genere == g && c.f.chi == chi) return;
                candidati_.push_back({f, s.x, s.y});
                return;
            }
            f.distanza_m = std::hypot(s.x - incidente_.x, s.y - incidente_.y);
            if (g != FattoAccanto::Genere::emissione && f.distanza_m > d.raggio_m) return;
            accanto_visti_.push_back(k);
            accanto_.push_back(f);
        };
        for (const auto& c : centri_)
            if (c->quadro.militare())
                for (const TracciaQuadro& k : c->quadro.tracce())
                    if (k.id_vero == 1 && k.stato == Correlazione::sconosciuta) aggiungi(FattoAccanto::Genere::eco, c->quadro.nome());
        const auto& ind = prove_.indizi();
        for (; accanto_indizi_ < ind.size(); ++accanto_indizi_) {
            const Indizio& i = ind[accanto_indizi_];
            if (emissione(i.chiave)) aggiungi(FattoAccanto::Genere::emissione, i.testo);
            else if (i.chiave.rfind("teste", 0) == 0 || i.chiave.rfind("est_teste", 0) == 0) aggiungi(FattoAccanto::Genere::testimone, i.testo);
        }
        for (; accanto_avvistamenti_ < avvistamenti_.size(); ++accanto_avvistamenti_) aggiungi(FattoAccanto::Genere::testimone, avvistamenti_[accanto_avvistamenti_].chi);
    } else {
        accanto_indizi_ = prove_.indizi().size(), accanto_avvistamenti_ = avvistamenti_.size();   // ciò che è venuto prima della finestra non conta
    }

    // --- T13: il volo da seguire ---
    if (dichiarato_scorta_ >= 0) {
        const int coda = coda_dichiarato(dichiarato_scorta_);
        int n_vip = -1;
        for (std::size_t n = 0; n < voli.size(); ++n)
            if (voli[n].coda == coda && voli[n].attivo(t_s)) n_vip = static_cast<int>(n);
        scorta_.c_e = coda >= 0;
        if (scorta_.c_e) scorta_.chi = mostra(dichiarati_[static_cast<std::size_t>(dichiarato_scorta_)].nominativo);
        scorta_.seguita = false, scorta_.distanza_m = -1.0;
        if (n_vip >= 0) {
            const PosaVolo p = posa_volo(n_vip, t_s, false);
            if (!p.a_terra) {
                const double d3 = std::hypot(p.x - s.x, p.y - s.y, p.z - s.z);
                scorta_.distanza_m = d3;
                bool irst = false;
                if (irst_acceso())
                    for (const TracciaIrst& k : irst_.tracce()) irst |= k.vero == ID_VOLI + coda;
                scorta_.seguita = irst && d3 >= d.segui_min_m && d3 <= d.segui_max_m;
                if (scorta_.seguita) scorta_.seguito_s += 1.0;
                // dentro la sua cella: la misura del nodo 94. Un radar dell'est è passato sopra le due eco e quella del Prizrak è finita sotto
                // la sua (Passaggio::nascosto_da, nell'ultimo secondo): per quel radar erano un'eco sola. Si legge la storia dei radar, senza toccarli
                if (scorta_.t_cella < 0.0)
                    for (const RadarDelVolo& q : radar_del_volo()) {
                        if (!q.est || q.inseguimento || !q.radar) continue;
                        const auto& st = q.radar->storia(1);
                        for (auto it = st.rbegin(); it != st.rend() && it->t > t - 1.0; ++it)
                            if (it->nascosto_da == ID_VOLI + coda) scorta_.t_cella = t, scorta_.cella_chi = q.nome;
                        if (scorta_.t_cella >= 0.0) break;
                    }
                // presi per la minaccia: un'eco ignota del Prizrak su un quadro militare dell'est, vicino all'aereo di Stato, per tanto
                bool minaccia = false;
                std::string chi;
                if (std::hypot(p.x - s.x, p.y - s.y) <= d.minaccia_m)
                    for (const auto& c : centri_)
                        if (c->est && c->quadro.militare())
                            for (const TracciaQuadro& k : c->quadro.tracce())
                                if (k.id_vero == 1 && k.stato == Correlazione::sconosciuta && chi.empty()) minaccia = true, chi = c->quadro.nome();
                if (minaccia) {
                    scorta_.minaccia_acc_s += 1.0;
                    if (scorta_.t_minaccia < 0.0 && scorta_.minaccia_acc_s >= d.minaccia_s) scorta_.t_minaccia = t, scorta_.minaccia_chi = chi;
                }
                // chi gli si avvicina mentre lo si segue: si riferisce
                if (scorta_.seguita)
                    for (std::size_t n = 0; n < voli.size(); ++n) {
                        const VoloCalendario& v = voli[n];
                        if (static_cast<int>(n) == n_vip || v.colpito || !v.attivo(t_s)) continue;
                        const PosaVolo q = posa_volo(static_cast<int>(n), t_s, false);
                        if (q.a_terra) continue;
                        const double dv = std::hypot(q.x - p.x, q.y - p.y, q.z - p.z);
                        if (dv > d.vicino_m) continue;
                        const std::string nome = mostra(v.nominativo);
                        bool gia = false;
                        for (const std::string& a : scorta_.avvicinati) gia |= a.rfind(nome + " ", 0) == 0;
                        if (!gia) scorta_.avvicinati.push_back(nome + " a " + numero(dv / 1000.0, 0) + " km alle " + d_ora(t).substr(0, 5));
                    }
            }
        }
    }
}

}  // namespace prizrak
