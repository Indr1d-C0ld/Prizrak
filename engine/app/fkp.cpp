#include "fkp.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <limits>
#include <numbers>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;

std::string minuscolo(std::string s) {
    for (char& c : s) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    return s;
}

std::vector<std::string> stringhe(const toml::node_view<const toml::node>& n) {
    std::vector<std::string> o;
    if (const auto* a = n.as_array())
        for (const auto& e : *a)
            if (const auto s = e.value<std::string>()) o.push_back(minuscolo(*s));
    return o;
}

// Le classi di serie, le stesse di data/sensori/fkp.toml: senza il file il gioco legge come con il file
std::vector<ClasseFkp> classi_di_serie() {
    return {
        {"posto_comando", "POSTO COMANDO", {"posto_comando"}, {"bcc", "bunker", "posto comando", "centro di controllo"}, 0.83, 0.42, 1.5, 1.0},
        {"opere", "TRINCEE E TERRAPIENI", {}, {"terrapieno", "trincea"}, 0.83, 0.42},
        {"radar", "STAZIONE RADAR", {"radar"}, {"an/mpq", "an/tps", "radar", "radome"}, 0.58, 0.26},
        {"rampe", "RAMPA DI MISSILI", {"lanciatore"}, {"lanciatore", "rampa"}, 0.50, 0.21},
        {"velivoli", "VELIVOLO", {"velivolo"}, {}, 1.5, 1.0},
        {"mezzi_marcia", "MEZZI IN MARCIA", {}, {}, 0.67, 0.31},
        {"mezzi_fermi", "MEZZI FERMI", {"veicolo", "mezzo", "generatore"}, {"camion", "autocarro", "carro", "cingolato", "elettrogeno"}, 0.50, 0.21},
        {"strutture", "IMPIANTO", {"struttura"}, {}, 0.83, 0.31},
        {"oggetto", "OGGETTO", {}, {}, 0.50, 0.21},
    };
}

}  // namespace

DatiFkp DatiFkp::carica(const std::string& file) {
    DatiFkp d;
    d.classi = classi_di_serie();
    if (!std::filesystem::exists(file)) return d;
    toml::table t;
    try {
        t = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": " + std::string(e.description()));
    }
    if (const auto* p = t["pellicola"].as_table()) {
        d.fotogrammi = (*p)["fotogrammi"].value_or(d.fotogrammi);
        d.posa_s = (*p)["posa_s"].value_or(d.posa_s);
    }
    if (const auto* p = t["scatto"].as_table()) {
        d.serie_s = (*p)["serie_s"].value_or(d.serie_s);
        d.raffica_hz = (*p)["raffica_hz"].value_or(d.raffica_hz);
        d.raffica_dopo_s = (*p)["raffica_dopo_s"].value_or(d.raffica_dopo_s);
        d.automatico_s = (*p)["automatico_s"].value_or(d.automatico_s);
        d.automatico_aggancio_s = (*p)["automatico_aggancio_s"].value_or(d.automatico_aggancio_s);
        d.automatico = (*p)["automatico"].value_or(d.automatico);
    }
    if (const auto* p = t["immagine"].as_table()) {
        const auto& q = *p;
        d.contrasto_rif = q["contrasto_rif"].value_or(d.contrasto_rif);
        d.contrasto_min = q["contrasto_min"].value_or(d.contrasto_min);
        d.johnson_rileva = q["johnson_rileva"].value_or(d.johnson_rileva);
        d.mimetizzato = q["mimetizzato"].value_or(d.mimetizzato);
        d.rete_m = q["rete_m"].value_or(d.rete_m);
        d.oggetti_max = q["oggetti_max"].value_or(d.oggetti_max);
        d.raggio_max_m = q["raggio_max_m"].value_or(d.raggio_max_m);
        if (const auto* a = q["niirs_m"].as_array()) {
            if (a->size() != d.niirs_m.size()) throw std::runtime_error(file + ": niirs_m vuole 8 soglie, dal grado 1 al 9");
            for (std::size_t i = 0; i < d.niirs_m.size(); ++i) d.niirs_m[i] = (*a)[i].value<double>().value_or(d.niirs_m[i]);
        }
        if (q["reti"].as_array()) d.reti = stringhe(q["reti"]);
    }
    if (const auto* a = t["classe"].as_array()) {
        std::vector<ClasseFkp> c;
        for (const auto& n : *a) {
            const auto* q = n.as_table();
            if (!q) continue;
            ClasseFkp k;
            k.nome = (*q)["nome"].value_or(std::string{});
            k.titolo = (*q)["titolo"].value_or(k.nome);
            k.categorie = stringhe((*q)["categorie"]);
            k.nomi = stringhe((*q)["nomi"]);
            k.riconosce_m = (*q)["riconosce_m"].value_or(k.riconosce_m);
            k.identifica_m = (*q)["identifica_m"].value_or(k.identifica_m);
            k.riconosce_prima_m = (*q)["riconosce_prima_m"].value_or(0.0);
            k.identifica_prima_m = (*q)["identifica_prima_m"].value_or(0.0);
            if (k.nome.empty() || k.identifica_m <= 0.0 || k.identifica_m > k.riconosce_m) throw std::runtime_error(file + ": una [[classe]] senza nome o con le soglie al contrario");
            c.push_back(std::move(k));
        }
        if (!c.empty()) d.classi = std::move(c);
    }
    return d;
}

DatiFkp DatiFkp::prima_della_151() const {
    DatiFkp d = *this;
    for (ClasseFkp& c : d.classi) {
        if (c.riconosce_prima_m > 0.0) c.riconosce_m = c.riconosce_prima_m;
        if (c.identifica_prima_m > 0.0) c.identifica_m = c.identifica_prima_m;
    }
    return d;
}

const ClasseFkp& DatiFkp::classe(const std::string& nome_modello, const std::string& categoria, bool in_marcia) const {
    static const ClasseFkp nessuna{"oggetto", "OGGETTO", {}, {}, 0.50, 0.21};
    if (classi.empty()) return nessuna;
    if (in_marcia)
        for (const ClasseFkp& c : classi)
            if (c.nome == "mezzi_marcia") return c;
    const std::string n = minuscolo(nome_modello), k = minuscolo(categoria);
    for (const ClasseFkp& c : classi) {
        if (c.nome == "mezzi_marcia") continue;   // solo per chi si muove
        for (const std::string& s : c.nomi)
            if (!s.empty() && n.find(s) != std::string::npos) return c;
        for (const std::string& s : c.categorie)
            if (s == k) return c;
    }
    return classi.back();
}

bool DatiFkp::e_rete(const std::string& nome_modello) const {
    const std::string n = minuscolo(nome_modello);
    return std::any_of(reti.begin(), reti.end(), [&n](const std::string& r) { return !r.empty() && n.find(r) != std::string::npos; });
}

const char* nome_lettura(LetturaFkp l) {
    switch (l) {
        case LetturaFkp::rilevato: return "RILEVATO";
        case LetturaFkp::riconosciuto: return "RICONOSCIUTO";
        case LetturaFkp::identificato: return "IDENTIFICATO";
        default: return "NIENTE";
    }
}

const char* nome_modo(ModoFkp m) {
    switch (m) {
        case ModoFkp::serie: return "SERIE";
        case ModoFkp::raffica: return "RAFFICA";
        case ModoFkp::automatico: return "AUTOMATICO";
        default: return "SINGOLO";
    }
}

double grd_perpendicolare(double distanza_m, double campo_v_gradi, double righe) {
    return 2.0 * campo_v_gradi * G / std::max(righe, 1.0) * distanza_m;
}

double grd_suolo(double grd_perp_m, double depressione_gradi) {
    return grd_perp_m / std::sin(std::max(depressione_gradi, 0.5) * G);
}

double grd_efficace(double grd_m, double mosso_m, double contrasto, const DatiFkp& d) {
    if (!(contrasto >= d.contrasto_min) || !std::isfinite(grd_m)) return std::numeric_limits<double>::infinity();
    const double g = std::sqrt(grd_m * grd_m + mosso_m * mosso_m);
    return g * std::max(1.0, std::sqrt(d.contrasto_rif / contrasto));
}

int grado_leggibilita(double grd_m, const DatiFkp& d) {
    if (!std::isfinite(grd_m) || grd_m <= 0.0) return 0;
    int g = 1;
    for (std::size_t i = 0; i < d.niirs_m.size(); ++i)
        if (grd_m <= d.niirs_m[i]) g = static_cast<int>(i) + 2;
    return std::min(g, 9);
}

LetturaFkp lettura_oggetto(double dimensione_m, double grd_efficace_m, const ClasseFkp& c, bool mimetizzato, const DatiFkp& d) {
    if (!std::isfinite(grd_efficace_m) || grd_efficace_m <= 0.0) return LetturaFkp::niente;
    const double g = grd_efficace_m * (mimetizzato ? d.mimetizzato : 1.0);
    if (dimensione_m / g < d.johnson_rileva) return LetturaFkp::niente;
    if (g > c.riconosce_m) return LetturaFkp::rilevato;
    if (g > c.identifica_m) return LetturaFkp::riconosciuto;
    return LetturaFkp::identificato;
}

}  // namespace prizrak
