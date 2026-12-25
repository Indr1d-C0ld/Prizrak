// L'avversario in pace e in crisi (nodo 97, regola avversario_097): vedi avversario.hpp.

#include "avversario.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

namespace prizrak {

namespace {
// le estrazioni di qui: una serie loro, da seme, nome e numero
constexpr std::uint64_t SALE = 0xA77E0970D15Bull;
std::uint64_t mescola(std::uint64_t z) {
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
std::uint64_t del_nome(const std::string& s) {
    std::uint64_t h = 1469598103934665603ull;
    for (const char c : s) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
    return h;
}
double caso(std::uint64_t seme, std::uint64_t a, std::uint64_t b) {
    return static_cast<double>(mescola(mescola(seme ^ SALE ^ (a * 0x9E3779B97F4A7C15ull)) ^ (b * 0xC2B2AE3D27D4EB4Full)) >> 11) * 0x1.0p-53;
}
}  // namespace

DatiAvversario DatiAvversario::carica(const std::string& file) {
    DatiAvversario d;
    d.mobili = {"patriot", "roland", "gepard", "redeye", "fk20", "chaparral", "vulcan", "stinger"};
    d.lunghi = {"patriot"};
    if (!std::filesystem::exists(file)) return d;
    toml::table t;
    try {
        t = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    const auto coppia = [&](const toml::node_view<toml::node>& n, auto& a) {
        if (const auto* l = n.as_array(); l && l->size() == 2) {
            using T = std::decay_t<decltype(a[0])>;
            a[0] = (*l)[0].value_or(a[0]), a[1] = (*l)[1].value_or(a[1]);
            if (a[1] < a[0]) throw std::runtime_error(file + ": una forbice al contrario");
            (void)sizeof(T);
        }
    };
    const auto lista = [&](const toml::node_view<toml::node>& n, std::vector<std::string>& v) {
        if (const auto* l = n.as_array()) {
            v.clear();
            for (const auto& q : *l) v.push_back(q.value_or(std::string{}));
        }
    };
    auto c = t["crisi"];
    coppia(c["giorni"], d.crisi_giorni);
    d.giorno_riferimento = c["giorno_riferimento"].value_or(d.giorno_riferimento);
    d.ora_spostamento = c["ora_spostamento"].value_or(d.ora_spostamento);
    d.p_notte = c["p_notte"].value_or(d.p_notte);
    d.p_notte_scoperti = c["p_notte_scoperti"].value_or(d.p_notte_scoperti);
    coppia(c["hawk_km"], d.hawk_km);
    coppia(c["lunga_km"], d.lunga_km);
    coppia(c["corta_km"], d.corta_km);
    lista(c["mobili"], d.mobili);
    lista(c["lunghi"], d.lunghi);
    d.p_esca = c["p_esca"].value_or(d.p_esca);
    d.p_esca_scoperti = c["p_esca_scoperti"].value_or(d.p_esca_scoperti);
    auto i = t["informazione"];
    coppia(i["guerra_fredda_giorni"], d.info_fredda_giorni);
    coppia(i["crisi_ore"], d.info_crisi_ore);
    d.fonte_fredda = i["fonte_guerra_fredda"].value_or(d.fonte_fredda);
    d.fonte_crisi = i["fonte_crisi"].value_or(d.fonte_crisi);
    auto s = t["scoperti"];
    d.scoperti_grado = s["grado"].value_or(d.scoperti_grado);
    d.scoperti_giorni = s["giorni"].value_or(d.scoperti_giorni);
    d.coperte_x = s["coperte_x"].value_or(d.coperte_x);
    d.pronte = s["sam_pronti"].value_or(d.pronte);
    d.p_esca_fredda = s["p_esca_guerra_fredda"].value_or(d.p_esca_fredda);
    coppia(s["esca_guerra_fredda_km"], d.esca_fredda_km);
    d.esca_dopo_h = s["esca_dopo_h"].value_or(d.esca_dopo_h);
    for (const double p : {d.p_notte, d.p_notte_scoperti, d.p_esca, d.p_esca_scoperti, d.p_esca_fredda})
        if (p < 0.0 || p > 1.0) throw std::runtime_error(file + ": le probabilità stanno fra 0 e 1");
    if (d.crisi_giorni[0] < 1) throw std::runtime_error(file + ": la crisi dura almeno un giorno");
    return d;
}

bool DatiAvversario::mobile(const std::string& sistema) const { return std::find(mobili.begin(), mobili.end(), sistema) != mobili.end(); }
bool DatiAvversario::lungo(const std::string& sistema) const { return std::find(lunghi.begin(), lunghi.end(), sistema) != lunghi.end(); }

CrisiTeatro CrisiTeatro::di(const DatiAvversario& d, std::uint64_t seme, int giorno_volo) {
    // quanti giorni prima del giorno di riferimento è cominciata: dal seme del teatro soltanto, così è la stessa crisi per tutte le sortite. Un
    // volo prima del giorno di riferimento (un foglio d'un altro giorno) la sposta indietro con sé
    const int durata = d.crisi_giorni[0] + static_cast<int>(caso(seme, 1, 0) * (d.crisi_giorni[1] - d.crisi_giorni[0] + 1));
    const int primo = std::min(d.giorno_riferimento, giorno_volo) - durata;
    return {primo * 24.0 + d.ora_spostamento};
}

std::uint64_t seme_posto(std::uint64_t seme, const std::string& chi, int n) { return mescola(seme ^ SALE ^ del_nome(chi) ^ (static_cast<std::uint64_t>(n + 7) * 0x100000001B3ull)); }

int posizione_reparto(const DatiAvversario& d, const CrisiTeatro& c, std::uint64_t seme, const std::string& chi, double t, double scoperti_t) {
    if (t < c.inizio_t) return -1;
    const int notti = static_cast<int>(std::floor((t - c.inizio_t) / 24.0));
    int posto = 0;
    const std::uint64_t h = del_nome(chi);
    for (int n = 1; n <= notti; ++n) {
        const double quando = c.inizio_t + 24.0 * n;
        // dalla notte dopo la scoperta, per i giorni della reazione, si sposta più spesso
        const bool accelera = scoperti_t >= 0.0 && quando > scoperti_t && quando - scoperti_t <= d.scoperti_giorni * 24.0;
        if (caso(seme ^ h, 2, static_cast<std::uint64_t>(n)) < (accelera ? d.p_notte_scoperti : d.p_notte)) posto = n;
    }
    return posto;
}

double eta_informazione_h(const DatiAvversario& d, std::uint64_t seme, int giorno_volo, Gradino g, bool coperte) {
    const double u = caso(seme, 3, static_cast<std::uint64_t>(giorno_volo));
    if (g == Gradino::crisi) return d.info_crisi_ore[0] + (d.info_crisi_ore[1] - d.info_crisi_ore[0]) * u;
    const double ore = 24.0 * (d.info_fredda_giorni[0] + (d.info_fredda_giorni[1] - d.info_fredda_giorni[0]) * u);
    return coperte ? ore * d.coperte_x : ore;
}

bool lascia_esca(const DatiAvversario& d, std::uint64_t seme, const std::string& chi, bool scoperti) {
    return caso(seme ^ del_nome(chi), 4, 0) < (scoperti ? d.p_esca_scoperti : d.p_esca);
}

bool porta_esca(const DatiAvversario& d, std::uint64_t seme, const std::string& chi, double scoperti_t) {
    // una per scoperta: l'estrazione cambia con l'ora della scoperta
    return caso(seme ^ del_nome(chi), 5, static_cast<std::uint64_t>(std::llround(scoperti_t * 60.0))) < d.p_esca_fredda;
}

std::string data_teatro(double t) {
    static constexpr int MESI[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    int g = static_cast<int>(std::floor(t / 24.0));   // giorno dell'anno, 1 = 1° gennaio
    int m = 0;
    while (g < 1) g += 365;
    while (g > 365) g -= 365;   // 1.12.0 (D106): una guerra lunga passa l'anno
    while (m < 11 && g > MESI[m]) g -= MESI[m++];
    char b[8];
    std::snprintf(b, sizeof b, "%02d.%02d", std::clamp(g, 1, 31), m + 1);
    return b;
}

}  // namespace prizrak
