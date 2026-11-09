#include <algorithm>
#include <cmath>
#include <string>

#include "carico.hpp"
#include "doctest.h"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Il carico di missione e l'interfaccia al decollo (nodo 75): il lotto per data, i limiti delle baie, masse e baricentro, il serbatoio di
// baia, il getto d'emergenza, il nastro nuovo e quelli di prima, la schermata.
namespace {
const std::string DATI = PRIZRAK_DATI;
const std::string FILE_MISSIONE = DATI + "/missioni/porta_aperta.toml";
constexpr double DT = 1.0 / 60.0;

const Armeria& armeria() {
    static const Armeria a = Armeria::carica(DATI + "/armi");
    return a;
}
const DatiBaie& baie() {
    static const DatiBaie d = DatiBaie::carica(DATI + "/aerei/prizrak/baie.toml");
    return d;
}
CaricoBaia baia(const char* arma, int quante, int codice = 2, const char* testa = "") {
    CaricoBaia b;
    b.arma = arma, b.quante = quante, b.codice = codice, b.testa = testa;
    return b;
}
bool c_e(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
// in aria, sopra la Turingia, dritti
void in_volo(VoloProva& v) { v.imposta_partenza(50.52, 10.45, 600.0, 215.0); }
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
}  // namespace

TEST_CASE("carico: le date si leggono, e il lotto è quello della data della missione") {
    CHECK(data_da_testo("17 ottobre 1986") == Data{1986, 10, 17});
    CHECK(data_da_testo("1 luglio 1984") == Data{1984, 7, 1});
    CHECK(data_da_testo("") == Data{1986, 10, 17});
    CHECK(data_servizio("1984-04-14") == Data{1984, 4, 14});
    CHECK(data_servizio("1975") == Data{1975, 1, 1});   // l'anno solo vale dal primo gennaio
    CHECK_FALSE(data_servizio(""));
    // tutte le armi delle baie hanno la data: la regola delle date vere non ha buchi
    REQUIRE(armeria().armi.size() >= 30);
    for (const auto& v : armeria().armi) {
        CAPTURE(v.id);
        CHECK(v.dal);
        CHECK(v.d.lanciatore != "cannone");
    }
    // cassette, R-27T, R-24, armi della rotaia APU-68 e KAB-1500TK fuori dal lotto (07 §7)
    for (const char* fuori : {"rbk250", "rbk500", "r27t", "r24r", "r24t", "kh25ml", "kh25mp", "kh25mr", "kh27ps", "kh23", "kab1500tk"}) CHECK_FALSE(armeria().trova(fuori));
    const auto b86 = armi_per_baia(armeria(), baie(), 0, {1986, 10, 17});
    CHECK(c_e(b86, "kab500l"));
    CHECK(c_e(b86, "kab500kr"));
    CHECK(c_e(b86, "fab500shl"));
    CHECK_FALSE(c_e(b86, "kab1500l"));   // dal 1987
    CHECK(c_e(armi_per_baia(armeria(), baie(), 0, {1987, 1, 1}), "kab1500l"));
    const auto b83 = armi_per_baia(armeria(), baie(), 0, {1983, 6, 1});
    CHECK_FALSE(c_e(b83, "kab500kr"));
    CHECK_FALSE(c_e(b83, "r27r"));
    CHECK_FALSE(c_e(b83, "fab500shl"));
    const auto l84 = armi_per_baia(armeria(), baie(), 2, {1984, 6, 21});
    CHECK_FALSE(c_e(l84, "r73"));   // dal 22 giugno 1984
    CHECK(c_e(l84, "r60m"));
    CHECK(c_e(armi_per_baia(armeria(), baie(), 2, {1984, 6, 22}), "r73"));
    CHECK_FALSE(cannone_in_servizio(baie(), {1984, 4, 13}));
    CHECK(cannone_in_servizio(baie(), {1984, 4, 14}));
    // il consigliato di serie: una KAB-500L per principale, un R-73 per laterale, 150 colpi. Nel 1983 senza R-73 e senza colpi
    const CaricoMissione c86 = carico_consigliato(armeria(), baie(), {1986, 10, 17});
    CHECK(c86.baie[0].arma == "kab500l");
    CHECK(c86.baie[0].quante == 1);
    CHECK(c86.baie[3].arma == "r73");
    CHECK(c86.colpi == 150);
    CHECK(c86.nastro == "misto");
    CHECK(verifica(c86, armeria(), baie(), Data{}).empty());
    const CaricoMissione c83 = carico_consigliato(armeria(), baie(), {1983, 6, 1});
    CHECK(c83.baie[0].arma == "kab500l");
    CHECK(c83.baie[2].vuota());
    CHECK(c83.colpi == 0);
    CHECK(verifica(c83, armeria(), baie(), Data{1983, 6, 1}).empty());
}

TEST_CASE("carico: quante armi stanno in una baia, per ingombro e per peso; quel che non va si rifiuta con la causa") {
    const auto& B = baie().baie[0];
    const auto& L = baie().baie[2];
    const auto max = [](const char* id, const DatiBaia& b) { return massimo_in_baia(*armeria().trova(id), b, baie()); };
    CHECK(max("kab500l", B) == 2);
    CHECK(max("kab500l", L) == 0);
    CHECK(max("r73", L) == 1);
    CHECK(max("r73", B) == 0);
    CHECK(max("r60m", L) == 2);
    CHECK(max("kh29l", B) == 1);
    // la Kh-29L ci starebbe, ma dalla 0.77 non si offre (decisione del 9/11/2026: dalla baia non vede la macchia del laser del Prizrak); la T sì.
    // Un carico che la porta resta valido: i nastri 0.75–0.76 che la gettano si rivedono
    {
        const auto scelte = armi_per_baia(armeria(), baie(), 0, {1986, 10, 17});
        CHECK(std::find(scelte.begin(), scelte.end(), "kh29l") == scelte.end());
        CHECK(std::find(scelte.begin(), scelte.end(), "kh29t") != scelte.end());
        CHECK_FALSE(armeria().trova("kh29l")->d.fuori_dal_carico.empty());
        CaricoMissione con;
        con.baie[0] = baia("kh29l", 1);
        CHECK(verifica(con, armeria(), baie(), Data{1986, 10, 17}).empty());
    }
    CHECK(max("r27r", B) == 2);
    CHECK(max("fab250m54", B) == 5);
    CHECK(max("ofab100120", B) == 11);   // 12 per ingombro, ma 12 × 133 + la trave passano i 1600 kg
    // massa di una baia: arma, adattatori e serbatoio
    CaricoBaia r27;
    r27.arma = "r27r", r27.quante = 2;
    CHECK(massa_baia(r27, 2, 0.0, armeria(), baie()) == doctest::Approx(2 * 253.0 + 2 * 120.0));
    CHECK(massa_baia(r27, 1, 0.0, armeria(), baie()) == doctest::Approx(253.0 + 2 * 120.0));   // l'eiettore resta
    CaricoBaia sb;
    sb.serbatoio = true;
    CHECK(massa_baia(sb, 0, 1450.0, armeria(), baie()) == doctest::Approx(1600.0));
    const auto rifiuta = [](CaricoMissione c, const char* parola) {
        const std::string e = verifica(c, armeria(), baie(), Data{});
        CAPTURE(e);
        CHECK(e.find(parola) != std::string::npos);
    };
    CaricoMissione c = carico_consigliato(armeria(), baie(), Data{});
    CaricoMissione x = c;
    x.baie[2] = baia("kab500l", 1);
    rifiuta(x, "non va");
    x = c, x.baie[0].quante = 3;
    rifiuta(x, "da 1 a 2");
    x = c, x.baie[2] = {}, x.baie[2].serbatoio = true;
    rifiuta(x, "serbatoio");
    x = c, x.baie[0] = baia("kh58", 1);
    rifiuta(x, "testa");
    x = c, x.colpi = 75;
    rifiuta(x, "colpi");
    x = c, x.nastro = "dorato";
    rifiuta(x, "nastro");
    x = c, x.baie[0] = baia("kab1500l", 1);
    rifiuta(x, "non è ancora in servizio");
    CHECK(verifica(x, armeria(), baie(), std::nullopt).empty());   // il nastro non guarda la data
    x = c, x.baie[1] = baia("nonc_e", 1);
    rifiuta(x, "non c'è");
}

TEST_CASE("carico: il testo del nastro torna uguale, e quello sbagliato non passa") {
    CaricoMissione c = carico_consigliato(armeria(), baie(), Data{});
    c.baie[0] = baia("kh58", 1, 2, "B");
    c.baie[1] = {};
    c.baie[1].serbatoio = true;
    c.baie[3] = baia("r60m", 2);
    c.colpi = 100, c.nastro = "traccianti";
    CHECK(CaricoMissione::da_testo(c.in_testo()) == c);
    c.baie[0] = baia("kab500l", 2, 4);
    CHECK(CaricoMissione::da_testo(c.in_testo()) == c);
    CHECK_FALSE(verifica(CaricoMissione::da_testo("B1=kab500l*9\ncolpi=150\nnastro=misto\n"), armeria(), baie(), std::nullopt).empty());
    CHECK_FALSE(verifica(CaricoMissione::da_testo("B1=kab500l*1;segreto=1\ncolpi=150\nnastro=misto\n"), armeria(), baie(), std::nullopt).empty());
    CHECK_FALSE(verifica(CaricoMissione::da_testo("B1=kab500l*1;codice=6\ncolpi=150\nnastro=misto\n"), armeria(), baie(), std::nullopt).empty());
    // l'interfaccia: quel che è fuori campo resta di serie
    InterfacciaDecollo i;
    i.pagina_s = 2, i.pagina_d = 1, i.mfd_attivo = 0, i.carta_km = 20, i.minacce = false, i.goniometro = 0, i.vista = "alta";
    CHECK(InterfacciaDecollo::da_testo(i.in_testo()) == i);
    CHECK(InterfacciaDecollo::da_testo("pagina_s=99\ncarta_km=30\nvista=../x\n").di_serie());
}

TEST_CASE("carico: col consigliato pieno il baricentro è quello delle tabelle; una KAB sganciata da B1 lo sposta a destra e avanti") {
    VoloProva v(DATI);
    in_volo(v);
    REQUIRE(v.regole().carico_075);
    const MasseCarico m = v.masse_a_bordo();
    // 2 KAB-500L, 2 R-73 coi trapezi, 150 cartucce
    CHECK(m.massa == doctest::Approx(2 * 534.0 + 2 * (105.0 + 34.0) + 150 * 0.832));
    CHECK(v.baricentro_carico()[0] == 0.0);
    CHECK(v.baricentro_carico()[1] == 0.0);
    const DatiAereo& d = v.aereo().dati();
    CHECK(v.aereo().massa() == doctest::Approx(d.vuoto + d.pilota + m.massa + v.aereo().carburante()));
    CHECK(v.kab_rimaste() == 2);
    // lo spostamento del dossier 29 §13.6 per una KAB-500L sola: 2,1 cm di lato a 21 650 kg
    std::array<int, 4> vive{0, 1, 1, 1};
    const MasseCarico dopo = masse_carico(v.carico_montato(), vive, {}, 150, armeria(), baie());
    const double M = 21650.0;
    CHECK((dopo.sy - m.sy) / M == doctest::Approx(534.0 * 0.85 / M));
    CHECK((dopo.sx - m.sx) / M > 0.0);   // la baia è dietro il baricentro: alleggerita, il baricentro va avanti
    CHECK(dopo.ixx < m.ixx);
    // con la regola spenta il carico fisso di aereo.toml, come fino alla 0.74
    VoloProva w(DATI);
    RegoleVolo r;
    r.carico_075 = false;
    w.imposta_regole(r);
    in_volo(w);
    CHECK_FALSE(w.aereo().carico_missione().attivo);
    CHECK(w.aereo().massa() == doctest::Approx(d.vuoto + d.pilota + d.carico + w.aereo().carburante()));
    CHECK(w.kab_rimaste() == 2);
}

TEST_CASE("carico: un carico senza KAB-500L non sgancia; un carico diverso pesa quel che pesa") {
    VoloProva v(DATI);
    RegoleVolo r;
    r.aggancio_076 = false;   // dalla 0.76 le bombe libere si sganciano (prove_aggancio.cpp)
    v.imposta_regole(r);
    CaricoMissione c;
    c.baie[0] = baia("fab500m62", 3);
    c.baie[1] = baia("fab500m62", 3);
    c.colpi = 150;
    v.imposta_carico(c);
    in_volo(v);
    CHECK(v.kab_rimaste() == 0);
    CHECK(v.masse_a_bordo().massa == doctest::Approx(6 * 500.0 + 150 * 0.832));
    CHECK(std::abs(v.baricentro_carico()[1]) < 1e-12);   // simmetrico come il riferimento, con le cartucce sulla spalla sinistra come lì
    // senza cartucce il baricentro va a destra: la cassetta è a sinistra
    c.colpi = 0;
    v.imposta_carico(c);
    in_volo(v);
    CHECK(v.baricentro_carico()[1] > 0.002);
    ComandiBanco s;
    s.sgancio = true;
    v.passo(s, DT);
    CHECK(nel_registro(v, "SOLO LA KAB-500L"));
}

TEST_CASE("carico: il serbatoio di baia si consuma per primo, e sbilancia finché è pieno") {
    VoloProva v(DATI);
    CaricoMissione c = carico_consigliato(armeria(), baie(), Data{});
    c.baie[0] = {};
    c.baie[0].serbatoio = true;
    v.imposta_carico(c);
    in_volo(v);
    CHECK(v.serbatoio_baia(0) == doctest::Approx(1450.0));
    CHECK(v.baricentro_carico()[1] < -0.03);   // il serbatoio è a sinistra, e pesa più della KAB che ha preso il posto
    const double carburante = v.aereo().carburante(), massa = v.aereo().massa();
    ComandiBanco c0;
    for (int i = 0; i < 600; ++i) v.passo(c0, DT);
    CHECK(v.serbatoio_baia(0) < 1450.0 - 5.0);
    CHECK(v.aereo().carburante() == doctest::Approx(carburante).epsilon(1e-6));   // i serbatoi dell'aereo non hanno dato niente
    CHECK(v.aereo().massa() < massa);
    CHECK(v.baricentro_carico()[1] > -0.07);
}

TEST_CASE("carico: il getto d'emergenza vuole due pressioni, apre le baie e lascia cadere tutto non armato; il serbatoio resta") {
    VoloProva v(DATI);
    CaricoMissione c = carico_consigliato(armeria(), baie(), Data{});
    c.baie[1] = {};
    c.baie[1].serbatoio = true;
    v.imposta_carico(c);
    in_volo(v);
    const double prima = v.masse_a_bordo().massa;
    ComandiBanco g, niente;
    g.getto = true;
    v.passo(g, DT);
    CHECK(nel_registro(v, "COPERCHIO ALZATO"));
    CHECK_FALSE(v.getto_in_corso());
    for (int i = 0; i < 30; ++i) v.passo(niente, DT);
    v.passo(g, DT);
    CHECK(v.getto_in_corso());
    CHECK(v.baie_in_moto());
    for (int i = 0; i < 60 * 4; ++i) v.passo(niente, DT);
    CHECK_FALSE(v.getto_in_corso());
    CHECK(v.kab_rimaste() == 0);
    for (int i = 0; i < 4; ++i) CHECK(v.armi_in_baia(i) == 0);
    CHECK(v.serbatoio_baia(1) > 1400.0);
    CHECK(v.masse_a_bordo().massa == doctest::Approx(prima - 534.0 - 2 * 105.0).epsilon(0.01));
    for (int i = 0; i < 60 * 40 && !v.gettati().empty(); ++i) v.passo(niente, DT);
    CHECK(v.gettati().empty());
    CHECK(v.gettati_a_terra() == 3);
    CHECK(nel_registro(v, "A TERRA, INERTE: KAB-500L"));
    CHECK(v.impatti().empty());   // niente è scoppiato
    // a terra il getto è negato
    VoloProva t(DATI);
    t.imposta_partenza_a_terra(50.52, 10.45, 215.0, 7000.0);
    t.passo(g, DT);
    for (int i = 0; i < 30; ++i) t.passo(niente, DT);
    t.passo(g, DT);
    CHECK(nel_registro(t, "RUOTE A TERRA"));
    CHECK(t.kab_rimaste() == 2);
}

TEST_CASE("carico: due corse con lo stesso carico e lo stesso getto sono uguali bit per bit") {
    const auto corsa = [] {
        VoloProva v(DATI);
        CaricoMissione c = carico_consigliato(armeria(), baie(), Data{});
        c.baie[0] = baia("r27r", 2);
        c.baie[1] = {};
        c.baie[1].serbatoio = true;
        v.imposta_carico(c);
        in_volo(v);
        ComandiBanco g, niente;
        g.getto = true;
        for (int i = 0; i < 60 * 20; ++i) {
            ComandiBanco k = (i == 60 || i == 70) ? g : niente;
            k.volo.dir_x = i < 120 ? 1 : 0;
            v.passo(k, DT);
        }
        return v.impronta();
    };
    CHECK(corsa() == corsa());
}

TEST_CASE("carico: la schermata dal briefing, coi limiti, l'interfaccia, il decollo con quel carico") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    REQUIRE(m.fase() == ScenaMissione::Fase::briefing);
    CHECK(m.carico() == carico_consigliato(armeria(), baie(), {1986, 10, 17}));
    ComandiBanco zero;
    zero.mfd_tasto = 9;
    m.passo(zero, DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::carico);
    // dalla 0.77 la riga in fondo: le sottobande del localizzatore, quelle di serie finché non si cambiano
    REQUIRE(m.righe_carico().size() == 22);
    CHECK(m.righe_carico().back().sezione == "LOCALIZZATORE");
    CHECK(m.righe_carico().back().valore == "1: A · 2: C");
    CHECK(m.righe_carico().back().attiva);
    ComandiBanco esc;
    esc.indietro = true;
    m.passo(esc, DT);
    CHECK(m.fase() == ScenaMissione::Fase::briefing);
    m.passo(zero, DT);
    // il giro delle scelte di B1 non passa mai dalla KAB-1500L (1987)
    for (int i = 0; i < 60; ++i) {
        m.cambia_riga_carico(0, 1);
        CHECK(m.carico().baie[0].arma != "kab1500l");
        CHECK(verifica(m.carico(), armeria(), baie(), Data{}).empty());
    }
    m.carico_scelto().baie[0] = baia("kab500l", 1);
    // un clic a destra sulla riga dell'MFD sinistro: la pagina dopo
    ComandiBanco clic;
    clic.clic.tipo = ClicSchermo::Tipo::sinistro;
    const Rettangolo r = ScenaMissione::riga_scheda(14);
    clic.clic.x = r.x + r.w - 10, clic.clic.y = r.y + 5;
    m.passo(clic, DT);
    CHECK(m.interfaccia().pagina_s == 1);
    // le frecce: giù di una riga, a destra cambia
    ComandiBanco giu;
    giu.volo.dir_y = 1;
    m.passo(giu, DT);
    m.passo(ComandiBanco{}, DT);
    CHECK(m.riga_carico() == 15);
    ComandiBanco destra;
    destra.volo.dir_x = 1;
    m.passo(destra, DT);
    m.passo(destra, DT);   // tenuto: una volta sola
    CHECK(m.interfaccia().pagina_d == 1);
    // un serbatoio in B2 e il decollo
    m.carico_scelto().baie[1] = {};
    m.carico_scelto().baie[1].serbatoio = true;
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    CHECK(m.volo().serbatoio_baia(1) == doctest::Approx(1450.0));
    CHECK(m.volo().pagina_mfd(0) == VoloProva::NAV);
    CHECK(m.volo().pagina_mfd(1) == VoloProva::ARMA);
    CHECK(m.volo().kab_rimaste() == 1);
    CHECK(m.registro().testa.carico == m.carico().in_testo());
    CHECK(m.registro().testa.interfaccia == m.interfaccia().in_testo());
}

TEST_CASE("carico: il nastro nuovo porta carico e interfaccia e si rivede uguale; il getto è sul nastro") {
    ScenaMissione m(DATI, FILE_MISSIONE);
    m.carico_scelto().baie[0] = baia("kh29l", 1);
    m.carico_scelto().baie[1] = {};
    m.carico_scelto().baie[1].serbatoio = true;
    m.interfaccia_scelta().pagina_d = 3;
    m.interfaccia_scelta().vista = "alta";
    m.passo(invio(), DT);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    ComandiBanco g;
    g.getto = true;
    for (int i = 0; i < 60 * 30; ++i) {
        ComandiBanco k = (i == 1200 || i == 1230) ? g : ComandiBanco{};
        m.passo(k, DT);
    }
    const RegistroComandi n = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(n.testa.carico == m.carico().in_testo());
    CHECK(n.testa.interfaccia == m.interfaccia().in_testo());
    CHECK(n.al_passo(1230).getto);
    ScenaReplay r(DATI, n);
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK(r.dal_vivo().volo().carico_montato() == m.carico());
    CHECK(r.dal_vivo().volo().regole().carico_075);
    r.salta(r.durata());
    r.completa();
    CHECK(r.impronta() == m.impronta());
    // un carico rovinato sul nastro si rifiuta con la causa
    RegistroComandi cattivo = n;
    cattivo.testa.carico = "B1=kab500l*7\ncolpi=150\nnastro=misto\n";
    CHECK_THROWS_WITH_AS(ScenaReplay(DATI, cattivo), doctest::Contains("carico"), std::runtime_error);
}

TEST_CASE("carico: i nastri di prima si rivedono col carico fisso e l'interfaccia di serie") {
    // il nastro della regia è della 0.67, «PRZRPLY» di prima: niente carico sul nastro, regola spenta, fedele
    const RegistroComandi n = RegistroComandi::carica(DATI + "/regia/porta_aperta.prz");
    CHECK(n.testa.carico.empty());
    ScenaReplay r(DATI, n);
    r.completa();
    CHECK_FALSE(r.divergenza());
    CHECK_FALSE(r.dal_vivo().volo().regole().carico_075);
    CHECK_FALSE(r.dal_vivo().volo().aereo().carico_missione().attivo);
}

TEST_CASE("addestramento: la data in fondo al protocollo viene dal campo data (l'esercizio 14 il 1° luglio)") {
    const VoloProva v(DATI);
    const DatiMissione e = DatiMissione::carica(DATI + "/addestramento/es14_temporali.toml", v.terreno());
    CHECK(e.protocollo.ends_with("01.07.86"));
    const DatiMissione p = DatiMissione::carica(FILE_MISSIONE, v.terreno());
    CHECK(p.protocollo.ends_with("17.10.86"));
}
