#include "spille.hpp"

#include <algorithm>
#include <cmath>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "tavolo.hpp"

namespace prizrak {

namespace {

std::uint32_t crc32(const std::uint8_t* p, std::size_t n) {
    std::uint32_t c = 0xffffffffu;
    for (std::size_t i = 0; i < n; ++i) {
        c ^= p[i];
        for (int k = 0; k < 8; ++k) c = (c >> 1) ^ (0xedb88320u & (0u - (c & 1u)));
    }
    return ~c;
}

}  // namespace

Spille Spille::carica(const std::string& file) {
    std::ifstream f(file, std::ios::binary);
    if (!f) throw std::runtime_error("impossibile aprire " + file);
    const std::vector<std::uint8_t> b{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    const auto no = [&](const char* che) { throw std::runtime_error(file + ": " + che); };
    const auto u16 = [&](std::size_t p) { return static_cast<std::uint32_t>(b[p] | (b[p + 1] << 8)); };
    const auto u32 = [&](std::size_t p) { return u16(p) | (u16(p + 2) << 16); };
    constexpr std::size_t TESTA = 16, SCHEDA = 32, PUNTI = static_cast<std::size_t>(LATO) * LATO;
    if (b.size() < TESTA || b[0] != 'S' || b[1] != 'P' || b[2] != 'I' || b[3] != 'L') no("non è un file SPIL");
    if (b[4] != 1 || b[5] != LATO || b[6] != NIENTE) no("di una versione che il gioco non conosce");
    const std::size_t quante = u16(8), tutte = quante + u16(10);
    if (b.size() < TESTA + tutte * (SCHEDA + PUNTI)) no("file troncato");
    if (crc32(b.data() + TESTA, b.size() - TESTA) != u32(12)) no("il CRC non torna");
    Spille s;
    for (std::size_t i = 0; i < tutte; ++i) {
        const std::size_t q = TESTA + i * SCHEDA, dove = u32(q + 28);
        if (dove > b.size() - PUNTI) no("una spilla è fuori dal file");
        Immagine pix(b.begin() + static_cast<std::ptrdiff_t>(dove), b.begin() + static_cast<std::ptrdiff_t>(dove + PUNTI));
        std::string id;
        for (std::size_t k = 0; k < 24 && b[q + k]; ++k) id += static_cast<char>(b[q + k]);
        const int categoria = b[q + 24], grado = b[q + 25];
        if (grado == 255) {
            if (categoria < static_cast<int>(s.nascoste_.size())) s.nascoste_[static_cast<std::size_t>(categoria)] = std::move(pix);
        } else {
            s.spille_.emplace(std::pair{id, grado}, std::move(pix));
        }
    }
    return s;
}

const Spille::Immagine* Spille::spilla(const std::string& id, int grado) const {
    const auto q = spille_.find({id, grado});
    return q == spille_.end() ? nullptr : &q->second;
}

const Spille::Immagine* Spille::nascosta(int categoria) const {
    if (categoria < 0 || categoria >= static_cast<int>(nascoste_.size()) || nascoste_[static_cast<std::size_t>(categoria)].empty()) return nullptr;
    return &nascoste_[static_cast<std::size_t>(categoria)];
}

Spille::Immagine Spille::a_matita(const Immagine& pix, double parte, const Palette& carta) {
    Immagine o(pix.size(), NIENTE);
    const auto c_e = [&](int x, int y) { return x >= 0 && y >= 0 && x < LATO && y < LATO && pix[static_cast<std::size_t>(y * LATO + x)] != NIENTE; };
    const int riga = LATO - static_cast<int>(std::lround(std::clamp(parte, 0.0, 1.0) * LATO));   // da qui in giù è già colorata
    for (int y = 0; y < LATO; ++y)
        for (int x = 0; x < LATO; ++x) {
            if (!c_e(x, y)) continue;
            const std::size_t k = static_cast<std::size_t>(y * LATO + x);
            if (y >= riga) {
                o[k] = pix[k];
                continue;
            }
            const bool bordo = !c_e(x - 1, y) || !c_e(x + 1, y) || !c_e(x, y - 1) || !c_e(x, y + 1);
            const auto q = carta.rgb(pix[k]);
            const double lum = (0.299 * q[0] + 0.587 * q[1] + 0.114 * q[2]) / 255.0;
            const double v = 8.6 + lum * 5.4 + BAYER4[y & 3][x & 3] / 16.0 * 0.9;
            o[k] = static_cast<std::uint8_t>(bordo ? tinta::GRAFITE + 1 : tinta::FOGLIO + std::clamp(static_cast<int>(std::floor(v)), 7, 15));
        }
    return o;
}

Spille::Immagine Spille::doppia(const Immagine& pix, int lato) {
    Immagine o(pix.size() * 4, NIENTE);
    const auto p = [&](int x, int y) { return pix[static_cast<std::size_t>(std::clamp(y, 0, lato - 1) * lato + std::clamp(x, 0, lato - 1))]; };
    for (int y = 0; y < lato; ++y)
        for (int x = 0; x < lato; ++x) {
            const std::uint8_t e = p(x, y), su = p(x, y - 1), giu = p(x, y + 1), sx = p(x - 1, y), dx = p(x + 1, y);
            const bool spigolo = su != giu && sx != dx;
            const auto metti = [&](int a, int b, std::uint8_t c) { o[static_cast<std::size_t>((2 * y + b) * 2 * lato + 2 * x + a)] = c; };
            metti(0, 0, spigolo && sx == su ? sx : e), metti(1, 0, spigolo && su == dx ? dx : e);
            metti(0, 1, spigolo && sx == giu ? sx : e), metti(1, 1, spigolo && giu == dx ? dx : e);
        }
    return o;
}

void Spille::posa(Tela& t, int x, int y, const Immagine& pix, int lato, int ombra) {
    const auto passata = [&](int d, int colore) {
        for (int j = 0; j < lato; ++j)
            for (int i = 0; i < lato; ++i) {
                const std::uint8_t c = pix[static_cast<std::size_t>(j * lato + i)];
                const int xx = x + i + d, yy = y + j + d;
                if (c == NIENTE || xx < 0 || yy < 0 || xx >= t.larghezza() || yy >= t.altezza()) continue;
                t.pixel(xx, yy, colore < 0 ? c : static_cast<std::uint8_t>(colore));
            }
    };
    if (ombra >= 0) passata(2, ombra);
    passata(0, -1);
}

}  // namespace prizrak
