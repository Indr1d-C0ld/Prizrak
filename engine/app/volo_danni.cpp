// Il danno avanzato (nodo 42; dossier 16 §2.7, §3.2, §5.5, §5.9, §6.1, §8.5): crateri e bruciature che restano, macerie, fuoco che passa da una casa all'altra, munizioni e carburante che
// continuano a scoppiare, soccorsi che arrivano. Lo scoppio vero sta in VoloProva::colpo_mondo. Tutto viene dal seme del corpo e del passo: un nastro si rivede uguale.

#include <algorithm>
#include <cmath>
#include <numbers>

#include "danni_mondo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr std::size_t MAX_CRATERI = 400, MAX_MACERIE = 500, MAX_INCENDI = 64;
constexpr double FUOCO_M = 30.0;   // fin dove il fuoco salta: STIMA [B], dossier 16 §5.9, «da casa a casa per vicinanza e vento»
constexpr double RAGGI_MACERIE[] = {4.0, 8.0, 16.0, 32.0, 64.0};
constexpr double RAGGI_LABBRI[] = {1.5, 2.5, 3.5, 5.0};
constexpr double ORE_GENIO = 8.0;
constexpr std::size_t MAX_CELLE_FUOCO = 150;

// Il labbro del cratere: un anello di terra alto un decimo del diametro, che sale da fuori e ridiscende dentro (dossier 16 §6.1)
std::unique_ptr<Modello> labbro(double r) {
    auto m = std::make_unique<Modello>();
    m->nome = "Labbro";
    m->categoria = "struttura";
    m->materiali.push_back({"terra", static_cast<std::uint8_t>(indice_rampa("sabbia", 5)), false});
    m->chiuso = true;
    constexpr int N = 10;
    const double piani[][2] = {{r * 1.45, 0.0}, {r * 1.1, r * 0.2}, {r * 0.9, 0.0}};
    for (const auto& p : piani)
        for (int k = 0; k < N; ++k) {
            const double a = 2.0 * std::numbers::pi * k / N;
            m->vertici.push_back(static_cast<float>(p[0] * std::cos(a)));
            m->vertici.push_back(static_cast<float>(p[0] * std::sin(a)));
            m->vertici.push_back(static_cast<float>(p[1]));
        }
    for (int k = 0; k < N; ++k) {
        const int j = (k + 1) % N;
        m->facce.push_back({k, j, N + j, N + k});
        m->materiale_faccia.push_back(0);
        m->facce.push_back({N + k, N + j, 2 * N + j, 2 * N + k});
        m->materiale_faccia.push_back(0);
    }
    m->raggio = static_cast<float>(r * 1.5);
    return m;
}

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
    cadute_.clear();
    in_caduta_.clear();
    labbri_.clear();
    celle_fuoco_.clear();
    celle_arse_.clear();
    interruzioni_.clear();
    hangar_scoppiati_ = 0;
    giri_fuoco_ = 0;
    // strade: quelle ancora chiuse nella guerra di adesso. Il genio ci mette otto ore: STIMA [B], dossier 16 §5.5, «ore–giorni»
    for (const auto& q : stato_.strade_interrotte)
        if (stato_.orologio_h() - static_cast<double>(q[2]) < ORE_GENIO) {
            interruzioni_.push_back({q[0], q[1]});
            if (colonne_) colonne_->interrompi(q[0], q[1], 40.0);
        }
    if (modelli_labbri_.empty())
        for (const double r : RAGGI_LABBRI) modelli_labbri_.push_back(labbro(r));
    if (modelli_macerie_.empty())
        for (const double r : RAGGI_MACERIE)
            for (int v = 0; v < 2; ++v) modelli_macerie_.push_back(cumulo(r, v));
    // i crateri restano da una sortita all'altra
    for (const auto& q : stato_.crateri) {
        if (q[2] < 0.0f) {
            segni_suolo_.push_back({q[0], q[1], static_cast<float>(terreno_.quota(q[0], q[1])) + 0.3f, -q[2], static_cast<std::uint8_t>(indice_rampa("grigio scuro", 3)), 9, true});
            celle_arse_[static_cast<std::uint64_t>((q[0] - terreno_.x(0)) / terreno_.lato() + 0.5) << 16 | static_cast<std::uint64_t>((terreno_.y(0) - q[1]) / terreno_.lato() + 0.5)] = 1;   // il bosco già bruciato non brucia due volte
        }
        else {
            aggiungi_cratere(q[0], q[1], terreno_.quota(q[0], q[1]), q[2]);
        }
    }
}

void VoloProva::aggiungi_cratere(double x, double y, double z, double d) {
    if (crateri_.size() >= MAX_CRATERI) return;
    crateri_.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(d)});
    // Dal più largo al più stretto: la bruciatura a retino, la coltre di terra, poi la conca: il fondo buio e la parete che guarda il Sole più chiara (dossier 16 §6.1 e §8.5).
    // Il labbro attorno è un rilievo vero, un anello nello z-buffer. Il suolo della simulazione non cambia: una buca di cinque metri non esiste su una griglia di 90
    const float fx = static_cast<float>(x), fy = static_cast<float>(y), fz = static_cast<float>(z) + 0.3f, r = static_cast<float>(d / 2.0);
    const auto terra = static_cast<std::uint8_t>(indice_rampa("sabbia", 5)), scuro = static_cast<std::uint8_t>(indice_rampa("grigio scuro", 3));
    segni_suolo_.push_back({fx, fy, fz, r * 6.0f, scuro, 3, true});
    segni_suolo_.push_back({fx, fy, fz, r * 3.0f, terra, 8, true});
    segni_suolo_.push_back({fx, fy, fz, r * 1.05f, static_cast<std::uint8_t>(indice_rampa("sabbia", 3)), 16, true});
    const double sn = std::hypot(il_.sole.x, il_.sole.y), sx = sn > 0.01 ? il_.sole.x / sn : 0.0, sy = sn > 0.01 ? il_.sole.y / sn : 1.0;
    // la parete al di là del fondo, rispetto al Sole, prende luce
    segni_suolo_.push_back({fx - static_cast<float>(sx) * r * 0.22f, fy - static_cast<float>(sy) * r * 0.22f, fz, r * 0.8f, static_cast<std::uint8_t>(indice_rampa("sabbia", 7)), 16, true});
    segni_suolo_.push_back({fx + static_cast<float>(sx) * r * 0.1f, fy + static_cast<float>(sy) * r * 0.1f, fz, r * 0.62f, static_cast<std::uint8_t>(blocco::NERI + 1), 16, false});
    if (!modelli_labbri_.empty()) {
        std::size_t scelta = 0;
        while (scelta + 1 < std::size(RAGGI_LABBRI) && RAGGI_LABBRI[scelta] < d / 2.0) ++scelta;
        Istanza i;
        i.modello = modelli_labbri_[scelta].get();
        i.x = x, i.y = y, i.z = z;
        i.prua = 360.0 * uniforme_danni(crateri_.size(), 62u);
        labbri_.push_back(i);
    }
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

void VoloProva::raccogli_schermi(double x, double y, double raggio) {
    schermi_.clear();
    if (mondo_) {
        mondo_->corpi_vicini(x, y, raggio, vicini_fuoco_);
        for (const auto& c : vicini_fuoco_)
            if (c.alto >= 2.0f && c.alto < 8.0f * c.largo) schermi_.push_back({c.x, c.y, c.largo * 0.8f, c.z + c.alto * 0.8f});   // un traliccio non ripara
    }
    // i siti: i terrapieni attorno ai lanciatori sono fatti per questo
    if (difesa_)
        for (const Istanza& i : difesa_->istanze())
            if (i.modello && !i.relitto && std::hypot(i.x - x, i.y - y) < raggio) {
                const CorpoFisico f = corpo_del_modello(*i.modello);
                if (f.alto_m >= 1.0 && f.alto_m < 8.0 * f.largo_m) schermi_.push_back({static_cast<float>(i.x), static_cast<float>(i.y), static_cast<float>(f.largo_m * 0.8), static_cast<float>(i.z + f.alto_m * 0.8)});
            }
}

void VoloProva::interrompi_strada(double x, double y, double ora_h) {
    for (const auto& q : interruzioni_)
        if (std::hypot(static_cast<double>(q[0]) - x, static_cast<double>(q[1]) - y) < 60.0) return;
    interruzioni_.push_back({static_cast<float>(x), static_cast<float>(y)});
    stato_.strade_interrotte.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(ora_h)});
    if (colonne_) colonne_->interrompi(x, y, 40.0);
    annota("STRADA INTERROTTA");
}

void VoloProva::accendi_cella(int c, int r) {
    const std::uint64_t k = static_cast<std::uint64_t>(c) << 16 | static_cast<std::uint64_t>(r);
    if (celle_arse_.count(k) || celle_fuoco_.size() >= MAX_CELLE_FUOCO || c < 0 || r < 0 || c >= terreno_.colonne() || r >= terreno_.righe()) return;
    celle_arse_[k] = 1;
    const double x = terreno_.x(c), y = terreno_.y(r), z = terreno_.quota(x, y);
    const double dura = 240.0 + 360.0 * uniforme_danni(k, 81u);
    celle_fuoco_.push_back({c, r, static_cast<double>(passi_) / 60.0 + dura});
    accendi_fuoco(x, y, z, dura);
    segni_suolo_.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(z) + 0.3f, 55.0f, static_cast<std::uint8_t>(indice_rampa("grigio scuro", 3)), 9, true});
}

void VoloProva::accendi_cella_prova(double x, double y) { accendi_cella(static_cast<int>((x - terreno_.x(0)) / terreno_.lato() + 0.5), static_cast<int>((terreno_.y(0) - y) / terreno_.lato() + 0.5)); }

void VoloProva::passo_fuoco_campi() {
    // Il fronte, ogni trenta secondi, verso le quattro celle attorno. Velocità dal dossier 16 §5.9, in m/min: stoppie ed erba 6, conifere 5, latifoglie 2. Più veloce sottovento.
    // A ottobre il bosco è umido, d'estate no: quanto è secco è STIMA [B]; con la pioggia niente
    if (celle_fuoco_.empty() || meteo_ora_.pioggia_mm_h > 0.0) return;
    const int giorno = cielo_giorno_ >= 0 ? cielo_giorno_ : 196;
    const double c = std::cos(2.0 * std::numbers::pi * (giorno - 196) / 365.0), secco = 0.2 + 0.8 * std::max(c, 0.0);
    const double v = std::hypot(effetti_.vento_x, effetti_.vento_y);
    const std::size_t prima = celle_fuoco_.size();
    ++giri_fuoco_;
    static constexpr int DC[4] = {1, -1, 0, 0}, DR[4] = {0, 0, 1, -1};
    for (std::size_t k = 0; k < prima; ++k) {
        const CellaFuoco f = celle_fuoco_[k];
        for (int d = 0; d < 4; ++d) {
            const int nc = f.c + DC[d], nr = f.r + DR[d];
            if (nc < 0 || nr < 0 || nc >= terreno_.colonne() || nr >= terreno_.righe()) continue;
            const Suolo su = terreno_.suolo_cella(nc, nr);
            const double rate = su == Suolo::conifere ? 5.0 : su == Suolo::latifoglie ? 2.0 : su == Suolo::prati || su == Suolo::campi ? 6.0 : 0.0;
            if (rate <= 0.0) continue;
            // sottovento: il verso della cella sul vento. x cresce con la colonna, y cala con la riga
            const double sotto = v > 0.5 ? 1.0 + 1.5 * std::clamp((DC[d] * effetti_.vento_x - DR[d] * effetti_.vento_y) / v, -0.6, 1.0) : 1.0;
            const std::uint64_t id = static_cast<std::uint64_t>(nc) << 32 | (static_cast<std::uint64_t>(nr) << 8) | static_cast<std::uint64_t>(d);
            if (uniforme_danni(id, giri_fuoco_) < rate * secco * sotto * 0.5 / 90.0) accendi_cella(nc, nr);
        }
    }
}

void VoloProva::danno_hangar(const Popolamento::CorpoVicino& c, double W, double dist) {
    // Dossier 16 §5.2: il requisito NATO regge un colpo diretto da 226 kg di bomba, cioè circa 90 kg di esplosivo. Con più di tanto, o col secondo colpo sullo stesso buco, lo scoppio è dentro:
    // fuoco e fumo dalle porte, il contenuto perso. STIMA [B]: senza spoletta ritardata e perforazione di Young (§2.9), che vengono col carico, si guarda solo quanto è grossa e dove cade
    if (c.modello->nome.find("HAS") == std::string::npos && c.modello->nome.find("Ricovero") == std::string::npos && c.modello->nome.find("AU-1") == std::string::npos) return;
    if (dist > c.largo * 0.7f) return;
    const std::uint64_t id = static_cast<std::uint64_t>(c.blocco) << 32 | c.indice;
    double& colpi = parti_mondo_[id ^ 0xFFFF000000000000ull];
    colpi += W / 90.0;
    if (colpi < 1.0) {
        annota("HANGAR: TETTO FORATO");
        segna_corpo(c.blocco, c.indice, 1);
        return;
    }
    if (colpi - W / 90.0 >= 1.0) return;   // è già scoppiato
    ++hangar_scoppiati_;
    annota("HANGAR: SCOPPIO INTERNO, PERSO IL CONTENUTO");
    segna_corpo(c.blocco, c.indice, 2);
    impronta_strutture_ = (impronta_strutture_ ^ id ^ 0x55u) * 0x9E3779B97F4A7C15ull;
    // il getto esce dalle porte, davanti, non dal tetto
    const double p = c.prua * std::numbers::pi / 180.0;
    const double px = c.x + std::sin(p) * c.largo, py = c.y + std::cos(p) * c.largo;
    effetti_.esplosione(px, py, c.z + 3.0, 8.0, false);
    accendi_fuoco(px, py, c.z, 1200.0);
}

void VoloProva::passo_danni(double) {
    if (!mondo_) return;
    const double ora = static_cast<double>(passi_) / 60.0;
    // chi sta venendo giù arriva a terra: la nube di polvere, il cumulo
    for (std::size_t k = in_caduta_.size(); k-- > 0;) {
        const Caduta q = in_caduta_[k];
        const double f = (ora - q.t0) / q.durata;
        if (f < 1.0) {
            cadute_[q.id] = static_cast<float>(f);
            continue;
        }
        cadute_.erase(q.id);
        in_caduta_.erase(in_caduta_.begin() + static_cast<std::ptrdiff_t>(k));
        Popolamento::CorpoVicino c;
        if (mondo_->corpo(static_cast<std::uint32_t>(q.id >> 32), static_cast<std::uint32_t>(q.id), c)) {
            aggiungi_macerie(c);
            effetti_.esplosione(c.x, c.y, c.z, std::clamp(std::cbrt(c.modello->volume_m3) * 0.5, 2.0, 16.0), true);
        }
    }
    if (passi_ % 1800 == 900) passo_fuoco_campi();
    std::erase_if(celle_fuoco_, [&](const CellaFuoco& q) { return q.fine_s < ora; });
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
