#include "libretto.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <system_error>

namespace prizrak {

namespace {

const std::string TESTA = "PRIZRAK LIBRETTO ";
const std::string TRONCA = "|tronca=1";   // in fondo a una riga lasciata a metà da un guasto, quando se ne aggiunge un'altra dopo

const std::string SEPARATORI = "%:;,";      // dei campi composti: nei nomi si scrivono «%25», «%3A», «%3B», «%2C»

std::optional<double> un_numero(const std::string& s) {
    double x = 0.0;
    if (s.empty()) return {};
    const auto r = std::from_chars(s.data(), s.data() + s.size(), x);
    if (r.ec != std::errc{} || r.ptr != s.data() + s.size() || !std::isfinite(x)) return {};
    return x;
}

std::vector<std::string> a_pezzi(const std::string& s, char separatore) {
    std::vector<std::string> o;
    for (std::size_t p = 0;;) {
        const std::size_t q = s.find(separatore, p);
        o.push_back(s.substr(p, q == std::string::npos ? q : q - p));
        if (q == std::string::npos) return o;
        p = q + 1;
    }
}

std::string prima_riga() { return TESTA + std::to_string(FORMATO_LIBRETTO) + "\n"; }

std::string protetto(const std::string& s) {
    std::string o;
    for (const char c : s) switch (c) {
            case '\\': o += "\\\\"; break;
            case '|': o += "\\p"; break;
            case '\n': o += "\\n"; break;
            case '\r': o += "\\r"; break;
            case '\0': o += "\\0"; break;
            default: o += c;
        }
    return o;
}

std::string in_chiaro(const std::string& s) {
    std::string o;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '\\' || i + 1 == s.size()) {
            o += s[i];
            continue;
        }
        switch (const char c = s[++i]) {
            case '\\': o += '\\'; break;
            case 'p': o += '|'; break;
            case 'n': o += '\n'; break;
            case 'r': o += '\r'; break;
            case '0': o += '\0'; break;
            default: o += '\\', o += c;   // di una versione futura: com'è
        }
    }
    return o;
}

RigaLibretto riga_da_testo(const std::string& s) {
    RigaLibretto r;
    std::size_t p = s.find('|');
    r.genere = s.substr(0, p);
    while (p != std::string::npos) {
        const std::size_t q = s.find('|', p + 1);
        const std::string c = s.substr(p + 1, q == std::string::npos ? q : q - p - 1);
        const std::size_t u = c.find('=');
        // un pezzo senza «=» si tiene com'è, col nome vuoto: in_testo lo riscrive uguale
        if (u == std::string::npos) r.campi.emplace_back(std::string{}, in_chiaro(c));
        else r.campi.emplace_back(c.substr(0, u), in_chiaro(c.substr(u + 1)));
        p = q;
    }
    return r;
}

bool finisce_con(const std::string& s, const std::string& f) { return s.size() >= f.size() && s.compare(s.size() - f.size(), f.size(), f) == 0; }

bool leggi_tutto(const std::string& file, std::string& testo) {
    std::error_code e;
    if (!std::filesystem::is_regular_file(file, e)) return false;   // una cartella o un dispositivo con quel nome
    std::ifstream f(file, std::ios::binary);
    if (!f) return false;
    testo.assign((std::istreambuf_iterator<char>(f)), {});
    return !f.bad();
}

// Il testo com'è, e che cosa ci si legge
Libretto carica(const std::string& file, std::string& testo) { return leggi_tutto(file, testo) ? Libretto::da_testo(testo) : Libretto::leggi(file); }

// Le righe della testa mancante e la riga nuova, in una scrittura sola in fondo al file
EsitoScrittura in_fondo(const std::string& file, const Libretto& l, const std::string& testo, const std::string& riga, std::string* perche) {
    const auto no = [&](EsitoScrittura e, const std::string& p) {
        if (perche) *perche = p;
        return e;
    };
    switch (l.stato) {
        case Libretto::Stato::futuro: return no(EsitoScrittura::negata, file + ": è di un formato più nuovo (" + std::to_string(l.formato) + "), non ci scrivo");
        case Libretto::Stato::estraneo: return no(EsitoScrittura::negata, file + ": non è un libretto, non ci scrivo");
        case Libretto::Stato::illeggibile: return no(EsitoScrittura::fallita, file + ": non riesco a leggerlo");
        default: break;
    }
    std::string s;
    if (l.stato == Libretto::Stato::nuovo) {
        s = prima_riga().substr(testo.size());   // il resto della prima riga: tutta, se il file è vuoto
    } else if (testo.back() != '\n') {
        s = TRONCA + "\n";
    }
    s += riga + "\n";
    std::error_code e;
    if (const auto cartella = std::filesystem::path(file).parent_path(); !cartella.empty()) std::filesystem::create_directories(cartella, e);
    std::ofstream f(file, std::ios::binary | std::ios::app);
    if (!f) return no(EsitoScrittura::fallita, file + ": non riesco a scriverci");
    f.write(s.data(), static_cast<std::streamsize>(s.size()));
    f.close();
    if (!f) return no(EsitoScrittura::fallita, file + ": la riga non è stata scritta per intero (disco pieno?)");
    return EsitoScrittura::scritta;
}

// I caratteri di un testo UTF-8; niente se non lo è (byte sciolti, forme più lunghe del dovuto, surrogati)
std::optional<std::u32string> da_utf8(const std::string& s) {
    std::u32string o;
    for (std::size_t i = 0; i < s.size();) {
        const auto b = static_cast<unsigned char>(s[i]);
        const std::size_t n = b < 0x80 ? 1 : (b & 0xE0) == 0xC0 ? 2 : (b & 0xF0) == 0xE0 ? 3 : (b & 0xF8) == 0xF0 ? 4 : 0;
        if (n == 0 || i + n > s.size()) return {};
        char32_t c = n == 1 ? b : b & (0xFFu >> (n + 1));
        for (std::size_t k = 1; k < n; ++k) {
            const auto q = static_cast<unsigned char>(s[i + k]);
            if ((q & 0xC0) != 0x80) return {};
            c = c << 6 | (q & 0x3Fu);
        }
        constexpr char32_t MINIMO[5] = {0, 0, 0x80, 0x800, 0x10000};
        if (c < MINIMO[n] || c > 0x10FFFF || (c >= 0xD800 && c < 0xE000)) return {};
        o += c;
        i += n;
    }
    return o;
}

// La minuscola di una lettera latina (coi suoi accenti), greca o cirillica; il resto com'è. Una tabella nostra, uguale su ogni computer: quella del sistema
// dipende dalla lingua impostata
char32_t minuscola(char32_t c) {
    const auto fra = [c](char32_t a, char32_t b) { return c >= a && c <= b; };
    const auto pari = [c] { return c % 2 == 0 ? c + 1 : c; };       // nelle coppie maiuscola e minuscola una accanto all'altra
    const auto dispari = [c] { return c % 2 == 1 ? c + 1 : c; };
    if (fra(U'A', U'Z') || (fra(0xC0, 0xDE) && c != 0xD7) || (fra(0x391, 0x3A9) && c != 0x3A2) || fra(0x410, 0x42F)) return c + 0x20;
    if (c == 0x130) return U'i';                                    // İ
    if (fra(0x100, 0x137) && c != 0x131) return pari();
    if (fra(0x139, 0x148)) return dispari();
    if (fra(0x14A, 0x177)) return pari();
    if (c == 0x178) return 0xFF;                                    // Ÿ
    if (fra(0x179, 0x17E)) return dispari();
    if (fra(0x1E00, 0x1E95) || fra(0x1EA0, 0x1EFF)) return pari();
    if (c == 0x386) return 0x3AC;                                   // le greche con l'accento, e la sigma finale
    if (fra(0x388, 0x38A)) return c + 37;
    if (c == 0x38C) return 0x3CC;
    if (fra(0x38E, 0x38F)) return c + 63;
    if (c == 0x3C2) return 0x3C3;
    if (fra(0x400, 0x40F)) return c + 0x50;
    if (fra(0x460, 0x481) || fra(0x48A, 0x4BF) || fra(0x4D0, 0x52F)) return pari();
    if (c == 0x4C0) return 0x4CF;
    if (fra(0x4C1, 0x4CE)) return dispari();
    return c;
}

std::string ore_e_minuti(double ore) {
    const long m = std::lround(ore * 60.0);
    char b[32];
    std::snprintf(b, sizeof b, "%ld:%02ld", m / 60, m % 60);
    return b;
}

}  // namespace

std::optional<std::string> nome_valido(const std::string& nome, std::string* perche) {
    const auto no = [perche](const char* p) {
        if (perche) *perche = p;
        return std::nullopt;
    };
    const std::size_t a = nome.find_first_not_of(' '), b = nome.find_last_not_of(' ');
    if (a == std::string::npos) return no("il nome è vuoto");
    const std::string o = nome.substr(a, b - a + 1);
    const auto lettere = da_utf8(o);
    if (!lettere) return no("il nome non è scritto in UTF-8");
    for (const char32_t c : *lettere) {
        if (c == U'|') return no("nel nome non può esserci «|»");
        if (c < 0x20 || (c >= 0x7F && c < 0xA0) || c == 0x2028 || c == 0x2029) return no("nel nome non possono esserci a capo o altri caratteri di controllo");
    }
    if (lettere->size() > static_cast<std::size_t>(NOME_MASSIMO)) return no("il nome è più lungo di 24 caratteri");
    return o;
}

bool stesso_nome(const std::string& a, const std::string& b) {
    const auto x = da_utf8(a), y = da_utf8(b);
    if (!x || !y) return a == b;
    return std::equal(x->begin(), x->end(), y->begin(), y->end(), [](char32_t p, char32_t q) { return minuscola(p) == minuscola(q); });
}

std::string numero_libretto(double x) {
    if (!std::isfinite(x)) x = 0.0;
    char b[400];
    const auto r = std::to_chars(b, b + sizeof b, x, std::chars_format::fixed, 3);
    std::string s(b, r.ptr);
    while (s.back() == '0') s.pop_back();
    if (s.back() == '.') s.pop_back();
    return s == "-0" ? "0" : s;
}

std::optional<double> da_numero_libretto(const std::string& s) { return un_numero(s); }

std::optional<double> VoceLibretto::numero(std::size_t parte) const {
    if (parte >= parti.size() || parti[parte].empty()) return {};
    return parti[parte].front();
}

std::string in_voci(const std::vector<VoceLibretto>& voci) {
    std::string o;
    for (const VoceLibretto& v : voci) {
        if (v.nome.empty()) continue;
        if (!o.empty()) o += ';';
        for (const char c : v.nome) {
            if (SEPARATORI.find(c) == std::string::npos) {
                o += c;
                continue;
            }
            char b[4];
            std::snprintf(b, sizeof b, "%%%02X", static_cast<unsigned>(static_cast<unsigned char>(c)));
            o += b;
        }
        std::size_t n = v.parti.size();
        while (n > 0 && v.parti[n - 1].empty()) --n;
        for (std::size_t i = 0; i < n; ++i) {
            o += ':';
            for (std::size_t k = 0; k < v.parti[i].size(); ++k) o += (k > 0 ? "," : "") + numero_libretto(v.parti[i][k]);
        }
    }
    return o;
}

std::vector<VoceLibretto> da_voci(const std::string& campo) {
    std::vector<VoceLibretto> o;
    for (const std::string& s : a_pezzi(campo, ';')) {
        const std::vector<std::string> pezzi = a_pezzi(s, ':');
        VoceLibretto v;
        const std::string& n = pezzi.front();
        for (std::size_t i = 0; i < n.size(); ++i) {
            unsigned c = 0;
            if (n[i] == '%' && i + 2 < n.size() && std::from_chars(n.data() + i + 1, n.data() + i + 3, c, 16).ptr == n.data() + i + 3) v.nome += static_cast<char>(c), i += 2;
            else v.nome += n[i];
        }
        bool buona = !v.nome.empty();
        for (std::size_t i = 1; i < pezzi.size() && buona; ++i) {
            std::vector<double>& parte = v.parti.emplace_back();
            if (pezzi[i].empty()) continue;
            for (const std::string& q : a_pezzi(pezzi[i], ',')) {
                const auto x = un_numero(q);
                if (x) parte.push_back(*x);
                buona = buona && x.has_value();
            }
        }
        if (buona) o.push_back(std::move(v));
    }
    return o;
}

const std::string* RigaLibretto::testo(const std::string& campo) const {
    for (const auto& [k, v] : campi)
        if (k == campo) return &v;
    return nullptr;
}

std::optional<double> RigaLibretto::numero(const std::string& campo) const {
    const std::string* s = testo(campo);
    return s ? un_numero(*s) : std::nullopt;
}

std::optional<int> RigaLibretto::intero(const std::string& campo) const {
    const auto x = numero(campo);
    if (!x || std::abs(*x) > 2e9 || *x != std::floor(*x)) return {};
    return static_cast<int>(*x);
}

std::optional<bool> RigaLibretto::si_no(const std::string& campo) const {
    const auto x = numero(campo);
    if (!x) return {};
    return *x != 0.0;
}

void RigaLibretto::metti(const std::string& campo, std::string valore) {
    for (auto& [k, v] : campi)
        if (k == campo) {
            v = std::move(valore);
            return;
        }
    campi.emplace_back(campo, std::move(valore));
}

std::string RigaLibretto::in_testo() const {
    std::string s = genere;
    for (const auto& [k, v] : campi) s += "|" + (k.empty() ? std::string{} : k + "=") + protetto(v);
    return s;
}

Libretto Libretto::da_testo(const std::string& testo) {
    if (testo.rfind("\xEF\xBB\xBF", 0) == 0) return da_testo(testo.substr(3));   // il segno d'inizio che aggiunge qualche editor di testo
    Libretto l;
    if (prima_riga().rfind(testo, 0) == 0 && testo.size() < prima_riga().size()) {
        if (!testo.empty()) l.avvisi.push_back("la prima riga è a metà: il file non ha ancora voli");
        return l;
    }
    std::size_t p = testo.find('\n');
    std::string prima = testo.substr(0, p);
    if (!prima.empty() && prima.back() == '\r') prima.pop_back();
    int formato = 0;
    if (prima.rfind(TESTA, 0) == 0) {
        const char* a = prima.data() + TESTA.size();
        if (const auto r = std::from_chars(a, prima.data() + prima.size(), formato); r.ec != std::errc{} || r.ptr != prima.data() + prima.size()) formato = 0;
    }
    if (formato < 1) {
        l.stato = Stato::estraneo;
        l.avvisi.push_back("la prima riga non è quella di un libretto");
        return l;
    }
    l.formato = formato;
    l.stato = formato > FORMATO_LIBRETTO ? Stato::futuro : Stato::buono;
    if (l.stato == Stato::futuro) l.avvisi.push_back("formato " + std::to_string(formato) + ", più nuovo di questa versione: leggo quello che capisco");
    int n = 1;
    while (p != std::string::npos && p + 1 < testo.size()) {
        const std::size_t q = testo.find('\n', p + 1);
        std::string r = testo.substr(p + 1, q == std::string::npos ? q : q - p - 1);
        p = q;
        ++n;
        if (!r.empty() && r.back() == '\r') r.pop_back();   // un editor di testo di Windows
        if (r.empty()) continue;
        if (q == std::string::npos || finisce_con(r, TRONCA)) {
            ++l.saltate;
            l.avvisi.push_back("la riga " + std::to_string(n) + " è a metà: saltata");
            continue;
        }
        RigaLibretto riga = riga_da_testo(r);
        const std::string* chiave = riga.testo("chiave");
        if ((riga.genere == "S" || riga.genere == "V") && (!chiave || chiave->empty())) {
            ++l.saltate;
            l.avvisi.push_back("la riga " + std::to_string(n) + " non dice di quale volo parla: saltata");
            continue;
        }
        if (riga.genere == "N")
            if (const std::string* s = riga.testo("nome")) l.nome = *s;   // vale l'ultima
        l.righe.push_back(std::move(riga));
    }
    return l;
}

Libretto Libretto::leggi(const std::string& file) {
    std::string testo;
    if (leggi_tutto(file, testo)) return da_testo(testo);
    Libretto l;
    std::error_code e;
    if (std::filesystem::exists(file, e) || e) {
        l.stato = Stato::illeggibile;
        l.avvisi.push_back("il file c'è ma non si legge");
    }
    return l;
}

const RigaLibretto* Libretto::sortita(const std::string& chiave) const {
    for (const RigaLibretto& r : righe)
        if (r.genere == "S" && *r.testo("chiave") == chiave) return &r;
    return nullptr;
}

std::vector<RigaLibretto> Libretto::sortite() const {
    std::vector<RigaLibretto> o;
    std::map<std::string, std::size_t> dove;
    for (const RigaLibretto& r : righe) {
        if (r.genere == "S") {
            if (dove.emplace(*r.testo("chiave"), o.size()).second) o.push_back(r);
        } else if (r.genere == "V") {
            const auto it = dove.find(*r.testo("chiave"));
            if (it == dove.end()) continue;   // una rettifica di un volo che non c'è
            for (const auto& [k, v] : r.campi)
                if (k != "chiave") o[it->second].metti(k, v);
        }
    }
    return o;
}

EsitoScrittura aggiungi_sortita(const std::string& file, const RigaLibretto& riga, std::string* perche) {
    std::string testo;
    const Libretto l = carica(file, testo);
    if (const std::string* k = riga.testo("chiave"); k && l.sortita(*k)) return EsitoScrittura::gia_c_e;
    return in_fondo(file, l, testo, riga.in_testo(), perche);
}

EsitoScrittura aggiungi_rettifica(const std::string& file, const RigaLibretto& riga, std::string* perche) {
    std::string testo;
    const Libretto l = carica(file, testo);
    const std::string* chiave = riga.testo("chiave");
    const RigaLibretto* adesso = nullptr;
    const std::vector<RigaLibretto> tutte = l.sortite();
    for (const RigaLibretto& r : tutte)
        if (chiave && *r.testo("chiave") == *chiave) adesso = &r;
    if (!adesso) {
        if (perche) *perche = file + ": il volo da rettificare non c'è";
        return EsitoScrittura::negata;
    }
    RigaLibretto v;
    v.genere = "V";
    v.metti("chiave", *chiave);
    for (const auto& [k, x] : riga.campi)
        if (const std::string* era = adesso->testo(k); !era || *era != x) v.metti(k, x);
    if (v.campi.size() < 2) return EsitoScrittura::gia_c_e;
    return in_fondo(file, l, testo, v.in_testo(), perche);
}

EsitoScrittura aggiungi_obiettivi(const std::string& file, const std::vector<RigaLibretto>& righe, std::string* perche) {
    std::string testo, nuove;
    const Libretto l = carica(file, testo);
    std::set<std::pair<std::string, std::string>> presi;
    const auto quale = [](const RigaLibretto& r) {
        const std::string *o = r.testo("obiettivo"), *g = r.testo("grado");
        return std::pair{o ? *o : std::string{}, g ? *g : std::string{}};
    };
    for (const RigaLibretto& r : l.righe)
        if (r.genere == "O") presi.insert(quale(r));
    for (const RigaLibretto& r : righe)
        if (presi.insert(quale(r)).second) nuove += (nuove.empty() ? "" : "\n") + r.in_testo();
    return nuove.empty() ? EsitoScrittura::gia_c_e : in_fondo(file, l, testo, nuove, perche);
}

// --- i libretti di una cartella ---

namespace {

std::string a_numero(long n) {
    char b[24];
    std::snprintf(b, sizeof b, "%03ld", n);
    return b;
}

// I numeri dei file della cartella che si chiamano come un libretto, in ordine: che cosa c'è dentro non si guarda
std::vector<long> numeri_dei_file(const std::string& cartella) {
    std::vector<long> o;
    std::error_code e;
    for (std::filesystem::directory_iterator i(cartella, e), fine; !e && i != fine; i.increment(e))
        if (const auto f = i->path().filename(); f.extension() == ".txt" && numero_valido(f.stem().string())) o.push_back(std::stol(f.stem().string()));
    std::sort(o.begin(), o.end());
    return o;
}

}  // namespace

bool numero_valido(const std::string& numero) {
    if (numero.size() < 3 || numero.size() > 6 || !std::all_of(numero.begin(), numero.end(), [](char c) { return c >= '0' && c <= '9'; })) return false;
    const long n = std::stol(numero);
    return n > 0 && a_numero(n) == numero;   // «0001» sarebbe un secondo nome per lo stesso libretto
}

std::string file_del_libretto(const std::string& cartella, const std::string& numero) { return numero_valido(numero) ? cartella + "/" + numero + ".txt" : std::string{}; }

std::vector<VoceCartella> libretti(const std::string& cartella) {
    std::vector<VoceCartella> o;
    for (const long n : numeri_dei_file(cartella)) {
        VoceCartella v{a_numero(n), Libretto::leggi(file_del_libretto(cartella, a_numero(n)))};
        if (v.libretto.stato != Libretto::Stato::estraneo) o.push_back(std::move(v));
    }
    return o;
}

std::string libretto_in_uso(const std::string& cartella, const std::string& voluto) {
    const std::vector<VoceCartella> l = libretti(cartella);
    for (const VoceCartella& v : l)
        if (v.numero == voluto) return voluto;
    return l.empty() ? std::string{} : l.front().numero;
}

std::string numero_libero(const std::string& cartella) {
    const std::vector<long> n = numeri_dei_file(cartella);
    return a_numero(n.empty() ? 1 : n.back() + 1);
}

EsitoScrittura sortita_in_cartella(const std::string& cartella, std::string& numero, const RigaLibretto& riga, std::string* perche) {
    if (const std::string* k = riga.testo("chiave"))
        for (const VoceCartella& v : libretti(cartella))
            if (v.libretto.sortita(*k)) {
                numero = v.numero;
                return EsitoScrittura::gia_c_e;
            }
    if (!numero_valido(numero)) numero = numero_libero(cartella);
    return aggiungi_sortita(file_del_libretto(cartella, numero), riga, perche);
}

EsitoScrittura rettifica_in_cartella(const std::string& cartella, const RigaLibretto& riga, std::string* perche) {
    if (const std::string* k = riga.testo("chiave"))
        for (const VoceCartella& v : libretti(cartella))
            if (v.libretto.sortita(*k)) return aggiungi_rettifica(file_del_libretto(cartella, v.numero), riga, perche);
    if (perche) *perche = cartella + ": il volo da rettificare non c'è";
    return EsitoScrittura::negata;
}

EsitoScrittura nomina_libretto(const std::string& cartella, const std::string& numero, const std::string& nome, std::string* perche) {
    const auto n = nome_valido(nome, perche);
    if (!n || !numero_valido(numero)) return EsitoScrittura::negata;
    for (const VoceCartella& v : libretti(cartella)) {
        if (!stesso_nome(v.libretto.nome, *n)) continue;
        if (v.numero == numero && v.libretto.nome == *n) return EsitoScrittura::gia_c_e;
        if (v.numero == numero) continue;   // lo stesso nome con altre maiuscole: si può
        if (perche) *perche = "«" + *n + "» è già il nome del libretto " + v.numero;
        return EsitoScrittura::negata;
    }
    RigaLibretto r;
    r.genere = "N";
    r.metti("nome", *n);
    const std::string file = file_del_libretto(cartella, numero);
    std::string testo;
    const Libretto l = carica(file, testo);
    return in_fondo(file, l, testo, r.in_testo(), perche);
}

SceltaPilota scegli_pilota(const std::string& cartella, const std::string& in_uso, const std::string& nome) {
    using Fatto = SceltaPilota::Fatto;
    SceltaPilota s;
    const auto n = nome_valido(nome, &s.perche);
    if (!n) {
        s.fatto = Fatto::non_valido;
        return s;
    }
    s.nome = *n;
    s.numero = libretto_in_uso(cartella, in_uso);
    bool senza_nome = false;
    for (const VoceCartella& v : libretti(cartella)) {
        if (stesso_nome(v.libretto.nome, *n)) {
            s.fatto = Fatto::aperto, s.numero = v.numero, s.nome = v.libretto.nome;
            return s;
        }
        // di un formato futuro, o che non si legge: non ci si scrive, e se ne comincia un altro
        if (v.numero == s.numero) senza_nome = v.libretto.nome.empty() && (v.libretto.stato == Libretto::Stato::buono || v.libretto.stato == Libretto::Stato::nuovo);
    }
    if (!senza_nome) s.numero = numero_libero(cartella);
    if (nomina_libretto(cartella, s.numero, *n, &s.perche) == EsitoScrittura::scritta) s.fatto = senza_nome ? Fatto::nominato : Fatto::creato;
    return s;
}

// --- i totali ---

double SommaVoli::voto_medio() const {
    int n = 0, s = 0;
    for (int v = 1; v <= 5; ++v) n += voti[static_cast<std::size_t>(v)], s += v * voti[static_cast<std::size_t>(v)];
    return n > 0 ? static_cast<double>(s) / n : 0.0;
}

void SommaVoli::aggiungi(const RigaLibretto& r) {
    ++sortite;
    const double s = std::max(r.numero("durata_s").value_or(0.0), 0.0);
    ore += s / 3600.0;
    if (const auto n = r.numero("notte_s")) {
        const double q = std::clamp(*n, 0.0, s);
        notte += q / 3600.0, giorno += (s - q) / 3600.0;
    } else {
        ++senza_luce;
    }
    if (const auto n = r.numero("oltre_s")) oltre_confine += std::clamp(*n, 0.0, s) / 3600.0;
    else ++senza_confine;
    ++esiti[static_cast<std::size_t>(std::clamp(r.intero("esito").value_or(0), 0, 3))];
    ++voti[static_cast<std::size_t>(std::clamp(r.intero("voto").value_or(0), 0, 5))];
}

TotaliLibretto totali(const Libretto& l) {
    TotaliLibretto t;
    std::set<std::string> rettificate;
    for (const RigaLibretto& r : l.righe)
        if (r.genere == "V" && l.sortita(*r.testo("chiave"))) rettificate.insert(*r.testo("chiave"));
    t.rettificate = static_cast<int>(rettificate.size());
    for (const RigaLibretto& r : l.sortite()) {
        if (r.si_no("ripreso").value_or(false)) {
            t.ripresi.aggiungi(r);
            continue;
        }
        t.tutti.aggiungi(r);
        t.regole_cambiate += !r.si_no("regole_std").value_or(true);
        if (const std::string* f = r.testo("fine")) t.interrotte += *f == "interrotta";
        t.aerei_persi += r.si_no("aereo_perso").value_or(false);
        const std::string* g = r.testo("genere");
        const std::string* m = r.testo("missione");
        const std::string genere = g ? *g : "", missione = m ? *m : "";
        t.per_genere[genere].aggiungi(r);
        auto q = std::find_if(t.per_missione.begin(), t.per_missione.end(), [&](const TotaliMissione& x) { return x.missione == missione && x.genere == genere; });
        if (q == t.per_missione.end()) t.per_missione.push_back({missione, genere, {}, 0, 0}), q = t.per_missione.end() - 1;
        q->voli.aggiungi(r);
        const int voto = std::clamp(r.intero("voto").value_or(0), 0, 5);
        q->voto_migliore = std::max(q->voto_migliore, voto);
        q->ultimo_voto = voto;
    }
    return t;
}

std::string in_colonna(std::string s, std::size_t n) {
    std::size_t lettere = 0;
    for (const char c : s) lettere += (static_cast<unsigned char>(c) & 0xC0) != 0x80;
    if (lettere < n) s.append(n - lettere, ' ');
    return s + " ";
}

std::string quando_a_parole(const std::string* q) {
    if (!q || q->size() < 13 || (*q)[8] != '_') return "—";
    return q->substr(6, 2) + "/" + q->substr(4, 2) + "/" + q->substr(0, 4) + " " + q->substr(9, 2) + ":" + q->substr(11, 2);
}

namespace {

std::string esito_a_parole(int e) { return e == 1 ? "riuscita" : e == 2 ? "parziale" : e == 3 ? "fallita" : "—"; }

std::string somma_a_parole(const SommaVoli& s) {
    std::string o = std::to_string(s.sortite) + (s.sortite == 1 ? " sortita, " : " sortite, ") + ore_e_minuti(s.ore) + " ore (giorno " + ore_e_minuti(s.giorno) + ", notte " + ore_e_minuti(s.notte) +
                    "; oltre il confine " + ore_e_minuti(s.oltre_confine) + ")";
    if (s.senza_luce > 0) o += "; " + std::to_string(s.senza_luce) + " senza la luce scritta";
    if (s.senza_confine > 0) o += "; " + std::to_string(s.senza_confine) + " senza il confine scritto";
    return o;
}

std::string voti_a_parole(const SommaVoli& s) {
    std::string o;
    for (int v = 5; v >= 1; --v) o += (o.empty() ? "" : ", ") + std::to_string(v) + ": " + std::to_string(s.voti[static_cast<std::size_t>(v)]);
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", s.voto_medio());
    std::string media = b;
    std::replace(media.begin(), media.end(), '.', ',');
    return o + "; senza voto: " + std::to_string(s.voti[0]) + (s.voto_medio() > 0.0 ? "; media " + media : "");
}

}  // namespace

std::string stampa_libretto(const Libretto& l, const std::string& file) {
    std::string o = "LIBRETTO " + file + "\n";
    switch (l.stato) {
        case Libretto::Stato::nuovo: o += "Nessun volo: il file non c'è ancora, o è vuoto.\n"; break;
        case Libretto::Stato::estraneo: o += "Non è un libretto di Prizrak.\n"; break;
        case Libretto::Stato::illeggibile: o += "Il file c'è ma non si legge.\n"; break;
        default: o += "Formato " + std::to_string(l.formato) + ", pilota " + (l.nome.empty() ? std::string("senza nome") : "«" + l.nome + "»") + "\n";
    }
    for (const std::string& a : l.avvisi) o += "  attenzione: " + a + "\n";
    if (l.stato != Libretto::Stato::buono && l.stato != Libretto::Stato::futuro) return o;
    std::set<std::string> rettificate;
    for (const RigaLibretto& r : l.righe)
        if (r.genere == "V") rettificate.insert(*r.testo("chiave"));
    o += "\nSORTITE\n  " + in_colonna("quando", 16) + in_colonna("missione", 28) + in_colonna("genere", 10) + in_colonna("durata", 7) + in_colonna("fine", 11) + in_colonna("esito", 9) + in_colonna("voto", 4) + in_colonna("in traccia", 10) + "segni\n";
    for (const RigaLibretto& r : l.sortite()) {
        const auto parola = [&r](const char* k) {
            const std::string* s = r.testo(k);
            return s ? *s : std::string("—");
        };
        std::string segni;
        if (!r.si_no("regole_std").value_or(true)) segni += "A";
        if (r.si_no("ripreso").value_or(false)) segni += "R";
        if (rettificate.count(*r.testo("chiave"))) segni += "T";
        const int voto = r.intero("voto").value_or(0);
        const auto minuti = [&r](const char* k) {
            const auto x = r.numero(k);
            if (!x) return std::string("—");
            const long s = std::lround(*x);
            char b[32];
            std::snprintf(b, sizeof b, "%ld:%02ld", s / 60, s % 60);
            return std::string(b);
        };
        std::string missione = parola("missione");
        for (char& c : missione)
            if (static_cast<unsigned char>(c) < 0x20) c = ' ';   // il nome d'un file può contenere un a capo: qui sta su una riga
        o += "  " + in_colonna(quando_a_parole(r.testo("quando")), 16) + in_colonna(missione, 28) + in_colonna(parola("genere"), 10) + in_colonna(minuti("durata_s"), 7) + in_colonna(parola("fine"), 11) +
             in_colonna(esito_a_parole(r.intero("esito").value_or(0)), 9) + in_colonna(voto > 0 ? std::to_string(voto) : "—", 4) + in_colonna(minuti("traccia_s"), 10) + segni + "\n";
    }
    o += "  Segni: A regole di volo cambiate, R ripreso da un replay, T giudicato di nuovo al tavolo luminoso.\n";
    const TotaliLibretto t = totali(l);
    o += "\nTOTALI\n  In tutto: " + somma_a_parole(t.tutti) + "\n";
    o += "  Esiti: " + std::to_string(t.tutti.esiti[1]) + " riuscite, " + std::to_string(t.tutti.esiti[2]) + " parziali, " + std::to_string(t.tutti.esiti[3]) + " fallite\n";
    o += "  Voti: " + voti_a_parole(t.tutti) + "\n";
    o += "  Interrotte: " + std::to_string(t.interrotte) + "; aerei persi: " + std::to_string(t.aerei_persi) + "; con le regole cambiate: " + std::to_string(t.regole_cambiate) + "\n";
    if (t.ripresi.sortite > 0) o += "  Ripresi da un replay, a parte: " + somma_a_parole(t.ripresi) + "\n";
    if (!t.per_genere.empty()) o += "\nPER GENERE\n";
    for (const auto& [g, s] : t.per_genere) o += "  " + in_colonna(g.empty() ? "—" : g, 10) + somma_a_parole(s) + "\n";
    if (!t.per_missione.empty()) o += "\nPER MISSIONE\n";
    for (const TotaliMissione& m : t.per_missione)
        o += "  " + in_colonna(m.missione.empty() ? "—" : m.missione, 28) + in_colonna(m.genere, 10) + std::to_string(m.voli.sortite) + (m.voli.sortite == 1 ? " volta, " : " volte, ") + ore_e_minuti(m.voli.ore) + " ore, riuscite " +
             std::to_string(m.voli.esiti[1]) + ", voto migliore " + (m.voto_migliore > 0 ? std::to_string(m.voto_migliore) : "—") + ", ultimo " + (m.ultimo_voto > 0 ? std::to_string(m.ultimo_voto) : "—") + "\n";
    return o;
}

std::string stampa_libretti(const std::string& cartella, const std::string& voluto) {
    const std::vector<VoceCartella> l = libretti(cartella);
    const std::string qui = libretto_in_uso(cartella, voluto), nuovo = file_del_libretto(cartella, qui.empty() ? numero_libero(cartella) : qui);
    std::string o, altri;
    for (const VoceCartella& v : l) {
        if (v.numero == qui) {
            o = stampa_libretto(v.libretto, nuovo);
            continue;
        }
        const Libretto& q = v.libretto;
        altri += "  " + in_colonna(v.numero, 6) + in_colonna(q.nome.empty() ? "senza nome" : q.nome, static_cast<std::size_t>(NOME_MASSIMO));
        if (q.stato == Libretto::Stato::illeggibile) altri += "il file c'è ma non si legge\n";
        else {
            const TotaliLibretto t = totali(q);
            altri += std::to_string(t.tutti.sortite) + (t.tutti.sortite == 1 ? " sortita, " : " sortite, ") + ore_e_minuti(t.tutti.ore) + " ore" +
                     (t.ripresi.sortite > 0 ? "; riprese da un replay, a parte: " + std::to_string(t.ripresi.sortite) : "") + (q.stato == Libretto::Stato::futuro ? "; di un formato più nuovo" : "") + "\n";
        }
    }
    if (o.empty()) o = stampa_libretto(Libretto{}, nuovo);
    return altri.empty() ? o : o + "\nGLI ALTRI LIBRETTI\n" + altri;
}

}  // namespace prizrak
