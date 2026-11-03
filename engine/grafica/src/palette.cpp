#include "grafica/palette.hpp"

#include <fstream>
#include <iterator>
#include <stdexcept>

namespace prizrak {

namespace {
std::vector<std::uint8_t> leggi_tutto(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("impossibile aprire " + percorso);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
}  // namespace

Palette Palette::carica(const std::string& percorso) {
    const auto b = leggi_tutto(percorso);
    if (b.size() != 768) throw std::runtime_error(percorso + ": una palette deve avere 768 byte");
    Palette p;
    std::copy(b.begin(), b.end(), p.dati_.begin());
    return p;
}

Colormap Colormap::carica(const std::string& percorso, int livelli) {
    auto b = leggi_tutto(percorso);
    if (b.size() != static_cast<std::size_t>(livelli) * 256)
        throw std::runtime_error(percorso + ": dimensione diversa da livelli × 256");
    Colormap c;
    c.livelli_ = livelli;
    c.dati_ = std::move(b);
    return c;
}

}  // namespace prizrak
