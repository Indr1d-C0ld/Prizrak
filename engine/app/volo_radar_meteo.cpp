// Il radar meteorologico sulla pagina MET dell'MFD sinistro (nodo 39, dossier 22): il fascio spazza il settore e riempie l'immagine a raggi e tacche di distanza.
// La riflettività viene dal tempo del teatro, con la distanza e l'attenuazione della pioggia fra sé e la cella: dietro una cella forte c'è un'ombra nera che sembra aria buona.
// Lo stato è deterministico, ma quel che si vede non entra nell'impronta: conta l'emissione, che gli ascoltatori sentono.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <numbers>
#include <string>

#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr double SCALE_KM[4] = {30.0, 50.0, 125.0, 250.0};
constexpr double ANELLI_KM[4] = {10.0, 10.0, 25.0, 50.0};
constexpr double GIRI_GRADI_S = 80.0;         // dossier 22
constexpr double SEMI_FASCIO = 2.5 * G;       // fascio di 5°: STIMA [B], dossier 22
constexpr double SEMI_VENTAGLIO = 15.0 * G;   // ZEMLIA, ventaglio di 30°
constexpr double RID_DB = 4.8;                // da 9 kW a 3 kW
std::string numero(double v, int cifre) {
    char b[32];
    std::snprintf(b, sizeof b, "%.*f", cifre, v);
    return b;
}
}  // namespace

int VoloProva::rm_scala_km() const { return static_cast<int>(SCALE_KM[static_cast<std::size_t>(rm_scala_)]); }

bool VoloProva::radar_meteo_emette() const { return rm_modo_ != RmModo::gotov && avionica_.funziona(Avionica::radar_meteo); }

// la leva POT.RID fa in ogni modo quel che il modo RID fa sul meteo: un terzo della potenza, meno portata e meno da sentire
bool VoloProva::radar_meteo_ridotto() const { return rm_modo_ == RmModo::rid || (regole_.comandi_cabina && pannello("pot_rid") != 0); }

void VoloProva::passo_radar_meteo(double dt) {
    const bool emette = radar_meteo_emette();
    if (difesa_) difesa_->radar_meteo(emette, rm_az_, radar_meteo_ridotto());
    if (!emette) return;
    const double lim = rm_stretto_ ? 20.0 : 45.0;
    rm_az_ += rm_verso_ * GIRI_GRADI_S * dt;
    if (rm_az_ > lim) rm_az_ = lim, rm_verso_ = -1;
    if (rm_az_ < -lim) rm_az_ = -lim, rm_verso_ = 1;
    scandisci_radar_meteo(static_cast<int>(std::lround(rm_az_)));
}

void VoloProva::scandisci_radar_meteo(int az) {
    const int i_raggio = std::clamp(az + RM_RAGGI / 2, 0, RM_RAGGI - 1);
    auto& raggio = rm_eco_[static_cast<std::size_t>(i_raggio)];
    // a tratti, un apparato colpito perde raggi interi
    if (avionica_.stato(Avionica::radar_meteo) == Avionica::Stato::a_tratti && (passi_ / 20) % 3 == 0) {
        raggio.fill(0);
        return;
    }
    const auto& s = aereo_.stato();
    const double dir = (aereo_.prua() + az) * G, ux = std::sin(dir), uy = std::cos(dir);
    const double scala_m = SCALE_KM[static_cast<std::size_t>(rm_scala_)] * 1000.0, dr = scala_m / RM_TACCHE;
    const double tilt = rm_tilt_ * G, r0 = (rm_modo_ == RmModo::kontur ? 40.0 : 10.0) * 1000.0;
    const bool suolo = rm_modo_ == RmModo::zemlia || rm_modo_ == RmModo::snos;
    const double rid = radar_meteo_ridotto() ? RID_DB : 0.0;
    double attenua = 0.0;        // dB, a due vie, dalla pioggia già attraversata
    double angolo_max = -1e9;    // la cresta più alta vista finora: dietro c'è l'ombra del rilievo
    for (int g = 0; g < RM_TACCHE; ++g) {
        const double r = (g + 0.5) * dr, x = s.x + ux * r, y = s.y + uy * r, z = s.z + r * std::sin(tilt);
        const double quota = terreno_.quota(x, y);
        const double elev_suolo = std::atan2(quota - s.z, r);
        const bool nascosto = elev_suolo < angolo_max - 0.0005;
        angolo_max = std::max(angolo_max, elev_suolo);
        std::uint8_t v = 0;
        if (suolo) {
            // la mappa: chi è in vista e dentro il ventaglio rende secondo il suolo. L'acqua specchia via il fascio
            if (!nascosto && std::abs(elev_suolo - tilt) < SEMI_VENTAGLIO) {
                const int c = static_cast<int>((x - terreno_.x(0)) / terreno_.lato()), rg = static_cast<int>((terreno_.y(0) - y) / terreno_.lato());
                const Suolo q = c >= 0 && rg >= 0 && c < terreno_.colonne() && rg < terreno_.righe() ? terreno_.suolo_cella(c, rg) : Suolo::campi;
                v = q == Suolo::acqua ? 0 : q == Suolo::abitato || q == Suolo::industria ? 3 : q == Suolo::roccia || q == Suolo::conifere || q == Suolo::latifoglie ? 2 : 1;
            }
        } else {
            // il fascio ha uno spessore: conta il massimo fra il centro e gli orli, ma l'attenuazione si paga comunque
            const double dz = r * std::tan(SEMI_FASCIO);
            double dbz = meteo_ora_.dbz_a(x, y, z);
            dbz = std::max({dbz, meteo_ora_.dbz_a(x, y, z + dz), meteo_ora_.dbz_a(x, y, z - dz)});
            const double e = dbz - 20.0 * std::log10(std::max(r, r0) / r0) - attenua - rid;
            if (!nascosto) {
                if (e >= 40.0) v = rm_modo_ == RmModo::kontur ? 4 : 3;
                else if (e >= 30.0) v = 2;
                else if (e >= 20.0) v = 1;
            }
            // il suolo sporca l'immagine se il fascio lo tocca: per questo il tilt si alza
            if (!nascosto && v == 0 && z - dz < quota) v = 1;
            const double mm = dbz > 0.0 ? std::pow(std::pow(10.0, dbz / 10.0) / 200.0, 1.0 / 1.6) : 0.0;
            attenua += 2.0 * gamma_pioggia_db_km(9.37, mm) * dr / 1000.0;
        }
        raggio[static_cast<std::size_t>(g)] = v;
    }
}

void VoloProva::tasto_radar_meteo(int tasto) {
    static constexpr RmModo ORDINE[] = {RmModo::gotov, RmModo::meteo, RmModo::rid, RmModo::kontur, RmModo::zemlia, RmModo::snos};
    if (tasto == 5) {
        const auto* it = std::find(std::begin(ORDINE), std::end(ORDINE), rm_modo_);
        rm_modo_ = ORDINE[(static_cast<std::size_t>(it - std::begin(ORDINE)) + 1) % std::size(ORDINE)];
        for (auto& r : rm_eco_) r.fill(0);
    }
    if (tasto == 6) {
        rm_scala_ = (rm_scala_ + 1) % 4;
        for (auto& r : rm_eco_) r.fill(0);
    }
    if (tasto == 7) rm_tilt_ = std::min(rm_tilt_ + 0.5, 15.0);
    if (tasto == 8) rm_tilt_ = std::max(rm_tilt_ - 0.5, -15.0);
    if (tasto == 9) {
        rm_stretto_ = !rm_stretto_;
        for (auto& r : rm_eco_) r.fill(0);
    }
}

int VoloProva::rm_posizione() const {
    return avionica_.inserito(Avionica::radar_meteo) ? 1 + static_cast<int>(rm_modo_) : 0;
}

void VoloProva::rm_imposta(int posizione) {
    // il selettore sulla console F9: la prima posizione stacca il radar, le altre sono i suoi modi
    if ((posizione > 0) != avionica_.inserito(Avionica::radar_meteo)) avionica_.interruttore(Avionica::radar_meteo);
    if (posizione > 0) rm_modo_ = static_cast<RmModo>(std::clamp(posizione - 1, 0, 5));
    for (auto& r : rm_eco_) r.fill(0);
}

void VoloProva::pagina_radar_meteo() {
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al); };
    t.riempi(static_cast<std::uint8_t>(C));
    if (avionica_.stato(Avionica::radar_meteo) == Avionica::Stato::spento || !avionica_.inserito(Avionica::radar_meteo)) {
        scrivi(64, 40, !avionica_.inserito(Avionica::radar_meteo) ? "RADAR DISINSERITO" : "RADAR FUORI USO", 7, Allinea::centro);
        return;
    }
    static const char* NOMI[] = {"GOTOV", "METEO", "RID", "KONTUR", "ZEMLIA", "SNOS"};
    // l'origine in basso al centro; il raggio della scala è l'altezza della pagina
    const int cx = 64, cy = 87, R = 72;
    const double semi = rm_stretto_ ? 20.0 : 45.0;
    const auto valore = [&](int ra, int ta) -> int {
        if (ra < 0 || ra >= RM_RAGGI || ta < 0 || ta >= RM_TACCHE) return 0;
        return rm_eco_[static_cast<std::size_t>(ra)][static_cast<std::size_t>(ta)];
    };
    if (radar_meteo_emette())
        for (int y = cy - R; y <= cy; ++y)
            for (int x = cx - R; x <= cx + R; ++x) {
                if (x < 0 || x >= 128 || y < 12) continue;
                const double dx = x - cx, dy = cy - y, d = std::hypot(dx, dy);
                if (d > R || d < 1.0) continue;
                const double az = std::atan2(dx, dy) / G;
                if (std::abs(az) > semi) continue;
                const int ra = static_cast<int>(std::lround(az)) + RM_RAGGI / 2, ta = static_cast<int>(d / R * RM_TACCHE);
                const int v = valore(ra, ta);
                int g = 0;
                if (v == 4) {
                    // Il contorno: dentro l'isoeco il segnale sparisce, e resta il bordo vivo che lo chiude (dossier 22)
                    const bool bordo = valore(ra - 1, ta) != 4 || valore(ra + 1, ta) != 4 || valore(ra, ta - 1) != 4 || valore(ra, ta + 1) != 4;
                    if (!bordo) continue;
                    g = 7;
                } else {
                    g = v == 3 ? 7 : v == 2 ? 5 : v == 1 ? 3 : 0;
                }
                if (g > 0) t.pixel(x, y, static_cast<std::uint8_t>(C + g));
            }
    // il settore, gli anelli di distanza, la prua
    for (const double lato : {-semi, semi}) t.linea(cx, cy, cx + static_cast<int>(std::lround(std::sin(lato * G) * R)), cy - static_cast<int>(std::lround(std::cos(lato * G) * R)), static_cast<std::uint8_t>(C + 3));
    const double scala = SCALE_KM[static_cast<std::size_t>(rm_scala_)], anello = ANELLI_KM[static_cast<std::size_t>(rm_scala_)];
    for (double km = anello; km <= scala + 0.1; km += anello) {
        const double r = km / scala * R;
        for (double a = -semi; a <= semi; a += 3.0) {
            const int x = cx + static_cast<int>(std::lround(std::sin(a * G) * r)), y = cy - static_cast<int>(std::lround(std::cos(a * G) * r));
            if (y >= 12) t.pixel(x, y, static_cast<std::uint8_t>(C + 4));
        }
    }
    t.linea(cx, cy - R, cx, cy - R + 3, static_cast<std::uint8_t>(C + 5));
    if (radar_meteo_emette()) t.linea(cx, cy, cx + static_cast<int>(std::lround(std::sin(rm_az_ * G) * R)), cy - static_cast<int>(std::lround(std::cos(rm_az_ * G) * R)), static_cast<std::uint8_t>(C + 6));
    scrivi(3, 2, NOMI[static_cast<int>(rm_modo_)], radar_meteo_emette() ? 7 : 5);
    scrivi(64, 2, std::to_string(rm_scala_km()) + " KM", 6, Allinea::centro);
    scrivi(125, 2, std::string("T ") + (rm_tilt_ < 0.0 ? "-" : "+") + numero(std::abs(rm_tilt_), 1), 6, Allinea::destra);
    if (radar_meteo_emette()) scrivi(3, 80, "IZL", 7);   // emette: chi ascolta sente
    if (radar_meteo_emette() && rm_modo_ != RmModo::rid && radar_meteo_ridotto()) scrivi(3, 70, "POT.RID", 6);   // la leva: un terzo della potenza
    if (rm_modo_ == RmModo::gotov) scrivi(64, 44, "NON EMETTE", 5, Allinea::centro);
    if (rm_modo_ == RmModo::snos && radar_meteo_emette()) {
        // la deriva, misurata sul suolo: angolo fra la prua e la rotta sul terreno
        const auto& st = aereo_.stato();
        const auto v = aereo_.verso_mondo({st.u, st.v, st.w});
        const auto w = aereo_.vento();
        const double deriva = std::remainder(std::atan2(v[0] + w[0], v[1] + w[1]) / G - aereo_.prua(), 360.0);
        scrivi(125, 80, std::string("SNOS ") + (deriva < 0.0 ? "-" : "+") + numero(std::abs(deriva), 1), 7, Allinea::destra);
    }
}

}  // namespace prizrak
