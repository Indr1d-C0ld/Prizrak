#include "fascicolo.hpp"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <stdexcept>

#include "eventi_teatro.hpp"
#include "testo.hpp"
#include "toml.hpp"

namespace prizrak {

namespace {

toml::table leggi(const std::string& file) {
    try {
        return toml::parse_file(file);
    } catch (const toml::parse_error& e) {
        throw std::runtime_error(file + ": " + std::string(e.description()));
    }
}

std::array<double, 2> coppia(const toml::node_view<const toml::node>& n, std::array<double, 2> prima) {
    if (const auto* a = n.as_array(); a && a->size() >= 2) {
        prima[0] = (*a)[0].value<double>().value_or(prima[0]);
        prima[1] = (*a)[1].value<double>().value_or(prima[1]);
    }
    return prima;
}

std::array<double, N_GRADINI> per_gradino(const toml::node_view<const toml::node>& n, std::array<double, N_GRADINI> prima, const std::string& file, const char* chiave) {
    if (!n) return prima;
    const auto* a = n.as_array();
    if (!a || a->size() != static_cast<std::size_t>(N_GRADINI)) throw std::runtime_error(file + ": «" + chiave + "» vuole quattro numeri, uno per gradino");
    for (int i = 0; i < N_GRADINI; ++i) prima[static_cast<std::size_t>(i)] = (*a)[static_cast<std::size_t>(i)].value<double>().value_or(prima[static_cast<std::size_t>(i)]);
    return prima;
}

std::uint64_t mescola(std::uint64_t a, std::uint64_t b) {
    std::uint64_t z = (a * 0x9E3779B97F4A7C15ull) ^ (b * 0xC2B2AE3D27D4EB4Full);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

// una delle forme d'una frase, sempre la stessa per lo stesso seme: il fascicolo cambia fra due voli, non fra due letture
const char* forma(std::uint64_t seme, std::uint64_t k, std::initializer_list<const char*> scelte) {
    const std::size_t n = scelte.size();
    return *(scelte.begin() + static_cast<std::ptrdiff_t>(mescola(seme ^ 0x0F4A5C1C0096ull, k) % n));
}

RigaFascicolo::Parte parte_di(const std::string& chi) {
    using P = RigaFascicolo::Parte;
    static const char* const EST[] = {"Mosca", "Wünsdorf", "ZGS", "Gruppo di forze", "Agenzia di stampa dell'est", "Radio dall'est", "Il governo dell'est", "Commissione dell'est"};
    static const char* const TERZI[] = {"", "Le due parti", "Inchiesta", "Chi viene creduto", "Le capitali", "Le compagnie", "Indagine", "Le agenzie"};
    for (const char* e : EST)
        if (chi == e) return P::est;
    for (const char* e : TERZI)
        if (chi == e) return P::terzi;
    return P::ovest;
}

const char* nome_chi(ParteProva p) { return p == ParteProva::nato ? "la NATO" : p == ParteProva::patto ? "il Patto" : "i civili"; }

std::string km(double m) { return numero(m / 1000.0, 0) + " km"; }

}  // namespace

DatiFascicolo DatiFascicolo::carica(const std::string& file) {
    DatiFascicolo d;
    if (!std::filesystem::exists(file)) return d;
    const toml::table t = leggi(file);
    if (const auto* p = t["incidente"].as_table()) {
        const auto& q = *p;
        d.p_incidente = per_gradino(q["p_giorno"], d.p_incidente, file, "p_giorno");
        d.incidente_ore = coppia(q["ore"], d.incidente_ore);
        if (const auto* a = q["missioni"].as_array()) {
            d.incidente_missioni.clear();
            for (const auto& n : *a)
                if (const auto s = n.value<std::string>()) d.incidente_missioni.push_back(*s);
        }
        d.prima_s = q["prima_s"].value_or(d.prima_s);
        d.dopo_s = q["dopo_s"].value_or(d.dopo_s);
        d.raggio_m = q["raggio_m"].value_or(d.raggio_m);
        d.settore_m = q["settore_m"].value_or(d.settore_m);
        d.tensione = q["tensione"].value_or(d.tensione);
        d.avviso_dopo_s = q["avviso_dopo_s"].value_or(d.avviso_dopo_s);
        if (d.prima_s < 0.0 || d.dopo_s <= 0.0 || d.raggio_m <= 0.0 || d.tensione < 0.0) throw std::runtime_error(file + ": [incidente] prima_s ≥ 0, dopo_s > 0, raggio_m > 0, tensione ≥ 0");
    }
    if (const auto* p = t["tempelhof"].as_table()) {
        d.p_tempelhof = per_gradino((*p)["p_giorno"], d.p_tempelhof, file, "p_giorno");
        d.tempelhof_ore = coppia((*p)["ore"], d.tempelhof_ore);
    }
    if (const auto* p = t["scorta"].as_table()) {
        const auto& q = *p;
        d.segui_min_m = q["segui_min_m"].value_or(d.segui_min_m);
        d.segui_max_m = q["segui_max_m"].value_or(d.segui_max_m);
        d.vicino_m = q["vicino_m"].value_or(d.vicino_m);
        d.minaccia_m = q["minaccia_m"].value_or(d.minaccia_m);
        d.minaccia_s = q["minaccia_s"].value_or(d.minaccia_s);
        if (d.segui_min_m < 0.0 || d.segui_max_m <= d.segui_min_m) throw std::runtime_error(file + ": [scorta] segui_min_m < segui_max_m");
    }
    return d;
}

EventiFascicolo genera_eventi_096(const DatiFascicolo& d, std::uint64_t seme_teatro, int giorno, Gradino g) {
    using E = GenereEventoTeatro;
    EventiFascicolo e;
    const auto k = static_cast<std::size_t>(g);
    // del giorno, come l'allarme generale e l'aereo smarrito: il contatore non c'entra
    if (caso_evento(seme_teatro, giorno, 0, E::incidente, 0) < d.p_incidente[k]) {
        e.incidente = true;
        e.incidente_ora_s = (d.incidente_ore[0] + (d.incidente_ore[1] - d.incidente_ore[0]) * caso_evento(seme_teatro, giorno, 0, E::incidente, 1)) * 3600.0;
        e.incidente_u = caso_evento(seme_teatro, giorno, 0, E::incidente, 2);
    }
    if (caso_evento(seme_teatro, giorno, 0, E::tempelhof, 0) < d.p_tempelhof[k]) {
        e.tempelhof = true;
        e.tempelhof_ora_s = (d.tempelhof_ore[0] + (d.tempelhof_ore[1] - d.tempelhof_ore[0]) * caso_evento(seme_teatro, giorno, 0, E::tempelhof, 1)) * 3600.0;
    }
    return e;
}

const char* nome_genere_accanto(FattoAccanto::Genere g) {
    switch (g) {
        case FattoAccanto::Genere::eco: return "un'eco non correlata";
        case FattoAccanto::Genere::emissione: return "un'emissione";
        case FattoAccanto::Genere::testimone: return "un testimone";
    }
    return "";
}

bool spiegazione_pulita(const std::vector<FattoAccanto>& accanto) { return accanto.empty(); }

const char* nome_parte_fascicolo(RigaFascicolo::Parte p) {
    switch (p) {
        case RigaFascicolo::Parte::ovest: return "CHE COSA DICE L'OCCIDENTE";
        case RigaFascicolo::Parte::est: return "CHE COSA DICE L'EST";
        case RigaFascicolo::Parte::terzi: return "CHE COSA DICONO GLI ALTRI";
        case RigaFascicolo::Parte::comando: return "CHE COSA SA IL NOSTRO COMANDO";
    }
    return "";
}

std::string ovest_dice(Negabilita n, bool prova_dal_sei) {
    if (prova_dal_sei || n == Negabilita::crisi) return "l'occidente ha in mano l'aereo o la sua immagine: il volo c'è stato";
    switch (n) {
        case Negabilita::piena: return "l'occidente tace: nessuno ha niente, il volo non c'è stato";
        case Negabilita::dubbi: return "l'occidente tace: qualcuno ha visto qualcosa, e non lo dice";
        case Negabilita::sospetto: return "l'occidente ne parla fra sé, non in pubblico: un sospetto nei rapporti";
        case Negabilita::attribuita: return "l'occidente protesta: una nota formale, il volo è attribuito";
        default: break;
    }
    return "";
}

std::vector<RigaFascicolo> componi_fascicolo(const FattiFascicolo& f) {
    using P = RigaFascicolo::Parte;
    std::vector<RigaFascicolo> r;
    const auto ora = [&f](double t) { return f.orologio ? f.orologio(t).substr(0, 5) : numero(t, 0) + " s"; };
    const auto riga = [&r](P p, double g, std::string chi, std::string testo, std::string fonte) { r.push_back({p, g, std::move(chi), std::move(testo), std::move(fonte)}); };
    const auto indizio = [&f](const std::string& chiave) -> const Indizio* {
        for (const Indizio& i : f.indizi)
            if (i.chiave == chiave) return &i;
        return nullptr;
    };
    // --- le conseguenze a giorni che il giudizio delle prove ha già (nodi 54, 95), con la loro fonte, divise per versione ---
    bool ovest = false, est = false;
    for (const Conseguenza& q : f.esito.dopo) {
        std::string fonte = q.fonte;
        if (const Indizio* i = q.fonte_chiave.empty() ? nullptr : indizio(q.fonte_chiave))
            fonte = "prova di grado " + std::to_string(i->grado) + " in mano a " + nome_chi(i->chi) + ", alle " + ora(i->t) + ": «" + i->testo + "»";
        if (fonte.empty()) fonte = q.testo == "nessuno ha niente in mano" ? "nessuna prova raccolta in questo volo" : "i fatti del volo (edifici colpiti, ore dei caccia in aria)";
        const P p = parte_di(q.chi);
        ovest |= p == P::ovest, est |= p == P::est;
        riga(p, q.giorno, q.chi, q.testo, fonte);
    }
    // --- T10, l'occhio di linea, come sfondo: un equipaggio civile che ha visto qualcosa, coi sensori che ci sono (nodi 51, 94) ---
    if (f.rapporti_isolati > 0) {
        riga(P::ovest, 1.0, "BFS", forma(f.seme, 1, {"un equipaggio di linea riferisce luci senza piano: una riga di routine fra le tante dell'anno",
                                                     "fra i rapporti degli equipaggi, uno parla d'un aereo spento: nessuno ci torna sopra"}),
             std::to_string(f.rapporti_isolati) + (f.rapporti_isolati == 1 ? " rapporto d'equipaggio isolato" : " rapporti d'equipaggio isolati") + ": nessuna traccia né allarme vicino (nodo 94)");
        ovest = true;
    }
    // --- T9, in forma ridotta: un fatto del giorno lontano dal teatro, spostato al 1986. Dove guarda il mondo quel giorno ---
    if (f.tempelhof) {
        riga(P::terzi, 0.2, "Le agenzie", forma(f.seme, 2, {"un aereo di linea dell'est atterra a Berlino Ovest, i caccia del Patto lo seguono fino al limite e non sparano",
                                                            "un volo dell'est cambia rotta verso Berlino Ovest: radio tese, caccia in volo, nessun colpo"}),
             "evento del giorno alle " + ora(f.tempelhof_t) + " (T9, spostato al 1986: i casi veri sono di quattro anni prima)");
        riga(P::terzi, 2.0, "Le capitali", "per giorni si parla di quello: l'attenzione è lì, e non altrove", "lo stesso evento del giorno");
    }
    // --- T11: l'incidente con allerta. Un aereo che conta è caduto da solo; l'inchiesta mette accanto all'ora dell'urto ciò che trova ---
    if (f.incidente) {
        const P suo = f.incidente_patto ? P::est : P::ovest, altro = f.incidente_patto ? P::ovest : P::est;
        const std::string fatto = "fatto del volo: " + f.incidente_chi + " caduto da solo alle " + ora(f.incidente_t) + (f.incidente_del_foglio ? " (dal foglio)" : " (evento del giorno)");
        riga(suo, 0.1, f.incidente_patto ? "Gruppo di forze" : "Comando alleato", "il trasporto " + f.incidente_chi + " è caduto alle " + ora(f.incidente_t) + (f.incidente_luogo.empty() ? "" : ", " + f.incidente_luogo) + ": la zona è chiusa, una commissione è in volo", fatto);
        riga(altro, 1.0, f.incidente_patto ? "Radio dall'ovest" : "Radio dall'est", forma(f.seme, 3, {"un aereo militare dell'altra parte è caduto: si ascolta, e non si dice niente", "un aereo militare dell'altra parte è caduto: per ora solo poche righe"}), fatto);
        if (spiegazione_pulita(f.accanto)) {
            riga(suo, 3.0, f.incidente_patto ? "Commissione dell'est" : "Inchiesta", "un cedimento a bordo; nessun altro in cielo vicino all'ora dell'urto. Il caso è chiuso",
                 "nessuna eco, emissione o testimone accanto all'ora dell'urto");
            riga(P::terzi, 10.0, "Chi viene creduto", "la commissione: l'inchiesta conclude ciò che è vero", "lo stesso: niente accanto all'ora dell'urto");
        } else {
            const FattoAccanto& a = f.accanto.front();
            riga(suo, 3.0, f.incidente_patto ? "Commissione dell'est" : "Inchiesta", "il rapporto tecnico: un cedimento a bordo", fatto);
            riga(suo, 4.0, f.incidente_patto ? "Commissione dell'est" : "Inchiesta",
                 "il rapporto di minoranza: " + std::string(nome_genere_accanto(a.genere)) + " alle " + ora(a.t) + ", che nessuno spiega",
                 std::string(nome_genere_accanto(a.genere)) + " del Prizrak (" + a.chi + ") alle " + ora(a.t) + ", a " + km(a.distanza_m) + " dal luogo dell'urto");
            riga(altro, 6.0, f.incidente_patto ? "Stampa" : "Agenzia di stampa dell'est", forma(f.seme, 4, {"si scrive d'un aereo che nessuno ha messo in volo", "si chiede chi altro fosse in cielo quella sera"}),
                 "il rapporto di minoranza, uscito dalla commissione");
            riga(P::terzi, 10.0, "Chi viene creduto", "nessuno potrà provare niente, e nessuno smetterà di crederlo", "il rapporto di minoranza");
        }
        riga(P::comando, 0.0, "Comando", f.incidente_distanza_m < 0.0 ? "all'ora dell'urto il Prizrak non era in volo" : "all'ora dell'urto il Prizrak era a " + km(f.incidente_distanza_m) + " dal luogo: non c'entra",
             "la telemetria del volo");
        int n = 0;
        for (const FattoAccanto& a : f.accanto) {
            if (n++ >= 4) break;
            riga(P::comando, 0.0, "Comando", "accanto all'ora dell'urto: " + std::string(nome_genere_accanto(a.genere)) + " alle " + ora(a.t) + " (" + a.chi + ")", "a " + km(a.distanza_m) + " dal luogo dell'urto");
        }
        if (f.accanto.size() > 4) riga(P::comando, 0.0, "Comando", "e altre " + std::to_string(f.accanto.size() - 4) + " cose accanto all'ora dell'urto", "lo stesso registro");
        ovest = est = true;
    }
    // --- T13: segui e riferisci. Ciò che si riferisce, e chi ha visto un'eco seguire un aereo di Stato ---
    if (f.scorta) {
        const auto mmss = [](double s) {
            const int q = static_cast<int>(s);
            return std::to_string(q / 60) + ":" + (q % 60 < 10 ? "0" : "") + std::to_string(q % 60);
        };
        riga(P::comando, 0.0, "Comando", "seguito " + f.scorta_chi + " per " + mmss(f.seguito_s) + " (chiesti " + mmss(f.chiesto_s) + ")", "l'IRST e la distanza, secondo per secondo");
        riga(P::comando, 0.0, "Comando", f.t_cella < 0.0 ? "mai dentro la sua cella" : "dentro la sua cella alle " + ora(f.t_cella) + ": per quel radar un'eco sola",
             f.t_cella < 0.0 ? "nessun radar dell'est ha avuto le due eco nella stessa cella" : f.cella_chi);
        if (f.avvicinati.empty()) riga(P::comando, 0.0, "Rapporto", "nessuno gli si è avvicinato mentre lo seguivamo", "i voli entro il raggio del rapporto, mentre lo si seguiva");
        for (std::size_t i = 0; i < f.avvicinati.size() && i < 4; ++i) riga(P::comando, 0.0, "Rapporto", "gli si è avvicinato " + f.avvicinati[i], "i voli entro il raggio del rapporto, mentre lo si seguiva");
        if (f.t_minaccia >= 0.0) {
            riga(P::est, 0.1, "ZGS", "un'eco ignota segue l'aereo di " + f.scorta_chi + ": allarme alla scorta", "eco ignota del Prizrak su " + f.minaccia_chi + " alle " + ora(f.t_minaccia));
            riga(P::est, 3.0, "Wünsdorf", "un'indagine: chi segue gli aerei dello stato maggiore", "la stessa eco");
            est = true;
        }
    }
    // --- P3: il volo che non c'è stato. Il giudizio sta nei giorni dopo, in ciò che l'occidente dice o tace ---
    if (f.sorvolo) {
        bool sei = false;
        for (const Indizio& i : f.indizi) sei |= i.grado >= 6 && i.chi != ParteProva::patto;
        riga(P::comando, 7.0, "Il giudizio dei giorni dopo", ovest_dice(f.esito.negabilita, sei), std::string("le prove in mano all'occidente: ") + nome_negabilita(f.esito.negabilita));
    }
    // --- il silenzio è una versione anche lui ---
    if (!ovest) riga(P::ovest, 1.0, "", forma(f.seme, 5, {"nessuna nota, nessun articolo: in occidente non è successo niente", "silenzio: nessuno chiede niente"}), "nessuna prova in mano all'occidente");
    if (!est) riga(P::est, 1.0, "", forma(f.seme, 6, {"nessuno a est ne parla", "per l'est non è successo niente"}), "nessuna prova in mano al Patto");
    std::stable_sort(r.begin(), r.end(), [](const RigaFascicolo& a, const RigaFascicolo& b) { return a.parte != b.parte ? a.parte < b.parte : a.giorno < b.giorno; });
    return r;
}

}  // namespace prizrak
