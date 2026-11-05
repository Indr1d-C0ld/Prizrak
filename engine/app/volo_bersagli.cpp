// Il targeting (nodo 20; concept 02 §3): il computer di bordo non riconosce niente da solo. Ha la lista che l'intelligence ha caricato prima del volo, dal catalogo dei luoghi e
// dagli elementi noti della difesa, con l'errore di posizione di chi l'ha compilata. Da lì si asserve la torretta; il pilota guarda, corregge, aggancia. L'identificazione arriva
// agganciando, se il bersaglio è abbastanza grande per quel campo e quella distanza (criteri di Johnson, dossier 02 §1.6, scala dal carro a 6 km della Kaira)

#include <algorithm>
#include <cmath>
#include <numbers>

#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
// l'errore della lista, per confidenza della voce: STIME
double errore_m(const std::string& conf) { return conf == "A" ? 30.0 : conf == "M" ? 150.0 : 500.0; }
constexpr double CARRO_M = 2.5, CARRO_RICONOSCIUTO_M = 6000.0, VISIBILITA_MAX_M = 45000.0;
struct Taglia {
    double dimensione_m, raggio_m;   // che cosa vede la TV, e entro dove l'aggancio vale per quella voce: STIME
};
Taglia taglia(Luogo::Tipo t) {
    switch (t) {
        case Luogo::Tipo::aeroporto: return {60.0, 1500.0};
        case Luogo::Tipo::centrale: return {100.0, 500.0};
        case Luogo::Tipo::base: return {30.0, 500.0};
        case Luogo::Tipo::radar: return {15.0, 200.0};
        default: return {8.0, 300.0};
    }
}
std::uint64_t mescola(const std::string& s) {
    std::uint64_t h = 14695981039346656037ull;
    for (const char c : s) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
    return h;
}
}  // namespace

const std::vector<VoloProva::VoceLista>& VoloProva::lista_bersagli() const {
    if (!lista_pronta_) {
        lista_pronta_ = true;
        lista_.clear();
        const auto aggiungi = [&](const std::string& nome, const std::string& uso, Luogo::Tipo tipo, double x, double y, double z, const std::string& conf, Taglia k) {
            VoceLista v;
            v.nome = nome, v.uso = uso, v.tipo = tipo, v.x = x, v.y = y, v.z = z, v.conf = conf;
            v.dimensione_m = k.dimensione_m, v.raggio_m = k.raggio_m;
            const std::uint64_t h = mescola(nome);
            const double ang = static_cast<double>(h % 3600) / 3600.0 * 2.0 * std::numbers::pi, m = errore_m(conf) * (0.5 + static_cast<double>((h >> 16) % 100) / 200.0);
            v.err_x = std::sin(ang) * m, v.err_y = std::cos(ang) * m;
            lista_.push_back(std::move(v));
        };
        if (difesa_)
            for (const auto& e : difesa_->elementi())
                if (e.radar >= 0 || e.ruolo == "bcc") {
                    const Istanza& i = difesa_->istanze()[e.istanza];
                    aggiungi(e.nome, e.posto.empty() ? "batteria della missione" : e.ruolo == "tps43e" ? "radar di scoperta" : "batteria I-HAWK", Luogo::Tipo::sam, i.x, i.y, i.z, "M", {4.0, 40.0});
                }
        for (const Luogo& l : luoghi_->tutti())
            if (l.tipo != Luogo::Tipo::citta) aggiungi(l.nome, l.uso.empty() ? l.combustibile : l.uso, l.tipo, l.x, l.y, terreno_.quota(l.x, l.y), l.conf, taglia(l.tipo));
    }
    return lista_;
}

std::vector<int> VoloProva::vista_lista() const {
    const auto& lista = lista_bersagli();
    const auto& s = aereo_.stato();
    std::vector<int> v;
    for (int i = 0; i < static_cast<int>(lista.size()); ++i) {
        const auto t = lista[static_cast<std::size_t>(i)].tipo;
        const bool passa = filtro_lista_ == FILTRO_TUTTI || (filtro_lista_ == FILTRO_SAM && t == Luogo::Tipo::sam) || (filtro_lista_ == FILTRO_RADAR && t == Luogo::Tipo::radar) ||
                           (filtro_lista_ == FILTRO_BASI && t == Luogo::Tipo::base) || (filtro_lista_ == FILTRO_AEROPORTI && t == Luogo::Tipo::aeroporto) ||
                           (filtro_lista_ == FILTRO_CENTRALI && t == Luogo::Tipo::centrale);
        if (passa) v.push_back(i);
    }
    const auto d = [&](int i) {
        const auto& b = lista[static_cast<std::size_t>(i)];
        return std::hypot(b.x - s.x, b.y - s.y);
    };
    std::stable_sort(v.begin(), v.end(), [&](int a, int b) { return d(a) < d(b); });
    return v;
}

void VoloProva::scorri_lista(int verso) {
    const auto v = vista_lista();
    if (v.empty()) {
        bersaglio_scelto_ = -1;
        return;
    }
    const auto it = std::find(v.begin(), v.end(), bersaglio_scelto_);
    const int n = static_cast<int>(v.size());
    const int k = it == v.end() ? 0 : (static_cast<int>(it - v.begin()) + verso + n) % n;
    bersaglio_scelto_ = v[static_cast<std::size_t>(k)];
}

void VoloProva::asservi_a_scelto() {
    const auto& lista = lista_bersagli();
    if (bersaglio_scelto_ < 0 || bersaglio_scelto_ >= static_cast<int>(lista.size())) {
        annota("ASSERVIMENTO: NESSUN BERSAGLIO SCELTO");
        return;
    }
    if (!torretta_fuori()) {
        annota("ASSERVIMENTO: TORRETTA DENTRO");
        return;
    }
    const auto& b = lista[static_cast<std::size_t>(bersaglio_scelto_)];
    asservito_ = std::array<double, 3>{b.x + b.err_x, b.y + b.err_y, terreno_.quota(b.x + b.err_x, b.y + b.err_y)};
    punto_.reset();
    guarda_avanti_ = stabilizzata_ = false;
    pagina_[1] = TV;
    annota("TORRETTA ASSERVITA: " + b.nome);
}

void VoloProva::aggiorna_identificazione() {
    if (!punto_) {
        identificazione_ = Identificazione{};
        return;
    }
    if (identificazione_.stato == Identificazione::Stato::identificato) return;   // quel che si è visto, si è visto
    const auto& s = aereo_.stato();
    const auto& p = *punto_;
    const auto& lista = lista_bersagli();
    int chi = -1;
    double meglio = 1e18;
    for (int i = 0; i < static_cast<int>(lista.size()); ++i) {
        const auto& b = lista[static_cast<std::size_t>(i)];
        const double d = std::hypot(b.x - p[0], b.y - p[1]);
        // il più piccolo che ci sta, non il più vicino in assoluto: un HPI sta dentro un aeroporto
        if (d <= b.raggio_m && b.raggio_m < meglio) {
            meglio = b.raggio_m;
            chi = i;
        }
    }
    if (chi < 0) {
        identificazione_.stato = Identificazione::Stato::terreno;
        identificazione_.voce = -1;
        return;
    }
    const auto& b = lista[static_cast<std::size_t>(chi)];
    const double dist = std::sqrt((s.x - p[0]) * (s.x - p[0]) + (s.y - p[1]) * (s.y - p[1]) + (s.z - p[2]) * (s.z - p[2]));
    const double portata = std::min(CARRO_RICONOSCIUTO_M * b.dimensione_m / CARRO_M / torretta_.campo_deg(), VISIBILITA_MAX_M);
    identificazione_.voce = chi;
    if (dist > portata || mascherata()) {
        identificazione_.stato = Identificazione::Stato::lontano;
        return;
    }
    identificazione_.stato = Identificazione::Stato::identificato;
    std::string nome = "ID " + b.nome;
    for (auto& ch : nome) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
    annota(nome);
}

std::string VoloProva::testo_identificazione() const {
    switch (identificazione_.stato) {
        case Identificazione::Stato::identificato: return lista_bersagli()[static_cast<std::size_t>(identificazione_.voce)].nome;
        case Identificazione::Stato::lontano: return "NON IDENTIFICATO";
        case Identificazione::Stato::terreno: return "SOLO TERRENO";
        default: return "";
    }
}

std::string VoloProva::stato_torretta() const {
    if (mascherata()) return "MASCHERATA";
    if (torretta_.al_limite()) return "LIMITE";
    if (punto_) return "STAB";
    if (asservito_) return "ASSERV";
    return "LIBERA";
}

void VoloProva::pagina_bersagli() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    const auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al); };
    t.riempi(static_cast<std::uint8_t>(C));
    static const char* FILTRI[FILTRI_N] = {"TUTTI", "SAM", "RADAR", "BASI", "AEROPORTI", "CENTRALI"};
    const auto v = vista_lista();
    scrivi(4, 3, std::string("LISTA ") + FILTRI[filtro_lista_], 6);
    scrivi(124, 3, std::to_string(v.size()), 5, Allinea::destra);
    t.linea_orizzontale(4, 123, 12, static_cast<std::uint8_t>(C + 3));
    const auto& lista = lista_bersagli();
    const auto& s = aereo_.stato();
    const auto it = std::find(v.begin(), v.end(), bersaglio_scelto_);
    const int k = it == v.end() ? -1 : static_cast<int>(it - v.begin());
    const int da = std::clamp(k - 2, 0, std::max(static_cast<int>(v.size()) - 5, 0));
    for (int i = da; i < std::min(da + 5, static_cast<int>(v.size())); ++i) {
        const auto& b = lista[static_cast<std::size_t>(v[static_cast<std::size_t>(i)])];
        const int y = 15 + (i - da) * 10;
        const bool scelto = i == k;
        std::string nome = b.nome.substr(0, 14);
        for (auto& ch : nome) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        scrivi(4, y, (scelto ? ">" : " ") + nome, scelto ? 7 : 5);
        scrivi(124, y, numero(std::hypot(b.x - s.x, b.y - s.y) / 1000.0, 0), scelto ? 7 : 5, Allinea::destra);
    }
    if (k >= 0) {
        const auto& b = lista[static_cast<std::size_t>(bersaglio_scelto_)];
        t.linea_orizzontale(4, 123, 66, static_cast<std::uint8_t>(C + 3));
        scrivi(4, 69, "CONF " + b.conf, 5);
        scrivi(124, 69, "ERR " + numero(std::hypot(b.err_x, b.err_y) >= 0.0 ? errore_m(b.conf) : 0.0, 0) + " M", 5, Allinea::destra);
    }
}

}  // namespace prizrak
