// L'addestramento (nodo 71): gli esercizi si leggono e si riscrivono uguali, il giudice chiude le fasi e dà i voti dalle soglie, il finale fino a
// fermarsi ha il voto delle misure, il volo libero non ne ha, e niente di tutto questo tocca il teatro della guerra. Il nastro di un esercizio è fedele.
#include "disposizioni.hpp"
#include "doctest.h"

#include <cmath>
#include <filesystem>
#include <fstream>
#include <set>
#include <string>
#include <tuple>

#include "meteo.hpp"
#include "missione.hpp"
#include "traffico_aereo.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
const VoloProva& teatro() {
    static const VoloProva v(DATI);
    return v;
}
std::string cartella_prova() {
    const auto p = std::filesystem::temp_directory_path() / "prizrak_prove_addestramento";
    std::filesystem::create_directories(p);
    return p.string();
}
// PRIZRAK_FOTO_ADDESTRAMENTO=cartella: le pagine si salvano, per guardarle
void foto(ScenaMissione& m, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_ADDESTRAMENTO");
    if (!c) return;
    Tela t;
    m.disegna(t, 0.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", m.palette());
}
std::vector<std::filesystem::path> esercizi() {
    std::vector<std::filesystem::path> f;
    for (const auto& e : std::filesystem::directory_iterator(DATI + "/addestramento"))
        if (e.path().extension() == ".toml") f.push_back(e.path());
    std::sort(f.begin(), f.end());
    return f;
}
// un esercizio fatto apposta: si parte in volo nella zona dell'esercizio 2, e le fasi sono quelle date
DatiMissione su_misura(VoloProva& v, std::vector<FaseEsercizio> fasi) {
    DatiMissione d = DatiMissione::carica(DATI + "/addestramento/es02_zona.toml", v.terreno());
    d.esercizio.fasi = std::move(fasi);
    v.imposta_partenza(d.partenza[0], d.partenza[1], d.partenza[2], d.partenza[3]);
    return d;
}
}  // namespace

TEST_CASE("addestramento: gli esercizi si leggono, hanno fasi e zona, e il file scritto si rilegge uguale") {
    const auto f = esercizi();
    REQUIRE(f.size() >= 5);
    std::set<int> numeri;
    for (const auto& p : f) {
        CAPTURE(p.string());
        const DatiMissione d = DatiMissione::carica(p.string(), teatro().terreno());
        CHECK(d.esercizio.attivo());
        CHECK_FALSE(d.esercizio.libero);
        CHECK(d.esercizio.fasi.size() >= 3);
        CHECK(d.esercizio.zona_raggio_m > 0.0);
        CHECK(d.primari.empty());
        CHECK(numeri.insert(d.ordine).second);   // ognuno col suo numero
        for (const auto& r : d.righe) CHECK(decodifica_utf8(r).size() <= 32);   // la riga della macchina da scrivere
        for (const auto& fa : d.esercizio.fasi)
            for (const auto& m : fa.misure) {
                CHECK(m.soglie[0] > 0.0);
                CHECK(m.soglie[0] < m.soglie[1]);
                CHECK(m.soglie[1] < m.soglie[2]);
            }
        const std::string scritto = cartella_prova() + "/riletto.toml";
        std::ofstream(scritto) << d.in_toml();
        const DatiMissione r = DatiMissione::carica(scritto, teatro().terreno());
        REQUIRE(r.esercizio.fasi.size() == d.esercizio.fasi.size());
        CHECK(r.esercizio.zona_raggio_m == doctest::Approx(d.esercizio.zona_raggio_m));
        CHECK(r.esercizio.classe == d.esercizio.classe);
        for (std::size_t k = 0; k < d.esercizio.fasi.size(); ++k) {
            const auto &a = d.esercizio.fasi[k], &b = r.esercizio.fasi[k];
            CHECK(a.nome == b.nome);
            CHECK(a.compito == b.compito);
            CHECK(a.fine == b.fine);
            CHECK(a.valore == doctest::Approx(b.valore));
            CHECK(a.punto == b.punto);
            REQUIRE(a.misure.size() == b.misure.size());
            for (std::size_t j = 0; j < a.misure.size(); ++j) {
                CHECK(a.misure[j].cosa == b.misure[j].cosa);
                CHECK(a.misure[j].valore == doctest::Approx(b.misure[j].valore));
                CHECK(a.misure[j].soglie[2] == doctest::Approx(b.misure[j].soglie[2]));
                CHECK(a.misure[j].dopo_s == doctest::Approx(b.misure[j].dopo_s));
            }
        }
    }
    // un file sbagliato si dice: una fine o una misura che non esistono, le soglie che non sono tre
    std::ifstream primo(f.front());
    const std::string base{std::istreambuf_iterator<char>(primo), {}};
    for (const auto& [da, a, errore] : {std::tuple{"fine = \"in_aria\"", "fine = \"in_cielo\"", "fine «in_cielo»"},
                                        std::tuple{"cosa = \"asse\", soglie = [5, 10, 20]", "cosa = \"bravura\", soglie = [5, 10, 20]", "misura «bravura»"},
                                        std::tuple{"cosa = \"asse\", soglie = [5, 10, 20]", "cosa = \"asse\", soglie = [5, 10]", "tre"}}) {
        std::string s = base;
        REQUIRE(s.find(da) != std::string::npos);
        s.replace(s.find(da), std::string(da).size(), a);
        const std::string sbagliato = cartella_prova() + "/sbagliato.toml";
        std::ofstream(sbagliato) << s;
        CHECK_THROWS_WITH_AS(DatiMissione::carica(sbagliato, teatro().terreno()), doctest::Contains(errore), std::runtime_error);
    }
}

TEST_CASE("addestramento: il giudice chiude le fasi in ordine, dà i voti dalle soglie, e finito l'esercizio la missione rientra") {
    VoloProva v(DATI);
    FaseEsercizio a, b, c;
    a.nome = "Dritto", a.fine = FaseEsercizio::Fine::durata, a.valore = 3.0;
    b.nome = "Virata", b.fine = FaseEsercizio::Fine::virata, b.valore = 20.0;
    c.nome = "Ancora dritto", c.fine = FaseEsercizio::Fine::durata, c.valore = 2.0;
    DatiMissione d = su_misura(v, {a, b, c});
    // le misure su quel che c'è alla partenza: la velocità con soglie larghe fa 5, l'inclinazione di 60° non la tiene nessuno e fa 2
    const double kmh = v.aereo().velocita_indicata() * 3.6;
    d.esercizio.fasi[0].misure.push_back({MisuraEsercizio::Cosa::velocita, kmh, {30.0, 60.0, 90.0}, 0.0});
    d.esercizio.fasi[2].misure.push_back({MisuraEsercizio::Cosa::inclinazione, 60.0, {5.0, 10.0, 15.0}, 0.0});
    Missione m(d);
    REQUIRE(m.addestramento());
    CHECK(m.esercizio().compito().find("FASE 1 DI 3") == 0);
    ComandiBanco q;
    q.volo.cloche_analogica = q.volo.manetta_analogica = true;
    q.volo.manetta = 0.6;
    for (int i = 0; i < 60 * 60 && !m.finita(); ++i) {
        // dopo la prima fase, a destra con 30° d'inclinazione, il muso un po' su
        const bool vira = m.esercizio().fase() == 1;
        q.volo.cloche_x = std::clamp(((vira ? 30.0 : 0.0) - v.aereo().rollio()) * 0.02, -0.5, 0.5);
        q.volo.cloche_y = std::clamp(-v.aereo().velocita_verticale() * 0.02, -0.3, 0.3);
        v.passo(q, DT);
        m.passo(v, DT);
    }
    REQUIRE(m.finita());
    CHECK(m.fine() == FineMissione::rientro);
    CHECK(m.esercizio().compiuto());
    const auto& r = m.esercizio().risultati();
    REQUIRE(r.size() == 3);
    CHECK(r[0].elementi[0].voto == 5);
    CHECK(r[2].elementi[0].voto == 2);
    CHECK(r[1].fine - r[1].inizio > 2.0);   // venti gradi non si girano in un attimo
    CHECK(m.voto() == 2);                    // un elemento da 2 fa 2 tutto il volo
    CHECK(m.esito() == EsitoMissione::parziale);
    bool fase_in_cronologia = false, compiuto = false;
    for (const auto& e : m.eventi()) fase_in_cronologia |= e.testo == "fase 2, Virata: 5", compiuto |= e.testo == "esercizio compiuto";
    CHECK(fase_in_cronologia);
    CHECK(compiuto);
    bool da_curare = false;
    for (const auto& o : m.osservazioni()) da_curare |= o.find("Da curare: Ancora dritto, inclinazione.") == 0;
    CHECK(da_curare);
}

TEST_CASE("addestramento: non finito o fuori dalla zona è da 2; il volo libero non ha voto") {
    {
        // senza mai virare la seconda fase non si chiude: interrotto, è da 2
        VoloProva v(DATI);
        FaseEsercizio a, b;
        a.nome = "Dritto", a.fine = FaseEsercizio::Fine::durata, a.valore = 1.0;
        b.nome = "Virata", b.fine = FaseEsercizio::Fine::virata, b.valore = -90.0;
        Missione m(su_misura(v, {a, b}));
        for (int i = 0; i < 60 * 5; ++i) v.passo({}, DT), m.passo(v, DT);
        m.passo(v, DT, true);
        CHECK(m.fine() == FineMissione::interrotta);
        CHECK(m.esercizio().fase() == 1);
        CHECK(m.voto() == 2);
        CHECK(m.osservazioni().front() == "Esercizio non compiuto: fermo alla fase 2, Virata.");
    }
    {
        // compiuto, ma uscendo dalla zona
        VoloProva v(DATI);
        FaseEsercizio a;
        a.nome = "Dritto", a.fine = FaseEsercizio::Fine::durata, a.valore = 3.0;
        DatiMissione d = su_misura(v, {a});
        d.esercizio.zona_raggio_m = 200.0;
        Missione m(d);
        for (int i = 0; i < 60 * 5 && !m.finita(); ++i) v.passo({}, DT), m.passo(v, DT);
        CHECK(m.esercizio().compiuto());
        CHECK(m.esercizio().fuori_zona());
        CHECK(m.voto() == 2);
    }
    {
        VoloProva v(DATI);
        DatiMissione d = su_misura(v, {});
        d.esercizio.libero = true;
        Missione m(d);
        for (int i = 0; i < 60 * 3; ++i) v.passo({}, DT), m.passo(v, DT);
        m.passo(v, DT, true);
        CHECK(m.voto() == 0);
        CHECK(m.esito() == EsitoMissione::parziale);
        CHECK(m.osservazioni().front() == "Volo libero: senza voto.");
        CHECK(m.esercizio().compito() == "VOLO LIBERO: E CHIUDE IL VOLO");
    }
}

TEST_CASE("addestramento: il finale nelle nubi fino a fermarsi ha il voto del contatto, del sentiero e della corsa") {
    const std::string cartella = cartella_prova() + "/finale";
    std::filesystem::remove_all(cartella);
    ScenaMissione m(DATI, DATI + "/addestramento/es04_avvicinamento.toml");
    m.salva_replay_in(cartella);
    m.decolla();
    VoloProva& v = m.volo();
    // a 8 km dalla soglia, sul sentiero e a 334 km/h, come la prova dell'atterraggio: la discesa sull'asse si chiude subito
    const PistaGuida p = v.pista_sosna();
    const double g = 3.14159265358979 / 180.0, ux = std::sin(p.prua * g), uy = std::cos(p.prua * g);
    const double sx = p.x - ux * p.lunghezza / 2.0, sy = p.y - uy * p.lunghezza / 2.0, d0 = 8000.0;
    double lat = 0.0, lon = 0.0;
    v.terreno().gradi(sx - ux * d0, sy - uy * d0, lat, lon);
    v.imposta_partenza_quota(lat, lon, p.z + 15.0 + d0 * std::tan(GuidaAtterraggio::SENTIERO * g), p.prua, 334.0, 3000.0);
    v.guida_su("Sosna");
    v.turbolenza(0.0);   // il pilota della prova non è uno vero: aria ferma, come nella prova dell'atterraggio
    ComandiBanco c;
    c.carrello = true;
    m.passo(c, DT);
    for (int i = 0; i < 3; ++i) {
        ComandiBanco f;
        f.flap_giu = true;
        m.passo(f, DT);
    }
    c = {};
    c.volo.cloche_analogica = c.volo.manetta_analogica = true;
    bool tocca = false, para = false;
    int dopo = 0;
    double becc_prima = v.aereo().beccheggio(), assetto_sentiero = -99.0;
    for (int i = 0; i < 60 * 240 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        const auto& s = v.aereo().stato();
        const LetturaGuida l = v.guida().leggi(s.x, s.y, s.z);
        const double h = s.z - p.z, scende = -v.aereo().verso_mondo({s.u, s.v, s.w})[2], kmh = v.aereo().velocita_indicata() * 3.6;
        ComandiBanco q = c;
        if (!tocca) {
            double voluta = std::sin(GuidaAtterraggio::SENTIERO * g) * s.u;
            if (h > 20.0) voluta += std::clamp(l.sentiero * 8.0, -3.0, 3.0);
            q.volo.cloche_y = std::clamp((scende - voluta) * 0.12 + (v.aereo().nz() < 1.0 ? 0.05 : 0.0), -0.4, 0.4);
            if (h < 9.0) {
                if (assetto_sentiero < -90.0) assetto_sentiero = v.aereo().beccheggio();
                const double voluto = assetto_sentiero + std::min((9.0 - h) * 0.6, 4.0);
                q.volo.cloche_y = std::clamp((voluto - v.aereo().beccheggio()) * 0.08 - (v.aereo().beccheggio() - becc_prima) / DT * 0.06, -0.4, 0.4);
            }
            q.volo.cloche_x = std::clamp(-l.lato * 0.002 - v.aereo().rollio() * 0.03 - std::remainder(v.aereo().prua() - p.prua, 360.0) * 0.02, -0.5, 0.5);
            q.aerofreno = h > 2.0;
            q.volo.manetta = h < 9.0 ? 0.0 : std::clamp(0.35 + (334.0 - kmh) * 0.03, 0.0, 1.0);
        } else {
            q.volo.manetta = 0.0;
            q.volo.cloche_y = kmh < 200.0 ? -0.3 : 0.0;
            q.volo.pedaliera = std::clamp(-l.lato * 0.02 - std::remainder(v.aereo().prua() - p.prua, 360.0) * 0.1, -1.0, 1.0);
            q.aerofreno = true;
            q.freni = ++dopo > 180;
            q.paracadute = kmh < 320.0 && !para;
            para |= q.paracadute;
        }
        becc_prima = v.aereo().beccheggio();
        if (i == 60 * 20) foto(m, "addestramento_finale");
        m.passo(q, DT);
        tocca |= v.a_terra();
    }
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const Missione& mi = m.missione();
    CHECK(mi.fine() == FineMissione::rientro);
    REQUIRE(mi.esercizio().compiuto());
    const auto& fin = mi.esercizio().risultati()[1];
    for (const auto& e : fin.elementi) {
        const std::string nome = MisuraEsercizio::nome(e.m.cosa);
        CAPTURE(nome);
        CHECK(e.voto >= 3);   // il pilota della prova tiene il sentiero e tocca piano
        MESSAGE(nome << " " << e.peggio << " → " << e.voto);
    }
    CHECK(mi.esercizio().risultati()[2].elementi[0].voto >= 4);   // la corsa sull'asse
    CHECK(mi.voto() >= 3);
    CHECK(mi.esito() == EsitoMissione::riuscita);
    m.pagina_debriefing(0);
    foto(m, "addestramento_debriefing");
    CHECK_FALSE(m.registro().testa.testo_missione.empty());   // il nastro porta il file dell'esercizio (qui la partenza è stata spostata a mano: non si rivede)
}

TEST_CASE("addestramento: dagli ordini con A; il volo libero va e torna, e il teatro della guerra non lo vede") {
    const std::string cartella = cartella_prova() + "/scena";
    std::filesystem::remove_all(cartella);
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella);
    m.apri_scelta();
    REQUIRE(m.fase() == ScenaMissione::Fase::scelta);
    const int sortite = m.stato_teatro().sortite;
    foto(m, "addestramento_ordini");
    ComandiBanco a;
    a.asservire = true;
    m.passo(a, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::addestramento);
    CHECK(m.ingrandita());   // Esc torna agli ordini: non esce dal gioco
    REQUIRE(m.esercizi().size() == esercizi().size() + 1);
    CHECK(m.esercizi().back().nome == "Volo libero");
    for (std::size_t i = 1; i < m.esercizi().size() - 1; ++i) CHECK(m.esercizi()[i - 1].ordine < m.esercizi()[i].ordine);
    foto(m, "addestramento_scheda");
    // il primo, il circuito: dalla pista, e interrotto subito è da 2
    ComandiBanco invio1;
    invio1.conferma = true;
    m.passo(invio1, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    foto(m, "addestramento_briefing");
    m.passo(invio1, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK(m.volo().aereo().a_terra());
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.missione().voto() == 2);
    CHECK(m.missione().osservazioni().front() == "Esercizio non compiuto: fermo alla fase 1, Decollo.");
    m.passo(invio1, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::addestramento);
    // il volo libero: in volo, di notte; il clic sulla riga lo sceglie, quelli sui valori li cambiano
    const int libero = static_cast<int>(m.esercizi().size()) - 1;
    ComandiBanco k;
    k.clic = {ClicSchermo::Tipo::sinistro, m.riga_esercizio(libero).x + 10, m.riga_esercizio(libero).y + 10};
    m.passo(k, DT);
    REQUIRE(m.esercizio_scelto() == libero);
    k.clic = {ClicSchermo::Tipo::sinistro, ScenaMissione::riga_libero(0).x + 150, ScenaMissione::riga_libero(0).y + 10};
    m.passo(k, DT);
    k.clic = {ClicSchermo::Tipo::sinistro, ScenaMissione::riga_libero(1).x + 150, ScenaMissione::riga_libero(1).y + 10};
    m.passo(k, DT);
    m.passo(k, DT);
    CHECK(m.volo_libero().in_volo);
    CHECK(m.volo_libero().ora == 3);
    foto(m, "addestramento_libero");
    ComandiBanco invio;
    invio.conferma = true;
    m.passo(invio, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    foto(m, "addestramento_libero_briefing");
    CHECK(m.dati_missione().esercizio.libero);
    CHECK(m.dati_missione().ora[0] == 22);
    m.passo(invio, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK_FALSE(m.volo().aereo().a_terra());
    for (int i = 0; i < 60 * 10; ++i) m.passo({}, DT);
    foto(m, "addestramento_striscia");
    ComandiBanco e;
    e.fine_missione = true;
    m.passo(e, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.missione().voto() == 0);
    CHECK(m.registro().testa.voto == 0);
    CHECK(m.registro().testa.stato.empty());
    foto(m, "addestramento_libero_debriefing");
    // dal debriefing si torna agli esercizi, e il teatro è com'era
    m.passo(invio, DT);
    CHECK(m.fase() == ScenaMissione::Fase::addestramento);
    CHECK(m.stato_teatro().sortite == sortite);
    ComandiBanco esc;
    esc.indietro = true;
    m.passo(esc, DT);
    CHECK(m.fase() == ScenaMissione::Fase::scelta);
    CHECK_FALSE(m.ingrandita());   // dagli ordini Esc esce, come c'è scritto
    ComandiBanco nove;
    nove.mfd_tasto = 8;
    m.passo(nove, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::rapida);
    CHECK(m.ingrandita());   // anche dalla partita veloce si torna agli ordini
    m.passo(esc, DT);
    CHECK(m.fase() == ScenaMissione::Fase::scelta);
    // il nastro del volo libero si rivede uguale
    ScenaReplay r(DATI, m.registro());
    r.completa();
    CHECK_FALSE(r.divergenza());
}

TEST_CASE("addestramento: ogni esercizio sta dalla nostra parte del confine, partenza, punti e tratti") {
    const CalendarioAereo cal = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", teatro().terreno());
    for (const auto& p : esercizi()) {
        CAPTURE(p.string());
        const DatiMissione d = DatiMissione::carica(p.string(), teatro().terreno());
        double x = 0.0, y = 0.0;
        teatro().terreno().metri(d.partenza[0], d.partenza[1], x, y);
        CHECK(cal.a_est(x, y));
        for (const auto& q : d.rotta) {
            CAPTURE(q.nome);
            CHECK(cal.a_est(q.x, q.y));
            // il tratto dal punto di prima, ogni chilometro
            const double l = std::hypot(q.x - x, q.y - y);
            bool fuori = false;
            for (double s = 0.0; s < l; s += 1000.0) fuori |= !cal.a_est(x + (q.x - x) * s / l, y + (q.y - y) * s / l);
            CHECK_FALSE(fuori);
            x = q.x, y = q.y;
        }
    }
}

TEST_CASE("addestramento: l'istruttore spegne il motore, il FIX chiude la sua fase, le emissioni si contano, l'E-3 si guarda") {
    {
        // l'esercizio 13: il motore destro si spegne al primo passo della prima fase
        ScenaMissione m(DATI, DATI + "/addestramento/es13_un_motore.toml");
        m.decolla();
        REQUIRE(m.volo().aereo().motore_acceso(1));
        for (int i = 0; i < 3; ++i) m.passo({}, DT);
        CHECK_FALSE(m.volo().aereo().motore_acceso(1));
        CHECK(m.volo().aereo().motore_acceso(0));
    }
    {
        // l'esercizio 6: il Doppler si spegne, e l'inerziale comincia a derivare
        ScenaMissione m(DATI, DATI + "/addestramento/es06_navigazione.toml");
        m.decolla();
        REQUIRE(m.volo().avionica().inserito(Avionica::doppler));
        for (int i = 0; i < 60 * 20; ++i) m.passo({}, DT);
        CHECK_FALSE(m.volo().avionica().inserito(Avionica::doppler));
        CHECK(m.volo().avionica().errore_nav_m() > 5.0);
    }
    {
        VoloProva v(DATI);
        FaseEsercizio a, b;
        a.nome = "Silenzio", a.fine = FaseEsercizio::Fine::durata, a.valore = 3.0;
        a.misure.push_back({MisuraEsercizio::Cosa::emissioni, 0.0, {1.0, 2.0, 5.0}, 0.0});
        b.nome = "FIX", b.fine = FaseEsercizio::Fine::fix;
        b.misure.push_back({MisuraEsercizio::Cosa::errore_nav, 0.0, {300.0, 600.0, 1000.0}, 0.0});
        Missione m(su_misura(v, {a, b}));
        for (int i = 0; i < 60 * 4; ++i) v.passo({}, DT), m.passo(v, DT);
        REQUIRE(m.esercizio().fase() == 1);
        // di serie radioaltimetro e Doppler sono accesi: tre secondi di emissioni, voto 3
        CHECK(m.esercizio().risultati()[0].elementi[0].peggio == doctest::Approx(3.0).epsilon(0.02));
        CHECK(m.esercizio().risultati()[0].elementi[0].voto == 3);
        for (int i = 0; i < 60; ++i) v.passo({}, DT), m.passo(v, DT);
        CHECK(m.esercizio().fase() == 1);   // senza FIX la fase resta aperta
        // il FIX per sorvolo: sul prossimo punto della rotta, che qui si mette sotto l'aereo
        v.imposta_rotta({{"F", v.aereo().stato().x, v.aereo().stato().y, -1.0, 1}}, 2000.0);
        v.prova_fix();
        v.passo({}, DT), m.passo(v, DT);
        CHECK(m.esercizio().compiuto());
        CHECK(m.esercizio().risultati()[1].elementi[0].voto > 0);
    }
    {
        // l'esercizio 11: in crisi, l'E-3 di ovest al traverso della prua 0
        ScenaMissione m(DATI, DATI + "/addestramento/es11_awacs.toml");
        m.decolla();
        for (int i = 0; i < 60 * 20; ++i) m.passo({}, DT);
        REQUIRE(m.volo().awacs_vicino() != nullptr);
        const auto& l = m.missione().esercizio().letture();
        REQUIRE_FALSE(l.empty());
        CHECK(l[0].rfind("ANGOLO E-3 ", 0) == 0);
        const double angolo = std::atof(l[0].substr(11).c_str());
        MESSAGE(l[0] << " · " << (l.size() > 1 ? l[1] : std::string()));
        CHECK(angolo > 70.0);
        CHECK(angolo <= 90.0);
        foto(m, "addestramento_e3_volo");
        m.volo().scegli_vista("carta");
        foto(m, "addestramento_e3_carta");
    }
}

TEST_CASE("addestramento: sedici righe stanno nel foglio, e le frecce le scorrono") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella_prova() + "/righe");
    m.apri_addestramento();
    const int n = static_cast<int>(m.esercizi().size());
    REQUIRE(n >= 16);
    const Rettangolo u = m.riga_esercizio(n - 1);
    CHECK(u.y + u.h <= fondo(addestramento::ELENCO));
    ComandiBanco giu;
    giu.volo.dir_y = 1;
    for (int i = 0; i < 20; ++i) {
        m.passo(giu, DT);
        m.passo({}, DT);
    }
    CHECK(m.esercizio_scelto() == n - 1);
    foto(m, "addestramento_sedici");
    // il briefing dell'esercizio 11: l'orbita dell'E-3 di crisi sulla carta, a matita rossa
    m.scegli_esercizio(10);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.dati_missione().nome == "Di traverso all'E-3");
    CHECK_FALSE(m.volo().orbite_awacs().empty());
    foto(m, "addestramento_e3_briefing");
}

TEST_CASE("addestramento, 0.73.1: l'esercizio 14 vola d'estate, e nella sua zona c'è almeno una cella viva per tutte le fasi") {
    const DatiMissione d = DatiMissione::carica(DATI + "/addestramento/es14_temporali.toml", teatro().terreno());
    REQUIRE(d.giorno_foglio == 182);   // il 1° luglio 1986
    CHECK(d.mese_foglio == 7);
    CHECK(d.giorno_del_volo(true) == 182);
    CHECK(d.giorno_del_volo(false) == 290);   // con la regola spenta, il 17 ottobre come prima
    REQUIRE(d.regime == "fronte_freddo");
    REQUIRE(d.esercizio.zona_raggio_m > 0.0);
    const Meteo m = Meteo::carica(DATI + "/scenari/meteo.toml");
    const double ora0 = d.ora[0] + d.ora[1] / 60.0 + d.ora[2] / 3600.0;
    // le tre fasi: 30 s, il punto B (210 s previsti), un minuto. Sei minuti dalla partenza, a passi di 10 s
    for (double s = 0.0; s <= 360.0; s += 10.0) {
        const StatoMeteo st = m.fisso(d.regime, d.giorno_foglio, ora0 + s / 3600.0);
        int vive = 0;
        for (const CellaMeteo& c : st.celle)
            if (c.vive(st.tempo_h) > 0.1 && std::hypot(c.x(st.tempo_h) - d.esercizio.zona_x, c.y(st.tempo_h) - d.esercizio.zona_y) < d.esercizio.zona_raggio_m) ++vive;
        CHECK(vive >= 1);
    }
}
