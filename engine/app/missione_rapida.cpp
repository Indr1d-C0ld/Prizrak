#include "missione_rapida.hpp"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <stdexcept>

#include "toml.hpp"

#include "luoghi.hpp"
#include "traffico_aereo.hpp"
#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {

constexpr double VELOCITA = 850.0 / 3.6;   // la velocità di pianificazione delle altre missioni
constexpr double SOSNA_LAT = 50.80483, SOSNA_LON = 10.82588;
constexpr char CIFRE[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ";

// Il generatore del seme: lo stesso di sempre, a contatore. Ogni scelta ha il suo numero
double caso(std::uint32_t seme, int k) {
    std::uint64_t z = (static_cast<std::uint64_t>(seme) << 20) ^ static_cast<std::uint64_t>(k) * 0x9E3779B97F4A7C15ull;
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return static_cast<double>((z ^ (z >> 31)) >> 11) * 0x1.0p-53;
}



std::string gradi(double v) {
    char b[24];
    std::snprintf(b, sizeof b, "%.4f", v);
    return b;
}

}  // namespace

const char* ParametriRapida::nome_tipo(int t) {
    static constexpr const char* N[N_TIPI] = {"A CASO", "BATTERIA HAWK", "RADAR", "CENTRO DI CONTROLLO", "COLONNA IN MARCIA", "SITO MILITARE"};
    return N[std::clamp(t, 0, N_TIPI - 1)];
}

const char* ParametriRapida::nome_ora(int o) {
    static constexpr const char* N[N_ORE] = {"A CASO", "ALBA", "GIORNO", "TRAMONTO", "NOTTE"};
    return N[std::clamp(o, 0, N_ORE - 1)];
}

std::string ParametriRapida::codice_base() const {
    ParametriRapida p = *this;
    p.avversario = p.patto = Qualita::di_linea;
    return p.codice();
}

std::string ParametriRapida::codice() const {
    std::string s = "R-";
    s += CIFRE[tipo];
    s += CIFRE[ora];
    s += "PCLG"[static_cast<int>(gradino)];
    s += in_volo ? 'V' : 'B';
    s += teatro_acceso ? 'A' : 'S';
    if (avversario != Qualita::di_linea) s += lettera_qualita(avversario);   // 0.92: solo se non è di linea
    if (patto != Qualita::di_linea) s += 'P', s += lettera_qualita(patto);   // 0.101.1 (D86): il Patto, solo se non è di linea
    s += '-';
    std::string n;
    std::uint32_t v = seme;
    for (int i = 0; i < 6; ++i, v /= 36) n.insert(n.begin(), CIFRE[v % 36]);
    return s + n;
}

bool ParametriRapida::da_codice(const std::string& c, ParametriRapida& p) {
    // 0.101.1 (D86): la qualità del Patto, «P» e la lettera (A, E, S), in fondo alle lettere prima del trattino: 16 o 17 lettere
    if ((c.size() == 16 || c.size() == 17) && c[c.size() - 9] == 'P') {
        Qualita q{};
        if (!qualita_da_lettera(c[c.size() - 8], q) || q == Qualita::di_linea) return false;   // la L non si scrive: un codice ha una forma sola
        if (!da_codice(c.substr(0, c.size() - 9) + c.substr(c.size() - 7), p)) return false;
        p.patto = q;
        return true;
    }
    // 0.92: 15 lettere con la qualità dopo il teatro (A, E, S); 14 senza, e allora è di linea, come tutti i codici di prima
    if (c.size() == 15) {
        Qualita q{};
        if (!qualita_da_lettera(c[7], q) || q == Qualita::di_linea) return false;   // la L non si scrive: un codice ha una forma sola
        if (!da_codice(c.substr(0, 7) + c.substr(8), p)) return false;
        p.avversario = q;
        return true;
    }
    if (c.size() != 14 || c.compare(0, 2, "R-") != 0 || c[7] != '-') return false;
    const auto cifra = [](char ch) {
        for (int i = 0; i < 36; ++i)
            if (CIFRE[i] == ch) return i;
        return -1;
    };
    ParametriRapida q;
    q.tipo = cifra(c[2]), q.ora = cifra(c[3]);
    if (q.tipo < 0 || q.tipo >= N_TIPI || q.ora < 0 || q.ora >= N_ORE) return false;
    const std::size_t sit = std::string("PCLG").find(c[4]);
    if (sit == std::string::npos || (c[5] != 'V' && c[5] != 'B') || (c[6] != 'A' && c[6] != 'S')) return false;
    q.gradino = static_cast<Gradino>(sit), q.in_volo = c[5] == 'V', q.teatro_acceso = c[6] == 'A';
    std::uint64_t v = 0;
    for (int i = 8; i < 14; ++i) {
        const int d = cifra(c[static_cast<std::size_t>(i)]);
        if (d < 0) return false;
        v = v * 36 + static_cast<std::uint64_t>(d);
    }
    if (v > 0xFFFFFFFFull) return false;
    q.seme = static_cast<std::uint32_t>(v);
    p = q;
    return true;
}

std::vector<std::string> righe_compito(const Bersaglio& b) {
    // la prima riga ha 20 caratteri dopo «2. Compito: », le altre 31 dopo il rientro: si va a capo all'ultimo spazio che ci sta
    std::vector<std::string> r;
    std::string resto = b.compito1 + " " + b.compito2;
    std::size_t largo = 20;
    while (!resto.empty()) {
        std::size_t taglio = resto.size();
        if (resto.size() > largo) {
            taglio = resto.rfind(' ', largo);
            if (taglio == std::string::npos || taglio == 0) taglio = largo;
        }
        r.push_back((r.empty() ? "2. Compito: " : "   ") + resto.substr(0, taglio));
        resto.erase(0, std::min(taglio + 1, resto.size()));
        largo = 31;
    }
    r.push_back("   Entro le {finestra}.");
    return r;
}

std::vector<Bersaglio> bersagli_teatro(int tipo, const std::string& dati, const Terreno& terreno, const Luoghi& luoghi) {
    std::vector<Bersaglio> scelte;
    const auto piano = [&terreno](double lat, double lon, double& x, double& y) { terreno.metri(lat, lon, x, y); };
    const toml::table scen = toml::parse_file(dati + "/scenari/slice_fulda.toml");
    if (tipo == ParametriRapida::batteria) {
        if (const auto* a = scen["siti_teatro"].as_array())
            for (const auto& e : *a) {
                const toml::node_view<const toml::node> n{e};
                if (n["sito"].value_or(std::string{}) != "batteria_ihawk") continue;
                Bersaglio b;
                b.nome = n["nome"].value_or(std::string{});
                piano(n["lat"].value_or(0.0), n["lon"].value_or(0.0), b.x, b.y);
                b.riga_obiettivi = "posto = \"" + b.nome + "\"\nprimari = [\"hpi\"]\nsecondari = [\"par\", \"cwar\"]";
                b.sommario = "La batteria HAWK di " + b.nome + ".";
                b.posto = b.nome, b.primari = {"hpi"}, b.secondari = {"par", "cwar"};
                b.compito1 = "distruggere i due HPI";
                b.compito2 = "della batteria di " + b.nome + ".";
                b.nome_primari = "HPI";
                scelte.push_back(b);
            }
    } else if (tipo == ParametriRapida::radar || tipo == ParametriRapida::centro) {
        const std::string sito = tipo == ParametriRapida::radar ? "radar_tps43e" : "centro_mcc";
        if (const auto* a = scen["siti"].as_array())
            for (const auto& e : *a) {
                const toml::node_view<const toml::node> n{e};
                if (n["sito"].value_or(std::string{}) != sito) continue;
                Bersaglio b;
                b.nome = tipo == ParametriRapida::radar ? "Wasserkuppe" : "Lauda";
                piano(n["lat"].value_or(0.0), n["lon"].value_or(0.0), b.x, b.y);
                b.riga_obiettivi = tipo == ParametriRapida::radar ? "primari = [\"tps43e\"]\nsecondari = []\nnome_primari = \"TPS-43E\"" : "primari = [\"mcc_antenne\"]\nsecondari = [\"mcc_bunker\"]\nnome_primari = \"Antenne\"";
                b.sommario = tipo == ParametriRapida::radar ? "Il radar TPS-43E della Wasserkuppe." : "Le antenne del centro di controllo di Lauda.";
                b.primari = {tipo == ParametriRapida::radar ? "tps43e" : "mcc_antenne"};
                if (tipo != ParametriRapida::radar) b.secondari = {"mcc_bunker"};
                b.compito1 = tipo == ParametriRapida::radar ? "mettere fuori uso il radar" : "abbattere le antenne del";
                b.compito2 = tipo == ParametriRapida::radar ? "TPS-43E della Wasserkuppe." : "centro di controllo di Lauda.";
                b.nome_primari = tipo == ParametriRapida::radar ? "TPS-43E" : "Antenne";
                scelte.push_back(b);
            }
    } else if (tipo == ParametriRapida::colonna) {
        const toml::table col = toml::parse_file(dati + "/scenari/colonne_fulda.toml");
        if (const auto* a = col["colonna"].as_array())
            for (const auto& e : *a) {
                const toml::node_view<const toml::node> n{e};
                if (n["fazione"].value_or(std::string{}) != "nato") continue;
                const auto* pt = n["punti"].as_array();
                if (!pt || pt->size() < 2) continue;
                Bersaglio b;
                b.nome = n["nome"].value_or(std::string{});
                piano((*pt)[0].value_or(0.0), (*pt)[1].value_or(0.0), b.x, b.y);
                b.riga_obiettivi = "colonna = \"" + b.nome + "\"\nmezzi = 2\nprimari = []\nsecondari = []\nnome_primari = \"Mezzi\"";
                b.sommario = "In marcia: " + b.nome + ".";
                b.colonna = b.nome, b.mezzi = 2;
                b.compito1 = "fermare la colonna in marcia:";
                b.compito2 = "due mezzi fuori uso.";
                b.nome_primari = "Mezzi";
                scelte.push_back(b);
            }
    } else {
        for (const Luogo& l : luoghi.tutti()) {
            if (!l.pianta_presente || l.fazione != "nato" || (l.tipo != Luogo::Tipo::base && l.tipo != Luogo::Tipo::radar)) continue;
            Bersaglio b;
            b.nome = l.nome, b.x = l.x, b.y = l.y;
            b.riga_obiettivi = "luogo = \"" + l.nome + "\"\nstrutture = 1\nprimari = []\nsecondari = []\nnome_primari = \"Strutture\"";
            b.sommario = "Il sito di " + l.nome + ".";
            b.luogo = l.nome, b.strutture = 1;
            b.compito1 = "colpire una struttura del sito";
            b.compito2 = l.nome.substr(0, 31) + ".";
            b.nome_primari = "Strutture";
            scelte.push_back(b);
        }
    }
    // il bersaglio deve stare dall'altra parte: la stessa linea con cui il gioco dice chi è dove
    const CalendarioAereo cal = CalendarioAereo::carica(dati + "/traffico_aereo/rete.toml", terreno);
    std::erase_if(scelte, [&cal](const Bersaglio& q) { return cal.a_est(q.x, q.y); });
    for (auto& b : scelte) terreno.gradi(b.x, b.y, b.lat, b.lon), b.tipo = tipo;
    return scelte;
}

MissioneRapida genera_rapida(const ParametriRapida& p, const std::string& dati, const Terreno& terreno, const Luoghi& luoghi) {
    const std::uint32_t s = p.seme;
    int tipo = p.tipo == ParametriRapida::tipo_a_caso ? 1 + static_cast<int>(caso(s, 1) * 5.0) : p.tipo;
    tipo = std::clamp(tipo, 1, ParametriRapida::N_TIPI - 1);
    // --- il bersaglio, fra quel che c'è davvero nel teatro
    const CalendarioAereo cal = CalendarioAereo::carica(dati + "/traffico_aereo/rete.toml", terreno);
    const std::vector<Bersaglio> scelte = bersagli_teatro(tipo, dati, terreno, luoghi);
    const auto piano = [&terreno](double lat, double lon, double& x, double& y) { terreno.metri(lat, lon, x, y); };
    if (scelte.empty()) throw std::runtime_error(std::string("partita veloce: nel teatro non c'è nessun bersaglio di tipo ") + ParametriRapida::nome_tipo(tipo));
    const Bersaglio b = scelte[static_cast<std::size_t>(caso(s, 2) * static_cast<double>(scelte.size())) % scelte.size()];

    // --- il confine: dove si passa, all'andata e al ritorno
    const toml::table rete = toml::parse_file(dati + "/traffico_aereo/rete.toml");
    std::vector<std::array<double, 2>> confine;
    if (const auto* l = rete["confine"]["linea"].as_array())
        for (const auto& e : *l)
            if (const auto* q = e.as_array(); q && q->size() >= 2) {
                double x = 0, y = 0;
                piano((*q)[0].value_or(0.0), (*q)[1].value_or(0.0), x, y);
                confine.push_back({x, y});
            }
    if (confine.size() < 4) throw std::runtime_error("partita veloce: manca il confine in data/traffico_aereo/rete.toml");
    // l'andata: il punto del confine più vicino al bersaglio, spostato un poco a caso lungo la linea
    std::size_t vicino = 0;
    for (std::size_t i = 0; i < confine.size(); ++i)
        if (std::hypot(confine[i][0] - b.x, confine[i][1] - b.y) < std::hypot(confine[vicino][0] - b.x, confine[vicino][1] - b.y)) vicino = i;
    const int scarto = static_cast<int>(caso(s, 3) * 9.0) - 4;
    const std::size_t entra = static_cast<std::size_t>(std::clamp(static_cast<int>(vicino) + scarto, 0, static_cast<int>(confine.size()) - 1));
    // il ritorno: un altro punto, almeno 25 km più in là, dall'altra parte del bersaglio se si può
    std::size_t esce = entra;
    double meglio = 1e18;
    for (std::size_t i = 0; i < confine.size(); ++i) {
        const double d = std::hypot(confine[i][0] - confine[entra][0], confine[i][1] - confine[entra][1]);
        if (d < 25000.0) continue;
        const double costo = std::hypot(confine[i][0] - b.x, confine[i][1] - b.y) * (1.0 + 0.3 * caso(s, 4));
        if (costo < meglio) meglio = costo, esce = i;
    }
    // verso il bersaglio, da un punto del confine
    const auto verso = [&](const std::array<double, 2>& c, double metri) {
        const double dx = b.x - c[0], dy = b.y - c[1], n = std::max(std::hypot(dx, dy), 1.0);
        return std::array<double, 2>{c[0] + dx / n * metri, c[1] + dy / n * metri};
    };
    // oltre il confine finché si è davvero dalla nostra parte, poi ancora un margine; e al contrario verso il bersaglio
    // verso la Sosna, che è ben dentro: il confine non è dritto, e «lontano dal bersaglio» non sempre è casa
    double sosna_x = 0, sosna_y = 0;
    piano(SOSNA_LAT, SOSNA_LON, sosna_x, sosna_y);
    const auto da_noi = [&](const std::array<double, 2>& c, double margine) {
        const double dx = sosna_x - c[0], dy = sosna_y - c[1], n = std::max(std::hypot(dx, dy), 1.0);
        const auto passo = [&](double m) { return std::array<double, 2>{c[0] + dx / n * m, c[1] + dy / n * m}; };
        double m = 1000.0;
        while (m < n && !cal.a_est(passo(m)[0], passo(m)[1])) m += 1000.0;
        return passo(std::min(m + margine, n));
    };
    const auto da_loro = [&](const std::array<double, 2>& c, double margine) {
        double m = 1000.0;
        while (m < 60000.0 && cal.a_est(verso(c, m)[0], verso(c, m)[1])) m += 1000.0;
        return verso(c, m + margine);
    };
    const auto a = da_noi(confine[entra], 18000.0);   // la partenza in volo: già dalla nostra parte, ben dentro
    const auto p1 = da_loro(confine[entra], 5000.0);
    const double d1b = std::hypot(b.x - p1[0], b.y - p1[1]);
    const auto pi = verso(p1, std::max(d1b - 13000.0, d1b * 0.5));   // la corsa d'attacco: 13 km
    const auto p3 = da_loro(confine[esce], 5000.0);
    const auto pu = da_noi(confine[esce], 6000.0);
    // --- i tempi, a 850 km/h dalla partenza
    struct P {
        const char* nome;
        std::array<double, 2> q;
    };
    const std::vector<P> rotta{{"1", p1}, {"PI", pi}, {"B", {b.x, b.y}}, {"3", p3}, {"U", pu}};
    std::string righe_rotta;
    double t = 0.0;
    std::array<double, 2> prima = a;
    double t_b = 0.0;
    for (const P& r : rotta) {
        t += std::hypot(r.q[0] - prima[0], r.q[1] - prima[1]) / VELOCITA;
        prima = r.q;
        if (std::string(r.nome) == "B") t_b = t;
        double lat = 0, lon = 0;
        terreno.gradi(r.q[0], r.q[1], lat, lon);
        righe_rotta += "\n[[rotta]]\nnome = \"" + std::string(r.nome) + "\"\nlat = " + gradi(lat) + "\nlon = " + gradi(lon) + "\ntempo_s = " + std::to_string(static_cast<int>(std::lround(t))) + "\n";
    }
    // --- l'ora e il vento
    int ora = p.ora == ParametriRapida::ora_a_caso ? 1 + static_cast<int>(caso(s, 5) * 4.0) : p.ora;
    ora = std::clamp(ora, 1, 4);
    static constexpr int ORE[5] = {0, 6, 10, 17, 22};
    const int ore = ORE[ora] + static_cast<int>(caso(s, 6) * (ora == 4 ? 5.0 : 3.0)), minuti = static_cast<int>(caso(s, 7) * 6.0) * 10;
    const double vento = 2.0 + std::round(caso(s, 8) * 12.0) * 0.5;
    double alat = 0, alon = 0;
    terreno.gradi(a[0], a[1], alat, alon);
    const double prua = std::fmod(std::atan2(p1[0] - a[0], p1[1] - a[1]) * 180.0 / 3.14159265358979 + 360.0, 360.0);
    MissioneRapida m;
    m.nome = "Rapida " + p.codice_base().substr(2);   // 0.92: senza la lettera della qualità, che non cambia la missione
    m.bersaglio = b.nome;
    m.tipo = tipo;
    char h[64];
    std::snprintf(h, sizeof h, "ora_partenza = [%d, %d, 0]", (ore % 24), minuti);
    std::string t_ = "# Partita veloce (nodo 64): generata da engine/app/missione_rapida.cpp col codice " + p.codice() + ".\n# Stesso codice, stessa missione. Si può aprire nell'editor e salvare con un altro nome.\n\n";
    t_ += "nome = \"" + m.nome + "\"\nordine = " + std::to_string(100 + static_cast<int>(p.seme % 900)) + "\ndata = \"17 ottobre 1986\"\n" + h + "\nscenario = \"slice_fulda\"\n";
    t_ += "altri_siti = " + std::string(p.teatro_acceso ? "true" : "false") + "\nsommario = \"" + b.sommario + "\"\ndifficolta = \"RAPIDA\"\ncarta = \"CARTA DI LAVORO\"\n";
    t_ += "guerra = " + std::string(p.guerra() ? "true" : "false") + "\ncodice_rapida = \"" + p.codice() + "\"\n";
    t_ += "[meteo]\nvento_m_s = " + gradi(vento) + "\n";
    // 0.85: il gradino di conflitto, uno solo. `guerra` qui sopra resta per chi legge il foglio come prima
    t_ += "\n[conflitto]\nammessi = [\"" + std::string(chiave_gradino(p.gradino)) + "\"]\ndi_serie = \"" + chiave_gradino(p.gradino) + "\"\n";
    if (p.avversario != Qualita::di_linea) t_ += "avversario = \"" + std::string(chiave_qualita(p.avversario)) + "\"\n";   // 0.92: la qualità della NATO del codice
    if (p.patto != Qualita::di_linea) t_ += "qualita_patto = \"" + std::string(chiave_qualita(p.patto)) + "\"\n";   // 0.101.1 (D86): e quella del Patto
    t_ += "\n[partenza]\n" + std::string(p.in_volo ? "" : "decollo = true\n") + "lat = " + gradi(alat) + "\nlon = " + gradi(alon) + "\nsul_terreno_m = 300.0\nprua = " + gradi(prua) + "\n";
    t_ += righe_rotta;
    t_ += "\n[obiettivi]\n" + b.riga_obiettivi + "\nfinestra_s = " + std::to_string(static_cast<int>(std::lround(t_b + 600.0))) + "\nraggio_punto_m = 2000.0\nraggio_uscita_m = 3000.0\n";
    t_ += "\n[briefing]\ntimbro = \"SEGЯETISSIMO\"\nesemplare = \"Esemplare № 1\"\nprotocollo = \"Prot. № " + p.codice_base().substr(8) + "/R   17.10.86\"\nfoto = \"Foto 1  17.10.86\"\nrighe = [\n";
    std::vector<std::string> righe{"ORDINE DI COMBATTIMENTO № {ordine}", "al pilota del T-6S", "{data}, ore {ora}", "",
                                   p.guerra() ? "1. Situazione: guerra aperta." : "1. Situazione: pace. Nessuno",
                                   p.guerra() ? "   Nessuno chiede conto." : "   deve poter dire chi è stato."};
    for (const auto& r : righe_compito(b)) righe.push_back(r);
    for (const char* r : {"3. Passare il confine a 1,", "   corsa d'attacco da PI,", "   rientro per 3 e U.", "4. Emissioni radar vietate.", "   Codice di missione: {codice}.",
                          p.in_volo ? "5. Già in volo, a est del" : "5. Decollo dalla Sosna.", p.in_volo ? "   confine, a 300 m." : "", "", "Il comandante del reggimento", "colonnello"})
        righe.push_back(r);
    for (const auto& r : righe) t_ += "  \"" + r + "\",\n";
    t_ += "]\n";
    m.toml = t_;
    return m;
}

}  // namespace prizrak
