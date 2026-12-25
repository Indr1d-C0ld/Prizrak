// Il briefing (1.12.0, nodo 114): l'ordine battuto a macchina a sinistra, con gli appunti a matita su un foglietto suo; la carta di lavoro grande; sotto
// la foto di ricognizione, il profilo della rotta coi radar noti, la striscia del comando, il cartoncino coi segni e i comandi. I comandi del tavolo e la
// carta (disegna_carta) stanno in scena_missione.cpp

#include <algorithm>
#include <cmath>
#include <numbers>
#include <sstream>
#include <string>
#include <vector>

#include "fogli.hpp"
#include "luoghi.hpp"
#include "nucleo/radar.hpp"
#include "nucleo/terreno.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "testo.hpp"

namespace prizrak {

using fogli::maiuscole;
using fogli::tinta8;

namespace {
constexpr double G_BR = std::numbers::pi / 180.0;

std::string tre_cifre(double prua) {
    std::string g = numero(std::fmod(prua + 360.0, 360.0), 0);
    if (g == "360") g = "0";
    while (g.size() < 3) g = "0" + g;
    return g + "°";
}
}  // namespace

// I radar che la carta segna, dove li segna: gli HPI delle batterie (uno per batteria) e i TPS-43E, le esche che il comando crede batterie. Quel che ha la
// croce di «fuori uso» non guarda più. I filtri della carta non contano: nascondono un segno, non quel che si sa
std::vector<RadarNoto> ScenaMissione::radar_noti() const {
    std::vector<RadarNoto> o;
    const DifesaAerea* d = volo_->difesa();
    if (!d) return o;
    const Terreno& ter = volo_->terreno();
    const auto& croci = volo_->punti_fuori_uso(false);
    const auto fuori = [&](double x, double y) { return std::any_of(croci.begin(), croci.end(), [&](const auto& q) { return std::hypot(q[0] - x, q[1] - y) < 30.0; }); };
    const FascicoloBersaglio& fb = volo_->fascicolo_bersaglio();
    const DatiRadar* illuminatore = nullptr;
    int hawk = -1;
    for (const auto& e : d->elementi()) {
        if (e.radar < 0 || (e.ruolo != "hpi" && e.ruolo != "tps43e")) continue;
        const Radar& rd = *d->radar()[static_cast<std::size_t>(e.radar)];
        if (e.ruolo == "hpi") {
            illuminatore = &rd.dati();
            if (e.batteria == hawk) continue;
        }
        if (fuori(d->istanze()[e.istanza].x, d->istanze()[e.istanza].y)) continue;   // di una batteria vale il primo HPI ancora in piedi
        if (e.ruolo == "hpi") hawk = e.batteria;
        auto sc = volo_->scarto_noto(e.posto, e.batteria);
        if (e.batteria >= 0 && e.posto == dm_.posto && difese_dal_fascicolo() && fb.classe.fisso.c_e) sc = {fb.x - fb.rx, fb.y - fb.ry};
        const double x = rd.x() - sc[0], y = rd.y() - sc[1];
        o.push_back({x, y, ter.quota(x, y) + rd.dati().h_antenna, rd.dati().el_min, rd.dati().el_max, rd.dati().portata_strumentale_km * 1000.0, e.ruolo == "hpi" ? "I-HAWK" : "TPS-43E"});
    }
    if (illuminatore && !volo_->avversario().crisi)
        for (const auto& e : volo_->avversario().esche)
            if (e.nota) o.push_back({e.x, e.y, ter.quota(e.x, e.y) + illuminatore->h_antenna, illuminatore->el_min, illuminatore->el_max, illuminatore->portata_strumentale_km * 1000.0, "I-HAWK"});
    return o;
}

const ProfiloRotta& ScenaMissione::profilo_rotta() {
    std::vector<std::array<double, 2>> strada;
    std::array<double, 2> da{};
    volo_->terreno().metri(dm_.partenza[0], dm_.partenza[1], da[0], da[1]);
    strada.push_back(da);
    for (const auto& p : volo_->rotta()) strada.push_back({p.x, p.y});
    // mentre un punto si trascina resta il profilo di prima: si rifà quando il punto è posato
    if (volo_->trascina_in_corso() && !profilo_.campioni.empty()) return profilo_;
    const auto noti = radar_noti();
    if (!profilo_.uguale(strada, noti)) profilo_ = calcola_profilo(volo_->terreno(), strada, noti);
    return profilo_;
}

std::vector<std::string> ScenaMissione::righe_appunti() const {
    std::vector<std::string> r;
    // 0.88: il canale del comando, l'evento del giorno e la copertura: chi ha battuto l'ordine non li sapeva
    if (eventi_accesi())
        for (std::size_t i = 0; i < righe_evento_.size() && i < 5; ++i) r.push_back(righe_evento_[i]);
    // 0.92 (regola qualita_092; docs/10 §3.9): chi si ha davanti stanotte. Non in addestramento
    if (qualita_accesa() && conflitto_acceso()) r.push_back("AVVERSARIO: " + maiuscole(nome_qualita(dm_.avversario)) + ".");
    // 0.97 (regola avversario_097; concept 05 §5.1–§5.3): di quando è ciò che il comando sa delle difese
    if (volo_->avversario().attivo)
        for (const std::string& q : righe_difese()) r.push_back(q);
    return r;
}

void ScenaMissione::disegna_ordine(Tela& t) {
    const Rettangolo& fo = FOGLIO_ORDINE;
    const int ox = fo.x, oy = fo.y, ol = fo.w, oa = fo.h;
    const bool r85 = conflitto_acceso();
    // l'altro foglio dell'ordine, sotto: se ne vede il bordo
    if (r85) fogli::foglio(t, {fo.x + 3, fo.y + 3, fo.w, fo.h}, 11.0, fogli::Carta::macchina, 4);
    fogli::foglio(t, fo, 12.6, fogli::Carta::macchina, foglio_regole_ ? 8 : 7);
    fogli::piega_orizzontale(t, fo, oy + oa / 2);
    fogli::timbro(t, stampino_, ox + ol - 12, oy + 12, dm_.timbro);
    b10_.disegna(t, ox + ol - 14, oy + 46, dm_.esemplare, tinta::PENNA + 1, Allinea::destra);
    if (r85) b7_.disegna(t, ox + 12, oy + 10, foglio_regole_ ? "FOGLIO 2 DI 2" : "FOGLIO 1 DI 2", tinta::S_NERO), b7_.disegna(t, ox + 12, oy + 21, foglio_regole_ ? "CLIC: L'ORDINE" : "CLIC: LE REGOLE", tinta::MATITA_ROSSA);
    // Col tempo del teatro la riga del meteo la scrive la previsione; con quello fissato dall'ordine resta com'è
    // 0.85: l'ordine com'è battuto a questo gradino (titolo, punto «Situazione», punto «Regole»); sul foglio 2 le regole di quella notte
    const Gradino gradino = gradino_del_volo();
    // 0.86: se il foglio dichiara la zona delle operazioni, la voce «Oltre il confine» la dice
    // 0.93 (regola zona_093): e dice che è segnata sulla carta, e che cosa vale dentro e fuori
    const std::string zona = !voto_acceso() ? std::string{} : zona_sulla_carta() ? dm_.conflitto.zona_testo + " " + TESTO_ZONA_CARTA : dm_.conflitto.zona_testo;
    std::vector<std::string> righe = r85 ? dm_.righe_al_gradino(gradino) : dm_.righe;
    if (r85 && foglio_regole_) {
        righe = {"Allegato all'ordine № " + std::to_string(dm_.ordine), "REGOLE PER QUESTA NOTTE", std::string("Situazione: ") + nome_gradino(gradino) + ".", ""};
        for (const std::string& r : righe_regole(gradino, zona)) righe.push_back(r);
    } else if (dm_.regime.empty())
        for (std::size_t i = 0; i < righe.size(); ++i)
            if (righe[i].find(". Meteo") != std::string::npos) {
                const std::string testa = righe[i].substr(0, righe[i].find(". Meteo") + 2);
                std::size_t fine = i + 1;
                while (fine < righe.size() && righe[fine].rfind("   ", 0) == 0) ++fine;
                righe.erase(righe.begin() + static_cast<std::ptrdiff_t>(i), righe.begin() + static_cast<std::ptrdiff_t>(fine));
                // a capo come il resto dell'ordine, entro 33 caratteri
                std::vector<std::string> nuove;
                std::string riga = testa + "Meteo previsto:";
                std::istringstream parole(volo_->testo_meteo());
                for (std::string p; parole >> p;) {
                    if (riga.size() + 1 + p.size() > 33) {
                        nuove.push_back(riga);
                        riga = "  ";
                    }
                    riga += " " + p;
                }
                nuove.push_back(riga);
                righe.insert(righe.begin() + static_cast<std::ptrdiff_t>(i), nuove.begin(), nuove.end());
                break;
            }
    // 0.94 (regola civili_094; T5): sul foglio delle regole, sotto, il traffico civile previsto a matita. Le sue righe stanno nello spazio
    std::vector<std::string> matita;
    if (r85 && foglio_regole_ && civili_accesi())
        for (const std::string& riga : righe_traffico_previsto())
            for (const std::string& q : fogli::a_capo_punti(b7_, riga, ol - 24, 2)) matita.push_back(q);
    const int spazio_matita = matita.empty() ? 0 : 6 + 9 * static_cast<int>(matita.size());
    int y = oy + 62;
    // se le righe sono tante si stringe l'interlinea: la firma resta sopra il protocollo
    const int firma = r85 && foglio_regole_ ? 0 : 14;
    const auto passo = [&] { return (oy + oa - 28 - firma - spazio_matita - y) / std::max(static_cast<int>(righe.size()), 1); };
    // le regole più lunghe, con la zona e il traffico previsto: righe di 36 battute, senza righe vuote, e si comincia più in alto, accanto al numero dell'esemplare
    if (r85 && foglio_regole_ && passo() < 12) {
        righe.resize(3);
        for (const std::string& r : righe_regole(gradino, zona, 36)) righe.push_back(r);
        std::erase(righe, std::string{});
        y = oy + 52;
    }
    const int passo_riga = std::clamp(passo(), 12, 16);
    for (std::size_t i = 0; i < righe.size(); ++i, y += passo_riga) scrivi(t, ox + 12, y, righe[i], 100 + i);
    if (!matita.empty()) {
        int ym = std::min(y, oy + oa - 28 - spazio_matita) + 2;
        for (const std::string& m : matita) b7_.disegna(t, ox + 12, ym, m, tinta::MATITA_ROSSA), ym += 9;
    }
    // firma a penna e protocollo; l'allegato delle regole non è firmato
    if (firma)
        for (int i = 0; i < 34; ++i) {
            const int fx = ox + 148 + i * 3, fy = std::min(y + 4, oy + oa - 30);
            const auto onda = [&](int k) { return static_cast<int>(5 * std::sin(k * 1.3) + 2 * std::sin(k * 3.1)) * (k < 26 ? 1 : 0); };
            t.linea(fx, fy + onda(i), fx + 3, fy + onda(i + 1), tinta::PENNA);
        }
    scrivi(t, ox + 12, oy + oa - 20, dm_.protocollo, 900);
}

void ScenaMissione::disegna_appunti(Tela& t) {
    const Rettangolo& fo = briefing::APPUNTI;
    fogli::foglio(t, fo, 14.0, fogli::Carta::quadretti, 9);
    // la costa del blocco: la carta strappata, coi punti della spirale
    for (int x = fo.x + 6; x < destra(fo) - 6; x += 8) t.rettangolo_pieno(x, fo.y + 1, 4, 3, tinta8(tinta::LEGNO + 3)), t.linea_orizzontale(x, x + 3, fo.y + 4, tinta8(tinta::FOGLIO + 15));
    const std::vector<std::string> righe = righe_appunti();
    const int largo = fo.w - 20;
    // due righe corte stanno sulla stessa, se se no non c'entrano
    std::vector<std::string> pagina;
    constexpr int RIGHE = 7;
    int in_piu = static_cast<int>(righe.size()) - RIGHE;
    for (const std::string& r : righe) {
        if (in_piu > 0 && !pagina.empty() && b7_.misura(pagina.back() + "  " + r) <= largo) pagina.back() += "  " + r, --in_piu;
        else for (const std::string& q : fogli::a_capo_punti(b7_, r, largo, 2)) pagina.push_back(q);
    }
    if (pagina.empty()) {
        b7_.disegna(t, fo.x + 10, fo.y + 10, dm_.esercizio.attivo() ? "ESERCIZIO: NESSUN AVVERSARIO." : "NIENTE DA AGGIUNGERE ALL'ORDINE.", tinta::GRAFITE);
        return;
    }
    const int passo = pagina.size() > 6 ? 9 : 10;
    int y = fo.y + 9;
    for (std::size_t i = 0; i < pagina.size() && i < RIGHE; ++i, y += passo) b7_.disegna(t, fo.x + 10, y, pagina[i], tinta::MATITA_ROSSA);
}

// Accanto al teatro intero: i punti del piano con prua, distanza e ora, e la luce di quelle ore
void ScenaMissione::disegna_piano(Tela& t, const Rettangolo& r) {
    if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
    for (int y = r.y; y < fondo(r); ++y)
        for (int x = r.x; x < destra(r); ++x) t.pixel(x, y, fogli::sfuma(x, y, tinta::FOGLIO, 14.3 - 0.6 * (y - r.y) / r.h, 12, 15));
    t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, tinta::S_NERO);
    const int x0 = r.x + 10, x1 = destra(r) - 10;
    b10_.disegna(t, x0, r.y + 7, "PIANO DI VOLO", tinta::S_NERO);
    b7_.disegna(t, x1, r.y + 9, volo_->rotta().empty() ? "" : "R: DA CAPO", tinta::GRAFITE, Allinea::destra);
    const int xn = x0 + 4, x_prua = x0 + 140, x_km = x0 + 188, x_ora = x1 - 2;
    t.linea_orizzontale(x0, x1, r.y + 22, tinta::S_NERO);
    b7_.disegna(t, xn, r.y + 26, "PUNTO", tinta::MATITA_ROSSA), b7_.disegna(t, x_prua, r.y + 26, "PRUA", tinta::MATITA_ROSSA, Allinea::destra);
    b7_.disegna(t, x_km, r.y + 26, "KM", tinta::MATITA_ROSSA, Allinea::destra), b7_.disegna(t, x_ora, r.y + 26, "ORA", tinta::MATITA_ROSSA, Allinea::destra);
    t.linea_orizzontale(x0, x1, r.y + 37, tinta::S_NERO);
    const auto& rotta = volo_->rotta();
    constexpr int PASSO = 14, RIGHE = 14;
    const int n = static_cast<int>(rotta.size()), viste = std::min(n, RIGHE), scelto = volo_->punto_scelto();
    const int prima = std::clamp((scelto >= 0 ? scelto : 0) - RIGHE / 2, 0, n - viste);
    std::array<double, 2> da{};
    volo_->terreno().metri(dm_.partenza[0], dm_.partenza[1], da[0], da[1]);
    int y = r.y + 42;
    const auto riga = [&](int k, const std::string& nome, const std::string& prua, const std::string& km, const std::string& ora) {
        if (k >= 0 && k == scelto) {
            t.rettangolo_pieno(x0, y - 3, x1 - x0, 13, tinta8(tinta::FOGLIO + 15));
            t.cornice(x0, y - 3, x1 - x0, 13, tinta::MATITA_ROSSA);
        }
        b7_.disegna(t, xn, y, fogli::entro(b7_, nome, x_prua - xn - 28), tinta::S_NERO);
        b7_.disegna(t, x_prua, y, prua, tinta::S_NERO, Allinea::destra), b7_.disegna(t, x_km, y, km, tinta::S_NERO, Allinea::destra), b7_.disegna(t, x_ora, y, ora, tinta::S_NERO, Allinea::destra);
        for (int x = x0; x < x1; x += 2) t.pixel(x, y + 10, tinta8(tinta::FOGLIO + 9));
        y += PASSO;
    };
    riga(-1, da_base_ ? "SOSNA, DECOLLO" : "GIÀ IN VOLO", "", "", dm_.orologio(0.0));
    double totale = 0.0;
    for (int i = 0; i < n; ++i) {
        const auto& p = rotta[static_cast<std::size_t>(i)];
        const double qx = i ? rotta[static_cast<std::size_t>(i - 1)].x : da[0], qy = i ? rotta[static_cast<std::size_t>(i - 1)].y : da[1], l = std::hypot(p.x - qx, p.y - qy);
        totale += l;
        if (i >= prima && i < prima + viste) riga(i, p.nome, l < 1.0 ? "" : tre_cifre(std::atan2(p.x - qx, p.y - qy) / G_BR), numero(l / 1000.0, 1), dm_.orologio(p.tempo_s));
    }
    t.linea_orizzontale(x0, x1, y - 3, tinta::S_NERO);
    b7_.disegna(t, xn, y + 1, viste < n ? "IN TUTTO, " + std::to_string(n) + " PUNTI" : "IN TUTTO", tinta::S_NERO);
    b7_.disegna(t, x_km, y + 1, numero(totale / 1000.0, 1), tinta::S_NERO, Allinea::destra);
    // la luce di quel giorno, in fondo
    const int giorno = giorno_volo_;
    const double ora = dm_.ora[0] + dm_.ora[1] / 60.0;
    disegna_fascia_luce(t, {x0, fondo(r) - 46, x1 - x0, 30}, giorno, ora);
    b7_.disegna(t, x0, fondo(r) - 60, "LUCE AL DECOLLO", tinta::MATITA_ROSSA);
    b7_.disegna(t, x1, fondo(r) - 60, luce_in_parole(giorno, ora), tinta::S_NERO, Allinea::destra);
}

void ScenaMissione::disegna_foto_briefing(Tela& t) {
    const Rettangolo& fo = FOTO_PICCOLA;
    fogli::foglio(t, fo, 15.0, fogli::Carta::liscia, 12);
    for (int y = 0; y < foto_h_; ++y) std::copy_n(foto_.begin() + static_cast<std::ptrdiff_t>(y) * foto_w_, foto_w_, t.riga(fo.y + 5 + y) + fo.x + 5);
    t.cornice(fo.x + 4, fo.y + 4, foto_w_ + 2, foto_h_ + 2, tinta::S_NERO);
    int y = fo.y + foto_h_ + 10;
    const auto righe = fogli::a_capo_punti(b7_, dm_.foto, fo.w - 12);
    for (std::size_t i = 0; i < righe.size() && i < 2; ++i, y += 9) b7_.disegna(t, fo.x + 6, y, righe[i], tinta::S_NERO);
    b7_.disegna(t, fo.x + 6, fondo(fo) - 11, "CLIC: INGRANDISCE", tinta::MATITA_ROSSA);
    fogli::graffetta(t, fo.x + 16, fo.y - 8);
}

void ScenaMissione::disegna_profilo(Tela& t) {
    const Rettangolo& fo = briefing::PROFILO;
    fogli::foglio(t, fo, 13.6, fogli::Carta::millimetrata, 14);
    const ProfiloRotta& p = profilo_rotta();
    const int x0 = fo.x + 12;
    b10_.disegna(t, x0 - 4, fo.y + 4, "PROFILO DELLA ROTTA", tinta::S_NERO);
    if (p.campioni.empty()) {
        b7_.disegna(t, x0, fo.y + 40, "NESSUNA ROTTA DA MOSTRARE", tinta::GRAFITE);
        return;
    }
    b7_.disegna(t, destra(fo) - 8, fo.y + 6, numero(p.lungo / 1000.0, 0) + " KM", tinta::S_NERO, Allinea::destra);
    const Rettangolo g{x0, fo.y + 18, ProfiloRotta::CAMPIONI, 62};
    double alto = 0.0, basso = 1e9;
    for (const auto& c : p.campioni) alto = std::max(alto, c.suolo), basso = std::min(basso, c.suolo);
    basso = std::max(std::floor(basso / 100.0) * 100.0, 0.0);
    const double cima = std::max(alto + 700.0, basso + 1400.0);   // sopra i monti resta il posto per le quote dei radar
    const auto riga = [&](double q) { return fondo(g) - 1 - static_cast<int>(std::lround(std::clamp((q - basso) / (cima - basso), 0.0, 1.0) * (g.h - 1))); };
    t.imposta_ritaglio(g);
    for (int k = 0; k < g.w; ++k) {
        const auto& c = p.campioni[static_cast<std::size_t>(k)];
        const int x = g.x + k, ys = riga(c.suolo), yn = c.nascosta > cima ? g.y - 1 : riga(c.nascosta);
        // sopra la quota i radar noti sono in linea di vista: matita blu a retino, il bordo pieno
        for (int y = g.y; y <= yn && y < ys; ++y)
            if (BAYER4[y & 3][x & 3] < 4) t.pixel(x, y, tinta8(tinta::MATITA_BLU + 2));
        // il terreno, più scuro in basso, col filo in luce
        for (int y = ys; y < fondo(g); ++y) t.pixel(x, y, fogli::sfuma(x, y, tinta::LEGNO, 13.5 - 5.0 * (y - ys) / std::max(fondo(g) - ys, 8), 6, 14));
        t.pixel(x, ys, tinta8(tinta::LEGNO + 4));
    }
    for (int k = 1; k < g.w; ++k) {
        const auto &a = p.campioni[static_cast<std::size_t>(k - 1)], &b = p.campioni[static_cast<std::size_t>(k)];
        const int x = g.x + k;
        if (a.nascosta <= cima && b.nascosta <= cima) t.linea(x - 1, std::min(riga(a.nascosta), riga(a.suolo) - 1), x, std::min(riga(b.nascosta), riga(b.suolo) - 1), tinta::MATITA_BLU);
        // la riga a 200 m sul terreno: rossa dove lì si è in linea di vista
        const int ya = riga(a.suolo + ProfiloRotta::ALTEZZA_M), yb = riga(b.suolo + ProfiloRotta::ALTEZZA_M);
        if (b.visto) t.linea(x - 1, ya, x, yb, tinta::MATITA_ROSSA), t.linea(x - 1, ya + 1, x, yb + 1, tinta::MATITA_ROSSA + 1);
        else if (k % 4 < 2) t.linea(x - 1, ya, x, yb, tinta::S_NERO);
    }
    t.togli_ritaglio();
    t.linea_verticale(g.x - 1, g.y, fondo(g), tinta::S_NERO), t.linea_orizzontale(g.x - 1, destra(g), fondo(g), tinta::S_NERO);
    // le quote ogni 500 m
    for (double q = std::ceil((basso + 1.0) / 500.0) * 500.0; q < cima - 60.0; q += 500.0) t.linea_orizzontale(g.x - 4, g.x - 1, riga(q), tinta::S_NERO);
    b7_.disegna(t, g.x + 2, g.y + 1, numero(cima, 0) + " M", tinta::GRAFITE);
    // i punti della rotta: il filo e il nome, finché c'è posto
    int fine = g.x - 6;
    for (std::size_t i = 0; i < p.punti_s.size(); ++i) {
        const int x = g.x + static_cast<int>(std::lround(p.punti_s[i] / p.lungo * (g.w - 1)));
        const std::string nome = i == 0 ? (da_base_ ? "SOSNA" : "") : volo_->rotta()[i - 1].nome;
        const bool b = nome == "B";
        for (int y = g.y + 8; y < fondo(g); y += b ? 1 : 3) t.pixel(x, y, b ? tinta::MATITA_ROSSA : tinta8(tinta::GRAFITE));
        const int w = b7_.misura(nome), xs = std::clamp(x - w / 2, g.x, destra(g) - w);
        if (xs <= fine + 2 || nome.empty()) continue;
        b7_.disegna(t, xs, fondo(g) + 2, nome, b ? tinta::MATITA_ROSSA : tinta::S_NERO);
        fine = xs + w;
    }
    // che cosa dice, e quanto è vecchio
    const auto& avv = volo_->avversario();
    const auto foto = difese_dal_fascicolo() ? foto_del_fascicolo() : std::nullopt;
    const std::string quando = avv.attivo ? " AL " + data_teatro(foto ? foto->t : avv.info_t) : std::string();
    int y = fondo(g) + 11;
    if (p.radar.empty()) {
        b7_.disegna(t, x0 - 4, y, "NESSUN RADAR NOTO: SOLO IL TERRENO", tinta::S_NERO);
        b7_.disegna(t, x0 - 4, y + 9, "A TRATTI: 200 M SUL TERRENO", tinta::GRAFITE);
        return;
    }
    b7_.disegna(t, x0 - 4, y, "BLU: IN VISTA DEI RADAR NOTI" + quando + (avv.crisi ? ", MOBILI" : ""), tinta::MATITA_BLU);
    b7_.disegna(t, x0 - 4, y + 9, "A 200 M: " + numero(p.visto_m / 1000.0, 0) + " KM IN VISTA, IN ROSSO", p.visto_m > 0.0 ? tinta::MATITA_ROSSA : tinta::S_NERO);
}

void ScenaMissione::disegna_comando(Tela& t) {
    // le novità dal comando: un pezzo di telescrivente, coi fori del trascinamento ai lati
    const Rettangolo& fo = briefing::COMANDO;
    fogli::foglio(t, fo, 14.6, fogli::Carta::liscia, 15);
    for (int y = fo.y + 3; y < fondo(fo) - 2; y += 6)
        for (const int x : {fo.x + 3, destra(fo) - 5}) t.rettangolo_pieno(x, y, 2, 2, tinta8(tinta::LEGNO + 3));
    const auto righe = volo_->dal_comando();
    if (righe.empty()) {
        b7_.disegna(t, fo.x + 10, fo.y + 4, "DAL COMANDO:", tinta::MATITA_ROSSA);
        b7_.disegna(t, fo.x + 10, fo.y + 14, "NESSUNA NOVITÀ, LA GUERRA È AL PRIMO GIORNO", tinta::S_NERO);
        return;
    }
    for (std::size_t i = 0; i < righe.size() && i < 3; ++i) b7_.disegna(t, fo.x + 10, fo.y + 3 + 9 * static_cast<int>(i), righe[i], tinta::S_NERO);
}

void ScenaMissione::disegna_cartoncino(Tela& t) {
    const Rettangolo& fo = briefing::CARTONCINO;
    fogli::foglio(t, fo, 12.2, fogli::Carta::cartoncino, 16);
    const int x = fo.x + 8, xt = fo.x + 30;
    int y = fo.y + 6;
    b7_.disegna(t, x, y, "I SEGNI DELLA CARTA", tinta::MATITA_ROSSA);
    y += 12;
    const auto voce = [&](const char* testo) { b7_.disegna(t, xt, y, testo, tinta::S_NERO), y += 11; };
    matita(t, x, y + 6, x + 6, y + 3, tinta::MATITA_ROSSA + 1, 3), cerchio(t, x + 11, y + 3, 4, tinta::MATITA_ROSSA);
    voce("ROTTA; LA B: BERSAGLIO");
    Luogo segno;
    segno.fazione = "nato", segno.tipo = Luogo::Tipo::sam, segno.segno = "sam";
    disegna_simbolo(t, segno, x + 8, y + 5, tinta::MATITA_BLU);
    voce("BATTERIA; L'ANELLO: 20 KM");
    segno.tipo = Luogo::Tipo::radar, segno.segno = "radar";
    disegna_simbolo(t, segno, x + 8, y + 5, tinta::MATITA_BLU);
    voce("RADAR DI SCOPERTA NOTO");
    for (int k = 0; k < 16; k += 5) t.linea_orizzontale(x + k, x + k + 1, y + 3, tinta::MATITA_BLU + 1);
    voce("CORRIDOIO; LUNGO: VIA SICURA");
    disegna_fuori_uso(t, x + 8, y + 3, tinta::S_NERO);
    voce("FUORI USO");
    y += 3;
    for (int k = x; k < destra(fo) - 8; k += 2) t.pixel(k, y - 3, tinta::GRAFITE);
    b7_.disegna(t, x, y, "I COMANDI", tinta::MATITA_ROSSA);
    y += 10;
    for (const char* r : {"TIRA UN PUNTO: LO SPOSTI", "CANC LO TOGLIE, R DA CAPO", "ROTELLA: ZOOM", "DESTRO: SPOSTI LA CARTA", "INVIO: DECOLLO   ESC: ESCE"}) b7_.disegna(t, x, y, r, tinta::S_NERO), y += 9;
}

void ScenaMissione::disegna_briefing(Tela& t) {
    // il fascicolo aperto copre il tavolo: sotto non serve disegnarlo
    if (fascicolo_b_ >= 0 && volo_->fascicolo_bersaglio().c_e) return disegna_fascicolo_briefing(t);
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    // la carta di lavoro, piegata sul tavolo
    const Rettangolo& fc = briefing::FOGLIO_CARTA;
    const Rettangolo rc = briefing::CARTA, area = vista_briefing_.area();
    fogli::foglio(t, fc, 13.4, fogli::Carta::liscia, 2);
    for (const int k : {1, 2, 3}) fogli::piega_verticale(t, fc, fc.x + k * fc.w / 4);
    disegna_carta(t, vista_briefing_, false);
    if (area.w < rc.w) disegna_piano(t, briefing::PIANO);
    b10_.disegna(t, rc.x, fc.y + 4, dm_.carta, tinta::S_NERO);
    b7_.disegna(t, rc.x + rc.w, fc.y + 6, "PER USO D'UFFICIO", tinta::S_NERO, Allinea::destra);
    const int yp = BOTTONE_LEGENDA.y + 3;
    b7_.disegna(t, rc.x + rc.w, yp, volo_->testo_cielo(), tinta::S_NERO, Allinea::destra);
    b7_.disegna(t, rc.x, yp, std::string("RETICOLO ") + (vista_briefing_.scala() > 400.0 ? "50" : "10") + " KM · CURVE " + std::to_string(static_cast<int>(curve_lavoro_m(vista_briefing_))) + " M · ×" + std::to_string(1 << vista_briefing_.livello()), tinta::S_NERO);
    fogli::bottone(t, b7_, BOTTONE_LEGENDA, "FILTRI");
    static constexpr std::array<const char*, 5> FORME{"MATITA: SPENTA", "MATITA: CROCE", "MATITA: CERCHIO", "MATITA: TRIANGOLO", "MATITA: TRATTO"};
    fogli::bottone(t, b7_, BOTTONE_MATITA, FORME[static_cast<std::size_t>(matita_)], matita_ > 0 ? tinta::T_ANNOTA : tinta::S_NERO, matita_ > 0);

    // i cartellini sul tavolo, sopra l'ordine: il carico (0.75) e, dalla 1.3.0 (regola fascicolo_107), il fascicolo del bersaglio
    fogli::bottone(t, b7_, BOTTONE_CARICO, "CARICO E INTERFACCIA: TASTO 0", tinta::MATITA_ROSSA);
    if (opzioni_.regole.fascicolo_107 && volo_->fascicolo_bersaglio().c_e) fogli::bottone(t, b7_, BOTTONE_FASCICOLO, "FASCICOLO DEL BERSAGLIO", tinta::MATITA_ROSSA);
    disegna_ordine(t);
    disegna_appunti(t);
    disegna_foto_briefing(t);
    disegna_profilo(t);
    disegna_comando(t);
    disegna_cartoncino(t);
    if (foto_grande_) {
        if (foto_g_.empty()) foto_gw_ = 600, foto_gh_ = 416, sviluppa_foto(foto_g_, foto_gw_, foto_gh_);
        const Rettangolo fo{336, 60, foto_gw_ + 8, foto_gh_ + 32};
        fogli::foglio(t, fo, 15.0, fogli::Carta::liscia, 13);
        for (int y = 0; y < foto_gh_; ++y) std::copy_n(foto_g_.begin() + static_cast<std::ptrdiff_t>(y) * foto_gw_, foto_gw_, t.riga(fo.y + 4 + y) + fo.x + 4);
        scrivi(t, fo.x + 8, fo.y + foto_gh_ + 12, dm_.foto, 950);
        b7_.disegna(t, destra(fo) - 8, fo.y + foto_gh_ + 14, "CLIC: CHIUDE", tinta::MATITA_ROSSA, Allinea::destra);
    }
    if (legenda_aperta_) disegna_legenda(t);
}

void ScenaMissione::disegna_legenda(Tela& t) {
    const Rettangolo f = FOGLIO_LEGENDA;
    fogli::foglio(t, f, 14.0, fogli::Carta::cartoncino, 17);
    b7_.disegna(t, f.x + 6, f.y + 4, "FILTRI · CLIC: ACCENDE E SPEGNE", tinta::S_NERO);
    b7_.disegna(t, f.x + f.w - 6, f.y + 4, "CHIUDI: QUI", tinta::MATITA_ROSSA, Allinea::destra);
    struct Voce {
        const char* testo;
        Luogo::Tipo tipo;
        const char* segno;
        int colore;
    };
    using T = Luogo::Tipo;
    const std::array<Voce, N_FILTRI> voci{{{"CITTÀ, PER GRANDEZZA", T::citta, "citta", tinta::S_NERO},
                                           {"AEROPORTI", T::aeroporto, "aeroporto", tinta::S_NERO},
                                           {"CENTRALI", T::centrale, "centrale", tinta::S_NERO},
                                           {"COMANDI E REPARTI", T::base, "div", tinta::MATITA_BLU},
                                           {"MISSILI A TERRA", T::base, "missili", tinta::MATITA_BLU},
                                           {"DEPOSITI E POLIGONI", T::base, "deposito", tinta::MATITA_BLU},
                                           {"RADAR E ASCOLTO", T::radar, "radar", tinta::MATITA_BLU},
                                           {"SAM", T::sam, "sam", tinta::MATITA_BLU},
                                           {"PORTATE DEI SAM", T::citta, "", tinta::MATITA_BLU + 1},
                                           {"NEMICO: BLU", T::citta, "", tinta::MATITA_BLU},
                                           {"NOSTRI: ROSSO", T::citta, "", tinta::MATITA_ROSSA},
                                           {"CIVILI: NERO", T::citta, "", tinta::S_NERO},
                                           {"NOMI E QUOTE", T::citta, "", tinta::S_NERO},
                                           {"CURVE E SFUMO", T::citta, "", tinta::T_CURVE_FORTI},
                                           {"STRADE E FERROVIE", T::citta, "", tinta::T_CITTA_SCURA},
                                           {"RETICOLO E GRADI", T::citta, "", tinta::FOGLIO + 5}}};
    for (int i = 0; i < N_FILTRI; ++i) {
        const Rettangolo q = riga_legenda(i);
        const Voce& v = voci[static_cast<std::size_t>(i)];
        t.cornice(q.x, q.y + 2, 7, 7, tinta::S_NERO);
        if (filtri_[i]) {
            t.linea(q.x + 1, q.y + 3, q.x + 5, q.y + 7, tinta::S_NERO);
            t.linea(q.x + 1, q.y + 7, q.x + 5, q.y + 3, tinta::S_NERO);
        }
        if (v.segno[0] != '\0') {
            Luogo l;
            l.tipo = v.tipo, l.segno = v.segno, l.rango = 1;
            disegna_simbolo(t, l, q.x + 15, q.y + 8, static_cast<std::uint8_t>(v.colore));
        } else {
            t.rettangolo_pieno(q.x + 11, q.y + 3, 10, 5, static_cast<std::uint8_t>(v.colore));
        }
        b7_.disegna(t, q.x + 27, q.y + 2, v.testo, tinta::S_NERO);
    }
    // i gradi dei reparti sulla bandierina, e l'eccezione del nero
    for (int k = f.x + 8; k < destra(f) - 8; k += 2) t.pixel(k, f.y + 100, tinta::GRAFITE);
    b7_.disegna(t, f.x + 8, f.y + 105, "I GRADI SULLA BANDIERINA", tinta::MATITA_ROSSA);
    int x = f.x + 8;
    for (const char* s : {"btg", "rgt", "brg", "div", "crp", "arm"}) {
        Luogo l;
        l.tipo = T::base, l.segno = s;
        disegna_simbolo(t, l, x + 2, f.y + 126, tinta::MATITA_ROSSA);
        std::string nome(s);
        for (auto& ch : nome) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        b7_.disegna(t, x + 14, f.y + 118, nome, tinta::S_NERO);
        x += 72;
    }
    b7_.disegna(t, f.x + 8, f.y + 134, "NOSTRI MISSILI E CONTRAEREA: NERO", tinta::S_NERO);
    disegna_fuori_uso(t, f.x + 304, f.y + 138, tinta::S_NERO);
    b7_.disegna(t, f.x + 314, f.y + 134, "FUORI USO", tinta::S_NERO);
}

}  // namespace prizrak
