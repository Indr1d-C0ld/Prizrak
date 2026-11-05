#include "stato_teatro.hpp"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace prizrak {

bool StatoTeatro::perso(Genere g, const std::string& chiave) const {
    return std::any_of(perdite.begin(), perdite.end(), [&](const Perdita& p) { return p.genere == g && p.chiave == chiave; });
}

int StatoTeatro::strutture_perse(const std::string& luogo) const {
    return static_cast<int>(std::count_if(perdite.begin(), perdite.end(), [&](const Perdita& p) { return p.genere == Genere::struttura && p.posto == luogo && p.ruolo != "leggero"; }));
}

void StatoTeatro::aggiungi(Perdita p) {
    if (!perso(p.genere, p.chiave)) perdite.push_back(std::move(p));
}

int StatoTeatro::avanza(double ore) {
    ora_h += ore;
    return static_cast<int>(std::erase_if(perdite, [&](const Perdita& p) { return ora_h >= p.ora_h + p.ripara_h; }));
}

std::string StatoTeatro::in_testo() const {
    // una riga per voce, coi campi separati da «|»: nei nomi non c'è
    std::ostringstream o;
    char b[64];
    std::snprintf(b, sizeof b, "T|%.6f|%d\n", ora_h, sortite);
    o << b;
    for (const auto& p : perdite) {
        std::snprintf(b, sizeof b, "%.6f|%.6f", p.ora_h, p.ripara_h);
        o << "P|" << static_cast<int>(p.genere) << '|' << p.chiave << '|' << p.posto << '|' << p.ruolo << '|' << b << '\n';
    }
    for (const auto& [nome, ore] : ritardi_h) {
        std::snprintf(b, sizeof b, "%.6f", ore);
        o << "R|" << nome << '|' << b << '\n';
    }
    return o.str();
}

StatoTeatro StatoTeatro::da_testo(const std::string& testo) {
    StatoTeatro s;
    std::istringstream i(testo);
    std::string riga;
    while (std::getline(i, riga)) {
        std::vector<std::string> c;
        std::istringstream r(riga);
        for (std::string f; std::getline(r, f, '|');) c.push_back(f);
        if (c.empty()) continue;
        if (c[0] == "T" && c.size() == 3) s.ora_h = std::atof(c[1].c_str()), s.sortite = std::atoi(c[2].c_str());
        if (c[0] == "R" && c.size() == 3) s.ritardi_h[c[1]] = std::atof(c[2].c_str());
        if (c[0] == "P" && c.size() == 7) {
            Perdita p;
            p.genere = static_cast<Genere>(std::atoi(c[1].c_str()));
            p.chiave = c[2], p.posto = c[3], p.ruolo = c[4];
            p.ora_h = std::atof(c[5].c_str()), p.ripara_h = std::atof(c[6].c_str());
            s.perdite.push_back(std::move(p));
        }
    }
    return s;
}

}  // namespace prizrak
