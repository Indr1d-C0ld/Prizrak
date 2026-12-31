#include "campagna.hpp"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <sstream>

#include "colonne.hpp"
#include "difesa.hpp"
#include "grafica/lotti.hpp"
#include "luoghi.hpp"
#include "nucleo/terreno.hpp"
#include "telemetria_volo.hpp"

namespace prizrak {

namespace {

using G = StatoTeatro::Genere;

constexpr std::uint64_t FNV0 = 14695981039346656037ull;
std::uint64_t fnv(std::uint64_t h, const std::string& s) {
    for (const char c : s) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
    return h;
}

std::vector<std::string> campi_di(const std::string& riga) {   // come li divide StatoTeatro::da_testo
    std::vector<std::string> c;
    std::istringstream r(riga);
    for (std::string f; std::getline(r, f, '|');) c.push_back(f);
    return c;
}

bool reale(const std::string& s, double da, double a) {
    if (s.empty()) return false;
    char* fine = nullptr;
    const double v = std::strtod(s.c_str(), &fine);
    return *fine == '\0' && v >= da && v <= a;   // un NaN non passa
}

template <class T>
bool intero(const std::string& s, T& v) {
    const auto [p, e] = std::from_chars(s.data(), s.data() + s.size(), v);
    return e == std::errc{} && p == s.data() + s.size();
}
bool intero_fra(const std::string& s, int da, int a) {
    int v = 0;
    return intero(s, v) && v >= da && v <= a;
}

// Una riga come la scrive StatoTeatro::in_testo? Fino alla 1.16.0 il file non ha una somma: un numero rovinato si riconosce solo così. I limiti sono
// larghi: servono a non dare al teatro un cratere fuori dal mondo o un'ora fra un miliardo di anni, non a giudicare una guerra
bool riga_buona(const std::vector<std::string>& c, const CatalogoTeatro& cat) {
    constexpr double ORE = 1e6, METRI = 1e7;
    const std::string& t = c[0];
    const std::size_t n = c.size();
    const auto ora = [&](std::size_t i) { return reale(c[i], -ORE, ORE); };
    const auto metri = [&](std::size_t i) { return reale(c[i], -METRI, METRI); };
    const auto si_no = [&](std::size_t i) { return c[i] == "0" || c[i] == "1"; };
    if (t == "T") return n == 5 && reale(c[1], 0.0, ORE) && intero_fra(c[2], 0, 1000000) && ora(3) && intero_fra(c[4], 0, 1000);
    if (t == "C" && n == 3) return !c[1].empty() && intero_fra(c[2], 0, 1000000);
    if (t == "C") return n == 5 && metri(1) && metri(2) && ora(3) && si_no(4);
    if (t == "S") return n == 6 && !c[1].empty() && metri(2) && metri(3) && metri(4) && metri(5);
    if (t == "E") return n == 3 && reale(c[1], 0.0, 1e6) && intero_fra(c[2], -1000000000, 1000000000);
    if (t == "G") return n == 2 && si_no(1);
    if (t == "V") return n == 3 && ora(1) && si_no(2);
    if (t == "Y") return n == 2 && ora(1);
    if (t == "N") return true;   // testo, e basta
    if (t == "A") return n >= 6 && n <= 8 && intero_fra(c[1], 1, 1000) && si_no(2) && ora(3) && reale(c[4], 0.0, 1e6) && ora(5) && (n < 7 || reale(c[6], 0.0, 1e6));
    if (t == "P") return n == 9 && intero_fra(c[1], 0, 2) && !c[2].empty() && (c[1] == "0" || intero_fra(c[2], 0, 100000000)) && ora(5) && reale(c[6], 0.0, ORE) && reale(c[7], 0.0, ORE) && si_no(8);
    if (t == "M") {
        std::uint64_t id = 0;
        return n == 3 && intero(c[1], id) && intero_fra(c[2], 1, 3);
    }
    if (t == "I") return n == 4 && metri(1) && metri(2) && ora(3);
    if (t == "X30") return n == 4 && metri(1) && metri(2) && reale(c[3], 0.0, 1e7);
    if (t == "XR" || t == "XM") return n == 3 && metri(1) && metri(2);
    if (t == "K") {   // negativo: una cella di bosco arso, che sta per forza sulla griglia del terreno
        const bool cella = n == 4 && reale(c[3], -1000.0, 0.0);
        return cella ? reale(c[1], cat.ovest, cat.est) && reale(c[2], cat.sud, cat.nord) : n == 4 && metri(1) && metri(2) && reale(c[3], 0.0, 1000.0);
    }
    if (t == "R") return n == 3 && !c[1].empty() && reale(c[2], -ORE, ORE);
    return false;
}

// Le strutture della stessa pianta stanno a metri di distanza: sotto questo scarto è la stessa cosa, coi conti in virgola mobile di un altro calcolatore
constexpr double STESSO_POSTO_M = 1.0;
bool vicini(double ax, double ay, double bx, double by) { return std::abs(ax - bx) <= STESSO_POSTO_M && std::abs(ay - by) <= STESSO_POSTO_M; }

// L'unica struttura del catalogo che va bene, −1 se nessuna o più di una
template <class F>
int unica(const std::vector<CatalogoTeatro::Struttura>& v, const std::string& luogo, const std::string& modello, F&& va_bene) {
    int k = -1;
    for (std::size_t i = 0; i < v.size(); ++i)
        if (v[i].modello == modello && v[i].luogo == luogo && va_bene(v[i])) {
            if (k >= 0) return -1;
            k = static_cast<int>(i);
        }
    return k;
}

int ritrova_struttura(const std::vector<std::string>& c, const CatalogoTeatro& cat) {   // i campi di una riga ZS
    const std::string &luogo = c[2], &modello = c[3];
    const double x = std::atof(c[4].c_str()), y = std::atof(c[5].c_str()), dx = std::atof(c[6].c_str()), dy = std::atof(c[7].c_str());
    if (const int k = unica(cat.strutture, luogo, modello, [&](const auto& s) { return vicini(s.x, s.y, x, y); }); k >= 0) return k;
    // il luogo intero si è spostato: vale solo se di pezzi così, in quel posto di un luogo con quel nome, ce n'era uno solo
    if (c[8] != "1") return -1;
    return unica(cat.strutture, luogo, modello, [&](const auto& s) { return vicini(s.dx, s.dy, dx, dy); });
}

int ritrova_mezzo(const std::vector<std::string>& c, const CatalogoTeatro& cat) {   // i campi di una riga ZM
    int k = -1;
    for (std::size_t i = 0; i < cat.mezzi.size(); ++i) {
        const auto& m = cat.mezzi[i];
        if (m.colonna != c[2] || std::to_string(m.posto) != c[3] || m.modello != c[4]) continue;
        if (k >= 0) return -1;   // due colonne con lo stesso nome
        k = static_cast<int>(i);
    }
    return k;
}

std::string esadecimale(std::uint64_t v) {
    char b[24];
    std::snprintf(b, sizeof b, "%016llX", static_cast<unsigned long long>(v));
    return b;
}

}  // namespace

std::uint64_t CatalogoTeatro::impronta() const {
    std::uint64_t h = FNV0;
    char b[96];
    for (const Struttura& s : strutture) {
        std::snprintf(b, sizeof b, "|%lld|%lld\n", std::llround(s.x * 10.0), std::llround(s.y * 10.0));
        h = fnv(fnv(h, s.luogo + "|" + s.modello), b);
    }
    for (const Mezzo& m : mezzi) h = fnv(h, m.colonna + "|" + std::to_string(m.posto) + "|" + m.modello + "\n");
    return h;
}

CatalogoTeatro catalogo_teatro(const Luoghi& luoghi, const Colonne* colonne, const DifesaAerea* difesa, const Terreno& terreno) {
    CatalogoTeatro c;
    const auto& istanze = luoghi.istanze();
    const auto& proprieta = luoghi.proprieta();
    c.strutture.reserve(istanze.size());
    for (std::size_t k = 0; k < istanze.size(); ++k) {
        CatalogoTeatro::Struttura s;
        s.modello = proprieta[k].modello, s.x = s.dx = istanze[k].x, s.y = s.dy = istanze[k].y;
        if (proprieta[k].luogo >= 0) {
            const Luogo& l = luoghi.tutti()[static_cast<std::size_t>(proprieta[k].luogo)];
            s.luogo = l.nome, s.dx -= l.x, s.dy -= l.y;
        }
        c.strutture.push_back(std::move(s));
    }
    if (colonne) {
        for (const auto& q : colonne->colonne()) c.colonne.insert(q.nome);
        for (const auto& m : colonne->mezzi()) c.mezzi.push_back({colonne->colonne()[static_cast<std::size_t>(m.colonna)].nome, m.modello, m.ruolo == "camion" ? "camion_colonna" : m.ruolo, m.posto});
    }
    if (difesa)
        for (const auto& e : difesa->elementi()) {
            c.elementi.push_back({e.nome, e.posto, e.ruolo});
            if (e.batteria >= 0) c.batterie.insert(e.posto.empty() ? "missione" : e.posto);   // come le chiama VoloProva::chiudi_sortita
        }
    // tutta la griglia, col suo margine: le celle di bosco arso sono salvate come crateri, sul centro della cella
    const double oltre = terreno.ovest() - terreno.x(0) + 1.0;
    c.ovest = terreno.ovest() - oltre, c.est = terreno.est() + oltre, c.sud = terreno.sud() - oltre, c.nord = terreno.nord() + oltre;
    return c;
}

std::string scrivi_campagna(const StatoTeatro& s, const std::string& versione, const CatalogoTeatro& cat) {
    std::string corpo = s.in_testo();
    char b[160];
    for (const auto& p : s.perdite) {
        std::size_t k = 0;
        if (p.genere == G::elemento || !intero(p.chiave, k)) continue;
        if (p.genere == G::struttura && k < cat.strutture.size()) {
            const auto& q = cat.strutture[k];
            const auto uguali = std::count_if(cat.strutture.begin(), cat.strutture.end(), [&](const auto& a) { return a.modello == q.modello && a.luogo == q.luogo && vicini(a.dx, a.dy, q.dx, q.dy); });
            std::snprintf(b, sizeof b, "%.1f|%.1f|%.1f|%.1f|%d\n", q.x, q.y, q.dx, q.dy, uguali == 1 ? 1 : 0);
            corpo += "ZS|" + p.chiave + "|" + q.luogo + "|" + q.modello + "|" + b;
        } else if (p.genere == G::mezzo && k < cat.mezzi.size()) {
            const auto& q = cat.mezzi[k];
            corpo += "ZM|" + p.chiave + "|" + q.colonna + "|" + std::to_string(q.posto) + "|" + q.modello + "\n";
        }
    }
    return versione + "\nZ|1|" + esadecimale(fnv(FNV0, corpo)) + "|" + esadecimale(cat.impronta()) + "\n" + corpo;
}

Campagna leggi_campagna(std::string testo, const std::string& questa_versione, const CatalogoTeatro& cat) {
    Campagna r;
    r.esito = Campagna::Esito::da_parte;
    const auto no = [&](std::string perche) {
        r.perche = std::move(perche);
        return r;
    };
    std::erase(testo, '\r');   // scritto da Windows, o passato da lì: nei nomi non ce n'è
    const std::size_t a_capo = testo.find('\n');
    if (a_capo == std::string::npos) return no("è vuoto, o troncato alla prima riga");
    const std::string versione = testo.substr(0, a_capo);
    const VersioneMondo v = versione_mondo(versione), mia = versione_mondo(questa_versione);
    if (v[0] < 0) return no("la prima riga non è una versione");
    r.versione = versione;
    if (v > mia) return no("è di una versione futura");
    if (v < versione_mondo(PRIMA_CAMPAGNA)) return no("è di prima della " + std::string(PRIMA_CAMPAGNA) + ", con un altro catalogo");
    std::string corpo = testo.substr(a_capo + 1);
    const std::uint64_t qui = cat.impronta();
    std::uint64_t la = v <= versione_mondo(ULTIMA_SENZA_SOMMA) ? CATALOGO_0840 : v == mia ? qui : 0;   // 0: non si sa
    if (corpo.rfind("Z|", 0) == 0) {
        const std::size_t f = corpo.find('\n');
        if (f == std::string::npos) return no("è troncato");
        const std::vector<std::string> z = campi_di(corpo.substr(0, f));
        corpo.erase(0, f + 1);
        if (z.size() != 4 || z[1] != "1" || z[2] != esadecimale(fnv(FNV0, corpo))) return no("la somma di controllo non torna: è troncato o rovinato");
        la = std::strtoull(z[3].c_str(), nullptr, 16);
    } else {
        // senza somma: ogni riga dev'essere intera e sensata, e le macchine tutte e quattro (tante erano in ogni versione fino alla 1.16.0). Un taglio
        // proprio alla fine di una riga, dopo le macchine, non si può vedere
        if (corpo.empty() || corpo.back() != '\n') return no("è troncato");
        std::istringstream i(corpo);
        std::string riga;
        bool prima = true, guerra = false;
        int macchine = 0;
        while (std::getline(i, riga)) {
            const std::vector<std::string> c = campi_di(riga);
            if (c.empty() || (c[0] == "T") != prima || !riga_buona(c, cat)) return no("una riga non si capisce: " + riga.substr(0, 60));
            prima = false, guerra = guerra || c[0] == "G", macchine += c[0] == "A" && c[1] == std::to_string(macchine + 1);
        }
        if (StatoTeatro::da_testo(corpo).sortite > 0 && !(guerra && macchine == 4)) return no("è troncato");
    }
    r.stato = StatoTeatro::da_testo(corpo);
    if (v == mia && la == qui) {
        r.esito = Campagna::Esito::stessa;
        return r;
    }

    // Da un'altra versione: ogni cosa dev'essere ancora quella
    std::map<std::string, std::vector<std::string>> chi_s, chi_m;
    if (la != qui) {
        std::istringstream i(corpo);
        for (std::string riga; std::getline(i, riga);) {
            if (riga.rfind("ZS|", 0) != 0 && riga.rfind("ZM|", 0) != 0) continue;
            std::vector<std::string> c = campi_di(riga);
            if (c[0] == "ZS" && c.size() == 9) chi_s[c[1]] = std::move(c);
            else if (c[0] == "ZM" && c.size() == 5) chi_m[c[1]] = std::move(c);
        }
    }
    const auto dove = [&](const StatoTeatro::Perdita& p) {   // l'indice di adesso; −1: non si sa
        int k = -1;
        if (la == qui) {
            if (!intero(p.chiave, k)) return -1;
        } else {
            const auto& chi = p.genere == G::struttura ? chi_s : chi_m;
            const auto it = chi.find(p.chiave);
            if (it == chi.end()) return -1;
            k = p.genere == G::struttura ? ritrova_struttura(it->second, cat) : ritrova_mezzo(it->second, cat);
        }
        // e quel che la perdita dice di sé deve tornare
        const auto n = static_cast<std::size_t>(std::max(k, 0));
        if (p.genere == G::struttura) return k >= 0 && n < cat.strutture.size() && cat.strutture[n].luogo == p.posto && genere_struttura(cat.strutture[n].modello) == p.ruolo ? k : -1;
        return k >= 0 && n < cat.mezzi.size() && cat.mezzi[n].colonna == p.posto && cat.mezzi[n].ruolo == p.ruolo ? k : -1;
    };
    std::vector<StatoTeatro::Perdita> perdite;
    perdite.swap(r.stato.perdite);
    for (auto& p : perdite) {
        if (p.genere == G::elemento) {
            if (std::none_of(cat.elementi.begin(), cat.elementi.end(), [&](const auto& e) { return e.nome == p.chiave && e.posto == p.posto && e.ruolo == p.ruolo; })) continue;
        } else {
            const int k = dove(p);
            if (k < 0) continue;
            p.chiave = std::to_string(k);
        }
        r.stato.aggiungi(std::move(p));   // due che finissero sulla stessa cosa: ne resta una
    }
    r.lasciate = static_cast<int>(perdite.size() - r.stato.perdite.size());
    r.lasciate += static_cast<int>(std::erase_if(r.stato.spostati, [&](const auto& q) { return !cat.batterie.contains(q.posto); }));
    r.lasciate += static_cast<int>(std::erase_if(r.stato.ritardi_h, [&](const auto& q) { return !cat.colonne.contains(q.first); }));
    r.esito = r.lasciate > 0 ? Campagna::Esito::in_parte : v == mia ? Campagna::Esito::stessa : r.stato.vuoto() ? Campagna::Esito::nessuna : Campagna::Esito::continua;
    if (r.lasciate > 0) r.perche = std::to_string(r.lasciate) + " cose non si ritrovano nel teatro di adesso";
    return r;
}

std::string avviso_campagna(const Campagna& c, const std::string& copia) {
    const std::string dove = copia.empty() ? "RESTA IN teatro.txt" : "È IN " + copia;
    switch (c.esito) {
        case Campagna::Esito::nessuna: case Campagna::Esito::stessa: break;
        case Campagna::Esito::continua: return "LA GUERRA CONTINUA DALLA VERSIONE " + c.versione;
        case Campagna::Esito::in_parte:
            return "LA GUERRA CONTINUA DALLA " + c.versione + ". " + (c.lasciate == 1 ? std::string("UNA COSA NON SI RITROVA") : std::to_string(c.lasciate) + " COSE NON SI RITROVANO") + ": IL FILE DI PRIMA " + dove;
        case Campagna::Esito::da_parte: return "LA GUERRA DI PRIMA " + (c.versione.empty() ? std::string{} : "(" + c.versione + ") ") + "NON SI PUÒ LEGGERE: " + dove;
    }
    return {};
}

bool leggi_file(const std::string& file, std::string& contenuto) {
    try {
        std::ifstream f(file, std::ios::binary);
        if (!f) return false;
        contenuto.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        return !f.bad();
    } catch (const std::exception&) {   // una cartella con quel nome: si apre, e a leggerla lancia
        return false;
    }
}

std::string conserva_campagna(const std::string& cartella, const std::string& contenuto, const std::string& versione) {
    const std::string base = "teatro_" + (versione.empty() ? std::string("illeggibile") : versione);
    for (int n = 1; n < 1000; ++n) {
        const std::string nome = base + (n > 1 ? "_" + std::to_string(n) : std::string{}) + ".txt", file = cartella + "/" + nome;
        std::error_code e;
        if (std::filesystem::exists(file, e)) {
            std::string c_e;
            if (leggi_file(file, c_e) && c_e == contenuto) return nome;
            continue;   // un'altra guerra della stessa versione: non si tocca
        }
        std::string perche;
        if (scrivi_intero(file, contenuto.data(), contenuto.size(), &perche)) return nome;
        std::fprintf(stderr, "prizrak: %s\n", perche.c_str());
        return {};
    }
    return {};
}

}  // namespace prizrak
