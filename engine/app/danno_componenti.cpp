#include "danno_componenti.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {
constexpr double PI = 3.14159265358979323846;

EffettoComponente effetto_da(const std::string& p, const std::string& n) {
    if (n.empty() || n == "niente") return EffettoComponente::niente;
    if (n == "mobilita") return EffettoComponente::mobilita;
    if (n == "armi") return EffettoComponente::armi;
    if (n == "sensori") return EffettoComponente::sensori;
    if (n == "equipaggio") return EffettoComponente::equipaggio;
    if (n == "carburante") return EffettoComponente::carburante;
    if (n == "munizioni") return EffettoComponente::munizioni;
    if (n == "struttura") return EffettoComponente::struttura;
    if (n == "pilota") return EffettoComponente::pilota;
    if (n == "sistema") return EffettoComponente::sistema;
    throw std::runtime_error(p + ": effetto «" + n + "» sconosciuto");
}

Metallo metallo_da(const std::string& p, const std::string& n) {
    if (n == "acciaio" || n == "acciaio_dolce") return Metallo::acciaio_dolce;
    if (n == "acciaio_duro") return Metallo::acciaio_duro;
    if (n == "alluminio") return Metallo::alluminio;
    if (n == "titanio") return Metallo::titanio;
    if (n == "magnesio") return Metallo::magnesio;
    if (n == "cementato") return Metallo::cementato;
    throw std::runtime_error(p + ": pelle «" + n + "» sconosciuta");
}
}  // namespace

double uniforme_danno(std::uint64_t a, std::uint64_t b, std::uint64_t c, std::uint64_t d) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full) ^ (c * 0x165667B19E3779F9ull) ^ (d * 0x27D4EB2F165667C5ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return std::clamp(static_cast<double>(z >> 11) * 0x1.0p-53, 1e-12, 1.0 - 1e-12);
}

ColpiSchegge schegge_su(const ScoppioSchegge& s, const Sagoma& g, double bx, double by, double bz, double area, bool riparo) {
    ColpiSchegge c;
    c.lambda.assign(g.componenti.size(), 0.0);
    const Testata& t = s.testata;
    if (!t.schegge() || area <= 0.0) return c;
    const double dx = bx - s.x, dy = by - s.y, dz = bz - s.z, d = std::sqrt(dx * dx + dy * dy + dz * dz), r = std::max(d, 1.0);
    const double na = std::sqrt(s.asse[0] * s.asse[0] + s.asse[1] * s.asse[1] + s.asse[2] * s.asse[2]);
    // L'angolo del bersaglio dall'asse, e dove sta la fascia: la velocità dell'ordigno la piega in avanti (Gurney più il moto, 16 §2.7)
    const double coseno = d > 1e-6 && na > 1e-9 ? (dx * s.asse[0] + dy * s.asse[1] + dz * s.asse[2]) / (d * na) : 0.0;
    const double psi = std::acos(std::clamp(coseno, -1.0, 1.0)) * 180.0 / PI;
    const double centro = std::atan2(t.v0, std::max(s.v_asse, 0.0)) * 180.0 / PI;
    const double estensione = g.estensione_m > 0.0 ? g.estensione_m : std::sqrt(area);
    const double delta = std::atan(0.5 * estensione / r) * 180.0 / PI;
    const double sopra = std::min(psi + delta, centro + FASCIA_GRADI), sotto = std::max(psi - delta, centro - FASCIA_GRADI);
    const double in_fascia = delta < 1e-6 ? (std::abs(psi - centro) <= FASCIA_GRADI ? 1.0 : 0.0) : std::clamp((sopra - sotto) / (2.0 * delta), 0.0, 1.0);
    const double sb = std::sin(FASCIA_GRADI * PI / 180.0);
    const double per_sfera = in_fascia * NELLA_FASCIA / sb + (1.0 - in_fascia) * (1.0 - NELLA_FASCIA) / (1.0 - sb);
    const double v_partenza = std::hypot(t.v0, s.v_asse);
    const double schermo = riparo ? 0.1 : 1.0;
    for (const ClasseSchegge& k : quantili_mott(t.n0, t.ma, CLASSI_SCHEGGE)) {
        const double lambda = k.numero * per_sfera / (4.0 * PI * r * r) * area * schermo;
        c.sulla_pelle += lambda;
        const double v = velocita_scheggia(v_partenza, k.massa_kg, d, s.rho), g_massa = k.massa_kg * 1000.0;
        if (0.5 * k.massa_kg * v * v < SOGLIA_J) continue;
        const double dopo_pelle = g.pelle_mm > 0.0 ? thor_residua(g.pelle, g.pelle_mm * SCHEGGE_NATURALI, g_massa, v) : v;
        for (std::size_t q = 0; q < g.componenti.size(); ++q) {
            const Componente& p = g.componenti[q];
            const double dentro = p.esterno ? v : dopo_pelle;
            if (dentro <= 0.0) continue;
            const double arriva = p.protezione_mm > 0.0 ? thor_residua(Metallo::acciaio_dolce, p.protezione_mm * SCHEGGE_NATURALI, g_massa, dentro) : dentro;
            if (0.5 * k.massa_kg * arriva * arriva < SOGLIA_J) continue;
            c.lambda[q] += lambda * p.parte * g.efficacia;
            c.v_max = std::max(c.v_max, arriva);
        }
    }
    return c;
}

Sagome Sagome::carica(const std::string& percorso) {
    Sagome s;
    if (!std::filesystem::exists(percorso)) return s;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    if (const auto* lista = t["sagoma"].as_array())
        for (const auto& n : *lista) {
            const auto* x = n.as_table();
            if (!x) continue;
            Sagoma g;
            g.nome = (*x)["nome"].value_or(std::string{});
            g.area_m2 = (*x)["area_m2"].value_or(0.0);
            g.estensione_m = (*x)["estensione_m"].value_or(0.0);
            g.pelle = metallo_da(percorso, (*x)["pelle"].value_or(std::string("acciaio")));
            g.pelle_mm = (*x)["pelle_mm"].value_or(0.0);
            g.efficacia = (*x)["efficacia"].value_or(1.0);
            if (g.nome.empty() || g.pelle_mm < 0.0 || !(g.efficacia > 0.0) || g.efficacia > 1.0) throw std::runtime_error(percorso + ": sagoma senza nome, o pelle o efficacia fuori campo");
            double somma = 0.0;
            if (const auto* cc = (*x)["componente"].as_array())
                for (const auto& m : *cc) {
                    const auto* y = m.as_table();
                    if (!y) continue;
                    Componente p;
                    p.nome = (*y)["nome"].value_or(std::string{});
                    p.parte = (*y)["parte"].value_or(0.0);
                    p.protezione_mm = (*y)["protezione_mm"].value_or(0.0);
                    p.p_kh = (*y)["p_kh"].value_or(0.3);
                    p.esterno = (*y)["esterno"].value_or(false);
                    p.effetto = effetto_da(percorso, (*y)["effetto"].value_or(std::string{}));
                    p.combustibile = (*y)["combustibile"].value_or(std::string{});
                    p.sistema = (*y)["sistema"].value_or(std::string{});
                    if (!(p.parte > 0.0) || p.parte > 1.0 || p.p_kh < 0.0 || p.p_kh > 1.0 || p.protezione_mm < 0.0)
                        throw std::runtime_error(percorso + ": sagoma «" + g.nome + "», componente «" + p.nome + "»: parte, p_kh o protezione fuori campo");
                    somma += p.parte;
                    g.componenti.push_back(std::move(p));
                }
            if (somma > 1.0 + 1e-9) throw std::runtime_error(percorso + ": sagoma «" + g.nome + "»: le parti dei componenti superano 1");
            s.sagome_.push_back(std::move(g));
        }
    if (const auto* r = t["ruoli"].as_table())
        for (const auto& [k, v] : *r) s.ruoli_.emplace_back(std::string(k.str()), v.value_or(std::string{}));
    if (const auto* i = t["innesco"].as_table()) {
        s.v_veloce_ = (*i)["v_veloce_m_s"].value_or(1000.0);
        const auto* c = (*i)["combustibili"].as_array();
        const auto* a = (*i)["lenta"].as_array();
        const auto* b = (*i)["veloce"].as_array();
        const auto* d = (*i)["incendiaria"].as_array();
        if (!c || !a || !b || !d || a->size() != c->size() || b->size() != c->size() || d->size() != c->size())
            throw std::runtime_error(percorso + ": [innesco] vuole combustibili, lenta, veloce e incendiaria della stessa lunghezza");
        for (std::size_t k = 0; k < c->size(); ++k) {
            s.combustibili_.push_back((*c)[k].value_or(std::string{}));
            s.innesco_.push_back({(*a)[k].value_or(0.0), (*b)[k].value_or(0.0), (*d)[k].value_or(0.0)});
        }
    }
    for (const auto& [ruolo, nome] : s.ruoli_)
        if (!s.trova(nome)) throw std::runtime_error(percorso + ": il ruolo «" + ruolo + "» vuole la sagoma «" + nome + "», che non c'è");
    return s;
}

const Sagoma* Sagome::trova(const std::string& nome) const {
    for (const Sagoma& g : sagome_)
        if (g.nome == nome) return &g;
    return nullptr;
}

const Sagoma* Sagome::di_ruolo(const std::string& ruolo) const {
    for (const auto& [r, n] : ruoli_)
        if (r == ruolo) return trova(n);
    return trova(ruolo);
}

double Sagome::p_innesco(const std::string& comb, double v, bool incendiaria) const {
    for (std::size_t k = 0; k < combustibili_.size(); ++k)
        if (combustibili_[k] == comb) return innesco_[k][incendiaria ? 2 : v >= v_veloce_ ? 1 : 0];
    return 0.0;
}

EsitoComponenti Sagome::applica(const Sagoma& g, const ColpiSchegge& c, std::vector<StatoComponente>& stati, std::uint64_t seme, std::uint64_t oggetto, std::uint64_t evento) const {
    EsitoComponenti e;
    const std::size_t n = g.componenti.size();
    e.colpi.assign(n, 0);
    if (stati.size() < n) stati.resize(n, StatoComponente::sano);
    for (std::size_t q = 0; q < n && q < c.lambda.size(); ++q) {
        const Componente& p = g.componenti[q];
        const std::uint64_t canale = evento * 64u + q;
        const int k = poisson_da(c.lambda[q], uniforme_danno(seme, oggetto, canale, 0));
        e.colpi[q] = k;
        e.totale += k;
        if (k == 0) continue;
        e.danneggiato = true;
        const StatoComponente prima = stati[q];
        for (int j = 0; j < std::min(k, 40) && stati[q] != StatoComponente::perso; ++j) {
            const double pk = stati[q] == StatoComponente::danneggiato ? std::min(2.0 * p.p_kh, 1.0) : p.p_kh;
            stati[q] = uniforme_danno(seme, oggetto, canale, static_cast<std::uint64_t>(j) + 1u) < pk ? StatoComponente::perso : StatoComponente::danneggiato;
        }
        if (p.effetto == EffettoComponente::carburante && !p.combustibile.empty()) {
            const double pf = 1.0 - std::pow(1.0 - p_innesco(p.combustibile, c.v_max, false), std::min(k, 40));
            if (uniforme_danno(seme, oggetto, canale, 999u) < pf) e.fuoco = true;
        }
        if (prima == StatoComponente::perso || stati[q] != StatoComponente::perso) continue;
        switch (p.effetto) {
            case EffettoComponente::mobilita:
            case EffettoComponente::armi:
            case EffettoComponente::sensori:
            case EffettoComponente::equipaggio:
                e.fuori_uso = true;
                break;
            case EffettoComponente::struttura:
            case EffettoComponente::pilota:
                e.distrutto = true;
                break;
            case EffettoComponente::munizioni:
                // colpite: incendio o scoppio nel 50–80% dei casi (31 §5.2, munizioni senza paratie), STIMA 0,65
                e.fuori_uso = true;
                if (uniforme_danno(seme, oggetto, canale, 998u) < 0.65) e.munizioni = e.distrutto = true;
                break;
            default:
                break;
        }
    }
    if (e.fuoco) e.distrutto = true;   // il fuoco del carburante è la K-kill più comune (31 §4.2, la prova del 1979)
    return e;
}

DatiFuoco DatiFuoco::carica(const std::string& percorso) {
    DatiFuoco f;
    if (!std::filesystem::exists(percorso)) return f;
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(percorso + ": " + std::string(e.description()));
    }
    f.umidita_minima = t["umidita_minima"].value_or(f.umidita_minima);
    f.umidita_massima = t["umidita_massima"].value_or(f.umidita_massima);
    f.umidita_pioggia = t["umidita_pioggia"].value_or(f.umidita_pioggia);
    f.riduzione_aperto = t["riduzione_aperto"].value_or(f.riduzione_aperto);
    f.riduzione_bosco = t["riduzione_bosco"].value_or(f.riduzione_bosco);
    static const char* const SUOLI[] = {"campi", "prati", "latifoglie", "conifere", "acqua", "abitato", "industria", "roccia"};
    if (const auto* lista = t["modello"].as_array())
        for (const auto& n : *lista) {
            const auto* x = n.as_table();
            if (!x) continue;
            const std::string suolo = (*x)["suolo"].value_or(std::string{});
            int i = -1;
            for (int k = 0; k < 8; ++k)
                if (suolo == SUOLI[k]) i = k;
            if (i < 0) throw std::runtime_error(percorso + ": suolo «" + suolo + "» sconosciuto");
            ModelloFuoco m;
            m.numero = (*x)["numero"].value_or(0);
            m.velocita_m_min = (*x)["velocita_m_min"].value_or(0.0);
            m.estinzione = (*x)["estinzione"].value_or(0.25);
            m.sigma_ft = (*x)["sigma_ft"].value_or(2000.0);
            m.carico_lb_ft2 = (*x)["carico_lb_ft2"].value_or(0.1);
            m.altezza_ft = (*x)["altezza_ft"].value_or(1.0);
            if (!(m.velocita_m_min > 0.0) || !(m.estinzione > 0.0) || !(m.sigma_ft > 0.0) || !(m.carico_lb_ft2 > 0.0) || !(m.altezza_ft > 0.0))
                throw std::runtime_error(percorso + ": modello del suolo «" + suolo + "» con valori non positivi");
            const auto k = static_cast<std::size_t>(i);
            f.modelli[k] = m;
            f.presente[k] = true;
            f.bosco[k] = (*x)["bosco"].value_or(false);
        }
    return f;
}

double ProcessoSecondario::prossimo(double dopo, std::uint64_t seme) const {
    const double u = uniforme_danno(seme, id, static_cast<std::uint64_t>(n), 0x5ECull);
    // il primo: una testata nel fuoco di carburante dopo 3 min (10% a 90 s); le munizioni di un mezzo fra 2 e 10 min (31 §4.3), mediana 4;
    // un serbatoio di deposito dopo 10 min di mediana. Un deposito di munizioni ha un tasso costante dall'inizio (16 §5.9). STIMA [B]
    if (n == 0) {
        if (genere == GenereSecondario::testata) return inizio_s + tempo_lognormale(180.0, 90.0, u);
        if (genere == GenereSecondario::mezzo) return inizio_s + tempo_lognormale(240.0, 120.0, u);
        if (genere == GenereSecondario::serbatoio) return inizio_s + tempo_lognormale(600.0, 300.0, u);
    }
    return dopo - std::log(1.0 - u) * 60.0 / std::max(tasso_min, 1e-6);
}

}  // namespace prizrak
