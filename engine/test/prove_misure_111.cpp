#include <array>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

#include "disposizioni.hpp"
#include "doctest.h"
#include "geometria_nastro_640.hpp"
#include "grafica/camera.hpp"
#include "grafica/cockpit.hpp"
#include "opzioni.hpp"
#include "scena_missione.hpp"

using namespace prizrak;

// Nodo 111 (docs/14 §1): una misura sola. La focale è una, e dà gli stessi numeri di prima fino all'ultima cifra; i rettangoli delle schermate stanno
// in un posto solo, dentro il loro foglio e dentro la tela, e i bottoni non si toccano

namespace {
constexpr double GR = std::numbers::pi / 180.0;
constexpr bool SULLA_640 = LARGHEZZA_TELA == 640 && ALTEZZA_TELA == 480;

bool dentro(const Rettangolo& r, const Rettangolo& foglio) { return r.w > 0 && r.h > 0 && r.x >= foglio.x && r.y >= foglio.y && destra(r) <= destra(foglio) && fondo(r) <= fondo(foglio); }
bool si_toccano(const Rettangolo& a, const Rettangolo& b) { return a.x < destra(b) && b.x < destra(a) && a.y < fondo(b) && b.y < fondo(a); }
bool uguali(const Rettangolo& a, const Rettangolo& b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }

struct Pezzo {
    std::string nome;
    Rettangolo r;
};
// una schermata: il suo foglio, e i pezzi che si cliccano
struct Schermata {
    std::string nome;
    Rettangolo foglio;
    std::vector<Pezzo> pezzi;
};

std::vector<Schermata> schermate() {
    std::vector<Schermata> v;
    {
        Schermata s{"ordini", FOGLIO_SCHEDA, {{"veloce", ordini::VELOCE}, {"addestramento", ordini::ADDESTRAMENTO}, {"editor", ordini::EDITOR}, {"situazione", ordini::SITUAZIONE}, {"avversario", ordini::AVVERSARIO}, {"pagina", ordini::PAGINA}, {"opzioni", ordini::OPZIONI}}};
        for (int i = 0; i < 8; ++i) s.pezzi.push_back({"riga " + std::to_string(i), ordini::riga(i, 20, 8)});
        v.push_back(s);
    }
    for (const int quanti : {1, 6, 7, 8}) {   // una pagina sola: le righe sono più alte
        Schermata s{"ordini, " + std::to_string(quanti), FOGLIO_SCHEDA, {{"avversario", ordini::AVVERSARIO}, {"opzioni", ordini::OPZIONI}}};
        for (int i = 0; i < quanti; ++i) s.pezzi.push_back({"riga " + std::to_string(i), ordini::riga(i, quanti, 8)});
        v.push_back(s);
    }
    {
        namespace p = pagina_opzioni;
        Schermata s{"opzioni", FOGLIO_SCHEDA, {{"prova", p::PROVA}, {"curva", p::CURVA}, {"serie", p::SERIE}, {"profilo", p::PROFILO}, {"copia", p::COPIA}, {"mascherina", p::MASCHERINA}, {"torna", p::TORNA}}};
        for (int i = 0; i < PaginaOpzioni::N_SCHEDE; ++i) s.pezzi.push_back({"linguetta " + std::to_string(i), p::linguetta(i)});
        v.push_back(s);
        v.push_back({"opzioni, i tasti", FOGLIO_SCHEDA, {{"lista", p::LISTA}, {"serie", p::SERIE}, {"profilo", p::PROFILO}, {"copia", p::COPIA}, {"mascherina", p::MASCHERINA}, {"torna", p::TORNA}}});
    }
    {
        Schermata s{"rapida", FOGLIO_SCHEDA, {{"genera", rapida::GENERA}, {"editor", rapida::APRI_EDITOR}, {"seme", rapida::NUOVO_SEME}, {"torna", rapida::TORNA}}};
        for (int i = 0; i < 8; ++i) s.pezzi.push_back({"riga " + std::to_string(i), rapida::riga(i)});
        v.push_back(s);
    }
    for (const int quanti : {7, 19}) {
        Schermata s{"addestramento", FOGLIO_SCHEDA, {{"vai", addestramento::VAI}, {"torna", addestramento::TORNA}}};
        for (int i = 0; i < 3; ++i) s.pezzi.push_back({"libero " + std::to_string(i), addestramento::libero(i)});
        for (int i = 0; i < quanti; ++i) s.pezzi.push_back({"esercizio " + std::to_string(i), addestramento::esercizio(i, quanti)});
        v.push_back(s);
    }
    {
        Schermata s{"carico", foglio_carico::FOGLIO, {{"consigliato", foglio_carico::CONSIGLIATO}, {"briefing", foglio_carico::BRIEFING}, {"decolla", foglio_carico::DECOLLA}}};
        for (int i = 0; i < 22; ++i) s.pezzi.push_back({"riga " + std::to_string(i), foglio_carico::riga(i)});
        v.push_back(s);
    }
    {
        Schermata s{"editor", editor::FOGLIO, {{"carta", editor::CARTA}}};
        for (int i = 0; i < 18; ++i) s.pezzi.push_back({"riga " + std::to_string(i), editor::riga(i)});
        v.push_back(s);
        Schermata q{"testo dell'ordine", editor::FOGLIO, {{"aggiungi", editor::AGGIUNGI}, {"togli", editor::TOGLI}, {"fatto", editor::FATTO}}};
        for (int i = -1; i < 24; ++i) q.pezzi.push_back({"riga " + std::to_string(i), editor::riga_testo(i)});
        v.push_back(q);
    }
    v.push_back({"briefing", TAVOLA, {{"carico", briefing::CARICO}, {"fascicolo", briefing::FASCICOLO}, {"ordine", briefing::ORDINE}, {"carta", briefing::CARTA}, {"foto", briefing::FOTO}, {"legenda", briefing::BOTTONE_LEGENDA}, {"matita", briefing::BOTTONE_MATITA}}});
    {
        Schermata s{"legenda", briefing::LEGENDA, {}};
        for (int i = 0; i < ScenaMissione::N_FILTRI; ++i) s.pezzi.push_back({"filtro " + std::to_string(i), briefing::riga_legenda(i)});
        v.push_back(s);
    }
    v.push_back({"fascicolo", fascicolo::FOGLIO, {{"chiudi", fascicolo::CHIUDI}}});
    {
        Schermata s{"debriefing", TAVOLA, {{"pagina", foglio_debriefing::PAGINA}, {"tempo", foglio_debriefing::TEMPO}}};
        for (int i = 0; i < foglio_debriefing::N_PAGINE; ++i) s.pezzi.push_back({"linguetta " + std::to_string(i), foglio_debriefing::linguetta(i)});
        v.push_back(s);
        v.push_back({"sommario", TAVOLA, {{"carta", foglio_debriefing::FOGLIO_CARTA}, {"registratore", foglio_debriefing::FOGLIO_REGISTRATORE}, {"numeri", foglio_debriefing::DESTRA}, {"tempo", foglio_debriefing::TEMPO}}});
        v.push_back({"eventi", TAVOLA, {{"evento", foglio_debriefing::FOGLIO_EVENTO}, {"elenco", foglio_debriefing::ELENCO}, {"tempo", foglio_debriefing::TEMPO}}});
        for (const int quanti : {1, 5, 6, 7}) {
            const int larga = quanti >= 7 ? 40 : 48;
            Schermata f{"foto", foglio_debriefing::PAGINA, {{"pellicola", foglio_debriefing::PELLICOLA}}};
            for (int k = 0; k < quanti; ++k) f.pezzi.push_back({"rullo " + std::to_string(k), foglio_debriefing::linguetta_rullo(k, quanti, larga)});
            v.push_back(f);
        }
    }
    {
        Schermata s{"rapporto rapido", tavolo::RAPIDO, {{"salta", tavolo::SALTA}, {"consegna", tavolo::CONSEGNA}}};
        for (int i = 0; i < 4; ++i)
            for (int k = 0; k < 4; ++k) s.pezzi.push_back({"campo " + std::to_string(i) + "," + std::to_string(k), tavolo::campo(i, k)});
        v.push_back(s);
        v.push_back({"tavolo luminoso", tavolo::VETRO, {{"striscia", tavolo::STRISCIA}, {"foto", tavolo::FOTO}}});
        Schermata q{"tavolo, i rulli", TAVOLA, {{"vetro", tavolo::VETRO}}};
        for (int k = 0; k < 6; ++k) q.pezzi.push_back({"linguetta " + std::to_string(k), tavolo::linguetta(k)});
        v.push_back(q);
        v.push_back({"velina", tavolo::VELINA, {{"foto", tavolo::FOTO_VELINA}}});
        v.push_back({"schema", tavolo::SCHEMA, {{"carta", tavolo::CARTA_SCHEMA}}});
    }
    v.push_back({"replay", TELA, {{"carta", divina::CARTA}, {"pannello", divina::PANNELLO}, {"tempo", divina::TEMPO}}});
    v.push_back({"MFD a pieno schermo", TELA, {{"tasti sopra", PIENO_SU}, {"pagina", PIENO_PAGINA}, {"tasti sotto", PIENO_GIU}}});
    v.push_back({"in volo", TELA, {{"blocco", BLOCCO_APPUNTI}}});
    v.push_back({"banco di prova", TAVOLA, {{"sfera", foglio_banco::SFERA}, {"colonna", foglio_banco::COLONNA}}});
    return v;
}
}  // namespace

TEST_CASE("nodo 111: la focale è una, e dà i numeri di prima fino all'ultima cifra") {
    // le due formule com'erano nella 1.6.1: la camera del mondo e il vetro dell'HUD (64° sui 640 punti), con lo stesso ordine dei conti
    const auto della_camera = [](double w) { return w / 2.0 / std::tan(64.0 * w / 640.0 * GR / 2.0); };
    const auto del_vetro = [](double w) { return w / 2.0 / std::tan(64.0 * w / 640.0 / 2.0 * std::numbers::pi / 180.0); };
    CHECK(della_camera(640) == TELA_640.focale);
    CHECK(del_vetro(640) == TELA_640.focale);
    CHECK(TELA_640.focale == doctest::Approx(512.10704929).epsilon(1e-10));
    // quella decisa per la tela nuova: 76° di traverso, che sui 960 punti sono 614,4 (76,00° arrotondati al centesimo)
    CHECK(TELA_960.w == 960);
    CHECK(TELA_960.h == 540);
    CHECK(TELA_960.focale == 614.4);
    CHECK(std::abs(2.0 * std::atan(480.0 / TELA_960.focale) / GR - 76.0) < 0.005);

    const Cockpit c(PRIZRAK_DATI);
    int col_vetro = 0;
    for (const std::string& vista : c.viste()) {
        const Rettangolo m = c.zona(vista, "mondo"), h = c.zona(vista, "hud");
        if (m.w <= 0) continue;
        INFO(vista);
        if (SULLA_640) {
            CHECK(m.w == LARGHEZZA_TELA);   // il mondo è largo quanto la tela: perciò le due formule coincidevano
            // la camera con i gradi di prima e quella con la focale: gli stessi punti, gli stessi raggi
            const Camera prima({1000.0, 2000.0, 1500.0}, 33.0, -4.0, 17.0, m, 64.0 * m.w / 640.0), dopo({1000.0, 2000.0, 1500.0}, 33.0, -4.0, 17.0, m, Focale{FOCALE_MONDO});
            CHECK(prima.focale() == dopo.focale());
        }
        if (h.w <= 0) continue;
        ++col_vetro;
        const double giu = std::atan((m.y + m.h / 2.0 - (h.y + h.h / 2.0)) / (SULLA_640 ? m.w / 2.0 / std::tan(64.0 / 2.0 * std::numbers::pi / 180.0) : FOCALE_MONDO)) * 180.0 / std::numbers::pi;
        CHECK(c.sguardo(vista).giu == giu);
    }
    CHECK(col_vetro >= 2);   // le viste con l'HUD: la frontale e quella col cruscotto basso
}

TEST_CASE("nodo 111: la tela del gioco è ancora 640 × 480, e la tavola delle schermate a terra la riempie") {
#ifndef PRIZRAK_TELA_DI_PROVA
    CHECK(LARGHEZZA_TELA == 640);
    CHECK(ALTEZZA_TELA == 480);
    CHECK(FOCALE_MONDO == TELA_640.focale);
    CHECK(uguali(TAVOLA, TELA));
#endif
    CHECK(dentro(TAVOLA, TELA));
    CHECK((TAVOLA.x % 4 == 0 && TAVOLA.y % 4 == 0));   // i retini 4 × 4 cadono negli stessi posti
    // la geometria dei nastri vecchi non viene da qui
    CHECK((NASTRO_640_W == 640 && NASTRO_640_H == 480));
}

TEST_CASE("nodo 111: ogni rettangolo sta nel suo foglio e nella tela, e i bottoni non si toccano") {
    int pezzi = 0;
    for (const Schermata& s : schermate()) {
        INFO(s.nome);
        CHECK(dentro(s.foglio, TELA));
        for (std::size_t i = 0; i < s.pezzi.size(); ++i) {
            INFO(s.pezzi[i].nome);
            CHECK(dentro(s.pezzi[i].r, s.foglio));
            ++pezzi;
            for (std::size_t k = i + 1; k < s.pezzi.size(); ++k) {
                INFO(s.pezzi[k].nome);
                CHECK_FALSE(si_toccano(s.pezzi[i].r, s.pezzi[k].r));
            }
        }
    }
    CHECK(pezzi > 150);
}

TEST_CASE("nodo 111: i rettangoli derivati sono quelli scritti a mano nella 1.6.1") {
    const auto e = [](const Rettangolo& r, int x, int y, int w, int h) { return uguali(r, in(TAVOLA, x, y, w, h)); };
    CHECK(e(ScenaMissione::BOTTONE_FASCICOLO, 226, 3, 104, 13));
    CHECK(e(ScenaMissione::FOGLIO_FASCICOLO, 8, 6, 624, 468));
    CHECK(e(ScenaMissione::RIGA_SITUAZIONE, 64, 83, 512, 14));
    CHECK(e(ScenaMissione::RIGA_AVVERSARIO, 64, 99, 512, 14));
    CHECK(e(ScenaMissione::FOGLIO_ORDINE, 6, 18, 312, 456));
    CHECK(e(ScenaMissione::TAVOLO_FOTO, 12, 100, 400, 300));
    CHECK(e(ScenaMissione::TAVOLO_STRISCIA, 12, 22, 616, 72));
    CHECK(ScenaMissione::TAVOLO_PANNELLO_X == TAVOLA.x + 424);
    CHECK(e(ScenaMissione::BOTTONE_CARICO, 12, 3, 210, 13));
    CHECK(e(ScenaMissione::BOTTONE_CONSIGLIATO, 64, 448, 150, 16));
    CHECK(e(ScenaMissione::BOTTONE_DECOLLA, 426, 448, 150, 16));
    CHECK(e(ScenaMissione::BOTTONE_BRIEFING, 245, 448, 150, 16));
    CHECK(e(ScenaMissione::CARTA_BRIEFING, 334, 30, 296, 262));
    CHECK(e(briefing::FOGLIO_CARTA, 322, 8, 318, 302));
    CHECK(e(ScenaMissione::VAI_ESERCIZIO, 380, 372, 196, 22));
    CHECK(e(ScenaMissione::TORNA_ESERCIZI, 380, 400, 196, 18));
    CHECK(e(ScenaMissione::RIGA_PAGINA_ORDINI, 64, 403, 512, 10));
    CHECK(e(ScenaMissione::RIGA_PAGINA_SOMMARIO, 336, 422, 298, 10));
    CHECK(e(ScenaMissione::FOTO_PICCOLA, 322, 322, 116, 154));
    CHECK(e(ScenaMissione::BOTTONE_LEGENDA, 446, 325, 58, 11));
    CHECK(e(ScenaMissione::BOTTONE_MATITA, 506, 325, 124, 11));
    CHECK(e(ScenaMissione::FOGLIO_LEGENDA, 336, 322, 298, 154));
    CHECK(e(PaginaOpzioni::PROVA, 396, 92, 176, 132));
    CHECK(e(PaginaOpzioni::CURVA, 396, 262, 176, 90));
    CHECK(e(PaginaOpzioni::SERIE, 66, 430, 100, 16));
    CHECK(e(PaginaOpzioni::PROFILO, 170, 430, 130, 16));
    CHECK(e(PaginaOpzioni::COPIA, 304, 430, 80, 16));
    CHECK(e(PaginaOpzioni::MASCHERINA, 388, 430, 82, 16));
    CHECK(e(PaginaOpzioni::TORNA, 474, 430, 100, 16));
    CHECK(e(PaginaOpzioni::LISTA, 66, 86, 508, 300));
    for (int i = 0; i < 8; ++i) {
        CHECK(e(ordini::riga(i, 20, 8), 64, 116 + i * 36, 512, 33));
        CHECK(e(rapida::riga(i), 80, 96 + i * 28, 480, 26));
        CHECK(e(PaginaOpzioni::linguetta(i), 66 + i * 63, 52, 62, 15));
        CHECK(e(ScenaMissione::riga_scheda(i), 64, 62 + i * 15, 512, 14));
        CHECK(e(editor::riga(i), 430, 44 + i * 18, 196, 16));
        CHECK(e(editor::riga_testo(i - 1), 70, 82 + i * 14, 420, 13));
        CHECK(e(foglio_debriefing::linguetta(i), i * 71 + 2, 2, 67, 16));
        CHECK(e(tavolo::linguetta(i), 6 + i * 70, 2, 66, 14));
        // un clic su una linguetta porta alla sua pagina: il conto di debriefing_comandi e di comandi_tavolo
        CHECK((mezzo_x(foglio_debriefing::linguetta(i)) - foglio_debriefing::LINGUETTE.x) / foglio_debriefing::PASSO_LINGUETTA == i);
        CHECK((mezzo_x(tavolo::linguetta(i)) - tavolo::linguetta(0).x) / tavolo::PASSO_LINGUETTA == i);
    }
    // i quattro pezzi del debriefing che il clic teneva scritti una seconda volta (docs/14 §1.4)
    CHECK(e(foglio_debriefing::AL_TAVOLO, 500, 38, 126, 12));
    CHECK(e(foglio_debriefing::MINIATURE, 20, 40, 600, 80));
    CHECK(e(foglio_debriefing::DICHIARAZIONI, 216, 68, 424, 132));
    CHECK(e(foglio_debriefing::ELENCO, 336, 44, 304, 386));
    CHECK(e(foglio_debriefing::linguetta_rullo(6, 7, 40), 586, 23, 40, 12));
    CHECK(e(foglio_debriefing::TEMPO, 6, 438, 628, 28));
    CHECK(e(tavolo::campo(3, 2), 430, 240, 66, 18));
    CHECK(e(tavolo::SALTA, 400, 420, 180, 16));
    CHECK(e(tavolo::CONSEGNA, 60, 420, 200, 16));
    // in volo: dalla tela
    CHECK(uguali(PIENO_PAGINA, {0, 40, LARGHEZZA_TELA, ALTEZZA_TELA - 80}));
    CHECK(uguali(BLOCCO_APPUNTI, {LARGHEZZA_TELA - 268, 8, 262, 206}));
    if (SULLA_640) {
        CHECK(uguali(divina::CARTA, {0, 16, 448, 368}));
        CHECK(uguali(divina::PANNELLO, {448, 16, 192, 368}));
        CHECK(uguali(divina::STRISCE, {56, 416, 576, 44}));
        CHECK((pausa::X == 220 && pausa::Y == 170));
        CHECK((CARTA_PROVA_X == 320 && CARTA_PROVA_Y == 220));
        CHECK(STRISCIA_COMPITO_FONDO == 296);
    }
}

// Una spia per il nodo 112: quello che non viene ancora dalla tela è nel telaio del cockpit (data/cockpit/prizrak.toml), e ci sta dentro
TEST_CASE("nodo 111: le zone del cockpit stanno nella tela") {
    const Cockpit c(PRIZRAK_DATI);
    for (const std::string& vista : c.viste()) {
        INFO(vista);
        for (const char* z : {"mondo", "hud", "palpebra", "mfd_s", "mfd_d", "minacce", "striscia"})
            if (const Rettangolo r = c.zona(vista, z); r.w > 0) CHECK(dentro(r, TELA));
    }
}
