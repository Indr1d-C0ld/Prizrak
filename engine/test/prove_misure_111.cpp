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
        Schermata s{"ordini", ordini::ELENCO, {{"veloce", ordini::VELOCE}, {"addestramento", ordini::ADDESTRAMENTO}, {"editor", ordini::EDITOR}, {"situazione", ordini::SITUAZIONE}, {"avversario", ordini::AVVERSARIO}, {"pagina", ordini::PAGINA}, {"opzioni", ordini::OPZIONI}}};
        for (int i = 0; i < 8; ++i) s.pezzi.push_back({"riga " + std::to_string(i), ordini::riga(i)});
        v.push_back(s);
        v.push_back({"ordini, i due fogli", TELA, {{"elenco", ordini::ELENCO}, {"anteprima", ordini::ANTEPRIMA}}});
        v.push_back({"ordini, l'anteprima", ordini::ANTEPRIMA, {{"cartina", ordini::CARTINA}}});
    }
    {
        namespace p = pagina_opzioni;
        Schermata s{"opzioni", p::FOGLIO, {{"spiegazione", p::SPIEGA}, {"prova", p::PROVA}, {"curva", p::CURVA}, {"serie", p::SERIE}, {"profilo", p::PROFILO}, {"copia", p::COPIA}, {"mascherina", p::MASCHERINA}, {"torna", p::TORNA}}};
        v.push_back(s);
        Schermata q{"opzioni, le linguette", TELA, {{"foglio", p::FOGLIO}}};
        for (int i = 0; i < PaginaOpzioni::N_SCHEDE; ++i) q.pezzi.push_back({"linguetta " + std::to_string(i), p::linguetta(i)});
        v.push_back(q);
        v.push_back({"opzioni, l'anteprima", p::FOGLIO, {{"spiegazione", p::SPIEGA}, {"anteprima", p::ANTEPRIMA}, {"torna", p::TORNA}}});
        v.push_back({"opzioni, i tasti", p::FOGLIO, {{"lista", p::LISTA}, {"tastiera", p::TASTIERA}, {"serie", p::SERIE}, {"profilo", p::PROFILO}, {"copia", p::COPIA}, {"mascherina", p::MASCHERINA}, {"torna", p::TORNA}}});
    }
    {
        Schermata s{"rapida", rapida::MODULO, {{"genera", rapida::GENERA}, {"editor", rapida::APRI_EDITOR}, {"seme", rapida::NUOVO_SEME}, {"torna", rapida::TORNA}}};
        for (int i = 0; i < 8; ++i) s.pezzi.push_back({"riga " + std::to_string(i), rapida::riga(i)});
        v.push_back(s);
        v.push_back({"rapida, i due fogli", TELA, {{"modulo", rapida::MODULO}, {"anteprima", rapida::ANTEPRIMA}}});
        v.push_back({"rapida, l'anteprima", rapida::ANTEPRIMA, {{"cartina", rapida::CARTINA}}});
    }
    for (const int quanti : {7, 19}) {
        Schermata s{"addestramento", addestramento::ELENCO, {}};
        for (int i = 0; i < quanti; ++i) s.pezzi.push_back({"esercizio " + std::to_string(i), addestramento::esercizio(i, quanti)});
        v.push_back(s);
    }
    {
        Schermata s{"addestramento, la scheda", addestramento::SCHEDA, {{"cartina", addestramento::CARTINA}, {"vai", addestramento::VAI}, {"torna", addestramento::TORNA}}};
        for (int i = 0; i < 3; ++i) s.pezzi.push_back({"libero " + std::to_string(i), addestramento::libero(i)});
        v.push_back(s);
        v.push_back({"addestramento, i due fogli", TELA, {{"elenco", addestramento::ELENCO}, {"scheda", addestramento::SCHEDA}}});
    }
    {
        Schermata s{"carico", foglio_carico::FOGLIO, {{"pianta", foglio_carico::PIANTA}, {"cartiglio", foglio_carico::CARTIGLIO}, {"consigliato", foglio_carico::CONSIGLIATO}, {"briefing", foglio_carico::BRIEFING}, {"decolla", foglio_carico::DECOLLA}}};
        for (int i = 0; i < 22; ++i) s.pezzi.push_back({"riga " + std::to_string(i), foglio_carico::riga(i)});
        v.push_back(s);
    }
    {
        Schermata s{"editor", editor::FOGLIO, {{"carta", editor::CARTA}, {"verifica", editor::VERIFICA}}};
        for (int i = 0; i < 18; ++i) s.pezzi.push_back({"riga " + std::to_string(i), editor::riga(i)});
        v.push_back(s);
        v.push_back({"editor, il teatro intero e il piano", editor::CARTA, {{"teatro", editor::CARTA_INTERA}, {"piano", editor::PIANO}}});
        v.push_back({"testo dell'ordine, i due fogli", TELA, {{"testo", editor::FOGLIO_TESTO}, {"promemoria", editor::AIUTO_TESTO}}});
        v.push_back({"testo dell'ordine, il promemoria", editor::AIUTO_TESTO, {{"aggiungi", editor::AGGIUNGI}, {"togli", editor::TOGLI}, {"fatto", editor::FATTO}}});
        Schermata q{"testo dell'ordine", editor::FOGLIO_TESTO, {}};
        for (int i = -1; i < 24; ++i) q.pezzi.push_back({"riga " + std::to_string(i), editor::riga_testo(i)});
        v.push_back(q);
    }
    v.push_back({"briefing", TELA, {{"carico", briefing::CARICO}, {"fascicolo", briefing::FASCICOLO}, {"ordine", briefing::ORDINE}, {"appunti", briefing::APPUNTI}, {"foglio della carta", briefing::FOGLIO_CARTA}, {"foto", briefing::FOTO}, {"profilo", briefing::PROFILO}, {"comando", briefing::COMANDO}, {"cartoncino", briefing::CARTONCINO}}});
    v.push_back({"briefing, la carta", briefing::FOGLIO_CARTA, {{"carta", briefing::CARTA}, {"filtri", briefing::BOTTONE_LEGENDA}, {"matita", briefing::BOTTONE_MATITA}}});
    v.push_back({"briefing, il teatro intero e il piano", briefing::CARTA, {{"teatro", briefing::CARTA_INTERA}, {"piano", briefing::PIANO}}});
    {
        Schermata s{"legenda", briefing::LEGENDA, {}};
        for (int i = 0; i < ScenaMissione::N_FILTRI; ++i) s.pezzi.push_back({"filtro " + std::to_string(i), briefing::riga_legenda(i)});
        v.push_back(s);
    }
    v.push_back({"fascicolo", fascicolo::FOGLIO, {{"chiudi", fascicolo::CHIUDI}, {"carta", fascicolo::CARTA}}});
    v.push_back({"fascicolo, la foto", fascicolo::FOGLIO, {{"chiudi", fascicolo::CHIUDI}, {"foto", fascicolo::FOTO}}});
    v.push_back({"proposta dello schermo", proposta_schermo::FOGLIO, {{"riempi", proposta_schermo::RIEMPI}, {"lascia", proposta_schermo::LASCIA}}});
    {
        Schermata s{"pausa", pausa::FOGLIO, {{"dati", pausa::DATI}}};
        for (int i = 0; i < pausa::RIGHE; ++i) s.pezzi.push_back({"riga " + std::to_string(i), pausa::riga(i)});
        v.push_back(s);
    }
    {
        namespace d = foglio_debriefing;
        Schermata s{"debriefing", TELA, {{"pagina", d::PAGINA}, {"tempo", d::TEMPO}, {"piede", {d::PAGINA.x, d::Y_PIEDE, d::PAGINA.w, 14}}}};
        for (int i = 0; i < d::N_PAGINE; ++i) s.pezzi.push_back({"linguetta " + std::to_string(i), d::linguetta(i)});
        v.push_back(s);
        v.push_back({"sommario", d::PAGINA, {{"carta", d::FOGLIO_CARTA}, {"registratore", d::FOGLIO_REGISTRATORE}, {"quote", d::FOGLIO_QUOTE}, {"il posto del quaderno", d::POSTO_QUADERNO}, {"numeri", d::DESTRA}}});
        v.push_back({"eventi", d::PAGINA, {{"evento", d::FOGLIO_EVENTO}, {"elenco", d::ELENCO}}});
        v.push_back({"grafici", d::PAGINA, {{"grafici", d::GRAFICI}}});
        v.push_back({"rullo ID e VAL", d::PAGINA, {{"dichiarazioni", d::DICHIARAZIONI}, {"al tavolo", d::AL_TAVOLO}}});
        for (const int quanti : {1, 5, 6, 7}) {
            const int larga = foglio_debriefing::LINGUETTA_RULLO;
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
        v.push_back({"rapporto rapido, i due fogli", TELA, {{"modulo", tavolo::RAPIDO}, {"quadrati", tavolo::QUADRATI}}});
        v.push_back({"sviluppo", TELA, {{"foglio", tavolo::SVILUPPO}, {"camera oscura", tavolo::CAMERA_OSCURA}}});
        v.push_back({"tavolo luminoso", TELA, {{"striscia", tavolo::STRISCIA}, {"foto", tavolo::FOTO}, {"strumenti", tavolo::STRUMENTI}, {"lente", tavolo::LENTE}, {"misure", tavolo::MISURE}, {"marca", tavolo::MARCA}, {"segnate", tavolo::SEGNATE}}});
        Schermata st{"tavolo, gli strumenti", tavolo::STRUMENTI, {}};
        for (const int k : {0, 1, 2, 3, 4, 5, 6, 7, 9}) st.pezzi.push_back({"strumento " + std::to_string(k), tavolo::strumento(k)});
        v.push_back(st);
        Schermata mk{"tavolo, la marca", tavolo::MARCA, {}};
        for (int k = 0; k < 7; ++k) mk.pezzi.push_back({"voce " + std::to_string(k), tavolo::voce_marca(k)});
        v.push_back(mk);
        Schermata q{"tavolo, i rulli", TELA, {{"vetro", tavolo::VETRO}}};
        for (int k = 0; k < 6; ++k) q.pezzi.push_back({"linguetta " + std::to_string(k), tavolo::linguetta(k)});
        v.push_back(q);
        v.push_back({"velina", tavolo::VELINA, {{"foto", tavolo::FOTO_VELINA}}});
        v.push_back({"schema", tavolo::SCHEMA, {{"carta", tavolo::CARTA_SCHEMA}}});
    }
    v.push_back({"replay", TELA, {{"carta", divina::CARTA}, {"pannello", divina::PANNELLO}, {"tempo", divina::TEMPO}}});
    v.push_back({"MFD a pieno schermo", TELA, {{"tasti sopra", PIENO_SU}, {"pagina", PIENO_PAGINA}, {"tasti sotto", PIENO_GIU}, {"l'altro MFD", PIENO_ALTRO}, {"volo", PIENO_VOLO}, {"motori", PIENO_MOTORI}, {"striscia", PIENO_STRISCIA}}});
    v.push_back({"in volo", TELA, {{"blocco", BLOCCO_APPUNTI}}});
    v.push_back({"banco di prova", TELA, {{"testata", foglio_banco::TESTATA}, {"ingressi", foglio_banco::INGRESSI}, {"sfera", foglio_banco::SFERA}, {"colonna", foglio_banco::COLONNA}}});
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
        // dalla 1.8.0 la focale è la stessa in ogni vista
        CHECK(Camera({1000.0, 2000.0, 1500.0}, 33.0, -4.0, 17.0, m, Focale{FOCALE_MONDO}).focale() == FOCALE_MONDO);
        if (h.w <= 0) continue;
        ++col_vetro;
        const double giu = std::atan((m.y + m.h / 2.0 - (h.y + h.h / 2.0)) / FOCALE_MONDO) * 180.0 / std::numbers::pi;
        CHECK(c.sguardo(vista).giu == giu);
    }
    CHECK(col_vetro >= 2);   // le viste con l'HUD: la frontale e quella col cruscotto basso
}

TEST_CASE("nodo 111: la tela del gioco è 960 × 540 (nodo 112), e la tavola 640 × 480 non c'è più") {
    CHECK(LARGHEZZA_TELA == 960);
    CHECK(ALTEZZA_TELA == 540);
    CHECK(FOCALE_MONDO == TELA_960.focale);
    // 1.13.0 (nodo 115): resta solo il punto da cui si contano gli arrotondamenti delle carte (vista_carta.hpp), che non deve muoversi
    CHECK((ORIGINE_FOGLI_X == 160 && ORIGINE_FOGLI_Y == 28));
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

TEST_CASE("nodo 111: i conti dei clic portano dove si vede, e in volo le misure sono quelle di prima") {
    // 1.13.0 (nodo 115): con l'ultima schermata uscita dalla TAVOLA la tabella dei rettangoli della 1.6.1 non ha più righe; restano i conti
    for (int i = 0; i < foglio_debriefing::N_PAGINE; ++i)   // un clic su una linguetta porta alla sua pagina: il conto di debriefing_comandi e di comandi_tavolo
        CHECK((mezzo_x(foglio_debriefing::linguetta(i)) - foglio_debriefing::LINGUETTE.x) / foglio_debriefing::PASSO_LINGUETTA == i);
    for (int i = 0; i < 6; ++i) CHECK((mezzo_x(tavolo::linguetta(i)) - tavolo::linguetta(0).x) / tavolo::PASSO_LINGUETTA == i);
    CHECK((tavolo::FOTO.w == 600 && tavolo::FOTO.h == 450));   // un fotogramma del ФКП a tre punti per punto
    // in volo: il pieno schermo di un MFD su tutta la tela dal nodo 113; il blocco nell'angolo della tela
    CHECK(uguali(PIENO_PAGINA, {0, 40, 640, 460}));
    CHECK(uguali(PIENO_IMMAGINE, {0, 68, 640, 400}));   // la torretta: la misura di sempre, lo stesso campo
    CHECK(uguali(PIENO_ALTRO, {640, 0, 320, 336}));
    CHECK(uguali(BLOCCO_APPUNTI, {LARGHEZZA_TELA - 268, 8, 262, 206}));
    // il replay segue la tela: il pannello resta largo 192, la carta prende il resto
    CHECK(divina::PANNELLO.w == 192);
    CHECK(divina::CARTA.w == LARGHEZZA_TELA - 192);
    CHECK((CARTA_PROVA_X == 246 && CARTA_PROVA_Y == 250));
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
