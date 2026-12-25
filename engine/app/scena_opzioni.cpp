// La pagina delle opzioni (1.12.0, nodo 114): le voci a sinistra, a destra che cosa fa quella scelta e, sotto, l'effetto. Per GRAFICA e IMMAGINE è una
// finestra vera sul gioco, 320 × 180 punti presi uno per uno dalla vista di cabina, disegnata con le opzioni di adesso; il filtro del tubo passa su tutta la
// pagina, e quindi anche lì. Le altre schede hanno i loro strumenti: i livelli e l'onda del Morse, le regole del prossimo volo, la prova della mira, la
// tastiera, gli assi. Solo disegno: le voci e i clic stanno in opzioni.cpp

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include "fogli.hpp"
#include "mascherina.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "testo.hpp"

namespace prizrak {

using fogli::tinta8;

// Un volo solo da guardare, che non è quello del gioco: sta fermo in aria dove c'è da vedere quel che la voce cambia. Si costruisce la prima volta che serve
struct AnteprimaOpzioni {
    struct Posto {
        double lat, lon, sul_terreno, prua, ora;
        const char* regime;
        int x, y;   // da dove si ritaglia la vista
        const char* dove;
    };
    enum Quale { paese, bosco, sera, cumuli, pioggia, notte, N_POSTI };
    static constexpr Posto POSTI[N_POSTI] = {
        {50.532, 9.660, 170.0, 40.0, 15.2, "sereno", 320, 96, "FULDA, 170 M, IL POMERIGGIO"},
        {50.480, 9.950, 420.0, 150.0, 12.0, "sereno", 480, 120, "LA RHÖN, 420 M, MEZZOGIORNO"},
        {50.480, 9.900, 500.0, 200.0, 16.4, "sereno", 480, 130, "LA RHÖN COL SOLE BASSO"},
        {50.520, 9.900, 900.0, 100.0, 14.0, "postfrontale", 480, 24, "CUMULI DOPO IL FRONTE"},
        {50.520, 9.900, 700.0, 100.0, 13.0, "fronte_freddo", 160, 40, "SOTTO IL FRONTE"},
        {50.540, 9.700, 400.0, 60.0, 21.0, "sereno", 96, 180, "DI NOTTE, COI QUADRI ACCESI"},
    };
    std::unique_ptr<VoloProva> volo;
    std::array<std::shared_ptr<Tela>, N_POSTI> gia;   // la vista già disegnata, con le opzioni che vedi
    OpzioniGrafica con;
    int qui = -1;
    Palette pal;
    std::array<std::uint8_t, 256> posto{};   // da un colore della scena a quello della pagina
    unsigned disegni = 0;

    void prepara(const std::string& dati, const RegoleVolo& regole, const OpzioniGrafica& g, int quale, const Palette& carta) {
        OpzioniGrafica scena = g;
        scena.immagine = {};   // il tubo lo mette lo schermo, su tutta la pagina
        if (!(scena == con)) gia.fill(nullptr), qui = -1, con = scena;
        if (quale == qui) return;
        if (!volo) volo = std::make_unique<VoloProva>(dati), volo->imposta_regole(regole);
        const Posto& p = POSTI[quale];
        volo->imposta_ora(p.ora * 3600.0);
        volo->imposta_partenza(p.lat, p.lon, p.sul_terreno, p.prua);
        volo->imposta_sole(290, p.ora, p.lat, p.lon);
        volo->imposta_meteo(volo->meteo_dati().fisso(p.regime, 290, p.ora));
        volo->grafica(scena);
        if (!gia[static_cast<std::size_t>(quale)]) {
            auto t = std::make_shared<Tela>();
            SpiaScritte* spia = std::exchange(spia_scritte, nullptr);   // le scritte della cabina non sono di questa pagina
            volo->disegna(*t, 1.0, {});
            spia_scritte = spia;
            gia[static_cast<std::size_t>(quale)] = std::move(t);
        }
        qui = quale;
        colori(*gia[static_cast<std::size_t>(quale)], volo->palette(), carta);
    }

    // Lo schermo ha 256 colori soli: la pagina tiene i suoi, e quelli che non usa li prende la scena, dai più frequenti. Gli altri vanno al più vicino
    void colori(const Tela& t, const Palette& scena, const Palette& carta) {
        const auto della_pagina = [](int i) { return (i >= tinta::FOGLIO && i < tinta::FOTO) || (i >= tinta::MATITA_ROSSA && i < 144) || (i >= tinta::S_NERO && i <= tinta::S_BLU) || (i >= 32 && i < 40) || (i >= 56 && i < 64); };
        pal = carta;
        std::array<int, 256> conta{};
        for (int y = 0; y < t.altezza(); ++y)
            for (int x = 0; x < t.larghezza(); ++x) ++conta[t.at(x, y)];
        std::array<int, 256> ordine{};
        for (int i = 0; i < 256; ++i) ordine[static_cast<std::size_t>(i)] = i;
        std::stable_sort(ordine.begin(), ordine.end(), [&](int a, int b) { return conta[static_cast<std::size_t>(a)] > conta[static_cast<std::size_t>(b)]; });
        std::vector<int> liberi;
        for (int i = 0; i < 256; ++i)
            if (!della_pagina(i)) liberi.push_back(i);
        std::size_t k = 0;
        for (const int c : ordine) {
            const auto q = scena.rgb(c);
            if (k < liberi.size() && conta[static_cast<std::size_t>(c)] > 0) {
                pal.imposta(liberi[k], q[0], q[1], q[2]);
                posto[static_cast<std::size_t>(c)] = static_cast<std::uint8_t>(liberi[k++]);
                continue;
            }
            int meglio = 0;
            long minimo = 1L << 40;
            for (int i = 0; i < 256; ++i) {
                const auto p = pal.rgb(i);
                const long d = 2L * (p[0] - q[0]) * (p[0] - q[0]) + 4L * (p[1] - q[1]) * (p[1] - q[1]) + 3L * (p[2] - q[2]) * (p[2] - q[2]);
                if (d < minimo) minimo = d, meglio = i;
            }
            posto[static_cast<std::size_t>(c)] = static_cast<std::uint8_t>(meglio);
        }
    }
};

namespace {

// quale posto fa vedere quella voce
int posto_della_voce(const std::string& nome) {
    using A = AnteprimaOpzioni;
    if (nome == "OMBRE DEL RILIEVO") return A::sera;
    if (nome == "TERRENO") return A::bosco;
    if (nome == "DETTAGLIO DELLE NUBI") return A::cumuli;
    if (nome == "PIOGGIA SUL VETRO") return A::pioggia;
    if (nome == "RIFLESSI SUL VETRO" || nome == "LUMINOSITÀ") return A::notte;
    return A::paese;
}

}  // namespace

const Palette& ScenaMissione::palette_opzioni() const {
    const auto s = pagina_opzioni_->scheda();
    return anteprima_ && anteprima_->qui >= 0 && (s == PaginaOpzioni::grafica || s == PaginaOpzioni::immagine) ? anteprima_->pal : carta_;
}

void ScenaMissione::disegna_anteprima_opzioni(Tela& t, const std::string& voce) {
    const Rettangolo& r = pagina_opzioni::ANTEPRIMA;
    if (!anteprima_) anteprima_ = std::make_shared<AnteprimaOpzioni>();
    AnteprimaOpzioni& a = *anteprima_;
    const bool tubo = pagina_opzioni_->scheda() == PaginaOpzioni::immagine;
    const int quale = tubo ? AnteprimaOpzioni::paese : posto_della_voce(voce);
    a.prepara(dati_, opzioni_.regole, opzioni_.grafica, quale, carta_);
    const auto& p = AnteprimaOpzioni::POSTI[quale];
    const Tela& s = *a.gia[static_cast<std::size_t>(quale)];
    int x0 = p.x, y0 = p.y;
    if (voce == "BORDO DEL CASCO") x0 = 0, y0 = 0;
    if (voce == "IMMAGINI AL SECONDO") x0 = 0, y0 = 0;
    // sulla scheda del tubo la vista scorre piano avanti e indietro: la persistenza e l'instabilità si vedono solo su quel che si muove
    if (tubo) x0 = 320 + static_cast<int>(std::lround(120.0 * std::sin(a.disegni++ / 150.0)));
    // la cornice: il coperchio nero d'un quadro, con le quattro viti
    const Rettangolo c{r.x - 10, r.y - 10, r.w + 20, r.h + 20};
    for (int y = c.y; y < fondo(c); ++y)
        for (int x = c.x; x < destra(c); ++x) t.pixel(x, y, fogli::sfuma(x, y, 32, 2.6 - 1.2 * (y - c.y) / c.h, 1, 3));
    t.linea_orizzontale(c.x, destra(c) - 1, c.y, 36), t.linea_verticale(c.x, c.y, fondo(c) - 1, 35);
    t.linea_orizzontale(c.x, destra(c) - 1, fondo(c) - 1, 32), t.linea_verticale(destra(c) - 1, c.y, fondo(c) - 1, 32);
    for (const int x : {c.x + 4, destra(c) - 7})
        for (const int y : {c.y + 4, fondo(c) - 7}) t.rettangolo_pieno(x - 1, y - 1, 4, 4, 36), t.linea(x - 1, y + 2, x + 2, y - 1, 32), t.pixel(x - 1, y - 1, 38);
    t.linea_orizzontale(r.x - 1, destra(r), r.y - 1, 32), t.linea_verticale(r.x - 1, r.y - 1, fondo(r), 32);
    t.linea_orizzontale(r.x - 1, destra(r), fondo(r), 35), t.linea_verticale(destra(r), r.y - 1, fondo(r), 35);
    for (int y = 0; y < r.h; ++y) {
        const std::uint8_t* da = s.dati() + static_cast<std::size_t>(y0 + y) * s.larghezza() + x0;
        std::uint8_t* su = t.riga(r.y + y) + r.x;
        for (int x = 0; x < r.w; ++x) su[x] = a.posto[da[x]];
    }
    b7_.disegna(t, r.x, fondo(r) + 16, "DAL VIVO: " + std::string(p.dove), tinta::S_NERO);
    b7_.disegna(t, r.x, fondo(r) + 27, tubo ? "IL TUBO PASSA SU TUTTA LA PAGINA, E ANCHE QUI" : "UNA PARTE DELLA VISTA FRONTALE, PUNTO PER PUNTO", tinta::GRAFITE);
}

void ScenaMissione::disegna_opzioni(Tela& t) {
    namespace po = pagina_opzioni;
    const Rettangolo& fo = po::FOGLIO;
    const PaginaOpzioni& g = *pagina_opzioni_;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    static constexpr const char* LINGUETTE[PaginaOpzioni::N_SCHEDE] = {"GENERALE", "GRAFICA", "IMMAGINE", "VOLO", "MONDO", "TORRETTA", "TASTI", "JOYSTICK"};
    // le linguette dello schedario: quelle dietro prima, poi il foglio, poi quella davanti
    const auto linguetta = [&](int k, bool qui) {
        const Rettangolo r = PaginaOpzioni::linguetta(k);
        if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
        for (int y = 0; y < r.h; ++y) {
            const int smusso = std::max(4 - y, 0);
            for (int x = smusso; x < r.w - smusso; ++x) t.pixel(r.x + x, r.y + y, fogli::sfuma(r.x + x, r.y + y, tinta::FOGLIO, (qui ? 14.2 : 9.6) - 0.05 * y, 6, 15));
            t.pixel(r.x + smusso, r.y + y, tinta8(tinta::FOGLIO + (qui ? 15 : 12))), t.pixel(r.x + r.w - 1 - smusso, r.y + y, tinta8(tinta::FOGLIO + 6));
        }
        t.linea_orizzontale(r.x + 4, r.x + r.w - 5, r.y, tinta8(tinta::FOGLIO + (qui ? 15 : 12)));
        b7_.disegna(t, r.x + r.w / 2, r.y + 7, LINGUETTE[k], qui ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::centro);
    };
    for (int k = 0; k < PaginaOpzioni::N_SCHEDE; ++k)
        if (g.scheda() != k) linguetta(k, false);
    fogli::foglio(t, fo, 13.6, fogli::Carta::liscia, 40 + static_cast<std::uint64_t>(g.scheda()));
    linguetta(g.scheda(), true);
    {
        const Rettangolo r = PaginaOpzioni::linguetta(g.scheda());
        for (int x = r.x + 1; x < destra(r) - 1; ++x) t.pixel(x, fo.y, fogli::sfuma(x, fo.y, tinta::FOGLIO, 13.4, 6, 15));   // il taglio del foglio non passa sotto la linguetta aperta
    }
    const bool sui_comandi = g.scheda() == PaginaOpzioni::comandi || g.scheda() == PaginaOpzioni::joystick;
    t.linea_orizzontale(fo.x + 16, destra(fo) - 16, po::SERIE.y - 8, tinta::GRAFITE + 1);
    fogli::bottone(t, b7_, PaginaOpzioni::TORNA, "TORNA: ESC", tinta::MATITA_ROSSA);
    fogli::bottone(t, b7_, PaginaOpzioni::SERIE, "VALORI DI SERIE");
    if (sui_comandi) {
        fogli::bottone(t, b7_, PaginaOpzioni::PROFILO, "< " + fogli::entro(b7_, g.nome_profilo(), po::PROFILO.w - 40) + " >");
        fogli::bottone(t, b7_, PaginaOpzioni::COPIA, "SALVA COPIA");
        fogli::bottone(t, b7_, PaginaOpzioni::MASCHERINA, "MASCHERINA");
    } else {
        b7_.disegna(t, po::PROFILO.x + 8, po::SERIE.y + 7, "LE SCELTE RESTANO PER LA PROSSIMA VOLTA · FRECCE: VOCE E VALORE", tinta::GRAFITE);
    }
    const Rettangolo& sp = po::SPIEGA;
    // la spiegazione: il nome della voce, il testo a capo, e in fondo il valore di adesso e quello di serie
    const auto spiega = [&](const std::string& titolo, const std::string& testo, const std::string& piede = {}, int colore = tinta::S_NERO) {
        t.linea_verticale(sp.x - 12, sp.y, po::SERIE.y - 20, tinta::GRAFITE + 1);
        b10_.disegna(t, sp.x, sp.y, titolo, tinta::MATITA_ROSSA);
        t.linea_orizzontale(sp.x, destra(sp) - 1, sp.y + 14, tinta::GRAFITE + 1);
        int y = sp.y + 21;
        for (const std::string& r : fogli::a_capo_punti(b10_, testo, sp.w)) b10_.disegna(t, sp.x, y, r, tinta8(colore)), y += 15;
        if (!piede.empty()) b7_.disegna(t, sp.x, fondo(sp) - 8, piede, tinta::MATITA_BLU);
    };
    if (sui_comandi && !g.collegata()) {
        spiega(g.scheda() == PaginaOpzioni::comandi ? "TASTI" : "JOYSTICK", "I COMANDI SI CAMBIANO DAL GIOCO IN FINESTRA.");
        return;
    }
    if (g.scheda() == PaginaOpzioni::comandi) {
        const Rettangolo& lista = PaginaOpzioni::LISTA;
        const int xt = PaginaOpzioni::X_TASTO, xp = PaginaOpzioni::X_PULSANTE, y0 = PaginaOpzioni::Y_LISTA, h = PaginaOpzioni::ALTEZZA_RIGA;
        b7_.disegna(t, lista.x + 6, y0 - 14, "AZIONE", tinta::MATITA_ROSSA);
        b7_.disegna(t, xt, y0 - 14, "TASTO", tinta::MATITA_ROSSA);
        b7_.disegna(t, xp, y0 - 14, "PULSANTE", tinta::MATITA_ROSSA);
        t.linea_orizzontale(lista.x, destra(lista) - 1, y0 - 3, tinta::S_NERO);
        const auto righe = g.righe_comandi();
        std::string gruppo;
        for (int i = 0; i < g.prima_riga() && i < static_cast<int>(righe.size()); ++i)
            if (!righe[static_cast<std::size_t>(i)].gruppo.empty()) gruppo = righe[static_cast<std::size_t>(i)].gruppo;
        for (int i = g.prima_riga(); i < static_cast<int>(righe.size()) && i < g.prima_riga() + PaginaOpzioni::RIGHE_VISTE; ++i) {
            const auto& r = righe[static_cast<std::size_t>(i)];
            const int y = y0 + (i - g.prima_riga()) * h;
            // il gruppo che comincia: un filo rosso sopra
            if (!r.gruppo.empty() && i > g.prima_riga()) t.linea_orizzontale(lista.x, destra(lista) - 8, y - 1, tinta::MATITA_ROSSA + 1);
            else if (i % 2) for (int yy = y; yy < y + h - 1; ++yy) for (int x = lista.x; x < destra(lista) - 6; ++x) if (BAYER4[yy & 3][x & 3] < 5) t.pixel(x, yy, tinta8(tinta::FOGLIO + 11));
            if (i == g.riga_scelta()) fogli::riga_scelta(t, {lista.x, y, lista.w - 6, h - 1});
            b7_.disegna(t, lista.x + 6, y + 4, fogli::entro(b7_, r.nome, xt - lista.x - 14), r.fissa ? tinta::GRAFITE : tinta::S_NERO);
            const bool attesa = i == g.riga_scelta() && g.in_cattura();
            const auto tasto = attesa && g.cattura() == PaginaOpzioni::Cattura::tasto ? std::string("PREMI...") : r.tasti.empty() ? std::string("-") : r.tasti;
            const auto puls = attesa && g.cattura() == PaginaOpzioni::Cattura::pulsante ? std::string("PREMI...") : r.pulsanti.empty() ? std::string("-") : r.pulsanti;
            b7_.disegna(t, xt, y + 4, fogli::entro(b7_, tasto, xp - xt - 8), attesa ? tinta::MATITA_ROSSA : tinta::S_NERO);
            b7_.disegna(t, xp, y + 4, fogli::entro(b7_, puls, destra(lista) - xp - 12), attesa ? tinta::MATITA_ROSSA : tinta::S_NERO);
        }
        // quanto della lista si vede
        const int n = std::max(static_cast<int>(righe.size()), 1), tot = PaginaOpzioni::RIGHE_VISTE * h;
        t.rettangolo_pieno(destra(lista) - 4, y0, 4, tot, tinta8(tinta::FOGLIO + 9));
        t.rettangolo_pieno(destra(lista) - 4, y0 + tot * g.prima_riga() / n, 4, std::max(tot * PaginaOpzioni::RIGHE_VISTE / n, 4), tinta::GRAFITE);
        // a destra: la riga scelta per intero, la tastiera coi tasti che ha
        if (righe.empty()) return;
        const auto& q = righe[static_cast<std::size_t>(std::clamp(g.riga_scelta(), 0, static_cast<int>(righe.size()) - 1))];
        for (int i = 0; i <= g.riga_scelta() && i < static_cast<int>(righe.size()); ++i)
            if (!righe[static_cast<std::size_t>(i)].gruppo.empty()) gruppo = righe[static_cast<std::size_t>(i)].gruppo;
        const Rettangolo& k = po::TASTIERA;
        int y = fo.y + 26;
        const auto blocco_testo = [&](const Carattere& f, const std::string& s, int colore, int passo) {
            for (const std::string& r : fogli::a_capo_punti(f, s, k.w)) f.disegna(t, k.x, y, r, tinta8(colore)), y += passo;
        };
        blocco_testo(b7_, gruppo, tinta::GRAFITE, 12);
        blocco_testo(b10_, q.nome, tinta::MATITA_ROSSA, 13);
        y += 4;
        blocco_testo(b7_, "TASTO: " + (q.tasti.empty() ? std::string("NESSUNO") : q.tasti), tinta::S_NERO, 11);
        blocco_testo(b7_, "PULSANTE: " + (q.pulsanti.empty() ? std::string("NESSUNO") : q.pulsanti), tinta::S_NERO, 11);
        const auto pianta = Mascherina::pianta_tastiera();
        const double u = std::min(k.w / 22.5, k.h / 6.4);
        const auto& tasti = comandi_.tastiera.tasti;
        for (const auto& p : pianta) {
            const Rettangolo r{k.x + static_cast<int>(std::lround(p.x * u)), k.y + static_cast<int>(std::lround(p.y * u)), static_cast<int>(std::lround((p.x + p.w) * u)) - static_cast<int>(std::lround(p.x * u)) - 1,
                               static_cast<int>(std::lround((p.y + p.h) * u)) - static_cast<int>(std::lround(p.y * u)) - 1};
            const auto it = tasti.find(p.sc);
            const bool suo = it != tasti.end() && it->second == q.azione, usato = it != tasti.end();
            // un tasto di profilo: la faccia, il lume sopra, l'ombra sotto. Rosso quello dell'azione scelta, chiaro chi ha già un'azione, scuro chi è libero
            const int base = suo ? tinta::MATITA_ROSSA + 1 : tinta::FOGLIO + (usato ? 14 : 10);
            t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta8(base));
            t.linea_orizzontale(r.x, r.x + r.w - 1, r.y, tinta8(suo ? tinta::MATITA_ROSSA + 3 : tinta::FOGLIO + 15));
            t.linea_orizzontale(r.x, r.x + r.w - 1, r.y + r.h - 1, tinta8(suo ? tinta::MATITA_ROSSA : tinta::FOGLIO + 4));
            t.linea_verticale(r.x + r.w - 1, r.y, r.y + r.h - 1, tinta8(suo ? tinta::MATITA_ROSSA : tinta::FOGLIO + 6));
            const std::string s = Mascherina::scritta(p.sc, opzioni_.tastiera_italiana);
            if (b7_.misura(s) <= r.w - 3) b7_.disegna(t, r.x + r.w / 2, r.y + (r.h - 7) / 2, s, suo ? tinta8(tinta::FOGLIO + 15) : tinta::S_NERO, Allinea::centro);
            else if (cifre5_.misura(s) <= r.w - 2 && s[0] == 'F') cifre5_.disegna(t, r.x + r.w / 2, r.y + (r.h - 5) / 2, s, suo ? tinta8(tinta::FOGLIO + 15) : tinta::S_NERO, Allinea::centro);
        }
        y = fondo(k) + 14;
        blocco_testo(b7_, "ROSSO: IL TASTO DI QUESTA RIGA. CHIARI: TASTI CHE HANNO UN'AZIONE. SCURI: LIBERI.", tinta::GRAFITE, 11);
        y += 8;
        blocco_testo(b10_, !g.messaggio().empty() ? g.messaggio() : g.in_cattura() ? "PREMI IL TASTO O IL PULSANTE. ESC ANNULLA, BACKSPACE TOGLIE QUELLI CHE HA." : "CLIC SU UNA RIGA: NELLA COLONNA TASTO PER LA TASTIERA, IN QUELLA PULSANTE PER IL JOYSTICK. ROTELLA O FRECCE PER SCORRERE.",
                     g.messaggio().empty() && !g.in_cattura() ? tinta::S_NERO : tinta::MATITA_ROSSA, 13);
        y = std::max(y + 6, po::SERIE.y - 34);
        blocco_testo(b7_, "LA MASCHERINA DA STAMPARE SI RIFÀ DA SOLA: REPLAY/MASCHERINE/", tinta::GRAFITE, 11);
        return;
    }
    // le voci
    const int sotto = g.sotto_il_puntatore(), scelta = sotto >= 0 ? sotto : g.scelta();
    for (std::size_t i = 0; i < g.voci().size(); ++i) {
        const auto& v = g.voci()[i];
        if (v.scheda != g.scheda()) continue;
        if (!v.sezione.empty()) fogli::sezione(t, b7_, v.r.x + 2, v.r.y - 11, destra(v.r), v.sezione);
        if (static_cast<int>(i) == scelta) fogli::riga_scelta(t, {v.r.x, v.r.y, v.r.w, v.r.h - 1});
        b7_.disegna(t, v.r.x + 8, v.r.y + 6, v.nome, tinta::S_NERO);
        b7_.disegna(t, PaginaOpzioni::X_VALORE + 5, v.r.y + 6, "<", tinta::GRAFITE);
        const bool attesa = g.cattura() == PaginaOpzioni::Cattura::asse && static_cast<int>(i) == g.scelta();
        const std::string valore = attesa ? std::string("MUOVI...") : v.valore(), serie = pagina_opzioni_->valore_di_serie(i);
        // il valore cambiato da quello di serie è a penna blu
        b7_.disegna(t, (PaginaOpzioni::X_VALORE + PaginaOpzioni::X_FINE) / 2, v.r.y + 6, valore, attesa ? tinta::MATITA_ROSSA : serie.empty() || serie == valore ? tinta::S_NERO : tinta::MATITA_BLU, Allinea::centro);
        b7_.disegna(t, PaginaOpzioni::X_FINE - 10, v.r.y + 6, ">", tinta::GRAFITE);
        if (static_cast<int>(i) != scelta)
            for (int x = v.r.x; x < destra(v.r); x += 2) t.pixel(x, v.r.y + v.r.h - 1, tinta8(tinta::FOGLIO + 9));
    }
    const auto& voce = g.voci()[static_cast<std::size_t>(scelta)];
    if (!g.messaggio().empty()) spiega(voce.nome, g.messaggio(), {}, tinta::MATITA_ROSSA);
    else if (g.cattura() == PaginaOpzioni::Cattura::asse) spiega(voce.nome, "MUOVI L'ASSE FINO IN FONDO. ESC ANNULLA, BACKSPACE LO TOGLIE.", {}, tinta::MATITA_ROSSA);
    else {
        const std::string serie = pagina_opzioni_->valore_di_serie(static_cast<std::size_t>(scelta)), ora = voce.valore();
        spiega(voce.nome, voce.descrizione, "ADESSO: " + ora + (serie.empty() ? "" : serie == ora ? " · È IL VALORE DI SERIE" : " · DI SERIE: " + serie));
    }
    const Rettangolo pr = PaginaOpzioni::PROVA, cu = PaginaOpzioni::CURVA;
    switch (g.scheda()) {
        case PaginaOpzioni::grafica:
        case PaginaOpzioni::immagine: disegna_anteprima_opzioni(t, voce.nome); break;
        case PaginaOpzioni::generale: {
            // i livelli, a tacche come su un mixer, e l'onda del Morse com'è adesso: la sua altezza e il suo volume
            fogli::sezione(t, b7_, pr.x, pr.y - 12, destra(cu), "I LIVELLI");
            const Opzioni& o = g.opzioni();
            const std::array<std::pair<const char*, int>, 4> livelli{{{"TUTTO", o.volume_generale}, {"AEREO E MONDO", o.volume_effetti}, {"MORSE DELL'ARK", o.volume}, {"MUSICA", o.musica ? o.volume_musica : 0}}};
            int y = pr.y + 4;
            for (const auto& [nome, v] : livelli) {
                b7_.disegna(t, pr.x, y + 3, nome, tinta::S_NERO);
                for (int k = 0; k < 10; ++k) {
                    const Rettangolo q{pr.x + 120 + k * 26, y, 22, 13};
                    const bool acceso = k < v;
                    const int c = !acceso ? tinta::FOGLIO + 9 : k >= 8 ? tinta::MATITA_ROSSA : tinta::PENNA + 1;
                    t.rettangolo_pieno(q.x, q.y, q.w, q.h, tinta8(c));
                    if (acceso)
                        for (int yy = q.y + 1; yy < q.y + 5; ++yy)
                            for (int x = q.x + 1; x < destra(q) - 1; ++x)
                                if (BAYER4[yy & 3][x & 3] < 7) t.pixel(x, yy, tinta8(c + 1));
                    t.linea_orizzontale(q.x, destra(q) - 1, fondo(q) - 1, tinta8(tinta::FOGLIO + 5));
                }
                b7_.disegna(t, pr.x + 392, y + 3, v == 0 ? "MUTO" : std::to_string(v) + " SU 10", tinta::S_NERO);
                y += 21;
            }
            y += 14;
            fogli::sezione(t, b7_, pr.x, y - 6, destra(cu), "IL RADIOFARO IN CUFFIA, 10 MILLESIMI DI SECONDO");
            const Rettangolo q{pr.x, y + 8, 432, 64};
            t.rettangolo_pieno(q.x, q.y, q.w, q.h, 33);
            for (int x = 1; x < 10; ++x) t.linea_verticale(q.x + q.w * x / 10, q.y, fondo(q) - 1, 34);
            t.linea_orizzontale(q.x, destra(q) - 1, q.y + q.h / 2, 34);
            const double forza = o.volume / 10.0 * o.volume_generale / 10.0;
            int prima = q.y + q.h / 2;
            for (int x = 0; x < q.w; ++x) {
                const int yy = q.y + q.h / 2 - static_cast<int>(std::lround(forza * 28.0 * std::sin(2.0 * std::numbers::pi * o.tono_hz * 0.010 * x / q.w)));
                if (x) t.linea(q.x + x - 1, prima, q.x + x, yy, 62);
                prima = yy;
            }
            t.cornice(q.x - 1, q.y - 1, q.w + 2, q.h + 2, tinta::S_NERO);
            b7_.disegna(t, q.x, fondo(q) + 6, numero(o.tono_hz, 0) + " HZ" + (forza <= 0.0 ? ", MUTO" : ""), tinta::S_NERO);
            // un cartellino vero, come quelli che escono in cabina
            y = fondo(q) + 30;
            fogli::sezione(t, b7_, pr.x, y - 6, destra(cu), "IL CARTELLINO");
            const Rettangolo k{pr.x + 40, y + 10, 352, 26};
            if (o.aiuti) {
                t.rettangolo_pieno(k.x, k.y, k.w, k.h, 32);
                t.cornice(k.x, k.y, k.w, k.h, 62);
                b7_.disegna(t, k.x + 6, k.y + 5, "ANEMOMETRO: LA VELOCITÀ INDICATA, IN KM/H", 63);
                b7_.disegna(t, k.x + 6, k.y + 15, "ESCE DOPO " + numero(o.attesa_aiuto_s, 2) + " S CHE IL PUNTATORE È FERMO", 39);
            } else {
                for (int x = k.x; x < destra(k); x += 4) t.linea_orizzontale(x, x + 1, k.y, tinta::GRAFITE), t.linea_orizzontale(x, x + 1, fondo(k), tinta::GRAFITE);
                b7_.disegna(t, mezzo_x(k), k.y + 10, "SPENTO: NIENTE CARTELLINI IN CABINA", tinta::GRAFITE, Allinea::centro);
            }
            break;
        }
        case PaginaOpzioni::volo:
        case PaginaOpzioni::mondo: {
            // che cosa volerà: si vede a colpo d'occhio se il volo è standard
            fogli::sezione(t, b7_, pr.x, pr.y - 12, destra(cu), "IL PROSSIMO DECOLLO");
            const bool standard = g.opzioni().regole.standard();
            fogli::timbro(t, stampino_, destra(cu), pr.y + 6, standard ? "REGOLE VERE" : "NON STANDARD", standard ? tinta::PENNA + 1 : tinta::MATITA_ROSSA + 1, 9);
            int y = pr.y + 14;
            // le voci che sono un tanto del vero: una tacca ogni quarto, il vero a metà della riga
            std::vector<std::pair<std::string, double>> quanto;
            for (std::size_t i = 0; i < g.voci().size(); ++i) {
                const auto& v = g.voci()[i];
                if (v.scheda != g.scheda()) continue;
                const auto n = [](std::string s) {
                    std::replace(s.begin(), s.end(), ',', '.');
                    char* fine = nullptr;
                    const double q = std::strtod(s.c_str(), &fine);
                    return fine == s.c_str() ? -1.0 : q;
                };
                if (const double ora = n(v.valore()), vero = n(pagina_opzioni_->valore_di_serie(i)); ora >= 0.0 && vero > 0.0) quanto.emplace_back(v.nome, ora / vero);
            }
            const int yb = po::SERIE.y - 22 - 13 * static_cast<int>(quanto.size());
            if (standard) {
                b10_.disegna(t, pr.x, y, "Il volo è quello vero.", tinta::S_NERO);
            } else {
                b10_.disegna(t, pr.x, y, "Che cosa cambia:", tinta::S_NERO), y += 28;
                std::string dif = g.opzioni().regole.differenze();
                // una differenza per riga, finché c'è posto; poi quante ne restano
                std::vector<std::string> voci;
                for (std::size_t p = 0; p < dif.size();) {
                    const std::size_t q = std::min(dif.find(", ", p), dif.size());
                    voci.push_back(dif.substr(p, q - p)), p = q + 2;
                }
                const std::size_t posto = static_cast<std::size_t>(std::max((yb - 26 - y) / 13, 1));
                for (std::size_t k = 0; k < voci.size() && k < posto; ++k) {
                    const bool resto = k + 1 == posto && voci.size() > posto;
                    if (!resto) t.linea(pr.x + 2, y + 3, pr.x + 4, y + 5, tinta::MATITA_ROSSA), t.linea(pr.x + 4, y + 5, pr.x + 8, y, tinta::MATITA_ROSSA);
                    b7_.disegna(t, pr.x + 16, y, resto ? "E ALTRE " + std::to_string(voci.size() - k) : fogli::entro(b7_, voci[k], 410), tinta::S_NERO);
                    y += 13;
                }
            }
            if (standard && g.scheda() == PaginaOpzioni::volo) {
                // il velivolo di fianco, con l'incidenza e il fattore di carico che le regole gli danno
                const DisegnoModello& a = disegno_dell_arma("prizrak", false, 11.0);
                const int ax = pr.x + 96, ay = yb - 46 - a.h;
                fogli::stendi(t, a, ax, ay, tinta::FOGLIO, 5.0, 14.6, 5, 15, tinta::GRAFITE + 1, tinta::S_NERO);
                const double inc = g.opzioni().regole.alfa_max * std::numbers::pi / 180.0;
                const int nx = ax, ny = ay + a.h * 5 / 8;
                for (int k = 0; k < 72; ++k) t.pixel(nx - k, ny, k % 6 < 4 ? tinta::GRAFITE : tinta8(tinta::FOGLIO + 13));
                t.linea(nx, ny, nx - static_cast<int>(70.0 * std::cos(inc)), ny + static_cast<int>(70.0 * std::sin(inc)), tinta::MATITA_ROSSA);
                for (int k = 0; k <= 40; ++k) t.pixel(nx - static_cast<int>(52.0 * std::cos(inc * k / 40.0)), ny + static_cast<int>(52.0 * std::sin(inc * k / 40.0)), tinta::MATITA_ROSSA);
                b7_.disegna(t, nx - 88, ny - 12, "INCIDENZA " + numero(g.opzioni().regole.alfa_max, 0) + "°", tinta::MATITA_ROSSA);
                const int gx = ax + a.w + 26, gh = std::clamp(static_cast<int>(g.opzioni().regole.nz_max * 7.0), 14, 84), g0 = ay + a.h - 6;
                t.linea_verticale(gx, g0 - gh, g0, tinta::PENNA + 1), t.linea_verticale(gx + 1, g0 - gh, g0, tinta::PENNA + 1);
                for (int k = 0; k < 6; ++k) t.linea_orizzontale(gx - k / 2, gx + 1 + k / 2, g0 - gh + k, tinta::PENNA + 1);
                b7_.disegna(t, gx + 10, g0 - gh, numero(g.opzioni().regole.nz_max, 0) + " G", tinta::PENNA + 1);
            }
            fogli::sezione(t, b7_, pr.x, yb - 16, destra(cu), "QUANTO DEL VERO");
            y = yb;
            for (const auto& [nome, q] : quanto) {
                b7_.disegna(t, pr.x, y, nome, tinta::S_NERO);
                const Rettangolo b{pr.x + 160, y, 208, 8};
                t.rettangolo_pieno(b.x, b.y, b.w, b.h, tinta8(tinta::FOGLIO + 9));
                const int w = std::clamp(static_cast<int>(std::lround(q * b.w / 2.0)), 0, b.w);
                for (int yy = b.y; yy < fondo(b); ++yy)
                    for (int x = b.x; x < b.x + w; ++x) t.pixel(x, yy, fogli::sfuma(x, yy, std::abs(q - 1.0) < 0.01 ? tinta::PENNA : tinta::MATITA_ROSSA, 1.7 - 0.12 * (yy - b.y), 0, 2));
                t.linea_verticale(mezzo_x(b), b.y - 2, fondo(b), tinta::S_NERO);
                b7_.disegna(t, destra(b) + 8, y, q < 0.005 ? "NIENTE" : std::abs(q - 1.0) < 0.01 ? "VERO" : "× " + numero(q, 2), tinta::S_NERO);
                y += 13;
            }
            b7_.disegna(t, pr.x, po::SERIE.y - 19, "UN VOLO NON STANDARD LO DICE IL DEBRIEFING, E IL NASTRO LO RIFÀ UGUALE.", tinta::GRAFITE);
            break;
        }
        case PaginaOpzioni::torretta: {
            // la prova del comando, con la legge vera: la mira si muove come in volo
            fogli::sezione(t, b7_, pr.x, pr.y - 12, destra(pr), "PROVA DEL COMANDO");
            t.rettangolo_pieno(pr.x, pr.y, pr.w, pr.h, tinta8(tinta::FOGLIO + 8));
            for (int y = pr.y; y < fondo(pr); ++y)
                for (int x = pr.x; x < destra(pr); ++x)
                    if (((x - pr.x) % 20 == 0 && y % 2) || ((y - pr.y) % 20 == 0 && x % 2)) t.pixel(x, y, tinta8(tinta::FOGLIO + 6));
            for (int k = 1; k < 4; ++k) t.linea_verticale(pr.x + pr.w * k / 4, pr.y, fondo(pr) - 1, tinta8(tinta::FOGLIO + 5)), t.linea_orizzontale(pr.x, destra(pr) - 1, pr.y + pr.h * k / 4, tinta8(tinta::FOGLIO + 5));
            t.cornice(pr.x, pr.y, pr.w, pr.h, tinta::S_NERO);
            t.imposta_ritaglio({pr.x + 1, pr.y + 1, pr.w - 2, pr.h - 2});
            const int rx = pr.x + pr.w / 2 + static_cast<int>(std::lround(g.prova_x() * pr.w)), ry = pr.y + pr.h / 2 - static_cast<int>(std::lround(g.prova_y() * pr.w));
            for (const int s : {-1, 1}) t.linea_orizzontale(rx + std::min(s * 4, s * 14), rx + std::max(s * 4, s * 14), ry, tinta::MATITA_ROSSA), t.linea_verticale(rx, ry + std::min(s * 4, s * 14), ry + std::max(s * 4, s * 14), tinta::MATITA_ROSSA);
            t.cornice(rx - 9, ry - 7, 19, 15, tinta::MATITA_ROSSA);
            t.togli_ritaglio();
            b7_.disegna(t, pr.x, fondo(pr) + 6, "TASTIERINO, STICK O MOUSE QUI DENTRO", tinta::S_NERO);
            b7_.disegna(t, pr.x, fondo(pr) + 17, "ADESSO " + numero(g.velocita_prova(), 2) + " CAMPI/S", tinta::S_NERO);
            // la curva dell'asse: la stessa legge, per ogni deflessione
            fogli::sezione(t, b7_, cu.x, cu.y - 12, destra(cu), "CURVA DELL'ASSE");
            t.rettangolo_pieno(cu.x, cu.y, cu.w, cu.h, tinta8(tinta::FOGLIO + 14));
            for (int k = 1; k < 5; ++k) t.linea_verticale(cu.x + cu.w * k / 5, cu.y, fondo(cu) - 1, tinta8(tinta::FOGLIO + 10)), t.linea_orizzontale(cu.x, destra(cu) - 1, cu.y + cu.h * k / 5, tinta8(tinta::FOGLIO + 10));
            t.cornice(cu.x, cu.y, cu.w, cu.h, tinta::S_NERO);
            const double massimo = std::max(g.velocita_asse(1.0), 0.01);
            int prima = fondo(cu) - 2;
            for (int x = 1; x < cu.w - 1; ++x) {
                const double v = g.velocita_asse(static_cast<double>(x) / (cu.w - 2)) / massimo;
                const int y = fondo(cu) - 2 - static_cast<int>(std::lround(v * (cu.h - 4)));
                t.linea(cu.x + x - 1 + (x == 1), prima, cu.x + x, y, tinta::PENNA + 1), t.pixel(cu.x + x, y + 1, tinta::PENNA + 1);
                prima = y;
            }
            b7_.disegna(t, cu.x, fondo(cu) + 6, "DEFLESSIONE DA 0 A 1", tinta::S_NERO);
            b7_.disegna(t, cu.x, fondo(cu) + 17, "FINO A " + numero(massimo, 2) + " CAMPI/S", tinta::S_NERO);
            break;
        }
        case PaginaOpzioni::joystick: {
            // quel che il dispositivo dice in questo momento: si vede se l'asse è quello giusto
            b10_.disegna(t, fo.x + 18, fo.y + 12, fogli::entro(b10_, g.profilo_del_joystick(), 420), tinta::S_NERO);
            const auto d = g.dispositivi();
            fogli::sezione(t, b7_, pr.x, pr.y - 12, destra(cu), "ASSI E PULSANTI, ADESSO");
            if (d.empty()) {
                b10_.disegna(t, pr.x, pr.y + 8, "Collega un joystick: qui si vedono i suoi assi muoversi.", tinta::GRAFITE);
                break;
            }
            const auto& q = d.front();
            const std::size_t na = std::min<std::size_t>(q.assi.size(), 8), nb = std::min<std::size_t>(q.pulsanti.size(), 32);
            for (std::size_t a = 0; a < na; ++a) {
                const int y = pr.y + 4 + static_cast<int>(a) * 16;
                b7_.disegna(t, pr.x, y + 1, std::to_string(a), tinta::S_NERO);
                const Rettangolo r{pr.x + 14, y, 200, 10};
                t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 8));
                t.cornice(r.x, r.y, r.w, r.h, tinta8(tinta::GRAFITE + 1));
                const int v = static_cast<int>(std::lround(q.assi[a] * 98.0));
                t.rettangolo_pieno(mezzo_x(r) + std::min(v, 0), r.y + 1, std::max(std::abs(v), 1), r.h - 2, tinta::PENNA + 1);
                t.linea_verticale(mezzo_x(r), r.y - 1, fondo(r), tinta::S_NERO);
            }
            for (std::size_t b = 0; b < nb; ++b) {
                const Rettangolo r{pr.x + 236 + static_cast<int>(b % 8) * 25, pr.y + 4 + static_cast<int>(b / 8) * 17, 22, 13};
                t.rettangolo_pieno(r.x, r.y, r.w, r.h, q.pulsanti[b] ? tinta8(tinta::MATITA_ROSSA) : tinta8(tinta::FOGLIO + 12));
                t.cornice(r.x, r.y, r.w, r.h, tinta8(tinta::GRAFITE + 1));
                b7_.disegna(t, mezzo_x(r), r.y + 3, std::to_string(b + 1), q.pulsanti[b] ? tinta8(tinta::FOGLIO + 15) : tinta::S_NERO, Allinea::centro);
            }
            b7_.disegna(t, pr.x + 236, pr.y + 80, "CAPPELLO " + std::string(q.cappello_y > 0 ? "SU" : q.cappello_y < 0 ? "GIÙ" : "") + std::string(q.cappello_x > 0 ? " DESTRA" : q.cappello_x < 0 ? " SINISTRA" : ""), tinta::S_NERO);
            // le due curve di risposta, con la stessa legge degli ingressi, e il punto dov'è adesso l'asse
            const MappaJoystick* m = g.mappa_del_joystick();
            if (!m) break;
            const auto legge = [](double v, double z, double e) { return v <= z ? 0.0 : std::pow(std::min((v - z) / std::max(1.0 - z, 1e-6), 1.0), e); };
            const auto risposta = [&](int x, const char* titolo, double z, double e, std::initializer_list<int> assi) {
                const Rettangolo r{x, pr.y + 164, 204, 100};
                fogli::sezione(t, b7_, r.x, r.y - 14, destra(r), titolo);
                t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta8(tinta::FOGLIO + 14));
                for (int k = 1; k < 4; ++k) t.linea_verticale(r.x + r.w * k / 4, r.y, fondo(r) - 1, tinta8(tinta::FOGLIO + 10)), t.linea_orizzontale(r.x, destra(r) - 1, r.y + r.h * k / 4, tinta8(tinta::FOGLIO + 10));
                const auto in_y = [&](double v) { return fondo(r) - 3 - static_cast<int>(std::lround(v * (r.h - 6))); };
                // la zona morta, a retino
                const int zx = static_cast<int>(std::lround(z * (r.w - 3)));
                for (int y = r.y + 1; y < fondo(r) - 1; ++y)
                    for (int k = 1; k <= zx; ++k)
                        if (((r.x + k) + y) % 3 == 0) t.pixel(r.x + k, y, tinta::MATITA_ROSSA + 1);
                for (int k = 2; k < r.w - 1; ++k) {
                    const int ya = in_y(legge(static_cast<double>(k - 1) / (r.w - 2), z, e)), yb = in_y(legge(static_cast<double>(k) / (r.w - 2), z, e));
                    t.linea(r.x + k - 1, ya, r.x + k, yb, tinta::PENNA + 1), t.pixel(r.x + k, yb + 1, tinta::PENNA + 1);
                }
                t.cornice(r.x, r.y, r.w, r.h, tinta::S_NERO);
                for (const int a : assi)
                    if (a >= 0 && a < static_cast<int>(q.assi.size())) {
                        const double v = std::min(std::abs(q.assi[static_cast<std::size_t>(a)]), 1.0);
                        t.rettangolo_pieno(std::clamp(r.x + 1 + static_cast<int>(std::lround(v * (r.w - 3))), r.x + 3, destra(r) - 4) - 2, in_y(legge(v, z, e)) - 2, 5, 5, tinta::MATITA_ROSSA);
                    }
            };
            risposta(pr.x, "RISPOSTA DELLA CLOCHE", m->zona_cloche, m->curva_cloche, {m->asse_rollio, m->asse_beccheggio});
            risposta(destra(cu) - 204, "RISPOSTA DELLA PEDALIERA", m->zona_pedaliera, m->curva_pedaliera, {m->asse_pedaliera});
            b7_.disegna(t, pr.x, pr.y + 270, "A DESTRA LA DEFLESSIONE, IN ALTO IL COMANDO. A RETINO LA ZONA MORTA.", tinta::GRAFITE);
            break;
        }
        default: break;
    }
}

}  // namespace prizrak
