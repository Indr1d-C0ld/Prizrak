#include "volo_prova.hpp"

#include <algorithm>
#include <bit>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr double RAGGIO_M = 10000.0, VELOCITA = 220.0, QUOTA_SUOLO = 250.0, GRAVITA = 9.81;
constexpr Rettangolo FINESTRA{0, 28, 640, 236};   // vista dal muso
constexpr Rettangolo MFD{12, 280, 256, 192};      // torretta, 4:3
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

Terreno carica_terreno(const std::string& d) {
    const std::string fulda = d + "/terreno/fulda";
    if (std::filesystem::exists(fulda + "/quote.ter") && std::filesystem::exists(fulda + "/suolo.ter"))
        return Terreno::carica(fulda);
    return Terreno::procedurale();
}

}  // namespace

VoloProva::VoloProva(const std::string& d, RegolazioniBrandeggio r)
    : pal_(Palette::carica(d + "/stile/palette_giorno.pal")),
      luce_(Colormap::carica(d + "/stile/luce.cmap", LIVELLI_LUCE)),
      nebbia_(Colormap::carica(d + "/stile/nebbia_giorno.cmap", LIVELLI_NEBBIA)),
      a14_(Carattere::carica(d + "/stile/caratteri/gost_a14.fnt")),
      b10_(Carattere::carica(d + "/stile/caratteri/gost_b10.fnt")),
      b7_(Carattere::carica(d + "/stile/caratteri/gost_b7.fnt")),
      terreno_(carica_terreno(d)),
      brandeggio_(r) {
    resa_ = std::make_unique<ResaTerreno>(terreno_, luce_, nebbia_);
    // il giorno della tavola 5: Sole a 205° e 30°, foschia a 45 km
    const double az = 205.0 * G, el = 30.0 * G;
    il_.sole = {std::sin(az) * std::cos(el), std::cos(az) * std::cos(el), std::sin(el)};
    il_.ambiente = 9.0;
    il_.diffusa = 19.0;
    il_.visibilita = 45000.0;
    for (int i = 0; i < 256; ++i) {
        const auto c = pal_.rgb(i);
        luminanza_[static_cast<std::size_t>(i)] = (0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]) / 255.0;
    }
    // il circuito: tra Fulda e la Wasserkuppe sul terreno vero, al centro su quello procedurale
    if (terreno_.origine() != "procedurale") terreno_.metri(50.52, 9.81, cx_, cy_);
    torretta_.punta(0.0, -20.0);
    precedente_ = torretta_;
}

StatoAereo VoloProva::aereo_al(double t) const {
    // virata coordinata a destra: tan(rollio) = v² / (g R)
    const double ang = VELOCITA / RAGGIO_M * t;
    StatoAereo a;
    a.x = cx_ + RAGGIO_M * std::sin(ang);
    a.y = cy_ + RAGGIO_M * std::cos(ang);
    a.prua = std::fmod(ang / G + 90.0, 360.0);
    a.rollio = std::atan(VELOCITA * VELOCITA / (GRAVITA * RAGGIO_M)) / G;
    // segue il terreno guardando avanti fino a 2 km, così non si tuffa nelle valli né sbatte sui crinali
    double z = 0.0;
    for (int k = 0; k <= 5; ++k) {
        const double d = k * 400.0;
        z = std::max(z, terreno_.quota(a.x + d * std::sin(a.prua * G), a.y + d * std::cos(a.prua * G)));
    }
    a.z = z + QUOTA_SUOLO;
    return a;
}

void VoloProva::passo(const ComandiBanco& c, double dt) {
    precedente_ = torretta_;
    if (c.campo_stretto) torretta_.campo_stretto();
    if (c.campo_largo) torretta_.campo_largo();
    if (c.campo_ciclo) torretta_.campo_ciclo();
    if (c.asservire) torretta_.punta(0.0, -20.0);
    torretta_.aggiorna(Brandeggio::quantizza(brandeggio_.aggiorna(c.brandeggio, dt)), dt);
    ++passi_;
}

std::uint64_t VoloProva::impronta() const {
    const StatoAereo a = aereo_al(static_cast<double>(passi_) / 60.0);
    return torretta_.impronta() ^ std::bit_cast<std::uint64_t>(a.z) ^ passi_;
}

void VoloProva::disegna_torretta(Tela& t, const StatoAereo& a, double az, double el) {
    // linea di mira negli assi dell'aereo (prua, rollio; beccheggio nullo in virata coordinata), immagine raddrizzata
    const double p = a.prua * G, r = a.rollio * G;
    const V3 avanti{std::sin(p), std::cos(p), 0.0}, destra0{std::cos(p), -std::sin(p), 0.0}, su0{0.0, 0.0, 1.0};
    const V3 destra = destra0 * std::cos(r) - su0 * std::sin(r), su = su0 * std::cos(r) + destra0 * std::sin(r);
    const double ce = std::cos(el * G);
    const V3 d = avanti * (ce * std::cos(az * G)) + destra * (ce * std::sin(az * G)) + su * std::sin(el * G);
    const Camera cam({a.x, a.y, a.z - 2.0}, std::atan2(d.x, d.y) / G, std::asin(std::clamp(d.z, -1.0, 1.0)) / G, 0.0, MFD,
                     torretta_.campo_deg());
    resa_->disegna(t, cam, il_);
    // l'immagine a colori diventa quella del vidicon, ambra a 8 livelli col retino
    for (int y = MFD.y; y < MFD.y + MFD.h; ++y) {
        std::uint8_t* riga = t.riga(y);
        for (int x = MFD.x; x < MFD.x + MFD.w; ++x) {
            const double q = std::clamp((luminanza_[riga[x]] - 0.08) / 0.85, 0.0, 1.0) * 7.0;
            int g = static_cast<int>(q);
            if ((q - g) * 16.0 > BAYER4[y & 3][x & 3]) ++g;
            riga[x] = static_cast<std::uint8_t>(blocco::AMBRA + std::min(g, 7));
        }
    }
    const int cx = MFD.x + MFD.w / 2, cy = MFD.y + MFD.h / 2;
    const auto chiaro = static_cast<std::uint8_t>(blocco::AMBRA + 7), scuro = static_cast<std::uint8_t>(blocco::AMBRA);
    for (const int s : {-1, 1}) {
        t.linea_orizzontale(cx + s * 6, cx + s * 24, cy, chiaro);
        t.linea_verticale(cx, cy + s * 6, cy + s * 24, chiaro);
    }
    static const char* ZOOM[CAMPI_TV] = {"×1", "×3,5", "×16"};
    b7_.disegna(t, MFD.x + 5, MFD.y + 5, "TV", chiaro, Allinea::sinistra, scuro);
    b7_.disegna(t, MFD.x + MFD.w - 5, MFD.y + 5, ZOOM[torretta_.campo()], chiaro, Allinea::destra, scuro);
    b7_.disegna(t, MFD.x + 5, MFD.y + MFD.h - 12, "AZ " + numero(az, 1, true) + "°  EL " + numero(el, 1, true) + "°", chiaro,
                Allinea::sinistra, scuro);
    if (torretta_.al_limite()) {
        const int w = b7_.misura("LIMITE") + 8;
        t.rettangolo_pieno(MFD.x + MFD.w - 5 - w, MFD.y + MFD.h - 15, w, 12, chiaro);
        b7_.disegna(t, MFD.x + MFD.w - 9, MFD.y + MFD.h - 12, "LIMITE", scuro, Allinea::destra);
    }
}

void VoloProva::disegna(Tela& t, double alfa, const Diagnostica& d) {
    const double tempo = passi_ == 0 ? 0.0 : (static_cast<double>(passi_) - 1.0 + alfa) / 60.0;
    const StatoAereo a = aereo_al(tempo);
    const double az = precedente_.az() + (torretta_.az() - precedente_.az()) * alfa;
    const double el = precedente_.el() + (torretta_.el() - precedente_.el()) * alfa;

    t.riempi(blocco::SUKHOI + 2);
    t.rettangolo_pieno(0, 0, LARGHEZZA_TELA, 28, blocco::NERI + 1);
    a14_.disegna(t, 12, 7, "ПPИЗPAK · VOLO DI PЯOVA", blocco::NERI + 7);
    b7_.disegna(t, 628, 11, "NODO 2 · TEЯЯENO DI FULDA", blocco::NERI + 5, Allinea::destra);

    const auto t0 = std::chrono::steady_clock::now();
    const Camera muso({a.x, a.y, a.z}, a.prua, -3.0, a.rollio, FINESTRA, 64.0);
    resa_->disegna(t, muso, il_);
    const auto st = resa_->statistiche();
    t.rettangolo_pieno(MFD.x - 4, MFD.y - 4, MFD.w + 8, MFD.h + 8, blocco::NERI + 2);
    t.cornice(MFD.x - 4, MFD.y - 4, MFD.w + 8, MFD.h + 8, blocco::NERI + 4);
    disegna_torretta(t, a, az, el);
    ms_resa_ += (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() - ms_resa_) * 0.1;
    b7_.disegna(t, 8, FINESTRA.y + 6, "VISTA DAL MUSO", blocco::NERI + 7, Allinea::sinistra, blocco::NERI);

    // brandeggio: lo spazio 0…−160° × ±35° a mezzo pixel per grado
    const int bx = 284, by = 290;
    t.rettangolo_pieno(bx, by, 36, 81, blocco::NERI + 1);
    t.cornice(bx - 1, by - 1, 38, 83, blocco::NERI + 5);
    t.linea_orizzontale(bx, bx + 35, by + 45, blocco::NERI + 3);
    const int px = bx + static_cast<int>(std::lround((az + 35.0) / 2.0)), py = by + static_cast<int>(std::lround(-el / 2.0));
    t.rettangolo_pieno(px - 1, py - 1, 3, 3, blocco::AMBRA + 7);
    b7_.disegna(t, bx - 2, by + 90, "BRANDEGGIO", blocco::NERI + 6);

    const std::uint8_t et = blocco::NERI + 6, va = blocco::AMBRA + 6;
    int y = 284;
    auto riga = [&](const std::string& nome, const std::string& valore) {
        b7_.disegna(t, 384, y, nome, et);
        b7_.disegna(t, 630, y, valore, va, Allinea::destra);
        y += 12;
    };
    riga("QUOTA SUL SUOLO", numero(a.z - terreno_.quota(a.x, a.y), 0) + " M");
    riga("VELOCITÀ", numero(VELOCITA * 3.6, 0) + " KM/H");
    riga("PRUA · ROLLIO", numero(a.prua, 0) + "° · " + numero(a.rollio, 1) + "°");
    riga("CAMPO TORRETTA", numero(torretta_.campo_deg(), 1) + "°");
    riga("BLOCCHI · TRIANGOLI", std::to_string(st.blocchi) + " · " + std::to_string(st.triangoli));
    riga("RESA", numero(ms_resa_, 1) + " MS");
    riga("FOTOGRAMMI/S", numero(d.fps, 0));
    riga("TERRENO", terreno_.origine() == "procedurale" ? "PROCEDURALE" : "FULDA, COPERNICUS");
    y += 4;
    for (const auto& r : d.righe)
        if (r.rfind("SORGENTE", 0) == 0 || r.rfind("ULTIMO", 0) == 0) {
            b7_.disegna(t, 384, y, r.substr(0, 44), blocco::NERI + 5);
            y += 11;
        }
}

}  // namespace prizrak
