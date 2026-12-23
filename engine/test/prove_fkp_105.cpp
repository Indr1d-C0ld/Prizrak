#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <numbers>
#include <string>
#include <vector>

#include "doctest.h"
#include "fkp.hpp"
#include "grafica/tela.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 105 (regola fkp_105; docs/07 §6 «Nodo 105»; docs/05 §2.1 e §3; dossier 40 §2.1, §4.3, R1–R4, R18): il fotoregistratore della
// torretta (ФКП) e la fisica dell'immagine. Le prove: i dati e le formule; i tre modi e la raffica; la pellicola che finisce; il segno sul
// nastro; il grado che cala con la distanza, il mosso, la foschia e la notte in TV, e tiene in termico; l'esca fredda; i fotogrammi uguali
// nel volo e nel replay; «Porta aperta» con l'impronta di sempre e i nastri di prima senza fotoregistratore.
namespace {
const std::string DATI_F = PRIZRAK_DATI;
constexpr double DT_F = 1.0 / 60.0;
constexpr int MFD_D_X_F = 480, MFD_Y_F = 372;   // la zona dell'MFD destro nella vista frontale (come prove_mfd)

std::string esa_f(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

void passi_f(VoloProva& v, int n, ComandiBanco c = {}) {
    for (int i = 0; i < n; ++i) v.passo(c, DT_F);
}

void tasto_d(VoloProva& v, int k) {
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, MFD_D_X_F + 20 + (k % 5) * 25 + 9, MFD_Y_F + (k < 5 ? 16 : 152)};
    v.passo(c, DT_F);
}

const Istanza* hpi_f(const VoloProva& v) {
    for (const auto& e : v.difesa()->elementi())
        if (e.nome == "HPI della sezione A") return &v.difesa()->istanze()[e.istanza];
    return nullptr;
}

// L'aereo `distanza_m` a ovest dell'HPI della sezione A, verso est, a `quota_m` sul terreno; la torretta fuori e stabilizzata sull'HPI.
// L'automatico spento, se chiesto, dal tasto ФКП della pagina REG
std::unique_ptr<VoloProva> davanti_hpi(double distanza_m, double quota_m, bool automatico = false) {
    auto v = std::make_unique<VoloProva>(DATI_F);
    REQUIRE(v->difesa());
    const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - distanza_m) / (111320.0 * std::cos(50.18 * std::numbers::pi / 180.0));
    v->imposta_partenza(lat, lon, quota_m, 90.0);
    if (!automatico) {
        v->scegli_pagina(1, VoloProva::REG);
        tasto_d(*v, 3);
        REQUIRE_FALSE(v->fkp_automatico());
    }
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v->passo(c, DT_F);
    const Istanza* h = hpi_f(*v);
    REQUIRE(h);
    v->punta_torretta_su(h->x, h->y, h->z);
    c = {};
    c.volo.quota = true;
    passi_f(*v, 4 * 60 + 2, c);
    REQUIRE(v->torretta_fuori());
    return v;
}

// «Porta aperta» col pilota di prova; `scatti` aggiunge K a certi secondi (uno da solo, una serie tenuta), che non toccano il volo
std::unique_ptr<ScenaMissione> porta_aperta_f(bool regola, bool scatti) {
    auto m = std::make_unique<ScenaMissione>(DATI_F, DATI_F + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.fkp_105 = regola;
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_F);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco k = pilota.comandi(m->volo(), m->missione());
        const double t = m->volo().tempo();
        if (scatti) k.scatto = (t >= 120.0 && t < 120.2) || (t >= 135.0 && t < 139.5) || (t >= 300.0 && t < 300.1);
        m->passo(k, DT_F);
    }
    return m;
}

int quanti(const std::vector<FotogrammaFkp>& f, ModoFkp m) {
    return static_cast<int>(std::count_if(f.begin(), f.end(), [m](const FotogrammaFkp& x) { return x.modo == m; }));
}
}  // namespace

TEST_CASE("fkp 1.1.0: i dati (700 fotogrammi, posa 1/20 s, la raffica a 8–10 al secondo) e le formule del dettaglio e del grado") {
    const DatiFkp d = DatiFkp::carica(DATI_F + "/sensori/fkp.toml");
    CHECK(d.fotogrammi == 700);
    CHECK(d.posa_s == doctest::Approx(0.05));
    CHECK(d.raffica_hz >= 8.0);
    CHECK(d.raffica_hz <= 10.0);
    CHECK(d.raffica_dopo_s == doctest::Approx(2.0));
    CHECK(d.serie_s == doctest::Approx(1.0));
    CHECK(d.automatico_s == doctest::Approx(1.75));
    CHECK(d.automatico_aggancio_s == doctest::Approx(1.0));
    CHECK(d.automatico);
    REQUIRE(d.classi.size() >= 8);
    CHECK(d.classe("BCC con l'ICC", "", false).nome == "posto_comando");
    CHECK(d.classe("AN/MPQ-46 HPI", "radar", false).nome == "radar");
    CHECK(d.classe("lanciatore M192", "lanciatore", false).nome == "rampe");
    CHECK(d.classe("camion", "veicolo", true).nome == "mezzi_marcia");
    CHECK(d.classe("camion", "veicolo", false).nome == "mezzi_fermi");
    CHECK(d.classe("qualcosa", "", false).nome == "oggetto");
    CHECK(d.e_rete("Rete mimetica 20 × 20"));
    // una coppia di righe: 2 × campo verticale / righe × distanza. La TV ×3,5 (4,7° × 0,75, 400 righe) a 1000 m: 0,31 m; sul terreno a 30° il doppio
    CHECK(grd_perpendicolare(1000.0, 4.7 * 0.75, 400.0) == doctest::Approx(0.3076).epsilon(0.002));
    CHECK(grd_suolo(0.3076, 30.0) == doctest::Approx(0.6152).epsilon(0.002));
    // il mosso si somma in quadratura, il contrasto sotto 0,3 allarga, sotto 0,02 non resta niente
    CHECK(grd_efficace(0.3, 0.4, 0.5, d) == doctest::Approx(0.5));
    CHECK(grd_efficace(0.3, 0.0, 0.075, d) == doctest::Approx(0.6));
    CHECK_FALSE(std::isfinite(grd_efficace(0.3, 0.0, 0.01, d)));
    // il grado cala col dettaglio; 0 se non resta niente
    int prima = 10;
    for (const double g : {0.05, 0.15, 0.3, 0.6, 1.0, 2.0, 3.5, 6.0, 12.0}) {
        const int k = grado_leggibilita(g, d);
        CHECK(k <= prima);
        CHECK(k >= 1);
        prima = k;
    }
    CHECK(grado_leggibilita(0.05, d) == 9);
    CHECK(grado_leggibilita(12.0, d) == 1);
    CHECK(grado_leggibilita(std::numeric_limits<double>::infinity(), d) == 0);
    // un carro di 2,3 m: rilevato a 2 m, riconosciuto a 0,4, identificato a 0,2; mimetizzato, a 0,2 solo riconosciuto
    const ClasseFkp& mezzi = d.classe("carro", "veicolo", false);
    CHECK(lettura_oggetto(2.3, 3.0, mezzi, false, d) == LetturaFkp::niente);
    CHECK(lettura_oggetto(2.3, 2.0, mezzi, false, d) == LetturaFkp::rilevato);
    CHECK(lettura_oggetto(2.3, 0.4, mezzi, false, d) == LetturaFkp::riconosciuto);
    CHECK(lettura_oggetto(2.3, 0.2, mezzi, false, d) == LetturaFkp::identificato);
    CHECK(lettura_oggetto(2.3, 0.2, mezzi, true, d) == LetturaFkp::riconosciuto);
}

TEST_CASE("fkp 1.1.0: K scatta uno, tenuto uno al secondo; l'automatico agganciato uno al secondo; la raffica allo sgancio; la pellicola finisce e lo dice") {
    auto v = davanti_hpi(4000.0, 1500.0);
    CHECK(v->fotogrammi_fkp().empty());
    CHECK(v->pellicola_fkp() == 700);
    // uno: premuto per un passo
    ComandiBanco c;
    c.volo.quota = true;
    c.scatto = true;
    v->passo(c, DT_F);
    c.scatto = false;
    passi_f(*v, 60, c);
    REQUIRE(v->fotogrammi_fkp().size() == 1u);
    CHECK(v->fotogrammi_fkp()[0].modo == ModoFkp::singolo);
    CHECK(v->fotogrammi_fkp()[0].numero == 1);
    CHECK(v->pellicola_fkp() == 699);
    // tenuto 3,5 s: uno alla pressione e tre della serie
    c.scatto = true;
    passi_f(*v, 210, c);
    c.scatto = false;
    passi_f(*v, 60, c);
    const auto& f = v->fotogrammi_fkp();
    REQUIRE(f.size() == 5u);
    CHECK(quanti(f, ModoFkp::singolo) == 2);
    CHECK(quanti(f, ModoFkp::serie) == 3);
    CHECK(f[2].t - f[1].t == doctest::Approx(1.0).epsilon(0.02));
    CHECK(f[4].t - f[3].t == doctest::Approx(1.0).epsilon(0.02));
    // il fotogramma è lo schermo della torretta: 200 × 150, 16 grigi, non tutto uguale
    CHECK(f[0].w == 200);
    CHECK(f[0].h == 150);
    REQUIRE(f[0].grigi.size() == 200u * 150u);
    CHECK(*std::max_element(f[0].grigi.begin(), f[0].grigi.end()) <= 15);
    CHECK(*std::max_element(f[0].grigi.begin(), f[0].grigi.end()) > *std::min_element(f[0].grigi.begin(), f[0].grigi.end()));
    // il segno sul nastro: il registratore gira, il fotogramma tiene il punto
    CHECK(v->nastro_acceso());
    CHECK(f[0].nastro_s >= 0.0);
    // dentro il riquadro c'è l'HPI, a circa la distanza del centro. A 2,3 km nel campo largo (16°) una coppia di righe è 3,5 m: l'HPI non si
    // stacca; nel campo medio (4,7°, ×3,5) sì
    const auto hpi_in = [](const FotogrammaFkp& x) { return std::find_if(x.oggetti.begin(), x.oggetti.end(), [](const OggettoFkp& o) { return o.nome == "HPI della sezione A"; }); };
    const auto hpi = hpi_in(f[0]);
    REQUIRE(hpi != f[0].oggetti.end());
    CHECK(hpi->classe == "radar");
    CHECK(hpi->distanza_m == doctest::Approx(f[0].distanza_m).epsilon(0.05));
    CHECK(f[0].campo_gradi == doctest::Approx(16.0));
    CHECK(hpi->lettura == LetturaFkp::niente);
    {
        ComandiBanco s;
        s.volo.quota = true;
        s.campo_stretto = true;
        v->passo(s, DT_F);
        s.campo_stretto = false;
        passi_f(*v, 30, s);
        const FotogrammaFkp stretto = v->fotogramma_fkp(ModoFkp::singolo, false);
        CHECK(stretto.campo_gradi == doctest::Approx(4.7));
        const auto h16 = hpi_in(stretto);
        REQUIRE(h16 != stretto.oggetti.end());
        MESSAGE("l'HPI a ", h16->distanza_m, " m: nel campo largo ", hpi->grd_m, " m, ", std::string(nome_lettura(hpi->lettura)), "; nel campo ×3,5 ", h16->grd_m, " m, ", std::string(nome_lettura(h16->lettura)));
        CHECK(h16->grd_m < hpi->grd_m * 0.3);
        CHECK(h16->lettura != LetturaFkp::niente);
        s.campo_largo = true;
        v->passo(s, DT_F);
        REQUIRE(v->campo_vista() == doctest::Approx(16.0));
    }
    // col registratore fermo, niente segno
    v->scegli_pagina(1, VoloProva::REG);
    tasto_d(*v, 0);
    REQUIRE_FALSE(v->nastro_acceso());
    c.scatto = true;
    v->passo(c, DT_F);
    c.scatto = false;
    v->passo(c, DT_F);
    REQUIRE(v->fotogrammi_fkp().size() == 6u);
    CHECK(v->fotogrammi_fkp().back().nastro_s < 0.0);
    // l'automatico, riacceso: agganciata uno al secondo
    tasto_d(*v, 3);
    REQUIRE(v->fkp_automatico());
    const std::size_t prima = v->fotogrammi_fkp().size();
    passi_f(*v, 5 * 60, c);
    const int automatici = static_cast<int>(v->fotogrammi_fkp().size() - prima);
    CHECK(automatici >= 5);
    CHECK(automatici <= 6);
    CHECK(v->fotogrammi_fkp().back().modo == ModoFkp::automatico);
    // la pellicola che finisce: due fotogrammi, poi niente, e lo dice una volta per la fine e una per il tasto premuto a vuoto
    tasto_d(*v, 3);
    REQUIRE_FALSE(v->fkp_automatico());
    v->pellicola_per_prova(2);
    const std::size_t n0 = v->fotogrammi_fkp().size();
    for (int k = 0; k < 3; ++k) {
        c.scatto = true;
        v->passo(c, DT_F);
        c.scatto = false;
        passi_f(*v, 20, c);
    }
    CHECK(v->fotogrammi_fkp().size() == n0 + 2);
    CHECK(v->pellicola_fkp() == 0);
    int finita = 0;
    for (const auto& r : v->registro()) finita += r.testo.find("PELLICOLA FINITA") != std::string::npos;
    CHECK(finita == 2);
}

TEST_CASE("fkp 1.1.0: lo sgancio fa partire la raffica, 9 al secondo fino a 2 s dopo") {
    auto v = davanti_hpi(7500.0, 2200.0);
    ComandiBanco c;
    c.baie = true;
    v->passo(c, DT_F);
    c = {};
    bool sganciata = false;
    for (int i = 0; i < 60 * 30 && !sganciata; ++i) {
        const auto sc = v->scarto_sgancio();
        c.sgancio = v->baie_aperte() && sc && *sc >= 0.0;
        v->passo(c, DT_F);
        sganciata = !v->bombe().empty();
    }
    REQUIRE(sganciata);
    c = {};
    passi_f(*v, 3 * 60, c);
    const auto& f = v->fotogrammi_fkp();
    const int raffica = quanti(f, ModoFkp::raffica);
    MESSAGE("raffica allo sgancio: ", raffica, " fotogrammi");
    CHECK(raffica >= 17);
    CHECK(raffica <= 20);
    std::vector<double> t;
    for (const auto& x : f)
        if (x.modo == ModoFkp::raffica) t.push_back(x.t);
    REQUIRE(t.size() >= 2u);
    CHECK((t.back() - t.front()) == doctest::Approx(2.0).epsilon(0.1));
    for (std::size_t i = 1; i < t.size(); ++i) CHECK(t[i] - t[i - 1] <= 0.12);
}

TEST_CASE("fkp 1.1.0: il grado cala con la distanza, col mosso, con la foschia e di notte in TV; in termico di notte tiene") {
    // la distanza: la stessa geometria, più lontano
    std::vector<int> gradi;
    std::vector<double> grd;
    for (const double dist : {2000.0, 5000.0, 10000.0}) {
        auto v = davanti_hpi(dist, dist * 0.35);
        const FotogrammaFkp f = v->fotogramma_fkp(ModoFkp::singolo, false);
        REQUIRE_FALSE(f.cielo);
        MESSAGE("a ", dist, " m: centro a ", f.distanza_m, " m, coppia di righe ", f.grd_perp_m, " m, mosso ", f.mosso_m, " m, contrasto ", f.contrasto, ", resta ", f.grd_m, " m, grado ", f.grado);
        gradi.push_back(f.grado);
        grd.push_back(f.grd_m);
    }
    CHECK(grd[0] < grd[1]);
    CHECK(grd[1] < grd[2]);
    CHECK(gradi[0] > gradi[2]);
    CHECK(gradi[0] >= gradi[1]);
    // il mosso: la stessa scena con la torretta ferma rispetto all'aereo (in avanti e in basso), bassa e veloce, contro la torretta stabilizzata
    {
        auto v = davanti_hpi(3000.0, 300.0);
        const FotogrammaFkp ferma_sul_punto = v->fotogramma_fkp(ModoFkp::singolo, false);
        ComandiBanco c;
        c.volo.quota = true;
        auto w = davanti_hpi(3000.0, 300.0);
        c.asservire = true;   // a riposo: avanti e in basso, ferma sull'aereo
        w->passo(c, DT_F);
        c.asservire = false;
        passi_f(*w, 90, c);
        REQUIRE(w->guarda_avanti());
        const FotogrammaFkp libera = w->fotogramma_fkp(ModoFkp::singolo, false);
        // il grado della stessa scena senza il mosso: quello che la posa ha tolto
        const DatiFkp& d = w->dati_fkp();
        const int fermo = grado_leggibilita(grd_efficace(std::sqrt(libera.grd_perp_m * libera.grd_suolo_m), 0.0, libera.contrasto, d), d);
        MESSAGE("mosso: stabilizzata ", ferma_sul_punto.mosso_m, " m (grado ", ferma_sul_punto.grado, "), ferma sull'aereo ", libera.mosso_m, " m a ", libera.distanza_m, " m (grado ", libera.grado, ", senza mosso sarebbe ", fermo, ")");
        CHECK(ferma_sul_punto.mosso_m < 0.05);
        CHECK(libera.mosso_m > 1.0);
        CHECK(libera.grado < fermo);
    }
    // la foschia: la stessa scena con 4 km di visibilità
    {
        auto v = davanti_hpi(5000.0, 1500.0);
        const FotogrammaFkp chiaro = v->fotogramma_fkp(ModoFkp::singolo, false);
        StatoMeteo m;
        m.visibilita_m = 4000.0;
        v->imposta_meteo(m);
        passi_f(*v, 2);
        const FotogrammaFkp nebbioso = v->fotogramma_fkp(ModoFkp::singolo, false);
        MESSAGE("foschia: contrasto ", chiaro.contrasto, " → ", nebbioso.contrasto, ", grado ", chiaro.grado, " → ", nebbioso.grado);
        CHECK(nebbioso.contrasto < chiaro.contrasto * 0.3);
        CHECK(nebbioso.grado < chiaro.grado);
    }
    // la notte: la TV non tiene niente, il termico pronto sì
    {
        auto v = davanti_hpi(2000.0, 600.0);
        v->imposta_sole(290, 11.0, 50.2, 10.1);
        passi_f(*v, 2);
        const FotogrammaFkp giorno = v->fotogramma_fkp(ModoFkp::singolo, false);
        v->imposta_sole(290, 23.5, 50.2, 10.1);
        passi_f(*v, 2);
        const FotogrammaFkp notte_tv = v->fotogramma_fkp(ModoFkp::singolo, false);
        v->cambia_canale();
        v->cambia_canale();
        REQUIRE(v->canale_ir());
        v->termico_pronto_per_prova();
        passi_f(*v, 2);
        REQUIRE(v->ir_pronto());
        const FotogrammaFkp notte_ir = v->fotogramma_fkp(ModoFkp::singolo, false);
        MESSAGE("giorno TV grado ", giorno.grado, " (", giorno.lux, " lux); notte TV grado ", notte_tv.grado, " (", notte_tv.lux, " lux, contrasto ", notte_tv.contrasto, "); notte IR grado ", notte_ir.grado,
                " (contrasto ", notte_ir.contrasto, ", coppia ", notte_ir.grd_perp_m, " m)");
        CHECK(giorno.grado >= 2);
        CHECK(notte_tv.grado == 0);
        CHECK(notte_ir.canale == 2);
        CHECK(notte_ir.grado >= 1);
        CHECK(notte_ir.contrasto > 0.3);
        const auto hpi = std::find_if(notte_ir.oggetti.begin(), notte_ir.oggetti.end(), [](const OggettoFkp& o) { return o.nome == "HPI della sezione A"; });
        REQUIRE(hpi != notte_ir.oggetti.end());
        CHECK(hpi->lettura != LetturaFkp::niente);
        // l'esca: di giorno in TV sembra una batteria; di notte in termico è lamiera fredda, meno contrasto delle macchine accese
        const Istanza* h = hpi_f(*v);
        v->esche_per_prova({{"missione", h->x + 120.0, h->y + 60.0, false}});
        passi_f(*v, 2);
        const FotogrammaFkp con_esca = v->fotogramma_fkp(ModoFkp::singolo, false);
        double esca = -1.0, vera = -1.0;
        int esche = 0;
        for (const OggettoFkp& o : con_esca.oggetti) {
            if (o.esca) ++esche, esca = std::max(esca, o.contrasto);
            if (o.nome == "HPI della sezione A") vera = o.contrasto;
        }
        MESSAGE("esca in termico: contrasto ", esca, " (", esche, " pezzi), l'HPI vero ", vera);
        REQUIRE(esche > 0);
        CHECK(esca < vera);
    }
}

TEST_CASE("fkp 1.1.0: «Porta aperta» col pilota di prova e con K: impronta 6A78DFAAD2A08B30, 28 776 passi, PARZIALE 3; i fotogrammi uguali nel replay; i nastri di prima senza ФКП") {
    const auto a = porta_aperta_f(true, true), b = porta_aperta_f(false, false);
    for (const auto* m : {a.get(), b.get()}) {
        REQUIRE(m->fase() == ScenaMissione::Fase::debriefing);
        CHECK(m->passi() == 28776u);
        CHECK(m->impronta() == 0x6A78DFAAD2A08B30ull);
        CHECK(m->missione().esito() == EsitoMissione::parziale);
        CHECK(m->missione().voto() == 3);
    }
    const auto& f = a->volo().fotogrammi_fkp();
    MESSAGE("«Porta aperta» con K: impronta ", esa_f(a->impronta()), ", ", f.size(), " fotogrammi (", quanti(f, ModoFkp::singolo), " singoli, ", quanti(f, ModoFkp::serie), " in serie, ", quanti(f, ModoFkp::raffica),
            " in raffica, ", quanti(f, ModoFkp::automatico), " automatici); a regola spenta ", b->volo().fotogrammi_fkp().size());
    CHECK(quanti(f, ModoFkp::singolo) == 3);
    CHECK(quanti(f, ModoFkp::serie) == 4);
    CHECK(quanti(f, ModoFkp::raffica) >= 9);
    CHECK(quanti(f, ModoFkp::automatico) > 100);
    CHECK(static_cast<int>(f.size()) + a->volo().pellicola_fkp() == 700);
    CHECK(b->volo().fotogrammi_fkp().empty());
    if (const char* q = std::getenv("PRIZRAK_NASTRO_105")) a->registro().salva(q);
    // il bit 62 sul nastro: K tenuto
    const RegistroComandi nastro = RegistroComandi::da_byte(a->registro().in_byte());
    CHECK(nastro.testa.versione == PRIZRAK_VERSIONE);
    int tenuti = 0;
    for (std::uint32_t i = 0; i < nastro.passi(); ++i) tenuti += nastro.al_passo(i).scatto;
    CHECK(tenuti > 250);
    CHECK(tenuti < 300);
    // il replay rifà gli stessi fotogrammi, punto per punto
    {
        ScenaReplay r(DATI_F, nastro);
        r.completa();   // l'analisi: alla fine il volo ricomincia da capo
        CHECK_FALSE(r.divergenza());
        CHECK(r.dal_vivo().opzioni_gioco().regole.fkp_105);
        r.salta(r.durata());   // e si rivede fino in fondo
        r.completa();
        CHECK(r.dal_vivo().volo().tempo() > 470.0);
        const auto& g = r.dal_vivo().volo().fotogrammi_fkp();
        CHECK(g.size() == f.size());
        int diversi = 0;
        for (std::size_t i = 0; i < std::min(f.size(), g.size()); ++i) {
            const bool diverso = f[i].passo != g[i].passo || f[i].modo != g[i].modo || f[i].grado != g[i].grado || f[i].grigi != g[i].grigi || f[i].oggetti.size() != g[i].oggetti.size() ||
                                 f[i].nastro_s != g[i].nastro_s;
            if (diverso && diversi == 0)
                MESSAGE("primo fotogramma diverso: ", i + 1, " al passo ", f[i].passo, " (", std::string(nome_modo(f[i].modo)), ") contro ", g[i].passo, " (", std::string(nome_modo(g[i].modo)), "); grado ", f[i].grado, "/", g[i].grado,
                        ", nastro ", f[i].nastro_s, "/", g[i].nastro_s, ", immagine ", f[i].grigi == g[i].grigi ? "uguale" : "diversa");
            diversi += diverso;
        }
        CHECK(diversi == 0);
    }
    // i nastri di prima della 1.1.0: la regola si spegne, niente fotogrammi, il volo uguale
    for (const char* versione : {"1.0.0", "0.104.1"}) {
        CAPTURE(versione);
        RegistroComandi n = RegistroComandi::da_byte(a->registro().in_byte());
        n.testa.versione = versione;
        ScenaReplay r(DATI_F, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        CHECK_FALSE(r.dal_vivo().opzioni_gioco().regole.fkp_105);
        r.salta(r.durata());
        r.completa();
        CHECK(r.dal_vivo().volo().tempo() > 470.0);
        CHECK(r.dal_vivo().volo().fotogrammi_fkp().empty());
    }
}

TEST_CASE("fkp 1.1.0: il bit 62 del nastro (K tenuto) va e torna; il tasto ФКП della pagina REG e la riga del contatore") {
    RegistroComandi r;
    r.testa.versione = PRIZRAK_VERSIONE;
    r.testa.missione = "porta_aperta";
    ComandiBanco c;
    r.aggiungi(c, {});
    c.scatto = true;
    r.aggiungi(c, {});
    r.aggiungi(c, {});
    c.scatto = false;
    r.aggiungi(c, {});
    const RegistroComandi n = RegistroComandi::da_byte(r.in_byte());
    REQUIRE(n.passi() == 4u);
    CHECK_FALSE(n.al_passo(0).scatto);
    CHECK(n.al_passo(1).scatto);
    CHECK(n.al_passo(2).scatto);
    CHECK_FALSE(n.al_passo(3).scatto);
    // la regola spenta: K non fa niente, l'automatico neppure
    VoloProva v(DATI_F);
    RegoleVolo spente;
    spente.fkp_105 = false;
    v.imposta_regole(spente);
    ComandiBanco k;
    k.scatto = true;
    passi_f(v, 120, k);
    CHECK(v.fotogrammi_fkp().empty());
}

TEST_CASE("fkp 1.1.0, le istantanee per la consegna (solo con PRIZRAK_FOTO_105=cartella): la cabina con la pagina REG e il contatore, un fotogramma di notte al termico") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_105");
    if (!cartella) return;
    const std::string dove = cartella;
    // la cabina davanti all'HPI: l'automatico acceso, qualche scatto, la pagina REG col contatore e le tacche; poi la stessa pagina ingrandita
    {
        auto v = davanti_hpi(4500.0, 1500.0, true);
        ComandiBanco c;
        c.volo.quota = true;
        passi_f(*v, 6 * 60, c);
        c.scatto = true;
        passi_f(*v, 150, c);
        c.scatto = false;
        passi_f(*v, 30, c);
        v->scegli_pagina(1, VoloProva::REG);
        v->passo(c, DT_F);
        MESSAGE("cabina: ", v->fotogrammi_fkp().size(), " fotogrammi, ne restano ", v->pellicola_fkp());
        Tela t;
        v->disegna(t, 1.0, {});
        t.salva_bmp(dove + "/cabina_pagina_reg.bmp", v->palette());
        ComandiBanco z;
        z.clic = {ClicSchermo::Tipo::ingrandisci, MFD_D_X_F + 80, MFD_Y_F + 80};
        z.volo.quota = true;
        v->passo(z, DT_F);
        v->disegna(t, 1.0, {});
        t.salva_bmp(dove + "/pagina_reg_ingrandita.bmp", v->palette());
        v->scegli_pagina(1, VoloProva::TV);
        v->passo(c, DT_F);
        v->disegna(t, 1.0, {});
        t.salva_bmp(dove + "/pagina_tv_ingrandita.bmp", v->palette());
    }
    // di notte al termico, a 2 km dalla batteria: il fotogramma com'è sulla pellicola (16 grigi), e i suoi numeri
    {
        auto v = davanti_hpi(2600.0, 700.0);
        v->imposta_sole(290, 23.5, 50.2, 10.1);
        v->cambia_canale();
        v->cambia_canale();
        v->termico_pronto_per_prova();
        ComandiBanco c;
        c.volo.quota = true;
        passi_f(*v, 10, c);
        c.scatto = true;
        v->passo(c, DT_F);
        REQUIRE_FALSE(v->fotogrammi_fkp().empty());
        const FotogrammaFkp& f = v->fotogrammi_fkp().back();
        std::ofstream o(dove + "/fotogramma_notte_termico.pgm", std::ios::binary);
        o << "P5 " << f.w << " " << f.h << " 15\n";
        o.write(reinterpret_cast<const char*>(f.grigi.data()), static_cast<std::streamsize>(f.grigi.size()));
        std::string oggetti;
        for (const OggettoFkp& q : f.oggetti) oggetti += "\n    " + q.nome + ": " + nome_lettura(q.lettura) + ", " + std::to_string(static_cast<int>(q.distanza_m)) + " m";
        MESSAGE("notte al termico: centro a ", f.distanza_m, " m, coppia ", f.grd_perp_m, " m, contrasto ", f.contrasto, ", grado ", f.grado, oggetti);
    }
}
