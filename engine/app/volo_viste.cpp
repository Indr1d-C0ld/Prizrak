// I pezzi delle viste ricomposte per tutta la tela che stanno fuori dal cockpit (nodo 113, 1.11.0): le due colonne della vista sensore (F6), il foglio
// del piano di volo accanto al teatro intero (F3), le fasce attorno all'immagine e l'altro MFD col pieno schermo. Solo disegno: niente tocca la
// simulazione, e ogni valore è uno che il gioco mostrava già altrove.

#include <algorithm>
#include <array>
#include <cmath>
#include <numbers>

#include "grafica/tela.hpp"
#include "tavolo.hpp"
#include "testo.hpp"
#include "volo_prova.hpp"

namespace prizrak {

namespace {
constexpr double G = std::numbers::pi / 180.0;
constexpr auto AMBRA = [](int g) { return static_cast<std::uint8_t>(blocco::AMBRA + g); };
int arr(double v) { return static_cast<int>(std::lround(v)); }
constexpr const char* CAMPI[CAMPI_TV] = {"×1", "×3,5", "×16"};
}  // namespace

// Una scritta che sta tutta nel suo riquadro, a un punto dal bordo: se no si taglia, e si conta (test/prove_viste_113.cpp)
void VoloProva::scrivi_in(Tela& t, const Carattere& f, const Rettangolo& r, int x, int y, const std::string& testo, int colore, Allinea al) {
    const int w = f.misura(testo), x0 = al == Allinea::destra ? x - w : al == Allinea::centro ? x - w / 2 : x;
    if (x0 < r.x + 1 || x0 + w > r.x + r.w + 1 || y < r.y + 1 || y + 7 > r.y + r.h) ++fuori_riquadro_;
    t.imposta_ritaglio(r);
    f.disegna(t, x, y, testo, static_cast<std::uint8_t>(colore), al);
    t.togli_ritaglio();
}

void VoloProva::disegna_lati_sensore(Tela& t, const Posa& a, double az, double el, const StrumentiVolo& s) {
    using L = Cockpit::LatiSensore;
    const Rettangolo ls = cockpit_.zona("sensore", "lato_s"), ld = cockpit_.zona("sensore", "lato_d");
    if (ls.w == 0 || ld.w == 0 || !avionica_.funziona(Avionica::mfd_destro)) return;
    const auto in_s = [&](const Rettangolo& q) { return in(ls, q.x, q.y, q.w, q.h); };
    const auto in_d = [&](const Rettangolo& q) { return in(ld, q.x, q.y, q.w, q.h); };
    const auto riga = [&](const Rettangolo& r, const std::string& testo, int g = 7, bool negativo = false) {
        if (negativo) t.rettangolo_pieno(r.x + 1, r.y + 1, r.w - 2, r.h - 2, AMBRA(7));
        scrivi_in(t, fosforo_, r, mezzo_x(r), r.y + (r.h - 7) / 2, testo, negativo ? blocco::AMBRA : blocco::AMBRA + g, Allinea::centro);
    };
    // l'elevazione, di profilo: l'aereo col muso a destra e sotto il settore che la torretta copre (0 avanti, −90 sotto, −160 indietro), la linea di mira col
    // suo campo
    const LimitiTorretta& lim = torretta_.limiti();
    const bool in_aria = torretta_fuori();
    {
        const Rettangolo r = in_s(L::PIANTA);
        t.imposta_ritaglio(r);
        const int cx = r.x + 42, cy = r.y + 20;
        constexpr int RAGGIO = 41;
        const auto punto = [&](double gradi, double rr, int& x, int& y) { x = cx + arr(std::cos(gradi * G) * rr), y = cy - arr(std::sin(gradi * G) * rr); };
        for (int y = 0; y <= RAGGIO; ++y)   // il settore, a retino
            for (int x = -RAGGIO; x <= RAGGIO; ++x) {
                const double d = std::hypot(x, y), q = -std::atan2(y, x) / G;
                if (d > RAGGIO || d < 7.0 || q < lim.el_min || q > lim.el_max) continue;
                const int X = cx + x, Y = cy + y;
                if (BAYER4[Y & 3][X & 3] < 3) t.pixel(X, Y, AMBRA(2));
                if (in_aria && std::abs(q - el) <= std::max(campo_vista() / 2.0, 1.5) && BAYER4[Y & 3][X & 3] < 9) t.pixel(X, Y, AMBRA(5));
            }
        for (double g = lim.el_min; g <= lim.el_max + 0.01; g += 0.5) {
            int x, y;
            punto(g, RAGGIO, x, y);
            t.pixel(x, y, AMBRA(4));
        }
        for (double g = std::ceil(lim.el_min / 30.0) * 30.0; g <= lim.el_max + 0.01; g += 30.0) {   // una tacca ogni 30°
            int x0, y0, x1, y1;
            punto(g, RAGGIO - 3, x0, y0), punto(g, RAGGIO + 2, x1, y1);
            t.linea(x0, y0, x1, y1, AMBRA(6));
        }
        {
            int x, y;
            punto(lim.el_min, RAGGIO, x, y);
            t.linea(cx, cy, x, y, AMBRA(4));
        }
        if (in_aria) {
            int x, y;
            punto(el, RAGGIO, x, y);
            t.linea(cx, cy, x, y, AMBRA(7));
            t.rettangolo_pieno(x - 1, y - 1, 3, 3, AMBRA(7));
        }
        // la sagoma di fianco: il ventre piatto, la gobba, le derive in coda, il muso a cuneo
        for (int k = -26; k <= 30; ++k) {
            const int alto = k < -14 ? 3 + (k + 26) / 6 : k < 6 ? 5 + (k + 14) / 7 : std::max(8 - (k - 6) / 3, 0);
            t.linea_verticale(cx + k, cy - alto, cy, AMBRA(k < 6 ? 3 : 4));
            t.pixel(cx + k, cy - alto, AMBRA(6));
        }
        for (int k = 0; k < 8; ++k) t.linea_orizzontale(cx - 28 + k / 3 - 1, cx - 22 + k / 4 - k / 2, cy - 11 + k, AMBRA(5));
        t.linea_orizzontale(cx - 26, cx + 30, cy, AMBRA(6));
        if (in_aria) t.rettangolo_pieno(cx - 2, cy, 5, 4, AMBRA(7));   // la torretta, sotto
        t.togli_ritaglio();
    }
    // l'azimut: la scala fra i due limiti e un triangolo
    {
        const Rettangolo r = in_s(L::AZIMUT);
        t.imposta_ritaglio(r);
        const double passo = (r.w - 14) / (lim.az_max - lim.az_min);
        const auto x_di = [&](double g) { return r.x + 7 + arr((g - lim.az_min) * passo); };
        t.linea_orizzontale(x_di(lim.az_min), x_di(lim.az_max), r.y + r.h - 4, AMBRA(4));
        for (double g = std::ceil(lim.az_min / 10.0) * 10.0; g <= lim.az_max; g += 10.0) t.linea_verticale(x_di(g), r.y + r.h - (g == 0.0 ? 9 : 6), r.y + r.h - 4, AMBRA(g == 0.0 ? 6 : 5));
        for (const double g : {lim.az_min, lim.az_max}) t.linea_verticale(x_di(g), r.y + r.h - 8, r.y + r.h - 4, AMBRA(4));
        if (in_aria)
            for (int k = 0; k < 4; ++k) t.linea_orizzontale(x_di(az) - k, x_di(az) + k, r.y + 5 - k, AMBRA(7));
        t.togli_ritaglio();
    }
    const bool fuori = torretta_fuori(), guasta = sistemi_.torretta_guasta(), vede = fuori && !guasta;
    riga(in_s(L::AZ), vede ? "AZ " + numero(az, 1, true) + "°" : "AZ --");
    riga(in_s(L::EL), vede ? "EL " + numero(el, 1, true) + "°" : "EL --");
    const bool cercatore = pagina_cercatore();
    riga(in_s(L::CANALE), cercatore ? "CERCATORE" : canale_ == Canale::ir ? "IR" : canale_ == Canale::bl ? "BL" : "TV");
    riga(in_s(L::CAMPO), std::string(CAMPI[torretta_.campo()]) + "  " + numero(campo_vista(), 1) + "°");
    const std::string avviso = !vede || cercatore ? "" : avviso_canale_;
    riga(in_s(L::AVVISO), avviso.empty() ? "--" : avviso, 7, !avviso.empty());
    const char* negativo = !vede ? nullptr : mascherata() ? "MASCHERATA" : torretta_.al_limite() ? "LIMITE" : nullptr;
    riga(in_s(L::STATO), guasta ? "GUASTA" : torretta_moto_ > 0.0 ? (torretta_fuori_ ? "IN USCITA" : "IN RIENTRO") : !fuori ? "RIENTRATA" : negativo ? negativo : stato_torretta(), 7, negativo || guasta);
    const std::string id = vede ? testo_identificazione() : "";
    riga(in_s(L::IDENTITA), id.empty() ? "--" : id, id.empty() ? 5 : 7);

    // il laser: lo stato, e la colonna del calore da 0 a 40 secondi
    riga(in_d(L::LASER), raffredda_ ? "RAFFR " + numero(calore_s_ * LASER_RAFFREDDA_S / LASER_MAX_S, 0) + " S" : laser_ ? "ACCESO " + numero(LASER_MAX_S - calore_s_, 0) + " S" : "PRONTO", 7, laser_);
    {
        const Rettangolo r = in_d(L::CALORE);
        const int alto = r.h - 4, h = arr(calore_s_ / LASER_MAX_S * alto);
        for (int k = 0; k < alto; ++k) {
            const int y = r.y + 1 + alto - k;
            for (int x = r.x + 2; x < r.x + r.w - 2; ++x)
                if (k < h) t.pixel(x, y, AMBRA(x == r.x + 2 ? 7 : x == r.x + r.w - 3 ? 3 : k == h - 1 ? 7 : raffredda_ && ((x + y) & 1) ? 3 : 5));
        }
    }
    if (punto_ && vede) {
        const double dx = (*punto_)[0] - a.x, dy = (*punto_)[1] - a.y, dz = (*punto_)[2] - a.z;
        riga(in_d(L::DISTANZA), numero(std::sqrt(dx * dx + dy * dy + dz * dz) / 1000.0, 2) + " KM");
    } else {
        riga(in_d(L::DISTANZA), "--", 5);
    }
    riga(in_d(L::IMPATTO), t_impatto_ ? "T-" + numero(*t_impatto_, 0) + " S" : "--", t_impatto_ ? 7 : 5);
    static constexpr const char* NOMI[4] = {"B1", "B2", "L1", "L2"};
    const int k = std::clamp(s.arma_scelta, 0, 3);
    riga(in_d(L::ARMA), s.arma_nome.empty() ? "VUOTA" : s.arma_nome);
    riga(in_d(L::RIMASTE), std::string(NOMI[k]) + "  RESTANO " + std::to_string(s.armi_rimaste[k]), 6);
    // le bombe in volo: i secondi dallo sgancio, G se il cercatore vede la macchia
    const Rettangolo rb = in_d(L::BOMBE);
    if (bombe_.empty()) riga(rb, "IN VOLO 0", 5);
    for (std::size_t i = 0; i < std::min<std::size_t>(bombe_.size(), 3); ++i)
        scrivi_in(t, fosforo_, rb, rb.x + 6, rb.y + 3 + static_cast<int>(i) * 9, "T+" + numero(bombe_[i].t, 0) + (bombe_[i].guidato ? " GUIDATA" : ""), blocco::AMBRA + 7);
}

// La TV a pieno schermo: 640 × 400 di immagine, come sempre; sopra la scala d'azimut coi limiti, sotto l'alzo e i dati
void VoloProva::disegna_bordi_torretta(Tela& t, double az, double el) {
    const Rettangolo su = in(PIENO_PAGINA, 0, 0, PIENO_PAGINA.w, PIENO_IMMAGINE.y - PIENO_PAGINA.y), giu{PIENO_PAGINA.x, fondo(PIENO_IMMAGINE), PIENO_PAGINA.w, fondo(PIENO_PAGINA) - fondo(PIENO_IMMAGINE)};
    for (const Rettangolo& r : {su, giu}) t.rettangolo_pieno(r.x, r.y, r.w, r.h, AMBRA(0));
    t.linea_orizzontale(su.x, destra(su) - 1, fondo(su) - 1, AMBRA(3)), t.linea_orizzontale(giu.x, destra(giu) - 1, giu.y, AMBRA(3));
    if (!avionica_.funziona(Avionica::mfd_destro)) return;
    const LimitiTorretta& lim = torretta_.limiti();
    const bool vede = torretta_fuori() && !sistemi_.torretta_guasta() && !pagina_cercatore();
    const auto x_az = [&](double g) { return su.x + 24 + arr((g - lim.az_min) / (lim.az_max - lim.az_min) * (su.w - 48)); };
    t.linea_orizzontale(x_az(lim.az_min), x_az(lim.az_max), su.y + 21, AMBRA(4));
    for (double g = std::ceil(lim.az_min / 10.0) * 10.0; g <= lim.az_max; g += 10.0) {
        const bool lunga = std::fmod(std::abs(g), 20.0) < 0.5;
        t.linea_verticale(x_az(g), su.y + (lunga ? 16 : 18), su.y + 21, AMBRA(lunga ? 6 : 4));
        if (lunga) scrivi_in(t, b7_, su, x_az(g), su.y + 5, numero(g, 0, g != 0.0) + "°", blocco::AMBRA + 5, Allinea::centro);
    }
    if (!vede) return;
    for (int k = 0; k < 5; ++k) t.linea_orizzontale(x_az(az) - k, x_az(az) + k, su.y + 26 - (4 - k), AMBRA(7));
    t.linea_verticale(x_az(az), su.y + 14, su.y + 22, AMBRA(7));
    const int y = giu.y + 12;
    scrivi_in(t, b10_, giu, giu.x + 8, y, "AZ " + numero(az, 1, true) + "°  EL " + numero(el, 1, true) + "°", blocco::AMBRA + 7);
    scrivi_in(t, b10_, giu, giu.x + 212, y, "CAMPO " + numero(campo_vista(), 1) + "°", blocco::AMBRA + 6);
    // l'alzo fra i suoi limiti
    const int x0 = giu.x + 340, largo = 200;
    const auto x_el = [&](double e) { return x0 + arr((e - lim.el_min) / (lim.el_max - lim.el_min) * largo); };
    scrivi_in(t, b7_, giu, x0 - 8, giu.y + 13, "EL", blocco::AMBRA + 5, Allinea::destra);
    t.linea_orizzontale(x0, x0 + largo, giu.y + 20, AMBRA(4));
    for (double e = std::ceil(lim.el_min / 10.0) * 10.0; e <= lim.el_max; e += 10.0) t.linea_verticale(x_el(e), giu.y + (e == 0.0 ? 14 : 17), giu.y + 20, AMBRA(e == 0.0 ? 6 : 4));
    for (int k = 0; k < 5; ++k) t.linea_orizzontale(x_el(el) - k, x_el(el) + k, giu.y + 12 - k, AMBRA(7));
    scrivi_in(t, b7_, giu, destra(giu) - 8, giu.y + 13, numero(lim.el_min, 0) + "° / " + numero(lim.el_max, 0) + "°", blocco::AMBRA + 5, Allinea::destra);
}

void VoloProva::torretta_a_parte(Tela& t, const Rettangolo& r, const Posa& a, double az, double el) {
    // un disegno in più non deve sostituire la registrazione di bordo né gli effetti sul tubo di quello vero
    const auto gia = torretta_disegnata_;
    const auto luce = il_;
    auto tracce = bruciature_;
    const auto fine = abbaglio_fine_s_;
    const auto avviso = avviso_canale_;
    auto registrazione = std::move(registrazione_);
    disegna_torretta(t, r, a, az, el);
    registrazione_ = std::move(registrazione);
    avviso_canale_ = avviso;
    abbaglio_fine_s_ = fine;
    bruciature_ = std::move(tracce);
    il_ = luce;
    torretta_disegnata_ = gia;
}

// L'altro MFD: disegnato a grandezza naturale fuori vista, com'è nel frontale, e raddoppiato punto per punto. I suoi tasti rispondono al clic (pieno_altro)
void VoloProva::disegna_altro_mfd(Tela& t, int mfd, const Posa& a, double az, double el, const StrumentiVolo& s) {
    const char* id = mfd == 0 ? "mfd_s" : "mfd_d";
    const Rettangolo z = cockpit_.zona("frontale", id), q = cockpit_.interno("frontale", id);
    Tela fuori;
    cockpit_.disegna_zona(fuori, id, z, s);
    if (notte_ && uv_ == 0)
        for (int y = z.y; y < fondo(z); ++y)
            for (int x = z.x; x < destra(z); ++x)
                if (BAYER4[y & 3][x & 3] < 14) fuori.pixel(x, y, blocco::NERI);
    if (mfd == 0 && pagina_[0] == CART) disegna_mfd_carta(fuori, q, a);
    else if (mfd == 1 && pagina_[1] == TV) torretta_a_parte(fuori, q, a, az, el);
    else disegna_pagina(fuori, q, mfd, a);
    const Rettangolo& d = PIENO_ALTRO;
    for (int y = 0; y < d.h; ++y) {
        const std::uint8_t* da = fuori.riga(z.y + y / 2) + z.x;
        std::uint8_t* su = t.riga(d.y + y) + d.x;
        for (int x = 0; x < d.w; ++x) su[x] = da[x / 2];
    }
}

// Accanto al teatro intero: i punti della rotta con prua, distanza e ora, e sotto il profilo del terreno lungo la rotta, con l'aereo. Senza rotta il
// profilo è quello davanti al muso
void VoloProva::disegna_foglio_piano(Tela& t, const Rettangolo& r, const Posa& a) {
    const int carta = blocco::CARTA, inchiostro = blocco::CARTA + 6, timbro = blocco::CARTA + 7;
    const auto c = [](int k) { return static_cast<std::uint8_t>(k); };
    t.rettangolo_pieno(r.x, r.y, r.w, r.h, c(carta));
    t.linea_verticale(r.x, r.y, fondo(r) - 1, c(inchiostro));
    t.linea_verticale(r.x + 2, r.y, fondo(r) - 1, c(inchiostro));
    const int x0 = r.x + 12, x1 = destra(r) - 10;
    scrivi_in(t, b10_, r, x0, r.y + 6, "PIANO DI VOLO", timbro);
    scrivi_in(t, b7_, r, x1, r.y + 8, "ORA " + orologio(tempo()).substr(0, 5), inchiostro, Allinea::destra);
    t.linea_orizzontale(x0, x1, r.y + 20, c(inchiostro));
    const int xn = x0 + 14, x_prua = x0 + 126, x_km = x0 + 176, x_ora = x1;
    scrivi_in(t, b7_, r, xn, r.y + 24, "PUNTO", inchiostro);
    scrivi_in(t, b7_, r, x_prua, r.y + 24, "PRUA", inchiostro, Allinea::destra);
    scrivi_in(t, b7_, r, x_km, r.y + 24, "KM", inchiostro, Allinea::destra);
    scrivi_in(t, b7_, r, x_ora, r.y + 24, "ORA", inchiostro, Allinea::destra);
    t.linea_orizzontale(x0, x1, r.y + 34, c(inchiostro));
    // le righe: tutte se ci stanno, se no quelle attorno al prossimo punto
    constexpr int PASSO = 13, RIGHE = 19;
    const int n = static_cast<int>(rotta_.size()), visibili = std::min(n, RIGHE), prima = std::clamp(prossimo_ - RIGHE / 2, 0, n - visibili);
    double totale = 0.0;
    std::vector<double> fino(rotta_.size(), 0.0);
    for (int i = 1; i < n; ++i) {
        const auto &p = rotta_[static_cast<std::size_t>(i - 1)], &q = rotta_[static_cast<std::size_t>(i)];
        totale += std::hypot(q.x - p.x, q.y - p.y);
        fino[static_cast<std::size_t>(i)] = totale;
    }
    int y = r.y + 38;
    if (n == 0) scrivi_in(t, b7_, r, x0, y, "NESSUN PUNTO DI ROTTA", inchiostro), y += PASSO;
    for (int i = prima; i < prima + visibili; ++i, y += PASSO) {
        const auto& p = rotta_[static_cast<std::size_t>(i)];
        const bool prossimo = i == prossimo_;
        if (prossimo) t.cornice(x0 - 3, y - 3, x1 - x0 + 7, 12, c(timbro));
        if (i < prossimo_) t.linea(x0, y + 3, x0 + 2, y + 5, c(inchiostro)), t.linea(x0 + 2, y + 5, x0 + 6, y - 1, c(inchiostro));   // passato: la spunta
        std::string nome = p.nome;
        while (b7_.misura(nome) > x_prua - xn - 26 && !nome.empty()) {
            nome.pop_back();
            while (!nome.empty() && (static_cast<unsigned char>(nome.back()) & 0xC0) == 0x80) nome.pop_back();
        }
        const int colore = prossimo ? timbro : inchiostro;
        scrivi_in(t, b7_, r, xn, y, nome, colore);
        if (i > 0) {
            const auto& q = rotta_[static_cast<std::size_t>(i - 1)];
            const double prua = std::fmod(std::atan2(p.x - q.x, p.y - q.y) / G + 360.0, 360.0);
            std::string g = numero(prua, 0);
            while (g.size() < 3) g = "0" + g;
            scrivi_in(t, b7_, r, x_prua, y, g + "°", colore, Allinea::destra);
            scrivi_in(t, b7_, r, x_km, y, numero(std::hypot(p.x - q.x, p.y - q.y) / 1000.0, 1), colore, Allinea::destra);
        }
        scrivi_in(t, b7_, r, x_ora, y, orologio(p.tempo_s), colore, Allinea::destra);
    }
    if (n > 1) {
        t.linea_orizzontale(x0, x1, y - 2, c(inchiostro));
        scrivi_in(t, b7_, r, xn, y + 2, "IN TUTTO", inchiostro);
        scrivi_in(t, b7_, r, x_km, y + 2, numero(totale / 1000.0, 1), inchiostro, Allinea::destra);
    }
    // il profilo, in fondo al foglio: alto quanto lascia l'elenco
    const int alto_g = std::clamp(fondo(r) - 26 - (y + 44), 112, 220);
    const Rettangolo g{x0 + 26, fondo(r) - 26 - alto_g, x1 - x0 - 26, alto_g};
    const bool rotta = n > 1 && totale > 1000.0;
    const double lungo = rotta ? totale : 60000.0;
    scrivi_in(t, b10_, r, x0, g.y - 20, rotta ? "PROFILO DEL TERRENO" : "PROFILO DAVANTI AL MUSO", timbro);
    std::vector<double> quote(static_cast<std::size_t>(g.w));
    double massima = 100.0;
    for (int k = 0, i = 1; k < g.w; ++k) {
        const double d = lungo * k / (g.w - 1);
        double x, yy;
        if (rotta) {
            while (i < n - 1 && fino[static_cast<std::size_t>(i)] < d) ++i;
            const auto &p = rotta_[static_cast<std::size_t>(i - 1)], &q = rotta_[static_cast<std::size_t>(i)];
            const double tratto = fino[static_cast<std::size_t>(i)] - fino[static_cast<std::size_t>(i - 1)], u = tratto > 1.0 ? std::clamp((d - fino[static_cast<std::size_t>(i - 1)]) / tratto, 0.0, 1.0) : 0.0;
            x = p.x + (q.x - p.x) * u, yy = p.y + (q.y - p.y) * u;
        } else {
            x = a.x + std::sin(a.prua * G) * d, yy = a.y + std::cos(a.prua * G) * d;
        }
        x = std::clamp(x, terreno_.ovest(), terreno_.est()), yy = std::clamp(yy, terreno_.sud(), terreno_.nord());
        quote[static_cast<std::size_t>(k)] = terreno_.quota(x, yy);
        massima = std::max(massima, quote[static_cast<std::size_t>(k)]);
    }
    // la scala prende il terreno più alto e l'aereo, se vola basso; in alto l'aereo sta sul bordo
    const double cima = std::ceil(std::max(massima, std::min(a.z, massima * 2.0)) * 1.1 / 200.0) * 200.0, passo = cima > 1600.0 ? 500.0 : cima > 800.0 ? 400.0 : 200.0;
    const auto y_di = [&](double q) { return fondo(g) - 1 - arr(std::clamp(q / cima, 0.0, 1.0) * (g.h - 1)); };
    for (double q = 0.0; q <= cima; q += passo) {
        for (int x = g.x; x < destra(g); x += 4) t.pixel(x, y_di(q), c(inchiostro));
        scrivi_in(t, b7_, r, g.x - 5, std::min(y_di(q) - 3, fondo(g) - 7), numero(q, 0), inchiostro, Allinea::destra);
    }
    for (int k = 0; k < g.w; ++k) {
        const int alto = y_di(quote[static_cast<std::size_t>(k)]);
        for (int yy = alto; yy < fondo(g); ++yy) {
            const int fondo_giu = yy - alto;
            t.pixel(g.x + k, yy, c(fondo_giu == 0 ? inchiostro : carta + (BAYER4[yy & 3][(g.x + k) & 3] < (fondo_giu < 5 ? 11 : 6) ? 3 : 2)));
        }
    }
    t.linea_verticale(g.x - 1, g.y, fondo(g), c(inchiostro));
    t.linea_orizzontale(g.x - 1, destra(g) - 1, fondo(g), c(inchiostro));
    if (rotta)
        for (int i = prima; i < prima + visibili; ++i) {
            const int x = g.x + arr(fino[static_cast<std::size_t>(i)] / lungo * (g.w - 1));
            for (int yy = g.y; yy < fondo(g); yy += 3) t.pixel(x, yy, c(timbro));
        }
    // l'aereo: sul tratto più vicino della rotta, alla sua quota
    double dove = 0.0;
    if (rotta) {
        double meglio = 1e18;
        for (int i = 1; i < n; ++i) {
            const auto &p = rotta_[static_cast<std::size_t>(i - 1)], &q = rotta_[static_cast<std::size_t>(i)];
            const double dx = q.x - p.x, dy = q.y - p.y, l2 = std::max(dx * dx + dy * dy, 1.0), u = std::clamp(((a.x - p.x) * dx + (a.y - p.y) * dy) / l2, 0.0, 1.0);
            if (const double d = std::hypot(p.x + dx * u - a.x, p.y + dy * u - a.y); d < meglio) meglio = d, dove = fino[static_cast<std::size_t>(i - 1)] + u * std::sqrt(l2);
        }
    }
    const int xa = std::clamp(g.x + arr(dove / lungo * (g.w - 1)), g.x + 3, destra(g) - 4), ya = y_di(a.z);
    t.linea_verticale(xa, ya, fondo(g) - 1, c(timbro));
    t.rettangolo_pieno(xa - 3, ya - 1, 7, 3, c(timbro));
    t.rettangolo_pieno(xa - 1, ya - 3, 3, 7, c(timbro));
    scrivi_in(t, b7_, r, g.x, fondo(g) + 5, rotta ? "KM 0" : "0", inchiostro);
    scrivi_in(t, b7_, r, destra(g), fondo(g) + 5, numero(lungo / 1000.0, 0) + " KM", inchiostro, Allinea::destra);
    scrivi_in(t, b7_, r, mezzo_x(g), fondo(g) + 5, "QUOTE IN METRI", inchiostro, Allinea::centro);
}

}  // namespace prizrak
