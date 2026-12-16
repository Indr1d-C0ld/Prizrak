#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "avvisi_hud.hpp"
#include "carico.hpp"
#include "conflitto.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "esercizio.hpp"
#include "giudizio.hpp"
#include "missione.hpp"
#include "pilota_prova.hpp"
#include "pilota_tratti.hpp"
#include "prove.hpp"
#include "scena_missione.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 87 (regola compiti_087; docs/10_progetto_missioni_traffico_conflitto.md §5.1 e §5.3): i compiti senza bombe. «Misura» e «presenza»
// come obiettivi di missione, costruiti sul giudice degli esercizi del nodo 71; la tabella delle distanze di scoperta, dalle battute dei radar
// che il volo ha già; le frasi della stazione; i fogli «Poligono in casa» (P4) e «Misura» (P5); il decollo a baie vuote; e l'autodifesa che
// vale solo contro il fuoco dell'avversario (D67). I due voli interi partono già in aria e finiscono all'ultimo punto (con le due regole di
// volo che ci sono per questo: nessun pilota di prova atterra), e li vola il pilota dei tratti (app/pilota_tratti.hpp), non quello degli attacchi.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double GR = std::numbers::pi / 180.0;
using G = Gradino;
using F = FaseEsercizio;
using C = MisuraEsercizio::Cosa;

std::string cartella() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_compiti_087";
    std::filesystem::create_directories(p);
    return p.string();
}

ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

struct Volato {
    std::unique_ptr<ScenaMissione> scena;
    double secondi = 0.0;
};

// La missione dal suo foglio, già in aria nel punto concordato, volata dal pilota dei tratti fino al debriefing (o a `massimo_s`)
Volato vola(const std::string& foglio, PilotaTratti pilota = {}, const std::function<void(ScenaMissione&)>& ogni_passo = {}, double massimo_s = 1500.0) {
    Volato r;
    r.scena = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/" + foglio + ".toml");
    ScenaMissione& m = *r.scena;
    m.opzioni_gioco().regole.partenza_in_volo = true;
    m.opzioni_gioco().regole.fine_al_punto = true;
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    const int passi = static_cast<int>(massimo_s * 60.0);
    for (int i = 0; i < passi && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(pilota.comandi(m.volo(), m.missione()), DT);
        if (ogni_passo && m.fase() == ScenaMissione::Fase::volo) ogni_passo(m);
        r.secondi = i * DT;
    }
    return r;
}

std::vector<std::string> registro_con(const VoloProva& v, const std::string& pezzo) {
    std::vector<std::string> r;
    for (const auto& q : v.registro())
        if (q.testo.find(pezzo) != std::string::npos) r.push_back(q.testo);
    return r;
}
bool nelle_osservazioni(const Missione& m, const std::string& pezzo) {
    const auto o = m.osservazioni();
    return std::any_of(o.begin(), o.end(), [&pezzo](const std::string& r) { return r.find(pezzo) != std::string::npos; });
}
bool negli_eventi(const Missione& m, const std::string& pezzo) {
    return std::any_of(m.eventi().begin(), m.eventi().end(), [&pezzo](const Missione::Evento& e) { return e.testo.find(pezzo) != std::string::npos; });
}
const VoloProva::RadarDelVolo* radar_di(const std::vector<VoloProva::RadarDelVolo>& tutti, const std::string& pezzo) {
    for (const auto& q : tutti)
        if (q.nome.find(pezzo) != std::string::npos) return &q;
    return nullptr;
}
const RigaDistanze* riga(const Missione& m, int tratto, const std::string& radar) {
    for (const RigaDistanze& r : m.distanze())
        if (r.tratto == tratto && r.radar.find(radar) != std::string::npos) return &r;
    return nullptr;
}
int tratto_di(const Missione& m, const std::string& nome) {
    const auto& t = m.dati().compiti.tratti;
    for (std::size_t k = 0; k < t.size(); ++k)
        if (t[k].nome == nome) return static_cast<int>(k);
    return -1;
}

F tratto(const char* nome, F::Genere g, F::Fine fine, double valore, std::vector<MisuraEsercizio> misure = {}) {
    F f;
    f.nome = f.compito = nome, f.genere = g, f.fine = fine, f.valore = valore, f.misure = std::move(misure);
    return f;
}
MisuraEsercizio entro(C cosa, double valore, double tolleranza) {
    MisuraEsercizio m;
    m.cosa = cosa, m.valore = valore, m.soglie = {tolleranza, tolleranza, tolleranza};
    return m;
}
}  // namespace

TEST_CASE("compiti 0.87: i due fogli si leggono, coi tratti, i gradini e i radar che il volo conosce, e il file scritto si rilegge uguale") {
    VoloProva v(DATI);
    const DatiMissione p4 = DatiMissione::carica(DATI + "/missioni/poligono_in_casa.toml", v.terreno());
    const DatiMissione p5 = DatiMissione::carica(DATI + "/missioni/misura.toml", v.terreno());
    // P4: guerra fredda, ammessa in crisi; quattro tratti che contano; la stazione parla. P5: solo guerra fredda; tre tratti; nessuno parla
    CHECK(p4.compiti.attivo());
    CHECK(p4.compiti.chiesti() == 4);
    CHECK(p4.compiti.stazione == "POLIGONO");
    CHECK(p4.compiti.corridoio_m == doctest::Approx(25000.0));
    CHECK(p4.conflitto.ammette(G::guerra_fredda));
    CHECK(p4.conflitto.ammette(G::crisi));
    CHECK_FALSE(p4.conflitto.ammette(G::guerra_limitata));
    CHECK_FALSE(p4.conflitto.ammette(G::guerra_convenzionale));
    CHECK(p4.conflitto.di_serie == G::guerra_fredda);
    CHECK(p5.compiti.chiesti() == 3);
    CHECK(p5.compiti.stazione.empty());
    CHECK(p5.compiti.senza_sconfinare);
    CHECK(p5.compiti.senza_caccia);
    CHECK(p5.compiti.senza_foto);
    CHECK(p5.conflitto.ammette(G::guerra_fredda));
    CHECK_FALSE(p5.conflitto.ammette(G::crisi));
    CHECK_FALSE(p5.conflitto.perche_no(G::crisi).empty());
    // nessuna arma nel foglio: il carico viene dal gradino, e ai gradini bassi è vuoto
    CHECK(p4.carico.empty());
    CHECK(p5.carico.empty());
    // ogni tratto che conta nomina il suo radar e ha le sue misure, con la sola tolleranza; e l'ordine sta nel foglio a ogni gradino ammesso
    for (const DatiMissione* d : {&p4, &p5}) {
        for (const F& f : d->compiti.tratti) {
            CAPTURE(f.nome);
            if (f.conta()) CHECK_FALSE(f.radar.empty());
            if (f.conta()) CHECK_FALSE(f.misure.empty());
            for (const auto& mi : f.misure) CHECK(mi.soglie[0] == mi.soglie[2]);
        }
        for (int i = 0; i < N_GRADINI; ++i)
            if (d->conflitto.ammette(static_cast<G>(i))) {
                const auto righe = d->righe_al_gradino(static_cast<G>(i));
                CHECK(righe.size() <= 23);
                for (const std::string& r : righe) CHECK(conta_lettere(r) <= 37);
            }
    }
    // il file scritto si rilegge uguale: i tratti, le misure, ciò che fa fallire
    for (const DatiMissione* d : {&p4, &p5}) {
        const std::string f = cartella() + "/riletta.toml";
        {
            std::ofstream o(f);
            o << d->in_toml();
        }
        const DatiMissione r = DatiMissione::carica(f, v.terreno());
        REQUIRE(r.compiti.tratti.size() == d->compiti.tratti.size());
        CHECK(r.compiti.stazione == d->compiti.stazione);
        CHECK(r.compiti.corridoio_m == doctest::Approx(d->compiti.corridoio_m));
        CHECK(r.compiti.senza_sconfinare == d->compiti.senza_sconfinare);
        CHECK(r.compiti.senza_caccia == d->compiti.senza_caccia);
        CHECK(r.compiti.senza_foto == d->compiti.senza_foto);
        for (std::size_t k = 0; k < r.compiti.tratti.size(); ++k) {
            const F &a = d->compiti.tratti[k], &b = r.compiti.tratti[k];
            CAPTURE(a.nome);
            CHECK(a.nome == b.nome);
            CHECK(a.genere == b.genere);
            CHECK(a.fine == b.fine);
            CHECK(a.valore == doctest::Approx(b.valore));
            CHECK(a.punto == b.punto);
            CHECK(a.radar == b.radar);
            CHECK(a.configurazione == b.configurazione);
            CHECK(a.entro_s == doctest::Approx(b.entro_s));
            REQUIRE(a.misure.size() == b.misure.size());
            for (std::size_t i = 0; i < a.misure.size(); ++i) {
                CHECK(a.misure[i].cosa == b.misure[i].cosa);
                CHECK(a.misure[i].valore == doctest::Approx(b.misure[i].valore));
                CHECK(a.misure[i].soglie[2] == doctest::Approx(b.misure[i].soglie[2]));
                CHECK(a.misure[i].dopo_s == doctest::Approx(b.misure[i].dopo_s));
            }
        }
        CHECK(r.conflitto.ammessi == d->conflitto.ammessi);
    }
    // i fogli di prima non hanno compiti; e un foglio sbagliato lo dice
    for (const char* nome : {"porta_aperta", "cintura_nord", "occhio_spento", "colonna_hersfeld", "lauda", "waldheide"})
        CHECK_FALSE(DatiMissione::carica(DATI + "/missioni/" + std::string(nome) + ".toml", v.terreno()).compiti.attivo());
    const auto rotto = [&](const std::string& file, const std::string& da, const std::string& a) {
        std::ifstream in(DATI + file);
        std::string testo((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        const std::size_t p = testo.find(da);
        REQUIRE(p != std::string::npos);
        testo.replace(p, da.size(), a);
        const std::string f = cartella() + "/rotto.toml";
        std::ofstream o(f);
        o << testo;
        return f;
    };
    const std::string P4 = "/missioni/poligono_in_casa.toml";
    CHECK_THROWS(DatiMissione::carica(rotto(P4, "genere = \"misura\"", "genere = \"fotografia\""), v.terreno()));
    CHECK_THROWS(DatiMissione::carica(rotto(P4, "radar = \"Seebergen SNR-75\"", "nota = \"senza radar\""), v.terreno()));
    CHECK_THROWS(DatiMissione::carica(rotto(P4, "cosa = \"aspetto_radar\"", "cosa = \"aspetto_lunare\""), v.terreno()));
    CHECK_THROWS(DatiMissione::carica(rotto(P4, "punto = \"A\"", "punto = \"Z\""), v.terreno()));
    CHECK_THROWS(DatiMissione::carica(rotto("/missioni/misura.toml", "\"sconfinamento\"", "\"pioggia\""), v.terreno()));
    // le misure dei compiti non valgono in un esercizio d'addestramento
    CHECK_THROWS(DatiMissione::carica(rotto("/addestramento/es11_awacs.toml", "cosa = \"traccia_awacs\"", "cosa = \"iff_acceso\""), v.terreno()));
    // i radar nominati dai due fogli ci sono nel volo, dopo i primi passi (i reparti e i centri nascono lì)
    for (const char* foglio : {"poligono_in_casa", "misura"}) {
        ScenaMissione m(DATI, DATI + "/missioni/" + std::string(foglio) + ".toml");
        m.opzioni_gioco().regole.partenza_in_volo = true;
        m.passo(invio(), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        for (int i = 0; i < 120; ++i) m.passo({}, DT);
        for (const F& f : m.missione().dati().compiti.tratti) {
            if (f.radar.empty()) continue;
            CAPTURE(f.radar);
            double x = 0.0, y = 0.0;
            CHECK(m.volo().posto_del_radar(f.radar, x, y));
        }
        // e i nomi sono quelli con cui un foglio li può chiamare: la stazione dell'Inselsberg, la batteria, il radar della Wasserkuppe
        const auto tutti = m.volo().radar_del_volo();
        for (const char* nome : {"INSELSBERG P-37", "INSELSBERG P-18", "Seebergen P-18", "Seebergen SNR-75", "TPS-43E"}) {
            CAPTURE(nome);
            const auto* q = radar_di(tutti, nome);
            REQUIRE(q);
            CHECK(q->est == (std::string(nome) != "TPS-43E"));
            CHECK(q->inseguimento == (std::string(nome) == "Seebergen SNR-75"));
        }
    }
}

TEST_CASE("compiti 0.87: il giudice dei tratti. Dentro e fuori tolleranza, il tratto che scade, il transito che non conta, la presenza sul punto e con la torretta") {
    VoloProva v(DATI);
    DatiMissione d = DatiMissione::carica(DATI + "/missioni/poligono_in_casa.toml", v.terreno());
    d.compiti.stazione.clear();
    const PuntoRotta A = d.rotta.front();   // il punto A della rotta
    double la = 0, lo = 0;
    v.terreno().gradi(A.x - 6000.0, A.y, la, lo);
    v.imposta_partenza_quota(la, lo, 2500.0, 90.0, 850.0, 4000.0);   // 6 km a ovest di A, verso A, a 2500 m
    std::vector<F> tratti;
    // 0: un transito di 2 s: non conta
    tratti.push_back(tratto("Transito", F::Genere::transito, F::Fine::durata, 2.0));
    // 1: una misura dentro la tolleranza: la quota a 2500 ± 150, la prua a 90 ± 12, pulito, IFF spento
    tratti.push_back(tratto("Dentro", F::Genere::misura, F::Fine::durata, 4.0, {entro(C::quota, 2500, 150), entro(C::prua, 90, 12), entro(C::configurazione, 0, 2), entro(C::iff_acceso, 0, 1)}));
    // 2: la stessa fuori: la quota chiesta è 3200
    tratti.push_back(tratto("Fuori", F::Genere::misura, F::Fine::durata, 4.0, {entro(C::quota, 3200, 150)}));
    // 3: un tratto che non si chiude nel suo tempo: una quota che non si raggiunge, tre secondi
    tratti.push_back(tratto("Scade", F::Genere::misura, F::Fine::quota, 9000.0));
    tratti.back().entro_s = 3.0;
    // 4: le baie devono essere aperte, e sono chiuse: i secondi passano la tolleranza
    tratti.push_back(tratto("Baie", F::Genere::misura, F::Fine::durata, 4.0, {entro(C::baie_chiuse, 0, 2)}));
    // 5: la presenza: 5 secondi entro 3 km dal punto A
    tratti.push_back(tratto("Sul punto", F::Genere::presenza, F::Fine::presenza, 5.0));
    tratti.back().punto = "A", tratti.back().raggio_m = 3000.0;
    // 6: la presenza con la torretta: 3 secondi con la torretta sul punto A, entro 400 m, da dovunque si sia
    tratti.push_back(tratto("Torretta sul punto", F::Genere::presenza, F::Fine::presenza, 3.0));
    tratti.back().punto = "A", tratti.back().raggio_m = 400.0, tratti.back().torretta = true, tratti.back().entro_s = 60.0;
    // 7: e una che scade perché la torretta guarda altrove
    tratti.push_back(tratto("Torretta altrove", F::Genere::presenza, F::Fine::presenza, 3.0));
    tratti.back().punto = "V", tratti.back().raggio_m = 400.0, tratti.back().torretta = true, tratti.back().entro_s = 4.0;
    d.compiti.tratti = tratti;
    Missione m(d);
    REQUIRE(m.ha_compiti());
    CHECK_FALSE(m.addestramento());
    CHECK(m.tratti_chiesti() == 7);
    const double az = v.terreno().quota(A.x, A.y);
    bool torretta_chiesta = false;
    double presenza_massima = 0.0;
    for (int i = 0; i < 60 * 90 && m.compiti().fase() < static_cast<int>(tratti.size()); ++i) {
        ComandiBanco c;
        const int k = m.compiti().fase();
        if (k >= 5 && !v.torretta_fuori() && !torretta_chiesta) c.torretta = torretta_chiesta = true;
        v.passo(c, DT);
        if (k >= 6 && v.torretta_fuori()) v.punta_torretta_su(A.x, A.y, az);
        m.passo(v, DT);
        if (k == 5) presenza_massima = std::max(presenza_massima, m.compiti().presenza_s());
    }
    REQUIRE(m.compiti().compiuto());
    const auto& r = m.compiti().risultati();
    CHECK(r[0].valida());   // il transito si è chiuso, ma non conta
    CHECK(r[1].valida());
    CHECK_FALSE(r[2].valida());
    CHECK(r[2].fatta());
    CHECK_FALSE(r[2].scaduta);
    CHECK(r[3].scaduta);
    CHECK_FALSE(r[3].valida());
    CHECK(r[3].fine - r[3].inizio == doctest::Approx(3.0).epsilon(0.02));
    CHECK_FALSE(r[4].valida());
    CHECK(r[5].valida());
    CHECK(presenza_massima >= 4.9);
    CHECK(r[5].fine - r[5].inizio > 4.9);
    CHECK(r[6].valida());
    CHECK(r[6].fine - r[6].inizio > 2.9);
    CHECK(r[7].scaduta);
    // tratti validi su tratti chiesti: stanno al posto dei bersagli
    CHECK(m.tratti_validi() == 3);
    CHECK(m.primari_totali() == 7);
    CHECK(m.primari_distrutti() == 3);
    CHECK(m.riga_compiti() == "Tratti validi 3 su 7.");
    CHECK(negli_eventi(m, "tratto 1, Dentro: valido"));
    CHECK(negli_eventi(m, "tratto 2, Fuori: fuori tolleranza, non vale"));
    CHECK(negli_eventi(m, "tratto 3, Scade: scaduto, non vale"));
    // interrotta coi tratti a metà: esito parziale, e le osservazioni dicono quali non valgono
    m.passo(v, DT, true);
    REQUIRE(m.finita());
    CHECK(m.esito() == EsitoMissione::parziale);
    CHECK(nelle_osservazioni(m, "4 tratti non valgono: Fuori, Scade, Baie, Torretta altrove."));
    // senza i compiti (la regola spenta li toglie) la stessa missione non ha tratti né obiettivi
    DatiMissione senza = d;
    senza.compiti = {};
    Missione vuota(senza);
    CHECK_FALSE(vuota.ha_compiti());
    CHECK(vuota.tratti_chiesti() == 0);
}

TEST_CASE("compiti 0.87: il giudizio. L'autodifesa vale solo contro il fuoco dell'avversario; ciò che fa fallire un compito; la finestra") {
    const auto con = [](G g, auto&& cambia) {
        FattiVolo f;
        f.gradino = g;
        f.voto_base = 5;
        cambia(f);
        return giudica_volo(f);
    };
    const auto penalita = [](const Giudizio& g, const std::string& regola, bool voto_uno) -> const Penalita* {
        for (const Penalita& p : g.penalita)
            if (p.regola == regola && p.voto_uno == voto_uno) return &p;
        return nullptr;
    };
    // D67: in crisi un missile aria-aria dopo il fuoco dell'avversario è autodifesa (−2); dopo il solo fuoco dei nostri no: voto 1, e si dice
    {
        const Giudizio dopo_avversario = con(G::crisi, [](FattiVolo& f) { f.armi_lasciate = f.lanci_in_aria = 1, f.autodifesa = true; });
        CHECK(dopo_avversario.voto == 3);
        REQUIRE(penalita(dopo_avversario, "In aria", false));
        const Giudizio dopo_nostri = con(G::crisi, [](FattiVolo& f) { f.armi_lasciate = f.lanci_in_aria = 1, f.autodifesa = false, f.fuoco_solo_dei_nostri = true; });
        CHECK(dopo_nostri.voto == 1);
        REQUIRE(penalita(dopo_nostri, "In aria", true));
        CHECK(penalita(dopo_nostri, "In aria", true)->testo.find("solo fuoco dei nostri") != std::string::npos);
        const Giudizio nessuno = con(G::crisi, [](FattiVolo& f) { f.armi_lasciate = f.lanci_in_aria = 1; });
        CHECK(nessuno.voto == 1);
        REQUIRE(penalita(nessuno, "In aria", true));
        CHECK(penalita(nessuno, "In aria", true)->testo.find("prima che l'altro sparasse") != std::string::npos);
        // a guerra iniziata lo stesso: senza il fuoco dell'avversario costa −2 e −1, col fuoco dell'avversario niente
        CHECK(con(G::guerra_limitata, [](FattiVolo& f) { f.armi_lasciate = f.lanci_in_aria = 1, f.fuoco_solo_dei_nostri = true; }).voto == 3);
        CHECK(con(G::guerra_convenzionale, [](FattiVolo& f) { f.armi_lasciate = f.lanci_in_aria = 1, f.fuoco_solo_dei_nostri = true; }).voto == 4);
        CHECK(con(G::guerra_limitata, [](FattiVolo& f) { f.armi_lasciate = f.lanci_in_aria = 1, f.autodifesa = true; }).voto == 5);
    }
    // un compito senza bombe pulito vale il voto di base, in guerra fredda e in crisi, senza penalità
    for (G g : {G::guerra_fredda, G::crisi}) {
        const Giudizio q = con(g, [](FattiVolo& f) { f.compiti = true; });
        CHECK(q.voto == 5);
        CHECK(q.penalita.empty());
        CHECK_FALSE(q.compito_fallito);
    }
    // ciò che l'ordine vietava fa fallire il compito: ognuno con la sua riga e il nome della regola. Il voto di base lo dà chi raccoglie i fatti
    {
        const Giudizio s = con(G::guerra_fredda, [](FattiVolo& f) { f.compiti = true, f.sconfinato = true, f.voto_base = 2; });
        CHECK(s.compito_fallito);
        CHECK(s.voto == 2);
        REQUIRE(penalita(s, "Oltre il confine", false));
        CHECK(penalita(s, "Oltre il confine", false)->punti == 0);
        const Giudizio c = con(G::guerra_fredda, [](FattiVolo& f) { f.compiti = true, f.caccia_in_aria = true, f.voto_base = 2; });
        CHECK(c.compito_fallito);
        REQUIRE(penalita(c, "Se scoperti", false));
        const Giudizio p = con(G::guerra_fredda, [](FattiVolo& f) { f.compiti = true, f.foto = true, f.voto_base = 2, f.negabilita = Negabilita::attribuita; });
        CHECK(p.compito_fallito);
        CHECK(p.voto == 1);   // fallita (2) e le prove in mano agli altri (−2): non sotto 1
        CHECK(penalita(p, "Negabilità", false) != nullptr);
        // senza un compito quei fatti non sono materia del giudizio
        CHECK_FALSE(con(G::guerra_fredda, [](FattiVolo& f) { f.sconfinato = true; }).compito_fallito);
    }
    // la finestra mancata d'un compito: esito parziale, detto coi tratti e non coi bersagli
    {
        const Giudizio q = con(G::guerra_fredda, [](FattiVolo& f) { f.compiti = true, f.finestra_mancata = true, f.voto_base = 3; });
        REQUIRE(penalita(q, "Finestra", false));
        CHECK(penalita(q, "Finestra", false)->testo.find("tratti chiusi fuori dalla finestra") != std::string::npos);
        CHECK(q.voto == 3);
        CHECK_FALSE(q.finestra_fallita);
    }
    // nel volo le due liste si sommano in quella di sempre: chi ha sparato dall'altra parte, e i nostri
    {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        m.passo(invio(), DT);
        for (int i = 0; i < 120; ++i) m.passo({}, DT);
        CHECK(m.volo().fuoco_dei_nostri().size() + m.volo().fuoco_avversario().size() == m.volo().fuoco_nato().size());
    }
}

TEST_CASE("compiti 0.87: le frasi della stazione stanno in due righe di sedici lettere, e la frase intera resta nel registro") {
    for (const char* frase : {"POLIGONO: TRATTO 1, VISTO A 43 KM DA SNR-75", "POLIGONO: TRATTO 2, IN VISTA FINO A 60 KM DA SNR-75", "POLIGONO: TRATTO 3, SEMPRE IN VISTA DA SNR-75",
                              "POLIGONO: TRATTO 4, NON VISTO DA SNR-75", "POLIGONO: TRATTO 12, VISTO A 118 KM DA P-37", "STAZIONE DI PROVA: TRATTO 2, NON VISTO DA AN/TPS-43E"}) {
        CAPTURE(frase);
        const AvvisoCorto a = avviso_corto_di(frase);
        CHECK_FALSE(a.ripiego);
        REQUIRE(a.righe.size() == 2);
        for (const std::string& r : a.righe) {
            CHECK(conta_lettere(r) <= AVVISO_CORTO_LETTERE);
            CHECK(r.find("…") == std::string::npos);
        }
        CHECK(a.righe[0].rfind("TRATTO ", 0) == 0);
    }
    CHECK(avviso_corto("POLIGONO: TRATTO 1, VISTO A 43 KM DA SNR-75") == std::vector<std::string>{"TRATTO 1: VISTO", "A 43 KM SNR-75"});
    CHECK(avviso_corto("POLIGONO: TRATTO 4, NON VISTO DA SNR-75") == std::vector<std::string>{"TRATTO 4:", "NON VISTO SNR-75"});
    // a radio spenta la stazione non si sente e il registro non la scrive; a radio accesa sì
    VoloProva v(DATI);
    v.imposta_partenza(50.9, 11.4, 2000.0, 90.0);
    for (int i = 0; i < 30; ++i) v.passo({}, DT);
    REQUIRE(v.radio_accesa());
    CHECK(v.radio_della_stazione("POLIGONO: TRATTO 1, VISTO A 43 KM DA SNR-75"));
    CHECK(registro_con(v, "POLIGONO: TRATTO 1").size() == 1);
    v.prova_pannello("volume", 0);
    REQUIRE_FALSE(v.radio_accesa());
    CHECK_FALSE(v.radio_della_stazione("POLIGONO: TRATTO 2, NON VISTO DA SNR-75"));
    CHECK(registro_con(v, "POLIGONO: TRATTO 2").empty());
}

TEST_CASE("compiti 0.87: «Poligono in casa» volata sui tratti. La tabella coincide con le battute dei radar, la stazione parla, e con la baia aperta la distanza cresce") {
    // chi guarda, tenuto d'occhio da fuori a ogni passo: dove l'SNR-75 di Seebergen prende la traccia in ogni tratto, e se si esce dal piano
    std::map<int, double> aggancio_snr;
    bool sempre_nel_piano = true;
    double caccia_s = 0.0;
    const auto ogni_passo = [&](ScenaMissione& m) {
        const VoloProva& v = m.volo();
        const Missione& mi = m.missione();
        const int k = mi.compiti().fase();
        const auto& tratti = mi.dati().compiti.tratti;
        if (v.passi() % 60 == 0 && v.patto()) sempre_nel_piano = sempre_nel_piano && v.nel_piano_patto();
        caccia_s = v.caccia_per_noi_s();
        if (k >= static_cast<int>(tratti.size()) || !tratti[static_cast<std::size_t>(k)].conta() || mi.compiti().risultati()[static_cast<std::size_t>(k)].inizio < 0.0 || aggancio_snr.count(k)) return;
        const auto tutti = v.radar_del_volo();
        const auto* snr = radar_di(tutti, "Seebergen SNR-75");
        if (!snr || !snr->radar->traccia(1)) return;
        const auto& s = v.aereo().stato();
        aggancio_snr[k] = std::sqrt(std::pow(snr->radar->x() - s.x, 2) + std::pow(snr->radar->y() - s.y, 2) + std::pow(snr->radar->z() - s.z, 2));
    };
    Volato w = vola("poligono_in_casa", {}, ogni_passo);
    ScenaMissione& m = *w.scena;
    const Missione& mi = m.missione();
    const VoloProva& v = m.volo();
    INFO("volo di " << w.secondi << " s");
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    // i quattro tratti validi, nella finestra, e il rientro: riuscita, voto 5, nessuna penalità. Il coefficiente è 0: le regole di volo della prova non sono quelle di serie
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK(mi.tratti_chiesti() == 4);
    CHECK(mi.tratti_validi() == 4);
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
    REQUIRE(mi.giudizio_del_gradino());
    CHECK(mi.giudizio_del_gradino()->gradino == G::guerra_fredda);
    CHECK(mi.giudizio_del_gradino()->penalita.empty());
    CHECK_FALSE(mi.giudizio_del_gradino()->compito_fallito);
    CHECK(mi.giudizio_del_gradino()->coefficiente == 0.0);
    CHECK(negli_eventi(mi, "tutti i tratti validi, nella finestra"));
    CHECK(mi.riga_compiti() == "Tratti validi 4 su 4.");
    // in casa: sempre dentro il piano della sortita, nessuno ha sparato, nessun caccia si è alzato, niente armi a bordo
    CHECK(sempre_nel_piano);
    CHECK(v.fuoco_nato().empty());
    CHECK(caccia_s == 0.0);
    CHECK(v.armi_lasciate() == 0);
    CHECK(v.kab_rimaste() == 0);
    CHECK_FALSE(negli_eventi(mi, "fuori dal piano"));
    const int pulito = tratto_di(mi, "Di fronte, pulito"), coda = tratto_di(mi, "Di coda, torretta fuori"), baia = tratto_di(mi, "Di fronte, baia aperta"), ventre = tratto_di(mi, "Virata col ventre");
    REQUIRE(pulito >= 0);
    REQUIRE(coda >= 0);
    REQUIRE(baia >= 0);
    REQUIRE(ventre >= 0);
    // --- la tabella coincide con le battute dei radar ---
    // I radar che girano: per ogni tratto la riga si ritrova nella storia dei passaggi che il radar tiene (Radar::storia), fra l'inizio e la fine
    // del tratto. Sul bordo d'un tratto un passaggio può cadere di qua o di là: la tolleranza è di un passaggio, non di più
    const auto tutti = v.radar_del_volo();
    int righe_controllate = 0;
    for (const char* nome : {"INSELSBERG P-37", "INSELSBERG P-18", "Seebergen P-18", "TPS-43E"}) {
        const auto* q = radar_di(tutti, nome);
        REQUIRE(q);
        for (const int k : {pulito, coda, baia}) {
            CAPTURE(nome);
            CAPTURE(k);
            const auto& ris = mi.compiti().risultati()[static_cast<std::size_t>(k)];
            const RigaDistanze* r = riga(mi, k, nome);
            REQUIRE(r);
            int passaggi = 0, battute = 0;
            std::vector<double> viste;
            for (const Passaggio& p : q->radar->storia(1))
                if (p.t >= ris.inizio && p.t <= ris.fine) {
                    ++passaggi, battute += p.scoperto;
                    if (p.scoperto) viste.push_back(p.distanza);
                }
            CHECK(std::abs(r->passaggi - passaggi) <= 1);
            CHECK(std::abs(r->battute - battute) <= 1);
            REQUIRE(r->visto());
            REQUIRE(viste.size() >= 2);
            // la prima, l'ultima e la più lontana sono battute vere di quel radar, con la distanza del modello
            CHECK((r->prima_m == viste[0] || r->prima_m == viste[1]));
            CHECK((r->ultima_m == viste[viste.size() - 1] || r->ultima_m == viste[viste.size() - 2]));
            CHECK(std::find(viste.begin(), viste.end(), r->massima_m) != viste.end());
            CHECK(r->est == q->est);
            ++righe_controllate;
        }
    }
    CHECK(righe_controllate == 12);
    // L'SNR-75, il radar dei tratti: è un radar di tiro, tiene o non tiene. La riga dice dove ha preso la traccia: lo stesso punto visto da fuori
    for (const int k : {pulito, coda, baia, ventre}) {
        CAPTURE(k);
        const RigaDistanze* r = mi.distanza_del_tratto(k);
        REQUIRE(r);
        CHECK(r->radar.find("Seebergen SNR-75") != std::string::npos);
        CHECK(r->inseguimento);
        CHECK(r->tipo == "SNR-75");
        REQUIRE(r->visto());
        REQUIRE(aggancio_snr.count(k));
        CHECK(r->prima_m == doctest::Approx(aggancio_snr[k]).epsilon(0.002));
        CHECK(r->tenuto_s > 5.0);
    }
    // --- con la baia aperta la distanza di scoperta cresce ---
    const RigaDistanze *rp = mi.distanza_del_tratto(pulito), *rb = mi.distanza_del_tratto(baia), *rc = mi.distanza_del_tratto(coda);
    MESSAGE("SNR-75: di fronte pulito " << rp->prima_m / 1000.0 << " km; a baia aperta " << rb->prima_m / 1000.0 << " km; di coda con la torretta tenuto fino a " << rc->ultima_m / 1000.0 << " km");
    CHECK_FALSE(rp->dall_inizio);                  // pulito: non lo vede subito, lo prende avvicinandosi
    CHECK(rp->prima_m > 30000.0);
    CHECK(rp->prima_m < 55000.0);
    CHECK(rb->prima_m > rp->prima_m + 10000.0);    // a baia aperta lo prende almeno dieci chilometri prima
    CHECK_FALSE(rp->baia_aperta);
    CHECK(rb->baia_aperta);
    CHECK_FALSE(rp->torretta_fuori);
    CHECK(rc->torretta_fuori);
    CHECK(rp->aspetto < 30.0);
    CHECK(rc->aspetto > 150.0);
    CHECK(rp->configurazione() == "baia chiusa, torretta dentro, di fronte");
    CHECK(rb->configurazione().rfind("baia aperta, torretta dentro, di fronte", 0) == 0);
    CHECK(rc->configurazione().rfind("baia chiusa, torretta fuori, di coda", 0) == 0);
    // --- 0.88 (correzione D68): ogni cosa detta nella `configurazione` d'un tratto è misurata, e l'aereo era così ---
    // Alla 0.87 il quarto tratto («virata col ventre», chiesto a baia chiusa) cominciava nel passo in cui finiva il terzo, a baie aperte, e non
    // misurava le baie: valeva a baia aperta, e la tabella diceva «BAIA AP.» in cinque righe su sei. Ora fra i due c'è un transito per chiuderle,
    // il tratto misura baie e torretta dal primo passo, e alla prima battuta di ogni radar la baia è chiusa
    {
        const RigaDistanze* rv = mi.distanza_del_tratto(ventre);
        REQUIRE(rv);
        CHECK_FALSE(rv->baia_aperta);
        CHECK_FALSE(rv->torretta_fuori);
        CHECK(rv->configurazione().rfind("baia chiusa, torretta dentro", 0) == 0);
        const int chiudi = tratto_di(mi, "Baie chiuse");
        REQUIRE(chiudi >= 0);
        CHECK(chiudi == ventre - 1);
        CHECK_FALSE(mi.dati().compiti.tratti[static_cast<std::size_t>(chiudi)].conta());
        int righe_ventre = 0;
        for (const RigaDistanze& r : mi.distanze()) {
            CAPTURE(r.radar);
            CAPTURE(r.tratto);
            // la colonna del debriefing: la riga più lunga sta nel foglio (46 lettere da x = 380 finiscono prima del bordo)
            CHECK(conta_lettere(r.configurazione_corta()) <= 46);
            if (!r.visto()) continue;
            if (r.tratto == ventre) ++righe_ventre;
            if (r.tratto == ventre || r.tratto == pulito || r.tratto == coda) CHECK_FALSE(r.baia_aperta);
            if (r.tratto == baia) CHECK(r.baia_aperta);
            if (r.tratto == ventre || r.tratto == pulito || r.tratto == baia) CHECK_FALSE(r.torretta_fuori);
            if (r.tratto == coda) CHECK(r.torretta_fuori);
        }
        CHECK(righe_ventre >= 4);
        // le misure che il foglio ora chiede, prese e a zero secondi fuori posto
        const auto presa = [&](int k, C cosa) {
            for (const auto& e : mi.compiti().risultati()[static_cast<std::size_t>(k)].elementi)
                if (e.m.cosa == cosa) return e.voto > 0 ? e.peggio : -2.0;
            return -1.0;
        };
        CHECK(presa(pulito, C::configurazione) == doctest::Approx(0.0));
        CHECK(presa(coda, C::baie_aperte) == doctest::Approx(0.0));
        CHECK(presa(coda, C::torretta_dentro) >= 0.0);
        CHECK(presa(baia, C::torretta_fuori) == doctest::Approx(0.0));
        CHECK(presa(baia, C::baie_chiuse) >= 0.0);
        CHECK(presa(ventre, C::configurazione) == doctest::Approx(0.0));
    }
    // --- la stazione: una frase per tratto, coi numeri della tabella, corta sul vetro e intera nel registro ---
    const auto frasi = registro_con(v, "POLIGONO: TRATTO ");
    REQUIRE(frasi.size() == 4);
    const auto km = [](double metri) { return std::to_string(static_cast<int>(std::lround(metri / 1000.0))); };
    CHECK(frasi[0] == "POLIGONO: TRATTO 1, VISTO A " + km(rp->prima_m) + " KM DA SNR-75");
    CHECK(frasi[1].rfind("POLIGONO: TRATTO 2, ", 0) == 0);
    CHECK(frasi[2] == "POLIGONO: TRATTO 3, VISTO A " + km(rb->prima_m) + " KM DA SNR-75");
    CHECK(frasi[3].rfind("POLIGONO: TRATTO 4, ", 0) == 0);
    for (const std::string& f : frasi) {
        CAPTURE(f);
        CHECK(f.find("NON VISTO") == std::string::npos);
        const AvvisoCorto a = avviso_corto_di(f);
        CHECK_FALSE(a.ripiego);
        CHECK(a.righe.size() == 2);
        for (const std::string& r : a.righe) CHECK(conta_lettere(r) <= AVVISO_CORTO_LETTERE);
    }
    // il debriefing si disegna: il sommario coi tratti e la pagina delle distanze
    Tela t;
    m.pagina_debriefing(0);
    m.disegna(t, 1.0, {});
    m.pagina_debriefing(4);
    m.disegna(t, 1.0, {});
}

TEST_CASE("compiti 0.87: «Misura». La traccia compare al gradino di quota che il modello prevede; nessuno parla; sconfinare fa fallire") {
    // Il modello, visto da fuori a ogni secondo: per ogni tratto, quanti secondi il TPS-43E della Wasserkuppe avrebbe visto il Prizrak dov'era
    // e com'era (Radar::stima: la stessa fisica del passaggio vero, senza estrazioni). Il radar gira in dieci secondi
    std::map<int, int> visibile_s;
    const auto ogni_passo = [&](ScenaMissione& m) {
        const VoloProva& v = m.volo();
        if (v.passi() % 60 != 0 || v.bersagli_cielo().empty()) return;
        const Missione& mi = m.missione();
        const int k = mi.compiti().fase();
        const auto& tratti = mi.dati().compiti.tratti;
        if (k >= static_cast<int>(tratti.size()) || !tratti[static_cast<std::size_t>(k)].conta()) return;
        const auto tutti = v.radar_del_volo();
        const auto* tps = radar_di(tutti, "TPS-43E");
        if (!tps) return;
        const Passaggio p = tps->radar->stima(v.bersagli_cielo().front(), v.firma(), v.terreno());
        visibile_s[k] += p.visibile && !p.nel_notch && p.pd >= 0.5;
    };
    Volato w = vola("misura", {}, ogni_passo);
    ScenaMissione& m = *w.scena;
    const Missione& mi = m.missione();
    const VoloProva& v = m.volo();
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const int basso = tratto_di(mi, "A 530 metri"), medio = tratto_di(mi, "A 670 metri"), alto = tratto_di(mi, "A 800 metri");
    REQUIRE(basso >= 0);
    REQUIRE(medio >= 0);
    REQUIRE(alto >= 0);
    // i tre tratti validi, senza sconfinare e senza caccia: riuscita
    CHECK(mi.tratti_validi() == 3);
    CHECK(mi.fine() == FineMissione::rientro);
    CHECK_FALSE(mi.sconfinato());
    CHECK(mi.caccia_avversari_s() == 0.0);
    CHECK(mi.esito() == EsitoMissione::riuscita);
    CHECK(mi.voto() == 5);
    REQUIRE(mi.giudizio_del_gradino());
    CHECK_FALSE(mi.giudizio_del_gradino()->compito_fallito);
    // --- la traccia compare al gradino di quota previsto dal modello ---
    // il modello: a 530 m il terreno copre per tutto il tratto; a 670 e a 800 no
    MESSAGE("il modello: visibile per " << visibile_s[basso] << " s a 530 m, " << visibile_s[medio] << " s a 670 m, " << visibile_s[alto] << " s a 800 m");
    CHECK(visibile_s[basso] == 0);
    CHECK(visibile_s[medio] >= 20);
    CHECK(visibile_s[alto] >= 20);
    // il volo: nessuna battuta a 530 m, battute a 670 e a 800. Il primo gradino con una battuta è il primo che il modello dà per visibile
    const RigaDistanze *rb = mi.distanza_del_tratto(basso), *rm = mi.distanza_del_tratto(medio), *ra = mi.distanza_del_tratto(alto);
    REQUIRE(rb);
    REQUIRE(rm);
    REQUIRE(ra);
    MESSAGE("il volo: TPS-43E " << rb->battute << " su " << rb->passaggi << " a 530 m; " << rm->battute << " su " << rm->passaggi << " a 670 m, la prima a " << rm->prima_m / 1000.0 << " km; " << ra->battute << " su "
                                << ra->passaggi << " a 800 m");
    CHECK(rb->radar == "TPS-43E");
    CHECK_FALSE(rb->est);
    CHECK(rb->passaggi >= 2);
    CHECK(rb->battute == 0);
    CHECK(rm->battute >= 2);
    CHECK(ra->battute >= 2);
    CHECK(rm->prima_m > 40000.0);
    CHECK(rm->prima_m < 70000.0);
    int primo_volo = -1, primo_modello = -1;
    for (const int k : {basso, medio, alto}) {
        if (primo_volo < 0 && mi.distanza_del_tratto(k)->battute > 0) primo_volo = k;
        if (primo_modello < 0 && visibile_s[k] >= 10) primo_modello = k;
    }
    CHECK(primo_volo == medio);
    CHECK(primo_volo == primo_modello);
    // e le righe vengono dalla storia del radar: la prima battuta del tratto medio è una battuta vera, con la sua distanza
    {
        const auto tutti = v.radar_del_volo();
        const auto* tps = radar_di(tutti, "TPS-43E");
        REQUIRE(tps);
        const auto& ris = mi.compiti().risultati()[static_cast<std::size_t>(medio)];
        std::vector<double> viste;
        for (const Passaggio& p : tps->radar->storia(1))
            if (p.t >= ris.inizio && p.t <= ris.fine && p.scoperto) viste.push_back(p.distanza);
        REQUIRE_FALSE(viste.empty());
        CHECK(std::find(viste.begin(), viste.end(), rm->prima_m) != viste.end());
    }
    // --- in volo il pilota non sa niente: nessuna frase della stazione ---
    CHECK(registro_con(v, "TRATTO ").empty());
    // --- lo stesso volo tirando dritto dopo P3: si passa il confine, e la missione è fallita per questo, coi tratti validi ---
    PilotaTratti dritto;
    dritto.dritto_dopo_s = 110.0;
    Volato s = vola("misura", dritto);
    const Missione& ms = s.scena->missione();
    REQUIRE(s.scena->fase() == ScenaMissione::Fase::debriefing);
    CHECK(ms.tratti_validi() == 3);
    CHECK(ms.sconfinato());
    CHECK(ms.esito() == EsitoMissione::fallita);
    REQUIRE(ms.giudizio_del_gradino());
    CHECK(ms.giudizio_del_gradino()->compito_fallito);
    CHECK(ms.voto() <= 2);
    CHECK(nelle_osservazioni(ms, "Regola «Oltre il confine»: sconfinato, e l'ordine lo vietava: missione fallita."));
    CHECK(negli_eventi(ms, "sconfinato: a ovest del confine interno"));
    MESSAGE("sconfinando: fine " << static_cast<int>(ms.fine()) << ", voto " << ms.voto() << ", caccia dell'altra parte in aria per " << ms.caccia_avversari_s() << " s");
}

TEST_CASE("compiti 0.87: una missione di prima non ha compiti ed è identica bit per bit a regola accesa e spenta; la scheda coi due ordini nuovi") {
    // «Porta aperta» dal pilota di prova, venticinque secondi, a regola accesa e spenta: stessa impronta a ogni secondo
    std::array<std::vector<std::uint64_t>, 2> impronte;
    for (int quale = 0; quale < 2; ++quale) {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        m.opzioni_gioco().regole.compiti_087 = quale == 0;
        PilotaProva::regole(m.opzioni_gioco().regole);
        m.passo(invio(), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        CHECK_FALSE(m.missione().ha_compiti());
        PilotaProva pilota;
        for (int i = 0; i < 60 * 25; ++i) {
            m.passo(pilota.comandi(m.volo()), DT);
            if (i % 60 == 59) impronte[static_cast<std::size_t>(quale)].push_back(m.impronta());
        }
        CHECK(m.missione().distanze().empty());
        CHECK(registro_con(m.volo(), "TRATTO ").empty());
    }
    CHECK(impronte[0] == impronte[1]);
    // la scheda: a regola accesa i due ordini ci sono e si apre in guerra fredda, sul primo ordine offerto lì; i sei di prima restano ai loro posti
    {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        m.apri_scelta();
        REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
        const auto del_gioco = [&m](int i) { return std::filesystem::path(m.ordini()[static_cast<std::size_t>(i)].file).parent_path() == std::filesystem::path(DATI + "/missioni"); };
        int p4 = -1, p5 = -1, quanti = 0, offerti = 0;
        for (int i = 0; i < static_cast<int>(m.ordini().size()); ++i) {
            const auto& o = m.ordini()[static_cast<std::size_t>(i)];
            if (o.nome == "Poligono in casa") p4 = i;
            if (o.nome == "Misura") p5 = i;
            quanti += del_gioco(i);
            offerti += del_gioco(i) && m.ordine_offerto(i);
        }
        REQUIRE(p4 >= 0);
        REQUIRE(p5 >= 0);
        CHECK(quanti == 15);   // dalla 1.5.0 «Occhio della Rhön», offerta in guerra fredda; dalla 0.104 «Cavalleria a terra», non offerta in guerra fredda; dalla 0.96 anche T11 e T13; dalla 0.89 anche P12 e P18; dalla 0.93 «Zona stretta», il foglio d'esempio della guerra limitata
        CHECK(m.ordini().front().nome == "Porta aperta");
        CHECK(m.situazione() == G::guerra_fredda);
        CHECK(m.ordine_scelto() == p4);
        CHECK(m.ordine_offerto(p4));
        CHECK(m.ordine_offerto(p5));
        CHECK(offerti == 7);   // dalla 1.5.0 anche «Occhio della Rhön»; dalla 0.89 anche P12 e P18, dalla 0.96 T11 e T13
        m.cambia_situazione(1);
        CHECK(m.situazione() == G::crisi);
        CHECK(m.ordine_offerto(p4));
        CHECK_FALSE(m.ordine_offerto(p5));
        m.cambia_situazione(1);
        CHECK_FALSE(m.ordine_offerto(p4));
        Tela t;
        m.disegna(t, 1.0, {});
    }
    // a regola spenta i due fogli non sono ordini, e la scheda si apre com'era: sulla situazione dell'ordine scelto, «Porta aperta»
    {
        ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
        m.opzioni_gioco().regole.compiti_087 = false;
        m.apri_scelta();
        REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
        for (const auto& o : m.ordini()) {
            CHECK(o.nome != "Poligono in casa");
            CHECK(o.nome != "Misura");
        }
        CHECK(m.situazione() == G::guerra_convenzionale);
        CHECK(m.ordine_scelto() == 0);
    }
    // e il foglio vola senza i suoi compiti: nessun tratto, nessun obiettivo
    {
        ScenaMissione m(DATI, DATI + "/missioni/poligono_in_casa.toml");
        m.opzioni_gioco().regole.compiti_087 = false;
        m.opzioni_gioco().regole.partenza_in_volo = true;
        m.passo(invio(), DT);
        REQUIRE(m.fase() == ScenaMissione::Fase::volo);
        for (int i = 0; i < 120; ++i) m.passo({}, DT);
        CHECK_FALSE(m.missione().ha_compiti());
        CHECK(m.missione().primari_totali() == 0);
    }
}

TEST_CASE("compiti 0.87: dalla scheda in guerra fredda il carico è a baie vuote, e così si decolla dalla Sosna") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.apri_scelta();
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
    REQUIRE(m.situazione() == G::guerra_fredda);
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.dati_missione().nome == "Poligono in casa");
    CHECK(m.gradino_del_volo() == G::guerra_fredda);
    // il carico della notte: baie vuote, cannone scarico, nessun avviso
    for (const CaricoBaia& b : m.carico().baie) CHECK(b.vuota());
    CHECK(m.carico().colpi == 0);
    CHECK(m.avviso_del_carico().empty());
    Tela t;
    m.disegna(t, 1.0, {});
    m.foglio_regole(true);
    m.disegna(t, 1.0, {});
    m.foglio_regole(false);
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    VoloProva& v = m.volo();
    REQUIRE(v.a_terra());
    CHECK(v.kab_rimaste() == 0);
    const double massa = v.aereo().massa();
    MESSAGE("massa al decollo a baie vuote: " << massa << " kg");
    CHECK(massa > 21000.0);
    CHECK(massa < 23500.0);
    // il decollo: freno via, manetta al massimo con la postcombustione, la pista tenuta coi pedali, rotazione a 290 km/h, carrello su
    const double prua_pista = v.aereo().prua(), suolo = v.aereo().stato().z;
    double staccato_s = -1.0;
    bool carrello_su = false, pb = false;
    for (int i = 0; i < 60 * 90 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c;
        if (i == 30 && v.freno_stazionamento()) c.freno_fermo = true;
        c.volo.manetta_analogica = true;
        c.volo.manetta = 1.0;
        if (i > 60 && !pb) c.volo.postbruciatore = pb = true;
        const double kmh = v.aereo().velocita_indicata() * 3.6;
        c.volo.pedaliera_analogica = true;
        c.volo.pedaliera = v.a_terra() ? std::clamp(std::remainder(prua_pista - v.aereo().prua(), 360.0) * 0.2, -1.0, 1.0) : 0.0;
        c.volo.cloche_analogica = true;
        c.volo.cloche_x = std::clamp(-v.aereo().rollio() / 40.0, -1.0, 1.0);
        c.volo.cloche_y = kmh < 290.0 ? 0.0 : std::clamp(0.08 * (10.0 - v.aereo().beccheggio()), -0.3, 0.6);
        if (!v.a_terra() && staccato_s < 0.0) staccato_s = i * DT;
        if (!carrello_su && !v.a_terra() && v.aereo().stato().z - suolo > 30.0) c.carrello = carrello_su = true;
        m.passo(c, DT);
    }
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    REQUIRE_FALSE(v.schiantato());
    MESSAGE("a baie vuote: staccato a " << staccato_s << " s; dopo 90 s a " << v.aereo().stato().z - suolo << " m sulla pista, " << v.aereo().velocita_indicata() * 3.6 << " km/h");
    CHECK(staccato_s > 0.0);
    CHECK(staccato_s < 60.0);
    CHECK_FALSE(v.a_terra());
    CHECK(v.aereo().stato().z - suolo > 200.0);
    CHECK(v.aereo().velocita_indicata() * 3.6 > 350.0);
    CHECK(m.missione().ha_compiti());
    CHECK(m.registro().testa.conflitto == "guerra_fredda");
    CHECK(m.registro().testa.carico == m.carico().in_testo());
}
