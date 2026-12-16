#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <map>
#include <memory>
#include <numbers>
#include <set>
#include <string>
#include <vector>

#include "doctest.h"
#include "fascicolo_bersaglio.hpp"
#include "fkp.hpp"
#include "grafica/tela.hpp"
#include "pilota_prova.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "tavolo_luminoso.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Nodo 108 (regola tavolo_108; docs/07 §6 «Nodo 108»; docs/05 §7, §8.1, §12; dossier 40 §4, §5, R14, R19, R20, R24, R25, R28): il rientro, il
// tavolo luminoso e il valore dell'informazione. Le prove: il salto dello sviluppo e l'orologio fermo; le lenti che non inventano il dettaglio;
// la marcatura giusta, sbagliata, l'esca presa per vera, oltre il grado, il conteggio col 10 %; l'interprete che sbaglia come deve; il valore con
// ogni fattore, nuovo contro noto, la tempestività; le marche conservate e rilette uguali; «Porta aperta» con l'impronta, l'esito e il voto di sempre.
namespace {
const std::string DATI_T = PRIZRAK_DATI;
constexpr double DT_T = 1.0 / 60.0;

std::string esa_t(std::uint64_t h) {
    char s[24];
    std::snprintf(s, sizeof s, "%016llX", static_cast<unsigned long long>(h));
    return s;
}

DatiFkp dati_fkp_t() { return DatiFkp::carica(DATI_T + "/sensori/fkp.toml"); }
DatiTavolo dati_t() { return DatiTavolo::carica(DATI_T + "/sensori/tavolo.toml"); }

OggettoFkp oggetto(const std::string& chi, const std::string& modello, const std::string& classe, double u, double v, LetturaFkp l, bool esca = false, double x = 0.0, double y = 0.0) {
    OggettoFkp o;
    o.chi = chi, o.nome = modello, o.modello = modello, o.classe = classe, o.u = u, o.v = v, o.lettura = l, o.esca = esca, o.x = x, o.y = y;
    o.dimensione_m = 3.0, o.px_m = 1.0, o.grd_m = 0.3;
    return o;
}

FotoTavolo foto_di(const std::vector<OggettoFkp>& ogg, int indice = 0, int grado = 5, double t = 100.0) {
    FotoTavolo f;
    f.indice = indice, f.numero = indice + 1, f.grado = grado, f.t = t, f.w = 200, f.h = 150, f.oggetti = &ogg;
    return f;
}

void passi_t(VoloProva& v, int n, ComandiBanco c = {}) {
    for (int i = 0; i < n; ++i) v.passo(c, DT_T);
}

const Istanza* hpi_t(const VoloProva& v) {
    for (const auto& e : v.difesa()->elementi())
        if (e.nome == "HPI della sezione A") return &v.difesa()->istanze()[e.istanza];
    return nullptr;
}

// come davanti_hpi delle prove del nodo 105: l'aereo a ovest dell'HPI della sezione A, la torretta fuori e ferma su di lui
std::unique_ptr<VoloProva> davanti_hpi_t(double distanza_m, double quota_m) {
    auto v = std::make_unique<VoloProva>(DATI_T);
    REQUIRE(v->difesa());
    const double lat = 50.18 + 56.6 / 111320.0, lon = 10.10 + (-28.3 - distanza_m) / (111320.0 * std::cos(50.18 * std::numbers::pi / 180.0));
    v->imposta_partenza(lat, lon, quota_m, 90.0);
    ComandiBanco c;
    c.volo.quota = true;
    c.torretta = true;
    v->passo(c, DT_T);
    const Istanza* h = hpi_t(*v);
    REQUIRE(h);
    v->punta_torretta_su(h->x, h->y, h->z);
    c = {};
    c.volo.quota = true;
    passi_t(*v, 4 * 60 + 2, c);
    REQUIRE(v->torretta_fuori());
    return v;
}

std::unique_ptr<ScenaMissione> porta_aperta_t(bool regola) {
    auto m = std::make_unique<ScenaMissione>(DATI_T, DATI_T + "/missioni/porta_aperta.toml");
    PilotaProva::regole(m->opzioni_gioco().regole);
    m->opzioni_gioco().regole.tavolo_108 = regola;
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_T);
    PilotaProva pilota;
    for (int i = 0; i < 60 * 900 && m->fase() == ScenaMissione::Fase::volo; ++i) m->passo(pilota.comandi(m->volo(), m->missione()), DT_T);
    return m;
}

// un fronte d'un tasto, come lo dà la tastiera: premuto e lasciato
void premi(ScenaMissione& m, ComandiBanco c) {
    m.passo(c, DT_T);
    m.passo({}, DT_T);
}
ComandiBanco tasto(int k) {
    ComandiBanco c;
    c.mfd_tasto = k;
    return c;
}
ComandiBanco freccia(int dx, int dy) {
    ComandiBanco c;
    c.volo.dir_x = dx, c.volo.dir_y = dy;
    return c;
}
ComandiBanco clic(int x, int y) {
    ComandiBanco c;
    c.clic = {ClicSchermo::Tipo::sinistro, x, y};
    return c;
}
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}

}  // namespace

TEST_CASE("tavolo 1.4.0: i dati, il salto dello sviluppo dal seme (30–60 min) e i tempi veri del rientro; il foglio sovietico e il quadrato") {
    const DatiTavolo d = dati_t();
    CHECK(d.laboratorio_min == 60.0);
    CHECK(d.sviluppo_min[0] == 30.0);
    CHECK(d.sviluppo_min[1] == 60.0);
    CHECK(d.ingrandimenti == std::vector<int>{2, 4, 8, 10});
    CHECK(d.con_scala == 10);
    CHECK(d.tolleranza == doctest::Approx(0.10));
    CHECK(d.peso("batteria_ihawk") == 2.0);
    CHECK(d.peso("aeroporto_elicotteri") == 3.0);
    CHECK(d.peso("colonna") == 1.0);
    std::set<int> sviluppi;
    for (std::uint64_t seme = 1; seme <= 400; ++seme) {
        const TempiRientro t = tempi_rientro(40000.0, seme, d);
        CHECK(t.equipaggio_s == doctest::Approx(40000.0 + 20 * 60));
        CHECK(t.laboratorio_s == doctest::Approx(40000.0 + 3600));
        CHECK(t.negativo_s >= t.laboratorio_s + 12 * 60 - 1e-6);
        CHECK(t.negativo_s <= t.laboratorio_s + 15 * 60 + 1e-6);
        CHECK(t.sviluppo_min >= 30.0);
        CHECK(t.sviluppo_min <= 60.0);
        CHECK(t.tavolo_s == doctest::Approx(t.laboratorio_s + t.sviluppo_min * 60.0));
        CHECK(t.comando_s >= t.tavolo_s + 15 * 60 - 1e-6);
        CHECK(t.comando_s <= t.laboratorio_s + 3 * 3600 + 1e-6);
        CHECK(t.comando_s >= t.laboratorio_s + 3600 - 1e-6);
        const TempiRientro u = tempi_rientro(40000.0, seme, d);   // dal seme: la stessa sortita, gli stessi tempi
        CHECK(u.tavolo_s == t.tavolo_s);
        CHECK(u.comando_s == t.comando_s);
        sviluppi.insert(static_cast<int>(t.sviluppo_min));
    }
    CHECK(sviluppi.size() > 20u);   // il salto cambia da una sortita all'altra
    CHECK(ora_hhmm(13 * 3600 + 19 * 60 + 40) == "13:19");
    CHECK(ora_hhmm(86400 + 60) == "00:01");
    // il foglio 1:50 000 di Fulda e di Reiterswiesen: M-32-56, il quarto (А, Б, В, Г) secondo il punto
    CHECK(foglio_50000(50.55, 9.68) == "M-32-56-А");
    CHECK(foglio_50000(50.40, 9.80) == "M-32-56-Г");
    CHECK(foglio_50000(50.18, 10.10) == "M-32-69-А");   // Reiterswiesen: la metà alta e la metà sinistra del foglio 69
    CHECK(quadrato_km(43512.0, 57980.0) == "4357");
    CHECK(quadrato_km(-1500.0, 2000.0) == "9802");
}

TEST_CASE("tavolo 1.4.0: le lenti ingrandiscono i punti del fotogramma e, oltre il suo dettaglio, mostrano la grana: non inventano niente") {
    const int w = 40, h = 30;
    std::vector<std::uint8_t> uniforme(static_cast<std::size_t>(w * h), 8), scacchi(static_cast<std::size_t>(w * h));
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) scacchi[static_cast<std::size_t>(y * w + x)] = static_cast<std::uint8_t>((x + y) % 2 ? 12 : 3);
    // senza grana: ogni punto della lente è un punto del fotogramma, preso tale e quale (il più vicino)
    for (const int ingr : {2, 4, 8, 10}) {
        const auto l = lente(scacchi, w, h, 20.3, 15.3, 2.0, ingr, 30, 1, 0.0, 7);
        std::set<std::pair<int, int>> sorgenti;
        int dentro = 0;
        for (int j = 0; j < 61; ++j)
            for (int i = 0; i < 61; ++i) {
                const std::uint8_t g = l[static_cast<std::size_t>(j * 61 + i)];
                if (g == 255) continue;
                ++dentro;
                const double fu = 20.3 + (i - 30) / (2.0 * ingr), fv = 15.3 + (j - 30) / (2.0 * ingr);
                const int px = static_cast<int>(fu), py = static_cast<int>(fv);
                CHECK(g == scacchi[static_cast<std::size_t>(py * w + px)]);
                sorgenti.insert({px, py});
            }
        // più forte la lente, meno punti del fotogramma dentro: il dettaglio non cresce, cresce il punto
        const double lato = 61.0 / (2.0 * ingr) + 1.0;
        CHECK(static_cast<double>(sorgenti.size()) <= lato * lato);
        CHECK(dentro > 2700);
        MESSAGE("lente ", ingr, "×: ", sorgenti.size(), " punti del fotogramma in ", dentro, " punti dello schermo");
    }
    // con la grana: su un fotogramma uniforme la lente non fa nascere forme, solo il grano di ±7 % (un grigio)
    const DatiTavolo d = dati_t();
    const auto l = lente(uniforme, w, h, 20.0, 15.0, 2.0, 10, 40, 1, d.grana, 99);
    int lontani = 0, diversi = 0;
    for (const std::uint8_t g : l) {
        if (g == 255) continue;
        lontani += std::abs(static_cast<int>(g) - 8) > 1;
        diversi += g != 8;
    }
    CHECK(lontani == 0);
    CHECK(diversi > 0);   // la grana c'è
    // la grana è fissa sulla pellicola: due volte la stessa lente, lo stesso disegno
    CHECK(lente(uniforme, w, h, 20.0, 15.0, 2.0, 10, 40, 1, d.grana, 99) == l);
    // il dettaglio che resta più grosso d'un punto: la media dei vicini, che toglie lo scacco invece di inventarlo
    const auto mossa = lente(scacchi, w, h, 20.0, 15.0, 2.0, 8, 30, 2, 0.0, 7);
    for (const std::uint8_t g : mossa)
        if (g != 255) CHECK((g == 7 || g == 8));
    CHECK(sfocatura_punti(0.5, 0.5) == 1);
    CHECK(sfocatura_punti(1.6, 0.5) == 3);
    CHECK(sfocatura_punti(std::numeric_limits<double>::infinity(), 0.5) == 6);
}

TEST_CASE("tavolo 1.4.0: la marca giusta, sbagliata, l'esca presa per vera, il vero preso per esca, oltre il grado, niente lì; il conteggio col 10 %") {
    const DatiTavolo d = dati_t();
    const DatiFkp df = dati_fkp_t();
    const std::vector<OggettoFkp> ogg{oggetto("d1", "AN/MPQ-46 HPI", "radar", 50, 50, LetturaFkp::identificato), oggetto("d2", "M192", "rampe", 100, 50, LetturaFkp::rilevato),
                                      oggetto("e0", "AN/MPQ-46 HPI", "radar", 150, 50, LetturaFkp::riconosciuto, true)};
    const FotoTavolo f = foto_di(ogg);
    const auto marca = [](double u, double v, LetturaFkp l, std::string classe = {}, std::string tipo = {}, int quanti = 1) {
        MarcaTavolo m;
        m.u = u, m.v = v, m.livello = l, m.classe = std::move(classe), m.tipo = std::move(tipo), m.quanti = quanti;
        return m;
    };
    // giusta, al livello richiesto (riconoscere): +1
    EsitoMarca e = giudica_marca(marca(51, 49, LetturaFkp::riconosciuto, "radar"), f, d, df);
    CHECK(e.giudizio == GiudizioMarca::giusta);
    CHECK(e.punti == doctest::Approx(1.0));
    CHECK_FALSE(e.oltre_il_grado);
    REQUIRE(e.pezzi.size() == 1u);
    CHECK(e.pezzi[0] == "d1");
    // identificata giusta: +1; solo rilevata: metà, perché il compito chiede di riconoscere (R20, la scala del giudizio)
    CHECK(giudica_marca(marca(50, 50, LetturaFkp::identificato, "radar", "AN/MPQ-46 HPI"), f, d, df).punti == doctest::Approx(1.0));
    CHECK(giudica_marca(marca(50, 50, LetturaFkp::rilevato), f, d, df).punti == doctest::Approx(0.5));
    // la classe sbagliata e il tipo sbagliato: −0,5
    e = giudica_marca(marca(50, 50, LetturaFkp::riconosciuto, "rampe"), f, d, df);
    CHECK(e.giudizio == GiudizioMarca::classe_sbagliata);
    CHECK(e.punti == doctest::Approx(-0.5));
    e = giudica_marca(marca(50, 50, LetturaFkp::identificato, "radar", "AN/TPS-43E"), f, d, df);
    CHECK((e.giudizio == GiudizioMarca::tipo_sbagliato || e.giudizio == GiudizioMarca::classe_sbagliata));
    CHECK(e.punti == doctest::Approx(-0.5));
    // oltre il grado: la rampa si poteva solo rilevare; detta «rampa di missili» è giusta, ma vale la metà (fortuna, non lettura)
    e = giudica_marca(marca(100, 50, LetturaFkp::riconosciuto, "rampe"), f, d, df);
    CHECK(e.giudizio == GiudizioMarca::giusta);
    CHECK(e.oltre_il_grado);
    CHECK(e.punti == doctest::Approx(0.5));
    CHECK(e.letto == LetturaFkp::rilevato);
    // l'esca presa per vera: −1; detta esca, giusta; il vero detto esca: −1
    e = giudica_marca(marca(150, 50, LetturaFkp::riconosciuto, "radar"), f, d, df);
    CHECK(e.giudizio == GiudizioMarca::esca_per_vera);
    CHECK(e.punti == doctest::Approx(-1.0));
    CHECK(e.esche_prese == std::vector<std::string>{"e0"});
    e = giudica_marca(marca(150, 50, LetturaFkp::identificato, {}, TIPO_ESCA), f, d, df);
    CHECK(e.giudizio == GiudizioMarca::giusta);
    CHECK(e.oltre_il_grado);   // per dire «è finta» serviva identificare
    CHECK(giudica_marca(marca(50, 50, LetturaFkp::identificato, {}, TIPO_ESCA), f, d, df).giudizio == GiudizioMarca::vero_per_esca);
    // dove non c'è niente: −1
    e = giudica_marca(marca(10, 140, LetturaFkp::rilevato), f, d, df);
    CHECK(e.giudizio == GiudizioMarca::niente);
    CHECK(e.punti == doctest::Approx(-1.0));
    // il conteggio: sotto i dieci il numero esatto; dai dieci il 10 % (R19)
    CHECK(conteggio_giusto(6, 6, d));
    CHECK_FALSE(conteggio_giusto(7, 6, d));
    CHECK(conteggio_giusto(22, 20, d));
    CHECK(conteggio_giusto(18, 20, d));
    CHECK_FALSE(conteggio_giusto(23, 20, d));
    CHECK(conteggio_giusto(45, 50, d));
    CHECK_FALSE(conteggio_giusto(44, 50, d));
    // un parcheggio di 20 mezzi fermi e 2 esche: «22» sta nel 10 % ed è giusto; «25» è sbagliato e le esche contano come prese per vere
    std::vector<OggettoFkp> parco;
    for (int k = 0; k < 20; ++k) parco.push_back(oggetto("c" + std::to_string(k), "T-55", "mezzi_fermi", 80 + (k % 5) * 3, 60 + (k / 5) * 3, LetturaFkp::riconosciuto));
    parco.push_back(oggetto("e1", "T-55", "mezzi_fermi", 92, 72, LetturaFkp::riconosciuto, true));
    parco.push_back(oggetto("e2", "T-55", "mezzi_fermi", 95, 72, LetturaFkp::riconosciuto, true));
    const FotoTavolo fp = foto_di(parco);
    e = giudica_marca(marca(86, 64, LetturaFkp::riconosciuto, "mezzi_fermi", {}, 22), fp, d, df);
    CHECK(e.veri == 20);
    CHECK(e.esche == 2);
    CHECK(e.giudizio == GiudizioMarca::giusta);
    CHECK(e.pezzi.size() == 20u);
    e = giudica_marca(marca(86, 64, LetturaFkp::riconosciuto, "mezzi_fermi", {}, 25), fp, d, df);
    CHECK(e.giudizio == GiudizioMarca::conteggio_sbagliato);
    CHECK(e.punti == doctest::Approx(-0.5));
    CHECK(e.esche_prese.size() == 2u);
}

TEST_CASE("tavolo 1.4.0: l'interprete del reggimento conta le esche, non vede sotto la rete, scambia i tipi al limite; la leva sbaglia più dell'ufficiale") {
    const DatiTavolo d = dati_t();
    const DatiFkp df = dati_fkp_t();
    const ClasseFkp* radar = nullptr;
    for (const ClasseFkp& c : df.classi)
        if (c.nome == "radar") radar = &c;
    REQUIRE(radar);
    std::vector<OggettoFkp> ogg{oggetto("e0", "AN/MPQ-46 HPI", "radar", 40, 40, LetturaFkp::riconosciuto, true), oggetto("d5", "M192", "rampe", 80, 40, LetturaFkp::riconosciuto)};
    OggettoFkp sotto_rete = oggetto("d6", "M192", "rampe", 120, 40, LetturaFkp::rilevato);
    sotto_rete.mimetizzato = true;
    ogg.push_back(sotto_rete);
    // al limite: il dettaglio poco sotto la soglia d'identificazione
    OggettoFkp limite = oggetto("d7", "AN/MPQ-46 HPI", "radar", 160, 40, LetturaFkp::identificato);
    limite.grd_m = radar->identifica_m * 0.95;
    ogg.push_back(limite);
    OggettoFkp netto = oggetto("d8", "AN/MPQ-46 HPI", "radar", 160, 90, LetturaFkp::identificato);
    netto.grd_m = radar->identifica_m * 0.3;
    ogg.push_back(netto);
    std::vector<FotoTavolo> foto{foto_di(ogg)};
    const std::vector<std::string> tipi{"AN/MPQ-46 HPI", "AN/MPQ-50 PAR", "M192"};
    int scambi_leva = 0, scambi_uff = 0, saltati_leva = 0, saltati_uff = 0, esche_vere = 0, reti = 0, netti_sbagliati = 0;
    const int N = 2000;
    for (int s = 0; s < N; ++s) {
        for (const bool uff : {false, true}) {
            const auto mm = marche_interprete(foto, df, d, uff, 1000 + static_cast<std::uint64_t>(s), tipi);
            bool visto_limite = false;
            for (const MarcaTavolo& m : mm) {
                CHECK(m.autore == AutoreMarca::interprete);
                const EsitoMarca e = giudica_marca(m, foto[0], d, df);
                if (std::abs(m.u - 40) < 1 && !uff) esche_vere += e.giudizio == GiudizioMarca::esca_per_vera;
                if (std::abs(m.u - 120) < 1) ++reti;
                if (std::abs(m.u - 160) < 1 && std::abs(m.v - 40) < 1) {
                    visto_limite = true;
                    if (m.tipo != "AN/MPQ-46 HPI") (uff ? scambi_uff : scambi_leva) += 1;
                }
                if (std::abs(m.u - 160) < 1 && std::abs(m.v - 90) < 1 && m.tipo != "AN/MPQ-46 HPI") ++netti_sbagliati;
            }
            if (!visto_limite) (uff ? saltati_uff : saltati_leva) += 1;
        }
    }
    const double vista_leva = N - saltati_leva, vista_uff = N - saltati_uff;
    MESSAGE("su ", N, " sortite: l'HPI al limite scambiato dalla leva ", scambi_leva / vista_leva, ", dall'ufficiale ", scambi_uff / vista_uff, "; lasciato dalla leva ",
            static_cast<double>(saltati_leva) / N, ", dall'ufficiale ", static_cast<double>(saltati_uff) / N, "; esche prese per vere dalla leva ", esche_vere);
    CHECK(reti == 0);                  // sotto la rete non vede
    CHECK(netti_sbagliati == 0);       // lontano dal limite non scambia
    CHECK(esche_vere > N * 3 / 4);     // la forma è giusta: la conta per vera (salvo quando la lascia)
    CHECK(scambi_leva / vista_leva == doctest::Approx(d.errore_leva).epsilon(0.1));
    CHECK(scambi_uff / vista_uff == doctest::Approx(d.errore_ufficiale).epsilon(0.2));
    CHECK(static_cast<double>(saltati_leva) / N == doctest::Approx(d.salta_leva).epsilon(0.2));
    CHECK(saltati_uff < saltati_leva);
    // deterministico: lo stesso seme, le stesse marche
    CHECK(marche_interprete(foto, df, d, false, 77, tipi) == marche_interprete(foto, df, d, false, 77, tipi));
    // il tempo: solo detto
    CHECK(minuti_interprete(foto, d, false) == doctest::Approx(d.minuti_leva));
    CHECK(minuti_interprete(foto, d, true) < minuti_interprete(foto, d, false));
}

TEST_CASE("tavolo 1.4.0: davanti all'HPI vero, coi fotogrammi del motore: la marca riportata sull'oggetto, l'esca del mondo presa per vera, l'interprete") {
    auto v = davanti_hpi_t(2400.0, 700.0);
    const Istanza* h = hpi_t(*v);
    v->esche_per_prova({{"missione", h->x + 120.0, h->y + 60.0, false}});
    passi_t(*v, 2);
    const FotogrammaFkp f = v->fotogramma_fkp(ModoFkp::singolo, true);
    REQUIRE_FALSE(f.cielo);
    REQUIRE(f.camera.c_e);
    const auto vero = std::find_if(f.oggetti.begin(), f.oggetti.end(), [](const OggettoFkp& o) { return o.nome == "HPI della sezione A"; });
    const auto esca = std::find_if(f.oggetti.begin(), f.oggetti.end(), [](const OggettoFkp& o) { return o.esca && o.u >= 0.0; });
    REQUIRE(vero != f.oggetti.end());
    REQUIRE(esca != f.oggetti.end());
    MESSAGE("HPI a (", vero->u, ", ", vero->v, ") letto ", nome_lettura(vero->lettura), ", ", vero->px_m, " punti al metro; esca ", esca->modello, " a (", esca->u, ", ", esca->v, ") letta ", nome_lettura(esca->lettura),
            "; grado ", f.grado);
    CHECK(vero->u >= 0.0);
    CHECK(vero->u < f.w);
    CHECK(vero->v < f.h);
    CHECK(vero->chi.rfind("d", 0) == 0);
    CHECK(esca->chi.rfind("e", 0) == 0);
    CHECK_FALSE(vero->modello.empty());
    // il raggio dal punto dell'HPI nel fotogramma torna sul terreno vicino all'HPI vero
    const Terreno& ter = v->terreno();
    const auto p = punto_a_terra_scatto(f.camera, f.w, f.h, vero->u, vero->v, [&ter](double x, double y) { return ter.quota(x, y); });
    REQUIRE(p);
    MESSAGE("riportato sul terreno a ", std::hypot((*p)[0] - h->x, (*p)[1] - h->y), " m dall'HPI");
    CHECK(std::hypot((*p)[0] - h->x, (*p)[1] - h->y) < 60.0);
    CHECK(metri_per_punto(f.camera, f.w, f.h, f.w / 2.0, f.h / 2.0, [&ter](double x, double y) { return ter.quota(x, y); }) > 0.5);
    const DatiTavolo d = dati_t();
    const DatiFkp& df = v->dati_fkp();
    FotoTavolo q;
    q.w = f.w, q.h = f.h, q.oggetti = &f.oggetti, q.grado = f.grado, q.camera = f.camera;
    MarcaTavolo m;
    m.u = vero->u, m.v = vero->v, m.livello = LetturaFkp::riconosciuto, m.classe = vero->classe;
    CHECK(giudica_marca(m, q, d, df).giudizio == GiudizioMarca::giusta);
    m.u = esca->u, m.v = esca->v;
    m.classe = esca->classe;
    const EsitoMarca e = giudica_marca(m, q, d, df);
    if (esca->lettura >= LetturaFkp::rilevato) CHECK(e.giudizio == GiudizioMarca::esca_per_vera);
    // l'interprete conta l'esca per vera se la forma si leggeva
    const auto mm = marche_interprete({q}, df, d, true, 5, {vero->modello});
    if (esca->lettura >= LetturaFkp::riconosciuto && !esca->mimetizzato) {
        const bool presa = std::any_of(mm.begin(), mm.end(), [&](const MarcaTavolo& x) { return std::abs(x.u - esca->u) < 0.5 && giudica_marca(x, q, d, df).giudizio == GiudizioMarca::esca_per_vera; });
        if (std::none_of(mm.begin(), mm.end(), [&](const MarcaTavolo& x) { return std::abs(x.u - esca->u) < 0.5; })) MESSAGE("l'interprete ha lasciato l'esca (lento)");
        else CHECK(presa);
    }
}

TEST_CASE("tavolo 1.4.0: il valore dell'informazione, fattore per fattore: copertura, qualità, giustezza, peso, nuovo contro noto, tempestività, politico") {
    const DatiTavolo d = dati_t();
    const DatiFkp df = dati_fkp_t();
    FascicoloBersaglio fa;
    fa.c_e = true;
    fa.classe.chiave = "batteria_ihawk";
    fa.classe.mobile = true;
    fa.x = 1000.0, fa.y = 2000.0, fa.fx = fa.x, fa.fy = fa.y, fa.raggio_m = 220.0;
    ElementoFasc hpi;
    hpi.nome = "AN/MPQ-46 HPI", hpi.quanti = 2;
    ElementoFasc rampe;
    rampe.nome = "M192", rampe.quanti = 4;
    fa.elementi = {hpi, rampe};
    // due fotogrammi: nel primo i due HPI riconoscibili e due rampe solo rilevabili, nel secondo le altre due rampe riconoscibili
    std::vector<OggettoFkp> a{oggetto("d1", "AN/MPQ-46 HPI", "radar", 40, 40, LetturaFkp::riconosciuto, false, 1000, 2000), oggetto("d2", "AN/MPQ-46 HPI", "radar", 60, 40, LetturaFkp::riconosciuto, false, 1010, 2000),
                              oggetto("d3", "M192", "rampe", 100, 40, LetturaFkp::rilevato, false, 1050, 2000), oggetto("d4", "M192", "rampe", 120, 40, LetturaFkp::rilevato, false, 1060, 2000)};
    std::vector<OggettoFkp> b{oggetto("d5", "M192", "rampe", 40, 80, LetturaFkp::riconosciuto, false, 1070, 2000), oggetto("d6", "M192", "rampe", 60, 80, LetturaFkp::riconosciuto, false, 1080, 2000)};
    std::vector<FotoTavolo> foto{foto_di(a, 0, 5, 200.0), foto_di(b, 1, 6, 260.0)};
    ContestoValore c;
    c.fascicolo = &fa;
    c.partenza_s = 11 * 3600.0;
    c.tempi = tempi_rientro(11 * 3600.0 + 480.0, 9, d);
    c.gradino = Gradino::guerra_fredda;
    const auto marca = [](int f, double u, double v, LetturaFkp l, std::string classe) {
        MarcaTavolo m;
        m.fotogramma = f, m.u = u, m.v = v, m.livello = l, m.classe = std::move(classe);
        return m;
    };
    // tutto giusto: i due HPI riconosciuti, le quattro rampe (due rilevate, due riconosciute)
    std::vector<MarcaTavolo> giuste{marca(0, 40, 40, LetturaFkp::riconosciuto, "radar"), marca(0, 60, 40, LetturaFkp::riconosciuto, "radar"), marca(0, 100, 40, LetturaFkp::rilevato, ""),
                                    marca(0, 120, 40, LetturaFkp::rilevato, ""), marca(1, 40, 80, LetturaFkp::riconosciuto, "rampe"), marca(1, 60, 80, LetturaFkp::riconosciuto, "rampe")};
    ValoreInformazione v = valuta(foto, giuste, c, d, df);
    REQUIRE(v.c_e);
    REQUIRE(v.voci.size() == 2u);
    const RigaValore& rh = v.voci[0];
    const RigaValore& rr = v.voci[1];
    MESSAGE("HPI: copertura ", rh.copertura, " qualità ", rh.qualita, " (", rh.grado_migliore, "/", rh.grado_richiesto, ") giustezza ", rh.giustezza, " peso ", rh.peso, " = ", rh.valore,
            "; rampe: copertura ", rr.copertura, " giustezza ", rr.giustezza, " = ", rr.valore, "; tempestività ", v.tempestivita, " (", v.ritardo_h, " h), politico ", v.politico, ", totale ", v.totale);
    CHECK(rh.copertura == doctest::Approx(1.0));
    CHECK(rh.coperti == 2);
    CHECK(rh.giustezza == doctest::Approx(1.0));
    CHECK(rh.peso == doctest::Approx(2.0));
    CHECK(rh.nuovo == 1.0);
    CHECK(rr.copertura == doctest::Approx(0.5));   // due rampe su quattro riconoscibili
    CHECK(rr.giustezza == doctest::Approx(0.75));  // due rilevate (metà) e due riconosciute
    CHECK(rh.qualita > 0.0);
    CHECK(rh.qualita <= 1.0);
    CHECK(rh.valore == doctest::Approx(rh.copertura * rh.qualita * rh.giustezza * rh.peso));
    CHECK(v.somma == doctest::Approx(rh.valore + rr.valore));
    CHECK(v.politico == 1.0);   // non visti
    CHECK(v.totale == doctest::Approx(v.somma * v.tempestivita * v.politico));
    // la tempestività: dalla prima ripresa buona (200 s) al rapporto completo, mezza vita 2 h per un mobile
    CHECK(v.ritardo_h == doctest::Approx((c.tempi.comando_s - (c.partenza_s + 200.0)) / 3600.0));
    CHECK(v.tempestivita == doctest::Approx(std::pow(0.5, v.ritardo_h / 2.0)));
    // il rapporto rapido giusto (il bersaglio, il suo quadrato, la classe d'un suo pezzo) anticipa il rapporto: tempestività più alta
    c.rapido = {{0, "radar", quadrato_km(fa.x, fa.y), 200.0}};
    const ValoreInformazione vr = valuta(foto, giuste, c, d, df);
    CHECK(vr.dal_rapido);
    CHECK(vr.rapido_giusto == std::vector<bool>{true});
    CHECK(vr.tempestivita > v.tempestivita);
    c.rapido = {{0, "radar", "0000", 200.0}};
    CHECK_FALSE(valuta(foto, giuste, c, d, df).dal_rapido);
    c.rapido.clear();
    // fisso invece che mobile: dimezza ogni due giorni
    fa.classe.mobile = false;
    CHECK(valuta(foto, giuste, c, d, df).tempestivita > 0.95);
    fa.classe.mobile = true;
    // la giustezza: un HPI detto rampa (−0,5) e l'altro non marcato dove si leggeva (−1)
    std::vector<MarcaTavolo> sbagliate{marca(0, 40, 40, LetturaFkp::riconosciuto, "rampe")};
    v = valuta(foto, sbagliate, c, d, df);
    CHECK(v.voci[0].giustezza == doctest::Approx((-0.5 - 1.0) / 2.0));
    CHECK(v.voci[0].valore < 0.0);
    CHECK(v.voci[1].giustezza == doctest::Approx(-1.0));   // le rampe tutte viste e nessuna marcata
    // nuovo contro noto: se il fascicolo sbagliava (coordinate), la stessa foto giusta vale il doppio
    const double prima = valuta(foto, giuste, c, d, df).voci[0].valore;
    fa.errori.c_e[static_cast<std::size_t>(ErroreFasc::coordinate)] = true;
    const ValoreInformazione vn = valuta(foto, giuste, c, d, df);
    CHECK(vn.voci[0].smentisce);
    CHECK(vn.voci[0].nuovo == doctest::Approx(2.0));
    CHECK(vn.voci[0].valore == doctest::Approx(2.0 * prima));
    fa.errori = ErroriFasc{};
    // un pezzo «non segnato» dal fascicolo: solo quella voce smentisce
    fa.elementi[1].segnato = false;
    const ValoreInformazione vs = valuta(foto, giuste, c, d, df);
    CHECK_FALSE(vs.voci[0].smentisce);
    CHECK(vs.voci[1].smentisce);
    fa.elementi[1].segnato = true;
    // il politico in guerra fredda dal livello «visti»; in guerra 1
    CHECK(fattore_politico(Visti::no, Gradino::guerra_fredda, d) == 1.0);
    CHECK(fattore_politico(Visti::sospettati, Gradino::guerra_fredda, d) == doctest::Approx(0.7));
    CHECK(fattore_politico(Visti::tracciati, Gradino::crisi, d) == doctest::Approx(0.4));
    CHECK(fattore_politico(Visti::identificati, Gradino::guerra_fredda, d) == 0.0);
    CHECK(fattore_politico(Visti::fotografati, Gradino::guerra_fredda, d) == 0.0);
    CHECK(fattore_politico(Visti::fotografati, Gradino::guerra_convenzionale, d) == 1.0);
    c.visti = Visti::tracciati;
    ContestoValore non_visti = c;
    non_visti.visti = Visti::no;
    CHECK(valuta(foto, giuste, c, d, df).totale == doctest::Approx(0.4 * valuta(foto, giuste, non_visti, d, df).totale));
    // «visti» dalle prove: una traccia, una sagoma, una foto
    CHECK(visti_da_prove({}) == Visti::no);
    CHECK(visti_da_prove({{1, "occhi:caccia"}}) == Visti::sospettati);
    CHECK(visti_da_prove({{1, "occhi:caccia"}, {3, "traccia:nastro"}}) == Visti::tracciati);
    CHECK(visti_da_prove({{7, "sagoma:caccia"}}) == Visti::identificati);
    CHECK(visti_da_prove({{6, "foto:caccia"}, {2, "traccia:x"}}) == Visti::fotografati);
    // l'esca presa per vera e la marca senza oggetto: una riga a sé, negativa
    std::vector<OggettoFkp> conesca = a;
    conesca.push_back(oggetto("e0", "AN/MPQ-46 HPI", "radar", 160, 40, LetturaFkp::riconosciuto, true, 1200, 2000));
    std::vector<FotoTavolo> fe{foto_di(conesca, 0, 5, 200.0)};
    v = valuta(fe, {marca(0, 160, 40, LetturaFkp::riconosciuto, "radar"), marca(0, 10, 140, LetturaFkp::rilevato, "")}, c, d, df);
    CHECK(v.fuori.giustezza == doctest::Approx(-2.0));
    CHECK(v.fuori.valore == doctest::Approx(-4.0));
    // senza fascicolo il valore non si conta, le marche si giudicano
    v = valuta(foto, giuste, ContestoValore{}, d, df);
    CHECK_FALSE(v.c_e);
    CHECK(v.voci.empty());
    CHECK(v.esiti.size() == giuste.size());
}

TEST_CASE("tavolo 1.4.0: il lavoro del tavolo nel file accanto al nastro: scritto e riletto uguale; un file rovinato si rifiuta") {
    LavoroTavolo l;
    l.versione = "1.4.0", l.impronta = 0x6A78DFAAD2A08B30ull, l.passi = 28775, l.rapido_fatto = true, l.sviluppato = true, l.chiuso = true, l.interprete = true, l.grado_visibile = false;
    l.rapido = {{0, "radar", "4357", 240.0}, {1, "mezzi_fermi", "", 61.5}};
    MarcaTavolo m;
    m.rullo = RulloTavolo::fkp, m.fotogramma = 57, m.u = 101.25, m.v = 73.0 / 3.0, m.livello = LetturaFkp::identificato, m.classe = "radar", m.tipo = "AN/MPQ-46 HPI", m.quanti = 2;
    l.marche = {m};
    m.rullo = RulloTavolo::panoramica, m.tipo = TIPO_ESCA, m.quanti = 1;
    l.marche.push_back(m);
    const std::string testo = l.in_testo();
    MESSAGE(testo);
    CHECK(LavoroTavolo::da_testo(testo) == l);
    CHECK(file_tavolo("replay/porta_aperta_20261216.prz") == "replay/porta_aperta_20261216.tav");
    CHECK_THROWS(LavoroTavolo::da_testo("niente"));
    CHECK_THROWS(LavoroTavolo::da_testo("PRIZRAK TAVOLO 1\nmarca=9;1;2;3;1;;;1\n"));
    const std::string f = (std::filesystem::temp_directory_path() / "prizrak_prova_108.tav").string();
    l.salva(f);
    CHECK(LavoroTavolo::carica(f) == l);
    std::filesystem::remove(f);
}

TEST_CASE("tavolo 1.4.0: «Porta aperta» col pilota di prova, impronta 6A78DFAAD2A08B30, PARZIALE 3 a regola accesa e spenta; il rientro coi tasti, l'orologio fermo; il tavolo rigiocato uguale") {
    for (const bool regola : {true, false}) {
        auto pm = porta_aperta_t(regola);
        ScenaMissione& m = *pm;
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        CHECK(m.passi() == 28776u);
        CHECK(m.impronta() == 0x6A78DFAAD2A08B30ull);
        CHECK(m.missione().esito() == EsitoMissione::parziale);
        CHECK(m.missione().voto() == 3);
        // senza il gioco in finestra il rientro non si apre da solo: le istantanee e le prove vedono il debriefing come prima
        CHECK(m.rientro() == ScenaMissione::Rientro::chiuso);
        MESSAGE("regola tavolo_108 ", regola ? "accesa" : "spenta", ": impronta ", esa_t(m.impronta()), ", rulli della pagina FOTO ", m.rulli_foto());
        if (!regola) {
            CHECK(m.rulli_foto() == ScenaMissione::RULLO_VALORE);
            continue;
        }
        CHECK(m.rulli_foto() == ScenaMissione::RULLI_FOTO);
        REQUIRE(m.materiale_del_volo());
        const std::uint64_t impronta = m.impronta();
        const TempiRientro tempi = m.tempi_del_rientro();
        MESSAGE("atterraggio ", ora_hhmm(tempi.atterraggio_s), ", rapporto ", ora_hhmm(tempi.equipaggio_s), ", laboratorio ", ora_hhmm(tempi.laboratorio_s), ", sviluppo ", tempi.sviluppo_min,
                " min, tavolo ", ora_hhmm(tempi.tavolo_s), ", comando ", ora_hhmm(tempi.comando_s));
        // il rapporto rapido coi tasti: il bersaglio del fascicolo, la sua classe, il suo quadrato
        m.apri_rientro();
        REQUIRE(m.rientro() == ScenaMissione::Rientro::rapido);
        const FascicoloBersaglio& fa = m.volo().fascicolo_bersaglio();
        REQUIRE(fa.c_e);
        premi(m, tasto(0));   // il campo BERSAGLIO: da «—» al bersaglio del fascicolo
        const auto& classi = m.volo().dati_fkp().classi;
        const auto ir = std::find_if(classi.begin(), classi.end(), [](const ClasseFkp& c) { return c.nome == "radar"; });
        REQUIRE(ir != classi.end());
        for (int k = 0; k <= ir - classi.begin(); ++k) premi(m, tasto(1));
        const auto quadrati = m.quadrati_rapido();
        const auto iq = std::find(quadrati.begin(), quadrati.end(), quadrato_km(fa.x, fa.y));
        const bool quadrato = iq != quadrati.end();
        if (quadrato)
            for (int k = 0; k <= iq - quadrati.begin(); ++k) premi(m, tasto(2));
        premi(m, tasto(3));   // l'ora: la prima
        premi(m, invio());
        REQUIRE(m.rientro() == ScenaMissione::Rientro::sviluppo);
        REQUIRE(m.lavoro_tavolo().rapido.size() == 1u);
        CHECK(m.lavoro_tavolo().rapido[0].bersaglio == 0);
        CHECK(m.lavoro_tavolo().rapido[0].classe == "radar");
        CHECK(m.lavoro_tavolo().rapido_fatto);
        // lo sviluppo: un salto; poi il tavolo, dove l'orologio resta fermo
        premi(m, invio());
        REQUIRE(m.rientro() == ScenaMissione::Rientro::tavolo);
        // il fotogramma del ФКП dove l'HPI della sezione A si legge meglio (in «Porta aperta» il ФКП lo rileva soltanto: nodo 105)
        const auto& fkp = m.volo().fotogrammi_fkp();
        int k_foto = -1;
        const OggettoFkp* hpi = nullptr;
        for (int k = 0; k < static_cast<int>(fkp.size()); ++k)
            for (const OggettoFkp& o : fkp[static_cast<std::size_t>(k)].oggetti)
                if (o.nome == "HPI della sezione A" && o.lettura >= LetturaFkp::rilevato && o.u >= 0.0 && (!hpi || o.lettura > hpi->lettura)) k_foto = k, hpi = &o;
        REQUIRE(hpi);
        MESSAGE("l'HPI riconoscibile nel fotogramma ", fkp[static_cast<std::size_t>(k_foto)].numero, " (grado ", fkp[static_cast<std::size_t>(k_foto)].grado, "), a (", hpi->u, ", ", hpi->v, ")");
        m.scegli_foto_tavolo(RulloTavolo::fkp, k_foto);
        const Rettangolo rf = m.riquadro_foto_tavolo();
        const double s = m.scala_foto_tavolo();
        // la lente 10× con la scala, poi la marca col clic: RICONOSCIUTO, classe STAZIONE RADAR
        premi(m, tasto(3));
        premi(m, clic(rf.x + static_cast<int>(hpi->u * s), rf.y + static_cast<int>(hpi->v * s)));
        premi(m, freccia(1, 0));   // il livello: riconosciuto
        premi(m, freccia(0, -1));  // la riga della classe
        premi(m, freccia(1, 0));   // la classe dopo la prima
        premi(m, invio());
        REQUIRE(m.lavoro_tavolo().marche.size() == 1u);
        MarcaTavolo& prima = m.lavoro_tavolo().marche[0];
        prima.classe = "radar";   // la classe giusta (le frecce del menù la scelgono fra tutte: qui la si fissa)
        CHECK(prima.livello == LetturaFkp::riconosciuto);
        CHECK(std::abs(prima.u - hpi->u) < 1.0);
        // altre marche dalla stessa API del menù: una sbagliata (l'HPI detto rampa), un vero detto esca, una dove non c'è niente; una giusta oltre il grado
        MarcaTavolo sbagliata = prima;
        sbagliata.classe = "rampe";
        MarcaTavolo esca = prima;
        esca.livello = LetturaFkp::identificato, esca.tipo = TIPO_ESCA, esca.classe.clear();
        MarcaTavolo niente = prima;
        niente.u = 2.0, niente.v = 2.0, niente.livello = LetturaFkp::rilevato, niente.classe.clear();
        m.lavoro_tavolo().marche.push_back(sbagliata);
        m.lavoro_tavolo().marche.push_back(esca);
        m.lavoro_tavolo().marche.push_back(niente);
        // e le giuste: ogni altro pezzo che il fotogramma lascia rilevare, rilevato
        for (const OggettoFkp& o : fkp[static_cast<std::size_t>(k_foto)].oggetti) {
            if (&o == hpi || o.u < 0.0 || o.lettura < LetturaFkp::rilevato || o.esca) continue;
            MarcaTavolo g = niente;
            g.u = o.u, g.v = o.v;
            m.lavoro_tavolo().marche.push_back(g);
        }
        // gli strumenti: lampo, negativo, grado visibile, interprete
        premi(m, tasto(6));
        premi(m, tasto(7));
        CHECK(m.lavoro_tavolo().grado_visibile);
        CHECK(m.lavoro_tavolo().interprete);
        for (int i = 0; i < 600; ++i) m.passo({}, DT_T);   // dieci secondi al tavolo
        Tela t;
        m.disegna(t, 1.0, {});
        CHECK(m.tempi_del_rientro().tavolo_s == tempi.tavolo_s);   // l'orologio fermo
        CHECK(m.tempi_del_rientro().comando_s == tempi.comando_s);
        CHECK(m.impronta() == impronta);
        // il valore, marca per marca
        const ValoreInformazione v = m.valore_informazione();
        REQUIRE(v.esiti.size() >= 4u);
        CHECK(v.esiti[0].giudizio == GiudizioMarca::giusta);
        CHECK(v.esiti[0].oltre_il_grado == (hpi->lettura < LetturaFkp::riconosciuto));   // «stazione radar» dove si poteva solo rilevare: vale la metà
        CHECK(v.esiti[1].giudizio == GiudizioMarca::classe_sbagliata);
        CHECK(v.esiti[2].giudizio == GiudizioMarca::vero_per_esca);
        CHECK(v.esiti[3].giudizio == GiudizioMarca::niente);
        for (std::size_t k = 4; k < m.lavoro_tavolo().marche.size(); ++k) CHECK(v.esiti[k].giudizio == GiudizioMarca::giusta);
        CHECK(v.marche.size() > 4u);   // e quelle dell'interprete
        MESSAGE("valore: somma ", v.somma, ", tempestività ", v.tempestivita, " (", v.ritardo_h, " h", std::string(v.dal_rapido ? ", dal rapporto rapido" : ""), "), politico ", v.politico, ", totale ", v.totale, "; ",
                v.marche.size(), " marche, voci ", v.voci.size());
        CHECK(v.politico == 1.0);   // guerra convenzionale
        CHECK(v.dal_rapido == quadrato);
        // la velina, lo schema, il debriefing al rullo VAL
        premi(m, invio());
        REQUIRE(m.rientro() == ScenaMissione::Rientro::velina);
        m.disegna(t, 1.0, {});
        premi(m, invio());
        REQUIRE(m.rientro() == ScenaMissione::Rientro::schema);
        m.disegna(t, 1.0, {});
        premi(m, invio());
        CHECK(m.rientro() == ScenaMissione::Rientro::chiuso);
        CHECK(m.pagina_debriefing() == ScenaMissione::PAGINA_FOTO);
        CHECK(m.rullo_debriefing() == ScenaMissione::RULLO_VALORE);
        CHECK(m.lavoro_tavolo().chiuso);
        m.disegna(t, 1.0, {});
        // l'esito e il voto non cambiano col tavolo
        CHECK(m.missione().esito() == EsitoMissione::parziale);
        CHECK(m.missione().voto() == 3);
        CHECK(m.impronta() == impronta);
        // il tasto 0 sul rullo VAL riporta al tavolo
        premi(m, tasto(9));
        CHECK(m.rientro() == ScenaMissione::Rientro::tavolo);
        premi(m, invio());
        premi(m, invio());
        premi(m, invio());
        CHECK(m.rientro() == ScenaMissione::Rientro::chiuso);
        // Esc al rientro: indietro d'un passo, e il gioco non esce (ingrandita)
        m.apri_rientro(ScenaMissione::Rientro::velina);
        CHECK(m.ingrandita());
        ComandiBanco esc;
        esc.indietro = true;
        premi(m, esc);
        CHECK(m.rientro() == ScenaMissione::Rientro::tavolo);
        premi(m, esc);
        CHECK(m.rientro() == ScenaMissione::Rientro::chiuso);
        CHECK_FALSE(m.ingrandita());
        // il file accanto al nastro, e il tavolo rigiocato: il nastro (gli stessi fotogrammi) e il file danno lo stesso valore
        const std::string f = (std::filesystem::temp_directory_path() / "prizrak_prova_108_porta_aperta.tav").string();
        m.salva_tavolo(f);
        const RegistroComandi n = RegistroComandi::da_byte(m.registro().in_byte());
        CHECK(n.testa.versione == PRIZRAK_VERSIONE);
        if (const char* q = std::getenv("PRIZRAK_NASTRO_108")) {
            m.registro().salva(q);
            m.salva_tavolo(file_tavolo(q));
        }
        ScenaReplay r(DATI_T, n);
        r.completa();
        CHECK_FALSE(r.divergenza());
        r.salta(r.durata());
        r.completa();
        ScenaMissione& w = r.dal_vivo();
        w.carica_tavolo(f);
        CHECK(w.lavoro_tavolo() == m.lavoro_tavolo());
        REQUIRE(w.volo().fotogrammi_fkp().size() == m.volo().fotogrammi_fkp().size());
        const ValoreInformazione vw = w.valore_informazione();
        REQUIRE(vw.esiti.size() == v.esiti.size());
        for (std::size_t k = 0; k < v.esiti.size(); ++k) {
            CHECK(vw.esiti[k].giudizio == v.esiti[k].giudizio);
            CHECK(vw.esiti[k].punti == v.esiti[k].punti);
            CHECK(vw.marche[k] == v.marche[k]);
        }
        CHECK(vw.somma == v.somma);
        CHECK(vw.totale == v.totale);
        MESSAGE("rigiocato: fase ", static_cast<int>(w.fase()), ", valore ", vw.totale);
        // un file d'un altro volo si rifiuta
        LavoroTavolo altro = m.lavoro_tavolo();
        altro.impronta ^= 1;
        altro.salva(f);
        CHECK_THROWS(w.carica_tavolo(f));
        std::filesystem::remove(f);
        // rigiocato come 1.3.0: la regola si spegne, il volo non diverge, il rullo VAL non c'è
        RegistroComandi vecchio = n;
        vecchio.testa.versione = "1.3.0";
        ScenaReplay q(DATI_T, vecchio);
        q.completa();
        CHECK_FALSE(q.divergenza());
        CHECK_FALSE(q.dal_vivo().opzioni_gioco().regole.tavolo_108);
        CHECK(q.dal_vivo().opzioni_gioco().regole.fascicolo_107);
    }
}

TEST_CASE("tavolo 1.4.0: l'assistenza «fascicolo senza errori» toglie gli errori dal seme, va sul nastro e non tocca il volo") {
    RegoleVolo r;
    CHECK_FALSE(r.fascicolo_esatto);
    CHECK(r.in_testo().find("r_fascicolo_esatto") == std::string::npos);   // le regole scritte prima restano uguali
    r.fascicolo_esatto = true;
    CHECK(r.standard());                 // non rende il volo non standard
    CHECK(r.da_scrivere());              // ma va sul nastro
    CHECK(r.in_testo().find("r_fascicolo_esatto=1") != std::string::npos);
    CHECK(RegoleVolo::da_testo(r.in_testo()).fascicolo_esatto);
    // il fascicolo di «Porta aperta» con un seme che sbaglia (sortite 1: il mobile spostato) e con l'assistenza
    for (const bool esatto : {false, true}) {
        auto m = std::make_unique<ScenaMissione>(DATI_T, DATI_T + "/missioni/porta_aperta.toml");
        m->opzioni_gioco().regole.fascicolo_esatto = esatto;
        ComandiBanco c;
        c.conferma = true;
        m->passo(c, DT_T);
        const FascicoloBersaglio& fa = m->volo().fascicolo_bersaglio();
        REQUIRE(fa.c_e);
        VoloProva::RichiestaFascicolo q;
        q.missione = fa.missione, q.classe = fa.classe.chiave, q.posto = fa.posto, q.x = fa.x, q.y = fa.y, q.arrivo_s = fa.arrivo_s, q.rotta = fa.rotta, q.sortite = 1;
        m->volo().prepara_fascicolo(q);
        const auto& e = m->volo().fascicolo_bersaglio().errori;
        const bool errori = std::any_of(e.c_e.begin(), e.c_e.end(), [](bool b) { return b; });
        MESSAGE("assistenza ", esatto ? "accesa" : "spenta", ": errori ", errori);
        CHECK(errori == !esatto);
    }
}

TEST_CASE("tavolo 1.4.0, le istantanee per la consegna (solo con PRIZRAK_FOTO_108=cartella): rapporto rapido, sviluppo, tavolo con la lente e le marche, interprete, velina, schema, valore") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_108");
    if (!cartella) return;
    const std::string dove = cartella;
    auto pm = porta_aperta_t(true);
    ScenaMissione& m = *pm;
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    const auto& fkp = m.volo().fotogrammi_fkp();
    // il fotogramma col grado più alto fra quelli dove almeno tre pezzi si rilevano
    int k_foto = 0, meglio = -1;
    for (int k = 0; k < static_cast<int>(fkp.size()); ++k) {
        int n = 0;
        for (const OggettoFkp& o : fkp[static_cast<std::size_t>(k)].oggetti) n += o.lettura >= LetturaFkp::rilevato && o.u >= 0.0 && !o.esca;
        const int punti = n >= 3 ? fkp[static_cast<std::size_t>(k)].grado * 100 + n : n;
        if (punti > meglio) meglio = punti, k_foto = k;
    }
    const FotogrammaFkp& f = fkp[static_cast<std::size_t>(k_foto)];
    MESSAGE("il fotogramma ", f.numero, " (punti della scelta ", meglio, "), grado ", f.grado);
    Tela t;
    m.apri_rientro();
    premi(m, tasto(0));
    {
        const auto& classi = m.volo().dati_fkp().classi;
        for (std::size_t k = 0; k < classi.size(); ++k) {
            premi(m, tasto(1));
            if (classi[k].nome == "radar") break;
        }
        const auto quadrati = m.quadrati_rapido();
        const std::string giusto = quadrato_km(m.volo().fascicolo_bersaglio().x, m.volo().fascicolo_bersaglio().y);
        for (std::size_t k = 0; k < quadrati.size(); ++k) {
            premi(m, tasto(2));
            if (quadrati[k] == giusto) break;
        }
        for (int k = 0; k < 4; ++k) premi(m, tasto(3));
    }
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/1_rapporto_rapido.bmp", m.palette());
    premi(m, invio());
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/2_sviluppo.bmp", m.palette());
    premi(m, invio());
    m.scegli_foto_tavolo(RulloTavolo::fkp, k_foto);
    // le marche: per ogni pezzo riconoscibile la classe giusta; un pezzo detto «rampa»; una dove non c'è niente
    int n = 0;
    const OggettoFkp* lente = nullptr;
    for (const OggettoFkp& o : f.oggetti) {
        if (o.u < 0.0 || o.lettura < LetturaFkp::rilevato) continue;
        MarcaTavolo q;
        q.rullo = RulloTavolo::fkp, q.fotogramma = k_foto, q.u = o.u, q.v = o.v;
        q.livello = std::min(o.lettura, LetturaFkp::riconosciuto), q.classe = q.livello >= LetturaFkp::riconosciuto ? o.classe : std::string{};
        if (n == 1) q.classe = "rampe";
        m.lavoro_tavolo().marche.push_back(q);
        if (!lente || (o.lettura > lente->lettura)) lente = &o;
        if (++n >= 6) break;
    }
    MarcaTavolo vuota;
    vuota.rullo = RulloTavolo::fkp, vuota.fotogramma = k_foto, vuota.u = 20, vuota.v = 130;
    m.lavoro_tavolo().marche.push_back(vuota);
    if (lente) m.lente_tavolo(lente->u, lente->v, 10);
    m.lavoro_tavolo().grado_visibile = true;
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/3_tavolo_lente_marche.bmp", m.palette());
    m.lente_tavolo(-1, -1, 0);
    m.lavoro_tavolo().interprete = true;
    m.lavoro_tavolo().grado_visibile = false;
    {
        // il fotogramma con più marche dell'interprete
        std::map<int, int> per_foto;
        for (const MarcaTavolo& q : m.marche_tavolo())
            if (q.autore == AutoreMarca::interprete && q.rullo == RulloTavolo::fkp) ++per_foto[q.fotogramma];
        int k = k_foto, n_max = 0;
        for (const auto& [f_i, quante] : per_foto)
            if (quante > n_max) n_max = quante, k = f_i;
        m.scegli_foto_tavolo(RulloTavolo::fkp, k);
        MESSAGE("l'interprete: ", n_max, " marche sul fotogramma ", fkp[static_cast<std::size_t>(k)].numero);
    }
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/4_interprete.bmp", m.palette());
    premi(m, invio());
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/5_velina.bmp", m.palette());
    premi(m, invio());
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/6_schema.bmp", m.palette());
    premi(m, invio());
    m.disegna(t, 1.0, {});
    t.salva_bmp(dove + "/7_valore_debriefing.bmp", m.palette());
}
