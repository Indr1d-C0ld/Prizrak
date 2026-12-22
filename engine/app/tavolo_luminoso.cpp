#include "tavolo_luminoso.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <numbers>
#include <set>
#include <sstream>
#include <stdexcept>

#include "grafica/camera.hpp"
#include "grafica/caratteri.hpp"
#include "tavolo.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {

std::uint64_t hash_testo(const std::string& s) {
    std::uint64_t h = 1469598103934665603ull;
    for (const unsigned char c : s) h = (h ^ c) * 1099511628211ull;
    return h;
}

const ClasseFkp* classe_per_chiave(const DatiFkp& df, const std::string& chiave) {
    for (const ClasseFkp& c : df.classi)
        if (c.nome == chiave) return &c;
    return nullptr;
}

double lerp(const std::array<double, 2>& a, double f) { return a[0] + (a[1] - a[0]) * f; }

}  // namespace

// --- i dati ---

DatiTavolo DatiTavolo::carica(const std::string& file) {
    DatiTavolo d;
    if (!std::filesystem::exists(file)) return d;
    toml::table t;
    try {
        t = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": " + std::string(e.description()));
    }
    const auto coppia = [&](const toml::node_view<toml::node>& n, std::array<double, 2>& a) {
        if (const auto* q = n.as_array(); q && q->size() == 2) a = {(*q)[0].value_or(a[0]), (*q)[1].value_or(a[1])};
    };
    d.equipaggio_min = t["tempi"]["rapporto_equipaggio_min"].value_or(d.equipaggio_min);
    d.laboratorio_min = t["tempi"]["film_laboratorio_min"].value_or(d.laboratorio_min);
    coppia(t["tempi"]["negativo_bagnato_min"], d.negativo_min);
    coppia(t["tempi"]["sviluppo_min"], d.sviluppo_min);
    coppia(t["tempi"]["comando_h"], d.comando_h);
    if (const auto* q = t["lenti"]["ingrandimenti"].as_array(); q && !q->empty()) {
        d.ingrandimenti.clear();
        for (const auto& v : *q) d.ingrandimenti.push_back(static_cast<int>(v.value_or(2)));
    }
    d.con_scala = t["lenti"]["con_scala"].value_or(d.con_scala);
    d.raggio_px = t["lenti"]["raggio_px"].value_or(d.raggio_px);
    d.grana = t["lenti"]["grana"].value_or(d.grana);
    d.tolleranza = t["marche"]["tolleranza_conteggio"].value_or(d.tolleranza);
    d.conteggio_grande = t["marche"]["conteggio_grande"].value_or(d.conteggio_grande);
    d.raggio_marca_px = t["marche"]["raggio_marca_px"].value_or(d.raggio_marca_px);
    d.raggio_gruppo_px = t["marche"]["raggio_gruppo_px"].value_or(d.raggio_gruppo_px);
    const auto g = t["giustezza"];
    d.giusta = g["giusta"].value_or(d.giusta);
    d.esca_per_vera = g["esca_per_vera"].value_or(d.esca_per_vera);
    d.non_visto = g["non_visto"].value_or(d.non_visto);
    d.tipo_sbagliato = g["tipo_sbagliato"].value_or(d.tipo_sbagliato);
    d.oltre_il_grado = g["oltre_il_grado"].value_or(d.oltre_il_grado);
    d.classe_sbagliata = g["classe_sbagliata"].value_or(d.classe_sbagliata);
    d.vero_per_esca = g["vero_per_esca"].value_or(d.vero_per_esca);
    d.niente = g["niente"].value_or(d.niente);
    d.conteggio_sbagliato = g["conteggio_sbagliato"].value_or(d.conteggio_sbagliato);
    const auto v = t["valore"];
    d.peso_nucleari = v["peso_nucleari"].value_or(d.peso_nucleari);
    d.peso_aeroporti = v["peso_aeroporti"].value_or(d.peso_aeroporti);
    d.peso_difese = v["peso_difese"].value_or(d.peso_difese);
    d.peso_riserve = v["peso_riserve"].value_or(d.peso_riserve);
    if (const auto* q = v.as_table()) {
        std::vector<std::pair<std::string, std::string>> cat;
        for (const auto& [k, n] : *q) {
            const std::string chiave(k.str());
            if (chiave.rfind("categoria_", 0) == 0)
                if (const auto s = n.value<std::string>()) cat.emplace_back(chiave.substr(10), *s);
        }
        if (!cat.empty()) d.categorie = std::move(cat);
    }
    d.mezza_vita_mobili_h = v["mezza_vita_mobili_h"].value_or(d.mezza_vita_mobili_h);
    d.mezza_vita_fissi_h = v["mezza_vita_fissi_h"].value_or(d.mezza_vita_fissi_h);
    d.nuovo_contro_noto = v["nuovo_contro_noto"].value_or(d.nuovo_contro_noto);
    if (const auto* q = v["politico"].as_array(); q && q->size() == 4)
        for (std::size_t k = 0; k < 4; ++k) d.politico[k] = (*q)[k].value_or(d.politico[k]);
    d.livello_richiesto = v["livello_richiesto"].value_or(d.livello_richiesto);
    const auto in = t["interprete"];
    d.limite = in["limite"].value_or(d.limite);
    d.errore_leva = in["errore_leva"].value_or(d.errore_leva);
    d.errore_ufficiale = in["errore_ufficiale"].value_or(d.errore_ufficiale);
    d.salta_leva = in["salta_leva"].value_or(d.salta_leva);
    d.salta_ufficiale = in["salta_ufficiale"].value_or(d.salta_ufficiale);
    d.minuti_leva = in["minuti_leva"].value_or(d.minuti_leva);
    d.minuti_ufficiale = in["minuti_ufficiale"].value_or(d.minuti_ufficiale);
    if (d.livello_richiesto < 1 || d.livello_richiesto > 3 || d.sviluppo_min[0] > d.sviluppo_min[1] || d.comando_h[0] > d.comando_h[1] || d.ingrandimenti.empty() ||
        d.raggio_px < 8 || d.raggio_px > 120 || d.tolleranza < 0.0 || d.mezza_vita_fissi_h <= 0.0 || d.mezza_vita_mobili_h <= 0.0 || d.limite < 1.0)
        throw std::runtime_error(file + ": un numero fuori campo");
    return d;
}

std::string DatiTavolo::categoria(const std::string& classe_fascicolo) const {
    for (const auto& [k, c] : categorie)
        if (k == classe_fascicolo) return c;
    return {};
}

double DatiTavolo::peso(const std::string& classe_fascicolo) const {
    const std::string c = categoria(classe_fascicolo);
    return c == "nucleari" ? peso_nucleari : c == "aeroporti" ? peso_aeroporti : c == "difese" ? peso_difese : c == "riserve" ? peso_riserve : 0.0;
}

// --- i tempi ---

TempiRientro tempi_rientro(double atterraggio_s, std::uint64_t seme, const DatiTavolo& d) {
    TempiRientro r;
    r.atterraggio_s = atterraggio_s;
    r.equipaggio_s = atterraggio_s + d.equipaggio_min * 60.0;
    r.laboratorio_s = atterraggio_s + d.laboratorio_min * 60.0;
    r.negativo_s = r.laboratorio_s + std::round(lerp(d.negativo_min, caso_fasc(seme, 0x7A01))) * 60.0;
    r.sviluppo_min = std::round(lerp(d.sviluppo_min, caso_fasc(seme, 0x7A02)));
    r.tavolo_s = r.laboratorio_s + r.sviluppo_min * 60.0;
    r.comando_s = r.laboratorio_s + std::max(std::round(lerp(d.comando_h, caso_fasc(seme, 0x7A03)) * 60.0) * 60.0, r.sviluppo_min * 60.0 + 900.0);
    return r;
}

std::string ora_hhmm(double s) {
    const long m = static_cast<long>(std::floor(s / 60.0 + 1e-9));
    const long q = ((m % 1440) + 1440) % 1440;
    char b[8];
    std::snprintf(b, sizeof b, "%02ld:%02ld", q / 60, q % 60);
    return b;
}

const char* sigla_rullo(RulloTavolo r) {
    switch (r) {
        case RulloTavolo::fkp: return "ФКП";
        case RulloTavolo::panoramica: return "PAN";
        case RulloTavolo::obliqua: return "OBL";
        case RulloTavolo::ir: return "IR";
    }
    return "?";
}

const char* nome_rullo(RulloTavolo r) {
    switch (r) {
        case RulloTavolo::fkp: return "FOTOREGISTRATORE DELLA TORRETTA";
        case RulloTavolo::panoramica: return "PANORAMICA";
        case RulloTavolo::obliqua: return "OBLIQUA 1000 MM";
        case RulloTavolo::ir: return "IR A RIGHE";
    }
    return "?";
}

// --- la lente ---

std::vector<std::uint8_t> lente(const std::vector<std::uint8_t>& grigi, int w, int h, double u, double v, double scala, double ingr, int raggio, int sfoca,
                                double grana, std::uint64_t seme) {
    const int n = 2 * raggio + 1;
    std::vector<std::uint8_t> out(static_cast<std::size_t>(n) * static_cast<std::size_t>(n), 255);
    if (w <= 0 || h <= 0 || grigi.size() < static_cast<std::size_t>(w) * static_cast<std::size_t>(h) || scala <= 0.0 || ingr <= 0.0) return out;
    sfoca = std::clamp(sfoca, 1, 6);
    const auto a = [&](int x, int y) { return static_cast<int>(grigi[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)]); };
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const int dx = i - raggio, dy = j - raggio;
            if (dx * dx + dy * dy > raggio * raggio) continue;
            const double fu = u + dx / (scala * ingr), fv = v + dy / (scala * ingr);
            if (fu < 0.0 || fv < 0.0 || fu >= w || fv >= h) continue;
            const int px = static_cast<int>(fu), py = static_cast<int>(fv);
            double g = 0.0;
            if (sfoca > 1) {
                // la media sui punti attorno: il dettaglio che resta è più grosso d'un punto del fotogramma
                int somma = 0, quanti = 0;
                for (int yy = py - sfoca / 2; yy < py - sfoca / 2 + sfoca; ++yy)
                    for (int xx = px - sfoca / 2; xx < px - sfoca / 2 + sfoca; ++xx)
                        if (xx >= 0 && yy >= 0 && xx < w && yy < h) somma += a(xx, yy), ++quanti;
                g = static_cast<double>(somma) / std::max(quanti, 1);
            } else {
                g = a(px, py);
            }
            // la grana: quattro grani per punto del fotogramma, fissi sulla pellicola
            const auto gx = static_cast<std::uint64_t>(fu * 4.0), gy = static_cast<std::uint64_t>(fv * 4.0);
            g += (rumore(gx, gy, seme) - 0.5) * 2.0 * grana * 15.0;
            out[static_cast<std::size_t>(j) * static_cast<std::size_t>(n) + static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(std::clamp(static_cast<int>(std::lround(g)), 0, 15));
        }
    return out;
}

int sfocatura_punti(double grd_m, double grd_perp_m) {
    if (!std::isfinite(grd_m)) return 6;
    if (grd_perp_m <= 0.0) return 1;
    return std::clamp(static_cast<int>(std::lround(grd_m / grd_perp_m)), 1, 6);
}

std::optional<std::array<double, 3>> punto_a_terra_scatto(const CameraScatto& c, int w, int h, double u, double v, const std::function<double(double, double)>& quota) {
    if (!c.c_e || w <= 0 || h <= 0) return std::nullopt;
    const Camera cam({c.x, c.y, c.z}, c.prua, c.becc, 0.0, {0, 0, w, h}, c.campo);
    V3 d = cam.avanti() + cam.destra() * ((u - cam.cx()) / cam.focale()) + cam.su() * ((cam.cy() - v) / cam.focale());
    d = d * (1.0 / norma(d));
    double prima = 0.0;
    for (double s = 10.0; s <= 80000.0; s += s < 2000.0 ? 10.0 : 40.0) {
        const V3 p = cam.pos() + d * s;
        if (p.z < quota(p.x, p.y)) {
            double a = prima, b = s;
            for (int k = 0; k < 30; ++k) {
                const double m = (a + b) / 2.0;
                const V3 q = cam.pos() + d * m;
                (q.z < quota(q.x, q.y) ? b : a) = m;
            }
            const V3 q = cam.pos() + d * b;
            return std::array<double, 3>{q.x, q.y, q.z};
        }
        prima = s;
    }
    return std::nullopt;
}

double metri_per_punto(const CameraScatto& c, int w, int h, double u, double v, const std::function<double(double, double)>& quota) {
    const auto p = punto_a_terra_scatto(c, w, h, u, v, quota);
    if (!p) return 0.0;
    constexpr double G = std::numbers::pi / 180.0;
    const double focale = w / 2.0 / std::tan(c.campo * G / 2.0);
    return std::sqrt(((*p)[0] - c.x) * ((*p)[0] - c.x) + ((*p)[1] - c.y) * ((*p)[1] - c.y) + ((*p)[2] - c.z) * ((*p)[2] - c.z)) / focale;
}

double scala_fotogramma(const FotoTavolo& f, const std::function<double(double, double)>& quota) {
    if (f.pellicola_mm <= 0.0 || f.w <= 0) return 0.0;
    const double m = metri_per_punto(f.camera, f.w, f.h, f.w / 2.0, f.h / 2.0, quota);
    if (m <= 0.0) return 0.0;
    return std::max(100.0, std::round(m * f.w / (f.pellicola_mm / 1000.0) / 100.0) * 100.0);
}

std::string foglio_50000(double lat, double lon) {
    // il milionesimo: la fascia di 4° (una lettera) e il fuso di 6° (un numero); il 100 000: 144 fogli di 20' × 30'; il 50 000: il quarto
    const int fascia = static_cast<int>(std::floor(lat / 4.0)), fuso = static_cast<int>(std::floor((lon + 180.0) / 6.0)) + 1;
    const double cima = (fascia + 1) * 4.0, sinistra = (fuso - 1) * 6.0 - 180.0;
    const int riga = std::clamp(static_cast<int>(std::floor((cima - lat) * 3.0)), 0, 11), colonna = std::clamp(static_cast<int>(std::floor((lon - sinistra) * 2.0)), 0, 11);
    const double meta_lat = cima - riga / 3.0 - 1.0 / 6.0, meta_lon = sinistra + colonna * 0.5 + 0.25;
    static constexpr const char* QUARTI[4] = {"А", "Б", "В", "Г"};
    const int q = (lat >= meta_lat ? 0 : 2) + (lon >= meta_lon ? 1 : 0);
    char b[48];
    std::snprintf(b, sizeof b, "%c-%d-%d-", static_cast<char>('A' + std::clamp(fascia, 0, 22)), fuso, riga * 12 + colonna + 1);
    return std::string(b) + QUARTI[q];
}

std::string quadrato_km(double x, double y) {
    const auto due = [](double m) { return ((static_cast<long>(std::floor(m / 1000.0)) % 100) + 100) % 100; };
    char b[8];
    std::snprintf(b, sizeof b, "%02ld%02ld", due(x), due(y));
    return b;
}

// --- la marca ---

const char* nome_giudizio(GiudizioMarca g) {
    switch (g) {
        case GiudizioMarca::giusta: return "GIUSTA";
        case GiudizioMarca::tipo_sbagliato: return "TIPO SBAGLIATO";
        case GiudizioMarca::classe_sbagliata: return "CLASSE SBAGLIATA";
        case GiudizioMarca::esca_per_vera: return "ESCA PRESA PER VERA";
        case GiudizioMarca::vero_per_esca: return "VERO PRESO PER ESCA";
        case GiudizioMarca::niente: return "NIENTE DI NOTO LÌ";
        case GiudizioMarca::conteggio_sbagliato: return "CONTEGGIO SBAGLIATO";
    }
    return "?";
}

bool conteggio_giusto(int dichiarati, int veri, const DatiTavolo& d) {
    if (veri >= d.conteggio_grande) return std::abs(dichiarati - veri) <= static_cast<int>(std::floor(d.tolleranza * veri + 1e-9));
    return dichiarati == veri;
}

EsitoMarca giudica_marca(const MarcaTavolo& m, const FotoTavolo& f, const DatiTavolo& d, const DatiFkp& df) {
    EsitoMarca e;
    static const std::vector<OggettoFkp> nessuno;
    const std::vector<OggettoFkp>& ogg = f.oggetti ? *f.oggetti : nessuno;
    const double fl = std::min(1.0, static_cast<double>(static_cast<int>(m.livello)) / std::max(d.livello_richiesto, 1));
    const auto classe_del_tipo = [&](const std::string& tipo) { return df.classi.empty() ? std::string{} : df.classe(tipo, std::string{}, false).nome; };
    if (m.quanti <= 1) {
        int k = -1;
        double meglio = 1e9;
        for (int i = 0; i < static_cast<int>(ogg.size()); ++i) {
            const OggettoFkp& o = ogg[static_cast<std::size_t>(i)];
            if (o.u < 0.0) continue;
            const double dist = std::hypot(o.u - m.u, o.v - m.v);
            const double r = std::max(d.raggio_marca_px, 0.5 * o.dimensione_m * o.px_m + 2.0);
            if (dist <= r && dist < meglio) meglio = dist, k = i;
        }
        if (k < 0) {
            e.giudizio = GiudizioMarca::niente;
            e.punti = d.niente;
            e.verita = "NIENTE DI NOTO";
            return e;
        }
        const OggettoFkp& o = ogg[static_cast<std::size_t>(k)];
        e.oggetto = k;
        e.letto = o.lettura;
        if (o.esca) {
            e.verita = "UN'ESCA";
            if (m.tipo == TIPO_ESCA) {
                e.giudizio = GiudizioMarca::giusta, e.punti = d.giusta;
                e.oltre_il_grado = o.lettura < LetturaFkp::identificato;
            } else if (m.livello == LetturaFkp::rilevato) {
                e.giudizio = GiudizioMarca::giusta, e.punti = d.giusta * fl;
                e.oltre_il_grado = o.lettura < LetturaFkp::rilevato;
            } else {
                e.giudizio = GiudizioMarca::esca_per_vera, e.punti = d.esca_per_vera;
                e.esche_prese.push_back(o.chi);
            }
        } else {
            e.verita = o.relitto ? "UN RELITTO" : o.modello.empty() ? o.nome : o.modello;
            e.pezzi.push_back(o.chi);
            if (m.tipo == TIPO_ESCA) {
                e.giudizio = GiudizioMarca::vero_per_esca, e.punti = d.vero_per_esca;
            } else if (m.livello == LetturaFkp::rilevato) {
                e.giudizio = GiudizioMarca::giusta;
            } else if (m.livello == LetturaFkp::riconosciuto) {
                e.giudizio = m.classe == o.classe ? GiudizioMarca::giusta : GiudizioMarca::classe_sbagliata;
            } else {
                e.giudizio = m.tipo == o.modello ? GiudizioMarca::giusta : classe_del_tipo(m.tipo) == o.classe ? GiudizioMarca::tipo_sbagliato : GiudizioMarca::classe_sbagliata;
            }
            if (e.giudizio == GiudizioMarca::giusta) e.punti = d.giusta * fl;
            else if (e.giudizio == GiudizioMarca::tipo_sbagliato) e.punti = d.tipo_sbagliato;
            else if (e.giudizio == GiudizioMarca::classe_sbagliata) e.punti = d.classe_sbagliata;
            e.oltre_il_grado = m.livello > o.lettura;
        }
        if (e.oltre_il_grado && e.punti > 0.0) e.punti *= d.oltre_il_grado;
        return e;
    }
    // un gruppo, col numero: i pezzi della classe dichiarata entro il cerchio
    const double r = d.raggio_gruppo_px + 3.0 * std::sqrt(static_cast<double>(m.quanti));
    const std::string classe_tipo = m.livello == LetturaFkp::identificato ? classe_del_tipo(m.tipo) : std::string{};
    LetturaFkp minima = LetturaFkp::identificato;
    std::vector<std::string> esche;
    for (int i = 0; i < static_cast<int>(ogg.size()); ++i) {
        const OggettoFkp& o = ogg[static_cast<std::size_t>(i)];
        if (o.u < 0.0 || std::hypot(o.u - m.u, o.v - m.v) > r) continue;
        const bool della_classe = m.livello == LetturaFkp::rilevato || (m.livello == LetturaFkp::riconosciuto && o.classe == m.classe) ||
                                  (m.livello == LetturaFkp::identificato && (o.esca ? o.classe == classe_tipo : o.modello == m.tipo));
        if (!della_classe) continue;
        if (o.esca) {
            esche.push_back(o.chi);
        } else {
            e.pezzi.push_back(o.chi);
            minima = std::min(minima, o.lettura);
        }
    }
    e.veri = static_cast<int>(e.pezzi.size()), e.esche = static_cast<int>(esche.size());
    e.letto = e.veri > 0 ? minima : LetturaFkp::niente;
    e.verita = std::to_string(e.veri) + (e.veri == 1 ? " VERO" : " VERI") + (e.esche > 0 ? ", " + std::to_string(e.esche) + (e.esche == 1 ? " ESCA" : " ESCHE") : std::string{});
    if (e.veri == 0) {
        if (e.esche > 0) {
            e.giudizio = GiudizioMarca::esca_per_vera, e.punti = d.esca_per_vera;
            for (int k = 0; k < std::min(m.quanti, e.esche); ++k) e.esche_prese.push_back(esche[static_cast<std::size_t>(k)]);
        } else {
            e.giudizio = GiudizioMarca::niente, e.punti = d.niente;
        }
        return e;
    }
    if (conteggio_giusto(m.quanti, e.veri, d)) {
        e.giudizio = GiudizioMarca::giusta, e.punti = d.giusta * fl;
        e.oltre_il_grado = m.livello > minima;
        if (e.oltre_il_grado) e.punti *= d.oltre_il_grado;
    } else {
        e.giudizio = GiudizioMarca::conteggio_sbagliato, e.punti = d.conteggio_sbagliato;
        for (int k = 0; k < std::min(std::max(m.quanti - e.veri, 0), e.esche); ++k) e.esche_prese.push_back(esche[static_cast<std::size_t>(k)]);
    }
    return e;
}

// --- l'interprete ---

std::vector<MarcaTavolo> marche_interprete(const std::vector<FotoTavolo>& foto, const DatiFkp& df, const DatiTavolo& d, bool ufficiale, std::uint64_t seme,
                                           const std::vector<std::string>& tipi) {
    struct Migliore {
        int foto = -1, ogg = -1;
        LetturaFkp l = LetturaFkp::niente;
        double grd = 0.0;
    };
    std::map<std::string, Migliore> migliore;
    std::vector<std::string> ordine;
    for (int fi = 0; fi < static_cast<int>(foto.size()); ++fi) {
        const FotoTavolo& f = foto[static_cast<std::size_t>(fi)];
        if (!f.oggetti) continue;
        for (int k = 0; k < static_cast<int>(f.oggetti->size()); ++k) {
            const OggettoFkp& o = (*f.oggetti)[static_cast<std::size_t>(k)];
            if (o.u < 0.0 || o.chi.empty() || o.lettura == LetturaFkp::niente) continue;
            auto [it, nuovo] = migliore.try_emplace(o.chi);
            if (nuovo) ordine.push_back(o.chi);
            // la foto migliore: la lettura più alta, e a pari lettura il dettaglio più fine
            if (o.lettura > it->second.l || (o.lettura == it->second.l && o.grd_m < it->second.grd)) it->second = {fi, k, o.lettura, o.grd_m};
        }
    }
    const double salta = ufficiale ? d.salta_ufficiale : d.salta_leva, errore = ufficiale ? d.errore_ufficiale : d.errore_leva;
    std::vector<MarcaTavolo> r;
    for (const std::string& chi : ordine) {
        const Migliore& b = migliore[chi];
        const FotoTavolo& f = foto[static_cast<std::size_t>(b.foto)];
        const OggettoFkp& o = (*f.oggetti)[static_cast<std::size_t>(b.ogg)];
        if (o.mimetizzato) continue;   // sotto la rete non lo vede
        const std::uint64_t h = hash_testo(chi);
        if (caso_fasc(seme, h * 4 + 1) < salta) continue;   // lento: lo lascia
        MarcaTavolo m;
        m.autore = AutoreMarca::interprete;
        m.rullo = f.rullo, m.fotogramma = f.indice, m.u = o.u, m.v = o.v;
        m.livello = b.l;
        if (m.livello >= LetturaFkp::riconosciuto) m.classe = o.classe;
        if (m.livello == LetturaFkp::identificato) {
            if (o.esca) {
                // la forma è giusta: lo conta per vero, col tipo che imita
                const auto t = std::find_if(tipi.begin(), tipi.end(), [&](const std::string& q) { return df.classe(q, std::string{}, false).nome == o.classe; });
                if (t != tipi.end()) m.tipo = *t;
                else if (!tipi.empty()) m.tipo = tipi.front();
                else m.livello = LetturaFkp::riconosciuto;
            } else {
                m.tipo = o.modello;
                const ClasseFkp* c = classe_per_chiave(df, o.classe);
                const double soglia = (c ? c->identifica_m : 0.31) / (o.mimetizzato ? df.mimetizzato : 1.0);
                if (o.grd_m > soglia / d.limite && caso_fasc(seme, h * 4 + 2) < errore) {
                    // al limite della risoluzione: scambia il tipo con un altro della lista, o si ferma alla classe
                    const auto t = std::find_if(tipi.begin(), tipi.end(), [&](const std::string& q) { return q != o.modello; });
                    if (t != tipi.end()) m.tipo = *t;
                    else m.livello = LetturaFkp::riconosciuto, m.tipo.clear();
                }
            }
        }
        r.push_back(std::move(m));
    }
    return r;
}

double minuti_interprete(const std::vector<FotoTavolo>& foto, const DatiTavolo& d, bool ufficiale) {
    int guardati = 0;
    for (const FotoTavolo& f : foto)
        if (f.oggetti && std::any_of(f.oggetti->begin(), f.oggetti->end(), [](const OggettoFkp& o) { return o.lettura != LetturaFkp::niente; })) ++guardati;
    return guardati * (ufficiale ? d.minuti_ufficiale : d.minuti_leva);
}

// --- visti, politico, tempestività ---

const char* nome_visti(Visti v) {
    switch (v) {
        case Visti::no: return "NON VISTI";
        case Visti::sospettati: return "SOSPETTATI";
        case Visti::tracciati: return "TRACCIATI";
        case Visti::identificati: return "IDENTIFICATI A VISTA";
        case Visti::fotografati: return "FOTOGRAFATI";
    }
    return "?";
}

Visti visti_da_prove(const std::vector<std::pair<int, std::string>>& gradi_e_chiavi) {
    Visti v = Visti::no;
    for (const auto& [grado, chiave] : gradi_e_chiavi) {
        Visti q = Visti::sospettati;
        if (chiave.rfind("foto:", 0) == 0 || chiave.rfind("rottami:aereo", 0) == 0 || chiave.rfind("frammenti:pezzo", 0) == 0) q = Visti::fotografati;
        else if (chiave.rfind("sagoma:", 0) == 0) q = Visti::identificati;
        else if (grado == 2 || grado == 3 || grado >= 6) q = Visti::tracciati;
        v = std::max(v, q);
    }
    return v;
}

double fattore_politico(Visti v, Gradino g, const DatiTavolo& d) {
    if (g == Gradino::guerra_limitata || g == Gradino::guerra_convenzionale) return 1.0;
    return d.politico[std::min<std::size_t>(static_cast<std::size_t>(v), 3)];
}

double tempestivita(double ritardo_h, bool mobile, const DatiTavolo& d) {
    return std::pow(0.5, std::max(ritardo_h, 0.0) / (mobile ? d.mezza_vita_mobili_h : d.mezza_vita_fissi_h));
}

// --- il valore ---

ValoreInformazione valuta(const std::vector<FotoTavolo>& foto, const std::vector<MarcaTavolo>& marche, const ContestoValore& c, const DatiTavolo& d, const DatiFkp& df) {
    ValoreInformazione v;
    v.marche = marche;
    const FascicoloBersaglio* fa = c.fascicolo && c.fascicolo->c_e ? c.fascicolo : nullptr;
    v.c_e = fa != nullptr;
    const auto trova = [&](RulloTavolo r, int i) -> const FotoTavolo* {
        for (const FotoTavolo& f : foto)
            if (f.rullo == r && f.indice == i) return &f;
        return nullptr;
    };
    for (const MarcaTavolo& m : marche) {
        const FotoTavolo* f = trova(m.rullo, m.fotogramma);
        if (f) v.esiti.push_back(giudica_marca(m, *f, d, df));
        else {
            EsitoMarca e;
            e.punti = d.niente, e.verita = "FOTOGRAMMA MANCANTE";
            v.esiti.push_back(e);
        }
    }
    // i pezzi del bersaglio, voce per voce: un oggetto è della voce se ha il suo modello ed è entro il raggio del bersaglio
    std::set<std::string> del_bersaglio, classi_bersaglio;
    const auto appartiene = [&](const OggettoFkp& o, const ElementoFasc& e) { return !o.esca && o.modello == e.nome && std::hypot(o.x - fa->x, o.y - fa->y) <= fa->raggio_m + 30.0; };
    const int richiesto = std::clamp(d.livello_richiesto, 1, 3);
    const double peso = fa ? d.peso(fa->classe.chiave) : 0.0;
    if (fa) {
        for (std::size_t idx = 0; idx < fa->elementi.size(); ++idx) {
            const ElementoFasc& e = fa->elementi[idx];
            RigaValore r;
            r.voce = e.nome, r.pezzi = e.quanti, r.peso = peso;
            std::set<std::string> visibili, coperti;
            std::string classe;
            for (const FotoTavolo& f : foto) {
                if (!f.oggetti) continue;
                for (const OggettoFkp& o : *f.oggetti) {
                    if (!appartiene(o, e)) continue;
                    del_bersaglio.insert(o.chi);
                    if (classe.empty()) classe = o.classe;
                    classi_bersaglio.insert(o.classe);
                    if (o.lettura >= LetturaFkp::rilevato) visibili.insert(o.chi), r.grado_migliore = std::max(r.grado_migliore, f.grado);
                    if (static_cast<int>(o.lettura) >= richiesto) {
                        coperti.insert(o.chi);
                        if (r.t_ripresa < 0.0 || f.t < r.t_ripresa) r.t_ripresa = f.t;
                    }
                }
            }
            r.visibili = static_cast<int>(visibili.size()), r.coperti = static_cast<int>(coperti.size());
            r.copertura = r.pezzi > 0 ? std::min(1.0, static_cast<double>(r.coperti) / r.pezzi) : 0.0;
            if (const ClasseFkp* cl = classe_per_chiave(df, classe)) {
                const double soglia = richiesto == 3 ? cl->identifica_m : richiesto == 2 ? cl->riconosce_m : df.niirs_m.front();
                r.grado_richiesto = std::max(grado_leggibilita(soglia, df), 1);
            }
            r.qualita = r.grado_richiesto > 0 ? std::min(1.0, static_cast<double>(r.grado_migliore) / r.grado_richiesto) : 0.0;
            // la giustezza: per ogni pezzo visto o marcato, la marca del pilota (l'ultima), se no quella dell'interprete; se nessuna e si vedeva, −1
            std::set<std::string> pezzi = visibili;
            for (std::size_t k = 0; k < marche.size(); ++k)
                for (const std::string& q : v.esiti[k].pezzi)
                    for (const FotoTavolo& f : foto)
                        if (f.oggetti)
                            for (const OggettoFkp& o : *f.oggetti)
                                if (o.chi == q && appartiene(o, e)) pezzi.insert(q);
            double somma = 0.0;
            for (const std::string& q : pezzi) {
                int scelta = -1;
                for (std::size_t k = 0; k < marche.size(); ++k) {
                    if (std::find(v.esiti[k].pezzi.begin(), v.esiti[k].pezzi.end(), q) == v.esiti[k].pezzi.end()) continue;
                    if (scelta < 0 || marche[k].autore == AutoreMarca::pilota || marche[static_cast<std::size_t>(scelta)].autore == AutoreMarca::interprete) scelta = static_cast<int>(k);
                }
                somma += scelta >= 0 ? v.esiti[static_cast<std::size_t>(scelta)].punti : (visibili.count(q) ? d.non_visto : 0.0);
            }
            r.giustezza = pezzi.empty() ? 0.0 : std::clamp(somma / static_cast<double>(pezzi.size()), -1.0, 1.0);
            const auto& er = fa->errori;
            r.smentisce = (er.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)] && (e.assente || std::hypot(er.spostato_dx, er.spostato_dy) > 0.0)) || er.c_e[static_cast<std::size_t>(ErroreFasc::coordinate)] || !e.segnato ||
                          (er.c_e[static_cast<std::size_t>(ErroreFasc::schizzo)] && er.schizzo == static_cast<int>(idx));
            r.nuovo = r.smentisce && r.giustezza > 0.0 && r.copertura > 0.0 ? d.nuovo_contro_noto : 1.0;
            r.valore = r.copertura * r.qualita * r.giustezza * r.peso * r.nuovo;
            v.voci.push_back(r);
        }
    }
    // le esche prese per vere e le marche senza oggetto: una riga a sé, col peso del bersaglio
    {
        RigaValore& r = v.fuori;
        r.voce = "ESCHE E MARCHE SENZA OGGETTO", r.fuori = true, r.copertura = r.qualita = r.nuovo = 1.0, r.peso = peso;
        std::set<std::string> esche;
        double somma = 0.0;
        for (const EsitoMarca& e : v.esiti) {
            if (e.giudizio == GiudizioMarca::niente) somma += d.niente;
            for (const std::string& q : e.esche_prese)
                if (esche.insert(q).second) somma += d.esca_per_vera;
        }
        r.giustezza = somma, r.pezzi = static_cast<int>(esche.size());
        r.valore = somma * r.peso;
    }
    for (std::size_t k = 0; k < marche.size(); ++k) {
        const EsitoMarca& e = v.esiti[k];
        bool fuori = e.giudizio != GiudizioMarca::niente && e.esche_prese.empty() && !e.pezzi.empty();
        for (const std::string& q : e.pezzi)
            if (del_bersaglio.count(q)) fuori = false;
        v.fuori_compito.push_back(fuori);
    }
    for (const RigaValore& r : v.voci) v.somma += r.valore;
    v.somma += v.fuori.valore;
    // la tempestività: dalla prima ripresa buona al primo rapporto che dice il bersaglio
    const bool mobile = fa && fa->classe.mobile;
    v.mezza_vita_h = mobile ? d.mezza_vita_mobili_h : d.mezza_vita_fissi_h;
    for (const RigaRapido& q : c.rapido) {
        const bool giusto = fa && q.bersaglio == 0 && q.quadrato == quadrato_km(fa->x, fa->y) && classi_bersaglio.count(q.classe) > 0;
        v.rapido_giusto.push_back(giusto);
        if (giusto) v.dal_rapido = true;
    }
    v.ora_rapporto_s = v.dal_rapido ? c.tempi.equipaggio_s : c.tempi.comando_s;
    double ripresa = -1.0;
    for (const RigaValore& r : v.voci)
        if (r.t_ripresa >= 0.0 && (ripresa < 0.0 || r.t_ripresa < ripresa)) ripresa = r.t_ripresa;
    if (ripresa >= 0.0) {
        v.ritardo_h = (v.ora_rapporto_s - (c.partenza_s + ripresa)) / 3600.0;
        v.tempestivita = tempestivita(v.ritardo_h, mobile, d);
    }
    v.politico = fattore_politico(c.visti, c.gradino, d);
    v.totale = v.somma * v.tempestivita * v.politico;
    return v;
}

// --- il file del tavolo ---

std::string LavoroTavolo::in_testo() const {
    std::ostringstream o;
    char b[64];
    std::snprintf(b, sizeof b, "%016llX", static_cast<unsigned long long>(impronta));
    o << "PRIZRAK TAVOLO 1\nversione=" << versione << "\nimpronta=" << b << "\npassi=" << passi << "\nrapido_fatto=" << rapido_fatto << "\nrapido_saltato=" << rapido_saltato
      << "\nsviluppato=" << sviluppato << "\nchiuso=" << chiuso << "\ninterprete=" << interprete << "\ngrado_visibile=" << grado_visibile << '\n';
    const auto num = [](double x) {
        char q[40];
        std::snprintf(q, sizeof q, "%.17g", x);
        return std::string(q);
    };
    for (const RigaRapido& r : rapido) o << "riga=" << r.bersaglio << ';' << r.classe << ';' << r.quadrato << ';' << num(r.ora_s) << '\n';
    for (const MarcaTavolo& m : marche)
        o << "marca=" << static_cast<int>(m.rullo) << ';' << m.fotogramma << ';' << num(m.u) << ';' << num(m.v) << ';' << static_cast<int>(m.livello) << ';' << m.classe << ';' << m.tipo << ';'
          << m.quanti << '\n';
    return o.str();
}

LavoroTavolo LavoroTavolo::da_testo(const std::string& testo) {
    std::istringstream in(testo);
    std::string riga;
    if (!std::getline(in, riga) || riga != "PRIZRAK TAVOLO 1") throw std::runtime_error("tavolo: non è un file del tavolo luminoso");
    LavoroTavolo l;
    const auto parti = [](const std::string& s) {
        std::vector<std::string> p;
        std::size_t a = 0;
        for (std::size_t q = s.find(';'); q != std::string::npos; q = s.find(';', a)) p.push_back(s.substr(a, q - a)), a = q + 1;
        p.push_back(s.substr(a));
        return p;
    };
    while (std::getline(in, riga)) {
        const std::size_t u = riga.find('=');
        if (u == std::string::npos) continue;
        const std::string k = riga.substr(0, u), t = riga.substr(u + 1);
        try {
            if (k == "versione") l.versione = t;
            else if (k == "impronta") l.impronta = std::stoull(t, nullptr, 16);
            else if (k == "passi") l.passi = std::stoull(t);
            else if (k == "rapido_fatto") l.rapido_fatto = t == "1";
            else if (k == "rapido_saltato") l.rapido_saltato = t == "1";
            else if (k == "sviluppato") l.sviluppato = t == "1";
            else if (k == "chiuso") l.chiuso = t == "1";
            else if (k == "interprete") l.interprete = t == "1";
            else if (k == "grado_visibile") l.grado_visibile = t == "1";
            else if (k == "riga") {
                const auto p = parti(t);
                if (p.size() != 4) throw std::runtime_error("riga");
                l.rapido.push_back({std::stoi(p[0]), p[1], p[2], std::stod(p[3])});
            } else if (k == "marca") {
                const auto p = parti(t);
                if (p.size() != 8) throw std::runtime_error("marca");
                MarcaTavolo m;
                const int r = std::stoi(p[0]), lv = std::stoi(p[4]);
                if (r < 0 || r >= RULLI_TAVOLO || lv < 1 || lv > 3) throw std::runtime_error("marca");
                m.rullo = static_cast<RulloTavolo>(r), m.fotogramma = std::stoi(p[1]), m.u = std::stod(p[2]), m.v = std::stod(p[3]);
                m.livello = static_cast<LetturaFkp>(lv), m.classe = p[5], m.tipo = p[6], m.quanti = std::max(std::stoi(p[7]), 1);
                l.marche.push_back(std::move(m));
            }
        } catch (const std::exception&) {
            throw std::runtime_error("tavolo: riga rovinata: " + riga);
        }
    }
    return l;
}

void LavoroTavolo::salva(const std::string& file) const {
    std::ofstream f(file, std::ios::binary);
    if (!f) throw std::runtime_error("tavolo: non si scrive " + file);
    f << in_testo();
}

LavoroTavolo LavoroTavolo::carica(const std::string& file) {
    std::ifstream f(file, std::ios::binary);
    if (!f) throw std::runtime_error("tavolo: non si legge " + file);
    std::ostringstream o;
    o << f.rdbuf();
    return da_testo(o.str());
}

std::string file_tavolo(const std::string& nastro) {
    if (nastro.size() > 4 && nastro.compare(nastro.size() - 4, 4, ".prz") == 0) return nastro.substr(0, nastro.size() - 4) + ".tav";
    return nastro + ".tav";
}

}  // namespace prizrak
