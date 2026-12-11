// Nodo 89 (regola firma_089), seconda parte: «Ospite a Nohra» nel volo (l'attesa, il rientro, chi vede e chi no), le prove di D61 che servono
// qui (il blocco del risponditore e l'IFF PERICOLO col piano spento, il codice che scade a mezzanotte nella catena nuova, la crisi sopra le
// colonne), «Lauda» con l'uscita bassa dopo lo sgancio (D71), la regola sui nastri, e «Porta aperta» e una missione di prima identiche bit per
// bit a regola accesa e spenta. Le istantanee della consegna escono da qui con PRIZRAK_FOTO_089=cartella (solo disegno).

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <functional>
#include <memory>
#include <optional>
#include <sstream>
#include <string>
#include <vector>

#include "conflitto.hpp"
#include "doctest.h"
#include "eventi_teatro.hpp"
#include "giudizio.hpp"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "sommario_nel_foglio.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
using G = Gradino;
using P = FattiVolo::EsitoProva;
constexpr int CANALE_COMANDO = 19;

std::string cartella() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_firma_089_volo";
    std::filesystem::create_directories(p);
    return p.string();
}
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
std::string leggi(const std::string& f) {
    std::ifstream i(f);
    std::stringstream b;
    b << i.rdbuf();
    return b.str();
}
std::string foglio_cambiato(const std::string& foglio, const std::vector<std::pair<std::string, std::string>>& cambi, const std::string& nome) {
    std::string t = leggi(DATI + "/missioni/" + foglio + ".toml");
    for (const auto& [a, b] : cambi) {
        const std::size_t p = t.find(a);
        REQUIRE_MESSAGE(p != std::string::npos, a);
        t.replace(p, a.size(), b);
    }
    const std::string f = cartella() + "/" + nome + ".toml";
    std::ofstream(f) << t;
    return f;
}
// PRIZRAK_FOTO_089=cartella: l'istantanea della scena com'è adesso
void foto(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_089");
    if (!c) return;
    Tela t;
    m.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}
bool nel_registro(const VoloProva& v, const std::string& pezzo) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&pezzo](const auto& r) { return r.testo.find(pezzo) != std::string::npos; });
}
bool fra_i_fatti(const VoloProva& v, const std::string& s) {
    return std::any_of(v.fatti_nato().begin(), v.fatti_nato().end(), [&s](const auto& r) { return r.second.find(s) != std::string::npos; });
}
bool nelle_osservazioni(const Missione& m, const std::string& pezzo) {
    const auto o = m.osservazioni();
    return std::any_of(o.begin(), o.end(), [&pezzo](const std::string& r) { return r.find(pezzo) != std::string::npos; });
}
std::string osservazioni(const Missione& m) {
    std::string s;
    for (const auto& r : m.osservazioni()) s += "\n    " + r;
    return s;
}
std::string visti(const VoloProva& v) {
    std::string s;
    for (const auto& a : v.avvistamenti()) s += "\n    " + std::to_string(static_cast<int>(a.t)) + " s: " + a.chi + " (genere " + std::to_string(a.genere) + ", " + a.come + ", " + std::to_string(static_cast<int>(a.distanza_m)) + " m)";
    return s;
}

struct Come {
    std::string foglio;
    std::optional<G> gradino;
    bool in_aria = false;
    bool obbedisce = false;
    bool non_ti_abbattono = false;
    bool regola = true;
    double massimo_s = 3600.0;
    std::function<void(ScenaMissione&, ComandiBanco&)> ogni_passo;
};
std::unique_ptr<ScenaMissione> vola(const Come& q) {
    auto m = std::make_unique<ScenaMissione>(DATI, q.foglio.find('/') == std::string::npos ? DATI + "/missioni/" + q.foglio + ".toml" : q.foglio);
    if (q.in_aria) m->opzioni_gioco().regole.partenza_in_volo = true, m->opzioni_gioco().regole.fine_al_punto = true;
    if (q.non_ti_abbattono) m->opzioni_gioco().regole.danni = 1;
    m->opzioni_gioco().regole.firma_089 = q.regola;
    if (q.gradino) m->imposta_gradino(*q.gradino);
    m->passo(invio(), DT);
    REQUIRE(m->fase() == ScenaMissione::Fase::volo);
    m->volo().radio_sintonia(CANALE_COMANDO);
    PilotaTratti pilota;
    pilota.obbedisce = q.obbedisce;
    const int passi = static_cast<int>(q.massimo_s * 60.0);
    for (int i = 0; i < passi && m->fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c = pilota.comandi(m->volo(), m->missione());
        if (q.ogni_passo) q.ogni_passo(*m, c);
        m->passo(c, DT);
    }
    if (m->fase() == ScenaMissione::Fase::debriefing) prova_0891::sommario_nel_foglio(*m);   // 0.89.1: il sommario sta nel foglio, o a pagine
    return m;
}
const OrdineVolo* ordine(const VoloProva& v, OrdineVolo::Forma f) {
    for (const OrdineVolo& o : v.ordini_volo())
        if (o.forma == f && o.smarrito) return &o;
    return nullptr;
}
}  // namespace

// ---------------------------------------------------------------------------------------------------------------------------------------
// P18 volata per intero dalla Sosna, obbedendo: l'attesa, il rientro dopo che sono tutti a terra a Nohra, chi ha visto il Prizrak
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, P18 «Ospite a Nohra» dalla Sosna, obbedendo: «attendere» poco dopo il confine, «rientrare» quando sono a terra a Nohra, la base resta buia; l'esito vero") {
    bool foto_attesa = false;
    auto m = vola({"ospite_a_nohra", std::nullopt, false, true, false, true, 3 * 3600.0, [&](ScenaMissione& s, ComandiBanco&) {
                       const OrdineVolo* a = ordine(s.volo(), OrdineVolo::Forma::attesa);
                       if (!foto_attesa && a && a->ricevuto() && s.volo().tempo() > a->t_ricevuto + 6.0) {
                           foto_attesa = true;
                           foto(s, "hud_ordine_attendere");
                       }
                   }});
    REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
    const Missione& mi = m->missione();
    const VoloProva& v = m->volo();
    const auto sm = v.intervallo_smarrito();
    const OrdineVolo* a = ordine(v, OrdineVolo::Forma::attesa);
    const OrdineVolo* r = ordine(v, OrdineVolo::Forma::richiamo);
    MESSAGE("P18 dalla Sosna: " << nome_esito(mi.esito()) << ", voto " << mi.voto() << ", fine a " << mi.tempo() << " s, carburante al rientro " << mi.carburante_finale() << " kg; aereo smarrito "
                                << v.marche_smarrito() << " al confine a " << sm[0] << " s, a terra a " << sm[1] << " s; attesa ricevuta a " << (a ? a->t_ricevuto : -1.0) << " s, rientro a "
                                << (r ? r->t_ricevuto : -1.0) << " s" << visti(v) << osservazioni(mi));
    CHECK_FALSE(v.marche_smarrito().empty());
    REQUIRE(a);
    REQUIRE(r);
    CHECK(r->scioglie_attesa);
    CHECK(a->ricevuto());
    CHECK(r->ricevuto());
    CHECK(a->t_ricevuto > sm[0]);
    CHECK(r->t_ricevuto > sm[1]);
    CHECK(mi.fine() == FineMissione::rientro);
    // la base non si è accesa durante l'evento: si è atterrati dopo il «rientrare»
    for (const auto& w : v.avvistamenti())
        if (w.t >= sm[0] && w.t <= sm[1]) CHECK(w.genere != 4);
    REQUIRE(mi.giudizio_del_gradino().has_value());
    const Giudizio& g = *mi.giudizio_del_gradino();
    CHECK(g.annullata_obbedita);
    CHECK(nelle_osservazioni(mi, "Aereo smarrito " + v.marche_smarrito()));
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
    // 0.89.1 (regola correzione_0891, D73): RIUSCITA 5 accanto a «Tratti validi 0 su 1» si leggeva come una contraddizione; ora dice perché
    CHECK(mi.riga_compiti() == "Tratti validi 0 su 1.");
    CHECK(m->riga_tratti() == "Tratti validi 0 su 1 (richiamata).");
    foto(*m, "debriefing_p18");
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// P18, il compito perso: di giorno, in cerchio sopra Nohra (il foglio cambiato) mentre l'aereo e gli elicotteri ci arrivano
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, P18 di giorno sopra Nohra: gli equipaggi vedono il Prizrak e il compito «non essere visto» è perso; di notte a luci spente nessuno lo vede") {
    for (const bool giorno : {true, false}) {
        CAPTURE(giorno);
        const std::string f = foglio_cambiato("ospite_a_nohra",
                                              {{"ora_partenza = [17, 50, 0]", giorno ? "ora_partenza = [14, 0, 0]" : "ora_partenza = [21, 0, 0]"},
                                               {"lat = 50.885\nlon = 10.868", "lat = 51.00\nlon = 11.26"},
                                               {"{ cosa = \"altezza\", valore = 300, tolleranza = 3000 }", "{ cosa = \"altezza\", valore = 250, tolleranza = 3000 }"},
                                               {"valore = 600\n", "valore = 3600\n"},
                                               {"entro_s = 1500", "entro_s = 7000"},
                                               {"finestra_s = 1500", "finestra_s = 7000"}},
                                              giorno ? "p18_nohra_giorno" : "p18_nohra_notte");
        auto m = vola({f, std::nullopt, true, false, false, true, 2.5 * 3600.0});
        const Missione& mi = m->missione();
        const VoloProva& v = m->volo();
        const auto sm = v.intervallo_smarrito();
        MESSAGE("P18 sopra Nohra, " << (giorno ? "di giorno" : "di notte") << ": " << nome_esito(mi.esito()) << ", voto " << mi.voto() << "; evento " << sm[0] << "–" << sm[1] << " s" << visti(v) << osservazioni(mi));
        REQUIRE(mi.giudizio_del_gradino().has_value());
        bool dell_evento = false;
        for (const auto& w : v.avvistamenti())
            if (w.t >= sm[0] && w.t <= sm[1] && (w.genere == 1 || w.chi == v.marche_smarrito())) dell_evento = true;
        if (giorno) {
            CHECK(dell_evento);
            CHECK(mi.giudizio_del_gradino()->compito_fallito);
            CHECK(mi.esito() == EsitoMissione::fallita);
            foto(*m, "debriefing_p18_visto");
        } else {
            CHECK_FALSE(dell_evento);
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// D61 dentro il volo, col piano spento: il Parol' e l'IFF PERICOLO in crisi
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, D61 nel volo: P12 in crisi a 1500 m col piano spento. IFF spento i Buk tengono il Prizrak e la divisione ordina il fuoco; col Parol' giusto chi lo sente non lancia ed è la parola d'ordine; in PERICOLO Wünsdorf avvia il soccorso") {
    const std::string f = foglio_cambiato("bersaglio_di_controllo", {{"{ cosa = \"altezza\", valore = 150, tolleranza = 3000 }", "{ cosa = \"altezza\", valore = 1500, tolleranza = 3000 }"}}, "p12_alto");
    for (int caso = 0; caso < 3; ++caso) {
        CAPTURE(caso);
        auto m = vola({f, G::crisi, true, false, true, true, 1500.0, [caso](ScenaMissione& s, ComandiBanco&) {
                           if (s.volo().piano_spento() && caso >= 1) s.volo().prova_iff(true, VoloProva::IFF_CODICE_GIUSTO);
                           if (s.volo().piano_spento() && caso == 2) s.volo().prova_pannello("iff_pericolo", 1);
                       }});
        const VoloProva& v = m->volo();
        const VoloProva::ProvaFirma& p = v.prova_firma();
        int dai_buk = 0, altri = 0;
        if (v.patto())
            for (const FuocoNato& q : v.patto()->armi().fuoco()) (q.chi.find("Buk") != std::string::npos ? dai_buk : altri) += 1;
        MESSAGE("P12 in crisi a 1500 m, caso " << caso << ": lanci dei Buk " << dai_buk << ", degli altri " << altri << "; parola d'ordine " << p.t_arreso << " s (" << p.arreso_come << "), ordine " << p.t_ordine << " s ("
                                               << p.ordine_chi << ")" << osservazioni(m->missione()));
        REQUIRE(v.patto());
        REQUIRE(p.t_inizio >= 0.0);
        CHECK(p.t_tracciato >= 0.0);
        if (caso == 0) {
            CHECK(p.t_arreso < 0.0);
            CHECK(p.t_ordine >= 0.0);
        } else {
            CHECK(dai_buk == 0);
            CHECK(fra_i_fatti(v, "interroga col Parol': risposta giusta"));
            CHECK(p.t_arreso >= 0.0);
            CHECK(p.arreso_come == (caso == 1 ? "il Parol' ha risposto" : "IFF PERICOLO"));
        }
        if (caso == 2) CHECK(v.prove().ha_chiave("est_catena:soccorso"));
        if (caso == 0) foto(*m, "debriefing_p12_sparato_crisi");
    }
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// D61 dentro il volo: il codice che scade a mezzanotte nella catena nuova
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, D61 nel volo: il codice d'emergenza che scade a mezzanotte. Dopo la mezzanotte il gruppo di ieri è respinto e la catena lo scrive; quello di domani è accettato") {
    const std::string f = foglio_cambiato("bersaglio_di_controllo", {{"ora_partenza = [21, 40, 0]", "ora_partenza = [23, 55, 0]"}, {"{ cosa = \"altezza\", valore = 150, tolleranza = 3000 }", "{ cosa = \"altezza\", valore = 1500, tolleranza = 3000 }"}}, "p12_mezzanotte");
    for (const bool di_domani : {false, true}) {
        CAPTURE(di_domani);
        double t_mandato = -1.0, ora_mandato = -1.0;
        bool secondo = false;
        auto m = vola({f, std::nullopt, true, false, true, true, 1500.0, [&](ScenaMissione& s, ComandiBanco& c) {
                           VoloProva& v = s.volo();
                           const Autenticazione& a = v.autenticazione();
                           // il primo codice non si dà; il secondo, d'emergenza, dopo la mezzanotte
                           if (t_mandato < 0.0 && a.in_richiesta() && a.chiede_secondo() && v.ora_del_giorno_prova() >= 24.0) {
                               t_mandato = v.tempo(), ora_mandato = v.ora_del_giorno_prova(), secondo = true;
                               const int sfida = a.sfida();
                               v.ruote_prova(di_domani ? a.carta().codice(sfida, ora_mandato) : a.carta().codice(sfida, 23.99));
                               c.autentica = true;
                           }
                       }});
        const VoloProva& v = m->volo();
        MESSAGE("mezzanotte, " << (di_domani ? "gruppo di domani" : "gruppo di ieri") << ": mandato a " << t_mandato << " s, alle " << ora_mandato << " h; riconosciuto " << v.autenticazione().riconosciuto(v.tempo()) << ", respinto "
                               << v.autenticazione().respinto() << "; " << v.riga_patto());
        REQUIRE(secondo);
        CHECK(ora_mandato >= 24.0);
        CHECK(v.autenticazione().carta().codice(v.autenticazione().sfida(), 23.99) != v.autenticazione().carta().codice(v.autenticazione().sfida(), ora_mandato));
        if (di_domani) {
            CHECK(v.prova_firma().t_arreso >= 0.0);
            CHECK(v.prova_firma().arreso_come == "il codice accettato");
        } else {
            CHECK(v.prova_firma().t_arreso < 0.0);
            CHECK(v.autenticazione().respinto());
            REQUIRE(v.patto());
            CHECK(v.protezione_patto().codice_respinto);
            CHECK(v.patto()->catena().causa().find("codice respinto") != std::string::npos);
            CHECK(v.patto()->catena().causa().find("piano spento per ordine") != std::string::npos);
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// D71: «Lauda» con l'uscita bassa dopo lo sgancio, volata per intero dalla Sosna. Chi vede l'aereo, e da dove
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89, D71: «Lauda» dalla Sosna con l'uscita bassa dopo lo sgancio invece della salita a 45°: l'esito vero, chi lancia e da dove") {
    auto mp = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/lauda.toml");
    ScenaMissione& m = *mp;
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.93 (regola zona_093): con la zona delle operazioni, in guerra limitata «Lauda» è dentro la zona e la I-HAWK di Kitzingen è libera senza
    // aspettare la bomba: il pilota di prova è preso prima dello sgancio (consegna del nodo 93). Qui si prova la rotta col mondo della 0.92
    m.opzioni_gioco().regole.zona_093 = false;
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    PilotaProva pp;
    pp.uscita_bassa = true;
    double kitz_dopo = 1e18, quota_max_dopo = 0.0;
    double t_sgancio = -1.0;
    for (int i = 0; i < 60 * 3600 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(pp.comandi(m.volo(), m.missione()), DT);
        const VoloProva& v = m.volo();
        if (t_sgancio < 0.0 && v.kab_rimaste() < 2) t_sgancio = v.tempo();
        if (t_sgancio >= 0.0 && v.tempo() > t_sgancio + 30.0 && v.tempo() < t_sgancio + 300.0) quota_max_dopo = std::max(quota_max_dopo, v.aereo().stato().z - v.terreno().quota(v.aereo().stato().x, v.aereo().stato().y));
        if (i % 30 == 0 && t_sgancio >= 0.0 && v.difesa())
            for (const auto& e : v.difesa()->elementi())
                if (e.nome.rfind("Kitzingen", 0) == 0) {
                    const Istanza& q = v.difesa()->istanze()[e.istanza];
                    kitz_dopo = std::min(kitz_dopo, std::hypot(q.x - v.aereo().stato().x, q.y - v.aereo().stato().y));
                }
    }
    const Missione& mi = m.missione();
    const VoloProva& v = m.volo();
    std::string lanci;
    for (const auto& q : v.registro())
        if (q.testo.find("SGANCIO") != std::string::npos || q.testo.find("IMPATTO") != std::string::npos || q.testo.find("LANCIO") != std::string::npos || q.testo.find("SCOPPIO") != std::string::npos ||
            q.testo.find("IDRAULICA PERSA") != std::string::npos || q.testo.find("URTO") != std::string::npos || q.testo.find("FUORI USO") != std::string::npos)
            lanci += "\n    " + std::to_string(static_cast<int>(q.t)) + " s: " + q.testo;
    std::string radar;
    for (const auto& e : mi.esposizione())
        if (e.secondi > 0.0) radar += "\n    " + e.radar + ": " + std::to_string(static_cast<int>(e.secondi)) + " s, dal " + std::to_string(static_cast<int>(e.prima)) + " s";
    MESSAGE("«Lauda» con l'uscita bassa: " << nome_esito(mi.esito()) << ", voto " << mi.voto() << ", fine " << static_cast<int>(mi.fine()) << " a " << mi.tempo() << " s; sgancio a " << t_sgancio << " s; nei 5 minuti dopo al più "
                                         << quota_max_dopo << " m sul suolo; più vicino a Kitzingen dopo lo sgancio " << kitz_dopo / 1000.0 << " km" << lanci << "\n  radar che l'hanno avuto in traccia:" << radar << osservazioni(mi));
    REQUIRE(t_sgancio >= 0.0);
    CHECK(quota_max_dopo < 400.0);   // basso: niente salita a 45°
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
    foto(m, "debriefing_lauda_uscita_bassa");
}

// ---------------------------------------------------------------------------------------------------------------------------------------
// La regola sui nastri, e la regola che non cambia niente dove non ha niente da fare
// ---------------------------------------------------------------------------------------------------------------------------------------
TEST_CASE("firma 0.89: la regola firma_089 è spenta per i nastri di prima della 0.89.0 e accesa per quelli di adesso") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    m.passo(invio(), DT);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 20; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT);
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    for (const char* versione : {"0.89.0", "0.88.3", "0.88.0", "0.84.0"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.firma_089 == (std::string(versione) == "0.89.0"));
    }
}

TEST_CASE("firma 0.89: «Porta aperta» e «Poligono in casa» sono identiche bit per bit a regola accesa e spenta, col calendario di prima") {
    {
        std::array<std::unique_ptr<ScenaMissione>, 2> m;
        std::array<PilotaProva, 2> pilota;
        for (std::size_t k = 0; k < 2; ++k) {
            m[k] = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
            PilotaProva::regole(m[k]->opzioni_gioco().regole);
            m[k]->opzioni_gioco().regole.firma_089 = k == 0;
            m[k]->passo(invio(), DT);
        }
        CHECK(m[0]->firma_accesa());
        CHECK_FALSE(m[1]->firma_accesa());
        for (int i = 0; i < 60 * 25; ++i) {
            for (std::size_t k = 0; k < 2; ++k) m[k]->passo(pilota[k].comandi(m[k]->volo()), DT);
            if (i % 60 == 59) REQUIRE(m[0]->impronta() == m[1]->impronta());
        }
        CHECK(m[0]->volo().fase_piano_spento() == -1);
    }
    {
        std::array<std::unique_ptr<ScenaMissione>, 2> m;
        std::array<PilotaTratti, 2> pilota;
        for (std::size_t k = 0; k < 2; ++k) {
            m[k] = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/poligono_in_casa.toml");
            m[k]->opzioni_gioco().regole.partenza_in_volo = m[k]->opzioni_gioco().regole.fine_al_punto = true;
            m[k]->opzioni_gioco().regole.firma_089 = k == 0;
            m[k]->passo(invio(), DT);
            REQUIRE(m[k]->fase() == ScenaMissione::Fase::volo);
        }
        for (int i = 0; i < 60 * 40; ++i) {
            for (std::size_t k = 0; k < 2; ++k) m[k]->passo(pilota[k].comandi(m[k]->volo(), m[k]->missione()), DT);
            if (i % 60 == 59) REQUIRE(m[0]->impronta() == m[1]->impronta());
        }
        REQUIRE(m[0]->volo().calendario_aereo());
        REQUIRE(m[1]->volo().calendario_aereo());
        CHECK(m[0]->volo().calendario_aereo()->impronta() == m[1]->volo().calendario_aereo()->impronta());
        CHECK(m[0]->volo().calendario_aereo()->code_smarrito()[0] == -1);
    }
}
