#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "avionica.hpp"
#include "conflitto.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "giudizio.hpp"
#include "grafica/tela.hpp"
#include "missione.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Correzione 0.104.1 (docs/07 §6; docs/09 D93, decisione dell'utente del 15/12/2026): i piccoli difetti della rilettura del manuale.
// Regola d93_01041: (1) la sigla dell'SPO-15 dalla cartuccia del teatro (data/sensori/spo15.toml, [[cartuccia]]): CAC per il radar d'un
// caccia; (2) la Beryoza spenta o guasta non accende più niente (riga AGG, spia PERICOLO, striscia, musica); (3) un generatore della
// I-HAWK fuori uso spegne i radar che alimenta. (1) e (2) sono disegno e suono; (3) cambia il volo solo se un generatore va fuori uso
// prima dei suoi radar.
namespace {
const std::string DATI_D = PRIZRAK_DATI;
constexpr double DT_D = 1.0 / 60.0;

std::string esa_d(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

const Terreno& terreno_d() {
    static const Terreno t = Terreno::carica(DATI_D + "/terreno/fulda");
    return t;
}

// Una missione col pilota di prova fino al debriefing. `nodo74`: «Porta aperta» coi danni veri, il volo del nodo 74
std::unique_ptr<ScenaMissione> vola_d(const std::string& foglio, bool regola, std::optional<Gradino> gradino = std::nullopt, int minuti = 15, bool nodo74 = false) {
    auto m = std::make_unique<ScenaMissione>(DATI_D, DATI_D + "/missioni/" + foglio + ".toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.d93_01041 = regola;
    if (nodo74) m->opzioni_gioco().regole.danni = 0, m->opzioni_gioco().regole.carico_075 = false, m->opzioni_gioco().regole.aggancio_076 = false;
    if (gradino) m->imposta_gradino(*gradino);
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_D);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 60 * minuti && m->fase() == ScenaMissione::Fase::volo; ++i)
        m->passo(nodo74 ? pilota.comandi(m->volo()) : pilota.comandi(m->volo(), m->missione()), DT_D);
    return m;
}

// Il Prizrak a 1000 m sul terreno, 7 km a ovest della batteria della missione, verso di lei, col SAU in quota. Firma × 1000: la batteria lo
// prende subito, l'HPI lo aggancia. «Non ti abbattono» (danni = 2)
std::unique_ptr<VoloProva> verso_la_batteria(bool regola) {
    auto v = std::make_unique<VoloProva>(DATI_D);
    RegoleVolo r;
    r.firma = 1000.0;
    r.danni = 2;
    r.d93_01041 = regola;
    v->imposta_regole(r);
    v->imposta_ora(11.0 * 3600.0);
    v->imposta_partenza(50.18, 10.0, 1000.0, 90.0);
    return v;
}
bool agganciato(const VoloProva& v) {
    if (!v.difesa()) return false;
    for (const auto& c : v.difesa()->beryoza())
        if (c.aggancio) return true;
    return false;
}
bool scritta_hud(const VoloProva& v, const std::string& inizio) {
    for (const auto& s : v.scritte_hud())
        if (s.testo.rfind(inizio, 0) == 0) return true;
    return false;
}
int elemento(const DifesaAerea& d, const std::string& nome) {
    for (std::size_t i = 0; i < d.elementi().size(); ++i)
        if (d.elementi()[i].nome == nome) return static_cast<int>(i);
    return -1;
}
}  // namespace

TEST_CASE("d93 0.104.1, primo passo: «Porta aperta», «Cavalleria a terra» e i voli interi a regola accesa e spenta (solo con PRIZRAK_MISURA_01041: le sigle, o «tutti»)") {
    const char* quali = std::getenv("PRIZRAK_MISURA_01041");
    if (!quali) return;
    struct Volo {
        const char* sigla;
        const char* foglio;
        std::optional<Gradino> g;
        int minuti;
        bool nodo74;
    };
    for (const Volo& v : {Volo{"pa", "porta_aperta", std::nullopt, 15, false}, Volo{"cav", "cavalleria_a_terra", std::nullopt, 60, false}, Volo{"n74", "porta_aperta", std::nullopt, 15, true},
                          Volo{"cnl", "cintura_nord", std::nullopt, 60, false}, Volo{"cnc", "cintura_nord", Gradino::guerra_convenzionale, 60, false}, Volo{"lauda", "lauda", std::nullopt, 60, false}}) {
        if (std::string(quali) != "tutti" && (" " + std::string(quali) + " ").find(" " + std::string(v.sigla) + " ") == std::string::npos) continue;
        for (const bool regola : {true, false}) {
            const auto m = vola_d(v.foglio, regola, v.g, v.minuti, v.nodo74);
            int senza_corrente = 0, generatori_giu = 0;
            if (const DifesaAerea* d = m->volo().difesa())
                for (const auto& e : d->elementi()) senza_corrente += e.senza_corrente ? 1 : 0, generatori_giu += e.ruolo == "generatore" && e.distrutto ? 1 : 0;
            std::printf("MISURA %-6s %-20s %-22s regola %-6s impronta %s passi %llu esito %s voto %d tempo %.1f s | generatori fuori uso %d, elementi senza corrente %d\n", v.sigla, v.foglio,
                        std::string(nome_gradino(m->gradino_del_volo())).c_str(), regola ? "accesa" : "spenta", esa_d(m->impronta()).c_str(), static_cast<unsigned long long>(m->passi()),
                        std::string(nome_esito(m->missione().esito())).c_str(), m->missione().voto(), static_cast<double>(m->passi()) / 60.0, generatori_giu, senza_corrente);
            std::fflush(stdout);
        }
    }
}

TEST_CASE("d93 0.104.1: la regola è accesa di serie; la cartuccia dell'SPO-15 si legge, coi radar che la Beryoza sente") {
    CHECK(RegoleVolo{}.d93_01041);
    const DatiBeryoza b = DatiBeryoza::carica(DATI_D + "/sensori/spo15.toml");
    CHECK(b.cartuccia.size() == 15u);
    const auto sigla = [&b](const char* r) { return b.sigla(r) >= 0 ? std::string(DatiBeryoza::SIGLE[b.sigla(r)]) : std::string(); };
    for (const char* r : {"APG-63", "AWG-12", "APQ-120", "RP-21", "SAPFIR-23"}) CHECK(sigla(r) == "CAC");
    CHECK(sigla("AN/MPQ-57 HPI") == "MED");
    CHECK(sigla("AN/MPQ-55 CWAR") == "MED");   // l'HAWK è Х, CWAR e HPI (dossier 02 §4.1 [M])
    CHECK(sigla("TTR (Nike Hercules)") == "LUN");
    CHECK(sigla("AN/MPQ-53 (guida)") == "LUN");
    CHECK(sigla("Land Roll (ricerca)") == "COR");
    CHECK(sigla("AN/MPQ-50 PAR").empty());   // fuori banda: non serve
    CHECK(sigla("un radar che non c'è").empty());
    // ogni radar dei dati che sta nella banda della Beryoza ha la sua sigla, tranne quello del Prizrak; e ogni riga della cartuccia è un radar vero
    int in_banda = 0;
    for (const auto& f : std::filesystem::directory_iterator(DATI_D + "/radar")) {
        if (f.path().extension() != ".toml") continue;
        const DatiRadar d = DatiRadar::carica(f.path().string());
        if (d.f_ghz < b.f_min_ghz || d.f_ghz > b.f_max_ghz || f.path().stem() == "prizrak_radar") continue;
        ++in_banda;
        CAPTURE(d.nome);
        CHECK(b.sigla(d.nome) >= 0);
    }
    CHECK(in_banda == 15);
}

TEST_CASE("d93 0.104.1: la sigla sul pannello. A regola accesa dalla cartuccia (vuota se il radar non c'è); spenta MED per l'inseguimento e SCO per gli altri") {
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        VoloProva v(DATI_D);
        RegoleVolo r;
        r.d93_01041 = regola;
        v.imposta_regole(r);
        Contatto caccia, hpi, ignoto;
        caccia.genere = TipoRadar::settore, caccia.sigla = 0;   // CAC
        hpi.genere = TipoRadar::inseguimento, hpi.sigla = 2;    // MED
        ignoto.genere = TipoRadar::rotante, ignoto.sigla = -1;
        CHECK(v.sigla_spo15(caccia) == (regola ? "CAC" : "SCO"));
        CHECK(v.sigla_spo15(hpi) == "MED");
        CHECK(v.sigla_spo15(ignoto) == (regola ? "" : "SCO"));
    }
}

TEST_CASE("d93 0.104.1: la Beryoza spenta non dice niente: né la riga AGG, né la spia PERICOLO, né la striscia, né la musica; a regola spenta sì, come fino alla 0.104.0") {
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        auto v = verso_la_batteria(regola);
        int n = 0;
        for (; n < 60 * 120 && !agganciato(*v); ++n) {
            ComandiBanco c;
            c.volo.quota = n == 0;
            v->passo(c, DT_D);
        }
        REQUIRE(agganciato(*v));
        MESSAGE("l'HPI aggancia a ", n / 60.0, " s");
        Tela t;
        v->disegna(t, 1.0, {});
        // accesa: tutto come sempre
        CHECK(v->strumenti().spo_aggancio);
        CHECK(v->strumenti().spo_contatto);
        CHECK(v->strumenti().spia_pericolo);
        CHECK(v->in_pericolo());
        CHECK(v->allarme_in_cabina());
        CHECK(scritta_hud(*v, "AGG "));
        CHECK(v->lettura("spo15").find("TI HA AGGANCIATO") != std::string::npos);
        // spenta all'interruttore: il pannello è nero (sempre), e niente altro viene da lei
        v->avionica_prova().interruttore(Avionica::spo15);
        v->passo({}, DT_D);
        REQUIRE_FALSE(v->avionica().funziona(Avionica::spo15));
        REQUIRE(agganciato(*v));   // l'HPI lo tiene ancora: è la Beryoza che tace
        v->disegna(t, 1.0, {});
        const bool altri = v->avviso_lancio() || v->avionica().grave() || v->sistemi().grave(v->aereo());   // gli altri avvisatori restano
        CHECK(v->strumenti().spo_aggancio == !regola);
        CHECK(v->strumenti().spo_contatto == !regola);
        CHECK(v->strumenti().spia_pericolo == (!regola || altri));
        CHECK(v->in_pericolo() == (!regola || v->avionica().grave() || v->sistemi().grave(v->aereo())));
        CHECK(scritta_hud(*v, "AGG ") == !regola);
        CHECK((v->lettura("spo15") == "SPO-15: SPENTA O GUASTA, NON DICE NIENTE") == regola);
        // 1.14.0: il segno in volo aspetta solo quello che si vede in cabina. Finito l'avviso sull'HUD l'HPI ci tiene ancora, ma con la Beryoza muta il pilota
        // non lo sa, e `allarme_in_cabina` nemmeno
        int k = 0;
        for (; k < 60 * 10 && v->avviso_in_vista(); ++k) v->passo({}, DT_D);
        MESSAGE("l'avviso sull'HUD finisce dopo ", k / 60.0, " s; avvisatore di lancio ", v->avviso_lancio());
        REQUIRE(agganciato(*v));
        REQUIRE_FALSE(v->avviso_in_vista());
        REQUIRE_FALSE(v->avviso_lancio());
        CHECK(v->allarme_in_cabina() == !regola);
    }
}

TEST_CASE("d93 0.104.1: I-HAWK, il generatore dei radar di scoperta fuori uso spegne PAR e CWAR, e non si riaccendono; quello d'una sezione il suo HPI; a regola spenta restano accesi") {
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        DifesaAerea d(DATI_D, DATI_D + "/scenari/slice_fulda.toml", terreno_d());
        d.d93_01041(regola);
        const FirmaRadar firma = FirmaRadar::carica(DATI_D + "/aerei/prizrak/firma.toml");
        const int par = elemento(d, "PAR"), cwar = elemento(d, "CWAR"), hpi_a = elemento(d, "HPI della sezione A"), hpi_b = elemento(d, "HPI della sezione B");
        const int g_scoperta = elemento(d, "generatore dei radar di scoperta"), g_a = elemento(d, "generatore della sezione A"), g_b = elemento(d, "generatore della sezione B"),
                  g_bcc = elemento(d, "generatore del BCC");
        REQUIRE(par >= 0);
        REQUIRE(cwar >= 0);
        REQUIRE(hpi_a >= 0);
        REQUIRE(hpi_b >= 0);
        REQUIRE(g_scoperta >= 0);
        REQUIRE(g_bcc >= 0);
        const auto& el = d.elementi();
        const auto el_ = [&el](int i) -> const ElementoSito& { return el[static_cast<std::size_t>(i)]; };
        // chi alimenta chi, dai nomi della pianta
        CHECK(el_(par).alimentato_da == g_scoperta);
        CHECK(el_(cwar).alimentato_da == g_scoperta);
        CHECK(el_(hpi_a).alimentato_da == g_a);
        CHECK(el_(hpi_b).alimentato_da == g_b);
        for (const auto& e : el)
            if (e.alimentato_da == g_bcc) CHECK(false);   // il generatore del BCC non alimenta un radar
        const auto radar = [&](int i) -> const Radar& { return *d.radar()[static_cast<std::size_t>(el_(i).radar)]; };
        BersaglioRadar lontano;
        lontano.id = 1, lontano.x = radar(par).x() - 150000.0, lontano.y = radar(par).y(), lontano.z = 3000.0;
        d.passo(0.0, DT_D, lontano, firma, 90.0, 0.0);
        REQUIRE(radar(par).acceso());
        REQUIRE(radar(cwar).acceso());
        d.segna_distrutto("generatore dei radar di scoperta");
        d.passo(DT_D, DT_D, lontano, firma, 90.0, 0.0);
        CHECK(radar(par).acceso() == !regola);
        CHECK(radar(cwar).acceso() == !regola);
        CHECK(el_(par).senza_corrente == regola);
        CHECK_FALSE(el_(par).distrutto);   // senza corrente non è distrutto: un pezzo da colpire c'è ancora
        // il gancio del nodo 77 (lo spegnere e riaccendere dei siti) non lo riaccende senza corrente
        d.accendi_radar(el_(par).radar, true);
        CHECK(radar(par).acceso() == !regola);
        CHECK(radar(hpi_a).acceso());   // l'HPI ha il suo generatore
    }
    // la sezione A senza corrente: il Prizrak che arriva di fronte lo illumina l'HPI della sezione B, mai quello della A
    for (const bool regola : {true, false}) {
        CAPTURE(regola);
        DifesaAerea d(DATI_D, DATI_D + "/scenari/slice_fulda.toml", terreno_d());
        d.d93_01041(regola);
        d.armi_ferme(false);
        static const FirmaRadar grande = FirmaRadar::costante(30.0);
        const int hpi_a = elemento(d, "HPI della sezione A"), hpi_b = elemento(d, "HPI della sezione B");
        const Radar& ra = *d.radar()[static_cast<std::size_t>(d.elementi()[static_cast<std::size_t>(hpi_a)].radar)];
        const Radar& rb = *d.radar()[static_cast<std::size_t>(d.elementi()[static_cast<std::size_t>(hpi_b)].radar)];
        d.segna_distrutto("generatore della sezione A");
        BersaglioRadar b;
        b.id = 1;
        const double cx = 0.5 * (ra.x() + rb.x()), cy = 0.5 * (ra.y() + rb.y());
        b.x = cx - 25000.0, b.y = cy, b.vx = 250.0;
        b.z = terreno_d().quota(cx, cy) + 1500.0;
        b.avanti = {1, 0, 0}, b.destra = {0, -1, 0}, b.giu = {0, 0, -1};
        bool da_a = false, da_b = false;
        for (int i = 0; i < 60 * 95; ++i) {
            b.x += b.vx * DT_D;
            d.passo(i * DT_D, DT_D, b, grande, 90.0, 0.0);
            da_a = da_a || ra.emette_su(1);
            da_b = da_b || rb.emette_su(1);
        }
        MESSAGE("a regola ", regola ? "accesa" : "spenta", ": illumina l'HPI A ", da_a, ", l'HPI B ", da_b);
        if (regola) {
            CHECK_FALSE(da_a);
            CHECK(da_b);
            CHECK_FALSE(ra.acceso());
        } else {
            CHECK(da_a);   // fino alla 0.104.0 l'HPI della A illumina col suo generatore fuori uso
        }
    }
}

TEST_CASE("d93 0.104.1: «Porta aperta» col pilota di prova a regola accesa e spenta: impronta 6A78DFAAD2A08B30, 28 776 passi, PARZIALE 3; il nastro rigiocato come 0.104.0") {
    const auto a = vola_d("porta_aperta", true), b = vola_d("porta_aperta", false);
    REQUIRE(a->fase() == ScenaMissione::Fase::debriefing);
    REQUIRE(b->fase() == ScenaMissione::Fase::debriefing);
    MESSAGE("«Porta aperta» a regola accesa: impronta ", esa_d(a->impronta()), ", passi ", a->passi(), "; spenta: ", esa_d(b->impronta()), ", passi ", b->passi());
    for (const auto* m : {a.get(), b.get()}) {
        CHECK(m->passi() == 28776u);
        CHECK(m->impronta() == 0x6A78DFAAD2A08B30ull);
        CHECK(m->missione().esito() == EsitoMissione::parziale);
        CHECK(m->missione().voto() == 3);
        CHECK(m->missione().tempo() == doctest::Approx(479.6).epsilon(0.001));
    }
    if (const char* q = std::getenv("PRIZRAK_NASTRO_01041")) a->registro().salva(q);
    for (const char* versione : {PRIZRAK_VERSIONE, "0.104.0"}) {
        CAPTURE(versione);
        RegistroComandi n = RegistroComandi::da_byte(a->registro().in_byte());
        n.testa.versione = versione;
        ScenaReplay r(DATI_D, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.d93_01041 == (std::string(versione) == PRIZRAK_VERSIONE));
    }
}

TEST_CASE("d93 0.104.1, le istantanee per la consegna (solo con PRIZRAK_FOTO_01041=cartella): l'SPO-15 col caccia e la Beryoza spenta, a regola spenta (prima) e accesa (dopo)") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_01041");
    if (!cartella) return;
    // la Beryoza spenta con l'HPI che aggancia: la cabina frontale prima (AGG sull'HUD, PERICOLO accesa) e dopo
    for (const bool regola : {false, true}) {
        auto v = verso_la_batteria(regola);
        for (int n = 0; n < 60 * 120 && !agganciato(*v); ++n) {
            ComandiBanco c;
            c.volo.quota = n == 0;
            v->passo(c, DT_D);
        }
        Tela t;
        v->disegna(t, 1.0, {});
        t.salva_bmp(std::string(cartella) + "/beryoza_accesa_hpi_" + (regola ? "dopo" : "prima") + ".bmp", v->palette());
        v->avionica_prova().interruttore(Avionica::spo15);
        v->passo({}, DT_D);
        v->disegna(t, 1.0, {});
        t.salva_bmp(std::string(cartella) + "/beryoza_spenta_hpi_" + (regola ? "dopo" : "prima") + ".bmp", v->palette());
    }
    // un caccia come minaccia principale: lo stesso volo di prove_militari.cpp, prima SCO, dopo CAC
    for (const bool regola : {false, true}) {
        auto v = std::make_unique<VoloProva>(DATI_D);
        RegoleVolo r;
        r.firma = 1000.0, r.danni = 2, r.nato_082 = false, r.zona_093 = false, r.d93_01041 = regola;
        v->imposta_regole(r);
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(50.75, 9.2, 3500.0, 180.0);
        v->imposta_sole(290, 11.0, 50.75, 9.2);
        bool fatto = false;
        for (int n = 0; n < 60 * 2100 && !v->schiantato() && !fatto; ++n) {
            ComandiBanco comandi;
            comandi.volo.quota = n == 0;
            v->passo(comandi, DT_D);
            if (n == 2) v->comando_circuito();
            if (!v->difesa()) continue;
            const Contatto* p = nullptr;
            for (const auto& c : v->difesa()->beryoza())
                if (!p || (c.aggancio && !p->aggancio) || (c.aggancio == p->aggancio && c.livello_db > p->livello_db)) p = &c;
            if (p && p->radar == -1) {
                Tela t;
                v->disegna(t, 1.0, {});
                t.salva_bmp(std::string(cartella) + "/spo15_caccia_" + (regola ? "dopo" : "prima") + ".bmp", v->palette());
                MESSAGE("il caccia è la minaccia principale a ", n / 60.0, " s: ", v->strumenti().spo_tipo);
                fatto = true;
            }
        }
        CHECK(fatto);
    }
}
