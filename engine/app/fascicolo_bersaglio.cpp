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
    c.sito_fisso = q["sito_fisso"].value_or(c.sito_fisso);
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
        const auto sat = t["fonti"]["satellite"];   // 1.5.1
        d.sat_punti = std::clamp(sat["punti"].value_or(d.sat_punti), 64, 1024);
        d.sat_punti_grande = std::clamp(sat["punti_grande"].value_or(d.sat_punti_grande), 64, 1024);
        d.sat_grande_m = sat["grande_m"].value_or(d.sat_grande_m);
        d.sat_grana_fine = sat["grana_fine"].value_or(d.sat_grana_fine);
        d.sat_terreno = sat["terreno"].value_or(d.sat_terreno);
        d.sat_bordi_m = sat["bordi_m"].value_or(d.sat_bordi_m);
        d.sat_ombre = sat["ombre"].value_or(d.sat_ombre);
        d.sat_quantile = sat["quantile"].value_or(d.sat_quantile);
        d.sat_guadagno = sat["guadagno_max"].value_or(d.sat_guadagno);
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

bool costruzione_leggera(const std::string& nome_modello) {
    std::string n = nome_modello;
    for (char& c : n) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    // «Blocco … prefabbricato della caserma» è un edificio: conta solo la baracca
    for (const char* k : {"tenda ", "tende", "baracca", "baracche", "shelter", "container", "rete mimetica"})
        if (n.find(k) != std::string::npos) return n.find("terminal") == std::string::npos && n.find("porta") == std::string::npos && n.find("bunker") == std::string::npos;
    return false;
}

bool segnabile_dopo(const std::string& nome_modello, const std::string& categoria, bool difesa) {
    if (categoria == "struttura") return costruzione_leggera(nome_modello);   // anche una «postazione» scavata è un'opera
    return difesa || categoria == "veicolo" || categoria == "generatore" || categoria == "mezzo";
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

double ImmagineFasc::media(double x0, double y0, double x1, double y1) const {
    if (x1 <= 0.0 || y1 <= 0.0 || x0 >= w || y0 >= h) return -1.0;
    const int a0 = std::max(static_cast<int>(std::floor(x0 + 0.5)), 0), b0 = std::max(static_cast<int>(std::floor(y0 + 0.5)), 0);
    const int a1 = std::min(std::max(static_cast<int>(std::floor(x1 + 0.5)), a0 + 1), w), b1 = std::min(std::max(static_cast<int>(std::floor(y1 + 0.5)), b0 + 1), h);
    if (a0 >= a1 || b0 >= b1) return -1.0;
    int somma = 0;
    for (int j = b0; j < b1; ++j)
        for (int i = a0; i < a1; ++i) somma += a(i, j);
    return static_cast<double>(somma) / ((a1 - a0) * (b1 - b0));
}

std::uint8_t ImmagineFasc::stampa(int x, int y, int lw, int lh) const {
    if (!fine || lw >= w) return std::min<std::uint8_t>(a(x * w / lw, y * h / lh), 15);
    const double v = media(static_cast<double>(x) * w / lw, static_cast<double>(y) * h / lh, static_cast<double>(x + 1) * w / lw, static_cast<double>(y + 1) * h / lh);
    return static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(v)), 0, 15));
}

std::vector<double> sviluppa_satellite(const RipresaSatellite& r, double q, double guadagno_max) {
    const int W = r.w * r.fitto, H = r.h * r.fitto;
    const auto ind = [W](int x, int y) { return static_cast<std::size_t>(y) * static_cast<std::size_t>(W) + static_cast<std::size_t>(x); };
    const double m_f = r.m_px / r.fitto;   // metri per punto della scena
    double medio = 0.0;
    for (const float v : r.suolo) medio += v;
    medio /= std::max<double>(static_cast<double>(r.suolo.size()), 1.0);
    // uno scarto liscio dal seme, su una griglia in punti della scena: i margini degli appezzamenti non sono righe diritte
    const auto scarto = [&](int x, int y, double passo, std::uint64_t chi) {
        const double gx = x / passo, gy = y / passo, fx = std::floor(gx), fy = std::floor(gy), u = gx - fx, v = gy - fy;
        const auto n = [&](double i, double j) { return caso_fasc(r.seme, 0x151000000000ull + chi * 0x1000000ull + static_cast<std::uint64_t>(j) * 4096ull + static_cast<std::uint64_t>(i)) - 0.5; };
        const double su = u * u * (3.0 - 2.0 * u), sv = v * v * (3.0 - 2.0 * v);
        const double a = n(fx, fy) + (n(fx + 1, fy) - n(fx, fy)) * su, b = n(fx, fy + 1) + (n(fx + 1, fy + 1) - n(fx, fy + 1)) * su;
        return a + (b - a) * sv;
    };
    // la scena ricomposta e ridotta ai punti della foto. Lo scarto si calcola una volta per punto della foto: è liscio
    std::vector<double> l(static_cast<std::size_t>(r.w) * static_cast<std::size_t>(r.h), 0.0);
    const double largo = std::max(28.0 / m_f, 1.0), stretto = std::max(9.0 / m_f, 1.0), ampio = 2.0 * r.bordi_m / m_f;
    for (int y = 0; y < r.h; ++y)
        for (int x = 0; x < r.w; ++x) {
            const int cx = x * r.fitto, cy = y * r.fitto;
            int dx = 0, dy = 0;
            if (r.bordi_m > 0.0) {
                dx = static_cast<int>(std::lround(ampio * (0.7 * scarto(cx, cy, largo, 0) + 0.3 * scarto(cx, cy, stretto, 1))));
                dy = static_cast<int>(std::lround(ampio * (0.7 * scarto(cx, cy, largo, 2) + 0.3 * scarto(cx, cy, stretto, 3))));
            }
            double somma = 0.0;
            for (int j = 0; j < r.fitto; ++j)
                for (int i = 0; i < r.fitto; ++i) {
                    const std::size_t k = ind(cx + i, cy + j);
                    const double b = r.suolo[ind(std::clamp(cx + i + dx, 0, W - 1), std::clamp(cy + j + dy, 0, H - 1))];
                    somma += medio + r.terreno * (b - medio) + (static_cast<double>(r.scena[k]) - r.suolo[k]);
                }
            l[static_cast<std::size_t>(y) * static_cast<std::size_t>(r.w) + static_cast<std::size_t>(x)] = somma / (r.fitto * r.fitto);
        }
    // la risoluzione della fonte: una gaussiana larga a metà altezza quanto `qualita_m`, sulle righe e poi sulle colonne
    const double sigma = r.qualita_m / 2.3548 / r.m_px;
    if (sigma > 0.05) {
        const int raggio = std::max(1, static_cast<int>(std::ceil(3.0 * sigma)));
        std::vector<double> nucleo(static_cast<std::size_t>(2 * raggio + 1));
        double tot = 0.0;
        for (int k = -raggio; k <= raggio; ++k) tot += nucleo[static_cast<std::size_t>(k + raggio)] = std::exp(-0.5 * k * k / (sigma * sigma));
        std::vector<double> m(l.size());
        for (int giro = 0; giro < 2; ++giro) {
            for (int y = 0; y < r.h; ++y)
                for (int x = 0; x < r.w; ++x) {
                    double s = 0.0;
                    for (int k = -raggio; k <= raggio; ++k) {
                        const int xx = giro == 0 ? std::clamp(x + k, 0, r.w - 1) : x, yy = giro == 0 ? y : std::clamp(y + k, 0, r.h - 1);
                        s += nucleo[static_cast<std::size_t>(k + raggio)] * l[static_cast<std::size_t>(yy) * static_cast<std::size_t>(r.w) + static_cast<std::size_t>(xx)];
                    }
                    m[static_cast<std::size_t>(y) * static_cast<std::size_t>(r.w) + static_cast<std::size_t>(x)] = s / tot;
                }
            l.swap(m);
        }
    }
    // il contrasto steso fra i due quantili, attorno a 0,08 e 0,92
    std::vector<double> ord = l;
    std::sort(ord.begin(), ord.end());
    if (ord.empty()) return l;
    const auto quant = [&](double f) { return ord[static_cast<std::size_t>(std::clamp(f, 0.0, 1.0) * static_cast<double>(ord.size() - 1))]; };
    const double lo = quant(q), hi = quant(1.0 - q), g = std::clamp(0.84 / std::max(hi - lo, 1e-6), 1.0, guadagno_max), centro = 0.5 * (lo + hi);
    for (double& v : l) v = std::clamp(0.5 + (v - centro) * g, 0.0, 1.0);
    return l;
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
