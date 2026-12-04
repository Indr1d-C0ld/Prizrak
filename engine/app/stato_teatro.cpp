#include "stato_teatro.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace prizrak {

bool StatoTeatro::perso(Genere g, const std::string& chiave) const {
    return std::any_of(perdite.begin(), perdite.end(), [&](const Perdita& p) { return p.genere == g && p.chiave == chiave; });
}

int StatoTeatro::macchina_pronta() const {
    for (std::size_t i = 0; i < flotta.size(); ++i)
        if (!flotta[i].persa && flotta[i].pronta_h <= ora_h) return static_cast<int>(i);
    return -1;
}

int StatoTeatro::macchine_rimaste() const {
    return static_cast<int>(std::count_if(flotta.begin(), flotta.end(), [](const Macchina& m) { return !m.persa; }));
}

int StatoTeatro::strutture_perse(const std::string& luogo) const {
    return static_cast<int>(std::count_if(perdite.begin(), perdite.end(), [&](const Perdita& p) { return p.genere == Genere::struttura && p.posto == luogo && p.ruolo != "leggero"; }));
}

void StatoTeatro::aggiungi(Perdita p) {
    if (!perso(p.genere, p.chiave)) perdite.push_back(std::move(p));
}

std::string StatoTeatro::gruppo_ricambi(const std::string& r) {
    if (r == "par" || r == "cwar" || r == "hpi" || r == "tps43e") return "radar";
    if (r == "lanciatore") return "lanciatore";
    if (r == "mcc_antenne") return "antenna";
    if (r == "trasformatore") return "trasformatore";
    if (r == "carro" || r == "cingolato" || r == "camion_colonna") return "mezzo";
    return {};
}

const StatoTeatro::Spostamento* StatoTeatro::spostamento(const std::string& posto) const {
    for (const auto& q : spostati)
        if (q.posto == posto) return &q;
    return nullptr;
}

namespace {
// prima chi spara e vede, poi il resto; a parità il lavoro più corto
int urgenza(const StatoTeatro::Perdita& p) {
    if (p.genere != StatoTeatro::Genere::elemento) return 2;
    return StatoTeatro::gruppo_ricambi(p.ruolo) == "radar" || p.ruolo == "bcc" ? 0 : 1;
}
}  // namespace

int StatoTeatro::avanza(double ore) {
    if (ore <= 0.0) return 0;
    tensione *= std::exp(-ore / (24.0 * 14.0));   // si dimezza in dieci giorni: STIMA, dossier 23 §8.1, «per settimane»
    int tornati = 0;
    const int passi = std::max(static_cast<int>(std::ceil(ore / 0.25)), 1);
    const double dt = ore / passi;
    for (int k = 0; k < passi; ++k) {
        ora_h += dt;
        // i mezzi li rimpiazza il parco; il resto aspetta una squadra
        const auto prendi = [&](Perdita& p) {
            const std::string g = gruppo_ricambi(p.ruolo);
            if (g.empty()) return p.in_lavoro = true;
            const auto it = ricambi.find(g);
            if (it == ricambi.end()) return p.in_lavoro = true;
            if (it->second <= 0) return false;
            --it->second;
            return p.in_lavoro = true;
        };
        int libere = squadre;
        for (const auto& p : perdite)
            if (p.in_lavoro && p.genere != Genere::mezzo) --libere;
        for (auto& p : perdite)
            if (!p.in_lavoro && p.genere == Genere::mezzo) prendi(p);
        for (int u = 0; u <= 2 && libere > 0; ++u) {
            std::vector<Perdita*> coda;
            for (auto& p : perdite)
                if (!p.in_lavoro && p.genere != Genere::mezzo && urgenza(p) == u) coda.push_back(&p);
            std::stable_sort(coda.begin(), coda.end(), [](const Perdita* a, const Perdita* b) { return a->ripara_h < b->ripara_h; });
            for (Perdita* p : coda)
                if (libere > 0 && prendi(*p)) --libere;
        }
        for (auto& p : perdite)
            if (p.in_lavoro) p.fatto_h += dt;
        tornati += static_cast<int>(std::erase_if(perdite, [](const Perdita& p) { return p.fatto_h >= p.ripara_h - 1e-9; }));
    }
    return tornati;
}

std::string StatoTeatro::in_testo() const {
    // una riga per voce, coi campi separati da «|»: nei nomi non c'è
    std::ostringstream o;
    char b[96];
    std::snprintf(b, sizeof b, "T|%.6f|%d|%.6f|%d\n", ora_h, sortite, inizio_h, squadre);
    o << b;
    for (const auto& [g, n] : ricambi) o << "C|" << g << '|' << n << '\n';
    for (const auto& q : spostati) {
        std::snprintf(b, sizeof b, "%.3f|%.3f|%.3f|%.3f", q.dx, q.dy, q.noto_dx, q.noto_dy);
        o << "S|" << q.posto << '|' << b << '\n';
    }
    if (tensione != 0.0 || serie != 0) {
        std::snprintf(b, sizeof b, "E|%.6f|%d\n", tensione, serie);
        o << b;
    }
    if (sortite > 0) o << "G|" << (guerra_aperta ? 1 : 0) << '\n';
    if (civile_h >= 0.0) {   // 0.95
        std::snprintf(b, sizeof b, "V|%.3f|%d\n", civile_h, civile_nesso ? 1 : 0);
        o << b;
    }
    if (scoperti_h >= 0.0) {   // 0.97
        std::snprintf(b, sizeof b, "Y|%.3f\n", scoperti_h);
        o << b;
    }
    for (const auto& n : notizie) o << "N|" << n << '\n';
    for (const Ricerca& r : ricerche) {
        std::snprintf(b, sizeof b, "C|%.1f|%.1f|%.3f|%d\n", static_cast<double>(r.x), static_cast<double>(r.y), static_cast<double>(r.ora_h), r.ovest ? 1 : 0);
        o << b;
    }
    for (const auto& m : flotta) {
        if (m.fatica > 0.0) std::snprintf(b, sizeof b, "A|%d|%d|%.6f|%.6f|%.6f|%.6f", m.numero, m.persa ? 1 : 0, m.pronta_h, m.sigma, m.sigma_fino_h, m.fatica);
        else std::snprintf(b, sizeof b, "A|%d|%d|%.6f|%.6f|%.6f", m.numero, m.persa ? 1 : 0, m.pronta_h, m.sigma, m.sigma_fino_h);
        o << b;
        if (!m.struttura.empty()) o << (m.fatica > 0.0 ? "" : "|0.000000") << '|' << m.struttura;
        o << '\n';
    }
    for (const auto& p : perdite) {
        std::snprintf(b, sizeof b, "%.6f|%.6f|%.6f|%d", p.ora_h, p.ripara_h, p.fatto_h, p.in_lavoro ? 1 : 0);
        o << "P|" << static_cast<int>(p.genere) << '|' << p.chiave << '|' << p.posto << '|' << p.ruolo << '|' << b << '\n';
    }
    for (const auto& [id, stato] : corpi) o << "M|" << id << '|' << stato << '\n';
    for (const auto& q : strade_interrotte) {
        std::snprintf(b, sizeof b, "I|%.1f|%.1f|%.3f\n", static_cast<double>(q[0]), static_cast<double>(q[1]), static_cast<double>(q[2]));
        o << b;
    }
    for (const auto& q : proietti) {
        std::snprintf(b, sizeof b, "X30|%.1f|%.1f|%.0f\n", static_cast<double>(q[0]), static_cast<double>(q[1]), static_cast<double>(q[2]));
        o << b;
    }
    for (const auto& q : rottami) {
        std::snprintf(b, sizeof b, "XR|%.1f|%.1f\n", static_cast<double>(q[0]), static_cast<double>(q[1]));
        o << b;
    }
    for (const auto& q : missili) {
        std::snprintf(b, sizeof b, "XM|%.1f|%.1f\n", static_cast<double>(q[0]), static_cast<double>(q[1]));
        o << b;
    }
    for (const auto& q : crateri) {
        std::snprintf(b, sizeof b, "K|%.1f|%.1f|%.2f\n", static_cast<double>(q[0]), static_cast<double>(q[1]), static_cast<double>(q[2]));
        o << b;
    }
    for (const auto& [nome, ore] : ritardi_h) {
        std::snprintf(b, sizeof b, "%.6f", ore);
        o << "R|" << nome << '|' << b << '\n';
    }
    return o.str();
}

StatoTeatro StatoTeatro::da_testo(const std::string& testo) {
    StatoTeatro s;
    bool guerra_detta = false;
    std::istringstream i(testo);
    std::string riga;
    while (std::getline(i, riga)) {
        std::vector<std::string> c;
        std::istringstream r(riga);
        for (std::string f; std::getline(r, f, '|');) c.push_back(f);
        if (c.empty()) continue;
        if (c[0] == "T" && c.size() == 5) s.ora_h = std::atof(c[1].c_str()), s.sortite = std::atoi(c[2].c_str()), s.inizio_h = std::atof(c[3].c_str()), s.squadre = std::atoi(c[4].c_str());
        if (c[0] == "E" && c.size() == 3) s.tensione = std::atof(c[1].c_str()), s.serie = std::atoi(c[2].c_str());
        if (c[0] == "G" && c.size() == 2) s.guerra_aperta = c[1] == "1", guerra_detta = true;
        if (c[0] == "Y" && c.size() == 2) s.scoperti_h = std::atof(c[1].c_str());   // 0.97
        if (c[0] == "V" && c.size() == 3) s.civile_h = std::atof(c[1].c_str()), s.civile_nesso = c[2] == "1";   // 0.95
        if (c[0] == "N" && c.size() == 2) s.notizie.push_back(c[1]);
        if (c[0] == "C" && c.size() == 5) s.ricerche.push_back({static_cast<float>(std::atof(c[1].c_str())), static_cast<float>(std::atof(c[2].c_str())), static_cast<float>(std::atof(c[3].c_str())), c[4] == "1"});
        if (c[0] == "C" && c.size() == 3) s.ricambi[c[1]] = std::atoi(c[2].c_str());
        if (c[0] == "S" && c.size() == 6) s.spostati.push_back({c[1], std::atof(c[2].c_str()), std::atof(c[3].c_str()), std::atof(c[4].c_str()), std::atof(c[5].c_str())});
        if (c[0] == "A" && c.size() >= 6 && c.size() <= 8) s.flotta.push_back({std::atoi(c[1].c_str()), c[2] == "1", std::atof(c[3].c_str()), std::atof(c[4].c_str()), std::atof(c[5].c_str()), c.size() >= 7 ? std::atof(c[6].c_str()) : 0.0, c.size() == 8 ? c[7] : std::string{}});
        if (c[0] == "R" && c.size() == 3) s.ritardi_h[c[1]] = std::atof(c[2].c_str());
        if (c[0] == "I" && c.size() == 4) s.strade_interrotte.push_back({static_cast<float>(std::atof(c[1].c_str())), static_cast<float>(std::atof(c[2].c_str())), static_cast<float>(std::atof(c[3].c_str()))});
        if (c[0] == "X30" && c.size() == 4) s.proietti.push_back({static_cast<float>(std::atof(c[1].c_str())), static_cast<float>(std::atof(c[2].c_str())), static_cast<float>(std::atof(c[3].c_str()))});
        if (c[0] == "XR" && c.size() == 3) s.rottami.push_back({static_cast<float>(std::atof(c[1].c_str())), static_cast<float>(std::atof(c[2].c_str()))});
        if (c[0] == "XM" && c.size() == 3) s.missili.push_back({static_cast<float>(std::atof(c[1].c_str())), static_cast<float>(std::atof(c[2].c_str()))});
        if (c[0] == "K" && c.size() == 4) s.crateri.push_back({static_cast<float>(std::atof(c[1].c_str())), static_cast<float>(std::atof(c[2].c_str())), static_cast<float>(std::atof(c[3].c_str()))});
        if (c[0] == "M" && c.size() == 3) s.corpi[std::strtoull(c[1].c_str(), nullptr, 10)] = std::atoi(c[2].c_str());
        if (c[0] == "P" && c.size() == 9) {
            Perdita p;
            p.genere = static_cast<Genere>(std::atoi(c[1].c_str()));
            p.chiave = c[2], p.posto = c[3], p.ruolo = c[4];
            p.ora_h = std::atof(c[5].c_str()), p.ripara_h = std::atof(c[6].c_str()), p.fatto_h = std::atof(c[7].c_str()), p.in_lavoro = c[8] == "1";
            s.perdite.push_back(std::move(p));
        }
    }
    if (!guerra_detta) s.guerra_aperta = s.sortite > 0;   // fino alla 0.54 dopo la prima sortita era sempre guerra: i nastri vecchi restano fedeli
    return s;
}

}  // namespace prizrak
