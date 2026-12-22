// Il fascicolo del bersaglio nel volo (1.3.0, nodo 107, regola fascicolo_107; docs/05 §4.3, §5, §12; dossier 40 §4.2, §4.5, §6, R18–R22, R27,
// R29, R30, R32, R33; dossier 18 §4, §9.1–9.3; decisione C8 dell'utente). I dati e il giudizio stanno in fascicolo_bersaglio.hpp; qui il volo.
//
// La preparazione. A ogni partenza (dal briefing e a ogni decollo, nel volo e nel replay: ScenaMissione::nuova) il fascicolo si fa dal seme della
// sortita e dal mondo di quel momento, appena posato (crateri tolti, difesa e strutture intatte):
//  - lo schema: i pezzi del mondo entro il raggio del bersaglio, per modello, coi numeri e le misure;
//  - gli errori dal seme (docs/05 §5.3, per livello di tensione): il mobile che al passaggio stava altrove, l'esca presa per il vero (solo se nel
//    mondo c'è), la costruzione o la difesa che il fascicolo non ha, le coordinate sbagliate, lo schizzo superato. Il mondo del volo NON cambia;
//  - le fonti con età e qualità; la luce all'arrivo;
//  - la foto del satellite: il mondo com'era al passaggio, ripreso dall'alto con la luce di quell'ora, le nubi di quel giorno e la grana, disegnato
//    dal motore con una resa sua (come il ФКП e il «Rakurs»): uguale nel volo e nel replay; la carta 1:50 000 dal terreno; le sagome dai modelli.
// Solo disegno e conti: lo stato del disegno che si tocca torna com'era, il volo non lo legge.
//
// La pagina FASC dell'MFD sinistro (CART di nuovo; docs/05 §4.3): CARTA, FOTO (satellite o schizzo, da ruotare, scalare e spostare: non si allinea
// da sola), SCHEMA, SAGOME, CRITERI. I tasti in basso (6–0 della tastiera) sono quelli della pagina e vanno sul nastro come gli altri tasti
// dell'MFD: niente formato nuovo. Sulla pagina CRITERI si spuntano i criteri e si dichiara: il motore registra ora, canale, distanza, criteri,
// che cosa si guardava e la verità, che in volo non dice (C8).

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <numbers>
#include <set>

#include "grafica/camera.hpp"
#include "grafica/tela.hpp"
#include "sole.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr int SAT_W = 256, SAT_H = 256, CARTA_W = 160, CARTA_H = 160;
constexpr int SAG_W = 56, SAG_H = 30;
// la pagina: il riquadro delle figure sotto la riga del titolo
constexpr int AREA_Y = 11, AREA_H = 79;
constexpr int BAYER4[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};

// le difese, dal nome del modello: chi spara agli aerei (per lo schema e per l'errore «difesa non segnata»)
bool modello_difesa(const std::string& nome) {
    std::string n = nome;
    for (char& c : n) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    for (const char* k : {"vulcan", "stinger", "roland", "gepard", "chaparral", "redeye", "flak", "zu-23", "shilka", "rapier"})
        if (n.find(k) != std::string::npos) return true;
    return false;
}

// i pezzi che si spostano con un bersaglio mobile: mezzi, velivoli, radar, lanciatori, generatori, posti comando
bool modello_mobile(const Modello& m) {
    return m.categoria == "veicolo" || m.categoria == "velivolo" || m.categoria == "radar" || m.categoria == "lanciatore" || m.categoria == "generatore" ||
           m.categoria == "mezzo" || m.categoria == "posto_comando";
}

// le cose piatte del suolo (righe di vernice, tratti di pista, piazzali): nella foto sì, nello schema no
bool modello_piatto(const std::string& nome) {
    std::string n = nome;
    for (char& c : n) c = static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c);
    for (const char* k : {"pista", "vernice", "piazzale", "raccordo"})
        if (n.find(k) != std::string::npos) return true;
    return false;
}

std::uint64_t fnv(const std::string& s) {
    std::uint64_t h = 1469598103934665603ull;
    for (const char c : s) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
    return h;
}

std::uint64_t mescola107(std::uint64_t z, std::uint64_t v) {
    z = (z ^ v) * 0x9E3779B97F4A7C15ull;
    return z ^ (z >> 29);
}

std::string maiuscole(std::string s) {
    for (std::size_t k = s.find("½"); k != std::string::npos; k = s.find("½", k)) s.replace(k, std::string("½").size(), "1/2");   // il fosforo non l'ha
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c >= 'a' && c <= 'z') s[i] = static_cast<char>(c - 32);
        else if (c == 0xC3 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) >= 0xA0) s[i + 1] = static_cast<char>(static_cast<unsigned char>(s[i + 1]) - 0x20);
    }
    return s;
}

// al più n lettere (non byte): le accentate sono due byte
std::string corta(const std::string& s, std::size_t n) {
    std::size_t lettere = 0, i = 0;
    while (i < s.size() && lettere < n) {
        const auto c = static_cast<unsigned char>(s[i]);
        i += c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        ++lettere;
    }
    return s.substr(0, std::min(i, s.size()));
}

// un poligono pieno, a scansione (pari e dispari), dentro w × h
void riempi_poligono(std::vector<std::uint8_t>& p, int w, int h, const std::vector<std::array<double, 2>>& v) {
    if (v.size() < 3) return;
    double y0 = 1e9, y1 = -1e9;
    for (const auto& q : v) y0 = std::min(y0, q[1]), y1 = std::max(y1, q[1]);
    for (int y = std::max(0, static_cast<int>(std::floor(y0))); y <= std::min(h - 1, static_cast<int>(std::ceil(y1))); ++y) {
        const double yc = y + 0.5;
        std::vector<double> xs;
        for (std::size_t i = 0; i < v.size(); ++i) {
            const auto& a = v[i];
            const auto& b = v[(i + 1) % v.size()];
            if ((a[1] <= yc) != (b[1] <= yc)) xs.push_back(a[0] + (yc - a[1]) / (b[1] - a[1]) * (b[0] - a[0]));
        }
        std::sort(xs.begin(), xs.end());
        for (std::size_t k = 0; k + 1 < xs.size(); k += 2)
            for (int x = std::max(0, static_cast<int>(std::ceil(xs[k] - 0.5))); x <= std::min(w - 1, static_cast<int>(std::floor(xs[k + 1] - 0.5))); ++x)
                p[static_cast<std::size_t>(y) * static_cast<std::size_t>(w) + static_cast<std::size_t>(x)] = 1;
    }
}

// gradi e primi: «50°10,8'»
std::string gradi_primi(double g) {
    const double a = std::abs(g);
    int d = static_cast<int>(a);
    double m = (a - d) * 60.0;
    if (m >= 59.95) ++d, m = 0.0;
    return std::to_string(d) + "°" + (m < 10.0 ? "0" : "") + numero(m, 1);
}

}  // namespace

std::vector<Istanza> VoloProva::corpi_fasc(double x, double y, double raggio) {
    std::vector<Istanza> v;
    if (!mondo_) return v;
    std::vector<Popolamento::CorpoVicino> corpi;
    mondo_->corpi_vicini(x, y, raggio, corpi);
    for (const auto& c : corpi) {
        if (!c.modello) continue;
        Istanza i;
        i.modello = c.modello, i.x = c.x, i.y = c.y, i.z = c.z, i.prua = c.prua;
        v.push_back(std::move(i));
    }
    return v;
}

void VoloProva::fasc_riparti() {
    fasc_st_ = StatoFasc{};
    fasc_st_.armi_viste = bombe_lanciate_;
    fasc_st_.colpi_visti = cannone_.sparati();
}

void VoloProva::togli_fascicolo() {
    fasc_ = FascicoloBersaglio{};
    fasc_riparti();
}

void VoloProva::prepara_fascicolo(const RichiestaFascicolo& r) {
    fasc_ = FascicoloBersaglio{};
    fasc_riparti();
    if (!regole_.fascicolo_107) return;
    ClasseFascicolo cl = dati_fasc_.foglio(dati_ + "/fascicoli", r.missione, r.classe);
    if (cl.chiave.empty()) return;
    FascicoloBersaglio& f = fasc_;
    f.c_e = true;
    f.missione = r.missione;
    f.classe = std::move(cl);
    f.posto = r.posto;
    f.x = r.x, f.y = r.y;
    f.raggio_m = f.classe.raggio_m;
    f.rotta = r.rotta;
    const Gradino g = gradino_.value_or(Gradino::guerra_fredda);
    f.tensione = tensione_fasc(g);
    // il seme: la difesa del teatro (seme della missione), il bersaglio, il giorno, la sortita, il gradino. Niente generatori del volo
    std::uint64_t z = (difesa_ ? difesa_->seme() : 1986u) ^ 0x0107'FA5Cull;
    z = mescola107(z, fnv(r.missione + "|" + f.classe.chiave));
    z = mescola107(z, static_cast<std::uint64_t>(cielo_giorno_ + 1000));
    z = mescola107(z, static_cast<std::uint64_t>(r.sortite));
    z = mescola107(z, static_cast<std::uint64_t>(g) + 7u);
    f.seme = z;
    const auto tra = [&](std::uint64_t k, const std::array<double, 2>& a) { return a[0] + (a[1] - a[0]) * caso_fasc(f.seme, k); };

    // --- lo schema: i pezzi del mondo entro il raggio, per modello. La difesa e le strutture di questo volo; niente colonne (passano), niente
    // esche (il fascicolo non le conosce: se le conoscesse, sarebbero «oggetti finti noti»)
    std::map<std::string, ElementoFasc> gruppi;
    std::map<std::string, std::string> categorie;
    std::vector<std::array<double, 2>> gia;
    const auto aggiungi = [&](const Istanza& i, bool sito) {
        if (!i.modello || std::hypot(i.x - f.x, i.y - f.y) > f.raggio_m || modello_piatto(i.modello->nome)) return;
        const Modello& m = *i.modello;
        // una struttura del mondo che sta sotto un pezzo della difesa è lo stesso pezzo
        if (!sito && std::any_of(gia.begin(), gia.end(), [&](const auto& q) { return std::hypot(q[0] - i.x, q[1] - i.y) < 1.0; })) return;
        if (sito) gia.push_back({i.x, i.y});
        ElementoFasc& e = gruppi[m.nome];
        if (e.quanti == 0) {
            e.nome = m.nome;
            float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
            for (std::size_t k = 0; k + 2 < m.vertici.size(); k += 3)
                for (int a = 0; a < 3; ++a) lo[a] = std::min(lo[a], m.vertici[k + static_cast<std::size_t>(a)]), hi[a] = std::max(hi[a], m.vertici[k + static_cast<std::size_t>(a)]);
            e.lung = std::max(0.0f, hi[0] - lo[0]), e.larg = std::max(0.0f, hi[1] - lo[1]), e.alto = std::max(0.0f, hi[2] - lo[2]);
            e.difesa = modello_difesa(m.nome);
            categorie[m.nome] = m.categoria;
        }
        ++e.quanti;
        e.punti.push_back({i.x - f.x, i.y - f.y});
    };
    if (difesa_)
        for (std::size_t k = 0; k < difesa_->istanze().size(); ++k)
            if (!difesa_->esca_istanza(k)) aggiungi(difesa_->istanze()[k], true);   // 1.5.0: le esche fredde della batteria il fascicolo non le ha
    for (const Istanza& i : istanze_luoghi()) aggiungi(i, false);
    // i corpi del mondo (gli elicotteri di Sickels, i mezzi fermi delle basi): come la raccolta del ФКП
    for (const Istanza& i : corpi_fasc(f.x, f.y, f.raggio_m)) aggiungi(i, false);
    // il tipo per primo (il modello della sagoma), poi per numero
    std::unique_ptr<Modello> tipo;
    if (const std::string fm = dati_ + "/modelli/" + f.classe.sagoma + ".toml"; !f.classe.sagoma.empty() && std::filesystem::exists(fm)) tipo = std::make_unique<Modello>(Modello::carica(fm));
    for (auto& [nome, e] : gruppi) f.elementi.push_back(std::move(e));
    std::stable_sort(f.elementi.begin(), f.elementi.end(), [&](const ElementoFasc& a, const ElementoFasc& b) {
        const bool ta = tipo && a.nome == tipo->nome, tb = tipo && b.nome == tipo->nome;
        if (ta != tb) return ta;
        return a.quanti > b.quanti;
    });
    std::vector<int> segnabili;
    for (int k = 0; k < static_cast<int>(f.elementi.size()); ++k) {
        const ElementoFasc& e = f.elementi[static_cast<std::size_t>(k)];
        const std::string& c = categorie[e.nome];
        if ((tipo && e.nome == tipo->nome) || k == 0) continue;
        // 1.5.1 (regola correzione_151): solo ciò che può essere arrivato da poco; a regola spenta, come prima, anche terrapieni ed edifici
        if (regole_.correzione_151 ? segnabile_dopo(e.nome, c, e.difesa) : e.difesa || c == "struttura" || c == "generatore" || c == "veicolo") segnabili.push_back(k);
    }

    // --- gli errori, dal seme. Un'esca del fascicolo vuole un'esca vera nel mondo, entro 5 km (STIMA)
    std::vector<const Istanza*> esche;
    for (const Istanza& i : esche_istanze_)
        if (std::hypot(i.x - f.x, i.y - f.y) < 5000.0) esche.push_back(&i), f.esche.push_back({i.x, i.y});
    // 1.5.0: le esche fredde nella batteria (Occhio della Rhön) sono esche del mondo per il giudizio; il fascicolo non le prende per vere
    if (difesa_)
        for (std::size_t k = 0; k < difesa_->istanze().size(); ++k)
            if (difesa_->esca_istanza(k)) f.esche.push_back({difesa_->istanze()[k].x, difesa_->istanze()[k].y});
    // 1.5.1 (regola correzione_151): la foto dell'esca al posto del vero vuole un bersaglio che si sposta e un'esca del suo tipo. Un centro, un
    // impianto o un aeroporto non diventano la batteria gonfiabile lì accanto
    if (regole_.correzione_151 && !esche.empty()) {
        std::set<std::string> tipi;
        if (f.classe.mobile && !f.classe.sito_fisso)
            for (const std::string& s : f.classe.sagome_esche)
                if (const std::string fm = dati_ + "/modelli/" + s + ".toml"; std::filesystem::exists(fm)) tipi.insert(Modello::carica(fm).nome);
        std::erase_if(esche, [&](const Istanza* i) { return !i->modello || !tipi.count(i->modello->nome); });
    }
    f.errori = estrai_errori(f.seme, f.tensione, dati_fasc_, f.classe.mobile, !esche.empty(), static_cast<int>(f.elementi.size()), segnabili);
    // 1.4.0 (regola tavolo_108): l'assistenza dichiarata «fascicolo senza errori» (docs/05 §12). Le estrazioni si fanno lo stesso, e si buttano
    // 1.5.0 (regola ricognizione_109): il foglio d'una ricognizione fissa l'errore. Il bersaglio al passaggio del satellite stava altrove: il
    // satellite lo mostra là, le coordinate dicono là. Le estrazioni dal seme si fanno lo stesso, e si buttano
    const bool fisso = regole_.ricognizione_109 && f.classe.fisso.c_e;
    if (fisso) {
        f.errori = ErroriFasc{};
        if (f.classe.fisso.spostato) {
            // il verso è quello in cui il bersaglio s'è mosso: al passaggio stava dalla parte opposta
            const double a = f.classe.fisso.spostato_verso * 0.017453292519943295, r = f.classe.fisso.spostato_m;
            f.errori.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)] = true;
            f.errori.spostato_dx = -r * std::sin(a), f.errori.spostato_dy = -r * std::cos(a);
        }
    }
    if (regole_.tavolo_108 && regole_.fascicolo_esatto) f.errori = ErroriFasc{};
    // 1.5.1 (regola correzione_151): un sito fisso non era altrove. Al passaggio mancavano i suoi velivoli: la foto mostra i piazzali vuoti, il centro
    // e le coordinate restano quelli del sito
    if (regole_.correzione_151 && f.classe.sito_fisso && f.errori.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)]) {
        f.errori.spostato_dx = f.errori.spostato_dy = 0.0;
        for (ElementoFasc& e : f.elementi) e.assente = categorie[e.nome] == "velivolo";
    }
    if (f.errori.non_segnato >= 0) f.elementi[static_cast<std::size_t>(f.errori.non_segnato)].segnato = false;
    f.rx = f.x, f.ry = f.y;
    if (f.errori.c_e[static_cast<std::size_t>(ErroreFasc::esca)]) {
        double ex = 0.0, ey = 0.0;
        for (const Istanza* i : esche) ex += i->x, ey += i->y;
        f.rx = ex / static_cast<double>(esche.size()), f.ry = ey / static_cast<double>(esche.size());
    } else if (f.errori.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)]) {
        f.rx += f.errori.spostato_dx, f.ry += f.errori.spostato_dy;
    }
    f.fx = f.rx, f.fy = f.ry;
    if (f.errori.c_e[static_cast<std::size_t>(ErroreFasc::coordinate)]) f.fx += f.errori.coordinate_dx, f.fy += f.errori.coordinate_dy;

    // --- le fonti e la luce
    double lat = 0.0, lon = 0.0;
    terreno_.gradi(f.x, f.y, lat, lon);
    const int giorno = cielo_giorno_ > 0 ? cielo_giorno_ : 290;
    {
        const double eta = std::round(tra(601, dati_fasc_.sat_eta_g));
        f.pass_giorno = giorno - static_cast<int>(eta);
        if (f.pass_giorno < 1) f.pass_giorno += 365;
        f.pass_ora = std::round(tra(602, dati_fasc_.sat_ora) * 12.0) / 12.0;   // a cinque minuti
        f.pass_nubi = tra(603, dati_fasc_.sat_nubi);
        const PosizioneSole ps = posizione_sole(f.pass_giorno, f.pass_ora, lat, lon);
        f.pass_sole_el = ps.el_gradi, f.pass_sole_az = ps.az_gradi;
        FonteFasc s;
        s.genere = "satellite", s.nome = dati_fasc_.nome_satellite, s.eta_giorni = eta, s.qualita_m = std::round(tra(604, dati_fasc_.sat_qualita_m) * 10.0) / 10.0;
        f.fonti.push_back(s);
        FonteFasc c;
        c.genere = "carta", c.nome = dati_fasc_.nome_carta;
        c.anno = dati_fasc_.carta_edizione[0] + static_cast<int>(caso_fasc(f.seme, 605) * (dati_fasc_.carta_edizione[1] - dati_fasc_.carta_edizione[0] + 1));
        c.anno = std::min(c.anno, dati_fasc_.carta_edizione[1]);
        f.fonti.push_back(c);
        FonteFasc a;
        a.genere = "agente", a.nome = dati_fasc_.nome_agente, a.eta_giorni = std::round(tra(606, dati_fasc_.agente_eta_g));
        f.fonti.push_back(a);
        // 1.5.0: le fonti fissate dal foglio d'una ricognizione
        if (fisso) {
            const ClasseFascicolo::Fisso& x = f.classe.fisso;
            FonteFasc& fs = f.fonti[f.fonti.size() - 3];
            FonteFasc& fc = f.fonti[f.fonti.size() - 2];
            FonteFasc& fa = f.fonti.back();
            if (x.sat_eta_g > 0.0) {
                fs.eta_giorni = x.sat_eta_g;
                f.pass_giorno = giorno - static_cast<int>(x.sat_eta_g);
                if (f.pass_giorno < 1) f.pass_giorno += 365;
            }
            if (x.sat_qualita_m > 0.0) fs.qualita_m = x.sat_qualita_m;
            if (x.sat_ora > 0.0) f.pass_ora = x.sat_ora;
            f.pass_nubi = x.sat_nubi;
            const PosizioneSole q = posizione_sole(f.pass_giorno, f.pass_ora, lat, lon);
            f.pass_sole_el = q.el_gradi, f.pass_sole_az = q.az_gradi;
            if (x.carta_anno > 0) fc.anno = x.carta_anno;
            if (x.agente_eta_g > 0.0) fa.eta_giorni = x.agente_eta_g;
            fa.nota = x.schizzo_nota;
        }
        if (!f.classe.fonte_extra.empty()) {
            FonteFasc e;
            e.genere = "elint", e.nome = "ascolto", e.nota = f.classe.fonte_extra;
            f.fonti.push_back(e);
        }
    }
    f.arrivo_s = r.arrivo_s;
    f.arrivo_ora = cielo_ora0_ + r.arrivo_s / 3600.0;
    {
        const PosizioneSole ps = posizione_sole(giorno, f.arrivo_ora, lat, lon);
        const PosizioneLuna pl = posizione_luna(giorno, f.arrivo_ora, lat, lon);
        f.sole_el = ps.el_gradi, f.sole_az = ps.az_gradi, f.luna_el = pl.el_gradi, f.luna_fase = pl.fase_gradi;
    }

    // --- le immagini
    f.satellite = fasc_satellite();
    f.carta = fasc_carta();
    if (!f.classe.sagoma.empty()) {
        f.sagoma_alto = fasc_sagoma(f.classe.sagoma, false);
        f.sagoma_lato = fasc_sagoma(f.classe.sagoma, true);
    }
    if (!f.classe.sagome_esche.empty()) f.esca_alto = fasc_sagoma(f.classe.sagome_esche.front(), false);
}

ImmagineFasc VoloProva::fasc_satellite() {
    const FascicoloBersaglio& f = fasc_;
    ImmagineFasc im;
    im.w = SAT_W, im.h = SAT_H, im.m_px = f.classe.lato_m / SAT_W;
    im.p.assign(static_cast<std::size_t>(SAT_W) * SAT_H, 0);
    // il mondo al passaggio: le strutture fisse e la difesa; i pezzi mobili del bersaglio dove stavano allora; senza ciò che il fascicolo non ha
    // (costruito dopo); con le esche solo se il fascicolo le ha prese per il vero
    const bool spostato = f.errori.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)] && !f.errori.c_e[static_cast<std::size_t>(ErroreFasc::esca)];
    const std::string nuovo = f.errori.non_segnato >= 0 ? f.elementi[static_cast<std::size_t>(f.errori.non_segnato)].nome : std::string{};
    std::vector<Istanza> lista;
    const auto metti = [&](const Istanza& i, bool sito) {
        if (!i.modello) return;
        const bool dentro = std::hypot(i.x - f.x, i.y - f.y) <= f.raggio_m;
        if (dentro && !nuovo.empty() && i.modello->nome == nuovo) return;
        Istanza q = i;
        q.relitto = false, q.resta = 0.45f, q.luce = 1.0f;
        const bool mobile = modello_mobile(*i.modello);
        // 1.5.1 (regola correzione_151): i velivoli d'un aeroporto al passaggio non c'erano; le opere d'una posizione (terrapieni, bunker, edifici)
        // restano dove sono quando la batteria è altrove. Non nel foglio d'una ricognizione, dove il posto di prima è la posizione permanente
        if (regole_.correzione_151 && dentro && spostato && f.classe.sito_fisso) {
            if (i.modello->categoria == "velivolo") return;
        } else if (dentro && spostato && (mobile || (sito && (!regole_.correzione_151 || f.classe.fisso.c_e)))) {
            q.x += f.errori.spostato_dx, q.y += f.errori.spostato_dy;
            q.z = terreno_.quota(q.x, q.y);
        }
        lista.push_back(std::move(q));
    };
    if (difesa_)
        for (std::size_t k = 0; k < difesa_->istanze().size(); ++k)   // la difesa entro il raggio è il bersaglio: si sposta tutta
            if (!difesa_->esca_istanza(k)) metti(difesa_->istanze()[k], true);   // 1.5.0: le esche fredde sono venute dopo il passaggio
    for (const Istanza& i : istanze_luoghi()) metti(i, false);
    // i corpi del mondo: quelli del bersaglio (che con lui si spostano) e quelli dentro la foto. Li si mette tutti qui, una volta sola, e non
    // dalla raccolta del disegno, che li lascerebbe fuori da lontano e non saprebbe che un mobile al passaggio stava altrove
    {
        std::vector<Istanza> corpi = corpi_fasc(f.x, f.y, f.raggio_m);
        for (const Istanza& i : corpi_fasc(f.rx, f.ry, f.classe.lato_m * 0.75))
            if (std::hypot(i.x - f.x, i.y - f.y) > f.raggio_m) corpi.push_back(i);
        for (const Istanza& i : corpi) metti(i, false);
    }
    if (f.errori.c_e[static_cast<std::size_t>(ErroreFasc::esca)])
        for (const Istanza& i : esche_istanze_) lista.push_back(i);
    // 1.5.1 (regola correzione_151): più punti, disegnati fitti e sfocati alla risoluzione della fonte; a regola spenta la foto di prima
    const bool fine = regole_.correzione_151;
    const int lato_px = !fine ? SAT_W : f.classe.lato_m > dati_fasc_.sat_grande_m ? dati_fasc_.sat_punti_grande : dati_fasc_.sat_punti;
    const int fitto = !fine ? 1 : lato_px > 500 ? 2 : 3, N = lato_px * fitto;
    if (fine) {
        im.w = im.h = lato_px, im.m_px = f.classe.lato_m / lato_px, im.fine = true;
        im.p.assign(static_cast<std::size_t>(lato_px) * static_cast<std::size_t>(lato_px), 0);
    }
    // la camera: a picco sul centro di allora, 20° di campo (la prospettiva quasi non si vede), il nord in alto
    const double alto = f.classe.lato_m / (2.0 * std::tan(10.0 * G));
    const Camera cam({f.rx, f.ry, terreno_.quota(f.rx, f.ry) + alto}, 0.0, -89.5, 0.0, {0, 0, N, N}, 20.0);
    // la luce del passaggio: di giorno, col Sole di quell'ora. Lo stato di disegno torna com'era
    const Illuminazione salvata = il_;
    const Luce prima = luce_ora_;
    const double el0 = sole_el_, az0 = sole_az_;
    il_ = il_giorno_;
    cambia_luce(Luce::giorno);
    {
        const double e = std::max(f.pass_sole_el, 3.0) * G, a = f.pass_sole_az * G;
        il_.sole = {std::sin(a) * std::cos(e), std::cos(a) * std::cos(e), std::sin(e)};
        il_.sole_vero = il_.sole;
    }
    il_.ombre_modelli = fine ? dati_fasc_.sat_ombre : 0.6;
    il_.ombre_rilievo = f.pass_sole_el < 20.0;
    il_.nubi.clear(), il_.dinamiche.clear(), il_.torri.clear();
    il_.pioggia_mm = {};
    il_.stelle = il_.luna_su = il_.sole_disco = false;
    il_.rosso = 0.0;
    il_.visibilita = 45000.0;
    sole_el_ = f.pass_sole_el, sole_az_ = f.pass_sole_az;
    if (!resa_fasc_) resa_fasc_ = std::make_unique<ResaTerreno>(terreno_, luce_, nebbia_, precalcolo_resa_);
    resa_fasc_->pixel_per_cella = resa_->pixel_per_cella;
    std::swap(resa_, resa_fasc_);
    Tela t(fine ? N : LARGHEZZA_TELA, fine ? N : ALTEZZA_TELA);
    resa_->disegna(t, cam, il_);
    RipresaSatellite rs;
    const auto luminanze = [&](std::vector<float>& v) {
        v.resize(static_cast<std::size_t>(N) * static_cast<std::size_t>(N));
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) v[static_cast<std::size_t>(y) * static_cast<std::size_t>(N) + static_cast<std::size_t>(x)] = static_cast<float>(luminanza_[t.at(x, y)]);
    };
    if (fine) luminanze(rs.suolo);   // il suolo da solo, prima di strade, ombre e oggetti
    mondo_sul_suolo(t, cam, il_.visibilita, 0.0);
    resa_->disegna_ombre(t, cam, lista);
    resa_->disegna_puntini(t, cam, scena_mondo_.puntini, 0.0);
    resa_->disegna_istanze(t, cam, lista, 0.0);
    std::swap(resa_, resa_fasc_);
    // la pellicola: la luminanza del giorno, l'esposizione automatica (fino a tre volte), le nubi con la loro ombra, la grana. 16 grigi
    std::vector<double> l(static_cast<std::size_t>(im.w) * static_cast<std::size_t>(im.h));
    double massimo = 1e-6;
    if (fine) {
        luminanze(rs.scena);
        rs.w = im.w, rs.h = im.h, rs.fitto = fitto, rs.m_px = im.m_px, rs.seme = f.seme;
        rs.terreno = dati_fasc_.sat_terreno, rs.bordi_m = dati_fasc_.sat_bordi_m;
        for (const FonteFasc& q : f.fonti)
            if (q.genere == "satellite") rs.qualita_m = q.qualita_m;
        l = sviluppa_satellite(rs, dati_fasc_.sat_quantile, dati_fasc_.sat_guadagno);
    } else {
        for (int y = 0; y < SAT_H; ++y)
            for (int x = 0; x < SAT_W; ++x) massimo = std::max(massimo, l[static_cast<std::size_t>(y) * SAT_W + static_cast<std::size_t>(x)] = luminanza_[t.at(x, y)]);
    }
    il_ = salvata;
    cambia_luce(prima);
    sole_el_ = el0, sole_az_ = az0;
    const double guadagno = fine ? 1.0 : std::clamp(0.92 / massimo, 1.0, 3.0), grana = fine ? dati_fasc_.sat_grana_fine : dati_fasc_.sat_grana;
    // le nubi: un rumore a tre ottave dal seme, tagliato alla parte coperta di quel passaggio; l'ombra spostata dal Sole (nube a 1500 m sul
    // terreno, STIMA). Il rumore ha la sua griglia in metri: la stessa nube a ogni scala
    std::vector<double> nube(l.size(), 0.0);
    const auto rumore = [&](double xm, double ym) {
        double v = 0.0, peso = 0.0;
        for (int o = 0; o < 3; ++o) {
            const double passo = 400.0 / static_cast<double>(1 << o), gx = xm / passo, gy = ym / passo;
            const double fx0 = std::floor(gx), fy0 = std::floor(gy), ux = gx - fx0, uy = gy - fy0;
            const auto nodo = [&](double i, double j) {
                const auto ii = static_cast<std::uint64_t>(static_cast<std::int64_t>(i) + 100000), jj = static_cast<std::uint64_t>(static_cast<std::int64_t>(j) + 100000);
                return caso_fasc(f.seme, 800000 + static_cast<std::uint64_t>(o) * 0x10000000000ull + ii * 0x100000ull + jj);
            };
            const double sx = ux * ux * (3.0 - 2.0 * ux), sy = uy * uy * (3.0 - 2.0 * uy);
            const double a = nodo(fx0, fy0) + (nodo(fx0 + 1, fy0) - nodo(fx0, fy0)) * sx, b = nodo(fx0, fy0 + 1) + (nodo(fx0 + 1, fy0 + 1) - nodo(fx0, fy0 + 1)) * sx;
            const double w = 1.0 / static_cast<double>(1 << o);
            v += (a + (b - a) * sy) * w, peso += w;
        }
        return v / peso;
    };
    const double ombra_m = 1500.0 / std::tan(std::max(f.pass_sole_el, 5.0) * G);
    const double odx = -std::sin(f.pass_sole_az * G) * ombra_m, ody = -std::cos(f.pass_sole_az * G) * ombra_m;   // dove cade l'ombra, m (est, nord)
    std::vector<double> ombra(nube.size(), 0.0);
    if (f.pass_nubi > 0.01) {
        std::vector<double> tutti;
        for (int y = 0; y < im.h; ++y)
            for (int x = 0; x < im.w; ++x) {
                const double xm = f.rx + (x - im.w / 2.0) * im.m_px, ym = f.ry - (y - im.h / 2.0) * im.m_px;
                nube[static_cast<std::size_t>(y) * static_cast<std::size_t>(im.w) + static_cast<std::size_t>(x)] = rumore(xm, ym);
                ombra[static_cast<std::size_t>(y) * static_cast<std::size_t>(im.w) + static_cast<std::size_t>(x)] = rumore(xm - odx, ym - ody);
            }
        tutti = nube;
        std::sort(tutti.begin(), tutti.end());
        const double soglia = tutti[static_cast<std::size_t>(std::clamp(1.0 - f.pass_nubi, 0.0, 0.999) * static_cast<double>(tutti.size()))];
        for (double& q : nube) q = std::clamp((q - soglia) / 0.06, 0.0, 1.0);
        for (double& q : ombra) q = std::clamp((q - soglia) / 0.06, 0.0, 1.0);
    }
    for (int y = 0; y < im.h; ++y)
        for (int x = 0; x < im.w; ++x) {
            const std::size_t k = static_cast<std::size_t>(y) * static_cast<std::size_t>(im.w) + static_cast<std::size_t>(x);
            double v = std::clamp(l[k] * guadagno, 0.0, 1.0);
            v *= 1.0 - 0.45 * ombra[k];
            v = v * (1.0 - nube[k]) + 0.93 * nube[k];
            v += (caso_fasc(f.seme, 10000 + k) - 0.5) * 2.0 * grana;
            im.p[k] = static_cast<std::uint8_t>(std::lround(std::clamp(v, 0.0, 1.0) * 15.0));
        }
    // il 2 e il 98 per cento dei grigi
    std::array<int, 16> conta{};
    for (const std::uint8_t q : im.p) ++conta[q];
    int somma = 0;
    for (int g = 0; g < 16; ++g)
        if ((somma += conta[static_cast<std::size_t>(g)]) * 50 <= static_cast<int>(im.p.size())) im.lo = static_cast<std::uint8_t>(g);
    somma = 0;
    for (int g = 15; g >= 0; --g)
        if ((somma += conta[static_cast<std::size_t>(g)]) * 50 <= static_cast<int>(im.p.size())) im.hi = static_cast<std::uint8_t>(g);
    if (im.hi <= im.lo) im.lo = 0, im.hi = 15;
    return im;
}

ImmagineFasc VoloProva::fasc_carta() const {
    // la carta 1:50 000 attorno alle coordinate del fascicolo: il suolo del terreno (bosco, acqua, abitato, campi) e le curve ogni 20 m, la quinta
    // ingrossata. Una cella vale suolo | 8 curva | 16 curva maestra
    const FascicoloBersaglio& f = fasc_;
    ImmagineFasc im;
    im.w = CARTA_W, im.h = CARTA_H, im.m_px = dati_fasc_.carta_lato_km * 1000.0 / CARTA_W;
    im.p.assign(static_cast<std::size_t>(CARTA_W) * CARTA_H, 0);
    std::vector<double> q(static_cast<std::size_t>(CARTA_W + 1) * (CARTA_H + 1));
    const auto px = [&](int i) { return f.fx + (i - CARTA_W / 2.0) * im.m_px; };
    const auto py = [&](int j) { return f.fy - (j - CARTA_H / 2.0) * im.m_px; };
    for (int j = 0; j <= CARTA_H; ++j)
        for (int i = 0; i <= CARTA_W; ++i) q[static_cast<std::size_t>(j) * (CARTA_W + 1) + static_cast<std::size_t>(i)] = terreno_.quota(px(i), py(j));
    for (int j = 0; j < CARTA_H; ++j)
        for (int i = 0; i < CARTA_W; ++i) {
            std::uint8_t v = static_cast<std::uint8_t>(terreno_.suolo_a(px(i) + im.m_px / 2.0, py(j) - im.m_px / 2.0)) & 7u;
            const double a = q[static_cast<std::size_t>(j) * (CARTA_W + 1) + static_cast<std::size_t>(i)];
            const double b = q[static_cast<std::size_t>(j) * (CARTA_W + 1) + static_cast<std::size_t>(i + 1)];
            const double c = q[static_cast<std::size_t>(j + 1) * (CARTA_W + 1) + static_cast<std::size_t>(i)];
            const auto banda = [](double h, double passo) { return static_cast<long>(std::floor(h / passo)); };
            if (banda(a, 20.0) != banda(b, 20.0) || banda(a, 20.0) != banda(c, 20.0)) v |= 8u;
            if (banda(a, 100.0) != banda(b, 100.0) || banda(a, 100.0) != banda(c, 100.0)) v |= 16u;
            im.p[static_cast<std::size_t>(j) * CARTA_W + static_cast<std::size_t>(i)] = v;
        }
    return im;
}

ImmagineFasc VoloProva::fasc_sagoma(const std::string& modello, bool lato) const {
    // la sagoma del tipo: dall'alto (prua a destra) o di fianco, piena. Dal modello del gioco: una forma, non un disegno tecnico
    ImmagineFasc im;
    const std::string fm = dati_ + "/modelli/" + modello + ".toml";
    if (!std::filesystem::exists(fm)) return im;
    const Modello m = Modello::carica(fm);
    if (m.vertici.size() < 9) return im;
    im.w = SAG_W, im.h = SAG_H;
    im.p.assign(static_cast<std::size_t>(SAG_W) * SAG_H, 0);
    const int b = lato ? 2 : 1;   // l'asse in verticale: z di fianco, y dall'alto
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (std::size_t k = 0; k + 2 < m.vertici.size(); k += 3)
        for (int a = 0; a < 3; ++a) lo[a] = std::min(lo[a], m.vertici[k + static_cast<std::size_t>(a)]), hi[a] = std::max(hi[a], m.vertici[k + static_cast<std::size_t>(a)]);
    const double sx = hi[0] - lo[0], sy = hi[b] - lo[b];
    const double s = std::min((SAG_W - 4) / std::max(sx, 0.1), (SAG_H - 4) / std::max(sy, 0.1));
    im.m_px = 1.0 / s;
    const double ox = (SAG_W - sx * s) / 2.0, oy = (SAG_H - sy * s) / 2.0;
    for (const auto& faccia : m.facce) {
        std::vector<std::array<double, 2>> v;
        for (const int i : faccia) {
            const std::size_t k = static_cast<std::size_t>(i) * 3;
            if (k + 2 >= m.vertici.size()) continue;
            v.push_back({ox + (m.vertici[k] - lo[0]) * s, oy + (hi[b] - m.vertici[k + static_cast<std::size_t>(b)]) * s});
        }
        riempi_poligono(im.p, SAG_W, SAG_H, v);
    }
    return im;
}

// --- in volo ---

std::string VoloProva::classe_inseguita() const {
    // la classe del pezzo sotto il punto agganciato, con la tabella del ФКП: ciò che la forma dice, non il nome della lista
    if (!oggetto_) return "UN OGGETTO";
    const Modello* m = nullptr;
    bool marcia = false;
    double meglio = 4.0;
    const auto guarda = [&](const std::vector<Istanza>& v, bool mezzi) {
        for (const Istanza& i : v)
            if (i.modello && std::hypot(i.x - oggetto_->x, i.y - oggetto_->y) < meglio) meglio = std::hypot(i.x - oggetto_->x, i.y - oggetto_->y), m = i.modello, marcia = mezzi;
    };
    if (difesa_) guarda(difesa_->istanze(), false);
    guarda(istanze_luoghi(), false);
    if (colonne_) guarda(colonne_->istanze(), true);
    if (!m) return "UN OGGETTO";
    return dati_fkp().classe(m->nome, m->categoria, marcia && oggetto_->mezzo >= 0).titolo;
}

void VoloProva::fasc_passo() {
    // i colpi partiti in questo passo: bombe e missili uno per uno, il cannone una volta per raffica (2 s). Le regole d'ingaggio del §5.5 si
    // registrano soltanto: niente cambia nel volo, nell'esito, nel voto o nella carriera
    const int nuove = bombe_lanciate_ - fasc_st_.armi_viste;   // due bombe nello stesso passo: due colpi
    const bool armi = nuove > 0, canna = cannone_.sparati() != fasc_st_.colpi_visti;
    fasc_st_.armi_viste = bombe_lanciate_, fasc_st_.colpi_visti = cannone_.sparati();
    if (!armi && !canna) return;
    const double t = tempo();
    if (!armi && t - fasc_st_.cannone_s < 2.0) {
        fasc_st_.cannone_s = t;
        return;
    }
    if (canna) fasc_st_.cannone_s = t;
    ColpoRoe c;
    c.t = t;
    if (armi) {
        const ArmaScelta a = arma_scelta();
        c.arma = a.v ? a.v->d.nome : std::string("bomba o missile");
    } else {
        c.arma = "cannone GSh-301";
    }
    c.gradino = gradino_.value_or(Gradino::guerra_fredda);
    bool dichiarato = false, tutti = false;
    for (const DichiarazioneFasc& d : fasc_st_.dichiarazioni)
        if (d.d == Dichiarazione::e_lui) dichiarato = true, tutti = tutti || (d.criteri_tutti > 0 && d.criteri_n == d.criteri_tutti);
    c.identificazione = identificazione_positiva(c.gradino, dichiarato, tutti, !fkp_.fotogrammi.empty(), c.perche);
    c.assistenza = nome_automatico() && identificazione_.stato == Identificazione::Stato::identificato;
    for (int k = 1; k < nuove; ++k) fasc_st_.colpi.push_back(c);
    fasc_st_.colpi.push_back(std::move(c));
}

void VoloProva::fasc_dichiara(Dichiarazione d) {
    const FascicoloBersaglio& f = fasc_;
    DichiarazioneFasc q;
    q.t = tempo();
    q.passo = passi_;
    q.d = d;
    q.criteri = fasc_st_.spunte;
    q.criteri_tutti = static_cast<int>(f.classe.criteri.size());
    for (int k = 0; k < q.criteri_tutti; ++k) q.criteri_n += (q.criteri >> k) & 1u;
    q.canale = canale_ == Canale::ir ? 2 : canale_ == Canale::bl ? 1 : 0;
    q.campo = torretta_.campo();
    q.fkp_prima = static_cast<int>(fkp_.fotogrammi.size());
    // che cosa si guardava: il pezzo agganciato, il punto della linea di mira sul terreno; senza la torretta, il punto del fascicolo
    const auto& s = aereo_.stato();
    std::optional<std::array<double, 3>> mira;
    if (torretta_fuori() && !sistemi_.torretta_guasta()) {
        if (oggetto_) mira = std::array<double, 3>{oggetto_->x, oggetto_->y, oggetto_->z};
        else if (punto_) mira = *punto_;
        else mira = punto_a_terra({posa_.x, posa_.y, posa_.z - 2.0}, corpo_a_mondo(posa_.prua, posa_.becc, posa_.rollio, verso_torretta(torretta_.az(), torretta_.el())));
    }
    q.mira = mira.has_value();
    q.x = mira ? (*mira)[0] : f.fx, q.y = mira ? (*mira)[1] : f.fy;
    const double qz = mira ? (*mira)[2] : terreno_.quota(q.x, q.y);
    q.distanza_m = std::sqrt((s.x - q.x) * (s.x - q.x) + (s.y - q.y) * (s.y - q.y) + (s.z - qz) * (s.z - qz));
    // la verità, che in volo non si dice: un'esca entro 60 m (STIMA, la finestra d'un punto), il bersaglio entro il suo raggio, altro
    q.cosa = CosaEra::altro;
    bool su_esca = std::any_of(esche_istanze_.begin(), esche_istanze_.end(), [&](const Istanza& i) { return std::hypot(i.x - q.x, i.y - q.y) < 60.0; });
    // 1.5.0: le esche fredde nella batteria (Occhio della Rhön): sono esche se il punto guardato è più vicino a una di loro che a un pezzo vero
    if (difesa_ && !su_esca) {
        double vera = 1e18, finta = 1e18;
        for (std::size_t k = 0; k < difesa_->istanze().size(); ++k) {
            const Istanza& i = difesa_->istanze()[k];
            (difesa_->esca_istanza(k) ? finta : vera) = std::min(difesa_->esca_istanza(k) ? finta : vera, std::hypot(i.x - q.x, i.y - q.y));
        }
        su_esca = finta < 60.0 && finta < vera;
    }
    if (su_esca) q.cosa = CosaEra::esca;
    else if (std::hypot(q.x - f.x, q.y - f.y) <= f.raggio_m) q.cosa = CosaEra::il_bersaglio;
    q.verita = giudica(d, q.cosa);
    // fin dove la fisica del nodo 105 lasciava leggere il pezzo guardato: il fotogramma che il ФКП farebbe adesso, senza immagine
    if (q.mira) {
        const FotogrammaFkp fk = fotogramma_fkp(ModoFkp::singolo, false);
        const OggettoFkp* meglio = nullptr;
        double dm = 80.0;
        for (const OggettoFkp& o : fk.oggetti)
            if (const double dd = std::hypot(o.x - q.x, o.y - q.y); dd < dm) dm = dd, meglio = &o;
        if (meglio) {
            q.lettura = meglio->lettura;
            const ClasseFkp* cl = nullptr;
            for (const ClasseFkp& c : dati_fkp().classi)
                if (c.nome == meglio->classe) cl = &c;
            q.letto = q.lettura == LetturaFkp::identificato ? maiuscole(meglio->nome) : q.lettura == LetturaFkp::riconosciuto && cl ? cl->titolo : q.lettura == LetturaFkp::rilevato ? std::string("UN OGGETTO") : std::string{};
        }
    }
    fasc_st_.dichiarazioni.push_back(q);
    // il registro dice che cosa si è dichiarato, non se era giusto
    annota("DICHIARATO: " + maiuscole(nome_dichiarazione(d)) + " · CRITERI " + std::to_string(q.criteri_n) + "/" + std::to_string(q.criteri_tutti) + (q.mira ? "" : " · SENZA MIRA"));
}

void VoloProva::fasc_tasto(int tasto) {
    StatoFasc& s = fasc_st_;
    if (!fasc_.c_e) return;
    // spostando il riferimento i tasti sono le quattro direzioni, come la carta
    if (s.sposta) {
        if (tasto == 5) s.sposta_x -= 6;
        if (tasto == 6) s.sposta_x += 6;
        if (tasto == 7) s.sposta_y -= 6;
        if (tasto == 8) s.sposta_y += 6;
        if (tasto == 9) s.sposta = false;
        return;
    }
    if (tasto == 5) {
        s.sotto = (s.sotto + 1) % FASC_SOTTOPAGINE;
        return;
    }
    if (s.sotto == FASC_FOTO) {
        if (tasto == 6) s.fonte = 1 - s.fonte;
        if (tasto == 7) s.ruota = (s.ruota + 15) % 360;
        if (tasto == 8) s.scala = (s.scala + 1) % 3;
        if (tasto == 9) s.sposta = true;
        return;
    }
    if (s.sotto == FASC_CRITERI) {
        const int n = static_cast<int>(fasc_.classe.criteri.size()), righe = n + 3;
        if (tasto == 6) s.riga = (s.riga + righe - 1) % righe;
        if (tasto == 7) s.riga = (s.riga + 1) % righe;
        if (tasto == 8) {
            if (s.riga < n) s.spunte ^= 1u << s.riga;
            else fasc_dichiara(static_cast<Dichiarazione>(s.riga - n));
        }
        if (tasto == 9) s.spunte = 0;
    }
}

void VoloProva::pagina_fasc() {
    Tela& t = pagina_tela_;
    const int C = blocco::HUD;
    const auto col = [C](int g) { return static_cast<std::uint8_t>(C + std::clamp(g, 0, 7)); };
    const auto scrivi = [&](int x, int y, const std::string& s, int g, Allinea al = Allinea::sinistra) { fosforo_.disegna(t, x, y, s, col(g), al); };
    t.riempi(col(0));
    const FascicoloBersaglio& f = fasc_;
    const StatoFasc& s = fasc_st_;
    static constexpr const char* NOMI[FASC_SOTTOPAGINE] = {"CARTA", "FOTO", "SCHEMA", "SAGOME", "CRITERI"};
    scrivi(2, 1, "FASC", 7);
    if (!f.c_e) {
        scrivi(64, 36, "NESSUN FASCICOLO", 5, Allinea::centro);
        scrivi(64, 48, "SENZA BERSAGLIO", 4, Allinea::centro);
        return;
    }
    scrivi(28, 1, NOMI[s.sotto], 6);
    t.linea_orizzontale(0, 127, 9, col(3));
    const auto fonte = [&](const std::string& g) -> const FonteFasc* {
        for (const FonteFasc& q : f.fonti)
            if (q.genere == g) return &q;
        return nullptr;
    };
    // il riferimento sulla pagina: ruotato, scalato e spostato a mano. `px`, `py`: un punto della pagina; dà il punto nel mondo, in metri dal
    // centro della foto (est, nord)
    const double base = AREA_H / f.classe.lato_m;   // punti della pagina per metro, a ×1
    const double zoom = base * static_cast<double>(1 << s.scala);
    const double ca = std::cos(s.ruota * G), sa = std::sin(s.ruota * G);
    const double cx = 64.0 + s.sposta_x, cy = AREA_Y + AREA_H / 2.0 + s.sposta_y;
    const auto al_mondo = [&](double px, double py, double& e, double& n) {
        const double u = (px - cx) / zoom, v = -(py - cy) / zoom;   // sulla pagina, nord in alto prima di ruotare
        e = ca * u + sa * v, n = -sa * u + ca * v;
    };
    const auto alla_pagina = [&](double e, double n, int& px, int& py) {
        const double u = ca * e - sa * n, v = sa * e + ca * n;
        px = static_cast<int>(std::lround(cx + u * zoom)), py = static_cast<int>(std::lround(cy - v * zoom));
    };
    t.imposta_ritaglio({0, AREA_Y, 128, AREA_H});
    switch (s.sotto) {
        case FASC_CARTA: {
            // la carta del bersaglio: suolo e curve, la rotta, la croce dove il fascicolo mette il bersaglio; a destra la carta e le coordinate,
            // sotto l'arrivo e la luce
            constexpr int LC = 66;   // il lato della carta sulla pagina
            const ImmagineFasc& c = f.carta;
            const double k = static_cast<double>(LC) / c.h;   // punti della pagina per cella
            for (int y = AREA_Y; y < AREA_Y + LC; ++y)
                for (int x = 0; x < LC; ++x) {
                    const int i = std::clamp(static_cast<int>(x / k), 0, c.w - 1), j = std::clamp(static_cast<int>((y - AREA_Y) / k), 0, c.h - 1);
                    const std::uint8_t v = c.a(i, j);
                    const Suolo su = static_cast<Suolo>(v & 7u);
                    int g = 0;
                    if (su == Suolo::acqua) g = 3;
                    else if ((su == Suolo::latifoglie || su == Suolo::conifere) && ((x + y) & 1)) g = 2;
                    else if ((su == Suolo::abitato || su == Suolo::industria) && BAYER4[y & 3][x & 3] < 8) g = 3;
                    if (v & 16u) g = 4;
                    else if ((v & 8u) && ((x + y) % 3 == 0)) g = std::max(g, 2);
                    t.pixel(x, y, col(g));
                }
            const auto sulla_carta = [&](double e, double n, int& px, int& py) {
                px = static_cast<int>(std::lround(LC / 2.0 + (e - f.fx) / c.m_px * k));
                py = static_cast<int>(std::lround(AREA_Y + LC / 2.0 - (n - f.fy) / c.m_px * k));
            };
            t.imposta_ritaglio({0, AREA_Y, LC, LC});
            for (std::size_t i = 0; i + 1 < f.rotta.size(); ++i) {
                int ax, ay, bx, by;
                sulla_carta(f.rotta[i][0], f.rotta[i][1], ax, ay);
                sulla_carta(f.rotta[i + 1][0], f.rotta[i + 1][1], bx, by);
                t.linea(ax, ay, bx, by, col(6));
            }
            const int mx = LC / 2, my = AREA_Y + LC / 2;
            t.linea(mx - 4, my, mx + 4, my, col(7));
            t.linea(mx, my - 4, mx, my + 4, col(7));
            t.cornice(mx - 2, my - 2, 5, 5, col(7));
            t.imposta_ritaglio({0, AREA_Y, 128, AREA_H});
            t.linea_verticale(LC, AREA_Y, AREA_Y + LC - 1, col(3));
            t.linea_orizzontale(0, 127, AREA_Y + LC, col(3));
            double lat = 0.0, lon = 0.0;
            terreno_.gradi(f.fx, f.fy, lat, lon);
            const FonteFasc* q = fonte("carta");
            scrivi(69, 13, "1:50000", 5);
            scrivi(69, 22, "ED " + std::to_string(q ? q->anno : 0), 4);
            scrivi(69, 33, "N" + gradi_primi(lat), 6);
            scrivi(69, 42, "E" + gradi_primi(lon), 6);
            scrivi(69, 53, "LATO 8 KM", 3);
            scrivi(69, 62, "LUNA " + (f.luna_el > 0.0 ? numero(f.luna_el, 0) + "°" : std::string("GIÙ")), 4);
            const int ore = static_cast<int>(std::floor(f.arrivo_ora)) % 24, minuti = static_cast<int>(std::fmod(f.arrivo_ora * 60.0, 60.0));
            scrivi(2, 81, "ARR " + std::to_string(ore) + ":" + (minuti < 10 ? "0" : "") + std::to_string(minuti) + " SOLE " + (f.sole_el > 0.0 ? numero(f.sole_el, 0) + "°" : std::string("GIÙ")), 5);
            break;
        }
        case FASC_FOTO: {
            const FonteFasc* q = fonte(s.fonte == 0 ? "satellite" : "agente");
            if (s.fonte == 0) {
                // la stampa del satellite, 16 grigi sugli 8 del fosforo col retino
                const ImmagineFasc& im = f.satellite;
                for (int y = AREA_Y; y < AREA_Y + AREA_H; ++y)
                    for (int x = 0; x < 128; ++x) {
                        double e = 0.0, n = 0.0;
                        al_mondo(x + 0.5, y + 0.5, e, n);
                        const double ui = e / im.m_px + im.w / 2.0, uj = -n / im.m_px + im.h / 2.0;
                        const int i = static_cast<int>(std::floor(ui)), j = static_cast<int>(std::floor(uj));
                        if (i < 0 || j < 0 || i >= im.w || j >= im.h) continue;
                        // 1.5.1: la foto fitta si riduce facendo la media dei punti sotto quello della pagina (da ×4 è uno solo)
                        const double mezzo = 0.5 / (zoom * im.m_px);
                        const double grigio = im.fine && mezzo > 0.75 ? im.media(ui - mezzo, uj - mezzo, ui + mezzo, uj + mezzo) : im.a(i, j);
                        const double v = std::clamp((grigio - im.lo) * 7.0 / (im.hi - im.lo), 0.0, 7.0);
                        int g = static_cast<int>(v);
                        if ((v - g) * 16.0 > BAYER4[y & 3][x & 3]) ++g;
                        t.pixel(x, y, col(g));
                    }
            } else {
                // lo schizzo d'agente: i pezzi a matita, uno per segno, coi loro errori (spostato o contato male); niente di ciò che il fascicolo non ha
                for (int k = 0; k < static_cast<int>(f.elementi.size()); ++k) {
                    const ElementoFasc& e = f.elementi[static_cast<std::size_t>(k)];
                    if (!e.segnato) continue;
                    double dx = 0.0, dy = 0.0;
                    int quanti = e.quanti;
                    if (k == f.errori.schizzo) dx = f.errori.schizzo_dx, dy = f.errori.schizzo_dy, quanti = std::max(1, e.quanti + f.errori.schizzo_quanti);
                    for (int p = 0; p < quanti; ++p) {
                        const auto& pt = e.punti[static_cast<std::size_t>(std::min(p, static_cast<int>(e.punti.size()) - 1))];
                        const double ex = pt[0] + dx + (p >= static_cast<int>(e.punti.size()) ? 8.0 * (p - static_cast<int>(e.punti.size()) + 1) : 0.0), ny = pt[1] + dy;
                        int px, py;
                        alla_pagina(ex, ny, px, py);
                        const int r = std::clamp(static_cast<int>(std::max(e.lung, e.larg) * zoom / 2.0), 1, 6);
                        t.cornice(px - r, py - r, 2 * r + 1, 2 * r + 1, col(k == 0 ? 7 : 5));
                    }
                    int px, py;
                    alla_pagina(e.punti.front()[0] + dx, e.punti.front()[1] + dy, px, py);
                    if (k < 6) scrivi(px + 4, py - 3, std::to_string(k + 1), 6);
                }
            }
            // la freccia del nord, ruotata col riferimento
            {
                const int nx = 120 - static_cast<int>(std::lround(sa * 7.0)), ny = AREA_Y + 9 - static_cast<int>(std::lround(ca * 7.0));
                t.linea(120, AREA_Y + 9, nx, ny, col(7));
                scrivi(nx, ny - 8, "N", 7, Allinea::centro);
            }
            t.togli_ritaglio();
            t.rettangolo_pieno(60, 0, 68, 9, col(0));
            if (q) scrivi(126, 1, s.fonte == 0 ? "SAT " + numero(q->eta_giorni, 0) + "G " + numero(q->qualita_m, 1) + "M" : "AGENTE " + numero(q->eta_giorni, 0) + "G", 5, Allinea::destra);
            if (s.ruota != 0 || s.scala != 0) scrivi(2, 81, std::to_string(s.ruota) + "° X" + std::to_string(1 << s.scala), 4);
            if (s.sposta) scrivi(126, 81, "SPOSTA", 7, Allinea::destra);
            break;
        }
        case FASC_SCHEMA: {
            scrivi(2, 12, corta(maiuscole(f.nome()), 21), 7);
            int y = 22, n = 0;
            for (const ElementoFasc& e : f.elementi) {
                if (!e.segnato) continue;
                if (y > 63) {
                    ++n;
                    continue;
                }
                scrivi(2, y, std::to_string(e.quanti), 6);
                scrivi(16, y, corta(maiuscole(e.nome), 12), e.difesa ? 7 : 5);
                scrivi(126, y, numero(e.lung, 0) + "×" + numero(e.larg, 0), 4, Allinea::destra);
                y += 9;
            }
            if (n > 0) scrivi(2, 72, "E ALTRE " + std::to_string(n) + " VOCI", 4);
            scrivi(2, 81, "CONTA: " + corta(maiuscole(f.classe.conta), 14), 6);
            break;
        }
        case FASC_SAGOME: {
            const auto disegna = [&](const ImmagineFasc& im, int x0, int y0, int g) {
                if (im.vuota()) return;
                for (int y = 0; y < im.h; ++y)
                    for (int x = 0; x < im.w; ++x)
                        if (im.a(x, y)) t.pixel(x0 + x, y0 + y, col(g));
            };
            scrivi(2, 12, "TIPO", 5);
            disegna(f.sagoma_alto, 2, 21, 6);
            disegna(f.sagoma_lato, 2, 54, 6);
            scrivi(68, 12, "ESCA NOTA", 5);
            disegna(f.esca_alto, 68, 21, 3);
            scrivi(68, 54, std::to_string(f.classe.esche_note.size()) + " NOTE", 4);
            scrivi(68, 63, "DI ESCHE", 4);
            scrivi(2, 81, corta(maiuscole(f.classe.scala[2]), 21), 6);
            break;
        }
        case FASC_CRITERI: {
            const int n = static_cast<int>(f.classe.criteri.size());
            static constexpr const char* DICH[3] = {"DICHIARO: È LUI", "DICHIARO: ESCA", "DICHIARO: NON È LUI"};
            int y = 12;
            for (int k = 0; k < n + 3; ++k) {
                const bool scelta = k == s.riga;
                if (scelta) t.rettangolo_pieno(0, y - 1, 128, 9, col(5));
                const int g = scelta ? 0 : 6;
                if (k < n) {
                    t.cornice(2, y + 1, 5, 5, col(g));
                    if ((s.spunte >> k) & 1u) t.rettangolo_pieno(3, y + 2, 3, 3, col(g));
                    scrivi(10, y, corta(f.classe.criteri[static_cast<std::size_t>(k)].corto, 19), g);
                } else {
                    if (k == n) t.linea_orizzontale(2, 125, y - 2, col(3));
                    scrivi(2, y, DICH[k - n], scelta ? 0 : 7);
                }
                y += 10;
            }
            if (!s.dichiarazioni.empty()) {
                const DichiarazioneFasc& d = s.dichiarazioni.back();
                scrivi(2, 81, "D" + std::to_string(s.dichiarazioni.size()) + " " + orologio(d.t).substr(0, 5) + " " + maiuscole(nome_dichiarazione(d.d)) + " " + std::to_string(d.criteri_n) + "/" + std::to_string(d.criteri_tutti), 5);
            }
            break;
        }
        default: break;
    }
    t.togli_ritaglio();
}

}  // namespace prizrak
