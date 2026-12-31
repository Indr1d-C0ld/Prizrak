// Nodo 123 (D13): i modelli usati nel mondo sono congelati. Volume, massa e solidi decidono chi cede a uno scoppio, l'ingombro decide gli urti: se uno di questi
// file cambia, cambia la simulazione, e i nastri con lei. Qui si rileggono i file e si confrontano con l'elenco di engine/test/modelli_congelati_123.txt.
//
// Chi è usato si ricava dai dati, con le stesse chiavi di `usati` in tools/modelli/registro.py: i nomi in testa a mondo.bin e ogni TOML di data/ fuori da
// data/modelli. L'elenco ha in più i pochi modelli che il motore nomina nel codice. Che ogni modello abbia una massa lo prova già prove_missione.cpp.

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <string_view>

#include "toml.hpp"

#include "doctest.h"

namespace fs = std::filesystem;

namespace {
const std::string DATI_123 = PRIZRAK_DATI, ELENCO = std::string(PRIZRAK_DATI) + "/../engine/test/modelli_congelati_123.txt";

struct Misure {
    std::array<double, 3> ingombro{};
    double volume = 0.0, massa = 0.0;
    long solidi = 0;
};

std::string file_di(const std::string& modello) { return DATI_123 + "/modelli/" + modello + ".toml"; }

std::map<std::string, Misure> elenco() {
    std::map<std::string, Misure> fuori;
    std::ifstream f(ELENCO);
    for (std::string r; std::getline(f, r);) {
        if (r.empty() || r[0] == '#') continue;
        const auto p = r.find(';');
        REQUIRE(p != std::string::npos);
        std::string resto = r.substr(p);
        std::replace(resto.begin(), resto.end(), ';', ' ');
        std::istringstream s(resto);
        Misure m;
        CAPTURE(r);
        REQUIRE(static_cast<bool>(s >> m.ingombro[0] >> m.ingombro[1] >> m.ingombro[2] >> m.volume >> m.massa >> m.solidi));
        CHECK(fuori.emplace(r.substr(0, p), m).second);
    }
    return fuori;
}

void cerca(const toml::node& n, std::string_view chiave, std::set<std::string>& usati) {
    if (const auto* t = n.as_table()) {
        for (const auto& [k, v] : *t) cerca(v, k.str(), usati);
    } else if (const auto* a = n.as_array()) {
        for (const auto& v : *a) cerca(v, chiave, usati);
    } else if (const auto* s = n.as_string()) {
        static const std::set<std::string_view> CHIAVI{"modello", "modelli", "mezzi", "voci", "vagone", "sagoma", "sagome_esche"};
        const std::string& nome = s->get();
        if (nome.starts_with("unita/") || (CHIAVI.contains(chiave) && fs::exists(file_di(nome)))) usati.insert(nome);
    }
}

std::set<std::string> usati_nei_dati() {
    std::set<std::string> usati;
    std::ifstream f(DATI_123 + "/mondo/mondo.bin", std::ios::binary);
    char testa[4]{};
    std::uint32_t n = 0;
    f.read(testa, 4).read(reinterpret_cast<char*>(&n), 4);
    REQUIRE(std::string_view(testa, 4) == "MON1");
    for (std::uint32_t i = 0; i < n; ++i) {
        std::uint16_t l = 0;
        f.read(reinterpret_cast<char*>(&l), 2);
        std::string nome(l, '\0');
        f.read(nome.data(), l);
        REQUIRE(f.good());
        usati.insert(nome);
    }
    for (const auto& c : fs::directory_iterator(DATI_123)) {
        const std::string nome = c.path().filename().string();
        if (nome == "modelli" || nome == "grezzi" || !c.is_directory()) continue;
        for (const auto& e : fs::recursive_directory_iterator(c.path()))
            if (e.path().extension() == ".toml") cerca(toml::parse_file(e.path().string()), "", usati);
    }
    return usati;
}

Misure misura(const std::string& modello) {
    const toml::table t = toml::parse_file(file_di(modello));
    Misure m;
    std::array<double, 3> lo{1e9, 1e9, 1e9}, hi{-1e9, -1e9, -1e9};
    const auto* vertici = t["geometria"]["vertici"].as_array();
    REQUIRE(vertici);
    for (const auto& v : *vertici)
        for (std::size_t k = 0; k < 3; ++k) {
            const double q = (*v.as_array())[k].value<double>().value();
            lo[k] = std::min(lo[k], q), hi[k] = std::max(hi[k], q);
        }
    for (std::size_t k = 0; k < 3; ++k) m.ingombro[k] = hi[k] - lo[k];
    REQUIRE(t["corpo"].is_table());
    m.volume = t["corpo"]["volume_m3"].value_or(0.0), m.massa = t["corpo"]["massa_kg"].value_or(0.0), m.solidi = t["corpo"]["solidi"].value_or(0L);
    return m;
}
}  // namespace

TEST_CASE("strumenti 123: ogni modello usato nel mondo sta nell'elenco dei congelati") {
    const auto congelati = elenco();
    const auto usati = usati_nei_dati();
    CHECK(usati.size() > 300);   // se le chiavi dei dati cambiassero nome, qui non si troverebbe più niente
    for (const auto& u : usati) {
        CAPTURE(u);
        CHECK(congelati.contains(u));
    }
}

TEST_CASE("strumenti 123: i modelli congelati hanno il loro corpo e le misure di sempre") {
    for (const auto& [nome, atteso] : elenco()) {
        CAPTURE(nome);
        REQUIRE(fs::exists(file_di(nome)));
        const Misure m = misura(nome);
        for (std::size_t k = 0; k < 3; ++k) CHECK(std::abs(m.ingombro[k] - atteso.ingombro[k]) < 0.0006);
        CHECK(std::abs(m.volume - atteso.volume) < 0.0006);
        CHECK(std::abs(m.massa - atteso.massa) < 0.06);
        CHECK(m.solidi == atteso.solidi);
    }
}
