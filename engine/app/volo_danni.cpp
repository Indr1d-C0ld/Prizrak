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
constexpr double ORE_GENIO = 8.0;
constexpr std::size_t MAX_CELLE_FUOCO = 150;

// Il labbro e la coltre vicina: dall'orlo della conca fino a due raggi, fatti di quote vere del suolo, sulla maglia che si vede (dossier 16 §6.1)
std::unique_ptr<Modello> labbro(const Terreno& t, double x, double y, double z, double d, std::uint8_t colore) {
    auto m = std::make_unique<Modello>();
    m->nome = "Labbro";
    m->categoria = "struttura";
    m->materiali.push_back({"terra", colore, false});
    constexpr int N = 16;
    const double R = d / 2.0, r0 = R * std::sqrt(0.25 / 0.33);
    const double giri[] = {2.0 * R, 1.55 * R, 1.25 * R, R, 0.5 * (R + r0), r0};
    int g = 0;
    for (const double r : giri) {
        const double alza = g == 0 ? -0.03 : 0.04;
        ++g;
        for (int k = 0; k < N; ++k) {
            const double a = 2.0 * std::numbers::pi * k / N, px = x + r * std::sin(a), py = y + r * std::cos(a);
            m->vertici.push_back(static_cast<float>(r * std::cos(a)));   // la x del modello è la prua, a prua zero è il nord
            m->vertici.push_back(static_cast<float>(r * std::sin(a)));
            m->vertici.push_back(static_cast<float>(t.quota_maglia(px, py) + t.rilievo(px, py) + alza - z));
        }
    }
    for (int q = 0; q + 1 < g; ++q)
        for (int k = 0; k < N; ++k) {
            const int j = (k + 1) % N;
            m->facce.push_back({q * N + k, q * N + j, (q + 1) * N + j, (q + 1) * N + k});
            m->materiale_faccia.push_back(0);
        }
    m->raggio = static_cast<float>(2.1 * R + 1.0);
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
    modelli_labbri_.clear();
    conche_.clear();
    terreno_possesso_->togli_timbri();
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
            aggiungi_cratere(q[0], q[1], q[2]);
        }
    }
}

void VoloProva::aggiungi_cratere(double x, double y, double d) {
    if (crateri_.size() >= MAX_CRATERI) return;
    crateri_.push_back({static_cast<float>(x), static_cast<float>(y), static_cast<float>(d)});
    // Prima di tutto nel suolo della simulazione: ci si sbatte, ci finisce la bomba dopo, ferma la linea di vista (dossier 16 §6.6)
    terreno_possesso_->timbra(crateri_.back()[0], crateri_.back()[1], d);
    const Terreno::Timbro& timbro = terreno_.timbri().back();
    // Poi da vedere. Da lontano la bruciatura a retino e la coltre di terra; da vicino la conca, pixel per pixel, e il labbro, un modello fatto di quelle stesse quote
    const double z = terreno_.quota_maglia(timbro.x, timbro.y);
    const float fx = static_cast<float>(timbro.x), fy = static_cast<float>(timbro.y), fz = static_cast<float>(z) + 0.3f, r = static_cast<float>(d / 2.0);
    const auto terra = static_cast<std::uint8_t>(indice_rampa("sabbia", 5)), scuro = static_cast<std::uint8_t>(indice_rampa("grigio scuro", 3));
    segni_suolo_.push_back({fx, fy, fz, r * 6.0f, scuro, 3, true});
    segni_suolo_.push_back({fx, fy, fz, r * 3.0f, terra, 8, true});
    segni_suolo_.push_back({fx, fy, fz, r * 1.2f, terra, 16, true});
    const double p = static_cast<double>(r);
    ConcaSuolo c;
    c.x = timbro.x, c.y = timbro.y, c.z = z, c.diametro = timbro.diametro;
    c.gx = (terreno_.quota_maglia(timbro.x + p, timbro.y) - terreno_.quota_maglia(timbro.x - p, timbro.y)) / (2.0 * p);
    c.gy = (terreno_.quota_maglia(timbro.x, timbro.y + p) - terreno_.quota_maglia(timbro.x, timbro.y - p)) / (2.0 * p);
    c.c = std::clamp(static_cast<int>((timbro.x - terreno_.x(0)) / terreno_.lato() + 0.5), 0, terreno_.colonne() - 1);
    c.r = std::clamp(static_cast<int>((terreno_.y(0) - timbro.y) / terreno_.lato() + 0.5), 0, terreno_.righe() - 1);
    conche_.push_back(c);
    Istanza i;
    i.x = timbro.x, i.y = timbro.y, i.z = z;
    labbri_.push_back(i);
    modelli_labbri_.emplace_back();
    // chi gli sta accanto si è mosso con lui: quote nuove anche per i labbri vicini
    for (std::size_t k = 0; k < labbri_.size(); ++k) {
        const Terreno::Timbro& v = terreno_.timbri()[k];
        if (std::hypot(v.x - timbro.x, v.y - timbro.y) > 2.0 * (v.diametro + timbro.diametro)) continue;
        modelli_labbri_[k] = labbro(terreno_, v.x, v.y, labbri_[k].z, v.diametro, terra);
        labbri_[k].modello = modelli_labbri_[k].get();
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
    if (!regole_.strade_interrotte) return;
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
    if (celle_fuoco_.empty() || meteo_ora_.pioggia_mm_h > 0.0 || !regole_.fuoco_fronte) return;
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
            if (regole_.effetti_074) {
                // dal nodo 74 Rothermel (31 §4.6, data/danni/fuoco.toml): la velocità del fronte verso quella cella, col vento, il pendio e l'umidità;
                // in trenta secondi il fronte fa v/2 metri, e la probabilità di passare è quella parte del lato della cella
                const double vf = velocita_fronte(f.c, f.r, nc, nr, secco);
                const std::uint64_t id = static_cast<std::uint64_t>(nc) << 32 | (static_cast<std::uint64_t>(nr) << 8) | static_cast<std::uint64_t>(d);
                if (vf > 0.0 && uniforme_danni(id, giri_fuoco_) < vf * 0.5 / terreno_.lato()) accendi_cella(nc, nr);
                continue;
            }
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
        if (q.processo) {
            // dal nodo 74: il prossimo dal processo unico, dal tempo di questo evento e non dal passo in cui lo si vede
            ++secondari_[k].p.n;
            secondari_[k].t = secondari_[k].p.prossimo(q.t, seme_danni());
        } else {
            secondari_[k].t = ora + q.ritmo * (0.4 + 1.2 * uniforme_danni(static_cast<std::uint64_t>(passi_), k + 71u));
        }
        effetti_.esplosione(q.x, q.y, q.z, std::clamp(std::cbrt(q.kg) * 2.0, 4.0, 18.0), true);
        suono_a("esplosione", q.x, q.y, q.z, 1500.0, 0.8);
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
