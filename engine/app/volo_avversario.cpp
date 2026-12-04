// L'avversario in pace e in crisi nel volo (nodo 97, regola avversario_097; app/avversario.hpp; docs/10 §3.5, concept 05 §5.2, §5.3, §6.4). Prima del
// decollo, una volta, ciò che vale per questo volo: dove stanno le batterie I-HAWK e i reparti mobili dello scenario NATO (la dispersione in crisi),
// che cosa ne sa il comando e da quando, le esche, i SAM accesi dopo che ci hanno scoperti. La difesa e i reparti si costruiscono già lì: per chi
// difende sono reparti veri. Il briefing e la carta leggono (Avversario097), il disegno delle esche non tocca niente. A regola spenta, in
// addestramento, in guerra limitata e convenzionale, Avversario097 è vuoto e tutto resta com'era.

#include <algorithm>
#include <cmath>
#include <filesystem>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nato.hpp"
#include "volo_prova.hpp"

namespace prizrak {

void VoloProva::leggi_avversario() {
    avv_letti_ = true;
    dati_avv_ = DatiAvversario::carica(dati_ + "/scenari/avversario_097.toml");
    // i siti di pace delle batterie I-HAWK: quelli della slice (il posto «missione» e gli altri del teatro), dal catalogo
    if (const std::string f = dati_ + "/scenari/slice_fulda.toml"; std::filesystem::exists(f)) {
        const toml::table t = toml::parse_file(f);
        for (const char* quali : {"siti", "siti_teatro"})
            if (const auto* a = t[quali].as_array())
                for (const auto& n : *a) {
                    const auto* s = n.as_table();
                    if (!s || (*s)["sito"].value_or(std::string{}) != "batteria_ihawk") continue;
                    SitoPace p;
                    p.posto = (*s)["nome"].value_or(std::string{});
                    if (p.posto.empty()) p.posto = "missione";
                    terreno_.metri((*s)["lat"].value_or(0.0), (*s)["lon"].value_or(0.0), p.x, p.y);
                    siti_hawk_.push_back(std::move(p));
                }
    }
    // i reparti mobili dello scenario NATO (nodo 82), alla loro posizione di schieramento
    if (const std::string f = dati_ + "/scenari/nato_fulda.toml"; std::filesystem::exists(f)) {
        const toml::table t = toml::parse_file(f);
        if (const auto* a = t["reparto"].as_array())
            for (const auto& n : *a) {
                const auto* s = n.as_table();
                if (!s) continue;
                RepartoNato097 r;
                r.nome = (*s)["nome"].value_or(std::string{});
                r.sistema = (*s)["sistema"].value_or(std::string{});
                if (!dati_avv_.mobile(r.sistema)) continue;
                terreno_.metri((*s)["lat"].value_or(0.0), (*s)["lon"].value_or(0.0), r.x, r.y);
                reparti_097_.push_back(std::move(r));
            }
    }
}

VoloProva::Avversario097 VoloProva::calcola_avversario() const {
    Avversario097 a;
    // guerra fredda e crisi, non in addestramento (stato_esercizio: armi ferme senza gradino), e non nel mondo già in guerra aperta
    if (!regole_.avversario_097 || !regole_.conflitto_085 || !gradino_ || stato_.guerra_aperta || cielo_giorno_ < 0) return a;
    if (*gradino_ != Gradino::guerra_fredda && *gradino_ != Gradino::crisi) return a;
    const DatiAvversario& d = dati_avv_;
    const std::uint64_t seme = difesa_ ? difesa_->seme() : 1986;
    a.attivo = true;
    a.crisi = *gradino_ == Gradino::crisi;
    a.t = cielo_giorno_ * 24.0 + cielo_ora0_;
    // dopo che ci hanno scoperti: l'ora del teatro della scoperta, portata sulla scala del volo; vale per i giorni della reazione
    if (stato_.scoperti_h >= 0.0) {
        a.scoperti_t = a.t - (stato_.orologio_h() - stato_.scoperti_h);
        a.scoperti = a.t - a.scoperti_t >= 0.0 && a.t - a.scoperti_t <= d.scoperti_giorni * 24.0;
    }
    // l'informazione del comando sulle difese: di quando, e da che fonte. In guerra fredda, dopo la scoperta, le attività coperte la invecchiano
    a.eta_h = eta_informazione_h(d, seme, cielo_giorno_, *gradino_, !a.crisi && a.scoperti);
    a.info_t = a.t - a.eta_h;
    a.fonte = a.crisi ? d.fonte_crisi : d.fonte_fredda;
    // le batterie che in questo volo ci sono (gli altri siti del teatro solo se la missione li accende): le esche solo accanto a loro
    const auto c_e = [&](const std::string& p) {
        if (!difesa_) return true;
        return std::any_of(difesa_->elementi().begin(), difesa_->elementi().end(), [&](const ElementoSito& e) { return e.batteria >= 0 && (e.posto.empty() ? std::string("missione") : e.posto) == p; });
    };
    const auto posto = [&](double x, double y, const std::array<double, 2>& km, const std::string& chi, int n) {
        const auto q = posto_piano(x, y, km[0] * 1000.0, km[1] * 1000.0, 0.0, 360.0, seme_posto(seme, chi, n));
        return q ? *q : std::array<double, 2>{0.0, 0.0};
    };
    if (a.crisi) {
        const CrisiTeatro c = CrisiTeatro::di(d, seme, cielo_giorno_);
        for (const SitoPace& s : siti_hawk_) {
            const int vero = posizione_reparto(d, c, seme, s.posto, a.t, a.scoperti_t), noto = posizione_reparto(d, c, seme, s.posto, a.info_t, a.scoperti_t);
            a.indice_vero[s.posto] = vero, a.indice_noto[s.posto] = noto;
            a.batterie_vere[s.posto] = vero < 0 ? std::array<double, 2>{0.0, 0.0} : posto(s.x, s.y, d.hawk_km, s.posto, vero);
            a.batterie_note[s.posto] = noto < 0 ? std::array<double, 2>{0.0, 0.0} : posto(s.x, s.y, d.hawk_km, s.posto, noto);
            // al sito lasciato può restare un'esca; il comando la crede la batteria se sa soltanto il sito di pace
            if (vero >= 0 && c_e(s.posto) && lascia_esca(d, seme, s.posto, a.scoperti)) a.esche.push_back({s.posto, s.x, s.y, noto < 0});
        }
        // i reparti mobili dello scenario NATO: la notte 0 vanno alla posizione di schieramento dei dati, poi cambiano posto attorno a lei
        for (const RepartoNato097& r : reparti_097_) {
            const int vero = posizione_reparto(d, c, seme, r.nome, a.t, a.scoperti_t);
            if (vero >= 1) a.reparti[r.nome] = posto(r.x, r.y, d.lungo(r.sistema) ? d.lunga_km : d.corta_km, r.nome, vero);
        }
    } else if (a.scoperti) {
        // guerra fredda, dopo la scoperta: i SAM non pronti si accendono; un'esca accanto a qualche batteria, dal giorno dopo
        a.pronte = d.pronte;
        for (const SitoPace& s : siti_hawk_) {
            if (a.t < a.scoperti_t + d.esca_dopo_h || !c_e(s.posto) || !porta_esca(d, seme, s.posto, a.scoperti_t)) continue;
            const auto q = posto(s.x, s.y, d.esca_fredda_km, s.posto + "/esca", static_cast<int>(std::llround(a.scoperti_t)));
            if (q[0] == 0.0 && q[1] == 0.0) continue;
            // le batterie in guerra fredda stanno al sito di pace, salvo gli spostamenti di guerra dello stato
            double sx = s.x, sy = s.y;
            if (const auto* m = stato_.spostamento(s.posto)) sx += m->dx, sy += m->dy;
            a.esche.push_back({s.posto, sx + q[0], sy + q[1], a.info_t >= a.scoperti_t + d.esca_dopo_h});
        }
    }
    return a;
}

void VoloProva::aggiorna_avversario() {
    if (!avv_letti_) leggi_avversario();
    Avversario097 a = calcola_avversario();
    if (a == avv_) return;
    avv_ = std::move(a);
    // la difesa e i reparti si rifanno al loro posto vero (crea_difesa legge avv_); a regola spenta niente arriva fin qui
    crea_difesa();
}

int VoloProva::fuori_dal_noto() const {
    int n = 0;
    for (const auto& [posto, v] : avv_.batterie_vere) {
        const auto it = avv_.batterie_note.find(posto);
        if (it != avv_.batterie_note.end() && (it->second[0] != v[0] || it->second[1] != v[1])) ++n;
    }
    return n;
}

void VoloProva::prepara_esche() {
    // le esche: i modelli della batteria di quel posto, spostati sul punto dell'esca. Solo disegno: niente radar, niente emissioni, niente che si
    // colpisca. Fredde al termico (05 §5.4: niente generatori accesi)
    esche_istanze_.clear();
    if (!difesa_ || avv_.esche.empty()) return;
    for (const auto& e : avv_.esche) {
        double cx = 0.0, cy = 0.0;
        int n = 0;
        for (const auto& el : difesa_->elementi())
            if (el.batteria >= 0 && (el.posto.empty() ? std::string("missione") : el.posto) == e.posto) cx += difesa_->istanze()[el.istanza].x, cy += difesa_->istanze()[el.istanza].y, ++n;
        if (n == 0) continue;
        cx /= n, cy /= n;
        for (const auto& el : difesa_->elementi()) {
            if (el.batteria < 0 || (el.posto.empty() ? std::string("missione") : el.posto) != e.posto) continue;
            Istanza i = difesa_->istanze()[el.istanza];
            i.x += e.x - cx, i.y += e.y - cy;
            i.z = terreno_.quota(i.x, i.y);
            esche_istanze_.push_back(std::move(i));
        }
    }
}

}  // namespace prizrak
