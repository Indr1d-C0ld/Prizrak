#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "doctest.h"
#include "pilota_prova.hpp"
#include "rakurs.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "sole.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 106 (regola rakurs_106; docs/07 §6 «Nodo 106»; docs/05 §2.2, §4.1, §4.2; dossier 40 §2.2–§2.5, §3, R6–R13): il contenitore «Rakurs»,
// la pagina RIC, le strisce e l'ELINT. Le prove: dati e formule; il carico (massa e baricentro); la firma con le finestrelle; ogni sensore dentro e
// fuori dal suo campo di quote, di giorno, al crepuscolo e di notte; la carica che finisce; il mosso dell'obliqua in virata; l'IR di notte e al
// crossover; l'ELINT che sente un radar acceso e non uno spento, dal lato giusto, e l'ellisse che si stringe; le strisce piene e tratteggiate;
// AUTO; i fotogrammi uguali nel volo e nel replay; «Porta aperta» con l'impronta di sempre.
namespace {
const std::string DATI_R = PRIZRAK_DATI;
constexpr double DT_R = 1.0 / 60.0;
constexpr double G_R = std::numbers::pi / 180.0;
constexpr int MFD_D_X_R = 320, MFD_Y_R = 312;   // l'MFD destro nella vista frontale (come prove_mfd)

std::string esa_r(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

bool nel_registro_r(const VoloProva& v, const std::string& s) {
    return std::any_of(v.registro().begin(), v.registro().end(), [&s](const auto& r) { return r.testo.find(s) != std::string::npos; });
}

const Armeria& armeria_r() {
    static const Armeria a = Armeria::carica(DATI_R + "/armi");
    return a;
}
const DatiBaie& baie_r() {
    static const DatiBaie d = DatiBaie::carica(DATI_R + "/aerei/prizrak/baie.toml");
    return d;
}

CaricoMissione con_rakurs(int baia) {
    CaricoMissione c = carico_consigliato(armeria_r(), baie_r(), Data{});
    c.baie[static_cast<std::size_t>(baia)] = {};
    c.baie[static_cast<std::size_t>(baia)].rakurs = true;
    return c;
}

// un tasto della pagina RIC: col clic sull'MFD destro, come il pilota
void ric(VoloProva& v, int k, ComandiBanco c = {}) {
    v.scegli_pagina(1, VoloProva::RIC);
    c.clic = {ClicSchermo::Tipo::sinistro, MFD_D_X_R + 20 + (k % 5) * 25 + 9, MFD_Y_R + (k < 5 ? 16 : 152)};
    v.passo(c, DT_R);
}

void passi_r(VoloProva& v, int n, ComandiBanco c = {}) {
    for (int i = 0; i < n; ++i) v.passo(c, DT_R);
}

ComandiBanco in_quota() {
    ComandiBanco c;
    c.volo.quota = true;
    return c;
}

// il Rakurs in B2, in volo a `quota_m` sul terreno, verso est, sopra la Turingia; il Sole all'ora `ore` (negativa: quella di serie)
std::unique_ptr<VoloProva> con_rakurs_in_volo(double quota_m, double ore = 11.0, double lat = 50.52, double lon = 10.45, double prua = 90.0) {
    auto v = std::make_unique<VoloProva>(DATI_R);
    v->imposta_carico(con_rakurs(1));
    v->imposta_partenza(lat, lon, quota_m, prua);
    if (ore >= 0.0) v->imposta_sole(290, ore, lat, lon);
    REQUIRE(v->rakurs_a_bordo());
    return v;
}

// l'ora del 17 ottobre in cui il Sole sta a quell'altezza, il mattino
double ora_del_sole(double el, double lat, double lon) {
    for (double h = 5.0; h < 12.0; h += 0.01)
        if (posizione_sole(290, h, lat, lon).el_gradi >= el) return h;
    return 12.0;
}
}  // namespace

TEST_CASE("rakurs 1.2.0: i dati (AP-402M, AFA-42/100, Zima, Tangazh) e le formule della pellicola, della striscia e del difetto") {
    const DatiRakurs d = DatiRakurs::carica(DATI_R + "/sensori/rakurs.toml");
    CHECK(d.massa_kg == doctest::Approx(750.0));
    CHECK(d.apertura_s == doctest::Approx(1.0));
    CHECK(d.rcs_inferiore == doctest::Approx(2.5));
    CHECK(d.panoramica.focale_mm == doctest::Approx(90.5));
    CHECK(d.panoramica.fotogrammi == 800);
    CHECK(d.panoramica.quota_min == doctest::Approx(150.0));
    CHECK(d.panoramica.quota_max == doctest::Approx(2000.0));
    CHECK(d.panoramica.utile_deg == doctest::Approx(60.0));
    CHECK(d.obliqua.focale_mm == doctest::Approx(1000.0));
    CHECK(d.obliqua.fotogrammi == 250);
    CHECK(d.obliqua.linee_mm >= 15.0);
    CHECK(d.obliqua.linee_mm <= 25.0);
    CHECK(d.obliqua.quota_min == doctest::Approx(3000.0));
    CHECK(d.obliqua.quota_max == doctest::Approx(15000.0));
    CHECK(d.obliqua.rateo_max_deg_s == doctest::Approx(0.5));
    CHECK(d.obliqua.sole_min_deg >= 10.0);
    CHECK(d.obliqua.sole_min_deg <= 15.0);
    CHECK(d.ir.ifov_mrad == doctest::Approx(1.5));
    CHECK(d.ir.quota_min == doctest::Approx(200.0));
    CHECK(d.ir.quota_max == doctest::Approx(1000.0));
    CHECK(d.elint.f_min_ghz == doctest::Approx(2.0));
    CHECK(d.elint.f_max_ghz == doctest::Approx(18.0));
    CHECK(d.elint.nastro_h >= 5.0);
    // GRD = D / (f · R): la panoramica a 200 m, 25 linee/mm: 8,8 cm per coppia di linee; l'obliqua a 50 km, 20 linee/mm: 2,5 m
    CHECK(grd_pellicola(200.0, 90.5, 25.0) == doctest::Approx(0.0884).epsilon(0.002));
    CHECK(grd_pellicola(50000.0, 1000.0, 20.0) == doctest::Approx(2.5));
    CHECK(grd_righe(500.0, 1.5) == doctest::Approx(1.5));
    // la carica copre circa 500 × quota (R7): 800 fotogrammi da 0,75 × quota, col 15 % di sovrapposizione
    const double percorso_quote = d.panoramica.fotogrammi * d.panoramica.copertura_quota * (1.0 - d.panoramica.sovrapposizione);
    CHECK(percorso_quote > 480.0);
    CHECK(percorso_quote < 530.0);
    // a 200 m e 950 km/h, un fotogramma ogni mezzo secondo; la carica dura 6–7 minuti (dossier 40 §2.5)
    const double ogni = intervallo_fotogrammi(0.75 * 200.0, 0.15, 950.0 / 3.6, d.panoramica.intervallo_min_s);
    CHECK(ogni == doctest::Approx(0.483).epsilon(0.01));
    CHECK(ogni * 800.0 / 60.0 > 6.0);
    CHECK(ogni * 800.0 / 60.0 < 7.0);
    CHECK(intervallo_fotogrammi(10.0, 0.0, 300.0, 0.25) == doctest::Approx(0.25));   // mai più in fretta del ciclo
    // l'obliqua da 5000 m, 15° sotto l'orizzonte, campo 17°: di traverso da 11,5 a 43,9 km
    const auto tr = traverso_obliqua(5000.0, 15.0, 17.0);
    CHECK(tr[0] == doctest::Approx(5000.0 / std::tan(23.5 * G_R)).epsilon(1e-6));
    CHECK(tr[1] == doctest::Approx(5000.0 / std::tan(6.5 * G_R)).epsilon(1e-6));
    CHECK(copertura_obliqua(20000.0, 17.0) == doctest::Approx(2.0 * 20000.0 * std::tan(8.5 * G_R)));
    CHECK(difetti_testo(0).empty());
    CHECK(difetti_testo(D_QUOTA | D_LUCE) == "QUOTA, LUCE");
    CHECK(regime_ripetizione(3, false) == "CONTINUA");
    CHECK(regime_ripetizione(1, false) == "BASSA");
    CHECK(regime_ripetizione(2, true) == "MEDIA/ALTA");
}

TEST_CASE("rakurs 1.2.0: l'analisi a terra dell'ELINT, un'ellisse di 10–30 km con una passata, più stretta con due passate dai due lati") {
    const DatiRakurs d = DatiRakurs::carica(DATI_R + "/sensori/rakurs.toml");
    // un radar a (0, 0); una passata verso nord, 20 km a ovest, che lo sente a destra per 60 s
    std::vector<RigaElint> una;
    for (int k = 0; k < 60; ++k) {
        RigaElint r;
        r.radar = 3, r.nome = "AN/TPS-43E", r.t = 100.0 + k, r.x = -20000.0, r.y = -12000.0 + 250.0 * k, r.prua = 0.0, r.rx = 0.0, r.ry = 0.0, r.f_ghz = 3.0, r.regime = "BASSA", r.lato = 1;
        una.push_back(r);
    }
    const auto a1 = analisi_elint(una, d, 1986);
    REQUIRE(a1.size() == 1u);
    CHECK(a1[0].passate == 1);
    CHECK_FALSE(a1[0].due_lati);
    CHECK(a1[0].base_km == doctest::Approx(14.75).epsilon(0.01));
    CHECK(a1[0].a_km >= 10.0);
    CHECK(a1[0].a_km <= 30.0);
    CHECK(a1[0].b_km == doctest::Approx(a1[0].a_km * 0.5));
    CHECK(a1[0].asse_gradi == doctest::Approx(90.0));   // l'asse lungo di traverso alla rotta: la distanza è quel che si sa peggio
    CHECK(a1[0].dentro());
    // una seconda passata, 5 minuti dopo, verso sud a est del radar: lo sente a destra anche lei, ma dall'altro lato del radar. I lati della pellicola sono
    // quelli dell'aereo: verso sud, a est, il radar sta a destra. Per avere i due lati la terza passa verso nord a est: radar a sinistra
    std::vector<RigaElint> due = una;
    for (int k = 0; k < 60; ++k) {
        RigaElint r = una[static_cast<std::size_t>(k)];
        r.t = 400.0 + k, r.x = 20000.0, r.lato = -1;
        due.push_back(r);
    }
    const auto a2 = analisi_elint(due, d, 1986);
    REQUIRE(a2.size() == 1u);
    CHECK(a2[0].passate == 2);
    CHECK(a2[0].due_lati);
    CHECK(a2[0].a_km < a1[0].a_km * 0.5);
    CHECK(a2[0].a_km >= d.elint.minimo_km);
    CHECK(a2[0].dentro());
    MESSAGE("ELINT: una passata ", a1[0].a_km, " × ", a1[0].b_km, " km; due passate dai due lati ", a2[0].a_km, " × ", a2[0].b_km, " km");
    // lo stesso seme, la stessa ellisse; un altro seme, un altro centro
    const auto a3 = analisi_elint(una, d, 1986), a4 = analisi_elint(una, d, 7);
    CHECK(a3[0].ex == a1[0].ex);
    CHECK(a4[0].ex != a1[0].ex);
}

TEST_CASE("rakurs 1.2.0: il carico, «B2=rakurs» sul nastro, solo in una principale e uno solo; 750 kg al baricentro della baia; resta ai gradini bassi") {
    CaricoMissione c = con_rakurs(1);
    CHECK(baia_rakurs(c) == 1);
    CHECK(c.in_testo().find("B2=rakurs\n") != std::string::npos);
    const CaricoMissione d = CaricoMissione::da_testo(c.in_testo());
    CHECK(d == c);
    CHECK(verifica(c, armeria_r(), baie_r(), Data{}).empty());
    // nei nastri di prima la riga non c'è: un carico senza Rakurs si scrive come prima
    CHECK(carico_consigliato(armeria_r(), baie_r(), Data{}).in_testo().find("rakurs") == std::string::npos);
    CaricoMissione due = c;
    due.baie[0] = {}, due.baie[0].rakurs = true;
    CHECK_FALSE(verifica(due, armeria_r(), baie_r(), Data{}).empty());
    CaricoMissione laterale = carico_consigliato(armeria_r(), baie_r(), Data{});
    laterale.baie[2] = {}, laterale.baie[2].rakurs = true;
    CHECK_FALSE(verifica(laterale, armeria_r(), baie_r(), Data{}).empty());
    // la massa e il baricentro: 750 kg nella B2 (a destra), al posto della KAB
    DatiBaie db = baie_r();
    db.rakurs = 750.0;
    std::array<int, 4> vive{};
    for (std::size_t i = 0; i < 4; ++i) vive[i] = c.baie[i].rakurs || c.baie[i].serbatoio ? 0 : c.baie[i].quante;
    const MasseCarico m = masse_carico(c, vive, {}, c.colpi, armeria_r(), db);
    CaricoMissione senza = c;
    senza.baie[1] = {};
    const MasseCarico m0 = masse_carico(senza, vive, {}, c.colpi, armeria_r(), db);
    CHECK(m.massa - m0.massa == doctest::Approx(750.0));
    CHECK(m.sy - m0.sy == doctest::Approx(750.0 * db.baie[1].y));
    CHECK(m.sx - m0.sx == doctest::Approx(750.0 * (db.baricentro_x - db.baie[1].x)));
    // nel volo: la massa del contenitore resta, e il baricentro va a destra
    VoloProva v(DATI_R);
    v.imposta_carico(c);
    v.imposta_partenza(50.52, 10.45, 600.0, 215.0);
    CHECK(v.rakurs_a_bordo());
    CHECK(v.baricentro_carico()[1] > 0.001);
    // il carico di serie ai gradini bassi toglie le armi, non il Rakurs; e il Rakurs non è un'arma
    const CaricoMissione g = carico_per_gradino(c, Gradino::guerra_fredda);
    CHECK(g.baie[1].rakurs);
    CHECK(g.baie[0].vuota());
    CaricoMissione solo;
    solo.baie[1].rakurs = true;
    CHECK(avviso_carico(solo, Gradino::guerra_fredda, armeria_r()).empty());
}

TEST_CASE("rakurs 1.2.0: le finestrelle aperte alzano la firma da sotto ×2,5, non di lato; la pagina RIC c'è solo col Rakurs") {
    const FirmaRadar f = FirmaRadar::carica(DATI_R + "/aerei/prizrak/firma.toml");
    const int k = f.indice_configurazione("finestrelle");
    REQUIRE(k >= 0);
    CHECK(f.indice_configurazione("cestello_sonda") < k);   // in fondo: gli indici di prima non cambiano
    const unsigned bit = 1u << k;
    CHECK(f.sigma(10.0, 90.0, -45.0, bit) / f.sigma(10.0, 90.0, -45.0, 0) == doctest::Approx(2.5).epsilon(0.002));
    CHECK(f.sigma(10.0, 0.0, -30.0, bit) / f.sigma(10.0, 0.0, -30.0, 0) == doctest::Approx(2.5).epsilon(0.002));
    CHECK(f.sigma(10.0, 90.0, 0.0, bit) == doctest::Approx(f.sigma(10.0, 90.0, 0.0, 0)));
    // nel volo: chiuse, niente; aperte (un secondo d'otturatore), il bit c'è; richiuse, se ne va
    auto v = con_rakurs_in_volo(300.0);
    passi_r(*v, 30, in_quota());
    CHECK_FALSE((v->bersaglio().configurazioni & bit) != 0);
    ric(*v, 5, in_quota());
    CHECK(v->finestrelle_volute());
    passi_r(*v, 30, in_quota());
    CHECK(v->finestrelle_rakurs() > 0.3);
    CHECK(v->finestrelle_rakurs() < 0.7);
    CHECK((v->bersaglio().configurazioni & bit) != 0);   // in moto contano già
    passi_r(*v, 40, in_quota());
    CHECK(v->finestrelle_rakurs() == doctest::Approx(1.0));
    ric(*v, 5, in_quota());
    passi_r(*v, 70, in_quota());
    CHECK(v->finestrelle_rakurs() == doctest::Approx(0.0));
    CHECK_FALSE((v->bersaglio().configurazioni & bit) != 0);
    // il giro di PAG: con il Rakurs dopo STAT la RIC; senza, da STAT si torna alla TV
    v->scegli_pagina(1, VoloProva::STAT);
    ComandiBanco c = in_quota();
    c.mfd_tasto = 9;
    v->passo(c, DT_R);
    CHECK(v->pagina(1) == VoloProva::RIC);
    v->passo(c, DT_R);
    CHECK(v->pagina(1) == VoloProva::TV);
    VoloProva w(DATI_R);
    w.imposta_partenza(50.52, 10.45, 300.0, 90.0);
    CHECK_FALSE(w.rakurs_a_bordo());
    w.scegli_pagina(1, VoloProva::STAT);
    w.passo(c, DT_R);
    CHECK(w.pagina(1) == VoloProva::TV);
    CHECK_FALSE((w.bersaglio().configurazioni & bit) != 0);
}

TEST_CASE("rakurs 1.2.0: ogni sensore dentro e fuori dal suo campo di quote, di giorno, al crepuscolo e di notte") {
    const double lat = 50.52, lon = 10.45;
    // di giorno, a mezzogiorno
    {
        auto v = con_rakurs_in_volo(250.0, 12.0, lat, lon);
        passi_r(*v, 10, in_quota());
        const auto pan = v->fotogramma_rakurs(SensoreRakurs::panoramica, false, false);
        const auto ir = v->fotogramma_rakurs(SensoreRakurs::ir, false, false);
        const auto obl = v->fotogramma_rakurs(SensoreRakurs::obliqua, false, false);
        MESSAGE("mezzogiorno a 250 m: panoramica grado ", pan.grado, " (", pan.grd_m, " m, ", difetti_testo(pan.difetti), "), IR grado ", ir.grado, ", obliqua ", difetti_testo(obl.difetti));
        CHECK_FALSE((pan.difetti & (D_QUOTA | D_LUCE)) != 0);
        CHECK(pan.grado >= 7);
        CHECK_FALSE((ir.difetti & (D_QUOTA | D_LUCE)) != 0);
        CHECK((obl.difetti & D_QUOTA) != 0);   // l'obliqua sotto i 3000 m
    }
    {
        auto v = con_rakurs_in_volo(5000.0, 12.0, lat, lon);
        passi_r(*v, 10, in_quota());
        const auto pan = v->fotogramma_rakurs(SensoreRakurs::panoramica, false, false);
        const auto ir = v->fotogramma_rakurs(SensoreRakurs::ir, false, false);
        const auto obl = v->fotogramma_rakurs(SensoreRakurs::obliqua, false, false);
        MESSAGE("mezzogiorno a 5000 m: obliqua grado ", obl.grado, " a ", obl.distanza_m / 1000.0, " km (", difetti_testo(obl.difetti), ")");
        CHECK((pan.difetti & D_QUOTA) != 0);
        CHECK((ir.difetti & D_QUOTA) != 0);
        CHECK_FALSE((obl.difetti & (D_QUOTA | D_LUCE)) != 0);
        CHECK(obl.grado >= 2);
        CHECK(obl.distanza_m > 15000.0);
    }
    // l'IR sotto i 200 m: fuori campo
    {
        auto v = con_rakurs_in_volo(120.0, 12.0, lat, lon);
        passi_r(*v, 10, in_quota());
        CHECK((v->fotogramma_rakurs(SensoreRakurs::ir, false, false).difetti & D_QUOTA) != 0);
        CHECK((v->fotogramma_rakurs(SensoreRakurs::panoramica, false, false).difetti & D_QUOTA) != 0);
    }
    // al crepuscolo: il Sole a 2° (sotto la soglia della panoramica, 5–7°) e a 8° (sopra la panoramica, sotto l'obliqua, 10–15°)
    {
        const double basso = ora_del_sole(2.0, lat, lon), medio = ora_del_sole(8.0, lat, lon);
        auto v = con_rakurs_in_volo(300.0, basso, lat, lon);
        passi_r(*v, 10, in_quota());
        const auto pan = v->fotogramma_rakurs(SensoreRakurs::panoramica, false, false);
        MESSAGE("Sole a 2° (", basso, " h): ", pan.lux, " lux, panoramica ", difetti_testo(pan.difetti));
        CHECK((pan.difetti & D_LUCE) != 0);
        CHECK_FALSE((v->fotogramma_rakurs(SensoreRakurs::ir, false, false).difetti & D_LUCE) != 0);
        auto w = con_rakurs_in_volo(5000.0, medio, lat, lon);
        passi_r(*w, 10, in_quota());
        const auto obl = w->fotogramma_rakurs(SensoreRakurs::obliqua, false, false);
        const auto pan8 = w->fotogramma_rakurs(SensoreRakurs::panoramica, false, false);
        MESSAGE("Sole a 8° (", medio, " h): ", obl.lux, " lux, obliqua ", difetti_testo(obl.difetti), ", panoramica ", difetti_testo(pan8.difetti));
        CHECK((obl.difetti & D_LUCE) != 0);
        CHECK(pan8.lux >= w->dati_rakurs().panoramica.lux_min * 0.5);
    }
    // di notte: la pellicola non prende niente, l'IR sì
    {
        auto v = con_rakurs_in_volo(400.0, 23.0, lat, lon);
        passi_r(*v, 10, in_quota());
        const auto pan = v->fotogramma_rakurs(SensoreRakurs::panoramica, false, false);
        const auto ir = v->fotogramma_rakurs(SensoreRakurs::ir, false, false);
        MESSAGE("notte a 400 m: panoramica grado ", pan.grado, " (", difetti_testo(pan.difetti), "), IR grado ", ir.grado, " contrasto ", ir.contrasto, " (", difetti_testo(ir.difetti), ")");
        CHECK((pan.difetti & D_LUCE) != 0);
        CHECK(pan.grado <= 1);
        CHECK_FALSE((ir.difetti & (D_LUCE | D_QUOTA)) != 0);
        CHECK(ir.grado >= 2);
    }
}

TEST_CASE("rakurs 1.2.0: la panoramica scatta con le finestrelle aperte, a 500 × quota per carica; la carica finisce e lo dice; le strisce piene e tratteggiate") {
    auto v = con_rakurs_in_volo(300.0, 12.0);
    passi_r(*v, 10, in_quota());
    ric(*v, 0, in_quota());   // la panoramica, a mano: le finestrelle sono chiuse
    CHECK(v->rakurs_scelto(SensoreRakurs::panoramica));
    CHECK(nel_registro_r(*v, "FINESTRELLE CHIUSE"));
    passi_r(*v, 120, in_quota());
    CHECK(v->fotogrammi_rakurs().empty());   // dietro l'otturatore chiuso niente
    CHECK(v->strisce_rakurs().empty());
    ric(*v, 5, in_quota());
    passi_r(*v, 10 * 60, in_quota());
    const auto& f = v->fotogrammi_rakurs();
    REQUIRE(f.size() > 5u);
    // la cadenza: 0,75 × quota × 0,85 lungo la rotta fra un fotogramma e l'altro, cioè 0,6375 / (V/H) secondi
    double ogni = 0.0, atteso = 0.0;
    for (std::size_t i = 1; i < f.size(); ++i) ogni += f[i].t - f[i - 1].t, atteso += 0.6375 / f[i - 1].vh;
    ogni /= static_cast<double>(f.size() - 1), atteso /= static_cast<double>(f.size() - 1);
    MESSAGE("panoramica a 300 m: ", f.size(), " fotogrammi in 10 s, uno ogni ", ogni, " s (atteso ", atteso, "), grado ", f.back().grado, ", ", f.back().oggetti_tutti, " oggetti");
    CHECK(ogni == doctest::Approx(atteso).epsilon(0.15));
    CHECK(f.back().w == 256);
    CHECK(f.back().grigi.size() == 256u * 56u);
    CHECK(f.back().numero == static_cast<int>(f.size()));
    CHECK(v->rakurs_rimasti(SensoreRakurs::panoramica) == 800 - static_cast<int>(f.size()));
    // le strisce: buone a 300 m
    const auto& s = v->strisce_rakurs();
    REQUIRE(s.size() > 10u);
    CHECK(s.back().buona());
    CHECK(s.back().a_m - s.back().da_m == doctest::Approx(10.0 * f.back().quota_suolo_m).epsilon(0.1));   // 10 × quota
    // la carica che finisce: tre fotogrammi, poi niente, e lo dice una volta
    v->pellicola_rakurs_per_prova(3, 250);
    const std::size_t prima = v->fotogrammi_rakurs().size();
    passi_r(*v, 10 * 60, in_quota());
    CHECK(v->fotogrammi_rakurs().size() == prima + 3u);
    CHECK(v->rakurs_rimasti(SensoreRakurs::panoramica) == 0);
    CHECK_FALSE(v->rakurs_in_ripresa(SensoreRakurs::panoramica));
    CHECK(nel_registro_r(*v, "PANORAMICA, PELLICOLA FINITA"));
    // oltre i 2000 m la ripresa c'è, ma è rovinata: la striscia tratteggiata per QUOTA
    auto w = con_rakurs_in_volo(2600.0, 12.0);
    ric(*w, 0, in_quota());
    ric(*w, 5, in_quota());
    passi_r(*w, 5 * 60, in_quota());
    REQUIRE_FALSE(w->strisce_rakurs().empty());
    CHECK_FALSE(w->strisce_rakurs().back().buona());
    CHECK((w->strisce_rakurs().back().difetti & D_QUOTA) != 0);
    CHECK((w->rakurs_difetti(SensoreRakurs::panoramica) & D_QUOTA) != 0);
    CHECK_FALSE(w->fotogrammi_rakurs().empty());   // la macchina scatta lo stesso: la fisica dice quanto vale
}

TEST_CASE("rakurs 1.2.0: l'obliqua vuole ali livellate: in virata il rateo passa 0,5°/s e il mosso cresce") {
    auto v = con_rakurs_in_volo(6000.0, 12.0);
    ric(*v, 1, in_quota());
    passi_r(*v, 120, in_quota());
    const auto dritto = v->fotogramma_rakurs(SensoreRakurs::obliqua, false, false);
    ComandiBanco vira;
    vira.volo.cloche_analogica = true, vira.volo.cloche_x = 0.3;
    passi_r(*v, 45, vira);
    vira.volo.cloche_x = 0.0, vira.volo.cloche_y = -0.3;
    passi_r(*v, 60, vira);
    const auto virata = v->fotogramma_rakurs(SensoreRakurs::obliqua, false, false);
    MESSAGE("obliqua a 6000 m: dritto rateo ", dritto.rateo_deg_s, "°/s, mosso ", dritto.mosso_m, " m, grado ", dritto.grado, "; in virata (rollio ", v->aereo().rollio(), "°) rateo ",
            virata.rateo_deg_s, "°/s, mosso ", virata.mosso_m, " m, grado ", virata.grado, " (", difetti_testo(virata.difetti), ")");
    CHECK(dritto.rateo_deg_s < 0.5);
    CHECK_FALSE((dritto.difetti & D_RATEO) != 0);
    CHECK(virata.rateo_deg_s > 0.5);
    CHECK((virata.difetti & D_RATEO) != 0);
    CHECK(virata.mosso_m > dritto.mosso_m * 3.0);
}

TEST_CASE("rakurs 1.2.0: l'IR a righe di notte vede il caldo; il contrasto scende al crossover; oltre V/H 1,5 restano buchi fra le righe") {
    const double lat = 50.52, lon = 10.45;
    double massimo = 0.0, minimo = 1e9, ora_min = 0.0;
    for (double h = 0.0; h < 24.0; h += 0.5) {
        auto v = con_rakurs_in_volo(400.0, h, lat, lon);
        passi_r(*v, 2, in_quota());
        const double c = v->fotogramma_rakurs(SensoreRakurs::ir, false, false).contrasto;
        massimo = std::max(massimo, c);
        if (c < minimo) minimo = c, ora_min = h;
    }
    MESSAGE("IR a righe a 400 m, il contrasto del giorno: da ", minimo, " (alle ", ora_min, ") a ", massimo);
    CHECK(minimo < massimo / 3.0);
    // di notte: il fotogramma con la sua stampa, il caldo chiaro
    auto v = con_rakurs_in_volo(400.0, 23.0, lat, lon);
    passi_r(*v, 10, in_quota());
    const auto f = v->fotogramma_rakurs(SensoreRakurs::ir, true, true);
    CHECK(f.grigi.size() == static_cast<std::size_t>(f.w * f.h));
    const auto [lo, hi] = std::minmax_element(f.grigi.begin(), f.grigi.end());
    CHECK(*hi > *lo);   // non è un foglio uniforme
    // la V/H: a 150 m e 300 m/s lo specchio non tiene dietro
    auto w = con_rakurs_in_volo(150.0, 23.0, lat, lon);
    passi_r(*w, 10, in_quota());
    const auto b = w->fotogramma_rakurs(SensoreRakurs::ir, false, false);
    MESSAGE("IR a 150 m: V/H ", b.vh, ", mosso (buco fra le righe) ", b.mosso_m, " m, ", difetti_testo(b.difetti));
    if (b.vh > 1.5) {
        CHECK((b.difetti & D_VH) != 0);
        CHECK(b.mosso_m > 0.0);
    }
}

TEST_CASE("rakurs 1.2.0: l'ELINT sente un radar acceso e non uno spento, dal lato giusto, senza dire dove; l'ellisse esce al debriefing") {
    // a nord della batteria della missione, verso est: la batteria a destra
    auto v = std::make_unique<VoloProva>(DATI_R);
    v->imposta_carico(con_rakurs(1));
    REQUIRE(v->difesa());
    const double lat = 50.18 + 25000.0 / 111320.0, lon = 10.10;
    v->imposta_partenza(lat, lon, 1500.0, 90.0);
    ric(*v, 4, in_quota());
    CHECK(v->rakurs_in_ripresa(SensoreRakurs::elint));
    passi_r(*v, 30 * 60, in_quota());
    const auto& righe = v->righe_elint();
    REQUIRE_FALSE(righe.empty());
    // i radar della batteria della missione, a sud: a destra; gli altri del teatro stanno dove stanno
    double bx = 0.0, by = 0.0;
    v->terreno().metri(50.18, 10.10, bx, by);
    int destra = 0, sinistra = 0;
    for (const auto& r : righe)
        if (std::hypot(r.rx - bx, r.ry - by) < 6000.0) (r.lato > 0 ? destra : sinistra) += 1;
    MESSAGE("ELINT in 30 s: ", righe.size(), " righe; della batteria ", destra, " a destra e ", sinistra, " a sinistra; la prima: ", righe.front().nome, " a ", righe.front().f_ghz, " GHz");
    CHECK(destra > 0);
    CHECK(sinistra == 0);
    for (const auto& r : righe) CHECK(r.f_ghz >= 2.0);   // il PAR (0,75 GHz) è fuori banda
    const auto recenti = v->elint_recenti();
    CHECK_FALSE(recenti.empty());
    // spenti tutti i radar della difesa, non si sente più niente da loro
    for (std::size_t i = 0; i < v->difesa()->radar().size(); ++i) v->difesa_prova()->accendi_radar(static_cast<int>(i), false);
    const std::size_t prima = righe.size();
    passi_r(*v, 10 * 60, in_quota());
    int nuove_difesa = 0;
    for (std::size_t i = prima; i < v->righe_elint().size(); ++i) nuove_difesa += v->righe_elint()[i].radar >= 0;
    CHECK(nuove_difesa == 0);
    // l'analisi: una voce per radar, l'ellisse fra 2 e 30 km, la verità dentro
    const auto an = analisi_elint(v->righe_elint(), v->dati_rakurs(), v->seme_sortita());
    REQUIRE_FALSE(an.empty());
    for (const auto& a : an) {
        CHECK(a.a_km >= v->dati_rakurs().elint.minimo_km);
        CHECK(a.a_km <= 30.0);
        CHECK(a.dentro());
    }
}

TEST_CASE("rakurs 1.2.0: AUTO riprende coi sensori scelti sopra i punti B del piano, e apre e chiude le finestrelle da sé") {
    const double lat = 50.52, lon = 10.45;
    auto v = con_rakurs_in_volo(400.0, 12.0, lat, lon);
    // un punto B 8 km più a est, sulla rotta
    double x = 0.0, y = 0.0;
    v->terreno().metri(lat, lon, x, y);
    v->imposta_rotta({{"1", x + 2000.0, y, -1.0, 1}, {"B", x + 8000.0, y, -1.0, 2}, {"U", x + 30000.0, y, -1.0, 3}}, 1000.0);
    ric(*v, 6, in_quota());   // AUTO
    ric(*v, 3, in_quota());   // l'IR, scelto per AUTO
    CHECK(v->rakurs_automatico());
    CHECK(v->rakurs_scelto(SensoreRakurs::ir));
    CHECK_FALSE(v->rakurs_in_ripresa(SensoreRakurs::ir));
    CHECK(v->finestrelle_rakurs() == 0.0);
    bool aperte_prima = false, ripreso = false;
    double t_aperte = -1.0, t_ripresa = -1.0, t_chiuse = -1.0;
    for (int i = 0; i < 60 * 60 && t_chiuse < 0.0; ++i) {
        v->passo(in_quota(), DT_R);
        if (v->finestrelle_rakurs() > 0.0 && t_aperte < 0.0) t_aperte = v->tempo();
        if (v->rakurs_in_ripresa(SensoreRakurs::ir) && t_ripresa < 0.0) {
            t_ripresa = v->tempo();
            aperte_prima = v->finestrelle_rakurs() >= 1.0;
        }
        ripreso = ripreso || v->rakurs_in_ripresa(SensoreRakurs::ir);
        if (ripreso && !v->rakurs_in_ripresa(SensoreRakurs::ir) && v->finestrelle_rakurs() == 0.0) t_chiuse = v->tempo();
    }
    MESSAGE("AUTO: finestrelle aperte a ", t_aperte, " s, IR in ripresa a ", t_ripresa, " s, tutto chiuso a ", t_chiuse, " s; ", v->fotogrammi_rakurs().size(), " fotogrammi");
    CHECK(t_aperte > 0.0);
    CHECK(t_aperte < t_ripresa);
    CHECK(aperte_prima);
    CHECK(t_chiuse > t_ripresa);
    CHECK_FALSE(v->fotogrammi_rakurs().empty());
    for (const auto& f : v->fotogrammi_rakurs()) CHECK(f.sensore == SensoreRakurs::ir);
    // il tasto FIN con AUTO: le finestrelle le comanda lui
    ric(*v, 5, in_quota());
    CHECK(nel_registro_r(*v, "LE COMANDA AUTO"));
}

TEST_CASE("rakurs 1.2.0: «Porta aperta» col pilota di prova, impronta 6A78DFAAD2A08B30; col Rakurs i fotogrammi, le strisce e l'ELINT uguali nel replay") {
    // senza il Rakurs, a regola accesa e spenta: il volo di sempre
    for (const bool regola : {true, false}) {
        auto m = std::make_unique<ScenaMissione>(DATI_R, DATI_R + "/missioni/porta_aperta.toml");
        PilotaProva::regole(m->opzioni_gioco().regole);
        m->opzioni_gioco().regole.rakurs_106 = regola;
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT_R);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_R);
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        CHECK(m->passi() == 28776u);
        CHECK(m->impronta() == 0x6A78DFAAD2A08B30ull);
        CHECK(m->missione().esito() == EsitoMissione::parziale);
        CHECK(m->missione().voto() == 3);
        CHECK(m->volo().fotogrammi_rakurs().empty());
        MESSAGE("«Porta aperta», regola rakurs_106 ", regola ? "accesa" : "spenta", ": impronta ", esa_r(m->impronta()));
        if (regola) {
            // un nastro della 1.1.0 rigiocato: la regola si spegne, e il volo resta quello
            RegistroComandi n = RegistroComandi::da_byte(m->registro().in_byte());
            n.testa.versione = "1.1.0";
            ScenaReplay r(DATI_R, n);
            r.completa();
            CHECK_FALSE(r.divergenza());
            CHECK_FALSE(r.dal_vivo().opzioni_gioco().regole.rakurs_106);
            CHECK(r.dal_vivo().opzioni_gioco().regole.fkp_105);
        }
    }
    // col Rakurs nella B1 (la KAB resta nella B2: il pilota di prova attacca solo con due KAB, e qui passa sopra B senza sganciare): a 25 s ELINT e
    // panoramica a mano con le finestrelle aperte; a 100 s finestrelle chiuse e panoramica spenta, poi AUTO con l'IR sopra B
    auto m = std::make_unique<ScenaMissione>(DATI_R, DATI_R + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->carico_scelto() = CaricoMissione::da_testo(m->carico_scelto().in_testo() + "B1=rakurs\n");
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_R);
    REQUIRE(m->volo().rakurs_a_bordo());
    const std::vector<std::pair<int, std::vector<int>>> ric_tasti{{25 * 60, {4, 0, 5}}, {100 * 60, {5, 0, 6, 3}}};
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco k = pilota.comandi(m->volo(), m->missione());
        for (const auto& [passo, tasti] : ric_tasti) {
            const int q = i - passo, n = static_cast<int>(tasti.size());
            if (q == 0) k.pagina_stato = true;
            else if (q == 1) k.mfd_tasto = 9;
            else if (q >= 2 && q < 2 + n) k.mfd_tasto = tasti[static_cast<std::size_t>(q - 2)];
            else if (q == 2 + n) k.mfd_tasto = 7;
        }
        m->passo(k, DT_R);
    }
    const auto& v = m->volo();
    int pan = 0, ir = 0;
    for (const auto& f : v.fotogrammi_rakurs()) (f.sensore == SensoreRakurs::panoramica ? pan : ir) += f.sensore != SensoreRakurs::obliqua;
    MESSAGE("«Porta aperta» col Rakurs: ", m->passi(), " passi, impronta ", esa_r(m->impronta()), ", esito ", static_cast<int>(m->missione().esito()), "; ", pan, " fotogrammi della panoramica, ", ir, " dell'IR, ",
            v.strisce_rakurs().size(), " tratti di striscia, ", v.righe_elint().size(), " righe ELINT");
    CHECK(pan > 50);
    CHECK(v.righe_elint().size() > 10u);
    CHECK(nel_registro_r(v, "FINESTRELLE APERTE"));
    CHECK(nel_registro_r(v, "FINESTRELLE CHIUSE"));
    if (const char* q = std::getenv("PRIZRAK_NASTRO_106")) m->registro().salva(q);
    const RegistroComandi nastro = RegistroComandi::da_byte(m->registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    CHECK(nastro.testa.carico.find("B1=rakurs") != std::string::npos);
    ScenaReplay r(DATI_R, nastro);
    r.completa();
    CHECK_FALSE(r.divergenza());
    r.salta(r.durata());
    r.completa();
    const auto& w = r.dal_vivo().volo();
    CHECK(w.fotogrammi_rakurs().size() == v.fotogrammi_rakurs().size());
    CHECK(w.strisce_rakurs().size() == v.strisce_rakurs().size());
    CHECK(w.righe_elint().size() == v.righe_elint().size());
    int diversi = 0;
    for (std::size_t i = 0; i < std::min(w.fotogrammi_rakurs().size(), v.fotogrammi_rakurs().size()); ++i) {
        const auto &a = v.fotogrammi_rakurs()[i], &b = w.fotogrammi_rakurs()[i];
        diversi += a.passo != b.passo || a.sensore != b.sensore || a.grado != b.grado || a.grigi != b.grigi || a.oggetti.size() != b.oggetti.size() || a.difetti != b.difetti;
    }
    CHECK(diversi == 0);
}

TEST_CASE("rakurs 1.2.0, le istantanee per la consegna (solo con PRIZRAK_FOTO_106=cartella): la pagina RIC, le strisce, la panoramica, l'IR di notte, l'ELINT") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_106");
    if (!cartella) return;
    const std::string dove = cartella;
    // l'HPI della sezione A di «Porta aperta» e un punto 4 km a ovest, da cui si vola verso est, sopra la batteria
    const double lat = 50.18 + 56.6 / 111320.0, lon_hpi = 10.10 - 28.3 / (111320.0 * std::cos(50.18 * G_R));
    const double lon0 = lon_hpi - 4000.0 / (111320.0 * std::cos(50.18 * G_R));
    // i tasti della pagina RIC come li preme il pilota: STAT, PAG, i tasti, e la pagina resta
    const auto premi = [](ScenaMissione& m, const std::vector<int>& tasti) {
        ComandiBanco c = in_quota();
        c.pagina_stato = true;
        m.passo(c, DT_R);
        c = in_quota(), c.mfd_tasto = 9;
        m.passo(c, DT_R);
        for (const int k : tasti) {
            c = in_quota(), c.mfd_tasto = k;
            m.passo(c, DT_R);
        }
    };
    const auto vola = [](ScenaMissione& m, int passi) {
        for (int i = 0; i < passi && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(in_quota(), DT_R);
    };
    const auto al_debriefing = [](ScenaMissione& m) {
        ComandiBanco f = in_quota();
        f.fine_missione = true;
        for (int i = 0; i < 600 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(f, DT_R);
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        m.pagina_debriefing(ScenaMissione::PAGINA_FOTO);
    };
    const auto con_piu_oggetti = [](const VoloProva& v, SensoreRakurs s) {
        int k = 0, meglio = -1, scelto = 0;
        for (const auto& f : v.fotogrammi_rakurs()) {
            if (f.sensore != s) continue;
            if (static_cast<int>(f.oggetti.size()) > meglio) meglio = static_cast<int>(f.oggetti.size()), scelto = k;
            ++k;
        }
        return scelto;
    };
    // di giorno: la cabina con la pagina RIC e le strisce sulla carta da 10 km; poi la pagina FOTO sul fotogramma della panoramica con più oggetti
    {
        auto m = std::make_unique<ScenaMissione>(DATI_R, DATI_R + "/missioni/porta_aperta.toml");
        m->carico_scelto() = CaricoMissione::da_testo(m->carico_scelto().in_testo() + "B1=rakurs\n");
        m->interfaccia_scelta().carta_km = 10;
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT_R);
        m->volo().imposta_partenza(lat, lon0, 300.0, 90.0);
        premi(*m, {4, 0, 5});   // ELINT, panoramica, finestrelle
        vola(*m, 20 * 60);
        Tela t;
        m->volo().disegna(t, 1.0, {});
        t.salva_bmp(dove + "/cabina_pagina_ric.bmp", m->volo().palette());
        ComandiBanco z = in_quota();
        z.clic = {ClicSchermo::Tipo::ingrandisci, MFD_D_X_R + 80, MFD_Y_R + 80};
        m->passo(z, DT_R);
        m->volo().disegna(t, 1.0, {});
        t.salva_bmp(dove + "/pagina_ric_ingrandita.bmp", m->volo().palette());
        z.clic = {ClicSchermo::Tipo::riduci, MFD_D_X_R + 80, MFD_Y_R + 80};
        m->passo(z, DT_R);
        z.clic = {ClicSchermo::Tipo::ingrandisci, 160 + 80, MFD_Y_R + 80};
        m->passo(z, DT_R);
        m->volo().disegna(t, 1.0, {});
        t.salva_bmp(dove + "/strisce_sulla_carta.bmp", m->volo().palette());
        MESSAGE("di giorno: ", m->volo().fotogrammi_rakurs().size(), " fotogrammi, ", m->volo().strisce_rakurs().size(), " tratti di striscia, ", m->volo().righe_elint().size(), " righe ELINT");
        al_debriefing(*m);
        m->rullo_debriefing(1);
        m->foto_debriefing(con_piu_oggetti(m->volo(), SensoreRakurs::panoramica));
        m->disegna(t, 1.0, {});
        t.salva_bmp(dove + "/debriefing_panoramica.bmp", m->palette());
        m->rullo_debriefing(4);
        m->disegna(t, 1.0, {});
        t.salva_bmp(dove + "/debriefing_elint.bmp", m->palette());
        m->pagina_debriefing(0);
        m->disegna(t, 1.0, {});
        t.salva_bmp(dove + "/debriefing_sommario_strisce.bmp", m->palette());
    }
    // di notte: l'IR a righe sopra la batteria, a 400 m
    {
        auto m = std::make_unique<ScenaMissione>(DATI_R, DATI_R + "/missioni/porta_aperta.toml");
        m->carico_scelto() = CaricoMissione::da_testo(m->carico_scelto().in_testo() + "B1=rakurs\n");
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT_R);
        m->volo().imposta_partenza(lat, lon0, 400.0, 90.0);
        m->volo().imposta_sole(290, 23.5, lat, lon_hpi);
        premi(*m, {3, 4, 5});   // IR, ELINT, finestrelle
        vola(*m, 20 * 60);
        MESSAGE("di notte: ", m->volo().fotogrammi_rakurs().size(), " fotogrammi dell'IR");
        al_debriefing(*m);
        m->rullo_debriefing(3);
        m->foto_debriefing(con_piu_oggetti(m->volo(), SensoreRakurs::ir));
        Tela t;
        m->disegna(t, 1.0, {});
        t.salva_bmp(dove + "/debriefing_ir_notte.bmp", m->palette());
    }
}
