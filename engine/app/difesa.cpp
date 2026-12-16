#include "difesa.hpp"

#include "contromisure.hpp"
#include "nato.hpp"

#include "nucleo/testate.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {

constexpr double GRADI = std::numbers::pi / 180.0;
constexpr double LAMPO_S = 0.15;                // la spia d'azimut resta accesa almeno 125 ms (dossier 02 §4.1)

[[noreturn]] void errore(const std::string& p, const std::string& cosa) { throw std::runtime_error(p + ": " + cosa); }

toml::table leggi(const std::string& p) {
    try {
        return toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
}

double scarto(std::uint64_t seme, std::uint64_t a, std::uint64_t b) {   // −1..1, deterministico
    std::uint64_t z = seme ^ (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-52 - 1.0;
}

}  // namespace

const char* nome_stato(StatoBatteria s) {
    switch (s) {
        case StatoBatteria::riposo: return "RIPOSO";
        case StatoBatteria::scoperta: return "SCOPERTA";
        case StatoBatteria::valutazione: return "VALUTAZIONE";
        case StatoBatteria::acquisizione: return "ACQUISIZIONE";
        case StatoBatteria::aggancio: return "AGGANCIO";
        case StatoBatteria::lancio: return "PRONTA AL LANCIO";
    }
    return "?";
}

DatiBeryoza DatiBeryoza::carica(const std::string& p) {
    const toml::table t = leggi(p);
    DatiBeryoza d;
    if (const auto* b = t["banda_ghz"].as_array(); b && b->size() >= 2) {
        d.f_min_ghz = (*b)[0].value<double>().value_or(d.f_min_ghz);
        d.f_max_ghz = (*b)[b->size() - 1].value<double>().value_or(d.f_max_ghz);
    }
    d.sensibilita_dbm = t["sensibilita_dbm"].value_or(d.sensibilita_dbm);
    d.sensibilita_cw_dbm = t["sensibilita_cw_dbm"].value_or(d.sensibilita_cw_dbm);
    d.guadagno_dbi = t["guadagno_dbi"].value_or(d.guadagno_dbi);
    d.perdite_db = t["perdite_db"].value_or(d.perdite_db);
    d.dinamica_db = t["dinamica_db"].value_or(d.dinamica_db);
    d.passo_db = t["passo_potenza_db"].value_or(d.passo_db);
    d.el_min_deg = t["el_min_deg"].value_or(d.el_min_deg);
    d.el_max_deg = t["el_max_deg"].value_or(d.el_max_deg);
    if (const auto* c = t["cartuccia"].as_array())
        for (const auto& v : *c)
            if (const auto* x = v.as_table()) {
                const std::string radar = (*x)["radar"].value_or(std::string{}), sigla = (*x)["sigla"].value_or(std::string{});
                for (int k = 0; k < static_cast<int>(std::size(SIGLE)); ++k)
                    if (sigla == SIGLE[k] && !radar.empty()) d.cartuccia.emplace_back(radar, k);
            }
    return d;
}

int DatiBeryoza::sigla(const std::string& radar) const {
    for (const auto& [nome, k] : cartuccia)
        if (nome == radar) return k;
    return -1;
}

DatiRelyef DatiRelyef::carica(const std::string& p) {
    const toml::table t = leggi(p);
    DatiRelyef d;
    d.f_ghz = t["f_ghz"].value_or(d.f_ghz);
    d.potenza_w = t["potenza_w"].value_or(d.potenza_w);
    d.guadagno_dbi = t["guadagno_dbi"].value_or(d.guadagno_dbi);
    d.lobo_mezzo_deg = t["lobo_mezzo_deg"].value_or(d.lobo_mezzo_deg);
    d.asse_giu_deg = t["asse_giu_deg"].value_or(d.asse_giu_deg);
    d.lobi_laterali_db = t["lobi_laterali_db"].value_or(d.lobi_laterali_db);
    d.dietro_db = t["dietro_db"].value_or(d.dietro_db);
    d.perdite_db = t["perdite_db"].value_or(d.perdite_db);
    return d;
}

double DatiRelyef::guadagno(double avanti, double, double giu) const {
    const double a = asse_giu_deg * GRADI;
    const double c = std::clamp(avanti * std::cos(a) + giu * std::sin(a), -1.0, 1.0);
    if (std::acos(c) <= lobo_mezzo_deg * GRADI) return guadagno_dbi;
    return guadagno_dbi + (avanti >= 0.0 ? lobi_laterali_db : dietro_db);
}

DifesaAerea::DifesaAerea(const std::string& dati, const std::string& scenario, const Terreno& terreno, bool altri_siti, const std::map<std::string, std::array<double, 2>>* spostati) : terreno_(terreno) {
    const toml::table sc = leggi(scenario);
    seme_ = static_cast<std::uint64_t>(sc["seme"].value_or(1986));
    std::map<std::string, std::string> radar_per_ruolo;
    if (const auto* r = sc["radar_per_ruolo"].as_table())
        for (const auto& [k, v] : *r) radar_per_ruolo[std::string(k.str())] = v.value_or(std::string{});
    if (const auto* c = sc["catena_ihawk"].as_table()) {
        valutazione_s_ = (*c)["valutazione_s"].value_or(valutazione_s_);
        acquisizione_max_s_ = (*c)["acquisizione_max_s"].value_or(acquisizione_max_s_);
        lancio_dopo_s_ = (*c)["lancio_dopo_aggancio_s"].value_or(lancio_dopo_s_);
        perdita_s_ = (*c)["perdita_s"].value_or(perdita_s_);
        ingaggio_max_m_ = (*c)["ingaggio_max_m"].value_or(ingaggio_max_m_);
        intervallo_lanci_s_ = (*c)["intervallo_lanci_s"].value_or(intervallo_lanci_s_);
    }
    const int missili_per_lanciatore = sc["catena_ihawk"]["missili_per_lanciatore"].value_or(3);
    if (const auto* c = sc["allerta_esm"].as_table()) {
        allerta_ritardo_s_ = (*c)["ritardo_s"].value_or(allerta_ritardo_s_);
        allerta_durata_s_ = (*c)["durata_s"].value_or(allerta_durata_s_);
        allerta_valutazione_s_ = (*c)["valutazione_s"].value_or(allerta_valutazione_s_);
        allerta_lancio_s_ = (*c)["lancio_dopo_aggancio_s"].value_or(allerta_lancio_s_);
    }
    if (const auto* lista = sc["ascolto"].as_array())
        for (const auto& n : *lista) {
            const auto* s = n.as_table();
            if (!s) continue;
            Ascoltatore a;
            a.nome = (*s)["nome"].value_or(std::string{});
            terreno_.metri((*s)["lat"].value_or(0.0), (*s)["lon"].value_or(0.0), a.x, a.y);
            a.z = (*s)["quota_m"].value_or(terreno_.quota(a.x, a.y) + (*s)["sul_terreno_m"].value_or(0.0));
            a.s_min_dbm = (*s)["s_min_dbm"].value_or(a.s_min_dbm);
            a.guadagno_dbi = (*s)["guadagno_dbi"].value_or(a.guadagno_dbi);
            a.identifica_s = (*s)["identifica_s"].value_or(a.identifica_s);
            ascolto_.push_back(std::move(a));
        }
    if (const std::string f = dati + "/sensori/relyef.toml"; std::filesystem::exists(f)) relyef_ = DatiRelyef::carica(f);
    if (const std::string f = dati + "/sensori/radioaltimetro.toml"; std::filesystem::exists(f)) radioalt_ = DatiRelyef::carica(f);
    else radioalt_.f_ghz = 0.0;
    if (const std::string f = dati + "/sensori/doppler.toml"; std::filesystem::exists(f)) doppler_ = DatiRelyef::carica(f);
    else doppler_.f_ghz = 0.0;
    // 0.88.1 (D31): ogni «else» sotto il suo file. Fino alla 0.88.0 quello dell'RSBN stava sotto il radar meteo: senza radar_meteo.toml si
    // azzerava l'RSBN, e senza rsbn.toml l'RSBN restava coi valori del Relyef. Coi dati del gioco ci sono tutti e due: niente cambia
    if (const std::string f = dati + "/sensori/rsbn.toml"; std::filesystem::exists(f)) rsbn_ = DatiRelyef::carica(f);
    else rsbn_.f_ghz = 0.0;
    if (const std::string f = dati + "/sensori/radar_meteo.toml"; std::filesystem::exists(f)) radar_meteo_ = DatiRelyef::carica(f);
    else radar_meteo_.f_ghz = 0.0;
    if (const std::string f = dati + "/sensori/iff_parol.toml"; std::filesystem::exists(f)) iff_ = DatiRelyef::carica(f);   // l'interrogatore Parol' (0.78)
    else iff_.f_ghz = 0.0;
    if (const auto* c = sc["centro"].as_table()) {
        centro_.attivo = true;
        centro_.nome = (*c)["nome"].value_or(std::string{"centro"});
        centro_.ritardo_traccia_s = (*c)["ritardo_traccia_s"].value_or(centro_.ritardo_traccia_s);
        centro_.ritardo_batteria_s = (*c)["ritardo_batteria_s"].value_or(centro_.ritardo_batteria_s);
        centro_.perdita_s = (*c)["perdita_s"].value_or(centro_.perdita_s);
        centro_.autodifesa_m = (*c)["autodifesa_m"].value_or(centro_.autodifesa_m);
        centro_c_era_ = true;
    }
    // 0.102 (regola rete_102): il collegamento fra il centro e le batterie. Contano solo a regola accesa
    if (const auto* c = sc["rete"].as_table()) {
        const auto coppia = [&](const char* chiave, std::array<double, 2>& v) {
            if (const auto* a = (*c)[chiave].as_array(); a && a->size() == 2) {
                v[0] = (*a)[0].value<double>().value_or(v[0]);
                v[1] = (*a)[1].value<double>().value_or(v[1]);
                if (v[0] < 0.0 || v[1] < v[0]) errore(scenario, std::string("[rete] ") + chiave + ": due numeri, minimo e massimo, non negativi");
            }
        };
        coppia("ritardo_s", dati_rete_.ritardo_s);
        coppia("interruzione_durata_s", dati_rete_.interruzione_durata_s);
        dati_rete_.interruzione_media_s = (*c)["interruzione_media_s"].value_or(dati_rete_.interruzione_media_s);
        // i corridoi (MRR/LLTR): [[rete.corridoio]] con `punti = [[lat, lon], …]`, almeno tre
        if (const auto* lista = (*c)["corridoio"].as_array())
            for (const auto& n : *lista) {
                const auto* k = n.as_table();
                const auto* punti = k ? (*k)["punti"].as_array() : nullptr;
                if (!punti || punti->size() < 3) errore(scenario, "[[rete.corridoio]]: `punti` con almeno tre coppie [lat, lon]");
                std::vector<std::array<double, 2>> poligono;
                for (const auto& q : *punti) {
                    const auto* ll = q.as_array();
                    if (!ll || ll->size() != 2) errore(scenario, "[[rete.corridoio]]: ogni punto è [lat, lon]");
                    double x = 0, y = 0;
                    terreno_.metri((*ll)[0].value<double>().value_or(0.0), (*ll)[1].value<double>().value_or(0.0), x, y);
                    poligono.push_back({x, y});
                }
                dati_rete_.corridoi.push_back(std::move(poligono));
            }
    }
    const auto* siti = sc["siti"].as_array();
    if (!siti) errore(scenario, "manca [[siti]]");
    std::vector<const toml::node*> elenco;
    for (const auto& n : *siti) elenco.push_back(&n);
    if (const auto* altri = sc["siti_teatro"].as_array(); altri && altri_siti)
        for (const auto& n : *altri) elenco.push_back(&n);
    for (const toml::node* n : elenco) {
        const auto* s = n->as_table();
        if (!s) continue;
        const std::string nome_sito = (*s)["sito"].value_or(std::string{});
        double cx = 0, cy = 0;
        terreno_.metri((*s)["lat"].value_or(0.0), (*s)["lon"].value_or(0.0), cx, cy);
        const std::string ps = dati + "/siti/" + nome_sito + ".toml";
        const toml::table st = leggi(ps);
        const auto* el = st["elementi"].as_array();
        if (!el) errore(ps, "manca [[elementi]]");
        // un sito con gli illuminatori è una batteria. I siti col nome sono gli altri del teatro, e i loro elementi lo portano davanti: la missione riguarda gli altri
        const std::string posto = (*s)["nome"].value_or(std::string{});
        int batteria = -1;
        for (const auto& e : *el)
            if (const auto* x = e.as_table(); x && (*x)["ruolo"].value_or(std::string{}) == "hpi") batteria = static_cast<int>(batterie_.size());
        // una batteria che si è spostata: tutto il sito, col suo terreno. Solo le batterie si muovono
        if (!posto.empty()) centri_catalogo_.push_back({cx, cy});
        if (spostati && batteria >= 0)
            if (const auto it = spostati->find(posto.empty() ? std::string("missione") : posto); it != spostati->end()) cx += it->second[0], cy += it->second[1];
        if (batteria >= 0) batterie_.emplace_back();
        for (const auto& e : *el) {
            const auto* x = e.as_table();
            if (!x) continue;
            const std::string mod = (*x)["modello"].value_or(std::string{});
            if (!modelli_.contains(mod))
                modelli_[mod] = std::make_unique<Modello>(Modello::carica(dati + "/modelli/" + mod + ".toml"));
            Istanza ist;
            ist.modello = modelli_[mod].get();
            ist.x = cx + (*x)["x"].value_or(0.0);
            ist.y = cy + (*x)["y"].value_or(0.0);
            ist.z = terreno_.quota(ist.x, ist.y);
            ist.prua = (*x)["prua"].value_or(0.0);
            ist.angoli.assign(ist.modello->parti.size(), 0.0);
            ElementoSito el_;
            el_.istanza = istanze_.size();
            el_.ruolo = (*x)["ruolo"].value_or(std::string{});
            el_.nome = (*x)["nome"].value_or(el_.ruolo);
            el_.batteria = batteria;
            el_.posto = posto;
            if (!posto.empty()) el_.nome = posto + ": " + el_.nome;
            if (el_.ruolo == "lanciatore") el_.missili = missili_per_lanciatore;
            if (const auto it = radar_per_ruolo.find(el_.ruolo); it != radar_per_ruolo.end()) {
                const int id = static_cast<int>(radar_.size()) + 1;
                radar_.push_back(std::make_unique<Radar>(DatiRadar::carica(dati + "/radar/" + it->second + ".toml"), id, ist.x,
                                                         ist.y, ist.z));
                el_.radar = static_cast<int>(radar_.size()) - 1;
            }
            istanze_.push_back(std::move(ist));
            elementi_.push_back(el_);
        }
    }
    // ogni lanciatore appartiene alla sezione dell'HPI più vicino
    for (auto& e : elementi_) {
        if (e.ruolo != "lanciatore") continue;
        double migliore = 1e18;
        for (std::size_t k = 0; k < elementi_.size(); ++k) {
            if (elementi_[k].ruolo != "hpi" || elementi_[k].batteria != e.batteria) continue;
            const Istanza& a = istanze_[e.istanza];
            const Istanza& b = istanze_[elementi_[k].istanza];
            const double d = std::hypot(a.x - b.x, a.y - b.y);
            if (d < migliore) {
                migliore = d;
                e.sezione = static_cast<int>(k);
            }
        }
    }
    // 0.104.1 (regola d93_01041, D93): chi alimenta chi. La pianta della I-HAWK ha un generatore per gruppo, col nome del gruppo (data/siti/
    // batteria_ihawk.toml, posizioni e nomi STIMA dal dossier 15 §6.1); data/danni/sito_ihawk.toml: «fermo il generatore, si spengono i radar che
    // alimenta». Quello «dei radar di scoperta» alimenta PAR e CWAR della sua batteria, quello «della sezione X» l'«HPI della sezione X». Gli altri
    // (del BCC, del centro, del TPS-43E) non alimentano un radar della batteria: restano senza legami
    for (std::size_t g = 0; g < elementi_.size(); ++g) {
        const ElementoSito& gen = elementi_[g];
        if (gen.ruolo != "generatore" || gen.batteria < 0) continue;
        const std::string nome = gen.posto.empty() ? gen.nome : gen.nome.substr(std::min(gen.posto.size() + 2, gen.nome.size()));
        for (auto& e : elementi_) {
            if (e.batteria != gen.batteria || e.posto != gen.posto || e.radar < 0) continue;
            const std::string suo = e.posto.empty() ? e.nome : e.nome.substr(std::min(e.posto.size() + 2, e.nome.size()));
            const bool scoperta = nome == "generatore dei radar di scoperta" && (e.ruolo == "par" || e.ruolo == "cwar");
            const bool sezione = nome.rfind("generatore della sezione ", 0) == 0 && e.ruolo == "hpi" && suo == "HPI " + nome.substr(std::string("generatore ").size());
            if (scoperta || sezione) e.alimentato_da = static_cast<int>(g);
        }
    }
    // 0.102.1 (regola portata_01012, IFF di batteria): il CWAR della I-HAWK riceve le risposte dell'IFF della sua batteria, che nel motore sta
    // nel file del PAR (dossier 39 §2–§3: il TPX-46 sta sull'ICC e serve PAR e CWAR, sincroni a 20 giri/min [M]; dossier 04 §2.3). Conta solo
    // per i bersagli con ssr_in_portata: a regola spenta non cambia niente
    for (const auto& e : elementi_) {
        if (e.ruolo != "cwar" || e.radar < 0 || e.batteria < 0) continue;
        for (const auto& q : elementi_)
            if (q.ruolo == "par" && q.radar >= 0 && q.batteria == e.batteria && radar_[static_cast<std::size_t>(q.radar)]->dati().ssr_km > 0.0) {
                radar_[static_cast<std::size_t>(e.radar)]->iff_da(radar_[static_cast<std::size_t>(q.radar)].get());
                break;
            }
    }
    const std::string spo = dati + "/sensori/spo15.toml";
    if (std::filesystem::exists(spo)) beryoza_ = DatiBeryoza::carica(spo);
    // missili e vulnerabilità (nodo 5): senza i file la batteria arriva solo a «pronta al lancio»
    if (const std::string f = dati + "/armi/mim23b.toml"; std::filesystem::exists(f)) hawk_ = std::make_unique<DatiArma>(DatiArma::carica(f));
    if (const std::string f = dati + "/danni/prizrak.toml"; std::filesystem::exists(f)) danni_prizrak_ = TabelleDanni::carica(f);
    if (const std::string f = dati + "/danni/sito_ihawk.toml"; std::filesystem::exists(f)) danni_sito_ = TabelleDanni::carica(f);
}

bool DifesaAerea::fuori_uso(int indice, const std::string& ruolo) const {
    bool c_e = false;
    for (const auto& e : elementi_)
        if (e.batteria == indice && e.ruolo == ruolo) {
            if (!e.distrutto) return false;
            c_e = true;
        }
    return c_e;
}

bool DifesaAerea::libera(int batteria) const {
    if (!schema_) return armi_libere();
    if (!armi_ferme_) return true;   // la missione è di guerra: WEAPONS FREE
    const auto c = centro_batteria(batteria);
    return schema_->puo_sparare(CategoriaNato::sam, t_, c[0], c[1], false).si;
}

std::string DifesaAerea::perche_libera(int batteria) const {
    if (!schema_) return armi_libere() ? (armi_ferme_ ? "è caduta una bomba: armi libere" : "armi libere") : "in pace l'ordine di fuoco non arriva";
    if (!armi_ferme_) return "WEAPONS FREE: non è identificato come amico";
    const auto c = centro_batteria(batteria);
    return schema_->puo_sparare(CategoriaNato::sam, t_, c[0], c[1], false).perche;
}

bool DifesaAerea::libera(int batteria, double bx, double by) const {
    if (!schema_ || !armi_ferme_ || !schema_->con_zona()) return libera(batteria);
    const auto c = centro_batteria(batteria);
    const std::array<double, 2> b{bx, by};
    return schema_->puo_sparare(CategoriaNato::sam, t_, c[0], c[1], false, 0, &b).si;
}

std::string DifesaAerea::perche_libera(int batteria, double bx, double by) const {
    if (!schema_ || !armi_ferme_ || !schema_->con_zona()) return perche_libera(batteria);
    const auto c = centro_batteria(batteria);
    const std::array<double, 2> b{bx, by};
    return schema_->puo_sparare(CategoriaNato::sam, t_, c[0], c[1], false, 0, &b).perche;
}

std::array<double, 2> DifesaAerea::centro_batteria(int batteria) const {
    double x = 0.0, y = 0.0;
    int n = 0;
    for (const auto& e : elementi_)
        if (e.batteria == batteria) x += istanze_[e.istanza].x, y += istanze_[e.istanza].y, ++n;
    return n > 0 ? std::array<double, 2>{x / n, y / n} : std::array<double, 2>{0.0, 0.0};
}

const BersaglioRadar* DifesaAerea::nel_cielo(int id) const {
    if (cielo_)
        for (const BersaglioRadar& b : *cielo_)
            if (b.id == id) return &b;
    return nullptr;
}

// --- 0.102 (regola rete_102): l'identità dalla rete, il collegamento, gli stati delle armi con l'identità ---

const char* nome_identita(IdentitaRete i) {
    switch (i) {
        case IdentitaRete::sconosciuto: return "SCONOSCIUTO";
        case IdentitaRete::amico: return "AMICO";
        case IdentitaRete::ostile: return "OSTILE";
    }
    return "?";
}

void DifesaAerea::identita_dal_centro(double t, const std::vector<IdentitaCentro>& tracce) {
    // più tracce del quadro per lo stesso aereo (una col codice da un radar, una senza da un altro): basta che una sia amica
    std::map<int, std::array<bool, 2>> ora;   // amico, nota
    for (const IdentitaCentro& c : tracce) {
        auto& v = ora[c.id];
        v[0] = v[0] || c.amico;
        v[1] = v[1] || (c.amico && c.nota);
    }
    for (const auto& [id, v] : ora) voci_rete_.try_emplace(id);
    for (auto it = voci_rete_.begin(); it != voci_rete_.end();) {
        VoceRete& k = it->second;
        const auto q = ora.find(it->first);
        const bool amico = q != ora.end() && q->second[0];
        if (amico != k.al_centro) {
            // il cambio parte adesso e arriva alle batterie dopo il ritardo del collegamento, dentro la sua forbice (dal seme, per traccia e per cambio).
            // Ciò che il centro sapeva già prima del volo le batterie lo hanno già
            k.alle_batterie = consegnata(k);
            k.al_centro = amico;
            ++k.cambi;
            const double u = 0.5 * (scarto(seme_, 0x102D00ull + static_cast<std::uint64_t>(static_cast<std::int64_t>(it->first)), k.cambi) + 1.0);
            k.t_arriva = amico && q->second[1] ? t : t + dati_rete_.ritardo_s[0] + (dati_rete_.ritardo_s[1] - dati_rete_.ritardo_s[0]) * u;
        }
        // una traccia che il centro non ha più, e che per tutti è tornata sconosciuta, si dimentica
        if (q == ora.end() && !k.al_centro && t >= k.t_arriva) it = voci_rete_.erase(it);
        else ++it;
    }
}

IdentitaRete DifesaAerea::identita_al_centro(int id) const {
    if (const auto it = voci_rete_.find(id); it != voci_rete_.end() && it->second.al_centro) return IdentitaRete::amico;
    if (id == prizrak_id_ && schema_ && schema_->ostile_dichiarato(t_)) return IdentitaRete::ostile;
    return IdentitaRete::sconosciuto;
}

bool DifesaAerea::rete_salta(int batteria, int id) const {
    if (std::find(rete_colpiti_.begin(), rete_colpiti_.end(), id) != rete_colpiti_.end()) return true;
    if (!batterie_[static_cast<std::size_t>(batteria)].collegata) return false;   // in autonomo: solo il proprio IFF
    const auto it = voci_rete_.find(id);
    return it != voci_rete_.end() && consegnata(it->second);
}

IdentitaRete DifesaAerea::identita(int batteria, int id) const {
    // il proprio IFF: una risposta su uno dei radar di scoperta della batteria (l'interrogatore sta sull'ICC e serve PAR e CWAR: dossier 39 §3)
    for (const auto& e : elementi_)
        if (e.batteria == batteria && e.radar >= 0 && (e.ruolo == "par" || e.ruolo == "cwar")) {
            const Radar& r = *radar_[static_cast<std::size_t>(e.radar)];
            if (!r.acceso()) continue;
            if (const TracciaRadar* k = r.traccia_di(id); k && k->codice >= 0) return IdentitaRete::amico;
        }
    const Batteria& b = batterie_[static_cast<std::size_t>(batteria)];
    if (!b.collegata) return IdentitaRete::sconosciuto;
    if (const auto it = voci_rete_.find(id); it != voci_rete_.end() && consegnata(it->second)) return IdentitaRete::amico;
    if (id == prizrak_id_ && schema_ && schema_->ostile_dichiarato(t_)) return IdentitaRete::ostile;
    return IdentitaRete::sconosciuto;
}

int DifesaAerea::inseguito_da(int batteria) const {
    const Batteria& b = batterie_[static_cast<std::size_t>(batteria)];
    return b.hpi >= 0 ? radar_[static_cast<std::size_t>(b.hpi)]->inseguito() : -1;
}

bool DifesaAerea::nel_corridoio(double x, double y) const {
    // dentro un poligono: il conto dei lati attraversati verso est
    for (const auto& c : dati_rete_.corridoi) {
        bool dentro = false;
        for (std::size_t i = 0, j = c.size() - 1; i < c.size(); j = i++)
            if ((c[i][1] > y) != (c[j][1] > y) && x < (c[j][0] - c[i][0]) * (y - c[i][1]) / (c[j][1] - c[i][1]) + c[i][0]) dentro = !dentro;
        if (dentro) return true;
    }
    return false;
}

StatoArmi DifesaAerea::stato_armi(int batteria, double bx, double by) const {
    const Batteria& b = batterie_[static_cast<std::size_t>(batteria)];
    // in autonomo lo stato è l'ultimo ricevuto: ciò che il centro cambia dopo non arriva. La zona delle operazioni è uno spazio: la batteria la sa
    const double t = b.collegata ? t_ : std::min(t_, b.t_perso);
    StatoArmi s = StatoArmi::hold;
    if (!schema_) s = armi_libere() ? StatoArmi::free : StatoArmi::hold;
    else if (!armi_ferme_) s = StatoArmi::free;
    else if (schema_->con_zona() && schema_->in_zona(bx, by)) s = StatoArmi::free;
    else s = schema_->stato(CategoriaNato::sam, t);
    // nei corridoi lo stato resta WEAPONS TIGHT (FM 44-1-2 p. 9-5 [A], dossier 39 §5.1)
    if (s == StatoArmi::free && nel_corridoio(bx, by)) s = StatoArmi::tight;
    return s;
}

bool DifesaAerea::libera_rete(int batteria, double bx, double by, std::string* perche) const {
    const Batteria& b = batterie_[static_cast<std::size_t>(batteria)];
    // il centro ha preso la sua eco per quella d'un volo col guasto annunciato (QuadroRadar, dal nodo 49) e l'ha detto alla batteria: per lei è un amico
    if (rete_salta(batteria, prizrak_id_)) {
        if (perche) *perche = "identificato come amico dal centro: non è un bersaglio";
        return false;
    }
    const bool corridoio = nel_corridoio(bx, by);
    // collegata e fuori dai corridoi: per il Prizrak niente cambia. Per la NATO non è mai un amico, e l'ostilità la dichiara lo schema come prima
    if (b.collegata && !corridoio) {
        if (perche) *perche = perche_libera(batteria, bx, by);
        return libera(batteria, bx, by);
    }
    const auto c = centro_batteria(batteria);
    const auto dico = [&](bool si, const std::string& testo) {
        if (perche) *perche = testo;
        return si;
    };
    if (schema_ && armi_ferme_ && schema_->attaccato(t_, c[0], c[1])) return dico(true, "autodifesa: il reparto è stato attaccato");
    const std::string dove = corridoio ? " nel corridoio" : "";
    const std::string sola = b.collegata ? "" : ", in autonomo (collegamento perso: solo il proprio IFF)";
    switch (stato_armi(batteria, bx, by)) {
        case StatoArmi::free: return dico(true, "WEAPONS FREE" + sola + ": non è identificato come amico");
        case StatoArmi::tight:
            // l'identificazione positiva d'ostilità viene da chi ne ha l'autorità, e scende col collegamento: in autonomo non arriva
            if (b.collegata && schema_ && schema_->ostile_dichiarato(t_)) return dico(true, "WEAPONS TIGHT" + dove + ": dichiarato ostile da chi ne ha l'autorità");
            return dico(false, "WEAPONS TIGHT" + dove + sola + ": non identificato come ostile: lo si segue e non si spara");
        case StatoArmi::hold:
        default: return dico(false, "WEAPONS HOLD" + sola + ": si insegue e non si spara");
    }
}

bool DifesaAerea::libera_su(int batteria, int id, double bx, double by, std::string* perche) const {
    const auto dico = [&](bool si, const std::string& testo) {
        if (perche) *perche = testo;
        return si;
    };
    const Batteria& b = batterie_[static_cast<std::size_t>(batteria)];
    if (rete_salta(batteria, id) || identita(batteria, id) == IdentitaRete::amico) return dico(false, "identificato come amico: non è un bersaglio");
    if (rete_zona_ && !rete_zona_(bx, by)) return dico(false, "fuori dalla zona d'ingaggio: lo si segue e non si spara");
    const std::string sola = b.collegata ? "" : ", in autonomo (collegamento perso: solo il proprio IFF)";
    switch (stato_armi(batteria, bx, by)) {
        case StatoArmi::free: return dico(true, "WEAPONS FREE" + sola + ": nella zona d'ingaggio e non identificato come amico");
        case StatoArmi::tight: return dico(false, "WEAPONS TIGHT" + sola + ": sconosciuto, non identificato come ostile: lo si segue e non si spara");
        case StatoArmi::hold:
        default: return dico(false, "WEAPONS HOLD" + sola + ": si insegue e non si spara");
    }
}

void DifesaAerea::aggiorna_rete(double t) {
    // Il collegamento d'ogni batteria col centro. Cade per un'interruzione (un processo di Poisson dal seme, per batteria: STIMA), perché l'hanno
    // tagliato da fuori, o perché il centro non c'è più (via le antenne o il bunker); allora la batteria è in autonomo
    for (int i = 0; i < static_cast<int>(batterie_.size()); ++i) {
        Batteria& b = batterie_[static_cast<std::size_t>(i)];
        if (!centro_c_era_) {   // uno scenario senza centro: le batterie fanno da sé da sempre, e non c'è niente da raccontare
            b.collegata = false;
            continue;
        }
        bool interrotto = false;
        if (dati_rete_.interruzione_media_s > 0.0) {
            const auto estrai = [&](double da) {
                const double u = std::max(0.5 * (scarto(seme_, 0x102A00ull + static_cast<std::uint64_t>(i), b.cadute * 2) + 1.0), 1e-12);
                const double v = 0.5 * (scarto(seme_, 0x102A00ull + static_cast<std::uint64_t>(i), b.cadute * 2 + 1) + 1.0);
                b.t_giu = da - dati_rete_.interruzione_media_s * std::log(u);
                b.t_su = b.t_giu + dati_rete_.interruzione_durata_s[0] + (dati_rete_.interruzione_durata_s[1] - dati_rete_.interruzione_durata_s[0]) * v;
            };
            if (b.t_su < 0.0) estrai(t);
            while (t >= b.t_su) {
                ++b.cadute;
                estrai(b.t_su);
            }
            interrotto = t >= b.t_giu;
        }
        const bool collegata = centro_.attivo && !b.tagliato && !interrotto;
        if (collegata == b.collegata) continue;
        b.collegata = collegata;
        if (!collegata) {
            b.t_perso = t;
            ++interruzioni_;
            fatti_rete_.push_back({FattoRete::Tipo::perso, t, i, 0, !centro_.attivo ? "il centro non risponde più" : b.tagliato ? "il collegamento è stato tagliato" : "la rete dati è caduta"});
        } else {
            fatti_rete_.push_back({FattoRete::Tipo::ritrovato, t, i, 0, {}});
        }
    }
}

void DifesaAerea::lancia(int indice, double t, const BersaglioRadar& p, int bersaglio, bool voluto) {
    const int hpi = batterie_[static_cast<std::size_t>(indice)].hpi;
    // il primo lanciatore della sezione dell'HPI assegnato con missili e in condizione di tirare
    int scelto = -1;
    for (std::size_t k = 0; k < elementi_.size() && scelto < 0; ++k) {
        const auto& e = elementi_[k];
        if (e.ruolo == "lanciatore" && !e.distrutto && e.missili > 0 && e.sezione >= 0 && elementi_[static_cast<std::size_t>(e.sezione)].radar == hpi)
            scelto = static_cast<int>(k);
    }
    if (scelto < 0) return;
    ElementoSito& e = elementi_[static_cast<std::size_t>(scelto)];
    const Istanza& ist = istanze_[e.istanza];
    // zona di lancio del missile (data/armi/mim23b.toml): portata e quota del bersaglio sul terreno
    const double dx = p.x - ist.x, dy = p.y - ist.y, dz = p.z - (ist.z + 3.0);
    const double dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    const double sul_terreno = p.z - terreno_.quota(p.x, p.y);
    if (dist < hawk_->portata_min || dist > hawk_->portata_max || sul_terreno < hawk_->quota_min || p.z > hawk_->quota_max) return;
    // puntamento del lanciatore (tools/armi/README.md, STIMA [B]): verso il punto d'incontro stimato a 700 m/s medi,
    // alzato di 5°, mai sotto 10°; uscita dalla rotaia a 30 m/s
    double mx = p.x, my = p.y, mz = p.z, t_stima = dist / 700.0;
    for (int i = 0; i < 3; ++i) {
        mx = p.x + p.vx * t_stima;
        my = p.y + p.vy * t_stima;
        mz = p.z + p.vz * t_stima;
        t_stima = std::sqrt((mx - ist.x) * (mx - ist.x) + (my - ist.y) * (my - ist.y) + (mz - ist.z) * (mz - ist.z)) / 700.0;
    }
    const double az = std::atan2(mx - ist.x, my - ist.y);
    const double el = std::max(std::atan2(mz - ist.z - 3.0, std::hypot(mx - ist.x, my - ist.y)) / GRADI + 5.0, 10.0) * GRADI;
    MissileHawk m;
    m.o.d = hawk_.get();
    m.o.id = ++lanciati_;
    m.o.bersaglio = p.id;
    m.o.massa = hawk_->massa;
    m.o.x = ist.x;
    m.o.y = ist.y;
    m.o.z = ist.z + 3.0;
    m.o.vx = 30.0 * std::cos(el) * std::sin(az);
    m.o.vy = 30.0 * std::cos(el) * std::cos(az);
    m.o.vz = 30.0 * std::sin(el);
    m.hpi = hpi;
    m.lanciatore = scelto;
    m.bersaglio = bersaglio;
    m.voluto = voluto;
    if (voluto) {
        libera_su(indice, bersaglio, p.x, p.y, &perche_lancio_);
        ++lanci_su_altri_;
        fatti_rete_.push_back({FattoRete::Tipo::lancio_su_altro, t, indice, bersaglio, perche_lancio_});
    } else if (rete_) {
        libera_rete(indice, p.x, p.y, &perche_lancio_);
    } else {
        perche_lancio_ = perche_libera(indice, p.x, p.y);
    }
    missili_.push_back(m);
    --e.missili;
    batterie_[static_cast<std::size_t>(indice)].t_ultimo_lancio = t;
    eventi_.push_back({TipoEvento::lancio, m.o.x, m.o.y, m.o.z, 0.0, scelto, voluto ? bersaglio : 0});
}

void DifesaAerea::metti_fuori_uso(ElementoSito& e) {
    e.distrutto = e.danneggiato = true;
    istanze_[e.istanza].relitto = true;
    if (e.radar >= 0) {
        radar_[static_cast<std::size_t>(e.radar)]->accendi(false);
        if (e.batteria >= 0)
            if (Batteria& b = batterie_[static_cast<std::size_t>(e.batteria)]; e.radar == b.hpi) {
                radar_[static_cast<std::size_t>(b.hpi)]->insegui(-1);
                b.hpi = -1;
                cambia(b, StatoBatteria::valutazione);   // l'ICC riassegna a un'altra sezione, se c'è
            }
    }
    if (e.ruolo == "lanciatore") e.missili = 0;
    // via le antenne o il bunker, il centro non parla più con nessuno: ogni batteria fa da sé
    if (centro_.attivo && (e.ruolo == "mcc_bunker" || (e.ruolo == "mcc_antenne" && fuori_uso(-1, "mcc_antenne")))) {
        centro_.attivo = false;
        centro_.sa = false;
        centro_.assegnata = -1;
    }
}

void DifesaAerea::senza_corrente(ElementoSito& e) {
    e.senza_corrente = true;
    if (e.radar < 0) return;
    radar_[static_cast<std::size_t>(e.radar)]->accendi(false);
    if (e.batteria >= 0)
        if (Batteria& b = batterie_[static_cast<std::size_t>(e.batteria)]; e.radar == b.hpi) {
            radar_[static_cast<std::size_t>(b.hpi)]->insegui(-1);
            b.hpi = -1;
            cambia(b, StatoBatteria::valutazione);   // come un HPI distrutto: l'ICC riassegna a un'altra sezione, se c'è
        }
}

void DifesaAerea::segna_distrutto(const std::string& nome) {
    for (auto& e : elementi_)
        if (e.nome == nome && !e.distrutto) metti_fuori_uso(e);
}

void DifesaAerea::dopo_colpo(const LatoColpo& lato, bool nato_colpita) {
    // In pace la NATO libera le armi quando le cade una bomba (dossier 23 §8.1). Fino alla 0.73.0 bastava una bomba qualunque, anche
    // nella RDT; dalla 0.73.1 solo a ovest del confine, o su un pezzo suo. Di là la sentono al più gli osservatori sul confine: l'allerta
    if (!correzioni_0731_ || !lato.est || nato_colpita) {
        colpita_da_ = std::min(colpita_da_, t_ + allerta_ritardo_s_);
    } else if (lato.dal_confine_m <= SENTITA_DAL_CONFINE_M) {
        if (allerta_fino_ < t_) allerta_da_ = t_ + allerta_ritardo_s_;
        allerta_fino_ = t_ + allerta_ritardo_s_ + allerta_durata_s_;
    }
}

void DifesaAerea::colpo(double x, double y, double z, const std::string& testata, const LatoColpo& lato) {
    ++colpi_;
    bool nato = false;
    for (std::size_t k = 0; k < elementi_.size(); ++k) {
        ElementoSito& e = elementi_[k];
        if (e.distrutto) continue;
        const Vulnerabilita* v = danni_sito_.contro(e.ruolo, testata);
        if (!v) continue;   // i terrapieni non si rompono
        const Istanza& ist = istanze_[e.istanza];
        const double d = std::sqrt((ist.x - x) * (ist.x - x) + (ist.y - y) * (ist.y - y) + (ist.z - z) * (ist.z - z));
        const double u = 0.5 * (scarto(seme_, 5000 + static_cast<std::uint64_t>(colpi_), k) + 1.0);
        if (u < v->p_distruzione(d)) {
            nato = true;
            metti_fuori_uso(e);
            eventi_.push_back({TipoEvento::distrutto_elemento, ist.x, ist.y, ist.z, d, static_cast<int>(k)});
            // l'allarme: una batteria colpita lo dice a tutte, e per un po' non si perde tempo (dossier 04 §4.4, ADW rosso; le durate sono quelle dell'allerta ESM)
            if (allerta_fino_ < t_) allerta_da_ = t_ + allerta_ritardo_s_;
            allerta_fino_ = t_ + allerta_ritardo_s_ + allerta_durata_s_;
        } else if (u < v->p_danno(d)) {
            nato = true;   // colpito, anche se era già danneggiato
            if (!e.danneggiato) {
                e.danneggiato = true;
                eventi_.push_back({TipoEvento::danneggiato_elemento, ist.x, ist.y, ist.z, d, static_cast<int>(k)});
            }
        }
    }
    dopo_colpo(lato, nato);
}

void DifesaAerea::colpo(double x, double y, double z, const std::string& testata, double W_kg, const DanniCorpi& classi, const std::vector<Schermo>& schermi, const LatoColpo& lato) {
    ++colpi_;
    bool nato = false;
    for (std::size_t k = 0; k < elementi_.size(); ++k) {
        ElementoSito& e = elementi_[k];
        if (e.distrutto || !danni_sito_.contro(e.ruolo, testata)) continue;
        const Istanza& ist = istanze_[e.istanza];
        if (!ist.modello) continue;
        const CorpoFisico f = corpo_del_modello(*ist.modello);
        const ClasseCorpo* cl = classi.classe(f);
        if (!cl) continue;
        const double d = std::sqrt((ist.x - x) * (ist.x - x) + (ist.y - y) * (ist.y - y) + (ist.z - z) * (ist.z - z));
        const double u = 0.5 * (scarto(seme_, 5000 + static_cast<std::uint64_t>(colpi_), k) + 1.0);
        const bool riparo = schermato(schermi, x, y, z, ist.x, ist.y, ist.z + 1.5);
        const EsitoCorpo es = DanniCorpi::esito(*cl, f, W_kg, d, (0.8 + 0.4 * u) * (riparo ? 2.0 : 1.0));
        const double sch = cl->schegge ? DanniCorpi::p_schegge(W_kg, d, sagoma_di(f)) * (riparo ? 0.1 : 1.0) : 0.0;
        const double us = 0.5 * (scarto(seme_, 15000 + static_cast<std::uint64_t>(colpi_), k) + 1.0);
        if (es.stato == StatoCorpo::grave || es.stato == StatoCorpo::crollato || us < sch) {
            nato = true;
            metti_fuori_uso(e);
            eventi_.push_back({TipoEvento::distrutto_elemento, ist.x, ist.y, ist.z, d, static_cast<int>(k)});
            if (allerta_fino_ < t_) allerta_da_ = t_ + allerta_ritardo_s_;
            allerta_fino_ = t_ + allerta_ritardo_s_ + allerta_durata_s_;
        } else if (es.stato == StatoCorpo::lieve || us < 2.0 * sch) {
            nato = true;
            if (!e.danneggiato) {
                e.danneggiato = true;
                eventi_.push_back({TipoEvento::danneggiato_elemento, ist.x, ist.y, ist.z, d, static_cast<int>(k)});
            }
        }
    }
    dopo_colpo(lato, nato);
}

void DifesaAerea::colpo(const ScoppioSchegge& s, const DanniCorpi& classi, const std::vector<Schermo>& schermi, const LatoColpo& lato) {
    ++colpi_;
    bool nato = false;
    for (std::size_t k = 0; k < elementi_.size(); ++k) {
        ElementoSito& e = elementi_[k];
        const Sagoma* g = sagome_ ? sagome_->di_ruolo(e.ruolo) : nullptr;
        if (e.distrutto || !g) continue;   // i terrapieni non hanno sagoma: non si rompono
        const Istanza& ist = istanze_[e.istanza];
        if (!ist.modello) continue;
        const CorpoFisico f = corpo_del_modello(*ist.modello);
        const ClasseCorpo* cl = classi.classe(f);
        if (!cl) continue;
        const double d = std::sqrt((ist.x - s.x) * (ist.x - s.x) + (ist.y - s.y) * (ist.y - s.y) + (ist.z - s.z) * (ist.z - s.z));
        const double u = 0.5 * (scarto(seme_, 5000 + static_cast<std::uint64_t>(colpi_), k) + 1.0);
        const bool riparo = schermato(schermi, s.x, s.y, s.z, ist.x, ist.y, ist.z + 1.5);
        const EsitoColpo es = DanniCorpi::valuta(s, *cl, f, ist.x, ist.y, ist.z + 1.5, (0.8 + 0.4 * u) * (riparo ? 2.0 : 1.0), riparo, *sagome_, g, e.componenti, seme_, 0xE1E0000ull + k,
                                                 static_cast<std::uint64_t>(colpi_));
        e.munizioni = e.munizioni || es.componenti.munizioni;
        if (es.fuori_uso()) {
            nato = true;
            metti_fuori_uso(e);
            eventi_.push_back({TipoEvento::distrutto_elemento, ist.x, ist.y, ist.z, d, static_cast<int>(k)});
            if (allerta_fino_ < t_) allerta_da_ = t_ + allerta_ritardo_s_;
            allerta_fino_ = t_ + allerta_ritardo_s_ + allerta_durata_s_;
        } else if (es.toccato()) {
            nato = true;
            if (!e.danneggiato) {
                e.danneggiato = true;
                eventi_.push_back({TipoEvento::danneggiato_elemento, ist.x, ist.y, ist.z, d, static_cast<int>(k)});
            }
        }
    }
    dopo_colpo(lato, nato);
}

void DifesaAerea::cambia(Batteria& b, StatoBatteria s) {
    b.stato = s;
    b.t_stato = t_;
}

bool DifesaAerea::tracciato() const {
    return std::any_of(radar_.begin(), radar_.end(), [](const auto& r) { return r->traccia(1); });
}

void DifesaAerea::ascolta(double t, const BersaglioRadar& p) {
    // una volta al secondo: la formula a una via del dossier 06 §6.1, con la linea di vista sul terreno
    const int secondo = static_cast<int>(t);
    if (secondo == ascolto_secondo_) return;
    ascolto_secondo_ = secondo;
    int sentono = 0;
    for (auto& a : ascolto_) {
        a.sente = false;
        // chi ascolta sente il Relyef, se è acceso, e il radioaltimetro, che emette poco e in giù
        const auto sente = [&](const DatiRelyef& q) {
            const double dx = a.x - p.x, dy = a.y - p.y, dz = a.z - p.z, r = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
            const auto asse = [&](const std::array<double, 3>& e) { return (dx * e[0] + dy * e[1] + dz * e[2]) / r; };
            const double lambda = 0.299792458 / q.f_ghz;
            const double pr = 10.0 * std::log10(q.potenza_w * 1000.0) + q.guadagno(asse(p.avanti), asse(p.destra), asse(p.giu)) + a.guadagno_dbi - q.perdite_db -
                              20.0 * std::log10(4.0 * std::numbers::pi * r / lambda);
            return pr >= a.s_min_dbm && Radar::linea_di_vista(terreno_, a.x, a.y, a.z, p.x, p.y, p.z);
        };
        // il radar meteo: il fascio gira attorno all'asse verticale dell'aereo, a tre kW in RID. Sul lobo laterale si sente più vicino
        const auto sente_meteo = [&] {
            if (!meteo_acceso_ || radar_meteo_.f_ghz <= 0.0) return false;
            const double dx = a.x - p.x, dy = a.y - p.y, dz = a.z - p.z, r = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
            const double c = std::cos(meteo_az_ * GRADI), sn = std::sin(meteo_az_ * GRADI);
            const std::array<double, 3> asse{p.avanti[0] * c + p.destra[0] * sn, p.avanti[1] * c + p.destra[1] * sn, p.avanti[2] * c + p.destra[2] * sn};
            const double lungo = (dx * asse[0] + dy * asse[1] + dz * asse[2]) / r;
            const double giu = (dx * p.giu[0] + dy * p.giu[1] + dz * p.giu[2]) / r;
            const double lambda = 0.299792458 / radar_meteo_.f_ghz;
            const double pr = 10.0 * std::log10(radar_meteo_.potenza_w * (meteo_ridotta_ ? 1.0 / 3.0 : 1.0) * 1000.0) + radar_meteo_.guadagno(lungo, 0.0, giu) + a.guadagno_dbi - radar_meteo_.perdite_db -
                              20.0 * std::log10(4.0 * std::numbers::pi * r / lambda);
            return pr >= a.s_min_dbm && Radar::linea_di_vista(terreno_, a.x, a.y, a.z, p.x, p.y, p.z);
        };
        // 0.80: il radar aria-aria, se emette. Senza, il conto è quello di sempre
        const auto sente_radar = [&] {
            if (!radar_bordo_ || !radar_bordo_->guadagno_dbi) return false;
            const double dx = a.x - p.x, dy = a.y - p.y, dz = a.z - p.z, r = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
            const double lambda = 0.299792458 / radar_bordo_->f_ghz;
            const double pr = 10.0 * std::log10(radar_bordo_->potenza_w * 1000.0) + radar_bordo_->guadagno_dbi(a.x, a.y, a.z) + a.guadagno_dbi - radar_bordo_->perdite_db -
                              20.0 * std::log10(4.0 * std::numbers::pi * r / lambda);
            return pr >= a.s_min_dbm && Radar::linea_di_vista(terreno_, a.x, a.y, a.z, p.x, p.y, p.z);
        };
        // 0.83: il disturbatore che ripete un radar: si sente come ogni altro emettitore, e chi lo sente lo riconosce per quello che è
        const auto sente_disturbo = [&] {
            if (!disturbo_) return false;
            const double dx = a.x - p.x, dy = a.y - p.y, dz = a.z - p.z, r = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
            const double lambda = 0.299792458 / disturbo_->f_ghz;
            const double pr = 10.0 * std::log10(disturbo_->potenza_w * 1000.0) + a.guadagno_dbi - disturbo_->perdite_db - 20.0 * std::log10(4.0 * std::numbers::pi * r / lambda);
            return pr >= a.s_min_dbm && Radar::linea_di_vista(terreno_, a.x, a.y, a.z, p.x, p.y, p.z);
        };
        const bool disturbo = sente_disturbo();
        if (disturbo) {
            a.disturbo_s += 1.0;
            if (a.disturbo_s >= a.identifica_s) a.disturbo_identificato = true;
        }
        const bool radar = sente_radar();
        if (radar) {
            a.radar_s += 1.0;
            if (radar_bordo_->aggancio) a.radar_aggancio_s += 1.0;
            if (a.radar_s >= a.identifica_s) a.radar_identificato = true;
        }
        // che cosa: il primo che si sente, nell'ordine di sempre (le prove lo scrivono)
        const char* che = disturbo ? "il disturbatore" : radar ? "il radar di bordo" : sente_meteo() ? "il radar meteo"
                          : relyef_acceso_ && sente(relyef_)                                ? "il Relyef"
                          : radioalt_acceso_ && radioalt_.f_ghz > 0.0 && sente(radioalt_)   ? "il radioaltimetro"
                          : doppler_acceso_ && doppler_.f_ghz > 0.0 && sente(doppler_)      ? "il Doppler"
                          : rsbn_acceso_ && rsbn_.f_ghz > 0.0 && sente(rsbn_)               ? "l'RSBN"
                          : iff_acceso_ && iff_.f_ghz > 0.0 && sente(iff_)                  ? "l'interrogatore IFF"
                                                                                            : nullptr;
        a.sente = che != nullptr;
        if (a.sente) {
            ++sentono;
            a.sentito_s += 1.0;
            a.ultimo_t = t;
            if (a.sentito_s >= a.identifica_s && !a.identificato) a.identificato = true, a.cosa = che;
            if (a.identificato) {
                if (allerta_fino_ < t) allerta_da_ = t + allerta_ritardo_s_;
                allerta_fino_ = t + allerta_ritardo_s_ + allerta_durata_s_;
            }
        }
    }
    punto_esm_ = sentono >= 2;
}

double DifesaAerea::distanza_batteria(int indice, const BersaglioRadar& p) const {
    for (const auto& e : elementi_)
        if (e.batteria == indice && e.ruolo == "hpi" && !e.distrutto && !e.senza_corrente && e.radar >= 0) {   // 0.104.1: senza corrente non tira
            const Radar& r = *radar_[static_cast<std::size_t>(e.radar)];
            return std::hypot(r.x() - p.x, r.y() - p.y);
        }
    return -1.0;
}

std::string DifesaAerea::nome_batteria(int b) const {
    for (const auto& e : elementi_)
        if (e.batteria == b) return e.posto.empty() ? std::string("batteria della missione") : e.posto;
    return {};
}

void DifesaAerea::osserva(double t, double dt, const BersaglioRadar& p, double lux, double visibilita_m, bool postbruciatore, bool notte, const std::function<bool(double, double, double, double, double, double)>& nube) {
    // Andrews: λ = β · A / r² · exp(−2,996 r / R), e di notte β cala con la soglia di contrasto dell'occhio (dossier 07 §5.3). Si accumula, e si vede quando passa una soglia estratta
    occhi_.resize(batterie_.size());
    bool visto_ora = false;
    const double soglia_c = lux >= 400.0 ? 0.02 : 0.02 * std::pow(std::max(lux, 1e-5) / 400.0, -0.215);
    for (int b = 0; b < static_cast<int>(batterie_.size()); ++b) {
        Occhi& o = occhi_[static_cast<std::size_t>(b)];
        const Istanza* qui = nullptr;
        for (const auto& e : elementi_)
            if (e.batteria == b && !e.distrutto) {
                qui = &istanze_[e.istanza];
                break;
            }
        if (!qui) continue;
        const double dx = p.x - qui->x, dy = p.y - qui->y, dz = p.z - qui->z - 2.0, r = std::sqrt(dx * dx + dy * dy + dz * dz);
        const bool vista_libera = r < 60000.0 && Radar::linea_di_vista(terreno_, qui->x, qui->y, qui->z + 2.0, p.x, p.y, p.z) && !nube(qui->x, qui->y, qui->z + 2.0, p.x, p.y, p.z);
        if (vista_libera) {
            const double seno = std::abs(dz) / std::max(r, 1.0);
            double area = vista_frontale_m2_ * std::sqrt(std::max(1.0 - seno * seno, 0.0)) + vista_pianta_m2_ * seno;
            area += vista_scia_m2_;
            if (notte) area += vista_luci_m2_;
            if (notte && vista_vampata_m2_ > 0.0) area += vista_vampata_m2_;   // la vampata del cannone e i traccianti (0.79)
            if (postbruciatore && notte) area += vista_postbruciatore_m2_;   // la fiamma non chiede contrasto: si vede a decine di km (dossier 07 §5.3)
            const double beta = (t >= allerta_da_ && t < allerta_fino_ ? vista_beta_allerta_ : vista_beta_) * 0.02 / soglia_c;
            o.accumulato += beta * area / std::max(r * r, 100.0) * std::exp(-2.996 * r / std::max(visibilita_m, 100.0)) * dt;
        }
        if (o.soglia < 0.0) o.soglia = -std::log(std::max(0.5 * (scarto(seme_, 7000 + static_cast<std::uint64_t>(b), o.volte) + 1.0), 1e-6));
        if (vista_libera && o.accumulato > o.soglia) {
            o.t_visto = t;
            if (notte && vista_vampata_m2_ > 0.0)
                if (const std::string chi = nome_batteria(b); std::find(chi_vampata_.begin(), chi_vampata_.end(), chi) == chi_vampata_.end()) chi_vampata_.push_back(chi);
            if (!avvistato_) {
                chi_ha_visto_ = nome_batteria(b);
                if (allerta_fino_ < t) allerta_da_ = t + allerta_ritardo_s_;
                allerta_fino_ = t + allerta_ritardo_s_ + allerta_durata_s_;
            }
            ++o.volte;
            o.accumulato = 0.0;
            o.soglia = -1.0;
        }
        if (t - o.t_visto < vista_tiene_s_) visto_ora = true;
    }
    avvistato_ = visto_ora;
}

void DifesaAerea::osserva_missile(double t, double dt, double x, double y, double z, bool fiamma, double lux, double visibilita_m, bool notte,
                                  const std::function<bool(double, double, double, double, double, double)>& nube) {
    // Andrews come per il Prizrak (dossier 07 §5.3). L'area: di giorno il fumo della scia, 30 m² (STIMA [B]: una scia bianca di qualche metro di
    // diametro, in vista di traverso); col motore acceso di notte la fiamma, come il postbruciatore (non chiede contrasto)
    accumulo_missile_.resize(batterie_.size(), 0.0);
    soglia_missile_.resize(batterie_.size(), -1.0);
    const double soglia_c = lux >= 400.0 ? 0.02 : 0.02 * std::pow(std::max(lux, 1e-5) / 400.0, -0.215);
    const double area = (fiamma && notte ? vista_postbruciatore_m2_ : 0.0) + (lux >= 1.0 ? 30.0 : 0.0);
    if (area <= 0.0) return;
    for (int b = 0; b < static_cast<int>(batterie_.size()); ++b) {
        const Istanza* qui = nullptr;
        for (const auto& e : elementi_)
            if (e.batteria == b && !e.distrutto) {
                qui = &istanze_[e.istanza];
                break;
            }
        if (!qui) continue;
        const auto k = static_cast<std::size_t>(b);
        const double dx = x - qui->x, dy = y - qui->y, dz = z - qui->z - 2.0, r = std::sqrt(dx * dx + dy * dy + dz * dz);
        // oltre 60 km non si guarda (STIMA: a quella distanza Andrews dà già una probabilità trascurabile per 30 m²)
        if (r > 60000.0 || !Radar::linea_di_vista(terreno_, qui->x, qui->y, qui->z + 2.0, x, y, z) || nube(qui->x, qui->y, qui->z + 2.0, x, y, z)) continue;
        accumulo_missile_[k] += vista_beta_ * 0.02 / soglia_c * area / std::max(r * r, 100.0) * std::exp(-2.996 * r / std::max(visibilita_m, 100.0)) * dt;
        if (soglia_missile_[k] < 0.0) soglia_missile_[k] = -std::log(std::max(0.5 * (scarto(seme_, 7700 + static_cast<std::uint64_t>(b), static_cast<std::uint64_t>(missili_visti_)) + 1.0), 1e-6));
        if (accumulo_missile_[k] > soglia_missile_[k]) {
            ++missili_visti_;
            accumulo_missile_[k] = 0.0;
            soglia_missile_[k] = -1.0;
            if (!avvistato_) chi_ha_visto_ = nome_batteria(b);
            if (allerta_fino_ < t) allerta_da_ = t + allerta_ritardo_s_;
            allerta_fino_ = t + allerta_ritardo_s_ + allerta_durata_s_;
        }
    }
}

void DifesaAerea::accendi_radar(int indice, bool si) {
    if (indice < 0 || indice >= static_cast<int>(radar_.size())) return;
    for (const auto& e : elementi_)
        if (e.radar == indice && (e.distrutto || e.senza_corrente)) return;   // fuori uso resta spento; senza corrente anche (0.104.1)
    radar_[static_cast<std::size_t>(indice)]->accendi(si);
}

void DifesaAerea::osserva_colonne(double t, double dt, const std::vector<OcchiColonna>& chi, const BersaglioRadar& p, double lux, double visibilita_m, bool postbruciatore, bool notte,
                                  const std::function<bool(double, double, double, double, double, double)>& nube) {
    // Andrews come per le batterie. Una colonna guarda la strada e ha meno occhi al cielo: un terzo del β (STIMA [B]); e il messaggio passa dal comando: 60 s in più
    accumulo_colonne_.resize(chi.size(), 0.0);
    soglia_colonne_.resize(chi.size(), -1.0);
    const double soglia_c = lux >= 400.0 ? 0.02 : 0.02 * std::pow(std::max(lux, 1e-5) / 400.0, -0.215);
    for (std::size_t k = 0; k < chi.size(); ++k) {
        const auto& c = chi[k];
        const double dx = p.x - c.x, dy = p.y - c.y, dz = p.z - c.z - 2.0, r = std::sqrt(dx * dx + dy * dy + dz * dz);
        if (r > 30000.0 || !Radar::linea_di_vista(terreno_, c.x, c.y, c.z + 2.0, p.x, p.y, p.z) || nube(c.x, c.y, c.z + 2.0, p.x, p.y, p.z)) continue;
        const double seno = std::abs(dz) / std::max(r, 1.0);
        double area = vista_frontale_m2_ * std::sqrt(std::max(1.0 - seno * seno, 0.0)) + vista_pianta_m2_ * seno + vista_scia_m2_;
        if (notte) area += vista_luci_m2_;
        if (notte && vista_vampata_m2_ > 0.0) area += vista_vampata_m2_;   // la vampata del cannone e i traccianti (0.79)
        if (postbruciatore && notte) area += vista_postbruciatore_m2_;
        accumulo_colonne_[k] += vista_beta_ / 3.0 * 0.02 / soglia_c * area / std::max(r * r, 100.0) * std::exp(-2.996 * r / std::max(visibilita_m, 100.0)) * dt;
        if (soglia_colonne_[k] < 0.0) soglia_colonne_[k] = -std::log(std::max(0.5 * (scarto(seme_, 9000 + k, static_cast<std::uint64_t>(visti_colonne_)) + 1.0), 1e-6));
        if (accumulo_colonne_[k] > soglia_colonne_[k]) {
            ++visti_colonne_;
            accumulo_colonne_[k] = 0.0;
            soglia_colonne_[k] = -1.0;
            colonna_ha_visto_ = true;
            if (notte && vista_vampata_m2_ > 0.0 && std::find(chi_vampata_.begin(), chi_vampata_.end(), c.nome) == chi_vampata_.end()) chi_vampata_.push_back(c.nome);
            if (!avvistato_) chi_ha_visto_ = c.nome;
            if (allerta_fino_ < t) allerta_da_ = t + allerta_ritardo_s_ + 60.0;
            allerta_fino_ = t + allerta_ritardo_s_ + 60.0 + allerta_durata_s_;
        }
    }
}

int DifesaAerea::senti_raffica(double t, double x, double y, double z, double portata_m, const std::vector<OcchiColonna>& colonne) {
    // 08 §6.1: il rumore a 3–5 km (STIMA) per siti e colonne. Niente Andrews: entro la portata si sente, oltre no; le colline non contano (STIMA).
    // La batteria si mette in allerta coi suoi tempi; la colonna passa dal comando, 60 s in più, come per la vista
    int quanti = 0;
    const auto nota = [this](const std::string& chi) {
        if (std::find(chi_sentito_.begin(), chi_sentito_.end(), chi) == chi_sentito_.end()) chi_sentito_.push_back(chi);
    };
    for (int b = 0; b < static_cast<int>(batterie_.size()); ++b) {
        const Istanza* qui = nullptr;
        for (const auto& e : elementi_)
            if (e.batteria == b && !e.distrutto) {
                qui = &istanze_[e.istanza];
                break;
            }
        if (!qui) continue;
        const double dx = x - qui->x, dy = y - qui->y, dz = z - qui->z;
        if (dx * dx + dy * dy + dz * dz > portata_m * portata_m) continue;
        ++quanti;
        nota(nome_batteria(b));
        if (allerta_fino_ < t) allerta_da_ = t + allerta_ritardo_s_;
        allerta_fino_ = t + allerta_ritardo_s_ + allerta_durata_s_;
    }
    for (const auto& c : colonne) {
        const double dx = x - c.x, dy = y - c.y, dz = z - c.z;
        if (dx * dx + dy * dy + dz * dz > portata_m * portata_m) continue;
        ++quanti;
        nota(c.nome);
        if (allerta_fino_ < t) allerta_da_ = t + allerta_ritardo_s_ + 60.0;
        allerta_fino_ = t + allerta_ritardo_s_ + 60.0 + allerta_durata_s_;
    }
    return quanti;
}

BersaglioRadar DifesaAerea::dove_mira(int id, const BersaglioRadar& p) const {
    BersaglioRadar q = p;
    if (id < 0)
        for (const auto& r : radar_)
            if (const TracciaRadar* k = correzioni_0731_ && !r->acceso() ? nullptr : r->traccia_di(id)) {
                q.x = k->x, q.y = k->y;
                break;
            }
    return q;
}

void DifesaAerea::aggiorna_centro(double t, const BersaglioRadar& p) {
    // i radar di scoperta riportano al centro; con le tracce di tutti sa che c'è qualcuno dopo il ritardo, e dopo l'altro ritardo l'ordine arriva a una batteria sola: la più vicina che può
    bool vede = false;
    centro_.mirato = 0;
    for (const auto& e : elementi_)
        if (e.radar >= 0 && (e.ruolo == "par" || e.ruolo == "cwar" || e.ruolo == "tps43e")) {
            const Radar& r = *radar_[static_cast<std::size_t>(e.radar)];
            if (rete_) {
                // 0.102: per il centro una traccia senza risposta che ha correlato con un piano è un amico, non un problema; quelle già colpite neppure
                if (correzioni_0731_ && !r.acceso()) continue;
                const int id = r.senza_risposta_vicina([this](int k) {
                    if (std::find(rete_colpiti_.begin(), rete_colpiti_.end(), k) != rete_colpiti_.end()) return true;
                    const auto it = voci_rete_.find(k);
                    return it != voci_rete_.end() && it->second.al_centro;
                });
                if (id == 0) continue;
                vede = true;
                if (centro_.mirato == 0) centro_.mirato = id;
                continue;
            }
            if (!r.traccia_senza_risposta() || (correzioni_0731_ && !r.acceso())) continue;   // rotto, tiene le tracce di quando vedeva: non le dice più a nessuno (0.73.1)
            vede = true;
            if (centro_.mirato == 0) centro_.mirato = r.senza_risposta_vicina();
        }
    // l'E-3 passa la sua traccia al CRC (Link 11, dossier 04 §3.1 e §6.4): quella del Prizrak, che all'IFF non risponde
    for (const Radar* r : radar_aerei_)
        if (r->acceso() && r->traccia(p.id) && !(rete_ && identita_al_centro(p.id) == IdentitaRete::amico)) {   // 0.102: se il centro lo ha preso per un amico, non è un problema
            vede = true;
            if (centro_.mirato == 0) centro_.mirato = p.id;
        }
    BersaglioRadar q = dove_mira(centro_.mirato, p);
    // 0.102: la traccia d'un altro aereo sta dov'è lui, non dov'è il Prizrak
    if (rete_ && rete_e_aereo(centro_.mirato, p.id))
        if (const BersaglioRadar* altro = nel_cielo(centro_.mirato)) q = *altro;
    // il punto dei due ascoltatori arriva per la sua strada, col suo ritardo (allerta_esm)
    const bool punto = (punto_esm_ || avvistato_) && t >= allerta_da_ && t < allerta_fino_;
    if (vede || punto) {
        centro_.t_ultima = t;
        if (centro_.t_prima < 0.0) centro_.t_prima = punto ? t - centro_.ritardo_traccia_s : t;
    }
    if (centro_.t_prima >= 0.0 && t - centro_.t_ultima > centro_.perdita_s) {
        centro_.t_prima = -1.0;
        centro_.sa = false;
        centro_.assegnata = -1;
    }
    centro_.sa = centro_.t_prima >= 0.0 && t - centro_.t_prima >= centro_.ritardo_traccia_s;
    if (!centro_.sa) return;
    const auto a_tiro = [&](int i) {
        const double d = distanza_batteria(i, q);
        // 0.102: a una batteria senza collegamento l'ordine non arriva
        return d >= 0.0 && d <= ingaggio_max_m_ && (!rete_ || batterie_[static_cast<std::size_t>(i)].collegata);
    };
    if (centro_.assegnata >= 0 && a_tiro(centro_.assegnata)) return;
    centro_.assegnata = -1;
    double meglio = 1e18;
    for (int i = 0; i < static_cast<int>(batterie_.size()); ++i)
        if (a_tiro(i) && distanza_batteria(i, q) < meglio) {
            meglio = distanza_batteria(i, q);
            centro_.assegnata = i;
        }
    if (centro_.assegnata >= 0) centro_.t_ordine = t + (punto ? 0.0 : centro_.ritardo_batteria_s);
}

void DifesaAerea::catena(int indice, double t, const BersaglioRadar& p) {
    Batteria& b = batterie_[static_cast<std::size_t>(indice)];
    // catena d'ingaggio dell'I-HAWK (dossier 04 §2.3): PAR e CWAR scoprono, l'ICC valuta, l'HPI acquisisce e aggancia
    bool scoperto = false;
    int hpi_libero = -1, scelta = 0;   // quale traccia guarda: chi non risponde, il più vicino a un radar. Può non esserci nessuno dietro
    for (const auto& e : elementi_) {
        if (e.radar < 0 || e.batteria != indice) continue;
        const Radar& r = *radar_[static_cast<std::size_t>(e.radar)];
        if (rete_) {
            // 0.102: chi risponde all'IFF della batteria non è un problema, e neppure chi il centro le ha detto amico (finché è collegata)
            if ((e.ruolo == "par" || e.ruolo == "cwar") && (!correzioni_0731_ || r.acceso()))
                if (const int id = r.senza_risposta_vicina([this, indice](int k) { return rete_salta(indice, k); }); id != 0) {
                    scoperto = true;
                    if (scelta == 0) scelta = id;
                }
        } else if ((e.ruolo == "par" || e.ruolo == "cwar") && r.traccia_senza_risposta() && (!correzioni_0731_ || r.acceso())) {   // chi risponde all'IFF non è un problema; un radar rotto non scopre (0.73.1)
            scoperto = true;
            if (scelta == 0) scelta = r.senza_risposta_vicina();
        }
        if (e.ruolo == "hpi" && hpi_libero < 0 && !e.distrutto && !e.senza_corrente) hpi_libero = e.radar;   // 0.104.1: senza corrente non è libero
    }
    // l'illuminatore ha agganciato solo se guarda proprio lui: su un eco falso non si aggancia niente
    // 0.82 (B10): se all'acquisizione ha preso l'eco d'un altro aereo vicino, per la batteria è «agganciato» lo stesso: non sa di avere sbagliato
    if (b.sbagliata != 0 && (b.hpi < 0 || !nel_cielo(b.sbagliata))) b.sbagliata = 0;
    int mirato = b.sbagliata != 0 ? b.sbagliata : p.id;
    // 0.102: l'illuminatore si aggancia anche su un altro aereo, se è lui che la batteria ha scelto (un'eco falsa, un missile, una nube: no)
    int voluto = 0;
    if (rete_ && b.sbagliata == 0 && b.hpi >= 0)
        if (const int q = radar_[static_cast<std::size_t>(b.hpi)]->inseguito(); rete_e_aereo(q, p.id) && nel_cielo(q)) mirato = voluto = q;
    const bool sola = rete_ && !b.collegata;   // in autonomo: nessun ordine dal centro, e nessuna notizia di ciò che il centro ha dato ad altri
    const bool hpi_traccia = b.hpi >= 0 && radar_[static_cast<std::size_t>(b.hpi)]->inseguito() == mirato && radar_[static_cast<std::size_t>(b.hpi)]->traccia(mirato) &&
                             (!cm_ || mirato != p.id || cm_->tiene(radar_[static_cast<std::size_t>(b.hpi)].get(), "mim23b"));
    // due ascoltatori danno il punto: la batteria lo sa anche senza scoperta, e punta l'HPI di là. Agganciarlo resta affare del radar. Vale per la batteria della missione: non c'è ancora chi lo smisti alle altre
    // l'ordine del centro: la batteria sa dov'è senza averlo scoperto, e punta l'HPI di là. Agganciarlo resta affare del radar. Senza centro, il punto dei due ascoltatori va alla batteria della missione
    const bool punto = sola && centro_.attivo ? false : centro_.attivo ? (centro_.assegnata == indice && t >= centro_.t_ordine) : (indice == 0 && (punto_esm_ || avvistato_) && t >= allerta_da_ && t < allerta_fino_);
    // l'ordine è andato a un'altra: questa non spreca missili, salvo che sia sotto attacco o abbia un missile in volo da guidare
    const bool a_un_altra = centro_.attivo && centro_.assegnata >= 0 && centro_.assegnata != indice && !sola;
    const bool autodifesa = distanza_batteria(indice, p) >= 0.0 && distanza_batteria(indice, p) < centro_.autodifesa_m;
    if (a_un_altra && !autodifesa) {
        const bool guida = std::any_of(missili_.begin(), missili_.end(), [&](const MissileHawk& m) { return m.lanciatore >= 0 && elementi_[static_cast<std::size_t>(m.lanciatore)].batteria == indice; });
        if (!guida && b.stato != StatoBatteria::riposo) {
            if (b.hpi >= 0) radar_[static_cast<std::size_t>(b.hpi)]->insegui(-1);
            b.hpi = -1;
            cambia(b, StatoBatteria::riposo);
        }
        if (!guida) return;
    }
    if (scoperto || hpi_traccia || punto) b.t_ultima_traccia = t;
    const double nello_stato = t - b.t_stato;
    const double valutazione_s = in_allerta() ? std::min(valutazione_s_, allerta_valutazione_s_) : valutazione_s_;
    const double lancio_dopo_s = in_allerta() ? std::min(lancio_dopo_s_, allerta_lancio_s_) : lancio_dopo_s_;
    auto rinuncia = [&] {
        if (b.hpi >= 0) radar_[static_cast<std::size_t>(b.hpi)]->insegui(-1);
        b.hpi = -1;
        b.sbagliata = 0;
        cambia(b, StatoBatteria::riposo);
    };
    // oltre questa distanza non si assegna un illuminatore, e quello assegnato molla: il missile non ci arriverebbe
    if (scelta == 0) scelta = centro_.attivo && centro_.assegnata == indice && centro_.mirato != 0 ? centro_.mirato : p.id;
    const int mira_id = b.hpi >= 0 ? radar_[static_cast<std::size_t>(b.hpi)]->inseguito() : scelta;
    BersaglioRadar mira = dove_mira(mira_id, p);
    if (rete_ && rete_e_aereo(mira_id, p.id))   // 0.102: la traccia d'un altro aereo sta dov'è lui
        if (const BersaglioRadar* altro = nel_cielo(mira_id)) mira = *altro;
    // 0.102: l'identità è arrivata dopo, o l'aereo è già stato colpito: la batteria lo molla (un missile in volo resta senza illuminatore)
    if (voluto != 0 && rete_salta(indice, voluto)) {
        fatti_rete_.push_back({FattoRete::Tipo::cessato, t, indice, voluto, "identificato come amico dal centro, o già colpito"});
        rinuncia();
        return;
    }
    const auto a_tiro = [&](int r) { return std::hypot(radar_[static_cast<std::size_t>(r)]->x() - mira.x, radar_[static_cast<std::size_t>(r)]->y() - mira.y) <= ingaggio_max_m_; };
    if (b.hpi >= 0 && !a_tiro(b.hpi)) {
        rinuncia();
        return;
    }
    switch (b.stato) {
        case StatoBatteria::riposo:
        case StatoBatteria::scoperta:
            if ((scoperto || punto) && !fuori_uso(indice, "bcc")) {   // senza BCC non c'è chi valuta
                b.valutata = scelta;
                cambia(b, StatoBatteria::valutazione);
            }
            break;
        case StatoBatteria::valutazione:
            if (t - b.t_ultima_traccia > perdita_s_ || fuori_uso(indice, "bcc")) rinuncia();
            else if (scelta != b.valutata) {
                b.valutata = scelta;
                cambia(b, StatoBatteria::valutazione);
            } else if (nello_stato >= valutazione_s && hpi_libero >= 0 && a_tiro(hpi_libero)) {
                b.hpi = hpi_libero;
                // 0.82 (B10): un altro aereo dentro la stessa direzione, più vicino della soglia: l'onda continua non li separa in distanza
                b.sbagliata = 0;
                ++b.tentativi;
                if (scelta == p.id && p_eco_sbagliata_ > 0.0 && cielo_) {
                    const BersaglioRadar* altro = nullptr;
                    double meglio = eco_vicina_m_;
                    for (const BersaglioRadar& q : *cielo_) {
                        const double d = std::sqrt((q.x - p.x) * (q.x - p.x) + (q.y - p.y) * (q.y - p.y) + (q.z - p.z) * (q.z - p.z));
                        if (q.id != p.id && q.id > 0 && d <= meglio) meglio = d, altro = &q;
                    }
                    if (altro && 0.5 * (scarto(seme_, 0xB100 + static_cast<std::uint64_t>(indice), static_cast<std::uint64_t>(b.tentativi)) + 1.0) < p_eco_sbagliata_) b.sbagliata = altro->id;
                }
                radar_[static_cast<std::size_t>(b.hpi)]->insegui(b.sbagliata != 0 ? b.sbagliata : scelta);
                cambia(b, StatoBatteria::acquisizione);
            }
            break;
        case StatoBatteria::acquisizione:
            if (hpi_traccia) cambia(b, StatoBatteria::aggancio);
            else if (nello_stato > acquisizione_max_s_) {
                if (t - b.t_ultima_traccia > perdita_s_) rinuncia();
                else if (scelta != b.valutata) {   // dietro la traccia non c'era nessuno: un'altra si guarda da capo, con l'illuminatore libero
                    radar_[static_cast<std::size_t>(b.hpi)]->insegui(-1);
                    b.hpi = -1;
                    b.valutata = scelta;
                    cambia(b, StatoBatteria::valutazione);
                } else cambia(b, StatoBatteria::acquisizione);   // ritenta
            }
            break;
        case StatoBatteria::aggancio:
        case StatoBatteria::lancio:
            if (!hpi_traccia) cambia(b, StatoBatteria::acquisizione);
            else if (b.stato == StatoBatteria::aggancio && nello_stato >= lancio_dopo_s) cambia(b, StatoBatteria::lancio);
            break;
    }
    // pronta al lancio: un MIM-23B alla volta per batteria, dai lanciatori della sezione, il successivo quando il precedente è finito e passato l'intervallo dello scenario
    const bool in_volo = std::any_of(missili_.begin(), missili_.end(), [&](const MissileHawk& m) { return m.lanciatore >= 0 && elementi_[static_cast<std::size_t>(m.lanciatore)].batteria == indice; });
    if (voluto != 0) {
        // 0.102: contro un altro aereo decide lo stato delle armi con la sua identità: FREE su chi non è identificato come amico, dentro la zona
        // d'ingaggio; in TIGHT e in HOLD lo si segue e basta
        const BersaglioRadar* q = nel_cielo(voluto);
        if (hawk_ && q && b.stato == StatoBatteria::lancio && b.hpi >= 0 && !in_volo && t - b.t_ultimo_lancio >= intervallo_lanci_s_ && libera_su(indice, voluto, q->x, q->y))
            lancia(indice, t, *q, voluto, true);
        return;
    }
    if (hawk_ && (rete_ ? libera_rete(indice, p.x, p.y) : libera(indice, p.x, p.y)) && b.stato == StatoBatteria::lancio && b.hpi >= 0 && !in_volo && t - b.t_ultimo_lancio >= intervallo_lanci_s_) {
        const BersaglioRadar* altro = b.sbagliata != 0 ? nel_cielo(b.sbagliata) : nullptr;
        lancia(indice, t, altro ? *altro : p, altro ? b.sbagliata : 0);
    }
}

void DifesaAerea::passo(double t, double dt, const BersaglioRadar& p, const FirmaRadar& firma, double prua_prizrak,
                        double rollio_prizrak, const std::vector<BersaglioRadar>* tutti) {
    t_ = t;
    cielo_ = tutti;
    // 0.104.1 (regola d93_01041, D93): un generatore fuori uso (da una bomba di questa sortita o di una di prima) lascia senza corrente ciò che alimenta
    if (d93_01041_)
        for (auto& e : elementi_)
            if (e.alimentato_da >= 0 && !e.senza_corrente && elementi_[static_cast<std::size_t>(e.alimentato_da)].distrutto) senza_corrente(e);
    if (!ascolto_.empty()) ascolta(t, p);
    if (tutti) {
        for (auto& r : radar_) r->passo(t, dt, *tutti, firma, terreno_, seme_);
    } else {
        const std::vector<BersaglioRadar> bersagli{p};
        for (auto& r : radar_) r->passo(t, dt, bersagli, firma, terreno_, seme_);
    }

    prizrak_id_ = p.id;
    if (rete_) aggiorna_rete(t);   // 0.102: chi è collegato al centro in questo passo
    if (centro_.attivo) aggiorna_centro(t, p);
    for (int i = 0; i < static_cast<int>(batterie_.size()); ++i) catena(i, t, p);

    // missili in volo: guidati finché il loro HPI illumina il Prizrak; la spoletta guarda il Prizrak
    Riferimento bersaglio{true, p.x, p.y, p.z, p.vx, p.vy, p.vz};
    for (auto& m : missili_) {
        if (m.bersaglio != 0) {
            // 0.82 (B10): guidato sull'eco sbagliata. Segue quell'aereo finché l'HPI lo illumina, e la spoletta sente quello che incontra
            const BersaglioRadar* q = nel_cielo(m.bersaglio);
            Riferimento altro{q != nullptr, q ? q->x : 0.0, q ? q->y : 0.0, q ? q->z : 0.0, q ? q->vx : 0.0, q ? q->vy : 0.0, q ? q->vz : 0.0};
            Riferimento rif = altro;
            rif.valido = q && m.hpi >= 0 && radar_[static_cast<std::size_t>(m.hpi)]->emette_su(m.bersaglio);
            if (ambito_) Balistica::avanza(m.o, dt, rif, altro, *ambito_);
            else Balistica::avanza(m.o, dt, rif, altro, terreno_);
            if (m.o.esito == EsitoOrdigno::esploso_prossimita) {
                eventi_.push_back({TipoEvento::scoppio, m.o.ex, m.o.ey, m.o.ez, 1e9, -1});
                eventi_.push_back({m.voluto ? TipoEvento::colpito_ingaggiato : TipoEvento::colpito_altro, m.o.ex, m.o.ey, m.o.ez, m.o.distanza_minima, m.bersaglio});
                if (m.voluto) rete_colpiti_.push_back(m.bersaglio);   // 0.102: colpito: non è più un bersaglio per nessuno
            } else if (m.o.esito == EsitoOrdigno::esploso_impatto) {
                eventi_.push_back({TipoEvento::scoppio, m.o.ex, m.o.ey, m.o.ez, 1e9, -1});
            }
            continue;
        }
        Riferimento rif = bersaglio;
        rif.valido = m.hpi >= 0 && radar_[static_cast<std::size_t>(m.hpi)]->emette_su(p.id) && (!cm_ || cm_->tiene(radar_[static_cast<std::size_t>(m.hpi)].get(), "mim23b"));
        if (ambito_) Balistica::avanza(m.o, dt, rif, bersaglio, *ambito_);
        else Balistica::avanza(m.o, dt, rif, bersaglio, terreno_);
        if (m.o.esito == EsitoOrdigno::esploso_prossimita) {
            // esito sul Prizrak (data/danni/prizrak.toml), con un'estrazione deterministica per missile
            const double d = m.o.distanza_minima;
            eventi_.push_back({TipoEvento::scoppio, m.o.ex, m.o.ey, m.o.ez, d, -1});
            if (const Sagoma* g = sagome_ ? sagome_->trova("prizrak") : nullptr) {
                // dal nodo 74: le schegge della testata sulla sagoma del Prizrak, con la fascia piegata dalla velocità relativa
                ScoppioSchegge s;
                s.x = m.o.ex, s.y = m.o.ey, s.z = m.o.ez;
                s.asse = {m.o.vx - p.vx, m.o.vy - p.vy, m.o.vz - p.vz};
                s.v_asse = std::sqrt(s.asse[0] * s.asse[0] + s.asse[1] * s.asse[1] + s.asse[2] * s.asse[2]);
                s.rho = isa(m.o.ez).rho;
                s.testata = Testata::di(*m.o.d);
                const ColpiSchegge c = schegge_su(s, *g, p.x, p.y, p.z, g->area_m2, false);
                EsitoComponenti es = sagome_->applica(*g, c, stati_prizrak_, seme_, 9000 + static_cast<std::uint64_t>(m.o.id), 1);
                // le barre continue tagliano la struttura dentro il loro anello (16 §2.12): STIMA, 0,8
                if (s.testata.raggio_barre_m > 0.0 && d <= s.testata.raggio_barre_m && 0.5 * (scarto(seme_, 9000 + static_cast<std::uint64_t>(m.o.id), 2) + 1.0) < 0.8) es.distrutto = true;
                if (es.distrutto) {
                    eventi_.push_back({TipoEvento::abbattuto, p.x, p.y, p.z, d, -1});
                } else if (es.totale > 0) {
                    colpi_prizrak_.push_back(es);
                    eventi_.push_back({TipoEvento::danneggiato, p.x, p.y, p.z, d, static_cast<int>(colpi_prizrak_.size()) - 1});
                }
            } else if (const Vulnerabilita* v = danni_prizrak_.contro("", m.o.d->testata)) {
                const double u = 0.5 * (scarto(seme_, 9000 + static_cast<std::uint64_t>(m.o.id), 1) + 1.0);
                if (u < v->p_distruzione(d)) eventi_.push_back({TipoEvento::abbattuto, p.x, p.y, p.z, d, -1});
                else if (u < v->p_danno(d)) eventi_.push_back({TipoEvento::danneggiato, p.x, p.y, p.z, d, -1});
            }
        } else if (m.o.esito == EsitoOrdigno::esploso_impatto) {
            eventi_.push_back({TipoEvento::scoppio, m.o.ex, m.o.ey, m.o.ez, m.o.distanza_minima, -1});
        }
    }
    // l'intervallo per il prossimo lancio conta dalla fine del missile (valutazione del colpo)
    for (const auto& m : missili_)
        if (m.o.esito != EsitoOrdigno::in_volo && m.lanciatore >= 0)
            if (const int k = elementi_[static_cast<std::size_t>(m.lanciatore)].batteria; k >= 0) batterie_[static_cast<std::size_t>(k)].t_ultimo_lancio = t;
    std::erase_if(missili_, [](const MissileHawk& m) { return m.o.esito != EsitoOrdigno::in_volo; });

    // l'HPI si brandeggia verso il bersaglio che illumina, i lanciatori della sua sezione lo seguono (parti mobili)
    for (const auto& e : elementi_) {
        if (e.distrutto || e.radar < 0 || e.ruolo != "hpi") continue;
        Istanza& ist = istanze_[e.istanza];
        if (radar_[static_cast<std::size_t>(e.radar)]->emette_su(p.id) && !ist.angoli.empty()) {
            const double rilev = std::atan2(p.x - ist.x, p.y - ist.y) / GRADI;
            ist.angoli[0] = std::remainder(rilev - ist.prua, 360.0);
        }
    }
    for (const auto& e : elementi_) {
        if (e.distrutto || e.ruolo != "lanciatore" || e.sezione < 0) continue;
        const int r = elementi_[static_cast<std::size_t>(e.sezione)].radar;
        Istanza& ist = istanze_[e.istanza];
        if (r < 0 || !radar_[static_cast<std::size_t>(r)]->emette_su(p.id) || ist.angoli.size() < 2) continue;
        const double rilev = std::atan2(p.x - ist.x, p.y - ist.y) / GRADI;
        ist.angoli[0] = std::remainder(rilev - ist.prua, 360.0);
        ist.angoli[1] = std::clamp(std::atan2(p.z - ist.z, std::hypot(p.x - ist.x, p.y - ist.y)) / GRADI + 5.0, 10.0, 65.0);
    }

    // Beryoza: radar in banda, lobo principale sul Prizrak (o lobi laterali se forti), linea di vista
    contatti_.clear();
    // quelli del sito e quelli che volano (nodo 53): la stessa fisica
    std::vector<const Radar*> tutti_i_radar;
    for (const auto& q : radar_) tutti_i_radar.push_back(q.get());
    for (const Radar* q : radar_mobili_) tutti_i_radar.push_back(q);
    for (const Radar* q : radar_aerei_) tutti_i_radar.push_back(q);   // l'E-3: in banda S, la Beryoza non lo sente (dossier 02 §4.1)
    for (std::size_t i = 0; i < tutti_i_radar.size(); ++i) {
        const Radar& r = *tutti_i_radar[i];
        const DatiRadar& d = r.dati();
        if (!r.acceso() || d.f_ghz < beryoza_.f_min_ghz || d.f_ghz > beryoza_.f_max_ghz) continue;
        const double dx = r.x() - p.x, dy = r.y() - p.y, dz = r.z() - p.z;
        const double dist = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
        const double el = std::asin(dz / dist) / GRADI;
        if (el > beryoza_.el_max_deg + std::abs(rollio_prizrak) || el < beryoza_.el_min_deg - std::abs(rollio_prizrak)) continue;
        if (!Radar::linea_di_vista(terreno_, r.x(), r.y(), r.z(), p.x, p.y, p.z)) continue;
        bool principale;
        if (d.tipo == TipoRadar::inseguimento) {
            principale = r.emette_su(p.id);
            if (!principale) continue;   // l'illuminatore spento o puntato altrove non si sente
        } else {
            const double verso_p = std::fmod(std::atan2(p.x - r.x(), p.y - r.y()) / GRADI + 360.0, 360.0);
            const double dietro = std::fmod(r.antenna() - verso_p + 360.0, 360.0);   // quanto il fascio è già passato
            principale = dietro < 360.0 * d.giri_min / 60.0 * LAMPO_S + d.fascio_az / 2.0 || dietro > 360.0 - d.fascio_az / 2.0;
        }
        const double lambda = 0.299792458 / d.f_ghz;
        // potenza ricevuta (dossier 06 §6.1): Pt + Gt + Gr − perdite + 20·log10(λ / 4πR), più i lobi laterali se il
        // fascio non è su di noi; soglia diversa per l'onda continua
        const double pr = 10.0 * std::log10(d.potenza_picco_kw * 1e6) + d.guadagno_dbi + beryoza_.guadagno_dbi - beryoza_.perdite_db +
                          20.0 * std::log10(lambda / (4.0 * std::numbers::pi * dist)) + (principale ? 0.0 : d.lobi_laterali_db);
        const double soglia = d.elaborazione == Elaborazione::cw ? beryoza_.sensibilita_cw_dbm : beryoza_.sensibilita_dbm;
        const double livello = pr - soglia;
        if (livello <= 0.0) continue;
        Contatto c;
        c.radar = i < radar_.size() ? static_cast<int>(i) : -1;
        const double vero = std::remainder(std::atan2(dx, dy) / GRADI - prua_prizrak, 360.0);
        // precisione dell'apparato: ±10° davanti entro ±50°, ±20° oltre, ±45° dietro; l'errore cambia piano
        const double precisione = std::abs(vero) <= 50.0 ? 10.0 : std::abs(vero) <= 110.0 ? 20.0 : 45.0;
        c.rilevamento = vero + precisione * scarto(seme_, i + 1, static_cast<std::uint64_t>(t * 2.0));
        c.livello_db = std::min(livello, beryoza_.dinamica_db);
        c.aggancio = r.emette_su(p.id);
        c.tipo = d.elaborazione == Elaborazione::cw ? 'X' : 0;
        c.genere = d.tipo;
        c.sigla = static_cast<std::int8_t>(beryoza_.sigla(d.nome));   // 0.104.1: solo per il disegno (regola d93_01041)
        contatti_.push_back(c);
    }
}

bool DifesaAerea::fai_esca(const std::string& nome) {
    for (ElementoSito& e : elementi_)
        if (e.posto.empty() && e.nome == nome) {
            e.esca = true;
            e.missili = 0;
            return true;
        }
    return false;
}

bool DifesaAerea::esca_istanza(std::size_t istanza) const {
    for (const ElementoSito& e : elementi_)
        if (e.esca && e.istanza == istanza) return true;
    return false;
}

std::uint64_t DifesaAerea::impronta() const {
    std::uint64_t h = 0;
    for (const auto& b : batterie_) h = (h ^ static_cast<std::uint64_t>(b.stato)) * 0x9E3779B97F4A7C15ull;
    for (const auto& r : radar_) h = (h ^ r->impronta()) * 1099511628211ull;
    for (const auto& m : missili_) h = (h ^ std::bit_cast<std::uint64_t>(m.o.x + m.o.y + m.o.z)) * 1099511628211ull;
    for (const auto& e : elementi_) h = (h ^ (e.distrutto ? 2u : 0u) ^ (e.danneggiato ? 1u : 0u)) * 1099511628211ull;
    h ^= static_cast<std::uint64_t>(lanciati_) << 40;
    for (const auto& a : ascolto_) h = (h ^ static_cast<std::uint64_t>(a.sentito_s)) * (a.sentito_s > 0.0 ? 1099511628211ull : 1ull);
    return h;
}

}  // namespace prizrak
