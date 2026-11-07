// L'autenticazione in volo (nodo 57; dossier 26).

#include <string>

#include "autenticazione.hpp"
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
    CHECK_FALSE(m.volo().prova_clic_blocco(400, 60));
    m.volo().cambia_blocco();
    CHECK(m.volo().blocco_aperto());
    CHECK_FALSE(m.volo().spunta(1));
    CHECK(m.volo().prova_clic_blocco(400, 8 + 22 + 18 + 2));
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

