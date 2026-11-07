#include "radio.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <limits>
#include <numbers>
#include <stdexcept>
#include <utility>

#include "nucleo/terreno.hpp"
#include "quadro_radar.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {

constexpr double FT = 0.3048, NM = 1852.0, G = std::numbers::pi / 180.0, NIENTE = std::numeric_limits<double>::quiet_NaN();
constexpr double RAGGIO_EFFICACE = 8.495e6;      // 4/3 del raggio: è il 4,12 × (√h1 + √h2) del dossier 23 §5.2
constexpr double PAROLE_S = 2.5;                 // 2–3 parole al secondo, §5.8
constexpr double ANTICIPO_S = 300.0;             // l'autorizzazione di rotta viene prima di muoversi
constexpr double TERMINALE_M = 90000.0;          // dove comanda l'avvicinamento: STIMA
constexpr double LASCIA_PARTENZE_Z = 3000.0, LASCIA_PARTENZE_M = 60000.0;
constexpr double P_RIPORTO = 0.35;               // STIMA: in copertura radar molti non lo dicono più
constexpr double FINESTRA_S = 5.0;               // una pietra miliare più vecchia di così non si dice più: il volo era già oltre
constexpr double RICORDA_S = 60.0;
constexpr double PERDITA_COPERTO_DB = 40.0;      // STIMA: a tutto il tratto coperto
// §5.9, USA 1993–2006: un'approssimazione per la Germania del 1986
constexpr double P_NESSUNA = 0.03, P_RIPETA = 0.014, P_RIPETA_LUNGA = 0.038, P_NOMINATIVO = 0.008, P_NOMINATIVO_CORRETTO = 0.39, P_CORRETTO = 0.89;
constexpr double ERRORI_EST = 2.5;               // STIMA: ×2–3 per i piloti dell'Est in inglese
constexpr double P_DOPPIA = 0.8, P_DOPPIA_PUNTA = 1.0, DOPPIA_ENTRO_S = 10.0;   // due che stanno per parlare insieme: tarata perché le doppie siano 1–3%, in punta 5–8% (STIMA, §5.9)
constexpr double OCCUPATO = 0.35;

// le pietre miliari di ogni volo
enum : int { M_AVVIO, M_RULLA_META, M_VELOCITA, M_GUASTO, M_ROTTA, M_RULLA, M_TORRE_P, M_ALLINEA, M_DECOLLO, M_PARTENZE, M_UCCELLO, M_DISCESA, M_PILA, M_ESCE, M_ILS, M_TORRE_A, M_ATTERRA, M_LIBERA, M_PARK, M_TORRE_1, M_ATTERRA_1, M_GO, M_DOPO_GO, M_EMERG, M_NEBBIA, M_PERSA_1, M_PERSA_2, M_TORNA, M_ARRIVATO };

double parole(const std::string& s) {
    double n = 0.0;
    bool dentro = false;
    for (std::size_t i = 0; i < s.size(); ++i) {
        const char c = s[i];
        if (c >= '0' && c <= '9') {
            n += 1.0;   // le cifre si leggono una per una
            dentro = false;
        } else if (c == ',' && i > 0 && i + 1 < s.size() && s[i - 1] >= '0' && s[i - 1] <= '9' && s[i + 1] >= '0' && s[i + 1] <= '9') {
            n += 1.0;   // «decimale»
        } else if (c == ' ' || c == ',' || c == '.') {
            dentro = false;
        } else if (!dentro) {
            n += 1.0;
            dentro = true;
        }
    }
    return n;
}

double durata_di(const std::string& s) { return std::max(parole(s) / PAROLE_S, 0.8) + 0.2; }

std::string prua_di(double gradi) {
    char b[8];
    std::snprintf(b, sizeof b, "%03d", static_cast<int>(std::lround(std::fmod(gradi + 720.0, 360.0))) % 360);
    return b;
}

std::string ore_di(double t) {
    const int s = static_cast<int>(std::fmod(t + 864000.0, 86400.0));
    char b[8];
    std::snprintf(b, sizeof b, "%02d%02d", s / 3600, (s / 60) % 60);
    return b;
}

std::string ore_quadrante(double prua, double dx, double dy) {
    const double rel = std::fmod(std::atan2(dx, dy) / G - prua + 720.0, 360.0);
    const int o = static_cast<int>(std::lround(rel / 30.0)) % 12;
    return std::to_string(o == 0 ? 12 : o);
}

std::string maiuscolo(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(s[i]);
        if (c >= 'a' && c <= 'z') s[i] = static_cast<char>(c - 32);
        else if (c == 0xC3 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) >= 0xA0) s[i + 1] = static_cast<char>(static_cast<unsigned char>(s[i + 1]) - 0x20);
    }
    return s;
}

// Un altro numero, con una cifra sbagliata: 41 volte su 100 è la frequenza (§5.9), e la frequenza è il numero che c'è più spesso
std::string sbaglia_cifra(std::string s, double u) {
    std::vector<std::size_t> cifre;
    for (std::size_t i = 0; i < s.size(); ++i)
        if (s[i] >= '0' && s[i] <= '9') cifre.push_back(i);
    if (cifre.empty()) return s;
    const std::size_t q = cifre[static_cast<std::size_t>(u * static_cast<double>(cifre.size())) % cifre.size()];
    s[q] = s[q] == '9' ? '8' : static_cast<char>(s[q] + 1);
    return s;
}

bool ha_cifre(const std::string& s) {
    return std::any_of(s.begin(), s.end(), [](char c) { return c >= '0' && c <= '9'; });
}

}  // namespace

std::string CanaleRadio::frequenza() const {
    char b[16];
    std::snprintf(b, sizeof b, "%d,%03d", khz / 1000, khz % 1000);
    std::string s = b;
    while (s.size() > 5 && s.back() == '0') s.pop_back();   // «131,0», «132,15»
    return s;
}

EtereRadio EtereRadio::carica(const std::string& file, const Terreno& terreno, const CalendarioAereo& calendario, std::uint64_t seme) {
    toml::table radice;
    try {
        radice = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    EtereRadio r;
    r.terreno_ = &terreno;
    r.calendario_ = &calendario;
    r.seme_ = seme;
    const auto antenne = [&](const toml::array* a, std::vector<AntennaRadio>& fuori) {
        if (!a) return;
        for (const auto& n : *a) {
            const auto* q = n.as_array();
            if (!q || q->size() != 3) throw std::runtime_error(file + ": antenne: servono lat, lon, quota");
            AntennaRadio k;
            terreno.metri((*q)[0].value_or(0.0), (*q)[1].value_or(0.0), k.x, k.y);
            k.z = (*q)[2].value_or(0.0);
            fuori.push_back(k);
        }
    };
    const std::size_t aeroporti = calendario.aeroporti().size();
    r.torre_.assign(aeroporti, -1), r.terra_.assign(aeroporti, -1), r.radar_.assign(aeroporti, -1), r.partenze_.assign(aeroporti, -1);
    if (const auto* a = radice["canale"].as_array())
        for (const auto& n : *a) {
            const auto& t = *n.as_table();
            CanaleRadio c;
            c.id = t["id"].value_or(std::string{});
            c.stazione = t["stazione"].value_or(std::string{});
            c.conf = t["conf"].value_or(std::string{});
            c.khz = t["khz"].value_or(0);
            const std::string g = t["genere"].value_or(std::string{"rotta"});
            c.genere = g == "radar" ? GenereCanale::radar : g == "partenze" ? GenereCanale::partenze : g == "torre" ? GenereCanale::torre : g == "terra" ? GenereCanale::terra : g == "atis" ? GenereCanale::atis : g == "info" ? GenereCanale::info : g == "base" ? GenereCanale::base : g == "gci" ? GenereCanale::gci : GenereCanale::rotta;
            c.scheda = t["scheda"].value_or(true);
            if (const auto l = t["lingua"].value<std::string>()) c.lingua_dato = *l == "de" ? 1 : *l == "ru" ? 2 : 0;
            if (c.scheda) ++r.preimpostati_;
            if (const auto b = t["base"].value<std::string>(); b && !calendario.basi().empty()) {
                c.base = calendario.indice_base(*b);
                const BaseMilitare& q = calendario.basi()[static_cast<std::size_t>(c.base)];
                c.antenne.push_back({q.x, q.y, q.z + 30.0});
            }
            c.est = t["est"].value_or(false);
            if (const auto* z = t["zona"].as_array(); z && z->size() == 4) {
                c.ha_zona = true;
                c.lat0 = (*z)[0].value_or(0.0), c.lon0 = (*z)[1].value_or(0.0), c.lat1 = (*z)[2].value_or(0.0), c.lon1 = (*z)[3].value_or(0.0);
                c.z0 = -1000.0, c.z1 = 1e6;
                if (const auto* q = t["quota_ft"].as_array(); q && q->size() == 2) c.z0 = (*q)[0].value_or(0.0) * FT, c.z1 = (*q)[1].value_or(0.0) * FT;
            }
            if (const auto* p = t["per"].as_array())
                for (const auto& q : *p) c.per.push_back(calendario.indice_aeroporto(q.value_or(std::string{})));
            antenne(t["antenne"].as_array(), c.antenne);
            const int k = static_cast<int>(r.canali_.size());
            if (const auto ap = t["aeroporto"].value<std::string>()) {
                c.aeroporto = calendario.indice_aeroporto(*ap);
                const AeroportoRete& q = calendario.aeroporti()[static_cast<std::size_t>(c.aeroporto)];
                c.antenne.push_back({q.x, q.y, q.z + 30.0});
                const std::size_t i = static_cast<std::size_t>(c.aeroporto);
                if (c.genere == GenereCanale::torre) r.torre_[i] = k;
                if (c.genere == GenereCanale::terra) r.terra_[i] = k;
                if (c.genere == GenereCanale::radar) r.radar_[i] = k;
                if (c.genere == GenereCanale::partenze) r.partenze_[i] = k;
            }
            if (c.genere == GenereCanale::atis) r.atis_.push_back(k);
            r.canali_.push_back(std::move(c));
        }
    CanaleRadio s;
    s.id = "SOCCORSO", s.stazione = "SOCCORSO", s.genere = GenereCanale::soccorso;
    s.khz = radice["soccorso_khz"].value_or(121500);
    antenne(radice["soccorso_antenne"].as_array(), s.antenne);
    r.canali_.push_back(std::move(s));
    r.code_.resize(r.canali_.size());
    return r;
}

double EtereRadio::caso(std::uint64_t a, std::uint64_t b) const {
    std::uint64_t z = (seme_ * 0x9E3779B97F4A7C15ull) ^ (a * 0xC2B2AE3D27D4EB4Full) ^ (b * 0x165667B19E3779F9ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

std::string EtereRadio::quota(double z) const {
    const double piedi = z / FT;
    if (piedi >= 6000.0) return "LIVELLO " + std::to_string(static_cast<int>(std::lround(piedi / 100.0)));
    return "QUOTA " + std::to_string(static_cast<int>(std::lround(piedi / 100.0)) * 100) + " PIEDI";
}

std::string EtereRadio::pista(int a) const {
    const int n = static_cast<int>(std::lround(calendario_->aeroporti()[static_cast<std::size_t>(a)].pista_deg / 10.0));
    char b[8];
    std::snprintf(b, sizeof b, "%02d", n == 0 ? 36 : n);
    return b;
}

std::string EtereRadio::qnh() const {
    // STIMA: il modello del tempo non ha la pressione. Dal cielo e dal vento: alta col sereno calmo, bassa col coperto ventoso. Vale per tutto il teatro, e chiunque lo legga trova lo stesso numero
    return "QNH " + std::to_string(static_cast<int>(std::lround(1013.0 + 14.0 * (0.5 - meteo_.copertura()) - 0.4 * (meteo_.vento_m_s - 4.0))));
}

std::string EtereRadio::vento() const {
    return "VENTO " + prua_di(meteo_.vento_da_gradi) + " GRADI " + std::to_string(static_cast<int>(std::lround(meteo_.vento_m_s / 0.5144))) + " NODI";
}

std::string EtereRadio::lettera_atis(double t) const {
    static const char* LETTERE[26] = {"ALFA", "BRAVO", "CHARLIE", "DELTA", "ECHO", "FOXTROT", "GOLF", "HOTEL", "INDIA", "JULIET", "KILO", "LIMA", "MIKE", "NOVEMBER", "OSCAR", "PAPA", "QUEBEC", "ROMEO", "SIERRA", "TANGO", "UNIFORM", "VICTOR", "WHISKEY", "XRAY", "YANKEE", "ZULU"};
    const int ora = static_cast<int>(std::floor(t / 3600.0));
    return LETTERE[((ora % 26) + 26) % 26];
}

std::string EtereRadio::aeroporto(int a) const { return maiuscolo(calendario_->aeroporti()[static_cast<std::size_t>(a)].nome); }

std::string EtereRadio::dove(double x, double y) const {
    const std::vector<PuntoNominato>& p = calendario_->punti_nominati();
    const PuntoNominato* m = nullptr;
    for (const PuntoNominato& k : p)
        if (!m || std::hypot(k.x - x, k.y - y) < std::hypot(m->x - x, m->y - y)) m = &k;
    if (!m) return "";
    static const char* VERSO[8] = {"A NORD", "A NORD-EST", "A EST", "A SUD-EST", "A SUD", "A SUD-OVEST", "A OVEST", "A NORD-OVEST"};
    const double r = std::fmod(std::atan2(x - m->x, y - m->y) / G + 360.0, 360.0);
    return std::to_string(static_cast<int>(std::lround(std::hypot(m->x - x, m->y - y) / 1000.0))) + " KM " + VERSO[static_cast<int>(std::lround(r / 45.0)) % 8] + " DI " + m->nome;
}

int EtereRadio::canale_id(const std::string& id) const {
    for (std::size_t k = 0; k < canali_.size(); ++k)
        if (canali_[k].id == id) return static_cast<int>(k);
    return -1;
}

void EtereRadio::parla(const std::string& canale, bool da_terra, double t, double x, double y, double z, const std::string& testo, EventoRadio evento, int priorita) {
    Messaggio m;
    m.da_terra = da_terra, m.canale = canale_id(canale), m.evento = evento, m.priorita = priorita, m.voluto = t, m.scade = t + 40.0, m.valore = NIENTE;
    m.x = x, m.y = y, m.z = z;
    m.testo = testo;
    metti(std::move(m));
}

// I militari in pace: chi ha una frequenza la usa, poco. Solo fatti del piano. Il Patto a poche parole e in metri, la NATO in piedi. Dossier 23 §3.3, §5.6, §5.7: la forma è [B]
void EtereRadio::militare_passo(int i, const VoloCalendario& v, double t) {
    StatoVolo& s = stati_[static_cast<std::size_t>(i)];
    const bool primo = !s.visto;
    s.visto = true;
    const std::string& n = v.nominativo;
    const PosaVolo p = v.posa(t);
    const auto dice = [&](int k, int bit, double tm, const std::string& pilota, const std::string& terra) {
        if (s.fatti.test(static_cast<std::size_t>(bit)) || t < tm) return;
        s.fatti.set(static_cast<std::size_t>(bit));
        if (primo || t - tm > FINESTRA_S) return;
        Messaggio m;
        m.canale = k, m.volo = i, m.evento = EventoRadio::base, m.priorita = 3, m.voluto = t, m.scade = t + 40.0, m.valore = NIENTE;
        m.testo = pilota;
        if (!terra.empty()) {
            Messaggio r;
            r.da_terra = true, r.canale = k, r.volo = i, r.evento = EventoRadio::base, r.priorita = 2, r.valore = NIENTE;
            r.testo = terra;
            m.seguito.push_back(std::move(r));
        }
        metti(std::move(m));
    };
    // chi ha un guasto lo dice sul soccorso, e il gregario gli sta dietro: si sente da lontano
    if (v.imprevisto == Imprevisto::rientro)
        dice(canale_soccorso(), 12, v.t_imprevisto, "PAN PAN, PAN PAN, " + n + ", GUASTO, RIENTRO A " + maiuscolo(calendario_->basi()[static_cast<std::size_t>(v.base)].nome) + (v.patto ? ", QUOTA " + std::to_string(static_cast<int>(std::lround(p.z / 100.0)) * 100) : ", " + quota(p.z)), "");
    // la torre di una base con un canale: decollo e atterraggio
    if (v.patto)
        for (std::size_t q = 0; q < canali_.size(); ++q)
            if (canali_[q].base == v.base && v.base >= 0) {
                const int k = static_cast<int>(q);
                const std::string st = canali_[q].stazione;
                dice(k, 0, v.t_partenza - 60.0, st + ", " + n + ", CHIEDO L'AVVIAMENTO", n + ", AVVIAMENTO AUTORIZZO");
                dice(k, 1, v.t_partenza + 2.0, n + ", PRONTO AL DECOLLO", n + ", DECOLLO AUTORIZZO");
                dice(k, 2, v.t_partenza + 60.0, n + ", DECOLLO FATTO, QUOTA " + std::to_string(static_cast<int>(std::lround(v.posa(v.t_partenza + 60.0).z / 10.0)) * 10), n + ", RICEVUTO, OPERI");
                dice(k, 3, v.t_arrivo - 90.0, n + ", RIENTRO, PRONTO ALL'ATTERRAGGIO", n + ", ATTERRAGGIO AUTORIZZO");
            }
    if (v.radio.empty() || !v.attivo(t)) return;
    // chi vola in aerovia parla con chi controlla il settore
    if (v.radio == "zona") {
        if (!p.a_terra && t > v.t_partenza + 90.0 && t < v.t_arrivo - 120.0) {
            const int nuovo = canale_zona(v, p.x, p.y, p.z);
            if (nuovo != s.canale) {
                if (primo) s.canale = nuovo;
                else passa_a(i, v, t, nuovo);
            }
        }
        return;
    }
    const int k = canale_id(v.radio);
    if (k < 0) return;
    const CanaleRadio& c = canali_[static_cast<std::size_t>(k)];
    if (v.patto) {
        const auto metri = [&](double z) { return std::to_string(static_cast<int>(std::lround(z / 100.0)) * 100); };
        dice(k, 4, v.t_partenza + 100.0, c.stazione + ", " + n + ", IN ZONA, QUOTA " + metri(p.z), n + ", RICEVUTO, OPERI");
        dice(k, 5, v.t_partenza + 0.5 * (v.t_arrivo - v.t_partenza), n + ", ROTTA " + prua_di(p.prua) + ", QUOTA " + metri(p.z), n + ", CAPITO");
        dice(k, 6, v.t_arrivo - 240.0, n + ", ESCO DALLA ZONA, RIENTRO", n + ", RIENTRI");
    } else {
        // Tango: l'esercizio si dice chiaro, Alpha è reale. §3.8
        dice(k, 4, v.t_partenza + 60.0, c.stazione + ", " + n + ", AIRBORNE, TANGO, ANGELS " + std::to_string(static_cast<int>(std::lround(p.z / FT / 1000.0))), n + ", " + c.stazione + ", TANGO SCRAMBLE, PROCEDA A LOW FLY SEVEN");
        dice(k, 5, v.t_arrivo - 300.0, c.stazione + ", " + n + ", TANGO FINITO, RIENTRO", n + ", RICEVUTO, BUON RIENTRO");
    }
}

int EtereRadio::canale_zona(const VoloCalendario& v, double x, double y, double z) const {
    double lat = 0, lon = 0;
    terreno_->gradi(x, y, lat, lon);
    const bool est = calendario_->a_est(x, y), privato = v.genere == GenereVolo::generale;
    for (std::size_t k = 0; k < canali_.size(); ++k) {
        const CanaleRadio& c = canali_[k];
        if (!c.ha_zona || c.est != est || lat < c.lat0 || lat > c.lat1 || lon < c.lon0 || lon > c.lon1 || z < c.z0 || z >= c.z1) continue;
        if ((c.genere == GenereCanale::info) != (privato && !est)) continue;
        if (!c.per.empty() && std::find(c.per.begin(), c.per.end(), v.a) == c.per.end() && std::find(c.per.begin(), c.per.end(), v.da) == c.per.end()) continue;
        return static_cast<int>(k);
    }
    return -1;
}

void EtereRadio::metti(Messaggio m) {
    if (m.canale < 0) return;
    code_[static_cast<std::size_t>(m.canale)].attesa.push_back(std::move(m));
}

EtereRadio::Arrivo EtereRadio::arrivo_di(const VoloCalendario& v) const {
    Arrivo a;
    const auto& p = v.punti;
    const std::size_t n = p.size();
    if (!v.atterra || n < 5 || v.terra_coda < 2) return a;
    const std::size_t fin = v.indice_finale();
    const double crociera = v.livello();
    std::size_t i = 0;
    while (i + 1 < n && !(std::abs(p[i].z - crociera) < 1.0 && p[i + 1].z < crociera - 1.0)) ++i;
    if (i + 1 >= n) return a;
    a.finale = p[fin].t;
    a.discesa = p[i].t;
    std::size_t j = i + 1;
    // fino al primo piano, o all'inizio del finale. Chi riattacca: la discesa finisce al primo finale
    while (j + 1 <= fin && p[j + 1].z < p[j].z - 1.0 && (v.t_riattacca <= 0.0 || p[j + 1].t < v.t_riattacca)) ++j;
    a.z_discesa = p[j].z;
    if (v.attesa_s > 0.0 && j + 1 <= fin && std::abs(p[j + 1].z - p[j].z) < 1.0) {
        a.pila_in = p[j].t;
        a.z_pila = p[j].z;
        std::size_t m = j;
        while (m + 1 <= fin && std::abs(p[m + 1].z - p[j].z) < 1.0) ++m;
        a.pila_out = p[m].t;
        std::size_t k = m;
        while (k + 1 <= fin && p[k + 1].z < p[k].z - 1.0) ++k;
        a.z_dopo_pila = p[k].z;
    }
    return a;
}

void EtereRadio::passa_a(int i, const VoloCalendario& v, double t, int verso, const std::string& parole_prima) {
    StatoVolo& s = stati_[static_cast<std::size_t>(i)];
    const int da = s.canale;
    if (da == verso) return;
    if (da >= 0) {
        Messaggio m;
        m.da_terra = true, m.canale = da, m.volo = i, m.evento = EventoRadio::cambio, m.priorita = 3, m.voluto = t, m.scade = t + 90.0;
        if (verso >= 0) {
            const CanaleRadio& q = canali_[static_cast<std::size_t>(verso)];
            m.testo = v.nominativo + ", CONTATTI " + q.stazione + " " + q.frequenza();
            m.elementi = {q.frequenza()};
            m.valore = q.khz;
        } else {
            m.testo = v.nominativo + ", FUORI DAL MIO SETTORE, BUONA GIORNATA";
            m.elementi = {"BUONA GIORNATA"};
            m.valore = NIENTE;
        }
        metti(std::move(m));
    }
    s.canale = verso;
    if (verso < 0) return;
    // la chiamata iniziale: sull'altra frequenza, dopo averla sintonizzata. Quel che dice lo dice il piano
    const double voluto = t + 12.0 + 15.0 * caso(static_cast<std::uint64_t>(i), ++estrazioni_);
    const PosaVolo p = v.posa(voluto);
    Messaggio m;
    m.canale = verso, m.volo = i, m.evento = EventoRadio::chiamata, m.priorita = 4, m.voluto = voluto, m.scade = voluto + 120.0;
    const CanaleRadio& q = canali_[static_cast<std::size_t>(verso)];
    std::string come = parole_prima;
    if (come.empty()) {
        if (p.vz > 0.5) {
            m.valore = v.livello();
            come = "IN SALITA PER " + quota(m.valore);
        } else if (p.vz < -0.5) {
            const Arrivo a = arrivo_di(v);
            m.valore = a.pila_in >= 0.0 && voluto < a.pila_in ? a.z_pila : a.z_discesa;
            come = "IN DISCESA PER " + quota(m.valore);
        } else {
            m.valore = p.z;
            come = quota(p.z);
        }
    } else {
        m.valore = NIENTE;
    }
    m.testo = q.stazione + ", " + v.nominativo + ", " + come;
    Messaggio ok;
    ok.da_terra = true, ok.canale = verso, ok.volo = i, ok.evento = EventoRadio::conferma, ok.priorita = 2, ok.valore = NIENTE;
    ok.testo = v.nominativo + ", RICEVUTO";
    if (v.transponder_guasto) ok.testo += ", NON RICEVO IL TRANSPONDER, RESTI SUL PIANO";
    m.seguito.push_back(std::move(ok));
    metti(std::move(m));
}

void EtereRadio::volo_passo(int i, const VoloCalendario& v, double t) {
    if (v.genere == GenereVolo::militare) {
        militare_passo(i, v, t);
        return;
    }
    StatoVolo& s = stati_[static_cast<std::size_t>(i)];
    const bool primo = !s.visto;
    s.visto = true;
    const std::string& cs = v.nominativo;
    const auto quando = [&](int bit, double tm) {
        if (s.fatti.test(static_cast<std::size_t>(bit)) || t < tm) return false;
        s.fatti.set(static_cast<std::size_t>(bit));
        return !primo && t - tm < FINESTRA_S;
    };
    const auto terra = [&](int k, EventoRadio ev, int pr, double scade, std::string testo, std::vector<std::string> el, double val = NIENTE) {
        Messaggio m;
        m.da_terra = true, m.canale = k, m.volo = i, m.evento = ev, m.priorita = pr, m.voluto = t, m.scade = scade, m.valore = val;
        m.testo = std::move(testo), m.elementi = std::move(el);
        metti(std::move(m));
    };
    const auto aereo = [&](int k, EventoRadio ev, int pr, double scade, std::string testo, std::string risposta, double val = NIENTE, bool silenzio = false) {
        Messaggio m;
        m.canale = k, m.volo = i, m.evento = ev, m.priorita = pr, m.voluto = t, m.scade = scade, m.valore = val;
        m.testo = std::move(testo);
        if (!risposta.empty()) {
            Messaggio r;
            r.da_terra = true, r.canale = k, r.volo = i, r.evento = EventoRadio::conferma, r.priorita = std::min(pr, 2), r.valore = NIENTE;
            r.testo = std::move(risposta);
            r.silenzio_dopo = silenzio;
            m.seguito.push_back(std::move(r));
        }
        metti(std::move(m));
    };

    const int nd = v.da, na = v.a;
    const int tw_p = torre_[static_cast<std::size_t>(nd)], g_p = terra_[static_cast<std::size_t>(nd)] >= 0 ? terra_[static_cast<std::size_t>(nd)] : tw_p;
    const int tw_a = torre_[static_cast<std::size_t>(na)], g_a = terra_[static_cast<std::size_t>(na)] >= 0 ? terra_[static_cast<std::size_t>(na)] : tw_a;
    const int rd_a = radar_[static_cast<std::size_t>(na)];
    const Arrivo arr = arrivo_di(v);
    const double t_via = v.decolla && v.terra_testa > 0 ? v.t_via : -1.0;
    const PosaVolo p = v.posa(t);
    const AeroportoRete& ap = calendario_->aeroporti()[static_cast<std::size_t>(nd)];
    const AeroportoRete& aa = calendario_->aeroporti()[static_cast<std::size_t>(na)];

    // Appena visto, a volo già iniziato: è su una frequenza, e di quel che è successo prima non si sa niente
    if (primo) {
        if (v.decolla && t < v.t_stacco + 25.0) {
            s.fase = Fase::a_terra;
            s.canale = t_via > 0.0 && t >= v.t_al_punto - 20.0 ? tw_p : g_p;
        } else if (v.atterra && t > v.t_contatto + 25.0) {
            s.fase = Fase::arrivato;
            s.canale = g_a;
        } else if (v.atterra && arr.finale >= 0.0 && t > arr.finale + 15.0) {
            s.fase = Fase::finale;
            s.canale = tw_a;
        } else if (v.decolla && p.z < LASCIA_PARTENZE_Z && std::hypot(p.x - ap.x, p.y - ap.y) < LASCIA_PARTENZE_M) {
            s.fase = Fase::partenza;
            const int dep = partenze_[static_cast<std::size_t>(nd)];
            s.canale = dep >= 0 ? dep : canale_zona(v, p.x, p.y, p.z);
        } else {
            const bool vicino = v.atterra && rd_a >= 0 && arr.discesa >= 0.0 && t > arr.discesa && std::hypot(p.x - aa.x, p.y - aa.y) < TERMINALE_M;
            s.fase = vicino ? Fase::avvicinamento : Fase::rotta;
            s.canale = vicino ? rd_a : canale_zona(v, p.x, p.y, p.z);
        }
    }

    // Radio persa: tace, e chi lo cerca lo chiama. Dopo un po' si ritrova, quasi sempre: una frequenza sbagliata o il volume giù (§4.1)
    if (v.imprevisto == Imprevisto::radio_persa && t >= v.t_imprevisto) {
        const double torna = v.t_imprevisto + 300.0 + 900.0 * caso(static_cast<std::uint64_t>(i), 901);
        if (t < torna) {
            if (quando(M_PERSA_1, v.t_imprevisto + 30.0) && s.canale >= 0) terra(s.canale, EventoRadio::persa, 3, t + 60.0, cs + ", QUI " + canali_[static_cast<std::size_t>(s.canale)].stazione + ", MI RICEVE?", {"MI RICEVE"});
            if (quando(M_PERSA_2, v.t_imprevisto + 150.0) && s.canale >= 0) terra(canale_soccorso(), EventoRadio::persa, 2, t + 60.0, cs + ", " + cs + ", QUI " + canali_[static_cast<std::size_t>(s.canale)].stazione + " SU " + canali_.back().frequenza() + ", CONTATTI " + canali_[static_cast<std::size_t>(s.canale)].frequenza(), {});
            return;
        }
        if (quando(M_TORNA, torna)) {
            const int k = canale_zona(v, p.x, p.y, p.z);
            s.canale = k >= 0 ? k : s.canale;
            if (s.canale >= 0) aereo(s.canale, EventoRadio::ritrovata, 3, t + 120.0, canali_[static_cast<std::size_t>(s.canale)].stazione + ", " + cs + ", DI NUOVO IN CONTATTO, ABBIAMO AVUTO UN PROBLEMA ALLA RADIO, " + quota(p.z), cs + ", RICEVUTO");
        }
    }

    // --- a terra, in partenza ---
    if (v.imprevisto == Imprevisto::guasto_a_terra && quando(M_GUASTO, v.t_imprevisto) && g_p >= 0)
        aereo(g_p, EventoRadio::guasto, 3, t + 120.0, canali_[static_cast<std::size_t>(g_p)].stazione + ", " + cs + ", GUASTO TECNICO, RESTIAMO IN PIAZZOLA, NUOVA PARTENZA " + ore_di(v.t_partenza), cs + ", RICEVUTO", v.t_partenza);
    if (t_via > 0.0 && g_p >= 0) {
        const double hold = v.t_al_punto;
        if (quando(M_ROTTA, v.t_partenza - 240.0)) {
            s.canale = g_p;
            std::string testo = cs + ", ";
            std::vector<std::string> el;
            const std::string liv = quota(v.livello()), sq = "TRANSPONDER " + std::to_string(v.codice_ssr);
            if (aa.fissato) el = {"AUTORIZZATO COME DA PIANO", liv, sq};
            else el = {"AUTORIZZATO A " + aeroporto(na), liv, sq};
            testo += el[0] + ", " + el[1] + ", " + el[2];
            terra(g_p, EventoRadio::autorizzazione, 3, v.t_partenza + 30.0, testo, el, v.livello());
        }
        // l'avviamento: l'ATIS che ha ascoltato è quello vero di quest'ora, e la piazzola è la sua
        if (quando(M_AVVIO, v.t_partenza - 100.0)) {
            s.canale = g_p;
            aereo(g_p, EventoRadio::chiamata, 4, v.t_partenza - 10.0, canali_[static_cast<std::size_t>(g_p)].stazione + ", " + cs + ", PIAZZOLA " + std::to_string(CalendarioAereo::numero_piazzola(v.coda, ap.grande)) + ", PRONTI ALL'AVVIAMENTO, INFORMAZIONE " + lettera_atis(t), cs + ", AVVIAMENTO AUTORIZZATO");
        }
        if (quando(M_RULLA, v.t_partenza - 10.0)) {
            s.canale = g_p;
            terra(g_p, EventoRadio::rullaggio, 3, hold - 10.0, cs + ", RULLI AL PUNTO D'ATTESA PISTA " + pista(nd) + ", " + qnh(), {"PUNTO D'ATTESA PISTA " + pista(nd), qnh()});
        }
        // a metà rullaggio, sui grandi: dove passa e chi ha davanti
        if (terra_[static_cast<std::size_t>(nd)] >= 0 && quando(M_RULLA_META, 0.5 * (v.t_partenza + hold)) && hold - v.t_partenza > 60.0)
            terra(g_p, EventoRadio::rullaggio, 3, hold - 10.0, cs + ", PROSEGUA FINO AL PUNTO D'ATTESA PISTA " + pista(nd), {"PROSEGUO PISTA " + pista(nd)});
        if (quando(M_TORRE_P, hold - 20.0)) {
            if (tw_p != g_p) passa_a(i, v, t, tw_p, "PRONTI AL PUNTO D'ATTESA PISTA " + pista(nd));
            else aereo(tw_p, EventoRadio::pronti, 4, t_via - 40.0, canali_[static_cast<std::size_t>(tw_p)].stazione + ", " + cs + ", PRONTI AL PUNTO D'ATTESA PISTA " + pista(nd), cs + ", ATTENDA");
        }
        if (quando(M_ALLINEA, t_via - 35.0) && tw_p >= 0) {
            s.canale = tw_p;
            terra(tw_p, EventoRadio::allineamento, 1, t_via - 14.0, cs + ", SI ALLINEI PISTA " + pista(nd), {"MI ALLINEO PISTA " + pista(nd)});
        }
        if (quando(M_DECOLLO, t_via - 16.0) && tw_p >= 0)
            terra(tw_p, EventoRadio::decollo, 1, t_via + 3.0, cs + ", " + vento() + ", AUTORIZZATO AL DECOLLO PISTA " + pista(nd), {"AUTORIZZATO AL DECOLLO PISTA " + pista(nd)});
    }
    if (v.decolla) {
        if (quando(M_PARTENZE, v.t_stacco + 25.0)) {
            s.fase = Fase::partenza;
            const int dep = partenze_[static_cast<std::size_t>(nd)];
            passa_a(i, v, t, dep >= 0 ? dep : canale_zona(v, p.x, p.y, p.z));
        }
        if (s.fase == Fase::partenza && (p.z > LASCIA_PARTENZE_Z || std::hypot(p.x - ap.x, p.y - ap.y) > LASCIA_PARTENZE_M)) {
            s.fase = Fase::rotta;
            passa_a(i, v, t, canale_zona(v, p.x, p.y, p.z));
        }
        if (v.imprevisto == Imprevisto::uccello && quando(M_UCCELLO, v.t_stacco + 70.0) && s.canale >= 0)
            aereo(s.canale, EventoRadio::uccello, 3, t + 120.0, canali_[static_cast<std::size_t>(s.canale)].stazione + ", " + cs + ", ABBIAMO COLPITO UCCELLI AL DECOLLO, PROSEGUIAMO", cs + ", RICEVUTO");
    } else if (primo) {
        s.fase = Fase::rotta;
    }

    // --- le emergenze: chi parla è chi ce l'ha. Il piano è già cambiato: dice dove va davvero ---
    if ((v.imprevisto == Imprevisto::motore || v.imprevisto == Imprevisto::rientro || v.imprevisto == Imprevisto::medico) && quando(M_EMERG, v.t_imprevisto) && s.canale >= 0) {
        const CanaleRadio& q = canali_[static_cast<std::size_t>(s.canale)];
        const PosaVolo d = v.posa(t + 2.0);
        const std::string dest = aeroporto(na);
        if (v.imprevisto == Imprevisto::motore)
            aereo(s.canale, EventoRadio::mayday, 0, t + 300.0, "MAYDAY, MAYDAY, MAYDAY, " + q.stazione + ", " + cs + ", MOTORE SPENTO, RIENTRIAMO A " + dest + ", " + quota(d.z) + ", PRUA " + prua_di(d.prua), cs + ", RICEVUTO MAYDAY, PROCEDA SU " + dest + ". A TUTTE LE STAZIONI, SILENZIO RADIO, MAYDAY", d.prua, true);
        else if (v.imprevisto == Imprevisto::rientro)
            aereo(s.canale, EventoRadio::pan, 0, t + 300.0, "PAN PAN, PAN PAN, PAN PAN, " + q.stazione + ", " + cs + ", PROBLEMA TECNICO, RIENTRIAMO A " + dest + ", " + quota(d.z) + ", PRUA " + prua_di(d.prua), cs + ", RICEVUTO, PROCEDA SU " + dest, d.prua);
        else
            aereo(s.canale, EventoRadio::pan, 0, t + 300.0, "PAN PAN, PAN PAN, PAN PAN, " + q.stazione + ", " + cs + ", EMERGENZA MEDICA A BORDO, CHIEDIAMO " + dest + ", " + quota(d.z), cs + ", RICEVUTO, PROCEDA SU " + dest + ", AVVISO L'AMBULANZA", d.prua);
    }
    if (v.imprevisto == Imprevisto::nebbia && quando(M_NEBBIA, v.t_imprevisto - 300.0) && s.canale >= 0)
        aereo(s.canale, EventoRadio::nebbia, 2, t + 120.0, canali_[static_cast<std::size_t>(s.canale)].stazione + ", " + cs + ", NON POSSIAMO ATTENDERE OLTRE, DIRIGIAMO SU " + aeroporto(na), cs + ", RICEVUTO, PROCEDA SU " + aeroporto(na));

    // --- in rotta: il settore lo dice il piano e dove sta ---
    const bool in_aria = (!v.decolla || t > v.t_stacco + 25.0) && (!v.atterra || t < v.t_contatto);
    if (in_aria && s.fase == Fase::rotta) {
        const int nuovo = canale_zona(v, p.x, p.y, p.z);
        if (nuovo != s.canale) passa_a(i, v, t, nuovo);
        // un punto dell'aerovia, se ha un nome: lo dice, a volte
        const auto dopo = std::upper_bound(v.punti.begin(), v.punti.end(), t, [](double q, const VoloCalendario::Punto& k) { return q < k.t; });
        const std::size_t passato = static_cast<std::size_t>(dopo - v.punti.begin());
        if (passato != s.ultimo_punto) {
            if (!primo && passato > 0 && s.canale >= 0 && std::abs(p.vz) < 0.5) {
                const VoloCalendario::Punto& k = v.punti[passato - 1];
                for (const PuntoNominato& n : calendario_->punti_nominati())
                    if (std::hypot(n.x - k.x, n.y - k.y) < 2000.0 && caso(static_cast<std::uint64_t>(i) + 777, passato) < P_RIPORTO) {
                        aereo(s.canale, EventoRadio::riporto, 4, t + 90.0, canali_[static_cast<std::size_t>(s.canale)].stazione + ", " + cs + ", " + n.nome + ", " + quota(p.z), cs + ", RICEVUTO", p.z);
                        break;
                    }
            }
            s.ultimo_punto = passato;
        }
    }

    // nel terminale ogni angolo del piano è un vettore del radar: la prua che dice è quella del tratto dopo
    if (s.fase == Fase::avvicinamento && s.canale >= 0 && arr.finale >= 0.0 && t < arr.finale - 45.0 && !(arr.pila_in >= 0.0 && t >= arr.pila_in - 45.0 && t <= arr.pila_out)) {
        const auto dopo = std::upper_bound(v.punti.begin(), v.punti.end(), t + 8.0, [](double q, const VoloCalendario::Punto& k) { return q < k.t; });
        const std::size_t passato = static_cast<std::size_t>(dopo - v.punti.begin());
        if (passato != s.ultimo_punto) {
            if (!primo && s.ultimo_punto != 0) {
                const double h = v.posa(t + 12.0).prua;
                terra(s.canale, EventoRadio::vettore, 3, t + 30.0, cs + ", PRUA " + prua_di(h), {"PRUA " + prua_di(h)}, h);
            }
            s.ultimo_punto = passato;
        }
    }

    // --- l'arrivo ---
    if (v.atterra && arr.discesa >= 0.0) {
        if (quando(M_DISCESA, arr.discesa - 25.0) && s.canale >= 0) terra(s.canale, EventoRadio::discesa, 3, arr.discesa + 60.0, cs + ", SCENDA " + quota(arr.z_discesa) + (arr.z_discesa < 6000.0 * FT ? ", " + qnh() : ""), {"SCENDO " + quota(arr.z_discesa)}, arr.z_discesa);
        if (s.fase == Fase::rotta && rd_a >= 0 && t > arr.discesa && (std::hypot(p.x - aa.x, p.y - aa.y) < TERMINALE_M || (arr.pila_in >= 0.0 && t > arr.pila_in - 90.0))) {
            s.fase = Fase::avvicinamento;
            passa_a(i, v, t, rd_a);
        }
        if (arr.pila_in >= 0.0) {
            if (quando(M_PILA, arr.pila_in - 45.0) && s.canale >= 0) {
                const std::string quando_arriva = v.imprevisto == Imprevisto::nebbia ? "TEMPO D'ATTESA NON DEFINITO, NEBBIA" : "PREVISTO ATTERRAGGIO " + ore_di(v.t_contatto);
                terra(s.canale, EventoRadio::pila, 3, arr.pila_in + 30.0, cs + ", ENTRI IN ATTESA, " + quota(arr.z_pila) + ", " + quando_arriva, {"IN ATTESA " + quota(arr.z_pila)}, arr.z_pila);
            }
            if (v.imprevisto != Imprevisto::nebbia && quando(M_ESCE, arr.pila_out - 10.0) && s.canale >= 0) {
                const double h = v.posa(arr.pila_out + 5.0).prua;
                terra(s.canale, EventoRadio::lascia_pila, 3, arr.pila_out + 30.0, cs + ", LASCI L'ATTESA, PRUA " + prua_di(h) + ", SCENDA " + quota(arr.z_dopo_pila), {"PRUA " + prua_di(h), "SCENDO " + quota(arr.z_dopo_pila)}, h);
            }
        }
        // chi riattacca: il primo finale, poi il giro. Il secondo finale è quello che vale sotto
        if (v.t_riattacca > 0.0) {
            if (quando(M_TORRE_1, v.t_riattacca - 140.0) && tw_a >= 0) {
                s.fase = Fase::finale;
                passa_a(i, v, t, tw_a, "STABILIZZATO ILS PISTA " + pista(na));
            }
            if (quando(M_ATTERRA_1, v.t_riattacca - 60.0) && tw_a >= 0) terra(tw_a, EventoRadio::atterraggio, 1, v.t_riattacca - 5.0, cs + ", " + vento() + ", AUTORIZZATO ALL'ATTERRAGGIO PISTA " + pista(na), {"AUTORIZZATO ALL'ATTERRAGGIO PISTA " + pista(na)});
            if (quando(M_GO, v.t_riattacca - 1.0) && tw_a >= 0) terra(tw_a, EventoRadio::riattaccata, 0, v.t_riattacca + 30.0, cs + ", RIATTACCHI, RIPETO, RIATTACCHI", {"RIATTACCO"});
            if (quando(M_DOPO_GO, v.t_riattacca + 50.0) && tw_a >= 0) {
                s.fase = Fase::avvicinamento;
                passa_a(i, v, t, rd_a >= 0 ? rd_a : tw_a);
            }
        }
        if (arr.finale >= 0.0 && (v.t_riattacca <= 0.0 || t > v.t_riattacca + 60.0)) {
            // la velocità del finale: la dice il piano
            if (quando(M_VELOCITA, arr.finale - 90.0) && s.canale >= 0 && rd_a >= 0) {
                const int nodi = static_cast<int>(std::lround(v.posa(arr.finale + 5.0).velocita / 0.5144 / 10.0)) * 10;
                terra(s.canale, EventoRadio::velocita, 3, arr.finale - 45.0, cs + ", RIDUCA A " + std::to_string(nodi) + " NODI", {"RIDUCO A " + std::to_string(nodi)}, nodi);
            }
            if (quando(M_ILS, arr.finale - 40.0) && s.canale >= 0) terra(s.canale, EventoRadio::ils, 3, arr.finale + 30.0, cs + ", PRUA " + prua_di(aa.pista_deg) + ", AUTORIZZATO ILS PISTA " + pista(na) + ", RIPORTI STABILIZZATO", {"PRUA " + prua_di(aa.pista_deg), "ILS PISTA " + pista(na)}, aa.pista_deg);
            if (quando(M_TORRE_A, arr.finale + 15.0) && tw_a >= 0 && s.canale != tw_a) {
                s.fase = Fase::finale;
                passa_a(i, v, t, tw_a, "STABILIZZATO ILS PISTA " + pista(na));
            }
            if (quando(M_ATTERRA, v.t_contatto - 70.0) && tw_a >= 0) terra(tw_a, EventoRadio::atterraggio, 1, v.t_contatto - 5.0, cs + ", " + vento() + ", AUTORIZZATO ALL'ATTERRAGGIO PISTA " + pista(na), {"AUTORIZZATO ALL'ATTERRAGGIO PISTA " + pista(na)});
        }
        if (quando(M_LIBERA, v.t_contatto + 25.0) && tw_a >= 0) {
            s.fase = Fase::arrivato;
            const int n = CalendarioAereo::numero_piazzola(v.coda, aa.grande);
            if (g_a != tw_a) {
                const CanaleRadio& q = canali_[static_cast<std::size_t>(g_a)];
                terra(tw_a, EventoRadio::libera, 3, t + 60.0, cs + ", LIBERI LA PISTA, CONTATTI " + q.stazione + " " + q.frequenza(), {q.frequenza()}, q.khz);
                s.canale = g_a;
            } else {
                terra(tw_a, EventoRadio::libera, 3, t + 60.0, cs + ", LIBERI LA PISTA, RULLI ALLA PIAZZOLA " + std::to_string(n), {"PIAZZOLA " + std::to_string(n)}, n);
            }
        }
        if (quando(M_PARK, v.t_contatto + 45.0) && g_a >= 0 && g_a != tw_a) {
            const int n = CalendarioAereo::numero_piazzola(v.coda, aa.grande);
            aereo(g_a, EventoRadio::piazzola, 3, t + 90.0, canali_[static_cast<std::size_t>(g_a)].stazione + ", " + cs + ", PISTA LIBERA", cs + ", RULLI ALLA PIAZZOLA " + std::to_string(n) + ", BUONA GIORNATA", n);
        }
    }
}

double EtereRadio::pos_e_durata(Trasmissione& q) const {
    q.t1 = q.t0 + durata_di(q.testo);
    if (q.volo >= 0) {
        const PosaVolo p = calendario_->voli()[static_cast<std::size_t>(q.volo)].posa(q.t0);
        q.x = p.x, q.y = p.y, q.z = p.z + (p.a_terra ? 5.0 : 0.0);
    }
    return q.t1 - q.t0;
}

double EtereRadio::emetti(const Messaggio& m, double t0, bool doppia) {
    Trasmissione q;
    q.numero = ++numero_;
    q.t0 = t0, q.canale = m.canale, q.da_terra = m.da_terra, q.volo = m.volo, q.testo = m.testo, q.evento = m.evento, q.valore = m.valore, q.doppia = doppia;
    q.x = m.x, q.y = m.y, q.z = m.z;
    double durata = pos_e_durata(q);
    if (doppia) {
        durata = std::min(durata, 1.0 + 3.0 * caso(q.numero, 31));
        q.t1 = t0 + durata;
    }
    Coda& c = code_[static_cast<std::size_t>(m.canale)];
    c.parlato = c.parlato * std::exp(-std::max(t0 - c.parlato_t, 0.0) / 300.0) + durata;
    c.parlato_t = t0;
    recenti_.push_back(q);
    if (conserva_) storico_.push_back(q);
    double fine = q.t1;
    if (doppia) return fine;
    if (m.silenzio_dopo) {
        c.silenzio_fino = fine + 120.0;   // STIMA: il settore tace due minuti, tranne chi è in emergenza
        c.volo_emergenza = m.volo;
    }
    if (m.da_terra && m.volo >= 0) {
        ricevuto_ = false;
        fine = risposta(m, fine);
        if (m.ordine && ricevuto_) {
            ordini_.push_back({m.volo, fine, m.gradi, m.durata_s});
            const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(m.volo)];
            Messaggio r;
            r.da_terra = true, r.canale = m.canale, r.volo = m.volo, r.evento = EventoRadio::riprenda, r.priorita = 3, r.voluto = fine + m.durata_s, r.scade = fine + m.durata_s + 60.0, r.valore = NIENTE;
            r.testo = v.nominativo + ", SEPARATO, RIPRENDA LA NAVIGAZIONE";
            r.elementi = {"RIPRENDO LA NAVIGAZIONE"};
            metti(std::move(r));
        }
    }
    for (Messaggio s : m.seguito) {
        s.voluto = fine + 0.3, s.scade = fine + 60.0, s.canale = m.canale;
        metti(std::move(s));
    }
    return fine;
}

double EtereRadio::risposta(const Messaggio& m, double t0) {
    const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(m.volo)];
    if (m.elementi.empty()) return t0;
    const std::uint64_t n = ++estrazioni_;
    const std::string& cs = v.nominativo;
    const double errori = calendario_->tipi()[static_cast<std::size_t>(v.tipo)].risponde_est ? ERRORI_EST : 1.0;
    const bool muta = v.colpito || (v.imprevisto == Imprevisto::radio_persa && t0 >= v.t_imprevisto && t0 < v.t_imprevisto + 300.0 + 900.0 * caso(static_cast<std::uint64_t>(m.volo), 901));
    const auto ripeti = [&](double dopo, EventoRadio ev) {
        Messaggio r = m;
        r.ripetuto = m.ripetuto + 1;
        r.evento = m.evento;
        r.testo = cs + ", " + m.testo;
        r.voluto = dopo, r.scade = m.scade, r.priorita = std::min(m.priorita, 2);
        (void)ev;
        metti(std::move(r));
    };
    // chi non risponde: il controllore aspetta 5–10 s e ripete
    const int massimo = muta ? 2 : 1;
    if (muta || (m.ripetuto == 0 && caso(n, 1) < P_NESSUNA)) {
        if (m.ripetuto < massimo) ripeti(t0 + 5.0 + 5.0 * caso(n, 2), EventoRadio::ripetizione);
        return t0;
    }
    const double inizio = t0 + 0.5 + 1.5 * caso(n, 3);
    Trasmissione q;
    q.canale = m.canale, q.volo = m.volo, q.t0 = inizio, q.valore = m.valore, q.evento = EventoRadio::read_back;
    const auto parla = [&]() {
        q.numero = ++numero_;
        pos_e_durata(q);
        Coda& c = code_[static_cast<std::size_t>(m.canale)];
        c.parlato += q.t1 - q.t0;
        recenti_.push_back(q);
        if (conserva_) storico_.push_back(q);
        return q.t1;
    };
    const int elementi = static_cast<int>(m.elementi.size());
    if (m.ripetuto == 0 && caso(n, 4) < (elementi >= 5 ? P_RIPETA_LUNGA : P_RIPETA) * errori) {
        q.testo = "RIPETA, " + cs;
        q.evento = EventoRadio::ripeta;
        const double fine = parla();
        ripeti(fine + 1.0, EventoRadio::ripetizione);
        return fine;
    }
    std::string tutto;
    for (const std::string& e : m.elementi) tutto += e + ", ";
    tutto += cs;
    const bool critico = m.evento == EventoRadio::decollo || m.evento == EventoRadio::atterraggio || m.evento == EventoRadio::riattaccata || m.evento == EventoRadio::allineamento;
    // il nominativo scambiato: 123 per 132. Sul canale qualcuno lo sente, il controllore a volte
    if (m.ripetuto == 0 && !critico && caso(n, 5) < P_NOMINATIVO * errori) {
        std::string altro = cs;
        const std::size_t ultima = altro.find_last_of("0123456789");
        if (ultima != std::string::npos && ultima > 0 && altro[ultima - 1] >= '0' && altro[ultima - 1] <= '9' && altro[ultima - 1] != altro[ultima]) {
            std::swap(altro[ultima], altro[ultima - 1]);
            q.testo = m.elementi.front() + ", " + altro;
            q.errore = true;
            const double fine = parla();
            ricevuto_ = false;
            if (caso(n, 6) < P_NOMINATIVO_CORRETTO) {
                Messaggio r = m;
                r.ripetuto = m.ripetuto + 1;
                r.testo = "NEGATIVO, " + altro + ". " + m.testo;
                r.voluto = fine + 0.5, r.scade = fine + 60.0, r.priorita = 2;
                metti(std::move(r));
            }
            return fine;
        }
    }
    // il read-back sbagliato: <1% pieno, 0,7% a 3 elementi, 1,4% a 4. Il controllore lo corregge 89 volte su 100
    const double p_errato = (elementi >= 4 ? 0.014 : elementi == 3 ? 0.007 : 0.005) * errori;
    if (m.ripetuto == 0 && ha_cifre(tutto) && caso(n, 7) < p_errato) {
        std::size_t quale = 0;
        for (std::size_t i = 0; i < m.elementi.size(); ++i)
            if (ha_cifre(m.elementi[i])) quale = i;
        const std::string sbagliato = sbaglia_cifra(m.elementi[quale], caso(n, 8));
        q.testo.clear();
        for (std::size_t i = 0; i < m.elementi.size(); ++i) q.testo += (i == quale ? sbagliato : m.elementi[i]) + ", ";
        q.testo += cs;
        q.errore = true;
        const double fine = parla();
        ricevuto_ = true;
        if (caso(n, 9) < P_CORRETTO) {
            Messaggio r;
            r.da_terra = true, r.canale = m.canale, r.volo = m.volo, r.evento = EventoRadio::correzione, r.priorita = 2, r.valore = m.valore;
            r.testo = "NEGATIVO, " + cs + ", " + m.elementi[quale];
            r.elementi = {m.elementi[quale]};
            r.ripetuto = 1;
            r.voluto = fine + 0.5, r.scade = fine + 60.0;
            metti(std::move(r));
        }
        return fine;
    }
    // quel che resta: pieno, parziale, conferma, altro. A terra molto meno read-back; col canale pieno anche
    const bool a_terra = canali_[static_cast<std::size_t>(m.canale)].genere == GenereCanale::terra;
    const Coda& c = code_[static_cast<std::size_t>(m.canale)];
    const bool pieno_canale = c.parlato / 300.0 > 0.5;
    const double p_pieno = a_terra ? 0.33 : pieno_canale ? 0.60 : 0.71, p_parziale = a_terra ? 0.17 : 0.12, p_conferma = a_terra ? 0.25 : pieno_canale ? 0.17 : 0.06;
    const double u = caso(n, 10);
    if (critico || u < p_pieno) q.testo = tutto;
    else if (u < p_pieno + p_parziale) q.testo = m.elementi.front() + ", " + cs;
    else if (u < p_pieno + p_parziale + p_conferma) {
        q.testo = "RICEVUTO, " + cs;
        q.valore = NIENTE;
    } else {
        q.testo = cs;
        q.valore = NIENTE;
    }
    ricevuto_ = true;
    return parla();
}

void EtereRadio::atis(int k, double t) {
    Coda& c = code_[static_cast<std::size_t>(k)];
    if (c.libero_da > t) return;
    const CanaleRadio& q = canali_[static_cast<std::size_t>(k)];
    const int ora = static_cast<int>(std::floor(t / 3600.0));
    std::string s = q.stazione + " " + lettera_atis(t) + ", ORE " + ore_di(ora * 3600.0) + ", PISTA " + pista(q.aeroporto) + ", " + vento() + ", ";
    if (meteo_.nebbia && calendario_->sotto_minimi(q.aeroporto, t)) s += "NEBBIA, VISIBILITÀ " + std::to_string(static_cast<int>(std::lround(meteo_.visibilita_m / 50.0)) * 50) + " METRI, ";
    else if (meteo_.nebbia) s += "FOSCHIA, VISIBILITÀ 3000 METRI, ";
    else if (meteo_.visibilita_m >= 10000.0) s += "VISIBILITÀ OLTRE 10 CHILOMETRI, ";
    else s += "VISIBILITÀ " + std::to_string(static_cast<int>(std::lround(meteo_.visibilita_m / 100.0)) * 100) + " METRI, ";
    if (meteo_.strati.empty()) s += "CIELO SERENO, ";
    else s += "NUBI " + std::to_string(static_cast<int>(std::lround(meteo_.strati.front().copertura * 8.0))) + " OTTAVI A " + std::to_string(static_cast<int>(std::lround(meteo_.strati.front().base / FT / 100.0)) * 100) + " PIEDI, ";
    s += "TEMPERATURA " + std::to_string(static_cast<int>(std::lround(temperatura_aria(calendario_->giorno(), calendario_->aeroporti()[static_cast<std::size_t>(q.aeroporto)].z)))) + ", " + qnh();
    Messaggio m;
    m.da_terra = true, m.canale = k, m.evento = EventoRadio::atis, m.testo = std::move(s), m.valore = NIENTE;
    c.libero_da = emetti(m, std::max(t, c.libero_da), false) + 3.0;
}

void EtereRadio::servi(int k, double t) {
    Coda& c = code_[static_cast<std::size_t>(k)];
    if (canali_[static_cast<std::size_t>(k)].genere == GenereCanale::atis) {
        atis(k, t);
        return;
    }
    if (c.attesa.empty() || c.libero_da > t + 1.0) return;
    saltate_ += static_cast<int>(std::erase_if(c.attesa, [t](const Messaggio& m) { return m.scade < t; }));
    std::erase_if(c.attesa, [this](const Messaggio& m) { return !m.da_terra && m.volo >= 0 && calendario_->voli()[static_cast<std::size_t>(m.volo)].colpito; });   // chi è caduto non parla
    const bool tace = t < c.silenzio_fino;
    int scelto = -1;
    for (int j = 0; j < static_cast<int>(c.attesa.size()); ++j) {
        const Messaggio& m = c.attesa[static_cast<std::size_t>(j)];
        if (m.voluto > t + 1.0) continue;
        if (tace && m.priorita >= 3 && m.volo != c.volo_emergenza) continue;
        if (scelto < 0) {
            scelto = j;
            continue;
        }
        const Messaggio& b = c.attesa[static_cast<std::size_t>(scelto)];
        if (m.priorita < b.priorita || (m.priorita == b.priorita && m.voluto < b.voluto)) scelto = j;
    }
    if (scelto < 0) return;
    const std::uint64_t n = ++estrazioni_;
    const double pausa = 1.0 + 2.0 * caso(n, 11);   // pausa di canale, §5.8
    Messaggio m = std::move(c.attesa[static_cast<std::size_t>(scelto)]);
    c.attesa.erase(c.attesa.begin() + scelto);
    const double t0 = std::max({c.libero_da + pausa, m.voluto, t});
    if (t0 + durata_di(m.testo) > m.scade) {
        ++saltate_;
        return;
    }
    // La doppia: chi aspettava parte appena è libero, e due piloti non si sentono partire. Il controllore sente un miscuglio e chiede di ripetere (§5.1, §5.9)
    if (!m.da_terra && !m.non_raddoppia) {
        const double occupato = c.parlato * std::exp(-std::max(t - c.parlato_t, 0.0) / 300.0) / 300.0;
        for (std::size_t j = 0; j < c.attesa.size(); ++j) {
            const Messaggio& o = c.attesa[j];
            if (o.da_terra || o.non_raddoppia || o.volo == m.volo || o.voluto > t0 + DOPPIA_ENTRO_S || o.priorita < 3) continue;
            if (caso(n, 12) >= (occupato > OCCUPATO ? P_DOPPIA_PUNTA : P_DOPPIA)) break;
            Messaggio altro = std::move(c.attesa[j]);
            c.attesa.erase(c.attesa.begin() + static_cast<std::ptrdiff_t>(j));
            const double fine = std::max(emetti(m, t0, true), emetti(altro, t0, true));
            Messaggio chi;
            chi.da_terra = true, chi.canale = k, chi.evento = EventoRadio::stazione_chiama, chi.priorita = 2, chi.voluto = fine + 1.0, chi.scade = fine + 30.0, chi.valore = NIENTE;
            chi.testo = "STAZIONE CHE CHIAMA, RIPETA";
            metti(std::move(chi));
            for (Messaggio* q : {&m, &altro}) {
                q->non_raddoppia = true;
                q->voluto = fine + 6.0 + 6.0 * caso(n, 13 + static_cast<std::uint64_t>(q == &altro));
                q->scade = q->voluto + 120.0;
                metti(std::move(*q));
            }
            c.libero_da = fine;
            return;
        }
    }
    c.libero_da = emetti(m, t0, false);
}

void EtereRadio::passo(double t, const StatoMeteo& meteo) {
    t_ = t;
    meteo_ = meteo;
    const auto& voli = calendario_->voli();
    if (stati_.size() != voli.size()) stati_.assign(voli.size(), {});
    for (std::size_t i = 0; i < voli.size(); ++i) {
        const VoloCalendario& v = voli[i];
        if (v.colpito) {
            // sparito dallo schermo: il controllore lo chiama, e nessuno risponde. Poi su 121,5. Quello che è successo lo capiranno dopo
            StatoVolo& s = stati_[i];
            if (s.visto && s.canale >= 0 && v.t_colpito < t && t < v.t_colpito + 300.0) {
                const std::size_t r1 = M_PERSA_1, r2 = M_PERSA_2;
                Messaggio m;
                m.da_terra = true, m.volo = static_cast<int>(i), m.evento = EventoRadio::persa, m.priorita = 2, m.voluto = t, m.scade = t + 60.0, m.valore = NIENTE;
                if (!s.fatti.test(r1) && t >= v.t_colpito + 25.0) {
                    s.fatti.set(r1);
                    m.canale = s.canale;
                    m.testo = v.nominativo + ", QUI " + canali_[static_cast<std::size_t>(s.canale)].stazione + ", MI RICEVE?";
                    m.elementi = {"MI RICEVE"};
                    metti(std::move(m));
                } else if (!s.fatti.test(r2) && t >= v.t_colpito + 120.0) {
                    s.fatti.set(r2);
                    m.canale = canale_soccorso();
                    m.testo = v.nominativo + ", " + v.nominativo + ", QUI " + canali_[static_cast<std::size_t>(s.canale)].stazione + " SU " + canali_.back().frequenza() + ", RISPONDA";
                    metti(std::move(m));
                }
            }
            continue;
        }
        if (t > v.t_arrivo + 60.0) continue;
        const double inizio = v.imprevisto == Imprevisto::guasto_a_terra ? std::min(v.t_imprevisto - 2.0, v.t_partenza - ANTICIPO_S) : v.t_partenza - ANTICIPO_S;
        if (t < inizio) continue;
        volo_passo(static_cast<int>(i), v, t);
    }
    for (int k = 0; k < static_cast<int>(canali_.size()); ++k) servi(k, t);
    while (!recenti_.empty() && recenti_.front().t1 < t - RICORDA_S) recenti_.pop_front();
}

int EtereRadio::volo_di(const std::string& nominativo, double t) const {
    const auto& voli = calendario_->voli();
    for (std::size_t i = 0; i < voli.size(); ++i)
        if (voli[i].attivo(t) && voli[i].nominativo == nominativo) return static_cast<int>(i);
    return -1;
}

bool EtereRadio::deviazione(const std::string& nominativo, double t, double gradi, double durata_s, bool ignoto, double eco_x, double eco_y, const std::string& per_chi) {
    const int i = volo_di(nominativo, t);
    if (i < 0 || stati_.size() <= static_cast<std::size_t>(i)) return false;
    const int k = stati_[static_cast<std::size_t>(i)].canale;
    if (k < 0) return false;
    const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(i)];
    const PosaVolo adesso = v.posa(t);
    const double nuova = adesso.prua + gradi;
    const std::string lato = gradi > 0.0 ? "A DESTRA" : "A SINISTRA", h = prua_di(nuova);
    Messaggio m;
    m.da_terra = true, m.canale = k, m.volo = i, m.priorita = 2, m.voluto = t, m.scade = t + 60.0, m.valore = std::fmod(nuova + 360.0, 360.0);
    m.ordine = true, m.gradi = gradi, m.durata_s = durata_s;
    if (ignoto) {
        const double dx = eco_x - adesso.x, dy = eco_y - adesso.y;
        m.evento = EventoRadio::traffico_ignoto;
        m.testo = nominativo + ", TRAFFICO SCONOSCIUTO ORE " + ore_quadrante(adesso.prua, dx, dy) + ", " + std::to_string(static_cast<int>(std::lround(std::hypot(dx, dy) / NM))) + " MIGLIA, QUOTA IGNOTA, VIRI " + lato + " PRUA " + h;
    } else {
        m.evento = EventoRadio::separa;
        m.testo = nominativo + ", VIRI " + lato + " PRUA " + h + ", PER TRAFFICO" + (per_chi.empty() ? "" : ", " + per_chi);
    }
    m.elementi = {"PRUA " + h};
    metti(std::move(m));
    return true;
}

void EtereRadio::traffico(double t, const QuadroRadar& quadro) {
    constexpr double VICINO_M = 15.0 * NM, QUOTA_M = 2000.0 * FT;
    const auto& tracce = quadro.tracce();
    for (std::size_t a = 0; a < tracce.size(); ++a)
        for (std::size_t b = a + 1; b < tracce.size(); ++b) {
            const TracciaQuadro& p = tracce[a];
            const TracciaQuadro& q = tracce[b];
            if (p.stato != Correlazione::correlata || q.stato != Correlazione::correlata || !p.ha_quota || !q.ha_quota || std::abs(p.z - q.z) > QUOTA_M) continue;
            const double dx = q.x - p.x, dy = q.y - p.y, d = std::hypot(dx, dy);
            if (d > VICINO_M || dx * (q.vx - p.vx) + dy * (q.vy - p.vy) >= 0.0) continue;
            const std::uint64_t chiave = (static_cast<std::uint64_t>(std::min(p.numero, q.numero)) << 32) | static_cast<std::uint32_t>(std::max(p.numero, q.numero));
            if (std::find(coppie_.begin(), coppie_.end(), chiave) != coppie_.end()) continue;
            coppie_.push_back(chiave);
            const int i = volo_di(p.nominativo, t);
            if (i < 0 || stati_.size() <= static_cast<std::size_t>(i)) continue;
            const int k = stati_[static_cast<std::size_t>(i)].canale;
            if (k < 0) continue;
            const double prua = std::atan2(p.vx, p.vy) / G, altra = std::atan2(q.vx, q.vy) / G, scarto = std::abs(std::remainder(prua - altra, 360.0));
            const std::string come = scarto > 135.0 ? "DIREZIONE OPPOSTA" : scarto < 45.0 ? "STESSA DIREZIONE" : "INCROCIA";
            Messaggio m;
            m.da_terra = true, m.canale = k, m.volo = i, m.evento = EventoRadio::traffico, m.priorita = 3, m.voluto = t, m.scade = t + 40.0, m.valore = q.z;
            m.testo = p.nominativo + ", TRAFFICO ORE " + ore_quadrante(prua, dx, dy) + ", " + std::to_string(static_cast<int>(std::lround(d / NM))) + " MIGLIA, " + come + ", " + quota(q.z);
            m.elementi = {caso(chiave, 41) < 0.5 ? "TRAFFICO IN VISTA" : "CERCHIAMO"};
            metti(std::move(m));
        }
}

void EtereRadio::rapporto(const std::string& nominativo, double t, double dx, double dy, double dz, bool senza_luci) {
    const int i = volo_di(nominativo, t);
    if (i < 0 || stati_.size() <= static_cast<std::size_t>(i)) return;
    const int k = stati_[static_cast<std::size_t>(i)].canale;
    if (k < 0) return;
    const VoloCalendario& v = calendario_->voli()[static_cast<std::size_t>(i)];
    const PosaVolo p = v.posa(t);
    Messaggio m;
    m.canale = k, m.volo = i, m.evento = EventoRadio::rapporto, m.priorita = 2, m.voluto = t + 15.0, m.scade = t + 180.0, m.valore = NIENTE;
    m.testo = canali_[static_cast<std::size_t>(k)].stazione + ", " + nominativo + ", ABBIAMO AVUTO UN AEREO MOLTO VICINO, " + (senza_luci ? "SENZA LUCI, " : "") + "ORE " + ore_quadrante(p.prua, dx, dy) + ", " + (std::abs(dz) < 50.0 ? "STESSA QUOTA" : dz > 0.0 ? "SOPRA DI NOI" : "SOTTO DI NOI");
    Messaggio r;
    r.da_terra = true, r.canale = k, r.volo = i, r.evento = EventoRadio::conferma, r.priorita = 2, r.valore = NIENTE;
    r.testo = nominativo + ", RICEVUTO, NON HO TRAFFICO IN QUELLA POSIZIONE";
    m.seguito.push_back(std::move(r));
    metti(std::move(m));
}

void EtereRadio::appello(double t, double x, double y, double z, double vx, double vy, bool ha_quota, const std::string& stazione, bool verso_est) {
    const int k = canale_soccorso();
    Messaggio m;
    m.da_terra = true, m.canale = k, m.evento = EventoRadio::appello, m.priorita = 0, m.voluto = t, m.scade = t + 120.0;
    m.valore = std::fmod(std::atan2(vx, vy) / G + 360.0, 360.0);
    m.testo = (verso_est ? std::string("BRASS MONKEY, BRASS MONKEY, ") : std::string()) + "A TUTTE LE STAZIONI, AEREO NON IDENTIFICATO " + dove(x, y) + ", PRUA " + prua_di(m.valore);
    if (ha_quota) m.testo += ", " + quota(z);
    m.testo += ", QUI " + stazione + " SU " + canali_.back().frequenza() + ", SI IDENTIFICHI";
    metti(std::move(m));
}

bool EtereRadio::tasto(double t, int canale, double x, double y, double z) {
    if (canale < 0 || canale >= static_cast<int>(canali_.size())) return false;
    const CanaleRadio& q = canali_[static_cast<std::size_t>(canale)];
    if (q.genere == GenereCanale::atis) return false;
    bool sente = false;
    for (const AntennaRadio& a : q.antenne)
        if (collegamento(*terreno_, a.x, a.y, a.z, x, y, z, q.khz).stato != Ricezione::Stato::niente) sente = true;
    if (!sente) return false;
    Messaggio m;
    m.da_terra = true, m.canale = canale, m.evento = EventoRadio::tasto, m.priorita = 2, m.voluto = t + 2.0, m.scade = t + 30.0, m.valore = NIENTE;
    m.testo = "STAZIONE CHE CHIAMA, RIPETA";
    metti(std::move(m));
    return true;
}

Ricezione EtereRadio::collegamento(const Terreno& t, double xa, double ya, double za, double xb, double yb, double zb, double khz) {
    // Il crinale più alto fra i due, con la Terra curva, come una lama: Fresnel-Kirchhoff, ITU-R P.526. Una lama sola perde troppo poco quando è coperto un lungo tratto, la Terra stessa o un altopiano:
    // si aggiunge una perdita per il tratto coperto. STIMA come modello, dossier 23 §5.2: linea libera voce piena; −6/−20 dB voce sporca; oltre, niente
    const double d = std::hypot(xb - xa, yb - ya);
    Ricezione r;
    r.stato = Ricezione::Stato::piena;
    if (d < 1.0) return r;
    const double lambda = 299792.458 / std::max(khz, 1.0);
    const int n = std::clamp(static_cast<int>(d / (t.lato() * 2.0)), 8, 160);
    double nu_max = -1e9;
    int coperti = 0;
    for (int i = 1; i < n; ++i) {
        const double s = static_cast<double>(i) / n, d1 = s * d, d2 = d - d1;
        const double h = t.quota_griglia(xa + (xb - xa) * s, ya + (yb - ya) * s) + d1 * d2 / (2.0 * RAGGIO_EFFICACE) - (za + (zb - za) * s);
        nu_max = std::max(nu_max, h * std::sqrt(2.0 * d / (lambda * d1 * d2)));
        if (h > 0.0) ++coperti;
    }
    if (nu_max <= -0.78) return r;
    const double m = nu_max - 0.1;
    r.perdita_db = 6.9 + 20.0 * std::log10(std::sqrt(m * m + 1.0) + m) + PERDITA_COPERTO_DB * coperti / n;
    r.stato = r.perdita_db < 6.0 ? Ricezione::Stato::piena : r.perdita_db < 20.0 ? Ricezione::Stato::sporca : Ricezione::Stato::niente;
    return r;
}

AntennaRadio EtereRadio::antenna_migliore(const Trasmissione& q, double x, double y, double z) const {
    AntennaRadio scelta{q.x, q.y, q.z};
    double meglio = 1e9;
    const double khz = canali_[static_cast<std::size_t>(q.canale)].khz;
    for (const AntennaRadio& a : canali_[static_cast<std::size_t>(q.canale)].antenne)
        if (const double p = collegamento(*terreno_, a.x, a.y, a.z, x, y, z, khz).perdita_db; p < meglio) meglio = p, scelta = a;
    return scelta;
}

Ricezione EtereRadio::riceve(const Trasmissione& q, double x, double y, double z) const {
    const double khz = canali_[static_cast<std::size_t>(q.canale)].khz;
    if (!q.da_terra) return collegamento(*terreno_, q.x, q.y, q.z, x, y, z, khz);
    Ricezione meglio;
    meglio.perdita_db = 1e9;
    for (const AntennaRadio& a : canali_[static_cast<std::size_t>(q.canale)].antenne) {
        const Ricezione r = collegamento(*terreno_, a.x, a.y, a.z, x, y, z, khz);
        if (r.perdita_db < meglio.perdita_db) meglio = r;
    }
    return meglio;
}

}  // namespace prizrak
