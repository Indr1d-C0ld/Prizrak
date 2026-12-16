// Il targeting (nodo 20; concept 02 §3): il computer di bordo non riconosce niente da solo. Ha la lista che l'intelligence ha caricato prima del volo, dal catalogo dei luoghi e
// dagli elementi noti della difesa, con l'errore di posizione di chi l'ha compilata. Da lì si asserve la torretta; il pilota guarda, corregge, aggancia. L'identificazione arriva
// agganciando, se il bersaglio è abbastanza grande per quel campo e quella distanza (criteri di Johnson, dossier 02 §1.6, scala dal carro a 6 km della Kaira)

#include <algorithm>
#include <cmath>
#include <numbers>

#include "testo.hpp"
#include "volo_prova.hpp"

#include "morse.hpp"

namespace prizrak {

namespace {
// l'errore della lista, per confidenza della voce: STIME
double errore_m(const std::string& conf) { return conf == "A" ? 30.0 : conf == "M" ? 150.0 : 500.0; }
constexpr double G = std::numbers::pi / 180.0;
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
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
                if (e.radar >= 0 || e.ruolo == "bcc" || e.ruolo.starts_with("mcc")) {
                    const Istanza& i = difesa_->istanze()[e.istanza];
                    const auto sc = scarto_noto(e.posto, e.batteria);   // la lista la mette dove la sa l'intelligence
                    aggiungi(e.nome, stato_.perso(StatoTeatro::Genere::elemento, e.nome) ? "fuori uso" : e.ruolo.starts_with("mcc") ? "centro di controllo" : e.posto.empty() ? "batteria della missione" : e.ruolo == "tps43e" ? "radar di scoperta" : "batteria I-HAWK", Luogo::Tipo::sam, i.x - sc[0], i.y - sc[1], i.z, "M", {4.0, 40.0});
                }
        for (const Luogo& l : luoghi_->tutti())
            if (l.tipo != Luogo::Tipo::citta) aggiungi(l.nome, stato_.strutture_perse(l.nome) > 0 ? "colpito: " + std::to_string(stato_.strutture_perse(l.nome)) + " fuori uso" : l.uso.empty() ? l.combustibile : l.uso, l.tipo, l.x, l.y, terreno_.quota(l.x, l.y), l.conf, taglia(l.tipo));
        // le colonne: la testa, dov'era al briefing. Di lì in poi si è mossa, e la lista non lo sa
        if (colonne_)
            for (const auto& c : colonne_->colonne()) {
                const auto q = colonne_->testa(static_cast<int>(&c - colonne_->colonne().data()), 0.0);
                aggiungi(c.nome, "in marcia: dov'era al briefing", Luogo::Tipo::base, q[0], q[1], terreno_.quota(q[0], q[1]), "M", {3.5, 300.0});
                lista_.back().colonna = true;
            }
        // i punti del pilota, senza errore: li ha messi lui
        for (const Annotazione& an : annotazioni_)
            if (an.genere != Annotazione::Genere::tratto) {
                VoceLista v;
                v.nome = "S" + std::to_string(an.numero), v.uso = "segnato dal pilota", v.tipo = Luogo::Tipo::base, v.conf = "A", v.segnato = true;
                v.x = an.x, v.y = an.y, v.z = terreno_.quota(an.x, an.y), v.dimensione_m = 4.0, v.raggio_m = 40.0;
                lista_.push_back(std::move(v));
            }
    }
    return lista_;
}

std::vector<int> VoloProva::vista_lista() const {
    const auto& lista = lista_bersagli();
    const auto& s = aereo_.stato();
    std::vector<int> v;
    for (int i = 0; i < static_cast<int>(lista.size()); ++i) {
        const auto t = lista[static_cast<std::size_t>(i)].tipo;
        const bool segnato = lista[static_cast<std::size_t>(i)].segnato, colonna = lista[static_cast<std::size_t>(i)].colonna;
        const bool passa = filtro_lista_ == FILTRO_TUTTI || (filtro_lista_ == FILTRO_SEGNATI && segnato) || (filtro_lista_ == FILTRO_COLONNE && colonna) ||
                           (!segnato && !colonna && ((filtro_lista_ == FILTRO_SAM && t == Luogo::Tipo::sam) || (filtro_lista_ == FILTRO_RADAR && t == Luogo::Tipo::radar) ||
                                         (filtro_lista_ == FILTRO_BASI && t == Luogo::Tipo::base) || (filtro_lista_ == FILTRO_AEROPORTI && t == Luogo::Tipo::aeroporto) ||
                                         (filtro_lista_ == FILTRO_CENTRALI && t == Luogo::Tipo::centrale)));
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

VoloProva::FaroInGuerra VoloProva::faro_in_guerra(int faro) const {
    // la prima sortita li trova accesi. Poi, a ogni sortita, ognuno a modo suo
    const Faro& f = fari_[static_cast<std::size_t>(faro)];
    if (!f.nemico || !stato_.guerra_aperta) return FaroInGuerra::acceso;
    std::uint64_t h = (static_cast<std::uint64_t>(stato_.sortite) * 0x9E3779B97F4A7C15ull) ^ ((static_cast<std::uint64_t>(faro) + 1) * 0xC2B2AE3D27D4EB4Full);
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
    h ^= h >> 27;
    const double u = static_cast<double>(h & 0xFFFFFF) / 16777215.0;
    return u < guerra_p_spento_ ? FaroInGuerra::spento : u < guerra_p_spento_ + guerra_p_falso_ ? FaroInGuerra::falso : FaroInGuerra::acceso;
}

double VoloProva::scarto_falso(int faro) const {
    if (faro_in_guerra(faro) != FaroInGuerra::falso) return 0.0;
    std::uint64_t h = (static_cast<std::uint64_t>(stato_.sortite) * 0xC2B2AE3D27D4EB4Full) ^ ((static_cast<std::uint64_t>(faro) + 7) * 0x9E3779B97F4A7C15ull);
    h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
    const double u = static_cast<double>((h >> 8) & 0xFFFF) / 65535.0;
    return ((h & 1u) ? 1.0 : -1.0) * (guerra_falso_min_ + (guerra_falso_max_ - guerra_falso_min_) * u);
}

bool VoloProva::faro_vivo(int faro) const {
    if (faro_in_guerra(faro) == FaroInGuerra::spento) return false;
    const Faro& f = fari_[static_cast<std::size_t>(faro)];
    if (f.luogo < 0) return true;
    const auto& pr = luoghi_->proprieta();
    for (std::size_t k = 0; k < luoghi_vivi_.size(); ++k)
        if (luoghi_vivi_[k].relitto && pr[static_cast<std::size_t>(luoghi_origine_[k])].luogo == f.luogo && pr[static_cast<std::size_t>(luoghi_origine_[k])].modello == "torre_controllo") return false;
    return true;
}

int VoloProva::faro_ark() const {
    // su una frequenza sola possono stare più trasmettitori: risponde il più vicino
    const auto& s = aereo_.stato();
    int chi = -1;
    double meglio = 1e18;
    for (int i = 0; i < static_cast<int>(fari_.size()); ++i) {
        const Faro& f = fari_[static_cast<std::size_t>(i)];
        if (f.khz != ark_khz_ || !faro_vivo(i)) continue;
        const double d = std::hypot(f.x - s.x, f.y - s.y);
        if (d < meglio) meglio = d, chi = i;
    }
    return chi;
}

int VoloProva::faro_rsbn() const {
    for (int i = 0; i < static_cast<int>(fari_.size()); ++i)
        if (fari_[static_cast<std::size_t>(i)].rsbn == rsbn_canale_ && faro_vivo(i)) return i;
    return -1;
}

bool VoloProva::tono_morse() const {
    if (!nav_radio_ || pagina_[0] != NAV || !avionica_.funziona(Avionica::mfd_sinistro)) return false;
    const int f = faro_ark();
    return ark_rilevamento(f, false) && morse::suona(fari_[static_cast<std::size_t>(f)].id, static_cast<double>(passi_) / 60.0);
}

bool VoloProva::rsbn_riceve(int faro) const {
    if (faro < 0 || !avionica_.funziona(Avionica::rsbn)) return false;
    const Faro& f = fari_[static_cast<std::size_t>(faro)];
    const auto& s = aereo_.stato();
    return std::hypot(f.x - s.x, f.y - s.y) <= avionica_.dati().rsbn_portata_m && Radar::linea_di_vista(terreno_, f.x, f.y, f.z, s.x, s.y, s.z);
}

std::optional<double> VoloProva::ark_rilevamento(int faro, bool con_errore) const {
    // l'onda media gira attorno ai monti: conta solo la portata. L'ago sbaglia di poco, e lentamente, col tempo e col faro
    if (faro < 0 || !avionica_.funziona(Avionica::ark)) return std::nullopt;
    const Faro& f = fari_[static_cast<std::size_t>(faro)];
    const auto& s = aereo_.stato();
    if (std::hypot(f.x - s.x, f.y - s.y) > f.portata_m) return std::nullopt;
    // dal faro verso l'aereo: così il FIX taglia due rette con la stessa formula. Sull'ago si legge il contrario
    double r = std::atan2(s.x - f.x, s.y - f.y) / G;
    r += scarto_falso(faro);   // il ripetitore sposta l'ago, e dal pilota non si vede
    if (con_errore) r += avionica_.dati().ark_errore_gradi * std::sin(static_cast<double>(passi_) / 600.0 + faro);
    return std::fmod(r + 360.0, 360.0);
}

void VoloProva::fix_navigazione() {
    // Un punto noto (dossier 02 §6.6): il pilota dice «sono qui». Con la torretta su una voce della lista, la geometria è quella vera e l'errore è quello della lista;
    // altrimenti è il sorvolo del prossimo punto, e vale quanto l'occhio di chi preme. Corregge la posizione: la piattaforma, se deriva, continua a derivare
    if (avionica_.nav_persa()) {
        annota("FIX: INERZIALE MUTO");
        return;
    }
    if (!avionica_.funziona(Avionica::calcolatore)) {
        annota("FIX: CALCOLATORE GUASTO");
        return;
    }
    const auto& s = aereo_.stato();
    double ex = 0.0, ey = 0.0;
    std::string con;
    const auto& lista = lista_bersagli();
    // l'errore delle radio: deterministico, dal passo in cui si preme
    const auto scarto = [&](std::uint64_t quale) {
        std::uint64_t h = (static_cast<std::uint64_t>(passi_) * 0x9E3779B97F4A7C15ull) ^ (quale * 0xC2B2AE3D27D4EB4Full);
        h = (h ^ (h >> 30)) * 0xBF58476D1CE4E5B9ull;
        h ^= h >> 27;
        return static_cast<double>(h & 0xFFFF) / 65535.0 * 2.0 - 1.0;
    };
    const DatiAvionica& rad = avionica_.dati();
    if (fonte_fix_ == FIX_RSBN) {
        // azimut e distanza dal faro sintonizzato: errori piccoli, ma vuole la vista. L'aereo trasmette
        if (!avionica_.funziona(Avionica::rsbn)) {
            annota("FIX: RSBN MUTO");
            return;
        }
        const int chi = faro_rsbn();
        if (chi < 0) {
            annota("FIX: NESSUN FARO SUL CANALE " + std::to_string(rsbn_canale_));
            return;
        }
        if (!rsbn_riceve(chi)) {
            annota("FIX: FARO RSBN NON IN VISTA");
            return;
        }
        const Faro& f = fari_[static_cast<std::size_t>(chi)];
        const double az = std::atan2(s.x - f.x, s.y - f.y) + scarto(1) * rad.rsbn_errore_gradi * G, d = std::hypot(s.x - f.x, s.y - f.y) + scarto(2) * rad.rsbn_errore_m;
        ex = f.x + std::sin(az) * d - s.x, ey = f.y + std::cos(az) * d - s.y;
        con = "RSBN SU " + f.nome;
    } else if (fonte_fix_ == FIX_ARK) {
        // due rilevamenti, due pressioni, risintonizzando in mezzo. Passivo, e l'errore cresce con la distanza. Il primo si riporta col tratto fatto intanto
        if (!avionica_.funziona(Avionica::ark)) {
            annota("FIX: ARK MUTO");
            return;
        }
        const int chi = faro_ark();
        const auto r = ark_rilevamento(chi, false);
        if (!r) {
            annota("FIX: FARO ARK NON SI SENTE");
            return;
        }
        const double ora = static_cast<double>(passi_) / 60.0, misura = *r + scarto(3 + static_cast<std::uint64_t>(chi)) * rad.ark_errore_gradi;
        if (ark_primo_ && ora - ark_primo_->t > rad.ark_memoria_s) ark_primo_.reset();
        if (!ark_primo_ || ark_primo_->faro == chi) {
            ark_primo_ = PrimoArk{chi, misura, s.x, s.y, ora};
            annota("FIX ARK: PRIMO RILEVAMENTO, " + fari_[static_cast<std::size_t>(chi)].nome + ". ORA UN ALTRO FARO");
            return;
        }
        const double r1 = ark_primo_->ril * G, r2 = misura * G;
        if (std::abs(std::sin(r1 - r2)) < std::sin(rad.ark_angolo_min_gradi * G)) {
            annota("FIX ARK: I DUE FARI SI INCROCIANO TROPPO POCO");
            return;
        }
        const Faro& fa = fari_[static_cast<std::size_t>(ark_primo_->faro)];
        const Faro& fb = fari_[static_cast<std::size_t>(chi)];
        // la retta del primo faro, spostata del tratto fatto: dove taglia quella del secondo
        const double ax = fa.x + s.x - ark_primo_->x, ay = fa.y + s.y - ark_primo_->y;
        const double ux = std::sin(r1), uy = std::cos(r1), vx = std::sin(r2), vy = std::cos(r2), den = ux * vy - uy * vx;
        const double q = ((fb.x - ax) * vy - (fb.y - ay) * vx) / den;
        ex = ax + ux * q - s.x, ey = ay + uy * q - s.y;
        con = "ARK SU " + fa.nome + " E " + fb.nome;
        ark_primo_.reset();
    } else
    if (punto_ && torretta_fuori() && bersaglio_scelto_ >= 0 && bersaglio_scelto_ < static_cast<int>(lista.size()) && !lista[static_cast<std::size_t>(bersaglio_scelto_)].segnato &&
        !lista[static_cast<std::size_t>(bersaglio_scelto_)].colonna) {
        const auto& b = lista[static_cast<std::size_t>(bersaglio_scelto_)];
        ex = b.x + b.err_x - (*punto_)[0], ey = b.y + b.err_y - (*punto_)[1];
        con = "SU " + b.nome;
    } else if (prossimo_ < static_cast<int>(rotta_.size())) {
        const Punto& p = rotta_[static_cast<std::size_t>(prossimo_)];
        ex = p.x - s.x, ey = p.y - s.y;
        con = "SORVOLO DI " + p.nome;
    } else {
        annota("FIX: NESSUN PUNTO");
        return;
    }
    const double cambia = std::hypot(ex - avionica_.errore_nav_x(), ey - avionica_.errore_nav_y());
    if (cambia > avionica_.correzione_max_m()) {
        annota("FIX RIFIUTATO: " + numero(cambia / 1000.0, 1) + " KM SONO TROPPI");
        return;
    }
    avionica_.correggi(ex, ey);
    ++fix_fatti_;
    annota("FIX " + con + ": CORRETTA DI " + numero(cambia, 0) + " M");
}

void VoloProva::asservi_a_scelto() {
    if (!avionica_.funziona(Avionica::calcolatore)) {
        annota("ASSERVIMENTO: CALCOLATORE GUASTO");
        return;
    }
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

double VoloProva::portata_riconosce(double dimensione_m, double x, double y, double z) const {
    // TV: 6 km per il carro al campo stretto, e meno con poca luce. BL: i moltiplicatori del dossier 07 §5.4 sul suo campo stretto, così con mezza Luna un carro a 3–4 km (§7.2).
    // IR: i criteri di Johnson, 4 cicli sui suoi 64 punti (concept 02 §6): un carro si scopre a 2–3 km e si riconosce sotto il chilometro
    const double lux = lux_a(x, y, z);
    double portata = 0.0;
    const double VISTA = std::min(VISIBILITA_MAX_M, meteo_ora_.visibilita_m);
    if (canale_ == Canale::ir) {
        portata = dimensione_m * pl_.ir_righe / (2.0 * 4.0 * pl_.ir_campo_v * G) * fattore_canale_a(lux);
    } else if (canale_ == Canale::tv) {
        portata = CARRO_RICONOSCIUTO_M * dimensione_m / CARRO_M / campo_vista() * fattore_canale_a(lux);
    } else if (fattore_canale_a(lux) > 0.0) {
        const double l = std::log10(std::max(lux, 1e-6));
        const double m = l >= std::log10(pl_.bl_pieno) ? pl_.bl_portata_chiaro
                         : l >= -2.7 ? pl_.bl_portata_stelle + (pl_.bl_portata_chiaro - pl_.bl_portata_stelle) * (l + 2.7) / (std::log10(pl_.bl_pieno) + 2.7)
                                     : pl_.bl_portata_buio + (pl_.bl_portata_stelle - pl_.bl_portata_buio) * std::clamp((l + 3.7) / 1.0, 0.0, 1.0);
        portata = CARRO_RICONOSCIUTO_M * dimensione_m / CARRO_M * m * pl_.bl_stretto / campo_vista();
    }
    // il termico vede oltre la foschia, non oltre la pioggia e le nubi
    return std::min(portata, canale_ == Canale::ir ? VISIBILITA_MAX_M : VISTA);
}

void VoloProva::aggiorna_identificazione() {
    // solo il punto dà un nome: l'area tiene il terreno e di che cosa ci sia sopra non sa niente. Così chi non ha trovato l'oggetto non ha il nome
    if (!punto_ || insegue_ != Insegue::punto || !oggetto_) {
        identificazione_ = Identificazione{};
        if (punto_ && insegue_ == Insegue::area) identificazione_.stato = Identificazione::Stato::terreno;
        return;
    }
    if (identificazione_.stato == Identificazione::Stato::identificato) return;   // quel che si è visto, si è visto
    const auto& s = aereo_.stato();
    // un mezzo si riconosce per quello che è, non per dove dice la lista
    if (oggetto_->mezzo >= 0 && colonne_) {
        const auto& m = colonne_->mezzi()[static_cast<std::size_t>(oggetto_->mezzo)];
        const double d = std::sqrt((s.x - oggetto_->x) * (s.x - oggetto_->x) + (s.y - oggetto_->y) * (s.y - oggetto_->y) + (s.z - oggetto_->z) * (s.z - oggetto_->z));
        // i criteri di Johnson del carro: 3,5 m di lato, non tutta la lunghezza
        const double portata_m = portata_riconosce(3.5, oggetto_->x, oggetto_->y, oggetto_->z);
        if (d > portata_m || mascherata() || nube_mira_) {
            identificazione_.stato = Identificazione::Stato::lontano;
            return;
        }
        identificazione_.stato = Identificazione::Stato::identificato;
        identificazione_.nome = m.nome;
        // 1.3.0 (regola fascicolo_107): con l'assistenza «nome automatico» spenta il registro dice la classe, non il nome (C8). Lo stato è lo stesso
        std::string scritta = nome_automatico() ? "ID " + m.nome : "RICONOSCIUTO: " + classe_inseguita();
        for (auto& ch : scritta) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        annota(scritta);
        return;
    }
    const auto& lista = lista_bersagli();
    int chi = -1;
    double meglio = 1e18;
    for (int i = 0; i < static_cast<int>(lista.size()); ++i) {
        const auto& b = lista[static_cast<std::size_t>(i)];
        if (b.segnato || b.colonna) continue;
        const double d = std::hypot(b.x - oggetto_->x, b.y - oggetto_->y);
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
    const double dist = std::sqrt((s.x - oggetto_->x) * (s.x - oggetto_->x) + (s.y - oggetto_->y) * (s.y - oggetto_->y) + (s.z - oggetto_->z) * (s.z - oggetto_->z));
    const double portata = portata_riconosce(b.dimensione_m, oggetto_->x, oggetto_->y, oggetto_->z);
    identificazione_.voce = chi;
    if (dist > portata || mascherata() || nube_mira_) {
        identificazione_.stato = Identificazione::Stato::lontano;
        return;
    }
    identificazione_.stato = Identificazione::Stato::identificato;
    std::string nome = nome_automatico() ? "ID " + b.nome : "RICONOSCIUTO: " + classe_inseguita();   // 1.3.0: spenta l'assistenza, la classe
    for (auto& ch : nome) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
    annota(nome);
}

// STIME, da dossier 02 §1.2 per il solo contrasto minimo 0,2: la finestra è un decimo del campo, l'oggetto vuole 6 righe su 400 per essere tenuto, gli 8 s di memoria sono del concept 02 §3
namespace {
constexpr double CONTRASTO_MIN = 0.2, CONTRASTO_PERSO = 0.14, RIGHE_TV = 400.0, RIGHE_MIN = 6.0, MEMORIA_S = 8.0, TRAMA_MIN = 0.1, DERIVA_RAD_S = 5e-4;
}

double VoloProva::finestra_m(double dist) const { return 0.1 * dist * campo_vista() * G; }

double VoloProva::temperatura_suolo(int classe) const { return termica_ora_.suolo[static_cast<std::size_t>(std::clamp(classe, 0, 7))]; }

double VoloProva::contrasto_termico(double x, double y, double dist, int mezzo) const {
    // Il termico: la differenza fra l'oggetto e il suolo sotto, quanta ne passa per l'aria. Un kelvin è il minimo che tiene, 5 K il contrasto pieno. Il crossover viene da qui: due curve che si incrociano
    using MT = ModelloTermico;
    double t = termico_.temperatura(MT::cemento, cielo_ora_) + 3.0;
    if (mezzo >= 0 && colonne_) {
        const auto& m = colonne_->mezzi()[static_cast<std::size_t>(mezzo)];
        t = termico_.temperatura(MT::corazza, cielo_ora_) + (m.distrutto ? 10.0 : 40.0);
    } else if (difesa_) {
        for (const Istanza& i : difesa_->istanze())
            if (std::hypot(i.x - x, i.y - y) < 3.0) t = termico_.temperatura(MT::lamiera, cielo_ora_) + caldo_del_sito(i);
    }
    return contrasto_termico_t(x, y, dist, t);
}

// 1.1.0: il conto di contrasto_termico con la temperatura dell'oggetto già data (le esche fredde e i mezzi fermi del mondo, per il ФКП). Gli stessi conti
double VoloProva::contrasto_termico_t(double x, double y, double dist, double t) const {
    const double lato = terreno_.lato(), xo = terreno_.x(0) - lato / 2.0, yn = terreno_.y(0) + lato / 2.0;
    const int c = std::clamp(static_cast<int>((x - xo) / lato), 0, terreno_.colonne() - 1), r = std::clamp(static_cast<int>((yn - y) / lato), 0, terreno_.righe() - 1);
    const double dt = std::abs(t - temperatura_suolo(static_cast<int>(terreno_.suolo_cella(c, r))));
    if (!meteo_ora_.strati.empty()) {
        const auto& q = aereo_.stato();
        if (nube_fra(q.x, q.y, q.z - 2.0, x, y, terreno_.quota(x, y))) return 0.0;
    }
    return std::min(dt / pl_.ir_pieno_k, 1.0) * fattore_canale() * std::exp(-termica_ora_.beta_m * dist);
}

double VoloProva::contrasto_a(double x, double y, double dist, bool su_strada) const {
    // il contrasto dell'oggetto sul suo sfondo (STIMA) e quel che ne lascia la foschia, secondo Koschmieder (concept 02 §6). Su una strada lo sfondo è la strada, non il suolo attorno
    const double qx = x, qy = y, qz = terreno_.quota(x, y);
    double fc = fattore_canale_a(lux_a(qx, qy, qz));
    // un bengala nel campo della bassa luminosità satura: attorno a lui non si tiene niente
    if (canale_ == Canale::bl && !bengala_.empty()) {
        const auto& s = aereo_.stato();
        const V3 mira{x - s.x, y - s.y, qz - s.z};
        for (const Bengala& b : bengala_) {
            const V3 verso{b.x - s.x, b.y - s.y, b.z - s.z};
            if (prizrak::punto(verso, mira) > std::cos(campo_vista() * 0.5 * G) * norma(verso) * norma(mira)) fc *= 0.3;
        }
    }
    const double vista = std::min(VISIBILITA_MAX_M, meteo_ora_.visibilita_m);
    if (!meteo_ora_.strati.empty()) {
        const auto& q = aereo_.stato();
        if (nube_fra(q.x, q.y, q.z - 2.0, x, y, qz)) return 0.0;
    }
    return contrasto_fondo(x, y, su_strada) * fc * std::exp(-3.912 * dist / vista);
}

double VoloProva::contrasto_fondo(double x, double y, bool su_strada) const {
    // il contrasto di un oggetto sul suo fondo, senza luce né foschia (STIMA): sulla strada la strada, altrimenti il suolo della cella
    if (su_strada) return 0.5;
    const double lato = terreno_.lato(), xo = terreno_.x(0) - lato / 2.0, yn = terreno_.y(0) + lato / 2.0;
    const int c = std::clamp(static_cast<int>((x - xo) / lato), 0, terreno_.colonne() - 1), r = std::clamp(static_cast<int>((yn - y) / lato), 0, terreno_.righe() - 1);
    double c0 = 0.5;
    switch (terreno_.suolo_cella(c, r)) {
        case Suolo::prati: c0 = 0.6; break;
        case Suolo::latifoglie: c0 = 0.3; break;
        case Suolo::conifere: c0 = 0.25; break;
        case Suolo::abitato: case Suolo::industria: c0 = 0.25; break;
        case Suolo::acqua: c0 = 0.7; break;
        case Suolo::roccia: c0 = 0.4; break;
        default: break;
    }
    return c0;
}

double VoloProva::trama_a(double x, double y, double raggio) const {
    // quanto è vario il terreno: la correlazione vuole qualcosa da tenere. 0 un prato piatto, 1 molto vario
    const double lato = terreno_.lato(), xo = terreno_.x(0) - lato / 2.0, yn = terreno_.y(0) + lato / 2.0;
    int conta[8] = {};
    double qmin = 1e9, qmax = -1e9;
    for (int j = -2; j <= 2; ++j)
        for (int i = -2; i <= 2; ++i) {
            const double px = x + i * raggio / 2.0, py = y + j * raggio / 2.0;
            const int c = std::clamp(static_cast<int>((px - xo) / lato), 0, terreno_.colonne() - 1), r = std::clamp(static_cast<int>((yn - py) / lato), 0, terreno_.righe() - 1);
            ++conta[std::clamp(static_cast<int>(terreno_.suolo_cella(c, r)), 0, 7)];
            const double q = terreno_.quota(px, py);
            qmin = std::min(qmin, q), qmax = std::max(qmax, q);
        }
    const int dominante = *std::max_element(conta, conta + 8);
    return (1.0 - dominante / 25.0) + std::clamp((qmax - qmin) / std::max(raggio, 1.0), 0.0, 1.0);
}

void VoloProva::prova_punto() {
    if (!punto_) return;
    const auto& s = aereo_.stato();
    const auto& p = *punto_;
    const double dist = std::sqrt((s.x - p[0]) * (s.x - p[0]) + (s.y - p[1]) * (s.y - p[1]) + (s.z - p[2]) * (s.z - p[2]));
    const double finestra = finestra_m(dist);
    // l'oggetto vero più vicino, dentro la finestra: niente lista, qui si guarda l'immagine
    double meglio = 1e18, ox = 0, oy = 0, oz = 0, dim = 0;
    int mezzo = -1;
    const auto guarda = [&](const std::vector<Istanza>& istanze, bool sono_mezzi) {
        for (std::size_t k = 0; k < istanze.size(); ++k) {
            const Istanza& i = istanze[k];
            const double d = std::hypot(i.x - p[0], i.y - p[1]);
            if (d >= finestra || d >= meglio || !i.modello || i.modello->nome.find("pista") != std::string::npos) continue;
            float rmax = 0.0f;
            for (std::size_t q = 0; q + 2 < i.modello->vertici.size(); q += 3) rmax = std::max(rmax, std::hypot(i.modello->vertici[q], i.modello->vertici[q + 1]));
            meglio = d, ox = i.x, oy = i.y, oz = i.z, dim = 2.0 * rmax, mezzo = sono_mezzi ? static_cast<int>(k) : -1;
        }
    };
    if (difesa_) guarda(difesa_->istanze(), false);
    guarda(istanze_luoghi(), false);
    if (colonne_) guarda(colonne_->istanze(), true);
    if (meglio >= 1e18) {
        annota("PUNTO: NIENTE NELLA FINESTRA");
        return;
    }
    // nel termico un punto caldo si tiene con meno righe: non serve la forma (STIMA)
    if (canale_ir() ? dim / (dist * pl_.ir_campo_v * G) * pl_.ir_righe < pl_.ir_righe_min : dim / (dist * campo_vista() * G) * RIGHE_TV < RIGHE_MIN) {
        annota("PUNTO: TROPPO PICCOLO, STRINGI IL CAMPO");
        return;
    }
    if ((canale_ir() ? contrasto_termico(ox, oy, dist, mezzo) : contrasto_a(ox, oy, dist, mezzo >= 0)) < CONTRASTO_MIN) {
        annota("PUNTO: CONTRASTO BASSO");
        return;
    }
    punto_ = {ox, oy, oz};
    oggetto_ = OggettoInseguito{ox, oy, oz, dim, mezzo};
    insegue_ = Insegue::punto;
    deriva_m_s_ = 0.0;
    annota("INSEGUIMENTO PUNTO");
    aggiorna_identificazione();
}

void VoloProva::corregge_punto() {
    if (!punto_) return;
    const auto& s = aereo_.stato();
    const auto nuovo = punto_a_terra({s.x, s.y, s.z - 2.0}, aereo_.verso_mondo(verso_torretta(torretta_.az_obiettivo(), torretta_.el_obiettivo())));
    if (!nuovo) return;
    if (insegue_ == Insegue::punto && oggetto_) {
        // nella finestra si affina; uscendone l'oggetto si lascia, e si resta sul terreno
        const double dist = std::sqrt((s.x - oggetto_->x) * (s.x - oggetto_->x) + (s.y - oggetto_->y) * (s.y - oggetto_->y) + (s.z - oggetto_->z) * (s.z - oggetto_->z));
        if (std::hypot((*nuovo)[0] - oggetto_->x, (*nuovo)[1] - oggetto_->y) > finestra_m(dist)) {
            insegue_ = Insegue::area;
            oggetto_.reset();
            identificazione_ = Identificazione{};
            annota("INSEGUIMENTO AREA");
        }
    }
    punto_ = nuovo;
}

void VoloProva::aggiorna_inseguimento(double dt) {
    if (!punto_) {
        memoria_s_ = deriva_m_s_ = 0.0;
        return;
    }
    // vista persa, dalle baie o al limite del brandeggio: memoria, poi si torna dove l'inerziale crede che sia, da riagganciare
    if (mascherata() || torretta_.al_limite() || nube_mira_) {
        memoria_s_ += dt;
        if (memoria_s_ > MEMORIA_S && !banco_fermo_) {
            asservito_ = punto_;
            punto_.reset();
            oggetto_.reset();
            memoria_s_ = deriva_m_s_ = 0.0;
            identificazione_ = Identificazione{};
            annota("MEMORIA FINITA: RIAGGANCIA");
        }
        return;
    }
    memoria_s_ = 0.0;
    // il punto segue il mezzo: è questo che l'area non sa fare
    if (insegue_ == Insegue::punto && oggetto_ && oggetto_->mezzo >= 0 && colonne_) {
        const Istanza& i = colonne_->istanze()[static_cast<std::size_t>(oggetto_->mezzo)];
        oggetto_->x = i.x, oggetto_->y = i.y, oggetto_->z = i.z;
        punto_ = {i.x, i.y, i.z};
    }
    const auto& s = aereo_.stato();
    const double dist = std::sqrt((s.x - (*punto_)[0]) * (s.x - (*punto_)[0]) + (s.y - (*punto_)[1]) * (s.y - (*punto_)[1]) + (s.z - (*punto_)[2]) * (s.z - (*punto_)[2]));
    // i controlli una volta al secondo: costano, e il mondo non cambia così in fretta
    if (passi_ % 60 == 0) {
        if (insegue_ == Insegue::punto && oggetto_ && (canale_ir() ? contrasto_termico(oggetto_->x, oggetto_->y, dist, oggetto_->mezzo) : contrasto_a(oggetto_->x, oggetto_->y, dist, oggetto_->mezzo >= 0)) < CONTRASTO_PERSO) {
            insegue_ = Insegue::area;
            oggetto_.reset();
            identificazione_ = Identificazione{};
            annota("PUNTO PERSO: CONTRASTO BASSO");
        }
        deriva_m_s_ = 0.0;
        if (insegue_ == Insegue::area) {
            const double trama = trama_a((*punto_)[0], (*punto_)[1], std::max(2.5 * finestra_m(dist), 2.0 * terreno_.lato()));
            if (trama < TRAMA_MIN) deriva_m_s_ = (1.0 - trama / TRAMA_MIN) * DERIVA_RAD_S * dist;
            // il verso cambia col punto, non da un passo all'altro: deterministico
            deriva_rotta_ = std::fmod(std::abs((*punto_)[0] * 0.013 + (*punto_)[1] * 0.007), 2.0 * std::numbers::pi);
        }
    }
    if (deriva_m_s_ > 0.0) {
        (*punto_)[0] += std::sin(deriva_rotta_) * deriva_m_s_ * dt;
        (*punto_)[1] += std::cos(deriva_rotta_) * deriva_m_s_ * dt;
        (*punto_)[2] = terreno_.quota((*punto_)[0], (*punto_)[1]);
    }
}

void VoloProva::segna_punto() {
    const auto& s = aereo_.stato();
    const auto dove = punto_ ? punto_ : torretta_fuori() ? punto_a_terra({s.x, s.y, s.z - 2.0}, aereo_.verso_mondo(verso_torretta(torretta_.az(), torretta_.el()))) : std::optional<std::array<double, 3>>{};
    if (!dove) {
        annota("SEGNA: LA LINEA DI MIRA NON TOCCA TERRA");
        return;
    }
    Annotazione a;
    a.genere = Annotazione::Genere::punto, a.x = (*dove)[0], a.y = (*dove)[1];
    for (a.numero = 1; std::any_of(annotazioni_.begin(), annotazioni_.end(), [&](const Annotazione& q) { return q.numero == a.numero; }); ++a.numero) {
    }
    annotazioni_.push_back(a);
    lista_pronta_ = false;
    annota("SEGNATO S" + std::to_string(a.numero));
}

std::string VoloProva::testo_identificazione() const {
    // 1.3.0 (regola fascicolo_107, decisione C8): l'assistenza «nome automatico» spenta. La torretta e l'HUD dicono soltanto ciò che la fisica
    // permette: entro la portata di riconoscimento la classe del pezzo (dalla sua forma, con la tabella del ФКП), oltre «RILEVATO»; il tipo lo dice
    // la dichiarazione del pilota sulla pagina FASC. Accesa, come prima
    if (!nome_automatico()) {
        switch (identificazione_.stato) {
            case Identificazione::Stato::identificato: return classe_inseguita();
            case Identificazione::Stato::lontano: return "RILEVATO";
            case Identificazione::Stato::terreno: return insegue() == Insegue::punto ? "RILEVATO" : "SOLO TERRENO";
            default: return "";
        }
    }
    switch (identificazione_.stato) {
        case Identificazione::Stato::identificato:
            if (!identificazione_.nome.empty()) return identificazione_.nome;
            return lista_bersagli()[static_cast<std::size_t>(identificazione_.voce)].nome;
        case Identificazione::Stato::lontano: return "NON IDENTIFICATO";
        case Identificazione::Stato::terreno: return insegue() == Insegue::punto ? "SENZA NOME" : "SOLO TERRENO";
        default: return "";
    }
}

std::string VoloProva::stato_torretta() const {
    if (mascherata()) return "MASCHERATA";
    if (nube_mira_) return "NUBE";
    if (torretta_.al_limite()) return "LIMITE";
    if (punto_) return memoria_s_ > 0.0 ? "MEMORIA" : insegue_ == Insegue::punto ? "PUNTO" : deriva_m_s_ > 0.0 ? "DERIVA" : "AREA";
    if (asservito_) return "ASSERV";
    return "LIBERA";
}

void VoloProva::pagina_bersagli() {
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    const auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al); };
    t.riempi(static_cast<std::uint8_t>(C));
    static const char* FILTRI[FILTRI_N] = {"TUTTI", "SAM", "RADAR", "BASI", "AEROPORTI", "CENTRALI", "COLONNE", "SEGNATI"};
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
        scrivi(124, 69, b.segnato ? "TUO" : "ERR " + numero(std::hypot(b.err_x, b.err_y) >= 0.0 ? errore_m(b.conf) : 0.0, 0) + " M", 5, Allinea::destra);
    }
}

void VoloProva::pagina_foto() {
    // la foto d'archivio della voce scelta: dall'alto e di sbieco, come quella del briefing, sul sito vero. Si fa una volta sola per voce
    Tela& t = pagina_tela_;
    const int C = blocco::AMBRA;
    const auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) { fosforo_.disegna(t, x, y, s, static_cast<std::uint8_t>(C + g), al); };
    t.riempi(static_cast<std::uint8_t>(C));
    const auto& lista = lista_bersagli();
    constexpr int W = 128, H = 66;
    if (bersaglio_scelto_ < 0 || bersaglio_scelto_ >= static_cast<int>(lista.size())) {
        scrivi(64, 48, "NESSUN BERSAGLIO", 5, Allinea::centro);
        return;
    }
    const auto& b = lista[static_cast<std::size_t>(bersaglio_scelto_)];
    // una foto c'è solo di ciò che ha un sito noto: di un reparto noto per la sua città, no
    const auto vicino = [&](const std::vector<Istanza>& v) { return std::any_of(v.begin(), v.end(), [&](const Istanza& i) { return std::hypot(i.x - b.x, i.y - b.y) <= b.raggio_m; }); };
    const bool c_e = vicino(istanze_luoghi()) || (difesa_ && vicino(difesa_->istanze()));
    if (!c_e || b.segnato || b.colonna) {
        scrivi(64, 24, "NESSUNA FOTO", 5, Allinea::centro);
        scrivi(64, 36, b.segnato ? "PUNTO TUO" : b.colonna ? "IN MARCIA" : "SITO NON NOTO", 4, Allinea::centro);
    } else {
        if (foto_voce_ != bersaglio_scelto_) {
            foto_voce_ = bersaglio_scelto_;
            Tela foto;
            const double alto = std::clamp(b.raggio_m * 3.0, 300.0, 3000.0), z = terreno_.quota(b.x, b.y);
            fotografia(foto, {0, 0, W, H}, {b.x - 0.55 * alto, b.y - 0.65 * alto, z + alto}, {b.x, b.y, z}, 28.0);
            foto_pix_.resize(static_cast<std::size_t>(W) * H);
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x) {
                    const double q = std::clamp((luminanza_[foto.at(x, y)] - 0.08) / 0.85, 0.0, 1.0) * 7.0;
                    int g = static_cast<int>(q);
                    if ((q - g) * 16.0 > BAYER4[y & 3][x & 3]) ++g;
                    foto_pix_[static_cast<std::size_t>(y) * W + x] = static_cast<std::uint8_t>(C + std::min(g, 7));
                }
        }
        for (int y = 0; y < H; ++y) std::copy_n(foto_pix_.begin() + static_cast<std::ptrdiff_t>(y) * W, W, t.riga(y) + 0);
    }
    std::string nome = b.nome.substr(0, 20);
    for (auto& ch : nome) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
    scrivi(2, 68, nome, 7);
    scrivi(2, 78, "ARCHIVIO, CONF " + b.conf, 5);
}

}  // namespace prizrak
