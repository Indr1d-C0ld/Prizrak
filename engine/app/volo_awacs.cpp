// L'E-3A NATO (nodo 72; dossier 04 §3.1 e §6.4, dossier 06 §9.3): il radar che vola. In pace sta sull'E-3 del calendario (missione AWACS di
// data/traffico_aereo/militari.toml); dall'allerta in su la NATO tiene in orbita giorno e notte quelli di data/sensori/awacs.toml, che ci sono anche
// in guerra aperta, quando il cielo civile è chiuso. Il radar è uno solo, data/radar/apy2.toml: banda S, che la Beryoza non sente; Doppler a impulsi,
// che non vede chi gli vola di fianco. La traccia va al quadro NATO (i caccia) e al centro della difesa (le batterie).

#include <filesystem>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

void VoloProva::leggi_awacs() {
    awacs_letti_ = true;
    const std::string f = dati_ + "/sensori/awacs.toml";
    if (!std::filesystem::exists(f)) return;
    const toml::table t = toml::parse_file(f);
    radar_awacs_ = t["radar"].value_or(radar_awacs_);
    const double quota = t["quota_m"].value_or(9150.0), v = t["tas_kt"].value_or(330.0) * 0.514444, r = t["raggio_virata_km"].value_or(9.0) * 1000.0;
    if (const auto* lista = t["orbita"].as_array())
        for (const auto& n : *lista) {
            const auto* q = n.as_table();
            if (!q) continue;
            OrbitaAwacs o;
            o.nome = (*q)["nome"].value_or(std::string{"NATO"});
            o.tensione_min = (*q)["tensione_min"].value_or(0.0);
            o.guerra = (*q)["guerra"].value_or(false);
            const auto* a = (*q)["a"].as_array();
            const auto* b = (*q)["b"].as_array();
            if (!a || !b || a->size() != 2 || b->size() != 2) throw std::runtime_error(f + ": l'orbita «" + o.nome + "» vuole a e b, lat e lon");
            o.geo = {(*a)[0].value_or(0.0), (*a)[1].value_or(0.0), (*b)[0].value_or(0.0), (*b)[1].value_or(0.0)};
            terreno_.metri(o.geo[0], o.geo[1], o.ax, o.ay);
            terreno_.metri(o.geo[2], o.geo[3], o.bx, o.by);
            o.quota_m = quota, o.v_ms = v, o.raggio_m = r;
            orbite_awacs_.push_back(std::move(o));
        }
}

void VoloProva::awacs_passo(double t, double dt, bool nel_cielo) {
    if (!regole_.awacs || !difesa_) {
        if (difesa_) difesa_->radar_aerei({});
        return;
    }
    if (!awacs_letti_) leggi_awacs();
    const double t_s = (cielo_ora0_ + static_cast<double>(passi_) / 216000.0) * 3600.0;
    const auto nuovo = [&](const std::string& nome) -> Awacs& {
        Awacs a;
        a.nome = nome;
        a.radar = std::make_unique<Radar>(DatiRadar::carica(dati_ + "/radar/" + radar_awacs_ + ".toml"), 9500 + static_cast<int>(awacs_.size()), 0.0, 0.0, 0.0);
        a.radar->falsi(true);
        awacs_.push_back(std::move(a));
        return awacs_.back();
    };
    // in pace: l'E-3 del calendario, in quota. Atterrato o in salita il radar è spento
    if (nel_cielo && calendario_) {
        int e3 = -1;
        for (std::size_t k = 0; k < calendario_->tipi().size(); ++k)
            if (calendario_->tipi()[k].id == "E3") e3 = static_cast<int>(k);
        const auto& voli = calendario_->voli();
        for (std::size_t n = 0; n < voli.size() && e3 >= 0; ++n) {
            const VoloCalendario& v = voli[n];
            if (v.tipo != e3 || !v.attivo(t_s)) continue;
            Awacs* a = nullptr;
            for (auto& q : awacs_)
                if (q.volo == static_cast<int>(n)) a = &q;
            if (!a) {
                a = &nuovo(v.nominativo);
                a->volo = static_cast<int>(n);
            }
            const PosaVolo p = posa_volo(static_cast<int>(n), t_s, false);
            a->x = p.x, a->y = p.y, a->z = p.z, a->prua = p.prua;
            a->in_orbita = !p.a_terra && !v.colpito && p.z > 7000.0;
        }
        // chi è sceso: spento
        for (auto& q : awacs_)
            if (q.volo >= 0 && !voli[static_cast<std::size_t>(q.volo)].attivo(t_s)) q.in_orbita = false;
    }
    // dall'allerta in su, e in guerra: le orbite fisse
    for (std::size_t k = 0; k < orbite_awacs_.size(); ++k) {
        const OrbitaAwacs& o = orbite_awacs_[k];
        const bool attiva = orbita_attiva(o);
        Awacs* a = nullptr;
        for (auto& q : awacs_)
            if (q.orbita == static_cast<int>(k)) a = &q;
        if (!attiva && !a) continue;
        if (!a) {
            a = &nuovo(o.nome);
            a->orbita = static_cast<int>(k);
        }
        const OrbitaAwacs::Posa p = o.posa(t_s);
        a->x = p.x, a->y = p.y, a->z = p.z, a->prua = p.prua;
        a->in_orbita = attiva && !a->fuori;
    }
    // il radar sull'aereo: gira, e valuta chi gli passa davanti. Senza il cielo civile, solo il Prizrak
    std::vector<BersaglioRadar> soli;
    if (!nel_cielo) soli.push_back(bersaglio());
    for (auto& a : awacs_) {
        a.radar->accendi(a.in_orbita);
        if (!a.in_orbita) continue;
        a.radar->posiziona(a.x, a.y, a.z, a.prua);
        a.radar->passo(t, dt, nel_cielo ? bersagli_cielo_ : soli, firma_, terreno_, difesa_->seme());
    }
    difesa_->radar_aerei(radar_awacs_accesi());
}

bool VoloProva::orbita_attiva(const OrbitaAwacs& o) const {
    // quella di guerra solo in guerra; le altre dalla loro tensione, all'inizio della sortita (un E-3 non arriva in orbita a metà volo), e in guerra
    const bool guerra = guerra_aperta_ || stato_.guerra_aperta;
    return o.guerra ? guerra : o.tensione_min > 0.0 && (stato_.tensione >= o.tensione_min || guerra);
}

std::vector<const Radar*> VoloProva::radar_awacs_accesi() const {
    std::vector<const Radar*> r;
    for (const auto& a : awacs_)
        if (a.in_orbita && a.radar->acceso()) r.push_back(a.radar.get());
    return r;
}

int VoloProva::awacs_in_traccia() const {
    int n = 0;
    for (const auto& a : awacs_) n += a.in_orbita && a.radar->traccia(1);
    return n;
}

const VoloProva::Awacs* VoloProva::awacs_vicino() const {
    const Awacs* m = nullptr;
    double meglio = 1e18;
    const auto& s = aereo_.stato();
    for (const auto& a : awacs_)
        if (a.in_orbita && std::hypot(a.x - s.x, a.y - s.y) < meglio) meglio = std::hypot(a.x - s.x, a.y - s.y), m = &a;
    return m;
}

std::vector<std::vector<std::array<double, 2>>> VoloProva::orbite_awacs() const {
    // il comando sa dove la NATO tiene i suoi E-3 (la ricognizione elettronica e i radar della RDT li seguono a 9000 m): l'orbita di pace del calendario,
    // e quelle di crisi e di guerra se è il loro momento. Dove sia l'E-3 sull'orbita, adesso, no
    std::vector<std::vector<std::array<double, 2>>> v;
    if (!regole_.awacs) return v;
    if (calendario_)
        for (const auto& via : calendario_->vie_missione("AWACS"))
            if (via.size() >= 2) v.push_back(via);
    for (const auto& o : orbite_awacs_)
        if (orbita_attiva(o)) v.push_back(o.linea());
    return v;
}

std::vector<std::vector<std::array<double, 2>>> VoloProva::orbite_awacs_a(double tensione, bool guerra) {
    if (!awacs_letti_) leggi_awacs();
    std::vector<std::vector<std::array<double, 2>>> v;
    if (!regole_.awacs) return v;
    for (const auto& o : orbite_awacs_)
        if (o.guerra ? guerra : o.tensione_min > 0.0 && (tensione >= o.tensione_min || guerra)) v.push_back(o.linea());
    return v;
}

std::vector<std::string> VoloProva::nomi_orbite_awacs() const {
    std::vector<std::string> v;
    if (!regole_.awacs) return v;
    if (calendario_)
        for (const auto& via : calendario_->vie_missione("AWACS"))
            if (via.size() >= 2) v.push_back("E-3 IN PACE");
    for (const auto& o : orbite_awacs_)
        if (orbita_attiva(o)) v.push_back("E-3 " + o.nome);
    return v;
}

}  // namespace prizrak
