#include "carico.hpp"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <sstream>
#include <stdexcept>

#include "toml.hpp"

namespace prizrak {

namespace {

constexpr const char* MESI[] = {"gennaio", "febbraio", "marzo", "aprile", "maggio", "giugno", "luglio", "agosto", "settembre", "ottobre", "novembre", "dicembre"};

std::vector<std::string> righe(const std::string& t) {
    std::vector<std::string> o;
    std::istringstream s(t);
    for (std::string r; std::getline(s, r);)
        if (!r.empty()) o.push_back(r);
    return o;
}

int intero(const std::string& s, int di_serie) {
    int v = 0;
    char resto = 0;
    return std::sscanf(s.c_str(), "%d%c", &v, &resto) == 1 ? v : di_serie;
}

}  // namespace

Data data_da_testo(const std::string& s) {
    int g = 0, a = 0;
    char mese[16] = "";
    if (std::sscanf(s.c_str(), "%d %15s %d", &g, mese, &a) == 3)
        for (int m = 0; m < 12; ++m)
            if (std::string(mese) == MESI[m] && g >= 1 && g <= 31 && a >= 1900) return {a, m + 1, g};
    return {};
}

std::optional<Data> data_servizio(const std::string& s) {
    int a = 0, m = 1, g = 1;
    const int n = std::sscanf(s.c_str(), "%d-%d-%d", &a, &m, &g);
    if (n < 1 || a < 1900 || m < 1 || m > 12 || g < 1 || g > 31) return std::nullopt;
    return Data{a, n >= 2 ? m : 1, n >= 3 ? g : 1};
}

int DatiBaie::indice(const std::string& baia) const {
    for (std::size_t i = 0; i < baie.size(); ++i)
        if (baie[i].nome == baia) return static_cast<int>(i);
    return -1;
}

DatiBaie DatiBaie::carica(const std::string& percorso) {
    toml::table t;
    try {
        t = toml::parse_file(percorso);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error("baie: " + percorso + ": " + std::string(e.description()));
    }
    DatiBaie d;
    d.baricentro_x = t["baricentro_x_m"].value_or(d.baricentro_x);
    if (const auto* a = t["baia"].as_array())
        for (const auto& e : *a) {
            const auto* b = e.as_table();
            if (!b) continue;
            DatiBaia q;
            q.nome = (*b)["nome"].value_or(std::string{});
            q.principale = (*b)["principale"].value_or(true);
            q.x = (*b)["x_m"].value_or(q.x), q.y = (*b)["y_m"].value_or(q.y), q.z = (*b)["z_m"].value_or(q.z);
            if (const auto* m = (*b)["misure_m"].as_array(); m && m->size() == 3)
                for (std::size_t i = 0; i < 3; ++i) q.misure[i] = (*m)[i].value_or(q.misure[i]);
            q.massimo = (*b)["massimo_kg"].value_or(q.massimo);
            if (q.massimo <= 0.0) throw std::runtime_error("baie: " + percorso + ": la baia " + q.nome + " non regge niente");
            d.baie.push_back(std::move(q));
        }
    static const char* NOMI[] = {"B1", "B2", "L1", "L2"};
    if (d.baie.size() != 4) throw std::runtime_error("baie: " + percorso + ": servono le quattro baie B1, B2, L1, L2");
    for (int i = 0; i < 4; ++i)
        if (d.baie[static_cast<std::size_t>(i)].nome != NOMI[i]) throw std::runtime_error("baie: " + percorso + ": le baie vanno in ordine B1, B2, L1, L2");
    d.eiettore_missili = t["adattatori"]["eiettore_missili_kg"].value_or(d.eiettore_missili);
    d.trave_multipla = t["adattatori"]["trave_multipla_kg"].value_or(d.trave_multipla);
    d.trave_oltre = t["adattatori"]["trave_oltre"].value_or(d.trave_oltre);
    d.trapezio = t["adattatori"]["trapezio_kg"].value_or(d.trapezio);
    d.guscio = t["serbatoio"]["guscio_kg"].value_or(d.guscio);
    d.carburante = t["serbatoio"]["carburante_kg"].value_or(d.carburante);
    if (const auto* c = t["cannone"]["colpi"].as_array()) {
        d.colpi.clear();
        for (const auto& e : *c) d.colpi.push_back(e.value_or(0));
    }
    d.cartuccia = t["cannone"]["cartuccia_kg"].value_or(d.cartuccia);
    if (const auto* m = t["cannone"]["cassetta_m"].as_array(); m && m->size() == 3)
        for (std::size_t i = 0; i < 3; ++i) d.cassetta[i] = (*m)[i].value_or(d.cassetta[i]);
    d.cannone_dal = t["cannone"]["data_servizio"].value_or(d.cannone_dal);
    if (const auto* n = t["cannone"]["nastri"].as_array()) {
        d.nastri.clear();
        for (const auto& e : *n) d.nastri.push_back(e.value_or(std::string{}));
    }
    d.codici_laser = t["scelte"]["codici_laser"].value_or(d.codici_laser);
    if (const auto* n = t["scelte"]["teste_kh58"].as_array()) {
        d.teste_kh58.clear();
        for (const auto& e : *n) d.teste_kh58.push_back(e.value_or(std::string{}));
    }
    for (int i = 0; i < 4; ++i) d.consigliato[static_cast<std::size_t>(i)] = t["consigliato"][NOMI[i]].value_or(std::string{});
    d.consigliati_colpi = t["consigliato"]["colpi"].value_or(d.consigliati_colpi);
    d.consigliato_nastro = t["consigliato"]["nastro"].value_or(d.consigliato_nastro);
    if (d.colpi.empty() || d.nastri.empty() || d.codici_laser < 1) throw std::runtime_error("baie: " + percorso + ": cannone o scelte vuoti");
    return d;
}

const Armeria::Voce* Armeria::trova(const std::string& id) const {
    for (const auto& v : armi)
        if (v.id == id) return &v;
    return nullptr;
}

Armeria Armeria::carica(const std::string& cartella) {
    namespace fs = std::filesystem;
    std::vector<fs::path> file;
    if (fs::exists(cartella))
        for (const auto& e : fs::directory_iterator(cartella))
            if (e.is_regular_file() && e.path().extension() == ".toml") file.push_back(e.path());
    std::sort(file.begin(), file.end());
    Armeria a;
    for (const auto& p : file) {
        if (file_di_cannone(p.string())) continue;   // gsh301.toml (nodo 79): il cannone, non un'arma delle baie
        DatiArma d = DatiArma::carica(p.string());
        // «B2»: due per baia principale; «L1»: una per laterale (dossier 29 §13.2)
        if (d.per_baia.size() < 2 || (d.per_baia[0] != 'B' && d.per_baia[0] != 'L')) continue;
        const int n = std::atoi(d.per_baia.c_str() + 1);
        if (n < 1) continue;
        Voce v;
        v.id = p.stem().string();
        v.dal = data_servizio(d.data_servizio);
        v.principale = d.per_baia[0] == 'B';
        v.per_baia = n;
        v.d = std::move(d);
        a.armi.push_back(std::move(v));
    }
    return a;
}

namespace {
// gli adattatori, del carico montato a terra: restano quando le armi se ne vanno
double adattatori(const Armeria::Voce& v, int quante, const DatiBaie& d) {
    double kg = 0.0;
    if (v.d.lanciatore == "eiettore_missili") kg += d.eiettore_missili * quante;
    if (v.d.lanciatore == "trapezio_rotaia") kg += d.trapezio;
    if (quante > d.trave_oltre) kg += d.trave_multipla;
    return kg;
}
}  // namespace

int massimo_in_baia(const Armeria::Voce& v, const DatiBaia& b, const DatiBaie& d) {
    if (v.principale != b.principale) return 0;
    for (int n = v.per_baia; n >= 1; --n)
        if (v.d.massa * n + adattatori(v, n, d) <= b.massimo) return n;
    return 0;
}

bool in_servizio(const Armeria::Voce& v, Data quando) { return v.dal && *v.dal <= quando; }

bool cannone_in_servizio(const DatiBaie& d, Data quando) {
    const auto dal = data_servizio(d.cannone_dal);
    return dal && *dal <= quando;
}

std::vector<std::string> armi_per_baia(const Armeria& a, const DatiBaie& d, int baia, Data quando) {
    std::vector<std::string> o;
    if (baia < 0 || baia >= static_cast<int>(d.baie.size())) return o;
    // un'arma `fuori_dal_carico` non si offre (0.77: la Kh-29L). `verifica` la accetta ancora: i nastri 0.75–0.76 che la portano si rivedono
    for (const auto& v : a.armi)
        if (v.d.fuori_dal_carico.empty() && in_servizio(v, quando) && massimo_in_baia(v, d.baie[static_cast<std::size_t>(baia)], d) > 0) o.push_back(v.id);
    return o;
}

double massa_baia(const CaricoBaia& montato, int vive, double carburante_serbatoio, const Armeria& a, const DatiBaie& d) {
    if (montato.serbatoio) return d.guscio + carburante_serbatoio;
    if (montato.rakurs) return d.rakurs;   // 1.2.0: il contenitore resta a bordo, pieno o vuoto di pellicola
    const Armeria::Voce* v = montato.arma.empty() ? nullptr : a.trova(montato.arma);
    if (!v || montato.quante <= 0) return 0.0;
    return v->d.massa * vive + adattatori(*v, montato.quante, d);
}

std::string verifica(const CaricoMissione& c, const Armeria& a, const DatiBaie& d, std::optional<Data> quando) {
    for (std::size_t i = 0; i < c.baie.size(); ++i) {
        const CaricoBaia& b = c.baie[i];
        const DatiBaia& db = d.baie[i];
        if (b.serbatoio) {
            if (!db.principale) return "il serbatoio va solo in una baia principale (" + db.nome + ")";
            if (!b.arma.empty() || b.quante != 0 || b.rakurs) return "nella " + db.nome + " c'è già il serbatoio";
            continue;
        }
        // 1.2.0 (nodo 106): il «Rakurs», uno solo, in una baia principale e da solo
        if (b.rakurs) {
            if (!db.principale) return "il Rakurs va solo in una baia principale (" + db.nome + ")";
            if (!b.arma.empty() || b.quante != 0) return "nella " + db.nome + " c'è già il Rakurs";
            for (std::size_t j = 0; j < i; ++j)
                if (c.baie[j].rakurs) return "c'è un Rakurs solo";
            continue;
        }
        if (b.arma.empty()) {
            if (b.quante != 0) return "la " + db.nome + " ha armi senza nome";
            continue;
        }
        const Armeria::Voce* v = a.trova(b.arma);
        if (!v) return "l'arma «" + b.arma + "» non c'è";
        const int max = massimo_in_baia(*v, db, d);
        if (max == 0) return v->d.nome + " non va nella " + db.nome;
        if (b.quante < 1 || b.quante > max) return "nella " + db.nome + " stanno da 1 a " + std::to_string(max) + " " + v->d.nome;
        if (quando && !in_servizio(*v, *quando)) return v->d.nome + " non è ancora in servizio";
        if (b.codice < 1 || b.codice > d.codici_laser) return "codice laser fuori campo nella " + db.nome;
        const bool kh58 = b.arma == "kh58";
        if (kh58 != !b.testa.empty()) return kh58 ? "la Kh-58 della " + db.nome + " vuole la sua testa" : "una testa senza antiradar nella " + db.nome;
        if (kh58 && std::find(d.teste_kh58.begin(), d.teste_kh58.end(), b.testa) == d.teste_kh58.end()) return "testa sconosciuta nella " + db.nome;
    }
    if (std::find(d.colpi.begin(), d.colpi.end(), c.colpi) == d.colpi.end()) return "colpi del cannone fuori campo";
    if (quando && c.colpi > 0 && !cannone_in_servizio(d, *quando)) return "il GSh-301 non è ancora in servizio";
    if (std::find(d.nastri.begin(), d.nastri.end(), c.nastro) == d.nastri.end()) return "nastro del cannone sconosciuto";
    if (!c.localizzatore.empty()) {
        // due sottobande diverse fra quelle delle teste (le stesse del cercatore della Kh-58)
        const auto virgola = c.localizzatore.find(',');
        const std::string prima = c.localizzatore.substr(0, virgola), seconda = virgola == std::string::npos ? std::string{} : c.localizzatore.substr(virgola + 1);
        const auto c_e = [&d](const std::string& n) { return std::find(d.teste_kh58.begin(), d.teste_kh58.end(), n) != d.teste_kh58.end(); };
        if (!c_e(prima) || !c_e(seconda) || prima == seconda) return "sottobande del localizzatore sconosciute";
    }
    return {};
}

int baia_rakurs(const CaricoMissione& c) {
    for (std::size_t i = 0; i < c.baie.size(); ++i)
        if (c.baie[i].rakurs) return static_cast<int>(i);
    return -1;
}

CaricoMissione carico_consigliato(const Armeria& a, const DatiBaie& d, Data quando) {
    CaricoMissione c;
    for (std::size_t i = 0; i < c.baie.size(); ++i) {
        const std::string& id = d.consigliato[i];
        const Armeria::Voce* v = id.empty() ? nullptr : a.trova(id);
        if (!v || !in_servizio(*v, quando)) continue;
        CaricoBaia& b = c.baie[i];
        // una per baia, come la configurazione delle prestazioni del dossier 09 §7.1
        b.arma = id, b.quante = std::min(1, massimo_in_baia(*v, d.baie[i], d));
        if (b.quante == 0) b.arma.clear();
        if (id == "kh58" && !d.teste_kh58.empty()) b.testa = d.teste_kh58.front();
    }
    c.colpi = cannone_in_servizio(d, quando) ? d.consigliati_colpi : 0;
    c.nastro = d.consigliato_nastro;
    return c;
}

CaricoMissione carico_per_gradino(const CaricoMissione& dell_ordine, Gradino g) {
    if (guerra_del_gradino(g)) return dell_ordine;
    CaricoMissione c = dell_ordine;
    // 1.2.0: il «Rakurs» non è un'arma, e resta (nessuna missione di prima lo porta)
    for (CaricoBaia& b : c.baie) b = b.rakurs ? b : CaricoBaia{};
    c.colpi = 0;
    return c;
}

std::string avviso_carico(const CaricoMissione& c, Gradino g, const Armeria& a) {
    if (guerra_del_gradino(g)) return {};
    bool armi = false, solo_aria = true;
    for (const CaricoBaia& b : c.baie) {
        if (b.serbatoio || b.rakurs || b.arma.empty() || b.quante <= 0) continue;
        armi = true;
        const Armeria::Voce* v = a.trova(b.arma);
        solo_aria = solo_aria && v && v->d.famiglia == "aria_aria";
    }
    if (g == Gradino::guerra_fredda && (armi || c.colpi > 0)) return "CONTRO LE REGOLE DELLA NOTTE: IN GUERRA FREDDA NIENTE ARMI A BORDO. NE RISPONDE IL VOTO";
    if (g == Gradino::crisi && ((armi && !solo_aria) || c.colpi > 0)) return "CONTRO LE REGOLE DELLA NOTTE: IN CRISI SOLO I MISSILI ARIA-ARIA D'AUTODIFESA. NE RISPONDE IL VOTO";
    return {};
}

MasseCarico masse_carico(const CaricoMissione& montato, const std::array<int, 4>& vive, const std::array<double, 4>& serbatoi, int colpi,
                         const Armeria& a, const DatiBaie& d, double trattenuto_kg) {
    MasseCarico o;
    const auto punto = [&o](double m, double x, double y, double z) {
        o.massa += m;
        o.sx += m * x, o.sy += m * y, o.sz += m * z;
        o.ixx += m * (y * y + z * z), o.iyy += m * (x * x + z * z), o.izz += m * (x * x + y * y), o.ixz += m * x * z;
    };
    for (std::size_t i = 0; i < montato.baie.size() && i < d.baie.size(); ++i) {
        const double m = massa_baia(montato.baie[i], vive[i], serbatoi[i], a, d);
        if (m > 0.0) punto(m, d.baricentro_x - d.baie[i].x, d.baie[i].y, d.baie[i].z);
    }
    if (colpi > 0) punto(colpi * d.cartuccia, d.baricentro_x - d.cassetta[0], d.cassetta[1], d.cassetta[2]);
    if (trattenuto_kg > 0.0) punto(trattenuto_kg, d.baricentro_x - d.cassetta[0], d.cassetta[1], d.cassetta[2]);
    return o;
}

// Il testo: una riga per baia, «B1=kab500l*1;codice=3», «B2=serbatoio», «L2=» vuota; poi colpi e nastro
std::string CaricoMissione::in_testo() const {
    static const char* NOMI[] = {"B1", "B2", "L1", "L2"};
    std::string t;
    for (std::size_t i = 0; i < baie.size(); ++i) {
        const CaricoBaia& b = baie[i];
        t += NOMI[i];
        t += '=';
        if (b.serbatoio) t += "serbatoio";
        else if (b.rakurs) t += "rakurs";   // 1.2.0: solo se c'è, quindi i nastri di prima restano uguali
        else if (!b.vuota()) {
            t += b.arma + "*" + std::to_string(b.quante);
            if (b.codice != 2) t += ";codice=" + std::to_string(b.codice);
            if (!b.testa.empty()) t += ";testa=" + b.testa;
        }
        t += '\n';
    }
    t += "colpi=" + std::to_string(colpi) + "\nnastro=" + nastro + "\n";
    if (!localizzatore.empty()) t += "localizzatore=" + localizzatore + "\n";   // dalla 0.77, solo se non è quello di serie: i nastri di prima restano uguali
    return t;
}

CaricoMissione CaricoMissione::da_testo(const std::string& testo) {
    static const char* NOMI[] = {"B1", "B2", "L1", "L2"};
    CaricoMissione c;
    c.nastro.clear();
    for (const std::string& r : righe(testo)) {
        const auto u = r.find('=');
        if (u == std::string::npos) continue;
        const std::string k = r.substr(0, u), v = r.substr(u + 1);
        if (k == "colpi") c.colpi = intero(v, -1);
        else if (k == "nastro") c.nastro = v;
        else if (k == "localizzatore") c.localizzatore = v;
        for (std::size_t i = 0; i < 4; ++i) {
            if (k != NOMI[i]) continue;
            CaricoBaia& b = c.baie[i];
            b = {};   // una riga dopo vale sopra quella di prima: il carico di una missione sopra quello di serie
            if (v == "serbatoio") {
                b.serbatoio = true;
                continue;
            }
            if (v == "rakurs") {
                b.rakurs = true;
                continue;
            }
            std::vector<std::string> parti;
            std::istringstream s(v);
            for (std::string p; std::getline(s, p, ';');) parti.push_back(p);
            if (parti.empty()) continue;
            const auto stella = parti[0].find('*');
            b.arma = parti[0].substr(0, stella);
            b.quante = stella == std::string::npos ? -1 : intero(parti[0].substr(stella + 1), -1);
            for (std::size_t j = 1; j < parti.size(); ++j) {
                if (parti[j].rfind("codice=", 0) == 0) b.codice = intero(parti[j].substr(7), -1);
                else if (parti[j].rfind("testa=", 0) == 0) b.testa = parti[j].substr(6);
                else b.codice = -1;   // una voce che non si conosce: `verifica` la rifiuta
            }
        }
    }
    return c;
}

std::string InterfacciaDecollo::in_testo() const {
    return "pagina_s=" + std::to_string(pagina_s) + "\npagina_d=" + std::to_string(pagina_d) + "\nmfd_attivo=" + std::to_string(mfd_attivo) +
           "\ncarta_km=" + std::to_string(carta_km) + "\nminacce=" + (minacce ? "1" : "0") + "\ngoniometro=" + std::to_string(goniometro) + "\nvista=" + vista + "\n";
}

InterfacciaDecollo InterfacciaDecollo::da_testo(const std::string& testo) {
    InterfacciaDecollo o;
    for (const std::string& r : righe(testo)) {
        const auto u = r.find('=');
        if (u == std::string::npos) continue;
        const std::string k = r.substr(0, u), v = r.substr(u + 1);
        const int n = intero(v, -1);
        if (k == "pagina_s" && n >= 0 && n < static_cast<int>(PAGINE_SINISTRA.size())) o.pagina_s = n;
        if (k == "pagina_d" && n >= 0 && n < static_cast<int>(PAGINE_DESTRA.size())) o.pagina_d = n;
        if (k == "mfd_attivo" && (n == 0 || n == 1)) o.mfd_attivo = n;
        if (k == "carta_km" && (n == 10 || n == 20 || n == 40 || n == 80)) o.carta_km = n;
        if (k == "minacce" && (n == 0 || n == 1)) o.minacce = n == 1;
        if (k == "goniometro" && n >= 0 && n <= 2) o.goniometro = n;
        if (k == "vista" && std::find_if(VISTE_DECOLLO.begin(), VISTE_DECOLLO.end(), [&v](const char* q) { return v == q; }) != VISTE_DECOLLO.end()) o.vista = v;
    }
    return o;
}

}  // namespace prizrak
