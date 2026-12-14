// Armi e reazione NATO (nodo 82, regola nato_082): lo schema d'ingaggio, i dati, i reparti a terra coi loro sensi. Le armi in volo e i caccia
// stanno in nato_armi.cpp. Vedi nato.hpp.

#include "conflitto.hpp"
#include "nato.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {

constexpr double G = std::numbers::pi / 180.0;
constexpr double RETE_FAAR_M = 15000.0;   // le squadre entro tanto dal FAAR sono sulla sua rete d'allarme (EWBN): STIMA

[[noreturn]] void errore(const std::string& p, const std::string& cosa) { throw std::runtime_error(p + ": " + cosa); }

toml::table leggi(const std::string& p) {
    try {
        return toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
}

std::array<double, 2> coppia(const toml::node_view<const toml::node>& n, std::array<double, 2> se_manca, const std::string& p, const std::string& k) {
    if (!n) return se_manca;
    const auto* a = n.as_array();
    if (!a || a->size() != 2) errore(p, "«" + k + "» vuole due numeri: minimo e massimo");
    const std::array<double, 2> r{(*a)[0].value_or(0.0), (*a)[1].value_or(0.0)};
    if (r[0] < 0.0 || r[1] < r[0]) errore(p, "«" + k + "»: minimo e massimo non negativi, in ordine");
    return r;
}

CategoriaNato categoria_da(const std::string& s, const std::string& p) {
    if (s == "sam") return CategoriaNato::sam;
    if (s == "shorad") return CategoriaNato::shorad;
    if (s == "caccia") return CategoriaNato::caccia;
    if (s == "leggere") return CategoriaNato::leggere;
    errore(p, "«categoria» = «" + s + "»: sam, shorad, caccia, leggere");
}

}  // namespace

// 0..1 da tre interi: lo stesso mescolamento degli altri moduli
double uniforme_nato(std::uint64_t seme, std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = seme ^ (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    z ^= z >> 31;
    return static_cast<double>(z >> 11) * 0x1.0p-53;
}

const char* nome_livello(LivelloNato l) { return l == LivelloNato::pace ? "pace" : l == LivelloNato::allerta ? "allerta" : "guerra"; }
const char* nome_stato_armi(StatoArmi s) { return s == StatoArmi::hold ? "WEAPONS HOLD" : s == StatoArmi::tight ? "WEAPONS TIGHT" : "WEAPONS FREE"; }
const char* nome_categoria(CategoriaNato c) {
    return c == CategoriaNato::sam ? "SAM" : c == CategoriaNato::shorad ? "corto raggio" : c == CategoriaNato::caccia ? "caccia" : "armi di reparto";
}
const char* nome_fase(FasePezzo f) {
    static const char* N[] = {"riposo", "allarmato", "scoperto", "insegue", "fuoco", "ricarica"};
    return N[static_cast<int>(f)];
}

// --- lo schema ---

void SchemaNato::imposta(const DatiSchema& d, LivelloNato l, std::uint64_t seme) {
    *this = {};
    d_ = d, livello_ = l, seme_ = seme;
    if (l == LivelloNato::guerra) t_tight_ = t_free_ = -1e18;   // già FREE
}

// 0.92: la qualità sposta soltanto la posizione u dentro la forbice (ForbiceQualita::sposta); di linea u resta quella, e il valore è quello di prima
double SchemaNato::tra(const std::array<double, 2>& r, std::uint64_t k) const { return r[0] + (r[1] - r[0]) * ritardi_q_.sposta(uniforme_nato(seme_, 0x82A0ull, k)); }

void SchemaNato::attacco(double t, double x, double y) {
    attacchi_.push_back({t, x, y});
    if (t_attacco_ >= 0.0) return;
    t_attacco_ = t;
    if (livello_ == LivelloNato::pace) t_tight_ = t + tra(d_.altri_tight_pace, 1);
    if (livello_ == LivelloNato::allerta) {
        t_tight_ = t + tra(d_.altri_tight_allerta, 1);
        t_free_ = t + tra(d_.allentamento, 2);
    }
}

void SchemaNato::attacco_a_caccia(double, int id) {
    if (std::find(caccia_attaccati_.begin(), caccia_attaccati_.end(), id) == caccia_attaccati_.end()) caccia_attaccati_.push_back(id);
}

void SchemaNato::identificato_a_vista(double t) {
    if (t_identificato_ < 0.0) t_identificato_ = t;
}

bool SchemaNato::attaccato(double t, double x, double y) const {
    for (const auto& a : attacchi_)
        if (a[0] <= t && std::hypot(a[1] - x, a[2] - y) <= d_.autodifesa_m) return true;
    return false;
}

bool SchemaNato::caccia_attaccato(int id) const { return std::find(caccia_attaccati_.begin(), caccia_attaccati_.end(), id) != caccia_attaccati_.end(); }

double SchemaNato::t_allarme_shorad() const { return tra(livello_ == LivelloNato::guerra ? d_.allarme_shorad_guerra : d_.allarme_shorad_allerta, 3); }

StatoArmi SchemaNato::stato(CategoriaNato c, double t) const {
    if (c == CategoriaNato::leggere) return StatoArmi::hold;   // le armi di reparto: mai, salvo l'autodifesa
    switch (livello_) {
        case LivelloNato::guerra: return StatoArmi::free;
        case LivelloNato::allerta:
            if (c == CategoriaNato::caccia) return StatoArmi::tight;
            return t >= t_free_ ? StatoArmi::free : StatoArmi::tight;
        case LivelloNato::pace:
        default:
            // in pace i SAM stanno in HOLD e inseguono; dopo un attacco gli altri siti passano a TIGHT col ritardo. I caccia e il corto raggio no
            if (c == CategoriaNato::sam && t >= t_tight_) return StatoArmi::tight;
            return StatoArmi::hold;
    }
}

bool SchemaNato::in_zona(double x, double y) const { return con_zona() && dentro_zona(zona_, x, y); }

Permesso SchemaNato::puo_sparare(CategoriaNato c, double t, double x, double y, bool a_vista, int id_caccia, const std::array<double, 2>* bersaglio) const {
    Permesso p;
    p.stato = stato(c, t);
    // «the right of self-defense is never denied» (FM 44-3): chi è attaccato risponde subito, in ogni stato
    if (c == CategoriaNato::caccia ? caccia_attaccato(id_caccia) : attaccato(t, x, y)) {
        p.si = true;
        p.perche = c == CategoriaNato::caccia ? "autodifesa: gli hanno sparato" : "autodifesa: il reparto è stato attaccato";
        return p;
    }
    if (c == CategoriaNato::leggere) {
        p.perche = "armi di reparto: solo se attaccati";
        return p;
    }
    // 0.93 (regola zona_093): la guerra limitata con la zona. Dentro, le regole di guerra del 30 §8.2 (colonna «guerra»); fuori, quelle
    // dell'allerta, con tutti svegli. Decide dove sta il bersaglio: la zona è uno spazio aereo, come la MEZ del dossier
    if (bersaglio && con_zona()) {
        if (dentro_zona(zona_, (*bersaglio)[0], (*bersaglio)[1])) {
            p.si = true, p.stato = StatoArmi::free;
            p.perche = c == CategoriaNato::caccia ? "guerra nella zona delle operazioni: non risponde al Mode 4" : "guerra nella zona delle operazioni: WEAPONS FREE, non è identificato come amico";
            return p;
        }
        Permesso f = puo_sparare(c, t, x, y, a_vista, id_caccia, nullptr);
        f.perche = "fuori dalla zona, allerta: " + f.perche;
        return f;
    }
    const bool ha_attaccato = t_attacco_ >= 0.0 && t >= t_tight_;
    const bool identificato = t_identificato_ >= 0.0;
    switch (p.stato) {
        case StatoArmi::free:
            p.si = true;
            p.perche = c == CategoriaNato::caccia ? "guerra: non risponde al Mode 4" : "WEAPONS FREE: non è identificato come amico";
            return p;
        case StatoArmi::tight:
            if (c == CategoriaNato::caccia) {
                // allerta: solo a vista, su un aereo identificato del Patto, con l'autorizzazione del SOC
                if (!a_vista || !identificato) p.perche = "allerta: fuoco solo a vista su un aereo identificato";
                else if (t < t_identificato_ + tra(d_.autorizza_caccia_allerta, 4)) p.perche = "allerta: identificato, aspetta l'autorizzazione del SOC";
                else p.si = true, p.perche = "allerta: identificato a vista come del Patto, autorizzato dal SOC";
                return p;
            }
            if (!ha_attaccato && !(livello_ == LivelloNato::allerta && identificato)) {
                p.perche = "WEAPONS TIGHT: non identificato come ostile: lo si segue e non si spara";
                return p;
            }
            if (c == CategoriaNato::shorad && !a_vista) {
                p.perche = "WEAPONS TIGHT: i criteri d'ostilità sono visivi, e non lo vede";
                return p;
            }
            p.si = true;
            p.perche = ha_attaccato ? "WEAPONS TIGHT: ostile, ha attaccato forze amiche" : "WEAPONS TIGHT: identificato come del Patto da un caccia";
            return p;
        case StatoArmi::hold:
        default:
            p.perche = c == CategoriaNato::caccia ? "pace: identifica e scorta, il fuoco non è autorizzato" : "WEAPONS HOLD: in pace si insegue e non si spara";
            return p;
    }
}

// --- i dati ---

DatiCannoneNato DatiCannoneNato::carica(const std::string& p) {
    const toml::table t = leggi(p);
    if (t["tipo"].value_or(std::string{}) != "cannone") errore(p, "non è un cannone");
    DatiCannoneNato c;
    c.id = std::filesystem::path(p).stem().string();
    c.nome = t["nome"].value_or(c.id);
    c.proietto = t["proietto"].value_or(std::string{});
    c.cadenza_colpi_min = t["raffica"]["cadenza_colpi_min"].value_or(c.cadenza_colpi_min);
    c.raffica = static_cast<int>(t["raffica"]["raffica_colpi"].value_or(20));
    c.avvio_s = t["raffica"]["avvio_s"].value_or(0.0);
    c.fra_raffiche_s = t["raffica"]["fra_raffiche_s"].value_or(c.fra_raffiche_s);
    c.colpi = static_cast<int>(t["dotazione"]["colpi"].value_or(100));
    c.riserva = static_cast<int>(t["dotazione"]["riserva"].value_or(0));
    c.ricarica_s = t["dotazione"]["ricarica_s"].value_or(c.ricarica_s);
    c.dispersione_mrad = t["dispersione"]["cerchio_80_mrad"].value_or(c.dispersione_mrad);
    c.portata_utile_m = t["tiro"]["portata_utile_m"].value_or(c.portata_utile_m);
    c.canne = static_cast<int>(t["tiro"]["canne"].value_or(1));
    if (const auto* n = t["nuvola"].as_table()) {
        c.nuvola = true;
        c.p_passaggio = (*n)["p_colpo_passaggio"].value_or(0.0);
        c.v_rif = (*n)["velocita_rif_m_s"].value_or(c.v_rif);
        c.d_rif = (*n)["distanza_rif_m"].value_or(c.d_rif);
        c.massa_palla = (*n)["massa_palla_kg"].value_or(c.massa_palla);
        c.v0_palla = (*n)["v0_m_s"].value_or(c.v0_palla);
    }
    if (!(c.cadenza_colpi_min > 0.0) || c.raffica < 1 || c.colpi < 0 || c.canne < 1 || !(c.portata_utile_m > 0.0)) errore(p, "cadenza, raffica, colpi, canne e portata utile positivi");
    if (!c.nuvola && c.proietto.empty()) errore(p, "un cannone vuole il «proietto»");
    if (c.nuvola && (c.p_passaggio < 0.0 || c.p_passaggio > 1.0)) errore(p, "[nuvola]: p_colpo_passaggio fra 0 e 1");
    return c;
}

const DatiSistema* DatiNato::sistema(const std::string& id) const {
    for (const auto& s : sistemi)
        if (s.id == id) return &s;
    return nullptr;
}

const DatiCaricoCaccia* DatiNato::carico(const std::string& tipo, const std::string& sito) const {
    const DatiCaricoCaccia* generico = nullptr;
    for (const auto& c : carichi) {
        if (c.tipo != tipo) continue;
        if (!c.sito.empty() && c.sito == sito) return &c;
        if (c.sito.empty()) generico = &c;
    }
    return generico;
}

const DatiMissileAA* DatiNato::cercatore(const std::string& arma) const {
    for (const auto& c : cercatori)
        if (c.arma == arma) return &c.m;
    return nullptr;
}

DatiNato DatiNato::carica(const std::string& p, const Terreno& terreno) {
    const toml::table t = leggi(p);
    DatiNato d;
    if (const auto* s = t["schema"].as_table()) {
        const toml::node_view<const toml::node> v(*s);
        DatiSchema& q = d.schema;
        q.altri_tight_pace = coppia(v["altri_tight_pace_s"], q.altri_tight_pace, p, "schema.altri_tight_pace_s");
        q.altri_tight_allerta = coppia(v["altri_tight_allerta_s"], q.altri_tight_allerta, p, "schema.altri_tight_allerta_s");
        q.allentamento = coppia(v["allentamento_s"], q.allentamento, p, "schema.allentamento_s");
        q.allarme_shorad_allerta = coppia(v["allarme_shorad_allerta_s"], q.allarme_shorad_allerta, p, "schema.allarme_shorad_allerta_s");
        q.allarme_shorad_guerra = coppia(v["allarme_shorad_guerra_s"], q.allarme_shorad_guerra, p, "schema.allarme_shorad_guerra_s");
        q.autorizza_caccia_allerta = coppia(v["autorizza_caccia_allerta_s"], q.autorizza_caccia_allerta, p, "schema.autorizza_caccia_allerta_s");
        q.autodifesa_m = v["autodifesa_m"].value_or(q.autodifesa_m);
        q.errore_griglia_m = v["errore_griglia_m"].value_or(q.errore_griglia_m);
        q.tensione_allerta = v["tensione_allerta"].value_or(q.tensione_allerta);
        q.radar_spento_dopo_s = v["radar_spento_dopo_s"].value_or(q.radar_spento_dopo_s);
        q.radar_spento_per_s = v["radar_spento_per_s"].value_or(q.radar_spento_per_s);
        q.radar_spento_entro_m = v["radar_spento_entro_m"].value_or(q.radar_spento_entro_m);
    }
    if (const auto* o = t["occhi"].as_table()) {
        d.vista_beta = (*o)["beta"].value_or(d.vista_beta);
        d.vista_frontale_m2 = (*o)["frontale_m2"].value_or(d.vista_frontale_m2);
        d.vista_pianta_m2 = (*o)["pianta_m2"].value_or(d.vista_pianta_m2);
        d.vista_postbruciatore_m2 = (*o)["postbruciatore_m2"].value_or(d.vista_postbruciatore_m2);
        d.vista_tiene_s = (*o)["tiene_s"].value_or(d.vista_tiene_s);
    }
    if (const auto* c = t["caccia"].as_table()) {
        d.rwr_reazione_s = (*c)["rwr_reazione_s"].value_or(d.rwr_reazione_s);
        d.evasione_g = (*c)["evasione_g"].value_or(d.evasione_g);
        d.evasione_s = (*c)["evasione_s"].value_or(d.evasione_s);
        d.missile_visto_m = (*c)["missile_visto_m"].value_or(d.missile_visto_m);
        d.missile_visto_notte_m = (*c)["missile_visto_notte_m"].value_or(d.missile_visto_notte_m);
    }
    if (const auto* c = t["varie"].as_table()) {
        d.classe_ir_prizrak = (*c)["classe_ir_prizrak"].value_or(d.classe_ir_prizrak);
        d.calibro_leggero_m = (*c)["calibro_leggero_m"].value_or(d.calibro_leggero_m);
        d.eco_vicina_m = (*c)["eco_vicina_m"].value_or(d.eco_vicina_m);
        d.p_eco_sbagliata = (*c)["p_eco_sbagliata"].value_or(d.p_eco_sbagliata);
        d.radar_faar = (*c)["radar_faar"].value_or(std::string{});
    }
    if (const auto* lista = t["sistema"].as_array())
        for (const auto& n : *lista) {
            const auto* q = n.as_table();
            if (!q) continue;
            const toml::node_view<const toml::node> v(*q);
            DatiSistema s;
            s.id = v["id"].value_or(std::string{});
            if (s.id.empty()) errore(p, "un [[sistema]] vuole l'«id»");
            s.nome = v["nome"].value_or(s.id);
            s.categoria = categoria_da(v["categoria"].value_or(std::string{"shorad"}), p);
            s.arma = v["arma"].value_or(std::string{});
            s.cannone = v["cannone"].value_or(false);
            s.senso = v["senso"].value_or(std::string{"occhi"});
            s.puntamento = v["puntamento"].value_or(std::string{"ottico"});
            if (s.senso != "radar" && s.senso != "faar" && s.senso != "occhi") errore(p, s.id + ": «senso» = radar, faar, occhi");
            if (s.puntamento != "radar" && s.puntamento != "ottico" && s.puntamento != "flir" && s.puntamento != "cercatore") errore(p, s.id + ": «puntamento» = radar, ottico, flir, cercatore");
            s.radar_ricerca = v["radar_ricerca"].value_or(std::string{});
            s.radar_tiro = v["radar_tiro"].value_or(std::string{});
            s.modello = v["modello"].value_or(std::string{});
            s.reazione_s = coppia(v["reazione_s"], s.reazione_s, p, s.id + ".reazione_s");
            s.tra_colpi_s = v["tra_colpi_s"].value_or(s.tra_colpi_s);
            s.pronti = static_cast<int>(v["pronti"].value_or(4));
            s.riserva = static_cast<int>(v["riserva"].value_or(0));
            s.ricarica_s = v["ricarica_s"].value_or(s.ricarica_s);
            s.in_volo_max = static_cast<int>(v["in_volo_max"].value_or(1));
            s.identifica_m = v["identifica_m"].value_or(s.identifica_m);
            s.di_notte = v["di_notte"].value_or(true);
            s.luce_min_lux = v["luce_min_lux"].value_or(0.0);
            s.con_nubi = v["con_nubi"].value_or(true);
            s.errore_mira_mrad = v["errore_mira_mrad"].value_or(s.errore_mira_mrad);
            s.settore_deg = v["settore_deg"].value_or(360.0);
            s.v_bersaglio_max = v["v_bersaglio_max_m_s"].value_or(1e9);
            s.el_lancio_min_deg = v["el_lancio_min_deg"].value_or(10.0);
            s.ottica_di_riserva = v["ottica_di_riserva"].value_or(false);
            s.iff = v["iff"].value_or(std::string{"nessuno"});
            s.p_fuoco_giorno = v["p_fuoco_giorno"].value_or(-1.0);
            s.p_fuoco_notte = v["p_fuoco_notte"].value_or(-1.0);
            if (s.iff != "nessuno" && s.iff != "kremniy" && s.iff != "parol" && s.iff != "entrambi") errore(p, s.id + ": «iff» = kremniy, parol, entrambi, nessuno");
            if (s.arma.empty()) errore(p, s.id + ": manca l'«arma»");
            if (s.senso == "radar" && s.radar_ricerca.empty()) errore(p, s.id + ": il senso «radar» vuole «radar_ricerca»");
            if (s.puntamento == "radar" && s.radar_tiro.empty()) errore(p, s.id + ": il puntamento «radar» vuole «radar_tiro»");
            d.sistemi.push_back(std::move(s));
        }
    if (const auto* lista = t["reparto"].as_array())
        for (const auto& n : *lista) {
            const auto* q = n.as_table();
            if (!q) continue;
            const toml::node_view<const toml::node> v(*q);
            DatiReparto r;
            r.nome = v["nome"].value_or(std::string{"reparto"});
            r.sistema = v["sistema"].value_or(std::string{});
            r.posto = v["posto"].value_or(std::string{});
            if (!d.sistema(r.sistema)) errore(p, r.nome + ": il sistema «" + r.sistema + "» non c'è");
            terreno.metri(v["lat"].value_or(0.0), v["lon"].value_or(0.0), r.x, r.y);
            r.prua = v["prua"].value_or(45.0);
            r.pezzi = static_cast<int>(v["pezzi"].value_or(1));
            r.intervallo_m = v["intervallo_m"].value_or(r.intervallo_m);
            r.faar = v["faar"].value_or(false);
            r.pronta_in_pace = v["pronta_in_pace"].value_or(true);
            r.nazione = v["nazione"].value_or(std::string{});
            r.iff = v["iff"].value_or(std::string{});
            r.solo_guerra = v["solo_guerra"].value_or(false);
            d.reparti.push_back(std::move(r));
        }
    if (const auto* lista = t["cercatore"].as_array())
        for (const auto& n : *lista) {
            const auto* q = n.as_table();
            if (!q) continue;
            const toml::node_view<const toml::node> v(*q);
            DatiCercatoreNato c;
            c.arma = v["arma"].value_or(std::string{});
            c.m.id = c.arma;
            c.m.portata_coda_km = v["portata_coda_km"].value_or(10.0);
            c.m.campo_deg = v["campo_deg"].value_or(2.0);
            c.m.giroscopio_deg = v["giroscopio_deg"].value_or(40.0);
            c.m.aggancio_s = v["aggancio_s"].value_or(0.5);
            c.m.sole_deg = v["sole_deg"].value_or(5.0);
            c.m.fondo_terra = v["fondo_terra"].value_or(2.0);
            if (c.arma.empty() || !(c.m.portata_coda_km > 0.0)) errore(p, "un [[cercatore]] vuole «arma» e «portata_coda_km»");
            d.cercatori.push_back(std::move(c));
        }
    if (const auto* lista = t["carico"].as_array())
        for (const auto& n : *lista) {
            const auto* q = n.as_table();
            if (!q) continue;
            const toml::node_view<const toml::node> v(*q);
            DatiCaricoCaccia c;
            c.tipo = v["tipo"].value_or(std::string{});
            c.sito = v["sito"].value_or(std::string{});
            c.sar = v["sar"].value_or(std::string{});
            c.ir = v["ir"].value_or(std::string{});
            c.cannone = v["cannone"].value_or(std::string{});
            c.n_sar = static_cast<int>(v["n_sar"].value_or(0));
            c.n_ir = static_cast<int>(v["n_ir"].value_or(0));
            c.colpi = static_cast<int>(v["colpi"].value_or(0));
            if (c.tipo.empty()) errore(p, "un [[carico]] vuole il «tipo»");
            d.carichi.push_back(std::move(c));
        }
    return d;
}

// --- i reparti ---

ArmiNato::ArmiNato(const std::string& dati, const Terreno& terreno, std::uint64_t seme, LivelloNato livello, const Sagome* sagome, const FirmeIR* firme, const DatiIrst* irst,
                   const std::string& scenario, const SchieramentoNato* schieramento)
    : terreno_(terreno), seme_(seme), radice_(dati), sagome_(sagome), firme_(firme), irst_(irst) {
    const std::string file = dati + "/scenari/" + scenario;
    dati_ = DatiNato::carica(file, terreno);
    schema_.imposta(dati_.schema, livello, seme);
    // le armi: ogni missile e ogni cannone nominato da un sistema o da un carico
    const auto carica_arma = [&](const std::string& id) {
        if (id.empty() || armi_.count(id) || cannoni_.count(id)) return;
        const std::string f = dati + "/armi/" + id + ".toml";
        if (file_di_cannone(f)) {
            DatiCannoneNato c = DatiCannoneNato::carica(f);
            if (!c.nuvola && !armi_.count(c.proietto)) armi_[c.proietto] = std::make_unique<DatiArma>(DatiArma::carica(dati + "/armi/" + c.proietto + ".toml"));
            cannoni_[id] = std::move(c);
        } else {
            armi_[id] = std::make_unique<DatiArma>(DatiArma::carica(f));
        }
    };
    for (const auto& s : dati_.sistemi) carica_arma(s.arma);
    for (const auto& c : dati_.carichi) carica_arma(c.sar), carica_arma(c.ir), carica_arma(c.cannone);
    for (const auto& s : dati_.sistemi) {
        if (s.cannone != (cannoni_.count(s.arma) > 0)) errore(file, s.id + ": «cannone» non corrisponde al file dell'arma");
        if (!s.cannone && armi_.at(s.arma)->guida == TipoGuida::ir && !dati_.cercatore(s.arma)) errore(file, s.id + ": manca il [[cercatore]] di «" + s.arma + "»");
    }
    for (const auto& c : dati_.carichi)
        if (!c.ir.empty() && !dati_.cercatore(c.ir)) errore(file, "carico " + c.tipo + ": manca il [[cercatore]] di «" + c.ir + "»");
    for (auto& [id, c] : cannoni_)
        if (!c.nuvola) tipo_proietto_[id] = proietti_.tipo(armi_.at(c.proietto).get());
    // i pezzi: in riga attraverso la prua del reparto
    for (std::size_t r = 0; r < dati_.reparti.size(); ++r) metti_reparto(r, livello, schieramento);
}

void ArmiNato::metti_reparto(std::size_t r, LivelloNato livello, const SchieramentoNato* schieramento) {
    const DatiReparto& rep = dati_.reparti[r];
    const DatiSistema& s = *dati_.sistema(rep.sistema);
    // in pace il corto raggio è in caserma, e dei SAM è pronta una batteria per battaglione (30 §8.2)
    // 0.97: dopo che ci hanno scoperti, in pace, anche le batterie non pronte si mettono in posizione (schieramento->tutte_pronte)
    const bool pronta = rep.pronta_in_pace || (schieramento && schieramento->tutte_pronte);
    const bool in_caserma = (livello == LivelloNato::pace && (s.categoria != CategoriaNato::sam || !pronta)) || (rep.solo_guerra && livello != LivelloNato::guerra);
    // 0.97: il reparto si è spostato (la dispersione in crisi): tutto il reparto, col suo radar d'allarme
    double rx = rep.x, ry = rep.y;
    if (schieramento)
        if (const auto it = schieramento->spostati.find(rep.nome); it != schieramento->spostati.end()) rx += it->second[0], ry += it->second[1];
    for (int i = 0; i < rep.pezzi; ++i) {
        const double lato = (i - 0.5 * (rep.pezzi - 1)) * rep.intervallo_m;
        nuovo_pezzo(s, rx + std::cos(rep.prua * G) * lato, ry - std::sin(rep.prua * G) * lato, rep.prua, rep.nome + (rep.pezzi > 1 ? " " + std::to_string(i + 1) : std::string()),
                    static_cast<int>(r), in_caserma ? StatoPezzo::in_caserma : StatoPezzo::in_posizione);
        pezzi_.back().nazione = rep.nazione;
        if (!rep.iff.empty()) pezzi_.back().iff = rep.iff;
    }
    if (rep.faar && !dati_.radar_faar.empty()) {
        faar_.push_back(std::make_unique<Radar>(DatiRadar::carica(radar_file(dati_.radar_faar)), 8900 + static_cast<int>(r), rx, ry, terreno_.quota(rx, ry)));
        faar_reparto_.push_back(static_cast<int>(r));
        faar_t_traccia_.push_back(-1.0);
        if (livello == LivelloNato::pace) faar_.back()->accendi(false);
    }
}

void ArmiNato::aggiungi_reparto(const DatiReparto& rep, LivelloNato livello) {
    if (!dati_.sistema(rep.sistema)) throw std::runtime_error("nato: il reparto «" + rep.nome + "» ha un sistema che non c'è: «" + rep.sistema + "»");
    dati_.reparti.push_back(rep);
    metti_reparto(dati_.reparti.size() - 1, livello, nullptr);
}

int ArmiNato::aggiungi_pezzo(const std::string& sistema, double x, double y, const std::string& nome, double prua) {
    const DatiSistema* s = dati_.sistema(sistema);
    if (!s) throw std::runtime_error("nato: il sistema «" + sistema + "» non c'è");
    return nuovo_pezzo(*s, x, y, prua, nome, -1, StatoPezzo::in_posizione);
}

int ArmiNato::nuovo_pezzo(const DatiSistema& s, double x, double y, double prua, const std::string& nome, int reparto, StatoPezzo stato) {
    PezzoNato p;
    p.sistema = static_cast<int>(&s - dati_.sistemi.data());
    p.reparto = reparto;
    p.nome = nome;
    p.x = x, p.y = y, p.z = terreno_.quota(x, y), p.prua = prua;
    p.stato = stato;
    p.iff = s.iff;
    if (s.cannone) {
        const DatiCannoneNato& c = cannoni_.at(s.arma);
        p.colpi = c.colpi, p.colpi_riserva = c.riserva;
    } else {
        p.pronti = s.pronti, p.riserva = s.riserva;
    }
    const int k = static_cast<int>(pezzi_.size());
    if (!s.radar_ricerca.empty()) {
        p.ricerca = std::make_unique<Radar>(DatiRadar::carica(radar_file(s.radar_ricerca)), 8000 + 2 * k, x, y, p.z, prua);
        if (stato != StatoPezzo::in_posizione) p.ricerca->accendi(false);
    }
    if (!s.radar_tiro.empty()) {
        p.tiro = std::make_unique<Radar>(DatiRadar::carica(radar_file(s.radar_tiro)), 8001 + 2 * k, x, y, p.z, prua);
        p.tiro->accendi(false);   // l'inseguitore si accende quando c'è qualcosa da inseguire
    }
    pezzi_.push_back(std::move(p));
    istanza_di_.push_back(-1);
    aggiorna_istanza(k);
    return k;
}

void ArmiNato::togli_reparti() {
    pezzi_.clear();
    istanza_di_.clear();
    istanze_.clear();
    faar_.clear();
    faar_reparto_.clear();
    faar_t_traccia_.clear();
}

void ArmiNato::aggiungi_faar(double x, double y) {
    if (dati_.radar_faar.empty()) return;
    faar_.push_back(std::make_unique<Radar>(DatiRadar::carica(radar_file(dati_.radar_faar)), 8900 + 50 + static_cast<int>(faar_.size()), x, y, terreno_.quota(x, y)));
    faar_reparto_.push_back(-1);
    faar_t_traccia_.push_back(-1.0);
}

std::string ArmiNato::radar_file(const std::string& nome) const { return radice_ + "/radar/" + nome + ".toml"; }

void ArmiNato::aggiorna_istanza(int k) {
    PezzoNato& p = pezzi_[static_cast<std::size_t>(k)];
    const DatiSistema& s = dati_.sistemi[static_cast<std::size_t>(p.sistema)];
    int& i = istanza_di_[static_cast<std::size_t>(k)];
    if (p.stato == StatoPezzo::in_caserma || s.modello.empty()) return;
    if (i < 0) {
        auto& mod = modelli_[s.modello];
        if (!mod) {
            const std::string f = radice_ + "/modelli/" + s.modello + ".toml";
            if (!std::filesystem::exists(f)) return;
            mod = std::make_unique<Modello>(Modello::carica(f));
        }
        Istanza ist;
        ist.modello = mod.get();
        ist.x = p.x, ist.y = p.y, ist.z = p.z, ist.prua = p.prua;
        i = static_cast<int>(istanze_.size());
        istanze_.push_back(std::move(ist));
    }
    istanze_[static_cast<std::size_t>(i)].relitto = p.stato == StatoPezzo::fuori_uso;
}

double ArmiNato::caso(std::uint64_t a, std::uint64_t b) const { return uniforme_nato(seme_, a, b); }

const DatiArma* ArmiNato::arma(const std::string& id) const {
    const auto it = armi_.find(id);
    return it == armi_.end() ? nullptr : it->second.get();
}
const DatiArma* ArmiNato::arma_per_nome(const std::string& nome) const {
    for (const auto& [id, d] : armi_)
        if (d->nome == nome) return d.get();
    return nullptr;
}
const DatiCannoneNato* ArmiNato::cannone(const std::string& id) const {
    const auto it = cannoni_.find(id);
    return it == cannoni_.end() ? nullptr : &it->second;
}
const DatiArma* ArmiNato::proietto_di(const std::string& id) const {
    const DatiCannoneNato* c = cannone(id);
    return c && !c->nuvola ? arma(c->proietto) : nullptr;
}

int ArmiNato::in_posizione() const {
    return static_cast<int>(std::count_if(pezzi_.begin(), pezzi_.end(), [](const PezzoNato& p) { return p.stato == StatoPezzo::in_posizione; }));
}

std::vector<Radar*> ArmiNato::radar_tutti() {
    std::vector<Radar*> r;
    for (auto& p : pezzi_) {
        if (p.ricerca) r.push_back(p.ricerca.get());
        if (p.tiro) r.push_back(p.tiro.get());
    }
    for (auto& f : faar_) r.push_back(f.get());
    return r;
}

std::vector<const Radar*> ArmiNato::radar_accesi() const {
    std::vector<const Radar*> r;
    for (const auto& p : pezzi_) {
        if (p.stato != StatoPezzo::in_posizione) continue;
        if (p.ricerca && p.ricerca->acceso()) r.push_back(p.ricerca.get());
        if (p.tiro && p.tiro->acceso()) r.push_back(p.tiro.get());
    }
    for (const auto& f : faar_)
        if (f->acceso()) r.push_back(f.get());
    return r;
}

// Gli occhi di chi sta al pezzo (07 §5.3, Andrews), una volta al secondo, come le batterie I-HAWK: λ = β·A/r²·exp(−2,996·r/V), con β che di notte
// cala con la soglia di contrasto. Si accumula, e si vede quando passa una soglia estratta dal seme. Vero se lo vede adesso
bool ArmiNato::occhi(PezzoNato& p, const MondoNato& m, double beta) {
    const BersaglioRadar& b = m.prizrak;
    const double dx = b.x - p.x, dy = b.y - p.y, dz = b.z - p.z - 2.0, r = std::sqrt(dx * dx + dy * dy + dz * dz);
    const bool libera = r < 40000.0 && Radar::linea_di_vista(terreno_, p.x, p.y, p.z + 2.0, b.x, b.y, b.z) && !(m.nube && m.nube(p.x, p.y, p.z + 2.0, b.x, b.y, b.z));
    if (!libera) return false;
    const double soglia_c = m.lux >= 400.0 ? 0.02 : 0.02 * std::pow(std::max(m.lux, 1e-5) / 400.0, -0.215);
    const double seno = std::abs(dz) / std::max(r, 1.0);
    double area = dati_.vista_frontale_m2 * std::sqrt(std::max(1.0 - seno * seno, 0.0)) + dati_.vista_pianta_m2 * seno;
    if (m.notte) area += m.luci_m2;
    if (m.notte && m.postbruciatore) area += dati_.vista_postbruciatore_m2;
    p.occhi_accumulo += beta * 0.02 / soglia_c * area / std::max(r * r, 100.0) * std::exp(-2.996 * r / std::max(m.visibilita_m, 100.0));
    const std::uint64_t k = static_cast<std::uint64_t>(&p - pezzi_.data());
    if (p.occhi_soglia < 0.0) p.occhi_soglia = -std::log(std::max(caso(0x0CC1ull + k, p.occhi_volte), 1e-6));
    if (p.occhi_accumulo > p.occhi_soglia) {
        p.t_visto = m.t;
        ++p.occhi_volte;
        p.occhi_accumulo = 0.0;
        p.occhi_soglia = -1.0;
    }
    return m.t - p.t_visto < dati_.vista_tiene_s;
}

// Tiene il bersaglio per sparare? Col radar d'inseguimento, con l'ottica, col FLIR, o con l'occhio e il cercatore dell'arma a spalla.
// `a_vista`: lo vede coi suoi occhi abbastanza vicino da riconoscere che non è un amico (i criteri del corto raggio)
bool ArmiNato::tiene(PezzoNato& p, const DatiSistema& s, const MondoNato& m, bool* a_vista) {
    const BersaglioRadar& b = m.prizrak;
    const double dx = b.x - p.x, dy = b.y - p.y, dz = b.z - p.z - 2.0, r = std::sqrt(dx * dx + dy * dy + dz * dz);
    const bool visto = m.t - p.t_visto < dati_.vista_tiene_s;
    const bool luce = m.lux >= s.luce_min_lux || (m.notte && (m.postbruciatore || m.luci_m2 > 0.0));
    // la linea di vista e le nubi costano: si guardano solo se il resto dice che servono (chi non lo ha visto non lo cerca nel mirino)
    const bool da_guardare = visto && luce && r <= std::max(std::min(m.visibilita_m, 12000.0), 8000.0);
    const bool libera = da_guardare && Radar::linea_di_vista(terreno_, p.x, p.y, p.z + 2.0, b.x, b.y, b.z);
    const bool nube = da_guardare && m.nube && m.nube(p.x, p.y, p.z + 2.0, b.x, b.y, b.z);
    const bool ottica = visto && libera && !nube && luce && r <= std::min(m.visibilita_m, 12000.0);
    if (ottica) p.t_visto = m.t;   // chi lo ha nel mirino lo tiene, finché resta a portata, alla luce e senza niente in mezzo
    *a_vista = ottica && r <= s.identifica_m;
    const double v = std::sqrt(b.vx * b.vx + b.vy * b.vy + b.vz * b.vz);
    if (v > s.v_bersaglio_max) return false;
    if (s.puntamento == "radar") {
        // 0.83: se il disturbatore ha rotto l'aggancio del radar di tiro non lo tiene; chi punta la sorgente del disturbo sì, finché quello emette
        const bool radar = p.tiro && p.tiro->acceso() && p.tiro->traccia(b.id) && p.tiro->emette_su(b.id) && (!m.cm || m.cm->tiene(p.tiro.get(), s.arma));
        if (radar) return true;
        return s.ottica_di_riserva && ottica;   // il Roland passa al modo ottico se il radar tace o è disturbato (30 §5.1)
    }
    // il FLIR vede di notte, non dietro le nubi; l'ottica e l'occhio vogliono la luce
    const bool punta = s.puntamento == "flir" ? visto && libera && !nube && r <= std::min(m.visibilita_m, 8000.0) : ottica;
    if (!punta) return false;
    // un missile infrarosso parte solo se il suo cercatore ha agganciato (aggancio prima del lancio)
    if (!s.cannone && armi_.at(s.arma)->guida == TipoGuida::ir) {
        const std::array<double, 3> dir{dx / std::max(r, 1.0), dy / std::max(r, 1.0), dz / std::max(r, 1.0)};
        return cercatore_vede(s.arma, {p.x, p.y, p.z + 2.0}, dir, m);
    }
    return true;
}

void ArmiNato::passo_pezzo(int k, const MondoNato& m) {
    PezzoNato& p = pezzi_[static_cast<std::size_t>(k)];
    if (p.stato != StatoPezzo::in_posizione) return;
    if (p.tiro) p.tiro->celle_inseguimento(m.cm ? 300 : 0, m.cm ? 399 : -1);   // 0.83: le nubi di chaff nella cella del radar di tiro
    const DatiSistema& s = dati_.sistemi[static_cast<std::size_t>(p.sistema)];
    const BersaglioRadar& b = m.prizrak;
    const double dx = b.x - p.x, dy = b.y - p.y, dz = b.z - p.z - 2.0, dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    const bool secondo = static_cast<int>(std::floor(m.t)) != secondo_;
    // i radar tacciono contro un'antiradar (STIMA dichiarata nello scenario), poi si riaccendono
    const bool tace = radar_spenti_per_arm(m.t) && std::hypot(p.x - arm_x_, p.y - arm_y_) <= dati_.schema.radar_spento_entro_m && (p.ricerca || p.tiro);
    if (tace != p.spento_arm) {
        p.spento_arm = tace;
        eventi_.push_back({tace ? TipoEventoNato::radar_spento : TipoEventoNato::radar_acceso, m.t, p.x, p.y, p.z, dist, p.nome, s.nome, tace ? "antiradar in volo" : "passato il pericolo", -1, s.categoria});
        if (tace && p.tiro) p.tiro->insegui(-1), p.tiro->accendi(false);
    }
    if (p.ricerca) p.ricerca->accendi(!tace);
    // la ricarica
    if (p.t_ricarica >= 0.0 && m.t >= p.t_ricarica) {
        p.t_ricarica = -1.0;
        if (s.cannone) {
            const int n = std::min(cannoni_.at(s.arma).colpi, p.colpi_riserva);
            p.colpi += n, p.colpi_riserva -= n;
        } else {
            const int n = std::min(s.pronti, p.riserva);
            p.pronti += n, p.riserva -= n;
        }
        if (p.fase == FasePezzo::ricarica) p.fase = FasePezzo::riposo, p.t_fase = m.t;
    }
    // --- scoprire ---
    const std::vector<BersaglioRadar> solo{b};
    const std::vector<BersaglioRadar>& cielo = m.tutti ? *m.tutti : solo;
    bool scoperto = false;
    if (p.ricerca && p.ricerca->acceso() && m.firma) {
        p.ricerca->passo(m.t, m.dt, cielo, *m.firma, terreno_, seme_ ^ static_cast<std::uint64_t>(0x8200 + k));
        scoperto = p.ricerca->traccia(b.id);
    }
    // l'allarme per radio (FAAR → centro → squadra, 30 §7): arriva col ritardo, e dice dove guardare
    bool allarme = schema_.attaccato(m.t, p.x, p.y);
    for (std::size_t f = 0; f < faar_.size(); ++f)
        if (std::hypot(faar_[f]->x() - p.x, faar_[f]->y() - p.y) <= RETE_FAAR_M && faar_t_traccia_[f] >= 0.0 && m.t >= faar_t_traccia_[f] + schema_.t_allarme_shorad()) allarme = true;
    if (secondo && (s.senso != "radar" || s.puntamento != "radar" || s.ottica_di_riserva)) {
        // chi è stato avvisato guarda dalla parte giusta: quattro volte più occhi utili (STIMA, come l'allerta delle batterie I-HAWK: 140 000 contro 50 000)
        occhi(p, m, dati_.vista_beta * (allarme ? 3.0 : 1.0));
    }
    // il FLIR cerca dove l'allarme dice di guardare: avvisato, lo trova anche di notte, se non c'è niente in mezzo (30 §5.2)
    if (s.puntamento == "flir" && allarme && dist <= std::min(m.visibilita_m, 8000.0) && Radar::linea_di_vista(terreno_, p.x, p.y, p.z + 2.0, b.x, b.y, b.z) &&
        !(m.nube && m.nube(p.x, p.y, p.z + 2.0, b.x, b.y, b.z)))
        p.t_visto = m.t;
    const bool visto = m.t - p.t_visto < dati_.vista_tiene_s;
    if (s.senso != "radar") scoperto = visto;
    else scoperto = scoperto || (s.ottica_di_riserva && visto);
    // --- tenere ---
    if (p.tiro && !tace && m.firma) {
        const bool serve = scoperto || p.tiro->traccia(b.id);
        if (serve != p.tiro->acceso()) {
            p.tiro->accendi(serve);
            p.tiro->insegui(serve ? b.id : -1);
        }
        if (serve) {
            if (s.settore_deg >= 360.0) p.tiro->posiziona(p.x, p.y, p.tiro->z(), std::atan2(dx, dy) / G);
            p.tiro->passo(m.t, m.dt, cielo, *m.firma, terreno_, seme_ ^ static_cast<std::uint64_t>(0x8300 + k));
        }
    }
    // chi punta col radar ha l'ottica asservita alla traccia: finché il radar lo tiene, e c'è luce e niente in mezzo, il puntatore lo ha nel mirino
    if (s.ottica_di_riserva && p.tiro && p.tiro->acceso() && p.tiro->traccia(b.id) && m.lux >= s.luce_min_lux && dist <= std::min(m.visibilita_m, 12000.0) &&
        Radar::linea_di_vista(terreno_, p.x, p.y, p.z + 2.0, b.x, b.y, b.z) && !(m.nube && m.nube(p.x, p.y, p.z + 2.0, b.x, b.y, b.z)))
        p.t_visto = m.t;
    bool a_vista = false;
    const bool tiene_ora = tiene(p, s, m, &a_vista);
    p.tiene_ora = tiene_ora;
    if (tiene_ora && p.t_tiene < 0.0) {
        p.t_tiene = m.t;
        // 0.92 (regola qualita_092): la stessa estrazione, spostata dentro la forbice dalla qualità della parte
        p.reazione = s.reazione_s[0] + (s.reazione_s[1] - s.reazione_s[0]) * qualita_.ritardi.sposta(caso(0x4EA0ull + static_cast<std::uint64_t>(k), static_cast<std::uint64_t>(p.lanciati + p.raffiche)));
    }
    if (!tiene_ora) p.t_tiene = -1.0;
    if (p.fase != FasePezzo::ricarica) {
        const FasePezzo nuova = tiene_ora ? FasePezzo::insegue : scoperto ? FasePezzo::scoperto : allarme ? FasePezzo::allarmato : FasePezzo::riposo;
        if (nuova != p.fase && p.colpi_raffica == 0) p.fase = nuova, p.t_fase = m.t;
    }
    // il pezzo si brandeggia verso ciò che tiene (solo disegno: le istanze)
    if (const int i = istanza_di_[static_cast<std::size_t>(k)]; i >= 0 && tiene_ora) {
        Istanza& ist = istanze_[static_cast<std::size_t>(i)];
        if (!ist.angoli.empty()) ist.angoli[0] = std::remainder(std::atan2(dx, dy) / G - ist.prua, 360.0);
    }
    // --- la raffica in corso prosegue anche se il permesso cambia: i colpi sono già in canna ---
    if (s.cannone && p.colpi_raffica > 0) {
        const DatiCannoneNato& c = cannoni_.at(s.arma);
        p.resto_colpi += c.cadenza_colpi_min * c.canne / 60.0 * m.dt;
        int n = std::min({static_cast<int>(p.resto_colpi), p.colpi_raffica, p.colpi});
        p.resto_colpi -= n;
        if (n > 0 && tiene_ora) {
            spara({p.x, p.y, p.z + 2.5}, {0.0, 0.0, 0.0}, c, m, p.errore, n, static_cast<std::uint64_t>(k), p.fuoco);
            p.colpi -= n, p.colpi_raffica -= n;
        } else if (!tiene_ora) {
            p.colpi_raffica = 0;
        }
        if (p.colpi_raffica == 0 || p.colpi == 0) {
            p.colpi_raffica = 0;
            p.t_prossimo = m.t + std::max(c.fra_raffiche_s, s.tra_colpi_s);
        }
        return;
    }
    if (!tiene_ora) return;
    // --- il permesso (30 §8.2) ---
    const std::array<double, 2> dove{m.prizrak.x, m.prizrak.y};   // 0.93: con la zona decide dov'è il bersaglio
    const Permesso perm = permesso_pezzo_ ? permesso_pezzo_(k, a_vista, m) : schema_.puo_sparare(s.categoria, m.t, p.x, p.y, a_vista, 0, &dove);
    p.perche = perm.perche;
    if (!perm.si) {
        // «lo si segue e non si spara»: è un fatto da riferire alla rete, non un bersaglio
        if (m.t - p.t_riferito > 60.0) {
            p.t_riferito = m.t;
            eventi_.push_back({TipoEventoNato::riferito, m.t, p.x, p.y, p.z, dist, p.nome, s.nome, perm.perche, -1, s.categoria});
        }
        return;
    }
    if (m.t - p.t_tiene < p.reazione || m.t < p.t_prossimo) return;
    const double sul_terreno = b.z - terreno_.quota(b.x, b.y);
    if (s.cannone) {
        const DatiCannoneNato& c = cannoni_.at(s.arma);
        if (p.colpi <= 0) {
            if (p.colpi_riserva > 0 && p.t_ricarica < 0.0) p.t_ricarica = m.t + c.ricarica_s, p.fase = FasePezzo::ricarica;
            else if (p.colpi_riserva <= 0 && !p.a_secco_detto) p.a_secco_detto = true, eventi_.push_back({TipoEventoNato::a_secco, m.t, p.x, p.y, p.z, dist, p.nome, c.nome, "munizioni finite", -1, s.categoria});
            return;
        }
        if (dist > c.portata_utile_m * 1.15) return;
        if (c.nuvola) {
            // le armi individuali (30 §6.2, PROPOSTA DI GIOCO): una probabilità per secondo dentro la portata, che cala col quadrato della distanza e con la velocità
            if (!secondo) return;
            const double v = std::max(std::sqrt(b.vx * b.vx + b.vy * b.vy + b.vz * b.vz), 30.0);
            const double pr = std::min(c.p_passaggio * (c.d_rif * c.d_rif) / std::max(dist * dist, 100.0) * (c.v_rif / v), 0.5);
            const int n = std::min(c.raffica, p.colpi);
            p.colpi -= n;
            ++p.raffiche;
            fuoco_.push_back({m.t, p.nome, c.nome, perm.perche, "nessun colpo a segno", p.x, p.y, p.z, dist, n, 0});
            eventi_.push_back({TipoEventoNato::raffica, m.t, p.x, p.y, p.z + 1.5, dist, p.nome, c.nome, perm.perche, -1, s.categoria});
            if (caso(0x7620ull + static_cast<std::uint64_t>(k), static_cast<std::uint64_t>(p.raffiche)) < pr) {
                const double r = std::max(dist, 1.0);
                colpo_palla(c, {dx / r * c.v0_palla * 0.8, dy / r * c.v0_palla * 0.8, dz / r * c.v0_palla * 0.8}, m, static_cast<int>(fuoco_.size()) - 1, 0x7630ull + static_cast<std::uint64_t>(k) * 1000u + static_cast<std::uint64_t>(p.raffiche));
            }
            p.t_prossimo = m.t + c.fra_raffiche_s;
            return;
        }
        // una raffica: l'errore della soluzione di tiro si estrae una volta (somma di tre uniformi: una campana), poi ogni colpo ha la sua dispersione
        ++p.raffiche;
        const auto campana = [&](std::uint64_t q) {
            const std::uint64_t n = static_cast<std::uint64_t>(p.raffiche) * 8u + q;
            return (caso(0x5A00ull + static_cast<std::uint64_t>(k), n) + caso(0x5A00ull + static_cast<std::uint64_t>(k), n + 3) + caso(0x5A00ull + static_cast<std::uint64_t>(k), n + 6) - 1.5) * 2.0;
        };
        p.errore = {campana(0) * s.errore_mira_mrad * 1e-3, campana(1) * s.errore_mira_mrad * 1e-3};
        p.colpi_raffica = std::min(c.raffica * c.canne, p.colpi);
        p.resto_colpi = -c.avvio_s * c.cadenza_colpi_min * c.canne / 60.0;   // il rotore che prende i giri
        p.fase = FasePezzo::fuoco, p.t_fase = m.t;
        fuoco_.push_back({m.t, p.nome, c.nome, perm.perche, "nessun colpo a segno", p.x, p.y, p.z, dist, p.colpi_raffica, 0});
        p.fuoco = static_cast<int>(fuoco_.size()) - 1;
        eventi_.push_back({TipoEventoNato::raffica, m.t, p.x, p.y, p.z + 2.5, dist, p.nome, c.nome, perm.perche, -1, s.categoria});
        return;
    }
    // un missile
    const DatiArma& d = *armi_.at(s.arma);
    if (p.pronti <= 0) {
        if (p.riserva > 0 && p.t_ricarica < 0.0) p.t_ricarica = m.t + s.ricarica_s, p.fase = FasePezzo::ricarica, p.t_fase = m.t;
        else if (p.riserva <= 0 && !p.a_secco_detto) p.a_secco_detto = true, eventi_.push_back({TipoEventoNato::a_secco, m.t, p.x, p.y, p.z, dist, p.nome, d.nome, "missili finiti", -1, s.categoria});
        return;
    }
    if (dist < d.portata_min || dist > d.portata_max || sul_terreno < d.quota_min || sul_terreno > d.quota_max) return;
    const int in_volo = static_cast<int>(std::count_if(missili_.begin(), missili_.end(), [k](const MissileNato& q) { return q.pezzo == k; }));
    if (in_volo >= s.in_volo_max) return;
    lancia(k, s, m, perm);
}

void ArmiNato::passo(const MondoNato& m) {
    t_ = m.t;
    // i radar d'allarme dei reparti (FAAR)
    const std::vector<BersaglioRadar> solo{m.prizrak};
    const std::vector<BersaglioRadar>& cielo = m.tutti ? *m.tutti : solo;
    for (std::size_t f = 0; f < faar_.size(); ++f) {
        Radar& r = *faar_[f];
        const bool tace = radar_spenti_per_arm(m.t) && std::hypot(r.x() - arm_x_, r.y() - arm_y_) <= dati_.schema.radar_spento_entro_m;
        if (schema_.livello() != LivelloNato::pace) r.accendi(!tace);
        if (!r.acceso() || !m.firma) continue;
        r.passo(m.t, m.dt, cielo, *m.firma, terreno_, seme_ ^ static_cast<std::uint64_t>(0x8900 + f));
        if (r.traccia(m.prizrak.id)) {
            if (faar_t_traccia_[f] < 0.0) faar_t_traccia_[f] = m.t;
        } else if (faar_t_traccia_[f] >= 0.0 && m.t - faar_t_traccia_[f] > 120.0) {
            faar_t_traccia_[f] = -1.0;   // persa da un pezzo: l'allarme scade
        }
    }
    for (int k = 0; k < static_cast<int>(pezzi_.size()); ++k) passo_pezzo(k, m);
    passo_missili(m);
    passo_proietti(m);
    secondo_ = static_cast<int>(std::floor(m.t));
}

void ArmiNato::colpo_a_terra(double t, double x, double y, double z, double W_kg) {
    schema_.attacco(t, x, y);
    for (std::size_t k = 0; k < pezzi_.size(); ++k) {
        PezzoNato& p = pezzi_[k];
        if (p.stato != StatoPezzo::in_posizione) continue;
        const double d = std::sqrt((p.x - x) * (p.x - x) + (p.y - y) * (p.y - y) + (p.z + 1.5 - z) * (p.z + 1.5 - z));
        // STIMA semplice: un mezzo non corazzato è fuori uso sopra i 50 kPa (16 §2.4, ordine di grandezza dei danni gravi ai veicoli). I pezzi del
        // nodo 82 non hanno ancora la sagoma a componenti del nodo 74
        if (W_kg > 0.0 && sovrappressione_kpa(W_kg, std::max(d, 0.5)) >= 50.0) {
            p.stato = StatoPezzo::fuori_uso;
            if (p.ricerca) p.ricerca->accendi(false);
            if (p.tiro) p.tiro->accendi(false);
            aggiorna_istanza(static_cast<int>(k));
            eventi_.push_back({TipoEventoNato::fuori_uso, t, p.x, p.y, p.z, d, p.nome, dati_.sistemi[static_cast<std::size_t>(p.sistema)].nome, "colpito", -1, dati_.sistemi[static_cast<std::size_t>(p.sistema)].categoria});
        }
    }
}

void ArmiNato::antiradar_lanciata(double t, double x, double y, double, bool visto) {
    if (!visto) return;
    // chi ha visto il lancio lo dice alla rete; i radar entro la distanza tacciono dopo il ritardo e si riaccendono dopo la durata (STIMA dichiarate)
    arm_x_ = x, arm_y_ = y;
    t_spegni_ = t + dati_.schema.radar_spento_dopo_s;
    t_riaccendi_ = t_spegni_ + dati_.schema.radar_spento_per_s;
}

std::uint64_t ArmiNato::impronta() const {
    // zero finché non è successo niente che tocchi il volo: nessun colpo sparato, nessun pezzo perso. Chi insegue e non spara non cambia il mondo
    const bool fermo = fuoco_.empty() && missili_.empty() && proietti_.in_volo() == 0 && colpi_prizrak_.empty() &&
                       std::none_of(pezzi_.begin(), pezzi_.end(), [](const PezzoNato& p) { return p.stato == StatoPezzo::fuori_uso || p.lanciati > 0 || p.raffiche > 0; });
    if (fermo) return 0;
    std::uint64_t h = 1469598103934665603ull;
    const auto mescola = [&h](std::uint64_t v) { h = (h ^ v) * 1099511628211ull; };
    for (const auto& p : pezzi_) {
        mescola(static_cast<std::uint64_t>(p.stato) | (static_cast<std::uint64_t>(p.lanciati) << 16) | (static_cast<std::uint64_t>(p.raffiche) << 32));
        mescola(static_cast<std::uint64_t>(p.pronti) | (static_cast<std::uint64_t>(p.colpi) << 16));
    }
    for (const auto& q : missili_) mescola(std::bit_cast<std::uint64_t>(q.o.x + q.o.y + q.o.z));
    for (const auto& c : proietti_.colpi()) mescola(std::bit_cast<std::uint64_t>(c.x + c.y + c.z));
    mescola(static_cast<std::uint64_t>(fuoco_.size()));
    mescola(static_cast<std::uint64_t>(colpi_prizrak_.size()));
    return h;
}

}  // namespace prizrak
