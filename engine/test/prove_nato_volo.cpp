#include <map>

#include "caccia.hpp"
#include "colonne.hpp"
#include "danni_mondo.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "nato_prova.hpp"
#include "replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;
using namespace np;

// Armi e reazione NATO (nodo 82), i caccia e il volo: la scelta dell'arma, l'illuminazione tenuta e persa, il cannone, l'avvisatore radar, la
// reazione al missile visto, le scorte finite; un caccia colpito e un volo del calendario danneggiato che devia e atterra (D49); il carro
// immobilizzato e il carro relitto (D37); l'illuminatore dell'HAWK che prende l'eco sbagliata (B10); nel volo: pace e autodifesa, il fuoco col
// suo perché nel debriefing, due corse uguali bit per bit, un nastro con un ingaggio rigiocato fedele, la regola spenta.
namespace {
const Terreno& fulda() {
    static const Terreno t = Terreno::carica(DATI + "/terreno/fulda");
    return t;
}
CalendarioAereo calendario(double militari = 0.0, double civili = 0.0) {
    CalendarioAereo c = CalendarioAereo::carica(DATI + "/traffico_aereo/rete.toml", fulda());
    c.genera(290, 1986, civili, 0.0, {}, militari);
    return c;
}
// Un caccia fermo nel cielo di prova, col suo radar vero puntato a nord, e il bersaglio davanti
struct Duello {
    std::unique_ptr<ArmiNato> n;
    std::unique_ptr<Radar> radar;
    CacciaNato c;
    MondoNato m;
    std::vector<CacciaNato> lista;
    std::vector<EventoNato> ev;
    Duello(LivelloNato livello, const char* sito, double distanza_m, double quota = 6000.0, double v_bersaglio = -230.0) : n(solo(livello)), m(mondo(0.0, distanza_m, quota, 0.0, v_bersaglio)) {
        radar = std::make_unique<Radar>(DatiRadar::carica(DATI + "/radar/apg63.toml"), 701, 0.0, 0.0, quota, 0.0);
        c.id = 701, c.nominativo = "LIMA ALPHA 01", c.tipo = "F15", c.sito = sito;
        c.x = 0.0, c.y = 0.0, c.z = quota, c.vy = 250.0, c.prua = 0.0;
        c.radar = radar.get();
        m.firma = &firma_normale();
    }
    // un passo: il caccia avanza, il radar guarda, il caccia spara se può
    bool passo(Permesso* detto = nullptr) {
        avanti(m);
        c.y += c.vy * DT;
        radar->posiziona(c.x, c.y, c.z, c.prua);
        radar->passo(m.t, DT, {m.prizrak}, *m.firma, suolo(), 1986);
        lista = {c};
        m.caccia = &lista;
        const bool sparato = n->fuoco_caccia(c, m, detto);
        n->passo(m);
        for (const auto& e : n->eventi()) ev.push_back(e);
        n->eventi().clear();
        return sparato;
    }
};
}  // namespace

TEST_CASE("nato caccia: la scelta dell'arma per distanza: il semiattivo da lontano se il radar lo tiene, l'infrarosso se il cercatore vede, il cannone da vicino") {
    // in guerra, da 40 km di fronte a 6000 m: prima l'AIM-7M, poi l'AIM-9M, e il cannone quando è a tiro
    Duello d(LivelloNato::guerra, "BITBURG", 40000.0);
    d.m.danni = 2;
    std::vector<std::pair<std::string, double>> spari;
    for (int i = 0; i < 80 * 60; ++i) {
        const std::size_t prima = d.n->fuoco().size();
        d.passo();
        if (d.n->fuoco().size() > prima) spari.push_back({d.n->fuoco().back().arma, d.n->fuoco().back().distanza_m});
    }
    std::string elenco;
    for (const auto& s : spari) elenco += s.first + " a " + std::to_string(static_cast<int>(s.second)) + " m; ";
    MESSAGE("F-15 di Bitburg in guerra: " << elenco);
    REQUIRE(spari.size() >= 2);
    CHECK(spari.front().first == "AIM-7M");
    CHECK(spari.front().second > 15000.0);
    const ScorteCaccia& s = d.n->scorte(d.c);
    CHECK(s.sar < 4);
    CHECK(s.sar >= 0);
    int sar = 0, ir = 0;
    for (const auto& q : spari) sar += q.first == "AIM-7M", ir += q.first == "AIM-9M";
    CHECK(sar == 4 - s.sar);
    CHECK(ir == 4 - s.ir);
    for (const auto& f : d.n->fuoco()) CHECK(f.perche.find("guerra") != std::string::npos);
    // fra due lanci passano almeno 3 s (6 dopo un semiattivo)
    double ultimo = -100.0;
    for (const auto& f : d.n->fuoco()) {
        CHECK(f.t - ultimo >= 2.99);
        ultimo = f.t;
    }
    // l'F-4F non ha il semiattivo: da lontano non lancia niente, da vicino l'AIM-9L
    Duello f4(LivelloNato::guerra, "NEUBURG", 40000.0);
    f4.c.tipo = "F4";
    f4.m.danni = 2;
    for (int i = 0; i < 20 * 60; ++i) f4.passo();
    CHECK(f4.n->fuoco().empty());
    for (int i = 0; i < 60 * 60 && f4.n->fuoco().empty(); ++i) f4.passo();
    REQUIRE_FALSE(f4.n->fuoco().empty());
    CHECK(f4.n->fuoco().front().arma == "AIM-9L");
    // il Phantom della RAF porta lo Sky Flash
    Duello fgr(LivelloNato::guerra, "WILDENRATH", 28000.0);
    fgr.c.tipo = "F4";
    fgr.m.danni = 2;
    for (int i = 0; i < 30 * 60 && fgr.n->fuoco().empty(); ++i) fgr.passo();
    REQUIRE_FALSE(fgr.n->fuoco().empty());
    CHECK(fgr.n->fuoco().front().arma == "Sky Flash");
}

TEST_CASE("nato caccia: l'illuminazione tenuta e persa: l'AIM-7F col radar spento è perso; l'AIM-7M regge un buco di due secondi; tenuta, arriva") {
    // il primo missile soltanto: che cosa gli succede, e a quanto passa
    const auto lancio = [](const char* sito, double buco_da, double buco_per, int* persi, double* scarto) {
        Duello d(LivelloNato::guerra, sito, 30000.0);
        d.m.danni = 2;
        double t_lancio = -1.0;
        int primo = 0;
        *persi = 0;
        *scarto = -1.0;
        for (int i = 0; i < 70 * 60 && *scarto < 0.0; ++i) {
            if (t_lancio >= 0.0 && buco_da >= 0.0) d.radar->accendi(!(d.m.t - t_lancio >= buco_da && d.m.t - t_lancio < buco_da + buco_per));
            d.passo();
            if (t_lancio < 0.0 && !d.n->missili().empty()) t_lancio = d.m.t, primo = d.n->missili().front().o.id;
            if (t_lancio < 0.0) continue;
            const bool in_volo = std::any_of(d.n->missili().begin(), d.n->missili().end(), [primo](const MissileNato& q) { return q.o.id == primo; });
            for (const auto& q : d.n->missili())
                if (q.o.id == primo && q.perso) *persi = 1;
            if (!in_volo) {
                // l'esito del primo, dal registro di chi ha sparato: «scoppio a N m» o «… mancato di N m»
                const std::string& e = d.n->fuoco().front().esito;
                *persi = e.find("guida persa") != std::string::npos ? 1 : *persi;
                const auto dove = e.find_first_of("0123456789");
                *scarto = dove == std::string::npos ? 1e9 : std::atof(e.c_str() + dove);
            }
        }
        return d.n->fuoco().empty() ? std::string() : d.n->fuoco().front().arma;
    };
    int persi = 0;
    double scarto = 0.0;
    CHECK(lancio("SOESTERBERG", -1.0, 0.0, &persi, &scarto) == "AIM-7F");
    MESSAGE("AIM-7F, illuminazione tenuta: scoppio a " << scarto << " m");
    CHECK(persi == 0);
    CHECK(scarto < 15.0);
    lancio("SOESTERBERG", 3.0, 2.0, &persi, &scarto);
    MESSAGE("AIM-7F, radar spento per 2 s col missile in volo: passa a " << scarto << " m");
    CHECK(persi == 1);
    CHECK(scarto > 50.0);
    CHECK(lancio("BITBURG", 3.0, 2.0, &persi, &scarto) == "AIM-7M");
    MESSAGE("AIM-7M, radar spento per 2 s: l'autopilota tiene, scoppio a " << scarto << " m");
    CHECK(persi == 0);
    CHECK(scarto < 15.0);
    lancio("BITBURG", 3.0, 30.0, &persi, &scarto);
    MESSAGE("AIM-7M, radar spento per sempre: passa a " << scarto << " m");
    CHECK(persi == 1);
    CHECK(scarto > 50.0);
}

TEST_CASE("nato caccia: in pace non spara mai, per quanto vicino; dopo un lancio contro di lui risponde (autodifesa); il cannone da vicino; le scorte finiscono") {
    // in coda a 600 m, a vista e identificato, in pace: niente. Il permesso dice perché
    Duello d(LivelloNato::pace, "NEUBURG", 600.0, 3000.0, 230.0);   // un F-4F: quattro AIM-9L e 640 colpi, niente semiattivo
    d.c.tipo = "F4";
    d.c.vy = 230.0;   // alla sua velocità: resta a 600 m
    d.c.vede = d.c.identificato = true;
    d.m.danni = 2;
    Permesso perm;
    for (int i = 0; i < 20 * 60; ++i) d.passo(&perm);
    CHECK(d.n->fuoco().empty());
    CHECK_FALSE(perm.si);
    CHECK(perm.perche.find("pace") != std::string::npos);
    // gli sparano: adesso può
    d.n->schema().attacco_a_caccia(d.m.t, d.c.id);
    for (int i = 0; i < 200 * 60; ++i) d.passo(&perm);
    CHECK(perm.perche.find("autodifesa") != std::string::npos);
    int ir = 0, raffiche = 0, colpi = 0;
    for (const auto& f : d.n->fuoco()) {
        CHECK(f.perche.find("autodifesa") != std::string::npos);
        ir += f.arma == "AIM-9L";
        if (f.arma == "M61A1") ++raffiche, colpi += f.colpi;
    }
    const ScorteCaccia& s = d.n->scorte(d.c);
    MESSAGE("F-4F in coda a 600 m, attaccato: " << ir << " AIM-9L, " << raffiche << " raffiche di M61 (" << colpi << " colpi); restano " << s.ir << " AIM-9, " << s.sar << " AIM-7, " << s.colpi << " colpi; colpi a segno "
            << conta(d.ev, TipoEventoNato::colpo_proietto));
    CHECK(ir == 4);                       // tutti e quattro, uno ogni 3 s almeno
    CHECK(raffiche >= 1);                 // poi il cannone: a 600 m e col muso sopra
    CHECK(s.colpi == 640 - colpi);
    CHECK(conta(d.ev, TipoEventoNato::colpo_proietto) >= 1);
    // fino in fondo: 640 colpi a raffiche di 60, e poi lo dice
    for (int i = 0; i < 200 * 60 && conta(d.ev, TipoEventoNato::a_secco) == 0; ++i) d.passo();
    CHECK(d.n->scorte(d.c).colpi == 0);
    CHECK(d.n->scorte(d.c).ir == 0);
    CHECK(conta(d.ev, TipoEventoNato::a_secco) == 1);
}

TEST_CASE("nato caccia: l'avvisatore radar e il missile visto: chi è agganciato lo sa, lo riferisce e manovra; chi vede un missile rompe; colpito, cade o rientra (D49)") {
    const CalendarioAereo cal = calendario(0.0);
    const auto decollati = [&](ReazioneAerea& r, double& t, double x, double y) {
        // una traccia lenta a ovest fa alzare la coppia di Bitburg
        const FirmaRadar firma = FirmaRadar::costante(5.0);
        for (int i = 0; i < 60 * 700; ++i) {
            t += DT;
            BersaglioRadar b;
            b.id = 1, b.x = x, b.y = y, b.z = 4000.0, b.vx = 0.0, b.vy = 30.0, b.firma = &firma;
            if (i % 60 == 0) r.sospetti(t, {{7, 1, x, y, 4000.0, 0.0, 30.0, -300.0, true}}, {}, false);
            r.passo(t, DT, {b}, firma, 30000.0, false, false);
        }
    };
    double x = 0.0, y = 0.0;
    fulda().metri(50.3, 8.3, x, y);
    const FirmaRadar firma = FirmaRadar::costante(5.0);
    const auto bersaglio = [&](double t) {
        BersaglioRadar b;
        b.id = 1, b.x = x, b.y = y + 30.0 * t, b.z = 4000.0, b.vy = 30.0, b.firma = &firma;
        return b;
    };
    // --- l'avvisatore ---
    {
        ReazioneAerea r = ReazioneAerea::carica(DATI + "/traffico_aereo/militari.toml", DATI + "/radar", fulda(), cal, 1986);
        r.nato_082(true, 2.0, 6.0, 12.0, 6000.0, 12000.0);
        double t = 0.0;
        decollati(r, t, x, y);
        REQUIRE(r.caccia().size() == 2);
        const auto* capo = r.caccia().front().get();
        REQUIRE(capo->fase == ReazioneAerea::Fase::vettore);
        r.fatti().clear();
        r.frasi().clear();
        const int id = capo->id;
        const double prua0 = capo->prua;
        // agganciato per 1 s: non ancora (2 s di reazione); per 4 s: lo riferisce e vira
        for (int i = 0; i < 60; ++i) {
            t += DT;
            r.agganciati({id});
            r.passo(t, DT, {bersaglio(t)}, firma, 30000.0, false, false);
        }
        CHECK(r.fatti().empty());
        for (int i = 0; i < 4 * 60; ++i) {
            t += DT;
            r.agganciati({id});
            r.passo(t, DT, {bersaglio(t)}, firma, 30000.0, false, false);
        }
        bool rwr = false, detto = false;
        for (const auto& f : r.fatti()) rwr = rwr || (f.tipo == FattoCaccia::Tipo::rwr && f.chi == capo->nominativo);
        for (const auto& f : r.frasi()) detto = detto || f.testo.find("SPIKED") != std::string::npos;
        CHECK(rwr);
        CHECK(detto);
        MESSAGE("agganciato: la prua da " << prua0 << "° a " << capo->prua << "°, inclinato di " << capo->rollio << "°");
        CHECK(std::abs(std::remainder(capo->prua - prua0, 360.0)) > 15.0);
        CHECK(std::abs(capo->rollio) > 60.0);   // la virata a 6 g
        // il gregario no: non era agganciato lui
        CHECK(std::abs(r.caccia().back()->rollio) < 45.0);
        // --- un missile gli arriva: lo vede a 4 km di giorno, e rompe ---
        r.agganciati({});
        r.fatti().clear();
        for (int i = 0; i < 3 * 60; ++i) {
            t += DT;
            r.missili_visti({{id, capo->x + 3000.0, capo->y + 2500.0, capo->z, true, false}});
            r.passo(t, DT, {bersaglio(t)}, firma, 30000.0, false, false);
        }
        bool visto = false;
        for (const auto& f : r.fatti()) visto = visto || f.tipo == FattoCaccia::Tipo::missile_visto;
        CHECK(visto);
        // di notte, a motore spento e a 9 km, non lo vede
        r.fatti().clear();
        const auto* gregario = r.caccia().back().get();
        for (int i = 0; i < 3 * 60; ++i) {
            t += DT;
            r.missili_visti({{gregario->id, gregario->x + 9000.0, gregario->y, gregario->z, false, false}});
            r.passo(t, DT, {bersaglio(t)}, firma, 30000.0, true, false);
        }
        for (const auto& f : r.fatti()) CHECK(f.tipo != FattoCaccia::Tipo::missile_visto);
        // --- D49: il gregario colpito rientra danneggiato; il capo abbattuto non c'è più ---
        r.fatti().clear();
        CHECK(r.colpito(gregario->id, false, t));
        CHECK(gregario->fase == ReazioneAerea::Fase::rientro);
        CHECK(gregario->danneggiato);
        CHECK(r.colpito(id, true, t));
        CHECK(r.caccia().size() == 1);
        CHECK_FALSE(r.colpito(id, true, t));   // non c'è più
        int danneggiato = 0, abbattuto = 0;
        for (const auto& f : r.fatti()) danneggiato += f.tipo == FattoCaccia::Tipo::danneggiato, abbattuto += f.tipo == FattoCaccia::Tipo::abbattuto;
        CHECK(danneggiato == 1);
        CHECK(abbattuto == 1);
        // il danneggiato arriva a casa, più piano, e atterra
        const double v_prima = gregario->v;
        for (int i = 0; i < 60 * 1500 && !r.caccia().empty(); ++i) {
            t += DT;
            r.passo(t, DT, {bersaglio(t)}, firma, 30000.0, false, false);
            if (i == 60 * 120 && !r.caccia().empty()) CHECK(r.caccia().front()->v < v_prima);
        }
        CHECK(r.caccia().empty());
    }
    // --- con la regola spenta nessuno reagisce ---
    {
        ReazioneAerea r = ReazioneAerea::carica(DATI + "/traffico_aereo/militari.toml", DATI + "/radar", fulda(), cal, 1986);
        double t = 0.0;
        decollati(r, t, x, y);
        REQUIRE(r.caccia().size() == 2);
        r.fatti().clear();
        const int id = r.caccia().front()->id;
        for (int i = 0; i < 5 * 60; ++i) {
            t += DT;
            r.agganciati({id});
            r.missili_visti({{id, r.caccia().front()->x + 2000.0, r.caccia().front()->y, r.caccia().front()->z, true, false}});
            r.passo(t, DT, {bersaglio(t)}, firma, 30000.0, false, false);
        }
        for (const auto& f : r.fatti()) CHECK((f.tipo != FattoCaccia::Tipo::rwr && f.tipo != FattoCaccia::Tipo::missile_visto));
    }
}

TEST_CASE("nato D49: un volo del calendario danneggiato devia e atterra al campo più vicino; senza la regola continua il suo piano") {
    CalendarioAereo c = calendario(0.0, 1.0);
    // un volo di linea in crociera a mezzogiorno
    const double t = 12.0 * 3600.0;
    const VoloCalendario* scelto = nullptr;
    for (const auto& v : c.voli())
        if (v.attivo(t) && v.genere == GenereVolo::linea && !v.posa(t).a_terra && v.posa(t).z > 6000.0 && v.t_arrivo - t > 900.0 && !c.a_est(v.posa(t).x, v.posa(t).y)) {
            scelto = &v;
            break;
        }
    REQUIRE(scelto);
    const std::string nome = scelto->nominativo;
    const int destinazione = scelto->a, coda = scelto->coda;
    const double arrivo = scelto->t_arrivo;
    const PosaVolo qui = scelto->posa(t);
    // senza la deviazione: 7700 e avanti
    CalendarioAereo c0 = calendario(0.0, 1.0);
    CHECK(c0.danneggiato(nome, t) == -1);
    for (const auto& v : c0.voli())
        if (v.nominativo == nome && v.attivo(t)) {
            CHECK(v.a == destinazione);
            CHECK(v.t_arrivo == arrivo);
            CHECK(v.codice_a(t + 60.0) == 7700);
        }
    // con la deviazione
    const int campo = c.danneggiato(nome, t, true);
    REQUIRE(campo >= 0);
    const AeroportoRete& a = c.aeroporti()[static_cast<std::size_t>(campo)];
    double vicino = 1e30;
    for (const auto& q : c.aeroporti())
        if (!q.fissato && !q.lontano && !c.a_est(q.x, q.y)) vicino = std::min(vicino, std::hypot(q.x - qui.x, q.y - qui.y));
    CHECK(std::hypot(a.x - qui.x, a.y - qui.y) == doctest::Approx(vicino));
    const VoloCalendario* dopo = nullptr;
    for (const auto& v : c.voli())
        if (v.nominativo == nome && v.attivo(t)) dopo = &v;
    REQUIRE(dopo);
    MESSAGE(nome << " danneggiato a " << std::hypot(a.x - qui.x, a.y - qui.y) / 1000.0 << " km da " << a.nome << ": ci atterra dopo " << (dopo->t_arrivo - t) / 60.0 << " min (il suo piano ne voleva ancora " << (arrivo - t) / 60.0 << ")");
    CHECK(dopo->a == campo);
    CHECK(dopo->atterra);
    CHECK(dopo->codice_a(t + 60.0) == 7700);
    const PosaVolo fine = dopo->posa(dopo->t_arrivo - 1.0);
    CHECK(fine.a_terra);
    CHECK(std::hypot(fine.x - a.x, fine.y - a.y) < 4000.0);
    // i voli dopo di quell'aereo non ci sono più
    for (const auto& v : c.voli())
        if (v.coda == coda && v.t_partenza > t) CHECK_FALSE(v.attivo(v.t_partenza + 60.0));
}

TEST_CASE("nato D37: un carro preso da proietti da 30 mm alle parti esterne è immobilizzato, non relitto; una bomba ne fa un relitto; senza la regola come prima") {
    const DanniCorpi classi = DanniCorpi::carica(DATI + "/danni/corpi.toml");
    const DatiArma ofz = arma("ofz30gsh"), fab = arma("fab500m62");
    // la stessa grandinata di colpi da 30 mm attorno al primo carro di una colonna NATO, con la regola e senza
    const auto grandine = [&](double calibro, int* immobilizzati, int* relitti, std::uint64_t* impronta) {
        Colonne col(DATI, fulda(), 1986);
        col.calibro_leggero(calibro);
        col.aggiorna(600.0);
        int k = -1;
        for (std::size_t i = 0; i < col.mezzi().size() && k < 0; ++i)
            if (col.mezzi()[i].ruolo == "carro" && col.colonne()[static_cast<std::size_t>(col.mezzi()[i].colonna)].fazione == "nato") k = static_cast<int>(i);
        REQUIRE(k >= 0);
        const Istanza ist = col.istanze()[static_cast<std::size_t>(k)];
        *immobilizzati = *relitti = 0;
        bool immobilizzato_e_non_relitto = false;
        for (int n = 0; n < 400 && !col.mezzi()[static_cast<std::size_t>(k)].distrutto; ++n) {
            ScoppioSchegge s;
            s.x = ist.x + 0.4 * std::cos(n * 0.7), s.y = ist.y + 0.4 * std::sin(n * 0.7), s.z = ist.z + 1.6;   // sulla scocca, in alto: ottiche, armi, antenne
            s.asse = {0.0, 0.0, -1.0};
            s.v_asse = 600.0;
            s.testata = Testata::di(ofz);
            for (const auto& e : col.colpo(s, classi, {}, sagome()))
                if (e.mezzo == k) *immobilizzati += e.immobilizzato, *relitti += e.distrutto;
            const auto& m = col.mezzi()[static_cast<std::size_t>(k)];
            if (m.immobilizzato && !m.distrutto) {
                immobilizzato_e_non_relitto = true;
                CHECK_FALSE(col.istanze()[static_cast<std::size_t>(k)].relitto);
                CHECK(m.vx == 0.0);
            }
        }
        *impronta = col.impronta();
        return immobilizzato_e_non_relitto;
    };
    int imm = 0, rel = 0, imm0 = 0, rel0 = 0;
    std::uint64_t h = 0, h0 = 0;
    const bool visto = grandine(0.04, &imm, &rel, &h);
    grandine(0.0, &imm0, &rel0, &h0);
    MESSAGE("carro M1 sotto 400 colpi da 30 mm: con la regola immobilizzato " << imm << " volte e relitto " << rel << "; senza, immobilizzato " << imm0 << " e relitto " << rel0);
    CHECK(imm0 == 0);
    REQUIRE(rel0 == 1);   // alla 0.81 un colpo leggero alle parti esterne finiva per farne un relitto (D37)
    CHECK(visto);
    CHECK(imm == 1);
    CHECK(rel == 0);      // con la regola resta immobilizzato, intero
    CHECK(h != 0);
    CHECK(h != h0);
    // una FAB-500 accanto: relitto, con la regola o senza
    Colonne col(DATI, fulda(), 1986);
    col.calibro_leggero(0.04);
    col.aggiorna(600.0);
    int k = -1;
    for (std::size_t i = 0; i < col.mezzi().size() && k < 0; ++i)
        if (col.mezzi()[i].ruolo == "carro") k = static_cast<int>(i);
    ScoppioSchegge s;
    s.x = col.istanze()[static_cast<std::size_t>(k)].x + 3.0, s.y = col.istanze()[static_cast<std::size_t>(k)].y, s.z = col.istanze()[static_cast<std::size_t>(k)].z + 0.5;
    s.testata = Testata::di(fab);
    col.colpo(s, classi, {}, sagome());
    CHECK(col.mezzi()[static_cast<std::size_t>(k)].distrutto);
    CHECK(col.immobilizzati() == 0);
}

TEST_CASE("nato B10: l'illuminatore dell'HAWK fra due echi vicine può agganciare quella sbagliata, e il missile va su quella") {
    const auto corsa = [](double p_sbaglio, int* presa, int* lanciati, int* su_altro, int* colpiti_altro) {
        DifesaAerea d(DATI, DATI + "/scenari/slice_fulda.toml", fulda());
        d.eco_sbagliata(400.0, p_sbaglio);
        Ambito amb;
        amb.terreno = &fulda();
        d.balistica(amb);
        const FirmaRadar firma = FirmaRadar::costante(5.0);
        double bx = 0.0, by = 0.0;
        fulda().metri(50.18, 10.10, bx, by);
        *presa = *lanciati = *su_altro = *colpiti_altro = 0;
        for (int i = 0; i < 60 * 150; ++i) {
            const double t = i * DT;
            // il Prizrak e un altro aereo a 150 m, insieme verso la batteria da 35 km a nord-ovest, a 3000 m
            BersaglioRadar p, q;
            p.id = 1, p.x = bx - 25000.0 + 140.0 * t, p.y = by + 25000.0 - 140.0 * t, p.z = 3000.0, p.vx = 140.0, p.vy = -140.0;
            p.avanti = {0.7071, -0.7071, 0.0}, p.destra = {-0.7071, -0.7071, 0.0};
            q = p;
            q.id = 1234, q.x += 100.0, q.y += 100.0, q.z += 50.0;
            q.firma = &firma;
            const std::vector<BersaglioRadar> tutti{p, q};
            d.passo(t, DT, p, firma, 135.0, 0.0, &tutti);
            if (d.eco_presa() != 0) *presa = d.eco_presa();
            for (const auto& m : d.missili()) *su_altro = std::max(*su_altro, m.bersaglio);
            for (const auto& e : d.eventi()) *colpiti_altro += e.tipo == TipoEvento::colpito_altro;
            d.consuma_eventi();
        }
        *lanciati = d.missili_lanciati();
    };
    int presa = 0, lanciati = 0, su_altro = 0, colpiti = 0;
    corsa(1.0, &presa, &lanciati, &su_altro, &colpiti);
    MESSAGE("due echi a 150 m, p = 1: l'HPI ha preso l'eco " << presa << "; lanciati " << lanciati << ", guidati sull'altro " << su_altro << ", scoppiati vicino all'altro " << colpiti);
    CHECK(presa == 1234);
    CHECK(lanciati >= 1);
    CHECK(su_altro == 1234);
    CHECK(colpiti >= 1);
    corsa(0.0, &presa, &lanciati, &su_altro, &colpiti);
    CHECK(presa == 0);
    CHECK(su_altro == 0);
    CHECK(colpiti == 0);
    CHECK(lanciati >= 1);   // come alla 0.81: sul Prizrak
}
