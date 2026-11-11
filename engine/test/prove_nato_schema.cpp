#include "doctest.h"
#include "nato_prova.hpp"

using namespace prizrak;
using namespace np;

// Armi e reazione NATO (nodo 82), lo schema e i reparti: pace / allerta / guerra coi ritardi del dossier 30 §8.2; in pace nessuno spara a chi
// non attacca, il sito attaccato risponde subito, gli altri passano a TIGHT col ritardo; «lo si segue e non si spara»; Nike e Patriot coi loro
// tempi e bersagli contemporanei; il corto raggio ognuno col suo senso, di giorno, di notte e con le nubi; scorte e ricarica; la guida persa; i
// radar che tacciono contro un'antiradar; la bassa firma contro la firma normale; i danni sul Prizrak; il determinismo.

TEST_CASE("nato: lo schema del dossier 30 §8.2: in pace nessuno spara, l'attaccato risponde subito, gli altri a TIGHT coi ritardi; allerta e guerra") {
    const DatiNato d = DatiNato::carica(DATI + "/scenari/nato_fulda.toml", suolo());
    // --- pace ---
    SchemaNato s;
    s.imposta(d.schema, LivelloNato::pace, 1986);
    CHECK(s.stato(CategoriaNato::sam, 0.0) == StatoArmi::hold);
    for (const CategoriaNato c : {CategoriaNato::sam, CategoriaNato::shorad, CategoriaNato::caccia, CategoriaNato::leggere}) {
        const Permesso p = s.puo_sparare(c, 100.0, 0.0, 0.0, true, 700);
        CHECK_FALSE(p.si);
        CHECK_FALSE(p.perche.empty());
    }
    CHECK(s.puo_sparare(CategoriaNato::sam, 100.0, 0, 0, false).perche.find("HOLD") != std::string::npos);
    // una bomba a 1 km dal sito A: A risponde subito, B (a 30 km) no
    s.attacco(200.0, 1000.0, 0.0);
    const Permesso a = s.puo_sparare(CategoriaNato::sam, 200.0, 0.0, 0.0, false);
    CHECK(a.si);
    CHECK(a.perche.find("autodifesa") != std::string::npos);
    CHECK_FALSE(s.puo_sparare(CategoriaNato::sam, 200.0, 30000.0, 0.0, false).si);
    CHECK(s.puo_sparare(CategoriaNato::leggere, 200.0, 500.0, 0.0, false).si);       // le armi di reparto: solo chi è attaccato
    CHECK_FALSE(s.puo_sparare(CategoriaNato::leggere, 200.0, 30000.0, 0.0, false).si);
    // gli altri passano a TIGHT dopo 3–10 minuti, e allora chi ha attaccato è ostile
    const double tight = s.t_altri_tight() - 200.0;
    MESSAGE("pace: gli altri siti a WEAPONS TIGHT dopo " << tight << " s dall'attacco");
    CHECK(tight >= 180.0);
    CHECK(tight <= 600.0);
    CHECK_FALSE(s.puo_sparare(CategoriaNato::sam, s.t_altri_tight() - 1.0, 30000.0, 0.0, false).si);
    const Permesso b = s.puo_sparare(CategoriaNato::sam, s.t_altri_tight() + 1.0, 30000.0, 0.0, false);
    CHECK(b.si);
    CHECK(b.stato == StatoArmi::tight);
    CHECK(b.perche.find("TIGHT") != std::string::npos);
    // i caccia in pace mai, salvo chi è stato attaccato lui
    CHECK_FALSE(s.puo_sparare(CategoriaNato::caccia, 5000.0, 0, 0, true, 700).si);
    s.attacco_a_caccia(5000.0, 700);
    CHECK(s.puo_sparare(CategoriaNato::caccia, 5000.0, 0, 0, false, 700).si);
    CHECK_FALSE(s.puo_sparare(CategoriaNato::caccia, 5000.0, 0, 0, true, 701).si);
    // il ritardo viene dal seme: lo stesso seme, lo stesso ritardo; un altro, un altro
    SchemaNato s2, s3;
    s2.imposta(d.schema, LivelloNato::pace, 1986), s3.imposta(d.schema, LivelloNato::pace, 7);
    s2.attacco(200.0, 0, 0), s3.attacco(200.0, 0, 0);
    CHECK(s2.t_altri_tight() == s.t_altri_tight());
    CHECK(s3.t_altri_tight() != s.t_altri_tight());

    // --- allerta ---
    SchemaNato al;
    al.imposta(d.schema, LivelloNato::allerta, 1986);
    CHECK(al.stato(CategoriaNato::sam, 0.0) == StatoArmi::tight);
    // «lo si segue e non si spara»: un aereo non identificato che non attacca non si ingaggia
    const Permesso segue = al.puo_sparare(CategoriaNato::shorad, 10.0, 0, 0, true);
    CHECK_FALSE(segue.si);
    CHECK(segue.perche.find("lo si segue e non si spara") != std::string::npos);
    CHECK_FALSE(al.puo_sparare(CategoriaNato::sam, 10.0, 0, 0, false).si);
    // identificato a vista da un caccia: per i SAM è ostile; il corto raggio vuole vederlo; il caccia aspetta il SOC 30–60 s
    al.identificato_a_vista(100.0);
    CHECK(al.puo_sparare(CategoriaNato::sam, 101.0, 0, 0, false).si);
    CHECK_FALSE(al.puo_sparare(CategoriaNato::shorad, 101.0, 0, 0, false).si);
    CHECK(al.puo_sparare(CategoriaNato::shorad, 101.0, 0, 0, true).si);
    CHECK_FALSE(al.puo_sparare(CategoriaNato::caccia, 110.0, 0, 0, true, 700).si);
    CHECK(al.puo_sparare(CategoriaNato::caccia, 161.0, 0, 0, true, 700).si);
    CHECK_FALSE(al.puo_sparare(CategoriaNato::caccia, 161.0, 0, 0, false, 700).si);   // solo a vista
    // dopo un attacco: TIGHT in 1–3 min per gli altri, e FREE dal RADC in 2–10 min
    SchemaNato al2;
    al2.imposta(d.schema, LivelloNato::allerta, 1986);
    al2.attacco(0.0, 0, 0);
    CHECK(al2.t_altri_tight() >= 60.0);
    CHECK(al2.t_altri_tight() <= 180.0);
    CHECK(al2.stato(CategoriaNato::sam, 601.0) == StatoArmi::free);
    CHECK(al2.stato(CategoriaNato::caccia, 601.0) == StatoArmi::tight);
    CHECK(al2.t_allarme_shorad() >= 60.0);
    CHECK(al2.t_allarme_shorad() <= 120.0);

    // --- guerra ---
    SchemaNato g;
    g.imposta(d.schema, LivelloNato::guerra, 1986);
    CHECK(g.puo_sparare(CategoriaNato::sam, 0.0, 0, 0, false).si);
    CHECK(g.puo_sparare(CategoriaNato::shorad, 0.0, 0, 0, false).si);
    CHECK(g.puo_sparare(CategoriaNato::caccia, 0.0, 0, 0, false, 700).si);
    CHECK_FALSE(g.puo_sparare(CategoriaNato::leggere, 0.0, 0, 0, true).si);   // le armi di reparto: solo se attaccati, anche in guerra
    CHECK(g.t_allarme_shorad() >= 30.0);
    CHECK(g.t_allarme_shorad() <= 90.0);
}

TEST_CASE("nato: in pace il corto raggio è in caserma e dei SAM c'è la batteria pronta; in allerta e in guerra sono in posizione") {
    auto pace = nato(LivelloNato::pace), allerta = nato(LivelloNato::allerta), guerra = nato(LivelloNato::guerra);
    int sam_pace = 0;
    for (const auto& p : pace->pezzi()) {
        const DatiSistema& s = pace->dati().sistemi[static_cast<std::size_t>(p.sistema)];
        if (s.categoria == CategoriaNato::shorad) CHECK(p.stato == StatoPezzo::in_caserma);
        if (s.categoria == CategoriaNato::sam && p.stato == StatoPezzo::in_posizione) ++sam_pace;
    }
    CHECK(sam_pace == 2);   // una batteria Nike e una Patriot: quelle pronte
    CHECK(pace->in_posizione() == 2);
    CHECK(allerta->in_posizione() == static_cast<int>(allerta->pezzi().size()));
    CHECK(guerra->in_posizione() == static_cast<int>(guerra->pezzi().size()));
    CHECK(guerra->pezzi().size() >= 20);
    CHECK(pace->istanze().size() < guerra->istanze().size());   // chi è in caserma non si disegna
    // i carichi dei caccia del dossier 30 §2.1
    const DatiCaricoCaccia* f15 = guerra->dati().carico("F15", "BITBURG");
    REQUIRE(f15);
    CHECK(f15->n_sar == 4);
    CHECK(f15->n_ir == 4);
    CHECK(f15->colpi == 940);
    const DatiCaricoCaccia* fgr2 = guerra->dati().carico("F4", "WILDENRATH");
    REQUIRE(fgr2);
    CHECK(fgr2->sar == "skyflash");
    CHECK(fgr2->colpi == 1200);
    const DatiCaricoCaccia* f4f = guerra->dati().carico("F4", "NEUBURG");
    REQUIRE(f4f);
    CHECK(f4f->n_sar == 0);   // l'F-4F non ha mai avuto l'AIM-7
}

TEST_CASE("nato: in pace una batteria che lo tiene lo riferisce e non spara; attaccata, risponde subito; un'altra aspetta il suo ritardo") {
    auto n = solo(LivelloNato::pace);
    const int vicino = n->aggiungi_pezzo("patriot", 0.0, 0.0, "Patriot A"), lontano = n->aggiungi_pezzo("patriot", 0.0, -30000.0, "Patriot B");
    // un bersaglio di firma normale, alto, che gira al largo: lo vedono tutte e due
    MondoNato m = mondo(-20000.0, 30000.0, 6000.0, 220.0, 0.0);
    m.firma = &firma_normale();
    m.danni = 2;
    std::vector<EventoNato> ev;
    gira(*n, m, 60.0, ev);
    CHECK(n->pezzo(vicino).fase == FasePezzo::insegue);
    CHECK(conta(ev, TipoEventoNato::lancio) == 0);
    REQUIRE(conta(ev, TipoEventoNato::riferito) >= 1);
    for (const auto& e : ev)
        if (e.tipo == TipoEventoNato::riferito) CHECK(e.perche.find("HOLD") != std::string::npos);
    CHECK(n->impronta() == 0);   // chi insegue e non spara non cambia il mondo
    // cade una bomba a 800 m da A
    ev.clear();
    n->colpo_a_terra(m.t, 800.0, 0.0, 0.0, 0.0);
    const double t_attacco = m.t;
    gira(*n, m, 45.0, ev);
    double t_a = -1.0, t_b = -1.0;
    for (const auto& e : ev) {
        if (e.tipo != TipoEventoNato::lancio) continue;
        if (e.chi == "Patriot A" && t_a < 0.0) t_a = e.t;
        if (e.chi == "Patriot B" && t_b < 0.0) t_b = e.t;
    }
    MESSAGE("attaccata a " << t_attacco << " s: A lancia a " << t_a << " s; B a " << t_b << " s; gli altri a TIGHT da " << n->schema().t_altri_tight() << " s");
    REQUIRE(t_a > 0.0);
    CHECK(t_a - t_attacco < 1.0);   // lo teneva già da più del suo tempo di reazione: subito
    CHECK(t_b < 0.0);               // B no: non è stata attaccata, ed è ancora HOLD
    bool autodifesa = false;
    for (const auto& f : n->fuoco()) autodifesa = autodifesa || (f.chi == "Patriot A" && f.perche.find("autodifesa") != std::string::npos);
    CHECK(autodifesa);
    CHECK(n->impronta() != 0);
    // riportato in zona dopo il ritardo: B adesso lo tratta da ostile
    m.t = n->schema().t_altri_tight() + 1.0;
    m.prizrak.x = -20000.0, m.prizrak.y = 30000.0;
    ev.clear();
    gira(*n, m, 60.0, ev);
    bool b_tight = false;
    for (const auto& f : n->fuoco()) b_tight = b_tight || (f.chi == "Patriot B" && f.perche.find("TIGHT") != std::string::npos);
    CHECK(b_tight);
    CHECK(n->pezzo(lontano).lanciati >= 1);
}

TEST_CASE("nato: Nike e Patriot: i tempi di reazione, i missili in volo insieme, la zona morta del Nike") {
    // Patriot in guerra: dalla presa al primo lancio 15–25 s; due missili in volo insieme, non di più
    {
        auto n = solo(LivelloNato::guerra);
        const int k = n->aggiungi_pezzo("patriot", 0.0, 0.0, "Patriot");
        MondoNato m = mondo(-15000.0, 45000.0, 6000.0, 220.0, 0.0);
        m.firma = &firma_normale();
        m.danni = 2;
        std::vector<EventoNato> ev;
        int insieme = 0;
        double t_tiene = -1.0;
        for (int i = 0; i < 60 * 60; ++i) {
            avanti(m);
            n->passo(m);
            if (t_tiene < 0.0 && n->pezzo(k).tiene_ora) t_tiene = m.t;
            insieme = std::max(insieme, static_cast<int>(n->missili().size()));
            for (const auto& e : n->eventi()) ev.push_back(e);
            n->eventi().clear();
        }
        const double t_lancio = quando(ev, TipoEventoNato::lancio);
        MESSAGE("Patriot: lo tiene da " << t_tiene << " s, primo lancio a " << t_lancio << " s; " << conta(ev, TipoEventoNato::lancio) << " lanci in un minuto, fino a " << insieme << " in volo insieme");
        REQUIRE(t_tiene > 0.0);
        REQUIRE(t_lancio > 0.0);
        CHECK(t_lancio - t_tiene >= 15.0);
        CHECK(t_lancio - t_tiene <= 25.5);
        CHECK(insieme == 2);
        CHECK(n->pezzo(k).pronti == 32 - n->pezzo(k).lanciati);
    }
    // Nike in guerra: ~36 s, un missile alla volta; dentro la zona morta di 9 km non lancia
    {
        auto n = solo(LivelloNato::guerra);
        const int k = n->aggiungi_pezzo("nike", 0.0, 0.0, "Nike");
        MondoNato m = mondo(20000.0, 90000.0, 9000.0, 0.0, -220.0);   // viene incontro, e passa a 20 km
        m.firma = &firma_normale();
        m.danni = 2;
        std::vector<EventoNato> ev;
        int insieme = 0;
        double t_tiene = -1.0;
        for (int i = 0; i < 160 * 60; ++i) {
            avanti(m);
            n->passo(m);
            if (t_tiene < 0.0 && n->pezzo(k).tiene_ora) t_tiene = m.t;
            insieme = std::max(insieme, static_cast<int>(n->missili().size()));
            for (const auto& e : n->eventi()) ev.push_back(e);
            n->eventi().clear();
        }
        const double t_lancio = quando(ev, TipoEventoNato::lancio);
        MESSAGE("Nike: lo tiene da " << t_tiene << " s, primo lancio a " << t_lancio << " s; " << conta(ev, TipoEventoNato::lancio) << " lanci in 160 s; scoppi " << conta(ev, TipoEventoNato::scoppio));
        REQUIRE(t_lancio > 0.0);
        CHECK(t_lancio - t_tiene >= 34.0);
        CHECK(t_lancio - t_tiene <= 38.5);
        CHECK(insieme == 1);
        // vicino e basso: la zona morta (9 km) e la fascia bassa lo escludono (30 §4.1)
        auto n2 = solo(LivelloNato::guerra);
        n2->aggiungi_pezzo("nike", 0.0, 0.0, "Nike");
        MondoNato m2 = mondo(-8000.0, 3000.0, 300.0, 220.0, 0.0);
        m2.firma = &firma_normale();
        std::vector<EventoNato> ev2;
        gira(*n2, m2, 70.0, ev2);
        CHECK(conta(ev2, TipoEventoNato::lancio) == 0);
    }
}

TEST_CASE("nato: la guida persa: il Roland col radar che tace di notte, il Patriot senza più il radar; di giorno il Roland passa all'ottica") {
    const auto ingaggio = [](const char* sistema, bool notte, bool spegni, double* scarto, int* persi, int* a_segno) {
        auto n = solo(LivelloNato::guerra);
        const bool lungo = std::string(sistema) == "patriot";
        n->aggiungi_pezzo(sistema, 0.0, 0.0, sistema);
        MondoNato m = lungo ? mondo(0.0, 40000.0, 5000.0, 0.0, -220.0) : mondo(0.0, 9000.0, 800.0, 0.0, -180.0);
        m.firma = &firma_normale();
        m.danni = 2;
        if (notte) m.notte = true, m.lux = 0.001;
        std::vector<EventoNato> ev;
        bool spento = false;
        for (int i = 0; i < 130 * 60; ++i) {
            avanti(m);
            n->passo(m);
            for (const auto& e : n->eventi()) ev.push_back(e);
            n->eventi().clear();
            // col primo missile in volo da un secondo, un'antiradar è vista partire: i radar tacciono
            if (spegni && !spento && !n->missili().empty() && n->missili().front().o.t > 1.0) {
                n->antiradar_lanciata(m.t, m.prizrak.x, m.prizrak.y, m.prizrak.z, true);
                spento = true;
            }
            if (conta(ev, TipoEventoNato::scoppio) + conta(ev, TipoEventoNato::mancato) > 0) break;
        }
        *persi = conta(ev, TipoEventoNato::guida_persa);
        *a_segno = 0;
        *scarto = 1e9;
        for (const auto& e : ev) {
            if (e.tipo == TipoEventoNato::scoppio && e.distanza < 100.0) ++*a_segno, *scarto = e.distanza;
            if (e.tipo == TipoEventoNato::mancato) *scarto = std::min(*scarto, e.distanza);
        }
        return conta(ev, TipoEventoNato::radar_spento);
    };
    double scarto = 0.0;
    int persi = 0, a_segno = 0;
    // senza disturbo: arriva
    CHECK(ingaggio("roland", false, false, &scarto, &persi, &a_segno) == 0);
    MESSAGE("Roland, radar acceso: scoppio a " << scarto << " m");
    CHECK(persi == 0);
    CHECK(a_segno == 1);
    // di notte il radar tace: nessuna ottica, il missile è perso
    CHECK(ingaggio("roland", true, true, &scarto, &persi, &a_segno) >= 1);
    MESSAGE("Roland di notte, radar spento col missile in volo: passa a " << scarto << " m");
    CHECK(persi == 1);
    CHECK(a_segno == 0);
    CHECK(scarto > 30.0);
    // di giorno, col radar spento, il puntatore passa all'ottica e il missile arriva lo stesso (30 §5.1)
    CHECK(ingaggio("roland", false, true, &scarto, &persi, &a_segno) >= 1);
    MESSAGE("Roland di giorno, radar spento: modo ottico, scoppio a " << scarto << " m");
    CHECK(a_segno == 1);
    // il Patriot non ha un'ottica: senza il radar il missile è perso
    CHECK(ingaggio("patriot", false, true, &scarto, &persi, &a_segno) >= 1);
    MESSAGE("Patriot, radar spento col missile in volo: passa a " << scarto << " m");
    CHECK(persi >= 1);
    CHECK(a_segno == 0);
}

TEST_CASE("nato: i radar tacciono contro un'antiradar e si riaccendono: dopo 4 s, per 90 s, entro 40 km; chi è più lontano no") {
    auto n = solo(LivelloNato::guerra);
    const int vicino = n->aggiungi_pezzo("gepard", 0.0, 0.0, "Gepard vicino"), lontano = n->aggiungi_pezzo("gepard", 0.0, 80000.0, "Gepard lontano");
    MondoNato m = mondo(-30000.0, 20000.0, 3000.0, 100.0, 0.0);
    m.firma = &firma_normale();
    std::vector<EventoNato> ev;
    gira(*n, m, 5.0, ev);
    CHECK(n->pezzo(vicino).ricerca->acceso());
    n->antiradar_lanciata(m.t, m.prizrak.x, m.prizrak.y, m.prizrak.z, false);   // nessuno l'ha vista: non succede niente
    gira(*n, m, 10.0, ev);
    CHECK(conta(ev, TipoEventoNato::radar_spento) == 0);
    const double t0 = m.t;
    n->antiradar_lanciata(t0, m.prizrak.x, m.prizrak.y, m.prizrak.z, true);
    gira(*n, m, 3.0, ev);
    CHECK(n->pezzo(vicino).ricerca->acceso());   // non ancora: 4 s
    gira(*n, m, 2.0, ev);
    CHECK_FALSE(n->pezzo(vicino).ricerca->acceso());
    CHECK(n->pezzo(lontano).ricerca->acceso());  // oltre i 40 km dal lancio non si sente minacciato
    CHECK(n->radar_spenti_per_arm(m.t));
    for (const Radar* r : n->radar_accesi()) CHECK(r != n->pezzo(vicino).ricerca.get());   // spento non emette: la Beryoza non lo sente
    gira(*n, m, 80.0, ev);
    CHECK_FALSE(n->pezzo(vicino).ricerca->acceso());
    gira(*n, m, 12.0, ev);
    CHECK(n->pezzo(vicino).ricerca->acceso());
    const double spento = quando(ev, TipoEventoNato::radar_spento), acceso = quando(ev, TipoEventoNato::radar_acceso);
    MESSAGE("antiradar vista a " << t0 << " s: radar spento a " << spento << " s, riacceso a " << acceso << " s");
    CHECK(spento - t0 == doctest::Approx(4.0).epsilon(0.02));
    CHECK(acceso - spento == doctest::Approx(90.0).epsilon(0.01));
    CHECK(conta(ev, TipoEventoNato::radar_spento) == 1);
}

TEST_CASE("nato: scorte e ricarica: il Roland ha 2 missili sui tubi e 8 dentro, ricarica in 10 s, e alla fine resta a secco") {
    auto n = solo(LivelloNato::guerra);
    const int k = n->aggiungi_pezzo("roland", 0.0, 0.0, "Roland");
    // un bersaglio che gli gira attorno a 4 km, a 600 m, per quattro minuti
    MondoNato m = mondo(4000.0, 0.0, 600.0, 0.0, 150.0);
    m.firma = &firma_normale();
    m.danni = 2;
    std::vector<EventoNato> ev;
    std::vector<double> lanci;
    int max_pronti = 0;
    for (int i = 0; i < 300 * 60; ++i) {
        const double ang = 150.0 / 4000.0 * m.t;
        m.prizrak.x = 4000.0 * std::cos(ang), m.prizrak.y = 4000.0 * std::sin(ang);
        rotta(m, -150.0 * std::sin(ang), 150.0 * std::cos(ang));
        m.ir.x = m.prizrak.x, m.ir.y = m.prizrak.y;
        m.t += DT;
        n->passo(m);
        max_pronti = std::max(max_pronti, n->pezzo(k).pronti);
        for (const auto& e : n->eventi()) {
            if (e.tipo == TipoEventoNato::lancio) lanci.push_back(e.t);
            ev.push_back(e);
        }
        n->eventi().clear();
    }
    MESSAGE("Roland: " << lanci.size() << " lanci in 5 minuti; a secco a " << quando(ev, TipoEventoNato::a_secco) << " s");
    CHECK(max_pronti == 2);
    REQUIRE(lanci.size() == 10);   // 2 + 8, e non uno di più
    CHECK(n->pezzo(k).pronti == 0);
    CHECK(n->pezzo(k).riserva == 0);
    CHECK(conta(ev, TipoEventoNato::a_secco) == 1);
    // fra il secondo e il terzo c'è la ricarica di 10 s; fra il primo e il secondo no (2–6 s)
    CHECK(lanci[1] - lanci[0] < 10.0);
    CHECK(lanci[2] - lanci[1] >= 10.0);
    // un missile in volo alla volta
    for (std::size_t i = 1; i < lanci.size(); ++i) CHECK(lanci[i] - lanci[i - 1] >= 4.0);
}
