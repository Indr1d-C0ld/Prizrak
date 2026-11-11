#include "doctest.h"
#include "nato_prova.hpp"

using namespace prizrak;
using namespace np;

// Armi e reazione NATO (nodo 82), i sensi: il corto raggio ognuno col suo (radar, FAAR via radio, occhi, FLIR, cercatore), di giorno, di notte e
// con le nubi; la bassa firma contro la firma normale (la differenza viene dai sensori, non da una probabilità); i danni sul Prizrak per famiglia
// d'arma; il determinismo.
namespace {
struct Passata {
    int lanci = 0, raffiche = 0, a_segno = 0;
    double t_primo = -1.0, y_primo = 0.0;
    std::vector<EventoNato> ev;
};
// Un Prizrak che passa sopra il pezzo: da nord a sud, a quella quota e a quella velocità, spostato di 500 m. In guerra, coi danni spenti
Passata passa(const char* sistema, bool notte, bool nube, bool postbruciatore = false, bool faar = false, double quota = 400.0, double v = 180.0, double da_m = 12000.0, const FirmaRadar* firma = &firma_normale()) {
    auto n = solo(LivelloNato::guerra);
    n->aggiungi_pezzo(sistema, 0.0, 0.0, sistema);
    if (faar) n->aggiungi_faar(200.0, 0.0);
    MondoNato m = mondo(500.0, da_m, quota, 0.0, -v);
    m.firma = firma;
    m.danni = 2;
    if (notte) m.notte = true, m.lux = 0.001;
    m.postbruciatore = postbruciatore;
    if (postbruciatore) m.ir.regime = 2.0;
    if (nube) m.nube = [](double, double, double, double, double, double) { return true; };
    Passata p;
    gira(*n, m, (da_m + 8000.0) / v, p.ev);
    for (const auto& e : p.ev) {
        if (e.tipo == TipoEventoNato::lancio || e.tipo == TipoEventoNato::raffica) {
            (e.tipo == TipoEventoNato::lancio ? p.lanci : p.raffiche) += 1;
            if (p.t_primo < 0.0) p.t_primo = e.t, p.y_primo = da_m - v * e.t;
        }
        if (e.tipo == TipoEventoNato::colpo_proietto || (e.tipo == TipoEventoNato::scoppio && e.distanza < 30.0)) ++p.a_segno;
    }
    return p;
}
}  // namespace

TEST_CASE("nato: il corto raggio, ognuno col suo senso: il radar vede di notte e nelle nubi, l'ottica no, il FLIR di notte sì, il Redeye solo di coda") {
    // il Gepard ha il radar: giorno, notte, nubi
    for (const bool notte : {false, true})
        for (const bool nube : {false, true}) {
            const Passata p = passa("gepard", notte, nube);
            CAPTURE(notte);
            CAPTURE(nube);
            MESSAGE("Gepard" << std::string(notte ? " di notte" : " di giorno") << std::string(nube ? " con le nubi" : "") << ": " << p.raffiche << " raffiche, la prima a " << p.y_primo << " m; colpi a segno " << p.a_segno);
            CHECK(p.raffiche >= 1);
            CHECK(std::abs(p.y_primo) <= 3500.0 * 1.2);   // dentro la portata utile
        }
    // il Vulcan ha gli occhi e la mira ottica: solo di giorno e col cielo libero
    {
        const Passata giorno = passa("vulcan", false, false), notte = passa("vulcan", true, false), nubi = passa("vulcan", false, true);
        MESSAGE("Vulcan: di giorno " << giorno.raffiche << " raffiche (la prima a " << giorno.y_primo << " m), di notte " << notte.raffiche << ", con le nubi " << nubi.raffiche);
        CHECK(giorno.raffiche >= 1);
        CHECK(notte.raffiche == 0);
        CHECK(nubi.raffiche == 0);
    }
    // la squadra Stinger: a occhio, e il cercatore deve agganciare. Di notte a luci spente no; con la fiamma del postbruciatore sì
    {
        const Passata giorno = passa("stinger", false, false), notte = passa("stinger", true, false), fiamma = passa("stinger", true, false, true), nubi = passa("stinger", false, true);
        MESSAGE("Stinger: di giorno " << giorno.lanci << " lanci (il primo a " << giorno.y_primo << " m), di notte " << notte.lanci << ", di notte col postbruciatore " << fiamma.lanci << ", con le nubi " << nubi.lanci);
        CHECK(giorno.lanci >= 1);
        CHECK(notte.lanci == 0);
        CHECK(fiamma.lanci >= 1);
        CHECK(nubi.lanci == 0);
    }
    // il Chaparral col FLIR: di notte, avvisato dal FAAR per radio, sì; dietro le nubi no. Senza l'avviso, di notte, no
    {
        const Passata notte_faar = passa("chaparral", true, false, false, true, 400.0, 180.0, 30000.0), notte_solo = passa("chaparral", true, false, false, false, 400.0, 180.0, 30000.0),
                        nubi = passa("chaparral", true, true, false, true, 400.0, 180.0, 30000.0), giorno = passa("chaparral", false, false);
        MESSAGE("Chaparral: di notte col FAAR " << notte_faar.lanci << " lanci (il primo a " << notte_faar.y_primo << " m), di notte senza " << notte_solo.lanci << ", con le nubi " << nubi.lanci << ", di giorno a occhio " << giorno.lanci);
        CHECK(notte_faar.lanci >= 1);
        CHECK(notte_faar.t_primo <= notte_solo.t_primo);   // senza l'avviso lo trova lo stesso quando gli passa sopra, ma non prima
        CHECK(nubi.lanci == 0);
        CHECK(giorno.lanci >= 1);
    }
    // il Redeye aggancia solo di coda: lancia quando l'aereo è già passato
    {
        const Passata p = passa("redeye", false, false, false, false, 300.0, 150.0);
        MESSAGE("Redeye: " << p.lanci << " lanci, il primo con l'aereo a " << p.y_primo << " m (negativo: già passato)");
        REQUIRE(p.lanci >= 1);
        CHECK(p.y_primo < 0.0);
        // e a un aereo troppo veloce per chi mira a spalla non lancia
        CHECK(passa("redeye", false, false, false, false, 300.0, 330.0).lanci == 0);
    }
    // il cannone da 20 mm a occhio
    CHECK(passa("fk20", false, false).raffiche >= 1);
    CHECK(passa("fk20", true, false).raffiche == 0);
}

TEST_CASE("nato: l'allarme del FAAR arriva per radio col suo ritardo, e chi è avvisato vede prima") {
    const auto prima_vista = [](bool faar, double* t_allarme) {
        auto n = solo(LivelloNato::guerra);
        const int k = n->aggiungi_pezzo("vulcan", 0.0, 0.0, "Vulcan");
        if (faar) n->aggiungi_faar(100.0, 0.0);
        MondoNato m = mondo(1500.0, 30000.0, 500.0, 0.0, -150.0);
        m.firma = &firma_normale();
        m.danni = 2;
        *t_allarme = -1.0;
        double t_visto = -1.0;
        for (int i = 0; i < 230 * 60 && t_visto < 0.0; ++i) {
            avanti(m);
            n->passo(m);
            n->eventi().clear();
            if (*t_allarme < 0.0 && n->pezzo(k).fase == FasePezzo::allarmato) *t_allarme = m.t;
            if (n->pezzo(k).t_visto > 0.0) t_visto = m.t;
        }
        return t_visto;
    };
    double allarme = -1.0, niente = -1.0;
    const double con = prima_vista(true, &allarme), senza = prima_vista(false, &niente);
    MESSAGE("col FAAR: allarmato a " << allarme << " s, lo vede a " << con << " s; senza: lo vede a " << senza << " s");
    REQUIRE(allarme > 0.0);
    CHECK(allarme >= 30.0);   // la traccia del FAAR più 30–90 s di rete (30 §7, §8.2)
    CHECK(niente < 0.0);      // senza FAAR nessuno lo avvisa
    REQUIRE(con > 0.0);
    REQUIRE(senza > 0.0);
    CHECK(con <= senza);
}

TEST_CASE("nato: la bassa firma contro la firma normale, sullo stesso profilo: il Prizrak è scoperto e agganciato più vicino. La differenza viene dai sensori") {
    // lo stesso avvicinamento di fronte a 300 m (a 3000 m contro il Patriot) e 220 m/s: a che distanza il radar di ricerca apre la traccia, e a che distanza il pezzo lo tiene
    const auto distanze = [](const char* sistema, const FirmaRadar& firma, double da_m, double* tiene) {
        auto n = solo(LivelloNato::guerra);
        const int k = n->aggiungi_pezzo(sistema, 0.0, 0.0, sistema);
        MondoNato m = mondo(300.0, da_m, da_m > 100000.0 ? 3000.0 : 300.0, 0.0, -220.0);   // contro il Patriot più in alto: a 300 m l'orizzonte verrebbe prima della firma
        m.firma = &firma;
        m.danni = 2;
        double scoperta = -1.0;
        *tiene = -1.0;
        for (int i = 0; i < static_cast<int>(da_m / 220.0 * 60.0); ++i) {
            avanti(m);
            n->passo(m);
            n->eventi().clear();
            const double d = std::hypot(m.prizrak.x, m.prizrak.y);
            if (scoperta < 0.0 && n->pezzo(k).ricerca->traccia(1)) scoperta = d;
            if (*tiene < 0.0 && n->pezzo(k).tiene_ora) *tiene = d;
        }
        return scoperta;
    };
    for (const auto& [sistema, da] : {std::pair<const char*, double>{"gepard", 25000.0}, {"roland", 25000.0}, {"patriot", 150000.0}}) {
        const std::string nome = sistema;
        CAPTURE(nome);
        double tiene_n = 0.0, tiene_p = 0.0;
        const double normale = distanze(sistema, firma_normale(), da, &tiene_n), prizrak = distanze(sistema, firma_prizrak(), da, &tiene_p);
        MESSAGE(nome << ": firma normale (5 m²) scoperto a " << normale << " m e tenuto da " << tiene_n << " m; il Prizrak scoperto a " << prizrak << " m e tenuto da " << tiene_p << " m");
        REQUIRE(normale > 0.0);
        REQUIRE(tiene_n > 0.0);
        // il Prizrak: o non lo vede affatto, o lo vede a meno della metà della distanza
        CHECK((prizrak < 0.0 || prizrak < 0.5 * normale));
        CHECK((tiene_p < 0.0 || tiene_p < 0.5 * tiene_n));
    }
    // il cercatore infrarosso lo vede per la sua firma infrarossa: di coda da lontano, di fronte da vicino; col postbruciatore da più lontano
    auto n = solo(LivelloNato::guerra);
    const auto aggancia_da = [&](const char* arma, double dy, double regime) {
        // il tiratore a terra in (0, 0), l'aereo a 1000 m che va verso nord: dy positivo, si allontana (coda); negativo, viene incontro (fronte)
        double ultimo = 0.0;
        for (double d = 300.0; d <= 20000.0; d += 100.0) {
            MondoNato m = mondo(0.0, dy > 0.0 ? d : -d, 1000.0, 0.0, 250.0);
            m.ir.regime = regime;
            const double r = std::hypot(d, 1000.0);
            if (n->cercatore_vede(arma, {0.0, 0.0, 2.0}, {0.0, (dy > 0.0 ? d : -d) / r, 998.0 / r}, m)) ultimo = d;
        }
        return ultimo;
    };
    const double coda = aggancia_da("fim92a", 1.0, 1.0), fronte = aggancia_da("fim92a", -1.0, 1.0), fiamma = aggancia_da("fim92a", -1.0, 2.0);
    MESSAGE("Stinger sul Prizrak a 1000 m: aggancia di coda fino a " << coda << " m, di fronte fino a " << fronte << " m, di fronte col postbruciatore fino a " << fiamma << " m");
    CHECK(coda > 3000.0);
    CHECK(fronte < 0.5 * coda);
    CHECK(fiamma > 2.0 * fronte);
    CHECK(aggancia_da("fim43c", -1.0, 1.0) == 0.0);   // il Redeye di fronte non aggancia mai
    CHECK(aggancia_da("fim43c", 1.0, 1.0) > 1500.0);
    CHECK(aggancia_da("aim9l", 1.0, 1.0) > coda);     // il cercatore dell'AIM-9L vede più lontano di quello dello Stinger
}

TEST_CASE("nato: i danni sul Prizrak per famiglia d'arma: la testata che scoppia vicino, il missile che tocca, i proietti del cannone") {
    // una testata a prossimità: lanciata da 900 m in coda, col cercatore che vede
    for (const char* id : {"aim9l", "aim9m", "mim72c"}) {
        const std::string nome = id;
        CAPTURE(nome);
        auto n = solo(LivelloNato::guerra);
        MondoNato m = mondo(0.0, 0.0, 3000.0, 0.0, 230.0);
        n->prova_lancio(id, {0.0, -900.0, 3000.0}, {0.0, 260.0, 0.0});
        std::vector<EventoNato> ev;
        gira(*n, m, 12.0, ev);
        MESSAGE(nome << ": scoppi " << conta(ev, TipoEventoNato::scoppio) << ", colpi sui sistemi " << n->colpi_prizrak().size() << ", abbattuto " << conta(ev, TipoEventoNato::abbattuto));
        REQUIRE(conta(ev, TipoEventoNato::scoppio) == 1);
        CHECK(conta(ev, TipoEventoNato::danneggiato) + conta(ev, TipoEventoNato::abbattuto) == 1);
    }
    // una testata grossa a prossimità senza guida, sulla rotta: Nike, Patriot, Roland, AIM-7 (chi li guida qui non c'è: vanno dritti)
    for (const char* id : {"mim14b", "mim104a", "roland2", "aim7m", "skyflash"}) {
        const std::string nome = id;
        CAPTURE(nome);
        auto n = solo(LivelloNato::guerra);
        MondoNato m = mondo(0.0, 4000.0, 3000.0, 0.0, -230.0);
        m.prova_guida = true;
        n->prova_lancio(id, {0.0, 0.0, 3000.0}, {0.0, 400.0, 0.0});
        std::vector<EventoNato> ev;
        gira(*n, m, 12.0, ev);
        double scarto = -1.0;
        for (const auto& e : ev)
            if (e.tipo == TipoEventoNato::scoppio) scarto = e.distanza;
        MESSAGE(nome << ": scoppio a " << scarto << " m dopo " << quando(ev, TipoEventoNato::scoppio) << " s; colpi sui sistemi " << n->colpi_prizrak().size() << ", abbattuto " << conta(ev, TipoEventoNato::abbattuto));
        REQUIRE(conta(ev, TipoEventoNato::scoppio) == 1);
        CHECK(conta(ev, TipoEventoNato::danneggiato) + conta(ev, TipoEventoNato::abbattuto) == 1);
    }
    // con la regola dei danni a 2 non lo toccano
    {
        auto n = solo(LivelloNato::guerra);
        MondoNato m = mondo(0.0, 4000.0, 3000.0, 0.0, -230.0);
        m.danni = 2;
        m.prova_guida = true;
        n->prova_lancio("mim14b", {0.0, 0.0, 3000.0}, {0.0, 400.0, 0.0});
        std::vector<EventoNato> ev;
        gira(*n, m, 12.0, ev);
        CHECK(conta(ev, TipoEventoNato::scoppio) == 1);
        CHECK(conta(ev, TipoEventoNato::danneggiato) + conta(ev, TipoEventoNato::abbattuto) == 0);
    }
    // la spoletta a impatto: lo Stinger e il Redeye in coda toccano, e allora la testata scoppia sulla pelle
    for (const char* id : {"fim92a", "fim43c"}) {
        const std::string nome = id;
        CAPTURE(nome);
        auto n = solo(LivelloNato::guerra);
        MondoNato m = mondo(0.0, 0.0, 800.0, 0.0, 200.0);
        n->prova_lancio(id, {0.0, -1200.0, 300.0}, {0.0, 30.0 * std::cos(30 * G), 30.0 * std::sin(30 * G)});
        std::vector<EventoNato> ev;
        gira(*n, m, 16.0, ev);
        MESSAGE(nome << ": a segno " << conta(ev, TipoEventoNato::scoppio) << ", colpi sui sistemi " << n->colpi_prizrak().size() << ", mancati " << conta(ev, TipoEventoNato::mancato));
        CHECK(conta(ev, TipoEventoNato::scoppio) == 1);
        CHECK(conta(ev, TipoEventoNato::mancato) == 0);
    }
    // i proietti: il Gepard su un bersaglio che passa dritto a 1,5 km
    {
        const Passata p = passa("gepard", false, false, false, false, 300.0, 150.0, 9000.0);
        int danni = 0;
        for (const auto& e : p.ev) danni += e.tipo == TipoEventoNato::danneggiato || e.tipo == TipoEventoNato::abbattuto;
        MESSAGE("Gepard su un passaggio a 300 m e 150 m/s (danni spenti): " << p.raffiche << " raffiche, " << p.a_segno << " colpi a segno");
        CHECK(p.raffiche >= 2);
        CHECK(p.a_segno >= 1);
        CHECK(danni == 0);   // la regola dei danni a 2 nel passaggio di prova
    }
    {
        auto n = solo(LivelloNato::guerra);
        n->aggiungi_pezzo("gepard", 0.0, 0.0, "Gepard");
        MondoNato m = mondo(500.0, 9000.0, 300.0, 0.0, -150.0);
        m.firma = &firma_normale();
        std::vector<EventoNato> ev;
        gira(*n, m, 110.0, ev);
        MESSAGE("Gepard coi danni veri: colpi a segno " << conta(ev, TipoEventoNato::colpo_proietto) << ", danni " << conta(ev, TipoEventoNato::danneggiato) << ", abbattuto " << conta(ev, TipoEventoNato::abbattuto));
        CHECK(conta(ev, TipoEventoNato::colpo_proietto) >= 1);
        CHECK(conta(ev, TipoEventoNato::danneggiato) + conta(ev, TipoEventoNato::abbattuto) >= 1);
        bool detto = false;
        for (const auto& f : n->fuoco()) detto = detto || (f.chi == "Gepard" && f.a_segno > 0 && f.perche.find("FREE") != std::string::npos);
        CHECK(detto);   // il debriefing sa chi è stato, e perché poteva
    }
}

TEST_CASE("nato: le armi di reparto rispondono solo se attaccate; due corse uguali sono uguali bit per bit, col fuoco") {
    // una 12,7 su un carro: il Prizrak le passa sopra basso e lento. Senza attacco, niente; dopo una bomba vicina, spara
    const auto corsa = [](bool attacco, LivelloNato livello, std::uint64_t seme) {
        auto n = solo(livello, seme);
        n->aggiungi_pezzo("m2", 0.0, 0.0, "colonna (M2)");
        n->aggiungi_pezzo("mg3", 30.0, 0.0, "colonna (armi individuali)");
        n->aggiungi_pezzo("gepard", 3600.0, 0.0, "Gepard");   // fuori dai 3 km dell'autodifesa, dentro la sua portata
        MondoNato m = mondo(200.0, 6000.0, 150.0, 0.0, -90.0);
        m.firma = &firma_normale();
        if (attacco) n->colpo_a_terra(0.0, 100.0, 100.0, 0.0, 0.0);
        std::vector<EventoNato> ev;
        gira(*n, m, 120.0, ev);
        return std::make_pair(std::move(n), std::move(ev));
    };
    {
        auto [n, ev] = corsa(false, LivelloNato::pace, 1986);
        CHECK(conta(ev, TipoEventoNato::raffica) == 0);
        CHECK(n->fuoco().empty());
        CHECK(n->impronta() == 0);
    }
    auto [a, ev_a] = corsa(true, LivelloNato::pace, 1986);
    auto [b, ev_b] = corsa(true, LivelloNato::pace, 1986);
    int m2 = 0, nuvola = 0, gepard = 0;
    for (const auto& f : a->fuoco()) {
        m2 += f.chi == "colonna (M2)", nuvola += f.chi == "colonna (armi individuali)", gepard += f.chi == "Gepard";
        CHECK(f.perche.find("autodifesa") != std::string::npos);
    }
    MESSAGE("colonna attaccata, in pace: " << m2 << " raffiche di 12,7, " << nuvola << " delle armi individuali; il Gepard a 3,6 km dalla bomba (non attaccato, e in pace è HOLD) " << gepard);
    CHECK(m2 >= 1);
    CHECK(nuvola >= 1);
    CHECK(gepard == 0);
    // bit per bit
    CHECK(a->impronta() != 0);
    CHECK(a->impronta() == b->impronta());
    REQUIRE(ev_a.size() == ev_b.size());
    for (std::size_t i = 0; i < ev_a.size(); ++i) {
        CHECK(ev_a[i].tipo == ev_b[i].tipo);
        CHECK(ev_a[i].t == ev_b[i].t);
        CHECK(ev_a[i].x == ev_b[i].x);
    }
    CHECK(a->colpi_prizrak().size() == b->colpi_prizrak().size());
    // in guerra le armi di reparto restano mute se nessuno le attacca; il Gepard no
    auto [g, ev_g] = corsa(false, LivelloNato::guerra, 1986);
    int leggere = 0, gep = 0;
    for (const auto& f : g->fuoco()) leggere += f.chi.find("colonna") != std::string::npos, gep += f.chi == "Gepard";
    CHECK(leggere == 0);
    CHECK(gep >= 1);
}
