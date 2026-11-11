#include "nucleo/armi.hpp"

#include <algorithm>
#include <cmath>
#include <numbers>
#include <stdexcept>

#define TOML_EXCEPTIONS 1
#include "toml.hpp"

#include "nucleo/casuale.hpp"
#include "nucleo/terreno.hpp"

namespace prizrak {

namespace {

constexpr double G0 = 9.80665;
constexpr double GRADI = std::numbers::pi / 180.0;
constexpr double SOTTOPASSO = 1.0 / 240.0;
constexpr double R_ARIA = 287.053;

[[noreturn]] void errore(const std::string& p, const std::string& cosa) { throw std::runtime_error(p + ": " + cosa); }

toml::table leggi(const std::string& p) {
    try {
        return toml::parse_file(p);
    } catch (const toml::parse_error& e) {
        errore(p, std::string("riga ") + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
    }
}

std::vector<double> vettore(const toml::node* n) {
    std::vector<double> v;
    if (const auto* a = n ? n->as_array() : nullptr)
        for (const auto& e : *a) v.push_back(e.value<double>().value_or(0.0));
    return v;
}

Tabella1D tabella(const toml::node* x, const toml::node* y, const std::string& p, const std::string& k) {
    Tabella1D t{vettore(x), vettore(y)};
    if (t.x.empty() || t.x.size() != t.y.size()) errore(p, "«" + k + "»: ingressi e valori di lunghezza diversa");
    return t;
}

double spinta(const DatiArma& d, double t) {
    double inizio = 0.0;
    for (const auto& f : d.fasi) {
        if (t < inizio + f.durata) return f.spinta;
        inizio += f.durata;
    }
    return 0.0;
}

double tempo_motore(const DatiArma& d) {
    double s = 0.0;
    for (const auto& f : d.fasi) s += f.durata;
    return s;
}

// una stringa che deve essere una di quelle; vuota se manca e `vuota_ok`
std::string una_di(const toml::node_view<const toml::node>& n, std::initializer_list<const char*> ammessi, const std::string& p, const std::string& k,
                   const std::string& se_manca = {}) {
    if (!n) return se_manca;
    const auto v = n.value<std::string>();
    if (!v) errore(p, "«" + k + "» deve essere un testo");
    for (const char* a : ammessi)
        if (*v == a) return *v;
    std::string elenco;
    for (const char* a : ammessi) elenco += (elenco.empty() ? "" : ", ") + std::string(a);
    errore(p, "«" + k + "» = «" + *v + "»: ammessi " + elenco);
}

double non_negativo(const toml::node_view<const toml::node>& n, double se_manca, const std::string& p, const std::string& k) {
    if (!n) return se_manca;
    const auto v = n.value<double>();
    if (!v || !(*v >= 0.0)) errore(p, "«" + k + "» deve essere un numero non negativo");
    return *v;
}

// «1984» oppure «1984-04-14»: l'anno, 0 se manca
int anno_da(const std::string& s, const std::string& p) {
    if (s.empty()) return 0;
    const auto cifre = [&](std::size_t da, std::size_t n) {
        int v = 0;
        for (std::size_t i = da; i < da + n; ++i) {
            if (i >= s.size() || s[i] < '0' || s[i] > '9') errore(p, "«data_servizio» = «" + s + "»: si scrive 1984 oppure 1984-04-14");
            v = v * 10 + (s[i] - '0');
        }
        return v;
    };
    const int anno = cifre(0, 4);
    if (s.size() != 4) {
        if (s.size() != 10 || s[4] != '-' || s[7] != '-') errore(p, "«data_servizio» = «" + s + "»: si scrive 1984 oppure 1984-04-14");
        const int mese = cifre(5, 2), giorno = cifre(8, 2);
        if (mese < 1 || mese > 12 || giorno < 1 || giorno > 31) errore(p, "«data_servizio» = «" + s + "»: mese o giorno fuori campo");
    }
    if (anno < 1940 || anno > 1995) errore(p, "«data_servizio» = «" + s + "»: anno fuori dal periodo");
    return anno;
}

TipoSpoletta spoletta_da(const std::string& s) {
    return s == "prossimita" ? TipoSpoletta::prossimita : s == "ritardo" ? TipoSpoletta::ritardo : s == "quota" ? TipoSpoletta::quota : TipoSpoletta::impatto;
}

}  // namespace

DatiArma::Finestra::Limiti DatiArma::Finestra::limiti(double caduta, double v_suolo) const {
    // sotto la velocità della misura la finestra si stringe: esponenti misurati con sganci veri (kab500l.toml), oltre non si allarga
    const double k = velocita > 0.0 ? std::min(v_suolo / velocita, 1.0) : 1.0;
    return {corto(caduta) * k * k * k, lungo(caduta) * k * k, laterale(caduta) * k};
}

bool file_di_cannone(const std::string& p) { return leggi(p)["tipo"].value_or(std::string{}) == "cannone"; }

DatiArma DatiArma::carica(const std::string& p, bool prima_della_073) {
    const toml::table t = leggi(p);
    DatiArma d;
    d.nome = t["nome"].value_or(std::string{"?"});
    const std::string tipo = una_di(t["tipo"], {"missile", "bomba_guidata", "bomba", "frenata", "proietto"}, p, "tipo", "missile");
    d.tipo = tipo == "bomba_guidata" ? TipoArma::bomba_guidata : tipo == "bomba" ? TipoArma::bomba : tipo == "frenata" ? TipoArma::frenata
           : tipo == "proietto"    ? TipoArma::proietto
                                   : TipoArma::missile;
    // identità e ingombro (dossier 29 §2). Cassette e dispensatori sono fuori dal lotto (registro del 07 §7)
    d.famiglia = una_di(t["famiglia"], {"cannone", "aria_aria", "kab", "kh", "uso_generale", "frenata", "antipista", "incendiaria", "combustibile_aria", "speciale", "superficie_aria"},
                        p, "famiglia");
    d.data_servizio = t["data_servizio"].value_or(std::string{});
    d.anno_servizio = anno_da(d.data_servizio, p);
    d.apertura = non_negativo(t["apertura_m"], 0.0, p, "apertura_m");
    d.ripiegabile = t["ripiegabile"].value_or(false);
    d.lanciatore = una_di(t["lanciatore"], {"eiettore_bombe", "eiettore_missili", "trapezio_rotaia", "fisso", "cannone", "rotaia", "tubo", "spalla"}, p, "lanciatore");
    d.per_baia = t["per_baia"].value_or(std::string{});
    d.fuori_dal_carico = t["fuori_dal_carico"].value_or(std::string{});
    if (!d.per_baia.empty() && (d.per_baia.size() < 2 || (d.per_baia[0] != 'B' && d.per_baia[0] != 'L') ||
                                !std::all_of(d.per_baia.begin() + 1, d.per_baia.end(), [](char c) { return c >= '0' && c <= '9'; })))
        errore(p, "«per_baia» = «" + d.per_baia + "»: si scrive B2 (baia principale, due armi) o L1 (laterale, una)");
    d.attacchi_mm = static_cast<int>(t["attacchi_mm"].value_or(0));
    if (d.attacchi_mm != 0 && d.attacchi_mm != 250 && d.attacchi_mm != 500) errore(p, "«attacchi_mm» deve essere 250 o 500");

    d.massa = t["massa_kg"].value_or(d.massa);
    d.massa_vuota = t["massa_vuota_kg"].value_or(d.massa);
    d.diametro = t["diametro_m"].value_or(d.diametro);
    d.lunghezza = t["lunghezza_m"].value_or(d.lunghezza);
    d.cd = tabella(t.get("cd_mach"), t.get("cd"), p, "cd");
    if (t.get("cd_prima_della_077")) d.cd_076 = tabella(t.get("cd_mach"), t.get("cd_prima_della_077"), p, "cd_prima_della_077");   // la 0.76, per i nastri di prima
    d.cd_motore_acceso = t["cd_motore_acceso"].value_or(0.0);
    if (const auto* fs = t["fasi"].as_array())
        for (const auto& n : *fs)
            if (const auto* f = n.as_table()) d.fasi.push_back({(*f)["durata_s"].value_or(0.0), (*f)["spinta_n"].value_or(0.0)});
    for (const auto& f : d.fasi)
        if (!(f.durata > 0.0) || !(f.spinta >= 0.0)) errore(p, "[[fasi]]: durata positiva e spinta non negativa");
    d.ritardo_accensione = non_negativo(t["ritardo_accensione_s"], 0.0, p, "ritardo_accensione_s");
    d.v_lancio = non_negativo(t["v_lancio_m_s"], 0.0, p, "v_lancio_m_s");   // nodo 82
    d.fumo = una_di(t["fumo"], {"visibile", "ridotto"}, p, "fumo");
    if (const auto* f = t["frenata"].as_table()) {
        d.frenata.presente = true;
        d.frenata.tipo = una_di((*f)["tipo"], {"paracadute", "freno"}, p, "frenata.tipo", "paracadute");
        d.frenata.area = non_negativo((*f)["area_m2"], 0.0, p, "frenata.area_m2");
        d.frenata.cd = non_negativo((*f)["cd"], 0.0, p, "frenata.cd");
        d.frenata.apertura = non_negativo((*f)["apertura_s"], 0.0, p, "frenata.apertura_s");
        d.frenata.piena = non_negativo((*f)["piena_s"], 0.0, p, "frenata.piena_s");
        d.frenata.leader = non_negativo((*f)["leader_m"], 0.0, p, "frenata.leader_m");
        d.frenata.p_mancata = non_negativo((*f)["p_mancata"], 0.0, p, "frenata.p_mancata");
        if (!(d.frenata.area > 0.0) || !(d.frenata.cd > 0.0)) errore(p, "[frenata]: area_m2 e cd devono essere positivi");
        if (d.frenata.p_mancata > 1.0) errore(p, "[frenata]: p_mancata fra 0 e 1");
    }
    if ((d.tipo == TipoArma::frenata) != d.frenata.presente) errore(p, "una frenata vuole la sezione [frenata], e solo lei");
    // per i proietti, che non hanno guida: il tempo di volo sta alla radice
    d.tempo_max = t["tempo_volo_max_s"].value_or(d.tempo_max);
    if (const auto* g = t["guida"].as_table()) {
        const std::string tg = una_di((*g)["tipo"], {"nessuna", "sar", "laser", "comando", "ir", "tv", "antiradar", "banderuola", "comando_vista", "comando_sar"}, p,
                                      "guida.tipo", "nessuna");
        d.guida = tg == "sar" ? TipoGuida::sar : tg == "laser" ? TipoGuida::laser : tg == "comando" ? TipoGuida::comando
                : tg == "ir"            ? TipoGuida::ir
                : tg == "tv"            ? TipoGuida::tv
                : tg == "antiradar"     ? TipoGuida::antiradar
                : tg == "banderuola"    ? TipoGuida::banderuola
                : tg == "comando_vista" ? TipoGuida::comando_vista
                : tg == "comando_sar"   ? TipoGuida::comando_sar
                                        : TipoGuida::nessuna;
        d.navigazione = (*g)["navigazione"].value_or(d.navigazione);
        d.g_max = (*g)["g_max"].value_or(d.g_max);
        d.finezza_max = (*g)["finezza_max"].value_or(d.finezza_max);
        d.cono = (*g)["cercatore_cono_deg"].value_or(d.cono);
        d.ritardo = (*g)["ritardo_guida_s"].value_or(d.ritardo);
        d.portata_min = (*g)["portata_min_m"].value_or(d.portata_min);
        d.portata_max = (*g)["portata_max_m"].value_or(d.portata_max);
        d.quota_min = (*g)["quota_min_m"].value_or(d.quota_min);
        d.quota_max = (*g)["quota_max_m"].value_or(d.quota_max);
        d.tempo_max = (*g)["tempo_volo_max_s"].value_or(d.tempo_max);
        // le voci nuove: lette e controllate, senza comportamento (nodi 77–78)
        d.aggancio = una_di((*g)["aggancio"], {"prima", "dopo"}, p, "guida.aggancio");
        d.emette = una_di((*g)["emette"], {"illuminazione", "comando", "collegamento"}, p, "guida.emette");
        d.illuminatore = una_di((*g)["illuminatore"], {"terra", "caccia", "aereo"}, p, "guida.illuminatore");
        d.operatore = una_di((*g)["operatore"], {"ottico", "radar", "flir"}, p, "guida.operatore");
        d.distanza_aggancio = non_negativo((*g)["distanza_aggancio_m"], 0.0, p, "guida.distanza_aggancio_m");
        d.luce_min_lux = non_negativo((*g)["luce_min_lux"], 0.0, p, "guida.luce_min_lux");
        d.inseguimento = non_negativo((*g)["inseguimento_deg_s"], 0.0, p, "guida.inseguimento_deg_s");
        d.memoria = non_negativo((*g)["memoria_s"], 0.0, p, "guida.memoria_s");
        // nodo 82: aspetto, avvio del cercatore e che cosa lo ingannerebbe (dato per il nodo 83)
        d.aspetto = una_di((*g)["aspetto"], {"ogni", "coda"}, p, "guida.aspetto");
        d.avvio = non_negativo((*g)["avvio_s"], 0.0, p, "guida.avvio_s");
        if (const auto* in = (*g)["inganno"].as_array())
            for (const auto& e : *in) {
                const auto v = e.value<std::string>();
                if (!v || (*v != "bengala" && *v != "chaff" && *v != "disturbo" && *v != "fumo" && *v != "sole")) errore(p, "«guida.inganno»: bengala, chaff, disturbo, fumo, sole");
                d.inganno.push_back(*v);
            }
        if ((d.guida == TipoGuida::comando_vista || d.guida == TipoGuida::comando_sar) && d.operatore.empty() && d.illuminatore.empty())
            errore(p, "una guida a comando vuole l'operatore o l'illuminatore");
    }
    if (const auto* st = t["stadi"].as_array())
        for (const auto& n : *st)
            if (const auto* s = n.as_table()) {
                d.stadi.push_back({(*s)["massa_kg"].value_or(0.0), (*s)["separa_s"].value_or(0.0)});
                if (!(d.stadi.back().massa > 0.0) || !(d.stadi.back().separa > 0.0)) errore(p, "[[stadi]]: massa_kg e separa_s positivi");
            }
    if (const auto* f = t["finestra"].as_table()) {
        d.finestra.corto = tabella(f->get("caduta_s"), f->get("corto_m"), p, "finestra.corto_m");
        d.finestra.lungo = tabella(f->get("caduta_s"), f->get("lungo_m"), p, "finestra.lungo_m");
        d.finestra.laterale = tabella(f->get("caduta_s"), f->get("laterale_m"), p, "finestra.laterale_m");
        d.finestra.balistico = (*f)["balistico_m"].value_or(d.finestra.balistico);
        d.finestra.velocita = (*f)["velocita_m_s"].value_or(d.finestra.velocita);
    }
    if (const auto* w = t["testata"].as_table()) {
        d.testata = una_di((*w)["tipo"], {"frammentazione", "scoppio", "penetrante", "barre", "carica_cava", "incendiaria", "combustibile_aria", "illuminante", "fotografica", "perforante", "inerte"},
                           p, "testata.tipo", d.testata);
        d.esplosivo = (*w)["massa_esplosivo_kg"].value_or(d.esplosivo);
        d.spoletta = una_di((*w)["spoletta"], {"prossimita", "impatto", "ritardo", "quota"}, p, "testata.spoletta", d.spoletta);
        d.raggio_spoletta = (*w)["raggio_spoletta_m"].value_or(d.raggio_spoletta);
        d.massa_testata = non_negativo((*w)["massa_testata_kg"], 0.0, p, "testata.massa_testata_kg");
        d.esplosivo_vero = non_negativo((*w)["esplosivo_kg"], 0.0, p, "testata.esplosivo_kg");
        d.involucro = non_negativo((*w)["involucro_kg"], 0.0, p, "testata.involucro_kg");
        d.re = non_negativo((*w)["re"], 0.0, p, "testata.re");
        d.gurney_km_s = non_negativo((*w)["gurney_km_s"], 0.0, p, "testata.gurney_km_s");
        d.parete_mm = non_negativo((*w)["parete_mm"], 0.0, p, "testata.parete_mm");
        if (d.re > 3.0 || d.gurney_km_s > 4.0) errore(p, "«testata.re» fino a 3 e «testata.gurney_km_s» fino a 4");
    }
    // la spoletta: dalla sua sezione; senza, quella della 0.72 in [testata], armata col ritardo della guida
    d.sp.tipo = spoletta_da(d.spoletta);
    d.sp.raggio = d.raggio_spoletta;
    d.sp.armamento_s = d.ritardo;
    if (const auto* s = t["spoletta"].as_table()) {
        const std::string ts = una_di((*s)["tipo"], {"impatto", "ritardo", "prossimita", "quota"}, p, "spoletta.tipo", "impatto");
        d.sp = {};
        d.sp.tipo = spoletta_da(ts);
        d.sp.ritardo = non_negativo((*s)["ritardo_s"], 0.0, p, "spoletta.ritardo_s");
        d.sp.armamento_s = non_negativo((*s)["armamento_s"], 0.0, p, "spoletta.armamento_s");
        d.sp.armamento_m = non_negativo((*s)["armamento_m"], 0.0, p, "spoletta.armamento_m");
        d.sp.autodistruzione = non_negativo((*s)["autodistruzione_s"], 0.0, p, "spoletta.autodistruzione_s");
        d.sp.raggio = non_negativo((*s)["raggio_m"], 0.0, p, "spoletta.raggio_m");
        d.sp.quota = non_negativo((*s)["quota_m"], 0.0, p, "spoletta.quota_m");
        if (const auto* m = (*s)["modi"].as_array())
            for (const auto& e : *m) {
                const auto v = e.value<std::string>();
                if (!v || (*v != "istantanea" && *v != "ritardata" && *v != "ritardo_assalto" && *v != "sopra_suolo"))
                    errore(p, "«spoletta.modi»: istantanea, ritardata, ritardo_assalto, sopra_suolo");
                d.sp.modi.push_back(*v);
            }
        if (d.sp.tipo == TipoSpoletta::ritardo && !(d.sp.ritardo > 0.0)) errore(p, "una spoletta a ritardo vuole ritardo_s");
        if (d.sp.tipo == TipoSpoletta::prossimita && !(d.sp.raggio > 0.0)) errore(p, "una spoletta di prossimità vuole raggio_m");
        if (d.sp.tipo == TipoSpoletta::quota && !(d.sp.quota > 0.0) && !(d.frenata.leader > 0.0)) errore(p, "una spoletta a quota vuole quota_m o il leader della frenata");
        d.spoletta = ts;
        d.raggio_spoletta = d.sp.raggio;
    }
    if (const auto* n = t["penetrazione"].as_table()) d.naso = (*n)["naso_n"].value_or(d.naso);
    if (!(d.naso > 0.3) || d.naso > 1.5) errore(p, "«penetrazione.naso_n» fra 0,3 e 1,5");
    if (d.tipo == TipoArma::proietto) {
        d.v0 = t["v0_m_s"].value_or(0.0);
        d.tracciante = non_negativo(t["tracciante_s"], 0.0, p, "tracciante_s");
        if (!(d.v0 > 0.0)) errore(p, "un proietto vuole v0_m_s");
    }
    // la 0.72, per i nastri di prima
    if (const auto* v = t["prima_della_073"].as_table(); v && prima_della_073) {
        d.massa = (*v)["massa_kg"].value_or(d.massa);
        d.massa_vuota = (*v)["massa_vuota_kg"].value_or(d.massa);
        if (const auto* f = (*v)["finestra"].as_table()) {
            d.finestra.corto = tabella(f->get("caduta_s"), f->get("corto_m"), p, "prima_della_073.finestra.corto_m");
            d.finestra.lungo = tabella(f->get("caduta_s"), f->get("lungo_m"), p, "prima_della_073.finestra.lungo_m");
            d.finestra.laterale = tabella(f->get("caduta_s"), f->get("laterale_m"), p, "prima_della_073.finestra.laterale_m");
        }
    }
    if (d.massa <= 0.0 || d.diametro <= 0.0) errore(p, "massa e diametro devono essere positivi");
    if (d.massa_vuota > d.massa || d.massa_vuota <= 0.0) errore(p, "la massa a vuoto deve essere positiva e non oltre quella al lancio");
    return d;
}

TabelleDanni TabelleDanni::carica(const std::string& p) {
    const toml::table t = leggi(p);
    TabelleDanni td;
    auto leggi_contro = [&](const toml::table& sez) {
        std::vector<Vulnerabilita> v;
        if (const auto* c = sez["contro"].as_array())
            for (const auto& n : *c)
                if (const auto* x = n.as_table()) {
                    Vulnerabilita vu;
                    vu.testata = (*x)["testata"].value_or(std::string{});
                    vu.p_distruzione = tabella(x->get("distanza_m"), x->get("p_distruzione"), p, "p_distruzione");
                    vu.p_danno = x->get("p_danno") ? tabella(x->get("distanza_m"), x->get("p_danno"), p, "p_danno") : vu.p_distruzione;
                    v.push_back(std::move(vu));
                }
        return v;
    };
    if (auto radice = leggi_contro(t); !radice.empty()) td.per_ruolo.emplace_back("", std::move(radice));
    if (const auto* r = t["ruoli"].as_table())
        for (const auto& [k, v] : *r)
            if (const auto* sez = v.as_table()) td.per_ruolo.emplace_back(std::string(k.str()), leggi_contro(*sez));
    return td;
}

const Vulnerabilita* TabelleDanni::contro(const std::string& ruolo, const std::string& testata) const {
    for (const auto& [r, vs] : per_ruolo)
        if (r == ruolo || (r.empty() && ruolo.empty()))
            for (const auto& v : vs)
                if (v.testata == testata) return &v;
    return nullptr;
}

// --- la 0.72: invariata, per i nastri di prima ---

void Balistica::avanza(Ordigno& o, double dt, const Riferimento& rif, const Riferimento& bersaglio, const Terreno& terreno, double sottopasso) {
    if (o.esito != EsitoOrdigno::in_volo) return;
    const DatiArma& d = *o.d;
    const int n = std::max(1, static_cast<int>(std::lround(dt / (sottopasso > 0.0 ? sottopasso : SOTTOPASSO))));
    const double h = dt / n;
    const double area = std::numbers::pi * d.diametro * d.diametro / 4.0;
    const double t_motore = tempo_motore(d);
    for (int k = 0; k < n && o.esito == EsitoOrdigno::in_volo; ++k) {
        const double v = std::max(std::sqrt(o.vx * o.vx + o.vy * o.vy + o.vz * o.vz), 1.0);
        const Aria aria = isa(o.z);
        // massa: cala linearmente durante la combustione
        o.massa = t_motore > 0.0 ? d.massa - (d.massa - d.massa_vuota) * std::min(o.t / t_motore, 1.0) : d.massa;
        const double q = 0.5 * aria.rho * v * v;
        const double resistenza = q * area * d.cd(v / aria.a);
        const double f = spinta(d, o.t);
        double ax = (f - resistenza) * o.vx / v / o.massa, ay = (f - resistenza) * o.vy / v / o.massa;
        double az = (f - resistenza) * o.vz / v / o.massa - G0;
        // guida: navigazione proporzionale a = N'·Vc·ω×(direzione della linea di vista), perpendicolare alla velocità,
        // più la compensazione della gravità; limite di g; il cercatore vede solo dentro il suo cono
        o.guidato = false;
        if (d.guida != TipoGuida::nessuna && o.t >= d.ritardo && rif.valido) {
            const double rx = rif.x - o.x, ry = rif.y - o.y, rz = rif.z - o.z;
            const double r = std::max(std::sqrt(rx * rx + ry * ry + rz * rz), 1.0);
            const double coseno = (rx * o.vx + ry * o.vy + rz * o.vz) / (r * v);
            if (coseno >= std::cos(d.cono * GRADI)) {
                o.guidato = true;
                const double wx = rif.vx - o.vx, wy = rif.vy - o.vy, wz = rif.vz - o.vz;   // velocità relativa
                const double vc = -(rx * wx + ry * wy + rz * wz) / r;                    // velocità di chiusura
                // ω = (r × w) / r²
                const double ox = (ry * wz - rz * wy) / (r * r), oy = (rz * wx - rx * wz) / (r * r), oz = (rx * wy - ry * wx) / (r * r);
                // a = N'·Vc·(ω × r̂)
                const double ux = rx / r, uy = ry / r, uz = rz / r;
                double gx = d.navigazione * vc * (oy * uz - oz * uy);
                double gy = d.navigazione * vc * (oz * ux - ox * uz);
                double gz = d.navigazione * vc * (ox * uy - oy * ux) + G0;   // compensa la gravità
                // solo la parte perpendicolare alla velocità (le superfici non spingono in avanti)
                const double par = (gx * o.vx + gy * o.vy + gz * o.vz) / (v * v);
                gx -= par * o.vx;
                gy -= par * o.vy;
                gz -= par * o.vz;
                const double gm = std::sqrt(gx * gx + gy * gy + gz * gz), lim = d.g_max * G0;
                const double portanza = std::min(gm, lim);
                if (gm > lim) { gx *= lim / gm; gy *= lim / gm; gz *= lim / gm; }
                ax += gx;
                ay += gy;
                az += gz;
                // Polare parabolica Cd = Cd0 + k·Cl², con k dalla finezza massima: 1/(4·Cd0·f²). Senza, la bomba plana gratis per chilometri
                if (d.finezza_max > 0.0) {
                    const double cd0 = d.cd(v / aria.a), cl = portanza * o.massa / std::max(q * area, 1.0);
                    const double indotta = cl * cl / (4.0 * cd0 * d.finezza_max * d.finezza_max) * q * area / o.massa;
                    ax -= indotta * o.vx / v;
                    ay -= indotta * o.vy / v;
                    az -= indotta * o.vz / v;
                }
            }
        }
        const double px = o.x, py = o.y, pz = o.z;
        // Eulero semi-implicito: prima la velocità, poi la posizione
        o.vx += ax * h;
        o.vy += ay * h;
        o.vz += az * h;
        o.x += o.vx * h;
        o.y += o.vy * h;
        o.z += o.vz * h;
        o.t += h;
        // spoletta di prossimità: punto di massimo avvicinamento al bersaglio dentro il sotto-passo (moto relativo lineare)
        if (bersaglio.valido && d.spoletta == "prossimita" && o.t > d.ritardo) {
            const double sx = px - (bersaglio.x - bersaglio.vx * h), sy = py - (bersaglio.y - bersaglio.vy * h),
                         sz = pz - (bersaglio.z - bersaglio.vz * h);
            const double dx = (o.x - bersaglio.x) - sx, dy = (o.y - bersaglio.y) - sy, dz = (o.z - bersaglio.z) - sz;
            const double dd = dx * dx + dy * dy + dz * dz;
            const double tt = dd > 0 ? std::clamp(-(sx * dx + sy * dy + sz * dz) / dd, 0.0, 1.0) : 1.0;
            const double cx = sx + dx * tt, cy = sy + dy * tt, cz = sz + dz * tt;
            const double dist = std::sqrt(cx * cx + cy * cy + cz * cz);
            o.distanza_minima = std::min(o.distanza_minima, dist);
            if (dist <= d.raggio_spoletta) {
                o.esito = EsitoOrdigno::esploso_prossimita;
                o.ex = px + (o.x - px) * tt;
                o.ey = py + (o.y - py) * tt;
                o.ez = pz + (o.z - pz) * tt;
                return;
            }
        }
        if (o.z <= terreno.quota(o.x, o.y)) {
            o.esito = EsitoOrdigno::esploso_impatto;
            o.ex = o.x;
            o.ey = o.y;
            o.ez = terreno.quota(o.x, o.y);
            return;
        }
        if (o.t > d.tempo_max) o.esito = EsitoOrdigno::perso;
    }
}

std::array<double, 3> Balistica::impatto_balistico(const DatiArma& d, std::array<double, 3> pos, std::array<double, 3> vel,
                                                   const Terreno& terreno, double* tempo) {
    Ordigno o;
    DatiArma senza = d;
    senza.guida = TipoGuida::nessuna;
    senza.spoletta = "impatto";
    o.d = &senza;
    o.x = pos[0]; o.y = pos[1]; o.z = pos[2];
    o.vx = vel[0]; o.vy = vel[1]; o.vz = vel[2];
    o.massa = d.massa;
    const Riferimento nessuno;
    for (int i = 0; i < 120 * 10 && o.esito == EsitoOrdigno::in_volo; ++i) Balistica::avanza(o, 0.1, nessuno, nessuno, terreno);
    if (tempo) *tempo = o.t;
    return {o.ex, o.ey, o.ez};
}

// --- la 0.73 ---

Aria Ambiente::aria(double z) const {
    Aria a = isa(z);
    if (!temperatura.x.empty()) {
        a.t = temperatura(z);
        a.rho = a.p / (R_ARIA * a.t);
        a.a = std::sqrt(1.4 * R_ARIA * a.t);
    }
    return a;
}

void Ambiente::vento(double h_suolo, double& e, double& n) const {
    e = vento_est.x.empty() ? 0.0 : vento_est(h_suolo);
    n = vento_nord.x.empty() ? 0.0 : vento_nord(h_suolo);
}

double s_young_suolo(int tipo) {
    // Suolo: campi, prati, latifoglie, conifere, acqua, abitato, industria, roccia. Dossier 16 §2.9 (Young 1997, tab. 4-2):
    // terreno vegetale e limo umidi 10–20, riporto 8–10, roccia e calcestruzzo sotto 5. I valori per cella sono STIMA [B]
    static constexpr double S[] = {12.0, 10.0, 10.0, 8.0, 10.0, 6.0, 3.0, 2.0};
    return S[std::clamp(tipo, 0, 7)];
}

double young_percorso(double m, double area, double v, double s, double naso) {
    if (v <= 0.0 || m <= 0.0 || area <= 0.0) return 0.0;
    // penetratori leggeri: K_h per roccia e calcestruzzo (S sotto 5), K_s per i suoli (dossier 16 §2.9)
    const double k = s < 5.0 ? (m < 182.0 ? 0.46 * std::pow(m, 0.15) : 1.0) : (m < 27.0 ? 0.27 * std::pow(m, 0.4) : 1.0);
    const double ma = std::pow(m / area, 0.7);
    if (v < 61.0) return 0.0008 * s * naso * k * ma * std::log(1.0 + 2.15e-4 * v * v);
    return 0.000018 * s * naso * k * ma * (v - 30.5);
}

namespace {

struct Stato6 {
    double x, y, z, vx, vy, vz;
};

// Quanta strada fa in τ secondi un corpo che entra a v in uno strato dove si ferma in D metri, con decelerazione
// costante (STIMA: Young dà solo il percorso, v² cala in proporzione); e quanto tempo per uscire da uno strato spesso `sp`
double strada(double v, double d, double tau) {
    if (d <= 0.0) return 0.0;
    const double t_fermo = 2.0 * d / v;
    return tau >= t_fermo ? d : v * tau - v * v * tau * tau / (4.0 * d);
}

constexpr double J_UNCINO = 0.7;               // il percorso nel suolo piega verso l'alto: profondità ≈ 0,7 di quella diritta (dossier 16 §2.9) [B]
constexpr double PROFONDITA_ACQUA_M = 3.0;     // fiumi e laghi del settore: STIMA [B]
constexpr double CD_ACQUA = 0.3;               // la bomba in acqua: STIMA [B]
constexpr double CORSA_DENTRO_MAX_M = 30.0;    // dentro un corpo, oltre la parete: STIMA

// Il contatto: secondo la spoletta, lo scoppio subito, l'ordigno inerte, oppure fermo dove scoppierà a ritardo
void contatto(Ordigno& o, std::array<double, 3> p, std::array<double, 3> v, Superficie sup, const Urto* urto, const Terreno* terreno) {
    const DatiArma& d = *o.d;
    const double vel = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    o.superficie = sup;
    o.v_impatto = vel;
    o.ex = p[0], o.ey = p[1], o.ez = p[2];
    o.x = p[0], o.y = p[1], o.z = p[2];
    o.vx = v[0], o.vy = v[1], o.vz = v[2];
    if (o.t < d.sp.armamento_s || o.percorso < d.sp.armamento_m) {
        o.esito = EsitoOrdigno::inerte;
        return;
    }
    if (d.sp.tipo != TipoSpoletta::ritardo) {
        o.esito = EsitoOrdigno::esploso_impatto;
        return;
    }
    // a ritardo: dove arriva prima che la spoletta scatti
    const double ux = vel > 0.0 ? v[0] / vel : 0.0, uy = vel > 0.0 ? v[1] / vel : 0.0, uz = vel > 0.0 ? v[2] / vel : -1.0;
    const double area = std::numbers::pi * d.diametro * d.diametro / 4.0;
    double tau = d.sp.ritardo, vv = vel;
    std::array<double, 3> q = p;
    const auto nel_suolo = [&](double s_young, double z_superficie) {
        const double dd = young_percorso(o.massa, area, vv, s_young, d.naso);
        const double s = strada(vv, dd, tau);
        q = {q[0] + ux * s, q[1] + uy * s, q[2] + uz * s * J_UNCINO};
        o.profondita = std::max(0.0, z_superficie - q[2]);
    };
    if (sup == Superficie::acqua) {
        // in acqua la resistenza frena come v²: v = v0·e^(−s/λ); in fondo, sul fondale
        const double lambda = 2.0 * o.massa / (1000.0 * CD_ACQUA * area);
        double s = lambda * std::log(1.0 + vv * tau / lambda);
        const double fondo = PROFONDITA_ACQUA_M / std::max(-uz, 0.05);
        s = std::min(s, fondo);
        q = {q[0] + ux * s, q[1] + uy * s, q[2] + uz * s};
        o.profondita = p[2] - q[2];
    } else if ((sup == Superficie::tetto || sup == Superficie::parete) && urto) {
        const double dd = young_percorso(o.massa, area, vv, urto->s_young, d.naso);
        const double t_strato = dd > urto->spessore ? 2.0 * dd / vv * (1.0 - std::sqrt(1.0 - urto->spessore / dd)) : 1e18;
        if (tau <= t_strato) {
            const double s = strada(vv, dd, tau);   // resta nello strato
            q = {q[0] + ux * s, q[1] + uy * s, q[2] + uz * s};
            o.profondita = s;
        } else {
            // passa lo strato, vola dentro il corpo, e se arriva al pavimento entra nel suolo
            q = {q[0] + ux * urto->spessore, q[1] + uy * urto->spessore, q[2] + uz * urto->spessore};
            tau -= t_strato;
            vv *= std::sqrt(1.0 - urto->spessore / dd);
            o.dentro = true;
            const double al_pavimento = uz < -0.01 ? std::min((q[2] - urto->pavimento) / -uz, CORSA_DENTRO_MAX_M) : CORSA_DENTRO_MAX_M;
            if (vv * tau < al_pavimento) {
                q = {q[0] + ux * vv * tau, q[1] + uy * vv * tau, q[2] + uz * vv * tau};
            } else {
                q = {q[0] + ux * al_pavimento, q[1] + uy * al_pavimento, q[2] + uz * al_pavimento};
                tau -= al_pavimento / vv;
                if (q[2] <= urto->pavimento + 0.5) nel_suolo(s_young_suolo(5), urto->pavimento);   // sotto un edificio: riporto
            }
        }
    } else {
        const int tipo = terreno ? static_cast<int>(terreno->suolo_a(p[0], p[1])) : 1;
        nel_suolo(s_young_suolo(tipo), p[2]);
    }
    o.ex = q[0], o.ey = q[1], o.ez = q[2];
    o.x = q[0], o.y = q[1], o.z = q[2];
    o.vx = v[0], o.vy = v[1], o.vz = v[2];   // quella d'impatto: ferma, aspetta la spoletta
    o.fermo = true;
    o.t_scoppio = o.t + d.sp.ritardo;
}

// L'accelerazione del punto materiale (0.73): gravità, resistenza sull'aria relativa (vento dell'ambiente), freno, spinta, guida.
// L'aria e il vento sono quelli del punto all'inizio del sotto-passo, per i quattro stadi: in 1/120 s la quota cambia di qualche metro
struct Forze {
    const DatiArma& d;
    Aria aria;
    double we, wn;
    double area, t_motore;
    bool mancata;
    const Riferimento* rif;

    double massa(double t) const {
        if (t_motore <= 0.0) return d.massa;
        return d.massa - (d.massa - d.massa_vuota) * std::clamp((t - d.ritardo_accensione) / t_motore, 0.0, 1.0);
    }

    Stato6 operator()(double t, const Stato6& s, bool* guidato) const {
        const double rx = s.vx - we, ry = s.vy - wn, rz = s.vz;
        const double vr = std::max(std::sqrt(rx * rx + ry * ry + rz * rz), 1.0);
        const double m = massa(t);
        const double q = 0.5 * aria.rho * vr * vr;
        const double f = t >= d.ritardo_accensione ? spinta(d, t - d.ritardo_accensione) : 0.0;
        double cd = d.cd(vr / aria.a);
        if (f > 0.0) cd += d.cd_motore_acceso;
        double resistenza = q * area * std::max(cd, 0.0);
        if (d.frenata.presente && !mancata && t >= d.frenata.apertura) {
            const double aperto = d.frenata.piena > 0.0 ? std::min((t - d.frenata.apertura) / d.frenata.piena, 1.0) : 1.0;
            resistenza += q * d.frenata.area * d.frenata.cd * aperto;
        }
        Stato6 k{s.vx, s.vy, s.vz, (f - resistenza) * rx / vr / m, (f - resistenza) * ry / vr / m, (f - resistenza) * rz / vr / m - G0};
        // guida: la stessa legge della 0.72, sulla velocità rispetto al suolo
        if ((guida_attiva(d.guida) || guida_cercatore(d.guida) || guida_linea(d.guida)) && t >= d.ritardo && rif && rif->valido) {
            const double v = std::max(std::sqrt(s.vx * s.vx + s.vy * s.vy + s.vz * s.vz), 1.0);
            const double lx = rif->x - s.x, ly = rif->y - s.y, lz = rif->z - s.z;
            const double r = std::max(std::sqrt(lx * lx + ly * ly + lz * lz), 1.0);
            if ((lx * s.vx + ly * s.vy + lz * s.vz) / (r * v) >= std::cos(d.cono * GRADI)) {
                if (guidato) *guidato = true;
                const double wx = rif->vx - s.vx, wy = rif->vy - s.vy, wz = rif->vz - s.vz;
                const double vc = -(lx * wx + ly * wy + lz * wz) / r;
                const double ox = (ly * wz - lz * wy) / (r * r), oy = (lz * wx - lx * wz) / (r * r), oz = (lx * wy - ly * wx) / (r * r);
                const double ux = lx / r, uy = ly / r, uz = lz / r;
                double gx = d.navigazione * vc * (oy * uz - oz * uy);
                double gy = d.navigazione * vc * (oz * ux - ox * uz);
                double gz = d.navigazione * vc * (ox * uy - oy * ux) + G0;
                const double par = (gx * s.vx + gy * s.vy + gz * s.vz) / (v * v);
                gx -= par * s.vx;
                gy -= par * s.vy;
                gz -= par * s.vz;
                const double gm = std::sqrt(gx * gx + gy * gy + gz * gz), lim = d.g_max * G0;
                const double portanza = std::min(gm, lim);
                if (gm > lim) gx *= lim / gm, gy *= lim / gm, gz *= lim / gm;
                k.vx += gx;
                k.vy += gy;
                k.vz += gz;
                if (d.finezza_max > 0.0) {
                    const double cd0 = d.cd(vr / aria.a), cl = portanza * m / std::max(q * area, 1.0);
                    const double indotta = cl * cl / (4.0 * cd0 * d.finezza_max * d.finezza_max) * q * area / m;
                    k.vx -= indotta * rx / vr;
                    k.vy -= indotta * ry / vr;
                    k.vz -= indotta * rz / vr;
                }
            }
        }
        return k;
    }
};

Stato6 rk4(const Forze& f, double t, const Stato6& s, double h, bool* guidato) {
    const auto somma = [](const Stato6& a, const Stato6& k, double c) {
        return Stato6{a.x + k.x * c, a.y + k.y * c, a.z + k.z * c, a.vx + k.vx * c, a.vy + k.vy * c, a.vz + k.vz * c};
    };
    const Stato6 k1 = f(t, s, guidato);
    const Stato6 k2 = f(t + 0.5 * h, somma(s, k1, 0.5 * h), nullptr);
    const Stato6 k3 = f(t + 0.5 * h, somma(s, k2, 0.5 * h), nullptr);
    const Stato6 k4 = f(t + h, somma(s, k3, h), nullptr);
    const double c = h / 6.0;
    return {s.x + c * (k1.x + 2.0 * k2.x + 2.0 * k3.x + k4.x), s.y + c * (k1.y + 2.0 * k2.y + 2.0 * k3.y + k4.y),
            s.z + c * (k1.z + 2.0 * k2.z + 2.0 * k3.z + k4.z), s.vx + c * (k1.vx + 2.0 * k2.vx + 2.0 * k3.vx + k4.vx),
            s.vy + c * (k1.vy + 2.0 * k2.vy + 2.0 * k3.vy + k4.vy), s.vz + c * (k1.vz + 2.0 * k2.vz + 2.0 * k3.vz + k4.vz)};
}

// Il primo punto del segmento a → b sotto il terreno: frazione da 0 a 1, per bisezione (il suolo non è un piano)
double sotto_il_suolo(const Terreno& t, const Stato6& a, const Stato6& b) {
    const auto sopra = [&](double f) {
        const double x = a.x + (b.x - a.x) * f, y = a.y + (b.y - a.y) * f, z = a.z + (b.z - a.z) * f;
        return z - t.quota(x, y);
    };
    if (sopra(1.0) > 0.0) return 2.0;
    if (sopra(0.0) <= 0.0) return 0.0;
    double lo = 0.0, hi = 1.0;
    for (int i = 0; i < 24; ++i) {
        const double m = 0.5 * (lo + hi);
        (sopra(m) > 0.0 ? lo : hi) = m;
    }
    return hi;
}

// Un sotto-passo della 0.73 per un ordigno: integra, poi spolette e contatti nell'ordine in cui accadono
void sottopasso(Ordigno& o, const Forze& f, double h, const Riferimento& bersaglio, const Ambito& amb) {
    const DatiArma& d = *o.d;
    const Stato6 s0{o.x, o.y, o.z, o.vx, o.vy, o.vz};
    bool guidato = false;
    const Stato6 s1 = rk4(f, o.t, s0, h, &guidato);
    o.guidato = guidato;
    const double t0 = o.t;
    o.t += h;
    o.massa = f.massa(o.t);
    const auto punto = [&](double k) {
        return std::array<double, 3>{s0.x + (s1.x - s0.x) * k, s0.y + (s1.y - s0.y) * k, s0.z + (s1.z - s0.z) * k};
    };
    const auto velocita = [&](double k) {
        return std::array<double, 3>{s0.vx + (s1.vx - s0.vx) * k, s0.vy + (s1.vy - s0.vy) * k, s0.vz + (s1.vz - s0.vz) * k};
    };
    const double passo_m = std::sqrt((s1.x - s0.x) * (s1.x - s0.x) + (s1.y - s0.y) * (s1.y - s0.y) + (s1.z - s0.z) * (s1.z - s0.z));
    const double percorso0 = o.percorso;
    o.percorso += passo_m;
    const bool armata = o.t >= d.sp.armamento_s && o.percorso >= d.sp.armamento_m;
    // spoletta di prossimità: punto di massimo avvicinamento dentro il sotto-passo, come la 0.72
    if (bersaglio.valido && d.sp.tipo == TipoSpoletta::prossimita && armata) {
        const double sx = s0.x - (bersaglio.x - bersaglio.vx * h), sy = s0.y - (bersaglio.y - bersaglio.vy * h), sz = s0.z - (bersaglio.z - bersaglio.vz * h);
        const double dx = (s1.x - bersaglio.x) - sx, dy = (s1.y - bersaglio.y) - sy, dz = (s1.z - bersaglio.z) - sz;
        const double dd = dx * dx + dy * dy + dz * dz;
        const double tt = dd > 0 ? std::clamp(-(sx * dx + sy * dy + sz * dz) / dd, 0.0, 1.0) : 1.0;
        const double cx = sx + dx * tt, cy = sy + dy * tt, cz = sz + dz * tt;
        const double dist = std::sqrt(cx * cx + cy * cy + cz * cz);
        o.distanza_minima = std::min(o.distanza_minima, dist);
        if (dist <= d.sp.raggio) {
            const auto p = punto(tt);
            o.x = o.ex = p[0], o.y = o.ey = p[1], o.z = o.ez = p[2];
            o.esito = EsitoOrdigno::esploso_prossimita;
            return;
        }
    }
    // il primo contatto del segmento: il suolo o un corpo
    const Terreno& ter = *amb.terreno;
    double k_suolo = sotto_il_suolo(ter, s0, s1);
    Urto u;
    const bool corpo = amb.ostacoli && amb.ostacoli->primo({s0.x, s0.y, s0.z}, {s1.x, s1.y, s1.z}, u) && u.f <= std::min(k_suolo, 1.0);
    const double k_contatto = corpo ? u.f : k_suolo;
    // spoletta a quota (o il leader che tocca): prima del contatto
    if (d.sp.tipo == TipoSpoletta::quota && armata && k_contatto > 0.0) {
        const double v = std::max(std::sqrt(s1.vx * s1.vx + s1.vy * s1.vy + s1.vz * s1.vz), 1.0);
        const double soglia = std::max(d.sp.quota, d.frenata.leader * std::max(-s1.vz / v, 0.0));
        const double h0 = s0.z - ter.quota(s0.x, s0.y), h1 = s1.z - ter.quota(s1.x, s1.y);
        if (h1 <= soglia && h0 > soglia) {
            const double k = std::min((h0 - soglia) / (h0 - h1), k_contatto);
            const auto p = punto(k);
            o.x = o.ex = p[0], o.y = o.ey = p[1], o.z = o.ez = p[2];
            o.esito = EsitoOrdigno::esploso_impatto;
            return;
        }
    }
    if (k_contatto <= 1.0) {
        o.t = t0 + h * k_contatto;
        o.percorso = percorso0 + passo_m * k_contatto;
        const auto v = velocita(k_contatto);
        if (corpo) {
            contatto(o, {u.x, u.y, u.z}, v, u.superficie, &u, &ter);
        } else {
            const auto p = punto(k_contatto);
            const double zs = ter.quota(p[0], p[1]);
            contatto(o, {p[0], p[1], zs}, v, ter.suolo_a(p[0], p[1]) == Suolo::acqua ? Superficie::acqua : Superficie::suolo, nullptr, &ter);
        }
        return;
    }
    o.x = s1.x, o.y = s1.y, o.z = s1.z;
    o.vx = s1.vx, o.vy = s1.vy, o.vz = s1.vz;
    if (d.sp.autodistruzione > 0.0 && o.t >= d.sp.autodistruzione && armata) {
        o.ex = o.x, o.ey = o.y, o.ez = o.z;
        o.esito = EsitoOrdigno::autodistrutto;
        return;
    }
    if (o.t > d.tempo_max) o.esito = EsitoOrdigno::perso;
}

Forze forze(const DatiArma& d, const Ordigno& o, const Ambito& amb, bool mancata, const Riferimento* rif) {
    double we = 0.0, wn = 0.0;
    if (amb.ambiente) amb.ambiente->vento(o.z - amb.terreno->quota(o.x, o.y), we, wn);
    return {d, amb.ambiente ? amb.ambiente->aria(o.z) : isa(o.z), we, wn, std::numbers::pi * d.diametro * d.diametro / 4.0, tempo_motore(d), mancata, rif};
}

bool freno_mancato(const Ordigno& o) {
    if (!o.d->frenata.presente || o.d->frenata.p_mancata <= 0.0) return false;
    Casuale c(o.seme * 0x9e3779b97f4a7c15ull + 0x7310u);
    return c.uniforme() < o.d->frenata.p_mancata;
}

}  // namespace

void Balistica::avanza(Ordigno& o, double dt, const Riferimento& rif, const Riferimento& bersaglio, const Ambito& amb) {
    if (o.esito != EsitoOrdigno::in_volo) return;
    const DatiArma& d = *o.d;
    const int n = std::max(1, static_cast<int>(std::lround(dt / amb.sottopasso)));
    const double h = dt / n;
    const bool mancata = freno_mancato(o);
    for (int k = 0; k < n && o.esito == EsitoOrdigno::in_volo; ++k) {
        if (o.fermo) {
            o.t += h;
            if (o.t >= o.t_scoppio) o.esito = EsitoOrdigno::esploso_impatto;
            continue;
        }
        sottopasso(o, forze(d, o, amb, mancata, &rif), h, bersaglio, amb);
    }
}

std::array<double, 3> Balistica::impatto_balistico(const DatiArma& d, std::array<double, 3> pos, std::array<double, 3> vel, const Ambito& amb,
                                                   double* tempo) {
    Ordigno o;
    DatiArma senza = d;
    senza.guida = TipoGuida::nessuna;
    senza.sp = {};
    o.d = &senza;
    o.x = pos[0]; o.y = pos[1]; o.z = pos[2];
    o.vx = vel[0]; o.vy = vel[1]; o.vz = vel[2];
    o.massa = d.massa;
    // la previsione: RK4 a 1/30 s, senza i corpi del mondo. Sulla caduta di una KAB sbaglia di centimetri, e costa meno dell'Eulero a 1/240 della 0.72
    Ambito a = amb;
    a.ostacoli = nullptr;
    a.sottopasso = std::max(amb.sottopasso, 1.0 / 30.0);
    const Riferimento nessuno;
    for (int i = 0; i < 120 * 10 && o.esito == EsitoOrdigno::in_volo; ++i) Balistica::avanza(o, 0.1, nessuno, nessuno, a);
    if (tempo) *tempo = o.t;
    return {o.ex, o.ey, o.ez};
}

int Proietti::tipo(const DatiArma* d) {
    for (std::size_t i = 0; i < tipi_.size(); ++i)
        if (tipi_[i] == d) return static_cast<int>(i);
    tipi_.push_back(d);
    return static_cast<int>(tipi_.size() - 1);
}

int Proietti::spara(int tipo, std::array<double, 3> pos, std::array<double, 3> vel) {
    const int id = prossimo_++;
    colpi_.push_back({pos[0], pos[1], pos[2], vel[0], vel[1], vel[2], 0.0, 0.0, id, static_cast<std::uint16_t>(tipo)});
    return id;
}

void Proietti::avanza(double dt, const Ambito& amb, std::vector<ColpoProietto>& arrivati) {
    const int n = std::max(1, static_cast<int>(std::lround(dt / amb.sottopasso)));
    const double h = dt / n;
    const Riferimento nessuno;
    std::size_t tenuti = 0;
    for (std::size_t i = 0; i < colpi_.size(); ++i) {
        Colpo c = colpi_[i];
        const DatiArma& d = *tipi_[c.tipo];
        Ordigno o;
        o.d = &d;
        o.id = c.id;
        o.x = c.x, o.y = c.y, o.z = c.z, o.vx = c.vx, o.vy = c.vy, o.vz = c.vz, o.t = c.t, o.percorso = c.percorso;
        o.massa = d.massa;
        for (int k = 0; k < n && o.esito == EsitoOrdigno::in_volo && !o.fermo; ++k) {
            sottopasso(o, forze(d, o, amb, false, &nessuno), h, nessuno, amb);
        }
        if (o.esito == EsitoOrdigno::in_volo && !o.fermo) {
            colpi_[tenuti++] = {o.x, o.y, o.z, o.vx, o.vy, o.vz, o.t, o.percorso, c.id, c.tipo};
            continue;
        }
        ColpoProietto a;
        a.id = c.id;
        a.dati = c.tipo;
        a.esito = o.fermo ? EsitoOrdigno::esploso_impatto : o.esito;
        a.superficie = o.superficie;
        a.x = o.ex, a.y = o.ey, a.z = o.ez;
        a.vx = o.vx, a.vy = o.vy, a.vz = o.vz;
        a.t = o.fermo ? o.t_scoppio : o.t;
        a.profondita = o.profondita;
        a.dentro = o.dentro;
        arrivati.push_back(a);
    }
    colpi_.resize(tenuti);
}

bool Proietti::togli(int id) {
    const auto it = std::find_if(colpi_.begin(), colpi_.end(), [id](const Colpo& c) { return c.id == id; });
    if (it == colpi_.end()) return false;
    colpi_.erase(it);
    return true;
}

double sovrappressione_kpa(double W_kg, double R_m) {
    if (W_kg <= 0.0) return 0.0;
    const double Z = std::max(R_m / std::cbrt(W_kg), 0.2);
    if (Z > 198.5) return 0.0;
    const double L = std::log(Z);
    if (Z <= 2.9) return std::exp(7.2106 + L * (-2.1069 + L * (-0.3229 + L * (0.1117 + L * 0.0685))));
    if (Z <= 23.8) return std::exp(7.5938 + L * (-3.0523 + L * (0.40977 + L * (0.0261 + L * -0.01267))));
    return std::exp(6.0536 + L * -1.4066);
}

}  // namespace prizrak
