// I lotti del mondo popolato (1.16.0): lettura e controllo dei file, e la scelta di un volo. Le regole del formato stanno in grafica/lotti.hpp e nel
// manuale (volume 2). Un file sbagliato non ferma il gioco: si salta intero, e si dice quale file, quale oggetto e che cosa non va.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <optional>
#include <set>
#include <stdexcept>
#include <system_error>

#include "grafica/popolamento.hpp"
#include "nucleo/casuale.hpp"
#include "nucleo/terreno.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
constexpr const char* PARTI[] = {"militare", "civile"};

std::string metri_scritti(double v) {
    char b[32];
    std::snprintf(b, sizeof b, "%.1f", v);
    return b;
}

// Le chiavi ammesse: una parola scritta male in un file si dice, invece di ignorarla
void chiavi(const toml::table& t, std::initializer_list<std::string_view> ammesse, const std::string& chi, std::vector<std::string>& errori) {
    for (const auto& [k, v] : t) {
        (void)v;
        if (std::find(ammesse.begin(), ammesse.end(), k.str()) == ammesse.end()) errori.push_back(chi + ": non conosco la voce «" + std::string(k.str()) + "»");
    }
}

std::optional<double> numero(const toml::node_view<const toml::node>& n) {
    if (!n.is_number()) return std::nullopt;   // un vero o un testo non sono numeri
    const double v = n.value_or(0.0);
    return std::isfinite(v) ? std::optional<double>(v) : std::nullopt;
}

bool testo_pieno(const toml::node_view<const toml::node>& n) {
    const std::string s = n.value_or(std::string{});
    return s.find_first_not_of(" \t\r\n") != std::string::npos;
}

bool fonti_presenti(const toml::node_view<const toml::node>& n) {
    const auto* a = n.as_array();
    return a && !a->empty() && std::all_of(a->begin(), a->end(), [](const toml::node& q) { return testo_pieno(toml::node_view<const toml::node>(q)); });
}

// Un file vero. Un nome lunghissimo o un collegamento che gira su sé stesso sono un no, non un'eccezione
bool e_un_file(const std::filesystem::path& p) {
    std::error_code e;
    return std::filesystem::is_regular_file(p, e) && !e;
}

// La riga del primo carattere non ASCII fuori da testi e commenti, o 0. Non vale in nessun file TOML, e toml++ su alcuni (dal U+00A1 al U+0499: una vocale
// accentata, una lettera russa) finisce in un punto che dichiara irraggiungibile, cioè in un comportamento non definito: non deve arrivarci
int riga_non_ascii(const std::string& s) {
    enum class In : std::uint8_t { niente, commento, doppie, semplici, doppie3, semplici3 } in = In::niente;
    int riga = 1;
    bool barra = false;   // dopo una barra rovescia, anche con spazi e capi in mezzo: lì toml++ cerca di nuovo spazi
    for (std::size_t i = s.compare(0, 3, "\xEF\xBB\xBF") == 0 ? 3 : 0; i < s.size(); ++i) {
        const char c = s[i];
        const bool tre = s.compare(i, 3, std::string(3, c)) == 0;
        if (static_cast<unsigned char>(c) >= 0x80 && (in == In::niente || barra)) return riga;
        riga += c == '\n';
        if (barra) {
            barra = c == ' ' || c == '\t' || c == '\n' || c == '\r';
            continue;
        }
        switch (in) {
            case In::niente:
                if (c == '#') in = In::commento;
                else if (c == '"' || c == '\'') {
                    in = c == '"' ? (tre ? In::doppie3 : In::doppie) : (tre ? In::semplici3 : In::semplici);
                    if (tre) i += 2;
                }
                break;
            case In::commento: if (c == '\n') in = In::niente; break;
            case In::doppie: case In::semplici:
                if (c == '\n' || c == (in == In::doppie ? '"' : '\'')) in = In::niente;
                else barra = c == '\\' && in == In::doppie;
                break;
            case In::doppie3: case In::semplici3:
                if (tre && c == (in == In::doppie3 ? '"' : '\'')) {
                    in = In::niente, i += 2;
                    for (int k = 0; k < 2 && i + 1 < s.size() && s[i + 1] == c; ++k) ++i;   // fino a due virgolette in più sono del testo
                } else barra = c == '\\' && in == In::doppie3;
                break;
        }
    }
    return 0;
}
}  // namespace

VersioneMondo versione_mondo(const std::string& testo) {
    VersioneMondo v{-1, -1, -1};
    int letti = 0;
    if (std::sscanf(testo.c_str(), "%4d.%4d.%4d%n", &v[0], &v[1], &v[2], &letti) != 3 || static_cast<std::size_t>(letti) != testo.size() || *std::min_element(v.begin(), v.end()) < 0) return {-1, -1, -1};
    return v;
}

double sorte_oggetto(std::uint64_t seme, int giorno, std::uint32_t lotto, std::uint32_t uid) {
    std::uint64_t h = seme ^ 0x0122'10771'0000ull;   // la serie dei lotti, solo sua
    for (const std::uint64_t v : {static_cast<std::uint64_t>(static_cast<std::int64_t>(giorno) + 100000), static_cast<std::uint64_t>(lotto), static_cast<std::uint64_t>(uid)}) {
        h = (h ^ v) * 0xBF58476D1CE4E5B9ull;
        h ^= h >> 29;
    }
    return Casuale(h).uniforme();
}

bool Popolamento::leggi_lotto(const std::string& dati, const std::string& percorso, Lotto& l, std::vector<std::pair<Lapide, std::string>>& lapidi) {
    const std::string file = std::filesystem::path(percorso).filename().string();
    l.file = file;
    std::vector<std::string> errori;
    const auto chiudi = [&] {
        for (auto& e : errori) errori_lotti_.push_back(std::move(e));
        return errori.empty();
    };
    toml::table t;
    try {
        std::ifstream f(percorso, std::ios::binary);
        if (!f) throw std::runtime_error("non si apre");
        const std::string testo{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
        if (const int riga = riga_non_ascii(testo)) {
            errori.push_back(file + ", riga " + std::to_string(riga) + ": non si legge: una lettera accentata o straniera fuori dalle virgolette");
            return chiudi();
        }
        t = toml::parse(testo, percorso);
    } catch (const toml::parse_error& e) {
        errori.push_back(file + ", riga " + std::to_string(e.source().begin.line) + ": non si legge: " + std::string(e.description()));
        return chiudi();
    } catch (const std::exception& e) {
        errori.push_back(file + ": non si legge: " + e.what());
        return chiudi();
    }
    const toml::table& tt = t;
    chiavi(tt, {"lotto", "dalla", "nome", "posto", "lapide"}, file, errori);
    const auto intero = [](const toml::node_view<const toml::node>& n, std::int64_t massimo) -> std::optional<std::uint32_t> {
        const auto v = n.is_integer() ? n.value<std::int64_t>() : std::nullopt;
        return v && *v >= 1 && *v <= massimo ? std::optional<std::uint32_t>(static_cast<std::uint32_t>(*v)) : std::nullopt;
    };
    if (const auto n = intero(tt["lotto"], LOTTO_MAX)) l.numero = *n;
    else errori.push_back(file + ": `lotto` deve essere un numero intero da 1 a " + std::to_string(LOTTO_MAX));
    l.dalla = versione_mondo(tt["dalla"].value_or(std::string{}));
    if (l.dalla[0] < 0) errori.push_back(file + ": `dalla` deve essere la versione da cui il lotto esiste, come \"1.16.0\"");

    // un elenco di tabelle, o l'errore
    const auto elenco = [&](const toml::table& da, const char* nome, const std::string& chi) {
        std::vector<const toml::table*> v;
        const auto n = da[nome];
        if (!n) return v;
        const auto* a = n.as_array();
        bool bene = a != nullptr;
        if (a)
            for (const auto& q : *a) {
                if (const auto* s = q.as_table()) v.push_back(s);
                else bene = false;
            }
        if (!bene) errori.push_back(chi + ": `" + nome + "` deve essere un elenco di tabelle, [[" + nome + "]]");
        return v;
    };

    const auto posti = elenco(tt, "posto", file);
    const auto lap = elenco(tt, "lapide", file);
    if (posti.empty() && lap.empty()) errori.push_back(file + ": il lotto è vuoto, senza [[posto]] e senza [[lapide]]");
    std::map<std::uint32_t, std::string> visti;
    for (const toml::table* p : posti) {
        const std::string nome = testo_pieno((*p)["nome"]) ? (*p)["nome"].value_or(std::string{}) : std::string("posto senza nome");
        const std::string dove = file + ", " + nome;
        chiavi(*p, {"nome", "fonti", "natura", "cosa"}, dove, errori);
        if (!testo_pieno((*p)["nome"])) errori.push_back(dove + ": manca `nome`");
        if (!fonti_presenti((*p)["fonti"])) errori.push_back(dove + ": mancano le fonti (`fonti`, un elenco di testi)");
        if (!testo_pieno((*p)["natura"])) errori.push_back(dove + ": manca la natura dei numeri (`natura`: STIMA, PROPOSTA DI GIOCO o la fonte)");
        const auto cose = elenco(*p, "cosa", dove);
        if (cose.empty()) errori.push_back(dove + ": nessun oggetto, manca [[posto.cosa]]");
        for (const toml::table* c : cose) {
            OggettoLotto o;
            const std::string mod = (*c)["modello"].value_or(std::string{});
            const auto uid = intero((*c)["uid"], UID_MAX);
            const std::string chi = dove + ", uid " + (uid ? std::to_string(*uid) : std::string("?")) + " (" + (mod.empty() ? "senza modello" : mod) + ")";
            const std::size_t prima = errori.size();
            chiavi(*c, {"uid", "modello", "parte", "lat", "lon", "prua", "presenza", "ore", "nota"}, chi, errori);
            if (!uid) errori.push_back(chi + ": `uid` deve essere un numero intero da 1 in su");
            else if (const auto [it, nuovo] = visti.emplace(*uid, mod); !nuovo) errori.push_back(chi + ": uid doppio, nel lotto ce l'ha già " + it->second);
            else o.uid = *uid;

            const std::string parte = (*c)["parte"].value_or(std::string{});
            if (parte != PARTI[0] && parte != PARTI[1]) errori.push_back(chi + ": `parte` deve essere \"militare\" o \"civile\"");
            o.civile = parte == PARTI[1];

            const auto* pr = (*c)["presenza"].as_array();
            bool bene = pr && pr->size() == 4;
            for (std::size_t g = 0; bene && g < 4; ++g) {
                const auto v = numero((*c)["presenza"][g]);
                bene = v && *v >= 0.0 && *v <= 1.0;
                if (bene) o.presenza[g] = static_cast<float>(*v);
            }
            if (!bene) errori.push_back(chi + ": `presenza` vuole quattro numeri da 0 a 1, uno per gradino");

            o.ore.fill({0.0f, 24.0f});
            if (const auto n = (*c)["ore"]) {
                const auto* a = n.as_array();
                bene = a && a->size() == 4;
                for (std::size_t g = 0; bene && g < 4; ++g) {
                    const auto* q = n[g].as_array();
                    bene = q && (q->empty() || q->size() == 2);
                    if (!bene || q->empty()) continue;   // vuota: a ogni ora
                    const auto da = numero(n[g][0]), al = numero(n[g][1]);
                    bene = da && al && *da >= 0.0 && *al <= 24.0 && *da < *al;
                    if (bene) o.ore[g] = {static_cast<float>(*da), static_cast<float>(*al)};
                }
                if (!bene) errori.push_back(chi + ": `ore` vuole quattro fasce, una per gradino: [dalle, alle] fra 0 e 24, o [] per sempre");
            }

            const auto lat = numero((*c)["lat"]), lon = numero((*c)["lon"]), prua = numero((*c)["prua"]);
            if (!lat || !lon || !prua || std::abs(*prua) > 360.0) errori.push_back(chi + ": `lat`, `lon` e `prua` devono essere numeri, la prua in gradi da 0 a 360");
            double x = 0.0, y = 0.0;
            if (lat && lon) {
                t_->metri(*lat, *lon, x, y);
                if (!(x > t_->ovest() && x < t_->est() && y > t_->sud() && y < t_->nord())) errori.push_back(chi + ": è fuori dal teatro");
                else if (blocco_sotto(x, y) == 0xFFFFFFFFu) errori.push_back(chi + ": è fuori dal teatro");
            }

            // il modello: un nome sotto data/modelli, che c'è, si legge ed è basso
            std::size_t im = 0;
            while (im < modelli_.size() && modelli_[im].nome != mod) ++im;
            if (im == modelli_.size()) {
                if (mod.empty() || mod.find("..") != std::string::npos || mod.find('\0') != std::string::npos || mod.front() == '/' || !e_un_file(dati + "/modelli/" + mod + ".toml")) {
                    errori.push_back(chi + ": il modello non c'è in data/modelli");
                } else {
                    try {
                        modelli_.push_back(carica_modello(dati, mod));
                    } catch (const std::exception& e) {
                        errori.push_back(chi + ": il modello non si legge: " + e.what());
                    }
                }
            }
            if (im < modelli_.size() && modelli_[im].altezza >= LOTTO_ALTEZZA_MAX)
                errori.push_back(chi + ": è alto " + metri_scritti(modelli_[im].altezza) + " m; da 25 m in su è un ostacolo, e un lotto non può averne");
            if (errori.size() != prima) continue;
            o.cosa.modello = static_cast<std::uint16_t>(im);
            o.cosa.prua = static_cast<std::uint8_t>(static_cast<int>(std::lround(std::fmod(*prua + 360.0, 360.0) / 360.0 * 256.0)) & 0xFF);
            o.cosa.x = static_cast<float>(x), o.cosa.y = static_cast<float>(y);
            o.cosa.z = quota_sotto(x, y, modelli_[im].raggio);
            l.oggetti.push_back(o);
        }
    }
    int quale = 0;
    for (const toml::table* c : lap) {
        const std::string chi = file + ", lapide " + std::to_string(++quale);
        chiavi(*c, {"motivo", "fonti", "blocco", "indice", "modello", "lotto", "uid"}, chi, errori);
        if (!testo_pieno((*c)["motivo"])) errori.push_back(chi + ": manca `motivo`");
        if (!fonti_presenti((*c)["fonti"])) errori.push_back(chi + ": mancano le fonti (`fonti`, un elenco di testi)");
        if ((*c)["lotto"]) {
            const auto n = intero((*c)["lotto"], LOTTO_MAX), uid = intero((*c)["uid"], UID_MAX);
            if (!n || !uid) errori.push_back(chi + ": vuole `lotto` e `uid`, due numeri interi da 1 in su");
            else lapidi.push_back({{blocco_di_lotto(*n), *uid * 2u}, chi});   // se c'è davvero lo si sa letti tutti i file
            continue;
        }
        const auto nb = (*c)["blocco"].value<std::int64_t>(), ni = (*c)["indice"].value<std::int64_t>();
        CorpoVicino q;
        const std::string mod = (*c)["modello"].value_or(std::string{});
        if (!nb || !ni || *nb < 0 || *ni < 0 || *nb >= static_cast<std::int64_t>(blocchi_.size()) || *ni > 0xFFFFFFFFll || !corpo(static_cast<std::uint32_t>(*nb), static_cast<std::uint32_t>(*ni), q))
            errori.push_back(chi + ": nello strato 0 non c'è un corpo con quel `blocco` e quell'`indice`");
        else if (*q.file != mod)
            errori.push_back(chi + ": quel corpo dello strato 0 è «" + *q.file + "», non «" + mod + "»");
        else l.lapidi.push_back({static_cast<std::uint32_t>(*nb), static_cast<std::uint32_t>(*ni)});
    }
    std::sort(l.oggetti.begin(), l.oggetti.end(), [](const OggettoLotto& a, const OggettoLotto& b) { return a.uid < b.uid; });
    return chiudi();
}

void Popolamento::carica_lotti(const std::string& dati) {
    const std::filesystem::path cartella = std::filesystem::path(dati) / "mondo" / "lotti";
    std::error_code e;
    std::vector<std::string> file;
    for (std::filesystem::directory_iterator it(cartella, e), fine; !e && it != fine; it.increment(e))
        if (it->path().extension() == ".toml" && e_un_file(it->path())) file.push_back(it->path().string());
    std::sort(file.begin(), file.end());   // solo per l'ordine dei messaggi: l'esito non dipende da qui
    std::vector<std::vector<std::pair<Lapide, std::string>>> da_lotti;
    for (const std::string& f : file) {
        Lotto l;
        std::vector<std::pair<Lapide, std::string>> lap;
        const bool buono = leggi_lotto(dati, f, l, lap);
        // un numero doppio toglie tutti e due i lotti, e non il secondo letto: quale sia il secondo dipenderebbe dal nome del file. Conta anche il numero
        // di un file sbagliato: chi lo corregge non deve trovare un altro errore
        if (!buono) l.oggetti.clear(), l.lapidi.clear(), l.dalla = {-1, -1, -1};
        lotti_.push_back(std::move(l));
        da_lotti.push_back(std::move(lap));
    }
    std::map<std::uint32_t, std::vector<std::size_t>> per_numero;
    for (std::size_t k = 0; k < lotti_.size(); ++k)
        if (lotti_[k].numero > 0) per_numero[lotti_[k].numero].push_back(k);
    for (const auto& [n, quali] : per_numero)
        if (quali.size() > 1) {
            std::string nomi;
            for (const std::size_t k : quali) nomi += (nomi.empty() ? "" : " e ") + lotti_[k].file, lotti_[k].dalla = {-1, -1, -1};
            errori_lotti_.push_back(nomi + ": il lotto " + std::to_string(n) + " è doppio; nessuno dei due vale finché uno non cambia numero");
        }
    // le lapidi su altri lotti: il lotto e l'oggetto devono esserci. Il controllo guarda i lotti com'erano, prima che una lapide sbagliata ne tolga qualcuno
    const auto c_e = [&](const Lapide& q) {
        return std::any_of(lotti_.begin(), lotti_.end(), [&](const Lotto& l) {
            return l.dalla[0] >= 0 && blocco_di_lotto(l.numero) == q.blocco && std::any_of(l.oggetti.begin(), l.oggetti.end(), [&](const OggettoLotto& o) { return o.uid * 2u == q.indice; });
        });
    };
    std::vector<std::size_t> via;
    for (std::size_t k = 0; k < lotti_.size(); ++k) {
        if (lotti_[k].dalla[0] < 0) continue;
        for (const auto& [q, chi] : da_lotti[k]) {
            if (c_e(q)) lotti_[k].lapidi.push_back(q);
            else errori_lotti_.push_back(chi + ": non c'è l'oggetto " + std::to_string(q.indice / 2u) + " del lotto " + std::to_string(q.blocco & ~LOTTO_BIT)), via.push_back(k);
        }
    }
    for (const std::size_t k : via) lotti_[k].dalla = {-1, -1, -1};
    std::erase_if(lotti_, [](const Lotto& l) { return l.dalla[0] < 0; });
    std::sort(lotti_.begin(), lotti_.end(), [](const Lotto& a, const Lotto& b) { return a.numero < b.numero; });
}

SceltaLotti Popolamento::scegli(const ContestoLotti& c) const {
    SceltaLotti s;
    if (!c.accesi) return s;
    const auto vale = [&](const Lotto& l) { return l.dalla <= c.versione; };
    std::set<std::pair<std::uint32_t, std::uint32_t>> lapidi;
    for (const Lotto& l : lotti_)
        if (vale(l))
            for (const Lapide& q : l.lapidi) {
                if (!lapidi.emplace(q.blocco, q.indice).second) continue;
                if ((q.blocco & LOTTO_BIT) == 0u) s.nascosti[q.blocco].push_back(q.indice);
            }
    for (auto& [b, v] : s.nascosti) std::sort(v.begin(), v.end());
    const std::size_t g = static_cast<std::size_t>(std::clamp(c.gradino, 0, 3));
    std::map<std::uint32_t, SceltaLotti::Gruppo> gruppi;
    for (const Lotto& l : lotti_) {
        if (!vale(l)) continue;
        const std::uint32_t blocco = blocco_di_lotto(l.numero);
        SceltaLotti::Tratto t{s.posati.size(), 0, 1e9f, -1e9f, 1e9f, -1e9f};
        for (const OggettoLotto& o : l.oggetti) {
            const std::uint32_t indice = o.uid * 2u;
            if (lapidi.count({blocco, indice})) continue;
            const bool c_e = sorte_oggetto(c.seme, c.giorno, l.numero, o.uid) < static_cast<double>(o.presenza[g]) && c.ora_h >= static_cast<double>(o.ore[g][0]) && c.ora_h < static_cast<double>(o.ore[g][1]);
            if (!c_e && !(c.distrutto && c.distrutto(static_cast<std::uint64_t>(blocco) << 32 | indice))) continue;
            const ModelloMondo& m = modelli_[o.cosa.modello];
            const float r = std::max(m.raggio, m.largo);
            t.x0 = std::min(t.x0, o.cosa.x - r), t.x1 = std::max(t.x1, o.cosa.x + r);
            t.y0 = std::min(t.y0, o.cosa.y - r), t.y1 = std::max(t.y1, o.cosa.y + r);
            SceltaLotti::Gruppo& gr = gruppi[blocco_sotto(o.cosa.x, o.cosa.y)];
            gr.quali.push_back(static_cast<std::uint32_t>(s.posati.size()));
            gr.raggio = std::max(gr.raggio, r);
            s.posati.push_back({blocco, indice, o.cosa, o.civile});
        }
        t.a = s.posati.size();
        if (t.a > t.da) s.tratti.push_back(t);
    }
    for (auto& [b, gr] : gruppi) gr.sotto = b, s.gruppi.push_back(std::move(gr));
    return s;
}

}  // namespace prizrak
