#include <algorithm>
#include <cmath>
#include <filesystem>
#include <memory>
#include <string>

#include "doctest.h"
#include "missione.hpp"
#include "difesa.hpp"
#include "nucleo/terreno.hpp"
#include "prove.hpp"
#include "stato_teatro.hpp"
#include "eventi_volo.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

namespace {
const std::string DATI = PRIZRAK_DATI;
bool dice(const EsitoProve& e, const std::string& pezzo) {
    return std::any_of(e.dopo.begin(), e.dopo.end(), [&](const Conseguenza& c) { return c.testo.find(pezzo) != std::string::npos; });
}
double quando(const EsitoProve& e, const std::string& pezzo) {
    for (const Conseguenza& c : e.dopo)
        if (c.testo.find(pezzo) != std::string::npos) return c.giorno;
    return -1.0;
}
}  // namespace

TEST_CASE("prove: quattro valori separati, non un livello d'allarme") {
    RegistroProve r;
    CHECK(r.valori(ParteProva::nato).rilevato == 0.0);
    r.aggiungi(2, ParteProva::nato, 10.0, "traccia:crc", "una traccia");
    auto q = r.valori(ParteProva::nato);
    CHECK(q.rilevato == doctest::Approx(0.5));
    CHECK(q.correlato == doctest::Approx(0.3));
    CHECK(q.attribuito == 0.0);
    CHECK(q.intenzione == 0.0);
    // un'altra battuta dello stesso radar non aggiunge niente; un'altra fonte correla
    CHECK_FALSE(r.aggiungi(2, ParteProva::nato, 11.0, "traccia:crc", "ancora"));
    r.aggiungi(5, ParteProva::civili, 20.0, "teste:rhein", "un pilota");
    q = r.valori(ParteProva::nato);
    CHECK(q.correlato == doctest::Approx(0.7));
    CHECK(q.attribuito == 0.0);
    // visto da tutti, e nessuno sa di chi è: è la negabilità
    CHECK(r.giudica({}).negabilita == Negabilita::dubbi);
    // la foto attribuisce, non dice se era voluto
    r.aggiungi(6, ParteProva::nato, 30.0, "foto:caccia", "la foto");
    q = r.valori(ParteProva::nato);
    CHECK(q.attribuito > 0.3);
    CHECK(q.intenzione == 0.0);
    CHECK(q.correlato == 1.0);
    // ognuno ha le sue: il Patto non sa niente di tutto questo
    CHECK(r.valori(ParteProva::patto).rilevato == 0.0);
    // e nemmeno i civili sanno quel che ha la NATO; il contrario sì
    CHECK(r.valori(ParteProva::civili).attribuito == 0.0);
}

TEST_CASE("prove: per ogni livello la sua sequenza (dossier 23 §8.2)") {
    SUBCASE("niente: nessuno ha niente") {
        const EsitoProve e = RegistroProve{}.giudica({});
        CHECK(e.negabilita == Negabilita::piena);
        CHECK(e.tensione == 0.0);
        CHECK(e.serie == 0);
        CHECK(dice(e, "nessuno ha niente"));
    }
    SUBCASE("una traccia: un punto sulla carta, e nient'altro") {
        RegistroProve r;
        r.aggiungi(2, ParteProva::nato, 1.0, "traccia:crc", "");
        const EsitoProve e = r.giudica({});
        CHECK(e.negabilita == Negabilita::dubbi);
        CHECK(e.serie == 1);
        CHECK(dice(e, "punto sulla carta"));
        CHECK_FALSE(dice(e, "chiede conto"));
        CHECK(e.tensione == 0.0);
    }
    SUBCASE("il terzo punto nello stesso settore: sale al comando, e fa pensare che sia voluto") {
        RegistroProve r;
        r.aggiungi(2, ParteProva::nato, 1.0, "traccia:crc", "");
        ContestoProve c;
        c.serie = 2;
        const EsitoProve e = r.giudica(c);
        CHECK(dice(e, "chiede conto"));
        CHECK(quando(e, "chiede conto") > quando(e, "punto sulla carta"));
        CHECK(dice(e, "Skyguard"));
        CHECK(e.nato.intenzione > 0.0);
        CHECK(e.tensione > 0.0);
    }
    SUBCASE("il tasto su un canale civile: ai governi, in pochi giorni, e la smentita") {
        RegistroProve r;
        r.aggiungi(4, ParteProva::civili, 1.0, "radio:tasto", "");
        const EsitoProve e = r.giudica({});
        REQUIRE(dice(e, "protesta"));
        CHECK(quando(e, "nastro") <= 1.0);
        CHECK(quando(e, "protesta") >= 1.0);
        CHECK(quando(e, "protesta") <= 3.0);
        CHECK(quando(e, "smentita") > quando(e, "protesta"));
    }
    SUBCASE("un caccia e la foto: l'intelligence, e di solito nessuno la mostra") {
        int mostrata = 0, chiusa = 0;
        for (std::uint64_t s = 1; s <= 200; ++s) {
            RegistroProve r;
            r.aggiungi(2, ParteProva::nato, 1.0, "caccia:ordine", "");
            r.aggiungi(6, ParteProva::nato, 2.0, "foto:caccia", "");
            ContestoProve c;
            c.seme = s;
            const EsitoProve e = r.giudica(c);
            CHECK(dice(e, "fascicoli"));
            CHECK(dice(e, "Alpha"));
            CHECK(dice(e, "IFF"));
            CHECK(e.negabilita == Negabilita::sospetto);
            (dice(e, "mostrata") ? mostrata : chiusa) += 1;
        }
        MESSAGE("foto mostrata " << mostrata << ", chiusa " << chiusa);
        CHECK(chiusa > mostrata);
        CHECK(mostrata > 0);
    }
    SUBCASE("un attacco senza frammenti: nessuno può dire. Con i frammenti: la protesta") {
        RegistroProve r;
        r.aggiungi(2, ParteProva::nato, 1.0, "attacco:sito", "");
        const EsitoProve e = r.giudica({});
        CHECK(e.nato.rilevato == 1.0);
        CHECK(e.nato.intenzione >= 0.5);
        CHECK(dice(e, "nessuno può dire"));
        CHECK(e.negabilita == Negabilita::sospetto);
        r.aggiungi(7, ParteProva::nato, 2.0, "frammenti:bomba", "");
        const EsitoProve f = r.giudica({});
        CHECK(dice(f, "protesta formale"));
        CHECK(dice(f, "provocazione"));
        CHECK(f.tensione > e.tensione);
    }
    SUBCASE("il rottame di qua: la crisi. È il caso peggiore, peggio dell'abbattimento") {
        RegistroProve r;
        r.aggiungi(8, ParteProva::nato, 1.0, "rottami:aereo", "");
        const EsitoProve e = r.giudica({});
        CHECK(e.negabilita == Negabilita::crisi);
        CHECK(dice(e, "ambasciatore"));
        CHECK(dice(e, "smentita"));
        CHECK(dice(e, "specialisti") == false);
        CHECK(dice(e, "rivestimento"));
        CHECK(e.tensione >= 2.0);
        CHECK(quando(e, "militari sul posto") < quando(e, "ambasciatore"));
    }
    SUBCASE("il rottame di là: è nostro, e nessuno ne parla. La crisi è interna") {
        RegistroProve r;
        r.aggiungi(8, ParteProva::patto, 1.0, "est_rottami:aereo", "");
        const EsitoProve e = r.giudica({});
        CHECK(e.negabilita == Negabilita::piena);
        CHECK(dice(e, "nessuno ne parla"));
        CHECK(e.tensione == 0.0);
    }
    SUBCASE("hanno sparato: l'indagine, e paga l'ufficiale di turno. Da questa parte il Prizrak non esiste") {
        RegistroProve r;
        r.aggiungi(2, ParteProva::patto, 1.0, "est_caccia:ordine", "");
        r.aggiungi(6, ParteProva::patto, 2.0, "spari:gun camera", "");
        const EsitoProve e = r.giudica({});
        CHECK(e.capro_espiatorio);
        CHECK(dice(e, "non esiste"));
        CHECK(dice(e, "ufficiale di turno"));
        CHECK(e.negabilita == Negabilita::piena);   // la NATO non ne sa niente
    }
    SUBCASE("una missione senza traccia può far cadere un caccia altrui: nessuno ti accusa, ma l'allerta sale") {
        int incidenti = 0;
        for (std::uint64_t s = 1; s <= 2000; ++s) {
            ContestoProve c;
            c.seme = s;
            c.ore_caccia = 2.0;
            const EsitoProve e = RegistroProve{}.giudica(c);
            if (dice(e, "è caduto al rientro")) {
                ++incidenti;
                CHECK(e.negabilita == Negabilita::piena);
                CHECK(e.tensione > 0.0);
            }
        }
        MESSAGE("incidenti su 2000: " << incidenti);
        CHECK(incidenti > 0);
        CHECK(incidenti < 40);
    }
}

TEST_CASE("prove: le conseguenze sono in ordine di giorni, e stesso seme stessa storia") {
    RegistroProve r;
    r.aggiungi(2, ParteProva::nato, 1.0, "traccia:crc", "");
    r.aggiungi(5, ParteProva::civili, 1.0, "teste:rhein", "");
    r.aggiungi(4, ParteProva::civili, 1.0, "radio:tasto", "");
    r.aggiungi(6, ParteProva::nato, 1.0, "foto:caccia", "");
    r.aggiungi(2, ParteProva::nato, 1.0, "caccia:ordine", "");
    r.aggiungi(2, ParteProva::patto, 1.0, "est_traccia:zgs", "");
    const EsitoProve a = r.giudica({}), b = r.giudica({});
    REQUIRE(a.dopo.size() == b.dopo.size());
    for (std::size_t i = 0; i < a.dopo.size(); ++i) {
        CHECK(a.dopo[i].testo == b.dopo[i].testo);
        if (i > 0) CHECK(a.dopo[i].giorno >= a.dopo[i - 1].giorno);
    }
}

TEST_CASE("prove: in pace pesano sul voto, in guerra no. La tensione resta, e passa col tempo") {
    CHECK(penalita_prove(Negabilita::piena) == 0);
    CHECK(penalita_prove(Negabilita::dubbi) == 0);
    CHECK(penalita_prove(Negabilita::sospetto) == 1);
    CHECK(penalita_prove(Negabilita::crisi) == 3);
    StatoTeatro s;
    s.tensione = 2.0;
    s.serie = 3;
    s.notizie = {"4ATAF: una serie"};
    const StatoTeatro q = StatoTeatro::da_testo(s.in_testo());
    CHECK(q.tensione == doctest::Approx(2.0));
    CHECK(q.serie == 3);
    REQUIRE(q.notizie.size() == 1);
    CHECK(q.notizie[0] == "4ATAF: una serie");
    s.avanza(24.0 * 14.0);
    CHECK(s.tensione == doctest::Approx(2.0 * std::exp(-1.0)).epsilon(0.01));
    CHECK(s.serie == 3);   // i punti sulla carta restano
}

TEST_CASE("prove: in volo. Il tasto, un caccia e la foto, il rottame finiscono nelle mani giuste; il pilota di riferimento no") {
    const auto vola = [] {
        auto v = std::make_unique<VoloProva>(DATI);
        RegoleVolo r;
        r.firma = 1000.0;
        r.danni = 2;
        v->imposta_regole(r);
        v->imposta_ora(11.0 * 3600.0);
        v->imposta_partenza(50.6, 8.5, 3500.0, 90.0);
        v->imposta_sole(290, 11.0, 50.6, 8.5);
        return v;
    };
    auto v = vola();
    for (int n = 0; n < 60 * 1300 && !v->schiantato(); ++n) {
        ComandiBanco c;
        c.volo.quota = n == 0;
        v->passo(c, 1.0 / 60.0);
        if (n == 2) v->comando_circuito();
    }
    const RegistroProve r = v->prove();
    std::string quali;
    for (const Indizio& i : r.indizi()) quali += i.chiave + " (" + std::to_string(i.grado) + "); ";
    const EsitoProve e = v->esito_prove();
    MESSAGE(quali);
    MESSAGE("nato ril " << e.nato.rilevato << " cor " << e.nato.correlato << " att " << e.nato.attribuito << " int " << e.nato.intenzione << ": " << nome_negabilita(e.negabilita));
    CHECK(r.ha_chiave("traccia"));
    CHECK(r.ha_chiave("caccia:ordine"));
    CHECK(e.nato.rilevato >= 0.5);
    // Il rottame: dov'è caduto
    auto w = std::make_unique<VoloProva>(DATI);
    w->imposta_ora(11.0 * 3600.0);
    w->imposta_partenza(50.6, 8.5, 12.0, 90.0);
    w->imposta_sole(290, 11.0, 50.6, 8.5);
    for (int n = 0; n < 60 * 120 && !w->schiantato(); ++n) {
        ComandiBanco c;
        c.volo.cloche_y = -0.6;
        w->passo(c, 1.0 / 60.0);
    }
    REQUIRE(w->schiantato());
    CHECK(w->esito_prove().negabilita == Negabilita::crisi);
    CHECK(w->prove().ha_chiave("rottami:aereo"));
}

TEST_CASE("eventi: la gravità di un evento. Una regola sola per il debriefing e per il replay") {
    const auto g = [](const char* s) { return classifica_evento(s).gravita; };
    const auto ic = [](const char* s) { return classifica_evento(s).icona; };
    CHECK(g("ABBATTUTO") >= 70);
    CHECK(g("COLLISIONE CON CLIPPER 630") >= 70);
    CHECK(g("LANCIO MIM-23B DA LANCIATORE B1") >= 70);
    CHECK(g("SCOPPIO MIM-23B A 13 M") >= 70);
    CHECK(g("FUORI USO: HPI DELLA SEZIONE A (1 M)") >= 70);
    CHECK(g("illuminato da HPI A") >= 70);
    CHECK(g("visto dal radar PAR") >= 50);
    CHECK(g("visto dal radar PAR") < 70);
    CHECK(g("eco senza risposta sul quadro di ZGS") >= 30);
    CHECK(g("eco senza risposta sul quadro di ZGS") < 50);
    CHECK(g("punto 1 con 8 s di anticipo") < 30);
    CHECK(g("perso dal radar PAR") < g("visto dal radar PAR"));
    // non si confondono: un lanciatore danneggiato non è un lancio, e la sua figurina è la scena
    CHECK(classifica_evento("DANNEGGIATO: lanciatore A3").genere == GenereEvento::danno);
    CHECK(ic("DANNEGGIATO: lanciatore A3") == IconaEvento::scena_terra);
    CHECK(classifica_evento("FUORI USO: GENERATORE DELLA SEZIONE A").genere == GenereEvento::arma);
    CHECK(ic("visto dal radar PAR") == IconaEvento::radar);
    CHECK(ic("eco senza risposta sul quadro di ZGS") == IconaEvento::quadro);
    CHECK(ic("MCC Lauda: su 121,5, a un aereo non identificato") == IconaEvento::radio);
    // le tacche: da 70 tutta l'altezza, da 50 due terzi, da 30 un terzo, sotto un punto
    CHECK(mezza_tacca(100, 9) == 9);
    CHECK(mezza_tacca(60, 9) == 6);
    CHECK(mezza_tacca(40, 9) == 3);
    CHECK(mezza_tacca(20, 9) == 0);
}

TEST_CASE("debriefing: le pagine, la telemetria e le figurine, su un volo vero") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    ComandiBanco parti;
    parti.conferma = true;
    m.passo(parti, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    for (int i = 0; i < 60 * 40; ++i) m.passo({}, 1.0 / 60.0);
    ComandiBanco chiudi;
    chiudi.fine_missione = true;
    m.passo(chiudi, 1.0 / 60.0);
    for (int i = 0; i < 120 && m.fase() != ScenaMissione::Fase::debriefing; ++i) m.passo({}, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    // un campione al secondo, coi valori di quel momento
    const auto& tel = m.missione().telemetria();
    CHECK(tel.size() >= 39);
    CHECK(tel.back().t > tel.front().t);
    CHECK(tel.front().z > tel.front().suolo);
    CHECK(tel.front().ias > 0.0f);
    CHECK(m.missione().telemetria_a(10.0).t == doctest::Approx(10.0).epsilon(0.2));
    // la freccia cambia pagina una volta sola, anche tenuta; il giro si chiude
    CHECK(m.pagina_debriefing() == 0);
    ComandiBanco destra;
    destra.volo.dir_x = 1;
    m.passo(destra, 1.0 / 60.0);
    m.passo(destra, 1.0 / 60.0);
    CHECK(m.pagina_debriefing() == 1);
    m.passo({}, 1.0 / 60.0);
    ComandiBanco sinistra;
    sinistra.volo.dir_x = -1;
    m.passo(sinistra, 1.0 / 60.0);
    m.passo({}, 1.0 / 60.0);
    m.passo(sinistra, 1.0 / 60.0);
    CHECK(m.pagina_debriefing() == ScenaMissione::PAGINE_DEBRIEFING - 1);
    // un clic sulla linguetta
    ComandiBanco clic;
    clic.clic = {ClicSchermo::Tipo::sinistro, foglio_debriefing::linguetta(3).x + 5, foglio_debriefing::linguetta(3).y + 3};
    m.passo(clic, 1.0 / 60.0);
    CHECK(m.pagina_debriefing() == 3);
    // tutte le pagine si disegnano, e riempiono la tela. Le frecce non cambiano la fase
    Tela t;
    for (int p = 0; p < ScenaMissione::PAGINE_DEBRIEFING; ++p) {
        m.pagina_debriefing(p);
        for (int e = 0; e < std::min(m.eventi_debriefing(), 3); ++e) {
            m.evento_debriefing(e);
            m.disegna(t, 1.0, {});
        }
        int diversi = 0;
        for (int x = 0; x < LARGHEZZA_TELA; x += 7) diversi += t.at(x, foglio_debriefing::PAGINA.y + 200) != t.at(0, 0);
        CHECK(diversi > 3);
    }
    CHECK(m.fase() == ScenaMissione::Fase::debriefing);
}

TEST_CASE("pace: le missioni sono da negare, solo Porta aperta è guerra; le armi restano ferme finché non cade una bomba") {
    int guerra = 0, pace = 0;
    for (const auto& e : std::filesystem::directory_iterator(DATI + "/missioni")) {
        ScenaMissione m(DATI, e.path().string());
        const bool g = m.dati_missione().guerra_nel_foglio;
        (g ? guerra : pace)++;
        CHECK(g == (e.path().stem() == "porta_aperta"));
    }
    CHECK(guerra == 1);
    CHECK(pace == 14);   // dalla 1.5.0 anche «Occhio della Rhön»; dalla 0.104 anche «Cavalleria a terra» (guerra = false come gli altri fogli di guerra limitata); dalla 0.96 anche T11 e T13; dalla 0.93 anche «Zona stretta» (guerra = false come gli altri fogli di guerra limitata, per chi legge solo `guerra`); dalla 0.87 anche «Poligono in casa» e «Misura», che in pace ci stanno davvero; dalla 0.89 «Bersaglio di controllo» e «Ospite a Nohra»
    // la soglia dipende dalla tensione: ci si arriva, e allora tutto chiude
    CHECK(std::string(nome_tensione(0.1)) == "calma");
    CHECK(std::string(nome_tensione(TENSIONE_GUERRA)) == "guerra");
    StatoTeatro s;
    s.sortite = 1;
    CHECK_FALSE(s.guerra_aperta);
    s.guerra_aperta = false;
    CHECK_FALSE(StatoTeatro::da_testo(s.in_testo()).guerra_aperta);
    s.guerra_aperta = true;
    CHECK(StatoTeatro::da_testo(s.in_testo()).guerra_aperta);
    // un teatro scritto prima della 0.55 era sempre in guerra: i nastri vecchi restano quello che erano
    CHECK(StatoTeatro::da_testo("T|1.0|1|0.0|0\n").guerra_aperta);
    CHECK_FALSE(StatoTeatro::da_testo("").guerra_aperta);
}

TEST_CASE("pace: la seconda sortita ha ancora il cielo aperto; dopo la guerra è chiuso") {
    VoloProva v(DATI);
    REQUIRE(v.difesa());
    StatoTeatro s;
    s.sortite = 1;
    v.imposta_stato(s);
    v.imposta_sole(290, 11.0, 50.5, 10.4);
    v.passo({}, 1.0 / 60.0);
    CHECK(v.fattore_traffico() > 0.25);
    const double pace = v.fattore_traffico();
    s.guerra_aperta = true;
    v.imposta_stato(s);
    v.passo({}, 1.0 / 60.0);
    CHECK(v.fattore_traffico() < pace);
}

TEST_CASE("pace: la batteria segue e aggancia, ma non lancia prima del primo colpo") {
    VoloProva v(DATI);
    REQUIRE(v.difesa());
    v.armi_ferme(true);
    v.passo({}, 1.0 / 60.0);
    CHECK_FALSE(v.difesa()->armi_libere());
    DifesaAerea& d = const_cast<DifesaAerea&>(*v.difesa());
    d.colpo(0.0, 0.0, 0.0, "fab500");
    for (int i = 0; i < 60 * 25; ++i) v.passo({}, 1.0 / 60.0);
    CHECK(d.armi_libere());
}

TEST_CASE("pace, 0.73.1: una bomba nella RDT non libera le armi NATO, vicino al confine accende l'allerta; a ovest o su un pezzo NATO le libera") {
    VoloProva base(DATI);
    const ConfineInterno c = ConfineInterno::carica(DATI + "/traffico_aereo/rete.toml", base.terreno());
    REQUIRE(c.linea.size() > 10);
    const auto punto = [&](double lat, double lon) {
        double x = 0.0, y = 0.0;
        base.terreno().metri(lat, lon, x, y);
        return LatoColpo{c.a_est(x, y), c.distanza(x, y)};
    };
    const auto lontano = punto(50.978, 11.029);   // Erfurt
    const auto vicino = punto(50.715, 9.995);     // Geisa, sotto Point Alpha
    const auto ovest = punto(50.553, 9.676);      // Fulda
    MESSAGE("Erfurt " << lontano.dal_confine_m << " m, Geisa " << vicino.dal_confine_m << " m, Fulda " << ovest.dal_confine_m << " m");
    REQUIRE(lontano.est);
    REQUIRE(lontano.dal_confine_m > 3.0 * DifesaAerea::SENTITA_DAL_CONFINE_M);
    REQUIRE(vicino.est);
    REQUIRE(vicino.dal_confine_m < DifesaAerea::SENTITA_DAL_CONFINE_M);
    REQUIRE_FALSE(ovest.est);
    // lo stesso confine del calendario
    if (const CalendarioAereo* k = base.calendario_aereo()) CHECK(k->a_est(0.0, 0.0) == c.a_est(0.0, 0.0));
    struct Esito {
        bool libere, allerta;
    };
    const auto bomba = [&](const LatoColpo& lato, bool regola, bool su_un_pezzo) {
        VoloProva v(DATI);
        RegoleVolo r;
        r.correzioni_0731 = regola;
        v.imposta_regole(r);
        v.armi_ferme(true);
        v.passo({}, 1.0 / 60.0);
        DifesaAerea& d = const_cast<DifesaAerea&>(*v.difesa());
        if (su_un_pezzo) {
            const auto& hpi = *std::find_if(d.elementi().begin(), d.elementi().end(), [](const ElementoSito& e) { return e.ruolo == "hpi"; });
            const Istanza& i = d.istanze()[hpi.istanza];
            d.colpo(i.x + 3.0, i.y, i.z, "scoppio", lato);
        } else {
            d.colpo(0.0, 0.0, -5000.0, "fab500", lato);   // sotto terra, lontano da tutto: conta solo dove dice il lato
        }
        for (int i = 0; i < 60 * 25; ++i) v.passo({}, 1.0 / 60.0);
        return Esito{d.armi_libere(), d.in_allerta()};
    };
    const Esito e_lontano = bomba(lontano, true, false), e_vicino = bomba(vicino, true, false), e_ovest = bomba(ovest, true, false);
    CHECK_FALSE(e_lontano.libere);
    CHECK_FALSE(e_lontano.allerta);
    CHECK_FALSE(e_vicino.libere);
    CHECK(e_vicino.allerta);
    CHECK(e_ovest.libere);
    CHECK(bomba(lontano, true, true).libere);    // un pezzo NATO colpito: le armi si liberano dovunque dica il lato
    CHECK(bomba(lontano, false, false).libere);  // fino alla 0.73.0 bastava una bomba qualunque
}

TEST_CASE("goniometro: una direzione con il suo errore; spento o con la radio spenta non dice niente; cornice solo su chi si vede") {
    auto v = std::make_unique<VoloProva>(DATI);
    REQUIRE(v->difesa());
    v->imposta_sole(290, 11.0, 50.5, 10.4);
    v->imposta_partenza(50.2, 8.6, 3000.0, 90.0);   // alto vicino a Francoforte: qualcuno si sente sempre
    CHECK(v->modo_goniometro() == 2);
    int attivi = 0, cornici = 0;
    double scarto_max = 0.0;
    for (int i = 0; i < 60 * 240; ++i) {
        v->passo({}, 1.0 / 60.0);
        if (i % 30) continue;
        const auto g = v->rilevamento_radio();
        if (!g.attivo) continue;
        ++attivi;
        cornici += g.cornice;
        const auto& st = v->aereo().stato();
        const double vero = std::atan2(g.x - st.x, g.y - st.y) * 180.0 / 3.14159265358979323846;
        scarto_max = std::max(scarto_max, std::abs(std::remainder(g.gradi - vero, 360.0)));
        CHECK_FALSE(g.chi.empty());
        // la cornice è una questione d'occhio: oltre 30 km mai
        if (g.cornice) CHECK(std::hypot(g.x - st.x, g.y - st.y) < 30000.0);
    }
    CHECK(attivi > 0);
    CHECK(scarto_max > 0.0);
    CHECK(scarto_max <= 16.0);   // ±8°, il doppio se si sente male
    v->modo_goniometro(1);
    for (int i = 0; i < 60 * 120; ++i) {
        v->passo({}, 1.0 / 60.0);
        if (i % 30 == 0) CHECK_FALSE(v->rilevamento_radio().cornice);
    }
    v->modo_goniometro(0);
    CHECK_FALSE(v->rilevamento_radio().attivo);
}

TEST_CASE("figurine: si scattano mentre il volo va, una per passo, solo per chi ha una scena") {
    ScenaMissione m(DATI, DATI + "/missioni/porta_aperta.toml");
    ComandiBanco parti;
    parti.conferma = true;
    m.passo(parti, 1.0 / 60.0);
    REQUIRE(m.fase() == ScenaMissione::Fase::volo);
    const int prima = m.figurine_scattate();
    m.volo().annota_per_prova("DANNEGGIATO: PAR");
    m.volo().annota_per_prova("FUORI USO: CWAR");
    m.volo().annota_per_prova("VISTO DAL RADAR PAR");   // un radar non si vede: è un'icona, nessuna foto
    m.passo({}, 1.0 / 60.0);
    CHECK(m.figurine_scattate() == prima + 1);
    m.passo({}, 1.0 / 60.0);
    CHECK(m.figurine_scattate() == prima + 2);
    m.passo({}, 1.0 / 60.0);
    CHECK(m.figurine_scattate() == prima + 2);
}

TEST_CASE("pace: un nastro di prima della 0.55 si rivede in guerra, come è stato volato") {
    CHECK(versione_prima_di_055("0.54.0"));
    CHECK(versione_prima_di_055("0.9.1"));
    CHECK_FALSE(versione_prima_di_055("0.55.0"));
    CHECK_FALSE(versione_prima_di_055("1.0.0"));
    CHECK_FALSE(versione_prima_di_055(""));
    // 0.85: sono nastri di prima, e volano a regola conflitto_085 spenta: il foglio di «Cintura nord» si legge come allora, in pace
    ScenaMissione m(DATI, DATI + "/missioni/cintura_nord.toml");
    m.opzioni_gioco().regole.conflitto_085 = false;
    m.guerra_forzata(true);
    m.decolla();
    CHECK(m.dati_missione().guerra);
    ScenaMissione n(DATI, DATI + "/missioni/cintura_nord.toml");
    n.opzioni_gioco().regole.conflitto_085 = false;
    n.decolla();
    CHECK_FALSE(n.dati_missione().guerra);
}
