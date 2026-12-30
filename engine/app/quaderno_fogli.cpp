// Il quaderno del pilota: il disegno delle pagine. I bozzetti da cui vengono sono in docs/immagini/obiettivi (tools/stile/bozzetti_obiettivi.py).
// Ogni pagina si disegna intera e registra le sue celle; i conti li fa statistiche.cpp.

#include <algorithm>
#include <cmath>
#include <exception>

#include "fogli.hpp"
#include "quaderno.hpp"
#include "stato_teatro.hpp"

namespace prizrak {

namespace {

using namespace quaderno;
using fogli::tinta8;

constexpr int NERO = tinta::S_NERO, GRIGIO = tinta::GRAFITE + 1, ROSSO = tinta::MATITA_ROSSA + 1, BLU = tinta::MATITA_BLU + 1, PENNA = tinta::PENNA;
constexpr int RIGA = tinta::FOGLIO + 9;
constexpr int PASSO = 14;   // una riga di numeri
constexpr const char* GRADI[] = {"BRONZO", "ARGENTO", "ORO"};
constexpr int METALLI[] = {fogli::RAME, fogli::ACCIAIO, fogli::OTTONE};

void matita_doppia(Tela& t, const Rettangolo& r, std::uint64_t seme) {
    const auto c = tinta8(ROSSO), d = tinta8(ROSSO + 1);
    matita(t, r.x, r.y, destra(r) - 1, r.y, c, seme, 0.9), matita(t, destra(r) - 1, r.y, destra(r) - 1, fondo(r) - 1, c, seme + 1, 0.9);
    matita(t, destra(r) - 1, fondo(r) - 1, r.x, fondo(r) - 1, c, seme + 2, 0.9), matita(t, r.x, fondo(r) - 1, r.x, r.y, c, seme + 3, 0.9);
    matita(t, r.x + 1, r.y + 1, destra(r), r.y + 1, d, seme + 4, 0.45), matita(t, r.x + 1, fondo(r), destra(r), fondo(r), d, seme + 5, 0.45);
}

// una stellina d'oro: in quella riga c'è un obiettivo
void stella(Tela& t, int x, int y) {
    constexpr int P[][3] = {{0, -2, 6}, {-1, -1, 5}, {0, -1, 7}, {1, -1, 5}, {-2, 0, 4}, {-1, 0, 6}, {0, 0, 7}, {1, 0, 5}, {2, 0, 3}, {-1, 1, 4}, {0, 1, 5}, {1, 1, 3}, {0, 2, 3}};
    for (const auto& p : P) t.pixel(x + p[0], y + p[1], tinta8(fogli::OTTONE + p[2]));
}

// una borchia del metallo del grado; vuota se non è preso
void borchia(Tela& t, int cx, int cy, int metallo, bool presa) {
    for (int y = -5; y <= 5; ++y)
        for (int x = -5; x <= 5; ++x) {
            const int d = x * x + y * y;
            if (d > 28) continue;
            if (d > 17) t.pixel(cx + x, cy + y, tinta8(presa ? NERO : GRIGIO));
            else if (presa) t.pixel(cx + x, cy + y, fogli::sfuma(cx + x, cy + y, metallo, 4.3 - 0.75 * (x + y), 1, 7));
        }
}

std::string quante(int n, const char* una, const char* piu) { return std::to_string(n) + " " + (n == 1 ? una : piu); }

std::string giorno(const FattiSortita& f) {
    const std::string s = quando_a_parole(f.quando ? &*f.quando : nullptr);
    return s.size() >= 10 ? s.substr(0, 6) + s.substr(8, 2) : s;
}

// il primo numero tondo da `v` in su: la cima di un grafico
double tondo(double v) {
    if (v <= 0.0) return 1.0;
    const double p = std::pow(10.0, std::floor(std::log10(v)));
    for (const double m : {1.0, 1.5, 2.0, 3.0, 4.0, 5.0, 6.0, 8.0})
        if (v <= m * p * (1.0 + 1e-9)) return m * p;
    return 10.0 * p;
}

}  // namespace

// --- la carta ---

void Quaderno::prepara_fondo(const std::vector<std::uint8_t>& legno) {
    Tela t(TELA.w, TELA.h);
    if (legno.size() == static_cast<std::size_t>(TELA.w) * TELA.h) std::copy(legno.begin(), legno.end(), t.riga(0));
    else t.riempi(tinta8(tinta::LEGNO + 6));
    fogli::ombra(t, COPERTINA, 5);
    // la tela blu: la trama in diagonale
    for (int y = COPERTINA.y; y < fondo(COPERTINA); ++y)
        for (int x = COPERTINA.x; x < destra(COPERTINA); ++x) {
            const bool orlo = x == COPERTINA.x || y == COPERTINA.y, sotto = x == destra(COPERTINA) - 1 || y == fondo(COPERTINA) - 1;
            const double trama = 1.2 + 0.7 * ((x + y) % 3 == 0) + 0.8 * (rumore(static_cast<std::uint64_t>(x), static_cast<std::uint64_t>(y), 21) - 0.5) + (orlo ? 1.4 : sotto ? -1.2 : 0.0);
            t.pixel(x, y, fogli::sfuma(x, y, fogli::SMALTO_BLU, trama, 0, 4));
        }
    for (const Rettangolo& p : {SINISTRA, DESTRA}) {
        const bool sx = p.x == SINISTRA.x;
        for (int o = 3; o >= 1; --o) t.linea_verticale(sx ? p.x - o : destra(p) - 1 + o, p.y + o, fondo(p) - 1 - o, tinta8(tinta::FOGLIO + (o % 2 ? 6 : 12)));   // i fogli sotto
        for (int y = p.y; y < fondo(p); ++y)
            for (int x = p.x; x < destra(p); ++x) {
                const double dorso = std::abs(x - (DESTRA.x - 4)), orlo = std::min(y - p.y, fondo(p) - 1 - y);
                const double g = rumore(static_cast<std::uint64_t>(x), static_cast<std::uint64_t>(y), 33);
                const double v = 13.3 + (g < 0.008 ? -0.9 : 0.0) + 0.25 * (g - 0.5) - 4.2 * std::exp(-dorso / 7.0) - 0.7 * std::exp(-orlo / 4.0);
                t.pixel(x, y, fogli::sfuma(x, y, tinta::FOGLIO, v, 5, 15));
            }
    }
    // la cucitura
    t.rettangolo_pieno(DESTRA.x - 8, DESTRA.y, 8, DESTRA.h, tinta8(tinta::FOGLIO + 6));
    for (int y = DESTRA.y; y < fondo(DESTRA); ++y) {
        t.pixel(DESTRA.x - 8, y, tinta8(tinta::FOGLIO + 8)), t.pixel(DESTRA.x - 5, y, tinta8(tinta::FOGLIO + 3));
        t.pixel(DESTRA.x - 4, y, tinta8(tinta::FOGLIO + (y % 12 < 8 ? 2 : 8))), t.pixel(DESTRA.x - 1, y, tinta8(tinta::FOGLIO + 9));
    }
    fondo_.assign(t.dati(), t.dati() + static_cast<std::size_t>(TELA.w) * TELA.h);
    try {
        pianta_ = DisegnoModello::di(Modello::carica(dati_ + "/modelli/prizrak.toml"), DisegnoModello::Vista::alto_muso_su, 11.0);
    } catch (const std::exception&) {
        pianta_ = {};
    }
}

// --- i pezzi ---

std::string Quaderno::entro(const Carattere& f, const std::string& s, int w) const { return fogli::entro(f, s, w); }

void Quaderno::titolo(Tela& t, int x, const std::string& s, const std::string& a_destra) {
    const int libero = W_TESTO - (a_destra.empty() ? 0 : b7_.misura(a_destra) + 12);
    if (a14_.misura(s) <= libero) a14_.disegna(t, x, Y_TITOLO, s, tinta8(NERO));
    else b10_.disegna(t, x, Y_TITOLO + 4, entro(b10_, s, libero), tinta8(NERO));
    if (!a_destra.empty()) b7_.disegna(t, x + W_TESTO, Y_TITOLO + 6, a_destra, tinta8(GRIGIO), Allinea::destra);
    t.linea_orizzontale(x, x + W_TESTO, Y_FILO, tinta8(NERO));
}

void Quaderno::sezione(Tela& t, int x, int y, int w, const std::string& s, const std::string& a_destra) {
    b7_.disegna(t, x, y, s, tinta8(NERO));
    if (!a_destra.empty()) b7_.disegna(t, x + w, y, a_destra, tinta8(GRIGIO), Allinea::destra);
    t.linea_orizzontale(x, x + w, y + 11, tinta8(NERO));
}

bool Quaderno::cella(Tela& t, Cella c, bool riga) {
    const Posto& s = luogo().scelto;
    const bool sua = c.frecce && scrive_ == Scrive::no && c.che == s.che && c.a == s.a && c.b == s.b;
    if (sua && riga) fogli::riga_scelta(t, c.r);
    else if (sua) matita_doppia(t, c.r, 71);
    celle_.push_back(c);
    return sua;
}

int Quaderno::registra(const Numero& n) {
    numeri_.push_back(n);
    return static_cast<int>(numeri_.size()) - 1;
}

void Quaderno::riga_numero(Tela& t, int x, int y, int w, const Numero& n, const std::string& nome) {
    cella(t, {{x - 4, y - 3, w + 8, 13}, Che::numero, registra(n)});
    const std::string v = n.testo();
    b7_.disegna(t, x, y, nome.empty() ? n.nome : nome, tinta8(NERO));
    b7_.disegna(t, x + w, y, v, tinta8(v == "—" ? GRIGIO : NERO), Allinea::destra);
    t.linea_orizzontale(x, x + w, y + 10, tinta8(RIGA));
}

void Quaderno::bottone(Tela& t, const Rettangolo& r, const std::string& s, Che che, int a, int b, bool acceso, bool frecce) {
    fogli::bottone(t, b7_, r, s, acceso ? ROSSO : NERO, acceso);
    cella(t, {r, che, a, b, frecce}, false);
}

void Quaderno::barra(Tela& t, int x, int y, int w, int h, int colore) const {
    for (int a = x; a < x + w; ++a)
        for (int b = y; b < y + h; ++b) t.pixel(a, b, tinta8(BAYER4[b & 3][a & 3] < 11 || b == y || a == x + w - 1 ? colore : colore + 2));
}

void Quaderno::barra_di_scorrimento(Tela& t, int x, int y, int h, int cima, int viste, int righe) const {
    if (righe <= viste) return;
    for (int k = y; k < y + h; k += 2) t.pixel(x + 1, k, tinta8(tinta::GRAFITE + 2));
    const int alto = std::max(h * viste / righe, 8), giu = (h - alto) * cima / std::max(righe - viste, 1);
    t.rettangolo_pieno(x, y + giu, 3, alto, tinta8(GRIGIO));
}

void Quaderno::nome_a_penna(Tela& t, int x, int y, int w, const std::string& nome, int colore) const {
    b10i_.disegna(t, x, y, entro(b10i_, nome, w), tinta8(colore));
    for (int k = x - 2; k < x + w; k += 2) t.pixel(k, y + 12, tinta8(tinta::FOGLIO + 7));
}

// Una colonna per contributo, a matita blu; sotto, il numero della sortita. Ogni colonna apre la sua sortita
void Quaderno::istogramma(Tela& t, const Rettangolo& r, const std::vector<Contributo>& v, Unita u, bool voto_sopra) {
    const int x0 = r.x + 36, base = fondo(r) - 14, alto = base - r.y - (voto_sopra ? 14 : 4);
    double cima = 0.0;
    for (const Contributo& c : v) cima = std::max(cima, std::abs(c.valore));
    // i tempi vanno in minuti e in ore tonde, il resto in numeri tondi
    const double k = u == Unita::tempo ? 60.0 : u == Unita::kmh ? 1.0 / 3.6 : 1.0;
    cima = u == Unita::ore && cima > 0.0 && cima < 2.0 ? (cima <= 0.5 ? 0.5 : cima <= 1.0 ? 1.0 : 2.0) : tondo(cima / k) * k;
    for (int i = 0; i <= 2; ++i) {
        const int y = base - alto * i / 2;
        t.linea_orizzontale(x0, destra(r) - 1, y, tinta8(i == 0 ? NERO : RIGA));
        // i chilometri del riferimento sono tondi: senza decimali stanno nel margine
        if (!v.empty()) b7_.disegna(t, x0 - 4, y - 3, i == 0 ? "0" : u == Unita::km && cima >= 20.0 ? std::to_string(std::lround(cima * i / 2)) + " KM" : in_unita(cima * i / 2, u == Unita::esito || u == Unita::negabilita ? Unita::conto : u), tinta8(GRIGIO), Allinea::destra);
    }
    if (v.empty()) {
        b7_.disegna(t, (x0 + destra(r)) / 2, base - alto / 2 - 12, "ANCORA NIENTE", tinta8(GRIGIO), Allinea::centro);
        return;
    }
    const int posto = std::min((destra(r) - x0 - 4) / static_cast<int>(v.size()), 28), largo = std::max(posto * 7 / 10, 1);
    for (std::size_t i = 0; i < v.size(); ++i) {
        const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(v[i].sortita)];
        const int h = std::clamp(static_cast<int>(std::lround(std::abs(v[i].valore) / cima * alto)), v[i].valore == 0.0 ? 0 : 1, alto), x = x0 + 4 + static_cast<int>(i) * posto;
        cella(t, {{x - 2, r.y, largo + 4, base - r.y + 2}, Che::sortita, v[i].sortita, 1 + static_cast<int>(i)}, false);
        barra(t, x, base - h, largo, h, BLU);
        if (voto_sopra) b7_.disegna(t, x + largo / 2, base - h - 10, s.f.voto && *s.f.voto > 0 ? std::to_string(*s.f.voto) : "—", tinta8(NERO), Allinea::centro);
        const std::string n = std::to_string(s.posto);
        if (posto >= 20 || i == 0 || i + 1 == v.size()) b7_.disegna(t, x + largo / 2, base + 5, n, tinta8(GRIGIO), Allinea::centro);
    }
}

// --- la cornice ---

void Quaderno::disegna_cornice(Tela& t) {
    static constexpr const char* NOMI[] = {"LIBRETTO", "STATISTICHE", "TELEMETRIA", "OBIETTIVI"};
    const int sua = static_cast<int>(vista() == Vista::telemetria || vista() == Vista::scelta_telemetria ? Sezione::telemetria : sezione_);
    for (int i = 0; i < 4; ++i) {
        const Rettangolo r = linguetta(i);
        const bool su = i == sua;
        const int y0 = r.y + (su ? 0 : 4);
        if (spia_scritte) spia_scritte->posa(r.x, y0, r.w, fondo(r) - y0);
        for (int y = y0; y < fondo(r); ++y) {
            const int d = y - y0 < 2 ? 2 - (y - y0) : 0;
            for (int x = r.x + d; x < destra(r) - d; ++x) t.pixel(x, y, fogli::sfuma(x, y, tinta::FOGLIO, su ? 13.2 : 9.4 - 0.05 * (y - y0), 5, 15));
        }
        t.linea_orizzontale(r.x + 2, destra(r) - 3, y0, tinta8(tinta::FOGLIO + 15));
        t.linea_verticale(destra(r) - 1, y0 + 2, fondo(r) - 1, tinta8(tinta::FOGLIO + 5));
        b10_.disegna(t, mezzo_x(r), y0 + 8, NOMI[i], tinta8(su ? NERO : GRIGIO), Allinea::centro);
        if (su) matita(t, r.x + 16, y0 + 21, destra(r) - 16, y0 + 21, tinta8(ROSSO), 41), matita(t, r.x + 17, y0 + 22, destra(r) - 18, y0 + 22, tinta8(ROSSO), 42, 0.5);
        celle_.push_back({{r.x, y0, r.w, fondo(r) - y0}, Che::linguetta, i, 0, false});
    }
    std::string chi = "NESSUN LIBRETTO";
    if (!guardato_.empty()) {
        const std::string nome = nome_del_pilota(pilota_);
        chi = "LIBRETTO " + guardato_ + (nome.empty() ? ", SENZA NOME" : "");
    }
    // il cartellino: il nome com'è scritto, a penna
    fogli::bottone(t, b7_, TITOLARE, "", NERO);
    const std::string nome = nome_del_pilota(pilota_);
    const int fine = b7_.disegna(t, TITOLARE.x + 8, TITOLARE.y + 7, chi, tinta8(GRIGIO));
    if (!nome.empty()) b10i_.disegna(t, fine + 8, TITOLARE.y + 5, entro(b10i_, nome, destra(TITOLARE) - fine - 16), tinta8(PENNA));
    celle_.push_back({TITOLARE, Che::titolare, 0, 0, false});
    bottone(t, CHIUDI, "L: CHIUDE", Che::chiudi);
    // il piede, sul legno
    std::string p;
    if (scrive_ != Scrive::no) p = "SI SCRIVE IL NOME   INVIO: CONFERMA   ESC: LASCIA COM'ERA";
    else if (vista() == Vista::scheda) p = "R: RIVEDE IL NASTRO   3: LA SUA TELEMETRIA   PAG SU E GIÙ: PAGINA   1 2 4: LINGUETTA   ESC: INDIETRO   L: CHIUDE IL QUADERNO";
    else if (vista() == Vista::elenco) p = "SU E GIÙ: SORTITA   INVIO: LA SUA SCHEDA   R: RIVEDE IL NASTRO   PAG SU E GIÙ: SCORRE   ESC: INDIETRO   L: CHIUDE IL QUADERNO";
    else if (vista() == Vista::titolare) p = "SU E GIÙ: LIBRETTO   DESTRA: CHE COSA FARNE   INVIO: SCEGLIE   ESC: INDIETRO   L: CHIUDE IL QUADERNO";
    else if (rifa_) p = "SI RIGIOCA IL NASTRO, SENZA MOSTRARLO   ESC: SMETTE   L: SMETTE E CHIUDE IL QUADERNO";
    else if (vista() == Vista::scelta_telemetria) p = "SU E GIÙ: SORTITA   INVIO: SCEGLIE   PAG SU E GIÙ: SCORRE   ESC: INDIETRO   L: CHIUDE IL QUADERNO";
    else if (telemetria_in_vista() && tel_.vuoto()) p = "FRECCE: SCEGLIE   INVIO: FA   1 2 3 4: LINGUETTA   0: TITOLARE   ESC: INDIETRO   L: CHIUDE IL QUADERNO";
    else if (telemetria_in_vista()) p = "PAG SU E GIÙ: FOGLIO   SINISTRA E DESTRA: CURSORE   SU E GIÙ: EVENTO   ROTELLA, + E −: INGRANDISCE   , E .: SCORRE   ESC: INDIETRO   L: CHIUDE";
    else if (sezione_ == Sezione::libretto) p = "1 2 3 4: LINGUETTA   FRECCE: SCEGLIE   INVIO: APRE   PAG SU E GIÙ: SCORRE   R: RIVEDE IL NASTRO   0: TITOLARE   ESC O L: CHIUDE";
    else if (sezione_ == Sezione::statistiche) p = "1 2 3 4: LINGUETTA   PAG SU E GIÙ: FOGLIO   FRECCE: SCEGLIE   INVIO: LE SORTITE DI QUEL NUMERO   5: FILTRO   6: DI CHI   0: TITOLARE   ESC O L: CHIUDE";
    else p = "1 2 3 4: LINGUETTA   PAG SU E GIÙ: CATEGORIA   FRECCE: SCEGLIE   INVIO: LA SORTITA CHE L'HA DATO   5: QUALI   6: DI CHI   0: TITOLARE   ESC O L: CHIUDE";
    if (!avviso_.empty() && scrive_ == Scrive::no) b7_.disegna(t, SINISTRA.x, Y_PIEDE, avviso_, tinta8(tinta::FOGLIO + 14));
    else b7_.disegna(t, SINISTRA.x, Y_PIEDE, p, tinta8(tinta::FOGLIO + 8));
}

void Quaderno::componi(Tela& t) {
    std::copy(fondo_.begin(), fondo_.end(), t.riga(0));
    if (spia_scritte)
        for (const Rettangolo& r : {TELA, SINISTRA, DESTRA}) spia_scritte->posa(r.x, r.y, r.w, r.h);
    celle_.clear(), numeri_.clear();
    disegna_cornice(t);
    switch (vista()) {
        case Vista::elenco: disegna_elenco(t); break;
        case Vista::scheda: disegna_scheda(t); break;
        case Vista::titolare: disegna_titolare(t); break;
        case Vista::telemetria: disegna_telemetria(t); break;
        case Vista::scelta_telemetria: disegna_scelta(t); break;
        case Vista::sezione:
            if (sezione_ == Sezione::telemetria) {
                disegna_telemetria(t);
                break;
            }
            if (sezione_ == Sezione::libretto) disegna_libretto(t);
            else if (sezione_ == Sezione::obiettivi) disegna_obiettivi(t);
            else if (foglio_ == 0) disegna_volo_e_mezzo(t);
            else if (foglio_ == 1) disegna_missioni(t);
            else if (foglio_ == 2) disegna_armi_e_avversari(t);
            else disegna_piloti(t);
            break;
    }
    if (scrive_ != Scrive::no) {
        celle_.clear();
        campo_nome(t, 0, 0, 0);
    }
    if (rifa_) {
        celle_.clear();
        disegna_rifacimento(t);
    }
}

// Il biglietto su cui si scrive il nome, posato sul libro
void Quaderno::campo_nome(Tela& t, int, int, int) {
    constexpr Rettangolo F = in(TELA, 292, 188, 376, 144);
    fogli::foglio(t, F, 13.6, fogli::Carta::cartoncino, 120, true);
    t.cornice(F.x + 4, F.y + 4, F.w - 8, F.h - 8, tinta8(tinta::FOGLIO + 7));
    const bool nuovo = scrive_ == Scrive::nuovo;
    a14_.disegna(t, mezzo_x(F), F.y + 14, nuovo ? "UN LIBRETTO NUOVO" : "IL NOME DEL TITOLARE", tinta8(NERO), Allinea::centro);
    b7_.disegna(t, mezzo_x(F), F.y + 36, nuovo ? "CHI VOLERÀ CON QUESTO LIBRETTO?" : "COME SI LEGGERÀ SUL LIBRETTO. SI PUÒ LASCIARE IN BIANCO.", tinta8(GRIGIO), Allinea::centro);
    const int x = F.x + 28, y = F.y + 58, w = F.w - 56;
    for (int k = x; k < x + w; k += 2) t.pixel(k, y + 14, tinta8(tinta::FOGLIO + 5));
    const int fine = b10i_.disegna(t, x + 4, y, bozza_, tinta8(PENNA));
    t.linea_verticale(std::min(fine + 1, x + w - 1), y - 1, y + 11, tinta8(ROSSO));
    if (errore_.empty()) b7_.disegna(t, F.x + F.w - 28, y + 20, "FINO A " + std::to_string(NOME_MASSIMO) + " LETTERE", tinta8(GRIGIO), Allinea::destra);
    else b7_.disegna(t, x, y + 20, entro(b7_, errore_, w), tinta8(ROSSO));
    bottone(t, in(F, 28, 108, 156, 16), "INVIO: CONFERMA", Che::conferma);
    bottone(t, in(F, 192, 108, 156, 16), "ESC: LASCIA COM'ERA", Che::lascia);
}

// --- LIBRETTO ---

namespace {
// le colonne del registro, dal bordo della pagina
constexpr int C_NUMERO = 18, C_DATA = 24, C_MISSIONE = 74, C_DURATA = 224, C_ESITO = 232, C_VOTO = 298, C_SEGNI = 304, C_STELLA = 328, C_NEGABILITA = 336, C_TRACCIA = 424;
}  // namespace

void Quaderno::disegna_libretto(Tela& t) {
    const std::vector<int> r = registro(), s = pilota_ >= 0 ? scelte(archivio_, FiltroSortite::tutte, pilota_) : std::vector<int>{};
    titolo(t, X_S, "LIBRETTO DI VOLO", r.empty() ? "ANCORA IN BIANCO" : "PRIZRAK, T-6S");
    // il titolare
    int y = Y_BOTTONI;
    const std::string nome = nome_del_pilota(pilota_);
    const auto volo = [&](int i) {
        const SortitaArchivio& q = archivio_.sortite[static_cast<std::size_t>(i)];
        return "sortita " + std::to_string(q.posto) + ", " + quando_a_parole(q.f.quando ? &*q.f.quando : nullptr);
    };
    const std::pair<const char*, std::string> TESTA[] = {{"TITOLARE", nome.empty() ? "in bianco" : nome}, {"PRIMO VOLO", r.empty() ? "—" : volo(r.back())}, {"ULTIMO VOLO", r.empty() ? "—" : volo(r.front())}};
    for (const auto& [a, b] : TESTA) {
        b7_.disegna(t, X_S, y + 3, a, tinta8(GRIGIO));
        nome_a_penna(t, X_S + 78, y, 270, b, b == "in bianco" || b == "—" ? tinta::GRAFITE + 1 : PENNA);
        y += 18;
    }
    // l'ultima spilla presa
    if (const Valutazione* v = valutazione(pilota_); v && spille_) {
        std::string quando;
        int quale = -1, grado = 0;
        for (std::size_t i = 0; i < v->stati.size(); ++i)
            for (int g = 0; g < 3; ++g)
                if (const auto& p = v->stati[i].gradi[static_cast<std::size_t>(g)]; p && (quale < 0 || p->quando >= quando)) quando = p->quando, quale = static_cast<int>(i), grado = g;
        if (quale >= 0) {
            const Obiettivo& o = catalogo_->obiettivi[static_cast<std::size_t>(quale)];
            if (const auto* pix = spille_->spilla(o.id, o.serie ? grado + 1 : 0)) Spille::posa(t, X_S + 366, Y_BOTTONI - 2, *pix, Spille::LATO, tinta::FOGLIO + 7);
        }
    }
    // le ore
    y = 132;
    constexpr int COL[] = {224, 290, 360, 424};
    static constexpr const char* TESTE[] = {"MISSIONI", "ESERCIZI", "VOLO LIBERO", "TOTALE"};
    b7_.disegna(t, X_S, y, "ORE DI VOLO", tinta8(NERO));
    for (int c = 0; c < 4; ++c) b7_.disegna(t, X_S + COL[c], y, TESTE[c], tinta8(GRIGIO), Allinea::destra);
    t.linea_orizzontale(X_S, X_S + W_TESTO, y + 11, tinta8(NERO));
    y += 17;
    for (const RigaOre& q : ore_del_libretto(archivio_, s)) {
        t.linea_orizzontale(X_S, X_S + W_TESTO, y + 10, tinta8(RIGA));
        b7_.disegna(t, X_S, y, q.nome, tinta8(NERO));
        for (std::size_t c = 0; c < 4; ++c) {
            cella(t, {{X_S + COL[c] - 44, y - 3, 48, 13}, Che::numero, registra(q.colonne[c])});
            const std::string v = q.colonne[c].testo();
            b7_.disegna(t, X_S + COL[c], y, v, tinta8(v == "—" || v == "0:00" ? GRIGIO : NERO), Allinea::destra);
        }
        y += PASSO;
    }
    // i conti, in due colonne
    y += 8;
    sezione(t, X_S, y, W_TESTO, "IN TUTTO");
    y += 17;
    std::vector<Numero> n = conti_del_libretto(archivio_, s);
    for (Numero& q : voli_ripresi(archivio_, std::max(pilota_, 0))) n.push_back(std::move(q));
    const int mezza = static_cast<int>(n.size() + 1) / 2;
    for (std::size_t i = 0; i < n.size(); ++i) {
        const int k = static_cast<int>(i);
        riga_numero(t, X_S + (k / mezza) * 220, y + (k % mezza) * PASSO, 204, n[i]);
    }
    y += mezza * PASSO + 8;
    // le ultime venti
    sezione(t, X_S, y, W_TESTO, "DURATA DELLE ULTIME VENTI SORTITE, IN MINUTI", "SOPRA, IL VOTO");
    std::vector<Contributo> d;
    for (auto i = s.rbegin(); i != s.rend() && d.size() < 20; ++i)
        if (const auto& q = archivio_.sortite[static_cast<std::size_t>(*i)].f.durata_s) d.push_back({*i, static_cast<double>(*q) / 60.0});
    std::reverse(d.begin(), d.end());
    istogramma(t, {X_S, y + 14, W_TESTO, Y_FINE - y - 14}, d, Unita::conto, true);

    // il registro
    titolo(t, X_D, "REGISTRO DELLE SORTITE", r.empty() ? "" : quante(static_cast<int>(r.size()), "RIGA", "RIGHE"));
    const auto testa = [&](int dx, const char* s_, bool a_destra = false) { b7_.disegna(t, X_D + dx, 70, s_, tinta8(GRIGIO), a_destra ? Allinea::destra : Allinea::sinistra); };
    testa(C_NUMERO, "№", true), testa(C_DATA, "DATA"), testa(C_MISSIONE, "MISSIONE"), testa(C_DURATA, "DURATA", true), testa(C_ESITO, "ESITO"), testa(C_VOTO, "V.", true);
    testa(C_NEGABILITA, "NEGAB."), testa(C_TRACCIA, "TRACCIA", true);
    t.linea_orizzontale(X_D, X_D + W_TESTO, 80, tinta8(NERO));
    int& cima = luogo().cima[0];
    cima = std::clamp(cima, 0, std::max(static_cast<int>(r.size()) - RIGHE_REGISTRO, 0));
    int scelta_qui = -1;
    for (int k = 0; k < RIGHE_REGISTRO && cima + k < static_cast<int>(r.size()); ++k) {
        const int i = r[static_cast<std::size_t>(cima + k)], yy = REGISTRO.y + k * PASSO_REGISTRO;
        const SortitaArchivio& q = archivio_.sortite[static_cast<std::size_t>(i)];
        const auto scrivi = [&](int dx, const std::string& s_, int colore = NERO, bool a_destra = false) { b7_.disegna(t, X_D + dx, yy + 6, s_, tinta8(colore), a_destra ? Allinea::destra : Allinea::sinistra); };
        t.linea_orizzontale(X_D, X_D + W_TESTO, yy + PASSO_REGISTRO - 1, tinta8(RIGA));
        if (cella(t, {{X_D - 6, yy, W_TESTO + 12, PASSO_REGISTRO}, Che::sortita, i, 0, true, 0, cima + k, static_cast<int>(r.size())})) scelta_qui = i;
        scrivi(C_NUMERO, std::to_string(q.posto), GRIGIO, true), scrivi(C_DATA, giorno(q.f), GRIGIO);
        scrivi(C_MISSIONE, entro(b7_, nome_missione(q.f), 118));
        if (q.aperta) {
            scrivi(C_ESITO, "ANCORA AL TAVOLO", BLU);
            continue;
        }
        scrivi(C_DURATA, q.f.durata_s ? in_unita(static_cast<double>(*q.f.durata_s), Unita::tempo) : "—", NERO, true);
        const std::string esito = q.f.esito ? esito_in_chiaro(*q.f.esito) : "—";
        scrivi(C_ESITO, esito, q.f.esito == 3 ? ROSSO : esito == "—" ? GRIGIO : NERO);
        const bool votata = q.f.voto && *q.f.voto > 0;
        b10i_.disegna(t, X_D + C_VOTO, yy + 4, votata ? std::to_string(*q.f.voto) : "—", tinta8(votata && *q.f.voto <= 2 ? ROSSO : votata ? PENNA : GRIGIO), Allinea::destra);
        std::string segni;
        if (q.regole_cambiate()) segni += "A";
        if (q.ripresa()) segni += "R";
        if (q.rettificata || q.f.tavolo_chiuso.value_or(false)) segni += "T";
        scrivi(C_SEGNI, segni, PENNA);
        if (!q.obiettivi.empty()) stella(t, X_D + C_STELLA, yy + 9);
        const std::string neg = q.f.negabilita ? parola_in_chiaro("negabilita", *q.f.negabilita) : "—";
        scrivi(C_NEGABILITA, entro(b7_, neg, 58), neg == "—" ? GRIGIO : *q.f.negabilita == "attribuita" || *q.f.negabilita == "crisi" ? ROSSO : NERO);
        const bool mai = q.f.traccia_s && *q.f.traccia_s <= 0.0;
        scrivi(C_TRACCIA, !q.f.traccia_s ? "—" : mai ? "MAI" : in_unita(*q.f.traccia_s, Unita::tempo), q.f.traccia_s && !mai ? NERO : GRIGIO, true);
    }
    barra_di_scorrimento(t, X_D + W_TESTO + 8, REGISTRO.y, REGISTRO.h, cima, RIGHE_REGISTRO, static_cast<int>(r.size()));
    if (r.empty()) {
        const Libretto::Stato stato = pilota_ >= 0 ? archivio_.piloti[static_cast<std::size_t>(pilota_)].stato : Libretto::Stato::nuovo;
        const char* a = c_.cartella.empty() ? "QUI NON SI TIENE NESSUN LIBRETTO." : stato == Libretto::Stato::futuro ? "QUESTO LIBRETTO È DI UNA VERSIONE PIÙ NUOVA DEL GIOCO."
            : stato == Libretto::Stato::estraneo ? "QUEL FILE NON È UN LIBRETTO: RESTA COM'È." : stato == Libretto::Stato::illeggibile ? "IL FILE DEL LIBRETTO C'È, MA NON SI APRE." : "NESSUNA SORTITA. LA PRIMA RIGA LA SCRIVE IL PRIMO VOLO.";
        b7_.disegna(t, X_D + W_TESTO / 2, REGISTRO.y + 60, a, tinta8(GRIGIO), Allinea::centro);
        return;
    }
    b7_.disegna(t, X_D, 432, "A: REGOLE DI VOLO CAMBIATE   R: RIPRESO DA UN REPLAY   T: PASSATO DAL TAVOLO", tinta8(GRIGIO));
    b7_.disegna(t, X_D + 10, 444, "IN QUEL VOLO È STATO PRESO UN OBIETTIVO", tinta8(GRIGIO)), stella(t, X_D + 2, 447);
    if (const int saltate = archivio_.piloti[static_cast<std::size_t>(pilota_)].saltate; saltate > 0) b7_.disegna(t, X_D + W_TESTO, 444, quante(saltate, "RIGA ILLEGGIBILE", "RIGHE ILLEGGIBILI"), tinta8(ROSSO), Allinea::destra);
    if (scelta_qui < 0) return;
    // la riga scelta, in tre righe
    const SortitaArchivio& q = archivio_.sortite[static_cast<std::size_t>(scelta_qui)];
    t.cornice(RIASSUNTO.x, RIASSUNTO.y, RIASSUNTO.w, RIASSUNTO.h, tinta8(GRIGIO));
    std::string a = "SORTITA " + std::to_string(q.posto) + ", " + nome_missione(q.f), b, c;
    if (q.aperta) {
        b = "IL RAPPORTO È ANCORA AL TAVOLO LUMINOSO: IL GIUDIZIO NON C'È.";
    } else {
        std::string presi;
        for (const auto& [id, g] : q.obiettivi)
            if (const Obiettivo* o = catalogo_ ? catalogo_->trova(id) : nullptr) presi += (presi.empty() ? "" : ", ") + fogli::maiuscole(o->nome) + (o->serie ? std::string(" ") + GRADI[std::clamp(g, 1, 3) - 1] : "");
        b = presi.empty() ? "NESSUN OBIETTIVO NUOVO IN QUEL VOLO." : "PRESO: " + presi + ".";
        c = (q.f.gradino ? parola_in_chiaro("gradino", *q.f.gradino) : std::string("GRADINO —")) + (nastro_di(q).empty() ? ". IL NASTRO NON C'È PIÙ." : ". IL NASTRO C'È: R LO RIVEDE.");
    }
    b7_.disegna(t, RIASSUNTO.x + 8, RIASSUNTO.y + 6, entro(b7_, a, RIASSUNTO.w - 16), tinta8(NERO));
    b7_.disegna(t, RIASSUNTO.x + 8, RIASSUNTO.y + 17, entro(b7_, b, RIASSUNTO.w - 16), tinta8(NERO));
    b7_.disegna(t, RIASSUNTO.x + 8, RIASSUNTO.y + 28, entro(b7_, c, RIASSUNTO.w - 16), tinta8(GRIGIO));
}

// --- STATISTICHE ---

void Quaderno::bottoni_statistiche(Tela& t) {
    static constexpr const char* NOMI[] = {"VOLO E MEZZO", "MISSIONI", "ARMI E AVVERSARI", "PILOTI"};
    static constexpr int LARGHI[] = {100, 76, 124, 64};
    int x = X_S;
    for (int i = 0; i < fogli_statistiche(); ++i) {
        bottone(t, {x, Y_BOTTONI - 2, LARGHI[i], 14}, NOMI[i], Che::foglio, i, 0, i == foglio_);
        x += LARGHI[i] + 8;
    }
    bottone(t, {X_D, Y_BOTTONI - 2, 208, 14}, std::string("5: ") + nome_filtro(filtro_), Che::filtro, 0, 0, filtro_ != FiltroSortite::tutte);
    if (foglio_ == 3) return;
    const int n = static_cast<int>(archivio_.piloti.size());
    bottone(t, {X_D + 216, Y_BOTTONI - 2, 208, 14}, tutti_ ? "6: TUTTI I LIBRETTI, " + quante(n, "PILOTA", "PILOTI") : std::string("6: PERSONALI"), Che::ambito, 0, 0, tutti_);
}

void Quaderno::disegna_volo_e_mezzo(Tela& t) {
    const std::vector<int> s = sortite_di_adesso();
    titolo(t, X_S, "VOLO E MEZZO", quante(static_cast<int>(s.size()), "SORTITA", "SORTITE"));
    bottoni_statistiche(t);
    const std::vector<GruppoNumeri> g = volo_e_mezzo(archivio_, s);
    // due colonne: ore, velocità e rifornimento a sinistra, quota e ritorno a destra
    int y[2] = {Y_CORPO + 2, Y_CORPO + 2};
    for (std::size_t i = 0; i < g.size(); ++i) {
        const int c = i % 2, x = X_S + c * 220;
        sezione(t, x, y[c], 204, g[i].titolo);
        y[c] += 17;
        for (const Numero& n : g[i].numeri) riga_numero(t, x, y[c], 204, n), y[c] += PASSO;
        y[c] += 8;
    }
    const int yy = std::max(y[0], y[1]) + 4;
    const Numero km = [&] {
        for (const GruppoNumeri& q : g)
            for (const Numero& n : q.numeri)
                if (n.campi == "km" && n.modo == Numero::Modo::somma) return n;
        return Numero{};
    }();
    std::vector<Contributo> v = km.voci;
    if (v.size() > 20) v.erase(v.begin(), v.end() - 20);
    sezione(t, X_S, yy, W_TESTO, "CHILOMETRI DELLE ULTIME VENTI SORTITE");
    istogramma(t, {X_S, yy + 16, W_TESTO, Y_FINE - yy - 16}, v, Unita::km, false);

    titolo(t, X_D, "LE MACCHINE DEL REPARTO", c_.teatro ? "OGGI, ALLA SOSNA" : "");
    int x = Y_CORPO + 2;
    constexpr int COL[] = {0, 30, 190, 262, 344, 424};
    static constexpr const char* TESTE[] = {"№", "STATO", "FATICA", "CONSUMO", "SORTITE", "ORE"};
    for (int c = 0; c < 6; ++c) b7_.disegna(t, X_D + COL[c], x, TESTE[c], tinta8(GRIGIO), c < 2 ? Allinea::sinistra : Allinea::destra);
    t.linea_orizzontale(X_D, X_D + W_TESTO, x + 11, tinta8(NERO));
    x += 18;
    const std::vector<RigaMacchina> m = c_.teatro ? macchine_del_reparto(archivio_, s, *c_.teatro) : std::vector<RigaMacchina>{};
    for (const RigaMacchina& q : m) {
        t.linea_orizzontale(X_D, X_D + W_TESTO, x + 12, tinta8(RIGA));
        b10_.disegna(t, X_D, x - 2, std::to_string(q.numero), tinta8(q.persa ? GRIGIO : NERO));
        const std::string stato = q.persa ? "PERSA" : q.pronta ? "PRONTA" : "IN OFFICINA, " + in_unita(q.pronta_fra_h, Unita::ore) + " ORE";
        b7_.disegna(t, X_D + COL[1], x, stato, tinta8(q.persa ? ROSSO : q.pronta ? NERO : BLU));
        b7_.disegna(t, X_D + COL[2], x, in_unita(q.fatica * 100.0, Unita::conto) + " %", tinta8(NERO), Allinea::destra);
        b7_.disegna(t, X_D + COL[3], x, "×" + in_unita(q.sigma, Unita::mach), tinta8(NERO), Allinea::destra);
        cella(t, {{X_D + COL[4] - 50, x - 3, 54, 14}, Che::numero, registra(q.sortite)});
        b7_.disegna(t, X_D + COL[4], x, q.sortite.testo(), tinta8(NERO), Allinea::destra);
        cella(t, {{X_D + COL[5] - 50, x - 3, 54, 14}, Che::numero, registra(q.ore)});
        b7_.disegna(t, X_D + COL[5], x, q.ore.testo(), tinta8(NERO), Allinea::destra);
        x += 18;
    }
    if (m.empty()) b7_.disegna(t, X_D, x, "NON È ANCORA PARTITO NESSUNO: LE MACCHINE SONO TUTTE NUOVE.", tinta8(GRIGIO)), x += 18;
    // la pianta, a china, e che cosa vuol dire il foglio
    const int cx = X_D + W_TESTO / 2, y0 = 192;
    if (!pianta_.vuoto()) {
        const int px = cx - pianta_.w / 2;
        for (int k = y0 - 10; k < y0 + pianta_.h + 10; ++k)
            if (k % 14 < 9 || k % 14 == 11) t.pixel(cx, k, tinta8(GRIGIO));
        fogli::stendi(t, pianta_, px, y0, tinta::FOGLIO, 5.0, 14.6, 5, 15, GRIGIO, NERO);
        const int yq = y0 + pianta_.h + 14;
        t.linea_orizzontale(px, px + pianta_.w - 1, yq, tinta8(tinta::GRAFITE));
        for (int k = 0; k < 4; ++k)
            for (int r = -k / 2; r <= k / 2; ++r) t.pixel(px + k, yq + r, tinta8(tinta::GRAFITE)), t.pixel(px + pianta_.w - 1 - k, yq + r, tinta8(tinta::GRAFITE));
        b7_.disegna(t, cx, yq + 5, "APERTURA " + in_unita(pianta_.w / 11.0, Unita::metri), tinta8(GRIGIO), Allinea::centro);
    }
    int yn = Y_FINE - 32;
    t.linea_orizzontale(X_D, X_D + W_TESTO, yn - 8, tinta8(RIGA));
    for (const char* r : {"LE MACCHINE SONO DEL REPARTO, LE STESSE PER TUTTI I PILOTI DI QUESTO COMPUTER.", "SORTITE E ORE SONO QUELLE DEI LIBRETTI CHE SI GUARDANO. L'ADDESTRAMENTO NON", "SEGNA LA MACCHINA. CONSUMO: QUANTO LA PELLE RIFLETTE IN PIÙ DI UNA NUOVA."})
        b7_.disegna(t, X_D, yn, r, tinta8(GRIGIO)), yn += 11;
}

void Quaderno::disegna_missioni(Tela& t) {
    const std::vector<RigaMissione> m = missioni_volate(archivio_, sortite_di_adesso());
    titolo(t, X_S, "MISSIONI", quante(static_cast<int>(m.size()), "MISSIONE VOLATA", "MISSIONI VOLATE"));
    bottoni_statistiche(t);
    constexpr int VISTE = 21, ALTA = 18;
    constexpr int COL[] = {0, 206, 216, 312, 320, 424};
    int y = Y_CORPO + 2;
    b7_.disegna(t, X_S, y, "MISSIONE", tinta8(GRIGIO)), b7_.disegna(t, X_S + COL[1], y, "VOLI", tinta8(GRIGIO), Allinea::destra), b7_.disegna(t, X_S + COL[2], y, "IL MEGLIO", tinta8(GRIGIO));
    b7_.disegna(t, X_S + COL[3], y, "VOTO", tinta8(GRIGIO), Allinea::destra), b7_.disegna(t, X_S + COL[4], y, "NEGABILITÀ", tinta8(GRIGIO)), b7_.disegna(t, X_S + COL[5], y, "ORE", tinta8(GRIGIO), Allinea::destra);
    t.linea_orizzontale(X_S, X_S + W_TESTO, y + 11, tinta8(NERO));
    y += 14;
    Luogo& l = luogo();
    l.sortita = m.empty() ? -1 : std::clamp(l.sortita, 0, static_cast<int>(m.size()) - 1);
    l.cima[0] = std::clamp(l.cima[0], 0, std::max(static_cast<int>(m.size()) - VISTE, 0));
    const auto nome_di = [&](const RigaMissione& q) { return nome_missione(archivio_.sortite[static_cast<std::size_t>(q.sortite.front())].f); };
    for (int k = 0; k < VISTE && l.cima[0] + k < static_cast<int>(m.size()); ++k) {
        const int i = l.cima[0] + k, yy = y + k * ALTA;
        const RigaMissione& q = m[static_cast<std::size_t>(i)];
        t.linea_orizzontale(X_S, X_S + W_TESTO, yy + ALTA - 1, tinta8(RIGA));
        const bool sua = cella(t, {{X_S - 6, yy, W_TESTO + 12, ALTA}, Che::missione, i, 0, true, 0, i, static_cast<int>(m.size())});
        if (!sua && i == l.sortita) matita(t, X_S - 6, yy + 1, X_S - 6, yy + ALTA - 2, tinta8(ROSSO), 14), matita(t, X_S - 5, yy + 1, X_S - 5, yy + ALTA - 2, tinta8(ROSSO), 15, 0.6);
        b7_.disegna(t, X_S, yy + 6, entro(b7_, nome_di(q), 176), tinta8(NERO));
        b7_.disegna(t, X_S + COL[1], yy + 6, q.voli.testo(), tinta8(NERO), Allinea::destra);
        const std::string e = q.esito.testo(), v = q.voto.testo(), n = q.negabilita.testo();
        b7_.disegna(t, X_S + COL[2], yy + 6, e, tinta8(e == "—" ? GRIGIO : NERO));
        b10i_.disegna(t, X_S + COL[3], yy + 4, v, tinta8(v == "—" ? GRIGIO : PENNA), Allinea::destra);
        b7_.disegna(t, X_S + COL[4], yy + 6, n, tinta8(n == "—" ? GRIGIO : NERO));
        b7_.disegna(t, X_S + COL[5], yy + 6, q.ore.testo(), tinta8(NERO), Allinea::destra);
    }
    barra_di_scorrimento(t, X_S + W_TESTO + 6, y, VISTE * ALTA, l.cima[0], VISTE, static_cast<int>(m.size()));
    if (m.empty()) {
        b7_.disegna(t, X_S + W_TESTO / 2, y + 60, "NESSUNA SORTITA CON QUESTO FILTRO", tinta8(GRIGIO), Allinea::centro);
        titolo(t, X_D, "LE PROVE");
        return;
    }
    // la missione scelta
    const RigaMissione& q = m[static_cast<std::size_t>(l.sortita)];
    titolo(t, X_D, nome_di(q), quante(static_cast<int>(q.sortite.size()), "PROVA", "PROVE"));
    int yy = Y_CORPO + 2;
    const Numero* n[] = {&q.voli, &q.esito, &q.voto, &q.negabilita, &q.ore};
    for (int i = 0; i < 5; ++i) riga_numero(t, X_D + (i / 3) * 220, yy + (i % 3) * PASSO, 204, *n[i]);
    yy += 3 * PASSO + 10;
    sezione(t, X_D, yy, W_TESTO, "DURATA IN MINUTI, LE ULTIME VENTI PROVE", "SOPRA, IL VOTO");
    std::vector<Contributo> d;
    for (const int i : q.sortite)
        if (const auto& x = archivio_.sortite[static_cast<std::size_t>(i)].f.durata_s) d.push_back({i, static_cast<double>(*x) / 60.0});
    if (d.size() > 20) d.erase(d.begin(), d.end() - 20);
    istogramma(t, {X_D, yy + 14, W_TESTO, 108}, d, Unita::conto, true);
    yy += 134;
    static constexpr const char* TESTE[] = {"№", "DATA", "ESITO", "VOTO", "NEGABILITÀ", "DURATA", "TRACCIA"};
    constexpr int CT[] = {0, 50, 104, 206, 222, 348, 424};
    constexpr bool A_DESTRA[] = {false, false, false, true, false, true, true};
    for (int c = 0; c < 7; ++c) b7_.disegna(t, X_D + CT[c], yy, TESTE[c], tinta8(GRIGIO), A_DESTRA[c] ? Allinea::destra : Allinea::sinistra);
    t.linea_orizzontale(X_D, X_D + W_TESTO, yy + 11, tinta8(NERO));
    yy += 14;
    const int viste = (Y_FINE - yy) / 16, tutte = static_cast<int>(q.sortite.size());
    l.cima[1] = std::clamp(l.cima[1], 0, std::max(tutte - viste, 0));
    for (int k = 0; k < viste && l.cima[1] + k < tutte; ++k) {
        const int i = q.sortite[static_cast<std::size_t>(tutte - 1 - l.cima[1] - k)], r = yy + k * 16;
        const SortitaArchivio& p = archivio_.sortite[static_cast<std::size_t>(i)];
        t.linea_orizzontale(X_D, X_D + W_TESTO, r + 15, tinta8(RIGA));
        cella(t, {{X_D - 6, r, W_TESTO + 12, 16}, Che::sortita, i, 0, true, 1, l.cima[1] + k, tutte});
        const std::string v[] = {(tutti_ ? archivio_.piloti[static_cast<std::size_t>(p.pilota)].numero + "/" : "") + std::to_string(p.posto), giorno(p.f), p.f.esito ? esito_in_chiaro(*p.f.esito) : "—", p.f.voto && *p.f.voto > 0 ? std::to_string(*p.f.voto) : "—",
                                 p.f.negabilita ? parola_in_chiaro("negabilita", *p.f.negabilita) : "—", p.f.durata_s ? in_unita(static_cast<double>(*p.f.durata_s), Unita::tempo) : "—", !p.f.traccia_s ? "—" : *p.f.traccia_s <= 0.0 ? "MAI" : in_unita(*p.f.traccia_s, Unita::tempo)};
        for (int c = 0; c < 7; ++c) b7_.disegna(t, X_D + CT[c], r + 5, v[c], tinta8(v[c] == "—" || v[c] == "MAI" || c < 2 ? GRIGIO : NERO), A_DESTRA[c] ? Allinea::destra : Allinea::sinistra);
    }
    barra_di_scorrimento(t, X_D + W_TESTO + 8, yy, viste * 16, l.cima[1], viste, tutte);
}

void Quaderno::disegna_armi_e_avversari(Tela& t) {
    const std::vector<int> s = sortite_di_adesso();
    Luogo& l = luogo();
    // --- le armi ---
    titolo(t, X_S, "ARMI", quante(static_cast<int>(s.size()), "SORTITA", "SORTITE"));
    bottoni_statistiche(t);
    const std::vector<RigaArma> armi = armi_usate(archivio_, s);
    int y = Y_CORPO + 2;
    const auto testa = [&](int x, const char* n, Allinea a = Allinea::destra) { b7_.disegna(t, x, y, n, tinta8(GRIGIO), a); };
    testa(X_S, "ARMA", Allinea::sinistra), testa(X_S + 148, "LASCIATE"), testa(X_S + 158, "A SEGNO", Allinea::sinistra), testa(X_S + 352, "SCARTO MEDIANO"), testa(X_S + 424, "IL MIGLIORE");
    t.linea_orizzontale(X_S, X_S + W_TESTO, y + 11, tinta8(NERO));
    y += 14;
    constexpr int VISTE = 9, ALTA = 18;
    const int n_armi = static_cast<int>(armi.size());
    l.cima[0] = std::clamp(l.cima[0], 0, std::max(n_armi - VISTE, 0));
    const double piu = armi.empty() ? 1.0 : std::max(armi.front().sganciate.valore().value_or(0.0), 1.0);
    for (int k = 0; k < VISTE && l.cima[0] + k < n_armi; ++k) {
        const int i = l.cima[0] + k, yy = y + k * ALTA;
        const RigaArma& q = armi[static_cast<std::size_t>(i)];
        const auto c = [&](int x, int w, const Numero& n) { cella(t, {{x, yy + 1, w, ALTA - 3}, Che::numero, registra(n), 0, true, 0, i, n_armi}); };
        t.linea_orizzontale(X_S, X_S + W_TESTO, yy + ALTA - 1, tinta8(RIGA));
        b7_.disegna(t, X_S, yy + 5, entro(b7_, fogli::maiuscole(q.arma), 104), tinta8(NERO));
        c(X_S + 112, 40, q.sganciate), c(X_S + 154, 116, q.a_segno), c(X_S + 280, 76, q.mediano), c(X_S + 360, 68, q.migliore);
        b7_.disegna(t, X_S + 148, yy + 5, q.sganciate.testo(), tinta8(NERO), Allinea::destra);
        // la cornice sono le lasciate, il pieno quelle a segno: la stessa scala
        const int w = static_cast<int>(std::lround(q.sganciate.valore().value_or(0.0) / piu * 84.0)), w1 = static_cast<int>(std::lround(q.a_segno.valore().value_or(0.0) / piu * 84.0));
        t.cornice(X_S + 158, yy + 3, w + 2, 11, tinta8(GRIGIO));
        barra(t, X_S + 159, yy + 4, std::min(w1, w), 9, BLU);
        b7_.disegna(t, X_S + 166 + w, yy + 5, q.a_segno.testo(), tinta8(NERO));
        const std::string a = q.mediano.testo(), b = q.migliore.testo();
        b7_.disegna(t, X_S + 352, yy + 5, a, tinta8(a == "—" ? GRIGIO : NERO), Allinea::destra), b7_.disegna(t, X_S + 424, yy + 5, b, tinta8(b == "—" ? GRIGIO : NERO), Allinea::destra);
    }
    barra_di_scorrimento(t, X_S + W_TESTO + 6, y, VISTE * ALTA, l.cima[0], VISTE, n_armi);
    if (armi.empty()) b7_.disegna(t, X_S + W_TESTO / 2, y + 40, "NESSUN'ARMA LASCIATA", tinta8(GRIGIO), Allinea::centro);
    y += VISTE * ALTA + 6;
    b7_.disegna(t, X_S, y, "CORNICE: LASCIATE. PIENO: A SEGNO. LO SCARTO È DAL PRIMARIO PIÙ VICINO.", tinta8(GRIGIO));
    y += 20;
    const std::vector<GruppoNumeri> g = cannone_e_contromisure(archivio_, s);
    for (std::size_t i = 0; i < g.size(); ++i) {
        const int x = X_S + static_cast<int>(i) * 146;
        sezione(t, x, y, 132, g[i].titolo);
        for (std::size_t k = 0; k < g[i].numeri.size(); ++k) riga_numero(t, x, y + 17 + static_cast<int>(k) * PASSO, 132, g[i].numeri[k]);
    }
    y += 17 + 4 * PASSO + 12;
    const std::vector<Numero> f = in_fondo_alla_pagina(archivio_, s);
    sezione(t, X_S, y, W_TESTO, "CHI NON C'ENTRAVA");
    riga_numero(t, X_S, y + 17, 204, f[0]), riga_numero(t, X_S + 220, y + 17, 204, f[1]);
    // in fondo e in piccolo: non è per questo che si vola
    riga_numero(t, X_S, Y_FINE - 14, 204, f[2]), riga_numero(t, X_S + 220, Y_FINE - 14, 204, f[3]);

    // --- gli avversari ---
    titolo(t, X_D, "AVVERSARI", "QUANTO CI HANNO VISTO");
    const std::vector<RigaRadar> radar = radar_incontrati(archivio_, s);
    y = Y_CORPO + 2;
    testa(X_D, "RADAR", Allinea::sinistra), testa(X_D + 168, "TEMPO IN TRACCIA", Allinea::sinistra), testa(X_D + 424, "IL PIÙ VICINO, MAI VISTI");
    t.linea_orizzontale(X_D, X_D + W_TESTO, y + 11, tinta8(NERO));
    y += 14;
    constexpr int V_RADAR = 8, A_RADAR = 17;
    const int n_radar = static_cast<int>(radar.size());
    l.cima[1] = std::clamp(l.cima[1], 0, std::max(n_radar - V_RADAR, 0));
    const double lunga = radar.empty() ? 1.0 : std::max(radar.front().traccia.valore().value_or(0.0), 1.0);
    for (int k = 0; k < V_RADAR && l.cima[1] + k < n_radar; ++k) {
        const int i = l.cima[1] + k, yy = y + k * A_RADAR;
        const RigaRadar& q = radar[static_cast<std::size_t>(i)];
        t.linea_orizzontale(X_D, X_D + W_TESTO, yy + A_RADAR - 1, tinta8(RIGA));
        b7_.disegna(t, X_D, yy + 5, entro(b7_, fogli::maiuscole(q.tipo), 160), tinta8(NERO));
        cella(t, {{X_D + 164, yy + 1, 164, A_RADAR - 3}, Che::numero, registra(q.traccia), 0, true, 1, i, n_radar});
        const double v = q.traccia.valore().value_or(0.0);
        const int w = static_cast<int>(std::lround(v / lunga * 110.0));
        barra(t, X_D + 168, yy + 4, w, 9, ROSSO);
        b7_.disegna(t, X_D + 168 + (w ? w + 6 : 0), yy + 5, !q.traccia.valore() ? "—" : v > 0.0 ? q.traccia.testo() : "MAI", tinta8(v > 0.0 ? NERO : GRIGIO));
        cella(t, {{X_D + 340, yy + 1, 88, A_RADAR - 3}, Che::numero, registra(q.vicino), 0, true, 1, i, n_radar});
        const std::string c = q.vicino.testo();
        b7_.disegna(t, X_D + 424, yy + 5, c, tinta8(c == "—" ? GRIGIO : NERO), Allinea::destra);
    }
    barra_di_scorrimento(t, X_D + W_TESTO + 8, y, V_RADAR * A_RADAR, l.cima[1], V_RADAR, n_radar);
    if (radar.empty()) b7_.disegna(t, X_D + W_TESTO / 2, y + 40, "NESSUN RADAR INCONTRATO", tinta8(GRIGIO), Allinea::centro);
    y += V_RADAR * A_RADAR + 10;
    const std::vector<RigaFuoco> fuoco = chi_ha_sparato(archivio_, s);
    sezione(t, X_D, y, W_TESTO, "CHI HA SPARATO AL PRIZRAK");
    y += 14;
    constexpr int V_FUOCO = 6;
    const int n_fuoco = static_cast<int>(fuoco.size());
    l.cima[2] = std::clamp(l.cima[2], 0, std::max(n_fuoco - V_FUOCO, 0));
    for (int k = 0; k < V_FUOCO && l.cima[2] + k < n_fuoco; ++k) {
        const int i = l.cima[2] + k, yy = y + k * PASSO;
        const RigaFuoco& q = fuoco[static_cast<std::size_t>(i)];
        t.linea_orizzontale(X_D, X_D + W_TESTO, yy + PASSO - 1, tinta8(RIGA));
        b7_.disegna(t, X_D, yy + 3, entro(b7_, fogli::maiuscole(q.arma), 190), tinta8(NERO));
        cella(t, {{X_D + 200, yy, 100, PASSO - 1}, Che::numero, registra(q.volte), 0, true, 2, i, n_fuoco});
        const double v = q.volte.valore().value_or(0.0), a = q.a_segno.valore().value_or(0.0);
        b7_.disegna(t, X_D + 296, yy + 3, q.volte.testo() + (v == 1.0 ? " VOLTA" : " VOLTE"), tinta8(NERO), Allinea::destra);
        cella(t, {{X_D + 320, yy, 108, PASSO - 1}, Che::numero, registra(q.a_segno), 0, true, 2, i, n_fuoco});
        b7_.disegna(t, X_D + 424, yy + 3, a > 0.0 ? q.a_segno.testo() + " A SEGNO" : "MAI A SEGNO", tinta8(a > 0.0 ? ROSSO : GRIGIO), Allinea::destra);
    }
    barra_di_scorrimento(t, X_D + W_TESTO + 8, y, V_FUOCO * PASSO, l.cima[2], V_FUOCO, n_fuoco);
    if (fuoco.empty()) b7_.disegna(t, X_D + W_TESTO / 2, y + 24, "NESSUNO", tinta8(GRIGIO), Allinea::centro);
    y += V_FUOCO * PASSO + 10;
    // che cosa sanno di noi: due barre di conti
    const auto conti = [&](int x, const char* n, const std::vector<Numero>& v) {
        sezione(t, x, y, 204, n, v.empty() || v.front().guardate == 0 ? "" : "SU " + std::to_string(v.front().guardate));
        double alto = 1.0;
        for (const Numero& q : v) alto = std::max(alto, q.valore().value_or(0.0));
        for (std::size_t i = 0; i < v.size(); ++i) {
            const int yy = y + 18 + static_cast<int>(i) * 15;
            cella(t, {{x - 4, yy - 3, 212, 13}, Che::numero, registra(v[i])});
            b7_.disegna(t, x + 78, yy, v[i].nome, tinta8(NERO), Allinea::destra);
            const double q = v[i].valore().value_or(0.0);
            const int w = static_cast<int>(std::lround(q / alto * 88.0));
            barra(t, x + 86, yy - 1, w, 9, BLU);
            b7_.disegna(t, x + 86 + w + 6, yy, v[i].testo(), tinta8(q > 0.0 ? NERO : GRIGIO));
        }
        t.linea_verticale(x + 85, y + 14, y + 18 + 5 * 15 - 5, tinta8(NERO));
    };
    conti(X_D, "LA NEGABILITÀ", negabilita_dei_voli(archivio_, s)), conti(X_D + 220, "CI HANNO VISTI", quanto_ci_hanno_visti(archivio_, s));
}

void Quaderno::disegna_piloti(Tela& t) {
    const std::vector<RigaPilota> p = confronto_dei_piloti(archivio_, filtro_);
    titolo(t, X_S, "PILOTI", quante(static_cast<int>(p.size()), "LIBRETTO", "LIBRETTI") + " SU QUESTO COMPUTER");
    bottoni_statistiche(t);
    titolo(t, X_D, "A CONFRONTO", nome_filtro(filtro_));
    constexpr int VISTE = 16, ALTA = 24;
    // a sinistra il nome e le ore, a destra il resto
    constexpr int COL[] = {X_S + 344, X_S + 424, X_D + 52, X_D + 112, X_D + 192, X_D + 292, X_D + 356, X_D + 424};
    static constexpr const char* TESTE[] = {"SORTITE", "ORE", "RIUSCITE", "VOTO", "MAI IN TRACCIA", "NEGABILITÀ PIENA", "PERSI", "CIVILI"};
    int y = Y_CORPO + 2;
    b7_.disegna(t, X_S, y, "TITOLARE", tinta8(GRIGIO));
    for (int c = 0; c < 8; ++c) b7_.disegna(t, COL[c], y, TESTE[c], tinta8(GRIGIO), Allinea::destra);
    t.linea_orizzontale(X_S, X_S + W_TESTO, y + 11, tinta8(NERO)), t.linea_orizzontale(X_D, X_D + W_TESTO, y + 11, tinta8(NERO));
    y += 14;
    Luogo& l = luogo();
    const int tutti = static_cast<int>(p.size());
    l.cima[0] = std::clamp(l.cima[0], 0, std::max(tutti - VISTE, 0));
    for (int k = 0; k < VISTE && l.cima[0] + k < tutti; ++k) {
        const int i = l.cima[0] + k, yy = y + k * ALTA;
        const RigaPilota& q = p[static_cast<std::size_t>(i)];
        const PilotaArchivio& chi = archivio_.piloti[static_cast<std::size_t>(q.pilota)];
        t.linea_orizzontale(X_S, X_S + W_TESTO, yy + ALTA - 1, tinta8(RIGA)), t.linea_orizzontale(X_D, X_D + W_TESTO, yy + ALTA - 1, tinta8(RIGA));
        if (q.pilota == pilota_) matita(t, X_S - 6, yy + 3, X_S - 6, yy + ALTA - 4, tinta8(ROSSO), 14), matita(t, X_S - 5, yy + 3, X_S - 5, yy + ALTA - 4, tinta8(ROSSO), 15, 0.6);
        b7_.disegna(t, X_S, yy + 9, chi.numero, tinta8(GRIGIO));
        b10i_.disegna(t, X_S + 28, yy + 7, entro(b10i_, chi.nome.empty() ? "senza nome" : chi.nome, 268), tinta8(chi.nome.empty() ? GRIGIO : PENNA));
        for (int c = 0; c < 8 && c < static_cast<int>(q.numeri.size()); ++c) {
            const Numero& n = q.numeri[static_cast<std::size_t>(c)];
            cella(t, {{COL[c] - 44, yy + 3, 48, ALTA - 7}, Che::numero, registra(n), 0, true, 0, i, tutti});
            const std::string v = n.testo();
            b7_.disegna(t, COL[c], yy + 9, v, tinta8(v == "—" ? GRIGIO : NERO), Allinea::destra);
        }
    }
    barra_di_scorrimento(t, X_D + W_TESTO + 8, y, VISTE * ALTA, l.cima[0], VISTE, tutti);
    // in pochi, sotto c'è posto per vederli: le ore, e com'è finita
    constexpr int ALTA_BARRA = 18, X_BARRA = 28;
    if (tutti > 7) return;
    y += tutti * ALTA + 24;
    sezione(t, X_S, y, W_TESTO, "LE ORE");
    sezione(t, X_D, y, W_TESTO, "COM'È FINITA");
    int x = X_D + W_TESTO;
    static constexpr std::pair<const char*, int> VOCI[] = {{"FALLITE", ROSSO}, {"PARZIALI", GRIGIO}, {"RIUSCITE", BLU}};
    for (const auto& [nome, colore] : VOCI) {
        x -= b7_.misura(nome);
        b7_.disegna(t, x, y, nome, tinta8(GRIGIO));
        x -= 11, barra(t, x, y, 8, 7, colore), x -= 12;
    }
    double piu_ore = 0.0, piu_voli = 0.0;
    std::vector<std::array<double, 3>> esiti;
    for (const RigaPilota& q : p) {
        const std::vector<Numero> n = conti_del_libretto(archivio_, scelte(archivio_, filtro_, q.pilota));
        esiti.push_back({n[1].valore().value_or(0.0), n[2].valore().value_or(0.0), n[3].valore().value_or(0.0)});
        piu_voli = std::max(piu_voli, esiti.back()[0] + esiti.back()[1] + esiti.back()[2]);
        piu_ore = std::max(piu_ore, q.numeri[1].valore().value_or(0.0));
    }
    for (int k = 0; k < tutti; ++k) {
        const int yy = y + 18 + k * ALTA_BARRA;
        const RigaPilota& q = p[static_cast<std::size_t>(k)];
        const std::string& numero = archivio_.piloti[static_cast<std::size_t>(q.pilota)].numero;
        for (const int x0 : {X_S, X_D}) b7_.disegna(t, x0, yy + 2, numero, tinta8(GRIGIO)), t.linea_verticale(x0 + X_BARRA - 1, yy - 2, yy + ALTA_BARRA - 3, tinta8(NERO));
        const double ore = q.numeri[1].valore().value_or(0.0);
        const int w = piu_ore > 0.0 ? static_cast<int>(std::lround(ore / piu_ore * 340.0)) : 0;
        if (w > 0) barra(t, X_S + X_BARRA, yy, w, 11, BLU);
        b7_.disegna(t, X_S + X_BARRA + w + 6, yy + 2, q.numeri[1].testo(), tinta8(NERO));
        x = X_D + X_BARRA;
        int voli = 0;
        for (int e = 0; e < 3; ++e) {
            const double v = esiti[static_cast<std::size_t>(k)][static_cast<std::size_t>(e)];
            const int largo = v > 0.0 ? std::max(static_cast<int>(std::lround(v / piu_voli * 340.0)), 2) : 0;
            if (largo) barra(t, x, yy, largo - 1, 11, VOCI[2 - e].second);
            x += largo, voli += static_cast<int>(v);
        }
        b7_.disegna(t, x + 6, yy + 2, voli ? std::to_string(voli) : "—", tinta8(voli ? NERO : GRIGIO));
    }
}

// --- le sortite di un numero ---

void Quaderno::disegna_elenco(Tela& t) {
    Luogo& l = luogo();
    const Numero& n = l.numero;
    std::vector<Contributo> v = n.elenco();
    // le ore di una sortita sola si dicono in minuti e secondi: in ore e minuti dieci secondi sarebbero zero
    const bool minuti = n.unita == Unita::ore;
    const Unita una = minuti ? Unita::tempo : n.unita;
    // per i conti e le somme la più recente in cima; per i primati dal migliore
    const bool classifica = n.modo == Numero::Modo::massimo || n.modo == Numero::Modo::minimo || n.modo == Numero::Modo::mediana;
    if (!classifica) std::reverse(v.begin(), v.end());
    titolo(t, X_S, n.nome, l.sotto);
    a14_.disegna(t, X_S, 84, n.testo(), tinta8(ROSSO));
    matita(t, X_S, 101, X_S + a14_.misura(n.testo()), 101, tinta8(ROSSO), 61);
    static constexpr const char* COME[] = {"QUANTE SORTITE", "LA SOMMA DELLE SORTITE", "IL PIÙ ALTO", "IL PIÙ BASSO", "LA MEDIA", "LA MEDIANA: METÀ STANNO SOPRA, METÀ SOTTO"};
    std::vector<std::string> note{COME[static_cast<int>(n.modo)]};
    const int misure = static_cast<int>(n.voci.size());
    if (n.modo != Numero::Modo::conta && n.modo != Numero::Modo::somma) note.push_back("SU " + quante(misure, "MISURA", "MISURE"));
    note.push_back((n.guardate == 1 ? "LO DICE 1 SORTITA" : "LO DICONO " + std::to_string(n.guardate) + " SORTITE") + (n.modo == Numero::Modo::somma || n.modo == Numero::Modo::conta ? ", QUI A DESTRA QUELLE CHE CONTANO" : ""));
    if (n.mancano > 0) note.push_back((n.mancano == 1 ? "1 NON LO REGISTRA" : std::to_string(n.mancano) + " NON LO REGISTRANO") + std::string(": NON È ZERO, NON SI SA"));
    if (n.fuori > 0) note.push_back(std::to_string(n.fuori) + " FUORI DAL CONTO: " + n.perche_fuori);
    int y = 116;
    for (const std::string& s : note)
        for (const std::string& r : fogli::a_capo_punti(b7_, s, W_TESTO)) b7_.disegna(t, X_S, y, r, tinta8(NERO)), y += 13;
    b7_.disegna(t, X_S, y + 4, entro(b7_, "DALLA RIGA DEL LIBRETTO: " + n.campi, W_TESTO), tinta8(GRIGIO));
    y += 28;
    std::vector<Contributo> g = n.voci;
    if (n.modo == Numero::Modo::somma) std::erase_if(g, [](const Contributo& c) { return c.valore == 0.0; });
    if (n.modo != Numero::Modo::conta) {
        if (g.size() > 40) g.erase(g.begin(), g.end() - 40);
        sezione(t, X_S, y, W_TESTO, n.voci.size() > 40 ? "LE ULTIME 40, IN ORDINE DI VOLO" : "IN ORDINE DI VOLO");
        if (minuti)
            for (Contributo& c : g) c.valore *= 3600.0;
        istogramma(t, {X_S, y + 18, W_TESTO, std::min(Y_FINE - y - 18, 220)}, g, una, false);
    }
    titolo(t, X_D, "DA QUALI SORTITE", quante(n.sortite(), "SORTITA", "SORTITE"));
    constexpr int VISTE = 23, ALTA = 18;
    const int tutte = static_cast<int>(v.size());
    l.cima[0] = std::clamp(l.cima[0], 0, std::max(tutte - VISTE, 0));
    int yy = Y_CORPO - 2;
    static constexpr const char* TESTE[] = {"№", "DATA", "MISSIONE", "ESITO"};
    constexpr int COL[] = {0, 56, 108, 276};
    for (int c = 0; c < 4; ++c) b7_.disegna(t, X_D + COL[c], 72, TESTE[c], tinta8(GRIGIO));
    b7_.disegna(t, X_D + W_TESTO, 72, n.modo == Numero::Modo::conta ? "" : una == Unita::tempo ? "MINUTI" : "QUANTO", tinta8(GRIGIO), Allinea::destra);
    t.linea_orizzontale(X_D, X_D + W_TESTO, 82, tinta8(NERO));
    yy = 84;
    for (int k = 0; k < VISTE && l.cima[0] + k < tutte; ++k) {
        const Contributo& c = v[static_cast<std::size_t>(l.cima[0] + k)];
        const SortitaArchivio& q = archivio_.sortite[static_cast<std::size_t>(c.sortita)];
        t.linea_orizzontale(X_D, X_D + W_TESTO, yy + ALTA - 1, tinta8(RIGA));
        if (l.scelto.a < 0) l.scelto = {Che::sortita, c.sortita, -1 - l.cima[0] - k};   // appena aperto: la prima dell'elenco
        cella(t, {{X_D - 6, yy, W_TESTO + 12, ALTA}, Che::sortita, c.sortita, -1 - l.cima[0] - k, true, 0, l.cima[0] + k, tutte});
        b7_.disegna(t, X_D, yy + 6, (archivio_.piloti.size() > 1 ? archivio_.piloti[static_cast<std::size_t>(q.pilota)].numero + "/" : "") + std::to_string(q.posto), tinta8(GRIGIO));
        b7_.disegna(t, X_D + COL[1], yy + 6, giorno(q.f), tinta8(GRIGIO));
        b7_.disegna(t, X_D + COL[2], yy + 6, entro(b7_, nome_missione(q.f), 160), tinta8(NERO));
        b7_.disegna(t, X_D + COL[3], yy + 6, q.f.esito ? esito_in_chiaro(*q.f.esito) : "—", tinta8(q.f.esito == 3 ? ROSSO : NERO));
        if (n.modo != Numero::Modo::conta) b7_.disegna(t, X_D + W_TESTO, yy + 6, in_unita(minuti ? c.valore * 3600.0 : c.valore, una), tinta8(NERO), Allinea::destra);
        yy += ALTA;
    }
    barra_di_scorrimento(t, X_D + W_TESTO + 8, 84, VISTE * ALTA, l.cima[0], VISTE, tutte);
    if (tutte == 0) b7_.disegna(t, X_D + W_TESTO / 2, 140, n.guardate == 0 && n.fuori == 0 ? "NESSUNA SORTITA LO REGISTRA" : "NESSUNA", tinta8(GRIGIO), Allinea::centro);
}

// --- la scheda di una sortita ---

void Quaderno::disegna_scheda(Tela& t) {
    Luogo& l = luogo();
    const SortitaArchivio& s = archivio_.sortite[static_cast<std::size_t>(l.sortita)];
    const std::string chi = archivio_.piloti[static_cast<std::size_t>(s.pilota)].nome;
    titolo(t, X_S, "SORTITA " + std::to_string(s.posto), quando_a_parole(s.f.quando ? &*s.f.quando : nullptr));
    titolo(t, X_D, nome_missione(s.f), chi.empty() ? "LIBRETTO " + archivio_.piloti[static_cast<std::size_t>(s.pilota)].numero : "");
    int sconosciuti = 0;
    const std::vector<GruppoScheda> g = scheda_della_sortita(s, &sconosciuti);
    // tutto in quattro colonne; se non basta, altre pagine
    constexpr int PER = 11, CIMA = Y_CORPO + 2, LARGA = 204;
    constexpr int XC[] = {X_S, X_S + 220, X_D, X_D + 220};
    struct Riga {
        int tipo;   // 0 titolo, 1 voce, 2 seguito, 3 obiettivo, 4 vuota
        std::string a, b;
        int obiettivo = -1, grado = 0;   // il grado distingue le righe dello stesso obiettivo
    };
    std::vector<Riga> righe;
    if (!s.obiettivi.empty()) {
        righe.push_back({0, "GLI OBIETTIVI DATI", ""});
        for (const auto& [id, grado] : s.obiettivi) {
            int i = -1;
            for (std::size_t k = 0; catalogo_ && k < catalogo_->obiettivi.size(); ++k)
                if (catalogo_->obiettivi[k].id == id) i = static_cast<int>(k);
            const bool sotto = i >= 0 && coperto(i);
            righe.push_back({3, i < 0 ? fogli::maiuscole(id) : sotto ? "UNO NASCOSTO" : fogli::maiuscole(catalogo_->obiettivi[static_cast<std::size_t>(i)].nome),
                             i >= 0 && catalogo_->obiettivi[static_cast<std::size_t>(i)].serie ? GRADI[std::clamp(grado, 1, 3) - 1] : "", sotto ? -1 : i, grado});
        }
        righe.push_back({4, "", ""});
    }
    std::string vuoti;   // i gruppi senza niente si dicono insieme, in fondo: una pagina non comincia per una riga sola
    for (const GruppoScheda& q : g) {
        if (q.vuoto()) {
            vuoti += (vuoti.empty() ? "" : ", ") + q.titolo;
            continue;
        }
        righe.push_back({0, q.titolo, ""});
        for (const VoceScheda& v : q.voci) {
            std::string valore = v.campo == "missione" ? nome_missione(s.f) : v.valore.empty() ? std::string("—") : v.valore;
            if (v.campo == "chiave" && b7_.misura(valore) > LARGA) valore = valore.substr(0, valore.rfind('.'));   // in fondo ha la missione, che è scritta più su
            if (b7_.misura(v.etichetta) + 8 + b7_.misura(valore) <= LARGA) {
                righe.push_back({1, v.etichetta, valore});
                continue;
            }
            if (!v.etichetta.empty()) righe.push_back({1, v.etichetta, ""});
            for (const std::string& r : fogli::a_capo_punti(b7_, valore, LARGA)) righe.push_back({1, "", r});
        }
        righe.push_back({4, "", ""});
    }
    if (!vuoti.empty())
        for (const std::string& r : fogli::a_capo_punti(b7_, "NIENTE NELLA RIGA: " + vuoti, LARGA)) righe.push_back({2, r, ""});
    if (sconosciuti > 0) righe.push_back({2, quante(sconosciuti, "CAMPO DI UNA VERSIONE PIÙ NUOVA", "CAMPI DI UNA VERSIONE PIÙ NUOVA"), ""});
    const int per_colonna = (Y_FINE - CIMA) / PER;
    // un titolo non resta in fondo a una colonna, e una riga vuota non ne comincia una
    std::vector<std::pair<int, const Riga*>> messe;
    int posto = 0;
    bool uniti = false;
    const auto impagina = [&] {
        messe.clear(), posto = 0;
        for (std::size_t i = 0; i < righe.size(); ++i) {
            const Riga& r = righe[i];
            // un'etichetta coi valori sulle righe sotto («PER RADAR») non se ne separa, se in una colonna ci stanno e se non costa una pagina
            if (uniti && r.tipo == 1 && !r.a.empty() && r.b.empty()) {
                std::size_t k = i + 1;
                while (k < righe.size() && righe[k].tipo == 1 && righe[k].a.empty()) ++k;
                const int alte = static_cast<int>(k - i);
                if (alte <= 8 && posto % per_colonna + alte > per_colonna) posto += per_colonna - posto % per_colonna;
            }
            if (r.tipo == 0 && posto % per_colonna > per_colonna - 3) posto += per_colonna - posto % per_colonna;
            if (r.tipo == 4 && posto % per_colonna == 0) continue;
            messe.push_back({posto++, &r});
        }
    };
    impagina();
    // una riga o due non cominciano una pagina: si toglie l'aria fra gli ultimi gruppi
    for (int volta = 0; volta < 3 && posto > per_colonna * 4 && (posto - 1) % (per_colonna * 4) < 2; ++volta) {
        const auto vuota = std::find_if(righe.rbegin(), righe.rend(), [](const Riga& r) { return r.tipo == 4; });
        if (vuota == righe.rend()) break;
        righe.erase(std::next(vuota).base());
        impagina();
    }
    const auto quante_pagine = [&] { return std::max((posto + per_colonna * 4 - 1) / (per_colonna * 4), 1); };
    const int pagine = quante_pagine();
    uniti = true, impagina();
    if (quante_pagine() > pagine) uniti = false, impagina();
    l.pagina = std::clamp(l.pagina, 0, pagine - 1);
    for (const auto& [dove, r] : messe) {
        const int k = dove - l.pagina * per_colonna * 4;
        if (k < 0 || k >= per_colonna * 4) continue;
        const int x = XC[k / per_colonna], y = CIMA + k % per_colonna * PER;
        if (r->tipo == 0) sezione(t, x, y - 2, LARGA, r->a);
        else if (r->tipo == 2) b7_.disegna(t, x, y, entro(b7_, r->a, LARGA), tinta8(GRIGIO));
        else if (r->tipo == 3) {
            if (r->obiettivo >= 0) cella(t, {{x - 4, y - 2, LARGA + 8, PER}, Che::obiettivo, r->obiettivo, r->grado});
            stella(t, x + 2, y + 3);
            b7_.disegna(t, x + 10, y, entro(b7_, r->a, 140), tinta8(NERO)), b7_.disegna(t, x + LARGA, y, r->b, tinta8(GRIGIO), Allinea::destra);
        } else if (r->tipo == 1) {
            b7_.disegna(t, x, y, r->a, tinta8(NERO));
            b7_.disegna(t, x + LARGA, y, r->b, tinta8(r->b == "—" ? GRIGIO : NERO), Allinea::destra);
            if (!r->a.empty() && !r->b.empty())
                for (int q = x + b7_.misura(r->a) + 4; q < x + LARGA - b7_.misura(r->b) - 4; ++q)
                    if (q % 4 == 0) t.pixel(q, y + 6, tinta8(tinta::GRAFITE + 2));
        }
    }
    const bool c_e = !nastro_di(s).empty();
    if (c_e) bottone(t, {X_S, Y_BOTTONI - 2, 164, 14}, "R: RIVEDE IL NASTRO", Che::rivedi, l.sortita, 0, false, true);
    else b7_.disegna(t, X_S, Y_BOTTONI + 2, s.f.nastro ? "IL NASTRO DI QUESTO VOLO NON C'È PIÙ" : "DI QUESTO VOLO NON C'È UN NASTRO", tinta8(GRIGIO));
    if (!s.aperta) bottone(t, {X_D + (pagine > 1 ? 100 : 0), Y_BOTTONI - 2, 104, 14}, "3: TELEMETRIA", Che::telemetria, l.sortita, 0, false, true);   // 1.15.0
    if (pagine > 1) {
        bottone(t, {X_D + 216, Y_BOTTONI - 2, 100, 14}, "PAGINA PRIMA", Che::pagina, -1, 0, false, l.pagina > 0);
        bottone(t, {X_D + 324, Y_BOTTONI - 2, 100, 14}, "PAGINA DOPO", Che::pagina, 1, 0, false, l.pagina + 1 < pagine);
        b7_.disegna(t, X_D, Y_BOTTONI + 2, "PAGINA " + std::to_string(l.pagina + 1) + " DI " + std::to_string(pagine), tinta8(GRIGIO));
    }
    if (s.ripresa() || s.regole_cambiate()) b7_.disegna(t, X_S + W_TESTO, Y_BOTTONI + 2, s.ripresa() ? "RIPRESA DA UN REPLAY: NON CONTA" : "REGOLE CAMBIATE: NIENTE OBIETTIVI", tinta8(ROSSO), Allinea::destra);
}

// --- OBIETTIVI ---

void Quaderno::disegna_obiettivi(Tela& t) {
    if (!catalogo_) {
        titolo(t, X_S, "OBIETTIVI");
        b7_.disegna(t, X_S, Y_CORPO, "IL CATALOGO NON SI LEGGE", tinta8(GRIGIO));
        return;
    }
    // i conti per categoria: gradi presi su quanti ce ne sono
    const int quante_categorie = static_cast<int>(catalogo_->categorie.size());
    std::vector<std::pair<int, int>> conti(static_cast<std::size_t>(quante_categorie) + 1);
    int nascosti = 0, scoperti = 0;
    for (int i = 0; i < static_cast<int>(catalogo_->obiettivi.size()); ++i) {
        const Obiettivo& o = catalogo_->obiettivi[static_cast<std::size_t>(i)];
        const StatoObiettivo s = stato_di(i);
        // quanti ne ha presi un altro di quelli che qui sono nascosti non si dice
        const int presi = coperto(i) ? 0 : s.presi();
        for (const std::size_t k : {std::size_t{0}, static_cast<std::size_t>(o.categoria) + 1}) conti[k].first += presi, conti[k].second += static_cast<int>(o.gradi.size());
        nascosti += o.nascosto, scoperti += o.nascosto && !coperto(i);
    }
    titolo(t, X_S, "OBIETTIVI", std::to_string(conti[0].first) + " PRESI SU " + std::to_string(conti[0].second));
    for (int i = 0; i <= quante_categorie; ++i) {
        const int y = CATEGORIE.y + i * 26;
        const auto [a, b] = conti[static_cast<std::size_t>(i)];
        const bool sua = categoria_ == i - 1;
        if (!cella(t, {{CATEGORIE.x - 6, y - 2, CATEGORIE.w + 12, 24}, Che::categoria, i - 1}) && sua) matita(t, CATEGORIE.x - 5, y, CATEGORIE.x - 5, y + 20, tinta8(ROSSO), 14), matita(t, CATEGORIE.x - 4, y, CATEGORIE.x - 4, y + 20, tinta8(ROSSO), 15, 0.6);
        b7_.disegna(t, CATEGORIE.x, y + 2, i == 0 ? "TUTTI" : fogli::maiuscole(catalogo_->categorie[static_cast<std::size_t>(i - 1)].nome), tinta8(sua ? ROSSO : NERO));
        b7_.disegna(t, destra(CATEGORIE), y + 2, std::to_string(a) + "/" + std::to_string(b), tinta8(GRIGIO), Allinea::destra);
        t.cornice(CATEGORIE.x, y + 13, CATEGORIE.w, 5, tinta8(tinta::GRAFITE + 2));
        barra(t, CATEGORIE.x + 1, y + 14, b ? (CATEGORIE.w - 2) * a / b : 0, 3, BLU);
    }
    static constexpr const char* QUALI[] = {"5: TUTTI", "5: PRESI", "5: DA PRENDERE", "5: I PIÙ VICINI"};
    bottone(t, {CATEGORIE.x, 396, CATEGORIE.w, 16}, QUALI[static_cast<int>(mostra_)], Che::mostra, 0, 0, mostra_ != Mostra::tutti);
    bottone(t, {CATEGORIE.x, 420, CATEGORIE.w, 16}, tutti_ ? "6: TUTTI I PILOTI" : "6: PERSONALI", Che::ambito, 0, 0, tutti_);
    b7_.disegna(t, CATEGORIE.x, 452, "NASCOSTI", tinta8(GRIGIO)), b7_.disegna(t, CATEGORIE.x, 464, std::to_string(scoperti) + " PRESI SU " + std::to_string(nascosti), tinta8(NERO));

    const std::vector<int> v = elenco_obiettivi();
    int scelto = -1;
    for (const int i : v)
        if (catalogo_->obiettivi[static_cast<std::size_t>(i)].id == obiettivo_) scelto = i;
    if (scelto < 0 && !v.empty()) scelto = v.front(), obiettivo_ = catalogo_->obiettivi[static_cast<std::size_t>(scelto)].id;
    const int righe = (static_cast<int>(v.size()) + COLONNE - 1) / COLONNE;
    int& cima = luogo().cima[0];
    cima = std::clamp(cima, 0, std::max(righe - FILE, 0));
    for (int k = 0; k < COLONNE * FILE && cima * COLONNE + k < static_cast<int>(v.size()); ++k) {
        const int i = v[static_cast<std::size_t>(cima * COLONNE + k)];
        const Obiettivo& o = catalogo_->obiettivi[static_cast<std::size_t>(i)];
        const StatoObiettivo s = stato_di(i);
        const Rettangolo r = quaderno::spilla(k);
        const bool sotto = coperto(i), tutto = s.presi() == static_cast<int>(o.gradi.size());
        // si mostra il grado a cui si lavora; presi tutti, l'ultimo
        const int g = o.serie ? std::min(s.presi() + 1, 3) : 0;
        cella(t, {r, Che::obiettivo, i, 0, true, 0, cima + k / COLONNE, righe}, false);
        if (i == scelto) t.linea_orizzontale(r.x + 16, r.x + 56, r.y + 53, tinta8(ROSSO));
        const Spille::Immagine* pix = !spille_ ? nullptr : sotto ? spille_->nascosta(o.categoria) : spille_->spilla(o.id, g);
        if (pix) Spille::posa(t, r.x + 12, r.y + 3, sotto || tutto ? *pix : Spille::a_matita(*pix, s.parte(o.al_piu), carta_), Spille::LATO, tinta::FOGLIO + (tutto ? 7 : 9));
        else t.cornice(r.x + 12, r.y + 3, 48, 48, tinta8(GRIGIO));
        const std::string nome = sotto ? "NASCOSTO" : fogli::maiuscole(o.nome);
        std::vector<std::string> capo = fogli::a_capo_punti(b7_, nome, r.w - 2);
        if (capo.size() > 3) capo.resize(3);
        int y = r.y + 58;
        for (const std::string& q : capo) b7_.disegna(t, mezzo_x(r), y, q, tinta8(sotto ? GRIGIO : NERO), Allinea::centro), y += 9;
        std::string stato;
        if (sotto) stato = fogli::maiuscole(catalogo_->categorie[static_cast<std::size_t>(o.categoria)].nome);
        else if (tutti_) stato = piloti_con(i) == 0 ? "NESSUNO" : quante(piloti_con(i), "PILOTA", "PILOTI");
        else if (tutto) stato = o.serie ? "ORO" : "PRESO";
        else if (s.presi() == 0 && s.parte(o.al_piu) <= 0.0) stato = "DA PRENDERE";
        else stato = (o.serie ? std::string(GRADI[s.presi()]) + " " : "") + std::to_string(std::min(static_cast<int>(s.parte(o.al_piu) * 100.0), 99)) + " %";
        b7_.disegna(t, mezzo_x(r), y + 1, stato, tinta8(GRIGIO), Allinea::centro);
    }
    barra_di_scorrimento(t, 728, quaderno::spilla(0).y, FILE * PASSO_Y - 4, cima, FILE, righe);
    if (v.empty()) {
        const char* p = mostra_ == Mostra::presi ? "ANCORA NESSUNO" : mostra_ == Mostra::da_prendere ? "PRESI TUTTI" : "NESSUNO COMINCIATO";
        b7_.disegna(t, 312, 180, p, tinta8(GRIGIO), Allinea::centro);
        return;
    }
    b7_.disegna(t, X_D, Y_TITOLO + 6, quante(static_cast<int>(v.size()), "SPILLA", "SPILLE"), tinta8(GRIGIO));
    disegna_scheda_obiettivo(t, scelto);
}

void Quaderno::disegna_scheda_obiettivo(Tela& t, int i) {
    const Obiettivo& o = catalogo_->obiettivi[static_cast<std::size_t>(i)];
    const StatoObiettivo s = stato_di(i);
    const bool sotto = coperto(i);
    const int x = SCHEDA.x, w = SCHEDA.w, mx = mezzo_x(SCHEDA);
    const std::string categoria = fogli::maiuscole(catalogo_->categorie[static_cast<std::size_t>(o.categoria)].nome);
    const int g = o.serie ? std::min(s.presi() + 1, 3) : 0;
    const bool tutto = s.presi() == static_cast<int>(o.gradi.size());
    if (spille_)
        if (const Spille::Immagine* pix = sotto ? spille_->nascosta(o.categoria) : spille_->spilla(o.id, g))
            Spille::posa(t, mx - 48, SCHEDA.y + 2, Spille::doppia(sotto || tutto ? *pix : Spille::a_matita(*pix, s.parte(o.al_piu), carta_)), 2 * Spille::LATO, tinta::FOGLIO + 7);
    int y = SCHEDA.y + 108;
    const std::string nome = sotto ? "NASCOSTO" : fogli::maiuscole(o.nome);
    if (a14_.misura(nome) <= w) a14_.disegna(t, mx, y, nome, tinta8(NERO), Allinea::centro);
    else b10_.disegna(t, mx, y + 3, entro(b10_, nome, w), tinta8(NERO), Allinea::centro);
    b7_.disegna(t, mx, y + 20, categoria + (o.serie ? ", IN TRE GRADI" : ", UNO SOLO"), tinta8(GRIGIO), Allinea::centro);
    y += 38;
    const auto scrivi = [&](const std::string& testo, int colore, int fino) {
        for (const std::string& r : fogli::a_capo_punti(b7_, testo, w)) {
            if (y > fino) return;
            b7_.disegna(t, x, y, r, tinta8(colore)), y += 11;
        }
    };
    if (sotto) {
        scrivi("CHE COSA CHIEDE SI SCOPRE PRENDENDOLO. SI SA SOLO DI CHE CATEGORIA È.", NERO, Y_FINE);
        return;
    }
    scrivi(fogli::maiuscole(o.testo) + ".", NERO, Y_FINE);
    y += 6;
    for (std::size_t k = 0; k < o.gradi.size(); ++k) {
        const auto& p = s.gradi[k];
        borchia(t, x + 5, y + 3, METALLI[o.serie ? k : 2], p.has_value());
        int sortita = -1;
        for (std::size_t q = 0; p && q < archivio_.sortite.size(); ++q)
            if (archivio_.sortite[q].f.chiave == p->chiave) sortita = static_cast<int>(q);
        if (sortita >= 0) cella(t, {{x - 2, y - 4, w + 4, 15}, Che::sortita, sortita, 100 + static_cast<int>(k), false}, false);
        const std::string soglia = o.serie ? std::string(GRADI[k]) + "  " + in_unita(o.gradi[k], Unita::conto) + (o.unita.empty() ? "" : " " + fogli::maiuscole(o.unita)) : "L'UNICO GRADO";
        b7_.disegna(t, x + 16, y, soglia, tinta8(p ? NERO : GRIGIO));
        const std::string quando = p ? quando_a_parole(&p->quando).substr(0, 10) : "—";
        b7_.disegna(t, x + w, y, quando, tinta8(GRIGIO), Allinea::destra);
        t.linea_orizzontale(x, x + w, y + 11, tinta8(RIGA));
        y += 17;
    }
    if (tutti_) {
        scrivi((piloti_con(i) == 0 ? std::string("NESSUNO CE L'HA") : quante(piloti_con(i), "PILOTA CE L'HA", "PILOTI CE L'HANNO")) + ", SU " + std::to_string(archivio_.piloti.size()) + ".", NERO, Y_FINE);
        y += 4;
    }
    if (!tutto) {
        scrivi((tutti_ ? "IL PIÙ AVANTI: " : "FATTO: ") + fogli::maiuscole(avanzamento_a_parole(o, s)), NERO, Y_FINE);
        t.cornice(x, y + 1, w, 7, tinta8(GRIGIO)), barra(t, x + 1, y + 2, static_cast<int>((w - 2) * s.parte(o.al_piu)), 5, BLU);
        y += 18;
        if (tutti_) return;
        const std::vector<std::string> p = perche_non_basta(o, s.presi());
        if (p.empty()) {
            scrivi("NESSUN VOLO CI HA ANCORA PROVATO.", GRIGIO, Y_FINE);
            return;
        }
        sezione(t, x, y, w, p.size() > 1 ? "PERCHÉ NON È BASTATO" : "L'ULTIMO CHE HA CONTATO");
        y += 17;
        for (std::size_t k = 0; k < p.size(); ++k) scrivi(p[k] + (k == 0 && p.size() > 1 ? ":" : "."), k == 0 ? GRIGIO : NERO, Y_FINE - 8);
    } else {
        scrivi("INVIO: LA SORTITA CHE L'HA DATO.", GRIGIO, Y_FINE);
    }
}

// --- I LIBRETTI ---

void Quaderno::disegna_titolare(Tela& t) {
    Luogo& l = luogo();
    const int tutti = static_cast<int>(archivio_.piloti.size());
    titolo(t, X_S, "I LIBRETTI DI QUESTO COMPUTER", tutti ? std::to_string(tutti) : "");
    constexpr int VISTE = 16, ALTA = 24;
    b7_.disegna(t, X_S, 76, "№", tinta8(GRIGIO)), b7_.disegna(t, X_S + 28, 76, "TITOLARE", tinta8(GRIGIO)), b7_.disegna(t, X_S + 360, 76, "SORTITE", tinta8(GRIGIO), Allinea::destra), b7_.disegna(t, X_S + 424, 76, "ORE", tinta8(GRIGIO), Allinea::destra);
    t.linea_orizzontale(X_S, X_S + W_TESTO, 87, tinta8(NERO));
    l.cima[0] = std::clamp(l.cima[0], 0, std::max(tutti - VISTE, 0));
    l.sortita = std::clamp(l.sortita, 0, std::max(tutti - 1, 0));
    const auto ore = [&](int p) { return ore_del_libretto(archivio_, scelte(archivio_, FiltroSortite::tutte, p))[0].colonne[3]; };
    for (int k = 0; k < VISTE && l.cima[0] + k < tutti; ++k) {
        const int i = l.cima[0] + k, y = 90 + k * ALTA;
        const PilotaArchivio& p = archivio_.piloti[static_cast<std::size_t>(i)];
        t.linea_orizzontale(X_S, X_S + W_TESTO, y + ALTA - 1, tinta8(RIGA));
        if (!cella(t, {{X_S - 6, y, W_TESTO + 12, ALTA}, Che::pilota, i, 0, true, 0, i, tutti}) && i == l.sortita) matita(t, X_S - 5, y + 3, X_S - 5, y + ALTA - 4, tinta8(ROSSO), 14);
        b7_.disegna(t, X_S, y + 9, p.numero, tinta8(GRIGIO));
        b10i_.disegna(t, X_S + 28, y + 7, entro(b10i_, p.nome.empty() ? "senza nome" : p.nome, 250), tinta8(p.nome.empty() ? GRIGIO : PENNA));
        if (p.numero == c_.in_uso) b7_.disegna(t, X_S + 310, y + 9, "IN USO", tinta8(ROSSO), Allinea::destra);
        b7_.disegna(t, X_S + 360, y + 9, std::to_string(scelte(archivio_, FiltroSortite::tutte, i).size()), tinta8(NERO), Allinea::destra);
        b7_.disegna(t, X_S + 424, y + 9, ore(i).testo(), tinta8(NERO), Allinea::destra);
    }
    barra_di_scorrimento(t, X_S + W_TESTO + 6, 90, VISTE * ALTA, l.cima[0], VISTE, tutti);
    if (tutti == 0) b7_.disegna(t, X_S + W_TESTO / 2, 130, c_.cartella.empty() ? "QUI NON SI TIENE NESSUN LIBRETTO" : "ANCORA NESSUNO", tinta8(GRIGIO), Allinea::centro);

    int y = Y_CORPO;
    const auto nuovo = [&](int yy) {
        if (c_.servizi && !c_.cartella.empty()) bottone(t, {X_D, yy, 204, 20}, "COMINCIA UN LIBRETTO NUOVO", Che::nuovo, 0, 0, false, true);
    };
    if (tutti == 0) {
        titolo(t, X_D, "NESSUN LIBRETTO");
        nuovo(y);
        return;
    }
    const PilotaArchivio& p = archivio_.piloti[static_cast<std::size_t>(l.sortita)];
    titolo(t, X_D, "LIBRETTO " + p.numero, p.numero == c_.in_uso ? "IN USO" : "");
    nome_a_penna(t, X_D + 4, 80, W_TESTO - 8, p.nome.empty() ? "senza nome" : p.nome, p.nome.empty() ? GRIGIO : PENNA);
    y = 108;
    const std::vector<Numero> n = conti_del_libretto(archivio_, scelte(archivio_, FiltroSortite::tutte, l.sortita));
    std::vector<Numero> qui{ore(l.sortita)};
    qui.front().nome = "ORE IN VOLO";
    for (const std::size_t k : {0u, 1u, 4u, 6u, 9u}) qui.push_back(n[k]);
    for (std::size_t k = 0; k < qui.size(); ++k) riga_numero(t, X_D + static_cast<int>(k % 2) * 220, y + static_cast<int>(k / 2) * PASSO, 204, qui[k]);
    y += 3 * PASSO + 12;
    const bool buono = p.stato == Libretto::Stato::buono || p.stato == Libretto::Stato::nuovo;
    if (buono) {
        if (c_.servizi) {
            if (p.numero != c_.in_uso) bottone(t, {X_D, y, 204, 20}, "DA ADESSO SI VOLA CON QUESTO", Che::usa, l.sortita, 0, false, true);
            bottone(t, {X_D + (p.numero != c_.in_uso ? 220 : 0), y, 204, 20}, p.nome.empty() ? "SCRIVE IL NOME" : "CAMBIA IL NOME", Che::nomina, l.sortita, 0, false, true);
            y += 28;
        }
    } else {
        const char* perche = p.stato == Libretto::Stato::futuro ? "È DI UNA VERSIONE PIÙ NUOVA DEL GIOCO: QUI SI LEGGE QUELLO CHE SI CAPISCE, E NON CI SI SCRIVE." : p.stato == Libretto::Stato::estraneo ? "QUEL FILE NON È UN LIBRETTO: RESTA COM'È." : "IL FILE C'È, MA NON SI APRE: RESTA COM'È.";
        for (const std::string& r : fogli::a_capo_punti(b7_, perche, W_TESTO)) b7_.disegna(t, X_D, y, r, tinta8(ROSSO)), y += 12;
        y += 8;
    }
    nuovo(y);
    y += 36;
    if (!errore_.empty() && scrive_ == Scrive::no) b7_.disegna(t, X_D, y, entro(b7_, errore_, W_TESTO), tinta8(ROSSO));
    // le ultime sortite: ognuna apre la sua scheda
    y = 276;
    sezione(t, X_D, y, W_TESTO, "LE ULTIME SORTITE");
    y += 18;
    constexpr int ULTIME = 5;
    for (int k = 0; k < ULTIME && k < static_cast<int>(p.sortite.size()); ++k, y += PASSO) {
        const int i = p.sortite[p.sortite.size() - 1 - static_cast<std::size_t>(k)];
        const SortitaArchivio& q = archivio_.sortite[static_cast<std::size_t>(i)];
        cella(t, {{X_D - 4, y - 3, W_TESTO + 8, 13}, Che::sortita, i, 0});
        b7_.disegna(t, X_D, y, giorno(q.f), tinta8(GRIGIO));
        b7_.disegna(t, X_D + 60, y, entro(b7_, nome_missione(q.f), 210), tinta8(NERO));
        if (q.aperta) b7_.disegna(t, X_D + W_TESTO, y, "ANCORA AL TAVOLO", tinta8(BLU), Allinea::destra);
        else {
            b7_.disegna(t, X_D + 330, y, q.f.durata_s ? in_unita(*q.f.durata_s, Unita::tempo) : "—", tinta8(NERO), Allinea::destra);
            b7_.disegna(t, X_D + W_TESTO, y, q.f.esito ? esito_in_chiaro(*q.f.esito) : "—", tinta8(q.f.esito == 3 ? ROSSO : NERO), Allinea::destra);
        }
        t.linea_orizzontale(X_D, X_D + W_TESTO, y + 10, tinta8(RIGA));
    }
    if (p.sortite.empty()) b7_.disegna(t, X_D + W_TESTO / 2, y + 20, "NESSUNA SORTITA", tinta8(GRIGIO), Allinea::centro);
    // le ultime spille prese, dalla più recente
    struct Presa {
        std::string quando;
        int obiettivo, grado;
    };
    std::vector<Presa> prese;
    const Valutazione* v = catalogo_ && spille_ ? valutazione(l.sortita) : nullptr;
    if (v)
        for (std::size_t i = 0; i < v->stati.size(); ++i)
            for (int g = 0; g < 3; ++g)
                if (const auto& q = v->stati[i].gradi[static_cast<std::size_t>(g)]) prese.push_back({q->quando, static_cast<int>(i), g});
    std::stable_sort(prese.begin(), prese.end(), [](const Presa& a, const Presa& b) { return a.quando > b.quando; });
    sezione(t, X_D, 372, W_TESTO, "LE ULTIME SPILLE", quante(static_cast<int>(prese.size()), "PRESA", "PRESE"));
    constexpr int PER_FILA = 6, LARGA = 70;
    for (int k = 0; k < PER_FILA && k < static_cast<int>(prese.size()); ++k) {
        const Presa& q = prese[static_cast<std::size_t>(k)];
        const Obiettivo& o = catalogo_->obiettivi[static_cast<std::size_t>(q.obiettivo)];
        const int x = X_D + k * (LARGA + 1);
        if (const auto* pix = spille_->spilla(o.id, o.serie ? q.grado + 1 : 0)) Spille::posa(t, x + 11, 390, *pix, Spille::LATO, tinta::FOGLIO + 7);
        std::vector<std::string> capo = fogli::a_capo_punti(b7_, fogli::maiuscole(o.nome), LARGA - 4);
        if (capo.size() > 2) capo.resize(2);
        for (std::size_t c = 0; c < capo.size(); ++c) b7_.disegna(t, x + LARGA / 2, 442 + static_cast<int>(c) * 9, capo[c], tinta8(NERO), Allinea::centro);
    }
    if (prese.empty()) b7_.disegna(t, X_D + W_TESTO / 2, 412, "ANCORA NESSUNA", tinta8(GRIGIO), Allinea::centro);
    y = 470;
    for (const char* r : {"UN LIBRETTO PER NOME, E IL NOME È FACOLTATIVO. SI CAMBIA SOLO A TERRA:", "UN VOLO APPENA FINITO, E IL SUO TAVOLO, RESTANO DI CHI HA VOLATO.", "NIENTE ESCE DA QUESTO COMPUTER: «TUTTI I LIBRETTI» È LA SOMMA DI QUESTI."})
        b7_.disegna(t, X_D, y, r, tinta8(GRIGIO)), y += 12;
}

}  // namespace prizrak
