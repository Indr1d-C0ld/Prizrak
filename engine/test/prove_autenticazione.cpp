// L'autenticazione in volo (nodo 57; dossier 26).

#include <array>
#include <memory>
#include <string>

#include "autenticazione.hpp"
#include "disposizioni.hpp"
#include "doctest.h"
#include "scena_missione.hpp"
#include "volo_prova.hpp"

#ifndef PRIZRAK_DATI
#define PRIZRAK_DATI "data"
#endif

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
}

TEST_CASE("autenticazione: la carta è la stessa col seme e il giorno; cambia col giorno; il gruppo cambia a mezzanotte") {
    const CartaDelGiorno a = CartaDelGiorno::genera(1986, 290), b = CartaDelGiorno::genera(1986, 290), c = CartaDelGiorno::genera(1986, 291);
    CHECK(a.gruppo_oggi == b.gruppo_oggi);
    CHECK(a.griglia == b.griglia);
    CHECK(a.griglia != c.griglia);
    CHECK(a.gruppo_oggi != a.gruppo_domani);
    CHECK(a.gruppo_domani == c.gruppo_oggi);
    CHECK(a.codice_missione >= 1000);
    CHECK(CartaDelGiorno::genera(1986, 290, 1).codice_missione != a.codice_missione);   // ogni sortita il suo
    CHECK(CartaDelGiorno::genera(1986, 290, 1).griglia == a.griglia);
    CHECK(a.codice(3, 23.5) / 100 == a.gruppo_oggi);
    CHECK(a.codice(3, 24.5) / 100 == a.gruppo_domani);
    CHECK(a.codice(3, 7.0) % 100 == a.griglia[3][1]);
    CHECK(a.codice(3, 19.0) % 100 == a.griglia[3][3]);
}

TEST_CASE("autenticazione: nel corridoio e se nessuno ti vede non si chiede; prima il codice di missione, poi l'emergenza, poi respinto") {
    Autenticazione q;
    q.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    q.passo(0.0, true, true);
    CHECK_FALSE(q.in_richiesta());
    q.passo(1.0, false, false);
    CHECK_FALSE(q.in_richiesta());
    q.passo(2.0, true, false);
    REQUIRE(q.in_richiesta());
    CHECK_FALSE(q.chiede_secondo());
    // sbagliato: chiedono il secondo. Niente risposta: respinto
    CHECK_FALSE(q.invia(3.0, 12.0, q.carta().codice_missione == 1234 ? 1235 : 1234));
    REQUIRE(q.in_richiesta());
    CHECK(q.chiede_secondo());
    CHECK_FALSE(q.respinto());
    q.passo(3.0 + Autenticazione::SECONDA_S + 1.0, true, false);
    CHECK(q.respinto());
    CHECK_FALSE(q.in_richiesta());
    // fra cinque minuti richiede, col secondo, e quello giusto chiude la pratica
    q.passo(3.0 + Autenticazione::SECONDA_S + 1.0 + Autenticazione::RIPETE_S + 1.0, true, false);
    REQUIRE(q.in_richiesta());
    CHECK(q.chiede_secondo());
    const double t = 400.0;
    CHECK(q.invia(t, 12.1, q.carta().codice(q.sfida(), 12.1)));
    CHECK_FALSE(q.respinto());
    CHECK(q.riconosciuto(t + 1.0));
    q.passo(t + 10.0, true, false);
    CHECK_FALSE(q.in_richiesta());
    CHECK_FALSE(q.riconosciuto(t + Autenticazione::RICONOSCIUTO_S + 1.0));
    q.passo(t + Autenticazione::RICONOSCIUTO_S + 1.0, true, false);
    CHECK(q.in_richiesta());
}

TEST_CASE("autenticazione: il codice di missione giusto basta; nel dubbio chiedono subito il secondo") {
    Autenticazione q;
    q.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    q.passo(0.0, true, false);
    CHECK(q.invia(1.0, 12.0, q.carta().codice_missione));
    CHECK(q.riconosciuto(2.0));
    Autenticazione d;
    d.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    d.passo(0.0, true, false, true);
    REQUIRE(d.in_richiesta());
    CHECK(d.chiede_secondo());
    CHECK_FALSE(d.invia(1.0, 12.0, d.carta().codice_missione));
}

TEST_CASE("autenticazione: il gruppo di ieri, dopo mezzanotte, è sbagliato: il caso di Safronov") {
    Autenticazione q;
    q.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    q.passo(0.0, true, false, true);
    REQUIRE(q.in_richiesta());
    const int vecchio = q.carta().codice(q.sfida(), 23.9) / 100 * 100 + q.carta().griglia[static_cast<std::size_t>(q.sfida())][0];
    CHECK_FALSE(q.invia(1.0, 24.1, vecchio));
}

TEST_CASE("autenticazione: un lampo senza richiesta è sprecato, e conta") {
    Autenticazione q;
    q.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    CHECK_FALSE(q.invia(1.0, 12.0, 1234));
    CHECK(q.lampi() == 1);
    CHECK(q.fatti().back() == "LAMPO SENZA RICHIESTA");
}

TEST_CASE("autenticazione: nel volo. Il lampo legge le ruote, emette, e vicino al confine lo sente la NATO; la scena mette i corridoi") {
    VoloProva v(DATI);
    REQUIRE(v.difesa());
    v.imposta_sole(290, 11.0, 50.7, 10.2);
    v.imposta_partenza(50.7, 10.2, 1000.0, 90.0);   // vicino al confine, di qua
    for (int i = 0; i < 60; ++i) v.passo({}, 1.0 / 60.0);
    v.auth_prova(1.0, true, false);
    REQUIRE(v.autenticazione().in_richiesta());
    const int giusto = v.autenticazione().carta().codice_missione;
    v.ruote_prova(giusto);
    ComandiBanco c;
    c.autentica = true;
    v.passo(c, 1.0 / 60.0);
    CHECK(v.autenticazione().lampi() == 1);
    CHECK(v.autenticazione().riconosciuto(10.0));
    CHECK(v.prove().ha_chiave("elint"));
    ScenaMissione m(DATI, DATI + "/missioni/occhio_spento.toml");
    CHECK_FALSE(m.dati_missione().guerra_nel_foglio);
    ComandiBanco parti;
    parti.conferma = true;
    m.passo(parti, 1.0 / 60.0);
    CHECK(m.volo().corridoi().size() == 2u);
    // il codice della sortita sta sul foglio degli ordini e sulla carta in cabina
    m.volo().passo({}, 1.0 / 60.0);
    const int cod = m.dati_missione().codice_missione;
    CHECK(cod >= 1000);
    bool sul_foglio = false;
    for (const auto& r : m.dati_missione().righe) sul_foglio = sul_foglio || r.find(std::to_string(cod)) != std::string::npos;
    CHECK(sul_foglio);
    CHECK(m.volo().autenticazione().carta().codice_missione == cod);
    // il blocco: i clic lì sopra sono suoi
    CHECK_FALSE(m.volo().blocco_aperto());
    CHECK_FALSE(m.volo().prova_clic_blocco(BLOCCO_APPUNTI.x + 28, 60));
    m.volo().cambia_blocco();
    CHECK(m.volo().blocco_aperto());
    CHECK_FALSE(m.volo().spunta(1));
    CHECK(m.volo().prova_clic_blocco(BLOCCO_APPUNTI.x + 28, BLOCCO_APPUNTI.y + 22 + 18 + 2));
    CHECK(m.volo().spunta(1));
    CHECK_FALSE(m.volo().prova_clic_blocco(100, 60));
    // spuntare non cambia lo stato vero: la voce del codice resta falsa finché le ruote non sono giuste
    CHECK_FALSE(m.volo().lista_voce_fatta(0));
    m.volo().ruote_prova(cod);
    CHECK(m.volo().lista_voce_fatta(0));
}

TEST_CASE("autenticazione e base: la base è nel catalogo, con la sua pista, e dichiarata invenzione") {
    VoloProva v(DATI);
    bool trovata = false;
    for (const auto& l : v.luoghi().tutti())
        if (l.nome.find("Sosna") != std::string::npos) {
            trovata = true;
            CHECK(l.pista_m == doctest::Approx(2600.0));
        }
    CHECK(trovata);
}

TEST_CASE("vie sicure: le conosce la difesa, valgono sempre sotto la loro quota, anche fuori dall'orario") {
    VoloProva v(DATI);
    REQUIRE(v.vie_sicure().size() == 3u);
    v.imposta_partenza(50.90, 10.55, 800.0, 90.0);   // sulla S-1
    CHECK(v.nel_corridoio());
    v.imposta_partenza(50.90, 10.55, 3500.0, 90.0);  // troppo alti
    CHECK_FALSE(v.nel_corridoio());
    v.imposta_partenza(51.70, 12.00, 800.0, 90.0);   // da un'altra parte
    CHECK_FALSE(v.nel_corridoio());
}

TEST_CASE("autenticazione: il rigore. Si aspetta prima di chiedere, e con quanto tempo") {
    Autenticazione q;
    q.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    q.rigore(180.0, 1.5);
    q.passo(0.0, true, false);
    q.passo(100.0, true, false);
    CHECK_FALSE(q.in_richiesta());
    q.passo(181.0, true, false);
    REQUIRE(q.in_richiesta());
    CHECK(q.scade_fra(181.0) == doctest::Approx(Autenticazione::RISPOSTA_S * 1.5));
    Autenticazione d;
    d.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    d.rigore(15.0, 0.7);
    d.passo(0.0, true, false);
    d.passo(16.0, true, false);
    REQUIRE(d.in_richiesta());
    CHECK(d.scade_fra(16.0) == doctest::Approx(Autenticazione::RISPOSTA_S * 0.7));
    // persa la traccia, si riparte da capo
    Autenticazione p;
    p.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    p.rigore(60.0, 1.0);
    p.passo(0.0, true, false);
    p.passo(50.0, false, false);
    p.passo(70.0, true, false);
    CHECK_FALSE(p.in_richiesta());
}

TEST_CASE("autenticazione: esercitazioni in certi giorni, non in tutti") {
    VoloProva v(DATI);
    int quanti = 0;
    for (int g = 1; g <= 365; ++g) {
        v.imposta_sole(g, 11.0, 50.5, 10.4);
        quanti += v.esercitazione_oggi();
    }
    MESSAGE("giorni di esercitazione: " << quanti);
    CHECK(quanti > 20);
    CHECK(quanti < 80);
}

TEST_CASE("autenticazione: il codice che cambia in volo. Col vecchio si è rifiutati; chi ha la radio spenta non lo sa") {
    // un seme in cui il messaggio c'è: si cerca fra le sortite
    int trovato = -1;
    for (int k = 0; k < 40 && trovato < 0; ++k) {
        VoloProva v(DATI);
        v.carta_missione(CartaDelGiorno::genera(1986, 290, k));
        if (v.cambio_codice_t() > 0.0) trovato = k;
    }
    REQUIRE(trovato >= 0);
    const auto vola = [&](bool radio) {
        auto v = std::make_unique<VoloProva>(DATI);
        v->imposta_sole(290, 11.0, 50.5, 10.4);
        v->carta_missione(CartaDelGiorno::genera(1986, 290, trovato));
        if (!radio) v->radio_spenta_prova();
        const int prima = v->codice_noto();
        const double t = v->cambio_codice_t();
        for (int n = 0; n < static_cast<int>((t + 5.0) * 60.0) && !v->schiantato(); ++n) {
            ComandiBanco c;
            c.volo.quota = n == 0;
            v->passo(c, 1.0 / 60.0);
        }
        return std::array<int, 3>{prima, v->codice_noto(), v->autenticazione().carta().codice_missione};
    };
    const auto con = vola(true), senza = vola(false);
    CHECK(con[1] != con[0]);
    CHECK(con[1] == con[2]);
    CHECK(senza[1] == senza[0]);   // non lo sa
    CHECK(senza[2] != senza[0]);   // ma è cambiato
}

TEST_CASE("autenticazione: il rollio d'ala: tre inversioni in 20 s, col caccia vicino; di notte con le luci") {
    Autenticazione q;
    q.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    // lontano: niente
    CHECK_FALSE(q.rollio(0.0, 30.0, 10000.0, false, false));
    CHECK_FALSE(q.rollio(2.0, -30.0, 10000.0, false, false));
    CHECK_FALSE(q.rollio(4.0, 30.0, 10000.0, false, false));
    // poco inclinato non conta; e tre inversioni servono, vicino
    Autenticazione v;
    v.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    CHECK_FALSE(v.rollio(0.0, 10.0, 2000.0, false, false));
    CHECK_FALSE(v.rollio(1.0, 30.0, 2000.0, false, false));
    CHECK_FALSE(v.rollio(3.0, -30.0, 2000.0, false, false));
    CHECK(v.rollio(5.0, 30.0, 2000.0, false, false));
    // troppo lento: no
    Autenticazione l;
    l.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    l.rollio(0.0, 30.0, 2000.0, false, false);
    l.rollio(15.0, -30.0, 2000.0, false, false);
    CHECK_FALSE(l.rollio(30.0, 30.0, 2000.0, false, false));
    // di notte senza luci non ti vede
    Autenticazione n;
    n.azzera(CartaDelGiorno::genera(1986, 290), 1986);
    n.rollio(0.0, 30.0, 2000.0, true, false);
    n.rollio(2.0, -30.0, 2000.0, true, false);
    CHECK_FALSE(n.rollio(4.0, 30.0, 2000.0, true, false));
    CHECK(n.rollio(6.0, -30.0, 2000.0, true, true));
    // capito: per mezz'ora sei dei nostri
    n.riconosciuto_a_vista(6.0);
    CHECK(n.riconosciuto(10.0));
    CHECK_FALSE(n.respinto());
}
