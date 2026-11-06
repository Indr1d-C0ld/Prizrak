#include "nucleo/armi.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {

constexpr double G0 = 9.80665;
constexpr double GRADI = std::numbers::pi / 180.0;
constexpr double SOTTOPASSO = 1.0 / 240.0;

[[noreturn]] void errore(const std::string& p, const std::string& cosa) { throw std::runtime_error(p + ": " + cosa); }

toml::table leggi(const std::string& p) {
    try {
        return toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
}

std::vector<double> vettore(const toml::node* n) {
    std::vector<double> v;
    if (const auto* a = n ? n->as_array() : nullptr)
        for (const auto& e : *a) v.push_back(e.value<double>().value_or(0.0));
    return v;
}

Tabella1D tabella(const toml::node* x, const toml::node* y, const std::string& p, const std::string& k) {
    Tabella1D t{vettore(x), vettore(y)};
    if (t.x.empty() || t.x.size() != t.y.size()) errore(p, "«" + k + "»: ingressi e valori di lunghezza diversa");
    return t;
}

double spinta(const DatiArma& d, double t) {
    double inizio = 0.0;
    for (const auto& f : d.fasi) {
        if (t < inizio + f.durata) return f.spinta;
        inizio += f.durata;
    }
    return 0.0;
}

double tempo_motore(const DatiArma& d) {
    double s = 0.0;
    for (const auto& f : d.fasi) s += f.durata;
    return s;
}

}  // namespace

DatiArma::Finestra::Limiti DatiArma::Finestra::limiti(double caduta, double v_suolo) const {
    // sotto la velocità della misura la finestra si stringe: esponenti misurati con sganci veri (kab500l.toml), oltre non si allarga
    const double k = velocita > 0.0 ? std::min(v_suolo / velocita, 1.0) : 1.0;
    return {corto(caduta) * k * k * k, lungo(caduta) * k * k, laterale(caduta) * k};
}

DatiArma DatiArma::carica(const std::string& p) {
    const toml::table t = leggi(p);
    DatiArma d;
    d.nome = t["nome"].value_or(std::string{"?"});
    const std::string tipo = t["tipo"].value_or(std::string{"missile"});
    d.tipo = tipo == "bomba_guidata" ? TipoArma::bomba_guidata : tipo == "bomba" ? TipoArma::bomba : TipoArma::missile;
    d.massa = t["massa_kg"].value_or(d.massa);
    d.massa_vuota = t["massa_vuota_kg"].value_or(d.massa);
    d.diametro = t["diametro_m"].value_or(d.diametro);
    d.lunghezza = t["lunghezza_m"].value_or(d.lunghezza);
    d.cd = tabella(t.get("cd_mach"), t.get("cd"), p, "cd");
    if (const auto* fs = t["fasi"].as_array())
        for (const auto& n : *fs)
            if (const auto* f = n.as_table()) d.fasi.push_back({(*f)["durata_s"].value_or(0.0), (*f)["spinta_n"].value_or(0.0)});
    if (const auto* g = t["guida"].as_table()) {
        const std::string tg = (*g)["tipo"].value_or(std::string{"nessuna"});
        d.guida = tg == "sar" ? TipoGuida::sar : tg == "laser" ? TipoGuida::laser : tg == "comando" ? TipoGuida::comando
                                                                                               : TipoGuida::nessuna;
        d.navigazione = (*g)["navigazione"].value_or(d.navigazione);
        d.g_max = (*g)["g_max"].value_or(d.g_max);
        d.finezza_max = (*g)["finezza_max"].value_or(d.finezza_max);
        d.cono = (*g)["cercatore_cono_deg"].value_or(d.cono);
        d.ritardo = (*g)["ritardo_guida_s"].value_or(d.ritardo);
        d.portata_min = (*g)["portata_min_m"].value_or(d.portata_min);
        d.portata_max = (*g)["portata_max_m"].value_or(d.portata_max);
        d.quota_min = (*g)["quota_min_m"].value_or(d.quota_min);
        d.quota_max = (*g)["quota_max_m"].value_or(d.quota_max);
        d.tempo_max = (*g)["tempo_volo_max_s"].value_or(d.tempo_max);
    }
    if (const auto* f = t["finestra"].as_table()) {
        d.finestra.corto = tabella(f->get("caduta_s"), f->get("corto_m"), p, "finestra.corto_m");
        d.finestra.lungo = tabella(f->get("caduta_s"), f->get("lungo_m"), p, "finestra.lungo_m");
        d.finestra.laterale = tabella(f->get("caduta_s"), f->get("laterale_m"), p, "finestra.laterale_m");
        d.finestra.balistico = (*f)["balistico_m"].value_or(d.finestra.balistico);
        d.finestra.velocita = (*f)["velocita_m_s"].value_or(d.finestra.velocita);
    }
    if (const auto* w = t["testata"].as_table()) {
        d.testata = (*w)["tipo"].value_or(d.testata);
        d.esplosivo = (*w)["massa_esplosivo_kg"].value_or(d.esplosivo);
        d.spoletta = (*w)["spoletta"].value_or(d.spoletta);
        d.raggio_spoletta = (*w)["raggio_spoletta_m"].value_or(d.raggio_spoletta);
    }
    if (d.massa <= 0.0 || d.diametro <= 0.0) errore(p, "massa e diametro devono essere positivi");
    return d;
}

TabelleDanni TabelleDanni::carica(const std::string& p) {
    const toml::table t = leggi(p);
    TabelleDanni td;
    auto leggi_contro = [&](const toml::table& sez) {
        std::vector<Vulnerabilita> v;
        if (const auto* c = sez["contro"].as_array())
            for (const auto& n : *c)
                if (const auto* x = n.as_table()) {
                    Vulnerabilita vu;
                    vu.testata = (*x)["testata"].value_or(std::string{});
                    vu.p_distruzione = tabella(x->get("distanza_m"), x->get("p_distruzione"), p, "p_distruzione");
                    vu.p_danno = x->get("p_danno") ? tabella(x->get("distanza_m"), x->get("p_danno"), p, "p_danno") : vu.p_distruzione;
                    v.push_back(std::move(vu));
                }
        return v;
    };
    if (auto radice = leggi_contro(t); !radice.empty()) td.per_ruolo.emplace_back("", std::move(radice));
    if (const auto* r = t["ruoli"].as_table())
        for (const auto& [k, v] : *r)
            if (const auto* sez = v.as_table()) td.per_ruolo.emplace_back(std::string(k.str()), leggi_contro(*sez));
    return td;
}

const Vulnerabilita* TabelleDanni::contro(const std::string& ruolo, const std::string& testata) const {
    for (const auto& [r, vs] : per_ruolo)
        if (r == ruolo || (r.empty() && ruolo.empty()))
            for (const auto& v : vs)
                if (v.testata == testata) return &v;
    return nullptr;
}

void Balistica::avanza(Ordigno& o, double dt, const Riferimento& rif, const Riferimento& bersaglio, const Terreno& terreno, double sottopasso) {
    if (o.esito != EsitoOrdigno::in_volo) return;
    const DatiArma& d = *o.d;
    const int n = std::max(1, static_cast<int>(std::lround(dt / (sottopasso > 0.0 ? sottopasso : SOTTOPASSO))));
    const double h = dt / n;
    const double area = std::numbers::pi * d.diametro * d.diametro / 4.0;
    const double t_motore = tempo_motore(d);
    for (int k = 0; k < n && o.esito == EsitoOrdigno::in_volo; ++k) {
        const double v = std::max(std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz), 1.0);
        const Aria aria = isa(o.z);
        // massa: cala linearmente durante la combustione
        o.massa = t_motore > 0.0 ? d.massa - (d.massa - d.massa_vuota) * std::min(o.t / t_motore, 1.0) : d.massa;
        const double q = 0.5 * aria.rho * v * v;
        const double resistenza = q * area * d.cd(v / aria.a);
        const double f = spinta(d, o.t);
        double ax = (f - resistenza) * o.vx / v / o.massa, ay = (f - resistenza) * o.vy / v / o.massa;
        double az = (f - resistenza) * o.vz / v / o.massa - G0;
        // guida: navigazione proporzionale a = N'·Vc·ω×(direzione della linea di vista), perpendicolare alla velocità,
        // più la compensazione della gravità; limite di g; il cercatore vede solo dentro il suo cono
        o.guidato = false;
        if (d.guida != TipoGuida::nessuna && o.t >= d.ritardo && rif.valido) {
            const double rx = rif.x - o.x, ry = rif.y - o.y, rz = rif.z - o.z;
            const double r = std::max(std::sqrt(rx * rx + ry * ry + rz * rz), 1.0);
            const double coseno = (rx * o.vx + ry * o.vy + rz * o.vz) / (r * v);
            if (coseno >= std::cos(d.cono * GRADI)) {
                o.guidato = true;
                const double wx = rif.vx - o.vx, wy = rif.vy - o.vy, wz = rif.vz - o.vz;   // velocità relativa
                const double vc = -(rx * wx + ry * wy + rz * wz) / r;                    // velocità di chiusura
                // ω = (r × w) / r²
                const double ox = (ry * wz - rz * wy) / (r * r), oy = (rz * wx - rx * wz) / (r * r), oz = (rx * wy - ry * wx) / (r * r);
                // a = N'·Vc·(ω × r̂)
                const double ux = rx / r, uy = ry / r, uz = rz / r;
                double gx = d.navigazione * vc * (oy * uz - oz * uy);
                double gy = d.navigazione * vc * (oz * ux - ox * uz);
                double gz = d.navigazione * vc * (ox * uy - oy * ux) + G0;   // compensa la gravità
                // solo la parte perpendicolare alla velocità (le superfici non spingono in avanti)
                const double par = (gx * o.vx + gy * o.vy + gz * o.vz) / (v * v);
                gx -= par * o.vx;
                gy -= par * o.vy;
                gz -= par * o.vz;
                const double gm = std::sqrt(gx * gx + gy * gy + gz * gz), lim = d.g_max * G0;
                const double portanza = std::min(gm, lim);
                if (gm > lim) { gx *= lim / gm; gy *= lim / gm; gz *= lim / gm; }
                ax += gx;
                ay += gy;
                az += gz;
                // Polare parabolica Cd = Cd0 + k·Cl², con k dalla finezza massima: 1/(4·Cd0·f²). Senza, la bomba plana gratis per chilometri
                if (d.finezza_max > 0.0) {
                    const double cd0 = d.cd(v / aria.a), cl = portanza * o.massa / std::max(q * area, 1.0);
                    const double indotta = cl * cl / (4.0 * cd0 * d.finezza_max * d.finezza_max) * q * area / o.massa;
                    ax -= indotta * o.vx / v;
                    ay -= indotta * o.vy / v;
                    az -= indotta * o.vz / v;
                }
            }
        }
        const double px = o.x, py = o.y, pz = o.z;
        // Eulero semi-implicito: prima la velocità, poi la posizione
        o.vx += ax * h;
        o.vy += ay * h;
        o.vz += az * h;
        o.x += o.vx * h;
        o.y += o.vy * h;
        o.z += o.vz * h;
        o.t += h;
        // spoletta di prossimità: punto di massimo avvicinamento al bersaglio dentro il sotto-passo (moto relativo lineare)
        if (bersaglio.valido && d.spoletta == "prossimita" && o.t > d.ritardo) {
            const double sx = px - (bersaglio.x - bersaglio.vx * h), sy = py - (bersaglio.y - bersaglio.vy * h),
                         sz = pz - (bersaglio.z - bersaglio.vz * h);
            const double dx = (o.x - bersaglio.x) - sx, dy = (o.y - bersaglio.y) - sy, dz = (o.z - bersaglio.z) - sz;
            const double dd = dx * dx + dy * dy + dz * dz;
            const double tt = dd > 0 ? std::clamp(-(sx * dx + sy * dy + sz * dz) / dd, 0.0, 1.0) : 1.0;
            const double cx = sx + dx * tt, cy = sy + dy * tt, cz = sz + dz * tt;
            const double dist = std::sqrt(cx * cx + cy * cy + cz * cz);
            o.distanza_minima = std::min(o.distanza_minima, dist);
            if (dist <= d.raggio_spoletta) {
                o.esito = EsitoOrdigno::esploso_prossimita;
                o.ex = px + (o.x - px) * tt;
                o.ey = py + (o.y - py) * tt;
                o.ez = pz + (o.z - pz) * tt;
                return;
            }
        }
        if (o.z <= terreno.quota(o.x, o.y)) {
            o.esito = EsitoOrdigno::esploso_impatto;
            o.ex = o.x;
            o.ey = o.y;
            o.ez = terreno.quota(o.x, o.y);
            return;
        }
        if (o.t > d.tempo_max) o.esito = EsitoOrdigno::perso;
    }
}

std::array<double, 3> Balistica::impatto_balistico(const DatiArma& d, std::array<double, 3> pos, std::array<double, 3> vel,
                                                   const Terreno& terreno, double* tempo) {
    Ordigno o;
    DatiArma senza = d;
    senza.guida = TipoGuida::nessuna;
    senza.spoletta = "impatto";
    o.d = &senza;
    o.x = pos[0]; o.y = pos[1]; o.z = pos[2];
    o.vx = vel[0]; o.vy = vel[1]; o.vz = vel[2];
    o.massa = d.massa;
    const Riferimento nessuno;
    for (int i = 0; i < 120 * 10 && o.esito == EsitoOrdigno::in_volo; ++i) Balistica::avanza(o, 0.1, nessuno, nessuno, terreno);
    if (tempo) *tempo = o.t;
    return {o.ex, o.ey, o.ez};
}

double sovrappressione_kpa(double W_kg, double R_m) {
    if (W_kg <= 0.0) return 0.0;
    const double Z = std::max(R_m / std::cbrt(W_kg), 0.2);
    if (Z > 198.5) return 0.0;
    const double L = std::log(Z);
    if (Z <= 2.9) return std::exp(7.2106 + L * (-2.1069 + L * (-0.3229 + L * (0.1117 + L * 0.0685))));
    if (Z <= 23.8) return std::exp(7.5938 + L * (-3.0523 + L * (0.40977 + L * (0.0261 + L * -0.01267))));
    return std::exp(6.0536 + L * -1.4066);
}

}  // namespace prizrak
