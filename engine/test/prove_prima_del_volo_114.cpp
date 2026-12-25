// Nodo 114 (1.12.0): le schermate di prima del volo sulla tela intera. Il calendario oltre novembre (D106), le scritte nei loro fogli per ogni missione ed
// esercizio, i clic uguali ai tasti, il profilo della rotta contro la visibilità del gioco, i retini della carta (D98), le novità dal comando (D97)

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "avversario.hpp"
#include "carico.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "grafica/caratteri.hpp"
#include "mascherina.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "pilota_prova.hpp"
#include "pilota_ricognizione.hpp"
#include "profilo_rotta.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "tavolo.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;

ComandiBanco clic(const Rettangolo& r, double fx = 0.5) {
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, r.x + static_cast<int>(r.w * fx), mezzo_y(r)};
    return c;
}
ComandiBanco tasto(int k) {
    ComandiBanco c;
    c.mfd_tasto = k;
    return c;
}
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
ComandiBanco esc() {
    ComandiBanco c;
    c.indietro = true;
    return c;
}
std::string cartella(const std::string& n) {
    const auto p = std::filesystem::temp_directory_path() / ("prizrak_prove_114_" + n);
    std::filesystem::create_directories(p);
    return p.string();
}

// Ogni scritta sta in un foglio, nessun foglio ne taglia una, e nessuna sta sopra un'altra. I nomi dentro un riquadro ritagliato (le carte) non contano
// per il bordo: li taglia la cornice, come sulla carta F3. Due righe possono toccarsi di due punti: è la gamba di una «g» accanto alla cima di una «l»
int controlla(Scena& s, const std::string& nome) {
    Tela t;
    SpiaScritte spia;
    spia_scritte = &spia;
    s.disegna(t, 1.0, {});
    spia_scritte = nullptr;
    int male = 0;
    const auto dice = [&](const std::string& che) {
        ++male;
        if (male <= 6) MESSAGE(nome << ": " << che);
    };
    std::vector<SpiaScritte::Scritta> v;
    for (const auto& q : spia.scritte) {
        // l'alone scrive lo stesso testo più volte attorno al suo posto: ne vale uno
        if (std::any_of(v.begin(), v.end(), [&](const auto& p) { return p.testo == q.testo && std::abs(p.x - q.x) <= 4 && std::abs(p.y - q.y) <= 4; })) continue;
        v.push_back(q);
    }
    for (const auto& q : spia.tagliate)
        if (!q.ritagliata) dice("un foglio taglia «" + q.testo + "»");
    for (std::size_t i = 0; i < v.size(); ++i) {
        const auto& q = v[i];
        if (!q.ritagliata && std::none_of(spia.fogli.begin(), spia.fogli.end(), [&](const auto& f) { return q.x > f.x && q.y > f.y && q.x + q.w < f.x + f.w && q.y + q.h < f.y + f.h; }))
            dice("«" + q.testo + "» esce dal suo foglio (" + std::to_string(q.x) + "," + std::to_string(q.y) + ")");
        for (std::size_t k = 0; k < i; ++k) {
            const auto& p = v[k];
            const int dx = std::min(p.x + p.w, q.x + q.w) - std::max(p.x, q.x), dy = std::min(p.y + p.h, q.y + q.h) - std::max(p.y, q.y);
            if (dx > 2 && dy > 2) dice("«" + p.testo + "» e «" + q.testo + "» una sull'altra (" + std::to_string(q.x) + "," + std::to_string(q.y) + ")");
        }
    }
    CHECK_MESSAGE(male == 0, nome << ": " << male << " scritte fuori posto");
    return static_cast<int>(v.size());
}

struct Finti final : ServiziIngressi {
    std::string nome_tasto(int sc) const override { return Mascherina::scritta(sc, true); }
    std::vector<StatoDispositivo> dispositivi() const override { return {StatoDispositivo{"Thrustmaster T.A320 Pilot", {0.3, -0.5, 0.0, 0.9}, std::vector<bool>(17, false), 0, 1}}; }
    void applica(const Comandi&) override {}
    void cattura(bool) override {}
    int tasto_catturato() override { return -1; }
    bool salva(const Comandi&, const std::string&) override { return true; }
    bool carica(const std::string&, Comandi&) override { return false; }
};

// la situazione più alta in cui quell'ordine si offre
bool prepara(ScenaMissione& s, int i) {
    for (int g = N_GRADINI - 1; g >= 0; --g) {
        s.imposta_situazione(static_cast<Gradino>(g));
        if (s.ordine_offerto(i)) {
            s.scegli_ordine(i);
            return s.fase() == ScenaMissione::Fase::briefing;
        }
    }
    return false;
}

void briefing_carico_fascicolo(ScenaMissione& s, const std::string& nome) {
    controlla(s, nome + ", briefing");
    s.passo(clic(briefing::ORDINE), DT);
    controlla(s, nome + ", regole");
    s.passo(clic(briefing::ORDINE), DT);
    s.passo(clic(briefing::BOTTONE_LEGENDA), DT);
    controlla(s, nome + ", filtri");
    s.passo(clic({briefing::LEGENDA.x + 200, briefing::LEGENDA.y + 2, 4, 4}), DT);   // sul titolo: si chiude
    CHECK_FALSE(s.legenda_aperta());
    for (int k = 0; k < ScenaMissione::PAGINE_FASCICOLO_B; ++k) {
        s.apri_fascicolo(k);
        controlla(s, nome + ", fascicolo " + std::to_string(k + 1));
    }
    s.apri_fascicolo(-1);
    s.passo(tasto(9), DT);
    controlla(s, nome + ", carico");
}

void missioni(int da, int a) {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.salva_replay_in(cartella("missioni"));
    for (int i = da; i < a; ++i) {
        s.apri_scelta();
        REQUIRE(i < static_cast<int>(s.ordini().size()));
        const std::string nome = s.ordini()[static_cast<std::size_t>(i)].nome;
        REQUIRE_MESSAGE(prepara(s, i), nome);
        briefing_carico_fascicolo(s, nome);
    }
}

const std::vector<ProfiloRotta::Campione>& campioni(const ProfiloRotta& p) { return p.campioni; }
}  // namespace

TEST_CASE("nodo 114 (D106): dopo il 30 novembre viene il 1° dicembre, dopo il 31 dicembre il 1987") {
    const auto e = [](int giorni, int g, int m, int a) {
        const DataCalendario c = data_dal_17_ottobre(giorni);
        CAPTURE(giorni);
        CHECK(c.giorno == g);
        CHECK(c.mese == m);
        CHECK(c.anno == a);
    };
    e(0, 17, 10, 1986), e(-14, 3, 10, 1986), e(14, 31, 10, 1986), e(15, 1, 11, 1986), e(44, 30, 11, 1986), e(45, 1, 12, 1986), e(55, 11, 12, 1986), e(75, 31, 12, 1986), e(76, 1, 1, 1987);
    e(106, 31, 1, 1987), e(107, 1, 2, 1987), e(134, 28, 2, 1987), e(135, 1, 3, 1987), e(-17, 30, 9, 1986);
    const Terreno terreno = Terreno::carica(DATI + "/terreno/fulda");
    DatiMissione d = DatiMissione::carica(DATI + "/missioni/porta_aperta.toml", terreno);
    const struct {
        double ore;
        const char *data, *breve;
    } casi[] = {{11.5, "17 ottobre 1986", "17.10.86"}, {44 * 24.0 + 23.9, "30 novembre 1986", "30.11.86"}, {45 * 24.0, "1 dicembre 1986", "01.12.86"}, {55 * 24.0 + 6.0, "11 dicembre 1986", "11.12.86"},
                {75 * 24.0 + 12.0, "31 dicembre 1986", "31.12.86"}, {76 * 24.0 + 1.0, "1 gennaio 1987", "01.01.87"}, {100 * 24.0, "25 gennaio 1987", "25.01.87"}};
    for (const auto& q : casi) {
        CAPTURE(q.data);
        d.quando(q.ore);
        CHECK(d.data == q.data);
        CHECK_MESSAGE(d.protocollo.ends_with(q.breve), d.protocollo);
        CHECK(d.giorno_anno == 290 + static_cast<int>(q.ore / 24.0));   // la luce e il tempo contano come prima
        // e chi rilegge la data la legge giusta: le armi in servizio di quel giorno
        const Data letta = data_da_testo(d.data);
        const DataCalendario c = data_dal_17_ottobre(static_cast<int>(q.ore / 24.0));
        CHECK(letta.anno == c.anno);
        CHECK(letta.mese == c.mese);
        CHECK(letta.giorno == c.giorno);
    }
    // e torna indietro: una sortita di prova dopo una di dicembre
    d.quando(11.5);
    CHECK(d.data == "17 ottobre 1986");
    CHECK(data_teatro(335 * 24.0 + 1.0) == "01.12");
    CHECK(data_teatro(365 * 24.0 + 1.0) == "31.12");
    CHECK(data_teatro(366 * 24.0 + 1.0) == "01.01");
}

TEST_CASE("nodo 114: le scritte degli ordini, in ogni situazione, e della proposta") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.salva_replay_in(cartella("ordini"));
    s.apri_scelta();
    for (int g = 0; g < N_GRADINI; ++g) {
        s.imposta_situazione(static_cast<Gradino>(g));
        for (int i = 0; i < static_cast<int>(s.ordini().size()); ++i) {
            // le frecce portano a tutti: l'anteprima di ognuno
            s.passo({}, DT);
            ComandiBanco giu;
            giu.volo.dir_y = 1;
            s.passo(giu, DT);
            controlla(s, "ordini, situazione " + std::to_string(g) + ", ordine " + std::to_string(s.ordine_scelto()));
        }
    }
    for (const auto& [w, h] : {std::pair{2560, 1440}, {1920, 1200}, {3840, 2160}, {1366, 768}}) {
        ScenaMissione q(DATI, DATI + "/missioni/porta_aperta.toml");
        q.apri_scelta();
        q.proponi_sfumata(w, h);
        if (!q.proposta_aperta()) continue;
        Tela t;
        q.disegna(t, 1.0, {});
        CHECK(t.at(mezzo_x(proposta_schermo::FOGLIO), proposta_schermo::FOGLIO.y + 4) >= tinta::FOGLIO);
    }
}

TEST_CASE("nodo 114: le scritte delle opzioni, scheda per scheda e voce per voce; ogni valore fino in fondo") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.salva_replay_in(cartella("opzioni"));
    Finti finti;
    const Comandi com = Comandi::predefiniti();
    s.usa_comandi(&finti, com, com);
    s.apri_scelta();
    ComandiBanco o;
    o.opzioni = true;
    s.passo(o, DT);
    REQUIRE(s.fase() == ScenaMissione::Fase::opzioni);
    PaginaOpzioni& g = *s.pagina_opzioni();
    for (int k = 0; k < PaginaOpzioni::N_SCHEDE; ++k) {
        g.scegli_scheda(static_cast<PaginaOpzioni::Scheda>(k));
        controlla(s, "opzioni " + std::to_string(k));
        if (k == PaginaOpzioni::grafica || k == PaginaOpzioni::immagine || k == PaginaOpzioni::comandi || k == PaginaOpzioni::joystick) continue;   // l'anteprima viva costa: le voci le vede la prova dopo
        for (std::size_t i = 0; i < g.voci().size(); ++i) {
            if (g.voci()[i].scheda != g.scheda()) continue;
            const std::string prima = g.voci()[i].valore();
            // un passo per parte: la spiegazione di quella voce, e le differenze col vero
            for (const double fx : {0.97, 0.55}) {
                const Rettangolo r = g.voci()[i].r;
                ComandiBanco c;
                c.clic = {ClicSchermo::Tipo::sinistro, fx > 0.9 ? PaginaOpzioni::X_FINE - 4 : PaginaOpzioni::X_VALORE + 4, mezzo_y(r)};
                s.passo(c, DT);
                controlla(s, "opzioni " + std::to_string(k) + ", " + g.voci()[i].nome + " = " + g.voci()[i].valore());
            }
        }
    }
    // tutte le regole lontane dal vero insieme: l'elenco delle differenze non esce dal suo posto
    g.scegli_scheda(PaginaOpzioni::volo);
    for (const auto& v : g.voci())
        if (v.scheda == PaginaOpzioni::volo || v.scheda == PaginaOpzioni::mondo) v.cambia(1);
    controlla(s, "opzioni, volo tutto cambiato");
    g.scegli_scheda(PaginaOpzioni::mondo);
    controlla(s, "opzioni, mondo tutto cambiato");
}

TEST_CASE("nodo 114: l'anteprima viva mostra l'effetto della voce, e non tocca la missione") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.salva_replay_in(cartella("anteprima"));
    const auto impronta = s.volo().impronta();
    s.apri_scelta();
    ComandiBanco o;
    o.opzioni = true;
    s.passo(o, DT);
    PaginaOpzioni& g = *s.pagina_opzioni();
    g.scegli_scheda(PaginaOpzioni::grafica);
    Tela prima, dopo;
    s.disegna(prima, 1.0, {});
    const auto diversi = [&] {
        int n = 0;
        const Rettangolo& a = pagina_opzioni::ANTEPRIMA;
        for (int y = a.y; y < fondo(a); ++y)
            for (int x = a.x; x < destra(a); ++x) n += prima.at(x, y) != dopo.at(x, y);
        return n;
    };
    s.disegna(dopo, 1.0, {});
    CHECK(diversi() == 0);   // la stessa scena, ferma
    for (const char* nome : {"TERRENO", "RIFLESSI SUL VETRO"}) {
        CAPTURE(nome);
        for (const auto& v : g.voci())
            if (v.nome == nome && v.scheda == PaginaOpzioni::grafica) {
                v.cambia(-1);
                s.disegna(dopo, 1.0, {});
                MESSAGE(nome << ": " << diversi() << " punti su 57600");
                CHECK(diversi() > 0);
                v.cambia(1);
            }
    }
    CHECK(s.volo().impronta() == impronta);
}

TEST_CASE("nodo 114: le scritte dell'addestramento e della partita veloce") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.salva_replay_in(cartella("esercizi"));
    s.apri_addestramento();
    for (int i = 0; i < static_cast<int>(s.esercizi().size()); ++i) {
        s.passo(clic(s.riga_esercizio(i)), DT);
        controlla(s, "addestramento, " + s.esercizi()[static_cast<std::size_t>(i)].nome);
    }
    s.apri_scelta();
    s.passo(tasto(8), DT);
    REQUIRE(s.fase() == ScenaMissione::Fase::rapida);
    controlla(s, "partita veloce");
    // ogni casella, valore per valore
    for (int r = 0; r < 7; ++r)
        for (int k = 0; k < 8; ++k) {
            s.passo(clic(rapida::riga(r), 0.9), DT);
            controlla(s, "partita veloce, casella " + std::to_string(r + 1) + " valore " + std::to_string(k));
        }
    for (int k = 0; k < 12; ++k) {
        s.passo(clic(rapida::NUOVO_SEME), DT);
        controlla(s, "partita veloce, seme " + std::to_string(k));
    }
}

TEST_CASE("nodo 114: le scritte di briefing, fascicolo e carico, ordini da 1 a 5") { missioni(0, 5); }
TEST_CASE("nodo 114: le scritte di briefing, fascicolo e carico, ordini da 6 a 10") { missioni(5, 10); }
TEST_CASE("nodo 114: le scritte di briefing, fascicolo e carico, ordini da 11 a 15") { missioni(10, 15); }

TEST_CASE("nodo 114: le scritte del briefing degli esercizi") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.salva_replay_in(cartella("esercizi_b"));
    s.apri_addestramento();
    for (int i = 0; i < static_cast<int>(s.esercizi().size()); ++i) {
        s.scegli_esercizio(i);
        controlla(s, "esercizio " + std::to_string(i + 1) + ", briefing");
        s.passo(tasto(9), DT);
        controlla(s, "esercizio " + std::to_string(i + 1) + ", carico");
        s.apri_addestramento();
    }
}

TEST_CASE("nodo 114 (D97): a guerra avviata le novità hanno la loro striscia, e non coprono la legenda e i comandi") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.salva_replay_in(cartella("guerra"));
    Tela senza, con;
    s.disegna(senza, 1.0, {});
    using G = StatoTeatro::Genere;
    StatoTeatro st;
    st.sortite = 6, st.ora_h = 50 * 24.0 + 6.0;
    // un radar, un bunker, un ponte, una batteria mossa: più righe di quante la striscia ne tenga
    for (const auto& e : s.volo().difesa()->elementi())
        if (e.ruolo == "par" && !e.posto.empty()) {
            st.aggiungi({G::elemento, e.posto + "/par", e.posto, "par", 0.0, 1e6});
            st.spostati.push_back({e.posto, 12000.0, 3000.0, 0.0, 0.0});
            break;
        }
    st.aggiungi({G::elemento, "x/bunker", "x", "mcc_bunker", 0.0, 1e6});
    st.notizie = {"UNA NOTIZIA LUNGA QUANTO LA RIGA CONCEDE", "UN'ALTRA NOTIZIA DAL FRONTE"};
    s.volo().imposta_stato(st);
    const auto righe = s.volo().dal_comando();
    REQUIRE_FALSE(righe.empty());
    for (const auto& r : righe) MESSAGE(r);
    controlla(s, "guerra avviata, briefing");
    s.disegna(con, 1.0, {});
    int cartoncino = 0, comando = 0;
    for (int y = 0; y < TELA.h; ++y)
        for (int x = 0; x < TELA.w; ++x) {
            if (senza.at(x, y) == con.at(x, y)) continue;
            cartoncino += contiene(briefing::CARTONCINO, x, y);
            comando += contiene(briefing::COMANDO, x, y);
        }
    CHECK(cartoncino == 0);
    CHECK(comando > 100);
}

TEST_CASE("nodo 114: a terra ogni bottone fa quello che fa il suo tasto") {
    using F = ScenaMissione::Fase;
    const auto nuova = [] {
        auto s = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
        s->salva_replay_in(cartella("bottoni"));
        s->apri_scelta();
        s->imposta_situazione(Gradino::guerra_convenzionale);
        return s;
    };
    ComandiBanco opz;
    opz.opzioni = true;
    const struct {
        const char* nome;
        Rettangolo r;
        ComandiBanco c;
        F arrivo;
    } casi[] = {{"partita veloce", ordini::VELOCE, tasto(8), F::rapida}, {"addestramento", ordini::ADDESTRAMENTO, ComandiBanco{}, F::addestramento}, {"editor", ordini::EDITOR, tasto(9), F::editor}, {"opzioni", ordini::OPZIONI, opz, F::opzioni}};
    for (const auto& q : casi) {
        CAPTURE(q.nome);
        auto a = nuova(), b = nuova();
        a->passo(clic(q.r), DT);
        CHECK(a->fase() == q.arrivo);
        if (q.arrivo == F::addestramento) continue;   // la A arriva da un altro ingresso
        b->passo(q.c, DT);
        CHECK(b->fase() == q.arrivo);
        // stessa fase e stessa immagine
        if (q.arrivo == F::editor) continue;
        Tela ta, tb;
        a->disegna(ta, 1.0, {}), b->disegna(tb, 1.0, {});
        int n = 0;
        for (int y = 0; y < TELA.h; ++y)
            for (int x = 0; x < TELA.w; ++x) n += ta.at(x, y) != tb.at(x, y);
        CHECK(n == 0);
    }
    // le righe degli ordini: da 1 a 8
    for (int i = 0; i < 8; ++i) {
        CAPTURE(i);
        auto a = nuova(), b = nuova();
        a->passo(clic(a->riga_ordine(i)), DT);
        a->passo({}, DT);
        if (a->fase() == F::scelta) a->passo(clic(a->riga_ordine(i)), DT);
        b->passo(tasto(i), DT);
        b->passo({}, DT);
        if (b->fase() == F::scelta) b->passo(tasto(i), DT);
        CHECK(a->ordine_scelto() == b->ordine_scelto());
        CHECK(a->fase() == b->fase());
    }
    // il carico: le frecce e il clic, riga per riga
    auto a = nuova(), b = nuova();
    for (auto* s : {a.get(), b.get()}) {
        s->scegli_ordine(0);
        s->passo(s == a.get() ? clic(briefing::CARICO) : tasto(9), DT);
        s->passo({}, DT);
    }
    const auto uguali = [&] {
        Tela ta, tb;
        a->disegna(ta, 1.0, {}), b->disegna(tb, 1.0, {});
        int n = 0;
        for (int y = 0; y < TELA.h; ++y)
            for (int x = 0; x < TELA.w; ++x) n += ta.at(x, y) != tb.at(x, y);
        return n == 0;
    };
    REQUIRE(uguali());
    for (int i = 0; i < 22; ++i) {
        CAPTURE(i);
        a->passo(clic(foglio_carico::riga(i), 0.95), DT);
        ComandiBanco piu;
        piu.volo.dir_x = 1;
        b->passo(piu, DT);
        b->passo({}, DT);
        CHECK(uguali());
        ComandiBanco giu;
        giu.volo.dir_y = 1;
        b->passo(giu, DT);
        b->passo({}, DT);
    }
    // e i tre bottoni in fondo
    a->passo(clic(foglio_carico::BRIEFING), DT), b->passo(esc(), DT);
    CHECK(a->fase() == F::briefing);
    CHECK(b->fase() == F::briefing);
    a->passo(clic(briefing::CARICO), DT), b->passo(tasto(9), DT);
    a->passo({}, DT), b->passo({}, DT);
    a->passo(clic(foglio_carico::DECOLLA), DT), b->passo(invio(), DT);
    CHECK(a->fase() == F::volo);
    CHECK(b->fase() == F::volo);
    // la pausa: ogni riga
    ComandiBanco p;
    p.pausa = true;
    a->passo(p, DT);
    REQUIRE(a->in_pausa());
    a->passo(clic(pausa::riga(0)), DT);
    CHECK_FALSE(a->in_pausa());
    a->passo({}, DT), a->passo(p, DT);
    a->passo(clic(pausa::riga(1)), DT);
    CHECK(a->fase() == F::opzioni);
}

TEST_CASE("nodo 114: il profilo della rotta dice quello che dice il radar del gioco, e solo dei radar che la carta segna") {
    double peggio = 0.0;
    int prove = 0, coerenti = 0;
    for (const char* m : {"porta_aperta", "occhio_della_rhon", "misura"}) {
        CAPTURE(m);
        ScenaMissione s(DATI, DATI + "/missioni/" + m + ".toml");
        const ProfiloRotta& p = s.profilo_rotta();
        const Terreno& t = s.volo().terreno();
        REQUIRE(campioni(p).size() == static_cast<std::size_t>(ProfiloRotta::CAMPIONI));
        for (std::size_t k = 0; k < p.campioni.size(); k += 9) {
            const auto& c = p.campioni[k];
            for (const double sopra : {30.0, 200.0, 800.0, 3000.0}) {
                const double z = c.suolo + sopra;
                bool vero = false;
                for (const RadarNoto& r : p.radar) {
                    const double d = std::hypot(c.x - r.x, c.y - r.y), el = std::asin((z - r.z) / std::hypot(d, z - r.z)) * 180.0 / std::numbers::pi;
                    if (el < r.el_min || el > r.el_max || (r.schermo_m > 0.0 && std::hypot(d, z - r.z) > r.schermo_m)) continue;
                    vero = vero || Radar::linea_di_vista(t, r.x, r.y, r.z, c.x, c.y, z);
                }
                bool detto = false;
                for (const RadarNoto& r : p.radar) detto = detto || (fascia_vista(r, t, c.x, c.y).contiene(z));
                ++prove;
                // a un metro dal confine l'arrotondamento può dare l'una o l'altra
                coerenti += vero == detto || std::abs(z - c.nascosta) < 1.0;
                if (vero != detto) peggio = std::max(peggio, std::abs(z - c.nascosta));
                if (sopra == ProfiloRotta::ALTEZZA_M) CHECK(c.visto == detto);
            }
        }
        // nessun radar che la carta non segni: ognuno sta dove il suo sito noto, non dove sta davvero se si è mosso
        const DifesaAerea& d = *s.volo().difesa();
        for (const RadarNoto& r : p.radar) {
            bool c_e = false;
            for (const auto& e : d.elementi()) {
                if (e.radar < 0) continue;
                const auto sc = s.volo().scarto_noto(e.posto, e.batteria);
                const Radar& rd = *d.radar()[static_cast<std::size_t>(e.radar)];
                const auto& fb = s.volo().fascicolo_bersaglio();
                c_e = c_e || std::hypot(rd.x() - sc[0] - r.x, rd.y() - sc[1] - r.y) < 1.0 || std::hypot(rd.x() - fb.x + fb.rx - r.x, rd.y() - fb.y + fb.ry - r.y) < 1.0 || std::hypot(rd.x() + fb.x - fb.rx - r.x, rd.y() + fb.y - fb.ry - r.y) < 1.0;
            }
            for (const auto& e : s.volo().avversario().esche) c_e = c_e || (e.nota && std::hypot(e.x - r.x, e.y - r.y) < 1.0);
            CHECK_MESSAGE(c_e, r.nome << " a " << r.x << ", " << r.y);
        }
    }
    MESSAGE(coerenti << " su " << prove << " uguali; la differenza più lontana dal confine: " << peggio << " m");
    CHECK(coerenti == prove);
}

TEST_CASE("nodo 114: una batteria che si è mossa resta, sul profilo, dove la carta la sa") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    s.volo().imposta_altri_siti(true);   // le batterie del teatro, quelle che si spostano
    const auto prima = s.profilo_rotta().radar;
    REQUIRE_FALSE(prima.empty());
    StatoTeatro st;
    st.sortite = 1;
    for (const auto& e : s.volo().difesa()->elementi())
        if (e.radar >= 0 && !e.posto.empty() && std::none_of(st.spostati.begin(), st.spostati.end(), [&](const auto& q) { return q.posto == e.posto; })) st.spostati.push_back({e.posto, 9000.0, 4000.0, 0.0, 0.0});
    REQUIRE_FALSE(st.spostati.empty());
    const auto sito = [&] {
        for (const auto& e : s.volo().difesa()->elementi())
            if (e.radar >= 0 && e.posto == st.spostati.front().posto) return std::array<double, 2>{s.volo().difesa()->radar()[static_cast<std::size_t>(e.radar)]->x(), s.volo().difesa()->radar()[static_cast<std::size_t>(e.radar)]->y()};
        return std::array<double, 2>{};
    };
    const auto vecchio = sito();
    s.volo().imposta_stato(st);
    CHECK(std::hypot(sito()[0] - vecchio[0], sito()[1] - vecchio[1]) > 5000.0);   // il radar vero s'è mosso
    const auto dopo = s.profilo_rotta().radar;
    REQUIRE(dopo.size() == prima.size());
    for (std::size_t i = 0; i < prima.size(); ++i) {
        CHECK(dopo[i].x == doctest::Approx(prima[i].x));
        CHECK(dopo[i].y == doctest::Approx(prima[i].y));
    }
}

TEST_CASE("nodo 114 (D98): spostando la carta del briefing il retino degli abitati resta fermo sulla tela") {
    ScenaMissione s(DATI, DATI + "/missioni/porta_aperta.toml");
    // tutto quello che si scrive sopra la carta spento; restano terreno, boschi, abitati
    const Rettangolo& c = briefing::CARTA;
    s.passo(clic(briefing::BOTTONE_LEGENDA), DT);
    for (int i = 0; i < ScenaMissione::N_FILTRI; ++i) s.passo(clic(ScenaMissione::riga_legenda(i), 0.05), DT);
    s.passo(clic({ScenaMissione::FOGLIO_LEGENDA.x + 200, ScenaMissione::FOGLIO_LEGENDA.y + 2, 4, 4}), DT);
    // il colore del retino degli abitati cade sempre sulle stesse fasi della tela, prima e dopo uno spostamento di (3, 1) punti
    const auto fasi = [&](const Tela& t) {
        std::array<int, 16> n{};
        for (int y = c.y + 4; y < c.y + 200; ++y)
            for (int x = c.x + 4; x < destra(c) - 4; ++x) n[static_cast<std::size_t>((y & 3) * 4 + (x & 3))] += t.at(x, y) == tinta::T_CITTA_SCURA;
        return n;
    };
    Tela a, b;
    s.disegna(a, 1.0, {});
    ComandiBanco q;
    q.carta_dx = 3, q.carta_dy = 1;
    s.passo(q, DT);
    s.disegna(b, 1.0, {});
    const auto fa = fasi(a), fb = fasi(b);
    int totale = 0, diverse = 0;
    for (int i = 0; i < 16; ++i) {
        totale += fa[static_cast<std::size_t>(i)];
        diverse += (fa[static_cast<std::size_t>(i)] > 4 * fb[static_cast<std::size_t>(i)] + 40) || (fb[static_cast<std::size_t>(i)] > 4 * fa[static_cast<std::size_t>(i)] + 40);
    }
    MESSAGE(totale << " punti del retino");
    CHECK(totale > 500);
    CHECK(diverse == 0);
}

TEST_CASE("nodo 114: un volo preparato a terra (rotta spostata, segni a matita, carico cambiato, crocette) è quello della 1.11.0, e il suo nastro è fedele") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    m.salva_replay_in(cartella("preparato"));
    const auto fa = [&](const ComandiBanco& c) { m.passo(c, DT), m.passo({}, DT); };
    const auto punto = [](int x, int y) {
        ComandiBanco c;
        c.clic = {ClicSchermo::Tipo::sinistro, x, y};
        return c;
    };
    // stesso livello e stesso centro che si raggiungono anche sulla carta piccola della 1.11.0: gli stessi clic danno gli stessi metri
    const double x0 = m.volo().rotta()[1].x, y0 = m.volo().rotta()[1].y;
    auto& v = const_cast<VistaCarta&>(m.vista_briefing());
    v.imposta(3, x0, y0);
    int x, y;
    v.schermo(x0, y0, x, y);
    fa(punto(x, y)), fa(punto(x - 24, y + 10)), fa(punto(x + 41, y - 33));   // il PI spostato, e un punto nuovo
    for (int k = 1; k <= 4; ++k) {
        fa(clic(ScenaMissione::BOTTONE_MATITA));
        fa(punto(x - 60 + 12 * k, y + 40));
        if (k == 4) fa(punto(x + 20, y + 52));
    }
    fa(clic(ScenaMissione::BOTTONE_MATITA));
    CHECK(m.volo().rotta().size() == 6);
    CHECK(m.volo().annotazioni().size() == 4);
    fa(clic(ScenaMissione::BOTTONE_CARICO));
    for (const auto& [r, fx] : {std::pair{2, 0.9}, {6, 0.9}, {12, 0.2}, {13, 0.9}, {17, 0.9}}) fa(clic(ScenaMissione::riga_scheda(r), fx));
    fa(invio());
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    PilotaProva pilota;
    static constexpr int FASC[] = {0, 5, 5, 5, 5, 7, 8, 7};   // CART due volte, fino ai CRITERI, due crocette
    for (int i = 0; i < 170 * 60 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c = pilota.comandi(m.volo());
        const int f = i - 120;
        if (f >= 0 && f % 10 == 0 && f / 10 < 8) c.azione = PilotaRicognizione::tasto_mfd_s(FASC[f / 10]);
        m.passo(c, DT);
    }
    CHECK(m.volo().fasc_spunte() != 0u);
    ComandiBanco fine;
    fine.fine_missione = true;
    m.passo(fine, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.registro().testa.impronta_finale == 0xD7A856599D59623BULL);   // la stessa sequenza nella 1.11.0
    if (const char* f = std::getenv("PRIZRAK_NASTRO_114")) m.registro().salva(f);   // il nastro della consegna
    ScenaReplay q(DATI, RegistroComandi::da_byte(m.registro().in_byte()));
    q.completa();
    q.salta(q.durata());
    q.completa();
    CHECK_FALSE(q.divergenza());
    CHECK(q.impronta() == m.registro().testa.impronta_finale);
}

TEST_CASE("nodo 114: opzioni, addestramento, partita veloce, fascicolo e righe in testa agli ordini: le frecce, Invio ed Esc fanno quello che fa il clic") {
    using F = ScenaMissione::Fase;
    const auto nuova = [] {
        auto s = std::make_unique<ScenaMissione>(DATI, DATI + "/missioni/porta_aperta.toml");
        s->salva_replay_in(cartella("frecce"));
        s->apri_scelta();
        return s;
    };
    const auto freccia = [](ScenaMissione& s, int dx, int dy) {
        ComandiBanco c;
        c.volo.dir_x = dx, c.volo.dir_y = dy;
        s.passo(c, DT), s.passo({}, DT);
    };
    auto a = nuova(), b = nuova();
    // le due righe in testa: la situazione e l'avversario, avanti e indietro
    for (const auto& [r, giu] : {std::pair{ordini::SITUAZIONE, -1}, {ordini::AVVERSARIO, 1}})
        for (const int verso : {1, 1, -1}) {
            a->passo(clic(r, verso > 0 ? 0.95 : 0.02), DT), a->passo({}, DT);
            freccia(*b, 0, giu), freccia(*b, verso, 0);
            CHECK(a->situazione() == b->situazione());
            CHECK(a->avversario() == b->avversario());
        }
    // le opzioni: ogni voce, avanti e indietro
    ComandiBanco o;
    o.opzioni = true;
    a = nuova(), b = nuova();
    a->passo(o, DT), b->passo(o, DT);
    a->passo({}, DT), b->passo({}, DT);
    int voci = 0;
    for (int k = 0; k < PaginaOpzioni::N_SCHEDE; ++k) {
        if (k == PaginaOpzioni::comandi || k == PaginaOpzioni::joystick) continue;   // là il tasto si cattura
        PaginaOpzioni &ga = *a->pagina_opzioni(), &gb = *b->pagina_opzioni();
        ga.scegli_scheda(static_cast<PaginaOpzioni::Scheda>(k)), gb.scegli_scheda(static_cast<PaginaOpzioni::Scheda>(k));
        bool prima = true;
        for (std::size_t i = 0; i < ga.voci().size(); ++i) {
            if (ga.voci()[i].scheda != ga.scheda()) continue;
            if (!prima) freccia(*b, 0, 1);
            prima = false;
            for (const int verso : {1, -1}) {
                ComandiBanco c;
                c.clic = {ClicSchermo::Tipo::sinistro, verso > 0 ? PaginaOpzioni::X_FINE - 4 : PaginaOpzioni::X_VALORE + 4, mezzo_y(ga.voci()[i].r)};
                a->passo(c, DT), a->passo({}, DT);
                freccia(*b, verso, 0);
                CHECK_MESSAGE(ga.voci()[i].valore() == gb.voci()[i].valore(), ga.voci()[i].nome);
            }
            ++voci;
        }
    }
    CHECK(voci > 30);
    a->passo(clic(PaginaOpzioni::TORNA), DT), b->passo(esc(), DT);
    CHECK(a->fase() == F::scelta);
    CHECK(b->fase() == F::scelta);
    // l'addestramento
    a = nuova(), b = nuova();
    a->apri_addestramento(), b->apri_addestramento();
    for (int i = 0; i < static_cast<int>(a->esercizi().size()); ++i) {
        a->passo(clic(a->riga_esercizio(i)), DT), a->passo({}, DT);
        if (i > 0) freccia(*b, 0, 1);
        CHECK(a->esercizio_scelto() == i);
        CHECK(b->esercizio_scelto() == i);
    }
    a->passo(clic(a->riga_esercizio(2)), DT), a->passo({}, DT);
    b->passo(tasto(2), DT), b->passo({}, DT);
    a->passo(clic(addestramento::VAI), DT), b->passo(invio(), DT);
    CHECK(a->fase() == F::briefing);
    CHECK(b->fase() == F::briefing);
    CHECK(a->volo().impronta() == b->volo().impronta());
    // la partita veloce: stessa missione dal bottone e da Invio
    a = nuova(), b = nuova();
    a->passo(tasto(8), DT), b->passo(tasto(8), DT);
    a->passo(clic(rapida::GENERA), DT), b->passo(invio(), DT);
    CHECK(a->fase() == F::briefing);
    CHECK(b->fase() == F::briefing);
    CHECK(a->volo().impronta() == b->volo().impronta());
    // il fascicolo: le pagine
    a = nuova(), b = nuova();
    for (auto* s : {a.get(), b.get()}) {
        REQUIRE(prepara(*s, 0));
        s->apri_fascicolo(0);
    }
    for (const int verso : {1, 1, 1, -1, 1, 1, 1, -1}) {
        a->passo(clic(fascicolo::FOGLIO, verso > 0 ? 0.75 : 0.25), DT), a->passo({}, DT);
        freccia(*b, verso, 0);
        CHECK(a->fascicolo_briefing() == b->fascicolo_briefing());
    }
}
