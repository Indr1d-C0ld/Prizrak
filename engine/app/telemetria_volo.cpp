// La telemetria di una sortita: la raccolta, il file .tel e il .csv. Che cos'è, in telemetria_volo.hpp; il formato, qui sotto e nel manuale (volume 2).
//
// Il file .tel, versione 1 (byte in ordine little endian, i numeri con la virgola a 64 bit IEEE):
//   8   «PRZTEL», 0x1A, 0x0A
//   4   versione del formato
//   4   lunghezza di tutto il file, in byte
//   8   impronta finale del nastro
//   8   seme della difesa
//   4   passi del nastro
//   8   secondi di un passo
//   t   missione (t: 1 byte di lunghezza e poi il testo, UTF-8)
//   4   quanti campioni (uno ogni 60 passi, il primo al passo 1)
//   1   quanti campi; per ognuno: t sigla, 8 passo, 8 zero
//       i campioni: per campo, tutti di seguito, 2 byte l'uno
//   2   quanti eventi; per ognuno: 4 passo, 1 tipo, t nome
//   2   quanti radar; per ognuno: t nome, poi due elenchi (in traccia, sotto tiro): 2 quanti tratti, e per tratto 4 il primo passo e 4 l'ultimo
//   8   il controllo: FNV-1a a 64 bit di tutti i byte prima

#include "telemetria_volo.hpp"

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>

#include "difesa.hpp"
#include "fatti_sortita.hpp"
#include "missione.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

constexpr char MAGIA[8] = {'P', 'R', 'Z', 'T', 'E', 'L', 0x1A, 0x0A};
constexpr std::uint32_t IN_ARIA_PASSI = 180;           // tre secondi: un rimbalzo non è un decollo
constexpr std::size_t FILE_MASSIMO = 64u << 20;
constexpr std::uint32_t CAMPIONI_MASSIMI = 1u << 20;   // dodici giorni

std::uint64_t fnv(const std::uint8_t* b, std::size_t n) {
    std::uint64_t h = 0xCBF29CE484222325u;
    for (std::size_t i = 0; i < n; ++i) h = (h ^ b[i]) * 0x100000001B3u;
    return h;
}

struct Scrittore {
    std::vector<std::uint8_t> b;
    void n(std::uint64_t v, int byte) {
        for (int i = 0; i < byte; ++i) b.push_back(static_cast<std::uint8_t>(v >> (8 * i)));
    }
    void d(double v) { n(std::bit_cast<std::uint64_t>(v), 8); }
    void t(const std::string& s) {
        // mai a metà di una lettera
        std::size_t k = std::min<std::size_t>(s.size(), 255);
        while (k > 0 && k < s.size() && (static_cast<unsigned char>(s[k]) & 0xC0) == 0x80) --k;
        n(k, 1);
        b.insert(b.end(), s.begin(), s.begin() + static_cast<std::ptrdiff_t>(k));
    }
};

// Legge senza mai uscire: finiti i byte dà zeri, e lo dice
struct Lettore {
    const std::vector<std::uint8_t>& b;
    std::size_t fine, i = 0;
    bool male = false;
    bool ce_ne(std::size_t quanti) {
        if (quanti > fine - i) male = true;
        return !male;
    }
    std::uint64_t n(int byte) {
        if (!ce_ne(static_cast<std::size_t>(byte))) return 0;
        std::uint64_t v = 0;
        for (int k = 0; k < byte; ++k) v |= static_cast<std::uint64_t>(b[i++]) << (8 * k);
        return v;
    }
    double d() { return std::bit_cast<double>(n(8)); }
    std::string t() {
        const auto k = static_cast<std::size_t>(n(1));
        if (!ce_ne(k)) return {};
        std::string s(b.begin() + static_cast<std::ptrdiff_t>(i), b.begin() + static_cast<std::ptrdiff_t>(i + k));
        i += k;
        return s;
    }
};

std::string cambia_estensione(const std::string& nastro, const char* e) {
    std::filesystem::path p(nastro);
    p.replace_extension(e);
    return p.string();
}

}  // namespace

bool scrivi_intero(const std::string& file, const char* dati, std::size_t n, std::string* perche) {
    const auto no = [&](const char* p) {
        if (perche) *perche = file + ": " + p;
        return false;
    };
    std::error_code e;
    const std::filesystem::path provvisorio(file + ".nuovo");
    {
        std::ofstream f(provvisorio, std::ios::binary | std::ios::trunc);
        if (!f) return no("non riesco a scriverlo");
        f.write(dati, static_cast<std::streamsize>(n));
        f.close();
        if (!f) {
            std::filesystem::remove(provvisorio, e);
            return no("non è stato scritto per intero (disco pieno?)");
        }
    }
    std::filesystem::rename(provvisorio, file, e);
    if (!e) return true;
    std::error_code e2;
    std::filesystem::remove(provvisorio, e2);
    return no("non riesco a dargli il suo nome");
}

const DatiCampoTel& dati_campo(CampoTel c) {
    // Le portate sono state misurate sui 109 nastri di riferimento (nodo 121): il manuale, volume 2, ha la tabella
    static constexpr DatiCampoTel CAMPI[N_CAMPI_TEL] = {
        {"x", "m", 8.0, -262136.0, 0},
        {"y", "m", 8.0, -262136.0, 0},
        {"quota", "m", 1.0 / 3.0, -500.0, 0},
        {"sul_suolo", "m", 1.0 / 3.0, -500.0, 0},
        {"vi", "km/h", 0.04, 0.0, 0},
        {"mach", "", 0.0004, 0.0, 2},
        {"variometro", "m/s", 0.02, -655.0, 1},
        {"carico", "g", 0.004, -131.0, 1},
        {"incidenza", "gradi", 0.02, -655.0, 1},
        {"rollio", "gradi", 0.04, -1310.0, 0},
        {"beccheggio", "gradi", 0.02, -655.0, 1},
        {"prua", "gradi", 0.04, 0.0, 0},
        {"giri", "%", 0.02, 0.0, 1},
        {"postbruciatore", "%", 0.04, 0.0, 0},
        {"carburante", "kg", 0.2, 0.0, 0},
        {"tracce", "radar", 1.0, 0.0, 0},
        {"illuminato", "radar", 1.0, 0.0, 0},
        {"beryoza", "radar", 1.0, 0.0, 0},
    };
    return CAMPI[static_cast<std::size_t>(c)];
}

// --- i dati ---

TelemetriaVolo::TelemetriaVolo() {
    for (int c = 0; c < N_CAMPI_TEL; ++c) campi[static_cast<std::size_t>(c)].passo = dati_campo(static_cast<CampoTel>(c)).passo, campi[static_cast<std::size_t>(c)].zero = dati_campo(static_cast<CampoTel>(c)).zero;
}

std::optional<double> TelemetriaVolo::valore(CampoTel c, int i) const {
    const CampoLetto& q = campi[static_cast<std::size_t>(c)];
    if (i < 0 || i >= static_cast<int>(q.codici.size())) return {};
    const std::uint16_t k = q.codici[static_cast<std::size_t>(i)];
    if (k == ASSENTE) return {};
    return q.zero + q.passo * (std::clamp(k, PRIMO, ULTIMO) - PRIMO);
}

int TelemetriaVolo::taglio(CampoTel c, int i) const {
    const auto& q = campi[static_cast<std::size_t>(c)].codici;
    if (i < 0 || i >= static_cast<int>(q.size())) return 0;
    return q[static_cast<std::size_t>(i)] == SOTTO ? -1 : q[static_cast<std::size_t>(i)] == SOPRA ? 1 : 0;
}

int TelemetriaVolo::campione_a(std::uint32_t passo) const {
    return std::clamp(static_cast<int>((static_cast<std::int64_t>(passo) - 1 + 30) / 60), 0, std::max(campioni() - 1, 0));
}

double TelemetriaVolo::secondi_di(const std::vector<Tratto>& v) const {
    std::uint64_t n = 0;
    for (const Tratto& q : v) n += q.a - q.da + 1;
    return static_cast<double>(n) * passo_s;
}

std::string TelemetriaVolo::chiave() const { return chiave_sortita(impronta, passi, seme, missione); }

void TelemetriaVolo::aggiungi(const CampioneVolo& q) {
    const double v[N_CAMPI_TEL] = {q.x, q.y, q.z, static_cast<double>(q.z) - q.suolo, q.ias * 3.6, q.mach, q.vz, q.nz, q.alfa, q.rollio, q.becc, q.prua, q.giri * 100.0, q.pb * 100.0, q.carb,
                                   static_cast<double>(q.tracce), static_cast<double>(q.illuminato), static_cast<double>(q.minacce)};
    for (std::size_t c = 0; c < N_CAMPI_TEL; ++c) {
        CampoLetto& k = campi[c];
        std::uint16_t codice = ASSENTE;
        if (std::isfinite(v[c])) {
            const double n = std::round((v[c] - k.zero) / k.passo) + PRIMO;
            codice = n < PRIMO ? SOTTO : n > ULTIMO ? SOPRA : static_cast<std::uint16_t>(n);
        }
        k.codici.push_back(codice);
    }
}

std::vector<std::uint8_t> TelemetriaVolo::in_byte() const {
    Scrittore s;
    s.b.reserve(static_cast<std::size_t>(campioni()) * N_CAMPI_TEL * 2 + 1024);
    s.b.insert(s.b.end(), std::begin(MAGIA), std::end(MAGIA));
    s.n(VERSIONE, 4);
    const std::size_t dove = s.b.size();
    s.n(0, 4);
    s.n(impronta, 8), s.n(seme, 8), s.n(passi, 4), s.d(passo_s), s.t(missione);
    s.n(static_cast<std::uint64_t>(campioni()), 4);
    s.n(N_CAMPI_TEL, 1);
    for (int c = 0; c < N_CAMPI_TEL; ++c) s.t(dati_campo(static_cast<CampoTel>(c)).sigla), s.d(campi[static_cast<std::size_t>(c)].passo), s.d(campi[static_cast<std::size_t>(c)].zero);
    for (const CampoLetto& c : campi)
        for (const std::uint16_t k : c.codici) s.n(k, 2);
    const std::size_t ne = std::min<std::size_t>(eventi.size(), 65535);
    s.n(ne, 2);
    for (std::size_t i = 0; i < ne; ++i) s.n(eventi[i].passo, 4), s.n(static_cast<std::uint64_t>(eventi[i].tipo), 1), s.t(eventi[i].nome);
    const std::size_t nr = std::min<std::size_t>(radar.size(), 65535);
    s.n(nr, 2);
    for (std::size_t i = 0; i < nr; ++i) {
        s.t(radar[i].nome);
        for (const std::vector<Tratto>* v : {&radar[i].traccia, &radar[i].tiro}) {
            const std::size_t n = std::min<std::size_t>(v->size(), 65535);
            s.n(n, 2);
            for (std::size_t k = 0; k < n; ++k) s.n((*v)[k].da, 4), s.n((*v)[k].a, 4);
        }
    }
    const std::uint64_t lunga = s.b.size() + 8;
    for (std::size_t i = 0; i < 4; ++i) s.b[dove + i] = static_cast<std::uint8_t>(lunga >> (8 * i));
    s.n(fnv(s.b.data(), s.b.size()), 8);
    return s.b;
}

LetturaTel tel_da_byte(const std::vector<std::uint8_t>& b, const std::string& chiave) {
    using S = LetturaTel::Stato;
    const auto e = [](S s) { return LetturaTel{s, {}}; };
    // il principio di un nostro file, anche di zero byte, è un file tronco; un altro principio è di qualcun altro
    const bool nostro = std::equal(b.begin(), b.begin() + static_cast<std::ptrdiff_t>(std::min(b.size(), sizeof MAGIA)), std::begin(MAGIA), [](std::uint8_t x, auto y) { return x == static_cast<std::uint8_t>(y); });
    if (!nostro) return e(S::estranea);
    if (b.size() < sizeof MAGIA) return e(S::rovinata);
    if (b.size() < 24) return e(S::rovinata);
    Lettore l{b, b.size() - 8, sizeof MAGIA};
    const std::uint64_t versione = l.n(4), lunga = l.n(4);
    // il controllo prima di tutto: di un file rovinato non si crede nemmeno la versione
    std::uint64_t scritto = 0;
    for (std::size_t i = 0; i < 8; ++i) scritto |= static_cast<std::uint64_t>(b[b.size() - 8 + i]) << (8 * i);
    if (lunga != b.size() || scritto != fnv(b.data(), b.size() - 8)) return e(S::rovinata);
    if (versione > static_cast<std::uint64_t>(TelemetriaVolo::VERSIONE)) return e(S::futura);
    if (versione == 0) return e(S::rovinata);
    LetturaTel o;
    TelemetriaVolo& t = o.t;
    t.impronta = l.n(8), t.seme = l.n(8), t.passi = static_cast<std::uint32_t>(l.n(4)), t.passo_s = l.d(), t.missione = l.t();
    const std::uint64_t n = l.n(4);
    if (l.male || !(t.passo_s > 0.001 && t.passo_s < 1.0) || n > CAMPIONI_MASSIMI || n != (static_cast<std::uint64_t>(t.passi) + 59) / 60 || l.n(1) != N_CAMPI_TEL) return e(S::rovinata);
    for (int c = 0; c < N_CAMPI_TEL; ++c) {
        TelemetriaVolo::CampoLetto& q = t.campi[static_cast<std::size_t>(c)];
        if (l.t() != dati_campo(static_cast<CampoTel>(c)).sigla) return e(S::rovinata);
        q.passo = l.d(), q.zero = l.d();
        if (!(q.passo > 1e-9 && q.passo < 1e6) || !(std::abs(q.zero) < 1e9)) return e(S::rovinata);
    }
    if (!l.ce_ne(static_cast<std::size_t>(n) * N_CAMPI_TEL * 2)) return e(S::rovinata);
    for (auto& c : t.campi) {
        c.codici.resize(static_cast<std::size_t>(n));
        for (std::uint16_t& k : c.codici) k = static_cast<std::uint16_t>(l.n(2));
    }
    const std::uint64_t eventi = l.n(2);
    for (std::uint64_t i = 0; i < eventi && !l.male; ++i) {
        TelemetriaVolo::Evento q;
        q.passo = static_cast<std::uint32_t>(l.n(4));
        const std::uint64_t tipo = l.n(1);
        q.nome = l.t();
        if (tipo >= N_EVENTI_TEL || q.passo > t.passi || (!t.eventi.empty() && q.passo < t.eventi.back().passo)) return e(S::rovinata);
        q.tipo = static_cast<EventoTel>(tipo);
        t.eventi.push_back(std::move(q));
    }
    const std::uint64_t radar = l.n(2);
    for (std::uint64_t i = 0; i < radar && !l.male; ++i) {
        TelemetriaVolo::RadarTel r;
        r.nome = l.t();
        for (std::vector<TelemetriaVolo::Tratto>* v : {&r.traccia, &r.tiro}) {
            const std::uint64_t k = l.n(2);
            if (!l.ce_ne(static_cast<std::size_t>(k) * 8)) return e(S::rovinata);
            for (std::uint64_t j = 0; j < k; ++j) {
                TelemetriaVolo::Tratto q;
                q.da = static_cast<std::uint32_t>(l.n(4)), q.a = static_cast<std::uint32_t>(l.n(4));
                if (q.da == 0 || q.a < q.da || q.a > t.passi || (!v->empty() && q.da <= v->back().a)) return e(S::rovinata);
                v->push_back(q);
            }
        }
        t.radar.push_back(std::move(r));
    }
    if (l.male || l.i != l.fine) return e(S::rovinata);
    if (!chiave.empty() && t.chiave() != chiave) return e(S::di_altro);
    o.stato = S::buona;
    return o;
}

LetturaTel leggi_tel(const std::string& file, const std::string& chiave) {
    using S = LetturaTel::Stato;
    std::error_code e;
    const auto tipo = std::filesystem::status(file, e).type();
    if (tipo == std::filesystem::file_type::not_found || file.empty()) return {};
    if (tipo != std::filesystem::file_type::regular) return {S::illeggibile, {}};
    const auto grande = std::filesystem::file_size(file, e);
    if (e || grande > FILE_MASSIMO) return {e ? S::illeggibile : S::estranea, {}};
    std::ifstream f(file, std::ios::binary);
    if (!f) return {S::illeggibile, {}};
    std::vector<std::uint8_t> b(static_cast<std::size_t>(grande));
    f.read(reinterpret_cast<char*>(b.data()), static_cast<std::streamsize>(b.size()));
    b.resize(static_cast<std::size_t>(std::max<std::streamsize>(f.gcount(), 0)));
    return tel_da_byte(b, chiave);
}

std::string perche_non_si_usa(LetturaTel::Stato s) {
    using S = LetturaTel::Stato;
    switch (s) {
        case S::buona: return "";
        case S::manca: return "NON C'È";
        case S::illeggibile: return "C'È, MA NON SI APRE";
        case S::estranea: return "NON È UN FILE DI TELEMETRIA";
        case S::futura: return "È DI UNA VERSIONE PIÙ NUOVA DEL GIOCO";
        case S::rovinata: return "È ROVINATO O INCOMPLETO";
        case S::di_altro: return "È DI UN ALTRO NASTRO";
    }
    return "";
}

std::string file_tel(const std::string& nastro) { return cambia_estensione(nastro, ".tel"); }
std::string file_csv(const std::string& nastro) { return cambia_estensione(nastro, ".csv"); }

bool salva_tel(const TelemetriaVolo& t, const std::string& file, std::string* perche) {
    const std::vector<std::uint8_t> b = t.in_byte();
    return scrivi_intero(file, reinterpret_cast<const char*>(b.data()), b.size(), perche);
}

// --- gli eventi ---

const char* nome_evento(EventoTel e) {
    static constexpr const char* NOMI[N_EVENTI_TEL] = {"INIZIO", "DECOLLO", "A TERRA", "AEREO PERSO", "OLTRE IL CONFINE", "DI QUA DAL CONFINE", "SGANCIO", "PRIMA TRACCIA", "PRIMO TIRO", "FINE"};
    return NOMI[static_cast<std::size_t>(e)];
}

std::string evento_in_chiaro(const TelemetriaVolo::Evento& e) { return std::string(nome_evento(e.tipo)) + (e.nome.empty() ? "" : (e.tipo == EventoTel::visto || e.tipo == EventoTel::illuminato ? ": " : " ") + e.nome); }

std::optional<double> consumo_al_minuto(const TelemetriaVolo& t, int i) {
    if (i < 60) return {};
    const auto a = t.valore(CampoTel::carburante, i - 60), b = t.valore(CampoTel::carburante, i);
    if (!a || !b) return {};
    return *a - *b;
}

// --- il .csv ---
//
// Come lo apre senza domande un foglio di calcolo in italiano: punto e virgola fra le colonne, virgola nei decimali, UTF-8 col suo segno in testa, righe chiuse
// da ritorno a capo e fine riga. Prima i campioni, uno per riga; poi una riga vuota e gli eventi, con le loro colonne

namespace {

std::string con_virgola(double v, int decimali) {
    char b[64];
    std::snprintf(b, sizeof b, "%.*f", decimali, v);
    std::string s = b;
    std::replace(s.begin(), s.end(), '.', ',');
    return s.find_first_not_of("-0,") == std::string::npos && s[0] == '-' ? s.substr(1) : s;   // mai «-0,0»
}

std::string cella(const std::string& s) {
    if (s.find_first_of(";\"\r\n") == std::string::npos) return s;
    std::string o = "\"";
    for (const char c : s) o += c == '"' ? std::string("\"\"") : std::string(1, c);
    return o + "\"";
}

}  // namespace

std::string in_csv(const TelemetriaVolo& t) {
    // quanti decimali: quelli che il passo del campo sa dire
    static constexpr int DECIMALI[N_CAMPI_TEL] = {0, 0, 1, 1, 2, 4, 2, 3, 2, 2, 2, 2, 2, 2, 1, 0, 0, 0};
    std::string o = "\xEF\xBB\xBFtempo (s)";
    for (int c = 0; c < N_CAMPI_TEL; ++c) {
        const DatiCampoTel& d = dati_campo(static_cast<CampoTel>(c));
        o += std::string(";") + d.sigla + (d.unita[0] ? std::string(" (") + d.unita + ")" : std::string());
    }
    o += ";consumo nel minuto prima (kg)\r\n";
    for (int i = 0; i < t.campioni(); ++i) {
        o += con_virgola(t.tempo(i), 2);
        for (int c = 0; c < N_CAMPI_TEL; ++c) {
            const auto v = t.valore(static_cast<CampoTel>(c), i);
            o += ";" + (v ? con_virgola(*v, DECIMALI[c]) : std::string());   // quello che non c'è resta vuoto
        }
        const auto k = consumo_al_minuto(t, i);
        o += ";" + (k ? con_virgola(*k, 1) : std::string()) + "\r\n";
    }
    o += "\r\nevento;da (s);a (s);durata (s);che cosa\r\n";
    const auto riga = [&](const std::string& e, double da, double a, const std::string& nome) { o += cella(e) + ";" + con_virgola(da, 2) + ";" + con_virgola(a, 2) + ";" + con_virgola(a - da, 2) + ";" + cella(nome) + "\r\n"; };
    for (const auto& e : t.eventi) riga(nome_evento(e.tipo), t.secondi(e.passo), t.secondi(e.passo), e.nome);
    for (const auto& r : t.radar) {
        for (const auto& q : r.traccia) riga("IN TRACCIA", t.secondi(q.da - 1), t.secondi(q.a), r.nome);
        for (const auto& q : r.tiro) riga("SOTTO TIRO", t.secondi(q.da - 1), t.secondi(q.a), r.nome);
    }
    return o;
}

bool salva_csv(const TelemetriaVolo& t, const std::string& file, std::string* perche) {
    const std::string s = in_csv(t);
    return scrivi_intero(file, s.data(), s.size(), perche);
}

// --- la raccolta ---

void RaccoltaTelemetria::azzera(const std::string& dati, const Terreno& terreno) {
    RaccoltaTelemetria nuova;
    nuova.accesa_ = accesa_;
    if (const std::string f = dati + "/traffico_aereo/rete.toml"; std::filesystem::exists(f)) nuova.confine_ = ConfineInterno::carica(f, terreno);
    *this = std::move(nuova);
}

void RaccoltaTelemetria::passo(const Missione& m, const VoloProva& v) {
    if (!accesa_) return;
    ++passi_;
    if (m.telemetria().size() > static_cast<std::size_t>(t_.campioni())) t_.aggiungi(m.telemetria().back());
    const auto& s = v.aereo().stato();
    const bool oltre = !confine_.linea.empty() && !confine_.a_est(s.x, s.y);
    if (passi_ == 1) {
        terra_ = v.a_terra(), oltre_ = oltre, armi_ = v.armi_sganciate().size();
        evento(EventoTel::inizio, 1);
    }
    // a terra e in aria: un rimbalzo non è un decollo, e la toccata è la prima
    if (v.a_terra()) {
        if (!terra_ && !v.schiantato()) evento(EventoTel::atterraggio, passi_);
        terra_ = true, in_aria_da_ = 0;
    } else if (terra_) {
        if (in_aria_da_ == 0) in_aria_da_ = passi_;
        if (passi_ - in_aria_da_ >= IN_ARIA_PASSI) evento(EventoTel::decollo, in_aria_da_), terra_ = false, in_aria_da_ = 0;
    }
    if (v.schiantato() && !schianto_) schianto_ = true, evento(EventoTel::schianto, passi_);
    if (oltre != oltre_) oltre_ = oltre, evento(oltre ? EventoTel::oltre : EventoTel::di_qua, passi_);
    for (; armi_ < v.armi_sganciate().size(); ++armi_) evento(EventoTel::sgancio, passi_, v.armi_sganciate()[armi_]);
    // Chi ci tiene: la missione somma i secondi di ogni radar passo per passo; se sono cresciuti, in questo passo ci aveva. Così i tratti e il totale del
    // debriefing vengono dallo stesso conto
    const auto& es = m.esposizione();
    const DifesaAerea* d = v.difesa();
    for (std::size_t i = 0; i < es.size(); ++i) {
        if (i == radar_.size()) radar_.push_back({{es[i].radar, {}, {}}, 0.0, false});
        RadarAperto& r = radar_[i];
        if (es[i].secondi > r.secondi) {
            r.secondi = es[i].secondi;
            if (r.r.traccia.empty() || r.r.traccia.back().a + 1 != passi_) {
                if (r.r.traccia.empty()) evento(EventoTel::visto, passi_, r.r.nome);
                r.r.traccia.push_back({passi_, passi_});
            } else {
                r.r.traccia.back().a = passi_;
            }
        }
        if (d && i < d->radar().size() && d->radar()[i]->emette_su(1)) {
            if (r.r.tiro.empty() || r.r.tiro.back().a + 1 != passi_) {
                if (r.r.tiro.empty()) evento(EventoTel::illuminato, passi_, r.r.nome);
                r.r.tiro.push_back({passi_, passi_});
            } else {
                r.r.tiro.back().a = passi_;
            }
        }
    }
}

TelemetriaVolo RaccoltaTelemetria::finita(std::uint64_t impronta, std::uint32_t passi, std::uint64_t seme, const std::string& missione, double passo_s) const {
    TelemetriaVolo t = t_;
    t.impronta = impronta, t.passi = passi, t.seme = seme, t.missione = missione, t.passo_s = passo_s;
    if (passi > 0) t.eventi.push_back({passi, EventoTel::fine, {}});
    // il decollo si conosce tre secondi dopo
    std::stable_sort(t.eventi.begin(), t.eventi.end(), [](const TelemetriaVolo::Evento& a, const TelemetriaVolo::Evento& b) { return a.passo < b.passo; });
    for (const RadarAperto& r : radar_)
        if (!r.r.traccia.empty() || !r.r.tiro.empty()) t.radar.push_back(r.r);
    return t;
}

}  // namespace prizrak
