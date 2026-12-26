#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

#include "doctest.h"
#include "orologio_cpu.hpp"
#include "fascicolo_bersaglio.hpp"
#include "fkp.hpp"
#include "grafica/tela.hpp"
#include "pilota_prova.hpp"
#include "pilota_ricognizione.hpp"
#include "replay.hpp"
#include "ricognizione.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "volo_prova.hpp"

using namespace prizrak;

// Correzione 1.5.1 (regola correzione_151; docs/07 §6 «Correzione 1.5.1»): le piccole incoerenze della ricognizione, una prova per punto, a regola
// accesa e spenta: la data delle difese nel briefing, il valore d'una ricognizione, le soglie dei posti comando, gli errori del fascicolo su un
// sito fisso, la foto del satellite; e «Porta aperta» con l'impronta di sempre.
namespace {
const std::string DATI_C = PRIZRAK_DATI;
constexpr double DT_C = 1.0 / 60.0;

std::unique_ptr<ScenaMissione> decollata(const std::string& file, bool regola) {
    auto m = std::make_unique<ScenaMissione>(DATI_C, file);
    m->opzioni_gioco().regole.correzione_151 = regola;
    ComandiBanco c;
    c.conferma = true;
    m->passo(c, DT_C);
    return m;
}
std::string missione(const std::string& nome) { return DATI_C + "/missioni/" + nome + ".toml"; }

VoloProva::RichiestaFascicolo richiesta_c(const FascicoloBersaglio& f, int sortite) {
    VoloProva::RichiestaFascicolo r;
    r.missione = f.missione, r.classe = f.classe.chiave, r.posto = f.posto, r.x = f.x, r.y = f.y, r.arrivo_s = f.arrivo_s, r.rotta = f.rotta, r.sortite = sortite;
    return r;
}

std::string tutte(const std::vector<std::string>& v) {
    std::string s;
    for (const std::string& r : v) s += (s.empty() ? "" : " / ") + r;
    return s;
}

// l'ampiezza del segnale d'una riga alternata chiara e scura (periodo in metri) dopo lo sviluppo, fra 0 e 1
double resta(double periodo_m, double m_px, double qualita_m) {
    RipresaSatellite r;
    r.w = r.h = 192, r.fitto = 3, r.m_px = m_px, r.qualita_m = qualita_m;
    const int N = r.w * r.fitto;
    r.suolo.assign(static_cast<std::size_t>(N) * static_cast<std::size_t>(N), 0.5f);
    r.scena = r.suolo;
    for (int y = 0; y < N; ++y)
        for (int x = 0; x < N; ++x) r.scena[static_cast<std::size_t>(y) * static_cast<std::size_t>(N) + static_cast<std::size_t>(x)] = static_cast<float>(0.5 + 0.4 * std::sin(6.283185307 * x * m_px / r.fitto / periodo_m));
    const std::vector<double> l = sviluppa_satellite(r, 0.0, 1.0);   // senza stendere il contrasto
    double lo = 1.0, hi = 0.0;
    for (int x = 40; x < 152; ++x) lo = std::min(lo, l[static_cast<std::size_t>(96 * r.w + x)]), hi = std::max(hi, l[static_cast<std::size_t>(96 * r.w + x)]);
    return (hi - lo) / 0.8;
}

// lo scarto tipo dei grigi, sui 15 del pieno
double contrasto_c(const ImmagineFasc& im) {
    double s = 0.0, q = 0.0;
    for (const std::uint8_t v : im.p) s += v, q += static_cast<double>(v) * v;
    const double n = static_cast<double>(im.p.size());
    return std::sqrt(std::max(q / n - s / n * s / n, 0.0)) / 15.0;
}

}  // namespace

TEST_CASE("correzione 1.5.1, punto 1: una data sola per le difese e la foto del fascicolo quando sono la stessa foto; due righe distinte quando no") {
    // «Occhio della Rhön», guerra fredda: il bersaglio è la batteria, la foto è quella del fascicolo (22 settembre, 11 giorni)
    const auto a = decollata(missione("occhio_della_rhon"), true), b = decollata(missione("occhio_della_rhon"), false);
    MESSAGE("accesa: ", tutte(a->righe_difese()), "; spenta: ", tutte(b->righe_difese()));
    REQUIRE(a->righe_difese().size() == 1u);
    CHECK(a->righe_difese()[0] == "DIFESE: FOTO SATELLITE 22.09, 11 GIORNI.");
    REQUIRE(b->righe_difese().size() == 1u);
    CHECK(b->righe_difese()[0] == "DIFESE: FOTO SATELLITE DEL 26.09, 7 GIORNI.");   // com'era
    CHECK(a->difese_dal_fascicolo());
    // «Porta aperta» portata in crisi: le difese si sanno dall'ELINT di ieri, il bersaglio dalla foto del fascicolo. Due informazioni, due righe
    std::stringstream testo;
    testo << std::ifstream(missione("porta_aperta")).rdbuf();
    std::string s = testo.str();
    const auto cambia = [&s](const std::string& da, const std::string& con) {
        const std::size_t k = s.find(da);
        REQUIRE(k != std::string::npos);
        s.replace(k, da.size(), con);
    };
    cambia("ammessi = [\"guerra_convenzionale\"]", "ammessi = [\"crisi\"]");
    cambia("di_serie = \"guerra_convenzionale\"", "di_serie = \"crisi\"");
    const std::string file = (std::filesystem::temp_directory_path() / "prizrak_prova_151_crisi.toml").string();
    std::ofstream(file) << s;
    const auto c = decollata(file, true), d = decollata(file, false);
    std::filesystem::remove(file);
    REQUIRE(c->volo().fascicolo_bersaglio().c_e);
    REQUIRE(c->volo().avversario().attivo);
    MESSAGE("in crisi, accesa: ", tutte(c->righe_difese()), "; spenta: ", tutte(d->righe_difese()));
    REQUIRE(c->righe_difese().size() == 2u);
    CHECK(c->righe_difese()[0] == d->righe_difese()[0]);
    CHECK(c->righe_difese()[1].rfind("IN CRISI SI SPOSTANO DI NOTTE. BERSAGLIO: FOTO ", 0) == 0);
    CHECK(d->righe_difese()[1] == "IN CRISI SI SPOSTANO DI NOTTE.");
    if (const char* dove = std::getenv("PRIZRAK_FOTO_151")) {
        Tela t;
        std::ofstream(file) << s;
        ScenaMissione q(DATI_C, file);
        std::filesystem::remove(file);
        q.disegna(t, 1.0, {});
        t.salva_bmp(std::string(dove) + "/briefing_crisi.bmp", q.palette());
    }
    CHECK(d->righe_difese()[0].rfind("DIFESE: ", 0) == 0);
    // senza fascicolo la riga è quella di sempre
    const auto e = decollata(missione("bersaglio_di_controllo"), true), f = decollata(missione("bersaglio_di_controllo"), false);
    CHECK_FALSE(e->volo().fascicolo_bersaglio().c_e);
    CHECK(e->righe_difese() == f->righe_difese());
}

TEST_CASE("correzione 1.5.1, punto 2: il valore d'una ricognizione è quello degli EEI, con l'esito e il voto; col nastro di prima lo stesso") {
    auto pm = decollata(missione("occhio_della_rhon"), true);
    ScenaMissione& m = *pm;
    PilotaRicognizione pilota(90.0, 215.0, 1200.0);
    for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_C);
    REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
    m.chiudi_rientro();   // il rapporto consegnato senza marche
    REQUIRE(m.missione().giudizio_ricognizione());
    const GiudizioRicognizione g = *m.missione().giudizio_ricognizione();
    MESSAGE(m.riga_valore(), "; la formula del nodo 108 dava ", m.valore_informazione().totale);
    char atteso[64];
    std::snprintf(atteso, sizeof atteso, "voto %d, valore %.4f su %.1f", m.missione().voto(), g.totale, g.pieno);
    CHECK(m.riga_valore().rfind(std::string("ricognizione ") + nome_esito(m.missione().esito()), 0) == 0);
    CHECK(m.riga_valore().find(atteso) != std::string::npos);
    CHECK(g.pieno > 0.0);
    // lo stesso nastro come 1.5.0: la regola si spegne (il confronto guarda il terzo numero), il volo e il giudizio non cambiano
    RegistroComandi n = RegistroComandi::da_byte(m.registro().in_byte());
    for (const auto& [versione, accesa] : {std::pair{"1.5.0", false}, std::pair{"1.5.1", true}, std::pair{"1.4.9", false}, std::pair{"0.99.5", false}, std::pair{"1.6.0", true}, std::pair{"2.0.0", true}}) {
        n.testa.versione = versione;
        ScenaReplay r(DATI_C, n);
        CHECK(r.dal_vivo().opzioni_gioco().regole.correzione_151 == accesa);
        if (std::string(versione) != "1.5.0") continue;
        r.completa();
        CHECK_FALSE(r.divergenza());
        r.salta(r.durata());
        r.completa();
        r.dal_vivo().chiudi_rientro();
        CHECK(r.dal_vivo().riga_valore() == m.riga_valore());
    }
}

TEST_CASE("correzione 1.5.1, punto 3: i posti comando con la riga sovietica «trincee e fossi»; i velivoli com'erano; coi nastri di prima le soglie di prima") {
    const DatiFkp ora = DatiFkp::carica(DATI_C + "/sensori/fkp.toml"), prima = ora.prima_della_151();
    const DatiFkp serie = DatiFkp::carica("nessun_file.toml");
    for (const DatiFkp* d : {&ora, &serie}) {
        const ClasseFkp& bcc = d->classe("AN/TSW-8 BCC", "posto_comando", false);
        CHECK(bcc.nome == "posto_comando");
        CHECK(bcc.riconosce_m == 0.83);
        CHECK(bcc.identifica_m == 0.42);
    }
    const ClasseFkp& vecchio = prima.classe("AN/TSW-8 BCC", "posto_comando", false);
    CHECK(vecchio.riconosce_m == 1.5);
    CHECK(vecchio.identifica_m == 1.0);
    // cambia solo quella classe
    REQUIRE(ora.classi.size() == prima.classi.size());
    for (std::size_t k = 0; k < ora.classi.size(); ++k) {
        if (ora.classi[k].nome == "posto_comando") continue;
        CHECK(ora.classi[k].riconosce_m == prima.classi[k].riconosce_m);
        CHECK(ora.classi[k].identifica_m == prima.classi[k].identifica_m);
    }
    const ClasseFkp& aereo = ora.classe("AH-1S (AH-1F) Cobra", "velivolo", false);
    CHECK(aereo.riconosce_m == 1.5);
    CHECK(aereo.identifica_m == 1.0);
    // il caso visto dal nodo 105: a 2,4 km, 0,86 m di dettaglio. Il BCC e l'HPI accanto si leggono allo stesso modo
    const ClasseFkp &bcc = ora.classe("AN/TSW-8 BCC", "posto_comando", false), &hpi = ora.classe("AN/MPQ-57 HPI", "radar", false);
    CHECK(lettura_oggetto(2.4, 0.86, vecchio, false, prima) == LetturaFkp::identificato);
    CHECK(lettura_oggetto(2.4, 0.86, bcc, false, ora) == LetturaFkp::rilevato);
    CHECK(lettura_oggetto(3.3, 0.86, hpi, false, ora) == LetturaFkp::rilevato);
    CHECK(lettura_oggetto(2.4, 0.5, bcc, false, ora) == LetturaFkp::riconosciuto);
    CHECK(lettura_oggetto(2.4, 0.4, bcc, false, ora) == LetturaFkp::identificato);
    // il volo prende le une o le altre secondo la regola
    for (const bool regola : {true, false}) {
        const auto m = decollata(missione("porta_aperta"), regola);
        CHECK(m->volo().dati_fkp().classe("AN/TSW-8 BCC", "posto_comando", false).riconosce_m == (regola ? 0.83 : 1.5));
    }
}

TEST_CASE("correzione 1.5.1, punto 4: gli errori del fascicolo su un sito fisso: mai i terrapieni «non segnati», le opere ferme, l'aeroporto al suo posto") {
    // che cosa può essere arrivato dopo il satellite
    CHECK(segnabile_dopo("autocarro M35A2 da 2½ t col telone", "veicolo", false));
    CHECK(segnabile_dopo("gruppo elettrogeno su rimorchio", "generatore", false));
    CHECK(segnabile_dopo("M163 Vulcan", "veicolo", true));
    CHECK(segnabile_dopo("Baracca prefabbricata", "struttura", false));
    CHECK(segnabile_dopo("Tenda General Purpose Medium", "struttura", false));
    for (const char* n : {"terrapieno a ferro di cavallo del lanciatore", "Bunker del centro di controllo", "Hangar", "Radome", "Blocco di caserma", "Torre di guardia",
                          "Blocco sovietico prefabbricato della caserma", "Piazzale del terminal container", "Postazione scavata per Stinger o cannone"})
        CHECK_FALSE(segnabile_dopo(n, "struttura", false));
    // «Porta aperta», dal seme di serie: a regola spenta il fascicolo non aveva i terrapieni, accesa ha un errore credibile
    const auto cerca = [](const FascicoloBersaglio& f, const std::string& n) -> const ElementoFasc* {
        for (const ElementoFasc& e : f.elementi)
            if (e.nome.find(n) != std::string::npos) return &e;
        return nullptr;
    };
    for (const bool regola : {true, false}) {
        const auto m = decollata(missione("porta_aperta"), regola);
        const FascicoloBersaglio f = m->volo().fascicolo_bersaglio();
        REQUIRE(cerca(f, "terrapieno"));
        CHECK(cerca(f, "terrapieno")->segnato == regola);
        CHECK(f.errori.c_e[static_cast<std::size_t>(ErroreFasc::non_segnato)]);
        int senza_terrapieni = 0, non_segnati = 0;
        for (int s = 0; s < 25; ++s) {   // la 0 è la prima sortita, quella di serie
            m->volo().prepara_fascicolo(richiesta_c(f, s));
            const FascicoloBersaglio& g = m->volo().fascicolo_bersaglio();
            non_segnati += g.errori.non_segnato >= 0;
            senza_terrapieni += !cerca(g, "terrapieno")->segnato;
        }
        MESSAGE("regola ", regola, ": non segnati ", non_segnati, " su 25 sortite, terrapieni ", senza_terrapieni);
        CHECK(non_segnati > 0);
        CHECK((senza_terrapieni == 0) == regola);
    }
    // Sickels, un aeroporto: con l'errore «mobile spostato» il centro della foto resta sull'aeroporto e mancano gli elicotteri
    for (const bool regola : {true, false}) {
        const auto m = decollata(missione("cavalleria_a_terra"), regola);
        const FascicoloBersaglio f = m->volo().fascicolo_bersaglio();
        CHECK(f.classe.sito_fisso);
        bool trovata = false;
        for (int s = 0; s < 40 && !trovata; ++s) {
            m->volo().prepara_fascicolo(richiesta_c(f, s));
            const FascicoloBersaglio& g = m->volo().fascicolo_bersaglio();
            CHECK_FALSE((regola && g.errori.c_e[static_cast<std::size_t>(ErroreFasc::esca)]));
            if (!g.errori.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)]) continue;
            trovata = true;
            const double via = std::hypot(g.rx - g.x, g.ry - g.y);
            CHECK((via == 0.0) == regola);
            REQUIRE(cerca(g, "Cobra"));
            CHECK(cerca(g, "Cobra")->assente == regola);
            CHECK_FALSE(cerca(g, "Hangar")->assente);
        }
        CHECK(trovata);
    }
}

TEST_CASE("correzione 1.5.1, punto 5: la foto del satellite più leggibile, mai oltre la risoluzione della fonte") {
    // la pellicola: una riga alternata col periodo di mezza risoluzione sparisce, col periodo di quattro volte resta. La stampa più fitta non aiuta
    for (const double qualita : {0.5, 1.0, 2.0}) {
        const double sotto = resta(qualita * 0.5, 0.25, qualita), sopra = resta(qualita * 4.0, 0.25, qualita);
        MESSAGE("risoluzione ", qualita, " m: della riga da ", qualita * 0.5, " m resta il ", sotto * 100.0, " %, da ", qualita * 4.0, " m il ", sopra * 100.0, " %");
        CHECK(sotto < 0.02);
        CHECK(sopra > 0.6);
    }
    // la stampa ridotta è la media dei punti
    ImmagineFasc q;
    q.w = q.h = 4, q.p = {0, 4, 8, 8, 4, 8, 8, 8, 0, 0, 15, 15, 0, 0, 15, 15};
    CHECK(q.stampa(0, 0, 2, 2) == 0);
    q.fine = true;
    CHECK(q.stampa(0, 0, 2, 2) == 4);
    CHECK(q.stampa(1, 1, 2, 2) == 15);
    CHECK(q.media(-3.0, -3.0, -1.0, -1.0) == -1.0);
    // la foto vera di «Occhio della Rhön», prima e dopo: punti, scala, contrasto, memoria, tempo
    double c[2] = {0.0, 0.0};
    for (const bool regola : {false, true}) {
        const auto m = decollata(missione("occhio_della_rhon"), regola);
        const FascicoloBersaglio f = m->volo().fascicolo_bersaglio();
        REQUIRE(f.c_e);
        double ms = 1e9;
        for (int k = 0; k < 3; ++k) {
            const auto t0 = prizrak::OrologioCpu::now();
            m->volo().prepara_fascicolo(richiesta_c(f, 0));
            ms = std::min(ms, std::chrono::duration<double, std::milli>(prizrak::OrologioCpu::now() - t0).count());
        }
        const ImmagineFasc& im = m->volo().fascicolo_bersaglio().satellite;
        CHECK(im.p == m->volo().fascicolo_bersaglio().satellite.p);
        CHECK(im.w == (regola ? 384 : 256));
        CHECK(im.fine == regola);
        CHECK(im.m_px >= 0.5);   // il limite vero: mai un punto più piccolo della migliore scala del reggimento (dossier 18 §4.3)
        c[regola] = contrasto_c(im);
        MESSAGE("regola ", regola, ": ", im.w, " × ", im.h, " punti da ", im.m_px, " m, ", im.p.size(), " byte, contrasto ", c[regola], ", tutto il fascicolo in ", ms, " ms");
        // uguale a ogni preparazione
        const std::uint64_t h = m->volo().fascicolo_bersaglio().impronta();
        m->volo().prepara_fascicolo(richiesta_c(f, 0));
        CHECK(m->volo().fascicolo_bersaglio().impronta() == h);
    }
    CHECK(c[1] > 1.2 * c[0]);
}

TEST_CASE("correzione 1.5.1: «Porta aperta» col pilota di prova, impronta 6A78DFAAD2A08B30, 28 776 passi, PARZIALE 3 a regola accesa e spenta") {
    for (const bool regola : {true, false}) {
        auto pm = std::make_unique<ScenaMissione>(DATI_C, missione("porta_aperta"));
        ScenaMissione& m = *pm;
        PilotaProva::regole(m.opzioni_gioco().regole);
        m.opzioni_gioco().regole.correzione_151 = regola;
        ComandiBanco c;
        c.conferma = true;
        m.passo(c, DT_C);
        PilotaProva pilota;
        for (int i = 0; i < 60 * 900 && m.fase() == ScenaMissione::Fase::volo; ++i) m.passo(pilota.comandi(m.volo(), m.missione()), DT_C);
        REQUIRE(m.fase() == ScenaMissione::Fase::debriefing);
        CHECK(m.passi() == 28776u);
        CHECK(m.impronta() == 0x6A78DFAAD2A08B30ull);
        CHECK(m.missione().esito() == EsitoMissione::parziale);
        CHECK(m.missione().voto() == 3);
        CHECK(std::abs(m.missione().tempo() - 479.6) < 0.05);
        CHECK(m.riga_valore().rfind("valore ", 0) == 0);   // una missione d'attacco: la formula del nodo 108
    }
}

TEST_CASE("correzione 1.5.1, le istantanee per la consegna (solo con PRIZRAK_FOTO_151=cartella): la foto del satellite prima e dopo, il briefing, la crisi, la pagina FASC") {
    const char* cartella = std::getenv("PRIZRAK_FOTO_151");
    if (!cartella) return;
    const std::string dove = cartella;
    Tela t;
    for (const bool regola : {false, true}) {
        const std::string come = regola ? "_dopo" : "_prima";
        for (const char* n : {"occhio_della_rhon", "porta_aperta", "cavalleria_a_terra"}) {
            ScenaMissione m(DATI_C, missione(n));
            m.opzioni_gioco().regole.correzione_151 = regola;
            m.ricarica();
            if (std::string(n) == "occhio_della_rhon") {
                m.disegna(t, 1.0, {});
                t.salva_bmp(dove + "/briefing" + come + ".bmp", m.palette());
            }
            m.apri_fascicolo(1);
            m.disegna(t, 1.0, {});
            t.salva_bmp(dove + "/satellite_" + n + come + ".bmp", m.palette());
            if (std::string(n) == "cavalleria_a_terra") continue;
            // la pagina FASC a pieno schermo, FOTO, a ×1 e a ×4
            ComandiBanco c;
            c.conferma = true;
            m.passo(c, DT_C);
            for (int i = 0; i < 60; ++i) m.passo({}, DT_C);
            ComandiBanco z;
            z.clic = {ClicSchermo::Tipo::ingrandisci, 400, 452};
            m.passo(z, DT_C);
            m.passo(z, DT_C);
            for (const int k : {0, 5}) {   // CART di nuovo: il fascicolo; PAG: la FOTO
                ComandiBanco q;
                q.mfd_tasto = k;
                m.passo(q, DT_C);
            }
            m.volo().disegna(t, 1.0, {});
            t.salva_bmp(dove + "/fasc_" + n + come + ".bmp", m.volo().palette());
        }
    }
}
