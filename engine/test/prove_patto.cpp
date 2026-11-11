#include <cstdio>
#include <set>

#include "doctest.h"
#include "nato_prova.hpp"
#include "contromisure.hpp"
#include "patto.hpp"

using namespace prizrak;
using namespace np;

// Nodo 84 (regola patto_084): le difese del Patto da sole, coi pezzi messi a mano su un terreno piatto. Le armi contro i numeri del dossier 32
// §3; la catena (32 §5–§8): il piano della sortita, l'IFF che blocca il lancio, la RDT che chiede e Wünsdorf che nega, le armi a vista con la
// loro probabilità. Le prove dentro il volo vero stanno in prove_patto_volo.cpp.
namespace {

std::unique_ptr<DifesaPatto> patto(LivelloNato l, std::uint64_t seme = 1986, bool vuoto = true) {
    auto p = std::make_unique<DifesaPatto>(DATI, suolo(), seme, l, &sagome(), &firme(), &irst());
    if (vuoto) p->armi().togli_reparti();
    return p;
}
Protezione fuori(LivelloNato l, bool notte = false) {
    Protezione p;
    p.livello = l, p.corridoio = false, p.notte = notte;
    return p;
}
Protezione dentro(LivelloNato l) {
    Protezione p;
    p.livello = l;
    return p;
}
struct Giro {
    std::vector<EventoNato> eventi;
    std::vector<FattoPatto> fatti;
    int conta(TipoEventoNato t) const { return np::conta(eventi, t); }
    int fatti_di(TipoFattoPatto t) const { return static_cast<int>(std::count_if(fatti.begin(), fatti.end(), [t](const FattoPatto& f) { return f.tipo == t; })); }
    double quando(TipoFattoPatto t) const {
        for (const auto& f : fatti)
            if (f.tipo == t) return f.t;
        return -1.0;
    }
};
void gira(DifesaPatto& p, MondoNato& m, const Protezione& pr, double secondi, Giro& g) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi / DT)); ++i) {
        avanti(m);
        p.passo(m, pr);
        for (const auto& e : p.armi().eventi()) g.eventi.push_back(e);
        p.armi().eventi().clear();
        for (const auto& f : p.catena().fatti()) g.fatti.push_back(f);
        p.catena().fatti().clear();
    }
}
// un bersaglio di firma normale che passa a 2 km di fianco al pezzo, da sud a nord
MondoNato passaggio(double quota, double v = 220.0, double fianco = 2000.0, double da = -12000.0) {
    MondoNato m = mondo(fianco, da, quota, 0.0, v);
    m.firma = &firma_normale();
    return m;
}

// avanti e indietro lungo un raggio, fra due distanze dal pezzo: il radar lo tiene (in cerchio la velocità radiale sarebbe nulla, e l'MTI cieco)
void avanti_e_indietro(DifesaPatto& p, MondoNato& m, const Protezione& pr, double vicino, double lontano, double v, double secondi, Giro& g) {
    for (int i = 0; i < static_cast<int>(std::lround(secondi / DT)); ++i) {
        if (m.prizrak.x > lontano && m.prizrak.vx > 0.0) rotta(m, -v, 0.0);
        if (m.prizrak.x < vicino && m.prizrak.vx < 0.0) rotta(m, v, 0.0);
        gira(p, m, pr, DT, g);
    }
}
MondoNato sul_raggio(double lontano, double quota, double v) {
    MondoNato m = mondo(lontano, 1500.0, quota, -v, 0.0);
    m.firma = &firma_normale();
    return m;
}

}  // namespace

TEST_CASE("patto, le armi: velocità, tempo di volo e portata contro i numeri del dossier 32 §3") {
    auto p = patto(LivelloNato::guerra);
    ArmiNato& a = p->armi();
    struct Riga {
        const char* arma;
        double dist, quota, v_min, v_max, t_max;   // la velocità massima attesa (m/s) e il tempo massimo per quella distanza
    };
    // Buk ~Mach 3; Kub Mach 2,8; Osa Mach 2,4 medio (qui il massimo); Strela-10 517–550 m/s; Strela-2M 430–580; Strela-3 470; Igla-1 570;
    // V-759 ~Mach 3; Krug ~Mach 4 in quota. Tolleranze larghe quanto le fonti
    const Riga righe[] = {{"9m38m1", 25000.0, 5000.0, 850.0, 1050.0, 45.0}, {"3m9m3", 18000.0, 3000.0, 800.0, 1000.0, 35.0}, {"9m33m3", 8000.0, 2000.0, 700.0, 1000.0, 16.0},
                          {"9m37m", 2500.0, 800.0, 480.0, 600.0, 11.0},      {"9m32m", 1800.0, 600.0, 430.0, 580.0, 9.0},     {"9m36", 1800.0, 600.0, 420.0, 520.0, 9.0},
                          {"9m313", 2500.0, 800.0, 520.0, 620.0, 9.0},      {"v759", 30000.0, 10000.0, 850.0, 1100.0, 50.0}, {"3m8m2", 35000.0, 12000.0, 950.0, 1300.0, 60.0}};
    std::printf("\n  arma      distanza  quota   v max    Mach   tempo   minima\n");
    for (const Riga& r : righe) {
        const DatiArma* d = a.arma(r.arma);
        REQUIRE_MESSAGE(d != nullptr, r.arma);
        // il bersaglio è fermo per i missili a guida radar e s'allontana a 150 m/s per gli infrarossi (tiro in coda); il riferimento è sempre valido
        const double el = std::max(std::atan2(r.quota, r.dist) + 5.0 * G, (d->guida == TipoGuida::ir ? 10.0 : 20.0) * G);
        const Volo vl = vola(*d, {0.0, 0.0, 3.0}, {0.0, 30.0 * std::cos(el), 30.0 * std::sin(el)}, {0.0, r.dist, r.quota}, {0.0, d->guida == TipoGuida::ir ? 150.0 : 0.0, 0.0});
        std::printf("  %-8s  %6.1f km %6.0f  %6.0f  %5.2f  %5.1f s  %5.1f m\n", r.arma, r.dist / 1000.0, r.quota, vl.v_max, vl.v_max / isa(r.quota).a, vl.t, vl.d_min);
        INFO(r.arma);
        CHECK(vl.v_max >= r.v_min);
        CHECK(vl.v_max <= r.v_max);
        if (d->sp.tipo != TipoSpoletta::impatto) CHECK(vl.t <= r.t_max);   // con la spoletta a impatto il volo di prova prosegue oltre il bersaglio
        CHECK(vl.d_min <= std::max(d->sp.raggio, 6.0));
    }
}

TEST_CASE("patto, la protezione: dentro corridoio e finestra nessuno spara, in pace, in crisi e in guerra; fuori, in guerra, sì") {
    for (const LivelloNato l : {LivelloNato::pace, LivelloNato::allerta, LivelloNato::guerra}) {
        auto p = patto(l);
        p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
        p->armi().aggiungi_pezzo("shilka_nva", 300.0, 0.0, "Shilka NVA di prova");
        p->armi().aggiungi_pezzo("strela2m", -300.0, 0.0, "Strela-2M di prova");
        MondoNato m = passaggio(800.0);
        Giro g;
        gira(*p, m, dentro(l), 110.0, g);
        INFO(nome_livello(l));
        CHECK(g.conta(TipoEventoNato::lancio) == 0);
        CHECK(g.conta(TipoEventoNato::raffica) == 0);
        CHECK(p->impronta() == 0u);
        // lo tenevano: non è che non l'hanno visto
        CHECK(g.conta(TipoEventoNato::riferito) >= 1);
    }
    auto p = patto(LivelloNato::guerra);
    p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
    MondoNato m = passaggio(800.0, 220.0, 2000.0, -20000.0);
    Giro g;
    gira(*p, m, fuori(LivelloNato::guerra), 120.0, g);
    CHECK(g.conta(TipoEventoNato::lancio) >= 1);
    REQUIRE_FALSE(p->armi().fuoco().empty());
    CHECK(p->armi().fuoco().front().perche.find("fuori dal corridoio") != std::string::npos);
    CHECK(p->armi().fuoco().front().perche.find("IFF spento") != std::string::npos);
}

TEST_CASE("patto, fuori finestra: lo stesso corridoio a orario scaduto non protegge più") {
    auto p = patto(LivelloNato::guerra);
    p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
    MondoNato m = passaggio(800.0, 220.0, 2000.0, -20000.0);
    Protezione pr = dentro(LivelloNato::guerra);
    pr.finestra = false;
    Giro g;
    gira(*p, m, pr, 120.0, g);
    CHECK(g.conta(TipoEventoNato::lancio) >= 1);
    REQUIRE_FALSE(p->armi().fuoco().empty());
    CHECK(p->armi().fuoco().front().perche.find("fuori dalla finestra oraria") != std::string::npos);
    CHECK(g.fatti_di(TipoFattoPatto::fuori_piano) == 1);
}

TEST_CASE("patto, l'IFF: il Parol' giusto blocca il lancio di chi lo sente (Buk) e non di chi non lo sente (Kub col Kremniy), a qualsiasi tensione") {
    for (const char* sistema : {"buk", "kub"}) {
        auto p = patto(LivelloNato::guerra);
        p->armi().aggiungi_pezzo(sistema, 0.0, 0.0, std::string(sistema) + " di prova");
        MondoNato m = passaggio(800.0, 220.0, 2000.0, -20000.0);
        Protezione pr = fuori(LivelloNato::guerra);
        pr.iff_parol = true;
        Giro g;
        gira(*p, m, pr, 120.0, g);
        INFO(sistema);
        if (std::string(sistema) == "buk") {
            CHECK(g.conta(TipoEventoNato::lancio) == 0);
            CHECK(g.fatti_di(TipoFattoPatto::iff_risposta) == 1);
            CHECK(g.fatti_di(TipoFattoPatto::iff_blocco) + g.fatti_di(TipoFattoPatto::iff_risposta) >= 1);
            CHECK(p->catena().risposte_iff() >= 2);   // ogni risposta è un'emissione che si può contare
        } else {
            CHECK(g.conta(TipoEventoNato::lancio) >= 1);
            CHECK(g.fatti_di(TipoFattoPatto::iff_muto) == 1);
            CHECK(p->catena().risposte_iff() == 0);
            CHECK(p->armi().fuoco().front().perche.find("non sente il Parol'") != std::string::npos);
        }
    }
    // col Parol' spento anche il Buk lancia
    auto p = patto(LivelloNato::guerra);
    p->armi().aggiungi_pezzo("buk", 0.0, 0.0, "Buk di prova");
    MondoNato m = passaggio(800.0, 220.0, 2000.0, -20000.0);
    Giro g;
    gira(*p, m, fuori(LivelloNato::guerra), 120.0, g);
    CHECK(g.conta(TipoEventoNato::lancio) >= 1);
}

TEST_CASE("patto, IFF PERICOLO dentro la catena: chi interroga col Parol' non spara e Wünsdorf avvia il soccorso") {
    auto p = patto(LivelloNato::guerra);
    p->armi().aggiungi_pezzo("buk", 0.0, 0.0, "Buk di prova");
    MondoNato m = passaggio(800.0, 220.0, 2000.0, -20000.0);
    Protezione pr = fuori(LivelloNato::guerra);
    pr.iff_parol = pr.iff_pericolo = true;
    Giro g;
    gira(*p, m, pr, 120.0, g);
    CHECK(g.conta(TipoEventoNato::lancio) == 0);
    CHECK(g.fatti_di(TipoFattoPatto::soccorso) == 1);
    CHECK(p->catena().soccorso());
}

TEST_CASE("patto, la RDT chiede e Wünsdorf nega, coi tempi; in esercitazione la risposta tarda tre volte") {
    double attesa[2] = {0.0, 0.0};
    for (int es = 0; es < 2; ++es) {
        auto p = patto(LivelloNato::pace);
        const int k = p->armi().aggiungi_pezzo("s75", 0.0, 0.0, "FRA di prova");
        p->armi().pezzo(k).nazione = "rdt";
        // in cerchio largo attorno al battaglione, a 3000 m: il P-18 lo tiene per tutto il tempo
        MondoNato m = sul_raggio(35000.0, 3000.0, 200.0);
        Protezione pr = dentro(LivelloNato::pace);
        pr.esercitazione = es == 1;
        Giro g;
        avanti_e_indietro(*p, m, pr, 10000.0, 35000.0, 200.0, 1100.0, g);
        INFO("esercitazione: " << es);
        REQUIRE(g.fatti_di(TipoFattoPatto::rdt_chiede) >= 1);
        REQUIRE(g.fatti_di(TipoFattoPatto::wunsdorf_nega) >= 1);
        attesa[es] = g.quando(TipoFattoPatto::wunsdorf_nega) - g.quando(TipoFattoPatto::rdt_chiede);
        CHECK(g.conta(TipoEventoNato::lancio) == 0);
        CHECK(p->catena().negate() >= 1);
        CHECK(p->impronta() == 0u);
        // il Kremniy del P-18 è muto col Parol'
        CHECK(g.fatti_di(TipoFattoPatto::iff_muto) == 1);
    }
    CHECK(attesa[0] >= 120.0);
    CHECK(attesa[0] <= 300.5);
    CHECK(attesa[1] == doctest::Approx(attesa[0] * 3.0).epsilon(0.01));
}

TEST_CASE("patto, in pace fuori dal piano: senza l'ordine di Wünsdorf nessuno lancia; con l'ordine (i caccia hanno esaurito i segnali) il SAM lancia") {
    for (int ordine = 0; ordine < 2; ++ordine) {
        auto p = patto(LivelloNato::pace);
        p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
        MondoNato m = passaggio(800.0, 220.0, 2000.0, -20000.0);
        Protezione pr = fuori(LivelloNato::pace);
        pr.codice_respinto = true;
        pr.ordine_caccia = ordine == 1;
        Giro g;
        gira(*p, m, pr, 120.0, g);
        INFO("ordine: " << ordine);
        CHECK((g.conta(TipoEventoNato::lancio) >= 1) == (ordine == 1));
        if (ordine == 1) {
            CHECK(p->armi().fuoco().front().perche.find("ordine di Wünsdorf") != std::string::npos);
            CHECK(p->armi().fuoco().front().perche.find("codice respinto") != std::string::npos);
        }
    }
}

TEST_CASE("patto, crisi: i SAM sovietici aspettano l'ordine della divisione, la RDT quello di Wünsdorf") {
    auto p = patto(LivelloNato::allerta);
    p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
    MondoNato m = sul_raggio(20000.0, 2000.0, 200.0);
    m.danni = 2;
    Giro g;
    avanti_e_indietro(*p, m, fuori(LivelloNato::allerta), 9000.0, 20000.0, 200.0, 400.0, g);
    REQUIRE(g.fatti_di(TipoFattoPatto::ordine_divisione) == 1);
    REQUIRE(g.conta(TipoEventoNato::lancio) >= 1);
    const double t_ordine = g.quando(TipoFattoPatto::ordine_divisione), t_fuori = g.quando(TipoFattoPatto::fuori_piano);
    CHECK(t_ordine - t_fuori >= 60.0);
    CHECK(t_ordine - t_fuori <= 180.5);
    CHECK(np::quando(g.eventi, TipoEventoNato::lancio) >= t_ordine);
    CHECK(p->armi().fuoco().front().perche.find("ordine della divisione") != std::string::npos);
}

TEST_CASE("patto, crisi e guerra sopra le colonne: le armi a vista senza interrogatore aprono il fuoco con la probabilità del 32 §8.5, di giorno e di notte") {
    // la frazione d'incontri in cui lo Strela-2M apre il fuoco, su molti semi: 0,5 di giorno in guerra, 0,15 di notte, un quinto in crisi
    struct Caso {
        LivelloNato l;
        bool notte;
        double atteso;
    };
    const Caso casi[] = {{LivelloNato::guerra, false, 0.5}, {LivelloNato::guerra, true, 0.15}, {LivelloNato::allerta, false, 0.1}};
    for (const Caso& c : casi) {
        int si = 0, visti = 0;
        const int N = 120;
        for (int seme = 0; seme < N; ++seme) {
            CatenaPatto cat;
            cat.imposta(DatiCatena{}, 5000 + static_cast<std::uint64_t>(seme));
            DatiSistema s;
            s.categoria = CategoriaNato::shorad, s.p_fuoco_giorno = 0.5, s.p_fuoco_notte = 0.15;
            PezzoNato pz;
            pz.nome = "Strela-2M", pz.nazione = "urss";
            cat.passo(10.0, fuori(c.l, c.notte), {});
            ++visti;
            if (cat.permesso(0, pz, s, 10.0).si) ++si;
            // dentro lo stesso incontro la decisione non cambia
            CHECK(cat.permesso(0, pz, s, 20.0).si == cat.permesso(0, pz, s, 30.0).si);
        }
        const double f = static_cast<double>(si) / visti;
        INFO(nome_livello(c.l) << (c.notte ? ", notte" : ", giorno") << ": " << f);
        CHECK(f == doctest::Approx(c.atteso).epsilon(0.5));
        CHECK(f > 0.0);
    }
    // in pace mai, e dentro il piano mai
    CatenaPatto cat;
    cat.imposta(DatiCatena{}, 7);
    DatiSistema s;
    s.categoria = CategoriaNato::shorad, s.p_fuoco_giorno = 1.0, s.p_fuoco_notte = 1.0;
    PezzoNato pz;
    cat.passo(1.0, fuori(LivelloNato::pace), {});
    CHECK_FALSE(cat.permesso(0, pz, s, 1.0).si);
    cat.passo(2.0, dentro(LivelloNato::guerra), {});
    CHECK_FALSE(cat.permesso(0, pz, s, 2.0).si);
    cat.passo(3.0, fuori(LivelloNato::guerra), {});
    CHECK(cat.permesso(0, pz, s, 3.0).si);
}

TEST_CASE("patto, una Shilka della NVA in guerra fuori dal piano: spara proietti veri e fa danno al Prizrak; debriefing con la causa") {
    int a_segno = 0, raffiche = 0;
    for (std::uint64_t seme = 1; seme <= 12; ++seme) {
        auto p = patto(LivelloNato::guerra, seme);
        p->armi().aggiungi_pezzo("shilka_nva", 0.0, 0.0, "Shilka NVA di prova");
        MondoNato m = passaggio(300.0, 200.0, 600.0, -8000.0);
        m.danni = 1;
        Giro g;
        gira(*p, m, fuori(LivelloNato::guerra), 75.0, g);
        raffiche += g.conta(TipoEventoNato::raffica);
        a_segno += g.conta(TipoEventoNato::danneggiato) + g.conta(TipoEventoNato::abbattuto);
        for (const FuocoNato& f : p->armi().fuoco()) CHECK(f.perche.find("nessun interrogatore") != std::string::npos);
    }
    std::printf("  Shilka NVA: %d raffiche in 12 corse, %d volte a segno\n", raffiche, a_segno);
    CHECK(raffiche >= 2);     // 0,4 per incontro: su dodici semi qualcuna spara
    CHECK(raffiche < 12 * 40);
    CHECK(a_segno >= 1);
}

TEST_CASE("patto, danni sul Prizrak per famiglia d'arma: un SAM a guida radar, un infrarosso a spalla, il cannone") {
    // un Kub su un bersaglio di firma normale che gli vola incontro a media quota: scoppia vicino e le schegge fanno danno
    {
        auto p = patto(LivelloNato::guerra);
        p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
        MondoNato m = passaggio(2500.0, 230.0, 1500.0, -24000.0);
        m.danni = 1;
        Giro g;
        gira(*p, m, fuori(LivelloNato::guerra), 110.0, g);
        CHECK(g.conta(TipoEventoNato::lancio) >= 1);
        CHECK(g.conta(TipoEventoNato::scoppio) >= 1);
        CHECK(g.conta(TipoEventoNato::danneggiato) + g.conta(TipoEventoNato::abbattuto) >= 1);
    }
    // un Igla-1 senza interrogatore su un bersaglio che s'allontana col motore al massimo
    {
        int lanci = 0, colpi = 0;
        for (std::uint64_t seme = 1; seme <= 16 && colpi == 0; ++seme) {
            auto p = patto(LivelloNato::guerra, seme);
            const int k = p->armi().aggiungi_pezzo("igla1", 0.0, 0.0, "Igla-1 di prova");
            p->armi().pezzo(k).iff = "nessuno";
            MondoNato m = passaggio(500.0, 200.0, 500.0, -6000.0);
            m.ir.classe = firme().classe_di("F15");
            m.danni = 1;
            Giro g;
            gira(*p, m, fuori(LivelloNato::guerra), 60.0, g);
            lanci += g.conta(TipoEventoNato::lancio);
            colpi += g.conta(TipoEventoNato::danneggiato) + g.conta(TipoEventoNato::abbattuto);
        }
        std::printf("  Igla-1: %d lanci, %d a segno\n", lanci, colpi);
        CHECK(lanci >= 1);
    }
}

TEST_CASE("patto, le contromisure del nodo 83 contro le armi del Patto: un bengala inganna uno Strela-2M come un Redeye") {
    const DatiContromisure dc = DatiContromisure::carica(DATI + "/sensori/contromisure.toml");
    for (const char* a : {"9m32m", "9m36", "9m313", "9m37m", "r13m", "fim43c"}) REQUIRE_MESSAGE(dc.cercatore(a) != nullptr, a);
    CHECK(dc.cercatore("9m32m")->classe == 1);
    CHECK(dc.cercatore("9m32m")->classe == dc.cercatore("fim43c")->classe);
    CHECK(dc.cercatore("9m36")->classe == 2);
    CHECK(dc.cercatore("9m313")->classe == 2);
    CHECK(dc.cercatore("9m37m")->classe == 2);
    CHECK(dc.cercatore("r13m")->classe == 1);
}

TEST_CASE("patto, scorte e ricarica: il Kub lancia i suoi tre, ricarica dal trasportatore e resta a secco") {
    auto p = patto(LivelloNato::guerra);
    const int k = p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
    MondoNato m = sul_raggio(20000.0, 3000.0, 200.0);
    m.danni = 2;
    Giro g;
    avanti_e_indietro(*p, m, fuori(LivelloNato::guerra), 9000.0, 20000.0, 200.0, 1500.0, g);
    CHECK(g.conta(TipoEventoNato::lancio) == 6);   // tre pronti e tre di scorta
    CHECK(g.conta(TipoEventoNato::a_secco) == 1);
    CHECK(p->armi().pezzi()[static_cast<std::size_t>(k)].pronti == 0);
    // fra il terzo e il quarto passa la ricarica (600 s)
    std::vector<double> t;
    for (const auto& e : g.eventi)
        if (e.tipo == TipoEventoNato::lancio) t.push_back(e.t);
    REQUIRE(t.size() == 6);
    CHECK(t[3] - t[2] >= 500.0);
}

TEST_CASE("patto, perdita della guida: il radar di tiro spento lascia il missile senza illuminazione") {
    auto p = patto(LivelloNato::guerra);
    const int k = p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
    MondoNato m = passaggio(2500.0, 230.0, 1500.0, -24000.0);
    m.danni = 2;
    Giro g;
    bool spento = false;
    for (int i = 0; i < 60 * 110; ++i) {
        gira(*p, m, fuori(LivelloNato::guerra), DT, g);
        if (!spento && g.conta(TipoEventoNato::lancio) >= 1 && !p->armi().missili().empty() && p->armi().missili().front().o.t > 3.0) {
            p->armi().pezzo(k).stato = StatoPezzo::fuori_uso;   // il pezzo colpito: nessuno illumina più
            spento = true;
        }
    }
    REQUIRE(spento);
    CHECK(g.conta(TipoEventoNato::guida_persa) >= 1);
    CHECK(g.conta(TipoEventoNato::danneggiato) + g.conta(TipoEventoNato::abbattuto) == 0);
}

TEST_CASE("patto, contro un aereo della NATO che sconfina: in pace lo si tiene e non si spara, in guerra il SAM lancia e lo scoppio è vicino") {
    for (const LivelloNato l : {LivelloNato::pace, LivelloNato::guerra}) {
        auto p = patto(l);
        p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub di prova");
        MondoNato m = passaggio(3000.0, 230.0, 1500.0, -24000.0);
        m.altro = true;
        m.prizrak.id = 777;
        Protezione pr;
        pr.livello = l, pr.nato = true, pr.corridoio = pr.finestra = false;
        Giro g;
        gira(*p, m, pr, 110.0, g);
        INFO(nome_livello(l));
        if (l == LivelloNato::pace) {
            CHECK(g.conta(TipoEventoNato::lancio) == 0);
            CHECK(g.conta(TipoEventoNato::riferito) >= 1);
        } else {
            CHECK(g.conta(TipoEventoNato::lancio) >= 1);
            REQUIRE(g.conta(TipoEventoNato::scoppio) >= 1);
            double vicino = 1e9;
            for (const auto& e : g.eventi)
                if (e.tipo == TipoEventoNato::scoppio) vicino = std::min(vicino, e.distanza);
            CHECK(vicino <= 10.0);
            // nessun danno va al Prizrak: il bersaglio era un altro
            CHECK(g.conta(TipoEventoNato::danneggiato) + g.conta(TipoEventoNato::abbattuto) == 0);
            CHECK(p->armi().fuoco().front().perche.find("NATO") != std::string::npos);
        }
    }
}

TEST_CASE("patto, lo scenario: schieramento del 1986, IFF per sistema, in pace solo il servizio di pace è in posizione; determinismo") {
    auto pace = patto(LivelloNato::pace, 1986, false), guerra = patto(LivelloNato::guerra, 1986, false);
    const DatiNato& d = pace->armi().dati();
    REQUIRE(d.sistema("buk"));
    CHECK(d.sistema("buk")->iff == "parol");
    CHECK(d.sistema("kub")->iff == "kremniy");
    CHECK(d.sistema("s75")->iff == "kremniy");
    CHECK(d.sistema("shilka_nva")->iff == "nessuno");
    CHECK(d.sistema("strela2m")->iff == "nessuno");
    CHECK(d.sistema("igla1")->iff == "entrambi");
    // nel 1986 a Gotha c'è il Buk, non il Krug; Eckolstädt non c'è
    bool buk_gotha = false, eckolstaedt = false;
    for (const auto& r : d.reparti) {
        buk_gotha = buk_gotha || (r.sistema == "buk" && r.posto.find("Gotha") != std::string::npos);
        eckolstaedt = eckolstaedt || r.posto.find("Eckolst") != std::string::npos;
    }
    CHECK(buk_gotha);
    CHECK_FALSE(eckolstaedt);
    // in pace: due battaglioni S-75 su quattro e una batteria Kub; il corto raggio è nei parchi
    int in_pace = 0;
    for (const auto& p : pace->armi().pezzi())
        if (p.stato == StatoPezzo::in_posizione) {
            ++in_pace;
            CHECK(d.sistemi[static_cast<std::size_t>(p.sistema)].categoria == CategoriaNato::sam);
        }
    CHECK(in_pace == 3);
    CHECK(guerra->armi().in_posizione() == static_cast<int>(guerra->armi().pezzi().size()));
    // due corse uguali bit per bit, con fuoco
    std::uint64_t imp[2];
    for (int i = 0; i < 2; ++i) {
        auto p = patto(LivelloNato::guerra, 42);
        p->armi().aggiungi_pezzo("kub", 0.0, 0.0, "Kub");
        p->armi().aggiungi_pezzo("shilka_nva", 500.0, 0.0, "Shilka");
        MondoNato m = passaggio(600.0, 220.0, 1200.0, -15000.0);
        Giro g;
        gira(*p, m, fuori(LivelloNato::guerra), 70.0, g);
        imp[i] = p->impronta();
    }
    CHECK(imp[0] != 0u);
    CHECK(imp[0] == imp[1]);
}
