#include "statistiche.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

#include "stato_teatro.hpp"

namespace prizrak {

namespace {

std::string con_decimali(double v, int decimali, const char* unita) {
    char b[48];
    std::snprintf(b, sizeof b, "%.*f", decimali, v);
    std::string s = b;
    if (s.find_first_not_of("-0.") == std::string::npos && s[0] == '-') s.erase(0, 1);   // mai «-0»
    std::replace(s.begin(), s.end(), '.', ',');
    return *unita ? s + " " + unita : s;
}

const char* const NEGABILITA[] = {"piena", "dubbi", "sospetto", "attribuita", "crisi"};
const char* const VISTI[] = {"no", "sospettati", "tracciati", "identificati", "fotografati"};

template <std::size_t N> std::optional<double> posto_di(const std::optional<std::string>& s, const char* const (&v)[N]) {
    if (s)
        for (std::size_t i = 0; i < N; ++i)
            if (*s == v[i]) return static_cast<double>(i);
    return {};
}

template <class T> std::optional<double> numero_di(const std::optional<T>& x) {
    if (!x) return {};
    return static_cast<double>(*x);
}

using Modo = Numero::Modo;
using S = SortitaArchivio;

// `f` dice il contributo di una sortita: niente se la riga non lo dice
template <class F> Numero fai(const Archivio& a, const std::vector<int>& s, std::string nome, std::string campi, Modo modo, Unita unita, F&& f) {
    Numero n;
    n.nome = std::move(nome), n.campi = std::move(campi), n.modo = modo, n.unita = unita;
    for (const int i : s) {
        const std::optional<double> v = f(a.sortite[static_cast<std::size_t>(i)]);
        if (!v) {
            ++n.mancano;
            continue;
        }
        ++n.guardate;
        if (modo != Modo::conta || *v != 0.0) n.voci.push_back({i, modo == Modo::conta ? 1.0 : *v});
    }
    return n;
}

// come `fai`, su una parte delle sortite: le altre stanno fuori dal conto, che è diverso dal non saperlo
template <class C, class F> Numero fai_fra(const Archivio& a, const std::vector<int>& s, std::string nome, std::string campi, Modo modo, Unita unita, std::string perche, C&& c_entra, F&& f) {
    std::vector<int> dentro;
    for (const int i : s)
        if (c_entra(a.sortite[static_cast<std::size_t>(i)])) dentro.push_back(i);
    Numero n = fai(a, dentro, std::move(nome), std::move(campi), modo, unita, f);
    n.fuori = static_cast<int>(s.size() - dentro.size()), n.perche_fuori = std::move(perche);
    return n;
}

double durata(const S& s) { return std::max(s.f.durata_s.value_or(0.0), 0.0); }
// i secondi di un campo, dentro la durata, come in SommaVoli
std::optional<double> ore_di(const S& s, const std::optional<double>& campo) {
    if (!campo) return {};
    return std::clamp(*campo, 0.0, durata(s)) / 3600.0;
}

const VoceLibretto* voce(const std::optional<std::vector<VoceLibretto>>& v, const std::string& nome) {
    if (v)
        for (const VoceLibretto& q : *v)
            if (q.nome == nome) return &q;
    return nullptr;
}

// i nomi che un campo composto porta nelle sortite scelte, in ordine di prima volta
template <class F> std::vector<std::string> nomi_delle_voci(const Archivio& a, const std::vector<int>& s, F&& campo) {
    std::vector<std::string> o;
    for (const int i : s)
        if (const auto& v = campo(a.sortite[static_cast<std::size_t>(i)].f))
            for (const VoceLibretto& q : *v)
                if (std::find(o.begin(), o.end(), q.nome) == o.end()) o.push_back(q.nome);
    return o;
}

}  // namespace

// --- le sortite ---

Archivio archivio(const std::vector<VoceCartella>& libretti, const std::string& aperta) {
    Archivio a;
    std::set<std::string> viste;
    for (const VoceCartella& v : libretti) {
        const int pilota = static_cast<int>(a.piloti.size());
        PilotaArchivio p;
        p.numero = v.numero, p.nome = v.libretto.nome, p.stato = v.libretto.stato, p.saltate = v.libretto.saltate;
        std::set<std::string> rettificate;
        std::map<std::string, std::vector<std::pair<std::string, int>>> dati;
        for (const RigaLibretto& r : v.libretto.righe) {
            const std::string* chiave = r.testo("chiave");
            if (!chiave) continue;
            if (r.genere == "V") rettificate.insert(*chiave);
            if (r.genere == "O")
                if (const std::string* o = r.testo("obiettivo")) {
                    const std::pair<std::string, int> q{*o, r.intero("grado").value_or(1)};
                    auto& d = dati[*chiave];
                    if (std::find(d.begin(), d.end(), q) == d.end()) d.push_back(q);
                }
        }
        int posto = 0;
        for (RigaLibretto& r : v.libretto.sortite()) {
            ++posto;
            const std::string chiave = *r.testo("chiave");
            if (!viste.insert(chiave).second) continue;   // un volo appartiene a un pilota solo
            S s;
            s.pilota = pilota, s.posto = posto;
            s.f = da_riga(r);
            s.riga = std::move(r);
            s.rettificata = rettificate.count(chiave) > 0;
            s.aperta = !aperta.empty() && chiave == aperta;
            if (const auto q = dati.find(chiave); q != dati.end()) s.obiettivi = q->second;
            p.sortite.push_back(static_cast<int>(a.sortite.size()));
            a.sortite.push_back(std::move(s));
        }
        a.piloti.push_back(std::move(p));
    }
    return a;
}

const char* nome_filtro(FiltroSortite f) {
    static constexpr const char* NOMI[N_FILTRI_SORTITE] = {"TUTTE LE SORTITE", "GUERRA FREDDA", "CRISI", "GUERRA LIMITATA", "GUERRA CONVENZIONALE", "ADDESTRAMENTO", "REGOLE CAMBIATE"};
    return NOMI[std::clamp(static_cast<int>(f), 0, N_FILTRI_SORTITE - 1)];
}

bool passa(const S& s, FiltroSortite f) {
    if (s.aperta || s.ripresa()) return false;
    const auto genere = [&](const char* g) { return s.f.genere && *s.f.genere == g; };
    switch (f) {
        case FiltroSortite::tutte: return true;
        case FiltroSortite::addestramento: return genere("esercizio") || genere("libero");
        case FiltroSortite::regole_cambiate: return s.regole_cambiate();
        default: return s.f.gradino && *s.f.gradino == chiave_gradino(static_cast<Gradino>(static_cast<int>(f) - 1));
    }
}

std::vector<int> scelte(const Archivio& a, FiltroSortite f, int pilota) {
    std::vector<int> o;
    for (std::size_t i = 0; i < a.sortite.size(); ++i)
        if ((pilota < 0 || a.sortite[i].pilota == pilota) && passa(a.sortite[i], f)) o.push_back(static_cast<int>(i));
    return o;
}

// --- un numero ---

std::string esito_in_chiaro(int e) { return e == 1 ? "RIUSCITA" : e == 2 ? "PARZIALE" : e == 3 ? "FALLITA" : "—"; }

std::string in_unita(double v, Unita u) {
    switch (u) {
        case Unita::conto: return con_decimali(v, 0, "");
        case Unita::ore: return ore_e_minuti(v);
        case Unita::tempo: {
            const long s = std::lround(v);
            char b[32];
            std::snprintf(b, sizeof b, "%ld:%02ld", s / 60, s % 60);
            return b;
        }
        case Unita::metri: return con_decimali(v, std::abs(v) < 100.0 ? 1 : 0, "M");
        case Unita::km: return con_decimali(v, std::abs(v) < 1000.0 ? 1 : 0, "KM");
        case Unita::kmh: return con_decimali(v * 3.6, 0, "KM/H");
        case Unita::ms: return con_decimali(v, 1, "M/S");
        case Unita::mach: return con_decimali(v, 2, "");
        case Unita::g: return con_decimali(v, 1, "G");
        case Unita::kg: return con_decimali(v, 0, "KG");
        case Unita::voto: return con_decimali(v, std::abs(v - std::round(v)) < 1e-9 ? 0 : 1, "");
        case Unita::esito: return esito_in_chiaro(static_cast<int>(std::lround(v)));
        case Unita::negabilita: return parola_in_chiaro("negabilita", NEGABILITA[std::clamp(static_cast<int>(std::lround(v)), 0, 4)]);
    }
    return "";
}

std::optional<double> Numero::valore() const {
    if (modo == Modo::conta) return guardate > 0 ? std::optional<double>(static_cast<double>(voci.size())) : std::nullopt;
    if (voci.empty()) return {};
    if (modo == Modo::mediana) {
        std::vector<double> v;
        for (const Contributo& c : voci) v.push_back(c.valore);
        std::sort(v.begin(), v.end());
        const std::size_t m = v.size() / 2;
        return v.size() % 2 ? v[m] : (v[m - 1] + v[m]) / 2.0;
    }
    double x = voci.front().valore, somma = 0.0;
    for (const Contributo& c : voci) {
        somma += c.valore;
        if (modo == Modo::massimo) x = std::max(x, c.valore);
        if (modo == Modo::minimo) x = std::min(x, c.valore);
    }
    return modo == Modo::somma ? somma : modo == Modo::media ? somma / static_cast<double>(voci.size()) : x;
}

std::string Numero::testo() const {
    const auto v = valore();
    return v ? in_unita(*v, unita) : "—";
}

std::vector<Contributo> Numero::elenco() const {
    std::vector<Contributo> o = voci;
    if (modo == Modo::somma) std::erase_if(o, [](const Contributo& c) { return c.valore == 0.0; });
    if (modo == Modo::massimo) std::stable_sort(o.begin(), o.end(), [](const Contributo& a, const Contributo& b) { return a.valore > b.valore; });
    if (modo == Modo::minimo || modo == Modo::mediana) std::stable_sort(o.begin(), o.end(), [](const Contributo& a, const Contributo& b) { return a.valore < b.valore; });
    return o;
}

int Numero::sortite() const {
    std::set<int> s;
    for (const Contributo& c : elenco()) s.insert(c.sortita);
    return static_cast<int>(s.size());
}

// --- LIBRETTO ---

std::vector<RigaOre> ore_del_libretto(const Archivio& a, const std::vector<int>& s) {
    std::array<std::vector<int>, 4> per;
    for (const int i : s) {
        const auto& g = a.sortite[static_cast<std::size_t>(i)].f.genere;
        if (g && *g == "esercizio") per[1].push_back(i);
        else if (g && *g == "libero") per[2].push_back(i);
        else per[0].push_back(i);
        per[3].push_back(i);
    }
    const auto riga = [&](const char* nome, const char* campi, auto&& f) {
        RigaOre r;
        r.nome = nome;
        for (std::size_t c = 0; c < 4; ++c) r.colonne[c] = fai(a, per[c], nome, campi, Modo::somma, Unita::ore, f);
        return r;
    };
    using O = std::optional<double>;
    return {riga("IN VOLO", "durata_s", [](const S& q) -> O { return q.f.durata_s ? O(durata(q) / 3600.0) : O(); }),
            riga("DI GIORNO", "durata_s - notte_s", [](const S& q) -> O { const O n = ore_di(q, q.f.notte_s); return n ? O(durata(q) / 3600.0 - *n) : O(); }),
            riga("DI NOTTE", "notte_s", [](const S& q) { return ore_di(q, q.f.notte_s); }),
            riga("OLTRE IL CONFINE", "oltre_s", [](const S& q) { return ore_di(q, q.f.oltre_s); }),
            riga("SOTTO I 300 M SUL SUOLO", "sotto300_s", [](const S& q) { return ore_di(q, q.f.sotto300_s); }),
            riga("SOTTO I 150 M SUL SUOLO", "sotto150_s", [](const S& q) { return ore_di(q, q.f.sotto150_s); }),
            riga("IN TRACCIA A UN RADAR", "traccia_s", [](const S& q) { return ore_di(q, q.f.traccia_s); })};
}

namespace {
Numero conta_se(const Archivio& a, const std::vector<int>& s, const char* nome, const char* campi, std::optional<bool> (*f)(const S&)) {
    return fai(a, s, nome, campi, Modo::conta, Unita::conto, [f](const S& q) -> std::optional<double> {
        const auto x = f(q);
        return x ? std::optional<double>(*x ? 1.0 : 0.0) : std::nullopt;
    });
}
std::optional<bool> uguale(const std::optional<std::string>& s, const char* a) { return s ? std::optional<bool>(*s == a) : std::nullopt; }
Numero voto_medio(const Archivio& a, const std::vector<int>& s) {
    return fai(a, s, "VOTO MEDIO", "voto", Modo::media, Unita::voto, [](const S& q) -> std::optional<double> {
        return q.f.voto && *q.f.voto > 0 ? std::optional<double>(std::clamp(*q.f.voto, 0, 5)) : std::nullopt;
    });
}
Numero a_terra_in_pista(const Archivio& a, const std::vector<int>& s) {
    return conta_se(a, s, "ATTERRAGGI SU UNA PISTA NOSTRA", "fermo", [](const S& q) { return q.f.fermo ? std::optional<bool>(*q.f.fermo == "sosna" || *q.f.fermo == "pista_amica") : std::nullopt; });
}
Numero mai_in_traccia(const Archivio& a, const std::vector<int>& s) {
    return conta_se(a, s, "MAI IN TRACCIA", "traccia_s", [](const S& q) { return q.f.traccia_s ? std::optional<bool>(*q.f.traccia_s <= 0.0) : std::nullopt; });
}
Numero negabilita_piena(const Archivio& a, const std::vector<int>& s) {
    return conta_se(a, s, "NEGABILITÀ PIENA", "negabilita", [](const S& q) { return uguale(q.f.negabilita, "piena"); });
}
Numero sortite_tutte(const Archivio& a, const std::vector<int>& s) {
    return conta_se(a, s, "SORTITE", "chiave", [](const S&) { return std::optional<bool>(true); });
}
Numero civili(const Archivio& a, const std::vector<int>& s) {
    return fai(a, s, "CIVILI COLPITI", "civili", Modo::somma, Unita::conto, [](const S& q) { return numero_di(q.f.civili); });
}
Numero con_esito(const Archivio& a, const std::vector<int>& s, const char* nome, int e) {
    return fai(a, s, nome, "esito", Modo::conta, Unita::conto, [e](const S& q) -> std::optional<double> { return q.f.esito ? std::optional<double>(*q.f.esito == e) : std::nullopt; });
}
}  // namespace

std::vector<Numero> conti_del_libretto(const Archivio& a, const std::vector<int>& s) {
    return {sortite_tutte(a, s),
            con_esito(a, s, "RIUSCITE", 1),
            con_esito(a, s, "PARZIALI", 2),
            con_esito(a, s, "FALLITE", 3),
            voto_medio(a, s),
            conta_se(a, s, "INTERROTTE", "fine", [](const S& q) { return uguale(q.f.fine, "interrotta"); }),
            conta_se(a, s, "AEREI PERSI", "aereo_perso", [](const S& q) { return q.f.aereo_perso; }),
            a_terra_in_pista(a, s),
            mai_in_traccia(a, s),
            negabilita_piena(a, s),
            fai(a, s, "PRESE DAL CESTELLO", "prese", Modo::somma, Unita::conto, [](const S& q) { return numero_di(q.f.prese); }),
            civili(a, s)};
}

std::vector<Numero> voli_ripresi(const Archivio& a, int pilota) {
    std::vector<int> s;
    for (std::size_t i = 0; i < a.sortite.size(); ++i)
        if ((pilota < 0 || a.sortite[i].pilota == pilota) && !a.sortite[i].aperta && a.sortite[i].ripresa()) s.push_back(static_cast<int>(i));
    return {conta_se(a, s, "RIPRESE DA UN REPLAY", "ripreso", [](const S&) { return std::optional<bool>(true); }),
            fai(a, s, "ORE RIPRESE", "durata_s", Modo::somma, Unita::ore, [](const S& q) -> std::optional<double> { return q.f.durata_s ? std::optional<double>(durata(q) / 3600.0) : std::nullopt; })};
}

// --- STATISTICHE ---

std::vector<GruppoNumeri> volo_e_mezzo(const Archivio& a, const std::vector<int>& s) {
    using O = std::optional<double>;
    const auto somma = [&](const char* nome, const char* campo, Unita u, auto&& f) { return fai(a, s, nome, campo, Modo::somma, u, f); };
    const auto migliore = [&](const char* nome, const char* campo, Modo m, Unita u, auto&& f) { return fai(a, s, nome, campo, m, u, f); };
    const auto ore = [&](const char* nome, const char* campo, auto campo_di) { return somma(nome, campo, Unita::ore, [campo_di](const S& q) { return ore_di(q, q.f.*campo_di); }); };
    using F = FattiSortita;
    // chi perde l'aereo ha sul nastro anche l'urto: 64,5 g non li ha tirati nessuno
    const auto carico = [&](const char* nome, const char* campo, Modo m, auto campo_di) {
        return fai_fra(a, s, nome, campo, m, Unita::g, "AEREO PERSO, E NEL CARICO C'È L'URTO", [](const S& q) { return !q.f.aereo_perso.value_or(false); }, [campo_di](const S& q) { return q.f.*campo_di; });
    };
    std::vector<GruppoNumeri> g;
    g.push_back({"ORE",
                 {somma("IN VOLO", "durata_s", Unita::ore, [](const S& q) -> O { return q.f.durata_s ? O(durata(q) / 3600.0) : O(); }), ore("DI NOTTE", "notte_s", &F::notte_s), ore("AL BUIO PESTO", "buio_s", &F::buio_s),
                  ore("OLTRE IL CONFINE", "oltre_s", &F::oltre_s), ore("SOTTO I 300 M SUL SUOLO", "sotto300_s", &F::sotto300_s), ore("SOTTO I 150 M SUL SUOLO", "sotto150_s", &F::sotto150_s),
                  ore("CON L'INSEGUIMENTO DEL TERRENO", "segue_suolo_s", &F::segue_suolo_s), ore("DENTRO UN TEMPORALE", "cella_s", &F::cella_s)}});
    g.push_back({"DISTANZA E QUOTA",
                 {somma("CHILOMETRI", "km", Unita::km, [](const S& q) { return q.f.km; }), migliore("LA SORTITA PIÙ LUNGA", "km", Modo::massimo, Unita::km, [](const S& q) { return q.f.km; }),
                  migliore("QUOTA PIÙ ALTA, SUL MARE", "quota_max_m", Modo::massimo, Unita::metri, [](const S& q) { return q.f.quota_max_m; }),
                  migliore("ALTEZZA MEDIA SUL SUOLO", "agl_media_m", Modo::mediana, Unita::metri, [](const S& q) { return q.f.agl_media_m; })}});
    g.push_back({"VELOCITÀ E CARICO",
                 {migliore("VELOCITÀ INDICATA MASSIMA", "ias_max_ms", Modo::massimo, Unita::kmh, [](const S& q) { return q.f.ias_max_ms; }), migliore("MACH MASSIMO", "mach_max", Modo::massimo, Unita::mach, [](const S& q) { return q.f.mach_max; }),
                  carico("CARICO MASSIMO", "g_max", Modo::massimo, &F::g_max), carico("CARICO MINIMO", "g_min", Modo::minimo, &F::g_min)}});
    g.push_back({"IL RITORNO",
                 {a_terra_in_pista(a, s), migliore("CONTATTO, LA VERTICALE", "contatto_ms", Modo::mediana, Unita::ms, [](const S& q) -> O { return q.f.contatto_ms ? O(std::abs(*q.f.contatto_ms)) : O(); }),
                  migliore("IL TOCCO PIÙ LIEVE", "contatto_ms", Modo::minimo, Unita::ms, [](const S& q) -> O { return q.f.contatto_ms ? O(std::abs(*q.f.contatto_ms)) : O(); }),
                  somma("GOMME SCOPPIATE", "gomme", Unita::conto, [](const S& q) { return numero_di(q.f.gomme); }),
                  conta_se(a, s, "ATTERRATI SENZA CARRELLO", "pancia", [](const S& q) { return q.f.pancia ? std::optional<bool>(*q.f.pancia >= 0) : std::nullopt; }),
                  conta_se(a, s, "TORNATE CON DEI DANNI", "danni, aereo_perso", [](const S& q) { return q.f.danni ? std::optional<bool>(*q.f.danni > 0 && !q.f.aereo_perso.value_or(false)) : std::nullopt; })}});
    g.push_back({"IL RIFORNIMENTO",
                 {somma("TENTATIVI", "tentativi", Unita::conto, [](const S& q) { return numero_di(q.f.tentativi); }), somma("PRESE DAL CESTELLO", "prese", Unita::conto, [](const S& q) { return numero_di(q.f.prese); }),
                  somma("CARBURANTE PRESO", "kg_presi", Unita::kg, [](const S& q) { return q.f.kg_presi; })}});
    return g;
}

std::vector<RigaMacchina> macchine_del_reparto(const Archivio& a, const std::vector<int>& s, const StatoTeatro& t) {
    std::vector<RigaMacchina> o;
    for (const StatoTeatro::Macchina& m : t.flotta) {
        RigaMacchina r;
        r.numero = m.numero, r.persa = m.persa, r.fatica = m.fatica, r.sigma = m.sigma;
        r.pronta_fra_h = std::max(m.pronta_h - t.ora_h, 0.0), r.pronta = !m.persa && r.pronta_fra_h <= 0.0;
        // qui il campo assente non è una mancanza di quella macchina: lo dice `macchina` della sortita, e un volo senza (l'addestramento) non è di nessuna
        std::vector<int> sue;
        for (const int i : s)
            if (a.sortite[static_cast<std::size_t>(i)].f.macchina == m.numero) sue.push_back(i);
        const std::string nome = "MACCHINA " + std::to_string(m.numero);
        r.sortite = fai(a, sue, nome + ", SORTITE", "macchina", Modo::conta, Unita::conto, [](const S&) { return std::optional<double>(1.0); });
        r.ore = fai(a, sue, nome + ", ORE", "macchina, durata_s", Modo::somma, Unita::ore, [](const S& q) -> std::optional<double> { return q.f.durata_s ? std::optional<double>(durata(q) / 3600.0) : std::nullopt; });
        o.push_back(std::move(r));
    }
    return o;
}

std::vector<RigaMissione> missioni_volate(const Archivio& a, const std::vector<int>& s) {
    std::vector<RigaMissione> o;
    for (const int i : s) {
        const FattiSortita& f = a.sortite[static_cast<std::size_t>(i)].f;
        const std::string missione = f.missione.value_or(""), genere = f.genere.value_or("");
        auto q = std::find_if(o.begin(), o.end(), [&](const RigaMissione& r) { return r.missione == missione && r.genere == genere; });
        if (q == o.end()) {
            RigaMissione r;
            r.missione = missione, r.genere = genere;
            q = o.insert(o.end(), std::move(r));
        }
        q->sortite.push_back(i);
    }
    for (RigaMissione& r : o) {
        r.voli = sortite_tutte(a, r.sortite);
        r.voli.nome = "VOLI";
        r.esito = fai(a, r.sortite, "ESITO MIGLIORE", "esito", Modo::minimo, Unita::esito, [](const S& q) -> std::optional<double> { return q.f.esito && *q.f.esito >= 1 && *q.f.esito <= 3 ? numero_di(q.f.esito) : std::nullopt; });
        r.voto = fai(a, r.sortite, "VOTO MIGLIORE", "voto", Modo::massimo, Unita::voto, [](const S& q) -> std::optional<double> { return q.f.voto && *q.f.voto > 0 ? std::optional<double>(std::clamp(*q.f.voto, 0, 5)) : std::nullopt; });
        r.negabilita = fai(a, r.sortite, "NEGABILITÀ MIGLIORE", "negabilita", Modo::minimo, Unita::negabilita, [](const S& q) { return posto_di(q.f.negabilita, NEGABILITA); });
        r.ore = fai(a, r.sortite, "TEMPO IN VOLO", "durata_s", Modo::somma, Unita::ore, [](const S& q) -> std::optional<double> { return q.f.durata_s ? std::optional<double>(durata(q) / 3600.0) : std::nullopt; });
    }
    return o;
}

std::vector<RigaArma> armi_usate(const Archivio& a, const std::vector<int>& s) {
    std::vector<RigaArma> o;
    for (const std::string& nome : nomi_delle_voci(a, s, [](const FattiSortita& f) -> const auto& { return f.armi; })) {
        std::vector<int> sue;
        for (const int i : s)
            if (voce(a.sortite[static_cast<std::size_t>(i)].f.armi, nome)) sue.push_back(i);
        const auto parte = [&nome](std::size_t k) { return [&nome, k](const S& q) { return voce(q.f.armi, nome)->numero(k); }; };
        RigaArma r;
        r.arma = nome;
        r.sganciate = fai(a, sue, nome + ": SGANCIATE", "armi", Modo::somma, Unita::conto, parte(0));
        r.a_segno = fai(a, sue, nome + ": A SEGNO", "armi", Modo::somma, Unita::conto, parte(1));
        // uno scarto per impatto: una sortita può darne più d'uno, o nessuno
        Numero m;
        m.nome = nome + ": SCARTO DAL PRIMARIO", m.campi = "armi", m.modo = Modo::mediana, m.unita = Unita::metri;
        for (const int i : sue) {
            const VoceLibretto* v = voce(a.sortite[static_cast<std::size_t>(i)].f.armi, nome);
            if (v->parti.size() < 3 || v->parti[2].empty()) {
                ++m.mancano;
                continue;
            }
            ++m.guardate;
            for (const double x : v->parti[2]) m.voci.push_back({i, x});
        }
        r.migliore = m;
        r.migliore.modo = Modo::minimo;
        r.mediano = std::move(m);
        o.push_back(std::move(r));
    }
    std::stable_sort(o.begin(), o.end(), [](const RigaArma& x, const RigaArma& y) { return x.sganciate.valore().value_or(0.0) > y.sganciate.valore().value_or(0.0); });
    return o;
}

std::vector<GruppoNumeri> cannone_e_contromisure(const Archivio& a, const std::vector<int>& s) {
    const auto n = [&](const char* nome, const char* campo, auto membro) { return fai(a, s, nome, campo, Modo::somma, Unita::conto, [membro](const S& q) { return numero_di(q.f.*membro); }); };
    using F = FattiSortita;
    // nei fogli coi compiti `primari` conta i tratti della rotta (docs/17 §4.5), e «Poligono in casa» si vola anche in guerra: un bersaglio distrutto vuole la guerra e
    // almeno un'arma lasciata o un colpo sparato, come per gli obiettivi (06_armi.toml)
    const auto da_contare = [](const S& q) {
        const bool pace = q.f.gradino && *q.f.gradino != chiave_gradino(Gradino::guerra_limitata) && *q.f.gradino != chiave_gradino(Gradino::guerra_convenzionale);
        return !pace && (!q.f.lasciate || q.f.lasciate.value_or(0) + q.f.colpi.value_or(0) > 0);
    };
    const Numero primari = fai_fra(a, s, "PRIMARI DISTRUTTI", "primari", Modo::somma, Unita::conto, "NON IN GUERRA, O SENZA UN'ARMA LASCIATA NÉ UN COLPO", da_contare, [](const S& q) { return q.f.gradino && q.f.lasciate ? numero_di(q.f.primari) : std::nullopt; });
    return {{"IL CANNONE", {n("COLPI", "colpi", &F::colpi), n("RAFFICHE", "raffiche", &F::raffiche), n("NOTATE DA TERRA", "raffiche_notate", &F::raffiche_notate)}},
            {"LE CONTROMISURE", {n("BENGALA", "bengala", &F::bengala), n("CHAFF", "chaff", &F::chaff), n("MISSILI SEDOTTI", "sedotti", &F::sedotti), n("AGGANCI ROTTI", "agganci_rotti", &F::agganci_rotti)}},
            {"LE BAIE", {n("ARMI IMBARCATE", "imbarcate", &F::imbarcate), n("ARMI LASCIATE", "lasciate", &F::lasciate), primari}}};
}

std::vector<Numero> in_fondo_alla_pagina(const Archivio& a, const std::vector<int>& s) {
    std::vector<Numero> o{civili(a, s), fai(a, s, "SITI PROTETTI COLPITI", "protetti", Modo::somma, Unita::conto, [](const S& q) { return numero_di(q.f.protetti); })};
    o.push_back(fai(a, s, "VITTORIE AEREE", "aria_abbattuti, aerei_cannone", Modo::somma, Unita::conto, [](const S& q) -> std::optional<double> {
        if (!q.f.aria_abbattuti && !q.f.aerei_cannone) return {};
        return static_cast<double>(q.f.aria_abbattuti.value_or(0) + q.f.aerei_cannone.value_or(0));
    }));
    o.push_back(fai(a, s, "MEZZI DISTRUTTI COL CANNONE", "mezzi_cannone", Modo::somma, Unita::conto, [](const S& q) { return numero_di(q.f.mezzi_cannone); }));
    return o;
}

std::vector<RigaRadar> radar_incontrati(const Archivio& a, const std::vector<int>& s) {
    std::vector<RigaRadar> o;
    for (const std::string& tipo : nomi_delle_voci(a, s, [](const FattiSortita& f) -> const auto& { return f.radar; })) {
        std::vector<int> sue;
        for (const int i : s)
            if (voce(a.sortite[static_cast<std::size_t>(i)].f.radar, tipo)) sue.push_back(i);
        RigaRadar r;
        r.tipo = tipo;
        r.traccia = fai(a, sue, tipo + ": IN TRACCIA", "radar", Modo::somma, Unita::tempo, [&tipo](const S& q) { return voce(q.f.radar, tipo)->numero(0); });
        r.vicino = fai(a, sue, tipo + ": IL PIÙ VICINO, MAI VISTI", "radar", Modo::minimo, Unita::km, [&tipo](const S& q) -> std::optional<double> {
            const auto x = voce(q.f.radar, tipo)->numero(1);
            return x ? std::optional<double>(*x / 1000.0) : std::nullopt;
        });
        o.push_back(std::move(r));
    }
    std::stable_sort(o.begin(), o.end(), [](const RigaRadar& x, const RigaRadar& y) { return x.traccia.valore().value_or(0.0) > y.traccia.valore().value_or(0.0); });
    return o;
}

std::vector<RigaFuoco> chi_ha_sparato(const Archivio& a, const std::vector<int>& s) {
    std::vector<RigaFuoco> o;
    for (const std::string& arma : nomi_delle_voci(a, s, [](const FattiSortita& f) -> const auto& { return f.fuoco; })) {
        std::vector<int> sue;
        for (const int i : s)
            if (voce(a.sortite[static_cast<std::size_t>(i)].f.fuoco, arma)) sue.push_back(i);
        RigaFuoco r;
        r.arma = arma;
        r.volte = fai(a, sue, arma + ": CI HA SPARATO", "fuoco", Modo::somma, Unita::conto, [&arma](const S& q) { return voce(q.f.fuoco, arma)->numero(0); });
        r.a_segno = fai(a, sue, arma + ": CI HA COLPITO", "fuoco", Modo::somma, Unita::conto, [&arma](const S& q) { return voce(q.f.fuoco, arma)->numero(1); });
        o.push_back(std::move(r));
    }
    std::stable_sort(o.begin(), o.end(), [](const RigaFuoco& x, const RigaFuoco& y) { return x.volte.valore().value_or(0.0) > y.volte.valore().value_or(0.0); });
    return o;
}

std::vector<Numero> negabilita_dei_voli(const Archivio& a, const std::vector<int>& s) {
    std::vector<Numero> o;
    for (const char* n : NEGABILITA)
        o.push_back(fai(a, s, parola_in_chiaro("negabilita", n), "negabilita", Modo::conta, Unita::conto, [n](const S& q) -> std::optional<double> { return q.f.negabilita ? std::optional<double>(*q.f.negabilita == n) : std::nullopt; }));
    return o;
}

std::vector<Numero> quanto_ci_hanno_visti(const Archivio& a, const std::vector<int>& s) {
    std::vector<Numero> o;
    for (const char* n : VISTI)
        o.push_back(fai(a, s, parola_in_chiaro("visti", n), "visti", Modo::conta, Unita::conto, [n](const S& q) -> std::optional<double> { return q.f.visti ? std::optional<double>(*q.f.visti == n) : std::nullopt; }));
    return o;
}

std::vector<RigaPilota> confronto_dei_piloti(const Archivio& a, FiltroSortite f) {
    std::vector<RigaPilota> o;
    for (std::size_t p = 0; p < a.piloti.size(); ++p) {
        const std::vector<int> s = scelte(a, f, static_cast<int>(p));
        RigaPilota r;
        r.pilota = static_cast<int>(p);
        r.numeri = {sortite_tutte(a, s), ore_del_libretto(a, s)[0].colonne[3], con_esito(a, s, "RIUSCITE", 1), voto_medio(a, s), mai_in_traccia(a, s), negabilita_piena(a, s),
                    conta_se(a, s, "AEREI PERSI", "aereo_perso", [](const S& q) { return q.f.aereo_perso; }), civili(a, s)};
        o.push_back(std::move(r));
    }
    return o;
}

// --- la scheda di una sortita ---

const std::vector<CampoScheda>& campi_della_scheda() {
    using C = CampoScheda::Come;
    using U = Unita;
    static const std::vector<CampoScheda> v = {
        {"quando", "IL VOLO", "QUANDO", C::data}, {"missione", "IL VOLO", "MISSIONE", C::missione}, {"genere", "IL VOLO", "GENERE", C::parola}, {"gradino", "IL VOLO", "SITUAZIONE", C::parola},
        {"avversario", "IL VOLO", "AVVERSARIO", C::parola}, {"macchina", "IL VOLO", "MACCHINA"}, {"regole_std", "IL VOLO", "REGOLE STANDARD", C::si_no}, {"ripreso", "IL VOLO", "RIPRESO DA UN REPLAY", C::si_no},
        {"versione", "IL VOLO", "VERSIONE DEL GIOCO", C::testo}, {"nastro", "IL VOLO", "NASTRO", C::testo}, {"chiave", "IL VOLO", "CHIAVE", C::testo},

        {"esito", "COM'È FINITA", "ESITO", C::numero, U::esito}, {"voto", "COM'È FINITA", "VOTO", C::numero, U::voto}, {"fine", "COM'È FINITA", "FINE DEL VOLO", C::parola}, {"negabilita", "COM'È FINITA", "NEGABILITÀ", C::parola},
        {"visti", "COM'È FINITA", "CI HANNO VISTI", C::parola}, {"indizi_nato", "COM'È FINITA", "INDIZI IN MANO LORO"}, {"civili", "COM'È FINITA", "CIVILI COLPITI"}, {"protetti", "COM'È FINITA", "SITI PROTETTI COLPITI"},
        {"non_assegnati", "COM'È FINITA", "BERSAGLI NON ASSEGNATI"}, {"scoppi_fuori", "COM'È FINITA", "SCOPPI FUORI ZONA"}, {"guerra", "COM'È FINITA", "HA APERTO LA GUERRA", C::si_no}, {"aereo_perso", "COM'È FINITA", "AEREO PERSO", C::si_no},
        {"ricerca", "COM'È FINITA", "IL PILOTA", C::parola},

        {"durata_s", "LA TRACCIA", "DURATA", C::numero, U::tempo}, {"km", "LA TRACCIA", "DISTANZA", C::numero, U::km}, {"quota_max_m", "LA TRACCIA", "QUOTA MASSIMA", C::numero, U::metri},
        {"agl_media_m", "LA TRACCIA", "ALTEZZA MEDIA", C::numero, U::metri}, {"agl_min_m", "LA TRACCIA", "ALTEZZA MINIMA", C::numero, U::metri}, {"ias_max_ms", "LA TRACCIA", "VELOCITÀ INDICATA MASSIMA", C::numero, U::kmh},
        {"mach_max", "LA TRACCIA", "MACH MASSIMO", C::numero, U::mach}, {"g_max", "LA TRACCIA", "CARICO MASSIMO", C::numero, U::g}, {"g_min", "LA TRACCIA", "CARICO MINIMO", C::numero, U::g},
        {"sotto300_s", "LA TRACCIA", "SOTTO I 300 M", C::numero, U::tempo}, {"sotto150_s", "LA TRACCIA", "SOTTO I 150 M", C::numero, U::tempo}, {"basso_fila_s", "LA TRACCIA", "SOTTO I 150 M, DI FILA", C::numero, U::tempo},
        {"alto_s", "LA TRACCIA", "SOPRA I 7000 M", C::numero, U::tempo}, {"oltre_s", "LA TRACCIA", "OLTRE IL CONFINE", C::numero, U::tempo}, {"notte_s", "LA TRACCIA", "DI NOTTE", C::numero, U::tempo},
        {"buio_s", "LA TRACCIA", "AL BUIO PESTO", C::numero, U::tempo}, {"eclissi_s", "LA TRACCIA", "CON LA LUNA IN ECLISSI", C::numero, U::tempo}, {"cella_s", "LA TRACCIA", "DENTRO UN TEMPORALE", C::numero, U::tempo},
        {"segue_suolo_s", "LA TRACCIA", "INSEGUIMENTO DEL TERRENO", C::numero, U::tempo}, {"uno_spento_s", "LA TRACCIA", "CON UN MOTORE SPENTO", C::numero, U::tempo}, {"spenti_s", "LA TRACCIA", "COI DUE MOTORI SPENTI", C::numero, U::tempo},
        {"regime", "LA TRACCIA", "IL TEMPO", C::parola}, {"nebbia", "LA TRACCIA", "NEBBIA", C::si_no},

        {"traccia_s", "CHI CI HA VISTO", "IN TRACCIA", C::numero, U::tempo}, {"ultima_traccia_t", "CHI CI HA VISTO", "ULTIMA TRACCIA, DAL VIA", C::numero, U::tempo}, {"illuminato_s", "CHI CI HA VISTO", "SOTTO UN ILLUMINATORE", C::numero, U::tempo},
        {"ombra_bassa_s", "CHI CI HA VISTO", "OLTRE, BASSI E MAI VISTI", C::numero, U::tempo}, {"sconosciuto_s", "CHI CI HA VISTO", "TRACCE SENZA UN NOME", C::numero, U::tempo},
        {"battute_nascoste", "CHI CI HA VISTO", "BATTUTE COPERTE DA ALTRI ECHI"}, {"mai_visto_m", "CHI CI HA VISTO", "IL RADAR PIÙ VICINO, MAI VISTI", C::numero, U::metri}, {"awacs_vicino_m", "CHI CI HA VISTO", "DALL'E-3 PIÙ VICINO", C::numero, U::metri},
        {"awacs_traccia_s", "CHI CI HA VISTO", "IN TRACCIA A UN E-3", C::numero, U::tempo}, {"scia_s", "CHI CI HA VISTO", "CON LA SCIA", C::numero, U::tempo}, {"emesso_oltre_s", "CHI CI HA VISTO", "EMISSIONI OLTRE IL CONFINE", C::numero, U::tempo},
        {"baie_s", "CHI CI HA VISTO", "BAIE APERTE", C::numero, U::tempo}, {"laser_s", "CHI CI HA VISTO", "LASER ACCESO", C::numero, U::tempo}, {"radar", "CHI CI HA VISTO", "PER RADAR", C::radar},
        {"fuoco_subito", "CHI CI HA VISTO", "CI HANNO SPARATO"}, {"fuoco", "CHI CI HA VISTO", "CHI HA SPARATO", C::fuoco},

        {"lasciate", "LE ARMI", "ARMI LASCIATE"}, {"imbarcate", "LE ARMI", "ARMI IMBARCATE"}, {"primari", "LE ARMI", "PRIMARI, O TRATTI VALIDI"}, {"primari_tot", "LE ARMI", "PRIMARI, O TRATTI CHIESTI"},
        {"scarto_min_m", "LE ARMI", "SCARTO MIGLIORE", C::numero, U::metri}, {"armi", "LE ARMI", "PER ARMA", C::armi}, {"armi_a_segno", "LE ARMI", "A SEGNO", C::testo}, {"colpi", "LE ARMI", "COLPI DI CANNONE"}, {"raffiche", "LE ARMI", "RAFFICHE"},
        {"raffiche_notate", "LE ARMI", "RAFFICHE NOTATE"}, {"bengala", "LE ARMI", "BENGALA"}, {"chaff", "LE ARMI", "CHAFF"}, {"sedotti", "LE ARMI", "MISSILI SEDOTTI"}, {"agganci_rotti", "LE ARMI", "AGGANCI ROTTI"},
        {"lanci_aria", "LE ARMI", "LANCI ARIA-ARIA"}, {"aria_abbattuti", "LE ARMI", "AEREI ABBATTUTI"}, {"aria_danneggiati", "LE ARMI", "AEREI DANNEGGIATI"}, {"aerei_cannone", "LE ARMI", "AEREI, COL CANNONE"}, {"mezzi_cannone", "LE ARMI", "MEZZI, COL CANNONE"},

        {"punti_tutti", "LA ROTTA", "TUTTI I PUNTI", C::si_no}, {"scarto_rotta_s", "LA ROTTA", "SCARTO PEGGIORE", C::numero, U::tempo}, {"scarto_punto_s", "LA ROTTA", "SCARTO MIGLIORE", C::numero, U::tempo},
        {"scarto_b_s", "LA ROTTA", "SCARTO SUL BERSAGLIO", C::numero, U::tempo}, {"fix", "LA ROTTA", "FIX CON LA TORRETTA"},

        {"fermo", "IL RITORNO", "DOVE CI SI È FERMATI", C::parola}, {"contatto_ms", "IL RITORNO", "VERTICALE AL CONTATTO", C::numero, U::ms}, {"contatto_m", "IL RITORNO", "CONTATTO, DALLA SOGLIA", C::numero, U::metri},
        {"carburante_kg", "IL RITORNO", "CARBURANTE RIMASTO", C::numero, U::kg}, {"gomme", "IL RITORNO", "GOMME SCOPPIATE"}, {"danni", "IL RITORNO", "DANNI"}, {"pancia", "IL RITORNO", "ATTERRATI SENZA CARRELLO", C::parola}, {"torre", "IL RITORNO", "VISTI DALLA TORRE", C::si_no},

        {"ric_parte", "LA RICOGNIZIONE", "VALORE DEL RAPPORTO", C::parte}, {"eei_coperti", "LA RICOGNIZIONE", "DOMANDE COPERTE"}, {"eei_tot", "LA RICOGNIZIONE", "DOMANDE DELL'ORDINE"}, {"eei_smentiti", "LA RICOGNIZIONE", "RIGHE SMENTITE"},
        {"esche_dette", "LA RICOGNIZIONE", "ESCHE RICONOSCIUTE"}, {"tavolo_chiuso", "LA RICOGNIZIONE", "RAPPORTO CONSEGNATO", C::si_no}, {"tavolo_solo", "LA RICOGNIZIONE", "SENZA L'INTERPRETE", C::si_no}, {"dich_piene", "LA RICOGNIZIONE", "«È LUI», PIENE"},
        {"dich_non_lui", "LA RICOGNIZIONE", "«NON È LUI», GIUSTE"}, {"dich_lontana_m", "LA RICOGNIZIONE", "DICHIARATO DA", C::numero, U::metri}, {"fkp_identificati", "LA RICOGNIZIONE", "FOTOGRAMMI CHE DICONO CHI È"},
        {"pellicola", "LA RICOGNIZIONE", "FOTOGRAMMI RIMASTI"}, {"strisce_buone", "LA RICOGNIZIONE", "STRISCE BUONE"}, {"ellissi_buone", "LA RICOGNIZIONE", "ELLISSI STRETTE"},

        {"tentativi", "IL RIFORNIMENTO", "TENTATIVI"}, {"prese", "IL RIFORNIMENTO", "PRESE DAL CESTELLO"}, {"kg_presi", "IL RIFORNIMENTO", "CARBURANTE PRESO", C::numero, U::kg}, {"frasi_rif", "IL RIFORNIMENTO", "FRASI ALLA RADIO"},

        {"osservatori", "GLI ALTRI E GLI ORDINI", "OSSERVATORI"}, {"accanto", "GLI ALTRI E GLI ORDINI", "VOLI ACCANTO"}, {"scorta_notata", "GLI ALTRI E GLI ORDINI", "LA SCORTA CI HA NOTATI", C::si_no},
        {"ordini_eseguiti", "GLI ALTRI E GLI ORDINI", "ORDINI ESEGUITI"}, {"annullata", "GLI ALTRI E GLI ORDINI", "ANNULLATA, E OBBEDITO", C::si_no}, {"attesa_tenuta", "GLI ALTRI E GLI ORDINI", "ATTESA TENUTA", C::si_no},
        {"falso_ignorato", "GLI ALTRI E GLI ORDINI", "ORDINE FALSO IGNORATO", C::si_no}, {"lampada", "GLI ALTRI E GLI ORDINI", "LAMPADA ROSSA", C::si_no}, {"risposta_s", "GLI ALTRI E GLI ORDINI", "RISPOSTA IN", C::numero, U::tempo},
        {"osservati_tipo", "GLI ALTRI E GLI ORDINI", "TIPI RICONOSCIUTI"}, {"intercettato", "GLI ALTRI E GLI ORDINI", "INTERCETTATI", C::si_no}, {"saluti", "GLI ALTRI E GLI ORDINI", "SALUTI CON LE ALI"},

        {"es_n", "L'ESERCIZIO", "ESERCIZIO №"}, {"es_voto", "L'ESERCIZIO", "VOTO", C::numero, U::voto}, {"es_fasi_5", "L'ESERCIZIO", "TUTTE LE FASI A CINQUE", C::si_no},
    };
    return v;
}

const CampoScheda* campo_della_scheda(const std::string& campo) {
    static const std::map<std::string, const CampoScheda*> v = [] {
        std::map<std::string, const CampoScheda*> m;
        for (const CampoScheda& c : campi_della_scheda()) m.emplace(c.campo, &c);
        return m;
    }();
    const auto q = v.find(campo);
    return q == v.end() ? nullptr : q->second;
}

std::string parola_in_chiaro(const std::string& campo, const std::string& p) {
    static const std::map<std::string, std::string> v = {
        {"genere.missione", "ORDINE DEL GIOCO"}, {"genere.veloce", "PARTITA VELOCE"}, {"genere.editor", "MISSIONE DELL'EDITOR"}, {"genere.esercizio", "ESERCIZIO"}, {"genere.libero", "VOLO LIBERO"},
        {"avversario.di_linea", "DI LINEA"}, {"negabilita.piena", "PIENA"}, {"negabilita.dubbi", "DUBBI"}, {"negabilita.sospetto", "SOSPETTO"}, {"negabilita.attribuita", "ATTRIBUITA"}, {"negabilita.crisi", "CRISI"},
        {"visti.no", "NO"}, {"fermo.sosna", "ALLA SOSNA"}, {"fermo.no", "NON FERMI A TERRA"}, {"fermo.pista_amica", "SU UN'ALTRA PISTA NOSTRA"}, {"fermo.pista_nemica", "SU UNA PISTA LORO"}, {"fermo.fuori", "FUORI PISTA"},
        {"fine.fuori_zona", "FUORI DALLA ZONA"}, {"fine.altrove", "A TERRA ALTROVE"}, {"ricerca.trovato_morto", "TROVATO MORTO"}, {"ricerca.non_trovato", "NON TROVATO"}, {"ricerca.passato", "PASSATO DALL'ALTRA PARTE"},
        {"regime.tavola5", "SERENO, ARIA FERMA"}, {"regime.sereno", "ALTA PRESSIONE"}, {"regime.strato", "STRATO BASSO"}, {"regime.fronte_freddo", "FRONTE FREDDO, TEMPORALI"}, {"regime.postfrontale", "POSTFRONTALE, CUMULI"},
        {"pancia.-1", "NO"}, {"pancia.0", "SÌ, BENE"}, {"pancia.1", "SÌ, DURO"}, {"pancia.2", "SÌ, MOLTO DURO"}, {"pancia.3", "SÌ, CATASTROFICO"},
    };
    if (const auto q = v.find(campo + "." + p); q != v.end()) return q->second;
    std::string s = p;
    for (char& c : s) c = c == '_' ? ' ' : c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c;
    return s;
}

std::vector<std::string> valore_in_chiaro(const CampoScheda& c, const RigaLibretto& r) {
    const std::string* t = r.testo(c.campo);
    if (!t) return {};
    using C = CampoScheda::Come;
    const auto quante = [](std::optional<double> v) { return v ? in_unita(*v, Unita::conto) : std::string("—"); };
    switch (c.come) {
        case C::testo: return {*t};
        case C::missione: return {*t};
        case C::parola: return {parola_in_chiaro(c.campo, *t)};
        case C::data: return {quando_a_parole(t)};
        case C::si_no:
            if (const auto b = r.si_no(c.campo)) return {*b ? "SÌ" : "NO"};
            return {};
        case C::parte:
            if (const auto v = r.numero(c.campo)) return {con_decimali(*v * 100.0, 0, "%")};
            return {};
        case C::numero:
            if (const auto v = r.numero(c.campo)) return {in_unita(c.unita == Unita::ms ? std::abs(*v) : *v, c.unita)};
            return {};
        case C::armi:
        case C::radar:
        case C::fuoco: break;
    }
    std::vector<std::string> o;
    for (const VoceLibretto& v : da_voci(*t)) {
        std::string s = v.nome + ": ";
        if (c.come == C::armi) {
            s += quante(v.numero(0)) + " SGANCIATE, " + quante(v.numero(1)) + " A SEGNO";
            if (v.parti.size() > 2 && !v.parti[2].empty()) {
                std::vector<double> x = v.parti[2];
                std::sort(x.begin(), x.end());
                s += ", A " + in_unita(x.front(), Unita::conto) + (x.size() > 1 ? "–" + in_unita(x.back(), Unita::conto) : "") + " M";
            }
        } else if (c.come == C::radar) {
            const auto sec = v.numero(0), m = v.numero(1);
            s += sec && *sec > 0.0 ? in_unita(*sec, Unita::tempo) + " IN TRACCIA" : "MAI IN TRACCIA";
            if (m) s += ", A " + in_unita(*m / 1000.0, Unita::km);
        } else {
            s += quante(v.numero(0)) + (v.numero(0) == 1.0 ? " VOLTA, " : " VOLTE, ") + quante(v.numero(1)) + " A SEGNO";
        }
        o.push_back(std::move(s));
    }
    return o;
}

bool GruppoScheda::vuoto() const {
    return std::all_of(voci.begin(), voci.end(), [](const VoceScheda& v) { return v.valore.empty(); });
}

std::vector<GruppoScheda> scheda_della_sortita(const S& s, int* sconosciuti) {
    std::vector<GruppoScheda> o;
    for (const CampoScheda& c : campi_della_scheda()) {
        if (o.empty() || o.back().titolo != c.gruppo) o.push_back({c.gruppo, {}});
        const std::vector<std::string> v = valore_in_chiaro(c, s.riga);
        if (v.empty()) o.back().voci.push_back({c.etichetta, "", c.campo});
        for (std::size_t i = 0; i < v.size(); ++i) o.back().voci.push_back({i == 0 ? c.etichetta : "", v[i], c.campo});
    }
    if (sconosciuti) {
        *sconosciuti = 0;
        for (const auto& [k, _] : s.riga.campi) *sconosciuti += campo_della_scheda(k) == nullptr;
    }
    return o;
}

}  // namespace prizrak
