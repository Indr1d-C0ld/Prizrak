#include "fascicolo_bersaglio.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double PI_F = std::numbers::pi;

toml::table leggi(const std::string& file) {
    try {
        return toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": " + std::string(e.description()));
    }
}

std::vector<std::string> stringhe_f(const toml::node_view<const toml::node>& n) {
    std::vector<std::string> o;
    if (const auto* a = n.as_array())
        for (const auto& e : *a)
            if (const auto s = e.value<std::string>()) o.push_back(*s);
    return o;
}

template <typename T, std::size_t N>
void coppia(const toml::node_view<const toml::node>& n, std::array<T, N>& v) {
    if (const auto* a = n.as_array())
        for (std::size_t i = 0; i < N && i < a->size(); ++i) v[i] = (*a)[i].value<T>().value_or(v[i]);
}

// i campi d'una classe, o d'un foglio di missione sopra una classe: quel che il foglio non dice resta
void leggi_classe(const toml::table& q, ClasseFascicolo& c) {
    c.titolo = q["titolo"].value_or(c.titolo);
    c.nome = q["nome"].value_or(c.nome);
    c.reparto = q["reparto"].value_or(c.reparto);
    c.conta = q["conta"].value_or(c.conta);
    c.rapporti = q["rapporti"].value_or(c.rapporti);
    c.fonte_extra = q["fonte_extra"].value_or(c.fonte_extra);
    c.mobile = q["mobile"].value_or(c.mobile);
    c.raggio_m = q["raggio_m"].value_or(c.raggio_m);
    c.lato_m = q["lato_m"].value_or(c.lato_m);
    coppia(q["scala"], c.scala);
    c.sagoma = q["sagoma"].value_or(c.sagoma);
    if (q["sagome_esche"].as_array()) c.sagome_esche = stringhe_f(q["sagome_esche"]);
    if (q["esche_note"].as_array()) c.esche_note = stringhe_f(q["esche_note"]);
    if (q["difese_note"].as_array()) c.difese_note = stringhe_f(q["difese_note"]);
    if (const auto* f = q["fisso"].as_table()) {   // 1.5.0
        ClasseFascicolo::Fisso& x = c.fisso;
        x.c_e = true;
        x.sat_eta_g = (*f)["satellite_giorni"].value_or(0.0);
        x.sat_qualita_m = (*f)["satellite_scala_m"].value_or(0.0);
        x.sat_ora = (*f)["satellite_ora"].value_or(0.0);
        x.sat_nubi = (*f)["satellite_nubi"].value_or(0.0);
        x.agente_eta_g = (*f)["agente_giorni"].value_or(0.0);
        x.carta_anno = (*f)["carta_anno"].value_or(0);
        x.spostato_m = (*f)["spostato_m"].value_or(0.0);
        x.spostato_verso = (*f)["spostato_verso_gradi"].value_or(0.0);
        x.spostato = x.spostato_m > 0.0;
        x.schizzo_nota = (*f)["schizzo"].value_or(std::string{});
    }
    if (const auto* a = q["criteri"].as_array()) {
        c.criteri.clear();
        for (const auto& n : *a)
            if (const auto* k = n.as_table()) c.criteri.push_back({(*k)["corto"].value_or(std::string{}), (*k)["testo"].value_or(std::string{})});
    }
}

std::uint64_t mescola_f(std::uint64_t h, std::uint64_t v) {
    h ^= v + 0x9E3779B97F4A7C15ull + (h << 6) + (h >> 2);
    h ^= h >> 31;
    h *= 0xBF58476D1CE4E5B9ull;
    h ^= h >> 29;
    return h;
}

}  // namespace

const char* nome_errore_fasc(ErroreFasc e) {
    switch (e) {
        case ErroreFasc::mobile_spostato: return "bersaglio mobile spostato";
        case ErroreFasc::esca: return "esca al posto del vero";
        case ErroreFasc::non_segnato: return "costruzione o difesa non segnata";
        case ErroreFasc::coordinate: return "coordinate sbagliate";
        case ErroreFasc::schizzo: return "schizzo d'agente sbagliato o superato";
    }
    return "";
}

TensioneFasc tensione_fasc(Gradino g) {
    switch (g) {
        case Gradino::guerra_fredda: return TensioneFasc::guerra_fredda;
        case Gradino::crisi: return TensioneFasc::crisi;
        default: return TensioneFasc::guerra;
    }
}

DatiFascicoli DatiFascicoli::carica(const std::string& cartella) {
    DatiFascicoli d;
    const std::string fe = cartella + "/errori.toml";
    if (std::filesystem::exists(fe)) {
        const toml::table t = leggi(fe);
        static constexpr const char* TENSIONI[3] = {"guerra_fredda", "crisi", "guerra"};
        static constexpr const char* GENERI[ERRORI_FASC] = {"mobile_spostato", "esca", "non_segnato", "coordinate", "schizzo"};
        for (int i = 0; i < 3; ++i)
            if (const auto* q = t["errori"][TENSIONI[i]].as_table())
                for (int k = 0; k < ERRORI_FASC; ++k) d.p[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] = (*q)[GENERI[k]].value_or(d.p[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)]);
        coppia(t["misure"]["coordinate_m"], d.coordinate_m);
        coppia(t["misure"]["spostato_m"], d.spostato_m);
        coppia(t["misure"]["schizzo_m"], d.schizzo_m);
        coppia(t["fonti"]["satellite"]["eta_giorni"], d.sat_eta_g);
        coppia(t["fonti"]["satellite"]["qualita_m"], d.sat_qualita_m);
        coppia(t["fonti"]["satellite"]["ora_passaggio"], d.sat_ora);
        coppia(t["fonti"]["satellite"]["nubi"], d.sat_nubi);
        d.sat_grana = t["fonti"]["satellite"]["grana"].value_or(d.sat_grana);
        d.nome_satellite = t["fonti"]["satellite"]["nome"].value_or(d.nome_satellite);
        coppia(t["fonti"]["agente"]["eta_giorni"], d.agente_eta_g);
        d.nome_agente = t["fonti"]["agente"]["nome"].value_or(d.nome_agente);
        coppia(t["fonti"]["carta"]["edizione"], d.carta_edizione);
        d.carta_lato_km = t["fonti"]["carta"]["lato_km"].value_or(d.carta_lato_km);
        d.nome_carta = t["fonti"]["carta"]["nome"].value_or(d.nome_carta);
    }
    const std::string fc = cartella + "/classi.toml";
    if (std::filesystem::exists(fc)) {
        const toml::table t = leggi(fc);
        for (const auto& [k, n] : t) {
            const auto* q = n.as_table();
            if (!q) continue;
            ClasseFascicolo c;
            c.chiave = std::string(k.str());
            leggi_classe(*q, c);
            d.classi[c.chiave] = std::move(c);
        }
    }
    return d;
}

ClasseFascicolo DatiFascicoli::foglio(const std::string& cartella, const std::string& missione, const std::string& classe) const {
    ClasseFascicolo c;
    const std::string ff = cartella + "/" + missione + ".toml";
    toml::table t;
    const bool a_mano = !missione.empty() && std::filesystem::exists(ff);
    if (a_mano) t = leggi(ff);
    const std::string chiave = a_mano ? t["classe"].value_or(classe) : classe;
    if (const auto it = classi.find(chiave); it != classi.end()) c = it->second;
    if (a_mano) {
        leggi_classe(t, c);
        c.a_mano = true;
        if (c.chiave.empty()) c.chiave = chiave;
    }
    return c;
}

double caso_fasc(std::uint64_t seme, std::uint64_t chiave) {
    const std::uint64_t h = mescola_f(mescola_f(seme, chiave), 0xFA5C1C0107ull);
    return static_cast<double>(h >> 11) * 0x1.0p-53;
}

ErroriFasc estrai_errori(std::uint64_t seme, TensioneFasc t, const DatiFascicoli& d, bool mobile, bool esca_c_e, int elementi, const std::vector<int>& segnabili) {
    ErroriFasc e;
    const auto& p = d.p[static_cast<std::size_t>(t)];
    const auto tra = [&](std::uint64_t k, const std::array<double, 2>& f) { return f[0] + (f[1] - f[0]) * caso_fasc(seme, k); };
    // ogni genere ha le sue estrazioni, con chiavi sue: aggiungerne uno non cambia gli altri
    const auto c_e = [&](ErroreFasc g) { return caso_fasc(seme, 100 + static_cast<std::uint64_t>(g)) < p[static_cast<std::size_t>(g)]; };
    if (mobile && c_e(ErroreFasc::mobile_spostato)) {
        const double r = tra(201, d.spostato_m), a = 2.0 * PI_F * caso_fasc(seme, 202);
        e.c_e[0] = true, e.spostato_dx = r * std::sin(a), e.spostato_dy = r * std::cos(a);
    }
    // un'esca nel fascicolo vuole un'esca nel mondo: se non c'è, l'errore non si applica (il mondo non cambia)
    if (esca_c_e && c_e(ErroreFasc::esca)) e.c_e[1] = true;
    if (!segnabili.empty() && c_e(ErroreFasc::non_segnato)) {
        e.c_e[2] = true;
        e.non_segnato = segnabili[static_cast<std::size_t>(caso_fasc(seme, 301) * static_cast<double>(segnabili.size())) % segnabili.size()];
    }
    if (c_e(ErroreFasc::coordinate)) {
        const double r = tra(401, d.coordinate_m), a = 2.0 * PI_F * caso_fasc(seme, 402);
        e.c_e[3] = true, e.coordinate_dx = r * std::sin(a), e.coordinate_dy = r * std::cos(a);
    }
    if (elementi > 0 && c_e(ErroreFasc::schizzo)) {
        e.c_e[4] = true;
        e.schizzo = static_cast<int>(caso_fasc(seme, 501) * elementi) % elementi;
        // metà delle volte lo schizzo sbaglia il posto, metà il numero (uno in più o in meno)
        if (caso_fasc(seme, 502) < 0.5) {
            const double r = tra(503, d.schizzo_m), a = 2.0 * PI_F * caso_fasc(seme, 504);
            e.schizzo_dx = r * std::sin(a), e.schizzo_dy = r * std::cos(a);
        } else {
            e.schizzo_quanti = caso_fasc(seme, 505) < 0.5 ? -1 : 1;
        }
    }
    return e;
}

std::uint64_t FascicoloBersaglio::impronta() const {
    std::uint64_t h = 1469598103934665603ull;
    const auto mix = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    const auto mixd = [&](double v) { mix(std::bit_cast<std::uint64_t>(v)); };
    const auto mixs = [&](const std::string& s) {
        for (const char c : s) mix(static_cast<unsigned char>(c));
        mix(0xFF);
    };
    mix(c_e), mixs(missione), mixs(nome()), mixs(posto);
    mixd(x), mixd(y), mixd(fx), mixd(fy), mixd(rx), mixd(ry), mix(seme), mix(static_cast<std::uint64_t>(tensione));
    mixd(sole_el), mixd(sole_az), mixd(pass_ora), mixd(pass_sole_el), mixd(pass_nubi), mix(static_cast<std::uint64_t>(pass_giorno));
    for (const FonteFasc& f : fonti) mixs(f.genere), mixd(f.eta_giorni), mixd(f.qualita_m), mix(static_cast<std::uint64_t>(f.anno));
    for (const ElementoFasc& e : elementi) {
        mixs(e.nome), mix(static_cast<std::uint64_t>(e.quanti)), mix(e.segnato), mix(e.difesa);
        for (const auto& p : e.punti) mixd(p[0]), mixd(p[1]);
    }
    for (int i = 0; i < ERRORI_FASC; ++i) mix(errori.c_e[static_cast<std::size_t>(i)]);
    mixd(errori.spostato_dx), mixd(errori.coordinate_dx), mixd(errori.schizzo_dx), mix(static_cast<std::uint64_t>(errori.non_segnato + 1)), mix(static_cast<std::uint64_t>(errori.schizzo + 1));
    for (const ImmagineFasc* im : {&satellite, &carta, &sagoma_alto, &sagoma_lato, &esca_alto}) {
        mix(static_cast<std::uint64_t>(im->w)), mix(static_cast<std::uint64_t>(im->h));
        for (const std::uint8_t v : im->p) mix(v);
    }
    return h;
}

const char* nome_dichiarazione(Dichiarazione d) {
    switch (d) {
        case Dichiarazione::e_lui: return "è lui";
        case Dichiarazione::esca: return "è un'esca";
        case Dichiarazione::non_e_lui: return "non è lui";
    }
    return "";
}

const char* nome_cosa_era(CosaEra c) {
    switch (c) {
        case CosaEra::il_bersaglio: return "il bersaglio";
        case CosaEra::esca: return "un'esca";
        case CosaEra::altro: return "un'altra cosa";
    }
    return "";
}

const char* nome_verita(Verita v) {
    switch (v) {
        case Verita::giusta: return "giusta";
        case Verita::sbagliata: return "sbagliata";
        case Verita::esca_per_vera: return "esca presa per vera";
        case Verita::vero_per_esca: return "vero preso per esca";
        case Verita::non_confermato: return "non confermato";
    }
    return "";
}

Verita giudica(Dichiarazione d, CosaEra c) {
    switch (d) {
        case Dichiarazione::e_lui: return c == CosaEra::il_bersaglio ? Verita::giusta : c == CosaEra::esca ? Verita::esca_per_vera : Verita::sbagliata;
        case Dichiarazione::esca: return c == CosaEra::esca ? Verita::giusta : c == CosaEra::il_bersaglio ? Verita::vero_per_esca : Verita::sbagliata;
        case Dichiarazione::non_e_lui: return c == CosaEra::il_bersaglio ? Verita::sbagliata : Verita::giusta;
    }
    return Verita::sbagliata;
}

int fotogramma_vicino(const std::vector<FotogrammaFkp>& f, double t) {
    int meglio = -1;
    double d = 1e18;
    for (int i = 0; i < static_cast<int>(f.size()); ++i)
        if (const double q = std::abs(f[static_cast<std::size_t>(i)].t - t); q < d) d = q, meglio = i;
    return meglio;
}

bool identificazione_positiva(Gradino g, bool dichiarato, bool criteri_tutti, bool fotogramma, std::string& perche) {
    switch (g) {
        case Gradino::guerra_fredda:
        case Gradino::crisi:
            perche = std::string("in ") + nome_gradino(g) + " non si colpisce: il colpo è fuori dalle regole del gradino";
            return false;
        case Gradino::guerra_limitata:
            if (dichiarato && criteri_tutti && fotogramma) {
                perche = "tutti i criteri spuntati, «è lui» dichiarato e un fotogramma ФКП prima del colpo";
                return true;
            }
            perche = std::string("in guerra limitata servono tutti i criteri, la dichiarazione e un fotogramma ФКП:") + (dichiarato ? "" : " niente dichiarazione;") +
                     (criteri_tutti ? "" : " criteri non tutti spuntati;") + (fotogramma ? "" : " nessun fotogramma");
            if (!perche.empty() && perche.back() == ';') perche.pop_back();
            return false;
        case Gradino::guerra_convenzionale:
            perche = dichiarato ? "«è lui» dichiarato prima del colpo" : "nessuna dichiarazione «è lui» prima del colpo";
            return dichiarato;
    }
    return false;
}

}  // namespace prizrak
