// Il fascicolo del bersaglio sul tavolo del briefing e il rullo ID del debriefing (1.3.0, nodo 107, regola fascicolo_107; docs/05 §5, §5.4, §5.5,
// §12; dossier 40 §4.2, §6, R20; decisione C8). Il fascicolo lo prepara il volo (volo_fascicolo_bersaglio.cpp); qui la scena dice al volo che cosa
// preparare (la classe del bersaglio, il centro, l'arrivo), lo sfoglia nel briefing e, al debriefing, mette le dichiarazioni accanto alla verità.
// Da non confondere con la pagina FASCICOLO del debriefing (nodo 96), che dice i giorni dopo: questo è il materiale studiato prima.

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <map>
#include <numbers>
#include <string>
#include <utility>
#include <vector>

#include "fogli.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

constexpr double G_SF = std::numbers::pi / 180.0;

std::string maiuscole_sf(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c >= 'a' && c <= 'z') s[i] = static_cast<char>(c - 32);
        else if (c == 0xC3 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) >= 0xA0) s[i + 1] = static_cast<char>(static_cast<unsigned char>(s[i + 1]) - 0x20);
    }
    return s;
}

// la direzione d'uno spostamento, a otto punte
const char* verso_sf(double dx, double dy) {
    static constexpr const char* V[8] = {"NORD", "NORD-EST", "EST", "SUD-EST", "SUD", "SUD-OVEST", "OVEST", "NORD-OVEST"};
    double a = std::atan2(dx, dy) / G_SF;
    if (a < 0.0) a += 360.0;
    return V[static_cast<int>(std::lround(a / 45.0)) % 8];
}

std::string verso_minuscolo(std::string s) {
    for (char& c : s)
        if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + 32);
    return s;
}

std::string maiuscola_iniziale(std::string s) {
    if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = static_cast<char>(s[0] - 32);
    return s;
}

std::string km_sf(double m) { return m >= 1000.0 ? numero(m / 1000.0, 1) + " km" : numero(m, 0) + " m"; }

// a capo sulla larghezza del carattere, a parole intere
std::vector<std::string> a_capo_sf(const Carattere& f, const std::string& testo, int larghezza) {
    std::vector<std::string> out;
    std::string riga;
    std::size_t p = 0;
    while (p <= testo.size()) {
        const std::size_t q = std::min(testo.find(' ', p), testo.size());
        const std::string parola = testo.substr(p, q - p);
        const std::string prova = riga.empty() ? parola : riga + " " + parola;
        if (!riga.empty() && f.misura(prova) > larghezza) {
            out.push_back(riga);
            riga = parola;
        } else {
            riga = prova;
        }
        p = q + 1;
    }
    if (!riga.empty()) out.push_back(riga);
    return out;
}

// un'immagine del fascicolo in grigi (16) sulla rampa delle foto, larga `lato` punti (il punto più vicino; dalla 1.5.1 la foto fitta del satellite si riduce con la media)
void stampa_sf(Tela& t, const ImmagineFasc& im, int x0, int y0, int lato) {
    if (im.vuota()) return;
    const int alto = lato * im.h / im.w;
    for (int y = 0; y < alto; ++y)
        for (int x = 0; x < lato; ++x) t.pixel(x0 + x, y0 + y, static_cast<std::uint8_t>(tinta::FOTO + im.stampa(x, y, lato, alto)));
}

// i caratteri del tavolo non hanno il «§»: si scrive «par.»
std::string carta_sf(std::string s) {
    for (std::size_t k = s.find("§"); k != std::string::npos; k = s.find("§", k)) s.replace(k, std::string("§").size(), "par. ");
    for (std::size_t k = s.find("par.  "); k != std::string::npos; k = s.find("par.  ", k)) s.erase(k + 4, 1);
    return frazioni_decimali(s);   // 1.6.1: «2,5 t», dove prima usciva «21/2 t»
}

}  // namespace

int ScenaMissione::rulli_foto() const {
    if (!volo_->regole().rakurs_106) return 1;
    if (!volo_->regole().fascicolo_107) return RULLO_ID;
    return volo_->regole().tavolo_108 ? RULLI_FOTO : RULLO_VALORE;   // 1.4.0: il rullo VAL
}

void ScenaMissione::prepara_fascicolo() {
    // il bersaglio d'una missione d'attacco: il sito (le batterie, il radar, il centro), i velivoli a terra, la colonna, la voce del catalogo. Un
    // esercizio e un compito senza bombe non ne hanno
    if (!opzioni_.regole.fascicolo_107 || dm_.esercizio.attivo() || (compiti_accesi() && dm_.compiti.attivo())) {
        volo_->togli_fascicolo();
        return;
    }
    VoloProva::RichiestaFascicolo r;
    r.missione = nome_missione_;
    r.posto = dm_.posto;
    r.sortite = stato_.sortite;
    for (const auto& p : piano_) r.rotta.push_back({p.x, p.y});
    const VoloProva::Punto* b = nullptr;
    for (const auto& p : piano_)
        if (p.nome == "B") b = &p;
    if (!b) {
        volo_->togli_fascicolo();
        return;
    }
    r.x = b->x, r.y = b->y, r.arrivo_s = std::max(b->tempo_s, 0.0);
    if (!dm_.colonna.empty()) {
        r.classe = "colonna";
    } else if (dm_.velivoli > 0) {
        r.classe = "aeroporto_elicotteri";
        r.x = dm_.velivoli_x, r.y = dm_.velivoli_y;
    } else if (!dm_.luogo.empty()) {
        r.classe = "luogo";
        if (dm_.punto_raggio_m > 0.0) r.x = dm_.punto_x, r.y = dm_.punto_y;
    } else {
        // i ruoli primari dicono la classe; il centro è quello dei loro elementi, nel sito giusto
        const auto ha = [&](const char* ruolo) { return std::find(dm_.primari.begin(), dm_.primari.end(), ruolo) != dm_.primari.end(); };
        r.classe = ha("hpi") ? "batteria_ihawk" : ha("tps43e") ? "radar" : ha("mcc_antenne") || ha("mcc_bunker") ? "centro_mcc" : dm_.sito == "batteria_ihawk" ? "batteria_ihawk" : "";
        if (const DifesaAerea* d = volo_->difesa()) {
            double cx = 0.0, cy = 0.0;
            int n = 0;
            // 1.5.0: una ricognizione non ha primari: il centro è quello della batteria del sito, esche escluse
            const bool tutta = dm_.primari.empty() && dm_.ricognizione.attivo && dm_.sito == "batteria_ihawk";
            for (const auto& e : d->elementi())
                if (e.posto == dm_.posto && (tutta ? e.batteria >= 0 && !e.esca : std::find(dm_.primari.begin(), dm_.primari.end(), e.ruolo) != dm_.primari.end())) {
                    const Istanza& i = d->istanze()[e.istanza];
                    cx += i.x, cy += i.y, ++n;
                }
            if (n > 0) r.x = cx / n, r.y = cy / n;
        }
    }
    if (r.classe.empty()) {
        volo_->togli_fascicolo();
        return;
    }
    volo_->prepara_fascicolo(r);
}

void ScenaMissione::disegna_fascicolo_briefing(Tela& t) {
    const FascicoloBersaglio& f = volo_->fascicolo_bersaglio();
    if (!f.c_e) return;
    const Rettangolo& r = FOGLIO_FASCICOLO;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    // la cartella di cartoncino, e dentro il foglio della pagina; le cinque linguette stanno in basso
    fogli::foglio(t, r, 14.0, fogli::Carta::cartoncino, 90 + static_cast<std::uint64_t>(fascicolo_b_));
    static constexpr const char* TITOLI[PAGINE_FASCICOLO_B] = {"CARTA DEL BERSAGLIO", "FOTO, SCHIZZO, CRITERI E FONTI", "SCHEMA DEL BERSAGLIO", "SAGOME", "FONTI NEL TEMPO E LUCE"};
    a14_.disegna(t, r.x + 16, r.y + 8, "FASCICOLO DEL BERSAGLIO", tinta::PENNA + 1);
    b10_.disegna(t, r.x + 16, r.y + 29, maiuscole_sf(f.nome()), tinta::S_NERO);
    fogli::bottone(t, b7_, fascicolo::CHIUDI, "CHIUDI ×", tinta::MATITA_ROSSA);
    b7_.disegna(t, destra(r) - 90, r.y + 7, std::to_string(fascicolo_b_ + 1) + " DI 5", tinta::GRAFITE, Allinea::destra);
    b10_.disegna(t, destra(r) - 16, r.y + 29, TITOLI[fascicolo_b_], tinta::S_NERO, Allinea::destra);
    t.linea_orizzontale(r.x + 16, destra(r) - 17, r.y + 44, tinta::GRAFITE), t.linea_orizzontale(r.x + 16, destra(r) - 17, r.y + 46, tinta::GRAFITE + 1);
    b7_.disegna(t, destra(r) - 16, fondo(r) - 14, fascicolo_b_ == 1 && f.satellite.w > fascicolo::FOTO.w ? "DESTRO TENUTO: SCORRE LA FOTO · CLIC A DESTRA O A SINISTRA: PAGINA · INVIO: DECOLLO" : "CLIC A DESTRA: AVANTI · A SINISTRA: INDIETRO · FUORI: CHIUDE · INVIO: DECOLLO", tinta::GRAFITE, Allinea::destra);
    if (fascicolo_b_ >= 2) b7_.disegna(t, r.x + 16, fondo(r) - 14, "RICOSTRUZIONE: LA FORMA D'EPOCA NON SI È TROVATA", tinta::GRAFITE);
    const auto fonte = [&](const std::string& g) -> const FonteFasc* {
        for (const FonteFasc& q : f.fonti)
            if (q.genere == g) return &q;
        return nullptr;
    };
    const int y0 = r.y + 56, y1 = fondo(r) - 28, xd = destra(r) - 16;
    const auto colonna = [&](const Carattere& c, int x, int y, const std::string& testo, int larghezza, int colore = tinta::S_NERO) {
        const int passo = &c == &b7_ ? 11 : 13;
        for (const std::string& q : a_capo_sf(c, carta_sf(testo), larghezza)) {
            if (y + passo > y1 + 6) return y;
            c.disegna(t, x, y, q, fogli::tinta8(colore)), y += passo;
        }
        return y;
    };
    double lat = 0.0, lon = 0.0;
    volo_->terreno().gradi(f.fx, f.fy, lat, lon);
    const auto gp = [](double g) {
        const double a = std::abs(g);
        const int d = static_cast<int>(a);
        return std::to_string(d) + "°" + numero((a - d) * 60.0, 2) + "'";
    };
    const auto alle = [](double ora) {
        const int m = static_cast<int>(std::floor(std::fmod(ora, 24.0) * 60.0));
        return std::to_string(m / 60) + ":" + (m % 60 < 10 ? "0" : "") + std::to_string(m % 60);
    };
    const std::string arrivo = alle(f.arrivo_ora);
    // i criteri, coi loro quadratini: in volo si spuntano sulla pagina FASC
    const auto criteri = [&](int x, int y, int larghezza) {
        for (const auto& c : f.classe.criteri) {
            t.cornice(x, y + 1, 8, 8, tinta::S_NERO);
            y = colonna(b10_, x + 14, y, maiuscola_iniziale(c.testo) + ".", larghezza - 14) + 3;
        }
        return y;
    };
    const auto fonti = [&](int x, int y, int larghezza) {
        for (const FonteFasc& q : f.fonti) {
            const std::string chi = q.genere == "satellite" ? "SATELLITE" : q.genere == "carta" ? "CARTA" : q.genere == "agente" ? "AGENTE" : "ALTRO";
            const std::string che = q.genere == "satellite" ? "«Kobalt», " + numero(q.eta_giorni, 0) + " giorni fa, vede " + numero(q.qualita_m, 1) + " m"
                                    : q.genere == "carta"   ? "1:50 000, edizione " + std::to_string(q.anno)
                                    : q.genere == "agente"  ? numero(q.eta_giorni, 0) + " giorni fa, uno schizzo" + (q.nota.empty() ? std::string() : ": «" + q.nota + "»")
                                                            : q.nota;
            b7_.disegna(t, x, y + 2, chi, tinta::MATITA_ROSSA);
            y = colonna(b10_, x + 62, y, che + ".", larghezza - 62) + 3;
        }
        return y;
    };
    switch (fascicolo_b_) {
        case 0: {
            // la carta di lavoro attorno alle coordinate del fascicolo, con la croce e la freccia d'arrivo; il suo foglio è suo, non quello del briefing
            const Rettangolo& rc = fascicolo::CARTA;
            const Terreno& ter = volo_->terreno();
            VistaCarta v(ter.ovest(), ter.sud(), ter.est(), ter.nord(), rc);
            v.adatta(f.fx - 4000.0, f.fy - 4000.0, f.fx + 4000.0, f.fy + 4000.0);
            std::swap(foglio_, foglio_fascicolo_);
            disegna_carta(t, v, false);
            std::swap(foglio_, foglio_fascicolo_);
            if (spia_scritte) spia_scritte->posa(rc.x, rc.y, rc.w, rc.h);
            t.cornice(rc.x - 1, rc.y - 1, rc.w + 2, rc.h + 2, tinta::S_NERO);
            t.imposta_ritaglio(rc);
            int px, py;
            v.schermo(f.fx, f.fy, px, py);
            for (int k = -2; k <= 2; ++k) matita(t, px - 14, py + k * 0.3, px + 14, py + k * 0.3, tinta::MATITA_ROSSA, 31), matita(t, px + k * 0.3, py - 14, px + k * 0.3, py + 14, tinta::MATITA_ROSSA, 32);
            cerchio(t, px, py, 9, tinta::MATITA_ROSSA);
            // la direzione d'arrivo: dall'ultimo punto prima di B
            for (std::size_t i = 1; i < f.rotta.size(); ++i)
                if (std::hypot(f.rotta[i][0] - f.x, f.rotta[i][1] - f.y) < 300.0 || std::hypot(f.rotta[i][0] - f.fx, f.rotta[i][1] - f.fy) < 3000.0) {
                    const double dx = f.rotta[i][0] - f.rotta[i - 1][0], dy = f.rotta[i][1] - f.rotta[i - 1][1], l = std::max(std::hypot(dx, dy), 1.0);
                    const int ax = px - static_cast<int>(dx / l * 70.0), ay = py + static_cast<int>(dy / l * 70.0);
                    matita(t, ax, ay, px - dx / l * 16.0, py + dy / l * 16.0, tinta::MATITA_ROSSA, 33);
                    scrivi_chiaro(t, b7_, ax - b7_.misura("ARRIVO") / 2, ay - 12, "ARRIVO", tinta::MATITA_ROSSA);
                    break;
                }
            t.togli_ritaglio();
            const FonteFasc* c = fonte("carta");
            const int x = destra(rc) + 20, l = xd - x;
            fogli::sezione(t, b7_, x, y0, xd, "COORDINATE");
            a14_.disegna(t, x, y0 + 16, "N " + gp(lat), tinta::S_NERO), a14_.disegna(t, x, y0 + 36, "E " + gp(lon), tinta::S_NERO);
            int y = y0 + 70;
            fogli::sezione(t, b7_, x, y, xd, "LA CARTA");
            y = colonna(b10_, x, y + 15, "Carta topografica sovietica 1:50 000, foglio stampato nel " + std::to_string(c ? c->anno : 0) + ": gli edifici nuovi mancano.", l) + 6;
            y = colonna(b10_, x, y, "Il ritaglio è di " + numero(rc.w * v.scala() / 1000.0, 1) + " × " + numero(rc.h * v.scala() / 1000.0, 1) + " km, nord in alto.", l) + 14;
            fogli::sezione(t, b7_, x, y, xd, "L'ARRIVO");
            y = colonna(b10_, x, y + 15, "Previsto alle " + arrivo + ". La rotta del piano è a matita rossa.", l) + 14;
            fogli::sezione(t, b7_, x, y, xd, "COME SI USA");
            colonna(b10_, x, y + 15, "Il terreno cambia poco: è il riferimento più sicuro. Si va dal grande al piccolo: la valle, il bosco, la strada, poi il bersaglio.", l, tinta::GRAFITE);
            break;
        }
        case 1: {
            const FonteFasc* s = fonte("satellite");
            const FonteFasc* a = fonte("agente");
            const ImmagineFasc& im = f.satellite;
            const Rettangolo& q = fascicolo::FOTO;
            // un punto della foto è un punto dello schermo: di più non c'è, e non si ingrandisce. Se è più larga della finestra scorre
            const int w = std::min(q.w, im.w), h = std::min(q.h, im.h);
            const Rettangolo rf{q.x + (q.w - w) / 2, q.y + (q.h - h) / 2, w, h};
            foto_f_[0] = std::clamp(foto_f_[0], -(im.w - w) / 2, (im.w - w) / 2), foto_f_[1] = std::clamp(foto_f_[1], -(im.h - h) / 2, (im.h - h) / 2);
            const int ox = (im.w - w) / 2 + foto_f_[0], oy = (im.h - h) / 2 + foto_f_[1];
            t.rettangolo_pieno(rf.x + 3, rf.y + 3, rf.w + 4, rf.h + 4, fogli::tinta8(tinta::FOGLIO + 8));
            t.rettangolo_pieno(rf.x - 4, rf.y - 4, rf.w + 8, rf.h + 8, fogli::tinta8(tinta::FOGLIO + 15));   // il bordo bianco della stampa
            t.cornice(rf.x - 4, rf.y - 4, rf.w + 8, rf.h + 8, fogli::tinta8(tinta::FOGLIO + 9));
            if (!im.vuota())
                for (int y = 0; y < h; ++y)
                    for (int x = 0; x < w; ++x) t.pixel(rf.x + x, rf.y + y, fogli::tinta8(tinta::FOTO + std::min<int>(im.a(x + ox, y + oy), 15)));
            if (spia_scritte) spia_scritte->posa(rf.x, rf.y, rf.w, rf.h);
            const double lato = im.w * im.m_px;
            // dentro la foto: il nord, la scala; e la fotografia intera in piccolo, col riquadro, se non ci sta
            const auto bianca = [&](int x, int y, const std::string& testo, Allinea al = Allinea::sinistra) {
                for (const auto& [dx, dy] : std::array<std::array<int, 2>, 4>{{{1, 0}, {-1, 0}, {0, 1}, {0, -1}}}) b7_.disegna(t, x + dx, y + dy, testo, tinta::FOTO, al);
                b7_.disegna(t, x, y, testo, tinta::FOTO + 15, al);
            };
            const double passo_m = lato / im.w * w > 600.0 ? 200.0 : 50.0;
            const int lung = static_cast<int>(std::lround(passo_m / im.m_px));
            t.rettangolo_pieno(rf.x + 9, fondo(rf) - 13, lung + 2, 5, tinta::FOTO), t.rettangolo_pieno(rf.x + 10, fondo(rf) - 12, lung, 3, tinta::FOTO + 15), t.rettangolo_pieno(rf.x + 10 + lung / 2, fondo(rf) - 11, lung / 2 - 1, 1, tinta::FOTO);
            bianca(rf.x + 10, fondo(rf) - 24, numero(passo_m, 0) + " M");
            t.linea_verticale(rf.x + 14, rf.y + 10, rf.y + 30, tinta::FOTO + 15), t.linea_verticale(rf.x + 15, rf.y + 10, rf.y + 30, tinta::FOTO);
            for (int k = 1; k < 5; ++k) t.linea_orizzontale(rf.x + 14 - k, rf.x + 14 + k, rf.y + 9 + k, tinta::FOTO + 15);
            bianca(rf.x + 20, rf.y + 10, "N");
            if (im.w > w && !im.vuota()) {
                constexpr int P = 72;
                const Rettangolo pi{destra(rf) - P - 8, fondo(rf) - P - 8, P, P};
                for (int y = 0; y < P; ++y)
                    for (int x = 0; x < P; ++x) t.pixel(pi.x + x, pi.y + y, fogli::tinta8(tinta::FOTO + im.stampa(x, y, P, P)));
                t.cornice(pi.x - 1, pi.y - 1, P + 2, P + 2, tinta::FOTO + 15), t.cornice(pi.x - 2, pi.y - 2, P + 4, P + 4, tinta::FOTO);
                t.cornice(pi.x + ox * P / im.w, pi.y + oy * P / im.h, w * P / im.w, h * P / im.h, tinta::MATITA_ROSSA + 1);
            }
            const int x = destra(q) + 16, sl = 216;
            fogli::sezione(t, b7_, x, y0, x + sl, "LA RIPRESA");
            int y = colonna(b7_, x, y0 + 12, "KOBALT, " + numero(s ? s->eta_giorni : 0.0, 0) + " GIORNI FA, ORE " + alle(f.pass_ora) + ". VEDE " + numero(s ? s->qualita_m : 0.0, 1) + " M, LATO " + numero(lato, 0) + " M. SOLE A " + numero(f.pass_sole_el, 0) + "° DA " +
                                                        verso_sf(std::sin(f.pass_sole_az * G_SF), std::cos(f.pass_sole_az * G_SF)) + ", NUBI " + numero(f.pass_nubi * 100.0, 0) + "%.", sl);
            y += 6;
            // lo schizzo d'agente, a matita su un foglio di quaderno, alla scala della foto intera
            const int sx = x, sy = y;
            fogli::foglio(t, {sx, sy, sl, sl}, 13.0, fogli::Carta::quadretti, 97, true);
            std::vector<std::array<int, 2>> numeri;
            const double k = sl / lato;
            int numero_el = 0;
            std::vector<std::string> legenda;
            for (int i = 0; i < static_cast<int>(f.elementi.size()) && numero_el < 9; ++i) {
                const ElementoFasc& e = f.elementi[static_cast<std::size_t>(i)];
                if (!e.segnato) continue;
                double dx = 0.0, dy = 0.0;
                int quanti = e.quanti;
                if (i == f.errori.schizzo) dx = f.errori.schizzo_dx, dy = f.errori.schizzo_dy, quanti = std::max(1, e.quanti + f.errori.schizzo_quanti);
                ++numero_el;
                for (int p = 0; p < quanti; ++p) {
                    const auto& pt = e.punti[static_cast<std::size_t>(std::min(p, static_cast<int>(e.punti.size()) - 1))];
                    const double ex = pt[0] + dx + (p >= static_cast<int>(e.punti.size()) ? 8.0 * (p - static_cast<int>(e.punti.size()) + 1) : 0.0);
                    const int px = sx + sl / 2 + static_cast<int>(std::lround(ex * k)), py = sy + sl / 2 - static_cast<int>(std::lround((pt[1] + dy) * k));
                    if (px < sx + 4 || py < sy + 4 || px > sx + sl - 5 || py > sy + sl - 5) continue;
                    const int rr = std::clamp(static_cast<int>(std::max(e.lung, e.larg) * k / 2.0), 2, 6);
                    cerchio(t, px, py, rr, tinta::GRAFITE), cerchio(t, px, py, rr - 1, tinta::GRAFITE + 1);
                    if (p != 0) continue;
                    // due cose nello stesso posto (il lanciatore e il suo terrapieno): il secondo numero va sotto il primo
                    int nx = std::min(px + rr + 3, sx + sl - 9), ny = std::clamp(py - 4, sy + 3, sy + sl - 11);
                    while (std::any_of(numeri.begin(), numeri.end(), [&](const auto& q0) { return std::abs(q0[0] - nx) < 8 && std::abs(q0[1] - ny) < 9; })) ny += 9;
                    numeri.push_back({nx, ny});
                    b7_.disegna(t, nx, ny, std::to_string(numero_el), tinta::S_NERO);
                }
                legenda.push_back(std::to_string(numero_el) + ". " + std::to_string(quanti) + " × " + carta_sf(e.nome));
            }
            y = sy + sl + 8;
            fogli::sezione(t, b7_, x, y, x + sl, "SCHIZZO D'AGENTE, " + numero(a ? a->eta_giorni : 0.0, 0) + " GIORNI FA"), y += 12;
            for (const std::string& riga : legenda) y = colonna(b7_, x, y, maiuscole_sf(riga), sl, tinta::GRAFITE);
            const int xc = x + sl + 16;
            fogli::sezione(t, b7_, xc, y0, xd, "CRITERI: DEVONO ESSERCI TUTTI");
            y = criteri(xc, y0 + 15, xd - xc) + 8;
            fogli::sezione(t, b7_, xc, y, xd, "FONTI");
            y = fonti(xc, y + 15, xd - xc) + 8;
            colonna(b7_, xc, y, "LO SCHIZZO È DA VERIFICARE: L'AGENTE PUÒ AVER CONTATO MALE O AVER VISTO UN GIORNO DIVERSO DALLA FOTO.", xd - xc, tinta::GRAFITE);
            break;
        }
        case 2: {
            const int xm = r.x + 560, l = xd - xm;
            b10_.disegna(t, r.x + 16, y0, "CHE COSA È", tinta::MATITA_ROSSA);
            int y = colonna(b10_, r.x + 16, y0 + 15, maiuscola_iniziale(f.classe.titolo) + (f.classe.reparto.empty() ? std::string(".") : ", " + f.classe.reparto + "."), xm - r.x - 40);
            y = colonna(b10_, r.x + 16, y + 2, "Che cosa conta: " + f.classe.conta + ".", xm - r.x - 40) + 10;
            // gli elementi, ognuno con la sua pianta in scala: la barra dice quanto è grande davvero
            fogli::sezione(t, b7_, r.x + 16, y, xm - 24, "ELEMENTI, CON LA LORO PIANTA ALLA STESSA SCALA");
            b7_.disegna(t, xm - 24, y + 12, "LUNGO × LARGO × ALTO, M", tinta::GRAFITE, Allinea::destra);
            y += 25;
            double massimo = 1.0;
            int quanti = 0;
            for (const ElementoFasc& e : f.elementi)
                if (e.segnato) massimo = std::max(massimo, e.lung), ++quanti;
            const double k = std::min(64.0 / massimo, 4.0);
            const int passo = std::clamp((y1 - y) / std::max(quanti, 1), 16, 42);
            for (const ElementoFasc& e : f.elementi) {
                if (!e.segnato || y + passo > y1 + 8) continue;
                const int ym = y + passo / 2, pl = std::max(static_cast<int>(std::lround(e.lung * k)), 2), ph = std::clamp(static_cast<int>(std::lround(e.larg * k)), 2, passo - 4);
                const int colore = e.difesa ? tinta::MATITA_ROSSA : tinta::GRAFITE;
                for (int yy = 0; yy < ph; ++yy)
                    for (int x = 0; x < pl; ++x)
                        if (((x + yy) & 3) == 0) t.pixel(r.x + 16 + x, ym - ph / 2 + yy, fogli::tinta8(colore + 1));
                t.cornice(r.x + 16, ym - ph / 2, pl, ph, fogli::tinta8(colore));
                b10_.disegna(t, r.x + 116, ym - 5, std::to_string(e.quanti) + " ×", tinta::S_NERO, Allinea::destra);
                b10_.disegna(t, r.x + 124, ym - 5, fogli::entro(b10_, carta_sf(e.nome) + (e.difesa ? " (difesa)" : ""), 290), fogli::tinta8(e.difesa ? tinta::MATITA_ROSSA : tinta::S_NERO));
                b10_.disegna(t, xm - 24, ym - 5, numero(e.lung, 1) + " × " + numero(e.larg, 1) + " × " + numero(e.alto, 1), tinta::S_NERO, Allinea::destra);
                y += passo;
                for (int x = r.x + 16; x < xm - 24; x += 3) t.pixel(x, y - 1, tinta::GRAFITE + 1);
            }
            t.linea_verticale(xm - 12, y0, y1, tinta::GRAFITE + 1);
            y = y0;
            b10_.disegna(t, xm, y, "DIFESE NOTE", tinta::MATITA_ROSSA), y += 15;
            for (const std::string& s : f.classe.difese_note) t.rettangolo_pieno(xm, y + 4, 3, 3, tinta::MATITA_ROSSA), y = colonna(b10_, xm + 10, y, s, l - 10) + 3;
            y += 12;
            b10_.disegna(t, xm, y, "RAPPORTI DEGLI EQUIPAGGI", tinta::MATITA_ROSSA);
            y = colonna(b10i_, xm, y + 15, f.classe.rapporti.empty() ? std::string("Nessuno.") : f.classe.rapporti, l, tinta::PENNA + 1) + 12;
            b10_.disegna(t, xm, y, "OGGETTI FINTI NOTI", tinta::MATITA_ROSSA), y += 15;
            for (const std::string& s : f.classe.esche_note) y = colonna(b10_, xm, y, s, l) + 3;
            break;
        }
        case 3: {
            // le sagome dai modelli: piene, nere, come sulle tavole di riconoscimento; sotto, la barra dei metri
            const int xm = r.x + 480;
            const auto tavola = [&](const std::string& modello, int x, int y, int w, int h, bool alto, int colore) {
                const std::string file = dati_ + "/modelli/" + modello + ".toml";
                if (modello.empty() || !std::filesystem::exists(file)) {
                    b10_.disegna(t, x, y + h / 2, "Nessuna sagoma.", tinta::GRAFITE);
                    return;
                }
                // il modello e la sua proiezione si fanno una volta sola: rifarli costava più di 100 ms a fotogramma
                static thread_local std::map<std::string, std::pair<DisegnoModello, double>> pronte;
                const std::string chiave = file + (alto ? "|a|" : "|f|") + std::to_string(w) + "x" + std::to_string(h);
                auto p = pronte.find(chiave);
                if (p == pronte.end()) {
                    const Modello m = Modello::carica(file);
                    double lungo = 0.1, largo = 0.1, su = 0.1;
                    for (std::size_t i = 0; i + 2 < m.vertici.size(); i += 3) lungo = std::max(lungo, 2.0 * std::abs(m.vertici[i])), largo = std::max(largo, 2.0 * std::abs(m.vertici[i + 1])), su = std::max(su, static_cast<double>(m.vertici[i + 2]));
                    // la stessa scala per le due viste dello stesso modello
                    const double k = std::min({static_cast<double>(w) / lungo, static_cast<double>(h) / largo, static_cast<double>(h) / su, 60.0});
                    DisegnoModello d = DisegnoModello::di(m, alto ? DisegnoModello::Vista::alto_muso_su : DisegnoModello::Vista::fianco, k);
                    if (alto) d = d.in_piedi();
                    if (pronte.size() >= 24) pronte.clear();
                    p = pronte.emplace(chiave, std::pair{std::move(d), k}).first;
                }
                const auto& [d, k] = p->second;
                fogli::stendi(t, d, x + (w - d.w) / 2, y + (alto ? (h - d.h) / 2 : h - d.h), colore, 0.0, 1.0, 0, 1, tinta::GRAFITE + 1, tinta::S_NERO);
                if (!alto) t.linea_orizzontale(x, x + w - 1, y + h, tinta::GRAFITE);
                const double metri = k * 10.0 < w * 0.6 ? 10.0 : k * 5.0 < w * 0.9 ? 5.0 : 1.0;
                const int l = static_cast<int>(std::lround(metri * k)), by = y + h + 10;
                t.rettangolo_pieno(x, by, l / 2, 3, tinta::S_NERO), t.cornice(x, by, l, 3, tinta::S_NERO);
                b7_.disegna(t, x + l + 6, by - 2, numero(metri, 0) + " M · " + (alto ? "DALL'ALTO" : "DI FIANCO"), tinta::GRAFITE);
            };
            b10_.disegna(t, r.x + 16, y0, "IL TIPO: " + fogli::entro(b10_, maiuscole_sf(f.classe.scala[2]), xm - r.x - 110), tinta::S_NERO);
            tavola(f.classe.sagoma, r.x + 16, y0 + 20, xm - r.x - 48, 190, true, tinta::S_NERO);
            tavola(f.classe.sagoma, r.x + 16, y0 + 238, xm - r.x - 48, 140, false, tinta::S_NERO);
            b7_.disegna(t, r.x + 16, y1 - 6, "DA LONTANO: " + maiuscole_sf(f.classe.scala[0]) + ", POI " + maiuscole_sf(f.classe.scala[1]), tinta::MATITA_BLU);
            t.linea_verticale(xm - 12, y0, y1, tinta::GRAFITE + 1);
            b10_.disegna(t, xm, y0, "OGGETTI FINTI NOTI", tinta::MATITA_ROSSA);
            int y = y0 + 20;
            if (!f.classe.sagome_esche.empty()) tavola(f.classe.sagome_esche.front(), xm, y, xd - xm, 170, true, tinta::GRAFITE), y += 204;
            for (const std::string& s : f.classe.esche_note) y = colonna(b10_, xm, y, s, xd - xm) + 3;
            y += 8;
            colonna(b10_, xm, y, "Un'esca ha la forma giusta. La tradiscono le tracce nel fango che mancano, le ombre, il freddo al termico all'alba, nessuna emissione, nessun mezzo di servizio.", xd - xm, tinta::GRAFITE);
            break;
        }
        default: {
            // le fonti sulla linea del tempo: quanto sono vecchie, in scala logaritmica, dal giorno del volo all'indietro
            const int xm = r.x + 520;
            fogli::sezione(t, b7_, r.x + 16, y0, xm - 24, "QUANTO È VECCHIO QUEL CHE SAPPIAMO");
            const int ya = y0 + 100, xa = r.x + 40, xb = xm - 48;
            const auto dove = [&](double giorni) { return xb - static_cast<int>(std::lround((xb - xa) * std::log10(1.0 + giorni) / std::log10(1.0 + 365.0 * 25.0))); };
            matita(t, xa, ya, xb + 8, ya, tinta::GRAFITE, 41);
            for (const auto& [g, nome] : std::initializer_list<std::pair<double, const char*>>{{0.0, "OGGI"}, {7.0, "7 GIORNI"}, {30.0, "UN MESE"}, {365.0, "UN ANNO"}, {3650.0, "10 ANNI"}}) {
                const int x = dove(g);
                t.linea_verticale(x, ya - 3, ya + 3, tinta::S_NERO);
                b7_.disegna(t, x, ya + 8, nome, tinta::GRAFITE, Allinea::centro);
            }
            int piano = 0;
            for (const FonteFasc& q : f.fonti) {
                const double eta = q.genere == "carta" ? std::max(0.0, data_missione().anno - q.anno + 0.0) * 365.0 : q.eta_giorni;
                if (q.genere != "carta" && q.genere != "satellite" && q.genere != "agente") continue;
                const int x = dove(eta), y = ya - 26 - 18 * (piano++ % 3);
                t.linea_verticale(x, y + 10, ya - 1, tinta::PENNA + 1), t.rettangolo_pieno(x - 1, ya - 2, 3, 5, tinta::MATITA_ROSSA);
                const std::string s = maiuscole_sf(q.genere);
                const int ws = b7_.misura(s), xs = std::clamp(x - ws / 2, xa - 8, xb + 16 - ws);
                t.rettangolo_pieno(xs - 2, y - 1, ws + 4, 10, fogli::tinta8(tinta::FOGLIO + 14));
                b7_.disegna(t, xs, y, s, tinta::PENNA + 1);
            }
            int y = ya + 34;
            fogli::sezione(t, b7_, r.x + 16, y, xm - 24, "FONTI");
            y = fonti(r.x + 16, y + 15, xm - r.x - 40) + 10;
            fogli::sezione(t, b7_, r.x + 16, y, xm - 24, "CRITERI D'IDENTIFICAZIONE: DEVONO ESSERCI TUTTI");
            y = criteri(r.x + 16, y + 15, xm - r.x - 40) + 6;
            colonna(b10i_, r.x + 16, y, "Nessun automatismo dice «è lui»: la verità si sa al debriefing.", xm - r.x - 40, tinta::GRAFITE);
            t.linea_verticale(xm - 12, y0, y1, tinta::GRAFITE + 1);
            // la rosa della luce all'arrivo: il nord in alto, il Sole al suo azimut, più vicino al centro quanto più è alto; l'arrivo a matita rossa
            fogli::sezione(t, b7_, xm, y0, xd, "LA LUCE ALL'ARRIVO, ALLE " + arrivo);
            const int cx = (xm + xd) / 2, cy = y0 + 156, R = 116;
            for (int yy = -R; yy <= R; ++yy)
                for (int x = -R; x <= R; ++x) {
                    const double d = std::sqrt(static_cast<double>(x * x + yy * yy)) / R;
                    if (d > 1.0) continue;
                    const double g = f.sole_el > 0.0 ? 8.0 + 5.0 * d : f.sole_el > -12.0 ? 1.2 + 1.8 * d : 0.3 + 0.7 * d;
                    t.pixel(cx + x, cy + yy, fogli::sfuma(cx + x, cy + yy, f.sole_el > 0.0 ? 224 : 203, g, 0, f.sole_el > 0.0 ? 15 : 4));
                }
            const int filo = f.sole_el > 0.0 ? tinta::S_NERO : tinta::FOGLIO + 14;
            for (const int q : {30, 60}) cerchio(t, cx, cy, R * (90 - q) / 90, fogli::tinta8(f.sole_el > 0.0 ? 228 : fogli::ACCIAIO + 3)), b7_.disegna(t, cx + 3, cy - R * (90 - q) / 90 + 3, std::to_string(q) + "°", fogli::tinta8(filo));
            cerchio(t, cx, cy, R, tinta::S_NERO), cerchio(t, cx, cy, R + 1, tinta::S_NERO);
            for (int g = 0; g < 360; g += 10) {
                const double s = std::sin(g * G_SF), c = std::cos(g * G_SF);
                const int l = g % 90 == 0 ? 8 : g % 30 == 0 ? 6 : 3;
                t.linea(cx + static_cast<int>(std::lround((R + 2) * s)), cy - static_cast<int>(std::lround((R + 2) * c)), cx + static_cast<int>(std::lround((R + 2 + l) * s)), cy - static_cast<int>(std::lround((R + 2 + l) * c)), tinta::S_NERO);
            }
            b10_.disegna(t, cx, cy - R - 22, "N", tinta::S_NERO, Allinea::centro), b10_.disegna(t, cx, cy + R + 12, "S", tinta::S_NERO, Allinea::centro);
            b10_.disegna(t, cx + R + 14, cy - 5, "E", tinta::S_NERO), b10_.disegna(t, cx - R - 14, cy - 5, "O", tinta::S_NERO, Allinea::destra);
            for (std::size_t i = 1; i < f.rotta.size(); ++i)
                if (std::hypot(f.rotta[i][0] - f.x, f.rotta[i][1] - f.y) < 300.0 || std::hypot(f.rotta[i][0] - f.fx, f.rotta[i][1] - f.fy) < 3000.0) {
                    const double dx = f.rotta[i][0] - f.rotta[i - 1][0], dy = f.rotta[i][1] - f.rotta[i - 1][1], l = std::max(std::hypot(dx, dy), 1.0), ux = dx / l, uy = -dy / l;
                    const int colore = f.sole_el > 0.0 ? tinta::MATITA_ROSSA : tinta::MATITA_ROSSA + 2;
                    for (int k = 0; k < 2; ++k) t.linea(cx - static_cast<int>(ux * (R - 6)) + k, cy - static_cast<int>(uy * (R - 6)), cx - static_cast<int>(ux * 12) + k, cy - static_cast<int>(uy * 12), fogli::tinta8(colore));
                    for (const double g : {2.6, -2.6}) t.linea(cx - static_cast<int>(ux * 12), cy - static_cast<int>(uy * 12), cx - static_cast<int>(ux * 12) + static_cast<int>(10.0 * (ux * std::cos(g) - uy * std::sin(g))), cy - static_cast<int>(uy * 12) + static_cast<int>(10.0 * (ux * std::sin(g) + uy * std::cos(g))), fogli::tinta8(colore));
                    break;
                }
            t.rettangolo_pieno(cx - 2, cy - 2, 5, 5, tinta::MATITA_ROSSA);
            if (f.sole_el > 0.0) {
                const double q = R * (90.0 - std::min(f.sole_el, 90.0)) / 90.0;
                const int px = cx + static_cast<int>(std::lround(q * std::sin(f.sole_az * G_SF))), py = cy - static_cast<int>(std::lround(q * std::cos(f.sole_az * G_SF)));
                for (int yy = -7; yy <= 7; ++yy)
                    for (int x = -7; x <= 7; ++x)
                        if (const int d = x * x + yy * yy; d <= 50) t.pixel(px + x, py + yy, fogli::tinta8(d <= 30 ? 208 : 210));
                for (int g = 0; g < 360; g += 45) t.linea(px + static_cast<int>(std::lround(9.0 * std::cos(g * G_SF))), py + static_cast<int>(std::lround(9.0 * std::sin(g * G_SF))), px + static_cast<int>(std::lround(12.0 * std::cos(g * G_SF))), py + static_cast<int>(std::lround(12.0 * std::sin(g * G_SF))), 210);
            }
            y = cy + R + 34;
            const std::string sole = f.sole_el > 0.0 ? "Sole a " + numero(f.sole_el, 0) + "° da " + verso_minuscolo(verso_sf(std::sin(f.sole_az * G_SF), std::cos(f.sole_az * G_SF))) + "." : "Il Sole è " + numero(-f.sole_el, 0) + "° sotto l'orizzonte.";
            y = colonna(b10_, xm, y, sole + (f.luna_el > 0.0 ? " Luna a " + numero(f.luna_el, 0) + "°." : " La Luna è sotto l'orizzonte."), xd - xm) + 4;
            colonna(b10_, xm, y, f.sole_el > 0.0 ? "Le ombre vanno dalla parte opposta al Sole: chi arriva col Sole alle spalle le vede meno e abbaglia chi guarda." : "Senza Sole le ombre non aiutano: contano il termico e le sagome.", xd - xm, tinta::GRAFITE);
            if (f.sole_el > 0.0) b7_.disegna(t, xm, y1 - 6, "PIÙ VICINO AL CENTRO, PIÙ ALTO · ROSSO: DA DOVE ARRIVI", tinta::GRAFITE);
            else b7_.disegna(t, xm, y1 - 6, "ROSSO: DA DOVE ARRIVI", tinta::GRAFITE);
            break;
        }
    }
}

void ScenaMissione::foto_identificazione(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const VoloProva& v = *volo_;
    const FascicoloBersaglio& f = v.fascicolo_bersaglio();
    if (!f.c_e) {
        scrivi(t, fo.x + 8, fo.y + 22, "IDENTIFICAZIONE: questa sortita non aveva un bersaglio col suo fascicolo.", 12);
        return;
    }
    b7_.disegna(t, fo.x + 8, fo.y + 4, "IDENTIFICAZIONE: " + maiuscole_sf(f.nome()), tinta::S_NERO);
    // a sinistra la foto del fascicolo, con la verità sopra a matita: dov'era il bersaglio (rosso), dove lo diceva il fascicolo (blu), i punti
    // dichiarati coi loro numeri
    const ImmagineFasc& im = f.satellite;
    const int fx0 = fo.x + 10, fy0 = fo.y + 20;
    constexpr int LF = 360;   // la foto sul foglio, punti
    const double mpp = im.m_px * im.w / LF;
    stampa_sf(t, im, fx0, fy0, LF);
    t.cornice(fx0 - 1, fy0 - 1, LF + 2, LF + 2, tinta::S_NERO);
    fogli::graffetta(t, fx0 + 332, fy0 - 10);
    t.imposta_ritaglio({fx0, fy0, LF, LF});
    const auto sulla_foto = [&](double x, double y, int& px, int& py) {
        px = fx0 + LF / 2 + static_cast<int>(std::lround((x - f.rx) / mpp));
        py = fy0 + LF / 2 - static_cast<int>(std::lround((y - f.ry) / mpp));
    };
    int px, py;
    sulla_foto(f.x, f.y, px, py);
    cerchio(t, px, py, std::max(3, static_cast<int>(f.raggio_m / mpp)), tinta::MATITA_ROSSA, 2);
    matita(t, px - 5, py, px + 5, py, tinta::MATITA_ROSSA, 41), matita(t, px, py - 5, px, py + 5, tinta::MATITA_ROSSA, 42);
    sulla_foto(f.fx, f.fy, px, py);
    cerchio(t, px, py, 4, tinta::MATITA_BLU);
    for (std::size_t i = 0; i < v.dichiarazioni().size(); ++i) {
        const DichiarazioneFasc& d = v.dichiarazioni()[i];
        sulla_foto(d.x, d.y, px, py);
        t.rettangolo_pieno(px - 1, py - 1, 3, 3, tinta::S_NERO);
        b7_.disegna(t, px + 3, py - 4, std::to_string(i + 1), tinta::S_NERO);
    }
    t.togli_ritaglio();
    {
        const FonteFasc* s = nullptr;
        for (const FonteFasc& q : f.fonti)
            if (q.genere == "satellite") s = &q;
        b7_.disegna(t, fx0, fy0 + LF + 4, "LA FOTO DEL FASCICOLO: KOBALT, " + numero(s ? s->eta_giorni : 0.0, 0) + " GIORNI", tinta::S_NERO);
        b7_.disegna(t, fx0, fy0 + LF + 14, "ROSSO: IL BERSAGLIO VERO · BLU: DOVE LO DICEVA IL FASCICOLO", tinta::S_GRIGIO);
        b7_.disegna(t, fx0, fy0 + LF + 24, "NERO: I PUNTI DICHIARATI", tinta::S_GRIGIO);
        if (std::hypot(f.x - f.rx, f.y - f.ry) > LF * mpp / 2.0) b7_.disegna(t, fx0, fy0 + LF + 34, "IL VERO È FUORI DALLA FOTO, A " + maiuscole_sf(km_sf(std::hypot(f.x - f.rx, f.y - f.ry))), tinta::MATITA_ROSSA + 1);
    }
    // a destra: le assistenze, le dichiarazioni con la verità, il fascicolo svelato, le regole d'ingaggio registrate
    const int x = foglio_debriefing::X_DICHIARAZIONI;
    int y = fo.y + 18;
    b7_.disegna(t, x, y, std::string("ASSISTENZE DICHIARATE: NOME AUTOMATICO ") + (v.nome_automatico() ? "ACCESO" : "SPENTO"), v.nome_automatico() ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
    y += 14;
    b10_.disegna(t, x, y, "LE DICHIARAZIONI", tinta::S_NERO);
    y += 14;
    static constexpr const char* CANALI[3] = {"TV", "BL", "IR"};
    const auto& ds = v.dichiarazioni();
    if (ds.empty()) {
        b7_.disegna(t, x, y, "NESSUNA: IL BERSAGLIO RESTA «NON CONFERMATO»", tinta::S_GRIGIO);
        y += 22;
    }
    for (std::size_t i = 0; i < ds.size() && i < 6; ++i) {
        const DichiarazioneFasc& d = ds[i];
        const int fk = fotogramma_vicino(v.fotogrammi_fkp(), d.t);
        const std::string fot = fk >= 0 ? " · ФКП " + std::to_string(v.fotogrammi_fkp()[static_cast<std::size_t>(fk)].numero) : std::string();
        b7_.disegna(t, x, y, std::to_string(i + 1) + "  " + dm_.orologio(d.t) + "  " + maiuscole_sf(nome_dichiarazione(d.d)) + " · CRITERI " + std::to_string(d.criteri_n) + "/" + std::to_string(d.criteri_tutti) + " · " +
                                 CANALI[std::clamp(d.canale, 0, 2)] + " · " + maiuscole_sf(km_sf(d.distanza_m)) + (d.mira ? "" : " · SENZA MIRA") + fot,
                    tinta::S_NERO);
        const bool giusta = d.verita == Verita::giusta;
        const std::string era = "ERA " + maiuscole_sf(nome_cosa_era(d.cosa)) + ": " + maiuscole_sf(nome_verita(d.verita));
        b7_.disegna(t, x + 12, y + 10, era, giusta ? tinta::MATITA_BLU + 1 : tinta::MATITA_ROSSA + 1);
        // la scala del giudizio (R20): fin dove la fisica lasciava leggere ciò che si guardava
        const int gradino = d.lettura == LetturaFkp::identificato ? 3 : d.lettura == LetturaFkp::riconosciuto ? 2 : d.lettura == LetturaFkp::rilevato ? 1 : 0;
        int xx = x + 12 + b7_.misura(era) + 10;
        for (int k = 0; k < 3; ++k) {
            const std::string g = maiuscole_sf(f.classe.scala[static_cast<std::size_t>(k)]);
            b7_.disegna(t, xx, y + 10, g, k < gradino ? tinta::S_NERO : tinta::S_GRIGIO);
            if (k + 1 == gradino) t.linea_orizzontale(xx, xx + b7_.misura(g), y + 19, tinta::S_NERO);
            xx += b7_.misura(g) + 4;
            if (k < 2) b7_.disegna(t, xx, y + 10, "–", tinta::S_GRIGIO), xx += 10;
        }
        y += foglio_debriefing::PASSO_DICHIARAZIONE;
    }
    if (ds.size() > 6) b7_.disegna(t, x, y, "E ALTRE " + std::to_string(ds.size() - 6), tinta::S_GRIGIO), y += 10;
    b7_.disegna(t, x, y, "CLIC SU UNA DICHIARAZIONE: IL SUO FOTOGRAMMA ФКП", tinta::S_GRIGIO);
    y += 16;
    b10_.disegna(t, x, y, "IL FASCICOLO SVELATO", tinta::S_NERO);
    y += 14;
    std::vector<std::string> svelati;
    const auto& e = f.errori;
    const FonteFasc* sat = nullptr;
    for (const FonteFasc& q : f.fonti)
        if (q.genere == "satellite") sat = &q;
    const std::string giorni = numero(sat ? sat->eta_giorni : 0.0, 0);
    if (e.c_e[static_cast<std::size_t>(ErroreFasc::esca)])
        svelati.push_back("ESCA PRESA PER IL VERO: LA FOTO MOSTRAVA L'ESCA, A " + maiuscole_sf(km_sf(std::hypot(f.rx - f.x, f.ry - f.y))) + " DAL VERO.");
    else if (e.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)] && std::hypot(e.spostato_dx, e.spostato_dy) <= 0.0)   // 1.5.1: un sito fisso
        svelati.push_back("VELIVOLI ALTROVE: AL PASSAGGIO DI " + giorni + " GIORNI PRIMA I PIAZZALI ERANO VUOTI.");
    else if (e.c_e[static_cast<std::size_t>(ErroreFasc::mobile_spostato)])
        svelati.push_back("BERSAGLIO SPOSTATO: AL PASSAGGIO DI " + giorni + " GIORNI PRIMA STAVA " + maiuscole_sf(km_sf(std::hypot(e.spostato_dx, e.spostato_dy))) + " PIÙ A " + verso_sf(e.spostato_dx, e.spostato_dy) + ".");
    if (e.c_e[static_cast<std::size_t>(ErroreFasc::non_segnato)] && e.non_segnato >= 0) {
        const ElementoFasc& el = f.elementi[static_cast<std::size_t>(e.non_segnato)];
        svelati.push_back("NON SEGNATO: " + std::to_string(el.quanti) + " × " + maiuscole_sf(el.nome) + ", ARRIVATO O COSTRUITO DOPO.");
    }
    if (e.c_e[static_cast<std::size_t>(ErroreFasc::coordinate)])
        svelati.push_back("COORDINATE SBAGLIATE DI " + maiuscole_sf(km_sf(std::hypot(e.coordinate_dx, e.coordinate_dy))) + " VERSO " + verso_sf(e.coordinate_dx, e.coordinate_dy) + ".");
    if (e.c_e[static_cast<std::size_t>(ErroreFasc::schizzo)] && e.schizzo >= 0) {
        const ElementoFasc& el = f.elementi[static_cast<std::size_t>(e.schizzo)];
        if (e.schizzo_quanti != 0) svelati.push_back("SCHIZZO D'AGENTE SBAGLIATO: " + std::to_string(std::max(1, el.quanti + e.schizzo_quanti)) + " × " + maiuscole_sf(el.nome) + " INVECE DI " + std::to_string(el.quanti) + ".");
        else svelati.push_back("SCHIZZO D'AGENTE SUPERATO: " + maiuscole_sf(el.nome) + " DISEGNATO " + maiuscole_sf(km_sf(std::hypot(e.schizzo_dx, e.schizzo_dy))) + " PIÙ A " + verso_sf(e.schizzo_dx, e.schizzo_dy) + ".");
    }
    if (svelati.empty()) svelati.push_back("NESSUN ERRORE: IL FASCICOLO DICEVA IL VERO.");
    for (const std::string& s : svelati)
        for (const std::string& q : a_capo_sf(b7_, carta_sf(s), destra(fo) - 12 - x)) {
            b7_.disegna(t, x, y, q, tinta::S_NERO);
            y += 10;
        }
    y += 6;
    b10_.disegna(t, x, y, "REGOLE D'INGAGGIO, SOLO REGISTRATE", tinta::S_NERO);
    y += 14;
    if (v.colpi_roe().empty()) b7_.disegna(t, x, y, "NESSUN COLPO PARTITO", tinta::S_GRIGIO), y += 10;
    for (const ColpoRoe& c : v.colpi_roe()) {
        if (y > fo.y + 400) {
            b7_.disegna(t, x, y, "E ALTRI", tinta::S_GRIGIO);
            break;
        }
        const std::string riga = dm_.orologio(c.t) + " " + maiuscole_sf(c.arma) + ": " + (c.identificazione ? "CON" : "SENZA") + " IDENTIFICAZIONE POSITIVA (" + nome_gradino(c.gradino) + "): " + c.perche +
                                 (c.assistenza ? "; IL NOME DAVA L'ASSISTENZA" : "");
        for (const std::string& q : a_capo_sf(b7_, carta_sf(riga), destra(fo) - 12 - x)) {
            if (y > fo.y + 408) break;
            b7_.disegna(t, x, y, q, c.identificazione ? tinta::S_NERO : tinta::MATITA_ROSSA + 1);
            y += 10;
        }
    }
    b7_.disegna(t, destra(fo) - 12, fo.y + 420, "NESSUNA CONSEGUENZA SU ESITO, VOTO O CARRIERA (NODO 107)", tinta::S_GRIGIO, Allinea::destra);
}

}  // namespace prizrak
