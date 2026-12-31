#include "grafica/popolamento.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <numeric>
#include <stdexcept>

#include "grafica/camera.hpp"
#include "grafica/palette.hpp"
#include "nucleo/terreno.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
constexpr int LATO_BLOCCO = 32;                    // celle di terreno per lato, come i blocchi della resa
constexpr double RAGGIO_BLOCCO = 32 * 90.0 * 0.72;   // m, dal centro all'angolo e un po' oltre
constexpr double RAGGIO_CASA = 7.0;                // m: sotto un punto questa non si vede più, e il blocco non si genera
constexpr int MAX_GENERATI = 256;                  // blocchi tenuti in memoria
// Pixel di raggio sullo schermo per scegliere il dettaglio. Oltre quei numeri si passa al livello sotto: il tetto del costo di un fotogramma
constexpr double PX_PIENO = 28.0, PX_MEDIO = 9.0, PX_BASSO = 2.5, PX_PUNTO = 0.6;
constexpr std::size_t MAX_PIENI = 90, MAX_MEDI = 380, MAX_BASSI = 1500, MAX_PUNTI = 24000;
constexpr double OMBRA_M = 700.0;
constexpr std::size_t MAX_OMBRE = 60;
constexpr std::size_t MAX_RISERVA = 300;
constexpr double LARGHEZZA[] = {28.0, 9.0, 6.0, 7.0};      // m: autostrada, statale, secondaria, ferrovia
constexpr double PORTATA_STRADA[] = {16000.0, 9000.0, 6000.0, 6000.0};

std::uint32_t rimescola(std::uint32_t x) {   // murmur3, il finale: basta a un seme per cella
    x ^= x >> 16;
    x *= 0x85ebca6bu;
    x ^= x >> 13;
    x *= 0xc2b2ae35u;
    x ^= x >> 16;
    return x;
}

template <typename T>
T leggi(const char*& p, const char* fine) {
    if (fine - p < static_cast<std::ptrdiff_t>(sizeof(T))) throw std::runtime_error("data/mondo/mondo.bin: file corto");
    T v;
    std::memcpy(&v, p, sizeof(T));
    p += sizeof(T);
    return v;
}

double area_faccia(const Modello& m, const std::vector<int>& fc) {
    const auto v = [&](int i, int k) { return static_cast<double>(m.vertici[static_cast<std::size_t>(i) * 3 + static_cast<std::size_t>(k)]); };
    double nx = 0, ny = 0, nz = 0;
    for (std::size_t i = 1; i + 1 < fc.size(); ++i) {
        const double ax = v(fc[i], 0) - v(fc[0], 0), ay = v(fc[i], 1) - v(fc[0], 1), az = v(fc[i], 2) - v(fc[0], 2);
        const double bx = v(fc[i + 1], 0) - v(fc[0], 0), by = v(fc[i + 1], 1) - v(fc[0], 1), bz = v(fc[i + 1], 2) - v(fc[0], 2);
        nx += ay * bz - az * by, ny += az * bx - ax * bz, nz += ax * by - ay * bx;
    }
    return 0.5 * std::sqrt(nx * nx + ny * ny + nz * nz);
}

// Il modello con le sole facce più grandi per ogni verso, senza quelle poggiate a terra: da lontano basta la sagoma, ma da tutti i lati. Niente parti mobili
std::unique_ptr<Modello> semplificato(const Modello& m, std::size_t quante) {
    std::vector<std::pair<double, int>> versi[5];   // ±x, ±y, sopra
    const auto v = [&](int i, int k) { return static_cast<double>(m.vertici[static_cast<std::size_t>(i) * 3 + static_cast<std::size_t>(k)]); };
    for (int i = 0; i < static_cast<int>(m.facce.size()); ++i) {
        const auto& fc = m.facce[static_cast<std::size_t>(i)];
        bool a_terra = true;
        for (const int w : fc)
            if (m.vertici[static_cast<std::size_t>(w) * 3 + 2] > 0.02f) a_terra = false;
        if (a_terra || fc.size() < 3) continue;
        const double ax = v(fc[1], 0) - v(fc[0], 0), ay = v(fc[1], 1) - v(fc[0], 1), az = v(fc[1], 2) - v(fc[0], 2);
        const double bx = v(fc[2], 0) - v(fc[0], 0), by = v(fc[2], 1) - v(fc[0], 1), bz = v(fc[2], 2) - v(fc[0], 2);
        const double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        const int verso = std::abs(nz) >= std::abs(nx) && std::abs(nz) >= std::abs(ny) ? 4 : std::abs(nx) >= std::abs(ny) ? (nx > 0 ? 0 : 1) : (ny > 0 ? 2 : 3);
        versi[verso].push_back({-area_faccia(m, fc), i});
    }
    std::vector<std::pair<double, int>> ordine;
    for (auto& l : versi) std::sort(l.begin(), l.end());
    for (std::size_t k = 0; ordine.size() < quante; ++k) {
        bool qualcosa = false;
        for (auto& l : versi)
            if (k < l.size() && ordine.size() < quante) {
                ordine.push_back(l[k]);
                qualcosa = true;
            }
        if (!qualcosa) break;
    }
    std::sort(ordine.begin(), ordine.end());
    auto b = std::make_unique<Modello>();
    b->nome = m.nome;
    b->categoria = m.categoria;
    b->materiali = m.materiali;
    b->raggio = m.raggio;
    b->massa_kg = m.massa_kg;
    b->volume_m3 = m.volume_m3;
    b->chiuso = true;
    std::vector<int> nuovo(m.vertici.size() / 3, -1);
    for (const auto& [area, i] : ordine) {
        std::vector<int> fc;
        for (const int w : m.facce[static_cast<std::size_t>(i)]) {
            auto& n = nuovo[static_cast<std::size_t>(w)];
            if (n < 0) {
                n = static_cast<int>(b->vertici.size() / 3);
                for (int k = 0; k < 3; ++k) b->vertici.push_back(m.vertici[static_cast<std::size_t>(w) * 3 + static_cast<std::size_t>(k)]);
            }
            fc.push_back(n);
        }
        b->facce.push_back(std::move(fc));
        b->materiale_faccia.push_back(m.materiale_faccia[static_cast<std::size_t>(i)]);
    }
    return b;
}

// Un edificio che riempie il suo ingombro, da lontano, è una scatola col tetto: otto facce invece di una manciata di muri e di strisce di finestre. nullptr se non è così:
// una chiesa, che ha la torre, o un sito fatto di più edifici, tengono le facce più grandi
std::unique_ptr<Modello> scatola(const Modello& m) {
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f, H = 0.0f;
    for (std::size_t i = 0; i + 2 < m.vertici.size(); i += 3) {
        x0 = std::min(x0, m.vertici[i]), x1 = std::max(x1, m.vertici[i]);
        y0 = std::min(y0, m.vertici[i + 1]), y1 = std::max(y1, m.vertici[i + 1]);
        H = std::max(H, m.vertici[i + 2]);
    }
    if (H < 1.0f || x1 <= x0 || y1 <= y0) return nullptr;
    const auto vert = [&](int i, int k) { return static_cast<double>(m.vertici[static_cast<std::size_t>(i) * 3 + static_cast<std::size_t>(k)]); };
    double sopra = 0.0, sopra_z = 0.0, pendente = 0.0;
    std::vector<double> muri(m.materiali.size(), 0.0), tetti(m.materiali.size(), 0.0);
    for (std::size_t i = 0; i < m.facce.size(); ++i) {
        const auto& fc = m.facce[i];
        if (fc.size() < 3) continue;
        const double ax = vert(fc[1], 0) - vert(fc[0], 0), ay = vert(fc[1], 1) - vert(fc[0], 1), az = vert(fc[1], 2) - vert(fc[0], 2);
        const double bx = vert(fc[2], 0) - vert(fc[0], 0), by = vert(fc[2], 1) - vert(fc[0], 1), bz = vert(fc[2], 2) - vert(fc[0], 2);
        double nx = ay * bz - az * by, ny = az * bx - ax * bz, nz = ax * by - ay * bx;
        const double nn = std::max(std::sqrt(nx * nx + ny * ny + nz * nz), 1e-9);
        nz /= nn;
        const double area = area_faccia(m, fc);
        const auto mat = static_cast<std::size_t>(m.materiale_faccia[i]);
        if (nz > 0.3) {
            double zm = 0.0;
            for (const int w : fc) zm += vert(w, 2);
            sopra += area * nz;
            sopra_z += area * nz * zm / static_cast<double>(fc.size());
            tetti[mat] += area;
            if (nz < 0.95) pendente += area;
        } else if (std::abs(nz) < 0.3) {
            muri[mat] += area;
        }
    }
    const double impronta = static_cast<double>(x1 - x0) * (y1 - y0);
    // le facce di sopra coprono l'impronta, senza contare quelle sovrapposte, e stanno in alto
    if (sopra < 0.55 * impronta || sopra_z / std::max(sopra, 1e-9) < 0.55 * H) return nullptr;
    auto b = std::make_unique<Modello>();
    b->nome = m.nome;
    b->categoria = m.categoria;
    b->materiali = m.materiali;
    b->raggio = m.raggio;
    b->massa_kg = m.massa_kg;
    b->volume_m3 = m.volume_m3;
    b->chiuso = true;
    const int mat_muro = static_cast<int>(std::max_element(muri.begin(), muri.end()) - muri.begin());
    const int mat_tetto = static_cast<int>(std::max_element(tetti.begin(), tetti.end()) - tetti.begin());
    const bool a_falde = pendente > 0.5 * sopra;
    const float h = a_falde ? H * 0.62f : H;
    const bool lungo_x = x1 - x0 >= y1 - y0;
    // tutto nel riferimento del colmo (u lungo il colmo); se il colmo sta lungo y, scambiare gli assi rovescia il verso delle facce
    const float u0 = lungo_x ? x0 : y0, u1 = lungo_x ? x1 : y1, w0 = lungo_x ? y0 : x0, w1 = lungo_x ? y1 : x1, wm = 0.5f * (w0 + w1);
    const auto faccia = [&](std::initializer_list<std::array<float, 3>> pti, int mat) {
        std::vector<int> fc;
        for (const auto& p : pti) {
            fc.push_back(static_cast<int>(b->vertici.size() / 3));
            b->vertici.push_back(lungo_x ? p[0] : p[1]);
            b->vertici.push_back(lungo_x ? p[1] : p[0]);
            b->vertici.push_back(p[2]);
        }
        if (!lungo_x) std::reverse(fc.begin(), fc.end());
        b->facce.push_back(std::move(fc));
        b->materiale_faccia.push_back(mat);
    };
    faccia({{u1, w0, 0}, {u1, w1, 0}, {u1, w1, h}, {u1, w0, h}}, mat_muro);
    faccia({{u0, w1, 0}, {u0, w0, 0}, {u0, w0, h}, {u0, w1, h}}, mat_muro);
    faccia({{u1, w1, 0}, {u0, w1, 0}, {u0, w1, h}, {u1, w1, h}}, mat_muro);
    faccia({{u0, w0, 0}, {u1, w0, 0}, {u1, w0, h}, {u0, w0, h}}, mat_muro);
    if (a_falde) {
        faccia({{u0, w0, h}, {u1, w0, h}, {u1, wm, H}, {u0, wm, H}}, mat_tetto);
        faccia({{u1, w1, h}, {u0, w1, h}, {u0, wm, H}, {u1, wm, H}}, mat_tetto);
        faccia({{u1, w0, h}, {u1, w1, h}, {u1, wm, H}}, mat_muro);
        faccia({{u0, w1, h}, {u0, w0, h}, {u0, wm, H}}, mat_muro);
    } else {
        faccia({{u0, w0, h}, {u1, w0, h}, {u1, w1, h}, {u0, w1, h}}, mat_tetto);
    }
    return b;
}
}  // namespace

std::shared_ptr<Popolamento> Popolamento::carica(const std::string& dati, const Terreno& terreno) {
    auto out = std::make_shared<Popolamento>();
    Popolamento& d = *out;
    d.t_ = &terreno;
    const std::string percorso = dati + "/mondo/mondo.bin";
    if (!std::filesystem::exists(percorso)) return out;
    std::ifstream f(percorso, std::ios::binary);
    const std::string buf((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    const char* p = buf.data();
    const char* const fine = p + buf.size();
    if (buf.size() < 8 || std::memcmp(p, "MON1", 4) != 0) throw std::runtime_error(percorso + ": formato sconosciuto");
    p += 4;

    d.lato_ = terreno.lato();
    // le celle del file contano dai dati, senza il margine che il terreno ci mette attorno
    d.x0_ = terreno.ovest() + d.lato_ / 2.0;
    d.y0_ = terreno.nord() - d.lato_ / 2.0;
    d.bc_ = terreno.colonne() / LATO_BLOCCO + 1;
    d.br_ = terreno.righe() / LATO_BLOCCO + 1;
    d.blocchi_.resize(static_cast<std::size_t>(d.bc_) * d.br_);

    std::vector<std::string> nomi(leggi<std::uint32_t>(p, fine));
    for (auto& n : nomi) {
        const auto l = leggi<std::uint16_t>(p, fine);
        if (fine - p < l) throw std::runtime_error(percorso + ": file corto");
        n.assign(p, l);
        p += l;
    }
    const auto indice_modello = [&](const std::string& nome) {
        const auto it = std::find(nomi.begin(), nomi.end(), nome);
        if (it != nomi.end()) return static_cast<std::uint16_t>(it - nomi.begin());
        nomi.push_back(nome);
        return static_cast<std::uint16_t>(nomi.size() - 1);
    };

    // le ricette, prima dei modelli: i loro nomi vanno caricati
    if (const std::string pr = dati + "/mondo/ricette.toml"; std::filesystem::exists(pr)) {
        toml::table t;
        try {
            t = toml::parse_file(pr);
        } catch (const toml::parse_error& e) {
            throw std::runtime_error(pr + ": " + std::string(e.description()));
        }
        d.ricette_.resize(16);
        if (const auto* cod = t["codice"].as_array())
            for (const auto& n : *cod) {
                const auto* s = n.as_table();
                if (!s) continue;
                Ricetta& r = d.ricette_.at(static_cast<std::size_t>((*s)["id"].value_or(0)));
                r.posti = (*s)["posti"].value_or(0);
                r.pieno = (*s)["pieno"].value_or(0.0);
                if (const auto* v = (*s)["voci"].as_array())
                    for (const auto& e : *v) {
                        const auto* a = e.as_array();
                        if (!a || a->size() != 2) continue;
                        const double peso = (*a)[1].value_or(0.0);
                        r.voci.push_back({indice_modello((*a)[0].value_or(std::string{})), peso});
                        r.totale += peso;
                    }
            }
    }

    if (const std::string pr = dati + "/mondo/traffico.toml"; std::filesystem::exists(pr)) {
        toml::table t;
        try {
            t = toml::parse_file(pr);
        } catch (const toml::parse_error& e) {
            throw std::runtime_error(pr + ": " + std::string(e.description()));
        }
        if (const auto* lista = t["flusso"].as_array())
            for (const auto& n : *lista) {
                const auto* s = n.as_table();
                if (!s) continue;
                Flusso f;
                f.genere = (*s)["genere"].value_or(0);
                f.rdt = (*s)["rdt"].value_or(false);
                f.v = (*s)["km_h"].value_or(60.0) / 3.6;
                f.passo_m = 1000.0 / std::max((*s)["per_km"].value_or(1.0), 1e-3);
                f.vagoni = (*s)["vagoni"].value_or(0);
                if (f.vagoni > 0) f.vagone = indice_modello((*s)["vagone"].value_or(std::string{}));
                if (const auto* v = (*s)["voci"].as_array())
                    for (const auto& e : *v) {
                        const auto* a = e.as_array();
                        if (!a || a->size() != 2) continue;
                        const double peso = (*a)[1].value_or(0.0);
                        f.voci.push_back({indice_modello((*a)[0].value_or(std::string{})), peso});
                        f.totale += peso;
                    }
                d.flussi_.push_back(std::move(f));
            }
    }

    const auto n_celle = leggi<std::uint32_t>(p, fine);
    d.n_celle_ = n_celle;
    for (std::uint32_t i = 0; i < n_celle; ++i) {
        const auto c = leggi<std::uint32_t>(p, fine);
        if (Blocco* b = d.blocco(static_cast<int>(c & 0xFFFu) / LATO_BLOCCO, static_cast<int>(c >> 12 & 0xFFFu) / LATO_BLOCCO)) b->celle.push_back(c);
    }
    const auto n_punti = leggi<std::uint32_t>(p, fine);
    d.n_punti_ = n_punti;
    std::vector<Cosa> punti(n_punti);
    for (auto& c : punti) {
        c.modello = leggi<std::uint16_t>(p, fine);
        c.prua = leggi<std::uint8_t>(p, fine);
        leggi<std::uint8_t>(p, fine);
        c.x = leggi<float>(p, fine);
        c.y = leggi<float>(p, fine);
    }
    const auto n_linee = leggi<std::uint32_t>(p, fine);
    for (std::uint32_t i = 0; i < n_linee; ++i) {
        const auto g = leggi<std::uint8_t>(p, fine);
        p += 3;
        const auto n = leggi<std::uint32_t>(p, fine);
        if (static_cast<std::size_t>(fine - p) < static_cast<std::size_t>(n) * 8) throw std::runtime_error(percorso + ": file corto");
        float ax = 0, ay = 0, fatta = 0.0f;
        for (std::uint32_t k = 0; k < n; ++k) {
            const float bx = leggi<float>(p, fine), by = leggi<float>(p, fine);
            if (k > 0) {
                // a pezzi di una cella al più, perché seguano il terreno
                const int passi = std::max(static_cast<int>(std::ceil(std::hypot(bx - ax, by - ay) / d.lato_)), 1);
                for (int s = 0; s < passi; ++s) {
                    const float u0 = static_cast<float>(s) / static_cast<float>(passi), u1 = static_cast<float>(s + 1) / static_cast<float>(passi);
                    const float tratto = std::hypot(bx - ax, by - ay);
                    Pezzo z{ax + (bx - ax) * u0, ay + (by - ay) * u0, ax + (bx - ax) * u1, ay + (by - ay) * u1, 0.0f, 0.0f, g, i, fatta + tratto * u0};
                    const int bc = static_cast<int>(std::floor((0.5 * (z.ax + z.bx) - d.x0_) / d.lato_ / LATO_BLOCCO));
                    const int br = static_cast<int>(std::floor((d.y0_ - 0.5 * (z.ay + z.by)) / d.lato_ / LATO_BLOCCO));
                    if (Blocco* b = d.blocco(bc, br)) {
                        b->strade.push_back(z);
                        ++d.n_pezzi_;
                    }
                }
            }
            if (k > 0) fatta += std::hypot(bx - ax, by - ay);
            ax = bx, ay = by;
        }
    }

    d.modelli_.reserve(nomi.size());
    for (const std::string& n : nomi) d.modelli_.push_back(carica_modello(dati, n));
    d.n_modelli_base_ = d.modelli_.size();
    for (const auto& c : punti) {
        if (c.modello >= d.modelli_.size()) throw std::runtime_error(percorso + ": modello sconosciuto");
        if (Blocco* b = d.blocco(static_cast<int>(std::floor((c.x - d.x0_) / d.lato_ / LATO_BLOCCO)), static_cast<int>(std::floor((d.y0_ - c.y) / d.lato_ / LATO_BLOCCO)))) {
            b->punti.push_back(c);
            b->altezza = std::max(b->altezza, d.modelli_[c.modello].altezza);
        }
    }
    d.carica_lotti(dati);   // 1.16.0: in coda, senza toccare niente di quel che c'è
    return out;
}

Popolamento::ModelloMondo Popolamento::carica_modello(const std::string& dati, const std::string& nome) {
    ModelloMondo m;
    m.nome = nome;
    m.pieno = std::make_unique<Modello>(Modello::carica(dati + "/modelli/" + nome + ".toml"));
    m.pieno->chiuso = true;
    // Niente colori fissi nel mondo: un tetto o una gru sono vernice, e di notte non restano accesi
    for (auto& mat : m.pieno->materiali) mat.fisso = false;
    if (auto sc = scatola(*m.pieno)) {
        m.medio = semplificato(*m.pieno, 36);
        m.basso = std::move(sc);
    } else {
        m.medio = semplificato(*m.pieno, 36);
        m.basso = semplificato(*m.pieno, 12);
    }
    m.raggio = m.pieno->raggio;
    for (std::size_t k = 2; k < m.pieno->vertici.size(); k += 3) {
        m.altezza = std::max(m.altezza, m.pieno->vertici[k]);
        m.largo = std::max({m.largo, std::abs(m.pieno->vertici[k - 2]), std::abs(m.pieno->vertici[k - 1])});
    }
    // il colore da lontano: quello della faccia più grande, fra quelle di sopra
    if (!m.basso->facce.empty()) {
        const auto& mat = m.basso->materiali[static_cast<std::size_t>(m.basso->materiale_faccia[0])];
        m.colore = mat.indice;
        m.fisso = mat.fisso;
    }
    return m;
}

std::uint32_t Popolamento::blocco_sotto(double x, double y) const {
    const int c = static_cast<int>(std::floor((x - x0_) / lato_ / LATO_BLOCCO)), r = static_cast<int>(std::floor((y0_ - y) / lato_ / LATO_BLOCCO));
    return c < 0 || r < 0 || c >= bc_ || r >= br_ ? 0xFFFFFFFFu : static_cast<std::uint32_t>(r) * static_cast<std::uint32_t>(bc_) + static_cast<std::uint32_t>(c);
}

Popolamento::CorpoVicino Popolamento::vicino(std::uint32_t n_blocco, std::uint32_t indice, const Cosa& o, int parte) const {
    const ModelloMondo& m = modelli_[o.modello];
    return {n_blocco, indice, o.x, o.y, o.z, m.pieno.get(), &m.nome, m.altezza, m.largo, o.prua * 360.0f / 256.0f, parte};
}

float Popolamento::quota_sotto(double x, double y, double raggio) const {
    // La quota più bassa sotto l'ingombro: su un pendio il modello si interra un poco invece di restare sospeso
    const double r = std::min(raggio, 14.0);
    double z = t_->quota(x, y);
    for (const auto& [a, b] : {std::pair{r, 0.0}, std::pair{-r, 0.0}, std::pair{0.0, r}, std::pair{0.0, -r}}) z = std::min(z, t_->quota(x + a, y + b));
    return static_cast<float>(z);
}

void Popolamento::prepara_punti(Blocco& b) {
    if (b.quote) return;
    b.quote = true;
    for (auto& c : b.punti) c.z = quota_sotto(c.x, c.y, modelli_[c.modello].raggio);
    for (auto& z : b.strade) {
        z.az = static_cast<float>(t_->quota(z.ax, z.ay)) + 0.4f;
        z.bz = static_cast<float>(t_->quota(z.bx, z.by)) + 0.4f;
    }
}

void Popolamento::genera_celle(Blocco& b) {
    b.usato = giro_;
    if (b.fatte) return;
    b.fatte = true;
    b.generate.clear();
    for (const std::uint32_t c : b.celle) {
        const int col = static_cast<int>(c & 0xFFFu), rig = static_cast<int>(c >> 12 & 0xFFFu), cod = static_cast<int>(c >> 24 & 0xFu), dir = static_cast<int>(c >> 28);
        if (static_cast<std::size_t>(cod) >= ricette_.size()) continue;
        const Ricetta& r = ricette_[static_cast<std::size_t>(cod)];
        if (r.posti <= 0 || r.totale <= 0.0) continue;
        const int lato_posti = std::max(static_cast<int>(std::ceil(std::sqrt(r.posti))), 1);
        std::uint32_t h = rimescola(static_cast<std::uint32_t>(col) * 4099u + static_cast<std::uint32_t>(rig) * 65521u + 1986u);
        const auto caso = [&]() {
            h = rimescola(h + 0x9E3779B9u);
            return (h & 0xFFFFFFu) / 16777216.0;
        };
        for (int k = 0; k < r.posti; ++k) {
            if (caso() >= r.pieno) {
                caso(), caso(), caso();
                continue;
            }
            double scelta = caso() * r.totale;
            std::uint16_t mod = r.voci.back().first;
            for (const auto& [m, peso] : r.voci) {
                if (scelta < peso) {
                    mod = m;
                    break;
                }
                scelta -= peso;
            }
            const double passo = lato_ / lato_posti;
            const double u = (k % lato_posti + 0.2 + 0.6 * caso()) * passo - lato_ / 2, v = (k / lato_posti + 0.2 + 0.6 * caso()) * passo - lato_ / 2;
            // la casa guarda la strada: la direzione del settore, di fianco o di testa; una rotazione piccola, perché non stiano in fila come soldati
            const double pr = dir * 11.25 + (caso() < 0.5 ? 0.0 : 90.0);
            Cosa o;
            o.modello = mod;
            o.prua = static_cast<std::uint8_t>(static_cast<int>(pr / 360.0 * 256.0) & 0xFF);
            o.x = static_cast<float>(x0_ + col * lato_ + u);
            o.y = static_cast<float>(y0_ - rig * lato_ + v);
            const ModelloMondo& mm = modelli_[mod];
            o.z = quota_sotto(o.x, o.y, mm.raggio);
            if (std::abs(static_cast<double>(t_->quota(o.x, o.y)) - o.z) > 10.0) continue;   // su una scarpata non si costruisce
            // Sulla carreggiata no: si tiene lontano dai pezzi di strada del blocco
            bool sulla = false;
            for (const Pezzo& z : b.strade) {
                const float ux = z.bx - z.ax, uy = z.by - z.ay, n2 = std::max(ux * ux + uy * uy, 1.0f);
                const float t = std::clamp(((o.x - z.ax) * ux + (o.y - z.ay) * uy) / n2, 0.0f, 1.0f);
                const float qx = o.x - (z.ax + t * ux), qy = o.y - (z.ay + t * uy);
                const float lim = static_cast<float>(LARGHEZZA[std::min(z.genere & 15, 3)] / 2.0 + std::min<double>(mm.raggio, 14.0));
                if (qx * qx + qy * qy < lim * lim) {
                    sulla = true;
                    break;
                }
            }
            if (!sulla) b.generate.push_back(o);
        }
    }
    if (++generati_ > MAX_GENERATI) {
        // via i meno usati di recente: si rifanno uguali, perché il seme è della cella
        std::vector<std::pair<std::uint32_t, Blocco*>> fatti;
        for (auto& bl : blocchi_)
            if (bl.fatte && &bl != &b) fatti.push_back({bl.usato, &bl});
        std::sort(fatti.begin(), fatti.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
        for (std::size_t i = 0; i < fatti.size() / 4; ++i) {
            fatti[i].second->fatte = false;
            std::vector<Cosa>{}.swap(fatti[i].second->generate);
            --generati_;
        }
    }
}

const std::vector<Popolamento::Cosa>& Popolamento::cose_del_blocco(int bc, int br) {
    static const std::vector<Cosa> nessuna;
    Blocco* b = blocco(bc, br);
    if (!b) return nessuna;
    prepara_punti(*b);
    genera_celle(*b);
    return b->generate;
}

template <typename F>
void Popolamento::veicoli_del_pezzo(const Pezzo& z, double t, double fattore, double fattore_treni, F&& fn) const {
    if (fattore <= 0.0 && fattore_treni <= 0.0) return;
    const int genere = z.genere & 15;
    const bool rdt = (z.genere & 16) != 0;
    const float lung = std::hypot(z.bx - z.ax, z.by - z.ay);
    if (lung < 1.0f) return;
    const float ux = (z.bx - z.ax) / lung, uy = (z.by - z.ay) / lung;
    const float largo = static_cast<float>(genere <= 3 ? LARGHEZZA[genere] : 60.0);
    const double prua = std::atan2(ux, uy) * 180.0 / 3.14159265358979;
    for (std::size_t fi = 0; fi < flussi_.size(); ++fi) {
        const Flusso& fl = flussi_[fi];
        if (fl.genere != genere || fl.rdt != rdt) continue;
        const double quanti = genere == 3 ? fattore_treni : fattore;
        if (quanti <= 0.0 || fl.voci.empty()) continue;
        for (int verso = 0; verso < 2; ++verso) {
            const double spostato = verso == 0 ? fl.v * t : -fl.v * t;
            const double s0 = z.s0, s1 = z.s0 + lung;
            // i convogli sono lunghi: si cerca anche un po' più avanti
            const int code = fl.vagoni;
            const double oltre = code * 22.0;
            const auto k0 = static_cast<std::int64_t>(std::ceil((s0 - spostato - (verso == 0 ? 0.0 : oltre)) / fl.passo_m));
            const auto k1 = static_cast<std::int64_t>(std::floor((s1 - spostato + (verso == 0 ? oltre : 0.0)) / fl.passo_m));
            for (std::int64_t k = k0; k <= k1; ++k) {
                const std::uint64_t id = (static_cast<std::uint64_t>(z.linea) << 36) ^ (static_cast<std::uint64_t>(fi) << 28) ^ (static_cast<std::uint64_t>(verso) << 27) ^ (static_cast<std::uint64_t>(k) & 0x7FFFFFFu);
                std::uint32_t h = rimescola(static_cast<std::uint32_t>(id ^ (id >> 32)) + 0x51ED27u);
                if ((h & 0xFFFFFFu) / 16777216.0 >= quanti) continue;
                h = rimescola(h + 0x9E3779B9u);
                double scelta = (h & 0xFFFFFFu) / 16777216.0 * fl.totale;
                std::uint16_t mod = fl.voci.back().first;
                for (const auto& [m, peso] : fl.voci) {
                    if (scelta < peso) {
                        mod = m;
                        break;
                    }
                    scelta -= peso;
                }
                for (int j = 0; j <= code; ++j) {
                    const double s = k * fl.passo_m + spostato + (verso == 0 ? -j * 22.0 : j * 22.0);
                    if (s < s0 || s >= s1) continue;
                    const auto f = static_cast<float>((s - s0) / lung);
                    // si guida a destra: chi va nel verso della linea sta a destra del suo verso
                    const float lato = (verso == 0 ? 1.0f : -1.0f) * largo * 0.25f;
                    fn(id + static_cast<std::uint64_t>(j) * 0x100000000ull, j == 0 ? mod : fl.vagone, z.ax + (z.bx - z.ax) * f + uy * lato, z.ay + (z.by - z.ay) * f - ux * lato, z.az + (z.bz - z.az) * f - 0.4f, static_cast<float>(std::fmod(prua + (verso == 0 ? 360.0 : 180.0), 360.0)));
                }
            }
        }
    }
}

void Popolamento::veicoli_vicini(double x, double y, double raggio, const Traffico& tr, std::vector<Veicolo>& fuori) {
    fuori.clear();
    if (blocchi_.empty()) return;
    const double passo = LATO_BLOCCO * lato_;
    const int c0 = static_cast<int>(std::floor((x - raggio - x0_) / passo)) - 1, c1 = static_cast<int>(std::floor((x + raggio - x0_) / passo)) + 1;
    const int r0 = static_cast<int>(std::floor((y0_ - y - raggio) / passo)) - 1, r1 = static_cast<int>(std::floor((y0_ - y + raggio) / passo)) + 1;
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c) {
            Blocco* b = blocco(c, r);
            if (!b) continue;
            prepara_punti(*b);
            for (const Pezzo& z : b->strade)
                if (std::hypot(0.5 * (z.ax + z.bx) - x, 0.5 * (z.ay + z.by) - y) <= raggio + 100.0)
                    veicoli_del_pezzo(z, tr.t_s, tr.fattore, tr.fattore_treni, [&](std::uint64_t id, std::uint16_t mod, float vx, float vy, float vz, float prua) {
                        if (tr.morti && tr.morti->count(id)) return;
                        if (std::hypot(vx - x, vy - y) > raggio) return;
                        const ModelloMondo& m = modelli_[mod];
                        fuori.push_back({id, vx, vy, vz, prua, m.pieno.get(), &m.nome, m.altezza, m.largo});
                    });
        }
}

const Modello* Popolamento::modello_di(const std::string& parte) const {
    for (std::size_t i = 0; i < n_modelli_base_; ++i)   // non quelli dei soli lotti: la risposta non cambia quando se ne aggiunge uno
        if (modelli_[i].nome.find(parte) != std::string::npos) return modelli_[i].pieno.get();
    return nullptr;
}

namespace {
bool sotto_lapide(const std::vector<std::uint32_t>* nascosti, std::uint32_t indice) { return nascosti && std::binary_search(nascosti->begin(), nascosti->end(), indice); }
}  // namespace

void Popolamento::corpi_vicini(double x, double y, double raggio, std::vector<CorpoVicino>& fuori, const SceltaLotti* scelta) {
    fuori.clear();
    if (blocchi_.empty()) return;
    const double passo = LATO_BLOCCO * lato_;
    const int c0 = static_cast<int>(std::floor((x - raggio - x0_) / passo)) - 1, c1 = static_cast<int>(std::floor((x + raggio - x0_) / passo)) + 1;
    const int r0 = static_cast<int>(std::floor((y0_ - y - raggio) / passo)) - 1, r1 = static_cast<int>(std::floor((y0_ - y + raggio) / passo)) + 1;
    for (int r = r0; r <= r1; ++r)
        for (int c = c0; c <= c1; ++c) {
            Blocco* b = blocco(c, r);
            if (!b) continue;
            prepara_punti(*b);
            genera_celle(*b);
            const auto n_blocco = static_cast<std::uint32_t>(r) * static_cast<std::uint32_t>(bc_) + static_cast<std::uint32_t>(c);
            const auto* nascosti = scelta ? scelta->nascosti_di(n_blocco) : nullptr;
            const auto guarda = [&](const std::vector<Cosa>& lista, std::uint32_t pari) {
                for (std::size_t i = 0; i < lista.size(); ++i) {
                    const Cosa& o = lista[i];
                    if (std::hypot(o.x - x, o.y - y) > raggio + modelli_[o.modello].largo) continue;
                    const std::uint32_t indice = static_cast<std::uint32_t>(i) * 2u + pari;
                    if (sotto_lapide(nascosti, indice)) continue;
                    fuori.push_back(vicino(n_blocco, indice, o));
                }
            };
            guarda(b->punti, 0u);
            guarda(b->generate, 1u);
        }
    if (!scelta) return;
    for (const SceltaLotti::Tratto& t : scelta->tratti) {
        if (x + raggio < t.x0 || x - raggio > t.x1 || y + raggio < t.y0 || y - raggio > t.y1) continue;
        for (std::size_t k = t.da; k < t.a; ++k) {
            const SceltaLotti::Posato& p = scelta->posati[k];
            if (std::hypot(p.cosa.x - x, p.cosa.y - y) > raggio + modelli_[p.cosa.modello].largo) continue;
            fuori.push_back(vicino(p.blocco, p.indice, p.cosa, p.civile));
        }
    }
}

bool Popolamento::corpo(std::uint32_t n_blocco, std::uint32_t indice, CorpoVicino& c, const SceltaLotti* scelta) {
    if ((n_blocco & LOTTO_BIT) != 0u) {
        if (!scelta) return false;
        const auto it = std::lower_bound(scelta->posati.begin(), scelta->posati.end(), std::pair{n_blocco, indice}, [](const SceltaLotti::Posato& p, const std::pair<std::uint32_t, std::uint32_t>& q) { return std::pair{p.blocco, p.indice} < q; });
        if (it == scelta->posati.end() || it->blocco != n_blocco || it->indice != indice) return false;
        c = vicino(n_blocco, indice, it->cosa, it->civile);
        return true;
    }
    if (n_blocco >= blocchi_.size() || (scelta && sotto_lapide(scelta->nascosti_di(n_blocco), indice))) return false;
    Blocco& b = blocchi_[n_blocco];
    prepara_punti(b);
    genera_celle(b);
    const std::vector<Cosa>& lista = indice % 2u == 0u ? b.punti : b.generate;
    if (indice / 2u >= lista.size()) return false;
    c = vicino(n_blocco, indice, lista[indice / 2u]);
    return true;
}

namespace {
using Rotti = std::unordered_map<std::uint32_t, std::uint8_t>;
const Rotti* rotti_di(const Popolamento::Danni* danni, std::uint32_t blocco) {
    if (!danni) return nullptr;
    const auto it = danni->find(blocco);
    return it == danni->end() ? nullptr : &it->second;
}
bool gia_giu(const Rotti* rotti, std::uint32_t indice) {
    if (!rotti) return false;
    const auto it = rotti->find(indice);
    return it != rotti->end() && it->second >= 3;
}
}  // namespace

bool Popolamento::dentro_un_corpo(double x, double y, double z, const Danni* danni, const SceltaLotti* scelta) {
    const auto dentro = [&](const Cosa& o, const Rotti* rotti, std::uint32_t indice) {
        const ModelloMondo& m = modelli_[o.modello];
        if (m.altezza < 2.5f || m.altezza >= 4.0f * 2.0f * m.largo) return false;   // piazzali e tralicci: la bomba non li prende così
        const float dx = o.x - static_cast<float>(x), dy = o.y - static_cast<float>(y), lim = m.largo * 0.75f;
        if (std::abs(dx) > lim || std::abs(dy) > lim) return false;
        if (z >= o.z + m.altezza * 0.85f || z <= o.z) return false;
        return !gia_giu(rotti, indice);
    };
    const int c = static_cast<int>(std::floor((x - x0_) / lato_ / LATO_BLOCCO)), r = static_cast<int>(std::floor((y0_ - y) / lato_ / LATO_BLOCCO));
    for (int a = -1; a <= 1; ++a)
        for (int b = -1; b <= 1; ++b) {
            Blocco* bl = blocco(c + a, r + b);
            if (!bl) continue;
            prepara_punti(*bl);
            genera_celle(*bl);
            const auto n_blocco = static_cast<std::uint32_t>(bl - blocchi_.data());
            const Rotti* rotti = rotti_di(danni, n_blocco);
            const auto* nascosti = scelta ? scelta->nascosti_di(n_blocco) : nullptr;
            const auto guarda = [&](const std::vector<Cosa>& lista, std::uint32_t pari) {
                for (std::size_t k = 0; k < lista.size(); ++k) {
                    const std::uint32_t indice = static_cast<std::uint32_t>(k) * 2u + pari;
                    if (dentro(lista[k], rotti, indice) && !sotto_lapide(nascosti, indice)) return true;
                }
                return false;
            };
            if (guarda(bl->punti, 0u) || guarda(bl->generate, 1u)) return true;
        }
    if (scelta)
        for (const SceltaLotti::Tratto& t : scelta->tratti) {
            if (x < t.x0 || x > t.x1 || y < t.y0 || y > t.y1) continue;
            for (std::size_t k = t.da; k < t.a; ++k)
                if (const SceltaLotti::Posato& p = scelta->posati[k]; dentro(p.cosa, rotti_di(danni, p.blocco), p.indice)) return true;
        }
    return false;
}

bool Popolamento::urto_corpo(const std::array<double, 3>& a, const std::array<double, 3>& b, const Danni* danni, UrtoCorpo& u, const SceltaLotti* scelta) {
    const int c = static_cast<int>(std::floor((a[0] - x0_) / lato_ / LATO_BLOCCO)), r = static_cast<int>(std::floor((y0_ - a[1]) / lato_ / LATO_BLOCCO));
    const double d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    bool trovato = false;
    u.f = 2.0;
    const auto tocca = [&](const Cosa& o, const Rotti* rotti, const std::vector<std::uint32_t>* nascosti, std::uint32_t indice) {
        const ModelloMondo& m = modelli_[o.modello];
        if (m.altezza < 2.5f || m.altezza >= 4.0f * 2.0f * m.largo) return;   // piazzali e tralicci, come dentro_un_corpo
        const double lim = m.largo * 0.75f;
        const double lo[3] = {o.x - lim, o.y - lim, static_cast<double>(o.z)}, hi[3] = {o.x + lim, o.y + lim, o.z + m.altezza * 0.85f};
        // le tre lastre: dove il segmento entra ed esce dalla scatola
        double t0 = 0.0, t1 = 1.0;
        int faccia = 2;
        bool fuori = false;
        for (int q = 0; q < 3 && !fuori; ++q) {
            if (std::abs(d[q]) < 1e-12) {
                fuori = a[q] < lo[q] || a[q] > hi[q];
                continue;
            }
            double e = (lo[q] - a[q]) / d[q], s = (hi[q] - a[q]) / d[q];
            if (e > s) std::swap(e, s);
            if (e > t0) t0 = e, faccia = q;
            t1 = std::min(t1, s);
            fuori = t0 > t1;
        }
        if (fuori || t0 >= u.f || gia_giu(rotti, indice) || sotto_lapide(nascosti, indice)) return;
        u.f = t0;
        u.base = o.z;
        u.tetto = faccia == 2;
        trovato = true;
    };
    for (int i = -1; i <= 1; ++i)
        for (int j = -1; j <= 1; ++j) {
            Blocco* bl = blocco(c + i, r + j);
            if (!bl) continue;
            prepara_punti(*bl);
            genera_celle(*bl);
            const auto n_blocco = static_cast<std::uint32_t>(bl - blocchi_.data());
            const Rotti* rotti = rotti_di(danni, n_blocco);
            const auto* nascosti = scelta ? scelta->nascosti_di(n_blocco) : nullptr;
            for (std::size_t k = 0; k < bl->punti.size(); ++k) tocca(bl->punti[k], rotti, nascosti, static_cast<std::uint32_t>(k) * 2u);
            for (std::size_t k = 0; k < bl->generate.size(); ++k) tocca(bl->generate[k], rotti, nascosti, static_cast<std::uint32_t>(k) * 2u + 1u);
        }
    if (scelta)
        for (const SceltaLotti::Tratto& t : scelta->tratti) {
            if (std::max(a[0], b[0]) < t.x0 || std::min(a[0], b[0]) > t.x1 || std::max(a[1], b[1]) < t.y0 || std::min(a[1], b[1]) > t.y1) continue;
            for (std::size_t k = t.da; k < t.a; ++k) {
                const SceltaLotti::Posato& p = scelta->posati[k];
                tocca(p.cosa, rotti_di(danni, p.blocco), nullptr, p.indice);
            }
        }
    return trovato;
}

float Popolamento::strada_vicina(double x, double y, double metri) {
    const int c = static_cast<int>(std::floor((x - x0_) / lato_ / LATO_BLOCCO)), r = static_cast<int>(std::floor((y0_ - y) / lato_ / LATO_BLOCCO));
    float largo = 0.0f;
    for (int a = -1; a <= 1; ++a)
        for (int b = -1; b <= 1; ++b) {
            Blocco* bl = blocco(c + a, r + b);
            if (!bl) continue;
            for (const Pezzo& z : bl->strade) {
                const int g = z.genere & 15;
                if (g > 2) continue;
                const float ux = z.bx - z.ax, uy = z.by - z.ay, n2 = std::max(ux * ux + uy * uy, 1.0f);
                const float t = std::clamp((static_cast<float>(x) - z.ax) * ux / n2 + (static_cast<float>(y) - z.ay) * uy / n2, 0.0f, 1.0f);
                if (std::hypot(z.ax + t * ux - static_cast<float>(x), z.ay + t * uy - static_cast<float>(y)) <= metri) largo = std::max(largo, static_cast<float>(LARGHEZZA[g]));
            }
        }
    return largo;
}

void Popolamento::raccogli(const Camera& cam, double visibilita, double temperatura, const Danni* danni, const Traffico* traffico, const Cadute* cadute, Scena& s, const SceltaLotti* scelta) {
    s.modelli.clear();
    s.luci.clear();
    s.vicini.clear();
    s.puntini.clear();
    s.strade.clear();
    if (blocchi_.empty()) return;
    ++giro_;
    const V3 cp = cam.pos();
    const double f = cam.focale();
    const Rettangolo& vv = cam.vista();
    const double tgx = (vv.w / 2.0 + 2.0) / f, tgy = (vv.h / 2.0 + 2.0) / f;

    // i blocchi nel campo, dal più vicino: a riempire il tetto sono loro
    vicini_.clear();
    const double oltre = visibilita + RAGGIO_BLOCCO + 1.0;   // uno scarto svelto, senza radici, un metro più largo di quello vero qui sotto
    // la distanza del blocco se è nel campo, un numero negativo se no. alto: quanto si vede di più alto lì, una casa, l'oggetto più alto, o una strada
    const auto nel_campo = [&](int r, int c, double alto) {
        const double x = x0_ + (c + 0.5) * LATO_BLOCCO * lato_, y = y0_ - (r + 0.5) * LATO_BLOCCO * lato_;
        if ((x - cp.x) * (x - cp.x) + (y - cp.y) * (y - cp.y) > oltre * oltre) return -1.0;
        const double dd = std::hypot(x - cp.x, y - cp.y) - RAGGIO_BLOCCO;
        if (dd > visibilita) return -1.0;
        const double fin_dove = std::max({f * RAGGIO_CASA / PX_PUNTO, f * std::max(alto, 1.0) / PX_PUNTO, PORTATA_STRADA[0]});
        if (dd > fin_dove) return -1.0;
        const V3 q = cam.in_camera({x, y, cp.z});
        const double marg = RAGGIO_BLOCCO + 300.0;
        if (q.z < -marg) return -1.0;
        const double zz = std::max(q.z, 0.0);
        if (std::abs(q.x) > zz * tgx + marg * 1.4) return -1.0;
        if (std::abs(q.y) > zz * tgy + std::abs(cp.z - t_->quota(x, y)) + marg * 1.4) return -1.0;
        return std::max(dd, 0.0);
    };
    for (int r = 0; r < br_; ++r)
        for (int c = 0; c < bc_; ++c) {
            const Blocco& b = blocchi_[static_cast<std::size_t>(r) * bc_ + c];
            if (b.celle.empty() && b.punti.empty() && b.strade.empty()) continue;
            if (const double dd = nel_campo(r, c, b.altezza); dd >= 0.0) vicini_.push_back({dd, static_cast<int>(r) * bc_ + c});
        }
    // i lotti, a gruppi: ognuno si disegna subito dopo i punti fissi del suo blocco. Contati a parte, perché il blocco può essere vuoto o più basso di loro
    vicini_lotti_.clear();
    if (scelta)
        for (std::size_t k = 0; k < scelta->gruppi.size(); ++k) {
            const SceltaLotti::Gruppo& g = scelta->gruppi[k];
            if (const double dd = nel_campo(static_cast<int>(g.sotto) / bc_, static_cast<int>(g.sotto) % bc_, g.raggio); dd >= 0.0) vicini_lotti_.push_back({dd, static_cast<int>(k)});
        }
    std::sort(vicini_lotti_.begin(), vicini_lotti_.end());
    std::sort(vicini_.begin(), vicini_.end());

    const std::unordered_map<std::uint32_t, std::uint8_t>* rotti = nullptr;
    std::uint32_t blocco_ora = 0;
    const auto metti = [&](const Cosa& o, std::uint32_t quale, double px_min_ombra) {
        const ModelloMondo& m = modelli_[o.modello];
        std::uint8_t stato = 0;
        if (rotti)
            if (const auto it = rotti->find(quale); it != rotti->end()) stato = it->second;
        const V3 pos{o.x, o.y, o.z};
        const V3 q = cam.in_camera(pos);
        if (q.z < -m.raggio) return;
        if (std::abs(q.x) - m.raggio > std::max(q.z, 0.0) * tgx) return;
        const double dist = std::hypot(std::hypot(pos.x - cp.x, pos.y - cp.y), pos.z - cp.z);
        if (dist - m.raggio > visibilita) return;
        const double px = f * m.raggio / std::max(dist, 1.0);
        if (px < PX_PUNTO) return;
        const Modello* scelto = nullptr;
        // chi è alto serve a navigare: ha la precedenza anche quando le case hanno riempito il tetto (dossier 15 §16.1)
        const std::size_t riserva = m.altezza >= 40.0f ? MAX_RISERVA : 0;
        if (px * dettaglio_ >= PX_PIENO && s.modelli.size() < static_cast<std::size_t>(static_cast<double>(MAX_PIENI) * dettaglio_) + riserva) scelto = m.pieno.get();
        else if (px * dettaglio_ >= PX_MEDIO && s.modelli.size() < static_cast<std::size_t>(static_cast<double>(MAX_MEDI) * dettaglio_) + riserva) scelto = m.medio.get();
        else if (px * dettaglio_ >= PX_BASSO && s.modelli.size() < static_cast<std::size_t>(static_cast<double>(MAX_BASSI) * dettaglio_) + riserva) scelto = m.basso.get();
        if (!scelto) {
            if (s.puntini.size() >= MAX_PUNTI || q.z < 1.0) return;
            PuntinoMondo p;
            p.x = pos.x, p.y = pos.y, p.z = pos.z;
            p.alto = stato >= 3 ? m.altezza * 0.15f : stato == 2 ? m.altezza * 0.6f : m.altezza;
            p.largo = std::max(m.largo, 1.0f);
            p.colore = m.colore;
            p.fisso = m.fisso;
            s.puntini.push_back(p);
            return;
        }
        Istanza i;
        i.modello = scelto;
        i.x = pos.x, i.y = pos.y, i.z = pos.z;
        i.prua = o.prua * 360.0 / 256.0;
        i.temperatura = temperatura;
        if (stato >= 2) {
            i.relitto = true;
            i.resta = stato >= 3 ? 0.12f : 0.6f;
        }
        // chi sta venendo giù: dall'altezza piena al cumulo, sempre più in fretta
        if (stato >= 3 && cadute && !cadute->empty()) {
            if (const auto it = cadute->find(static_cast<std::uint64_t>(blocco_ora) << 32 | quale); it != cadute->end()) i.resta = std::max(1.0f - 0.88f * it->second * it->second, 0.12f);
        }
        if (stato == 1) i.luce = 0.8f;   // vetri e tegole: più scuro, e nient'altro
        if (scelto == m.pieno.get() && !m.pieno->parti.empty()) i.angoli.assign(m.pieno->parti.size(), 0.0);
        s.modelli.push_back(i);
        if (dist < OMBRA_M && s.vicini.size() < MAX_OMBRE && px >= px_min_ombra) {
            // l'ombra con la sagoma, perché costa per ogni faccia quanto copre
            s.vicini.push_back(s.modelli.back());
            s.vicini.back().modello = m.basso.get();
        }
    };

    std::size_t lotti_messi = 0;
    const auto metti_lotti = [&](double fin_qui) {
        for (; lotti_messi < vicini_lotti_.size() && vicini_lotti_[lotti_messi].first <= fin_qui; ++lotti_messi)
            for (const std::uint32_t k : scelta->gruppi[static_cast<std::size_t>(vicini_lotti_[lotti_messi].second)].quali) {
                const SceltaLotti::Posato& p = scelta->posati[k];
                blocco_ora = p.blocco;
                rotti = rotti_di(danni, p.blocco);
                metti(p.cosa, p.indice, PX_BASSO);
            }
    };
    for (const auto& [dd, indice] : vicini_) {
        Blocco& b = blocchi_[static_cast<std::size_t>(indice)];
        prepara_punti(b);
        const auto* nascosti = scelta ? scelta->nascosti_di(static_cast<std::uint32_t>(indice)) : nullptr;
        const auto del_blocco = [&] { blocco_ora = static_cast<std::uint32_t>(indice), rotti = rotti_di(danni, blocco_ora); };
        del_blocco();
        for (std::size_t k = 0; k < b.punti.size(); ++k)
            if (!sotto_lapide(nascosti, static_cast<std::uint32_t>(k) * 2u)) metti(b.punti[k], static_cast<std::uint32_t>(k) * 2u, PX_BASSO);
        if (lotti_messi < vicini_lotti_.size()) metti_lotti(dd), del_blocco();
        // la generazione si paga solo se la casa si vede
        if (!b.celle.empty() && dd < f * RAGGIO_CASA / PX_PUNTO) {
            genera_celle(b);
            for (std::size_t k = 0; k < b.generate.size(); ++k)
                if (!sotto_lapide(nascosti, static_cast<std::uint32_t>(k) * 2u + 1u)) metti(b.generate[k], static_cast<std::uint32_t>(k) * 2u + 1u, PX_BASSO);
        }
        for (const Pezzo& z : b.strade) {
            const double dist = std::hypot(0.5 * (z.ax + z.bx) - cp.x, 0.5 * (z.ay + z.by) - cp.y);
            const int g = z.genere & 15;
            if (g <= 3 && dist <= PORTATA_STRADA[g] && dist <= visibilita) s.strade.push_back({z.ax, z.ay, z.az, z.bx, z.by, z.bz, static_cast<float>(LARGHEZZA[g]), static_cast<std::uint8_t>(g)});
            // chi ci viaggia: finché si vede almeno come un punto (una decina di km col campo stretto)
            if (traffico && dist < f * 2.5 / PX_PUNTO && dist < visibilita)
                veicoli_del_pezzo(z, traffico->t_s, traffico->fattore, traffico->fattore_treni, [&](std::uint64_t id, std::uint16_t mod, float x, float y, float zq, float prua) {
                    if (traffico->morti && traffico->morti->count(id)) return;
                    if (traffico->interruzioni)
                        for (const auto& q : *traffico->interruzioni)
                            if (std::hypot(q[0] - x, q[1] - y) < 90.0f) return;
                    Cosa o;
                    o.modello = mod, o.x = x, o.y = y, o.z = zq;
                    o.prua = static_cast<std::uint8_t>(static_cast<int>(prua / 360.0f * 256.0f) & 0xFF);
                    rotti = nullptr;
                    metti(o, 0u, PX_BASSO);
                    if (traffico->luci && g <= 2 && dist < 6000.0) {
                        const float pr = prua * static_cast<float>(3.14159265 / 180.0), dx = std::sin(pr), dy = std::cos(pr);
                        s.luci.push_back({x + dx * 2.0f, y + dy * 2.0f, zq + 1.0f, static_cast<std::uint8_t>(blocco::SPIE + 13), 1});
                        s.luci.push_back({x - dx * 2.0f, y - dy * 2.0f, zq + 1.0f, static_cast<std::uint8_t>(blocco::SPIE + 1), 1});
                    }
                });
        }
    }
    metti_lotti(1e300);   // quelli in blocchi senz'altro
}

}  // namespace prizrak
