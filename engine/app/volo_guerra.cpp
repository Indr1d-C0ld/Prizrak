// L'avversario in guerra nel volo (nodo 98, regola avversario_098; docs/10 §3.5, §8.1 riga 98; visione §4.1 e dossier 05 §2 per l'operazione
// aerea di fronte, E6; dossier 32 per le difese del Patto). Il calendario genera i voli di guerra (traffico_aereo.cpp: le missioni d'evento
// «guerra_limitata» e «guerra», tipo «attacco»); qui ciò che quei voli fanno nel volo del Prizrak:
//  - le SCORTE IN COMUNE: le difese del Patto hanno due motori, uno che guarda il Prizrak e uno l'intruso della NATO (nodo 84). Dalla 0.98 un
//    missile o un colpo sparato da un pezzo in uno manca anche all'altro. Finché il secondo non spara, il primo fa ciò che faceva;
//  - il FUOCO AMICO AL RIENTRO (E6): un aereo dell'ondata del Patto che rientra fuori dal corridoio (un guasto lo fa tornare dritto) col risponditore
//    guasto è, per le difese amiche, una traccia che non risponde: lo guarda il motore dell'intruso, con la catena di sempre;
//  - l'INCURSIONE SULLA SOSNA: un pacchetto NATO che le passa sopra basso. La pista può restare chiusa per ore (dossier 05 §2.8, CIA 1979 [A]).
//    Le armi NATO aria-superficie non sono nel lotto del gioco: niente crateri, niente bombe; l'esito è un esito, scritto come tale.
// Niente di qui tocca lo stato a regola spenta, né nella sortita che apre la guerra («Porta aperta»), dove il cielo è quello di prima.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nato.hpp"
#include "patto.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr std::uint64_t SALE_PISTA = 0x98515A0ull, SALE_RISPONDITORE = 0x9817F0ull;

std::string hhmm(double t_s) {
    const int m = static_cast<int>(std::floor(std::fmod(t_s + 864000.0, 86400.0) / 60.0));
    char b[16];
    std::snprintf(b, sizeof b, "%02d:%02d", m / 60 % 24, m % 60);
    return b;
}

// il capo e i gregari d'una formazione hanno lo stesso nominativo salvo le ultime due cifre (NATO) o l'ultima (Patto): una incursione per formazione
std::string formazione(const std::string& nominativo) { return nominativo.size() > 2 ? nominativo.substr(0, nominativo.size() - 2) : nominativo; }
}  // namespace

VoloProva::DatiGuerra098 VoloProva::DatiGuerra098::carica(const std::string& file) {
    DatiGuerra098 d;
    if (!std::filesystem::exists(file)) return d;
    toml::table t;
    try {
        t = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    const auto lista = [](const auto& n, std::vector<std::string>& v) {
        if (const auto* a = n.as_array()) {
            v.clear();
            for (const auto& q : *a) v.push_back(q.value_or(std::string{}));
        }
    };
    if (const auto* s = t["sosna"].as_table()) {
        lista((*s)["missioni"], d.incursioni_sosna);
        d.raggio_sosna_m = (*s)["raggio_m"].value_or(d.raggio_sosna_m);
        d.quota_sosna_m = (*s)["quota_m"].value_or(d.quota_sosna_m);
        d.p_pista_chiusa = (*s)["p_pista_chiusa"].value_or(d.p_pista_chiusa);
        d.pista_chiusa_h = (*s)["pista_chiusa_h"].value_or(d.pista_chiusa_h);
    }
    if (const auto* s = t["fuoco_amico"].as_table()) {
        lista((*s)["ondate"], d.ondate);
        d.corridoio_m = (*s)["corridoio_m"].value_or(d.corridoio_m);
        d.p_risponditore_guasto = (*s)["p_risponditore_guasto"].value_or(d.p_risponditore_guasto);
    }
    if (d.p_pista_chiusa < 0.0 || d.p_pista_chiusa > 1.0 || d.p_risponditore_guasto < 0.0 || d.p_risponditore_guasto > 1.0)
        throw std::runtime_error(file + ": le probabilità stanno fra 0 e 1");
    if (d.raggio_sosna_m <= 0.0 || d.pista_chiusa_h < 0.0) throw std::runtime_error(file + ": raggio e ore positivi");
    return d;
}

bool VoloProva::avversario_098_acceso() const { return regole_.avversario_098 && regole_.conflitto_085 && gradino_.has_value(); }

// Il cielo di guerra: il teatro è già in guerra aperta (la sortita che l'ha aperta è finita). La sortita che apre la guerra vola col cielo di
// prima, come dalla 0.93: è «Porta aperta», e la sua impronta non cambia
bool VoloProva::cielo_di_guerra() const { return avversario_098_acceso() && stato_.guerra_aperta; }

void VoloProva::guerra_azzera_098() {
    incursioni_.clear();
    incursori_visti_.clear();
    scorte_a_.clear(), scorte_b_.clear();
    fuoco_amico_ = 0, amici_abbattuti_ = 0, scorte_toccate_ = 0;
    if (!dati_guerra_letti_) {
        dati_guerra_letti_ = true;
        dati_guerra_ = DatiGuerra098::carica(dati_ + "/scenari/avversario_098.toml");
    }
}

bool VoloProva::pista_sosna_chiusa() const {
    if (incursioni_.empty()) return false;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    return std::any_of(incursioni_.begin(), incursioni_.end(), [t_s](const Incursione098& q) { return q.pista_chiusa && t_s < q.fino_s; });
}

// Un aereo dell'ondata del Patto che rientra fuori dal corridoio col risponditore guasto. Fuori dal corridoio: un guasto l'ha fatto tornare dritto
// alla base (abort_militare), invece che per la via. Il risponditore guasto: un'estrazione del seme e della coda (STIMA)
bool VoloProva::rientro_fuori_corridoio_098(const VoloCalendario& v, double t_s) const {
    if (!v.patto || v.genere != GenereVolo::militare || v.colpito || !v.attivo(t_s)) return false;
    if (std::find(dati_guerra_.ondate.begin(), dati_guerra_.ondate.end(), v.missione) == dati_guerra_.ondate.end()) return false;
    if (std::find(forzati_098_.begin(), forzati_098_.end(), v.nominativo) != forzati_098_.end()) return v.t_sul_bersaglio >= 0.0 && t_s > v.t_sul_bersaglio;
    if (v.imprevisto != Imprevisto::rientro || t_s < v.t_imprevisto) return false;
    const std::uint64_t seme = difesa_ ? difesa_->seme() : 1986;
    // 0.99 (regola forbici_099; dossier 38 E11): la soglia per la qualità del Patto, 0,05–0,12 solo verso l'alto; di linea quella del file
    return uniforme_nato(seme, SALE_RISPONDITORE, static_cast<std::uint64_t>(v.coda)) < p_risponditore_guasto_099();
}

// Le scorte in comune (docs/10 §8.1 riga 98: «le scorte in comune»). I due motori del Patto hanno gli stessi pezzi nello stesso ordine (quelli dello
// scenario; il primo ha dopo di loro le armi a vista delle colonne). A ogni passo, ciò che uno ha consumato lo perde anche l'altro, prima la riserva
void VoloProva::scorte_in_comune_098() {
    if (!patto_ || !patto_nato_) return;
    ArmiNato& a = patto_->armi();
    ArmiNato& b = patto_nato_->armi();
    const std::size_t n = std::min(a.pezzi().size(), b.pezzi().size());
    const auto tot = [](const PezzoNato& p) { return std::array<int, 2>{p.pronti + p.riserva, p.colpi + p.colpi_riserva}; };
    const auto consuma = [](PezzoNato& p, int missili, int colpi) {
        const int r = std::min(missili, p.riserva);
        p.riserva -= r, missili -= r;
        p.pronti = std::max(p.pronti - missili, 0);
        const int c = std::min(colpi, p.colpi_riserva);
        p.colpi_riserva -= c, colpi -= c;
        p.colpi = std::max(p.colpi - colpi, 0);
    };
    if (scorte_b_.size() != n) {
        // il motore dell'intruso è appena nato: parte con le scorte che il primo ha adesso, e coi pezzi che il primo ha perso
        scorte_a_.assign(n, {}), scorte_b_.assign(n, {});
        for (std::size_t k = 0; k < n; ++k) {
            const PezzoNato& pa = a.pezzi()[k];
            PezzoNato& pb = b.pezzo(static_cast<int>(k));
            const auto ta = tot(pa), tb = tot(pb);
            consuma(pb, std::max(tb[0] - ta[0], 0), std::max(tb[1] - ta[1], 0));
            if (pa.stato == StatoPezzo::fuori_uso) pb.stato = StatoPezzo::fuori_uso;
            scorte_a_[k] = tot(pa), scorte_b_[k] = tot(pb);
        }
        return;
    }
    for (std::size_t k = 0; k < n; ++k) {
        PezzoNato& pa = a.pezzo(static_cast<int>(k));
        PezzoNato& pb = b.pezzo(static_cast<int>(k));
        const auto ta = tot(pa), tb = tot(pb);
        const int ma = std::max(scorte_a_[k][0] - ta[0], 0), ca = std::max(scorte_a_[k][1] - ta[1], 0);
        const int mb = std::max(scorte_b_[k][0] - tb[0], 0), cb = std::max(scorte_b_[k][1] - tb[1], 0);
        if (mb > 0 || cb > 0) consuma(pa, mb, cb), ++scorte_toccate_;
        if (ma > 0 || ca > 0) consuma(pb, ma, ca);
        if (pa.stato == StatoPezzo::fuori_uso) pb.stato = StatoPezzo::fuori_uso;
        scorte_a_[k] = tot(pa), scorte_b_[k] = tot(pb);
    }
}

void VoloProva::guerra_passo_098() {
    if (!avversario_098_acceso()) return;
    scorte_in_comune_098();
    // l'incursione sulla Sosna: una volta al secondo si guarda chi le passa sopra basso
    if (!calendario_ || passi_ % 60 != 48) return;
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    double sx = 0.0, sy = 0.0;
    const double lat = patto_ ? patto_->catena().dati().base_lat : 50.810, lon = patto_ ? patto_->catena().dati().base_lon : 10.840;
    terreno_.metri(lat, lon, sx, sy);
    const double suolo = terreno_.quota(sx, sy);
    const auto& voli = calendario_->voli();
    for (std::size_t n = 0; n < voli.size(); ++n) {
        const VoloCalendario& v = voli[n];
        if (v.patto || v.genere != GenereVolo::militare || v.colpito || !v.attivo(t_s)) continue;
        if (std::find(dati_guerra_.incursioni_sosna.begin(), dati_guerra_.incursioni_sosna.end(), v.missione) == dati_guerra_.incursioni_sosna.end()) continue;
        const std::string f = v.missione + "|" + formazione(v.nominativo);
        if (std::find(incursori_visti_.begin(), incursori_visti_.end(), f) != incursori_visti_.end()) continue;
        const PosaVolo p = posa_volo(static_cast<int>(n), t_s, false);
        if (std::hypot(p.x - sx, p.y - sy) > dati_guerra_.raggio_sosna_m || p.z - suolo > dati_guerra_.quota_sosna_m) continue;
        incursori_visti_.push_back(f);
        Incursione098 q;
        q.t = tempo(), q.t_s = t_s, q.chi = v.nominativo, q.missione = v.missione;
        const std::uint64_t seme = difesa_ ? difesa_->seme() : 1986;
        q.pista_chiusa = uniforme_nato(seme ^ static_cast<std::uint64_t>(cielo_giorno_), SALE_PISTA, static_cast<std::uint64_t>(v.coda)) < dati_guerra_.p_pista_chiusa;
        q.fino_s = t_s + dati_guerra_.pista_chiusa_h * 3600.0;
        const bool gia = pista_sosna_chiusa();
        incursioni_.push_back(q);
        annota("INCURSIONE NATO SULLA SOSNA: " + v.nominativo + (q.pista_chiusa ? ". PISTA CHIUSA FINO ALLE " + hhmm(q.fino_s) : gia ? ". LA PISTA ERA GIÀ CHIUSA" : ". LA PISTA RESTA APERTA"));
        fatti_cielo_.push_back({FattoCielo::Tipo::caccia, tempo(), v.nominativo, q.pista_chiusa ? "passa basso sulla Sosna: la pista è chiusa per ore" : "passa basso sulla Sosna: la pista resta aperta", 1000 + v.coda});
        nato_fatti_.push_back({tempo(), std::string("incursione sulla Sosna: ") + v.nominativo + (q.pista_chiusa ? ", pista chiusa fino alle " + hhmm(q.fino_s) : ", la pista resta aperta")});
    }
}

std::vector<std::string> VoloProva::righe_guerra() const {
    std::vector<std::string> r;
    if (!avversario_098_acceso()) return r;
    if (calendario_ && calendario_->effetto_avversario().guerra > 0)
        r.push_back("Il cielo di guerra: " + std::to_string(calendario_->effetto_avversario().guerra) + " voli di guerra nel calendario del giorno.");
    for (const Incursione098& q : incursioni_)
        r.push_back("Incursione NATO sulla Sosna alle " + hhmm(q.t_s) + " (" + mostra(q.chi) + "): " +
                    (q.pista_chiusa ? "pista chiusa fino alle " + hhmm(q.fino_s) + "." : "la pista resta aperta."));
    if (patto_abbattuti_ > amici_abbattuti_) r.push_back("Le difese del Patto hanno abbattuto " + std::to_string(patto_abbattuti_ - amici_abbattuti_) + " aerei della NATO.");
    if (fuoco_amico_ > 0) r.push_back("Fuoco amico al rientro: " + std::to_string(fuoco_amico_) + " dei nostri colpiti dalle difese amiche, fuori dal corridoio col risponditore muto" +
                                       (amici_abbattuti_ > 0 ? ", " + std::to_string(amici_abbattuti_) + " abbattuti." : "."));
    if (scorte_toccate_ > 0) r.push_back("Scorte in comune: i reparti che hanno sparato agli intrusi hanno avuto meno missili per te.");
    for (std::string& q : righe_fronte()) r.push_back(std::move(q));   // 0.101
    return r;
}

}  // namespace prizrak
