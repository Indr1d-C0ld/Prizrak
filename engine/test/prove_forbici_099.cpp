#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

#include "caccia.hpp"
#include "colonne.hpp"
#include "doctest.h"
#include "nato.hpp"
#include "nato_prova.hpp"
#include "nucleo/terreno.hpp"
#include "patto.hpp"
#include "pilota_prova.hpp"
#include "qualita.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "traffico_aereo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 99 (regola forbici_099; docs/09 D78; dossier 38 §1 punto 2): la qualità del Patto sposta anche tre valori che erano uno solo, un punto
// per livello dentro una forbice con fonte: la soglia del fuoco a vista (E10), il risponditore guasto delle ondate (E11), la cadenza della guida
// da terra (P8). Le prove: il file e i suoi controlli; «di linea» identico bit per bit (la soglia, la catena, il volo); ai quattro livelli, stesso
// seme, il fuoco a vista e la guida da terra si ordinano come atteso e portate, cinematica e regole non cambiano; il nastro.
namespace {
const std::string DATI_F = PRIZRAK_DATI;
constexpr double DT_F = 1.0 / 60.0;
using Q = Qualita;
constexpr std::array<Q, 4> LIVELLI_F{Q::in_addestramento, Q::di_linea, Q::esperto, Q::scelto};

const Terreno& terreno_f() {
    static const Terreno t = Terreno::carica(DATI_F + "/terreno/fulda");
    return t;
}
ComandiBanco invio_f() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
Protezione fuori_f(LivelloNato l, bool notte = false) {
    Protezione p;
    p.livello = l, p.corridoio = false, p.notte = notte;
    return p;
}
// Una scena su quel foglio col teatro già in guerra aperta, all'ora del teatro data, ferma al briefing (come in prove_avversario_098.cpp)
std::unique_ptr<ScenaMissione> in_guerra_f(const std::string& foglio, double ora_h, bool forbici = true) {
    auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/" + foglio + ".toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.forbici_099 = forbici;
    m->opzioni_gioco().regole.fronte_101 = false;   // 0.101: la prova è del cielo di guerra della 0.99 (prove_fronte_101.cpp per quello di oggi)
    StatoTeatro st;
    st.sortite = 1, st.ora_h = ora_h, st.guerra_aperta = true;
    m->imposta_stato(st);
    m->ricarica();
    return m;
}
}  // namespace

TEST_CASE("forbici 0.99: il file. I punti dentro le forbici con fonte, «di linea» il valore di oggi, la soglia di linea è l'identità bit per bit") {
    const DatiQualita d = DatiQualita::carica(DATI_F + "/scenari/qualita.toml");
    // le forbici del dossier 38 e i punti PROPOSTA DI GIOCO
    CHECK(d.fuoco_vista_forbice[0] == 0.7);
    CHECK(d.fuoco_vista_forbice[1] == 1.4);
    CHECK(d.fuoco_vista_forbice[1] / d.fuoco_vista_forbice[0] == doctest::Approx(2.0));   // il rapporto 2 della fonte
    CHECK(d.fuoco_vista == std::array<double, 4>{1.4, 1.0, 0.85, 0.7});
    CHECK(d.fuoco_vista_tetto == 0.9);
    CHECK(d.risponditore_forbice == std::array<double, 2>{0.05, 0.12});
    CHECK(d.p_risponditore[0] == 0.12);
    for (std::size_t i = 1; i < 4; ++i) CHECK(d.p_risponditore[i] < 0.0);   // il valore di avversario_098.toml
    CHECK(d.gci_forbice == std::array<double, 2>{10.0, 60.0});
    CHECK(d.gci_s == std::array<double, 4>{60.0, 30.0, 20.0, 10.0});
    // di linea: la parte è quella di sempre
    const QualitaParte linea = d.parte(Q::di_linea), oggi;
    CHECK(linea.fuoco_vista.di_linea);
    CHECK(linea.p_risponditore == oggi.p_risponditore);
    CHECK(linea.gci_s == oggi.gci_s);
    // la soglia: di linea l'identità bit per bit su valori qualsiasi; agli altri livelli l'ordine, dentro [0, 1] e dentro il rapporto 2
    std::vector<double> pp{0.0, 0x1.0p-53, 1e-300, 0.05, 0.1, 0.15, 0.2, 0.25, 0.4, 0.5, 0.64, 0.7, 0.9, 0.95, 1.0};
    for (int k = 0; k < 500; ++k) pp.push_back(uniforme_nato(1986, 0x99, static_cast<std::uint64_t>(k)));
    for (const double p : pp) {
        CAPTURE(p);
        CHECK(std::bit_cast<std::uint64_t>(linea.fuoco_vista.soglia(p)) == std::bit_cast<std::uint64_t>(p));
        CHECK(std::bit_cast<std::uint64_t>(oggi.fuoco_vista.soglia(p)) == std::bit_cast<std::uint64_t>(p));
        const double a = d.parte(Q::in_addestramento).fuoco_vista.soglia(p), e = d.parte(Q::esperto).fuoco_vista.soglia(p), s = d.parte(Q::scelto).fuoco_vista.soglia(p);
        CHECK(s <= e);
        CHECK(e <= p);
        CHECK(p <= a);
        CHECK(s >= 0.0);
        CHECK(a <= std::max(p, 0.9));   // il tetto: la soglia alzata non passa 0,9, e non abbassa chi sta già sopra
        CHECK(a <= p * 1.4 + 1e-15);
        CHECK(s >= p * 0.7 - 1e-15);
    }
    // le 7 armi a vista del Patto: giorno e notte, il punto per livello (esempio del dossier: Strela-2M di giorno 0,7 / 0,5 / 0,425 / 0,35)
    const ArmiNato armi(DATI_F, np::suolo(), 1986, LivelloNato::guerra, nullptr, nullptr, nullptr, "patto_fulda.toml");
    int a_vista = 0;
    for (const DatiSistema& s : armi.dati().sistemi) {
        if (s.p_fuoco_giorno < 0.0) continue;
        ++a_vista;
        for (const double p : {s.p_fuoco_giorno, s.p_fuoco_notte}) {
            CHECK(d.parte(Q::in_addestramento).fuoco_vista.soglia(p) == doctest::Approx(p * 1.4));   // nessuna arma sopra 0,9 / 1,4
            CHECK(d.parte(Q::scelto).fuoco_vista.soglia(p) == doctest::Approx(p * 0.7));
        }
    }
    CHECK(a_vista == 7);
    const DatiSistema* strela = armi.dati().sistema("strela2m");
    REQUIRE(strela);
    CHECK(d.parte(Q::in_addestramento).fuoco_vista.soglia(strela->p_fuoco_giorno) == doctest::Approx(0.7));
    CHECK(d.parte(Q::esperto).fuoco_vista.soglia(strela->p_fuoco_giorno) == doctest::Approx(0.425));
    CHECK(d.parte(Q::scelto).fuoco_vista.soglia(strela->p_fuoco_giorno) == doctest::Approx(0.35));
    // i controlli del file: un punto fuori dalla forbice, «di linea» diverso da oggi, il risponditore di linea scritto qui, non si caricano
    const auto f = std::filesystem::temp_directory_path() / "prizrak_forbici_sbagliate.toml";
    for (const char* testo : {"[fuoco_vista]\nin_addestramento = 1.6\n", "[fuoco_vista]\ndi_linea = 0.9\n", "[fuoco_vista]\nforbice = [0.7, 1.4]\nscelto = 0.5\n",
                              "[risponditore_guasto]\nin_addestramento = 0.2\n", "[risponditore_guasto]\ndi_linea = 0.05\n", "[risponditore_guasto]\nesperto = 0.01\n",
                              "[gci_patto]\nscelto = 5.0\n", "[gci_patto]\ndi_linea = 20.0\n", "[gci_patto]\nforbice = [60.0, 10.0]\n"}) {
        CAPTURE(testo);
        std::ofstream(f) << testo;
        CHECK_THROWS(DatiQualita::carica(f.string()));
    }
    std::filesystem::remove(f);
}

TEST_CASE("forbici 0.99: la catena del Patto, stesso seme ai quattro livelli. Chi spara a un livello spara anche ai livelli meno addestrati; dove è chiuso resta chiuso") {
    const DatiQualita d = DatiQualita::carica(DATI_F + "/scenari/qualita.toml");
    DatiSistema s;
    s.categoria = CategoriaNato::shorad, s.p_fuoco_giorno = 0.5, s.p_fuoco_notte = 0.15;   // la Strela-2M di patto_fulda.toml
    PezzoNato pz;
    pz.nome = "Strela-2M", pz.nazione = "urss";
    struct Caso {
        LivelloNato l;
        bool notte;
    };
    for (const Caso c : {Caso{LivelloNato::guerra, false}, Caso{LivelloNato::guerra, true}, Caso{LivelloNato::allerta, false}}) {
        CAPTURE(static_cast<int>(c.l));
        CAPTURE(c.notte);
        std::array<int, 4> si{};
        int senza = 0;
        const int N = 400;
        for (int seme = 0; seme < N; ++seme) {
            std::array<bool, 4> spara{};
            bool spara_senza = false;
            std::string testo_linea, testo_senza;
            for (std::size_t i = 0; i < 5; ++i) {
                CatenaPatto cat;
                cat.imposta(DatiCatena{}, 9900 + static_cast<std::uint64_t>(seme));
                if (i < 4) cat.qualita(d.parte(LIVELLI_F[i]).ritardi), cat.fuoco_vista(d.parte(LIVELLI_F[i]).fuoco_vista);
                cat.passo(10.0, fuori_f(c.l, c.notte), {});
                const Permesso r = cat.permesso(0, pz, s, 10.0);
                // una decisione per incontro: dentro lo stesso incontro non cambia
                CHECK(cat.permesso(0, pz, s, 30.0).si == r.si);
                (i < 4 ? spara[i] : spara_senza) = r.si;
                if (i == 1) testo_linea = cat.fatti().back().testo;
                if (i == 4) testo_senza = cat.fatti().back().testo;
            }
            // di linea è la catena senza qualità, decisione e fatto
            CHECK(spara[1] == spara_senza);
            CHECK(testo_linea == testo_senza);
            // annidati: stesso numero estratto, soglie in ordine
            if (spara[3]) CHECK(spara[2]);
            if (spara[2]) CHECK(spara[1]);
            if (spara[1]) CHECK(spara[0]);
            for (std::size_t i = 0; i < 4; ++i) si[i] += spara[i];
            senza += spara_senza;
        }
        MESSAGE("fuoco a vista su " << N << " incontri (livello " << static_cast<int>(c.l) << (c.notte ? ", notte" : ", giorno") << "): " << si[0] << " / " << si[1] << " / " << si[2] << " / "
                                    << si[3]);
        CHECK(si[1] == senza);
        CHECK(si[3] < si[1]);
        CHECK(si[1] < si[0]);
        CHECK(si[3] > 0);
        // le frequenze dentro le forbici: in addestramento circa 1,4 p, scelto circa 0,7 p (a 400 incontri, largo)
        const double p = (c.notte ? 0.15 : 0.5) / (c.l == LivelloNato::guerra ? 1.0 : DatiCatena{}.divisore_crisi);
        CHECK(static_cast<double>(si[0]) / N == doctest::Approx(p * 1.4).epsilon(0.35));
        CHECK(static_cast<double>(si[3]) / N == doctest::Approx(p * 0.7).epsilon(0.35));
    }
    // dove il fuoco a vista è chiuso, è chiuso a ogni livello: in pace, dentro il piano, con la risposta Parol' giusta. Anche con p = 1
    DatiSistema certo = s;
    certo.p_fuoco_giorno = certo.p_fuoco_notte = 1.0;
    for (const Q q : LIVELLI_F) {
        CAPTURE(chiave_qualita(q));
        CatenaPatto cat;
        cat.imposta(DatiCatena{}, 7);
        cat.fuoco_vista(d.parte(q).fuoco_vista);
        cat.passo(1.0, fuori_f(LivelloNato::pace), {});
        CHECK_FALSE(cat.permesso(0, pz, certo, 1.0).si);
        Protezione dentro;
        dentro.livello = LivelloNato::guerra;
        cat.passo(2.0, dentro, {});
        CHECK_FALSE(cat.permesso(0, pz, certo, 2.0).si);
        Protezione parol = fuori_f(LivelloNato::guerra);
        parol.iff_parol = true;
        PezzoNato con_iff;
        con_iff.nome = pz.nome, con_iff.nazione = pz.nazione, con_iff.iff = "parol";
        cat.passo(3.0, parol, {});
        CHECK_FALSE(cat.permesso(1, con_iff, certo, 3.0).si);
        // fuori dal piano, in guerra, con p = 1: di linea e in addestramento spara sempre (il tetto non abbassa chi sta già sopra); esperto e
        // scelto decide il numero estratto (p × 0,85, p × 0,7)
        cat.passo(4.0, fuori_f(LivelloNato::guerra), {});
        if (q == Q::di_linea || q == Q::in_addestramento) CHECK(cat.permesso(2, pz, certo, 4.0).si);
    }
    // un'arma che non è a vista (p < 0) resta della catena: la soglia non la tocca
    CHECK(d.parte(Q::in_addestramento).fuoco_vista.soglia(-1.0) < 0.0);
}

TEST_CASE("forbici 0.99: la guida da terra del Patto ai quattro livelli. Parla ogni 60 / 30 / 20 / 10 s; i caccia volano lo stesso volo, bit per bit") {
    const DatiQualita d = DatiQualita::carica(DATI_F + "/scenari/qualita.toml");
    CalendarioAereo c = CalendarioAereo::carica(DATI_F + "/traffico_aereo/rete.toml", terreno_f());
    c.genera(290, 1986, 0.0, 0.0, {}, 0.0);
    // un intruso veloce e alto dentro la RDT, verso est (come in prove_militari.cpp): lo zveno si alza ed è guidato da terra
    double x0 = 0, y0 = 0;
    terreno_f().metri(51.0, 11.2, x0, y0);
    const double vx = 250.0, vy = 0.0, z = 8000.0;
    std::array<std::vector<double>, 4> parla;
    std::array<std::vector<std::array<double, 4>>, 4> caccia;   // posizione e prua dei caccia, ogni secondo
    FirmaRadar firma = FirmaRadar::costante(5.0);
    for (std::size_t i = 0; i < 4; ++i) {
        ReazioneAerea r = ReazioneAerea::carica(DATI_F + "/traffico_aereo/militari.toml", DATI_F + "/radar", terreno_f(), c, 1986);
        const QualitaParte p = d.parte(LIVELLI_F[i]);
        r.qualita(ForbiceQualita{}, ForbiceQualita{});   // i ritardi di linea a ogni livello: qui si guarda solo la guida da terra
        r.gci_patto(p.gci_s);
        CHECK(r.gci_patto_s() == d.gci_s[i]);
        double x = x0, y = y0, t = 0.0;
        for (int n = 0; n < 60 * 900; ++n) {
            x += vx * DT_F, y += vy * DT_F, t += DT_F;
            BersaglioRadar b;
            b.id = 1, b.x = x, b.y = y, b.z = z, b.vx = vx, b.vy = vy, b.firma = &firma;
            if (n % 60 == 0) r.sospetti(t, {}, {{7, 1, x, y, z, vx, vy, -300.0, true}}, false);
            r.passo(t, DT_F, {b}, firma, 30000.0, false, false);
            r.fatti().clear();
            for (const FraseCaccia& f : r.frasi())
                if (f.canale == "GCI_PATTO" && f.testo.find("ROTTA") != std::string::npos) parla[i].push_back(t);
            r.frasi().clear();
            if (n % 60 == 0)
                for (const auto& k : r.caccia())
                    if (k->patto) caccia[i].push_back({k->x, k->y, k->z, k->prua});
        }
    }
    MESSAGE("vettori della guida da terra in 15 minuti: " << parla[0].size() << " / " << parla[1].size() << " / " << parla[2].size() << " / " << parla[3].size());
    REQUIRE(parla[1].size() >= 3u);
    CHECK(parla[0].size() < parla[1].size());
    CHECK(parla[1].size() < parla[2].size());
    CHECK(parla[2].size() < parla[3].size());
    for (std::size_t i = 0; i < 4; ++i)
        for (std::size_t k = 1; k < parla[i].size(); ++k) CHECK(parla[i][k] - parla[i][k - 1] >= d.gci_s[i] - 1e-9);
    // la guida del caccia è sulla traccia a ogni passo: la cadenza delle frasi non la tocca
    REQUIRE(!caccia[1].empty());
    for (std::size_t i = 0; i < 4; ++i) {
        REQUIRE(caccia[i].size() == caccia[1].size());
        for (std::size_t k = 0; k < caccia[1].size(); ++k)
            for (std::size_t j = 0; j < 4; ++j) CHECK(std::bit_cast<std::uint64_t>(caccia[i][k][j]) == std::bit_cast<std::uint64_t>(caccia[1][k][j]));
    }
}

namespace {
// Come in prove_patto_colonne_0842.cpp: in guerra, passaggi avanti e indietro sopra la testa della colonna della 79ª, a 500 m sul terreno, fuori
// dal piano; ogni passaggio è un incontro nuovo per le armi a vista della colonna. Senza danni (si contano le decisioni). Qui con la qualità del
// Patto data: le decisioni (istante, sì o no) e la traccia del Prizrak, un punto al secondo
struct Colonna099 {
    struct Decisione {
        double t;
        bool spara;
    };
    std::vector<Decisione> decisioni;
    std::vector<std::array<double, 3>> prizrak;
    int passaggi = 0;
    bool schiantato = false;
};
Colonna099 sopra_la_colonna_099(Q patto, int quanti_passaggi) {
    Colonna099 r;
    auto vp = std::make_unique<VoloProva>(DATI_F);
    VoloProva& v = *vp;
    RegoleVolo reg = v.regole();
    reg.danni = 2, reg.guasti_avionica = false;
    v.imposta_regole(reg);
    v.guerra_aperta(true);
    v.qualita(Q::di_linea, patto);
    v.imposta_ora(11.0 * 3600.0);
    v.imposta_partenza(50.93, 11.44, 900.0, 90.0);
    v.imposta_sole(290, 11.0, 50.93, 11.44);
    v.prova_esercitazione(0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT_F);
    v.passo({}, DT_F);
    v.imposta_corridoi({}, 5.0);   // la finestra della sortita è scaduta: fuori dal piano
    REQUIRE(v.colonne());
    int primo = -1;
    for (const auto& c : v.colonne()->colonne())
        if (c.nome.find("79") != std::string::npos && c.fazione == "patto") primo = c.primo;
    REQUIRE(primo >= 0);
    bool verso_la_colonna = true;
    int oltre_da = 0;
    double prua_oltre = 0.0;
    constexpr double G = 3.14159265358979323846 / 180.0;
    for (int n = 0; n < 60 * 60 * 30 && r.passaggi < quanti_passaggi && !v.schiantato(); ++n) {
        const Istanza& testa = v.colonne()->istanze()[static_cast<std::size_t>(primo)];
        const auto& s = v.aereo().stato();
        const double d = std::hypot(testa.x - s.x, testa.y - s.y);
        if (verso_la_colonna && d < 400.0) verso_la_colonna = false, oltre_da = n, prua_oltre = v.aereo().prua(), ++r.passaggi;
        if (!verso_la_colonna && n - oltre_da > 60 * 45) verso_la_colonna = true;
        const double prua = verso_la_colonna ? std::atan2(testa.x - s.x, testa.y - s.y) / G : prua_oltre;
        ComandiBanco q;
        q.volo.cloche_analogica = true;
        q.volo.cloche_x = std::clamp((std::clamp(std::remainder(prua - v.aereo().prua(), 360.0) * 2.0, -50.0, 50.0) - v.aereo().rollio()) / 60.0, -0.5, 0.5);
        double suolo = v.terreno().quota(s.x, s.y);
        for (const double avanti_m : {1000.0, 2000.0, 3000.0}) suolo = std::max(suolo, v.terreno().quota(s.x + std::sin(v.aereo().prua() * G) * avanti_m, s.y + std::cos(v.aereo().prua() * G) * avanti_m));
        const double quota = suolo + 500.0;
        const double nz = std::clamp(1.0 / std::cos(std::clamp(v.aereo().rollio(), -60.0, 60.0) * G) + 0.004 * (quota - s.z) - 0.05 * v.aereo().velocita_verticale(), -1.0, 4.0);
        q.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        q.volo.manetta_analogica = true;
        q.volo.manetta = std::clamp(0.5 + (220.0 - v.aereo().velocita()) * 0.03, 0.0, 1.0);
        v.passo(q, DT_F);
        if (n % 60 == 0) r.prizrak.push_back({s.x, s.y, s.z});
    }
    r.schiantato = v.schiantato();
    for (const auto& f : v.fatti_nato()) {
        if (f.second.find("Colonna della 79") == std::string::npos || f.second.find("lo vede") == std::string::npos) continue;
        r.decisioni.push_back({f.first, f.second.find("apre il fuoco") != std::string::npos && f.second.find("non apre il fuoco") == std::string::npos});
    }
    if (v.patto()) CHECK(v.patto()->catena().fuoco_vista().di_linea == (patto == Q::di_linea));
    return r;
}
}  // namespace

TEST_CASE("forbici 0.99: nel volo, in guerra sopra la colonna, ai quattro livelli del Patto. Le decisioni a vista si ordinano; il volo e le regole non cambiano") {
    std::array<Colonna099, 4> c;
    for (std::size_t i = 0; i < 4; ++i) c[i] = sopra_la_colonna_099(LIVELLI_F[i], 6);
    std::array<int, 4> fuoco{};
    for (std::size_t i = 0; i < 4; ++i) {
        CAPTURE(chiave_qualita(LIVELLI_F[i]));
        REQUIRE_FALSE(c[i].schiantato);
        CHECK(c[i].passaggi == 6);
        for (const auto& x : c[i].decisioni) fuoco[i] += x.spara;
    }
    MESSAGE("sopra la colonna della 79ª, in guerra, 6 passaggi: decisioni " << c[0].decisioni.size() << " / " << c[1].decisioni.size() << " / " << c[2].decisioni.size() << " / "
                                                                             << c[3].decisioni.size() << "; col fuoco " << fuoco[0] << " / " << fuoco[1] << " / " << fuoco[2] << " / " << fuoco[3]);
    // lo stesso volo: senza danni il Prizrak vola uguale a ogni livello, e le armi incontrano lo stesso aereo agli stessi istanti
    for (std::size_t i = 0; i < 4; ++i) {
        REQUIRE(c[i].prizrak.size() == c[1].prizrak.size());
        for (std::size_t k = 0; k < c[1].prizrak.size(); ++k)
            for (std::size_t j = 0; j < 3; ++j) CHECK(std::bit_cast<std::uint64_t>(c[i].prizrak[k][j]) == std::bit_cast<std::uint64_t>(c[1].prizrak[k][j]));
        // le stesse decisioni agli stessi istanti (portata, vista e regola sono le stesse): cambia soltanto il sì o il no
        REQUIRE(c[i].decisioni.size() == c[1].decisioni.size());
        for (std::size_t k = 0; k < c[1].decisioni.size(); ++k) CHECK(std::bit_cast<std::uint64_t>(c[i].decisioni[k].t) == std::bit_cast<std::uint64_t>(c[1].decisioni[k].t));
    }
    REQUIRE(c[1].decisioni.size() >= 6u);
    // annidate: chi apre il fuoco a un livello lo apre anche a ogni livello meno addestrato (lo stesso numero estratto, soglie in ordine)
    for (std::size_t k = 0; k < c[1].decisioni.size(); ++k) {
        if (c[3].decisioni[k].spara) CHECK(c[2].decisioni[k].spara);
        if (c[2].decisioni[k].spara) CHECK(c[1].decisioni[k].spara);
        if (c[1].decisioni[k].spara) CHECK(c[0].decisioni[k].spara);
    }
    CHECK(fuoco[0] >= fuoco[1]);
    CHECK(fuoco[1] >= fuoco[2]);
    CHECK(fuoco[2] >= fuoco[3]);
    CHECK(fuoco[0] > fuoco[3]);
}

TEST_CASE("forbici 0.99: nel volo, il fuoco amico al rientro ai quattro livelli del Patto: il risponditore guasto, le soglie nei moduli, il Prizrak uguale") {
    // come in prove_avversario_098.cpp: alle 5:35 la prima ondata rientra fuori dal corridoio col risponditore muto (imposto a tutti), e le difese
    // amiche la guardano con la catena di sempre. Stesso seme, stesso volo; cambia la qualità del Patto
    const DatiQualita d = DatiQualita::carica(DATI_F + "/scenari/qualita.toml");
    std::array<int, 4> amici{};
    std::array<double, 4> soglia_risponditore{};
    std::array<std::vector<std::array<double, 3>>, 4> prizrak;
    for (std::size_t i = 0; i < 4; ++i) {
        auto m = in_guerra_f("porta_aperta", 5.0 + 35.0 / 60.0);
        m->passo(invio_f(), DT_F);
        REQUIRE(m->fase() == ScenaMissione::Fase::volo);
        m->volo().qualita(Q::di_linea, LIVELLI_F[i]);
        PilotaProva pilota;
        for (int n = 0; n < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++n) {
            m->passo(pilota.comandi(m->volo(), m->missione()), DT_F);
            if (n == 30 && m->volo().calendario_cielo())
                for (const auto& q : m->volo().calendario_cielo()->voli())
                    if (q.missione == "ONDATA_1") m->volo().prova_rientro_098(q.nominativo);
            if (n % 60 == 0) prizrak[i].push_back({m->volo().aereo().stato().x, m->volo().aereo().stato().y, m->volo().aereo().stato().z});
        }
        amici[i] = m->volo().fuoco_amico_098();
        soglia_risponditore[i] = m->volo().p_risponditore_guasto_099();
        REQUIRE(m->volo().patto());
        CHECK(m->volo().patto()->catena().fuoco_vista().di_linea == (LIVELLI_F[i] == Q::di_linea));
        REQUIRE(m->volo().patto_contro_nato());   // le difese che guardano gli amici che rientrano
        CHECK(m->volo().patto_contro_nato()->catena().fuoco_vista().di_linea == (LIVELLI_F[i] == Q::di_linea));
        CHECK(m->volo().patto_contro_nato()->catena().fuoco_vista().fattore == d.fuoco_vista[i]);
        if (m->volo().reazione()) CHECK(m->volo().reazione()->gci_patto_s() == d.gci_s[i]);
    }
    MESSAGE("amici colpiti al rientro: " << amici[0] << " / " << amici[1] << " / " << amici[2] << " / " << amici[3] << " (anche i ritardi della 0.92 cambiano col livello)");
    // il risponditore guasto: 0,12 in addestramento, il valore del file (0,05) agli altri
    CHECK(soglia_risponditore[0] == 0.12);
    for (std::size_t i = 1; i < 4; ++i) CHECK(soglia_risponditore[i] == 0.05);
    CHECK(amici[1] >= 1);
    // il Prizrak vola lo stesso volo: le difese guardano gli amici, non lui
    for (std::size_t i = 0; i < 4; ++i) {
        REQUIRE(prizrak[i].size() == prizrak[1].size());
        for (std::size_t k = 0; k < prizrak[1].size(); ++k)
            for (std::size_t j = 0; j < 3; ++j) CHECK(std::bit_cast<std::uint64_t>(prizrak[i][k][j]) == std::bit_cast<std::uint64_t>(prizrak[1][k][j]));
    }
}

TEST_CASE("forbici 0.99: a regola spenta i valori di oggi a ogni livello del Patto; «Porta aperta» con l'impronta di oggi; i nastri di prima a regola spenta") {
    // a regola spenta, il Patto in addestramento ha i ritardi della 0.92 e le tre forbici di oggi
    {
        auto m = in_guerra_f("porta_aperta", 5.0 + 35.0 / 60.0, false);
        m->passo(invio_f(), DT_F);
        m->volo().qualita(Q::di_linea, Q::in_addestramento);
        PilotaProva pilota;
        for (int n = 0; n < 60 * 120 && m->fase() == ScenaMissione::Fase::volo; ++n) m->passo(pilota.comandi(m->volo(), m->missione()), DT_F);
        CHECK(m->volo().p_risponditore_guasto_099() == 0.05);
        REQUIRE(m->volo().patto());
        CHECK(m->volo().patto()->catena().fuoco_vista().di_linea);
        if (m->volo().reazione()) CHECK(m->volo().reazione()->gci_patto_s() == 30.0);
    }
    // «Porta aperta» del pilota di prova: il Patto di linea, regola accesa; l'impronta di oggi, i passi, l'esito e il voto
    ScenaMissione m(DATI_F, DATI_F + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m.opzioni_gioco().regole);
    // 0.102.1: questa prova rigioca il suo nastro come versioni di prima, che spengono la regola portata_01012 (la portata strumentale dei radar e il
    // secondario entro la portata): vola sul motore della 0.102.0, con quella regola spenta. A regole accese l'impronta di oggi su «Porta aperta» è
    // 6A78DFAAD2A08B30 (prove_controllore_01021.cpp); a regola spenta resta quella di prima
    m.opzioni_gioco().regole.portata_01012 = false;
    CHECK(m.opzioni_gioco().regole.forbici_099);
    m.passo(invio_f(), DT_F);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_F);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    CHECK(m.passi() == 28776u);
    CHECK(m.impronta() == 0xE85ECF44DFB52EC6ull);   // dalla 0.98.2; invariata alla 0.99.0
    CHECK(m.missione().esito() == EsitoMissione::parziale);
    CHECK(m.missione().voto() == 3);
    if (const char* q = std::getenv("PRIZRAK_NASTRO_099")) m.registro().salva(q);
    // il nastro: della 0.99.0 a regola accesa, della 0.98.2 a regola spenta; fedele in tutti e due
    const RegistroComandi nastro = RegistroComandi::da_byte(m.registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);   // 0.100: la versione di oggi (era "0.99.0")
    for (const char* versione : {"0.99.0", "0.98.2"}) {
        CAPTURE(versione);
        RegistroComandi n = nastro;
        n.testa.versione = versione;
        ScenaReplay r(DATI_F, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.forbici_099 == (std::string(versione) == "0.99.0"));
    }
}
