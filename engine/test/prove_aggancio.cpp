#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <numbers>
#include <string>
#include <string_view>
#include <tuple>
#include <utility>
#include <vector>

#include "aggancio.hpp"
#include "avvisi_hud.hpp"
#include "carico.hpp"
#include "difesa.hpp"
#include "doctest.h"
#include "replay.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Aggancio e puntamento (nodo 76, regola aggancio_076): la catena d'aggancio e i suoi passaggi, il cursore e l'aggancio dall'HUD con la
// torretta fuori e dentro, lo sgancio armato delle bombe libere e frenate nel consenso, col vento misurato da Doppler e inerziale, la serie,
// lo sportello in AUTO, il nastro coi bit nuovi; e la KAB-500L e il carico di prima con la regola spenta.
namespace {
const std::string DATI = PRIZRAK_DATI;
constexpr double DT = 1.0 / 60.0;
constexpr double G = std::numbers::pi / 180.0;

int elemento(const DifesaAerea& d, const std::string& nome) {
    for (std::size_t k = 0; k < d.elementi().size(); ++k)
        if (d.elementi()[k].nome == nome) return static_cast<int>(k);
    return -1;
}
bool nel_registro(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}
CaricoBaia baia(const char* arma, int quante) {
    CaricoBaia b;
    b.arma = arma, b.quante = quante;
    return b;
}
// a ovest dell'HPI della sezione A, a quella distanza e quota sul terreno, prua est (come la prova della KAB-500L di prove_armi_scena.cpp)
void davanti_all_hpi(VoloProva& v, double a_ovest_m, double quota_m) {
    const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - a_ovest_m) / (111320.0 * std::cos(50.18 * G));
    v.imposta_partenza(lat, lon, quota_m, 90.0);
}
const Istanza& hpi(const VoloProva& v) {
    return v.difesa()->istanze()[v.difesa()->elementi()[static_cast<std::size_t>(elemento(*v.difesa(), "HPI della sezione A"))].istanza];
}
// SAU in quota, torretta fuori, stabilizzata sull'HPI
void torretta_sull_hpi(VoloProva& v) {
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v.passo(c, DT);
    const Istanza& h = hpi(v);
    v.punta_torretta_su(h.x, h.y, h.z);
    c = {};
    for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, DT);
}
// Sgancia quando l'HUD dà ПР; poi lascia cadere tutto. Restituisce la distanza dell'impatto più vicino all'HPI (−1 se niente è partito).
// Come un pilota, tiene la marca sulla linea del designato con la pedaliera (prua est: la marca a nord vuol dire a sinistra)
double sgancia_al_consenso(VoloProva& v, int passi_max = 60 * 40) {
    ComandiBanco c;
    bool partita = false;
    for (int i = 0; i < passi_max && !partita; ++i) {
        c = {};
        if (v.impatto_previsto() && v.designato().valido) {
            c.volo.pedaliera_analogica = true;
            c.volo.pedaliera = std::clamp(0.02 * ((*v.impatto_previsto())[1] - v.designato().y), -0.3, 0.3);
        }
        c.sgancio = v.lancio_consentito();
        v.passo(c, DT);
        partita = !v.bombe().empty();
    }
    if (!partita) return -1.0;
    c = {};
    for (int i = 0; i < 60 * 60 && !v.bombe().empty(); ++i) v.passo(c, DT);
    const Istanza& h = hpi(v);
    double meglio = 1e9;
    for (const auto& p : v.impatti()) meglio = std::min(meglio, std::hypot(p[0] - h.x, p[1] - h.y));
    return meglio;
}
StatoMeteo con_vento(double m_s, double da_gradi) {
    StatoMeteo m;
    m.regime = "prova";
    m.vento_m_s = m_s;
    m.vento_da_gradi = da_gradi;
    m.getto_m_s = m_s;   // niente getto: vento quasi uguale in quota
    return m;
}
}  // namespace

TEST_CASE("aggancio: la torretta letta dalla catena, nei suoi stati, senza toccarla") {
    LetturaTorretta l;
    CHECK(traccia_torretta(l).stato == StatoTraccia::perso);   // dentro
    l.fuori = true;
    CHECK(traccia_torretta(l).stato == StatoTraccia::cerca);   // libera
    l.asservita = true, l.errore_m = 120.0;
    CHECK(traccia_torretta(l).stato == StatoTraccia::cerca);
    CHECK(traccia_torretta(l).errore_m == 120.0);
    l.punto = true;
    Traccia t = traccia_torretta(l);
    CHECK(t.stato == StatoTraccia::agganciato);
    CHECK(t.distanza == Distanza::stimata);
    CHECK(t.qualita == doctest::Approx(0.7));
    l.su_oggetto = true, l.laser = true;
    t = traccia_torretta(l);
    CHECK(t.distanza == Distanza::misurata);
    CHECK(t.qualita == doctest::Approx(1.0));
    CHECK(t.oggetto);
    l.memoria_s = 4.0;
    t = traccia_torretta(l);
    CHECK(t.stato == StatoTraccia::memoria);
    CHECK(t.eta_s == 4.0);
    l.guasta = true;
    CHECK(traccia_torretta(l).stato == StatoTraccia::perso);
}

TEST_CASE("aggancio: i passaggi coerenti si fanno, gli altri no, con la loro causa") {
    // coerenti: dall'HUD alla torretta per un bersaglio di terra
    CHECK(passaggio(Sorgente::hud, Sorgente::torretta, Genere::terra).possibile);
    CHECK(passaggio(Sorgente::lista, Sorgente::torretta, Genere::terra).possibile);
    // non coerenti, limiti veri del dossier 33 §3.4: la torretta non va in aria, il radar e il casco non vanno a terra
    const PassaggioSensori a = passaggio(Sorgente::hud, Sorgente::torretta, Genere::aria);
    CHECK_FALSE(a.possibile);
    CHECK(a.motivo == "TORRETTA: NON VEDE IN ARIA");
    CHECK_FALSE(passaggio(Sorgente::casco, Sorgente::radar, Genere::terra).possibile);
    CHECK_FALSE(passaggio(Sorgente::torretta, Sorgente::radar, Genere::terra).possibile);
    // coerenti, ma il sensore arriva dopo: IRST e radar nel nodo 78 e 80
    const PassaggioSensori b = passaggio(Sorgente::hud, Sorgente::irst, Genere::aria);
    CHECK_FALSE(b.possibile);
    CHECK(b.motivo == "IRST: NON COLLEGATO");
    CHECK(genere_di(Sorgente::localizzatore, Genere::emettitore));
    CHECK_FALSE(genere_di(Sorgente::torretta, Genere::emettitore));
}

TEST_CASE("aggancio: la voce sotto il cursore è la più vicina entro 2°, e a pari angolo la più vicina all'aereo") {
    CursoreHud c;
    c.az = 1.0, c.el = -4.0;
    std::vector<VoceHud> v{{7, 3.5, -4.0, 5000.0, Genere::terra}, {8, 1.5, -4.5, 9000.0, Genere::terra}, {9, 1.5, -3.5, 6000.0, Genere::terra}};
    CHECK(voce_sotto_cursore(v, c) == 9);   // 8 e 9 a pari angolo: la più vicina
    c.az = 6.0;
    CHECK(voce_sotto_cursore(v, c) == -1);
    // il cursore resta nel campo dell'HUD
    ComandoBrandeggio k;
    k.vel_x = 100.0;
    c.muovi(k, 1.0);
    CHECK(c.az == CursoreHud::AZ_MAX);
    k = {};
    k.passo_y = -10.0;
    c.muovi(k, DT);
    CHECK(c.el == CursoreHud::EL_MIN_VETRO);   // 0.77.1: si ferma al bordo del vetro, dove stanno i rombi del ПРГ
    CHECK(CursoreHud::EL_MIN_VETRO == PRG_EL_MIN_DEG);
    c.muovi(k, DT, CursoreHud::EL_MIN);        // i nastri di prima: fino a −18°, sotto il vetro
    CHECK(c.el == CursoreHud::EL_MIN);
}

TEST_CASE("aggancio: il vento misurato da Doppler e inerziale sbaglia di poco, sempre uguale per sortita; senza Doppler non si sa") {
    VentoMisurato m;
    m.semina(1234);
    const std::array<double, 2> vero{6.0, -3.0}, aria{0.0, 250.0};
    for (int i = 0; i < 120; ++i) m.misura(vero, aria, true, true, 1.0);
    REQUIRE(m.noto());
    const double err = std::hypot(m.vento()[0] - vero[0], m.vento()[1] - vero[1]);
    CHECK(err > 0.0);
    // a 250 m/s: l'anemometro allo 0,5% fa 1,25 m/s, il Doppler allo 0,3% 0,75, deriva e prua 0,65 e 0,44 (STIMA)
    CHECK(err < 3.2);
    VentoMisurato n;
    n.semina(1234);
    for (int i = 0; i < 120; ++i) n.misura(vero, aria, true, true, 1.0);
    CHECK(n.vento() == m.vento());
    VentoMisurato o;
    o.semina(98765);
    for (int i = 0; i < 120; ++i) o.misura(vero, aria, true, true, 1.0);
    CHECK(o.vento() != m.vento());
    // senza l'inerziale la prua viene dalla bussola: l'errore cresce
    VentoMisurato b;
    b.semina(1234);
    for (int i = 0; i < 120; ++i) b.misura(vero, aria, true, false, 1.0);
    CHECK(std::hypot(b.vento()[0] - vero[0], b.vento()[1] - vero[1]) > err * 0.5);
    m.misura(vero, aria, false, true, 1.0);
    CHECK_FALSE(m.noto());
    CHECK(m.vento()[0] == 0.0);
}

TEST_CASE("aggancio: la voce di bordo, in coda per priorità, senza ripetersi") {
    VoceBordo v;
    v.chiedi(Frase::aggancio_perso, 0.0);
    v.chiedi(Frase::lancio_consentito, 0.0);
    v.chiedi(Frase::lancio_consentito, 0.1);   // già in coda
    CHECK(v.in_coda() == 2);
    v.passo(0.0);
    CHECK(v.adesso() == static_cast<int>(Frase::lancio_consentito));   // prima la più importante
    v.passo(VoceBordo::DURATA_S + VoceBordo::PAUSA_S + 0.01);
    CHECK(v.adesso() == static_cast<int>(Frase::aggancio_perso));
    v.chiedi(Frase::lancio_consentito, 3.0);   // detta da poco: non si ripete
    CHECK(v.in_coda() == 0);
    v.chiedi(Frase::lancio_consentito, 7.0);
    CHECK(v.in_coda() == 1);
    CHECK(v.detta() == 2);
    // ОТВ: la quota di sicurezza della FAB-500 M-62 (140 kg di TNT) torna sui 570 m del dossier 29 §6.3
    CHECK(quota_sicurezza_m(140.0) == doctest::Approx(570.0).epsilon(0.01));
}

TEST_CASE("aggancio: la KAB-500L con la regola spenta è quella della 0.75; con la regola accesa si sgancia allo stesso consenso") {
    // la stessa corsa della prova di prove_armi_scena.cpp, una volta per regola: col cielo fermo il vento misurato è solo l'errore degli apparati
    const auto corsa = [](bool regola, std::uint64_t& impronta, int& passo_sgancio) {
        VoloProva v(DATI);
        RegoleVolo r;
        r.aggancio_076 = regola;
        v.imposta_regole(r);
        davanti_all_hpi(v, 5500.0, 1000.0);
        torretta_sull_hpi(v);
        ComandiBanco c;
        c.laser = true;
        c.baie = true;
        v.passo(c, DT);
        c = {};
        passo_sgancio = -1;
        for (int i = 0; i < 60 * 30 && passo_sgancio < 0; ++i) {
            c.sgancio = v.baie_aperte() && v.situazione_attacco().sgancio == VoloProva::SituazioneAttacco::Sgancio::pronto;
            v.passo(c, DT);
            if (!v.bombe().empty()) passo_sgancio = static_cast<int>(v.passi());
        }
        c = {};
        for (int i = 0; i < 60 * 40 && !v.bombe().empty(); ++i) v.passo(c, DT);
        impronta = v.impronta();
        const Istanza& h = hpi(v);
        return v.impatti().empty() ? 1e9 : std::hypot(v.impatti().front()[0] - h.x, v.impatti().front()[1] - h.y);
    };
    std::uint64_t i0 = 0, i0b = 0, i1 = 0;
    int p0 = 0, p0b = 0, p1 = 0;
    const double d0 = corsa(false, i0, p0);
    CHECK(corsa(false, i0b, p0b) == d0);
    CHECK(i0 == i0b);   // deterministica
    CHECK(p0 > 0);
    CHECK(d0 < 12.0);
    const double d1 = corsa(true, i1, p1);
    CHECK(p1 > 0);
    CHECK(d1 < 12.0);
    MESSAGE("KAB-500L: spenta ", d0, " m al passo ", p0, "; accesa ", d1, " m al passo ", p1);
}

TEST_CASE("aggancio: con la regola spenta un carico senza KAB-500L non sgancia, come alla 0.75") {
    VoloProva v(DATI);
    RegoleVolo r;
    r.aggancio_076 = false;
    v.imposta_regole(r);
    CaricoMissione c;
    c.baie[0] = baia("fab500m62", 3);
    v.imposta_carico(c);
    v.imposta_partenza(50.52, 10.45, 600.0, 215.0);
    ComandiBanco s;
    s.sgancio = true;
    v.passo(s, DT);
    CHECK(nel_registro(v, "SOLO LA KAB-500L"));
    CHECK(v.modo_hud() == VoloProva::ModoHud::nav);
}

TEST_CASE("aggancio: una FAB-500 M-62 si sgancia al ПР e cade sul designato; senza designato niente ПР") {
    VoloProva v(DATI);
    CaricoMissione c;
    c.baie[0] = baia("fab500m62", 3);
    c.baie[1] = baia("kab500l", 1);
    v.imposta_carico(c);
    davanti_all_hpi(v, 7000.0, 1000.0);
    // la stazione B1 è di serie: l'arma è la FAB
    REQUIRE(v.arma_scelta().v);
    CHECK(v.arma_scelta().v->id == "fab500m62");
    CHECK_FALSE(v.kab_scelta());
    CHECK(v.modo_hud() == VoloProva::ModoHud::att_zem);
    // senza designato: niente ПР
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    k = {};
    for (int i = 0; i < 120; ++i) v.passo(k, DT);
    CHECK_FALSE(v.designato().valido);
    CHECK_FALSE(v.lancio_consentito());
    torretta_sull_hpi(v);
    REQUIRE(v.designato().valido);
    CHECK(v.designato().da == Sorgente::torretta);
    const double d = sgancia_al_consenso(v);
    REQUIRE(d >= 0.0);
    MESSAGE("FAB-500 M-62 da 1000 m, cielo fermo: ", d, " m dall'HPI");
    // l'errore del vento misurato (1–2 m/s su 15 s di caduta) più la tolleranza del consenso
    CHECK(d < 45.0);
    CHECK(v.armi_in_baia(0) == 2);
    CHECK(nel_registro(v, "SGANCIO FAB-500 M-62 N. 1 · B1"));
    CHECK(nel_registro(v, "IMPATTO FAB-500 M-62"));
    CHECK(v.kab_rimaste() == 1);   // la KAB resta
}

TEST_CASE("aggancio: col vento in coda il consenso lo conosce come lo misura il Doppler, e la bomba cade lo stesso sul designato") {
    VoloProva v(DATI);
    CaricoMissione c;
    c.baie[0] = baia("fab500m62", 3);
    v.imposta_carico(c);
    davanti_all_hpi(v, 7500.0, 1000.0);
    v.imposta_meteo(con_vento(12.0, 270.0));   // da ovest: spinge verso est, in coda
    torretta_sull_hpi(v);
    REQUIRE(v.vento_misurato().noto());
    const auto vero = v.aereo().vento(), misurato = v.vento_misurato().vento();
    CHECK(std::hypot(vero[0], vero[1]) > 8.0);
    CHECK(std::hypot(misurato[0] - vero[0], misurato[1] - vero[1]) < 3.2);
    const double d = sgancia_al_consenso(v);
    REQUIRE(d >= 0.0);
    MESSAGE("FAB-500 M-62 da 1000 m, 12 m/s in coda: ", d, " m dall'HPI");
    CHECK(d < 50.0);
}

TEST_CASE("aggancio: la serie di quattro lascia le tre della baia una ogni 0,1 s; НЕВЗРЫВ cadono inerti") {
    VoloProva v(DATI);
    CaricoMissione c;
    c.baie[0] = baia("fab500m62", 3);
    v.imposta_carico(c);
    v.imposta_partenza(50.52, 10.45, 1200.0, 215.0);
    ComandiBanco k;
    k.volo.quota = true;
    v.passo(k, DT);
    // la pagina ARMA: MODO due volte (quattro), ВЗРЫВ–НЕВЗРЫВ
    k = {};
    k.mfd_tasto = 2;
    v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k);
    v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k);
    CHECK(v.modo_sgancio() == 2);
    v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k, 5);
    CHECK(v.inerte());
    k = {};
    k.sgancio = true;
    v.passo(k, DT);
    k = {};
    int uscite = 0, primo = -1, ultimo = -1;
    for (int i = 0; i < 60 * 5; ++i) {
        const std::size_t prima = v.bombe().size();
        v.passo(k, DT);
        if (v.bombe().size() > prima) {
            ++uscite;
            if (primo < 0) primo = i;
            ultimo = i;
        }
    }
    CHECK(uscite == 3);
    CHECK(ultimo - primo == 12);   // 0,1 s fra una e l'altra: 6 passi, due volte
    CHECK(v.armi_in_baia(0) == 0);
    for (int i = 0; i < 60 * 40 && !v.bombe().empty(); ++i) v.passo(k, DT);
    CHECK(v.impatti().empty());   // inerti
}

TEST_CASE("aggancio: una FAB-500ShN frenata da 200 m cade sul designato") {
    VoloProva v(DATI);
    CaricoMissione c;
    c.baie[0] = baia("fab500shn", 3);
    v.imposta_carico(c);
    davanti_all_hpi(v, 5000.0, 200.0);
    torretta_sull_hpi(v);
    CHECK(v.modo_hud() == VoloProva::ModoHud::att_zem);
    const double d = sgancia_al_consenso(v);
    REQUIRE(d >= 0.0);
    MESSAGE("FAB-500ShN frenata da 200 m: ", d, " m dall'HPI");
    CHECK(d < 40.0);
    CHECK_FALSE(v.allontanati());   // frenata: niente ОТВ
}

TEST_CASE("aggancio: due corse con la stessa bomba libera sono uguali bit per bit") {
    const auto corsa = [] {
        VoloProva v(DATI);
        CaricoMissione c;
        c.baie[0] = baia("fab250m62", 6);
        v.imposta_carico(c);
        davanti_all_hpi(v, 6000.0, 800.0);
        v.imposta_meteo(con_vento(8.0, 300.0));
        torretta_sull_hpi(v);
        sgancia_al_consenso(v);
        return v.impronta();
    };
    CHECK(corsa() == corsa());
}

TEST_CASE("aggancio: dall'HUD, col cursore sul rombo, la torretta fuori si asserve e aggancia; dentro la voce diventa il designato") {
    const auto prepara = [](VoloProva& v, bool fuori) {
        davanti_all_hpi(v, 12000.0, 1000.0);
        ComandiBanco c;
        c.volo.quota = true;
        c.torretta = fuori;
        v.passo(c, DT);
        c = {};
        for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, DT);
        v.cambia_filtro();   // SAM: i rombi sull'HUD
        v.scegli_pagina(1, VoloProva::BERS);   // con l'immagine TV davanti il comando resterebbe alla torretta fuori
        REQUIRE(v.cursore_attivo());
        // il cursore sul rombo più vicino all'asse, coi tasti del brandeggio
        for (int i = 0; i < 60 * 8 && v.voce_cursore() < 0; ++i) {
            const auto voci = v.voci_hud();
            REQUIRE_FALSE(voci.empty());
            const auto& q = *std::min_element(voci.begin(), voci.end(), [](const VoceHud& a, const VoceHud& b) { return std::hypot(a.az, a.el) < std::hypot(b.az, b.el); });
            ComandiBanco k;
            k.brandeggio.dir_x = q.az > v.cursore_hud().az + 0.5 ? 1 : q.az < v.cursore_hud().az - 0.5 ? -1 : 0;
            k.brandeggio.dir_y = q.el > v.cursore_hud().el + 0.5 ? 1 : q.el < v.cursore_hud().el - 0.5 ? -1 : 0;
            k.brandeggio.lento = true;
            v.passo(k, DT);
            CHECK(v.brandeggio_al_cursore() == (k.brandeggio.dir_x != 0 || k.brandeggio.dir_y != 0));
        }
        if (v.voce_cursore() < 0) {
            for (const auto& q : v.voci_hud()) MESSAGE("voce ", q.voce, " az ", q.az, " el ", q.el, " a ", q.distanza_m);
            MESSAGE("cursore az ", v.cursore_hud().az, " el ", v.cursore_hud().el);
        }
        REQUIRE(v.voce_cursore() >= 0);
    };
    {
        VoloProva v(DATI);
        prepara(v, true);
        const double az = v.torretta().az(), el = v.torretta().el();
        // il brandeggio è andato al cursore: la torretta non si è mossa da dov'era
        CHECK(az == doctest::Approx(0.0).epsilon(1e-9));
        CHECK(el == doctest::Approx(v.torretta().limiti().el_riposo));
        ComandiBanco a;
        a.aggancio = true;
        v.passo(a, DT);
        CHECK(v.torretta_asservita());
        ComandiBanco c;
        for (int i = 0; i < 60 * 6 && v.traccia_torretta_ora().stato != StatoTraccia::agganciato; ++i) v.passo(c, DT);
        CHECK(v.traccia_torretta_ora().stato == StatoTraccia::agganciato);
        CHECK(v.designato().da == Sorgente::torretta);
        CHECK(v.bersaglio_scelto() >= 0);
    }
    {
        VoloProva v(DATI);
        prepara(v, false);
        const int voce = v.voce_cursore();
        ComandiBanco a;
        a.aggancio = true;
        v.passo(a, DT);
        CHECK(nel_registro(v, "TORRETTA DENTRO: DESIGNATO"));
        REQUIRE(v.designato().valido);
        CHECK(v.designato().da == Sorgente::lista);
        CHECK(v.designato().voce == voce);
        CHECK(v.designato().errore_m > 0.0);   // l'errore della lista resta
        CHECK(v.pagina(1) == VoloProva::FOTO);  // la FOTO della voce sotto il cursore
    }
}

TEST_CASE("aggancio: il mouse muove la torretta anche in ATT-ZEM; fuori dal cockpit frontale i tasti tornano alla torretta") {
    VoloProva v(DATI);
    davanti_all_hpi(v, 9000.0, 1000.0);
    ComandiBanco c;
    c.torretta = true;
    v.passo(c, DT);
    c = {};
    for (int i = 0; i < 4 * 60 + 2; ++i) v.passo(c, DT);
    ComandiBanco m;
    m.brandeggio.mouse_x = 40.0;
    v.passo(m, DT);
    CHECK_FALSE(v.brandeggio_al_cursore());
    ComandiBanco s;
    s.vista = "sensore";
    v.passo(s, DT);
    ComandiBanco k;
    k.brandeggio.dir_x = 1;
    for (int i = 0; i < 30; ++i) v.passo(k, DT);
    CHECK_FALSE(v.brandeggio_al_cursore());
    CHECK(v.torretta().az() > 0.5);
    CHECK(v.cursore_hud().az == CursoreHud::AZ_RIPOSO);
}

TEST_CASE("aggancio: lo sportello in AUTO si apre al primo scatto e si richiude 2 s dopo; il grilletto dice perché non spara") {
    VoloProva v(DATI);
    v.imposta_partenza(50.52, 10.45, 600.0, 215.0);
    ComandiBanco u;
    u.sportello = true;   // CHIUSO → AUTO
    v.passo(u, DT);
    REQUIRE(v.sportello_modo() == 1);
    ComandiBanco p;
    p.primo_scatto = true;
    for (int i = 0; i < 30; ++i) v.passo(p, DT);
    CHECK(v.sportello_aperto() == doctest::Approx(1.0));
    CHECK(v.modo_hud() == VoloProva::ModoHud::vpu);
    ComandiBanco n;
    for (int i = 0; i < 60; ++i) v.passo(n, DT);
    CHECK(v.sportello_aperto() == doctest::Approx(1.0));   // dopo 1 s ancora aperto
    for (int i = 0; i < 60 + 30; ++i) v.passo(n, DT);
    CHECK(v.sportello_aperto() == doctest::Approx(0.0));
    ComandiBanco g;
    g.grilletto = true;
    v.passo(g, DT);
    CHECK(nel_registro(v, "CANNONE: VPU SPENTO"));
    // la regola spenta: AUTO resta chiuso, come alla 0.75
    VoloProva w(DATI);
    RegoleVolo r;
    r.aggancio_076 = false;
    w.imposta_regole(r);
    w.imposta_partenza(50.52, 10.45, 600.0, 215.0);
    w.passo(u, DT);
    for (int i = 0; i < 30; ++i) w.passo(p, DT);
    CHECK(w.sportello_aperto() == 0.0);
}

TEST_CASE("aggancio: i bit nuovi del nastro tornano uguali, e un nastro col brandeggio al cursore si rivede uguale") {
    RegistroComandi r;
    r.testa.missione = "porta_aperta";
    ComandiBanco c;
    c.grilletto = true, c.primo_scatto = true, c.cursore_hud = true, c.modo_vicino = true, c.griglia = true, c.iff = true;
    r.aggiungi(c, {});
    ComandiBanco d;
    r.aggiungi(d, {});
    const RegistroComandi q = RegistroComandi::da_byte(r.in_byte());
    REQUIRE(q.passi() == 2);
    CHECK(q.al_passo(0).grilletto);
    CHECK(q.al_passo(0).primo_scatto);
    CHECK(q.al_passo(0).cursore_hud);
    CHECK(q.al_passo(0).modo_vicino);
    CHECK(q.al_passo(0).griglia);
    CHECK(q.al_passo(0).iff);
    CHECK_FALSE(q.al_passo(1).grilletto);
    // dal vivo, poi dal nastro: il cursore va dove era andato, e la scena è la stessa
    const auto volo = [](bool dal_nastro, const std::vector<ComandiBanco>& nastro, std::vector<ComandiBanco>* registra) {
        VoloProva v(DATI);
        davanti_all_hpi(v, 8000.0, 1000.0);
        for (std::size_t i = 0; i < 600; ++i) {
            ComandiBanco k;
            if (dal_nastro) {
                k = nastro[i];
            } else {
                k.brandeggio.dir_x = i < 200 ? 1 : 0;
                k.brandeggio.dir_y = i < 100 ? -1 : 0;
                k.primo_scatto = i > 300 && i < 360;
            }
            v.passo(k, DT);
            if (registra) {
                ComandiBanco n = k;
                n.brandeggio = {};
                n.brandeggio_finale = v.ultimo_brandeggio();
                n.cursore_hud = v.brandeggio_al_cursore();
                registra->push_back(n);
            }
        }
        return std::make_pair(v.impronta(), std::array<double, 2>{v.cursore_hud().az, v.cursore_hud().el});
    };
    std::vector<ComandiBanco> nastro;
    const auto a = volo(false, {}, &nastro);
    const auto b = volo(true, nastro, nullptr);
    CHECK(a.first == b.first);
    CHECK(a.second == b.second);
    CHECK(a.second[0] > 1.0);   // il cursore si è mosso
}

TEST_CASE("aggancio: la pagina ARMA sta tutta nell'MFD con ogni carico pieno, in ogni stazione e in ogni scelta; anche quella della 0.75") {
    // il difetto della 0.75.0: la riga delle laterali a y 84 usciva sotto il bordo dei 90 punti, tagliata a metà
    const Armeria armi = Armeria::carica(DATI + "/armi");
    const DatiBaie baie = DatiBaie::carica(DATI + "/aerei/prizrak/baie.toml");
    std::vector<const Armeria::Voce*> principali, laterali;
    for (const auto& a : armi.armi) (a.principale ? principali : laterali).push_back(&a);
    REQUIRE(principali.size() > 10);
    REQUIRE_FALSE(laterali.empty());
    VoloProva v(DATI);
    int disegni = 0;
    for (std::size_t k = 0; k < principali.size(); ++k) {
        const Armeria::Voce& p = *principali[k];
        const Armeria::Voce& l = *laterali[k % laterali.size()];
        CaricoMissione c;
        for (int b = 0; b < 2; ++b) c.baie[static_cast<std::size_t>(b)] = baia(p.id.c_str(), massimo_in_baia(p, baie.baie[static_cast<std::size_t>(b)], baie));
        for (int b = 2; b < 4; ++b) c.baie[static_cast<std::size_t>(b)] = baia(l.id.c_str(), massimo_in_baia(l, baie.baie[static_cast<std::size_t>(b)], baie));
        for (auto& q : c.baie)
            if (q.arma == "kh58") q.testa = baie.teste_kh58.front();   // l'antiradar vuole la sua banda
        c.colpi = 150;
        c.nastro = "alto_esplosivo";   // il nastro col nome più lungo
        CAPTURE(p.id);
        CAPTURE(l.id);
        REQUIRE(verifica(c, armi, baie, std::nullopt).empty());
        v.imposta_carico(c);
        davanti_all_hpi(v, 9000.0, 1200.0);
        torretta_sull_hpi(v);   // il designato e il vento misurato ci sono: le righe più lunghe
        for (const bool regola : {true, false}) {
            RegoleVolo r;
            r.aggancio_076 = regola;
            v.imposta_regole(r);
            for (int st = 0; st < 4; ++st) {
                ComandiBanco k0;
                v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k0, -1);   // solo la pagina: il tasto −1 non fa niente
                for (int giro = 0; giro < 4; ++giro) {
                    CAPTURE(regola);
                    CAPTURE(st);
                    CAPTURE(giro);
                    v.azzera_righe_fuori_pagina();
                    v.disegna_pagina_arma_prova();
                    CHECK(v.righe_fuori_pagina() == 0);
                    ++disegni;
                    // le scelte della pagina: la serie, la spoletta, ВЗРЫВ, il modo del cannone, ВПУ, ВОЗД.–ЗЕМЛЯ
                    if (regola)
                        for (const int t : {2, 3, 5, 6, 7, 8}) v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k0, t);
                }
                if (regola) v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k0, 0);   // la stazione dopo
            }
        }
    }
    MESSAGE("pagine ARMA controllate: ", disegni);
}

namespace {
bool urta(const Rettangolo& a, const Rettangolo& b) { return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h; }
bool dentro(const Rettangolo& a, const Rettangolo& b) { return a.x >= b.x && a.y >= b.y && a.x + a.w <= b.x + b.w && a.y + a.h <= b.y + b.h; }
// disegna l'HUD e conta le scritte fisse che entrano nella fascia della prua o in un'altra, e i numeri della prua fuori dalla fascia
int urti_hud(VoloProva& v, Tela& t) {
    v.disegna(t, 1.0, {});
    const auto& s = v.scritte_hud();
    const Rettangolo f = v.fascia_prue_hud();
    REQUIRE_FALSE(s.empty());
    REQUIRE_FALSE(v.numeri_prue_hud().empty());
    int urti = 0;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (urta(s[i].r, f)) {
            ++urti;
            MESSAGE("nella fascia della prua: ", s[i].testo);
        }
        for (std::size_t j = i + 1; j < s.size(); ++j)
            if (urta(s[i].r, s[j].r)) {
            ++urti;
            MESSAGE("si sovrappongono: «", s[i].testo, "» e «", s[j].testo, "»");
        }
    }
    for (const auto& n : v.numeri_prue_hud())
        if (!dentro(n.r, f)) {
            ++urti;
            MESSAGE("numero della prua fuori dalla fascia: ", n.testo);
        }
    // 0.78 (D30): scritta su scala. Nessuna scritta sta sopra i nastri di velocità e quota o la scala del ПРГ (i riquadri dei valori, senza
    // carattere, sono dei nastri stessi), né sopra un numero della scala di beccheggio che si è scritto
    REQUIRE(v.scale_hud().size() >= 2);
    for (const auto& q : s) {
        if (!q.f) continue;
        for (const auto& sc : v.scale_hud())
            if (urta(q.r, sc.r)) {
                ++urti;
                MESSAGE("sopra una scala: «", q.testo, "» su ", sc.nome);
            }
        for (const auto& n : v.numeri_beccheggio_hud())
            if (urta(q.r, n.r)) {
                ++urti;
                MESSAGE("sopra la scala di beccheggio: «", q.testo, "» su ", n.testo);
            }
    }
    return urti;
}
bool scritta_con(const VoloProva& v, const std::string& s) {
    return std::any_of(v.scritte_hud().begin(), v.scritte_hud().end(), [&s](const auto& q) { return q.testo.find(s) != std::string::npos; });
}
}  // namespace

TEST_CASE("aggancio: sull'HUD le scritte fisse non entrano nella scala della prua né l'una nell'altra, in ogni modo e coi nomi più lunghi") {
    // il difetto della 0.76.0: «ATT-ZEM KAB-500L ×1» in alto a sinistra copriva i numeri della prua. Solo disegno, come la pagina ARMA
    const Armeria armi = Armeria::carica(DATI + "/armi");
    const DatiBaie baie = DatiBaie::carica(DATI + "/aerei/prizrak/baie.toml");
    const Armeria::Voce* principale = nullptr;
    const Armeria::Voce* laterale = nullptr;
    const Armeria::Voce* aria = nullptr;   // la laterale aria-aria dal nome più lungo: ATT-VOZ
    for (const auto& a : armi.armi) {
        const auto& q = a.principale ? principale : laterale;
        if (!q || a.d.nome.size() > q->d.nome.size()) (a.principale ? principale : laterale) = &a;
        const bool aa = a.d.tipo == TipoArma::missile && (a.d.guida == TipoGuida::ir || a.d.guida == TipoGuida::sar);
        if (!a.principale && aa && (!aria || a.d.nome.size() > aria->d.nome.size())) aria = &a;
    }
    REQUIRE(principale);
    REQUIRE(laterale);
    REQUIRE(aria);
    VoloProva v(DATI);
    Tela t;
    int disegni = 0;
    for (const Armeria::Voce* l : {laterale, aria}) {
        CaricoMissione c;
        for (int b = 0; b < 2; ++b) c.baie[static_cast<std::size_t>(b)] = baia(principale->id.c_str(), massimo_in_baia(*principale, baie.baie[static_cast<std::size_t>(b)], baie));
        for (int b = 2; b < 4; ++b) c.baie[static_cast<std::size_t>(b)] = baia(l->id.c_str(), massimo_in_baia(*l, baie.baie[static_cast<std::size_t>(b)], baie));
        c.colpi = 150;
        CAPTURE(principale->id);
        CAPTURE(l->id);
        REQUIRE(verifica(c, armi, baie, std::nullopt).empty());
        // le prue: i numeri al centro, a ±10° e a ±15°, dove arrivano sotto la riga del modo
        for (const double prua : {90.0, 85.0, 95.0, 274.0}) {
            v.imposta_carico(c);
            const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - 9000.0) / (111320.0 * std::cos(50.18 * G));
            v.imposta_partenza(lat, lon, 1200.0, prua);
            torretta_sull_hpi(v);   // SAU in quota, torretta fuori sull'HPI: il riquadro dell'obiettivo e le righe più lunghe
            for (const bool regola : {true, false}) {
                RegoleVolo r;
                r.aggancio_076 = regola;
                v.imposta_regole(r);
                for (int st = 0; st < 4; ++st) {
                    ComandiBanco k0;
                    for (const bool vicino : {false, true}) {
                        CAPTURE(prua);
                        CAPTURE(regola);
                        CAPTURE(st);
                        CAPTURE(vicino);
                        CHECK(urti_hud(v, t) == 0);
                        ++disegni;
                        // 0.80.1: il modo in alto a sinistra e l'arma sulla sua riga (fino alla 0.80.0 una riga sola, «ATT-ZEM FAB-1500 M-54 ×2»)
                        if (regola && st == 0 && !vicino && prua == 90.0) {
                            CHECK(scritta_con(v, "ATT-ZEM"));
                            CHECK(scritta_con(v, principale->d.nome + "×"));
                        }
                        // il primo scatto (ВПУ) e la griglia (СЕТКА), poi di nuovo spenta
                        ComandiBanco p;
                        p.primo_scatto = true;
                        v.passo(p, DT);
                        CHECK(urti_hud(v, t) == 0);
                        ComandiBanco g;
                        g.griglia = true;
                        v.passo(g, DT);
                        if (regola) CHECK(v.modo_hud() == VoloProva::ModoHud::setka);
                        CHECK(urti_hud(v, t) == 0);
                        v.passo(g, DT);
                        disegni += 2;
                        if (regola) v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k0, 8);   // ВОЗД.–ЗЕМЛЯ: col cannone, ATT-VOZ
                    }
                    if (regola) v.premi_tasto_mfd_prova(1, VoloProva::ARMA, k0, 0);   // la stazione dopo
                }
            }
        }
    }
    // senza carico e con la torretta dentro: NAV
    v.imposta_carico(CaricoMissione{});
    v.imposta_partenza(50.52, 10.45, 600.0, 95.0);
    CHECK(urti_hud(v, t) == 0);
    CHECK(v.modo_hud() == VoloProva::ModoHud::nav);
    MESSAGE("HUD controllati: ", disegni + 1);
}

// --- correzione 0.77.1: il cursore dentro il vetro, gli avvisi lunghi a capo ---

namespace {
// SAU in quota, torretta dentro, cockpit frontale: il brandeggio dei tasti va al cursore. Con la Kh-58 l'HUD è in ПРГ, se no in ATT-ZEM
void pronto_al_cursore(VoloProva& v, bool antiradar) {
    if (antiradar) {
        CaricoMissione c;
        c.baie[0] = baia("kh58", 1);
        c.baie[0].testa = "C";
        v.imposta_carico(c);
    }
    davanti_all_hpi(v, 30000.0, 5000.0);
    ComandiBanco c;
    c.volo.quota = true;
    v.passo(c, DT);
    c = {};
    for (int i = 0; i < 3 * 60; ++i) v.passo(c, DT);
    REQUIRE(v.modo_hud() == (antiradar ? VoloProva::ModoHud::prg : VoloProva::ModoHud::att_zem));
    REQUIRE(v.cursore_attivo());
}
// PRIZRAK_FOTO_0771=cartella: le istantanee della consegna (il cursore sul bordo del vetro, un avviso lungo in ATT-ZEM e in ПРГ) si salvano
void foto_0771(VoloProva& v, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_0771");
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
// il cursore spinto in quell'angolo coi tasti, per cinque secondi: più dei 30° del campo
void cursore_in_fondo(VoloProva& v, int dx, int dy) {
    ComandiBanco k;
    k.brandeggio.dir_x = dx, k.brandeggio.dir_y = dy;
    for (int i = 0; i < 5 * 60; ++i) v.passo(k, DT);
}
}  // namespace

TEST_CASE("aggancio: il cursore dell'HUD resta tutto nel vetro, in ATT-ZEM e in ПРГ; coi nastri di prima della 0.77.1 scende sotto") {
    // il difetto della 0.76.0 (catalogo D1): il cursore scendeva a −18°, il vetro finisce a −12,4°. Dalla 0.77.1 si ferma a −11,5°, dove il
    // nodo 77 mette i rombi del ПРГ. La posizione del cursore entra nella simulazione (aggancio dall'HUD): regola correzioni_0771
    Tela t;
    for (const bool antiradar : {false, true})
        for (const bool regola : {true, false}) {
            VoloProva v(DATI);
            RegoleVolo r;
            r.danni = 2;
            r.correzioni_0771 = regola;
            v.imposta_regole(r);
            pronto_al_cursore(v, antiradar);
            for (const auto& [dx, dy] : {std::pair{0, -1}, std::pair{-1, -1}, std::pair{1, -1}, std::pair{-1, 1}, std::pair{1, 1}}) {
                CAPTURE(antiradar);
                CAPTURE(regola);
                CAPTURE(dx);
                CAPTURE(dy);
                cursore_in_fondo(v, dx, dy);
                v.disegna(t, 1.0, {});
                const Rettangolo q = v.quadrato_cursore_hud();
                REQUIRE(q.w > 0);
                if (dy < 0) CHECK(v.cursore_hud().el == (regola ? CursoreHud::EL_MIN_VETRO : CursoreHud::EL_MIN));
                else CHECK(v.cursore_hud().el == CursoreHud::EL_MAX);
                if (regola || dy > 0) CHECK(dentro(q, v.vetro_hud()));
                else CHECK(q.y + q.h > v.vetro_hud().y + v.vetro_hud().h);   // come prima: il quadrato esce sotto il vetro
                if (dy == -1) foto_0771(v, std::string("cursore_") + (antiradar ? "prg" : "att_zem") + (regola ? "_0771" : "_prima") + (dx < 0 ? "_sinistra" : dx > 0 ? "_destra" : "_centro"));
            }
        }
}

TEST_CASE("testo: una scritta lunga va a capo fra le parole, senza «·» appesi, e oltre le righe finisce con «…»") {
    CHECK(conta_lettere("ПРГ: È GIÙ · −5°") == 16);
    CHECK(righe_avviso("TERRA", 40, 3) == std::vector<std::string>{"TERRA"});
    CHECK(righe_avviso("", 40, 3).empty());
    const std::string quaranta(40, 'A');
    CHECK(righe_avviso(quaranta, 40, 3) == std::vector<std::string>{quaranta});
    CHECK(righe_avviso("LANCIO Kh-58 N. 1 · B1 · QUOTA 5000 M · TESTA C", 40, 3) == std::vector<std::string>{"LANCIO Kh-58 N. 1 · B1 · QUOTA 5000 M", "TESTA C"});
    CHECK(righe_avviso("SGANCIO: SOLO LA KAB-500L, LE ALTRE ARMI NON SONO COLLEGATE", 40, 3) ==
          std::vector<std::string>{"SGANCIO: SOLO LA KAB-500L, LE ALTRE ARMI", "NON SONO COLLEGATE"});
    // una parola più lunga della riga si spezza; oltre le tre righe l'ultima dice che c'è dell'altro
    CHECK(righe_avviso(std::string(45, 'B'), 40, 3) == std::vector<std::string>{std::string(40, 'B'), std::string(5, 'B')});
    const auto tre = righe_avviso(quaranta + " " + quaranta + " " + quaranta + " ANCORA", 40, 3);
    REQUIRE(tre.size() == 3);
    CHECK(tre[2] == std::string(39, 'A') + "…");
    // ogni lunghezza, con parole di ogni misura e lettere di più byte: mai una riga oltre il limite, e fino a tre righe non si perde niente
    for (int parola = 1; parola <= 45; ++parola)
        for (int n = 1; n <= 150; ++n) {
            std::string s;
            for (int i = 0; i < n; ++i) s += (i % (parola + 1) == parola) ? " " : (i % 7 == 3 ? "È" : i % 11 == 5 ? "·" : "M");
            const auto righe = righe_avviso(s, 40, 3);
            std::size_t tot = 0;
            for (const auto& q : righe) {
                CHECK(conta_lettere(q) <= 40);
                CHECK_FALSE(q.empty());
                tot += conta_lettere(q);
            }
            CHECK(righe.size() <= 3);
            if (n <= 40 && s.find(' ') == std::string::npos) CHECK(righe == std::vector<std::string>{s});
            CHECK(tot <= conta_lettere(s));
        }
}

TEST_CASE("aggancio: sull'HUD un avviso lungo va a capo, resta nel vetro fra i due nastri e non copre le altre scritte né le scale, in ogni modo") {
    // il difetto della 0.76.0 (catalogo D2): la riga d'avviso tagliava ai lati i messaggi lunghi. Qui ci sono tutti quelli del registro che
    // possono passare le 40 lettere, coi valori più lunghi che prendono, e una scritta per ogni lunghezza fino a 130. Solo disegno
    const std::vector<std::string> lunghi = {
        // armi: sganci, lanci, impatti (i nomi d'arma e di baia più lunghi, i numeri più lunghi)
        "SGANCIO: SOLO LA KAB-500L, LE ALTRE ARMI NON SONO COLLEGATE",   // solo coi nastri della 0.75 (regola aggancio_076 spenta)
        "SGANCIO: LA STAZIONE SCELTA È IL CANNONE",
        "SGANCIO: FAB-1500 M-54 NON ANCORA COLLEGATA",
        "SGANCIO NEGATO: ARMAMENTO DISINSERITO",
        "SGANCIO KAB-1500L N. 12 · QUOTA 8000 M · SCARTO −1234 M",
        "SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO −1234 M",
        "LANCIO Kh-58 N. 12 · B2 · QUOTA 10000 M · TESTA A'",
        "LANCIO Kh-29L N. 12 · B2 · QUOTA 10000 M · K5",
        "LANCIO NEGATO: ARMAMENTO DISINSERITO",
        "LANCIO NEGATO: CERCATORE NON AGGANCIATO (FUORI DALLA BAIA)",
        "LANCIO NEGATO: CERCATORE NON AGGANCIATO (MACCHIA COPERTA)",
        "LANCIO NEGATO: LA TESTA A' NON COPRE LA BANDA DEL RADAR",
        "CERCATORE KAB-500Kr: PERSO (FUORI DALLA BAIA)",
        "KAB-500Kr N. 12: BERSAGLIO PERSO (CONTRASTO), VA DRITTA",
        "Kh-58 N. 12: IL RADAR È TORNATO, LO RIPRENDE",
        "Kh-58 N. 12: MEMORIA FINITA, VA SULL'ULTIMO PUNTO",
        "IMPATTO FAB-1500 M-54 N. 12 BALISTICA · A 12345 M DAL PUNTO",
        "IMPATTO FAB-1500 M-54 N. 12 INERTE: SPOLETTA NON ARMATA",
        "IMPATTO KAB N. 12 INERTE: SPOLETTA NON ARMATA",
        "INCENDIARIA: STRISCIA DI 1200 M, 12 IN FIAMME",
        "HANGAR: SCOPPIO INTERNO, PERSO IL CONTENUTO",
        "NEL MONDO: 12 CROLLATI, 12 GRAVI, 12 CIVILI, 12 SITI PROTETTI",
        "DANNEGGIATO: M35 2 (rifornimento missili e servizi) · FUOCO AMICO",
        "FUORI USO: generatore della sezione A (1234 M)",
        "GETTO: COPERCHIO ALZATO, ANCORA UNA VOLTA ENTRO 2 S",
        "GETTO D'EMERGENZA: 12 ARMI, NON ARMATE",
        "A TERRA, INERTE: FAB-1500 M-54 IN ACQUA",
        "ВПУ INSERITO: CANNONE PRONTO TRA 10 S",
        // torretta, puntamento, navigazione
        "AGGANCIO: LA LINEA DI MIRA NON TOCCA TERRA",
        "AGGANCIO: HPI della sezione A FUORI DAL BRANDEGGIO",
        "TORRETTA GUASTA: DESIGNATO HPI della sezione A",
        "DESIGNAZIONE: IL CURSORE NON TOCCA TERRA",
        "ПРГ: AGGANCIATO, BANDA A', ONDA CONTINUA",
        "ROTTA: TROPPO VICINO AL LIMITE DELLA ZONA",
        "ROTTA: OBIETTIVO TROPPO VICINO AL LIMITE: SAU IN QUOTA",
        "CABRATA FINITA: SAU IN QUOTA, RELYEF SPENTO",
        "FIX ARK: PRIMO RILEVAMENTO, WASSERKUPPE. ORA UN ALTRO FARO",
        "FIX ARK: I DUE FARI SI INCROCIANO TROPPO POCO",
        "FIX ARK SU Merseburg E Cochstedt: CORRETTA DI 12345 M",
        "CALCOLATORE: RIT, NESSUNA BASE NOSTRA NEL TEATRO",
        // sensori d'aria (0.78)
        "IFF: INTERROGAZIONE 123 · TRACCE 12 · RISPOSTE 12 · EMETTE",
        "AGGANCIO: LA TRACCIA È FUORI DAL CAMPO DELL'IRST",
        "AGGANCIO: NESSUNA TRACCIA SOTTO IL CURSORE",
        "ШЛЕМ: ANELLO DEL CASCO · IRST SPENTO",
        "ВС: AGGANCIA DA SOLO NELLA FASCIA",
        "IRST ACCESO: CERCA, NON EMETTE",
        // aereo, cabina, pilota
        "CONTROMISURE: PPR 30, PPI 30. I MISSILI NON LE SENTONO ANCORA",
        "CARRELLO: LA LEVA NON VA, C'È PESO SULLE RUOTE",
        "IDRAULICA 1: IL CARRELLO L'HA ROTTA, PERDE",
        "COMPENSATORE: I COMANDI ELETTRICI COMPENSANO DA SOLI",
        "RADIO: SILENZIO INSERITO, IL TASTO NON EMETTE",
        "REGISTRATORE SPENTO: NASTRO FERMO, NIENTE IMMAGINI",
        "REG: LA LEVA REG. È GIÙ, IL REGISTRATORE È SPENTO",
        "IL TAPPO HA CEDUTO: GOMMA A TERRA, PRINCIPALE SINISTRA",
        "GOMMA SCOPPIATA: TROPPO VELOCE, PRINCIPALE SINISTRA",
        "TORRE: LAMPADA VERDE, PISTA LIBERA. RADIO MUTA",
        "IL PILOTA HA PERSO CONOSCENZA: MANCA L'OSSIGENO",
        "DAL COMANDO: CODICE NUOVO 6689, IL VECCHIO NON VALE",
        "AUTENTICAZIONE RESPINTA: PER I NOSTRI SEI IGNOTO",
        "AUTENTICAZIONE: CODICE D'EMERGENZA, SFIDA 6",
        "REGISTRATORE: IL NASTRO VA SEMPRE: NON COLLEGATO",
        "SPO-15: VOLUME A ZERO, IN CUFFIA NON SI SENTE",
        // sistemi e struttura
        "GAMBA ANTERIORE: TROPPO VELOCI PER ESTRARLA, INCASTRATA",
        "SEQUENZA DEI SERBATOI: MANUALE, UNO ALLA VOLTA",
        "IL FUOCO AL SERBATOIO SI È SPENTO: NON C'È PIÙ NIENTE",
        "MOTORE 2: I CUSCINETTI HANNO CEDUTO, GRIPPATO",
        "ESTINTORE SCARICO, IL MOTORE 2 BRUCIA ANCORA",
        "ALA SINISTRA, ESTERNA: COLPITA, UNA CRICCA",
    };
    std::vector<std::string> avvisi = lunghi;
    for (int n = 1; n <= 130; ++n) {
        std::string s;
        for (int i = 0; i < n; ++i) s += i % 9 == 8 ? " " : "M";
        avvisi.push_back(s);
    }
    const auto vero = [&lunghi](const std::string& s) { return std::find(lunghi.begin(), lunghi.end(), s) != lunghi.end(); };
    // ogni lettera dei messaggi c'è nel carattere a fosforo dell'HUD: fino alla 0.77.0 mancava il «·», e i «SGANCIO … · QUOTA …» si leggevano coi «?»
    const Carattere fosforo = Carattere::carica(DATI + "/stile/caratteri/fosforo_5x7.fnt");
    CHECK(fosforo.ha(U'·'));
    CHECK(fosforo.ha(U'…'));
    for (const auto& s : lunghi)
        for (const char32_t c : decodifica_utf8(s)) {
            CAPTURE(s);
            CHECK((c == U' ' || fosforo.ha(c) || std::u32string_view(U"АВЕКМНОРСТУХ").find(c) != std::u32string_view::npos));
        }
    Tela t;
    int disegni = 0;
    const auto controlla = [&](VoloProva& v) {
        for (const std::string& s : avvisi) {
            CAPTURE(s);
            v.prova_avviso(s);
            const int urti = urti_hud(v, t);
            CHECK(urti == 0);
            const auto righe = v.righe_avviso_hud(s);
            const bool prg = v.modo_hud() == VoloProva::ModoHud::prg;
            const std::size_t larga = prg ? VoloProva::AVVISO_LETTERE_PRG : VoloProva::AVVISO_LETTERE, alte = prg ? VoloProva::AVVISO_RIGHE_PRG : VoloProva::AVVISO_RIGHE;
            CHECK(righe.size() <= alte);
            // 0.85 (regola conflitto_085, D65): i veri hanno le loro righe corte scritte apposta, una o due, mai tagliate (prove_avvisi_hud.cpp);
            // a regola spenta, come fino alla 0.84.3, vanno a capo da sé e ci stanno interi, senza «…»
            if (vero(s) && v.regole().conflitto_085) {
                const AvvisoCorto corto = avviso_corto_di(s);
                CHECK_FALSE(corto.ripiego);
                CHECK(righe == corto.righe);
                CHECK(righe.size() <= AVVISO_CORTO_RIGHE);
                for (const std::string& q : righe) CHECK(q.find("…") == std::string::npos);
            } else if (vero(s)) {
                CHECK(righe == righe_avviso(s, larga, 0));
            }
            int trovate = 0;
            for (const auto& q : v.scritte_hud()) {
                if (std::find(righe.begin(), righe.end(), q.testo) == righe.end()) continue;
                ++trovate;
                CHECK(dentro(q.r, v.vetro_hud()));
                CHECK(conta_lettere(q.testo) <= larga);
            }
            CHECK(trovate >= static_cast<int>(righe.size()));
            ++disegni;
        }
    };
    // ATT-ZEM con la torretta sull'HPI (il riquadro dell'obiettivo e le righe più lunghe), poi ВПУ e СЕТКА
    {
        VoloProva v(DATI);
        davanti_all_hpi(v, 9000.0, 1200.0);
        torretta_sull_hpi(v);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::att_zem);
        controlla(v);
        v.prova_avviso(lunghi[5]);
        foto_0771(v, "avviso_att_zem");
        ComandiBanco p;
        p.primo_scatto = true;
        v.passo(p, DT);
        controlla(v);
        ComandiBanco g;
        g.griglia = true;
        v.passo(g, DT);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::setka);
        controlla(v);
    }
    // ПРГ, col localizzatore spento («LOCALIZZ. SPENTO» in basso) e acceso
    {
        VoloProva v(DATI);
        pronto_al_cursore(v, true);
        controlla(v);
        v.prova_avviso(lunghi[6]);
        foto_0771(v, "avviso_prg");
        v.prova_pannello("localizz", 3);
        ComandiBanco q;
        for (int i = 0; i < 12; ++i) v.passo(q, DT);
        controlla(v);
    }
    // NAV: senza carico, torretta dentro
    {
        VoloProva v(DATI);
        v.imposta_carico(CaricoMissione{});
        v.imposta_partenza(50.52, 10.45, 600.0, 95.0);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::nav);
        controlla(v);
    }
    // ATT-VOZ (0.78): l'IRST acceso e i modi di combattimento vicino, ВС, ОПТ, ШЛЕМ e Фи0, con la fascia, il cerchio e le righe dell'IRST
    {
        VoloProva v(DATI);
        davanti_all_hpi(v, 30000.0, 5000.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        v.prova_pannello("irst", 1);
        for (int m = 0; m < 4; ++m) {
            ComandiBanco k;
            k.modo_vicino = true;
            v.passo(k, DT);
            REQUIRE(v.modo_hud() == VoloProva::ModoHud::att_voz);
            controlla(v);
        }
    }
    MESSAGE("avvisi: ", avvisi.size(), ", di cui veri ", lunghi.size(), "; HUD controllati: ", disegni);
}

// --- correzione 0.78.1: il vetro dell'HUD disegnato (catalogo I10), la marca della guida d'atterraggio e l'avviso (D33) ---

namespace {
// PRIZRAK_FOTO_0781=cartella: le istantanee della consegna
void foto_0781(VoloProva& v, const std::string& nome) {
    const char* c = std::getenv("PRIZRAK_FOTO_0781");
    if (!c) return;
    Tela t;
    v.disegna(t, 1.0, {});
    t.salva_bmp(std::string(c) + "/" + nome + ".bmp", v.palette());
}
// i due verdi della simbologia (blocco::HUD + 6 e + 7): i gradini bassi della rampa li usa anche il riflesso notturno della cabina sul vetro
bool fosforo(std::uint8_t c) { return c == blocco::HUD + 6 || c == blocco::HUD + 7; }
// Il telaio del vetro in quella vista: i punti che Cockpit::disegna tocca nella zona del mondo, su una tela tutta di un colore che il cockpit non usa
constexpr std::uint8_t NIENTE = 255;
Tela telaio_vetro(const Cockpit& c, const std::string& vista) {
    Tela t;
    t.riempi(NIENTE);
    c.disegna(t, vista, StrumentiVolo{});
    return t;
}
// Disegna il volo nel cockpit frontale e controlla il vetro: coincide col campo che l'HUD riceve; ogni scritta, scala, numero e il quadrato del
// cursore stanno dentro la lastra; il telaio è intatto (niente dell'HUD gli passa sopra) e fuori dalla lastra non c'è fosforo. Restituisce i difetti
int difetti_vetro(VoloProva& v, Tela& t, const Tela& telaio, bool fosforo_fuori = false) {
    v.disegna(t, 1.0, {});
    const Rettangolo g = v.cockpit().vetro_hud("frontale"), m = v.cockpit().zona("frontale", "mondo");
    int difetti = 0;
    const auto fuori = [&](const Rettangolo& q, const std::string& che) {
        if (dentro(q, g)) return;
        ++difetti;
        MESSAGE("fuori dal vetro: ", che);
    };
    if (v.vetro_hud().x != g.x || v.vetro_hud().y != g.y || v.vetro_hud().w != g.w || v.vetro_hud().h != g.h) {
        ++difetti;
        MESSAGE("il vetro non è il campo dell'HUD");
    }
    for (const auto& q : v.scritte_hud()) fuori(q.r, "«" + q.testo + "»");
    for (const auto& q : v.scale_hud()) fuori(q.r, q.nome);
    for (const auto& q : v.numeri_prue_hud()) fuori(q.r, "prua " + q.testo);
    // i numeri della scala di beccheggio si muovono col mondo: al bordo la lastra li taglia (il ritaglio), come ogni simbolo collimato; li conta il fosforo fuori
    if (v.quadrato_cursore_hud().w > 0) fuori(v.quadrato_cursore_hud(), "il quadrato del cursore");
    int coperti = 0, verdi_fuori = 0;
    for (int y = m.y; y < m.y + m.h; ++y)
        for (int x = m.x; x < m.x + m.w; ++x) {
            const bool nel_vetro = x >= g.x && x < g.x + g.w && y >= g.y && y < g.y + g.h;
            if (!nel_vetro && telaio.at(x, y) != NIENTE && y < g.y + g.h + 2 && t.at(x, y) != telaio.at(x, y)) ++coperti;
            if (!nel_vetro && fosforo(t.at(x, y))) ++verdi_fuori;
        }
    if (coperti > 0) {
        difetti += coperti;
        MESSAGE("punti del telaio coperti: ", coperti);
    }
    if (verdi_fuori > 0 && !fosforo_fuori) {   // in ШЛЕМ l'anello del casco sta nel mondo, non nel vetro
        difetti += verdi_fuori;
        MESSAGE("punti di fosforo fuori dal vetro: ", verdi_fuori);
    }
    return difetti;
}
}  // namespace

TEST_CASE("vetro dell'HUD: la cornice racchiude il campo punto per punto, non ci entra e copre due punti di mondo per parte; di fianco non si vede") {
    const Cockpit c(DATI);
    for (const std::string vista : {"frontale", "alta", "basso"}) {
        CAPTURE(vista);
        const Rettangolo g = c.vetro_hud(vista), m = c.zona(vista, "mondo"), q = c.telaio_vetro_hud(vista);
        REQUIRE(g.w == 240);
        REQUIRE(g.h == 226);
        if (vista != "basso") CHECK(g.y == c.zona(vista, "hud").y);   // il vetro è la zona «hud», dove la scena disegna la simbologia
        else CHECK(g.y + 118 == c.zona("frontale", "hud").y);         // guardando in basso: le righe di mezzo del frontale
        const Tela t = telaio_vetro(c, vista);
        const auto visibile = [&](int x, int y) { return x >= m.x && x < m.x + m.w && y >= m.y && y < m.y + m.h; };
        int mancano = 0, dentro_il_campo = 0, mondo_coperto = 0;
        for (int x = g.x; x < g.x + g.w; ++x) {
            if (visibile(x, g.y - 1)) mancano += t.at(x, g.y - 1) == NIENTE;        // il bordo alto
            if (visibile(x, g.y + g.h)) mancano += t.at(x, g.y + g.h) == NIENTE;    // la traversa
        }
        for (int y = g.y; y < g.y + g.h; ++y)
            for (const int x : {g.x - 1, g.x + g.w})
                if (visibile(x, y)) mancano += t.at(x, y) == NIENTE;                // i montanti
        for (int y = m.y; y < m.y + m.h; ++y)
            for (int x = m.x; x < m.x + m.w; ++x) {
                if (t.at(x, y) == NIENTE) continue;
                const bool nel_campo = x >= g.x && x < g.x + g.w && y >= g.y && y < g.y + g.h;
                const bool nel_telaio = x >= q.x && x < q.x + q.w && y >= q.y && y < q.y + q.h;
                dentro_il_campo += nel_campo;
                // sopra la traversa, il mondo lo copre solo il telaio; sotto ci sono i bracci e l'unità, davanti al muso
                if (!nel_telaio && y < g.y + g.h) ++mondo_coperto;
            }
        CHECK(mancano == 0);
        CHECK(dentro_il_campo == 0);
        CHECK(mondo_coperto == 0);
        CHECK(q.x == g.x - 2);
        CHECK(q.w == g.w + 4);
        CHECK(q.y == g.y - 2);
    }
    for (const std::string vista : {"fianco_s", "fianco_d", "console_s", "console_d", "carta", "sensore"}) {
        CAPTURE(vista);
        CHECK(c.vetro_hud(vista).w == 0);
        CHECK(c.telaio_vetro_hud(vista).w == 0);
    }
    // di fianco la lastra è fuori dal campo della vista: sta entro 14° dall'asse, e la vista guarda a 90° con 32° per parte
    const double mezzo_campo = std::atan(c.zona("frontale", "mondo").w / 2.0 / FOCALE_MONDO) / G;
    const Rettangolo g = c.vetro_hud("frontale");
    const double mezzo_vetro = std::atan((g.w / 2.0 + 2.0) / FOCALE_MONDO) / G;
    CHECK(mezzo_vetro < 14.0);
    for (const std::string vista : {"fianco_s", "fianco_d", "console_s", "console_d"}) CHECK(std::abs(c.sguardo(vista).destra) - mezzo_campo > mezzo_vetro);
    // la tinta: dentro la lastra gli stessi punti del retino del parabrezza scendono di un altro gradino, e nessun altro punto cambia
    const Colormap luce = Colormap::carica(DATI + "/stile/luce.cmap", LIVELLI_LUCE);
    const auto prato = static_cast<std::uint8_t>(blocco::PRATO + 8);
    Tela senza, con;
    senza.riempi(prato), con.riempi(prato);
    c.disegna_vetro(senza, "frontale");
    c.disegna_vetro(con, "frontale", &luce);
    const std::uint8_t una = luce(22, prato), due = luce(22, una);
    REQUIRE(una != prato);
    int tinti = 0, scuri = 0, altro = 0, campo = 0;
    for (int y = g.y; y < g.y + g.h; ++y)
        for (int x = g.x; x < g.x + g.w; ++x) {
            if (senza.at(x, y) != prato) continue;   // la giunzione del parabrezza, il muso
            ++campo;
            const std::uint8_t p = con.at(x, y);
            if (p == prato) continue;
            ++tinti;
            if (p == due) ++scuri;
            else if (p != una) ++altro;
        }
    REQUIRE(campo > 30000);
    CHECK(altro * 100 < campo);   // agli angoli alti passano i pannelli laterali del parabrezza, con la loro tinta
    CHECK(tinti * 16 <= campo * 6 + 16 * 240);   // sei punti su sedici, non di più: gli altri dieci sono il mondo com'è
    if (due != una) CHECK(scuri * 16 >= campo * 5);
    MESSAGE("tinta del vetro: ", tinti, " punti su ", campo, " (", scuri, " al secondo gradino)");
}

TEST_CASE("vetro dell'HUD: scritte, scale, numeri e cursore stanno nella lastra e il telaio resta intatto, in NAV, ATT-ZEM, ВПУ, СЕТКА, ПРГ e ATT-VOZ") {
    const Cockpit cabina(DATI);
    const Tela telaio = telaio_vetro(cabina, "frontale");
    Tela t;
    int disegni = 0;
    const std::string lungo = "SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO −1234 M";
    const auto guarda = [&](VoloProva& v, bool fosforo_fuori = false) {
        CHECK(difetti_vetro(v, t, telaio, fosforo_fuori) == 0);
        v.prova_avviso(lungo);
        CHECK(difetti_vetro(v, t, telaio, fosforo_fuori) == 0);
        v.prova_avviso("");
        disegni += 2;
    };
    // NAV, di giorno contro il terreno e, cabrando, contro il cielo; poi le altre viste di cabina
    {
        VoloProva v(DATI);
        v.imposta_carico(CaricoMissione{});
        v.imposta_partenza(50.52, 10.45, 600.0, 95.0);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::nav);
        guarda(v);
        ComandiBanco giu;
        giu.volo.cloche_analogica = true, giu.volo.cloche_y = -0.5;
        for (int i = 0; i < 150; ++i) v.passo(giu, DT);
        guarda(v);
        foto_0781(v, "frontale_giorno_terreno");
        v.scegli_vista("alta");
        foto_0781(v, "alta_giorno");
        v.scegli_vista("basso");
        foto_0781(v, "basso_giorno");
        v.scegli_vista("fianco_s");
        foto_0781(v, "fianco_sinistro");
    }
    // lo stesso cabrando: tutta la lastra contro il cielo
    {
        VoloProva v(DATI);
        v.imposta_carico(CaricoMissione{});
        v.imposta_partenza(50.52, 10.45, 600.0, 95.0);
        ComandiBanco su;
        su.volo.cloche_analogica = true, su.volo.cloche_y = 0.5;
        for (int i = 0; i < 240; ++i) v.passo(su, DT);
        guarda(v);
        foto_0781(v, "frontale_giorno_cielo");
    }
    // ATT-ZEM con la torretta sull'HPI, poi ВПУ e СЕТКА
    {
        VoloProva v(DATI);
        davanti_all_hpi(v, 9000.0, 1200.0);
        torretta_sull_hpi(v);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::att_zem);
        guarda(v);
        v.prova_avviso(lungo);
        foto_0781(v, "frontale_att_zem_avviso");
        v.prova_avviso("");
        ComandiBanco p;
        p.primo_scatto = true;
        v.passo(p, DT);
        guarda(v);
        ComandiBanco g;
        g.griglia = true;
        v.passo(g, DT);
        REQUIRE(v.modo_hud() == VoloProva::ModoHud::setka);
        guarda(v);
    }
    // ATT-ZEM e ПРГ col cursore nei quattro angoli e in basso al centro
    for (const bool antiradar : {false, true}) {
        VoloProva v(DATI);
        pronto_al_cursore(v, antiradar);
        if (antiradar) v.prova_pannello("localizz", 3);
        for (const auto& [dx, dy] : {std::pair{0, -1}, std::pair{-1, -1}, std::pair{1, -1}, std::pair{-1, 1}, std::pair{1, 1}}) {
            CAPTURE(antiradar);
            CAPTURE(dx);
            CAPTURE(dy);
            cursore_in_fondo(v, dx, dy);
            guarda(v);
            REQUIRE(v.quadrato_cursore_hud().w > 0);
        }
        if (antiradar) foto_0781(v, "frontale_prg_cursore_angolo");
    }
    // ATT-VOZ coi quattro modi vicini; in ШЛЕМ l'anello del casco è nel mondo
    {
        VoloProva v(DATI);
        davanti_all_hpi(v, 30000.0, 5000.0);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        v.prova_pannello("irst", 1);
        for (int m = 0; m < 4; ++m) {
            ComandiBanco k;
            k.modo_vicino = true;
            v.passo(k, DT);
            REQUIRE(v.modo_hud() == VoloProva::ModoHud::att_voz);
            CAPTURE(m);
            guarda(v, m == 2);
            if (m == 0) foto_0781(v, "frontale_att_voz");
        }
    }
    MESSAGE("HUD controllati nel vetro: ", disegni);
}

TEST_CASE("vetro dell'HUD: con l'HUD spento o guasto la lastra resta vuota, col suo telaio, di giorno, al crepuscolo e di notte") {
    const Cockpit cabina(DATI);
    const Tela telaio = telaio_vetro(cabina, "frontale");
    const Rettangolo g = cabina.vetro_hud("frontale");
    // il 17 ottobre a 50°N: di giorno (la luce di serie), al crepuscolo (17:36 MEZ, il Sole appena sotto l'orizzonte) e di notte
    constexpr double ORA_CREPUSCOLO = 17.6;
    for (const auto& [luce, ore] : {std::pair<std::string, double>{"giorno", -1.0}, {"crepuscolo", ORA_CREPUSCOLO}, {"notte", 23.0}}) {
        CAPTURE(luce);
        VoloProva v(DATI);
        const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - 9000.0) / (111320.0 * std::cos(50.18 * G));
        v.imposta_partenza(lat, lon, 1200.0, 90.0);
        if (ore >= 0.0) v.imposta_sole(290, ore, lat, lon);
        ComandiBanco q;
        q.volo.quota = true;
        v.passo(q, DT);
        Tela acceso, spento;
        CHECK(difetti_vetro(v, acceso, telaio) == 0);
        int verdi = 0;
        for (int y = g.y; y < g.y + g.h; ++y)
            for (int x = g.x; x < g.x + g.w; ++x) verdi += fosforo(acceso.at(x, y));
        CHECK(verdi > 1000);
        foto_0781(v, "frontale_" + luce);
        v.avionica_prova().colpisci(Avionica::hud);
        v.avionica_prova().colpisci(Avionica::hud);
        REQUIRE_FALSE(v.avionica().funziona(Avionica::hud));
        CHECK(difetti_vetro(v, spento, telaio) == 0);   // il telaio c'è ancora, tutto
        CHECK(v.scritte_hud().empty());
        verdi = 0;
        int uguali = 0, telaio_n = 0;
        for (int y = g.y - 2; y < g.y + g.h + 2; ++y)
            for (int x = g.x - 2; x < g.x + g.w + 2; ++x) {
                const bool nel_campo = x >= g.x && x < g.x + g.w && y >= g.y && y < g.y + g.h;
                if (nel_campo) verdi += fosforo(spento.at(x, y));
                else if (telaio.at(x, y) != NIENTE) ++telaio_n, uguali += spento.at(x, y) == acceso.at(x, y);
            }
        CHECK(verdi == 0);              // niente simbologia
        CHECK(telaio_n > 2 * 240 + 2 * 226);
        CHECK(uguali == telaio_n);      // la sagoma è la stessa, accesa o spenta
        foto_0781(v, "frontale_" + luce + "_hud_spento");
    }
}

TEST_CASE("HUD: la marca della guida d'atterraggio e un avviso insieme non si sovrappongono (D33)") {
    // fino alla 0.78.0 «ESTERNO» e «INTERNO» stavano una riga di punti sotto l'ultima riga d'avviso: le due scritte si coprivano
    const Cockpit cabina(DATI);
    const Tela telaio = telaio_vetro(cabina, "frontale");
    std::vector<std::string> avvisi = {"TERRA", "ANGOLO CRITICO", "TORRE: LAMPADA VERDE, PISTA LIBERA. RADIO MUTA", "CARRELLO: LA LEVA NON VA, C'È PESO SULLE RUOTE",
                                       "GAMBA ANTERIORE: TROPPO VELOCI PER ESTRARLA, INCASTRATA", "SGANCIO FAB-1500 M-54 N. 12 · B2 · QUOTA 10000 M · НЕВЗРЫВ · SCARTO −1234 M"};
    for (int n = 1; n <= 130; ++n) {
        std::string s;
        for (int i = 0; i < n; ++i) s += i % 9 == 8 ? " " : "M";
        avvisi.push_back(s);
    }
    Tela t;
    int disegni = 0;
    for (const auto& [dalla_soglia, marca, nome] : {std::tuple{4000.0, 1, "ESTERNO"}, std::tuple{1050.0, 2, "INTERNO"}}) {
        CAPTURE(nome);
        VoloProva v(DATI);
        v.imposta_partenza(50.8048, 10.8259, 300.0, 60.0);
        v.guida_su("Sosna");
        const PistaGuida p = v.guida().pista();
        const double ux = std::sin(p.prua * G), uy = std::cos(p.prua * G);
        const double sx = p.x - ux * p.lunghezza / 2.0, sy = p.y - uy * p.lunghezza / 2.0;
        double lat = 0.0, lon = 0.0;
        v.terreno().gradi(sx - ux * dalla_soglia, sy - uy * dalla_soglia, lat, lon);
        v.imposta_partenza_quota(lat, lon, p.z + 15.0 + dalla_soglia * std::tan(GuidaAtterraggio::SENTIERO * G), p.prua, 320.0, 3000.0);
        v.guida_su("Sosna");
        v.passo({}, DT);
        REQUIRE(v.guida().agganciata());
        REQUIRE(v.marca_guida() == marca);
        CHECK(urti_hud(v, t) == 0);
        CHECK(scritta_con(v, nome));
        const Rettangolo campo = v.vetro_hud();
        const auto riga_marca = [&] {
            for (const auto& q : v.scritte_hud())
                if (q.testo == nome) return q.r;
            return Rettangolo{};
        };
        // 0.80.1: la marca è una riga della zona di stato, in basso a destra, con o senza avviso (fino alla 0.80.0 stava 48 punti sotto il centro
        // delle barre e scendeva quando c'era un avviso)
        const VoloProva::ZoneHud zone = VoloProva::zone_hud(campo);
        v.prova_avviso("");
        CHECK(urti_hud(v, t) == 0);
        CHECK(dentro(riga_marca(), zone.stato));
        const int y_senza = riga_marca().y;
        for (const std::string& s : avvisi) {
            CAPTURE(s);
            v.prova_avviso(s);
            CHECK(urti_hud(v, t) == 0);
            CHECK(scritta_con(v, nome));
            CHECK(riga_marca().y == y_senza);   // non si sposta più
            CHECK(dentro(riga_marca(), zone.stato));
            CHECK(difetti_vetro(v, t, telaio) == 0);
            ++disegni;
        }
        // l'avviso sta nella sua zona, dall'altra parte del vetro
        v.prova_avviso(avvisi[2]);
        v.disegna(t, 1.0, {});
        const auto righe = v.righe_avviso_hud(avvisi[2]);
        int trovate = 0;
        for (const auto& q : v.scritte_hud())
            if (std::find(righe.begin(), righe.end(), q.testo) != righe.end()) {
                CHECK(dentro(q.r, zone.avvisi));
                ++trovate;
            }
        CHECK(trovate == static_cast<int>(righe.size()));
        if (marca == 1) foto_0781(v, "frontale_guida_marca_avviso");
    }
    MESSAGE("HUD controllati con la marca della guida: ", disegni);
}
