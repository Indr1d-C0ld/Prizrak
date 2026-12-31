#include "colonne.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#include "toml.hpp"

#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr double RAGGIO_ALLARME_M = 400.0;   // una bomba così vicina ferma tutta la colonna (dossier 12 §2: si ferma ai lati della strada; STIMA)
constexpr double LATO_M = 12.0;              // fermi, ai lati della strada, a destra e a sinistra alternati
double scarto(std::uint64_t seme, std::uint64_t a, std::uint64_t b) {   // −1..1, deterministico
    std::uint64_t z = seme ^ (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-52 - 1.0;
}
}  // namespace

Colonne::Colonne(const std::string& dati, const Terreno& terreno, std::uint64_t seme) : terreno_(terreno), seme_(seme) {
    const std::string percorso = dati + "/scenari/colonne_fulda.toml";
    if (!std::filesystem::exists(percorso)) return;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    if (const std::string pd = dati + "/danni/mezzi.toml"; std::filesystem::exists(pd)) danni_ = TabelleDanni::carica(pd);
    const auto* lista = t["colonna"].as_array();
    if (!lista) return;
    for (const auto& n : *lista) {
        const auto* s = n.as_table();
        if (!s) continue;
        Colonna c;
        c.nome = (*s)["nome"].value_or(std::string{});
        c.fazione = (*s)["fazione"].value_or(std::string{});
        c.partenza_s = (*s)["partenza_s"].value_or(0.0);
        c.v_m_s = (*s)["velocita_km_h"].value_or(30.0) / 3.6;
        c.intervallo_m = (*s)["intervallo_m"].value_or(100.0);
        const auto* p = (*s)["punti"].as_array();
        const auto* m = (*s)["mezzi"].as_array();
        if (!p || !m || p->size() < 4) throw std::runtime_error(percorso + ": colonna senza percorso o senza mezzi: " + c.nome);
        double fatta = 0.0;
        for (std::size_t i = 0; i + 1 < p->size(); i += 2) {
            double x, y;
            terreno_.metri((*p)[i].value_or(0.0), (*p)[i + 1].value_or(0.0), x, y);
            if (!c.punti.empty()) fatta += std::hypot(x - c.punti.back()[0], y - c.punti.back()[1]);
            c.punti.push_back({x, y});
            c.lungo.push_back(fatta);
        }
        c.primo = static_cast<int>(mezzi_.size());
        c.quanti = static_cast<int>(m->size());
        int posto = 0;
        for (const auto& q : *m) {
            const std::string nome = q.value_or(std::string{});
            auto& mod = modelli_[nome];
            if (!mod) mod = std::make_unique<Modello>(Modello::carica(dati + "/modelli/" + nome + ".toml"));
            float rmax = 0.0f;
            for (std::size_t k = 0; k + 2 < mod->vertici.size(); k += 3) rmax = std::max(rmax, std::hypot(mod->vertici[k], mod->vertici[k + 1]));
            Mezzo z;
            z.ruolo = nome.starts_with("carro") ? "carro" : nome.starts_with("cingolato") ? "cingolato" : "camion";
            z.nome = mod->nome, z.modello = nome;
            z.colonna = static_cast<int>(colonne_.size());
            z.posto = posto++;
            z.dimensione_m = 2.0 * rmax;
            mezzi_.push_back(std::move(z));
            Istanza i;
            i.modello = mod.get();
            i.angoli.assign(mod->parti.size(), 0.0);
            istanze_.push_back(std::move(i));
        }
        colonne_.push_back(std::move(c));
    }
    aggiorna(0.0);
}

void Colonne::segna_distrutto(int k) {
    mezzi_[static_cast<std::size_t>(k)].distrutto = mezzi_[static_cast<std::size_t>(k)].danneggiato = true;
    mezzi_[static_cast<std::size_t>(k)].vx = mezzi_[static_cast<std::size_t>(k)].vy = 0.0;
    istanze_[static_cast<std::size_t>(k)].relitto = true;
}

void Colonne::ferma(int i) {
    Colonna& c = colonne_[static_cast<std::size_t>(i)];
    if (c.ferma_a_m < 0.0) c.ferma_a_m = std::min(std::max(t_ - c.partenza_s, 0.0) * c.v_m_s, c.lungo.back());
    aggiorna(t_ - ritardo_s_);
}

double Colonne::fatta_m(int i, double t) const {
    const Colonna& c = colonne_[static_cast<std::size_t>(i)];
    return std::min({c.ferma_a_m >= 0.0 ? c.ferma_a_m : std::max(t + ritardo_s_ - c.partenza_s, 0.0) * c.v_m_s, c.lungo.back(), c.blocco_m});
}

bool Colonne::bloccata(int i, double t) const {
    const Colonna& c = colonne_[static_cast<std::size_t>(i)];
    return c.blocco_m < c.lungo.back() && fatta_m(i, t) >= c.blocco_m;
}

double Colonne::ore_perse(int i, double t) const {
    const Colonna& c = colonne_[static_cast<std::size_t>(i)];
    const double libera = std::min(std::max(t + ritardo_s_ - c.partenza_s, 0.0) * c.v_m_s, c.lungo.back());
    return std::max(libera - fatta_m(i, t), 0.0) / c.v_m_s / 3600.0;
}

void Colonne::blocca(double x, double y) { interrompi(x, y, 400.0); }   // un ponte è sulla strada, entro il disegno

void Colonne::interrompi(double x, double y, double metri) {
    for (std::size_t i = 0; i < colonne_.size(); ++i) {
        Colonna& c = colonne_[i];
        double meglio = metri, dove = -1.0;
        for (std::size_t k = 1; k < c.punti.size(); ++k) {
            const auto& a = c.punti[k - 1];
            const auto& b = c.punti[k];
            const double l = std::max(c.lungo[k] - c.lungo[k - 1], 0.01), ux = (b[0] - a[0]) / l, uy = (b[1] - a[1]) / l;
            const double u = std::clamp((x - a[0]) * ux + (y - a[1]) * uy, 0.0, l);
            const double d = std::hypot(a[0] + ux * u - x, a[1] + uy * u - y);
            if (d < meglio) meglio = d, dove = c.lungo[k - 1] + u;
        }
        // chi è già di là non se ne accorge
        if (dove >= 0.0 && fatta_m(static_cast<int>(i), t_ - ritardo_s_) < dove) c.blocco_m = std::min(c.blocco_m, std::max(dove - 150.0, 0.0));
    }
}

std::array<double, 2> Colonne::testa(int i, double t) const {
    const Colonna& c = colonne_[static_cast<std::size_t>(i)];
    const double s = fatta_m(i, t);
    const std::size_t k = std::clamp<std::size_t>(static_cast<std::size_t>(std::upper_bound(c.lungo.begin(), c.lungo.end(), s) - c.lungo.begin()), 1, c.punti.size() - 1);
    const double f = (s - c.lungo[k - 1]) / std::max(c.lungo[k] - c.lungo[k - 1], 0.01);
    return {c.punti[k - 1][0] + (c.punti[k][0] - c.punti[k - 1][0]) * f, c.punti[k - 1][1] + (c.punti[k][1] - c.punti[k - 1][1]) * f};
}

void Colonne::aggiorna(double t_volo) {
    const double t = t_volo + ritardo_s_;
    t_ = t;
    for (std::size_t k = 0; k < mezzi_.size(); ++k) {
        Mezzo& m = mezzi_[k];
        Istanza& ist = istanze_[k];
        if (m.distrutto) continue;
        const Colonna& c = colonne_[static_cast<std::size_t>(m.colonna)];
        const double lunga = c.lungo.back(), arretra = m.posto * c.intervallo_m;
        const bool ferma = c.ferma_a_m >= 0.0;
        const double testa = std::min(ferma ? c.ferma_a_m : std::max(t - c.partenza_s, 0.0) * c.v_m_s, c.blocco_m);
        // in fondo alla strada si fermano in fila; prima di partire aspettano in fila dietro al primo punto
        const double s = std::min(testa, lunga) - arretra;
        const bool in_moto = !ferma && t > c.partenza_s && testa < lunga && testa < c.blocco_m;
        std::size_t i = 1;
        if (s > 0.0) i = std::clamp<std::size_t>(static_cast<std::size_t>(std::upper_bound(c.lungo.begin(), c.lungo.end(), s) - c.lungo.begin()), 1, c.punti.size() - 1);
        const auto& a = c.punti[i - 1];
        const auto& b = c.punti[i];
        const double l = std::max(c.lungo[i] - c.lungo[i - 1], 0.01), ux = (b[0] - a[0]) / l, uy = (b[1] - a[1]) / l, f = s - c.lungo[i - 1];
        ist.x = a[0] + ux * f, ist.y = a[1] + uy * f;
        if (ferma) {
            const double lato = m.posto % 2 == 0 ? LATO_M : -LATO_M;
            ist.x += uy * lato, ist.y -= ux * lato;
        }
        ist.z = terreno_.quota(ist.x, ist.y);
        ist.prua = std::atan2(ux, uy) / G;
        m.vx = in_moto ? ux * c.v_m_s : 0.0, m.vy = in_moto ? uy * c.v_m_s : 0.0;
    }
}

std::vector<Colonne::Esito> Colonne::colpo(double x, double y, double z, const std::string& testata, double W_kg, const DanniCorpi& classi, const std::vector<Schermo>& schermi) {
    std::vector<Esito> esiti;
    ++colpi_;
    std::vector<int> da_fermare;
    for (std::size_t k = 0; k < mezzi_.size(); ++k) {
        Mezzo& m = mezzi_[k];
        Istanza& ist = istanze_[k];
        const double d = std::sqrt((ist.x - x) * (ist.x - x) + (ist.y - y) * (ist.y - y) + (ist.z - z) * (ist.z - z));
        if (d < RAGGIO_ALLARME_M) da_fermare.push_back(m.colonna);
        if (m.distrutto || !ist.modello || !danni_.contro(m.ruolo, testata)) continue;
        const CorpoFisico f = corpo_del_modello(*ist.modello);
        const ClasseCorpo* cl = classi.classe(f);
        if (!cl) continue;
        const double u = 0.5 * (scarto(seme_, 7000 + static_cast<std::uint64_t>(colpi_), k) + 1.0), us = 0.5 * (scarto(seme_, 17000 + static_cast<std::uint64_t>(colpi_), k) + 1.0);
        const bool riparo = schermato(schermi, x, y, z, ist.x, ist.y, ist.z + 1.0);
        const EsitoCorpo es = DanniCorpi::esito(*cl, f, W_kg, d, (0.8 + 0.4 * u) * (riparo ? 2.0 : 1.0));
        const double sch = cl->schegge ? DanniCorpi::p_schegge(W_kg, d, sagoma_di(f)) * (riparo ? 0.1 : 1.0) : 0.0;
        if (es.stato == StatoCorpo::grave || es.stato == StatoCorpo::crollato || us < sch) {
            m.distrutto = m.danneggiato = true;
            m.vx = m.vy = 0.0;
            ist.relitto = true;
            esiti.push_back({static_cast<int>(k), true});
        } else if ((es.stato == StatoCorpo::lieve || us < 2.0 * sch) && !m.danneggiato) {
            m.danneggiato = true;
            esiti.push_back({static_cast<int>(k), false});
        }
    }
    for (const int i : da_fermare) ferma(i);
    return esiti;
}

std::vector<Colonne::Esito> Colonne::colpo(const ScoppioSchegge& s, const DanniCorpi& classi, const std::vector<Schermo>& schermi, const Sagome& sagome) {
    std::vector<Esito> esiti;
    ++colpi_;
    std::vector<int> da_fermare;
    for (std::size_t k = 0; k < mezzi_.size(); ++k) {
        Mezzo& m = mezzi_[k];
        Istanza& ist = istanze_[k];
        const double d = std::sqrt((ist.x - s.x) * (ist.x - s.x) + (ist.y - s.y) * (ist.y - s.y) + (ist.z - s.z) * (ist.z - s.z));
        if (d < RAGGIO_ALLARME_M) da_fermare.push_back(m.colonna);
        const Sagoma* g = sagome.di_ruolo(m.ruolo);
        if (m.distrutto || !ist.modello || !g || d > 3000.0) continue;
        const CorpoFisico f = corpo_del_modello(*ist.modello);
        const ClasseCorpo* cl = classi.classe(f);
        if (!cl) continue;
        const double u = 0.5 * (scarto(seme_, 7000 + static_cast<std::uint64_t>(colpi_), k) + 1.0);
        const bool riparo = schermato(schermi, s.x, s.y, s.z, ist.x, ist.y, ist.z + 1.0);
        const EsitoColpo es = DanniCorpi::valuta(s, *cl, f, ist.x, ist.y, ist.z + 1.0, (0.8 + 0.4 * u) * (riparo ? 2.0 : 1.0), riparo, sagome, g, m.componenti, seme_,
                                                 0xC010000ull + k, static_cast<std::uint64_t>(colpi_));
        // 0.82 (D37): un proietto leggero che toglie a un corazzato i cingoli, le ottiche o l'arma lo immobilizza; non ne fa un relitto
        const bool corazzato = m.ruolo.find("carro") != std::string::npos || m.ruolo.find("cingolato") != std::string::npos;
        const bool solo_componenti = es.componenti.fuori_uso && !es.componenti.distrutto && es.soffio.stato != StatoCorpo::grave && es.soffio.stato != StatoCorpo::crollato;
        if (calibro_leggero_m_ > 0.0 && corazzato && solo_componenti && s.testata.diametro_m < calibro_leggero_m_) {
            if (!m.immobilizzato) {
                m.immobilizzato = m.danneggiato = true;
                m.vx = m.vy = 0.0;
                if (std::find(da_fermare.begin(), da_fermare.end(), m.colonna) == da_fermare.end()) da_fermare.push_back(m.colonna);
                Esito e{static_cast<int>(k), false, es.componenti.fuoco, es.componenti.munizioni};
                e.immobilizzato = true;
                esiti.push_back(e);
            }
        } else if (es.fuori_uso()) {
            m.distrutto = m.danneggiato = true;
            m.vx = m.vy = 0.0;
            ist.relitto = true;
            esiti.push_back({static_cast<int>(k), true, es.componenti.fuoco, es.componenti.munizioni});
        } else if (es.toccato() && !m.danneggiato) {
            m.danneggiato = true;
            esiti.push_back({static_cast<int>(k), false});
        }
    }
    for (const int i : da_fermare) ferma(i);
    return esiti;
}

std::vector<Colonne::Esito> Colonne::colpo(double x, double y, double z, const std::string& testata) {
    std::vector<Esito> esiti;
    ++colpi_;
    std::vector<int> da_fermare;
    for (std::size_t k = 0; k < mezzi_.size(); ++k) {
        Mezzo& m = mezzi_[k];
        Istanza& ist = istanze_[k];
        const double d = std::sqrt((ist.x - x) * (ist.x - x) + (ist.y - y) * (ist.y - y) + (ist.z - z) * (ist.z - z));
        if (d < RAGGIO_ALLARME_M) da_fermare.push_back(m.colonna);
        if (m.distrutto) continue;
        const Vulnerabilita* v = danni_.contro(m.ruolo, testata);
        if (!v) continue;
        const double u = 0.5 * (scarto(seme_, 7000 + static_cast<std::uint64_t>(colpi_), k) + 1.0);
        if (u < v->p_distruzione(d)) {
            m.distrutto = m.danneggiato = true;
            m.vx = m.vy = 0.0;
            ist.relitto = true;
            esiti.push_back({static_cast<int>(k), true});
        } else if (u < v->p_danno(d) && !m.danneggiato) {
            m.danneggiato = true;
            esiti.push_back({static_cast<int>(k), false});
        }
    }
    for (const int i : da_fermare) ferma(i);
    return esiti;
}

int Colonne::immobilizzati() const {
    return static_cast<int>(std::count_if(mezzi_.begin(), mezzi_.end(), [](const Mezzo& m) { return m.immobilizzato && !m.distrutto; }));
}

std::uint64_t Colonne::impronta() const {
    std::uint64_t h = 0;
    for (std::size_t k = 0; k < mezzi_.size(); ++k)
        if (mezzi_[k].distrutto) h = (h ^ (k + 1)) * 0x9E3779B97F4A7C15ull;
    for (std::size_t k = 0; k < mezzi_.size(); ++k)
        if (mezzi_[k].immobilizzato && !mezzi_[k].distrutto) h = (h ^ (k + 5001)) * 0x9E3779B97F4A7C15ull;
    for (std::size_t k = 0; k < colonne_.size(); ++k)
        if (colonne_[k].ferma_a_m >= 0.0) h = (h ^ (k + 101)) * 0xC2B2AE3D27D4EB4Full;
    return h;
}

}  // namespace prizrak
