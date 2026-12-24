// Gli obiettivi (nodo 118; docs/17_progetto_obiettivi_e_statistiche.md §4): il catalogo di data/obiettivi/*.toml, chi lo valuta dalle righe del libretto, e quello
// che stampa `prizrak --obiettivi`. Le regole e i nomi sono in obiettivi.hpp. Niente di qui entra nella simulazione, nel nastro o in `impronta_dati`.

#include "obiettivi.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <stdexcept>
#include <type_traits>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "fatti_sortita.hpp"

namespace prizrak {

namespace {

using Tipo = CampoObiettivi::Tipo;
using Verso = CampoObiettivi::Verso;

// Che cosa fa in volo ogni campo che una condizione può guardare. Chi non è qui si sa solo alla fine
constexpr const char* FISSI[] = {"genere", "missione", "gradino", "avversario", "regole_std", "ripreso", "macchina", "primari_tot", "imbarcate", "es_n", "eei_tot"};
constexpr const char* CRESCONO[] = {"durata_s", "km", "g_max", "quota_max_m", "sotto300_s", "sotto150_s", "ias_max_ms", "mach_max", "alto_s", "basso_fila_s", "oltre_s", "ombra_bassa_s", "traccia_s",
                                    "ultima_traccia_t", "illuminato_s", "emesso_oltre_s", "baie_s", "laser_s", "notte_s", "buio_s", "cella_s", "segue_suolo_s", "uno_spento_s", "spenti_s",
                                    "awacs_traccia_s", "scia_s", "sconosciuto_s", "battute_nascoste", "eclissi_s", "guerra", "aereo_perso", "civili", "protetti", "scoppi_fuori", "danni",
                                    "torre", "punti_tutti", "scarto_rotta_s", "fix", "primari", "lasciate", "lanci_aria", "colpi", "raffiche", "mezzi_cannone", "raffiche_notate", "bengala", "chaff",
                                    "sedotti", "agganci_rotti", "fuoco_subito", "dich_piene", "dich_non_lui", "dich_lontana_m", "fkp_identificati", "strisce_buone", "tentativi", "prese", "kg_presi",
                                    "frasi_rif", "osservatori", "accanto", "scorta_notata", "ordini_eseguiti", "attesa_tenuta", "lampada", "osservati_tipo", "intercettato", "saluti"};
constexpr const char* CALANO[] = {"g_min", "agl_min_m", "awacs_vicino_m", "scarto_min_m", "scarto_punto_s", "pellicola", "risposta_s"};
// I secondi contati dentro la durata: quelli che mancano a `durata_s` non tornano più
constexpr const char* DELLA_DURATA[] = {"alto_s", "oltre_s", "ombra_bassa_s", "traccia_s", "illuminato_s", "emesso_oltre_s", "baie_s", "laser_s", "notte_s", "buio_s", "cella_s", "segue_suolo_s",
                                        "uno_spento_s", "spenti_s", "awacs_traccia_s", "eclissi_s"};

// Le parole che il libretto scrive in un campo. Un campo che non è qui (`missione`, `regime`) prende i nomi dai dati: li controlla la prova del catalogo
const std::map<std::string, std::set<std::string>>& vocabolario() {
    static const std::map<std::string, std::set<std::string>> v = {
        {"genere", {"missione", "veloce", "editor", "esercizio", "libero"}},
        {"gradino", {"guerra_fredda", "crisi", "guerra_limitata", "guerra_convenzionale"}},
        {"avversario", {"in_addestramento", "di_linea", "esperto", "scelto"}},
        {"fine", {"rientro", "abbattuto", "schianto", "interrotta", "fuori_zona", "altrove", "eiezione", "ammaraggio"}},
        {"negabilita", {"piena", "dubbi", "sospetto", "attribuita", "crisi"}},
        {"visti", {"no", "sospettati", "tracciati", "identificati", "fotografati"}},
        {"ricerca", {"recuperato", "passato", "preso", "trovato_morto", "non_trovato"}},
        {"fermo", {"no", "sosna", "pista_amica", "pista_nemica", "fuori"}},
    };
    return v;
}

std::string ripulito(const std::string& s) {
    const std::size_t a = s.find_first_not_of(' ');
    return a == std::string::npos ? std::string{} : s.substr(a, s.find_last_not_of(' ') - a + 1);
}

std::vector<std::string> tagliato(const std::string& s, const std::string& separatore) {
    std::vector<std::string> o;
    for (std::size_t p = 0;;) {
        const std::size_t q = s.find(separatore, p);
        o.push_back(ripulito(s.substr(p, q == std::string::npos ? q : q - p)));
        if (q == std::string::npos) return o;
        p = q + separatore.size();
    }
}

// --- un volo, coi campi per indice ---

struct Volo {
    std::vector<std::optional<double>> numeri;
    std::vector<std::optional<std::string>> parole;
    std::string chiave, quando, missione;
    explicit Volo(std::size_t n) : numeri(n), parole(n) {}
};

int campo_fisso(const char* nome) {
    const int i = indice_campo(nome);
    if (i < 0) throw std::logic_error(std::string("obiettivi: il campo ") + nome + " non c'è più");
    return i;
}

Volo volo_da_riga(const RigaLibretto& r) {
    const auto& campi = campi_obiettivi();
    Volo v(campi.size());
    for (const auto& [nome, valore] : r.campi) {
        const int i = indice_campo(nome);
        if (i < 0) continue;   // di una versione futura
        const auto k = static_cast<std::size_t>(i);
        switch (campi[k].tipo) {
            case Tipo::numero: v.numeri[k] = da_numero_libretto(valore); break;
            case Tipo::si_no:
                if (const auto x = da_numero_libretto(valore)) v.numeri[k] = *x != 0.0 ? 1.0 : 0.0;
                break;
            case Tipo::parola:
            case Tipo::elenco: v.parole[k] = valore; break;
            case Tipo::voci: break;
        }
    }
    if (const std::string* s = r.testo("chiave")) v.chiave = *s;
    if (const std::string* s = r.testo("quando")) v.quando = *s;
    if (const std::string* s = r.testo("missione")) v.missione = *s;
    return v;
}

Volo volo_da_fatti(const FattiSortita& f) {
    Volo v(campi_obiettivi().size());
    std::size_t k = 0;
    per_ogni_campo(f, [&](const char*, const auto& campo) {
        using T = typename std::decay_t<decltype(campo)>::value_type;
        if (campo) {
            if constexpr (std::is_same_v<T, std::string>) v.parole[k] = *campo;
            else if constexpr (std::is_same_v<T, bool> || std::is_same_v<T, int> || std::is_same_v<T, double>) v.numeri[k] = static_cast<double>(*campo);
        }
        ++k;
    });
    v.chiave = f.chiave.value_or(""), v.quando = f.quando.value_or(""), v.missione = f.missione.value_or("");
    return v;
}

// --- vero o falso ---

constexpr double SOFFIO = 1e-9;   // il libretto ha tre decimali: due valori così vicini sono lo stesso

bool confronta(double a, Segno s, double b) {
    switch (s) {
        case Segno::uguale: return std::abs(a - b) <= SOFFIO;
        case Segno::diverso: return std::abs(a - b) > SOFFIO;
        case Segno::minore: return a < b - SOFFIO;
        case Segno::al_piu: return a <= b + SOFFIO;
        case Segno::maggiore: return a > b + SOFFIO;
        case Segno::almeno: return a >= b - SOFFIO;
    }
    return false;
}

std::optional<double> a_sinistra(const Confronto& c, const Volo& v) {
    const auto& x = v.numeri[static_cast<std::size_t>(c.campo)];
    if (!x || c.meno < 0) return x;
    const auto& y = v.numeri[static_cast<std::size_t>(c.meno)];
    if (!y) return {};
    return *x - *y;
}

// Un campo assente, da una parte o dall'altra, non soddisfa mai: nemmeno «= 0», nemmeno «!=»
bool vero(const Confronto& c, const Volo& v) {
    if (!c.parole.empty()) {
        const auto k = static_cast<std::size_t>(c.campo);
        const auto& s = v.parole[k];
        if (!s) return false;
        const auto fra_quelle = [&](const std::string& q) { return std::find(c.parole.begin(), c.parole.end(), q) != c.parole.end(); };
        if (campi_obiettivi()[k].tipo == Tipo::elenco) {   // «=»: tutte fra quelle; «!=»: nessuna
            const std::vector<std::string> nomi = tagliato(*s, ",");
            return c.segno == Segno::uguale ? std::all_of(nomi.begin(), nomi.end(), fra_quelle) : std::none_of(nomi.begin(), nomi.end(), fra_quelle);
        }
        return fra_quelle(*s) == (c.segno == Segno::uguale);
    }
    const auto x = a_sinistra(c, v);
    if (!x) return false;
    if (c.altro >= 0) {
        const auto& y = v.numeri[static_cast<std::size_t>(c.altro)];
        return y && confronta(*x, c.segno, *y);
    }
    if (c.segno == Segno::diverso) return std::all_of(c.numeri.begin(), c.numeri.end(), [&](double y) { return confronta(*x, c.segno, y); });
    return std::any_of(c.numeri.begin(), c.numeri.end(), [&](double y) { return confronta(*x, c.segno, y); });
}

bool vera(const Condizione& c, const Volo& v) {
    return std::any_of(c.uno_di.begin(), c.uno_di.end(), [&](const Confronto& q) { return vero(q, v); });
}
bool vere(const std::vector<Condizione>& c, const Volo& v, std::size_t da = 0, std::size_t a = std::string::npos) {
    for (std::size_t i = da; i < std::min(a, c.size()); ++i)
        if (!vera(c[i], v)) return false;
    return true;
}

// --- il linguaggio ---

[[noreturn]] void sbagliato(const std::string& file, int riga, const std::string& che) { throw std::runtime_error(file + ":" + std::to_string(riga) + ": " + che); }

Confronto confronto_da_testo(const std::string& testo, const std::string& file, int riga) {
    const auto no = [&](const std::string& che) { sbagliato(file, riga, "«" + testo + "»: " + che); };
    std::vector<std::string> p;
    for (const std::string& q : tagliato(testo, " "))
        if (!q.empty()) p.push_back(q);
    Confronto c;
    const auto campo = [&](const std::string& nome) {
        const int i = indice_campo(nome);
        if (i < 0) no("il campo «" + nome + "» non c'è");
        if (campi_obiettivi()[static_cast<std::size_t>(i)].tipo == Tipo::voci) no("il campo «" + nome + "» è un elenco di voci: non si confronta");
        return i;
    };
    if (p.size() < 3) no("serve «campo segno valore»");
    std::size_t k = 0;
    c.campo = campo(p[k++]);
    if (p[k] == "-") {
        if (p.size() < 5) no("serve «campo - campo segno valore»");
        c.meno = campo(p[k + 1]);
        k += 2;
    }
    static const std::map<std::string, Segno> SEGNI = {{"=", Segno::uguale}, {"!=", Segno::diverso}, {"<", Segno::minore}, {"<=", Segno::al_piu}, {">", Segno::maggiore}, {">=", Segno::almeno}};
    const auto s = SEGNI.find(p[k]);
    if (s == SEGNI.end()) no("il segno «" + p[k] + "» non c'è (=, !=, <, <=, >, >=)");
    c.segno = s->second;
    if (k + 1 >= p.size()) no("dopo il segno manca il valore");
    std::string a_destra;   // un nome può avere spazi: «FAB-500 M-62»
    for (std::size_t i = k + 1; i < p.size(); ++i) a_destra += (a_destra.empty() ? "" : " ") + p[i];
    const std::vector<std::string> valori = tagliato(a_destra, "|");
    if (std::any_of(valori.begin(), valori.end(), [](const std::string& q) { return q.empty(); })) no("manca un valore");
    const bool uguaglianza = c.segno == Segno::uguale || c.segno == Segno::diverso;
    if (valori.size() > 1 && !uguaglianza) no("più valori vanno solo con = e !=");
    const CampoObiettivi& d = campi_obiettivi()[static_cast<std::size_t>(c.campo)];
    if (c.meno >= 0 && (d.tipo != Tipo::numero || campi_obiettivi()[static_cast<std::size_t>(c.meno)].tipo != Tipo::numero)) no("si sottraggono solo i numeri");
    switch (d.tipo) {
        case Tipo::parola:
        case Tipo::elenco: {
            if (!uguaglianza) no("«" + d.nome + "» è fatto di parole: vanno solo = e !=");
            const auto v = vocabolario().find(d.nome);
            for (const std::string& q : valori)
                if (v != vocabolario().end() && !v->second.count(q)) no("«" + q + "» non è una parola di «" + d.nome + "»");
            c.parole = valori;
            break;
        }
        case Tipo::si_no:
            if (!uguaglianza || valori.size() > 1 || (a_destra != "si" && a_destra != "no")) no("«" + d.nome + "» è sì o no: «= si» o «= no»");
            c.numeri = {a_destra == "si" ? 1.0 : 0.0};
            break;
        case Tipo::numero:
            if (valori.size() == 1 && !da_numero_libretto(a_destra)) {
                c.altro = campo(a_destra);
                if (campi_obiettivi()[static_cast<std::size_t>(c.altro)].tipo != Tipo::numero) no("«" + a_destra + "» non è un numero");
                break;
            }
            for (const std::string& q : valori) {
                const auto x = da_numero_libretto(q);
                if (!x) no("«" + q + "» non è un numero");
                c.numeri.push_back(*x);
            }
            break;
        default: no("il campo «" + d.nome + "» non si confronta: si conta con «diversi»");
    }
    return c;
}

Condizione condizione_da_testo(const std::string& testo, const std::string& file, int riga) {
    Condizione c;
    c.testo = testo;
    for (const std::string& q : tagliato(testo, " oppure ")) c.uno_di.push_back(confronto_da_testo(q, file, riga));
    return c;
}

// Quello che ogni volo deve avere, scritto con lo stesso linguaggio. Le prime tre dicono se il volo è di quelli che contano; le altre, com'è andato
void metti_la_base(Obiettivo& o) {
    std::string generi;
    bool scuola = false, solo_scuola = true;
    for (const std::string& g : o.generi) {
        const bool sua = g == "esercizio" || g == "libero";
        generi += (generi.empty() ? "" : "|") + g, scuola |= sua, solo_scuola &= sua;
    }
    std::vector<std::string> t = {"genere = " + generi, "regole_std = si", "ripreso = no"};
    o.natura = t.size();
    if (o.voli != Obiettivo::Voli::anche_perse) t.push_back("aereo_perso = no");
    // l'addestramento non ha l'escalation: il campo manca, e non la si chiede
    t.push_back(scuola ? "guerra = no oppure genere = esercizio|libero" : "guerra = no");
    if (o.voli == Obiettivo::Voli::riuscite) {
        t.push_back("esito = 1");
        // annullata in testata pista dalla lampada della torre: chi resta fermo ha obbedito, e per il gioco è una riuscita. Ma non è un volo
        if (!solo_scuola) t.push_back(scuola ? "lampada = no oppure genere = esercizio|libero" : "lampada = no");
    }
    for (const std::string& q : t) o.base.push_back(condizione_da_testo(q, o.file, o.riga));
}

// L'escalation della guerra limitata (giudizio.cpp, «il passaggio di gradino per colpa nostra»): nel libretto `guerra` dice solo quella dei primi due gradini
bool guerra_allargata(const Volo& v) {
    static const int gradino = campo_fisso("gradino"), scoppi = campo_fisso("scoppi_fuori"), protetti = campo_fisso("protetti");
    const auto& g = v.parole[static_cast<std::size_t>(gradino)];
    if (!g || *g != "guerra_limitata") return false;
    return v.numeri[static_cast<std::size_t>(scoppi)].value_or(0.0) > 0.0 || v.numeri[static_cast<std::size_t>(protetti)].value_or(0.0) > 0.0;
}

// --- il file ---

struct Lettore {
    const std::string& file;
    static int riga(const toml::node& n) { return static_cast<int>(n.source().begin.line); }

    void chiavi(const toml::table& t, const std::set<std::string>& note, const std::string& dove) const {
        for (const auto& [k, v] : t)
            if (!note.count(std::string(k.str()))) sbagliato(file, static_cast<int>(k.source().begin.line), "la chiave «" + std::string(k.str()) + "» non c'è " + dove);
    }
    std::string testo(const toml::table& t, const char* chiave) const {
        const toml::node* n = t.get(chiave);
        if (!n) sbagliato(file, riga(t), std::string("manca «") + chiave + "»");
        const auto s = n->value_exact<std::string>();
        if (!s || ripulito(*s).empty()) sbagliato(file, riga(*n), std::string("«") + chiave + "» vuole un testo");
        return *s;
    }
    double numero(const toml::node& n, const std::string& chiave) const {
        const auto x = n.is_number() ? n.value<double>() : std::nullopt;
        if (!x || !std::isfinite(*x)) sbagliato(file, riga(n), "«" + chiave + "» vuole un numero");
        return *x;
    }
    std::vector<std::pair<std::string, int>> testi(const toml::table& t, const char* chiave) const {
        std::vector<std::pair<std::string, int>> o;
        const toml::node* n = t.get(chiave);
        if (!n) return o;
        const toml::array* a = n->as_array();
        if (!a) sbagliato(file, riga(*n), std::string("«") + chiave + "» vuole un elenco di testi");
        for (const toml::node& q : *a) {
            const auto s = q.value_exact<std::string>();
            if (!s) sbagliato(file, riga(q), std::string("«") + chiave + "» vuole un elenco di testi");
            o.emplace_back(*s, riga(q));
        }
        if (o.empty()) sbagliato(file, riga(*n), std::string("«") + chiave + "» è vuoto");
        return o;
    }

    Obiettivo obiettivo(const toml::table& t, bool serie) const {
        std::set<std::string> note = {"id", "nome", "testo", "nascosto", "generi", "voli", "conta", "campo", "verso", "scala", "unita", "condizioni", "prima"};
        note.insert(serie ? "gradi" : "quanti");
        chiavi(t, note, serie ? "in una serie" : "in un singolo");
        Obiettivo o;
        o.file = file, o.riga = riga(t), o.serie = serie;
        o.id = testo(t, "id"), o.nome = testo(t, "nome"), o.testo = testo(t, "testo");
        if (!std::all_of(o.id.begin(), o.id.end(), [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_'; }))
            sbagliato(file, riga(*t.get("id")), "l'identificativo «" + o.id + "» vuole solo minuscole, cifre e «_»");
        if (const toml::node* n = t.get("nascosto")) {
            const auto b = n->value_exact<bool>();
            if (!b) sbagliato(file, riga(*n), "«nascosto» vuole true o false");
            o.nascosto = *b;
        }
        for (const auto& [g, r] : testi(t, "generi")) {
            if (!vocabolario().at("genere").count(g)) sbagliato(file, r, "il genere «" + g + "» non c'è");
            o.generi.push_back(g);
        }
        if (o.generi.empty()) o.generi = {"missione", "veloce"};
        const auto scelta = [&](const char* chiave, const auto& voci, auto& dove) {
            const toml::node* n = t.get(chiave);
            if (!n) return false;
            const std::string s = testo(t, chiave);
            const auto it = voci.find(s);
            if (it == voci.end()) sbagliato(file, riga(*n), std::string("«") + chiave + "» non può essere «" + s + "»");
            dove = it->second;
            return true;
        };
        static const std::map<std::string, Obiettivo::Voli> VOLI = {{"valide", Obiettivo::Voli::valide}, {"riuscite", Obiettivo::Voli::riuscite}, {"anche_perse", Obiettivo::Voli::anche_perse}};
        using C = Obiettivo::Conta;
        static const std::map<std::string, C> CONTA = {{"voli", C::voli}, {"somma", C::somma}, {"diversi", C::diversi}, {"record", C::record}, {"fila", C::fila}, {"uguali", C::uguali}, {"dopo", C::dopo}};
        static const std::map<std::string, bool> VERSO = {{"almeno", false}, {"al_piu", true}};
        scelta("voli", VOLI, o.voli);
        scelta("conta", CONTA, o.conta);
        const bool vuole_campo = o.conta != C::voli && o.conta != C::fila;
        if (const toml::node* n = t.get("campo")) {
            if (!vuole_campo) sbagliato(file, riga(*n), "«campo» non serve a chi conta i voli");
            const std::string nome = testo(t, "campo");
            o.campo = indice_campo(nome);
            if (o.campo < 0) sbagliato(file, riga(*n), "il campo «" + nome + "» non c'è");
            const Tipo tipo = campi_obiettivi()[static_cast<std::size_t>(o.campo)].tipo;
            const bool misura = o.conta == C::somma || o.conta == C::record;
            if (tipo == Tipo::voci || (misura && tipo != Tipo::numero)) sbagliato(file, riga(*n), "il campo «" + nome + "» non si conta così");
        } else if (vuole_campo) {
            sbagliato(file, o.riga, "«" + o.id + "»: manca «campo»");
        }
        if (const bool c_e = scelta("verso", VERSO, o.al_piu); c_e != (o.conta == C::record))
            sbagliato(file, c_e ? riga(*t.get("verso")) : o.riga, c_e ? "«verso» serve solo ai record" : "«" + o.id + "»: un record vuole «verso», almeno o al_piu");
        if (const toml::node* n = t.get("scala")) {
            o.scala = numero(*n, "scala");
            if (o.scala <= 0.0 || (o.conta != C::somma && o.conta != C::record)) sbagliato(file, riga(*n), "«scala» è più di zero, e serve solo alle somme e ai record");
        }
        if (t.contains("unita")) o.unita = testo(t, "unita");
        for (const auto& [q, r] : testi(t, "condizioni")) o.condizioni.push_back(condizione_da_testo(q, file, r));
        for (const auto& [q, r] : testi(t, "prima")) o.prima.push_back(condizione_da_testo(q, file, r));
        if (o.prima.empty() != (o.conta != C::dopo)) sbagliato(file, o.riga, "«" + o.id + "»: «prima» serve a chi conta «dopo», e solo a lui");
        if (serie) {
            const toml::node* n = t.get("gradi");
            const toml::array* a = n ? n->as_array() : nullptr;
            if (!a || a->size() != 3) sbagliato(file, n ? riga(*n) : o.riga, "«" + o.id + "»: una serie vuole tre «gradi»: bronzo, argento, oro");
            for (const toml::node& q : *a) o.gradi.push_back(numero(q, "gradi"));
            for (std::size_t i = 0; i < 3; ++i)
                if (o.gradi[i] <= 0.0 || (i > 0 && (o.al_piu ? o.gradi[i] >= o.gradi[i - 1] : o.gradi[i] <= o.gradi[i - 1])))
                    sbagliato(file, riga(*n), "«" + o.id + "»: ogni grado dev'essere più di zero e più difficile di quello prima");
        } else {
            o.gradi = {1.0};
            if (const toml::node* n = t.get("quanti")) {
                o.gradi[0] = numero(*n, "quanti");
                if (o.gradi[0] <= 0.0) sbagliato(file, riga(*n), "«quanti» è più di zero");
            }
        }
        const bool interi = o.conta != C::somma && o.conta != C::record;
        for (const double g : o.gradi)
            if (interi && g != std::floor(g)) sbagliato(file, o.riga, "«" + o.id + "»: qui si contano cose intere");
        metti_la_base(o);
        return o;
    }
};

}  // namespace

// --- i campi ---

const std::vector<CampoObiettivi>& campi_obiettivi() {
    static const std::vector<CampoObiettivi> campi = [] {
        std::vector<CampoObiettivi> r;
        const FattiSortita vuoti;
        const auto fra = [](const auto& elenco, const std::string& nome) { return std::any_of(std::begin(elenco), std::end(elenco), [&](const char* q) { return nome == q; }); };
        per_ogni_campo(vuoti, [&](const char* nome, const auto& campo) {
            using T = typename std::decay_t<decltype(campo)>::value_type;
            CampoObiettivi c;
            c.nome = nome;
            c.tipo = std::is_same_v<T, bool> ? Tipo::si_no : std::is_same_v<T, std::string> ? Tipo::parola : std::is_same_v<T, std::vector<VoceLibretto>> ? Tipo::voci : Tipo::numero;
            if (c.nome == "armi_a_segno") c.tipo = Tipo::elenco;
            c.verso = fra(FISSI, c.nome) ? Verso::fisso : fra(CRESCONO, c.nome) ? Verso::cresce : fra(CALANO, c.nome) ? Verso::cala : Verso::fine;
            c.parte_della_durata = fra(DELLA_DURATA, c.nome);
            r.push_back(std::move(c));
        });
        return r;
    }();
    return campi;
}

int indice_campo(const std::string& nome) {
    static const std::map<std::string, int> indici = [] {
        std::map<std::string, int> m;
        for (const CampoObiettivi& c : campi_obiettivi()) m.emplace(c.nome, static_cast<int>(m.size()));
        return m;
    }();
    const auto it = indici.find(nome);
    return it == indici.end() ? -1 : it->second;
}

// --- il catalogo ---

Catalogo Catalogo::da_testi(const std::vector<std::pair<std::string, std::string>>& file_e_testo) {
    Catalogo c;
    std::vector<std::pair<int, std::vector<Obiettivo>>> gruppi;   // per file: la categoria (indice in arrivo) e i suoi
    std::map<std::string, std::string> visti;                    // identificativo → dov'era
    for (const auto& [file, testo] : file_e_testo) {
        toml::table t;
        try {
            t = toml::parse(testo, file);
        } catch (const toml::parse_error& e) {
            sbagliato(file, static_cast<int>(e.source().begin.line), std::string(e.description()));
        }
        const Lettore l{file};
        l.chiavi(t, {"categoria", "serie", "singolo"}, "in cima al file");
        const toml::table* k = t["categoria"].as_table();
        if (!k) sbagliato(file, 1, "manca [categoria]");
        l.chiavi(*k, {"id", "nome", "ordine"}, "in [categoria]");
        Categoria g;
        g.id = l.testo(*k, "id"), g.nome = l.testo(*k, "nome");
        const toml::node* n = k->get("ordine");
        if (!n) sbagliato(file, Lettore::riga(*k), "manca «ordine»");
        g.ordine = static_cast<int>(l.numero(*n, "ordine"));
        for (const Categoria& q : c.categorie)
            if (q.id == g.id || q.ordine == g.ordine) sbagliato(file, Lettore::riga(*k), "la categoria «" + g.id + "» ha l'identificativo o l'ordine di «" + q.id + "»");
        std::vector<Obiettivo> suoi;
        for (const bool serie : {true, false}) {
            const char* nome = serie ? "serie" : "singolo";
            const toml::node* e = t.get(nome);
            if (!e) continue;
            const toml::array* a = e->as_array();
            if (!a || !a->is_homogeneous<toml::table>()) sbagliato(file, Lettore::riga(*e), std::string("serve [[") + nome + "]]");
            for (const toml::node& q : *a) {
                Obiettivo o = l.obiettivo(*q.as_table(), serie);
                const auto [it, nuovo] = visti.emplace(o.id, file + ":" + std::to_string(o.riga));
                if (!nuovo) sbagliato(file, o.riga, "l'identificativo «" + o.id + "» c'è già in " + it->second);
                suoi.push_back(std::move(o));
            }
        }
        if (suoi.empty()) sbagliato(file, 1, "la categoria «" + g.id + "» non ha obiettivi");
        c.categorie.push_back(std::move(g));
        gruppi.emplace_back(c.categorie.back().ordine, std::move(suoi));
    }
    std::sort(c.categorie.begin(), c.categorie.end(), [](const Categoria& a, const Categoria& b) { return a.ordine < b.ordine; });
    std::sort(gruppi.begin(), gruppi.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (std::size_t i = 0; i < gruppi.size(); ++i)
        for (Obiettivo& o : gruppi[i].second) o.categoria = static_cast<int>(i), c.obiettivi.push_back(std::move(o));
    return c;
}

Catalogo Catalogo::carica(const std::string& cartella) {
    std::vector<std::string> file;
    std::error_code e;
    for (std::filesystem::directory_iterator i(cartella, e), fine; !e && i != fine; i.increment(e))
        if (i->path().extension() == ".toml") file.push_back(i->path().string());
    if (file.empty()) throw std::runtime_error(cartella + ": nessun catalogo degli obiettivi");
    std::sort(file.begin(), file.end());
    std::vector<std::pair<std::string, std::string>> testi;
    for (const std::string& f : file) {
        std::ifstream q(f, std::ios::binary);
        std::string s((std::istreambuf_iterator<char>(q)), {});
        if (!q) throw std::runtime_error(f + ": non si legge");
        testi.emplace_back(f, std::move(s));
    }
    return da_testi(testi);
}

const Obiettivo* Catalogo::trova(const std::string& id) const {
    for (const Obiettivo& o : obiettivi)
        if (o.id == id) return &o;
    return nullptr;
}

int Catalogo::gradi() const {
    int n = 0;
    for (const Obiettivo& o : obiettivi) n += static_cast<int>(o.gradi.size());
    return n;
}

// --- chi valuta ---

int StatoObiettivo::presi() const {
    return static_cast<int>(std::count_if(gradi.begin(), gradi.end(), [](const auto& g) { return g.has_value(); }));
}

double StatoObiettivo::parte(bool al_piu) const {
    if (!valore) return 0.0;
    if (al_piu) return *valore <= soglia ? 1.0 : std::clamp(soglia / *valore, 0.0, 1.0);
    return soglia > 0.0 ? std::clamp(*valore / soglia, 0.0, 1.0) : 1.0;
}

Valutazione valuta(const Catalogo& c, const Libretto& l, const std::string& aperta) {
    Valutazione r;
    r.stati.resize(c.obiettivi.size());
    std::vector<Volo> voli;
    std::map<std::string, std::string> missioni;   // chiave → missione, per le righe O
    for (const RigaLibretto& q : l.sortite()) {
        const std::string& chiave = *q.testo("chiave");
        if (const std::string* m = q.testo("missione")) missioni.emplace(chiave, *m);
        if (aperta.empty() || chiave != aperta) voli.push_back(volo_da_riga(q));
    }

    // quelli già scritti: valgono come sono, qualunque cosa dicano oggi il catalogo e i voli
    std::map<std::string, std::size_t> dove;
    for (std::size_t i = 0; i < c.obiettivi.size(); ++i) dove.emplace(c.obiettivi[i].id, i);
    for (const RigaLibretto& q : l.righe) {
        if (q.genere != "O") continue;
        const std::string* id = q.testo("obiettivo");
        const int grado = q.intero("grado").value_or(0);
        const auto it = id ? dove.find(*id) : dove.end();
        if (it == dove.end() || grado < 1 || grado > static_cast<int>(c.obiettivi[it->second].gradi.size())) {
            r.fuori_catalogo.push_back(q);
            continue;
        }
        auto& g = r.stati[it->second].gradi[static_cast<std::size_t>(grado - 1)];
        if (g) continue;   // due righe uguali, di un file ritoccato a mano: vale la prima
        PresaObiettivo p;
        p.scritta = true;
        if (const std::string* s = q.testo("chiave")) p.chiave = *s;
        if (const std::string* s = q.testo("quando")) p.quando = *s;
        if (const auto m = missioni.find(p.chiave); m != missioni.end()) p.missione = m->second;
        g = std::move(p);
    }

    struct Nuova {
        std::size_t volo, obiettivo;
        int grado;
    };
    std::vector<Nuova> nuove;
    using C = Obiettivo::Conta;
    for (std::size_t i = 0; i < c.obiettivi.size(); ++i) {
        const Obiettivo& o = c.obiettivi[i];
        StatoObiettivo& stato = r.stati[i];
        const auto campo = static_cast<std::size_t>(std::max(o.campo, 0));
        double fatto = 0.0;                       // voli, somma, diversi, fila, uguali, dopo
        std::optional<double> migliore;           // record
        std::map<std::string, int> per_valore;    // diversi, uguali; e i valori che hanno già avuto il loro «prima»
        std::set<std::string> col_prima;
        const auto valori = [&](const Volo& v) {
            std::vector<std::string> o_;
            if (v.parole[campo]) {
                if (campi_obiettivi()[campo].tipo != Tipo::elenco) o_.push_back(*v.parole[campo]);
                else
                    for (std::string& q : tagliato(*v.parole[campo], ","))
                        if (!q.empty()) o_.push_back(std::move(q));
            } else if (v.numeri[campo]) {
                o_.push_back(numero_libretto(*v.numeri[campo]));
            }
            return o_;
        };
        for (std::size_t k = 0; k < voli.size(); ++k) {
            const Volo& v = voli[k];
            if (!vere(o.base, v, 0, o.natura)) continue;   // di un altro genere, con le regole cambiate, ripreso: come se non ci fosse
            const bool buono = !guerra_allargata(v) && vere(o.base, v, o.natura);
            const bool conta = buono && vere(o.condizioni, v);
            switch (o.conta) {
                case C::voli: fatto += conta; break;
                case C::fila: fatto = conta ? fatto + 1.0 : 0.0; break;
                case C::somma:
                    if (conta && v.numeri[campo]) fatto += *v.numeri[campo] / o.scala;
                    break;
                case C::record:
                    if (conta && v.numeri[campo]) {
                        const double x = *v.numeri[campo] / o.scala;
                        migliore = !migliore ? x : o.al_piu ? std::min(*migliore, x) : std::max(*migliore, x);
                    }
                    break;
                case C::diversi:
                    if (conta)
                        for (const std::string& q : valori(v)) per_valore[q] = 1;
                    fatto = static_cast<double>(per_valore.size());
                    break;
                case C::uguali:
                    if (conta)
                        for (const std::string& q : valori(v)) fatto = std::max(fatto, static_cast<double>(++per_valore[q]));
                    break;
                case C::dopo:
                    for (const std::string& q : valori(v)) {
                        if (conta && col_prima.count(q)) fatto += 1.0;
                        if (buono && vere(o.prima, v)) col_prima.insert(q);
                    }
                    break;
            }
            for (std::size_t g = 0; g < o.gradi.size(); ++g) {
                if (stato.gradi[g]) continue;
                const bool preso = o.conta == C::record ? migliore && confronta(*migliore, o.al_piu ? Segno::al_piu : Segno::almeno, o.gradi[g]) : confronta(fatto, Segno::almeno, o.gradi[g]);
                if (!preso) continue;
                stato.gradi[g] = PresaObiettivo{v.chiave, v.quando, v.missione, false};
                nuove.push_back({k, i, static_cast<int>(g) + 1});
            }
        }
        if (o.conta == C::record) stato.valore = migliore;
        else stato.valore = fatto;
        std::size_t prossimo = 0;
        while (prossimo + 1 < o.gradi.size() && stato.gradi[prossimo]) ++prossimo;
        stato.soglia = o.gradi[prossimo];
    }
    std::stable_sort(nuove.begin(), nuove.end(), [](const Nuova& a, const Nuova& b) { return a.volo < b.volo; });
    for (const Nuova& n : nuove) {
        RigaLibretto q;
        q.genere = "O";
        q.metti("obiettivo", c.obiettivi[n.obiettivo].id);
        q.metti("grado", std::to_string(n.grado));
        q.metti("chiave", voli[n.volo].chiave);
        if (!voli[n.volo].quando.empty()) q.metti("quando", voli[n.volo].quando);
        r.nuove.push_back(std::move(q));
    }
    return r;
}

// --- un volo solo ---

namespace {

StatoCondizione nel_volo(const Confronto& c, const Volo& v, bool finito) {
    using S = StatoCondizione;
    const bool adesso = vero(c, v);
    if (finito) return adesso ? S::soddisfatta : S::perduta;
    const auto& campi = campi_obiettivi();
    const CampoObiettivi& d = campi[static_cast<std::size_t>(c.campo)];
    if (d.verso == Verso::fisso && c.meno < 0 && (c.altro < 0 || campi[static_cast<std::size_t>(c.altro)].verso == Verso::fisso)) return adesso ? S::soddisfatta : S::perduta;
    if (!c.parole.empty() || c.meno >= 0) return S::possibile;
    const auto x = v.numeri[static_cast<std::size_t>(c.campo)];
    if (!x) return S::possibile;   // non ancora
    double y = 0.0;
    if (c.altro >= 0) {
        const CampoObiettivi& a = campi[static_cast<std::size_t>(c.altro)];
        const auto q = v.numeri[static_cast<std::size_t>(c.altro)];
        if (!q) return S::possibile;
        if (d.parte_della_durata && a.nome == "durata_s") {
            // un secondo mancato non torna: «= durata_s» è persa, «< durata_s» è sicura
            if (*x >= *q - SOFFIO) return S::possibile;
            return c.segno == Segno::uguale || c.segno == Segno::almeno || c.segno == Segno::maggiore ? S::perduta : S::soddisfatta;
        }
        if (a.verso != Verso::fisso) return S::possibile;
        y = *q;
    } else if (c.numeri.size() == 1) {
        y = c.numeri[0];
    } else {
        return S::possibile;
    }
    if (d.verso == Verso::fine) return S::possibile;
    const bool su = d.verso == Verso::cresce;
    if (d.tipo == Tipo::si_no && su && *x != 0.0) return adesso ? S::soddisfatta : S::perduta;   // un sì resta sì
    const bool oltre = su ? *x > y + SOFFIO : *x < y - SOFFIO;   // passato il valore, non ci si torna
    switch (c.segno) {
        case Segno::uguale: return oltre ? S::perduta : S::possibile;
        case Segno::diverso: return oltre ? S::soddisfatta : S::possibile;
        case Segno::almeno:
        case Segno::maggiore: return su ? (adesso ? S::soddisfatta : S::possibile) : (adesso ? S::possibile : S::perduta);
        case Segno::al_piu:
        case Segno::minore: return su ? (adesso ? S::possibile : S::perduta) : (adesso ? S::soddisfatta : S::possibile);
    }
    return S::possibile;
}

CondizioneNelVolo nel_volo(const Condizione& c, const Volo& v, bool finito) {
    using S = StatoCondizione;
    CondizioneNelVolo r{c.testo, S::perduta, vera(c, v)};
    for (const Confronto& q : c.uno_di) {
        const S s = nel_volo(q, v, finito);
        if (s == S::soddisfatta) r.stato = s;
        else if (s == S::possibile && r.stato == S::perduta) r.stato = s;
    }
    return r;
}

}  // namespace

ObiettivoNelVolo nel_volo(const Obiettivo& o, const FattiSortita& fatti, bool finito, int grado) {
    using S = StatoCondizione;
    const Volo v = volo_da_fatti(fatti);
    ObiettivoNelVolo r;
    for (const Condizione& q : o.base) r.condizioni.push_back(nel_volo(q, v, finito));
    if (guerra_allargata(v)) r.condizioni.push_back({"la guerra non si allarga", S::perduta, false});
    for (const Condizione& q : o.condizioni) r.condizioni.push_back(nel_volo(q, v, finito));
    if (o.conta == Obiettivo::Conta::record) {
        Confronto q;
        q.campo = o.campo, q.segno = o.al_piu ? Segno::al_piu : Segno::almeno;
        q.numeri = {o.gradi[static_cast<std::size_t>(std::clamp(grado, 0, static_cast<int>(o.gradi.size()) - 1))] * o.scala};
        const std::string testo = campi_obiettivi()[static_cast<std::size_t>(o.campo)].nome + (o.al_piu ? " <= " : " >= ") + numero_libretto(q.numeri[0]);
        r.condizioni.push_back(nel_volo(Condizione{testo, {q}}, v, finito));
    }
    r.regge = std::all_of(r.condizioni.begin(), r.condizioni.end(), [](const CondizioneNelVolo& q) { return q.regge; });
    if (std::any_of(r.condizioni.begin(), r.condizioni.end(), [](const CondizioneNelVolo& q) { return q.stato == S::perduta; })) r.stato = S::perduta;
    else if (std::all_of(r.condizioni.begin(), r.condizioni.end(), [](const CondizioneNelVolo& q) { return q.stato == S::soddisfatta; })) r.stato = S::soddisfatta;
    return r;
}

// --- a parole ---

namespace {

std::string con_la_virgola(double x) {
    char b[48];
    std::snprintf(b, sizeof b, std::abs(x - std::round(x)) < 0.05 ? "%.0f" : "%.1f", x);
    std::string s = b;
    std::replace(s.begin(), s.end(), '.', ',');
    return s;
}

const char* nome_grado(const Obiettivo& o, int grado) {
    static constexpr const char* NOMI[] = {"bronzo", "argento", "oro"};
    return o.serie ? NOMI[std::clamp(grado, 0, 2)] : "preso";
}

}  // namespace

std::string avanzamento_a_parole(const Obiettivo& o, const StatoObiettivo& s) {
    using C = Obiettivo::Conta;
    const std::string soglia = con_la_virgola(s.soglia);
    if (o.conta == C::record) {
        const std::string u = o.unita.empty() ? "" : " " + o.unita;
        if (!s.valore) return std::string("mai; serve ") + (o.al_piu ? "al più " : "almeno ") + soglia + u;
        return "il migliore " + con_la_virgola(*s.valore) + u + ", serve " + (o.al_piu ? "al più " : "almeno ") + soglia + u;
    }
    // mai «5 su 5» se ne manca ancora un soffio: si arrotonda per difetto
    const double x = s.valore.value_or(0.0), quanto = x < s.soglia ? std::floor(x * 10.0 + 1e-6) / 10.0 : x;
    std::string u = o.unita;
    if (u.empty()) u = o.conta == C::fila ? "di fila" : o.conta == C::voli ? (s.soglia == 1.0 ? "volo" : "voli") : "";
    return con_la_virgola(quanto) + " su " + soglia + (u.empty() ? "" : " " + u);
}

std::string stampa_obiettivi(const Catalogo& c, const Libretto& l, const std::string& titolo) {
    std::string o = "OBIETTIVI " + titolo + "\n";
    switch (l.stato) {
        case Libretto::Stato::nuovo: o += "Nessun volo: il libretto non c'è ancora, o è vuoto.\n"; break;
        case Libretto::Stato::estraneo: return o + "Non è un libretto di Prizrak.\n";
        case Libretto::Stato::illeggibile: return o + "Il file c'è ma non si legge.\n";
        default: o += "Pilota " + (l.nome.empty() ? std::string("senza nome") : "«" + l.nome + "»") + "\n";
    }
    for (const std::string& a : l.avvisi) o += "  attenzione: " + a + "\n";
    const Valutazione v = valuta(c, l);
    std::array<int, 3> per_grado{};
    int singoli = 0, nascosti = 0, nascosti_presi = 0;
    for (std::size_t k = 0; k < c.categorie.size(); ++k) {
        std::string presi, altri;
        int n = 0, tutti = 0, coperti = 0;
        for (std::size_t i = 0; i < c.obiettivi.size(); ++i) {
            const Obiettivo& q = c.obiettivi[i];
            if (q.categoria != static_cast<int>(k)) continue;
            const StatoObiettivo& s = v.stati[i];
            tutti += static_cast<int>(q.gradi.size());
            n += s.presi();
            nascosti += q.nascosto, nascosti_presi += q.nascosto && s.presi() > 0;
            for (std::size_t g = 0; g < q.gradi.size(); ++g) {
                if (!s.gradi[g]) continue;
                (q.serie ? per_grado[g] : singoli)++;
                presi += "  " + in_colonna(q.nome, 26) + in_colonna(nome_grado(q, static_cast<int>(g)), 8) + in_colonna(quando_a_parole(&s.gradi[g]->quando), 17) +
                         (s.gradi[g]->missione.empty() ? "—" : s.gradi[g]->missione) + "\n";
            }
            if (s.presi() == static_cast<int>(q.gradi.size())) continue;
            if (q.nascosto) {
                ++coperti;
                continue;
            }
            std::size_t g = 0;
            while (g + 1 < q.gradi.size() && s.gradi[g]) ++g;
            altri += "  " + in_colonna(q.nome, 26) + in_colonna(q.serie ? nome_grado(q, static_cast<int>(g)) : "", 8) + in_colonna(avanzamento_a_parole(q, s), 38) + q.testo + "\n";
        }
        std::string nome = c.categorie[k].nome;
        o += "\n" + nome + ": " + std::to_string(n) + " su " + std::to_string(tutti) + "\n";
        if (!presi.empty()) o += " Presi\n" + presi;
        if (!altri.empty()) o += " Da prendere\n" + altri;
        if (coperti > 0) o += " Nascosti ancora da scoprire: " + std::to_string(coperti) + "\n";
    }
    if (!v.fuori_catalogo.empty()) {
        o += "\nPresi, ma non più nel catalogo di questa versione\n";
        for (const RigaLibretto& q : v.fuori_catalogo) {
            const std::string *id = q.testo("obiettivo"), *g = q.testo("grado"), *t = q.testo("quando");
            o += "  " + in_colonna(id ? *id : "—", 26) + in_colonna("grado " + (g ? *g : "—"), 8) + quando_a_parole(t) + "\n";
        }
    }
    const int presi = per_grado[0] + per_grado[1] + per_grado[2] + singoli;
    o += "\nIN TUTTO: " + std::to_string(presi) + " su " + std::to_string(c.gradi()) + " (bronzo " + std::to_string(per_grado[0]) + ", argento " + std::to_string(per_grado[1]) + ", oro " +
         std::to_string(per_grado[2]) + ", singoli " + std::to_string(singoli) + "); nascosti scoperti " + std::to_string(nascosti_presi) + " su " + std::to_string(nascosti) + "\n";
    if (!v.nuove.empty()) o += "Non ancora scritti nel libretto: " + std::to_string(v.nuove.size()) + ". Li scrive il prossimo volo.\n";
    return o;
}

}  // namespace prizrak
