#include "luoghi.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <numbers>
#include <stdexcept>

#include "nucleo/terreno.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
constexpr double OSTACOLO_MIN_M = 25.0;   // ciò che è più basso sta sotto ogni quota di volo sensata, e l'urto non si calcola
constexpr double TRATTO_M = 300.0;        // la lunghezza del modello della pista
constexpr double G = std::numbers::pi / 180.0;
constexpr double RIQUADRO_OSTACOLI_M = 1000.0;
}  // namespace

std::shared_ptr<const Luoghi> Luoghi::carica(const std::string& dati, const Terreno& terreno) {
    auto out = std::make_shared<Luoghi>();
    out->dati_ = dati;
    const std::string percorso = dati + "/luoghi/luoghi.toml";
    if (!std::filesystem::exists(percorso)) return out;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    Luoghi& d = *out;
    const auto modello = [&](const std::string& nome) {
        auto& m = d.modelli_[nome];
        if (!m) m = std::make_unique<Modello>(Modello::carica(dati + "/modelli/" + nome + ".toml"));
        return m.get();
    };
    const auto metti = [&](const std::string& nome, double x, double y, double z, double prua) {
        const Modello* m = modello(nome);
        Istanza i;
        i.modello = m;
        i.x = x, i.y = y, i.z = z, i.prua = prua;
        d.istanze_.push_back(std::move(i));
        d.proprieta_.push_back({nome, static_cast<int>(d.luoghi_.size())});
        // l'altezza e la larghezza vere dal modello, per l'urto
        float zmax = 0.0f, rmax = 0.0f;
        for (std::size_t k = 0; k + 2 < m->vertici.size(); k += 3) {
            zmax = std::max(zmax, m->vertici[k + 2]);
            rmax = std::max(rmax, std::hypot(m->vertici[k], m->vertici[k + 1]));
        }
        if (zmax >= OSTACOLO_MIN_M) {
            d.ostacoli_.push_back({x, y, rmax, z + zmax});
            d.ostacoli_.back().istanza = static_cast<int>(d.istanze_.size()) - 1;   // 0.88.2: per il nome
        }
    };
    const auto* lista = t["luogo"].as_array();
    if (!lista) throw std::runtime_error(percorso + ": manca [[luogo]]");
    for (const auto& n : *lista) {
        const auto* s = n.as_table();
        if (!s) continue;
        Luogo l;
        l.nome = (*s)["nome"].value_or(std::string{});
        l.fazione = (*s)["fazione"].value_or(std::string{});
        l.uso = (*s)["uso"].value_or(std::string{});
        l.combustibile = (*s)["combustibile"].value_or(std::string{});
        l.conf = (*s)["conf"].value_or(std::string{});
        l.segno = (*s)["segno"].value_or(std::string{});
        l.fonte = (*s)["fonte"].value_or(std::string{});
        const std::string tipo = (*s)["tipo"].value_or(std::string{});
        l.tipo = tipo == "aeroporto" ? Luogo::Tipo::aeroporto : tipo == "centrale" ? Luogo::Tipo::centrale : tipo == "base" ? Luogo::Tipo::base
                 : tipo == "radar" ? Luogo::Tipo::radar : tipo == "sam" ? Luogo::Tipo::sam : Luogo::Tipo::citta;
        l.rango = (*s)["rango"].value_or(3);
        l.lat = (*s)["lat"].value_or(0.0);
        l.lon = (*s)["lon"].value_or(0.0);
        terreno.metri(l.lat, l.lon, l.x, l.y);
        l.pista_prua = (*s)["pista_prua"].value_or(0.0);
        l.pista_m = (*s)["pista_m"].value_or(0.0);
        l.mw = (*s)["mw"].value_or(0);
        l.in_rete = (*s)["in_rete"].value_or(0);
        l.chiusa = (*s)["chiusa"].value_or(0);
        // la pianta c'è solo se si sa dove sta il sito; di un reparto noto solo per la sua città non si mette niente nel mondo
        if (const std::string pianta = (*s)["pianta"].value_or(std::string{}); !pianta.empty()) {
            l.pianta_presente = true;
            const auto* el = t["piante"][pianta]["elementi"].as_array();
            if (!el) throw std::runtime_error(percorso + ": pianta sconosciuta per " + l.nome + ": " + pianta);
            for (const auto& e : *el) {
                const auto* et = e.as_table();
                if (!et) continue;
                const double x = l.x + (*et)["x"].value_or(0.0), y = l.y + (*et)["y"].value_or(0.0);
                metti((*et)["modello"].value_or(std::string{}), x, y, terreno.quota(x, y), (*s)["prua"].value_or(0.0));
            }
        }
        if (l.pista_m > 0.0) {
            // a tratti, ognuno sulla quota più alta sotto di lui: il terreno del DSM non è piano, e sopra non deve spuntare
            const double ux = std::sin(l.pista_prua * G), uy = std::cos(l.pista_prua * G);
            const int n_tratti = std::max(static_cast<int>(std::round(l.pista_m / TRATTO_M)), 1);
            Pista pp;
            pp.x = l.x, pp.y = l.y, pp.ux = ux, pp.uy = uy, pp.lunghezza = l.pista_m, pp.tratto = l.pista_m / n_tratti;
            for (int k = 0; k < n_tratti; ++k) {
                const double lungo = (k + 0.5 - n_tratti / 2.0) * TRATTO_M;
                const double x = l.x + ux * lungo, y = l.y + uy * lungo;
                double z = -1e9;
                for (const double a : {-140.0, 0.0, 140.0})
                    for (const double b : {-20.0, 20.0}) z = std::max(z, terreno.quota(x + ux * a + uy * b, y + uy * a - ux * b));
                // sulla spianata è piana davvero: la pista a filo del prato, una sola quota
                if (terreno.spianata(x, y)) z = terreno.quota(x, y) - 0.9;
                metti("pista_tratto", x, y, z, l.pista_prua);
                pp.cima.push_back(z + 1.0);
            }
            d.piste_.push_back(std::move(pp));
            // gli edifici di fianco alla pista, dal lato destro della sua direzione: STIMA
            if (l.rango <= 2) {
                const double dx = uy * 350.0, dy = -ux * 350.0;
                metti("torre_controllo", l.x + dx, l.y + dy, terreno.quota(l.x + dx, l.y + dy), l.pista_prua);
                for (const double a : {-200.0, 0.0, 200.0}) {
                    const double x = l.x + dx * 1.3 + ux * (a + 300.0), y = l.y + dy * 1.3 + uy * (a + 300.0);
                    metti("hangar", x, y, terreno.quota(x, y), l.pista_prua);
                }
            }
        }
        d.luoghi_.push_back(std::move(l));
    }
    // Le righe di vernice, dove la pista è piana davvero: mezzeria e soglie. In fondo: gli indici degli altri non si muovono
    for (int k = 0; k < static_cast<int>(d.luoghi_.size()); ++k) {
        const Luogo& l = d.luoghi_[static_cast<std::size_t>(k)];
        if (l.pista_m <= 0.0 || !terreno.spianata(l.x, l.y)) continue;
        const double ux = std::sin(l.pista_prua * G), uy = std::cos(l.pista_prua * G);
        const auto riga = [&](double lungo, double lato) {
            const double xr = l.x + ux * lungo + uy * lato, yr = l.y + uy * lungo - ux * lato;
            metti("pista_riga", xr, yr, terreno.quota(xr, yr) + 0.1, l.pista_prua);
            d.proprieta_.back().luogo = k;
        };
        for (double a = -l.pista_m / 2.0 + 90.0; a < l.pista_m / 2.0 - 60.0; a += 60.0) riga(a, 0.0);
        for (const double lato : {-18.0, -14.0, -10.0, -6.0, 6.0, 10.0, 14.0, 18.0}) riga(-l.pista_m / 2.0 + 20.0, lato), riga(l.pista_m / 2.0 - 20.0, lato);
    }
    if (const auto* top = t["toponimo"].as_array())
        for (const auto& n : *top)
            if (const auto* s = n.as_table()) {
                Toponimo q;
                q.nome = (*s)["nome"].value_or(std::string{});
                q.acqua = (*s)["genere"].value_or(std::string{}) == "acqua";
                q.rango = (*s)["rango"].value_or(3);
                terreno.metri((*s)["lat"].value_or(0.0), (*s)["lon"].value_or(0.0), q.x, q.y);
                d.toponimi_.push_back(std::move(q));
            }
    // la rete è solo per la carta: se manca il file, niente
    if (const std::string pr = dati + "/carta/rete.toml"; std::filesystem::exists(pr)) {
        toml::table tr;
        try {
            tr = toml::parse_file(pr);
        } catch (const toml::parse_error& e) {
            throw std::runtime_error(pr + ": " + std::string(e.description()));
        }
        if (const auto* linee = tr["linea"].as_array())
            for (const auto& n : *linee) {
                const auto* s = n.as_table();
                const auto* p = s ? (*s)["punti"].as_array() : nullptr;
                if (!p || p->size() < 4) continue;
                LineaCarta l;
                const std::string g = (*s)["genere"].value_or(std::string{});
                l.genere = g == "autostrade" ? LineaCarta::Genere::autostrada : g == "statali" ? LineaCarta::Genere::statale : g == "fiumi" ? LineaCarta::Genere::fiume : LineaCarta::Genere::ferrovia;
                l.punti.reserve(p->size() / 2);
                l.x0 = l.y0 = 1e18, l.x1 = l.y1 = -1e18;
                for (std::size_t i = 0; i + 1 < p->size(); i += 2) {
                    double x, y;
                    terreno.metri((*p)[i].value_or(0.0), (*p)[i + 1].value_or(0.0), x, y);
                    l.punti.push_back({x, y});
                    l.x0 = std::min(l.x0, x), l.x1 = std::max(l.x1, x), l.y0 = std::min(l.y0, y), l.y1 = std::max(l.y1, y);
                }
                d.rete_.push_back(std::move(l));
            }
    }
    if (const std::string pr = dati + "/carta/rete_elettrica.toml"; std::filesystem::exists(pr)) {
        toml::table tr;
        try {
            tr = toml::parse_file(pr);
        } catch (const toml::parse_error& e) {
            throw std::runtime_error(pr + ": " + std::string(e.description()));
        }
        std::map<std::string, int> per_nome;
        for (int i = 0; i < static_cast<int>(d.luoghi_.size()); ++i) per_nome[d.luoghi_[static_cast<std::size_t>(i)].nome] = i;
        if (const auto* nodi = tr["nodo"].as_array())
            for (const auto& n : *nodi)
                if (const auto* s = n.as_table()) {
                    const auto it = per_nome.find((*s)["nome"].value_or(std::string{}));
                    if (it == per_nome.end()) throw std::runtime_error(pr + ": una sottostazione non è nel catalogo: " + (*s)["nome"].value_or(std::string{}));
                    d.nodi_rete_.push_back({it->second, {}});
                }
        if (const auto* linee = tr["linea"].as_array())
            for (const auto& n : *linee)
                if (const auto* s = n.as_table()) {
                    const int a = (*s)["a"].value_or(-1), b = (*s)["b"].value_or(-1), q = static_cast<int>(d.nodi_rete_.size());
                    if (a < 0 || b < 0 || a >= q || b >= q) throw std::runtime_error(pr + ": una linea non torna");
                    d.nodi_rete_[static_cast<std::size_t>(a)].vicini.push_back(b);
                    d.nodi_rete_[static_cast<std::size_t>(b)].vicini.push_back(a);
                }
        if (const auto* tratti = tr["tratto"].as_array())
            for (const auto& n : *tratti) {
                const auto* s = n.as_table();
                const auto* p = s ? (*s)["punti"].as_array() : nullptr;
                if (!p || p->size() < 4) continue;
                LineaCarta l;
                l.genere = LineaCarta::Genere::elettrodotto;
                l.x0 = l.y0 = 1e18, l.x1 = l.y1 = -1e18;
                for (std::size_t i = 0; i + 1 < p->size(); i += 2) {
                    double x, y;
                    terreno.metri((*p)[i].value_or(0.0), (*p)[i + 1].value_or(0.0), x, y);
                    l.punti.push_back({x, y});
                    l.x0 = std::min(l.x0, x), l.x1 = std::max(l.x1, x), l.y0 = std::min(l.y0, y), l.y1 = std::max(l.y1, y);
                }
                d.rete_.push_back(std::move(l));
            }
    }
    // Il resto del mondo (tools/mondo/genera.py): di quello si vede tutto, ma si urta solo ciò che è alto. Sta qui perché è simulazione, e deve valere anche senza disegnare
    if (const std::string po = dati + "/mondo/ostacoli.bin"; std::filesystem::exists(po)) {
        std::ifstream f(po, std::ios::binary);
        char testa[4];
        std::uint32_t n = 0;
        f.read(testa, 4);
        f.read(reinterpret_cast<char*>(&n), 4);
        if (!f || std::memcmp(testa, "OST1", 4) != 0) throw std::runtime_error(po + ": formato sconosciuto");
        std::vector<float> v(static_cast<std::size_t>(n) * 4);
        f.read(reinterpret_cast<char*>(v.data()), static_cast<std::streamsize>(v.size() * sizeof(float)));
        if (!f) throw std::runtime_error(po + ": file corto");
        for (std::size_t i = 0; i < n; ++i) {
            const double x = v[i * 4], y = v[i * 4 + 1];
            if (terreno.spianata(x, y)) continue;   // una pista non ha tralicci in mezzo: il catalogo non lo sa
            d.ostacoli_.push_back({x, y, v[i * 4 + 2], terreno.quota(x, y) + v[i * 4 + 3], static_cast<int>(i)});
        }
    }
    for (int i = 0; i < static_cast<int>(d.ostacoli_.size()); ++i) {
        const Ostacolo& o = d.ostacoli_[static_cast<std::size_t>(i)];
        for (int a = static_cast<int>(std::floor((o.x - o.raggio) / RIQUADRO_OSTACOLI_M)); a <= static_cast<int>(std::floor((o.x + o.raggio) / RIQUADRO_OSTACOLI_M)); ++a)
            for (int b = static_cast<int>(std::floor((o.y - o.raggio) / RIQUADRO_OSTACOLI_M)); b <= static_cast<int>(std::floor((o.y + o.raggio) / RIQUADRO_OSTACOLI_M)); ++b) d.griglia_ostacoli_[{a, b}].push_back(i);
    }
    return out;
}

namespace {

// Una penna che scrive il segno: prima l'alone negli otto vicini, poi il colore
struct PennaSegno {
    Tela& t;
    int x, y;
    std::uint8_t c;
    void l(int x0, int y0, int x1, int y1) const { t.linea(x + x0, y + y0, x + x1, y + y1, c); }
    void r(int x0, int y0, int w, int h) const { t.rettangolo_pieno(x + x0, y + y0, w, h, c); }
    void o(int x0, int y0, int w, int h) const { t.cornice(x + x0, y + y0, w, h, c); }
    void cerchio(int cx, int cy, int raggio) const {
        for (int g = 0; g < 360; g += 15)
            t.pixel(x + cx + static_cast<int>(std::lround(std::sin(g * G) * raggio)), y + cy - static_cast<int>(std::lround(std::cos(g * G) * raggio)), c);
    }
};

// l'asta della bandierina, alla base c'è il posto vero
void asta(const PennaSegno& p) {
    p.l(0, -9, 0, 1);
    p.l(-1, 1, 1, 1);
}

void traccia_segno(const PennaSegno& p, const Luogo& l) {
    const std::string& s = l.segno;
    switch (l.tipo) {
        case Luogo::Tipo::citta:
            if (l.rango <= 1) p.r(-2, -2, 5, 5);
            else if (l.rango == 2) p.o(-2, -2, 5, 5);
            else p.o(-1, -1, 3, 3);
            return;
        case Luogo::Tipo::aeroporto:
            // l'aeroplanino pieno dei segni sovietici (TM 30-548, n. 111), ali e coda
            p.l(0, -5, 0, 4);
            p.l(-5, -1, 5, -1);
            p.l(-3, -2, 3, -2);
            p.l(-2, 4, 2, 4);
            return;
        case Luogo::Tipo::centrale:
            if (s == "sottostazione") {
                // un quadrato con la saetta: non è il segno di una tavola
                p.o(-3, -3, 7, 7);
                p.l(1, -2, -1, 0);
                p.l(-1, 0, 1, 0);
                p.l(1, 0, -1, 2);
            } else if (s == "atomica") {
                p.cerchio(0, 0, 4);
                p.r(-1, -1, 3, 3);
            } else {
                // fabbrica con la ciminiera (TM 30-548, n. 19) e la saetta dentro
                p.o(-4, -2, 8, 6);
                p.l(2, -6, 2, -2);
                p.l(-1, -1, -2, 1);
                p.l(-2, 1, 0, 1);
                p.l(0, 1, -1, 3);
            }
            return;
        case Luogo::Tipo::radar:
            if (s == "ascolto") {
                // il palo radio con la saetta (TM 30-548, n. 110)
                p.l(0, -6, 0, 2);
                p.l(-1, 2, 1, 2);
                p.l(-3, -6, 0, -4);
                p.l(0, -4, -3, -2);
                p.l(3, -6, 0, -4);
                p.l(0, -4, 3, -2);
            } else {
                // il semicerchio del radar (STIMA, dalla simbologia russa di oggi) su un'asta
                for (int g = -90; g <= 90; g += 15)
                    p.t.pixel(p.x + static_cast<int>(std::lround(std::sin(g * G) * 5)), p.y - 1 + static_cast<int>(std::lround(std::cos(g * G) * 4)) - 4, p.c);
                p.l(0, -1, 0, 3);
                p.l(-2, 3, 2, 3);
            }
            return;
        case Luogo::Tipo::sam:
            // la freccia verso l'alto della contraerea; due barre alla base: missili, non cannoni (STIMA, dalla simbologia russa di oggi)
            p.l(0, -8, 0, 3);
            p.l(-3, -5, 0, -8);
            p.l(3, -5, 0, -8);
            p.l(-3, 1, 3, 1);
            p.l(-3, 3, 3, 3);
            if (s == "sam_comando") p.r(1, -3, 4, 3);
            return;
        case Luogo::Tipo::base:
            break;
    }
    if (s == "missili") {
        // il missile a terra: corpo doppio e alette
        p.l(0, -8, 0, 3);
        p.l(1, -7, 1, 3);
        p.l(-2, 3, 0, 0);
        p.l(3, 3, 1, 0);
        p.l(-2, 5, 3, 5);
    } else if (s == "ponte") {
        // due sponde con le ali, come sulle carte
        p.l(-3, -2, 3, -2);
        p.l(-3, 2, 3, 2);
        p.l(-3, -2, -5, -4);
        p.l(3, -2, 5, -4);
        p.l(-3, 2, -5, 4);
        p.l(3, 2, 5, 4);
    } else if (s == "deposito") {
        // il serbatoio (TM 30-548, n. 30)
        p.cerchio(0, 0, 3);
        p.l(-3, 0, 3, 0);
    } else if (s == "poligono") {
        p.o(-4, -4, 9, 9);
        p.l(-4, -4, 4, 4);
        p.l(-4, 4, 4, -4);
    } else if (s == "posto") {
        p.l(-4, 3, 0, -4);
        p.l(0, -4, 4, 3);
        p.l(-4, 3, 4, 3);
    } else {
        // la bandierina del posto comando: triangolo battaglione, rettangolo reggimento, taglio obliquo brigata, coda di rondine divisione,
        // due righe verticali corpo, due orizzontali armata (dossier 10 §3.8)
        asta(p);
        if (s == "btg") {
            static constexpr int FINE[5] = {3, 5, 7, 5, 3};
            for (int k = 0; k < 5; ++k) p.l(1, -9 + k, FINE[k], -9 + k);
        } else if (s == "rgt") {
            p.r(1, -9, 8, 5);
        } else if (s == "brg") {
            for (int k = 0; k < 5; ++k) p.l(1, -9 + k, 8 - k, -9 + k);
        } else if (s == "div") {
            static constexpr int FINE[5] = {8, 7, 5, 7, 8};
            for (int k = 0; k < 5; ++k) p.l(1, -9 + k, FINE[k], -9 + k);
        } else if (s == "crp") {
            p.o(1, -9, 9, 6);
            p.l(4, -9, 4, -4);
            p.l(7, -9, 7, -4);
        } else if (s == "arm") {
            p.o(1, -10, 9, 7);
            p.l(1, -8, 9, -8);
            p.l(1, -6, 9, -6);
        } else {
            p.r(1, -9, 5, 3);
        }
    }
}

}  // namespace

void disegna_fuori_uso(Tela& t, int px, int py, std::uint8_t colore, int alone) {
    if (alone >= 0)
        for (int d = -1; d <= 1; d += 2) {
            t.linea(px - 3 + d, py - 3, px + 3 + d, py + 3, static_cast<std::uint8_t>(alone));
            t.linea(px - 3 + d, py + 3, px + 3 + d, py - 3, static_cast<std::uint8_t>(alone));
        }
    t.linea(px - 3, py - 3, px + 3, py + 3, colore);
    t.linea(px - 3, py + 3, px + 3, py - 3, colore);
}

void disegna_simbolo(Tela& t, const Luogo& l, int px, int py, std::uint8_t colore, int alone) {
    if (alone >= 0)
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx)
                if (dx != 0 || dy != 0) traccia_segno({t, px + dx, py + dy, static_cast<std::uint8_t>(alone)}, l);
    traccia_segno({t, px, py, colore}, l);
}

bool Luoghi::su_strada(double x, double y) const {
    for (const LineaCarta& l : rete_) {
        if ((l.genere != LineaCarta::Genere::autostrada && l.genere != LineaCarta::Genere::statale) || x < l.x0 - 20.0 || x > l.x1 + 20.0 || y < l.y0 - 20.0 || y > l.y1 + 20.0) continue;
        for (std::size_t i = 0; i + 1 < l.punti.size(); ++i) {
            const double ax = l.punti[i][0], ay = l.punti[i][1], bx = l.punti[i + 1][0] - ax, by = l.punti[i + 1][1] - ay;
            const double k = bx * bx + by * by, u = k > 0.0 ? std::clamp(((x - ax) * bx + (y - ay) * by) / k, 0.0, 1.0) : 0.0;
            if (std::hypot(x - ax - u * bx, y - ay - u * by) < 15.0) return true;
        }
    }
    return false;
}

bool Luoghi::suolo_pista(double x, double y, double& z) const {
    for (const Pista& p : piste_) {
        const double dx = x - p.x, dy = y - p.y;
        if (std::abs(dx) > p.lunghezza || std::abs(dy) > p.lunghezza) continue;
        const double lungo = dx * p.ux + dy * p.uy;
        if (std::abs(lungo) > p.lunghezza / 2.0 + 60.0 || std::abs(dx * p.uy - dy * p.ux) > 26.0) continue;
        // fra le cime dei tratti, in linea: le ruote non fanno gli scalini del disegno
        const double f = std::clamp((lungo + p.lunghezza / 2.0) / p.tratto - 0.5, 0.0, static_cast<double>(p.cima.size()) - 1.0);
        const int i = std::min(static_cast<int>(f), static_cast<int>(p.cima.size()) - 1), k = std::min(i + 1, static_cast<int>(p.cima.size()) - 1);
        z = p.cima[static_cast<std::size_t>(i)] + (p.cima[static_cast<std::size_t>(k)] - p.cima[static_cast<std::size_t>(i)]) * (f - i);
        return true;
    }
    return false;
}

const Ostacolo* Luoghi::urta(double x, double y, double z) const {
    const auto it = griglia_ostacoli_.find({static_cast<int>(std::floor(x / RIQUADRO_OSTACOLI_M)), static_cast<int>(std::floor(y / RIQUADRO_OSTACOLI_M))});
    if (it == griglia_ostacoli_.end()) return nullptr;
    for (const int i : it->second) {
        const Ostacolo& o = ostacoli_[static_cast<std::size_t>(i)];
        if (z < o.cima && std::abs(x - o.x) < o.raggio && std::abs(y - o.y) < o.raggio && std::hypot(x - o.x, y - o.y) < o.raggio) return &o;
    }
    return nullptr;
}

double Luoghi::cima(double x, double y, double margine) const {
    double c = -std::numeric_limits<double>::infinity();
    const int x0 = static_cast<int>(std::floor((x - margine) / RIQUADRO_OSTACOLI_M)), x1 = static_cast<int>(std::floor((x + margine) / RIQUADRO_OSTACOLI_M));
    const int y0 = static_cast<int>(std::floor((y - margine) / RIQUADRO_OSTACOLI_M)), y1 = static_cast<int>(std::floor((y + margine) / RIQUADRO_OSTACOLI_M));
    for (int a = x0; a <= x1; ++a)
        for (int b = y0; b <= y1; ++b) {
            const auto it = griglia_ostacoli_.find({a, b});
            if (it == griglia_ostacoli_.end()) continue;
            for (const int i : it->second) {
                const Ostacolo& o = ostacoli_[static_cast<std::size_t>(i)];
                const double m = o.raggio + margine;
                if (std::abs(x - o.x) < m && std::abs(y - o.y) < m) c = std::max(c, o.cima);
            }
        }
    return c;
}

std::string Luoghi::nome_ostacolo(const Ostacolo& o) const {
    // ostacoli.bin e mondo.bin escono insieme da tools/mondo/genera.py: ogni ostacolo è anche un punto del mondo (Mondo.metti), nello stesso
    // ordine e alle stesse coordinate a 32 bit. Si scorrono i due elenchi insieme fino all'ostacolo cercato: il suo punto dà il modello
    // un pezzo d'un luogo del catalogo (una pianta): il nome del modello e del luogo
    if (o.istanza >= 0 && static_cast<std::size_t>(o.istanza) < istanze_.size()) {
        const Istanza& i = istanze_[static_cast<std::size_t>(o.istanza)];
        const int l = proprieta_[static_cast<std::size_t>(o.istanza)].luogo;
        std::string n = i.modello ? i.modello->nome : std::string{};
        if (l >= 0 && static_cast<std::size_t>(l) < luoghi_.size() && !luoghi_[static_cast<std::size_t>(l)].nome.empty())
            n += (n.empty() ? "" : " · ") + luoghi_[static_cast<std::size_t>(l)].nome;
        return n;
    }
    if (o.indice < 0 || dati_.empty()) return {};
    try {
        std::ifstream fo(dati_ + "/mondo/ostacoli.bin", std::ios::binary), fm(dati_ + "/mondo/mondo.bin", std::ios::binary);
        if (!fo || !fm) return {};
        char testa[4];
        std::uint32_t n = 0;
        fo.read(testa, 4);
        fo.read(reinterpret_cast<char*>(&n), 4);
        if (!fo || std::memcmp(testa, "OST1", 4) != 0 || static_cast<std::uint32_t>(o.indice) >= n) return {};
        std::vector<float> ost((static_cast<std::size_t>(o.indice) + 1) * 4);
        fo.read(reinterpret_cast<char*>(ost.data()), static_cast<std::streamsize>(ost.size() * sizeof(float)));
        if (!fo) return {};
        const std::string buf((std::istreambuf_iterator<char>(fm)), std::istreambuf_iterator<char>());
        std::size_t p = 0;
        const auto leggi = [&](void* dove, std::size_t quanti) {
            if (p + quanti > buf.size()) throw std::runtime_error("mondo.bin corto");
            std::memcpy(dove, buf.data() + p, quanti);
            p += quanti;
        };
        leggi(testa, 4);
        if (std::memcmp(testa, "MON1", 4) != 0) return {};
        std::uint32_t nm = 0, nc = 0, np = 0;
        leggi(&nm, 4);
        std::vector<std::string> modelli(nm);
        for (auto& m : modelli) {
            std::uint16_t l = 0;
            leggi(&l, 2);
            if (p + l > buf.size()) return {};
            m.assign(buf.data() + p, l);
            p += l;
        }
        leggi(&nc, 4);
        p += static_cast<std::size_t>(nc) * 4;
        leggi(&np, 4);
        if (p + static_cast<std::size_t>(np) * 12 > buf.size()) return {};
        std::size_t j = 0;
        for (int i = 0; i <= o.indice; ++i, ++j) {
            const float ox = ost[static_cast<std::size_t>(i) * 4], oy = ost[static_cast<std::size_t>(i) * 4 + 1];
            for (;; ++j) {
                if (j >= np) return {};
                float px = 0.0f, py = 0.0f;
                std::memcpy(&px, buf.data() + p + j * 12 + 4, 4);
                std::memcpy(&py, buf.data() + p + j * 12 + 8, 4);
                if (px == ox && py == oy) break;
            }
        }
        --j;   // il punto dell'ostacolo cercato
        std::uint16_t m = 0;
        std::memcpy(&m, buf.data() + p + j * 12, 2);
        if (m >= modelli.size()) return {};
        const toml::table t = toml::parse_file(dati_ + "/modelli/" + modelli[m] + ".toml");
        return t["nome"].value_or(std::string{});
    } catch (const std::exception&) {
    }
    return {};
}

void disegna_legenda_carta(Tela& t, const Carattere& f, int x, int y, std::uint8_t inchiostro, std::uint8_t timbro, int passo, int passo_simboli) {
    t.cornice(x, y, 7, 7, timbro);
    f.disegna(t, x + 12, y, "PUNTO DI ROTTA, IN ROSSO", inchiostro);
    y += passo;
    t.rettangolo_pieno(x + 1, y + 1, 5, 5, inchiostro);
    f.disegna(t, x + 12, y, "RADAR; ROSSO SE TI TRACCIA", inchiostro);
    y += passo;
    for (int k = 0; k < 8; k += 3) t.linea(x + k, y + 3, x + k + 1, y + 3, timbro);
    f.disegna(t, x + 12, y, "PORTATA A PD 0,5, ORA,", inchiostro);
    f.disegna(t, x + 12, y + 9, "SENZA IL TERRENO", inchiostro);
    y += passo + 9;
    t.linea(x + 1, y + 1, x + 5, y + 5, timbro);
    t.linea(x + 1, y + 5, x + 5, y + 1, timbro);
    f.disegna(t, x + 12, y, "DOVE TI HA SCOPERTO", inchiostro);
    y += passo;
    for (int k = 0; k < 8; k += 3) t.linea(x + k, y + 3, x + k + 1, y + 3, inchiostro);
    f.disegna(t, x + 12, y, "PERCORSO SAU, ROMBO SUL PUNTO", inchiostro);
    y += passo;
    t.cornice(x + 2, y + 2, 3, 3, inchiostro);
    f.disegna(t, x + 12, y, "CITTÀ, COI NOMI SECONDO LA SCALA", inchiostro);
    y += passo;
    // gli stessi segni della carta di lavoro (capitolo 12, §12.2)
    const auto voce = [&](Luogo::Tipo tipo, const char* segno, const char* testo) {
        const int sopra = passo_simboli >= 14 ? 2 : 0;
        y += sopra;
        Luogo l;
        l.tipo = tipo, l.segno = segno;
        disegna_simbolo(t, l, x + 4, y + 6, inchiostro);
        f.disegna(t, x + (passo_simboli >= 15 ? 18 : 14), y, testo, inchiostro);   // dove c'è posto il nome sta fuori dalla bandierina
        y += passo_simboli - sopra;
    };
    voce(Luogo::Tipo::aeroporto, "aeroporto", "AEROPORTO, IN ROSSO SE DEL PATTO");
    voce(Luogo::Tipo::centrale, "centrale", "CENTRALE; IL CERCHIO: ATOMICA");
    voce(Luogo::Tipo::base, "div", "COMANDO O REPARTO");
    voce(Luogo::Tipo::radar, "radar", "RADAR; IL PALO: POSTO D'ASCOLTO");
    voce(Luogo::Tipo::sam, "sam", "SAM, NOTO: NON TUTTI SPARANO");
}

}  // namespace prizrak
