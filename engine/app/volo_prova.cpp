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
constexpr Rettangolo FINESTRA{0, 28, 640, 236};   // vista dal muso con l'HUD
constexpr Rettangolo MFD{12, 280, 256, 192};      // torretta, 4:3
constexpr double CAMPO_MUSO = 64.0;
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

Terreno carica_terreno(const std::string& d) {
    const std::string fulda = d + "/terreno/fulda";
    if (std::filesystem::exists(fulda + "/quote.ter") && std::filesystem::exists(fulda + "/suolo.ter"))
        return Terreno::carica(fulda);
    return Terreno::procedurale();
}

// direzione dagli assi corpo (x avanti, y destra, z giù) al piano locale (est, nord, su) con gli angoli di Eulero
std::array<double, 3> corpo_a_mondo(double prua, double becc, double rollio, const std::array<double, 3>& b) {
    const double cf = std::cos(rollio * G), sf = std::sin(rollio * G), ct = std::cos(becc * G), st = std::sin(becc * G);
    const double cp = std::cos(prua * G), sp = std::sin(prua * G);
    const double n = ct * cp * b[0] + (sf * st * cp - cf * sp) * b[1] + (cf * st * cp + sf * sp) * b[2];
    const double e = ct * sp * b[0] + (sf * st * sp + cf * cp) * b[1] + (cf * st * sp - sf * cp) * b[2];
    const double d = -st * b[0] + sf * ct * b[1] + cf * ct * b[2];
    return {e, n, -d};
}

std::array<double, 3> verso_torretta(double az, double el) {
    return {std::cos(el * G) * std::cos(az * G), std::cos(el * G) * std::sin(az * G), -std::sin(el * G)};
}

// la manetta in percentuale e il postbruciatore, per l'HUD e i valori
std::string manetta_testo(const Aereo& a) {
    return numero(a.giri() * 100.0, 0) + "%" + (a.postbruciatore() > 0.02 ? " PB" : "");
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
      aereo_(DatiAereo::carica(d + "/aerei/prizrak/aereo.toml"), LeggiVolo::carica(d + "/aerei/prizrak/comandi_volo.toml")),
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
    dati_ = d;
    if (const std::string f = d + "/aerei/prizrak/firma.toml"; std::filesystem::exists(f)) {
        firma_ = FirmaRadar::carica(f);
        firma_vera_ = true;
    }
    riparti();
}

void VoloProva::imposta_partenza(double lat, double lon, double sul_terreno, double prua) {
    partenza_[0] = lat;
    partenza_[1] = lon;
    partenza_[2] = sul_terreno;
    partenza_[3] = prua;
    riparti();
}

void VoloProva::crea_difesa() {
    // la difesa della slice, se ci sono i dati (scenario, siti, modelli, radar); altrimenti si vola senza
    difesa_.reset();
    errore_difesa_.clear();
    const std::string sc = dati_ + "/scenari/slice_fulda.toml";
    if (terreno_.origine() == "procedurale" || !std::filesystem::exists(sc)) return;
    try {
        difesa_ = std::make_unique<DifesaAerea>(dati_, sc, terreno_);
    } catch (const std::exception& e) {
        errore_difesa_ = e.what();
    }
}

void VoloProva::riparti() {
    // a ovest di Fulda verso la Wasserkuppe, 500 m sul terreno, 850 km/h; al centro sul terreno procedurale
    double x = 0.0, y = 0.0, prua = 0.0;
    if (terreno_.origine() != "procedurale") {
        terreno_.metri(partenza_[0], partenza_[1], x, y);
        prua = partenza_[3];
    }
    aereo_.inizia(x, y, terreno_.quota(x, y) + partenza_[2], prua, 236.0, 4650.0);
    volo_ = {};
    volo_.manetta = aereo_.manetta_equilibrio();
    cloche_kx_ = cloche_ky_ = pedale_k_ = 0.0;
    schianto_ = false;
    torretta_ = Torretta{};
    torretta_.punta(0.0, -20.0);
    precedente_ = torretta_;
    punto_.reset();
    comandava_ = false;
    posa_ = {aereo_.stato().x, aereo_.stato().y, aereo_.stato().z, aereo_.prua(), aereo_.beccheggio(), aereo_.rollio()};
    posa_prec_ = posa_;
    torretta_fuori_ = false;
    torretta_moto_ = 0.0;
    scia_.clear();
    crea_difesa();
}

std::optional<std::array<double, 3>> VoloProva::punto_a_terra(const std::array<double, 3>& da,
                                                             const std::array<double, 3>& dir) const {
    auto sotto = [&](double t) {
        const double x = da[0] + dir[0] * t, y = da[1] + dir[1] * t, z = da[2] + dir[2] * t;
        return z <= terreno_.quota(x, y);
    };
    double t0 = 0.0;
    for (double t = 25.0; t <= 40000.0; t += 25.0) {
        if (sotto(t)) {
            double a = t0, b = t;
            for (int i = 0; i < 20; ++i) (sotto((a + b) / 2) ? b : a) = (a + b) / 2;
            return std::array<double, 3>{da[0] + dir[0] * b, da[1] + dir[1] * b, da[2] + dir[2] * b};
        }
        t0 = t;
    }
    return std::nullopt;
}

void VoloProva::stabilizza_torretta(bool comando) {
    const auto& s = aereo_.stato();
    if (comando) {
        punto_.reset();
    } else if (comandava_ || !punto_) {
        // lasciato il comando (o all'inizio): si aggancia il punto del terreno sulla linea di mira comandata
        const auto dir = aereo_.verso_mondo(verso_torretta(torretta_.az_obiettivo(), torretta_.el_obiettivo()));
        punto_ = punto_a_terra({s.x, s.y, s.z - 2.0}, dir);
    }
    if (!comando && punto_) {
        // la linea di mira resta sul punto: angoli negli assi dell'aereo verso il punto
        const auto& p = *punto_;
        const double dx = p[0] - s.x, dy = p[1] - s.y, dz = p[2] - (s.z - 2.0);
        const double n = std::sqrt(dx * dx + dy * dy + dz * dz);
        const auto b = aereo_.verso_corpo({dx / n, dy / n, dz / n});
        torretta_.punta(std::atan2(b[1], b[0]) / G, -std::asin(std::clamp(b[2], -1.0, 1.0)) / G);
    }
    comandava_ = comando;
}

void VoloProva::passo(const ComandiBanco& c, double dt) {
    precedente_ = torretta_;
    posa_prec_ = posa_;
    ++passi_;
    if (c.carta) carta_ = !carta_;
    if (c.volo.riparti) {
        riparti();
        return;
    }
    if (schianto_) return;

    // cloche e pedaliera: gli assi analogici più i tasti, che salgono a 3/s e tornano al centro a 5/s
    auto rampa = [dt](double& k, int dir) {
        if (dir != 0) k = std::clamp(k + dir * 3.0 * dt, -1.0, 1.0);
        else k = k > 0 ? std::max(0.0, k - 5.0 * dt) : std::min(0.0, k + 5.0 * dt);
    };
    rampa(cloche_kx_, c.volo.dir_x);
    rampa(cloche_ky_, c.volo.dir_y);
    rampa(pedale_k_, c.volo.pedale);
    volo_.cloche_x = std::clamp(c.volo.cloche_x + cloche_kx_, -1.0, 1.0);
    volo_.cloche_y = std::clamp(c.volo.cloche_y + cloche_ky_, -1.0, 1.0);
    volo_.pedaliera = std::clamp(c.volo.pedaliera + pedale_k_, -1.0, 1.0);
    if (c.volo.manetta_analogica) volo_.manetta = std::clamp(c.volo.manetta, 0.0, 1.0);
    else volo_.manetta = std::clamp(volo_.manetta + c.volo.manetta_dir * 0.5 * dt, 0.0, 1.0);
    if (c.volo.postbruciatore) volo_.postbruciatore = !volo_.postbruciatore;
    if (c.volo.orizzonte) aereo_.sau(aereo_.modo_sau() == ModoSau::orizzonte ? ModoSau::spento : ModoSau::orizzonte);
    if (c.volo.quota) aereo_.sau(aereo_.modo_sau() == ModoSau::quota ? ModoSau::spento : ModoSau::quota);
    aereo_.passo(volo_, dt);
    const auto& s = aereo_.stato();
    if (s.z < terreno_.quota(s.x, s.y) + 1.0) schianto_ = true;

    // torretta: fuori o dentro (4 s, concept 02 §2), campo, asservimento, brandeggio e stabilizzazione sul terreno
    if (c.torretta && torretta_moto_ <= 0.0) {
        torretta_fuori_ = !torretta_fuori_;
        torretta_moto_ = 4.0;
    }
    torretta_moto_ = std::max(0.0, torretta_moto_ - dt);
    if (c.campo_stretto) torretta_.campo_stretto();
    if (c.campo_largo) torretta_.campo_largo();
    if (c.campo_ciclo) torretta_.campo_ciclo();
    if (c.asservire) {
        torretta_.punta(0.0, -20.0);
        punto_.reset();
        comandava_ = true;   // al passo dopo si aggancia il nuovo punto
    }
    const ComandoBrandeggio cb = Brandeggio::quantizza(brandeggio_.aggiorna(c.brandeggio, dt));
    const bool comando = cb.vel_x != 0.0 || cb.vel_y != 0.0 || cb.passo_x != 0.0 || cb.passo_y != 0.0;
    stabilizza_torretta(comando);
    torretta_.aggiorna(cb, dt);
    posa_ = {s.x, s.y, s.z, aereo_.prua(), aereo_.beccheggio(), aereo_.rollio()};
    if (passi_ % 60 == 0 && scia_.size() < 7200) scia_.push_back({s.x, s.y});

    // la difesa aerea guarda il Prizrak: posizione, velocità, assi del corpo e configurazione (torretta fuori)
    if (difesa_) {
        BersaglioRadar b;
        b.id = 1;
        b.x = s.x;
        b.y = s.y;
        b.z = s.z;
        const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
        b.vx = v[0];
        b.vy = v[1];
        b.vz = v[2];
        b.avanti = aereo_.verso_mondo({1, 0, 0});
        b.destra = aereo_.verso_mondo({0, 1, 0});
        b.giu = aereo_.verso_mondo({0, 0, 1});
        const int k = firma_.indice_configurazione("torretta_fuori");
        if (k >= 0 && (torretta_fuori_ || torretta_moto_ > 0.0)) b.configurazioni |= 1u << k;
        difesa_->passo(static_cast<double>(passi_) / 60.0, dt, b, firma_, aereo_.prua(), aereo_.rollio());
    }
}

std::optional<std::array<double, 3>> VoloProva::punto_guardato() const {
    const auto& s = aereo_.stato();
    return punto_a_terra({s.x, s.y, s.z - 2.0}, aereo_.verso_mondo(verso_torretta(torretta_.az(), torretta_.el())));
}

std::uint64_t VoloProva::impronta() const {
    return aereo_.impronta() ^ torretta_.impronta() ^ passi_ ^ (difesa_ ? difesa_->impronta() : 0u);
}

void VoloProva::disegna_torretta(Tela& t, const Posa& a, double az, double el) {
    // linea di mira dagli assi dell'aereo al mondo; immagine raddrizzata (niente rollio)
    const auto d = corpo_a_mondo(a.prua, a.becc, a.rollio, verso_torretta(az, el));
    const auto chiaro = static_cast<std::uint8_t>(blocco::AMBRA + 7), scuro = static_cast<std::uint8_t>(blocco::AMBRA);
    if (!torretta_fuori()) {
        t.rettangolo_pieno(MFD.x, MFD.y, MFD.w, MFD.h, scuro);
        const char* testo = torretta_moto_ > 0.0 ? (torretta_fuori_ ? "TORRETTA IN USCITA" : "TORRETTA IN RIENTRO")
                                                 : "TORRETTA RIENTRATA · T";
        b10_.disegna(t, MFD.x + MFD.w / 2, MFD.y + MFD.h / 2 - 5, testo, static_cast<std::uint8_t>(blocco::AMBRA + 5),
                     Allinea::centro);
        return;
    }
    const Camera cam({a.x, a.y, a.z - 2.0}, std::atan2(d[0], d[1]) / G, std::asin(std::clamp(d[2], -1.0, 1.0)) / G, 0.0,
                     MFD, torretta_.campo_deg());
    resa_->disegna(t, cam, il_);
    if (difesa_) resa_->disegna_istanze(t, cam, difesa_->istanze(), static_cast<double>(passi_) / 60.0);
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
    for (const int s : {-1, 1}) {
        t.linea_orizzontale(cx + s * 6, cx + s * 24, cy, chiaro);
        t.linea_verticale(cx, cy + s * 6, cy + s * 24, chiaro);
    }
    // indicatore del brandeggio in alto a destra: 0…−160° × ±35° a un quarto di pixel per grado
    const int bx = MFD.x + MFD.w - 24, by = MFD.y + 18;
    t.cornice(bx - 1, by - 1, 20, 42, chiaro);
    t.rettangolo_pieno(bx + static_cast<int>(std::lround((az + 35.0) / 4.0)) - 1, by + static_cast<int>(std::lround(-el / 4.0)) - 1,
                       3, 3, chiaro);
    static const char* ZOOM[CAMPI_TV] = {"×1", "×3,5", "×16"};
    b7_.disegna(t, MFD.x + 5, MFD.y + 5, punto_ ? "TV · STAB" : "TV", chiaro, Allinea::sinistra, scuro);
    b7_.disegna(t, MFD.x + MFD.w - 5, MFD.y + 5, ZOOM[torretta_.campo()], chiaro, Allinea::destra, scuro);
    std::string basso = "AZ " + numero(az, 1, true) + "°  EL " + numero(el, 1, true) + "°";
    if (punto_) {
        const double dx = (*punto_)[0] - a.x, dy = (*punto_)[1] - a.y, dz = (*punto_)[2] - a.z;
        basso += "  D " + numero(std::sqrt(dx * dx + dy * dy + dz * dz) / 1000.0, 2);
    }
    b7_.disegna(t, MFD.x + 5, MFD.y + MFD.h - 12, basso, chiaro, Allinea::sinistra, scuro);
    if (torretta_.al_limite()) {
        const int w = b7_.misura("LIMITE") + 8;
        t.rettangolo_pieno(MFD.x + MFD.w - 5 - w, MFD.y + MFD.h - 15, w, 12, chiaro);
        b7_.disegna(t, MFD.x + MFD.w - 9, MFD.y + MFD.h - 12, "LIMITE", scuro, Allinea::destra);
    }
}

void VoloProva::disegna_hud(Tela& t, const Posa& a) {
    // HUD a fosforo verde sulla vista dal muso: scala di beccheggio, vettore velocità, velocità e quota, avvisi
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), ombra = static_cast<std::uint8_t>(blocco::HUD);
    const Camera cam({a.x, a.y, a.z}, a.prua, a.becc, a.rollio, FINESTRA, CAMPO_MUSO);
    t.imposta_ritaglio(FINESTRA);
    auto proietta = [&](double prua_deg, double elev_deg, int& sx, int& sy) {
        const double e = elev_deg * G, p = prua_deg * G;
        const V3 q = cam.in_camera({a.x + std::sin(p) * std::cos(e) * 1000.0, a.y + std::cos(p) * std::cos(e) * 1000.0,
                                    a.z + std::sin(e) * 1000.0});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    // scala di beccheggio: l'orizzonte lungo, poi ogni 5° (tratteggiate sotto l'orizzonte), numeri ogni 10°
    const int base = static_cast<int>(std::floor(a.becc / 5.0)) * 5;
    for (int pe = base - 15; pe <= base + 20; pe += 5) {
        if (pe < -85 || pe > 85) continue;
        const double largo = pe == 0 ? 14.0 : 5.0, buco = pe == 0 ? 0.0 : 1.5;
        for (const int lato : {-1, 1}) {
            int x0, y0, x1, y1;
            if (!proietta(a.prua + lato * buco, pe, x0, y0) || !proietta(a.prua + lato * largo, pe, x1, y1)) continue;
            if (pe < 0) {
                for (int k = 0; k < 6; k += 2) {
                    const int ax = x0 + (x1 - x0) * k / 6, ay = y0 + (y1 - y0) * k / 6;
                    const int bx = x0 + (x1 - x0) * (k + 1) / 6, by = y0 + (y1 - y0) * (k + 1) / 6;
                    t.linea(ax, ay, bx, by, verde);
                }
            } else {
                t.linea(x0, y0, x1, y1, verde);
            }
            if (pe != 0 && pe % 10 == 0) b7_.disegna(t, x1 + (lato > 0 ? 4 : -4), y1 - 3, std::to_string(pe), verde,
                                                     lato > 0 ? Allinea::sinistra : Allinea::destra);
        }
    }
    // riferimento dell'asse dell'aereo al centro e vettore velocità
    const int cx = FINESTRA.x + FINESTRA.w / 2, cy = FINESTRA.y + FINESTRA.h / 2;
    t.linea_orizzontale(cx - 12, cx - 4, cy, verde);
    t.linea_orizzontale(cx + 4, cx + 12, cy, verde);
    t.linea_verticale(cx, cy - 3, cy - 1, verde);
    const auto& s = aereo_.stato();
    const auto vel = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vn = std::sqrt(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]);
    if (vn > 1.0) {
        const V3 q = cam.in_camera({a.x + vel[0] / vn * 1000.0, a.y + vel[1] / vn * 1000.0, a.z + vel[2] / vn * 1000.0});
        if (q.z > 1.0) {
            const int vx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
            const int vy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
            t.cornice(vx - 3, vy - 3, 7, 7, verde);
            t.linea_orizzontale(vx - 9, vx - 4, vy, verde);
            t.linea_orizzontale(vx + 4, vx + 9, vy, verde);
            t.linea_verticale(vx, vy - 8, vy - 4, verde);
        }
    }
    t.togli_ritaglio();
    // velocità indicata a sinistra, quota a destra, prua in alto (unità sovietiche: km/h e metri)
    const int y0 = FINESTRA.y + FINESTRA.h / 2 - 6;
    b10_.disegna(t, 70, y0, "V " + numero(aereo_.velocita_indicata() * 3.6, 0), verde, Allinea::sinistra, ombra);
    b10_.disegna(t, 570, y0, "H " + numero(a.z, 0), verde, Allinea::destra, ombra);
    b7_.disegna(t, 570, y0 + 16, "SUOLO " + numero(a.z - terreno_.quota(a.x, a.y), 0), verde, Allinea::destra, ombra);
    b7_.disegna(t, 70, y0 + 16, "M " + numero(aereo_.mach(), 2), verde, Allinea::sinistra, ombra);
    b10_.disegna(t, cx, FINESTRA.y + 22, numero(std::fmod(a.prua + 360.0, 360.0), 0), verde, Allinea::centro, ombra);
    b7_.disegna(t, 70, FINESTRA.y + FINESTRA.h - 30, "N " + numero(aereo_.nz(), 1) + "  ALFA " + numero(aereo_.alfa(), 1),
                verde, Allinea::sinistra, ombra);
    b7_.disegna(t, 570, FINESTRA.y + FINESTRA.h - 30, "MANETTA " + manetta_testo(aereo_), verde, Allinea::destra, ombra);
    // modi e avvisi al centro in basso; «TERRA» lampeggia
    std::string avviso;
    if (aereo_.modo_sau() == ModoSau::orizzonte) avviso = "SAU ORIZZONTE";
    if (aereo_.modo_sau() == ModoSau::quota) avviso = "SAU QUOTA";
    if (aereo_.limite_g()) avviso = "SOVRACCARICO";
    if (aereo_.limite_alfa()) avviso = "ANGOLO CRITICO";
    const double suolo = a.z - terreno_.quota(a.x, a.y);
    if (suolo < 150.0 && aereo_.velocita_verticale() < -5.0 && (passi_ / 15) % 2 == 0) avviso = "TERRA";
    if (!avviso.empty()) b10_.disegna(t, cx, FINESTRA.y + FINESTRA.h - 44, avviso, verde, Allinea::centro, ombra);
}

void VoloProva::disegna_beryoza(Tela& t, int x0, int y0) {
    // l'indicatore dell'SPO-15 (dossier 02 §4.1): sagoma dell'aereo con le spie d'azimut attorno (10°, 30°, 50°, 90°
    // e i due settori posteriori), la spia rossa d'aggancio al centro, la scala di potenza a passi di 2 dB e le lettere
    // dei tipi. Verde a ogni rilevazione, giallo per la minaccia principale.
    const int w = 96, h = 196;
    t.rettangolo_pieno(x0, y0, w, h, blocco::NERI + 1);
    t.cornice(x0, y0, w, h, blocco::NERI + 4);
    b7_.disegna(t, x0 + w / 2, y0 + 4, "SPO-15", blocco::NERI + 6, Allinea::centro);
    const int cx = x0 + w / 2, cy = y0 + 62;
    const auto spia = [](int colore, int stato) { return static_cast<std::uint8_t>(blocco::SPIE + colore * 4 + stato); };
    constexpr int ROSSO = 0, GIALLO = 1, VERDE = 2;
    // sagoma
    t.linea_verticale(cx, cy - 12, cy + 12, blocco::NERI + 6);
    t.linea_orizzontale(cx - 10, cx + 10, cy + 2, blocco::NERI + 6);
    t.linea_orizzontale(cx - 4, cx + 4, cy + 11, blocco::NERI + 6);
    static constexpr double SETTORI[10] = {-10, 10, -30, 30, -50, 50, -90, 90, -150, 150};
    const auto& cont = difesa_ ? difesa_->beryoza() : std::vector<Contatto>{};
    // minaccia principale: in aggancio, altrimenti la più forte
    const Contatto* principale = nullptr;
    for (const auto& c : cont)
        if (!principale || (c.aggancio && !principale->aggancio) ||
            (c.aggancio == principale->aggancio && c.livello_db > principale->livello_db))
            principale = &c;
    auto settore = [](double r) {
        int k = 0;
        for (int i = 1; i < 10; ++i)
            if (std::abs(std::remainder(r - SETTORI[i], 360.0)) < std::abs(std::remainder(r - SETTORI[k], 360.0))) k = i;
        return k;
    };
    for (int i = 0; i < 10; ++i) {
        const double a = SETTORI[i] * G;
        const int lx = cx + static_cast<int>(std::lround(std::sin(a) * 34.0)), ly = cy - static_cast<int>(std::lround(std::cos(a) * 34.0));
        std::uint8_t col = spia(VERDE, 0);
        for (const auto& c : cont)
            if (settore(c.rilevamento) == i) col = &c == principale ? spia(GIALLO, 2) : spia(VERDE, 2);
        t.rettangolo_pieno(lx - 3, ly - 3, 7, 7, col);
    }
    const bool aggancio = principale && principale->aggancio;
    t.rettangolo_pieno(cx - 4, cy - 22, 9, 7, aggancio && (passi_ / 8) % 2 == 0 ? spia(ROSSO, 2) : spia(ROSSO, 0));
    // scala di potenza: 15 spie da 2 dB
    const int livelli = principale ? static_cast<int>(principale->livello_db / 2.0) : 0;
    for (int i = 0; i < 15; ++i) {
        const int colore = i < 8 ? VERDE : i < 12 ? GIALLO : ROSSO;
        t.rettangolo_pieno(x0 + 6 + i * 6, y0 + 114, 5, 8, spia(colore, i < livelli ? 2 : 0));
    }
    b7_.disegna(t, x0 + 6, y0 + 126, "POTENZA", blocco::NERI + 5);
    // lettere dei tipi (libreria a 6 tipi): П З Х Н F С
    static constexpr const char* LETTERE[6] = {"П", "З", "X", "H", "F", "C"};
    static constexpr char CODICI[6] = {'P', 'Z', 'X', 'N', 'F', 'C'};
    for (int i = 0; i < 6; ++i) {
        const bool acceso = principale && principale->tipo == CODICI[i];
        const int lx = x0 + 6 + (i % 3) * 30, ly = y0 + 142 + (i / 3) * 22;
        t.rettangolo_pieno(lx, ly, 24, 18, acceso ? spia(GIALLO, 2) : blocco::NERI + 2);
        b10_.disegna(t, lx + 12, ly + 4, LETTERE[i], acceso ? blocco::NERI : blocco::NERI + 4, Allinea::centro);
    }
    if (!difesa_) b7_.disegna(t, cx, y0 + h - 12, "NESSUNA MINACCIA", blocco::NERI + 4, Allinea::centro);
}

void VoloProva::disegna_carta(Tela& t, const Posa& a) {
    // carta di controllo (F3): la carta d'epoca dal suolo e dalle curve di livello, i radar con la portata a Pd 0,5
    // contro il Prizrak nell'aspetto di questo momento (senza terreno), la scia e i punti in cui è stato scoperto
    constexpr double SCALA = 250.0;   // metri per pixel
    const Rettangolo& r = FINESTRA;
    const double cx = r.x + r.w / 2.0, cy = r.y + r.h / 2.0;
    auto mondo = [&](double px, double py, double& x, double& y) { x = a.x + (px - cx) * SCALA; y = a.y - (py - cy) * SCALA; };
    auto schermo = [&](double x, double y, int& px, int& py) {
        px = static_cast<int>(std::lround(cx + (x - a.x) / SCALA));
        py = static_cast<int>(std::lround(cy - (y - a.y) / SCALA));
    };
    const double x0 = terreno_.x(0) - terreno_.lato() / 2, y0 = terreno_.y(0) + terreno_.lato() / 2;
    for (int py = r.y; py < r.y + r.h; ++py) {
        std::uint8_t* riga = t.riga(py);
        for (int px = r.x; px < r.x + r.w; ++px) {
            double x, y;
            mondo(px + 0.5, py + 0.5, x, y);
            const int c = static_cast<int>((x - x0) / terreno_.lato()), rr = static_cast<int>((y0 - y) / terreno_.lato());
            if (c < 0 || rr < 0 || c >= terreno_.colonne() || rr >= terreno_.righe()) { riga[px] = blocco::NERI + 1; continue; }
            std::uint8_t col = blocco::CARTA;   // carta bianca
            switch (terreno_.suolo_cella(c, rr)) {
                case Suolo::latifoglie: case Suolo::conifere: col = blocco::CARTA + 1; break;
                case Suolo::acqua: col = blocco::CARTA + 2; break;
                case Suolo::abitato: col = blocco::CARTA + 4; break;
                case Suolo::industria: col = blocco::CARTA + 3; break;
                default: break;
            }
            // curve di livello ogni 100 m
            const int q = static_cast<int>(terreno_.quota(x, y) / 100.0);
            double xd, yd;
            mondo(px + 1.5, py + 0.5, xd, yd);
            const int qd = static_cast<int>(terreno_.quota(xd, yd) / 100.0);
            mondo(px + 0.5, py + 1.5, xd, yd);
            const int qb = static_cast<int>(terreno_.quota(xd, yd) / 100.0);
            if (q != qd || q != qb) col = blocco::CARTA + 3;
            riga[px] = col;
        }
    }
    t.imposta_ritaglio(r);
    const auto inchiostro = static_cast<std::uint8_t>(blocco::CARTA + 6), timbro = static_cast<std::uint8_t>(blocco::CARTA + 7);
    // scia del volo e punti di scoperta
    for (std::size_t i = 1; i < scia_.size(); ++i) {
        int ax, ay, bx, by;
        schermo(scia_[i - 1][0], scia_[i - 1][1], ax, ay);
        schermo(scia_[i][0], scia_[i][1], bx, by);
        t.linea(ax, ay, bx, by, inchiostro);
    }
    if (difesa_) {
        const auto& s = aereo_.stato();
        const auto avanti = aereo_.verso_mondo({1, 0, 0}), destra = aereo_.verso_mondo({0, 1, 0}), giu = aereo_.verso_mondo({0, 0, 1});
        for (const auto& rp : difesa_->radar()) {
            const Radar& rd = *rp;
            int px, py;
            schermo(rd.x(), rd.y(), px, py);
            // portata a Pd 0,5 contro la σ che il Prizrak mostra ora a quel radar
            const double dx = s.x - rd.x(), dy = s.y - rd.y(), dz = s.z - rd.z(), dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            const double ux = -dx / dist, uy = -dy / dist, uz = -dz / dist;
            const double bxv = ux * avanti[0] + uy * avanti[1] + uz * avanti[2], byv = ux * destra[0] + uy * destra[1] + uz * destra[2];
            const double bzv = ux * giu[0] + uy * giu[1] + uz * giu[2];
            const double sigma = firma_.sigma(rd.dati().f_ghz, std::atan2(byv, bxv) / G, std::asin(std::clamp(-bzv, -1.0, 1.0)) / G);
            const double r50 = std::pow(rd.dati().k_r() * sigma / snr_richiesto_sw1(0.5, rd.dati().pfa), 0.25) / SCALA;
            const int n = 72;
            for (int k = 0; k < n; k += 2) {
                const double a0 = 2 * std::numbers::pi * k / n, a1 = 2 * std::numbers::pi * (k + 1) / n;
                t.linea(px + static_cast<int>(r50 * std::sin(a0)), py - static_cast<int>(r50 * std::cos(a0)),
                        px + static_cast<int>(r50 * std::sin(a1)), py - static_cast<int>(r50 * std::cos(a1)), timbro);
            }
            for (const auto& p : rd.storia(1))
                if (p.scoperto) {
                    int qx, qy;
                    schermo(p.x, p.y, qx, qy);
                    t.linea(qx - 2, qy - 2, qx + 2, qy + 2, timbro);
                    t.linea(qx - 2, qy + 2, qx + 2, qy - 2, timbro);
                }
            t.rettangolo_pieno(px - 2, py - 2, 5, 5, rd.traccia(1) ? timbro : inchiostro);
            b7_.disegna(t, px + 5, py - 3, rd.dati().nome, inchiostro);
        }
    }
    // il Prizrak: una freccia nella direzione della prua
    const double p = a.prua * G;
    const int ex = static_cast<int>(cx + 9 * std::sin(p)), ey = static_cast<int>(cy - 9 * std::cos(p));
    t.linea(static_cast<int>(cx), static_cast<int>(cy), ex, ey, inchiostro);
    t.rettangolo_pieno(static_cast<int>(cx) - 1, static_cast<int>(cy) - 1, 3, 3, inchiostro);
    t.togli_ritaglio();
    b7_.disegna(t, r.x + 8, r.y + 6, "CARTA DI CONTROLLO · 1 PX = 250 M · F3 TORNA AL MUSO", inchiostro);
    b7_.disegna(t, r.x + 8, r.y + 18, "CERCHI: PORTATA A PD 0,5 NELL'ASPETTO ATTUALE (SENZA TERRENO) · X: SCOPERTE", inchiostro);
}

void VoloProva::disegna(Tela& t, double alfa, const Diagnostica& d) {
    // posa interpolata tra due passi (la prua per la via più corta)
    auto mix = [alfa](double a, double b) { return a + (b - a) * alfa; };
    auto mix_ang = [alfa](double a, double b) { return a + std::remainder(b - a, 360.0) * alfa; };
    const Posa a{mix(posa_prec_.x, posa_.x), mix(posa_prec_.y, posa_.y), mix(posa_prec_.z, posa_.z),
                 mix_ang(posa_prec_.prua, posa_.prua), mix(posa_prec_.becc, posa_.becc), mix_ang(posa_prec_.rollio, posa_.rollio)};
    const double az = precedente_.az() + (torretta_.az() - precedente_.az()) * alfa;
    const double el = precedente_.el() + (torretta_.el() - precedente_.el()) * alfa;

    t.riempi(blocco::SUKHOI + 2);
    t.rettangolo_pieno(0, 0, LARGHEZZA_TELA, 28, blocco::NERI + 1);
    a14_.disegna(t, 12, 7, "ПPИЗPAK · VOLO", blocco::NERI + 7);
    b7_.disegna(t, 628, 11, "NODO 4 · IL NEMICO CHE VEDE", blocco::NERI + 5, Allinea::destra);

    const auto t0 = std::chrono::steady_clock::now();
    const Camera muso({a.x, a.y, a.z}, a.prua, a.becc, a.rollio, FINESTRA, CAMPO_MUSO);
    if (carta_) {
        disegna_carta(t, a);
    } else {
        resa_->disegna(t, muso, il_);
        if (difesa_) resa_->disegna_istanze(t, muso, difesa_->istanze(), static_cast<double>(passi_) / 60.0);
        disegna_hud(t, a);
    }
    const auto st = resa_->statistiche();
    t.rettangolo_pieno(MFD.x - 4, MFD.y - 4, MFD.w + 8, MFD.h + 8, blocco::NERI + 2);
    t.cornice(MFD.x - 4, MFD.y - 4, MFD.w + 8, MFD.h + 8, blocco::NERI + 4);
    disegna_torretta(t, a, az, el);
    ms_resa_ += (std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() - ms_resa_) * 0.1;
    if (schianto_) {
        const int cy = FINESTRA.y + FINESTRA.h / 2;
        t.rettangolo_pieno(120, cy - 16, 400, 32, blocco::NERI + 1);
        t.cornice(120, cy - 16, 400, 32, blocco::ROSSI + 3);
        a14_.disegna(t, 320, cy - 7, "SCHIANTO · R PER RIPARTIRE", blocco::ROSSI + 3, Allinea::centro);
    }

    disegna_beryoza(t, 280, 276);

    const std::uint8_t et = blocco::NERI + 6, va = blocco::AMBRA + 6;
    int y = 284;
    auto riga = [&](const std::string& nome, const std::string& valore) {
        b7_.disegna(t, 384, y, nome, et);
        b7_.disegna(t, 630, y, valore, va, Allinea::destra);
        y += 12;
    };
    riga("VELOCITÀ VERA · MACH", numero(aereo_.velocita() * 3.6, 0) + " KM/H · " + numero(aereo_.mach(), 2));
    riga("VARIOMETRO", numero(aereo_.velocita_verticale(), 0, true) + " M/S");
    riga("PRUA · BECCHEGGIO · ROLLIO", numero(std::fmod(a.prua + 360.0, 360.0), 0) + " · " + numero(a.becc, 0) + " · " +
                                          numero(a.rollio, 0));
    riga("MANETTA · SPINTA", manetta_testo(aereo_) + " · " + numero(aereo_.spinta() / 9806.65, 1) + " T");
    riga("CARBURANTE · MASSA", numero(aereo_.carburante(), 0) + " · " + numero(aereo_.massa(), 0) + " KG");
    if (difesa_) {
        std::string tr;
        for (const auto& r : difesa_->radar()) tr += r->traccia(1) ? "T" : "·";
        riga("HAWK · TRACCE", std::string(nome_stato(difesa_->stato_batteria())) + " · " + tr);
    } else {
        riga("DIFESA", errore_difesa_.empty() ? "ASSENTE" : "ERRORE NEI DATI");
    }
    riga("TRIANGOLI · RESA", std::to_string(st.triangoli) + " · " + numero(ms_resa_, 1) + " MS");
    riga("FOTOGRAMMI/S", numero(d.fps, 0));
    y += 2;
    if (!errore_difesa_.empty()) {
        b7_.disegna(t, 384, y, errore_difesa_.substr(errore_difesa_.size() > 44 ? errore_difesa_.size() - 44 : 0), blocco::ROSSI + 3);
        y += 11;
    }
    b7_.disegna(t, 384, y, "FRECCE CLOCHE · = − MANETTA · TAB PB", blocco::NERI + 5);
    b7_.disegna(t, 384, y + 11, ", . PEDALI · H ORIZZONTE · Q QUOTA · R", blocco::NERI + 5);
    b7_.disegna(t, 384, y + 22, "TASTIERINO TORRETTA · F1 BANCO", blocco::NERI + 5);
}

}  // namespace prizrak
