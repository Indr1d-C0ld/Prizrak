#include "grafica/caratteri.hpp"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

#include "grafica/tela.hpp"

namespace prizrak {

std::vector<char32_t> decodifica_utf8(std::string_view s) {
    std::vector<char32_t> out;
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        int n = b < 0x80 ? 0 : (b >> 5) == 0x6 ? 1 : (b >> 4) == 0xe ? 2 : (b >> 3) == 0x1e ? 3 : -1;
        if (n < 0 || i + static_cast<std::size_t>(n) >= s.size() + (n == 0 ? 1 : 0)) {   // byte non valido: «?»
            out.push_back(U'?');
            ++i;
            continue;
        }
        char32_t c = n == 0 ? b : static_cast<char32_t>(b & (0x3f >> n));
        for (int k = 1; k <= n; ++k) c = (c << 6) | (static_cast<unsigned char>(s[i + k]) & 0x3f);
        out.push_back(c);
        i += static_cast<std::size_t>(n) + 1;
    }
    return out;
}

void SpiaScritte::posa(int x, int y, int w, int h, bool copre) {
    if (copre) {
        std::erase_if(scritte, [&](const Scritta& s) { return s.x >= x && s.y >= y && s.x + s.w <= x + w && s.y + s.h <= y + h; });
        for (const Scritta& s : scritte)
            if (s.x < x + w && x < s.x + s.w && s.y < y + h && y < s.y + s.h) tagliate.push_back(s);
        std::erase_if(fogli, [&](const Foglio& s) { return s.x >= x && s.y >= y && s.x + s.w <= x + w && s.y + s.h <= y + h; });
    }
    fogli.push_back({x, y, w, h});
}

std::string frazioni_decimali(std::string_view s) {
    std::string out;
    out.reserve(s.size() + 4);
    for (std::size_t i = 0; i < s.size(); ++i) {
        // ¼ ½ ¾ sono U+00BC, BD, BE: due byte, C2 e l'ultimo
        const auto b = static_cast<unsigned char>(s[i]);
        const auto c = i + 1 < s.size() ? static_cast<unsigned char>(s[i + 1]) : 0;
        if (b == 0xC2 && c >= 0xBC && c <= 0xBE) {
            if (out.empty() || out.back() < '0' || out.back() > '9') out += '0';
            out += c == 0xBC ? ",25" : c == 0xBD ? ",5" : ",75";
            ++i;
        } else {
            out += s[i];
        }
    }
    return out;
}

Carattere Carattere::carica(const std::string& percorso) {
    std::ifstream f(percorso, std::ios::binary);
    if (!f) throw std::runtime_error("impossibile aprire " + percorso);
    const std::vector<std::uint8_t> b{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    std::size_t p = 0;
    auto serve = [&](std::size_t n) {
        if (p + n > b.size()) throw std::runtime_error(percorso + ": file troncato");
    };
    serve(11);
    if (b[0] != 'F' || b[1] != 'N' || b[2] != 'T' || b[3] != '2') throw std::runtime_error(percorso + ": non è FNT2");
    Carattere c;
    c.altezza_ = b[4];
    c.interlinea_ = b[5];
    c.spazio_ = b[6];
    c.spaziatura_ = b[7];
    c.monospazio_ = b[8];
    const int n = b[9] | (b[10] << 8);
    p = 11;
    for (int i = 0; i < n; ++i) {
        serve(7);
        const char32_t cp = static_cast<char32_t>(b[p] | (b[p + 1] << 8) | (b[p + 2] << 16) | (b[p + 3] << 24));
        Glifo g;
        g.w = b[p + 4];
        g.h = b[p + 5];
        g.riga = static_cast<std::int8_t>(b[p + 6]);
        p += 7;
        const std::size_t byte = static_cast<std::size_t>((g.w + 7) / 8) * static_cast<std::size_t>(g.h);
        serve(byte);
        g.bit.assign(b.begin() + static_cast<std::ptrdiff_t>(p), b.begin() + static_cast<std::ptrdiff_t>(p + byte));
        p += byte;
        c.glifi_.emplace(cp, std::move(g));
    }
    return c;
}

// le lettere cirilliche che hanno una sorella latina uguale: dove il carattere non le ha si scrivono con quella (0.76, le sigle russe della cabina)
static char32_t latina_uguale(char32_t c) {
    switch (c) {
        case U'А': return U'A'; case U'В': return U'B'; case U'Е': return U'E'; case U'К': return U'K'; case U'М': return U'M';
        case U'Н': return U'H'; case U'О': return U'O'; case U'Р': return U'P'; case U'С': return U'C'; case U'Т': return U'T';
        case U'У': return U'Y'; case U'Х': return U'X';
        // 1.14.0: le minuscole e le greche, per i nomi dei piloti
        case U'а': return U'a'; case U'е': return U'e'; case U'о': return U'o'; case U'р': return U'p'; case U'с': return U'c'; case U'у': return U'y';
        case U'х': return U'x'; case U'і': return U'i'; case U'І': return U'I'; case U'ј': return U'j'; case U'Ј': return U'J'; case U'ѕ': return U's'; case U'Ѕ': return U'S';
        case U'Α': return U'A'; case U'Β': return U'B'; case U'Γ': return U'Г'; case U'Ε': return U'E'; case U'Ζ': return U'Z'; case U'Η': return U'H';
        case U'Ι': return U'I'; case U'Κ': return U'K'; case U'Μ': return U'M'; case U'Ν': return U'N'; case U'Ο': return U'O'; case U'Π': return U'П';
        case U'Ρ': return U'P'; case U'Τ': return U'T'; case U'Υ': return U'Y'; case U'Φ': return U'Ф'; case U'Χ': return U'X'; case U'Ð': return U'Đ';
        case U'ο': return U'o'; case U'ν': return U'v';
        default: return 0;
    }
}

const Carattere::Glifo* Carattere::suo_glifo(char32_t c) const {
    if (const auto it = glifi_.find(c); it != glifi_.end()) return &it->second;
    if (const char32_t l = latina_uguale(c))
        if (const auto it = glifi_.find(l); it != glifi_.end()) return &it->second;
    return nullptr;
}

const Carattere::Glifo* Carattere::glifo(char32_t c) const {
    if (const Glifo* g = suo_glifo(c)) return g;
    if (const auto it = glifi_.find(U'?'); it != glifi_.end()) return &it->second;
    return nullptr;
}

bool Carattere::sa_scrivere(std::string_view testo) const {
    const auto v = decodifica_utf8(testo);
    return std::all_of(v.begin(), v.end(), [this](char32_t c) { return c == U' ' || suo_glifo(c); });
}

std::vector<char32_t> Carattere::lettere(std::string_view testo) const {
    std::vector<char32_t> v = decodifica_utf8(testo);
    for (const char32_t c : v)
        if (c >= U'¼' && c <= U'¾' && !ha(c)) return decodifica_utf8(frazioni_decimali(testo));
    return v;
}

int Carattere::avanzamento(char32_t c) const {
    if (c == U' ') return monospazio_ ? monospazio_ : spazio_;
    if (monospazio_) return monospazio_;
    const Glifo* g = glifo(c);
    return g ? g->w + spaziatura_ : spazio_;
}

int Carattere::misura(std::string_view testo) const {
    int w = 0;
    for (const char32_t c : lettere(testo)) w += avanzamento(c);
    return testo.empty() || monospazio_ ? w : w - spaziatura_;
}

Carattere::Ingombro Carattere::ingombro(std::string_view testo) const {
    int x = 0, x0 = 0, x1 = -1, y0 = 0, y1 = -1;
    for (const char32_t c : lettere(testo)) {
        if (c != U' ')
            if (const Glifo* g = glifo(c)) {
                const int dx = monospazio_ ? (monospazio_ - g->w) / 2 : 0;
                for (int yy = 0; yy < g->h; ++yy)
                    for (int xx = 0; xx < g->w; ++xx)
                        if (g->acceso(xx, yy)) {
                            const int px = x + dx + xx, py = g->riga + yy;
                            if (x1 < x0) x0 = x1 = px, y0 = y1 = py;
                            x0 = std::min(x0, px), x1 = std::max(x1, px), y0 = std::min(y0, py), y1 = std::max(y1, py);
                        }
            }
        x += avanzamento(c);
    }
    if (x1 < x0) return {};
    return {x0, y0, x1 - x0 + 1, y1 - y0 + 1};
}

int Carattere::disegna(Tela& t, int x, int y, std::string_view testo, std::uint8_t colore, Allinea a,
                       std::optional<std::uint8_t> ombra) const {
    if (a == Allinea::destra) x -= misura(testo);
    else if (a == Allinea::centro) x -= misura(testo) / 2;
    if (spia_scritte)
        if (const Ingombro i = ingombro(testo); i.w > 0) {
            const Rettangolo& r = t.ritaglio();
            // l'ingombro è quello che si vede: ciò che il riquadro taglia non c'è, e una scritta tutta fuori nemmeno
            const int x0 = std::max(x + i.dx, r.x), y0 = std::max(y + i.dy, r.y), x1 = std::min(x + i.dx + i.w, r.x + r.w), y1 = std::min(y + i.dy + i.h, r.y + r.h);
            const bool ritagliata = r.w < LARGHEZZA_TELA || r.h < ALTEZZA_TELA;
            if (!ritagliata) spia_scritte->scritte.push_back({x + i.dx, y + i.dy, i.w, i.h, std::string(testo), false});
            else if (x0 < x1 && y0 < y1) spia_scritte->scritte.push_back({x0, y0, x1 - x0, y1 - y0, std::string(testo), true});
        }
    for (const char32_t c : lettere(testo)) {
        if (c != U' ') {
            if (const Glifo* g = glifo(c)) {
                const int dx = monospazio_ ? (monospazio_ - g->w) / 2 : 0;
                for (int pass = ombra ? 0 : 1; pass < 2; ++pass) {
                    const int o = pass == 0 ? 1 : 0;
                    const std::uint8_t col = pass == 0 ? *ombra : colore;
                    for (int yy = 0; yy < g->h; ++yy)
                        for (int xx = 0; xx < g->w; ++xx)
                            if (g->acceso(xx, yy)) t.pixel(x + dx + xx + o, y + g->riga + yy + o, col);
                }
            }
        }
        x += avanzamento(c);
    }
    return x;
}

}  // namespace prizrak
