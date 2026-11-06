// Il danno avanzato (nodo 42; dossier 16 §2.7, §3.2, §5.5, §5.9, §6.1, §8.5): crateri e bruciature che restano, macerie, fuoco che passa da una casa all'altra, munizioni e carburante che
// continuano a scoppiare, soccorsi che arrivano. Lo scoppio vero sta in VoloProva::colpo_mondo. Tutto viene dal seme del corpo e del passo: un nastro si rivede uguale.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr std::size_t MAX_CRATERI = 400, MAX_MACERIE = 500, MAX_INCENDI = 64;
constexpr double FUOCO_M = 30.0;   // fin dove il fuoco salta: STIMA [B], dossier 16 §5.9, «da casa a casa per vicinanza e vento»
constexpr double RAGGI_MACERIE[] = {4.0, 8.0, 16.0, 32.0, 64.0};

// Un cumulo: un anello largo a terra, uno a mezza altezza, irregolari. Facce piatte, come tutto il mondo
std::unique_ptr<Modello> cumulo(double r, int variante) {
    auto m = std::make_unique<Modello>();
    m->nome = "Macerie";
    m->categoria = "struttura";
    m->materiali.push_back({"polvere", static_cast<std::uint8_t>(indice_rampa("grigio chiaro", 7)), false});
    m->materiali.push_back({"mattone", static_cast<std::uint8_t>(indice_rampa("sabbia", 5)), false});
    m->chiuso = true;
    constexpr int N = 7;
    const double alto = r * 0.3;
    for (int anello = 0; anello < 2; ++anello)
        for (int k = 0; k < N; ++k) {
            const double a = 2.0 * std::numbers::pi * k / N;
            const double irregolare = 0.75 + 0.5 * std::fmod(std::abs(std::sin(k * 12.9898 + variante * 78.233 + anello * 3.1)) * 43758.5453, 1.0);
            const double rr = (anello == 0 ? r : r * 0.45) * irregolare;
            m->vertici.push_back(static_cast<float>(rr * std::cos(a)));
            m->vertici.push_back(static_cast<float>(rr * std::sin(a)));
            m->vertici.push_back(static_cast<float>(anello == 0 ? 0.0 : alto));
        }
    for (int k = 0; k < N; ++k) {
        const int j = (k + 1) % N;
        m->facce.push_back({k, j, N + j, N + k});
        m->materiale_faccia.push_back((k + variante) % 2);
    }
    std::vector<int> sopra;
    for (int k = 0; k < N; ++k) sopra.push_back(N + k);
    m->facce.push_back(std::move(sopra));
    m->materiale_faccia.push_back(0);
    m->raggio = static_cast<float>(r * 1.3);
    return m;
}
}  // namespace

double VoloProva::uniforme_danni(std::uint64_t a, std::uint64_t b) const {
    std::uint64_t h = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
    h = (h ^ (h >> 27)) * 0x94D049BB133111EBull;
    return static_cast<double>((h ^ (h >> 31)) >> 11) * 0x1.0p-53;
}

void VoloProva::azzera_danni() {
    incendi_mondo_.clear();
    secondari_.clear();
    soccorsi_chiamati_.clear();
    soccorsi_vivi_.clear();
    macerie_.clear();
    crateri_.clear();
    segni_suolo_.clear();
    if (modelli_macerie_.empty())
        for (const double r : RAGGI_MACERIE)
            for (int v = 0; v < 2; ++v) modelli_macerie_.push_back(cumulo(r, v));
    // i crateri restano da una sortita all'altra
    for (const auto& q : stato_.crateri) aggiungi_cratere(q[0], q[1], terreno_.quota(q[0], q[1]), q[2]);
}

void VoloProva::aggiungi_cratere(double x, double y, double z, double d) {
    if (crateri_.size() >= MAX_CRATERI) return;
    crateri_.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(d)});
    // dal più largo al più stretto: la bruciatura a retino, la coltre di terra, il labbro, il fondo (dossier 16 §6.1 e §8.5)
    const float fx = static_cast<float>(x), fy = static_cast<float>(y), fz = static_cast<float>(z) + 0.3f, r = static_cast<float>(d / 2.0);
    const auto terra = static_cast<std::uint8_t>(indice_rampa("sabbia", 5)), scuro = static_cast<std::uint8_t>(indice_rampa("grigio scuro", 3));
    segni_suolo_.push_back({fx, fy, fz, r * 6.0f, scuro, 3, true});
    segni_suolo_.push_back({fx, fy, fz, r * 3.0f, terra, 8, true});
    segni_suolo_.push_back({fx, fy, fz, r * 1.2f, terra, 16, true});
    segni_suolo_.push_back({fx, fy, fz, r, static_cast<std::uint8_t>(blocco::NERI + 1), 16, false});
}

void VoloProva::aggiungi_macerie(const Popolamento::CorpoVicino& c) {
    // i corpi grandi e i tralicci hanno già la loro forma schiacciata: il cumulo è di chi aveva dei muri
    if (macerie_.size() >= MAX_MACERIE || c.alto >= 4.0f * std::max(2.0f * c.largo, 0.1f) || modelli_macerie_.empty()) return;
    const double r = std::clamp(std::cbrt(std::max(c.modello->volume_m3, 1.0)) * 0.7, 3.0, 64.0);
    std::size_t scelta = 0;
    while (scelta + 1 < std::size(RAGGI_MACERIE) && RAGGI_MACERIE[scelta] < r) ++scelta;
    const std::uint64_t id = static_cast<std::uint64_t>(c.blocco) << 32 | c.indice;
    Istanza i;
    i.modello = modelli_macerie_[scelta * 2 + (id & 1u)].get();
    i.x = c.x, i.y = c.y, i.z = c.z;
    i.prua = 360.0 * uniforme_danni(id, 61u);
    macerie_.push_back(i);
    // sotto, una bruciatura a retino
    segni_suolo_.push_back({c.x, c.y, c.z + 0.2f, static_cast<float>(r * 2.0), static_cast<std::uint8_t>(indice_rampa("grigio scuro", 3)), 5, true});
}

bool VoloProva::brucia_gia(std::uint32_t blocco, std::uint32_t indice) const {
    return std::any_of(incendi_mondo_.begin(), incendi_mondo_.end(), [&](const IncendioMondo& q) { return q.blocco == blocco && q.indice == indice; });
}

void VoloProva::accendi_corpo(const Popolamento::CorpoVicino& c, double secondi) {
    if (incendi_mondo_.size() >= MAX_INCENDI || brucia_gia(c.blocco, c.indice)) return;
    // con la pioggia dura la metà, e si spegne prima di passare (dossier 16 §5.9)
    const double dura = secondi * (meteo_ora_.pioggia_mm_h > 0.0 ? 0.5 : 1.0);
    incendi_mondo_.push_back({c.blocco, c.indice, c.x, c.y, c.z, static_cast<double>(passi_) / 60.0 + dura, c.modello->massa_kg});
    accendi_fuoco(c.x, c.y, c.z, dura);
}

void VoloProva::passo_danni(double) {
    if (!mondo_) return;
    const double ora = static_cast<double>(passi_) / 60.0;
    // gli scoppi secondari: si cuoce finché ne restano, a ritmo irregolare
    for (std::size_t k = 0; k < secondari_.size(); ++k) {
        if (secondari_[k].t > ora) continue;
        const Secondario q = secondari_[k];
        --secondari_[k].rimasti;
        secondari_[k].t = ora + q.ritmo * (0.4 + 1.2 * uniforme_danni(static_cast<std::uint64_t>(passi_), k + 71u));
        effetti_.esplosione(q.x, q.y, q.z, std::clamp(std::cbrt(q.kg) * 2.0, 4.0, 18.0), true);
        lampo(q.x, q.y, q.z + 10.0, 1500.0, 16.0, 0.3);
        if (q.kg >= 10.0) colpo_mondo(q.x + 15.0 * (uniforme_danni(static_cast<std::uint64_t>(passi_), k + 72u) - 0.5), q.y + 15.0 * (uniforme_danni(static_cast<std::uint64_t>(passi_), k + 73u) - 0.5), q.z, q.kg);
    }
    std::erase_if(secondari_, [](const Secondario& q) { return q.rimasti <= 0; });

    // il fuoco passa, ogni dieci secondi, più facilmente sottovento. Finito di bruciare, chi era leggero viene giù
    if (passi_ % 600 == 300 && !incendi_mondo_.empty()) {
        const double pioggia = meteo_ora_.pioggia_mm_h > 0.0 ? 0.3 : 1.0;
        const std::size_t prima = incendi_mondo_.size();
        for (std::size_t k = 0; k < prima && incendi_mondo_.size() < MAX_INCENDI; ++k) {
            const IncendioMondo q = incendi_mondo_[k];
            mondo_->corpi_vicini(q.x, q.y, FUOCO_M, vicini_fuoco_);
            for (const auto& c : vicini_fuoco_) {
                if (c.blocco == q.blocco && c.indice == q.indice) continue;
                if (brucia_gia(c.blocco, c.indice)) continue;
                const CorpoFisico f{c.modello->nome, c.modello->categoria, c.modello->massa_kg, c.modello->volume_m3, c.alto, c.largo};
                const ClasseCorpo* cl = danni_corpi_.classe(f);
                if (!cl || !cl->brucia) continue;
                const double dx = c.x - q.x, dy = c.y - q.y, d = std::hypot(dx, dy);
                const double v = std::hypot(effetti_.vento_x, effetti_.vento_y);
                const double sotto = v > 0.5 && d > 0.5 ? 1.0 + std::clamp((dx * effetti_.vento_x + dy * effetti_.vento_y) / (d * v), -0.7, 1.0) : 1.0;
                const std::uint64_t id = static_cast<std::uint64_t>(c.blocco) << 32 | c.indice;
                if (uniforme_danni(id, static_cast<std::uint64_t>(passi_)) < 0.05 * pioggia * sotto * std::clamp(1.0 - d / FUOCO_M, 0.0, 1.0)) {
                    accendi_corpo(c, 180.0 + 240.0 * uniforme_danni(id, 32u));
                    segna_corpo(c.blocco, c.indice, 2);
                    impronta_strutture_ = (impronta_strutture_ ^ id) * 0x9E3779B97F4A7C15ull;
                    annota("IL FUOCO SI ALLARGA");
                }
            }
        }
    }
    for (std::size_t k = incendi_mondo_.size(); k-- > 0;) {
        const IncendioMondo q = incendi_mondo_[k];
        if (q.fine_s > ora) continue;
        Popolamento::CorpoVicino c;
        if (mondo_->corpo(q.blocco, q.indice, c)) {
            const double densita = c.modello->massa_kg / std::max(c.modello->volume_m3, 1e-3);
            // legno, graticcio e lamiera: bruciati, non restano in piedi. Il resto resta guscio annerito
            if (densita < 280.0) segna_corpo(q.blocco, q.indice, 3);
        }
        incendi_mondo_.erase(incendi_mondo_.begin() + static_cast<std::ptrdiff_t>(k));
    }
    // i soccorsi arrivano
    for (Soccorso& q : soccorsi_chiamati_) {
        if (q.arrivato || q.arrivo_s > ora) continue;
        q.arrivato = true;
        for (const char* nome : {"u505_", "u486_"}) {
            const Modello* m = mondo_->modello_di(nome);
            if (!m) continue;
            Istanza i;
            i.modello = m;
            i.x = q.x + (nome[1] == '5' ? 0.0 : 14.0), i.y = q.y;
            i.z = terreno_.quota(i.x, i.y);
            i.prua = 40.0;
            soccorsi_vivi_.push_back(i);
        }
        annota("ARRIVANO I SOCCORSI");
    }
}

}  // namespace prizrak
