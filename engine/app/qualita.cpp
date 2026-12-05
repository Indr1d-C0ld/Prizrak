#include "qualita.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {
constexpr const char* NOMI[N_QUALITA] = {"in addestramento", "di linea", "esperto", "scelto"};
constexpr const char* CHIAVI[N_QUALITA] = {"in_addestramento", "di_linea", "esperto", "scelto"};
constexpr char LETTERE[N_QUALITA] = {'A', 'L', 'E', 'S'};
}  // namespace

const char* nome_qualita(Qualita q) { return NOMI[std::clamp(static_cast<int>(q), 0, N_QUALITA - 1)]; }
const char* chiave_qualita(Qualita q) { return CHIAVI[std::clamp(static_cast<int>(q), 0, N_QUALITA - 1)]; }
char lettera_qualita(Qualita q) { return LETTERE[std::clamp(static_cast<int>(q), 0, N_QUALITA - 1)]; }

bool qualita_da_chiave(const std::string& chiave, Qualita& q) {
    for (int i = 0; i < N_QUALITA; ++i)
        if (chiave == CHIAVI[i]) {
            q = static_cast<Qualita>(i);
            return true;
        }
    return false;
}

bool qualita_da_lettera(char c, Qualita& q) {
    for (int i = 0; i < N_QUALITA; ++i)
        if (c == LETTERE[i]) {
            q = static_cast<Qualita>(i);
            return true;
        }
    return false;
}

std::string testo_coefficiente(double c) {
    char b[32];
    std::snprintf(b, sizeof b, "%.2f", c);
    std::string s = b;
    while (!s.empty() && s.back() == '0') s.pop_back();
    if (!s.empty() && s.back() == '.') s.pop_back();
    for (auto& ch : s)
        if (ch == '.') ch = ',';
    return s;
}

std::string campo_conflitto(const std::string& chiave_gradino, Qualita avversario) {
    if (avversario == Qualita::di_linea) return chiave_gradino;
    return chiave_gradino + ";avversario=" + chiave_qualita(avversario);
}

bool leggi_campo_conflitto(const std::string& campo, std::string& chiave_gradino, Qualita& avversario) {
    avversario = Qualita::di_linea;
    const std::size_t pv = campo.find(';');
    chiave_gradino = campo.substr(0, pv);
    if (pv == std::string::npos) return true;
    const std::string resto = campo.substr(pv + 1), prima = "avversario=";
    if (resto.compare(0, prima.size(), prima) != 0) return false;
    return qualita_da_chiave(resto.substr(prima.size()), avversario);
}

DatiQualita DatiQualita::carica(const std::string& file) {
    DatiQualita d;
    if (!std::filesystem::exists(file)) return d;
    toml::table t;
    try {
        t = toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
    const auto forbici = [&](const char* sezione, std::array<std::array<double, 2>, N_QUALITA>& dove) {
        for (int i = 0; i < N_QUALITA; ++i) {
            const auto* a = t[sezione][CHIAVI[i]].as_array();
            if (!a) continue;
            if (a->size() != 2) throw std::runtime_error(file + ": [" + sezione + "] " + CHIAVI[i] + ": servono due numeri, da e a");
            const double da = (*a)[0].value_or(-1.0), fino = (*a)[1].value_or(-1.0);
            if (!(da >= 0.0 && fino <= 1.0 && da < fino)) throw std::runtime_error(file + ": [" + sezione + "] " + CHIAVI[i] + ": 0 ≤ da < a ≤ 1 (una parte della forbice, non di più)");
            dove[static_cast<std::size_t>(i)] = {da, fino};
        }
        // «di linea» è il motore di prima: tutta la forbice. Il codice lo tiene uguale comunque (ForbiceQualita::di_linea), qui si controlla il file
        const auto& l = dove[static_cast<std::size_t>(Qualita::di_linea)];
        if (l[0] != 0.0 || l[1] != 1.0) throw std::runtime_error(file + ": [" + sezione + "] di_linea deve essere [0.0, 1.0]: è il motore di prima");
    };
    forbici("ritardi", d.ritardi);
    forbici("attenzione", d.attenzione);
    for (int i = 0; i < N_QUALITA; ++i) {
        const double c = t["coefficiente"][CHIAVI[i]].value_or(d.coefficiente[static_cast<std::size_t>(i)]);
        if (!(c > 0.0)) throw std::runtime_error(file + ": [coefficiente] " + CHIAVI[i] + ": positivo");
        d.coefficiente[static_cast<std::size_t>(i)] = c;
    }
    // 0.99 (regola forbici_099): le tre forbici con fonte del dossier 38 e i loro punti. Ogni punto dentro la sua forbice; «di linea» il valore di oggi
    const auto forbice = [&](const char* sezione, std::array<double, 2>& f) {
        if (const auto* a = t[sezione]["forbice"].as_array()) {
            if (a->size() != 2) throw std::runtime_error(file + ": [" + sezione + "] forbice: servono due numeri, il minimo e il massimo");
            f = {(*a)[0].value_or(-1.0), (*a)[1].value_or(-1.0)};
        }
        if (!(f[0] >= 0.0 && f[0] < f[1])) throw std::runtime_error(file + ": [" + sezione + "] forbice: 0 ≤ minimo < massimo");
    };
    const auto punti = [&](const char* sezione, const std::array<double, 2>& f, std::array<double, N_QUALITA>& dove, bool linea_nel_file) {
        for (int i = 0; i < N_QUALITA; ++i) {
            const bool linea = i == static_cast<int>(Qualita::di_linea);
            auto& x = dove[static_cast<std::size_t>(i)];
            if (const auto n = t[sezione][CHIAVI[i]]; n) {
                if (linea && !linea_nel_file) throw std::runtime_error(file + ": [" + sezione + "] di_linea: non si scrive, è il valore del suo file");
                x = n.value_or(-1.0);
                if (!(x >= f[0] && x <= f[1])) throw std::runtime_error(file + ": [" + sezione + "] " + CHIAVI[i] + ": fuori dalla forbice con fonte");
            }
        }
    };
    forbice("fuoco_vista", d.fuoco_vista_forbice);
    punti("fuoco_vista", d.fuoco_vista_forbice, d.fuoco_vista, true);
    d.fuoco_vista_tetto = t["fuoco_vista"]["tetto"].value_or(d.fuoco_vista_tetto);
    if (!(d.fuoco_vista_tetto > 0.0 && d.fuoco_vista_tetto <= 1.0)) throw std::runtime_error(file + ": [fuoco_vista] tetto: fra 0 e 1");
    if (d.fuoco_vista[static_cast<std::size_t>(Qualita::di_linea)] != 1.0) throw std::runtime_error(file + ": [fuoco_vista] di_linea deve essere 1.0: è il motore di prima");
    forbice("risponditore_guasto", d.risponditore_forbice);
    if (d.risponditore_forbice[1] > 1.0) throw std::runtime_error(file + ": [risponditore_guasto] forbice: è una probabilità");
    punti("risponditore_guasto", d.risponditore_forbice, d.p_risponditore, false);
    forbice("gci_patto", d.gci_forbice);
    punti("gci_patto", d.gci_forbice, d.gci_s, true);
    if (d.gci_s[static_cast<std::size_t>(Qualita::di_linea)] != GCI_DI_LINEA_S) throw std::runtime_error(file + ": [gci_patto] di_linea deve essere 30.0: è il motore di prima");
    return d;
}

QualitaParte DatiQualita::parte(Qualita q) const {
    QualitaParte p;
    p.livello = q;
    const auto i = static_cast<std::size_t>(q);
    const bool linea = q == Qualita::di_linea;
    p.ritardi = {ritardi[i][0], ritardi[i][1], linea};
    p.attenzione = {attenzione[i][0], attenzione[i][1], linea};
    // 0.99 (regola forbici_099): di linea i valori di oggi, cioè quelli di QualitaParte{}. Chi li toglie a regola spenta è il volo
    if (!linea) {
        p.fuoco_vista = {fuoco_vista[i], fuoco_vista_tetto, false};
        p.p_risponditore = p_risponditore[i];
        p.gci_s = gci_s[i];
    }
    return p;
}

}  // namespace prizrak
