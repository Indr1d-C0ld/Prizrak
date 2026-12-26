// Ogni schermata, pagina e vista del gioco, disegnata senza finestra e salvata com'è (indici e palette). Si compila due volte, con le librerie di due
// motori, e confronta.py dice quali punti cambiano (nodo 111). Usa solo ciò che i due motori hanno tutti e due.
//   schermate elenco <dati>                             i lavori, uno per riga: indipendenti, da lanciare in parallelo
//   schermate <dati> <nastri> <uscita> <lavoro>         le immagini di un lavoro, in <uscita>/<lavoro>__<numero>_<che cosa>.bmp
// Va lanciato in una cartella vuota: la partita veloce, l'editor e le opzioni scrivono in replay/, lì accanto.
//
// L'orologio è fermo qui, non nel gioco: steady_clock::now() è quello di questo programma, e il tempo di resa scritto nelle immagini è sempre 0.

#include <sys/socket.h>

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <iostream>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "banco_prova.hpp"
#include "pilota_prova.hpp"
#include "pilota_ricognizione.hpp"
#include "pilota_tratti.hpp"
#include "regia.hpp"
#include "replay.hpp"
#include "scena_missione.hpp"
#include "scena_replay.hpp"
#include "tablet_mfd.hpp"
#include "volo_prova.hpp"

static long long orologio_ns = 0;
namespace std::chrono {
steady_clock::time_point steady_clock::now() noexcept { return time_point(duration(orologio_ns)); }
}  // namespace std::chrono

using namespace prizrak;
using Tipo = ClicSchermo::Tipo;

namespace {

constexpr double DT = 1.0 / 60.0;
std::string dati, nastri, uscita, lavoro;
int quante = 0;

// 1.13.0: anche le schermate dopo il volo stanno sulla tela, coi loro rettangoli in disposizioni.hpp: i clic si contano da lì e lo stesso sorgente si
// compila coi due motori. Solo gli strumenti e il menù della marca, fino alla 1.12.0, non avevano un rettangolo: con -DPRIMA_DEL_115 valgono i punti di allora
#ifdef PRIMA_DEL_115
Rettangolo strumento_t(int k) { return {TAVOLA.x + 430, TAVOLA.y + 118 + k * 14, 20, 6}; }
Rettangolo marca_t(int k) { return {TAVOLA.x + (k < 4 ? 610 : 430), TAVOLA.y + 118 + k * 14, 20, 6}; }
#else
Rettangolo strumento_t(int k) { return tavolo::strumento(k); }
Rettangolo marca_t(int k) { const Rettangolo r = tavolo::voce_marca(k); return k < 4 ? Rettangolo{destra(r) - 20, r.y, 20, r.h} : r; }
#endif

void salva(const Tela& t, const Palette& p, const std::string& che) {
    char b[16];
    std::snprintf(b, sizeof b, "__%04d_", quante++);
    t.salva_bmp(uscita + "/" + lavoro + b + che + ".bmp", p);
}
void foto(Scena& s, const std::string& che, double alfa = 1.0) {
    Tela t;
    s.disegna(t, alfa, {});
    salva(t, s.palette(), che);
}

ComandiBanco clic(int x, int y, Tipo tipo = Tipo::sinistro) {
    ComandiBanco c;
    c.clic.tipo = tipo, c.clic.x = x, c.clic.y = y;
    return c;
}
ComandiBanco in_mezzo(const Rettangolo& r, Tipo tipo = Tipo::sinistro) { return clic(r.x + r.w / 2, r.y + r.h / 2, tipo); }
// un punto d'un rettangolo, in parti della larghezza e dell'altezza
ComandiBanco nel(const Rettangolo& r, double u, double v, Tipo tipo = Tipo::sinistro) { return clic(r.x + static_cast<int>(r.w * u), r.y + static_cast<int>(r.h * v), tipo); }
ComandiBanco tasto(int k) {
    ComandiBanco c;
    c.mfd_tasto = k;
    return c;
}
ComandiBanco frecce(int x, int y) {
    ComandiBanco c;
    c.volo.dir_x = x, c.volo.dir_y = y;
    return c;
}
ComandiBanco invio() {
    ComandiBanco c;
    c.conferma = true;
    return c;
}
ComandiBanco esc() {
    ComandiBanco c;
    c.indietro = true;
    return c;
}
ComandiBanco volta(int verso) {   // PagSu, PagGiù
    ComandiBanco c;
    c.bersaglio = verso;
    return c;
}
// un comando, e il passo dopo a mani ferme
void fa(Scena& s, const ComandiBanco& c) {
    s.passo(c, DT);
    s.passo({}, DT);
}

// Un joystick finto, i tasti con un nome qualunque, e gli appunti
struct Servizi final : ServiziIngressi {
    int premuto = -1;
    std::string testo, appunti;
    std::string nome_tasto(int sc) const override { return "T" + std::to_string(sc); }
    std::vector<StatoDispositivo> dispositivi() const override { return {{"Thrustmaster T.A320 Pilot", {0.1, -0.4, 0.0, 0.6}, std::vector<bool>(17, false), 1, 1}}; }
    void applica(const Comandi&) override {}
    void cattura(bool) override {}
    int tasto_catturato() override { return std::exchange(premuto, -1); }
    bool salva(const Comandi&, const std::string&) override { return true; }
    bool carica(const std::string&, Comandi&) override { return false; }
    std::string scritto() override { return std::exchange(testo, {}); }
    bool negli_appunti(const std::string& s) override { return appunti = s, true; }
    std::string dagli_appunti() override { return appunti; }
};

std::vector<std::string> file_di(const std::string& cartella) {
    std::vector<std::string> v;
    for (const auto& e : std::filesystem::directory_iterator(cartella))
        if (e.path().extension() == ".toml") v.push_back(e.path().stem().string());
    std::sort(v.begin(), v.end());
    return v;
}

// --- a terra, prima del volo ---

void ordini() {
    ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
    m.apri_scelta();
    m.imposta_stato({});
    for (int g = 0; g < N_GRADINI; ++g) {
        m.imposta_situazione(static_cast<Gradino>(g)), m.cambia_situazione(0);
        for (int p = 0; p < m.pagine_ordini(); ++p) {
            foto(m, "situazione" + std::to_string(g));
            for (int k = 0; k < 8 && g == 1; ++k) m.passo(tasto(k), DT), foto(m, "riga" + std::to_string(k));
            fa(m, volta(1));
        }
    }
    m.riga_testa(1), foto(m, "avversario");
    for (int q = 0; q < N_QUALITA; ++q) m.imposta_avversario(static_cast<Qualita>(q)), foto(m, "qualita" + std::to_string(q));
    // i clic: le due righe in testa, la riga della pagina, le righe degli ordini
    for (const Rettangolo& r : {Rettangolo(ScenaMissione::RIGA_SITUAZIONE), Rettangolo(ScenaMissione::RIGA_AVVERSARIO), Rettangolo(ScenaMissione::RIGA_PAGINA_ORDINI)})
        for (const int x : {r.x + 2, r.x + r.w - 3}) fa(m, clic(x, r.y + 1)), foto(m, "clic_testa");
    for (int i = 0; i < 8; ++i) fa(m, in_mezzo(m.riga_ordine(i))), foto(m, "clic_riga");
    // un teatro che ha già volato: la guerra aperta, e la domanda di ricominciarla
    StatoTeatro st;
    st.sortite = 3, st.ora_h = 30.0, st.guerra_aperta = true, st.tensione = 1.5;
    m.imposta_stato(st);
    foto(m, "teatro");
    ComandiBanco r;
    r.volo.riparti = true;
    fa(m, r), foto(m, "nuova_guerra");
}

void rapida() {
    ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
    m.apri_scelta();
    fa(m, tasto(8));
    foto(m, "di_serie");
    for (int g = 0; g < N_GRADINI; ++g) m.rapida().gradino = static_cast<Gradino>(g), foto(m, "situazione" + std::to_string(g));
    for (int i = 0; i < 8; ++i)
        for (const int x : {rapida::riga(i).x + 20, destra(rapida::riga(i)) - 20}) fa(m, clic(x, mezzo_y(rapida::riga(i)))), foto(m, "riga" + std::to_string(i));
    fa(m, clic(mezzo_x(rapida::NUOVO_SEME), mezzo_y(rapida::NUOVO_SEME))), foto(m, "altro_seme");
    m.rapida().gradino = Gradino::guerra_convenzionale;
    fa(m, clic(mezzo_x(rapida::GENERA), mezzo_y(rapida::GENERA))), foto(m, "briefing");
    m.apri_scelta();
    fa(m, tasto(8)), fa(m, clic(mezzo_x(rapida::APRI_EDITOR), mezzo_y(rapida::APRI_EDITOR))), foto(m, "editor");
}

void editor(const std::string& quale) {
    ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
    m.apri_scelta();
    m.imposta_stato({});
    int i = 0;
    for (; i < static_cast<int>(m.ordini().size()); ++i)
        if (std::filesystem::path(m.ordini()[static_cast<std::size_t>(i)].file).stem() == quale) break;
    if (i == static_cast<int>(m.ordini().size())) return;
    for (int p = 0; p < i / 8; ++p) fa(m, volta(1));
    m.passo(tasto(i % 8), DT);
    fa(m, tasto(9));
    foto(m, "aperto");
    // un punto scelto e portato, lo zoom, la carta spostata
    int x = 0, y = 0;
    if (!m.missione_editor().rotta.empty()) {
        const auto& p = m.missione_editor().rotta.front();
        m.vista_editor().schermo(p.x, p.y, x, y);
        fa(m, clic(x, y)), foto(m, "punto");
        fa(m, clic(x + 12, y + 9)), foto(m, "portato");
    }
    fa(m, nel(m.vista_editor().area(), 0.5, 0.5, Tipo::ingrandisci)), foto(m, "zoom");
    ComandiBanco c;
    c.carta_dx = 23, c.carta_dy = -17;
    fa(m, c), foto(m, "spostata");
    fa(m, nel(m.vista_editor().area(), 0.5, 0.5, Tipo::riduci));
    Servizi s;
    const Comandi serie = Comandi::predefiniti();
    if (quale == "porta_aperta") m.usa_comandi(&s, serie, serie);
    for (int riga = 0; riga < 17; ++riga)
        for (const double u : {0.05, 0.95}) {
            if (riga == 13 || riga == 15) continue;   // il testo, sotto; la prova in volo, che cambia fase
            if (quale != "porta_aperta" && riga > 4) continue;
            fa(m, nel(editor::riga(riga), u, 0.5)), foto(m, "riga" + std::to_string(riga));
        }
    if (!m.missione_editor().conflitto.zona.empty()) {
        const auto& q = m.missione_editor().conflitto.zona.front();
        m.vista_editor().schermo(q[0], q[1], x, y);
        fa(m, clic(x, y)), foto(m, "vertice");
    }
    fa(m, nel(editor::riga(13), 0.05, 0.5)), foto(m, "testo");
    if (quale != "porta_aperta") return;
    for (const int k : {-1, 0, 5, 20}) fa(m, nel(editor::riga_testo(k), 0.1, 0.5)), foto(m, "riga_testo");
    s.testo = "PROVA <ordine>";
    m.passo({}, DT), foto(m, "scritto");
    fa(m, in_mezzo(editor::AGGIUNGI)), foto(m, "riga_nuova");
    fa(m, in_mezzo(editor::TOGLI)), foto(m, "riga_tolta");
    fa(m, in_mezzo(editor::FATTO)), foto(m, "fatto");
}

void briefing(const std::string& quale) {
    ScenaMissione m(dati, dati + "/missioni/" + quale + ".toml");
    foto(m, "ordine");
    const Gradino g0 = m.gradino_del_volo();
    for (int g = 0; g < N_GRADINI; ++g) {
        if (!m.dati_missione().conflitto.ammette(static_cast<Gradino>(g))) continue;
        m.imposta_gradino(static_cast<Gradino>(g));
        m.ricarica();
        foto(m, "ordine" + std::to_string(g));
        m.foglio_regole(true), foto(m, "regole" + std::to_string(g)), m.foglio_regole(false);
    }
    m.imposta_gradino(g0);
    m.ricarica();
    for (int p = 0; p < ScenaMissione::PAGINE_FASCICOLO_B; ++p) m.apri_fascicolo(p), foto(m, "fascicolo" + std::to_string(p));
    m.apri_fascicolo(-1);
    // la foto grande, la legenda coi filtri, la matita, la carta
    fa(m, in_mezzo(ScenaMissione::FOTO_PICCOLA)), foto(m, "foto_grande"), fa(m, in_mezzo(ScenaMissione::FOTO_PICCOLA));
    fa(m, in_mezzo(ScenaMissione::BOTTONE_LEGENDA)), foto(m, "legenda");
    if (quale == "porta_aperta")
        for (int i = 0; i < ScenaMissione::N_FILTRI; ++i) fa(m, in_mezzo(ScenaMissione::riga_legenda(i))), foto(m, "filtro" + std::to_string(i));
    fa(m, clic(ScenaMissione::FOGLIO_LEGENDA.x + 2, ScenaMissione::FOGLIO_LEGENDA.y + 2));
    const Rettangolo c = ScenaMissione::CARTA_BRIEFING;
    for (int k = 1; k < 5; ++k) {
        fa(m, in_mezzo(ScenaMissione::BOTTONE_MATITA));
        fa(m, clic(c.x + 40 * k, c.y + 50)), fa(m, clic(c.x + 40 * k + 20, c.y + 90)), foto(m, "matita" + std::to_string(k));
    }
    fa(m, in_mezzo(ScenaMissione::BOTTONE_MATITA));
    if (!m.volo().rotta().empty()) {
        int x = 0, y = 0;
        m.vista_briefing().schermo(m.volo().rotta().front().x, m.volo().rotta().front().y, x, y);
        fa(m, clic(x, y)), foto(m, "punto");
        fa(m, clic(x + 9, y + 9, Tipo::trascina)), fa(m, clic(x + 9, y + 9, Tipo::rilascia)), foto(m, "portato");
    }
    for (int k = 0; k < 3; ++k) fa(m, in_mezzo(c, Tipo::ingrandisci)), foto(m, "zoom" + std::to_string(k));
    ComandiBanco sposta;
    sposta.carta_dx = -31, sposta.carta_dy = 18;
    fa(m, sposta), foto(m, "spostata");
    // il carico
    fa(m, in_mezzo(ScenaMissione::BOTTONE_CARICO)), foto(m, "carico");
    const int n = static_cast<int>(m.righe_carico().size());
    for (int i = 0; i < n; ++i) {
        fa(m, frecce(0, 1));
        fa(m, frecce(1, 0));
        if (quale == "porta_aperta" || i % 5 == 0) foto(m, "carico" + std::to_string(i));
        if (quale == "porta_aperta") {
            const Rettangolo r = ScenaMissione::riga_scheda(i);
            fa(m, clic(r.x + r.w - 20, r.y + 5)), foto(m, "carico_clic");
        }
    }
    fa(m, in_mezzo(ScenaMissione::BOTTONE_CONSIGLIATO)), foto(m, "consigliato");
    fa(m, in_mezzo(ScenaMissione::BOTTONE_BRIEFING)), foto(m, "di_nuovo");
}

void opzioni() {
    Servizi s;
    const Comandi serie = Comandi::predefiniti();
    ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
    m.apri_scelta();
    ComandiBanco apri;
    apri.opzioni = true;
    for (const bool collegata : {false, true}) {
        if (collegata) m.usa_comandi(&s, serie, serie);
        m.passo(apri, DT);
        for (int k = 0; k < PaginaOpzioni::N_SCHEDE; ++k) {
            fa(m, in_mezzo(PaginaOpzioni::linguetta(k)));
            ComandiBanco asse;
            asse.brandeggio.asse_x = 0.8, asse.brandeggio.asse_y = 0.4;
            for (int i = 0; i < 12; ++i) m.passo(asse, DT);
            foto(m, "scheda" + std::to_string(k));
            if (!collegata) continue;
            PaginaOpzioni& g = *m.pagina_opzioni();
            if (k == PaginaOpzioni::comandi) {
                for (int i = 0; i < 40; ++i) {
                    fa(m, clic(360, 228, Tipo::riduci));
                    if (i % 4 == 0) foto(m, "lista");
                }
                for (const int x : {PaginaOpzioni::X_TASTO + 4, PaginaOpzioni::X_PULSANTE + 4}) {
                    fa(m, clic(x, PaginaOpzioni::Y_LISTA + 5 * PaginaOpzioni::ALTEZZA_RIGA + 4)), foto(m, "cattura");
                    s.premuto = 41;   // Esc: annulla
                    m.passo({}, DT);
                }
                fa(m, in_mezzo(PaginaOpzioni::COPIA)), foto(m, "copia");
                fa(m, in_mezzo(PaginaOpzioni::PROFILO)), foto(m, "profilo");
                fa(m, in_mezzo(PaginaOpzioni::MASCHERINA)), foto(m, "mascherina");
                fa(m, in_mezzo(PaginaOpzioni::SERIE)), foto(m, "serie");
                continue;
            }
            for (int i = 0; i < static_cast<int>(g.voci().size()); ++i) {
                const auto& v = g.voci()[static_cast<std::size_t>(i)];
                if (v.scheda != k) continue;
                Puntatore p;
                p.x = v.r.x + 30, p.y = v.r.y + 5, p.fermo_s = 1.0;
                m.puntatore(p), foto(m, "voce" + std::to_string(i));
                m.puntatore({});
                m.passo(clic(PaginaOpzioni::X_FINE - 6, v.r.y + 5), DT);
                if (g.in_cattura()) foto(m, "cattura"), s.premuto = 41;
                m.passo({}, DT), foto(m, "cambiata" + std::to_string(i));
            }
        }
        fa(m, in_mezzo(PaginaOpzioni::TORNA)), foto(m, "tornata");
    }
}

// --- le pagine del debriefing, com'è la missione in quel momento ---

void debriefing(ScenaMissione& m, const std::string& chi, bool tutti_gli_eventi) {
    m.pagina_debriefing(0), foto(m, chi + "_sommario");
    for (int k = 0; k < 4; ++k) fa(m, volta(1)), foto(m, chi + "_sommario_giu");
    for (int p = 0; p < ScenaMissione::PAGINE_DEBRIEFING; ++p) {
        fa(m, in_mezzo(foglio_debriefing::linguetta(p))), foto(m, chi + "_pagina" + std::to_string(p));
        for (const int d : {1, 1, -1}) fa(m, frecce(0, d)), foto(m, chi + "_pagina" + std::to_string(p) + "_giu");
    }
    m.pagina_debriefing(1);
    for (int e = 0; e < m.eventi_debriefing(); e += tutti_gli_eventi ? 1 : 7) m.evento_debriefing(e), foto(m, chi + "_evento");
    for (const double v : {0.05, 0.3, 0.6, 0.95}) fa(m, nel(foglio_debriefing::ELENCO, 0.5, v)), foto(m, chi + "_evento_clic");
    for (const double u : {0.05, 0.3, 0.5, 0.8, 0.95}) fa(m, nel(foglio_debriefing::TEMPO, u, 0.5)), foto(m, chi + "_tempo_clic");
    m.pagina_debriefing(ScenaMissione::PAGINA_FOTO);
    for (int r = 0; r < m.rulli_foto(); ++r) {
        m.pagina_debriefing(ScenaMissione::PAGINA_FOTO);
        fa(m, in_mezzo(foglio_debriefing::linguetta_rullo(r, m.rulli_foto(), m.larghezza_linguetta_rullo()))), foto(m, chi + "_rullo" + std::to_string(r));
        for (int f = 0; f < 12; f += 3) m.foto_debriefing(f), foto(m, chi + "_rullo" + std::to_string(r) + "_foto");
        for (const double u : {0.1, 0.3, 0.5, 0.7, 0.9}) fa(m, nel(foglio_debriefing::MINIATURE, u, 0.5)), foto(m, chi + "_rullo" + std::to_string(r) + "_clic");
        for (const double v : {0.05, 0.22, 0.4, 0.9}) fa(m, nel(foglio_debriefing::DICHIARAZIONI, 0.2, v)), foto(m, chi + "_rullo" + std::to_string(r) + "_riga");
    }
    Tela t;
    m.disegna_valore(t);
    salva(t, m.palette(), chi + "_valore");
}

void rientro(ScenaMissione& m, const std::string& chi) {
    using R = ScenaMissione::Rientro;
    if (!m.materiale_del_volo()) return;
    m.apri_rientro(R::rapido), foto(m, chi + "_rapido");
    for (int riga = 0; riga < 4; ++riga)
        for (int k = 0; k < 4; ++k) {
            fa(m, in_mezzo(tavolo::campo(riga, k)));
            if (riga < 2) foto(m, chi + "_rapido_campo");
        }
    foto(m, chi + "_rapido_pieno");
    fa(m, in_mezzo(tavolo::CONSEGNA)), foto(m, chi + "_sviluppo");
    m.apri_rientro(R::tavolo), foto(m, chi + "_tavolo");
    std::map<int, int> per_rullo;
    for (const FotoTavolo& f : m.foto_del_tavolo()) ++per_rullo[static_cast<int>(f.rullo)];
    for (const auto& [r, n] : per_rullo)
        for (const int f : {0, n / 2, n - 1}) {
            m.scegli_foto_tavolo(static_cast<RulloTavolo>(r), f), foto(m, chi + "_tavolo_rullo" + std::to_string(r));
            const Rettangolo rf = m.riquadro_foto_tavolo();
            for (int k = 0; k < 4; ++k) fa(m, tasto(k)), foto(m, chi + "_lente" + std::to_string(k));
            Puntatore p;
            p.x = rf.x + rf.w / 3, p.y = rf.y + rf.h / 3, p.fermo_s = 0.1;
            m.puntatore(p), foto(m, chi + "_lente_mouse"), m.puntatore({});
            m.lente_tavolo(-1.0, -1.0, 0);
            for (const int k : {4, 5, 6, 7}) {   // il lampo, il negativo, il grado, l'interprete
                fa(m, in_mezzo(strumento_t(k)));
                for (int i = 0; i < (k == 4 ? 18 : 1); ++i) foto(m, chi + "_strumento" + std::to_string(k));
                if (k != 5) fa(m, tasto(k));
            }
            // quattro marche, una per livello e un'esca, col menù
            for (int livello = 0; livello < 4; ++livello) {
                fa(m, clic(rf.x + rf.w * (livello + 1) / 5, rf.y + rf.h / 2)), foto(m, chi + "_menu");
                for (int k = 0; k < livello; ++k) fa(m, in_mezzo(marca_t(0)));
                for (int k = 1; k < 4; ++k) fa(m, in_mezzo(marca_t(k))), foto(m, chi + "_menu_riga" + std::to_string(k));
                fa(m, in_mezzo(marca_t(4))), foto(m, chi + "_marca");
            }
            for (const double u : {0.05, 0.25, 0.45, 0.65, 0.85}) fa(m, nel(tavolo::STRISCIA, u, 0.5)), foto(m, chi + "_striscia");
        }
    for (int k = 0; k < 5; ++k) fa(m, in_mezzo(tavolo::linguetta(k))), foto(m, chi + "_linguetta" + std::to_string(k));
    m.elint_tavolo(true), foto(m, chi + "_elint"), m.elint_tavolo(false);
    m.apri_rientro(R::velina), foto(m, chi + "_velina");
    for (int k = 0; k < 4; ++k) fa(m, frecce(1, 0)), foto(m, chi + "_velina");
    m.apri_rientro(R::schema), foto(m, chi + "_schema");
    m.chiudi_rientro(), foto(m, chi + "_valore");
    const LavoroTavolo fatto = m.lavoro_tavolo();
    m.lavoro_tavolo() = {};
    m.apri_rientro(R::velina), foto(m, chi + "_velina_vuota");
    m.chiudi_rientro();
    m.lavoro_tavolo() = fatto;
}

// --- in volo ---

const char* const VISTE[] = {"frontale", "alta", "fianco_s", "fianco_d", "sensore", "carta", "basso", "console_s", "console_d"};

struct Volo {
    double lat = 50.62, lon = 9.95, quota = 600.0, prua = 250.0, ora = 11.0, secondi = 6.0;
};
std::unique_ptr<VoloProva> vola(const Volo& q) {
    auto v = std::make_unique<VoloProva>(dati);
    v->imposta_ora(q.ora * 3600.0);
    v->imposta_partenza(q.lat, q.lon, q.quota, q.prua);
    v->imposta_sole(290, q.ora, q.lat, q.lon);
    const int n = static_cast<int>(q.secondi * 60.0);
    for (int i = 0; i < n; ++i) {
        ComandiBanco c;
        c.torretta = i == 0;
        c.campo_stretto = i == 1;
        if (i < 40) c.volo.dir_x = 1;
        if (i >= 60 && i < 120) c.volo.dir_y = 1;
        if (i < 90) c.brandeggio.asse_x = 0.6, c.brandeggio.asse_y = -0.4;
        v->passo(c, DT);
    }
    return v;
}
Volo luce(const std::string& s) {
    Volo q;
    if (s == "sera") q.ora = 17.2, q.quota = 400.0;
    if (s == "notte") q.ora = 23.0, q.quota = 300.0;
    return q;
}

void viste(const std::string& quando) {
    auto v = vola(luce(quando));
    for (const char* q : VISTE) {
        const std::string vista = q;
        v->scegli_vista(vista), foto(*v, vista);
        foto(*v, vista + "_mezzo", 0.5);
        v->mostra_comandi(true), foto(*v, vista + "_comandi"), v->mostra_comandi(false);
        // il blocco appunti, foglio per foglio
        v->cambia_blocco();
        for (int f = 0; f < (vista == "frontale" ? 6 : 1); ++f) v->foglio_blocco(f), foto(*v, vista + "_blocco" + std::to_string(f));
        v->cambia_blocco();
        // ogni zona a 2× e a pieno schermo
        for (const char* z : {"palpebra", "volo", "mfd_s", "mfd_d", "minacce", "motori", "armi", "riserva", "manette", "avviamento", "carburante_pompe", "contromisure", "luci", "radio",
                              "navigazione_pnk", "radar_pannello", "guerra_elettronica", "iff", "sensori_alimentazione", "elettrico", "ossigeno"}) {
            const Rettangolo r = v->cockpit().zona(vista, z);
            if (r.w <= 0) continue;
            for (const auto& [x, y] : {std::pair{r.x + r.w / 2, r.y + r.h / 2}, std::pair{r.x + 2, r.y + 2}, std::pair{r.x + r.w - 3, r.y + r.h - 3}}) {
                v->ingrandisci(z, x, y), foto(*v, vista + "_2x_" + z);
                v->ingrandisci(z, x, y), foto(*v, vista + "_3x_" + z);
                v->scegli_vista(vista);
            }
        }
    }
    for (int k = 0; k < 7; ++k) v->scegli_vista("esterna"), foto(*v, "esterna" + std::to_string(k));
    v->scegli_vista("frontale");
    // la visiera
    v->cambia_visiera();
    for (int i = 0; i < 30; ++i) {
        v->passo({}, DT);
        if (i % 10 == 0) foto(*v, "visiera");
    }
    v->scegli_vista("alta"), foto(*v, "visiera_alta");
}

// I cartellini di una vista: il puntatore fermo su una griglia di punti. Un lavoro per vista: sono molte immagini
void cartellini(const std::string& vista) {
    auto v = vola(luce("giorno"));
    v->scegli_vista(vista);
    for (int y = 8; y < ALTEZZA_TELA; y += 24)
        for (int x = 10; x < LARGHEZZA_TELA; x += 40) v->puntatore({x, y, 10.0}), foto(*v, "aiuto");
}

// Le pagine degli MFD: tutte, nel frontale, a 2× e a pieno schermo, coi tasti premuti uno per uno
void pagine(const std::string& quando, int mfd) {
    auto v = vola(luce(quando));
    const std::string z = mfd == 0 ? "mfd_s" : "mfd_d";
    for (int p = 0; p < (mfd == 0 ? 8 : 9); ++p) {
        v->scegli_pagina(mfd, p);
        const std::string chi = z + "_pag" + std::to_string(p);
        v->scegli_vista("frontale"), foto(*v, chi);
        const Rettangolo r = v->cockpit().zona("frontale", z);
        v->ingrandisci(z, r.x + r.w / 2, r.y + r.h / 2), foto(*v, chi + "_2x");
        v->ingrandisci(z, r.x + r.w / 2, r.y + r.h / 2), foto(*v, chi + "_pieno");
        for (int k = 0; k < 10; ++k) {
            const Rettangolo f = k < 5 ? PIENO_SU : PIENO_GIU;   // fino alla 1.10.0 stavano dov'erano quelli della vista sensore
            const int larga = f.w / 5;
            v->passo(clic(f.x + larga / 2 + (k % 5) * larga, f.y + f.h / 2), DT), foto(*v, chi + "_tasto" + std::to_string(k));
        }
        for (int i = 0; i < 20; ++i) v->passo({}, DT);
        foto(*v, chi + "_dopo");
        v->scegli_vista("frontale"), v->scegli_pagina(mfd, p), foto(*v, chi + "_fine");
        v->scegli_vista("basso"), foto(*v, chi + "_basso");
    }
    if (mfd == 1) {
        // i canali e i campi della torretta, nel sensore
        v->scegli_vista("sensore");
        for (int k = 0; k < 6; ++k) {
            ComandiBanco c;
            c.canale = k % 2 == 0, c.campo_ciclo = k % 2 == 1;
            v->passo(c, DT), foto(*v, "sensore_canale");
        }
    } else {
        // la carta F3: lo zoom, lo spostamento, SEGUI
        v->scegli_vista("carta");
        const Rettangolo r = v->cockpit().zona("carta", "carta");
        for (int k = 0; k < 6; ++k) v->zoom_carta_controllo(1, r.x + r.w / 2 + 10 * k, r.y + r.h / 2), foto(*v, "carta_zoom" + std::to_string(k));
        ComandiBanco c;
        c.carta_dx = 40, c.carta_dy = -25;
        v->passo(c, DT), foto(*v, "carta_spostata");
        v->passo(in_mezzo(v->tasto_segui()), DT), foto(*v, "carta_segui");
    }
}

// L'HUD nei suoi modi, coi bersagli in aria e a terra, il casco, il cannone
void hud(const std::string& quando) {
    auto v = vola(luce(quando));
    const auto gira = [&](const std::string& che) {
        for (const char* vista : {"frontale", "alta", "fianco_s", "basso"}) v->scegli_vista(vista), foto(*v, che + "_" + vista);
        v->scegli_vista("frontale");
    };
    const auto passi = [&](int n, const ComandiBanco& c = {}) {
        v->passo(c, DT);
        for (int i = 1; i < n; ++i) v->passo({}, DT);
    };
    gira("nav");
    ComandiBanco g;
    g.griglia = true;
    passi(1, g), gira("griglia"), passi(1, g);
    for (int a = 0; a < 6; ++a) {   // i tasti della pagina ARMA
        ComandiBanco c;
        v->premi_tasto_mfd_prova(1, 1, c, a);
        passi(2, c), gira("arma" + std::to_string(a));
    }
    // la torretta su un oggetto della difesa, il laser, l'aggancio
    if (v->difesa() && !v->difesa()->istanze().empty()) {
        const Istanza& o = v->difesa()->istanze().front();
        v->punta_torretta_su(o.x, o.y, o.z + 2.0);
        ComandiBanco c;
        c.laser = c.baie = true;
        passi(30, c), gira("laser");
        c = {};
        c.aggancio = true;
        passi(30, c), gira("aggancio");
        passi(1, volta(1)), gira("lista");
    }
    v->prova_vpu(), gira("cannone");
    for (int k = 0; k < 4; ++k) v->prova_modo_cannone(k), foto(*v, "cannone_modo" + std::to_string(k));
    // un caccia davanti, l'IRST, il modo vicino, il casco, la pagina ВОЗД.
    const auto& s = v->aereo().stato();
    SorgenteIR q;
    const double p = v->aereo().prua() * 3.14159265358979 / 180.0;
    q.x = s.x + 6000.0 * std::sin(p), q.y = s.y + 6000.0 * std::cos(p), q.z = s.z + 150.0;
    v->aggiungi_aereo_prova(q);
    ComandiBanco c;
    v->prova_comando("irst", c);
    passi(120, c);
    v->scegli_pagina(0, 6), gira("irst");
    ComandiBanco mv;
    mv.modo_vicino = true;
    for (int k = 0; k < 5; ++k) {
        passi(10, mv), gira("vicino" + std::to_string(k));
        ComandiBanco ag;
        ag.aggancio = true;
        passi(20, ag), foto(*v, "vicino_aggancio");
    }
    v->prova_avviso("UN AVVISO DI PROVA SULL'HUD"), gira("avviso");
}

// I guasti, lo schianto, l'eiezione, la luce di cabina: ciò che copre la vista
void danni(const std::string& quando) {
    using K = SistemiAereo::Sistema;
    {
        auto v = vola(luce(quando));
        for (const K k : {K::motore1, K::idraulica1, K::carburante, K::rivestimento, K::torretta, K::baia}) v->sistemi_prova().colpisci(k, v->aereo_prova());
        v->sistemi_prova().incendia(0);
        for (int i = 0; i < 90; ++i) v->passo({}, DT);
        for (const char* vista : VISTE) v->scegli_vista(vista), foto(*v, std::string("guasti_") + vista);
        v->scegli_vista("esterna"), foto(*v, "guasti_esterna");
        v->scegli_pagina(1, 4), v->scegli_vista("frontale"), foto(*v, "guasti_stato");
    }
    {
        auto v = vola(luce(quando));
        for (int k = 0; k < 4; ++k) v->cambia_luce_cabina(), v->scegli_vista("frontale"), foto(*v, "luce"), v->scegli_vista("basso"), foto(*v, "luce_basso");
        ComandiBanco c;
        c.eiezione = true;
        for (int i = 0; i < 420; ++i) {
            v->passo(i < 5 ? c : ComandiBanco{}, DT);
            if (i % 30 == 0) v->scegli_vista(i % 60 ? "frontale" : "esterna"), foto(*v, "eiezione");
        }
    }
    {
        auto v = vola(luce(quando));
        for (int i = 0; i < 60 * 40 && !v->schiantato(); ++i) {
            ComandiBanco c;
            c.volo.dir_y = -1;
            v->passo(c, DT);
        }
        for (int i = 0; i < 60; ++i) v->passo({}, DT);
        for (const char* vista : VISTE) v->scegli_vista(vista), foto(*v, std::string("schianto_") + vista);
        v->scegli_vista("esterna"), foto(*v, "schianto_esterna");
    }
}

// Una missione o un esercizio: il decollo, qualche secondo in ogni vista, la pausa, la fine a comando e il debriefing
void breve(const std::string& quale, bool esercizio) {
    ScenaMissione m(dati, dati + (esercizio ? "/addestramento/" : "/missioni/") + quale + ".toml");
    foto(m, "briefing");
    m.passo(invio(), DT);
    for (int i = 0; i < 60 * 30 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        ComandiBanco c;
        if (i == 60) c.torretta = true;
        if (i == 400) c.volo.quota = true;
        m.passo(c, DT);
        if (i % 200 == 5) {
            const char* vista = VISTE[i / 200 % 9];
            m.volo().scegli_vista(vista), foto(m, std::string("volo_") + vista);
            m.volo().scegli_vista("frontale"), foto(m, "volo");
        }
    }
    if (m.fase() != ScenaMissione::Fase::volo) return debriefing(m, "fine", false);
    ComandiBanco p;
    p.pausa = true;
    m.passo(p, DT), foto(m, "pausa");
    for (int k = 0; k < 3; ++k) fa(m, frecce(0, 1)), foto(m, "pausa" + std::to_string(k));
    fa(m, clic(mezzo_x(pausa::riga(0)), mezzo_y(pausa::riga(0)))), foto(m, "ripreso");
    m.passo(p, DT), fa(m, clic(mezzo_x(pausa::riga(1)), mezzo_y(pausa::riga(1)))), foto(m, "opzioni"), fa(m, esc());
    fa(m, clic(mezzo_x(pausa::riga(2)), mezzo_y(pausa::riga(2))));
    debriefing(m, "chiusa", false);
}

void addestramento() {
    ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
    m.apri_scelta();
    fa(m, in_mezzo(ScenaMissione::BOTTONE_ADDESTRAMENTO));
    const int n = static_cast<int>(m.esercizi().size());
    for (int i = 0; i < n; ++i) foto(m, "esercizio" + std::to_string(i)), fa(m, frecce(0, 1));
    for (int i = 0; i < 3; ++i) {
        const Rettangolo r = ScenaMissione::riga_libero(i);
        for (const int x : {r.x + 5, r.x + r.w - 5}) fa(m, clic(x, r.y + 5)), foto(m, "libero" + std::to_string(i));
    }
    fa(m, in_mezzo(m.riga_esercizio(3))), foto(m, "clic_riga");
    fa(m, in_mezzo(ScenaMissione::VAI_ESERCIZIO)), foto(m, "vai");
    m.apri_addestramento(), fa(m, in_mezzo(ScenaMissione::TORNA_ESERCIZI)), foto(m, "torna");
    m.apri_addestramento(), m.scegli_esercizio(n - 1), foto(m, "volo_libero");
}

// La missione intera col pilota di prova, vista da ogni parte, poi il debriefing e il tavolo
void intera(const std::string& quale) {
    ScenaMissione m(dati, dati + "/missioni/" + quale + ".toml");
    PilotaProva pilota;
    PilotaTratti tratti;
    PilotaRicognizione ric(90.0, 215.0, 1200.0, -1.0, -1.0);
    const bool r = m.missione_di_ricognizione(), compiti = m.dati_missione().compiti.attivo();
    if (compiti) m.opzioni_gioco().regole.partenza_in_volo = m.opzioni_gioco().regole.fine_al_punto = true;
    else if (!r) PilotaProva::regole(m.opzioni_gioco().regole);
    m.passo(invio(), DT);
    Tela di_servizio;
    int k = 0;
    for (int i = 0; i < 60 * 1500 && m.fase() == ScenaMissione::Fase::volo; ++i) {
        m.passo(r ? ric.comandi(m.volo(), m.missione()) : compiti ? tratti.comandi(m.volo(), m.missione()) : pilota.comandi(m.volo(), m.missione()), DT);
        if (m.fase() != ScenaMissione::Fase::volo) break;
        const auto& im = m.volo().impatti();
        if (i % 10 == 0 && (!m.volo().bombe().empty() || (!im.empty() && m.volo().registrazione().t > m.volo().tempo() - 1.5))) m.disegna(di_servizio, 1.0, {});
        if (i % 600 != 599) continue;
        const std::string prima = m.volo().vista();
        for (int q = 0; q < 2; ++q, ++k) m.volo().scegli_vista(k % 10 == 9 ? "esterna" : VISTE[k % 10]), foto(m, "volo_" + m.volo().vista());
        m.volo().scegli_vista(prima), foto(m, "volo_" + prima);
    }
    m.rigiudica();
    debriefing(m, "fine", true);
    rientro(m, "tavolo");
    m.rigiudica();
    debriefing(m, "dopo_il_tavolo", false);
}

// --- il replay ---

void divina(const std::string& nastro) {
    ScenaReplay r(dati, RegistroComandi::carica(nastro));
    foto(r, "attesa");
    r.completa();
    r.pausa(true);
    const double d = r.durata();
    for (int k = 0; k <= 12; ++k) {
        r.salta(d * k / 12.0), r.completa();
        r.segui(false), foto(r, "tutta"), r.segui(true), foto(r, "segui");
        ComandiBanco c;
        c.mfd_attivo = true;
        fa(r, c), foto(r, "radar"), r.segui(false);
    }
    for (int k = 0; k < 8; ++k) fa(r, frecce(1, 0)), r.completa(), foto(r, "salto");
    for (const int v : {-1, -1, 1, 1, 1, 1}) fa(r, frecce(0, v)), foto(r, "velocita");
    for (const char* vista : {"pilota", "frontale", "esterna", "carta", "sensore"}) r.scegli_vista(vista), foto(r, vista);
    r.scegli_vista("divina");
    r.salta(d / 2.0), r.completa();
    ComandiBanco c;
    c.volo.riparti = true;
    r.passo(c, DT);
    for (int i = 0; i < 30; ++i) r.passo({}, DT);
    foto(r, "ripreso");
}

// Un nastro fino in fondo, poi il debriefing della missione rigiocata: i voli veri, coi loro verbali, fascicoli e compiti
void nastro_in_fondo(const std::string& nastro) {
    ScenaReplay r(dati, RegistroComandi::carica(nastro));
    r.completa();
    r.salta(r.durata()), r.completa();
    foto(r, "divina");
    ScenaMissione& m = r.dal_vivo();
    if (m.fase() == ScenaMissione::Fase::volo) {
        for (const char* vista : VISTE) m.volo().scegli_vista(vista), foto(m, vista);
        ComandiBanco c;
        c.fine_missione = true;
        m.passo(c, DT);
    }
    const std::string tav = nastro.substr(0, nastro.size() - 4) + ".tav";
    if (std::filesystem::exists(tav)) m.carica_tavolo(tav), m.rigiudica();
    debriefing(m, "nastro", true);
    if (std::filesystem::exists(tav)) {
        using R = ScenaMissione::Rientro;
        for (const R q : {R::rapido, R::sviluppo, R::tavolo, R::velina, R::schema}) m.apri_rientro(q), foto(m, "rientro");
        m.apri_rientro(R::velina);
        for (int k = 0; k < 12; ++k) fa(m, frecce(1, 0)), foto(m, "velina");
    }
}

void regia(const std::string& quale) {
    Riproduttore p(dati, Regia::carica(dati + "/regia/" + quale + ".toml"));
    static Servizi s;
    static const Comandi serie = Comandi::predefiniti();
    p.collega([](ScenaMissione& m) { m.usa_comandi(&s, serie, serie); });
    Tela t;
    int n = 0;
    while (p.fotogramma(t, 0.1))
        if (n++ % 8 == 0) salva(t, p.palette(), "scena" + std::to_string(p.indice()));
}

void banco() {
    BancoProva b(dati);
    for (int i = 0; i < 300; ++i) {
        ComandiBanco c;
        c.campo_stretto = i == 0 || i == 200;
        c.campo_largo = i == 120;
        if (i == 10) c.brandeggio.dir_x = 1;
        if (i >= 60 && i < 90) c.brandeggio.dir_y = -1;
        b.passo(c, DT);
        if (i % 30) continue;
        Tela t;
        b.disegna(t, 0.5, {{"UNA RIGA DI DIAGNOSTICA", "E UN'ALTRA"}, 60.0});
        salva(t, b.palette(), "banco");
    }
}

// I due pannelli copiati per il tablet, com'escono dal gioco: 160 × 168, uno sopra l'altro
void tablet(const std::string& quando) {
    auto v = vola(luce(quando));
    int fd[2];
    if (socketpair(AF_UNIX, SOCK_DGRAM, 0, fd) != 0) throw std::runtime_error("tablet: niente presa");
    const int largo = 1 << 20;
    setsockopt(fd[0], SOL_SOCKET, SO_SNDBUF, &largo, sizeof largo);
    TabletMfd q(fd[0]);
    if (send(fd[1], "ON", 2, 0) != 2) throw std::runtime_error("tablet: niente presa");
    ComandiBanco c;
    q.ingressi(*v, c);
    std::vector<std::uint8_t> b(TabletMfd::BYTE);
    long long ora = 0;
    const auto prendi = [&](const std::string& che) {
        orologio_ns = ora += 100'000'000;   // il tablet prende un'immagine ogni 50 ms: per lui l'orologio va avanti fra una e l'altra
        Tela t;
        q.disegna(*v, t, 1.0, {});
        if (recv(fd[1], b.data(), b.size(), MSG_DONTWAIT) != static_cast<ssize_t>(b.size())) throw std::runtime_error("tablet: niente immagine, " + che);
        Tela p(160, 336);
        std::copy(b.begin() + TabletMfd::INIZIO, b.end(), p.riga(0));
        salva(p, v->palette(), che);
    };
    for (const char* vista : VISTE)
        for (int k = 0; k < 9; ++k) v->scegli_vista(vista), v->scegli_pagina(0, std::min(k, 7)), v->scegli_pagina(1, k), prendi(std::string(vista) + std::to_string(k));
    v->scegli_vista("frontale");
    const Rettangolo r = v->cockpit().zona("frontale", "mfd_d");
    v->ingrandisci("mfd_d", r.x + 80, r.y + 80), v->ingrandisci("mfd_d", r.x + 80, r.y + 80), prendi("pieno");
    // senza l'ultravioletto: di notte le scale non si leggono
    ComandiBanco u;
    v->prova_comando("uv", u), v->prova_comando("uv", u);
    for (const char* vista : {"frontale", "fianco_s", "carta"}) v->scegli_vista(vista), prendi(std::string("senza_uv_") + vista);
}

// Quello che gli altri lavori non raggiungono (trovato con gcov, riga per riga)
void resto() {
    {   // il cartello dei cartellini di aiuto, il fascicolo sul tavolo voltato e chiuso col mouse
        ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
        ComandiBanco c;
        c.aiuti = true;
        fa(m, c), foto(m, "aiuti"), fa(m, c), foto(m, "aiuti"), m.passo({}, DT);
        const Rettangolo r = ScenaMissione::FOGLIO_FASCICOLO;
        for (const auto& [x, y] : {std::pair{r.x + r.w - 100, r.y + 200}, std::pair{r.x + 100, r.y + 200}, std::pair{r.x + r.w - 30, r.y + 5}, std::pair{r.x + r.w - 61, r.y + 5}, std::pair{r.x + r.w - 30, r.y + 16}, std::pair{r.x - 2, r.y + 200}})
            m.apri_fascicolo(1), fa(m, clic(x, y)), foto(m, "fascicolo_clic");
        // le novità dal comando, sotto la foto
        StatoTeatro st;
        st.sortite = 2, st.ora_h = 20.0;
        for (const char* ruolo : {"par", "cwar"}) st.aggiungi({StatoTeatro::Genere::elemento, ruolo, "sito", ruolo, 1.0, 900.0});
        m.imposta_stato(st), m.ricarica(), foto(m, "dal_comando");
    }
    {   // senza materiale, il tavolo vuoto; e il rullo VAL di un volo di prima della 1.4.0
        ScenaMissione m(dati, dati + "/missioni/porta_aperta.toml");
        m.opzioni_gioco().regole.tavolo_108 = false;
        m.passo(invio(), DT);
        for (int i = 0; i < 60; ++i) m.passo({}, DT);
        ComandiBanco c;
        c.fine_missione = true;
        m.passo(c, DT);
        m.pagina_debriefing(ScenaMissione::PAGINA_FOTO), m.rullo_debriefing(99), foto(m, "valore_di_prima");
        m.apri_rientro(ScenaMissione::Rientro::tavolo), foto(m, "tavolo_vuoto");
    }
    {   // un clic sulle strisce della linea del tempo, nella vista divina
        ScenaReplay r(dati, RegistroComandi::carica(nastri + "/v1.6.1_pilota.prz"));
        r.completa(), r.pausa(true);
        for (const int x : {60, 200, 344, 500, 630, 640, 40})
            for (const int y : {403, 405, 440}) fa(r, clic(x, y)), r.completa(), foto(r, "strisce_clic");
    }
    {   // i riquadri che il mouse afferra a pieno schermo: la torretta, la CART, la PIAN; e i pannelli del tablet al buio
        auto v = vola(luce("notte"));
        const auto riquadro = [&](const Rettangolo& r, const std::string& che) {
            Tela t;
            v->disegna(t, 1.0, {});
            if (r.w > 0) t.cornice(r.x, r.y, r.w, r.h, 15);
            salva(t, v->palette(), che);
        };
        for (const auto& [z, mfd, pag] : {std::tuple{"mfd_d", 1, 0}, std::tuple{"mfd_s", 0, 0}, std::tuple{"mfd_s", 0, 2}}) {
            v->scegli_vista("frontale"), v->scegli_pagina(mfd, pag);
            const Rettangolo r = v->cockpit().zona("frontale", z);
            for (int k = 0; k < 3; ++k) riquadro(mfd == 1 ? v->area_sfera() : v->area_carta(), "riquadro"), v->ingrandisci(z, r.x + r.w / 2, r.y + r.h / 2);
        }
    }
}

// Una serie 1 («seguimi») fatta a un volo di linea: il verbale dell'intercettazione. Il Prizrak si mette davanti e a sinistra, e dondola le ali
void verbale() {
    ScenaMissione m(dati, dati + "/missioni/bersaglio_di_controllo.toml");
    m.opzioni_gioco().regole.danni = 1;
    m.passo(invio(), DT);
    for (int i = 0; i < 120; ++i) m.passo({}, DT);
    VoloProva& v = m.volo();
    double x = 0, y = 0, z = 0, vx = 0, vy = 0;
    for (const BersaglioRadar& b : v.bersagli_cielo()) {
        const double vel = std::hypot(b.vx, b.vy);
        if (b.id < 1000 || vel < 70.0 || vel > 245.0 || b.z < v.terreno().quota(b.x, b.y) + 1200.0 || b.z > 9000.0) continue;
        x = b.x, y = b.y, z = b.z, vx = b.vx, vy = b.vy;
        break;
    }
    const double vel = std::hypot(vx, vy), pr = std::atan2(vx, vy), prua = pr * 180.0 / 3.14159265358979;
    if (vel <= 0.0) throw std::runtime_error("nessun volo di linea in cielo");
    v.aereo_prova().inizia(x + std::sin(pr) * 260.0 - std::cos(pr) * 80.0, y + std::cos(pr) * 260.0 + std::sin(pr) * 80.0, z + 20.0, prua, vel, 2500.0);
    for (int n = 0; n < 60 * 60 && m.fase() == ScenaMissione::Fase::volo; ++n) {
        const double errore = std::remainder(prua - v.aereo().prua(), 360.0), rollio = v.aereo().rollio();
        ComandiBanco q;
        q.volo.cloche_analogica = q.volo.manetta_analogica = true;
        q.volo.cloche_x = std::clamp((std::clamp(errore * 2.0, -40.0, 40.0) - rollio) / 60.0, -0.5, 0.5);
        if (n >= 180 && n < 180 + 90 * 4) q.volo.cloche_x = std::clamp((((n - 180) / 90) % 2 == 0 ? 30.0 : -30.0) - rollio, -20.0, 20.0) / 25.0;
        const double nz = std::clamp(1.0 / std::cos(std::clamp(rollio, -60.0, 60.0) * 3.14159265358979 / 180.0) + 0.004 * (z + 20.0 - v.aereo().stato().z) - 0.05 * v.aereo().velocita_verticale(), -1.0, 4.0);
        q.volo.cloche_y = nz >= 1.0 ? (nz - 1.0) / 6.0 : (nz - 1.0) / 3.5;
        q.volo.manetta = std::clamp(0.5 + (vel - v.aereo().velocita()) * 0.03, 0.0, 1.0);
        m.passo(q, DT);
    }
    ComandiBanco c;
    c.fine_missione = true;
    m.passo(c, DT);
    m.pagina_debriefing(ScenaMissione::PAGINE_DEBRIEFING - 1), foto(m, "verbale");
    for (int k = 0; k < 4; ++k) fa(m, frecce(0, 1)), foto(m, "verbale_giu");
}

std::vector<std::pair<std::string, std::function<void()>>> lavori() {
    std::vector<std::pair<std::string, std::function<void()>>> v;
    for (const std::string q : {"porta_aperta", "occhio_della_rhon", "poligono_in_casa", "misura"}) v.emplace_back("intera." + q, [q] { intera(q); });
    for (const std::string q : {"v1.6.1_pilota", "v0.98.0_guerra_porta_aperta"}) v.emplace_back("divina." + q, [q] { divina(nastri + "/" + q + ".prz"); });
    for (const std::string q : {"v1.4.0_porta_aperta_tavolo", "v1.5.1_occhio_della_rhon", "v0.96.0_non_essere_la_spiegazione", "v0.96.0_scorta_che_non_ce", "v0.97.0_crisi_poligono_in_casa",
                                "v0.91.1_es17_pilota", "v0.98.0_guerra_sosna_attaccata", "v0.104.0_cavalleria_a_terra", "v1.3.0_porta_aperta_dichiarazioni", "v0.72.6_pace_lauda",
                                "v1.6.0_clic_ogni_azione"})
        v.emplace_back("nastro." + q, [q] { nastro_in_fondo(nastri + "/" + q + ".prz"); });
    for (const std::string q : {"intro", "promo", "trailer"}) v.emplace_back("regia." + q, [q] { regia(q); });
    for (const std::string q : {"giorno", "sera", "notte"}) {
        v.emplace_back("viste." + q, [q] { viste(q); });
        v.emplace_back("danni." + q, [q] { danni(q); });
        v.emplace_back("hud." + q, [q] { hud(q); });
        if (q == "sera") continue;
        v.emplace_back("pagine_s." + q, [q] { pagine(q, 0); });
        v.emplace_back("pagine_d." + q, [q] { pagine(q, 1); });
        v.emplace_back("tablet." + q, [q] { tablet(q); });
    }
    for (const std::string q : VISTE) v.emplace_back("cartellini." + q, [q] { cartellini(q); });
    for (const std::string& q : file_di(dati + "/missioni")) {
        v.emplace_back("briefing." + q, [q] { briefing(q); });
        v.emplace_back("editor." + q, [q] { editor(q); });
        v.emplace_back("breve." + q, [q] { breve(q, false); });
    }
    for (const std::string& q : file_di(dati + "/addestramento")) v.emplace_back("esercizio." + q, [q] { breve(q, true); });
    v.emplace_back("ordini", ordini);
    v.emplace_back("rapida", rapida);
    v.emplace_back("opzioni", opzioni);
    v.emplace_back("addestramento", addestramento);
    v.emplace_back("banco", banco);
    v.emplace_back("resto", resto);
    v.emplace_back("verbale", verbale);
    return v;
}

}  // namespace

int main(int argc, char** argv) try {
    if (argc == 3 && std::string(argv[1]) == "elenco") {
        dati = argv[2];
        for (const auto& [nome, f] : lavori()) std::cout << nome << '\n';
        return 0;
    }
    if (argc != 5) {
        std::cerr << "schermate elenco <dati>\nschermate <dati> <nastri> <uscita> <lavoro>\n";
        return 2;
    }
    dati = argv[1], nastri = argv[2], uscita = argv[3], lavoro = argv[4];
    for (const auto& [nome, f] : lavori())
        if (nome == lavoro) {
            f();
            std::cout << lavoro << '\t' << quante << std::endl;
            return 0;
        }
    std::cerr << "lavoro sconosciuto: " << lavoro << '\n';
    return 2;
} catch (const std::exception& e) {
    std::cerr << lavoro << ": " << e.what() << '\n';
    return 1;
}
