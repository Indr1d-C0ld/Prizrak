// Il fascicolo del bersaglio sul tavolo del briefing e il rullo ID del debriefing (1.3.0, nodo 107, regola fascicolo_107; docs/05 §5, §5.4, §5.5,
// §12; dossier 40 §4.2, §6, R20; decisione C8). Il fascicolo lo prepara il volo (volo_fascicolo_bersaglio.cpp); qui la scena dice al volo che cosa
// preparare (la classe del bersaglio, il centro, l'arrivo), lo sfoglia nel briefing e, al debriefing, mette le dichiarazioni accanto alla verità.
// Da non confondere con la pagina FASCICOLO del debriefing (nodo 96), che dice i giorni dopo: questo è il materiale studiato prima.

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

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
    ombra_e_foglio(t, r.x, r.y, r.w, r.h, tinta::FOGLIO + 14);
    static constexpr const char* TITOLI[PAGINE_FASCICOLO_B] = {"CARTA DEL BERSAGLIO", "FOTO DEL SATELLITE E SCHIZZO D'AGENTE", "SCHEMA DEL BERSAGLIO", "SAGOME", "CRITERI, FONTI E LUCE"};
    a14_.disegna(t, r.x + 10, r.y + 8, "FASCICOLO DEL BERSAGLIO", tinta::PENNA + 1);
    b10_.disegna(t, r.x + 10, r.y + 30, maiuscole_sf(f.nome()), tinta::S_NERO);
    b7_.disegna(t, r.x + r.w - 8, r.y + 4, "CHIUDI ×", tinta::MATITA_ROSSA, Allinea::destra);
    b7_.disegna(t, r.x + r.w - 8, r.y + 16, std::to_string(fascicolo_b_ + 1) + " DI 5 · " + TITOLI[fascicolo_b_], tinta::S_NERO, Allinea::destra);
    b7_.disegna(t, r.x + r.w - 8, r.y + r.h - 12, "CLIC A DESTRA: AVANTI · A SINISTRA: INDIETRO · FUORI: CHIUDE · INVIO: DECOLLO", tinta::S_GRIGIO, Allinea::destra);
    if (fascicolo_b_ >= 2) b7_.disegna(t, r.x + 10, r.y + r.h - 24, "Ricostruzione dichiarata: la forma d'epoca del fascicolo non si è trovata (dossier 40 par. 6.1).", tinta::S_GRIGIO);
    t.linea_orizzontale(r.x + 8, r.x + r.w - 8, r.y + 44, tinta::S_GRIGIO);
    const auto fonte = [&](const std::string& g) -> const FonteFasc* {
        for (const FonteFasc& q : f.fonti)
            if (q.genere == g) return &q;
        return nullptr;
    };
    const int y0 = r.y + 50;
    const auto colonna = [&](int x, int y, const std::vector<std::string>& righe, int larghezza, std::uint8_t c = tinta::S_NERO) {
        for (const std::string& riga : righe)
            for (const std::string& q : a_capo_sf(b7_, carta_sf(riga), larghezza)) {
                if (y > r.y + r.h - 24) return y;
                b7_.disegna(t, x, y, q, c);
                y += 10;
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
    const int ore = static_cast<int>(std::floor(f.arrivo_ora)) % 24, minuti = static_cast<int>(std::fmod(f.arrivo_ora * 60.0, 60.0));
    const std::string arrivo = std::to_string(ore) + ":" + (minuti < 10 ? "0" : "") + std::to_string(minuti);
    switch (fascicolo_b_) {
        case 0: {
            // la carta di lavoro attorno alle coordinate del fascicolo, a 8 km, con la croce e la freccia d'arrivo
            const Rettangolo rc{r.x + 12, y0, 392, 392};
            const Terreno& ter = volo_->terreno();
            VistaCarta v(ter.ovest(), ter.sud(), ter.est(), ter.nord(), rc);
            v.adatta(f.fx - 4000.0, f.fy - 4000.0, f.fx + 4000.0, f.fy + 4000.0);
            disegna_carta(t, v, false);
            t.imposta_ritaglio(rc);
            int px, py;
            v.schermo(f.fx, f.fy, px, py);
            for (int k = -2; k <= 2; ++k) matita(t, px - 14, py + k * 0.3, px + 14, py + k * 0.3, tinta::MATITA_ROSSA, 31), matita(t, px + k * 0.3, py - 14, px + k * 0.3, py + 14, tinta::MATITA_ROSSA, 32);
            cerchio(t, px, py, 9, tinta::MATITA_ROSSA);
            // la direzione d'arrivo: dall'ultimo punto prima di B
            for (std::size_t i = 1; i < f.rotta.size(); ++i)
                if (std::hypot(f.rotta[i][0] - f.x, f.rotta[i][1] - f.y) < 300.0 || std::hypot(f.rotta[i][0] - f.fx, f.rotta[i][1] - f.fy) < 3000.0) {
                    const double dx = f.rotta[i][0] - f.rotta[i - 1][0], dy = f.rotta[i][1] - f.rotta[i - 1][1], l = std::max(std::hypot(dx, dy), 1.0);
                    const int ax = px - static_cast<int>(dx / l * 60.0), ay = py + static_cast<int>(dy / l * 60.0);
                    matita(t, ax, ay, px - dx / l * 16.0, py + dy / l * 16.0, tinta::MATITA_ROSSA, 33);
                    b7_.disegna(t, ax, ay - 12, "ARRIVO", tinta::MATITA_ROSSA, Allinea::centro);
                    break;
                }
            t.togli_ritaglio();
            const FonteFasc* c = fonte("carta");
            colonna(r.x + 416, y0, {"Carta topografica sovietica 1:50 000, foglio stampato nel " + std::to_string(c ? c->anno : 0) + ": gli edifici nuovi mancano.",
                                    "Coordinate del bersaglio: N " + gp(lat) + ", E " + gp(lon) + ".", "Lato del ritaglio: 8 km, nord in alto.",
                                    "Arrivo previsto alle " + arrivo + ". Rotta del piano a matita rossa.", "", "Il terreno cambia poco: è il riferimento più sicuro (dal grande al piccolo, dossier 18 §9.3)."},
                    190);
            break;
        }
        case 1: {
            const FonteFasc* s = fonte("satellite");
            const FonteFasc* a = fonte("agente");
            const ImmagineFasc& im = f.satellite;
            stampa_sf(t, im, r.x + 12, y0, 384);
            const double lato = im.w * im.m_px;
            b7_.disegna(t, r.x + 12, y0 + 384 + 4,
                        "Kobalt, " + numero(s ? s->eta_giorni : 0.0, 0) + " giorni fa, ore " + std::to_string(static_cast<int>(f.pass_ora)) + ":" + (static_cast<int>(std::fmod(f.pass_ora * 60.0, 60.0)) < 10 ? "0" : "") +
                            std::to_string(static_cast<int>(std::fmod(f.pass_ora * 60.0, 60.0))) + ", scala " + numero(s ? s->qualita_m : 0.0, 1) + " m, lato " + numero(lato, 0) + " m, nord in alto",
                        tinta::S_NERO);
            b7_.disegna(t, r.x + 12, y0 + 384 + 14, "Sole a " + numero(f.pass_sole_el, 0) + "° sull'orizzonte, da " + verso_sf(std::sin(f.pass_sole_az * G_SF), std::cos(f.pass_sole_az * G_SF)) + "; nubi sul " + numero(f.pass_nubi * 100.0, 0) + " %",
                        tinta::S_GRIGIO);
            // lo schizzo d'agente, alla stessa scala del ritaglio, a matita
            const int sx = r.x + 412, sy = y0, sl = 200;
            t.cornice(sx, sy, sl, sl, tinta::S_GRIGIO);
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
                    const auto& q = e.punti[static_cast<std::size_t>(std::min(p, static_cast<int>(e.punti.size()) - 1))];
                    const double ex = q[0] + dx + (p >= static_cast<int>(e.punti.size()) ? 8.0 * (p - static_cast<int>(e.punti.size()) + 1) : 0.0);
                    const int px = sx + sl / 2 + static_cast<int>(std::lround(ex * k)), py = sy + sl / 2 - static_cast<int>(std::lround((q[1] + dy) * k));
                    if (px < sx + 2 || py < sy + 2 || px > sx + sl - 3 || py > sy + sl - 3) continue;
                    const int rr = std::clamp(static_cast<int>(std::max(e.lung, e.larg) * k / 2.0), 1, 5);
                    cerchio(t, px, py, rr, tinta::GRAFITE + 1);
                    if (p == 0) b7_.disegna(t, px + rr + 1, py - 4, std::to_string(numero_el), tinta::GRAFITE);
                }
                legenda.push_back(std::to_string(numero_el) + ". " + std::to_string(quanti) + " × " + carta_sf(e.nome));
            }
            int yl = colonna(sx, sy + sl + 6, {"Schizzo d'agente, " + numero(a ? a->eta_giorni : 0.0, 0) + " giorni fa: da verificare (dossier 18 §9.1)."}, 200, tinta::S_NERO);
            if (a && !a->nota.empty()) yl = colonna(sx, yl + 2, {"«" + a->nota + "»"}, 200, tinta::MATITA_BLU);   // 1.5.0: quel che l'agente ha scritto
            colonna(sx, yl + 2, legenda, 200, tinta::GRAFITE);
            break;
        }
        case 2: {
            int y = colonna(r.x + 14, y0, {"Che cosa è: " + f.classe.titolo + (f.classe.reparto.empty() ? std::string(".") : ", " + f.classe.reparto + "."), "Che cosa conta: " + f.classe.conta + "."}, r.w - 30);
            y += 6;
            b10_.disegna(t, r.x + 14, y, "ELEMENTI", tinta::S_NERO);
            b7_.disegna(t, r.x + 360, y + 3, "LUNGHEZZA × LARGHEZZA × ALTEZZA", tinta::S_GRIGIO);
            y += 16;
            for (const ElementoFasc& e : f.elementi) {
                if (!e.segnato || y > r.y + r.h - 120) continue;
                b7_.disegna(t, r.x + 14, y, std::to_string(e.quanti) + " ×", tinta::S_NERO);
                b7_.disegna(t, r.x + 44, y, carta_sf(e.nome) + (e.difesa ? "  (difesa)" : ""), e.difesa ? tinta::MATITA_ROSSA : tinta::S_NERO);
                b7_.disegna(t, r.x + 360, y, numero(e.lung, 1) + " × " + numero(e.larg, 1) + " × " + numero(e.alto, 1) + " m", tinta::S_NERO);
                y += 11;
            }
            y += 6;
            b10_.disegna(t, r.x + 14, y, "DIFESE NOTE", tinta::S_NERO);
            y = colonna(r.x + 14, y + 16, f.classe.difese_note, r.w - 30);
            y += 6;
            b10_.disegna(t, r.x + 14, y, "RAPPORTI DEGLI EQUIPAGGI", tinta::S_NERO);
            colonna(r.x + 14, y + 16, {f.classe.rapporti.empty() ? std::string("Nessuno.") : f.classe.rapporti}, r.w - 30);
            break;
        }
        case 3: {
            const auto sagoma = [&](const ImmagineFasc& im, int x0, int yy, std::uint8_t c) {
                if (im.vuota()) return;
                for (int y = 0; y < im.h * 4; ++y)
                    for (int x = 0; x < im.w * 4; ++x)
                        if (im.a(x / 4, y / 4)) t.pixel(x0 + x, yy + y, c);
            };
            b10_.disegna(t, r.x + 14, y0, "IL TIPO: " + maiuscole_sf(f.classe.scala[2]), tinta::S_NERO);
            sagoma(f.sagoma_alto, r.x + 14, y0 + 18, tinta::S_NERO);
            b7_.disegna(t, r.x + 14, y0 + 18 + f.sagoma_alto.h * 4 + 2, "dall'alto, prua a destra", tinta::S_GRIGIO);
            sagoma(f.sagoma_lato, r.x + 14, y0 + 160, tinta::S_NERO);
            b7_.disegna(t, r.x + 14, y0 + 160 + f.sagoma_lato.h * 4 + 2, "di fianco", tinta::S_GRIGIO);
            b10_.disegna(t, r.x + 320, y0, "OGGETTI FINTI NOTI", tinta::MATITA_ROSSA);
            sagoma(f.esca_alto, r.x + 320, y0 + 18, tinta::GRAFITE + 1);
            colonna(r.x + 320, y0 + 140, f.classe.esche_note, 280, tinta::S_NERO);
            colonna(r.x + 320, y0 + 220, {"Un'esca ha la forma giusta: la tradiscono le tracce nel fango, le ombre, il freddo al termico all'alba, nessuna emissione, nessun mezzo di servizio (docs/05 §5.4; dossier 40 §4.5)."},
                    280, tinta::S_GRIGIO);
            break;
        }
        default: {
            std::vector<std::string> righe;
            righe.push_back("CRITERI D'IDENTIFICAZIONE: devono esserci tutti. In volo si spuntano sulla pagina FASC, poi si dichiara.");
            for (std::size_t i = 0; i < f.classe.criteri.size(); ++i) righe.push_back("  " + std::to_string(i + 1) + ". " + f.classe.criteri[i].testo + ".");
            righe.push_back("");
            righe.push_back("FONTI:");
            for (const FonteFasc& q : f.fonti) {
                if (q.genere == "satellite") righe.push_back("  satellite «Kobalt», " + numero(q.eta_giorni, 0) + " giorni, scala " + numero(q.qualita_m, 1) + " m.");
                else if (q.genere == "carta") righe.push_back("  carta 1:50 000, edizione " + std::to_string(q.anno) + ".");
                else if (q.genere == "agente") righe.push_back("  agente, " + numero(q.eta_giorni, 0) + " giorni, schizzo" + (q.nota.empty() ? std::string(".") : ": «" + q.nota + "»."));
                else righe.push_back("  " + q.nota + ".");
            }
            righe.push_back("");
            righe.push_back("LUCE ALL'ARRIVO, ALLE " + arrivo + ": Sole a " + numero(f.sole_el, 0) + "°" + (f.sole_el > 0.0 ? std::string(" da ") + verso_sf(std::sin(f.sole_az * G_SF), std::cos(f.sole_az * G_SF)) : std::string(" (sotto l'orizzonte)")) +
                            ", Luna " + (f.luna_el > 0.0 ? "a " + numero(f.luna_el, 0) + "°" : std::string("sotto l'orizzonte")) + ".");
            righe.push_back("");
            righe.push_back("Nessun automatismo dice «è lui»: la verità si sa al debriefing (docs/05 §5.4).");
            colonna(r.x + 14, y0, righe, r.w - 30);
            break;
        }
    }
}

void ScenaMissione::foto_identificazione(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const VoloProva& v = *volo_;
    const FascicoloBersaglio& f = v.fascicolo_bersaglio();
    if (!f.c_e) {
        scrivi(t, fo.x + 6, fo.y + 22, "IDENTIFICAZIONE: questa sortita non aveva un bersaglio col suo fascicolo.", 12);
        return;
    }
    b7_.disegna(t, fo.x + 6, fo.y + 4, "IDENTIFICAZIONE: " + maiuscole_sf(f.nome()), tinta::S_NERO);
    // a sinistra la foto del fascicolo, con la verità sopra a matita: dov'era il bersaglio (rosso), dove lo diceva il fascicolo (blu), i punti
    // dichiarati coi loro numeri
    const ImmagineFasc& im = f.satellite;
    const int fx0 = fo.x + 6, fy0 = fo.y + 18;
    constexpr int LF = 192;   // la foto sul foglio, punti
    const double mpp = im.m_px * im.w / LF;
    stampa_sf(t, im, fx0, fy0, LF);
    t.cornice(fx0 - 1, fy0 - 1, LF + 2, LF + 2, tinta::S_NERO);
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
        b7_.disegna(t, fx0, fy0 + LF + 14, "ROSSO: IL BERSAGLIO VERO · BLU: DOVE", tinta::S_GRIGIO);
        b7_.disegna(t, fx0, fy0 + LF + 24, "LO DICEVA IL FASCICOLO · NERO: DICHIARATI", tinta::S_GRIGIO);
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
        for (const std::string& q : a_capo_sf(b7_, carta_sf(s), 410)) {
            b7_.disegna(t, x, y, q, tinta::S_NERO);
            y += 10;
        }
    y += 6;
    b10_.disegna(t, x, y, "REGOLE D'INGAGGIO, SOLO REGISTRATE", tinta::S_NERO);
    y += 14;
    if (v.colpi_roe().empty()) b7_.disegna(t, x, y, "NESSUN COLPO PARTITO", tinta::S_GRIGIO), y += 10;
    for (const ColpoRoe& c : v.colpi_roe()) {
        if (y > fo.y + 390) {
            b7_.disegna(t, x, y, "E ALTRI", tinta::S_GRIGIO);
            break;
        }
        const std::string riga = dm_.orologio(c.t) + " " + maiuscole_sf(c.arma) + ": " + (c.identificazione ? "CON" : "SENZA") + " IDENTIFICAZIONE POSITIVA (" + nome_gradino(c.gradino) + "): " + c.perche +
                                 (c.assistenza ? "; IL NOME DAVA L'ASSISTENZA" : "");
        for (const std::string& q : a_capo_sf(b7_, carta_sf(riga), 410)) {
            if (y > fo.y + 398) break;
            b7_.disegna(t, x, y, q, c.identificazione ? tinta::S_NERO : tinta::MATITA_ROSSA + 1);
            y += 10;
        }
    }
    b7_.disegna(t, destra(fo) - 8, fo.y + 402, "NESSUNA CONSEGUENZA SU ESITO, VOTO O CARRIERA (NODO 107)", tinta::S_GRIGIO, Allinea::destra);
}

}  // namespace prizrak
