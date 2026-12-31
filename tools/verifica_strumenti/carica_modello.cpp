// Il motore carica un modello appena scritto? Uso: carica_modello FILE.toml MASSA_KG VOLUME_M3. Lo compila verifica.sh, non CMake.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>

#include "grafica/modello.hpp"

int main(int argc, char** argv) {
    if (argc != 4) return 2;
    try {
        const auto m = prizrak::Modello::carica(argv[1]);
        std::printf("il motore l'ha caricato: %s, %zu facce, %.1f kg, %.3f m3\n", m.nome.c_str(), m.facce.size(), m.massa_kg, m.volume_m3);
        return !m.facce.empty() && std::abs(m.massa_kg - std::atof(argv[2])) < 0.1 && std::abs(m.volume_m3 - std::atof(argv[3])) < 0.001 ? 0 : 1;
    } catch (const std::exception& e) {
        std::printf("non si carica: %s\n", e.what());
        return 1;
    }
}
