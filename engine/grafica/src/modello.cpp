#include "grafica/modello.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <stdexcept>
#include <utility>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "grafica/palette.hpp"

namespace prizrak {

namespace {
[[noreturn]] void errore(const std::string& p, const std::string& cosa) { throw std::runtime_error(p + ": " + cosa); }

// le rampe della disposizione «12» (tools/stile/palette.py, rampe_scena): nome, primo indice, gradini.
// «sabbia» è sia una rampa del terreno sia una vernice: come in palette.indice() vince la vernice.
struct Rampa {
    std::string_view nome;
    int inizio, gradini;
};
constexpr std::array<Rampa, 13> RAMPE = {{{"bosco", 80, 12}, {"prato", 92, 12}, {"roccia", 104, 12}, {"neve", 128, 12},
                                          {"acqua", 140, 12}, {"cemento", 152, 8}, {"grigio chiaro", 160, 8},
                                          {"grigio-blu", 168, 8}, {"grigio scuro", 176, 8}, {"verde", 184, 8},
                                          {"sabbia", 192, 8}, {"crema", 200, 8}, {"sabbia terreno", 116, 12}}};
}  // namespace

int indice_rampa(std::string_view nome, int g) {
    for (const auto& r : RAMPE)
        if (r.nome == nome) return r.inizio + (std::clamp(g, 0, 15) * (r.gradini - 1) * 2 + 15) / 30;
    return -1;
}

Modello Modello::carica(const std::string& p) {
    toml::table t;
    try {
        t = toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    Modello m;
    m.nome = t["nome"].value_or(std::string{"?"});
    m.categoria = t["categoria"].value_or(std::string{"?"});
    if (const auto* mt = t["materiali"].as_table())
        for (const auto& [k, v] : *mt) {
            const auto* a = v.as_array();
            if (!a || a->size() != 2) errore(p, "materiale «" + std::string(k.str()) + "»: serve [vernice, gradino]");
            Materiale mat;
            mat.nome = std::string(k.str());
            const std::string rampa = (*a)[0].value_or(std::string{});
            const int g = static_cast<int>((*a)[1].value<double>().value_or(0.0));
            if (rampa == "fisso") {
                mat.fisso = true;
                mat.indice = static_cast<std::uint8_t>(std::clamp(g, 0, 255));
            } else {
                const int i = indice_rampa(rampa, g);
                if (i < 0) errore(p, "materiale «" + mat.nome + "»: vernice sconosciuta «" + rampa + "»");
                mat.indice = static_cast<std::uint8_t>(i);
            }
            m.materiali.push_back(std::move(mat));
        }
    m.massa_kg = t["corpo"]["massa_kg"].value_or(0.0);
    m.volume_m3 = t["corpo"]["volume_m3"].value_or(0.0);
    const auto* g = t["geometria"].as_table();
    if (!g) errore(p, "manca [geometria]");
    const auto* vs = (*g)["vertici"].as_array();
    const auto* fs = (*g)["facce"].as_array();
    const auto* ms = (*g)["materiali_facce"].as_array();
    if (!vs || !fs || !ms) errore(p, "[geometria]: servono vertici, facce e materiali_facce");
    for (const auto& v : *vs) {
        const auto* a = v.as_array();
        if (!a || a->size() != 3) errore(p, "un vertice non ha tre coordinate");
        for (const auto& c : *a) m.vertici.push_back(static_cast<float>(c.value<double>().value_or(0.0)));
    }
    const int nv = static_cast<int>(m.vertici.size() / 3);
    for (const auto& f : *fs) {
        const auto* a = f.as_array();
        if (!a || a->size() < 3) errore(p, "una faccia ha meno di tre vertici");
        std::vector<int> idx;
        for (const auto& i : *a) {
            const int k = static_cast<int>(i.value<std::int64_t>().value_or(-1));
            if (k < 0 || k >= nv) errore(p, "una faccia usa un vertice inesistente");
            idx.push_back(k);
        }
        m.facce.push_back(std::move(idx));
    }
    if (ms->size() != m.facce.size()) errore(p, "materiali_facce: serve un materiale per faccia");
    for (const auto& n : *ms) {
        const std::string nome = n.value_or(std::string{});
        int k = -1;
        for (std::size_t i = 0; i < m.materiali.size(); ++i)
            if (m.materiali[i].nome == nome) k = static_cast<int>(i);
        if (k < 0) errore(p, "materiale non definito «" + nome + "»");
        m.materiale_faccia.push_back(k);
    }
    if (const auto* ps = t["parti"].as_array())
        for (const auto& n : *ps) {
            const auto* x = n.as_table();
            if (!x) continue;
            Parte pt;
            pt.nome = (*x)["nome"].value_or(std::string{"?"});
            auto tre = [&](const char* k, float* out) {
                if (const auto* a = (*x)[k].as_array(); a && a->size() == 3)
                    for (int i = 0; i < 3; ++i) out[i] = static_cast<float>((*a)[static_cast<std::size_t>(i)].value<double>().value_or(0.0));
            };
            tre("perno", pt.perno);
            tre("asse", pt.asse);
            if (const auto* f = (*x)["facce"].as_array(); f && f->size() == 2) {
                pt.prima = static_cast<int>((*f)[0].value<std::int64_t>().value_or(0));
                pt.ultima = static_cast<int>((*f)[1].value<std::int64_t>().value_or(-1));
            }
            if (pt.prima < 0 || pt.ultima >= static_cast<int>(m.facce.size()) || pt.prima > pt.ultima)
                errore(p, "parte «" + pt.nome + "»: intervallo di facce sbagliato");
            pt.giri_min = (*x)["giri_min"].value_or(0.0);
            pt.nascosta = (*x)["nascosta"].value_or(false);
            m.parti.push_back(std::move(pt));
        }
    for (int i = 0; i < nv; ++i) {
        const float* v = &m.vertici[static_cast<std::size_t>(i) * 3];
        m.raggio = std::max(m.raggio, std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]));
        m.impronta[0] = std::min(m.impronta[0], v[0]), m.impronta[1] = std::max(m.impronta[1], v[0]);
        m.impronta[2] = std::min(m.impronta[2], v[1]), m.impronta[3] = std::max(m.impronta[3], v[1]);
    }
    return m;
}

int Modello::parte(std::string_view chi) const {
    for (std::size_t i = 0; i < parti.size(); ++i)
        if (parti[i].nome == chi) return static_cast<int>(i);
    return -1;
}

}  // namespace prizrak
