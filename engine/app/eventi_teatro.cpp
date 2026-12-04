#include "eventi_teatro.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <stdexcept>

#include "nucleo/terreno.hpp"
#include "sole.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {
std::uint64_t mescola(std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}
constexpr double SOSNA_LAT = 50.810, SOSNA_LON = 10.840;   // dossier 26
}  // namespace

double caso_evento(std::uint64_t seme, int giorno, int contatore, GenereEventoTeatro genere, int k) {
    // prima il genere, poi il resto: due generi non condividono mai un'estrazione, qualunque siano giorno, contatore e k
    const std::uint64_t a = mescola(seme ^ 0x0E7E0880ull, static_cast<std::uint64_t>(genere) * 0x100000001B3ull);
    const std::uint64_t b = mescola(a, (static_cast<std::uint64_t>(static_cast<std::uint32_t>(giorno)) << 32) | static_cast<std::uint32_t>(contatore));
    return static_cast<double>(mescola(b, static_cast<std::uint64_t>(k) + 1u) >> 11) * 0x1.0p-53;
}

std::uint64_t seme_da_nome(const std::string& nome) {
    std::uint64_t h = 1469598103934665603ull;
    for (const char c : nome) h = (h ^ static_cast<unsigned char>(c)) * 1099511628211ull;
    return h;
}

double alba_s(int giorno_anno) {
    // dal buio verso il giorno, a passi d'un minuto: il primo minuto col Sole sopra i −6°
    for (int m = 2 * 60; m < 11 * 60; ++m)
        if (posizione_sole(giorno_anno, m / 60.0, SOSNA_LAT, SOSNA_LON).el_gradi >= -6.0) return m * 60.0;
    return 6.0 * 3600.0;
}

double tramonto_s(int giorno_anno) {
    // dal pomeriggio verso il buio: il primo minuto col Sole sotto lo 0°
    for (int m = 13 * 60; m < 22 * 60; ++m)
        if (posizione_sole(giorno_anno, m / 60.0, SOSNA_LAT, SOSNA_LON).el_gradi < 0.0) return m * 60.0;
    return 18.0 * 3600.0;
}

std::string EventiTeatro::riga_briefing() const {
    char b[96];
    if (allarme_generale) {
        const int m = static_cast<int>(allarme_ora_s / 60.0);
        std::snprintf(b, sizeof b, "ALLARME GENERALE, %02d:%02d:|CIELO PIENO DEI NOSTRI.", m / 60 % 24, m % 60);
        return b;
    }
    if (rinviata()) return "RINVIATA DI UNA NOTTE:|INCHIESTA SU UN DISTURBO.";
    if (radio_agitate()) return "DISTURBO RADIO IN BASE:|ORDINI SOLO CON AUTENTICA.";
    return {};
}

const char* nome_guasto(GuastoCisterna g) {
    switch (g) {
        case GuastoCisterna::niente: return "nessuno";
        case GuastoCisterna::non_parte: return "non parte";
        case GuastoCisterna::rientra: return "rientra in trasferta";
        case GuastoCisterna::tubo: return "il tubo non si svolge";
        case GuastoCisterna::valvola: return "la valvola non apre";
        case GuastoCisterna::giunzione: return "cherosene dalla giunzione";
        case GuastoCisterna::luce: return "una luce del contenitore spenta";
    }
    return "?";
}

namespace {
// 0.91: l'ora dell'incontro, «10.52»
std::string ora_corta(double s) {
    char b[16];
    const int m = static_cast<int>(std::lround(s / 60.0));
    std::snprintf(b, sizeof b, "%02d.%02d", m / 60 % 24, m % 60);
    return b;
}
}  // namespace

std::string OrdineVolo::frase(const DatiEventi& d, bool disturbata) const {
    std::string r = d.comando + ": " + d.pilota + ", ";
    char b[48];
    // 0.91: l'appuntamento con la cisterna (docs/11 §6.8): frasi composte, dichiarate
    const std::string cis = "CISTERNA " + (nominativo_cisterna.empty() ? std::string("548") : nominativo_cisterna);
    switch (forma) {
        case Forma::richiamo: r += appuntamento ? cis + " NON DISPONIBILE, RIENTRARE ALLA BASE" : std::string("RIENTRARE ALLA BASE"); break;
        case Forma::appuntamento:
            if (cosa == Appuntamento::sposta) r += "APPUNTAMENTO SPOSTATO: " + cis + " ALLE " + ora_corta(ora_s);
            else if (cosa == Appuntamento::quota) r += cis + " A " + std::to_string(static_cast<int>(std::lround(quota_m))) + " METRI, NUBI ALLA QUOTA DEL FOGLIO";
            else r += cis + " IN ZONA, APPUNTAMENTO CONFERMATO";
            break;
        case Forma::attesa:
            std::snprintf(b, sizeof b, "ATTENDERE SUL POSTO %d MINUTI", std::max(static_cast<int>(std::lround(durata_s / 60.0)), 1));
            r += b;
            break;
        case Forma::prosegui: r += "PROSEGUIRE"; break;
        case Forma::avviso: {
            // 0.96: un avviso con le sue due righe per il vetro, divise da «|»: nella frase intera la sbarra è uno spazio
            std::string t = testo;
            std::replace(t.begin(), t.end(), '|', ' ');
            return d.comando + ": " + t;
        }
    }
    if (disturbata) return r + "… DISTURBATO, L'AUTENTICA NON SI CAPISCE";
    if (!autentico && senza_autentica) return r + ". SENZA AUTENTICA";
    std::snprintf(b, sizeof b, ". AUTENTICO SFIDA %d: %04d", sfida, codice);
    return r + b;
}

std::vector<std::string> OrdineVolo::breve(bool disturbata) const {
    char b[32];
    std::string r1;
    switch (forma) {
        case Forma::richiamo: r1 = "RIENTRARE"; break;   // 0.91: anche l'appuntamento annullato: il perché sta nella frase intera
        case Forma::appuntamento:
            if (cosa == Appuntamento::sposta) r1 = "CISTERNA " + ora_corta(ora_s);
            else if (cosa == Appuntamento::quota) r1 = "CISTERNA " + std::to_string(static_cast<int>(std::lround(quota_m))) + " M";
            else r1 = "CISTERNA IN ZONA";
            break;
        case Forma::attesa:
            std::snprintf(b, sizeof b, "ATTENDERE %d MIN", std::max(static_cast<int>(std::lround(durata_s / 60.0)), 1));
            r1 = b;
            break;
        case Forma::prosegui: r1 = "PROSEGUIRE"; break;
        case Forma::avviso:
            if (const std::size_t k = testo.find('|'); k != std::string::npos) return {testo.substr(0, k), testo.substr(k + 1)};   // 0.96
            return {"COMANDO: SOLO", "CON L'AUTENTICA"};
    }
    if (disturbata) return {r1, "AUTENTICA PERSA"};
    if (!autentico && senza_autentica) return {r1, "SENZA AUTENTICA"};
    std::snprintf(b, sizeof b, "AUT. %d: %04d", sfida, codice);
    return {r1, b};
}

std::string FattoCopertura::riga() const {
    const std::string che = std::string(decollo ? "Decollo" : "Atterraggio") + (ora.empty() ? std::string() : " alle " + ora);
    if (reparto_in_volo) return che + " col reparto di copertura in volo: attività normale per chi guarda.";
    if (osservatori == 0) return che + " a campo fermo: nessuno a portata di vista.";
    return che + " a campo fermo, visto dal corridoio di Berlino (" + primo + (osservatori > 1 ? " e altri " + std::to_string(osservatori - 1) : "") + "): resta fra le prove.";
}

EventiTeatro genera_eventi(const DatiEventi& d, std::uint64_t seme_teatro, std::uint64_t seme_sortita, int giorno, int contatore, Gradino g, bool missione_vera, bool firma_089) {
    using E = GenereEventoTeatro;
    EventiTeatro e;
    const auto k = static_cast<std::size_t>(g);
    // --- del giorno: il contatore non c'entra, è lo stesso giorno per ogni sortita ---
    if (caso_evento(seme_teatro, giorno, 0, E::allarme_generale, 0) < d.p_allarme_generale[k]) {
        e.allarme_generale = true;
        e.allarme_ora_s = alba_s(giorno) + 60.0 * (d.dopo_alba_min[0] + (d.dopo_alba_min[1] - d.dopo_alba_min[0]) * caso_evento(seme_teatro, giorno, 0, E::allarme_generale, 1));
    }
    if (caso_evento(seme_teatro, giorno, 0, E::falso_allarme, 0) < d.p_falso_allarme[k]) {
        e.falso_allarme = true;
        e.forma_falso = caso_evento(seme_teatro, giorno, 0, E::falso_allarme, 1) < d.rinvio ? EventiTeatro::Falso::rinvio : EventiTeatro::Falso::radio_agitate;
        const double u = caso_evento(seme_teatro, giorno, 0, E::falso_allarme, 2);
        e.agitate = e.forma_falso != EventiTeatro::Falso::radio_agitate ? EventiTeatro::Agitate::niente
                    : u < d.agitate_attesa ? EventiTeatro::Agitate::attesa
                    : u < d.agitate_attesa + d.agitate_falso ? EventiTeatro::Agitate::richiamo_falso : EventiTeatro::Agitate::niente;
        if (e.agitate != EventiTeatro::Agitate::niente)
            e.frazione_agitate = d.frazione_agitate[0] + (d.frazione_agitate[1] - d.frazione_agitate[0]) * caso_evento(seme_teatro, giorno, 0, E::falso_allarme, 3);
        if (e.agitate == EventiTeatro::Agitate::attesa) e.attesa_s = d.attesa_s[0] + (d.attesa_s[1] - d.attesa_s[0]) * caso_evento(seme_teatro, giorno, 0, E::falso_allarme, 4);
        if (e.agitate == EventiTeatro::Agitate::richiamo_falso) e.falso_senza_autentica = caso_evento(seme_teatro, giorno, 0, E::falso_allarme, 5) < 0.5;
    }
    // 0.89: l'aereo leggero smarrito, dalla sua serie (il genere 4): le estrazioni qui sopra non lo vedono. Del giorno, come l'allarme
    if (firma_089 && !d.smarrito_ingressi.empty() && caso_evento(seme_teatro, giorno, 0, E::aereo_smarrito, 0) < d.p_smarrito[k]) {
        e.smarrito = true;
        const double m0 = d.smarrito_tramonto_min[0], m1 = d.smarrito_tramonto_min[1];
        e.smarrito_ora_s = tramonto_s(giorno) + 60.0 * (m0 + (m1 - m0) * caso_evento(seme_teatro, giorno, 0, E::aereo_smarrito, 1));
        e.smarrito_ingresso = static_cast<int>(caso_evento(seme_teatro, giorno, 0, E::aereo_smarrito, 2) * static_cast<double>(d.smarrito_ingressi.size())) % static_cast<int>(d.smarrito_ingressi.size());
        e.smarrito_u = caso_evento(seme_teatro, giorno, 0, E::aereo_smarrito, 3);
    }
    // --- della sortita: una missione vera, mai un esercizio ---
    if (missione_vera && caso_evento(seme_sortita, giorno, contatore, E::annullamento, 0) < d.p_annullamento[k]) {
        e.annullata = true;
        e.in_pista = caso_evento(seme_sortita, giorno, contatore, E::annullamento, 1) < d.in_pista;
        e.frazione = d.frazione_annullata[0] + (d.frazione_annullata[1] - d.frazione_annullata[0]) * caso_evento(seme_sortita, giorno, contatore, E::annullamento, 2);
    }
    return e;
}

EventiCisterna genera_cisterna(const DatiEventi& d, std::uint64_t seme_sortita, int giorno, int contatore, bool notte) {
    using E = GenereEventoTeatro;
    EventiCisterna c;
    c.c_e = true;
    const auto u = [&](int k) { return caso_evento(seme_sortita, giorno, contatore, E::cisterna, k); };
    // un guasto al più, in quest'ordine: le probabilità si sommano (tutte piccole)
    const double x = u(0);
    double soglia = 0.0;
    const std::pair<GuastoCisterna, double> scala[] = {{GuastoCisterna::non_parte, d.cis_non_parte}, {GuastoCisterna::rientra, d.cis_rientra}, {GuastoCisterna::tubo, d.cis_tubo},
                                                        {GuastoCisterna::valvola, d.cis_valvola},     {GuastoCisterna::giunzione, d.cis_giunzione}, {GuastoCisterna::luce, notte ? d.cis_luce : 0.0}};
    for (const auto& [g, p] : scala) {
        soglia += p;
        if (x < soglia) {
            c.guasto = g;
            break;
        }
    }
    c.frazione = 0.15 + 0.7 * u(1);
    c.luce = static_cast<int>(u(2) * 3.0) % 3;
    c.passa_s = 60.0 * (d.cis_passa_min[0] + (d.cis_passa_min[1] - d.cis_passa_min[0]) * u(3));
    if (c.guasto != GuastoCisterna::non_parte && u(4) < d.cis_sposta) c.sposta_s = 60.0 * std::round(d.cis_sposta_min[0] + (d.cis_sposta_min[1] - d.cis_sposta_min[0]) * u(5));
    return c;
}

bool forza_evento(EventiTeatro& e, const std::string& che_cosa) {
    // «nome[:numero[:numero]]»
    std::vector<std::string> p;
    for (std::size_t i = 0; i <= che_cosa.size();) {
        const std::size_t j = std::min(che_cosa.find(':', i), che_cosa.size());
        p.push_back(che_cosa.substr(i, j - i));
        i = j + 1;
    }
    const auto numero = [&p](std::size_t i, double serie) { return p.size() > i && !p[i].empty() ? std::atof(p[i].c_str()) : serie; };
    const std::string& n = p[0];
    if (n == "niente") e = EventiTeatro{};
    else if (n == "annullata_pista") e.annullata = true, e.in_pista = true;
    else if (n == "annullata_volo") e.annullata = true, e.in_pista = false, e.frazione = numero(1, 0.3);
    else if (n == "richiamo_falso" || n == "richiamo_codice_sbagliato") {
        e.falso_allarme = true, e.forma_falso = EventiTeatro::Falso::radio_agitate, e.agitate = EventiTeatro::Agitate::richiamo_falso;
        e.frazione_agitate = numero(1, 0.3), e.falso_senza_autentica = n == "richiamo_falso";
    } else if (n == "attesa") {
        e.falso_allarme = true, e.forma_falso = EventiTeatro::Falso::radio_agitate, e.agitate = EventiTeatro::Agitate::attesa;
        e.frazione_agitate = numero(1, 0.3), e.attesa_s = numero(2, 120.0);
    } else if (n == "rinvio") e.falso_allarme = true, e.forma_falso = EventiTeatro::Falso::rinvio, e.agitate = EventiTeatro::Agitate::niente;
    else if (n == "radio_agitate") e.falso_allarme = true, e.forma_falso = EventiTeatro::Falso::radio_agitate, e.agitate = EventiTeatro::Agitate::niente;
    else if (n == "senza_copertura") e.senza_copertura = true;
    else if (n == "allarme_generale") e.allarme_generale = true, e.allarme_ora_s = numero(1, -1.0) * 3600.0;   // negativa: chi la applica mette l'alba del giorno
    else if (n == "aereo_smarrito") {
        // negativa: chi la applica mette la sua (il foglio di P18: tanto dopo la partenza)
        e.smarrito = true, e.smarrito_ora_s = numero(1, -1.0) * 3600.0, e.smarrito_ingresso = static_cast<int>(numero(2, 0.0)), e.smarrito_u = 0.5;
    }
    // 0.91: la cisterna (contano solo per un foglio col rifornimento: c_e lo mette chi prepara il volo)
    else if (n == "cisterna_regolare") e.cisterna.guasto = GuastoCisterna::niente, e.cisterna.sposta_s = 0.0, e.cisterna.annullo_falso = false;
    else if (n == "cisterna_non_parte") e.cisterna.guasto = GuastoCisterna::non_parte, e.cisterna.sposta_s = 0.0;
    else if (n == "cisterna_rientra") e.cisterna.guasto = GuastoCisterna::rientra, e.cisterna.frazione = std::clamp(numero(1, 0.5), 0.0, 1.0);
    else if (n == "cisterna_tubo") e.cisterna.guasto = GuastoCisterna::tubo;
    else if (n == "cisterna_valvola") e.cisterna.guasto = GuastoCisterna::valvola;
    else if (n == "cisterna_giunzione") e.cisterna.guasto = GuastoCisterna::giunzione;
    else if (n == "cisterna_luce") e.cisterna.guasto = GuastoCisterna::luce, e.cisterna.luce = std::clamp(static_cast<int>(numero(1, 0.0)), 0, 2);
    else if (n == "cisterna_sposta") e.cisterna.sposta_s = 60.0 * numero(1, 15.0);
    else if (n == "cisterna_annullo_falso") e.cisterna.annullo_falso = true;
    else return false;
    return true;
}

DatiEventi DatiEventi::carica(const std::string& file, const Terreno* terreno) {
    DatiEventi d;
    d.antenne_geo = {{51.0, 11.3, 400.0}};
    if (std::filesystem::exists(file)) {
        toml::table t;
        try {
            t = toml::parse_file(file);
        } catch (const toml::parse_error& e) {
            throw std::runtime_error(file + ": riga " + std::to_string(e.source().begin.line) + ": " + std::string(e.description()));
        }
        const auto lista = [](const toml::node_view<toml::node>& n, auto& dove) {
            if (const auto* a = n.as_array())
                for (std::size_t i = 0; i < dove.size() && i < a->size(); ++i) dove[i] = (*a)[i].value_or(dove[i]);
        };
        lista(t["annullamento"]["probabilita"], d.p_annullamento);
        d.in_pista = t["annullamento"]["in_pista"].value_or(d.in_pista);
        lista(t["annullamento"]["frazione_volo"], d.frazione_annullata);
        lista(t["falso_allarme"]["probabilita"], d.p_falso_allarme);
        d.rinvio = t["falso_allarme"]["rinvio"].value_or(d.rinvio);
        d.agitate_attesa = t["falso_allarme"]["attesa"].value_or(d.agitate_attesa);
        d.agitate_falso = t["falso_allarme"]["richiamo_falso"].value_or(d.agitate_falso);
        lista(t["falso_allarme"]["attesa_s"], d.attesa_s);
        lista(t["falso_allarme"]["frazione_volo"], d.frazione_agitate);
        lista(t["allarme_generale"]["probabilita"], d.p_allarme_generale);
        lista(t["allarme_generale"]["dopo_alba_min"], d.dopo_alba_min);
        const auto c = t["comando"];
        d.comando = c["nominativo"].value_or(d.comando);
        d.pilota = c["pilota"].value_or(d.pilota);
        d.preimpostato = c["preimpostato"].value_or(d.preimpostato);
        d.khz = c["khz"].value_or(d.khz);
        if (const auto* a = c["antenne"].as_array()) {
            d.antenne_geo.clear();
            for (const auto& n : *a)
                if (const auto* q = n.as_array(); q && q->size() == 3) d.antenne_geo.push_back({(*q)[0].value_or(0.0), (*q)[1].value_or(0.0), (*q)[2].value_or(0.0)});
        }
        d.trasmissioni = c["trasmissioni"].value_or(d.trasmissioni);
        d.ogni_s = c["ogni_s"].value_or(d.ogni_s);
        d.grazia_s = c["grazia_s"].value_or(d.grazia_s);
        d.margine_m = c["margine_m"].value_or(d.margine_m);
        d.attesa_raggio_m = c["attesa_raggio_m"].value_or(d.attesa_raggio_m);
        d.pista_fermo_s = c["pista_fermo_s"].value_or(d.pista_fermo_s);
        const auto k = t["copertura"];
        d.missione_copertura = k["missione"].value_or(d.missione_copertura);
        d.vista_notte_m = k["vista_notte_m"].value_or(d.vista_notte_m);
        d.vista_giorno_m = k["vista_giorno_m"].value_or(d.vista_giorno_m);
        if (const auto* a = k["corridoi"].as_array()) {
            d.corridoi.clear();
            for (const auto& n : *a)
                if (const auto s = n.value<std::string>()) d.corridoi.push_back(*s);
        }
        // 0.89: l'aereo leggero smarrito
        const auto sm = t["aereo_smarrito"];
        lista(sm["probabilita"], d.p_smarrito);
        lista(sm["rispetto_al_tramonto_min"], d.smarrito_tramonto_min);
        if (const auto* a = sm["ingressi"].as_array()) {
            d.smarrito_ingressi.clear();
            for (const auto& n : *a)
                if (const auto* q = n.as_array(); q && q->size() == 2) d.smarrito_ingressi.push_back({(*q)[0].value_or(0.0), (*q)[1].value_or(0.0)});
        }
        d.smarrito_decollo_s = sm["elicotteri_dopo_s"].value_or(d.smarrito_decollo_s);
        d.smarrito_quota_m = sm["quota_m"].value_or(d.smarrito_quota_m);
        d.smarrito_attesa_dopo_s = sm["attesa_dopo_s"].value_or(d.smarrito_attesa_dopo_s);
        d.smarrito_rientro_dopo_s = sm["rientro_dopo_s"].value_or(d.smarrito_rientro_dopo_s);
        // 0.91: la cisterna del rifornimento
        const auto ci = t["cisterna"];
        d.cis_non_parte = ci["non_parte"].value_or(d.cis_non_parte);
        d.cis_rientra = ci["rientra"].value_or(d.cis_rientra);
        d.cis_tubo = ci["tubo"].value_or(d.cis_tubo);
        d.cis_valvola = ci["valvola"].value_or(d.cis_valvola);
        d.cis_giunzione = ci["giunzione"].value_or(d.cis_giunzione);
        d.cis_luce = ci["luce"].value_or(d.cis_luce);
        d.cis_sposta = ci["sposta"].value_or(d.cis_sposta);
        lista(ci["sposta_min"], d.cis_sposta_min);
        lista(ci["passa_min"], d.cis_passa_min);
        d.cis_conferma_prima_s = ci["conferma_prima_s"].value_or(d.cis_conferma_prima_s);
        d.cis_sposta_prima_s = ci["sposta_prima_s"].value_or(d.cis_sposta_prima_s);
        d.cis_tubo_dopo_s = ci["tubo_dopo_s"].value_or(d.cis_tubo_dopo_s);
        if (d.cis_non_parte + d.cis_rientra + d.cis_tubo + d.cis_valvola + d.cis_giunzione + d.cis_luce > 1.0 || d.cis_sposta < 0.0 || d.cis_sposta > 1.0)
            throw std::runtime_error(file + ": [cisterna] probabilita fuori da 0–1");
        for (const double p : d.p_smarrito)
            if (p < 0.0 || p > 1.0) throw std::runtime_error(file + ": [aereo_smarrito] probabilita fuori da 0–1");
        for (const double p : d.p_annullamento)
            if (p < 0.0 || p > 1.0) throw std::runtime_error(file + ": [annullamento] probabilita fuori da 0–1");
        if (d.preimpostato < 1 || d.preimpostato > 20) throw std::runtime_error(file + ": [comando] preimpostato fuori da 1–20");
        if (d.antenne_geo.empty()) throw std::runtime_error(file + ": [comando] senza antenne");
    }
    if (terreno)
        for (const auto& a : d.antenne_geo) {
            double x = 0.0, y = 0.0;
            terreno->metri(a[0], a[1], x, y);
            d.antenne.push_back({x, y, a[2]});
        }
    return d;
}

}  // namespace prizrak
