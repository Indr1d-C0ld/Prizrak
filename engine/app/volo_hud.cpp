// L'HUD (nodo 12; tavola 3, concept 02 §4.1, dossier 10 §4.3). A fosforo verde nella sua zona, collimato: scala di beccheggio, asse,
// vettore velocità, punto di rotta e obiettivo sono proiettati col mondo. Due modi, che decide il sistema d'arma: NAV, e ATT con la
// torretta fuori, che aggiunge il quadrato sulla linea di mira (o la freccia, se è fuori dal campo), il riquadro coi dati dell'obiettivo e
// l'indice di sgancio. Qui si legge soltanto: niente di questo file tocca la simulazione. La forma dei simboli dell'ILS-31 non è stata
// trovata (dossier 10 §4.3): è una PROPOSTA, con le sigle italiane e le unità sovietiche.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "grafica/tela.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr int NASTRO_PX = 44;            // mezza altezza dei nastri
constexpr double NASTRO_SCALA = 0.5;     // pixel per unità: 100 km/h, o 100 m, ogni 50 pixel

// la manetta in percentuale e il postbruciatore, per l'HUD e i valori
std::string manetta_testo(const Aereo& a) {
    return numero(a.giri() * 100.0, 0) + "%" + (a.postbruciatore() > 0.02 ? " PB" : "");
}

// quanto si è in ritardo (+) o in anticipo (−) sul piano
std::string ritardo_testo(double s) {
    return (s < 0.0 ? "−" : "+") + minuti_secondi(std::abs(s));
}

// uno scarto col segno: in metri, oltre il chilometro in km
std::string scarto_testo(double m) {
    return std::abs(m) < 1000.0 ? numero(m, 0, true) : numero(m / 1000.0, 1, true) + "K";
}

// un nastro verticale centrato sul valore: una tacca ogni 50 unità, il numero ogni 100, dalla parte `fuori` (−1 a sinistra, +1 a destra); i
// numeri si fermano prima del riquadro, che copre il valore di adesso
void scala_nastro(Tela& t, const Carattere& f, int x, int yc, double v, int fuori, std::uint8_t verde, std::uint8_t ombra) {
    t.linea_verticale(x, yc - NASTRO_PX, yc + NASTRO_PX, verde);
    const double campo = NASTRO_PX / NASTRO_SCALA;
    for (int u = static_cast<int>(std::floor((v - campo) / 50.0)) * 50; u <= v + campo; u += 50) {
        if (u < 0) continue;
        const int y = yc - static_cast<int>(std::lround((u - v) * NASTRO_SCALA));
        if (y < yc - NASTRO_PX || y > yc + NASTRO_PX) continue;
        const int fine = x + fuori * (u % 100 == 0 ? 5 : 3);
        t.linea_orizzontale(std::min(x, fine), std::max(x, fine), y, verde);
        if (u % 100 == 0 && std::abs(y - yc) > 12)
            f.disegna(t, x + fuori * 7, y - 3, std::to_string(u), verde, fuori < 0 ? Allinea::destra : Allinea::sinistra, ombra);
    }
}

}  // namespace

std::optional<double> VoloProva::scarto_laterale() const {
    // impatto previsto meno bersaglio, di traverso alla rotta al suolo: positivo = la bomba cadrebbe a destra del bersaglio
    if (!impatto_ || !punto_ || !torretta_fuori()) return std::nullopt;
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vh = std::hypot(v[0], v[1]);
    if (vh < 1.0) return std::nullopt;
    return ((*impatto_)[0] - (*punto_)[0]) * v[1] / vh - ((*impatto_)[1] - (*punto_)[1]) * v[0] / vh;
}

bool VoloProva::torretta_regge() const {
    // In volo diritto e con l'assetto di adesso, dagli ultimi 12 s prima dell'impatto (o del sorvolo, se viene dopo: la guida allunga la caduta) in poi.
    // Sorvolando il bersaglio la linea di mira gira a velocità/altezza: con 15°/s a 850 km/h, sotto i 900 m la macchia scivola via. Tirando in cabrata
    // il sorvolo si fa molto più in alto: è il motivo della cabrata
    if (!punto_) return false;
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const LimitiTorretta& l = torretta_.limiti();
    const double vh2 = v[0] * v[0] + v[1] * v[1];
    const double sorvolo = vh2 > 1.0 ? (((*punto_)[0] - s.x) * v[0] + ((*punto_)[1] - s.y) * v[1]) / vh2 : 0.0;
    const double fine = std::max(caduta_s_, sorvolo);
    constexpr double PASSO = 0.25;
    double az0 = 0.0, el0 = 0.0;
    bool primo = true;
    for (double t = std::max(0.0, fine - LASER_AUTO_S); t <= fine; t += PASSO) {
        const double dx = (*punto_)[0] - (s.x + v[0] * t), dy = (*punto_)[1] - (s.y + v[1] * t), dz = (*punto_)[2] - (s.z + v[2] * t);
        const double n = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
        const auto b = aereo_.verso_corpo({dx / n, dy / n, dz / n});
        const double az = std::asin(std::clamp(b[1], -1.0, 1.0)) / G, el = -std::atan2(b[2], b[0]) / G;
        if (az < l.az_min || az > l.az_max || el < l.el_min || el > l.el_max) return false;
        if (!primo && std::max(std::abs(az - az0), std::abs(el - el0)) / PASSO > l.vel_max) return false;
        az0 = az, el0 = el, primo = false;
    }
    return true;
}

VoloProva::SituazioneAttacco VoloProva::situazione_attacco() const {
    using Sgancio = SituazioneAttacco::Sgancio;
    SituazioneAttacco o;
    o.attacco = torretta_fuori() && !sistemi_.torretta_guasta();
    if (!o.attacco || !punto_) return o;
    const auto& s = aereo_.stato();
    const auto v = aereo_.verso_mondo({s.u, s.v, s.w});
    const double dx = (*punto_)[0] - s.x, dy = (*punto_)[1] - s.y, dz = (*punto_)[2] - s.z;
    const double a_terra = std::hypot(dx, dy);
    o.obiettivo = true;
    o.distanza_m = std::sqrt(dx * dx + dy * dy + dz * dz);
    o.rilevamento_deg = std::fmod(std::atan2(dx, dy) / G + 360.0, 360.0);
    if (a_terra > 1.0) {
        const double chiude = (v[0] * dx + v[1] * dy) / a_terra;
        if (chiude > 5.0) o.sorvolo_s = a_terra / chiude;
    }
    const auto sc = scarto_sgancio();
    const auto lat = scarto_laterale();
    if (!kab_ || kab_rimaste_ <= 0 || !sc || !lat) return o;
    o.scarto_m = *sc;
    o.laterale_m = *lat;
    const double sul_terreno = s.z - terreno_.quota(s.x, s.y);
    if (!armamento_) {
        o.sgancio = Sgancio::disinserito;
    } else if (sul_terreno < kab_->quota_min) {
        o.sgancio = Sgancio::quota_bassa;
    } else if (sul_terreno > kab_->quota_max) {
        o.sgancio = Sgancio::quota_alta;
    } else {
        // la finestra misurata sulla bomba (kab500l.toml): di lato si restringe, sia verso il corto sia verso il lungo. Senza laser, solo la caduta libera
        const DatiArma::Finestra& f = kab_->finestra;
        const DatiArma::Finestra::Limiti l = f.limiti(caduta_s_, std::hypot(v[0], v[1]));
        const bool guida = !raffredda_;
        const double lat_max = guida ? l.laterale : f.balistico;
        if (std::abs(*lat) >= lat_max) {
            // troppo di lato: nessun punto di questa rotta è buono. Se il bersaglio è già indietro non c'è da virare, è passato
            o.sgancio = *sc > (guida ? l.lungo : f.balistico) ? Sgancio::oltre : *lat > 0.0 ? Sgancio::vira_sinistra : Sgancio::vira_destra;
        } else {
            const double k = *lat / lat_max * (*lat / lat_max);
            const double corto = guida ? l.corto * (1.0 - 0.2 * k) : -f.balistico * std::sqrt(1.0 - k);
            const double lungo = guida ? l.lungo * (1.0 - k) : f.balistico * std::sqrt(1.0 - k);
            if (*sc > lungo) {
                o.sgancio = Sgancio::oltre;
            } else if (*sc < corto) {
                // in volo diritto l'impatto previsto avanza con la velocità al suolo
                o.sgancio = Sgancio::attendi;
                o.tra_s = (corto - *sc) / std::max(std::hypot(v[0], v[1]), 1.0);
            } else {
                o.sgancio = guida && !torretta_regge() ? Sgancio::torretta : Sgancio::pronto;
            }
        }
    }
    return o;
}

void VoloProva::disegna_indice_sgancio(Tela& t, const Camera& cam, const Rettangolo& r, const SituazioneAttacco& o) {
    // indice di sgancio della KAB-500L (concept 02 §5): il cerchio dove cadrebbe ora la bomba senza guida, la linea fino al bersaglio
    // designato; in basso, caduta, scarti e quanto manca. «SGANCIO» lampeggia dentro la finestra misurata sulla bomba, se la torretta tiene il
    // punto fino all'impatto (manuale §9.5). Con la torretta dentro resta spento finché non si aprono le baie; con la torretta guasta resta il
    // cerchio, per lo sgancio senza guida
    using Sgancio = SituazioneAttacco::Sgancio;
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), ombra = static_cast<std::uint8_t>(blocco::HUD);
    // le righe in basso stanno a destra del riquadro dell'obiettivo
    const int cx = r.x + r.w / 2 + 6, riga_fine = r.y + r.h - 14;
    t.imposta_ritaglio(r);
    // le bombe in volo: i secondi all'impatto, G se il cercatore vede la macchia
    const bool in_volo = !bombe_.empty() && t_impatto_;
    if (in_volo) {
        const bool guidata = std::any_of(bombe_.begin(), bombe_.end(), [](const Ordigno& b) { return b.guidato; });
        b7_.disegna(t, cx, riga_fine, "KAB T−" + numero(*t_impatto_, 0) + (guidata ? " G" : ""), verde, Allinea::centro, ombra);
    }
    const bool acceso = o.attacco || baie_aperte_ || baie_moto_ > 0.0 || sistemi_.torretta_guasta();
    if (!acceso || !kab_ || kab_rimaste_ <= 0 || !impatto_) {
        t.togli_ritaglio();
        return;
    }
    auto proietta = [&](const std::array<double, 3>& p, int& sx, int& sy) {
        const V3 q = cam.in_camera({p[0], p[1], p[2]});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    int ix = 0, iy = 0, bx = 0, by = 0;
    const bool vede_i = proietta(*impatto_, ix, iy);
    const bool vede_b = o.obiettivo && proietta(*punto_, bx, by);
    if (vede_i)
        for (int k = 0; k < 16; ++k) {
            const double a = k * std::numbers::pi / 8.0;
            t.pixel(ix + static_cast<int>(std::lround(5.0 * std::cos(a))), iy + static_cast<int>(std::lround(5.0 * std::sin(a))), verde);
        }
    if (vede_i && vede_b)
        for (int k = 1; k < 12; k += 2) {
            const int ax = ix + (bx - ix) * k / 12, ay = iy + (by - iy) * k / 12;
            const int qx = ix + (bx - ix) * (k + 1) / 12, qy = iy + (by - iy) * (k + 1) / 12;
            t.linea(ax, ay, qx, qy, verde);
        }
    b7_.disegna(t, cx, r.y + r.h - 34, "CADUTA " + numero(caduta_s_, 1) + " S", verde, Allinea::centro, ombra);
    if (o.sgancio != Sgancio::niente)
        b7_.disegna(t, cx, r.y + r.h - 24, "LUN " + scarto_testo(o.scarto_m) + " LAT " + scarto_testo(o.laterale_m), verde, Allinea::centro, ombra);
    if (!in_volo) {
        std::string riga;
        switch (o.sgancio) {
            case Sgancio::attendi: riga = "SGANCIO TRA " + minuti_secondi(o.tra_s); break;
            case Sgancio::vira_sinistra: riga = "VIRA A SINISTRA"; break;
            case Sgancio::vira_destra: riga = "VIRA A DESTRA"; break;
            case Sgancio::oltre: riga = "OLTRE"; break;
            case Sgancio::quota_bassa: riga = "SOTTO " + numero(kab_->quota_min, 0) + " M"; break;
            case Sgancio::quota_alta: riga = "SOPRA " + numero(kab_->quota_max, 0) + " M"; break;
            case Sgancio::disinserito: riga = "ARMAMENTO DISINSERITO"; break;
            case Sgancio::torretta: riga = "TORRETTA NON TIENE: CABRA"; break;
            default: break;
        }
        if (!riga.empty()) b7_.disegna(t, cx, riga_fine, riga, verde, Allinea::centro, ombra);
    }
    if (o.sgancio == Sgancio::pronto && (passi_ / 10) % 2 == 0) a14_.disegna(t, r.x + r.w / 2, r.y + 36, "SGANCIO", verde, Allinea::centro, ombra);
    t.togli_ritaglio();
}

void VoloProva::disegna_obiettivo(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a, const SituazioneAttacco& o) {
    // la linea di mira della torretta (concept 02 §4.1): il quadrato sul punto designato, con la macchia del laser al centro; solo gli
    // angoli se non è stabilizzata su niente. Fuori dal campo, una freccia verso la linea di mira con gli angoli dall'asse dell'aereo.
    // Poi il riquadro coi dati, in basso a sinistra
    if (!o.attacco) return;
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), ombra = static_cast<std::uint8_t>(blocco::HUD);
    std::array<double, 3> d = corpo_a_mondo(a.prua, a.becc, a.rollio, verso_torretta(torretta_.az(), torretta_.el()));
    if (punto_) {
        const double dx = (*punto_)[0] - a.x, dy = (*punto_)[1] - a.y, dz = (*punto_)[2] - a.z;
        const double n = std::max(std::sqrt(dx * dx + dy * dy + dz * dz), 1.0);
        d = {dx / n, dy / n, dz / n};
    }
    const V3 q = cam.in_camera({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0});
    const int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    int sx = cx, sy = cy;
    bool in_campo = false;
    if (q.z > 1.0) {
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        in_campo = sx >= r.x + 8 && sx < r.x + r.w - 8 && sy >= r.y + 8 && sy < r.y + r.h - 8;
    }
    t.imposta_ritaglio(r);
    if (in_campo) {
        if (punto_) {
            t.cornice(sx - 5, sy - 5, 11, 11, verde);
        } else {
            for (const int ox : {-1, 1})
                for (const int oy : {-1, 1}) {
                    t.linea_orizzontale(std::min(sx + ox * 5, sx + ox * 3), std::max(sx + ox * 5, sx + ox * 3), sy + oy * 5, verde);
                    t.linea_verticale(sx + ox * 5, std::min(sy + oy * 5, sy + oy * 3), std::max(sy + oy * 5, sy + oy * 3), verde);
                }
        }
        if (macchia_ && (passi_ / 10) % 2 == 0) t.rettangolo_pieno(sx - 1, sy - 1, 3, 3, verde);
    } else {
        double fx = q.z > 1.0 ? sx - cx : q.x, fy = q.z > 1.0 ? sy - cy : -q.y;
        const double n = std::max(std::hypot(fx, fy), 1e-6);
        fx /= n;
        fy /= n;
        const int ax = cx + static_cast<int>(std::lround(fx * 26.0)), ay = cy + static_cast<int>(std::lround(fy * 26.0));
        const int bx = cx + static_cast<int>(std::lround(fx * 46.0)), by = cy + static_cast<int>(std::lround(fy * 46.0));
        t.linea(ax, ay, bx, by, verde);
        t.linea(bx, by, bx - static_cast<int>(std::lround(fx * 5.0 - fy * 4.0)), by - static_cast<int>(std::lround(fy * 5.0 + fx * 4.0)), verde);
        t.linea(bx, by, bx - static_cast<int>(std::lround(fx * 5.0 + fy * 4.0)), by - static_cast<int>(std::lround(fy * 5.0 - fx * 4.0)), verde);
        const auto asse = corpo_a_mondo(a.prua, a.becc, a.rollio, {1.0, 0.0, 0.0});
        const double fuori = std::acos(std::clamp(asse[0] * d[0] + asse[1] * d[1] + asse[2] * d[2], -1.0, 1.0)) / G;
        b7_.disegna(t, cx + static_cast<int>(std::lround(fx * 58.0)), cy + static_cast<int>(std::lround(fy * 58.0)) - 3, numero(fuori, 0) + "°", verde,
                    Allinea::centro, ombra);
    }
    // il riquadro: distanza inclinata in km, tempo al sorvolo alla velocità di adesso, gli angoli della torretta (limiti ±35°, 0…−160°),
    // lo stato della linea di mira. Le stesse sigle della pagina TV, dove si ragiona col dettaglio
    const int rx = r.x + 2, ry = r.y + r.h - 12 - 51, rw = 66;
    t.cornice(rx, ry, rw, 39, verde);
    b7_.disegna(t, rx + 3, ry + 2, o.obiettivo ? "D " + numero(o.distanza_m / 1000.0, o.distanza_m < 10000.0 ? 2 : 1) : "D --", verde, Allinea::sinistra, ombra);
    b7_.disegna(t, rx + 3, ry + 11, o.sorvolo_s >= 0.0 ? "T " + minuti_secondi(o.sorvolo_s) : "T --:--", verde, Allinea::sinistra, ombra);
    b7_.disegna(t, rx + 3, ry + 20, "A" + numero(torretta_.az(), 0, true) + " E" + numero(torretta_.el(), 0, true), verde, Allinea::sinistra, ombra);
    b7_.disegna(t, rx + 3, ry + 29, mascherata() ? "MASCHERATA" : torretta_.al_limite() ? "LIMITE" : punto_ ? "STAB" : "AREA", verde, Allinea::sinistra, ombra);
    t.togli_ritaglio();
}

void VoloProva::disegna_hud(Tela& t, const Camera& cam, const Rettangolo& r, const Posa& a) {
    // i simboli proiettati, poi i nastri di velocità a sinistra e di quota a destra con i riquadri (unità sovietiche), la prua in alto con
    // il punto di rotta e l'obiettivo; in alto a sinistra il modo e lo stato dei sistemi, in alto a destra il punto di rotta, in basso i
    // valori e al centro avvisi e sgancio (tavola 3)
    const auto verde = static_cast<std::uint8_t>(blocco::HUD + 6), ombra = static_cast<std::uint8_t>(blocco::HUD);
    const SituazioneAttacco o = situazione_attacco();
    t.imposta_ritaglio(r);
    auto proietta_dir = [&](const std::array<double, 3>& d, int& sx, int& sy) {
        const V3 q = cam.in_camera({a.x + d[0] * 1000.0, a.y + d[1] * 1000.0, a.z + d[2] * 1000.0});
        if (q.z < 1.0) return false;
        sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
        sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
        return true;
    };
    auto proietta = [&](double prua_deg, double elev_deg, int& sx, int& sy) {
        const double e = elev_deg * G, p = prua_deg * G;
        return proietta_dir({std::sin(p) * std::cos(e), std::cos(p) * std::cos(e), std::sin(e)}, sx, sy);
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
    // asse dell'aereo e vettore velocità
    int cx = r.x + r.w / 2, cy = r.y + r.h / 2;
    proietta_dir(corpo_a_mondo(a.prua, a.becc, a.rollio, {1.0, 0.0, 0.0}), cx, cy);
    t.linea_orizzontale(cx - 12, cx - 4, cy, verde);
    t.linea_orizzontale(cx + 4, cx + 12, cy, verde);
    t.linea_verticale(cx, cy - 3, cy - 1, verde);
    const auto& s = aereo_.stato();
    const auto vel = aereo_.verso_mondo({s.u, s.v, s.w});
    const double vn = std::sqrt(vel[0] * vel[0] + vel[1] * vel[1] + vel[2] * vel[2]);
    int vx, vy;
    if (vn > 1.0 && proietta_dir({vel[0] / vn, vel[1] / vn, vel[2] / vn}, vx, vy)) {
        t.cornice(vx - 3, vy - 3, 7, 7, verde);
        t.linea_orizzontale(vx - 9, vx - 4, vy, verde);
        t.linea_orizzontale(vx + 4, vx + 9, vy, verde);
        t.linea_verticale(vx, vy - 8, vy - 4, verde);
    }
    // prua in alto, con le tacche ogni 5°
    const int py = r.y + 4, centro = r.x + r.w / 2;
    const double prua = std::fmod(a.prua + 360.0, 360.0);
    for (int g = static_cast<int>(std::floor(prua / 5.0)) * 5 - 15; g <= prua + 15; g += 5) {
        const int x = centro + static_cast<int>(std::lround((g - prua) * 3.0));
        t.linea_verticale(x, py + 10, py + (g % 10 == 0 ? 14 : 12), verde);
        if (g % 10 == 0) b7_.disegna(t, x, py, numero(std::fmod(g / 10.0 + 36.0, 36.0), 0), verde, Allinea::centro);
    }
    t.linea_verticale(centro, py + 16, py + 19, verde);
    auto sul_nastro = [&](double ril) {
        return centro + static_cast<int>(std::lround(std::clamp(std::remainder(ril - prua, 360.0), -17.0, 17.0) * 3.0));
    };
    // il rilevamento dell'obiettivo: un rombo sul nastro della prua
    if (o.obiettivo) {
        const int x = sul_nastro(o.rilevamento_deg), y = py + 24;
        t.linea(x - 3, y, x, y - 3, verde);
        t.linea(x, y - 3, x + 3, y, verde);
        t.linea(x + 3, y, x, y + 3, verde);
        t.linea(x, y + 3, x - 3, y, verde);
    }
    // il prossimo punto di rotta: un cappelletto sul nastro, un triangolo sul terreno se è nel campo; in alto a destra la sigla, la distanza
    // in km, il tempo a questa velocità e il ritardo sul piano
    if (prossimo_ < static_cast<int>(rotta_.size())) {
        const Punto& pr = rotta_[static_cast<std::size_t>(prossimo_)];
        const double ril = std::fmod(std::atan2(pr.x - a.x, pr.y - a.y) / G + 360.0, 360.0);
        const int x = sul_nastro(ril);
        t.linea(x - 3, py + 23, x, py + 20, verde);
        t.linea(x, py + 20, x + 3, py + 23, verde);
        const V3 q = cam.in_camera({pr.x, pr.y, terreno_.quota(pr.x, pr.y)});
        if (q.z > 1.0) {
            const int sx = static_cast<int>(std::lround(cam.cx() + cam.focale() * q.x / q.z));
            const int sy = static_cast<int>(std::lround(cam.cy() - cam.focale() * q.y / q.z));
            t.linea(sx - 4, sy - 6, sx + 4, sy - 6, verde);
            t.linea(sx - 4, sy - 6, sx, sy, verde);
            t.linea(sx + 4, sy - 6, sx, sy, verde);
        }
        const double dist = std::hypot(pr.x - a.x, pr.y - a.y);
        b7_.disegna(t, r.x + r.w - 4, py, "PR " + pr.nome + " " + numero(dist / 1000.0, 1), verde, Allinea::destra, ombra);
        const double chiude = dist > 1.0 ? (vel[0] * (pr.x - a.x) + vel[1] * (pr.y - a.y)) / dist : 0.0;
        if (chiude > 5.0) {
            const double arrivo = dist / chiude;
            std::string riga = minuti_secondi(arrivo);
            if (pr.tempo_s >= 0.0) riga += " " + ritardo_testo(tempo() + arrivo - pr.tempo_s);
            b7_.disegna(t, r.x + r.w - 4, py + 10, riga, verde, Allinea::destra, ombra);
        }
    }
    // velocità indicata (km/h) e quota (m), nastri e riquadri
    const int ym = r.y + r.h / 2 - 6, yc = ym + 5;
    const double kmh = aereo_.velocita_indicata() * 3.6;
    const std::string v = numero(kmh, 0), h = numero(a.z, 0);
    const int nv = r.x + 40, nh = r.x + r.w - 45;
    scala_nastro(t, b7_, nv, yc, kmh, -1, verde, ombra);
    scala_nastro(t, b7_, nh, yc, a.z, 1, verde, ombra);
    t.cornice(r.x + 2, ym - 3, b10_.misura(v) + 8, 16, verde);
    b10_.disegna(t, r.x + 6, ym, v, verde, Allinea::sinistra, ombra);
    t.cornice(r.x + r.w - 10 - b10_.misura(h), ym - 3, b10_.misura(h) + 8, 16, verde);
    b10_.disegna(t, r.x + r.w - 6, ym, h, verde, Allinea::destra, ombra);
    // la quota impostata del SAU: la marca sul nastro e il numero in cima
    const ModoSau sau = aereo_.modo_sau();
    if (sau == ModoSau::quota || sau == ModoSau::circuito || sau == ModoSau::rotta) {
        const double q = aereo_.quota_impostata();
        const int y = yc - static_cast<int>(std::lround(std::clamp((q - a.z) * NASTRO_SCALA, -static_cast<double>(NASTRO_PX), static_cast<double>(NASTRO_PX))));
        t.linea(nh - 5, y - 3, nh - 1, y, verde);
        t.linea(nh - 5, y + 3, nh - 1, y, verde);
        t.linea_verticale(nh - 5, y - 3, y + 3, verde);
        b7_.disegna(t, nh, yc - NASTRO_PX - 10, numero(q, 0), verde, Allinea::centro, ombra);
    }
    // in alto a sinistra: il modo e le armi, l'autopilota, le baie aperte (la firma sale), la torretta guasta, il laser, il radar che ci insegue
    int ys = py;
    auto riga_stato = [&](const std::string& testo) {
        b7_.disegna(t, r.x + 4, ys, testo, verde, Allinea::sinistra, ombra);
        ys += 10;
    };
    riga_stato(std::string(o.attacco ? "ATT" : "NAV") + (kab_ && kab_rimaste_ > 0 ? " KAB ×" + std::to_string(kab_rimaste_) : ""));
    if (sau == ModoSau::orizzonte) riga_stato("SAU ORIZZ");
    if (sau == ModoSau::quota) riga_stato("SAU QUOTA");
    if (sau == ModoSau::circuito) riga_stato("SAU CERCHIO " + numero(aereo_.circuito().raggio / 1000.0, 1));
    if (sau == ModoSau::rotta) riga_stato("SAU ROTTA");
    if (baie_moto_ > 0.0) riga_stato("BAIE IN MOTO");
    else if (baie_aperte_) riga_stato("BAIE APERTE");
    if (sistemi_.torretta_guasta()) riga_stato("TV GUASTA");
    if (raffredda_) riga_stato("LASER RAFFR " + numero(calore_s_ * LASER_RAFFREDDA_S / LASER_MAX_S, 0));
    else if (laser_) riga_stato("LASER " + numero(LASER_MAX_S - calore_s_, 0));
    if (difesa_) {
        const Contatto* aggancio = nullptr;
        for (const auto& c : difesa_->beryoza())
            if (c.aggancio && (!aggancio || c.livello_db > aggancio->livello_db)) aggancio = &c;
        if (aggancio) riga_stato("AGG " + numero(aggancio->rilevamento, 0, true) + "°");
    }
    // in basso: a sinistra Mach e fattore di carico, a destra la velocità verticale, il carburante, l'altezza sul suolo e la manetta
    const int yb = r.y + r.h - 12;
    b7_.disegna(t, r.x + 4, yb - 10, "M " + numero(aereo_.mach(), 2), verde, Allinea::sinistra, ombra);
    b7_.disegna(t, r.x + 4, yb, "G " + numero(aereo_.nz(), 1), verde, Allinea::sinistra, ombra);
    const double suolo = a.z - terreno_.quota(a.x, a.y);
    b7_.disegna(t, r.x + r.w - 4, yb - 30, "VY " + numero(aereo_.velocita_verticale(), 0, true), verde, Allinea::destra, ombra);
    b7_.disegna(t, r.x + r.w - 4, yb - 20, "C " + numero(aereo_.carburante(), 0), verde, Allinea::destra, ombra);
    b7_.disegna(t, r.x + r.w - 4, yb - 10, "R " + numero(suolo, 0), verde, Allinea::destra, ombra);
    b7_.disegna(t, r.x + r.w - 4, yb, manetta_testo(aereo_), verde, Allinea::destra, ombra);
    // avvisi; «TERRA» lampeggia, e così la bomba che cade negli ultimi secondi senza una macchia da seguire
    std::string avviso;
    if (!bombe_.empty() && t_impatto_ && *t_impatto_ <= LASER_AUTO_S && !macchia_ && (passi_ / 10) % 2 == 0) avviso = "KAB SENZA LASER";
    if (aereo_.limite_g()) avviso = "SOVRACCARICO";
    if (aereo_.limite_alfa()) avviso = "ANGOLO CRITICO";
    if (avviso_s_ > 0.0) avviso = avviso_;
    if (avviso.empty() && limite_vicino_ && (passi_ / 30) % 2 == 0) avviso = "LIMITE ZONA";
    if (sistemi_.fuoco() && (passi_ / 20) % 2 == 0) avviso = ekran_;   // il fuoco lampeggia sopra tutto
    if (suolo < 150.0 && aereo_.velocita_verticale() < -5.0 && (passi_ / 15) % 2 == 0) avviso = "TERRA";
    if (!avviso.empty()) b7_.disegna(t, centro, r.y + r.h - 66, avviso, verde, Allinea::centro, ombra);
    t.togli_ritaglio();
    disegna_obiettivo(t, cam, r, a, o);
    disegna_indice_sgancio(t, cam, r, o);
}

}  // namespace prizrak
