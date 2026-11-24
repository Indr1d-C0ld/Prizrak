#include "conflitto.hpp"

#include <algorithm>
#include <cstdlib>
#include <sstream>

#include "nato.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {
constexpr const char* NOMI[N_GRADINI] = {"guerra fredda", "crisi", "guerra limitata", "guerra convenzionale"};
constexpr const char* CHIAVI[N_GRADINI] = {"guerra_fredda", "crisi", "guerra_limitata", "guerra_convenzionale"};

std::string maiuscolo(std::string s) {
    for (auto& c : s) c = static_cast<char>(c >= 'a' && c <= 'z' ? c - 32 : c);
    return s;
}
}  // namespace

const char* nome_gradino(Gradino g) { return NOMI[std::clamp(static_cast<int>(g), 0, N_GRADINI - 1)]; }
const char* chiave_gradino(Gradino g) { return CHIAVI[std::clamp(static_cast<int>(g), 0, N_GRADINI - 1)]; }

bool gradino_da_chiave(const std::string& chiave, Gradino& g) {
    for (int i = 0; i < N_GRADINI; ++i)
        if (chiave == CHIAVI[i]) {
            g = static_cast<Gradino>(i);
            return true;
        }
    return false;
}

bool guerra_del_gradino(Gradino g) { return g == Gradino::guerra_limitata || g == Gradino::guerra_convenzionale; }
bool guerra_aperta_del_gradino(Gradino g) { return g == Gradino::guerra_convenzionale; }

double pavimento_tensione(Gradino g) {
    // guerra fredda 0 e crisi 1 sono del progetto (§3.10). In guerra limitata, fuori dalla zona, valgono le regole della crisi «con tutti svegli»:
    // 2 è la soglia da cui i caccia hanno l'ordine in metà tempo (caccia.cpp). PROPOSTA DI GIOCO. In guerra convenzionale la tensione non conta:
    // è la guerra aperta di oggi, e non si tocca
    switch (g) {
        case Gradino::crisi: return 1.0;
        case Gradino::guerra_limitata: return 2.0;
        default: return 0.0;
    }
}

LivelloNato livello_del_gradino(Gradino g) {
    switch (g) {
        case Gradino::guerra_fredda: return LivelloNato::pace;
        case Gradino::crisi: return LivelloNato::allerta;
        case Gradino::guerra_limitata: return LivelloNato::allerta;   // il livello fuori dalla zona delle operazioni, dappertutto: la zona è del nodo 93
        case Gradino::guerra_convenzionale: return LivelloNato::guerra;
    }
    return LivelloNato::pace;
}

Gradino gradino_del_mondo(bool guerra_aperta, double tensione) {
    return guerra_aperta ? Gradino::guerra_convenzionale : tensione >= 1.0 ? Gradino::crisi : Gradino::guerra_fredda;
}

Conflitto Conflitto::di_prima(bool guerra, double tensione_minima) {
    Conflitto c;
    c.di_serie = guerra ? Gradino::guerra_convenzionale : tensione_minima >= 1.0 ? Gradino::crisi : Gradino::guerra_fredda;
    c.ammessi[static_cast<std::size_t>(c.di_serie)] = true;
    return c;
}

bool Conflitto::piu_vicino(Gradino g, Gradino minimo, Gradino& trovato) const {
    int meglio = -1;
    for (int i = static_cast<int>(minimo); i < N_GRADINI; ++i)
        if (ammessi[static_cast<std::size_t>(i)] && (meglio < 0 || std::abs(i - static_cast<int>(g)) < std::abs(meglio - static_cast<int>(g)))) meglio = i;
    if (meglio < 0) return false;
    trovato = static_cast<Gradino>(meglio);
    return true;
}

std::string Conflitto::perche_no(Gradino g) const {
    if (ammette(g)) return {};
    if (const std::string& s = non_offerta[static_cast<std::size_t>(g)]; !s.empty()) return maiuscolo(s);
    int primo = -1, ultimo = -1;
    for (int i = 0; i < N_GRADINI; ++i)
        if (ammessi[static_cast<std::size_t>(i)]) {
            if (primo < 0) primo = i;
            ultimo = i;
        }
    if (primo < 0) return "NON OFFERTA";
    if (primo == ultimo) return std::string("NON OFFERTA: SOLO IN ") + maiuscolo(NOMI[primo]);
    // un attacco a guerra iniziata: in pace e in crisi non si colpisce
    if (primo >= static_cast<int>(Gradino::guerra_limitata)) return g == Gradino::guerra_fredda ? "NON IN PACE: SI COLPISCE SOLO A GUERRA INIZIATA" : "NON IN CRISI: SI COLPISCE SOLO A GUERRA INIZIATA";
    if (ultimo <= static_cast<int>(Gradino::crisi)) return "NON IN GUERRA: È UNA MISSIONE DEL TEMPO DI PACE";
    return std::string("NON OFFERTA IN ") + maiuscolo(NOMI[static_cast<int>(g)]);
}

std::vector<std::string> righe_situazione(Gradino g) {
    switch (g) {
        case Gradino::guerra_fredda: return {"1. Situazione: guerra fredda.", "   Il mondo non sa di noi, e", "   non deve saperlo."};
        case Gradino::crisi: return {"1. Situazione: crisi. Le forze", "   sono fuori dalle caserme;", "   nessuno ha ancora sparato."};
        case Gradino::guerra_limitata: return {"1. Situazione: guerra limitata.", "   Si spara, sotto regole", "   strette: non va allargata."};
        case Gradino::guerra_convenzionale: return {"1. Situazione: guerra aperta.", "   Prima ora delle operazioni."};
    }
    return {};
}

const std::array<VoceRegole, 8>& regole_del_gradino(Gradino g) {
    // docs/10 §3.4, riga per riga. PROPOSTA DI GIOCO. La zona delle operazioni non è ancora sulla carta (nodo 93): per questa notte è la rotta dell'ordine
    static const std::array<VoceRegole, 8> FREDDA{{
        {"Carico", "sensori e serbatoio di baia; niente armi."},
        {"A terra", "non si colpisce, mai."},
        {"In aria", "non si colpisce, mai."},
        {"Civili e siti protetti", "intoccabili."},
        {"Oltre il confine", "solo se l'ordine lo dice, una passata sola."},
        {"Emissioni", "vietate."},
        {"Se scoperti", "interrompere e rientrare; mai rispondere al fuoco."},
        {"Getto del carico", "è lasciare una prova: ultima risorsa."},
    }};
    static const std::array<VoceRegole, 8> CRISI{{
        {"Carico", "come in pace; ammessi i missili aria-aria d'autodifesa."},
        {"A terra", "non si colpisce, mai."},
        {"In aria", "solo dopo che l'altro ha sparato; resta una prova grave."},
        {"Civili e siti protetti", "intoccabili."},
        {"Oltre il confine", "solo se l'ordine lo dice, una passata sola."},
        {"Emissioni", "vietate."},
        {"Se scoperti", "interrompere e rientrare; mai rispondere al fuoco."},
        {"Getto del carico", "è lasciare una prova: ultima risorsa."},
    }};
    static const std::array<VoceRegole, 8> LIMITATA{{
        {"Carico", "armi per il bersaglio assegnato e l'autodifesa."},
        {"A terra", "solo il bersaglio assegnato, nella zona, identificato con tutti i criteri o autorizzato dal comando per radio."},
        {"In aria", "per autodifesa; un aereo assegnato solo se identificato."},
        {"Civili e siti protetti", "intoccabili."},
        {"Oltre il confine", "dentro la zona delle operazioni: stanotte, la rotta dell'ordine."},
        {"Emissioni", "vietate, salvo la richiesta d'autorizzazione."},
        {"Se scoperti", "proseguire solo se l'obiettivo lo vale: decidi tu, e ne rispondi."},
        {"Getto del carico", "ammesso dentro la zona."},
    }};
    static const std::array<VoceRegole, 8> CONVENZIONALE{{
        {"Carico", "secondo l'ordine."},
        {"A terra", "il bersaglio assegnato e i secondari dell'ordine, coi criteri del giorno."},
        {"In aria", "per autodifesa e contro i bersagli assegnati."},
        {"Civili e siti protetti", "intoccabili."},
        {"Oltre il confine", "secondo la rotta."},
        {"Emissioni", "radar vietato salvo ordine; radio per la conferma al gruppo d'urto."},
        {"Se scoperti", "proseguire."},
        {"Getto del carico", "ammesso."},
    }};
    switch (g) {
        case Gradino::crisi: return CRISI;
        case Gradino::guerra_limitata: return LIMITATA;
        case Gradino::guerra_convenzionale: return CONVENZIONALE;
        default: return FREDDA;
    }
}

std::vector<std::string> righe_regole(Gradino g, std::size_t larghezza) { return righe_regole(g, std::string{}, larghezza); }

bool dentro_zona(const std::vector<std::array<double, 2>>& p, double x, double y) {
    if (p.size() < 3) return false;
    bool dentro = false;
    for (std::size_t i = 0, j = p.size() - 1; i < p.size(); j = i++)
        if ((p[i][1] > y) != (p[j][1] > y) && x < (p[j][0] - p[i][0]) * (y - p[i][1]) / (p[j][1] - p[i][1]) + p[i][0]) dentro = !dentro;
    return dentro;
}

std::vector<std::string> righe_regole(Gradino g, const std::string& zona_testo, std::size_t larghezza) {
    std::vector<std::string> r;
    for (const VoceRegole& v : regole_del_gradino(g)) {
        // 0.86: in guerra limitata, se il foglio dichiara la zona, la voce «Oltre il confine» la dice
        const bool zona = g == Gradino::guerra_limitata && !zona_testo.empty() && std::string(v.voce) == "Oltre il confine";
        std::istringstream parole(std::string(v.voce) + ": " + (zona ? "dentro la zona: " + zona_testo : std::string(v.testo)));
        std::string riga;
        for (std::string p; parole >> p;) {
            if (!riga.empty() && conta_lettere(riga) + 1 + conta_lettere(p) > larghezza) {
                r.push_back(riga);
                riga = "  ";
            }
            riga += (riga.empty() ? "" : " ") + p;
        }
        r.push_back(riga);
    }
    return r;
}

}  // namespace prizrak
