// I compiti senza bombe nel volo (nodo 87, regola compiti_087; docs/10_progetto_missioni_traffico_conflitto.md §5.1 e §5.3): ciò che la missione
// chiede al volo per giudicare un compito e per scrivere la tabella delle distanze di scoperta. Sono tutte letture: i radar che il volo ha, coi
// loro nomi; dove sta un radar; chi ha sparato al Prizrak dall'altra parte. La sola cosa che scrive è la frase della stazione, che passa per il
// registro di bordo come ogni altra frase sentita in cuffia, e la chiama soltanto una missione che ha dei compiti.

#include <algorithm>

#include "patto.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

std::vector<VoloProva::RadarDelVolo> VoloProva::radar_del_volo() const {
    std::vector<RadarDelVolo> r;
    // la difesa NATO della slice: coi nomi brevi del debriefing («HPI A», «PAR», «TPS-43E»; davanti il posto, per i siti fuori dalla missione)
    if (difesa_) {
        const auto& radar = difesa_->radar();
        for (std::size_t i = 0; i < radar.size(); ++i) {
            std::string nome = radar[i]->dati().nome;
            for (const auto& e : difesa_->elementi())
                if (e.radar == static_cast<int>(i)) {
                    nome = e.ruolo == "hpi" ? "HPI " + e.nome.substr(e.nome.size() - 1) : e.ruolo == "tps43e" ? "TPS-43E" : e.nome.substr(e.posto.empty() ? 0 : e.posto.size() + 2);
                    if (!e.posto.empty()) nome = e.posto + " " + nome;
                }
            r.push_back({std::move(nome), radar[i].get(), false, radar[i]->dati().tipo == TipoRadar::inseguimento});
        }
    }
    // i radar dei centri (data/traffico_aereo/rete.toml): nell'ordine in cui sono nati, centro per centro
    if (calendario_ && !radar_civili_.empty()) {
        std::size_t k = 0;
        for (const CentroRete& c : calendario_->centri())
            for (const RadarCivile& q : calendario_->radar_civili())
                if (q.centro == c.nome) {
                    if (k < radar_civili_.size()) r.push_back({q.nome, radar_civili_[k].get(), c.est, false});
                    ++k;
                }
    }
    // i reparti: quelli della NATO del nodo 82 e quelli del Patto del nodo 84, col radar di ricerca e quello di tiro
    const auto reparti = [&r](const ArmiNato& armi, bool est) {
        for (const PezzoNato& p : armi.pezzi()) {
            if (p.ricerca) r.push_back({p.nome + " " + p.ricerca->dati().nome, p.ricerca.get(), est, false});
            if (p.tiro) r.push_back({p.nome + " " + p.tiro->dati().nome, p.tiro.get(), est, true});
        }
    };
    if (nato_) reparti(*nato_, false);
    if (patto_) reparti(patto_->armi(), true);
    for (const Awacs& a : awacs_)
        if (a.radar) r.push_back({"E-3 " + a.nome, a.radar.get(), false, false});
    return r;
}

bool VoloProva::posto_del_radar(const std::string& pezzo_del_nome, double& x, double& y) const {
    if (pezzo_del_nome.empty()) return false;
    for (const RadarDelVolo& q : radar_del_volo())
        if (q.nome.find(pezzo_del_nome) != std::string::npos) {
            x = q.radar->x(), y = q.radar->y();
            return true;
        }
    return false;
}

bool VoloProva::iff_risponde() const { return iff_acceso(); }

// D67 (decisione dell'utente del 25/11/2026): per l'autodifesa conta il fuoco dell'avversario. `fuoco_nato()` dalla 0.84 comprende anche i
// nostri, col perché; qui restano le batterie I-HAWK, i reparti e i caccia della NATO
std::vector<FuocoNato> VoloProva::fuoco_avversario() const {
    std::vector<FuocoNato> r = nato_fuoco_hawk_;
    if (nato_) r.insert(r.end(), nato_->fuoco().begin(), nato_->fuoco().end());
    std::stable_sort(r.begin(), r.end(), [](const FuocoNato& a, const FuocoNato& b) { return a.t < b.t; });
    return r;
}

std::vector<FuocoNato> VoloProva::fuoco_dei_nostri() const {
    std::vector<FuocoNato> r;
    if (patto_) r = patto_->armi().fuoco();
    std::stable_sort(r.begin(), r.end(), [](const FuocoNato& a, const FuocoNato& b) { return a.t < b.t; });
    return r;
}

bool VoloProva::radio_della_stazione(const std::string& frase) {
    if (!radio_accesa()) return false;   // a radio spenta la stazione parla lo stesso, e nessuno la sente: resta la tabella del debriefing
    annota(frase);
    return true;
}

}  // namespace prizrak
