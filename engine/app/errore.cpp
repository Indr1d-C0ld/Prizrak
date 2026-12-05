#include "errore.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;

toml::table leggi(const std::string& file) {
    try {
        return toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": " + std::string(e.description()));
    }
}

std::array<double, 2> coppia(const toml::node_view<const toml::node>& n, std::array<double, 2> prima) {
    if (const auto* a = n.as_array(); a && a->size() >= 2) {
        prima[0] = (*a)[0].value<double>().value_or(prima[0]);
        prima[1] = (*a)[1].value<double>().value_or(prima[1]);
    }
    return prima;
}

std::array<double, N_GRADINI> per_gradino(const toml::node_view<const toml::node>& n, std::array<double, N_GRADINI> prima, const std::string& file, const char* chiave) {
    if (!n) return prima;
    const auto* a = n.as_array();
    if (!a || a->size() != static_cast<std::size_t>(N_GRADINI)) throw std::runtime_error(file + ": «" + chiave + "» vuole quattro numeri, uno per gradino");
    for (int i = 0; i < N_GRADINI; ++i) prima[static_cast<std::size_t>(i)] = (*a)[static_cast<std::size_t>(i)].value<double>().value_or(prima[static_cast<std::size_t>(i)]);
    return prima;
}

const BersaglioRadar* trova(const std::vector<BersaglioRadar>& cielo, int id) {
    for (const BersaglioRadar& b : cielo)
        if (b.id == id) return &b;
    return nullptr;
}

}  // namespace

DatiErrore DatiErrore::carica(const std::string& file) {
    DatiErrore d;
    if (!std::filesystem::exists(file)) return d;
    const toml::table t = leggi(file);
    if (const auto* p = t["porta_uno"].as_table()) {
        const auto& q = *p;
        d.cella_distanza_m = q["cella_distanza_m"].value_or(d.cella_distanza_m);
        d.cella_fascio_deg = q["cella_fascio_deg"].value_or(d.cella_fascio_deg);
        d.cella_max_m = q["cella_max_m"].value_or(d.cella_max_m);
        d.p_cella = q["p_cella"].value_or(d.p_cella);
        d.campo_ir_deg = q["campo_ir_deg"].value_or(d.campo_ir_deg);
        d.portata_ir_m = q["portata_ir_m"].value_or(d.portata_ir_m);
        d.p_campo = q["p_campo"].value_or(d.p_campo);
    }
    if (const auto* p = t["porta_due"].as_table()) {
        const auto& q = *p;
        d.attesa_s = q["attesa_s"].value_or(d.attesa_s);
        d.attesa_m = q["attesa_m"].value_or(d.attesa_m);
        d.p_traccia = per_gradino(q["p_traccia"], d.p_traccia, file, "p_traccia");
    }
    if (const auto* p = t["porta_tre"].as_table()) {
        const auto& q = *p;
        d.p_messaggio = per_gradino(q["p_messaggio"], d.p_messaggio, file, "p_messaggio");
        d.notte_per = q["notte_per"].value_or(d.notte_per);
    }
    if (const auto* p = t["nesso"].as_table()) {
        d.nesso_s = (*p)["secondi"].value_or(d.nesso_s);
        d.nesso_m = (*p)["metri"].value_or(d.nesso_m);
    }
    if (const auto* p = t["fuori_corridoio"].as_table()) {
        const auto& q = *p;
        d.p_fuori_corridoio = per_gradino(q["p_giorno"], d.p_fuori_corridoio, file, "p_giorno");
        d.fuori_gradi = coppia(q["gradi"], d.fuori_gradi);
        d.fuori_s = coppia(q["durata_s"], d.fuori_s);
        d.fuori_ore = coppia(q["ore"], d.fuori_ore);
        d.fuori_complice = q["complice"].value_or(d.fuori_complice);
        d.fuori_vicino_m = q["vicino_m"].value_or(d.fuori_vicino_m);
        d.fuori_margine_s = q["margine_s"].value_or(d.fuori_margine_s);
    }
    if (const auto* p = t["in_ombra"].as_table()) d.schermo_m = (*p)["cella_m"].value_or(d.schermo_m), d.ombra_s = (*p)["secondi"].value_or(d.ombra_s);
    if (const auto* p = t["dopo"].as_table()) {
        const auto& q = *p;
        d.tensione_nostra = q["tensione_arma_nostra"].value_or(d.tensione_nostra);
        d.tensione_reagiva = q["tensione_reagiva"].value_or(d.tensione_reagiva);
        d.tensione_senza = q["tensione_senza_nesso"].value_or(d.tensione_senza);
        d.sotto_guerra = q["sotto_guerra"].value_or(d.sotto_guerra);
        d.giorni_cielo = q["giorni_cielo"].value_or(d.giorni_cielo);
    }
    if (const auto* p = t["canna"].as_table()) {
        const auto& q = *p;
        d.canna_raggio_m = q["raggio_m"].value_or(d.canna_raggio_m);
        d.canna_p_esplosivo = q["p_colpo_esplosivo"].value_or(d.canna_p_esplosivo);
        d.canna_fattore_inerte = q["fattore_senza_esplosivo"].value_or(d.canna_fattore_inerte);
        d.canna_margine_m = q["margine_m"].value_or(d.canna_margine_m);
        if (d.canna_raggio_m <= 0.0 || d.canna_p_esplosivo < 0.0 || d.canna_p_esplosivo > 1.0 || d.canna_fattore_inerte < 0.0 || d.canna_fattore_inerte > 1.0 || d.canna_margine_m < d.canna_raggio_m)
            throw std::runtime_error(file + ": [canna] fuori dai limiti");
    }
    return d;
}

double caso_errore(std::uint64_t seme, std::uint64_t a, std::uint64_t b, std::uint64_t c) {
    std::uint64_t z = (seme * 0x9E3779B97F4A7C15ull) ^ ((a + 0x95ull) * 0xC2B2AE3D27D4EB4Full) ^ (b * 0x165667B19E3779F9ull) ^ (c * 0xD6E8FEB86659FD93ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

int terzo_nella_cella(const DatiErrore& d, const std::array<double, 3>& da, const std::array<double, 3>& bersaglio, const std::vector<BersaglioRadar>& cielo, const std::vector<int>& civili) {
    const double bx = bersaglio[0] - da[0], by = bersaglio[1] - da[1], bz = bersaglio[2] - da[2];
    const double r = std::sqrt(bx * bx + by * by + bz * bz);
    if (r < 1.0) return 0;
    const double traverso = std::min(r * std::tan(0.5 * d.cella_fascio_deg * G), d.cella_max_m);
    int meglio = 0;
    double vicino = 1e18;
    for (const int id : civili) {
        const BersaglioRadar* c = trova(cielo, id);
        if (!c) continue;
        const double cx = c->x - da[0], cy = c->y - da[1], cz = c->z - da[2];
        const double rc = std::sqrt(cx * cx + cy * cy + cz * cz);
        if (std::abs(rc - r) > d.cella_distanza_m) continue;   // separato in distanza
        // di traverso: quanto dista dalla linea di mira sul bersaglio
        const double lungo = (cx * bx + cy * by + cz * bz) / r;
        const double px = cx - bx / r * lungo, py = cy - by / r * lungo, pz = cz - bz / r * lungo;
        const double fuori = std::sqrt(px * px + py * py + pz * pz);
        if (fuori > traverso) continue;
        const double dist = std::hypot(c->x - bersaglio[0], c->y - bersaglio[1], c->z - bersaglio[2]);
        if (dist < vicino) vicino = dist, meglio = id;
    }
    return meglio;
}

int terzo_nel_campo(const DatiErrore& d, const std::array<double, 3>& pos, const std::array<double, 3>& asse, const std::vector<BersaglioRadar>& cielo, const std::vector<int>& civili) {
    const double na = std::sqrt(asse[0] * asse[0] + asse[1] * asse[1] + asse[2] * asse[2]);
    if (na < 1e-9) return 0;
    const double meta = std::cos(0.5 * d.campo_ir_deg * G);
    int meglio = 0;
    double piu_dentro = -2.0;
    for (const int id : civili) {
        const BersaglioRadar* c = trova(cielo, id);
        if (!c) continue;
        const double cx = c->x - pos[0], cy = c->y - pos[1], cz = c->z - pos[2];
        const double rc = std::sqrt(cx * cx + cy * cy + cz * cz);
        if (rc < 1.0 || rc > d.portata_ir_m) continue;
        const double coseno = (cx * asse[0] + cy * asse[1] + cz * asse[2]) / (rc * na);
        if (coseno < meta) continue;
        if (coseno > piu_dentro) piu_dentro = coseno, meglio = id;
    }
    return meglio;
}

const char* nome_chi_spara(ChiSpara c) {
    switch (c) {
        case ChiSpara::noi: return "un'arma nostra";
        case ChiSpara::difesa_nato: return "la difesa aerea della NATO";
        case ChiSpara::caccia_nato: return "un caccia della NATO";
        case ChiSpara::difesa_patto: return "le difese del Patto";
        case ChiSpara::caccia_patto: return "un caccia del Patto";
    }
    return "";
}

CasoCivile caso_civile(const std::vector<CivileColpito>& c) {
    CasoCivile k = CasoCivile::nessuno;
    for (const CivileColpito& q : c) {
        const CasoCivile e = q.da == ChiSpara::noi ? CasoCivile::arma_nostra : q.nesso ? CasoCivile::reagiva_a_noi : CasoCivile::senza_nesso;
        k = std::max(k, e);
    }
    return k;
}

const char* nome_caso_civile(CasoCivile c) {
    switch (c) {
        case CasoCivile::nessuno: return "nessuno";
        case CasoCivile::senza_nesso: return "colpito senza nesso con noi";
        case CasoCivile::reagiva_a_noi: return "colpito da una difesa che reagiva a noi";
        case CasoCivile::arma_nostra: return "colpito da un'arma nostra";
    }
    return "";
}

DopoCivile scala_del_dopo(const DatiErrore& d, const std::vector<CivileColpito>& c, Gradino g, double tensione_prima, std::uint64_t seme) {
    DopoCivile r;
    const CasoCivile k = caso_civile(c);
    if (k == CasoCivile::nessuno) return r;
    const CivileColpito* primo = nullptr;
    for (const CivileColpito& q : c)
        if (!primo || (q.da == ChiSpara::noi && primo->da != ChiSpara::noi) || (q.nesso && !primo->nesso && primo->da != ChiSpara::noi)) primo = &q;
    const bool caduto = std::any_of(c.begin(), c.end(), [](const CivileColpito& q) { return q.caduto; });
    const bool est = primo->da == ChiSpara::difesa_patto || primo->da == ChiSpara::caccia_patto;
    const std::string fatto = caduto ? "un aereo civile caduto" : "un aereo civile colpito, atterrato in emergenza";
    // chi ha sparato non lo dice; l'altra parte lo dice subito. Chi viene creduto lo decide il seme, pesato da quel che c'è in mano
    const double u = caso_errore(seme, 0x7200, static_cast<std::uint64_t>(primo->t * 10.0), static_cast<std::uint64_t>(c.size()));
    // 0.96: da che cosa nasce ogni riga, per il fascicolo
    const std::string fonte = "fatto del volo: " + primo->chi + (caduto ? " caduto" : " colpito") + ", " + nome_chi_spara(primo->da);
    // ore: il silenzio
    r.dopo.push_back({0.1, est ? "Agenzia di stampa dell'est" : "Comando alleato", est ? "nessuna notizia: per ore non si dice niente" : "«stiamo verificando»: per ore nient'altro", {}, fonte});
    r.dopo.push_back({0.2, est ? "Radio dall'ovest" : "Radio dall'est", fatto + (est ? " dopo un'intercettazione a est: lo dicono loro per primi" : " sopra la Germania occidentale: lo dicono loro per primi"), {}, fonte});
    // giorni: le ammissioni parziali
    switch (k) {
        case CasoCivile::arma_nostra:
            r.dopo.push_back({2.0, "Le due parti", "ciascuna accusa l'altra; nessuna sa che cosa c'era in cielo", {}, fonte});
            r.dopo.push_back({3.0, "Inchiesta", "i resti dell'arma non sono di nessuno dei due: si cerca un terzo", {}, fonte});
            break;
        case CasoCivile::reagiva_a_noi:
            r.dopo.push_back({2.0, est ? "Il governo dell'est" : "Comando alleato", "ammette «un'azione per difendere lo spazio aereo» contro una traccia che non rispondeva", {}, fonte});
            r.dopo.push_back({4.0, "Inchiesta", "una traccia ignota c'era davvero, vicino all'ora del colpo: nessuno sa di chi", {}, fonte});
            break;
        default:
            r.dopo.push_back({2.0, est ? "Il governo dell'est" : "Comando alleato", "ammette un errore, e dice d'averlo corretto", {}, fonte});
            break;
    }
    // settimane: sanzioni brevi, il traffico che non si ferma ma cambia
    r.dopo.push_back({10.0, "Le compagnie", "le aerovie vicino al confine si spostano; i controllori guardano di più; per qualche settimana voli più lontani dalla linea", {}, fonte});
    r.dopo.push_back({21.0, "Le capitali", "sanzioni brevi, voli sospesi per pochi giorni, poi si riprende", {}, fonte});
    // chi viene creduto
    const bool credono_chi_spara = k == CasoCivile::senza_nesso ? u < 0.5 : u < 0.25;
    r.creduto = credono_chi_spara ? std::string("viene creduto chi ha sparato: «una traccia che non rispondeva»") : std::string("viene creduta l'altra parte: «hanno sparato su un aereo di linea»");
    r.dopo.push_back({14.0, "Chi viene creduto", r.creduto, {}, fonte});
    // la tensione: sale di costo politico, non di livello militare. Da sola non porta alla guerra
    double piu = k == CasoCivile::arma_nostra ? d.tensione_nostra : k == CasoCivile::reagiva_a_noi ? d.tensione_reagiva : d.tensione_senza;
    if (g == Gradino::guerra_convenzionale) piu = 0.0;
    r.tensione = std::max(0.0, std::min(piu, TENSIONE_GUERRA - d.sotto_guerra - tensione_prima));
    std::sort(r.dopo.begin(), r.dopo.end(), [](const Conseguenza& a, const Conseguenza& b) { return a.giorno < b.giorno; });
    return r;
}

}  // namespace prizrak
