// Gli ordini (1.12.0, nodo 114): a sinistra il registro, a macchina e a righe; a destra il foglio dell'ordine scelto, con la cartina, il compito e le armi
// come li ha battuti il comando, la luce di quel giorno e il carico. E i pezzi che servono anche alla partita veloce e all'addestramento: la cartina e la
// fascia della luce. Solo disegno: i comandi della scheda stanno in scena_missione.cpp

#include <algorithm>
#include <cmath>
#include <numbers>
#include <string>
#include <vector>

#include "fogli.hpp"
#include "luoghi.hpp"
#include "scena_missione.hpp"
#include "sole.hpp"
#include "tavolo.hpp"
#include "testo.hpp"

namespace prizrak {

using fogli::maiuscole;
using fogli::tinta8;

std::vector<std::string> ScenaMissione::punto_dell_ordine(const std::vector<std::string>& righe, const std::string& nome) {
    // «2. Compito: …» e le righe che lo continuano (cominciano con tre spazi), senza il numero
    std::vector<std::string> o;
    for (std::size_t i = 0; i < righe.size(); ++i) {
        const std::size_t p = righe[i].find(". " + nome);
        if (p == std::string::npos || p > 2) continue;
        o.push_back(righe[i].substr(p + 2));
        for (std::size_t k = i + 1; k < righe.size() && righe[k].rfind("   ", 0) == 0; ++k) o.push_back(righe[k].substr(3));
        break;
    }
    return o;
}

CaricoMissione ScenaMissione::carico_consigliato_per(const DatiMissione& d, Gradino g) const {
    const VoloProva& v = *volo_;
    const Data quando = data_da_testo(d.data);
    CaricoMissione c = carico_consigliato(v.armeria(), v.dati_baie(), quando);
    // la missione può dire il suo: sopra quello di serie, riga per riga. Se non è valido alla data, resta quello di serie
    if (!d.carico.empty()) {
        const CaricoMissione m = CaricoMissione::da_testo(c.in_testo() + d.carico);
        if (verifica(m, v.armeria(), v.dati_baie(), quando).empty()) c = m;
    }
    // 0.86 (regola voto_086, U7): ai gradini bassi il carico di serie non ha armi. Chi lo cambia è avvisato, non impedito
    if (opzioni_.regole.voto_086 && opzioni_.regole.conflitto_085 && !d.esercizio.attivo()) c = carico_per_gradino(c, g);
    return c;
}

std::string ScenaMissione::carico_in_parole(const CaricoMissione& c) const {
    std::vector<std::pair<std::string, int>> voci;
    const auto metti = [&](const std::string& n, int q) {
        for (auto& v : voci)
            if (v.first == n) {
                v.second += q;
                return;
            }
        voci.emplace_back(n, q);
    };
    for (const CaricoBaia& b : c.baie) {
        if (b.serbatoio) metti("SERBATOIO DI BAIA", 1);
        else if (b.rakurs) metti("RAKURS", 1);
        else if (const Armeria::Voce* a = b.vuota() ? nullptr : volo_->armeria().trova(b.arma)) metti(maiuscole(a->d.nome), b.quante);
    }
    std::string s;
    for (const auto& [n, q] : voci) s += (s.empty() ? "" : ", ") + std::to_string(q) + " " + n;
    if (c.colpi > 0) s += (s.empty() ? "" : ", ") + std::to_string(c.colpi) + " COLPI";
    return s.empty() ? "NESSUNA ARMA, BAIE VUOTE" : s;
}

// Una cartina: il foglio del terreno, qualche nome, la base e una rotta a matita rossa. Nessuna difesa: quelle stanno sulla carta del briefing, con la loro data
void ScenaMissione::disegna_cartina(Tela& t, FoglioCarta& c, const Rettangolo& r, const std::vector<VoloProva::Punto>& rotta, const std::array<double, 2>& partenza, bool base) {
    const Terreno& ter = volo_->terreno();
    double x0 = partenza[0], x1 = x0, y0 = partenza[1], y1 = y0;
    for (const auto& p : rotta) x0 = std::min(x0, p.x), x1 = std::max(x1, p.x), y0 = std::min(y0, p.y), y1 = std::max(y1, p.y);
    const double m = std::max(0.10 * std::max(x1 - x0, y1 - y0), 3000.0);
    VistaCarta v(ter.ovest(), ter.sud(), ter.est(), ter.nord(), r);
    v.adatta(x0 - m, y0 - m, x1 + m, y1 + m);
    const FoglioCarta::Tinte tinte{tinta::FOGLIO + 14, tinta::FOGLIO + 12, tinta::FOGLIO + 11, tinta::T_PRATO, tinta::T_PRATO_OMBRA, tinta::T_BOSCO, tinta::T_BOSCO_SCURO, tinta::T_BOSCO_BORDO,
                                   tinta::T_ACQUA, tinta::T_ACQUA_LINEA, tinta::T_CITTA, tinta::T_CITTA_SCURA, tinta::T_INDUSTRIA, tinta::S_GRIGIO, tinta::T_ROCCIA, tinta::T_CURVE, tinta::T_CURVE_FORTI, tinta::S_NERO};
    c.prepara(v, ter, volo_->luoghi(), tinte, true, true, curve_lavoro_m(v));
    c.disegna(t, v);
    if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
    t.imposta_ritaglio(r);
    NomiSullaCarta nomi;
    struct Posto {
        int x, y;
    };
    std::vector<Posto> punti;
    for (const auto& p : rotta) {
        Posto q{};
        v.schermo(p.x, p.y, q.x, q.y);
        punti.push_back(q);
        nomi.libero(q.x - 6, q.y - 6, 12, 12);
    }
    Posto da{};
    v.schermo(partenza[0], partenza[1], da.x, da.y);
    for (std::size_t i = 0; i < punti.size(); ++i) {
        const Posto a = i ? punti[i - 1] : da, b = punti[i];
        matita(t, a.x, a.y, b.x, b.y, tinta::MATITA_ROSSA + 1, 1);
        matita(t, a.x + 1, a.y, b.x + 1, b.y, tinta::MATITA_ROSSA + 1, 2, 0.4);
    }
    const auto alone = [&](const Carattere& f, int x, int y, const std::string& s, int colore) { scrivi_chiaro(t, f, x, y, s, tinta8(colore)); };
    for (std::size_t i = 0; i < punti.size(); ++i) {
        const Posto q = punti[i];
        if (rotta[i].nome == "B") {
            for (int k = 0; k < 2; ++k) t.linea(q.x - 5 + k, q.y - 5, q.x + 5 + k, q.y + 5, tinta::MATITA_ROSSA), t.linea(q.x - 5 + k, q.y + 5, q.x + 5 + k, q.y - 5, tinta::MATITA_ROSSA);
            cerchio(t, q.x, q.y, 9, tinta::MATITA_ROSSA);
        } else {
            cerchio(t, q.x, q.y, 3, tinta::MATITA_ROSSA);
        }
        // le sigle corte in corsivo, i nomi lunghi nel carattere delle etichette; un nome che non trova posto si salta, una sigla no
        const bool lungo = rotta[i].nome.size() > 3;
        const Carattere& f = lungo ? b7_ : b10i_;
        const int w = f.misura(rotta[i].nome) + 2, h = lungo ? 9 : 11;
        const std::array<std::array<int, 2>, 6> posti{{{8, -12}, {8, 3}, {-8 - w, -12}, {-8 - w, 3}, {-w / 2, -24}, {-w / 2, 10}}};
        for (std::size_t k = 0; k < posti.size(); ++k) {
            const int x = std::clamp(q.x + posti[k][0], r.x + 2, r.x + r.w - w - 2), y = std::clamp(q.y + posti[k][1], r.y + 2, r.y + r.h - h - 2);
            if (!nomi.libero(x, y, w, h)) continue;
            alone(f, x, y, rotta[i].nome, tinta::MATITA_ROSSA);
            break;
        }
    }
    // la partenza: la pista della Sosna, o la freccia di chi è già in volo
    if (base) {
        t.rettangolo_pieno(da.x - 3, da.y - 3, 7, 7, tinta::MATITA_ROSSA);
        t.rettangolo_pieno(da.x - 1, da.y - 1, 3, 3, tinta8(tinta::FOGLIO + 15));
        const bool gia = std::any_of(rotta.begin(), rotta.end(), [](const auto& p) { return p.nome == "SOSNA"; });
        if (!gia && nomi.libero(da.x + 6, da.y - 5, b7_.misura("SOSNA"), 9)) alone(b7_, std::min(da.x + 6, r.x + r.w - b7_.misura("SOSNA") - 3), da.y - 5, "SOSNA", tinta::MATITA_ROSSA);
    } else {
        cerchio(t, da.x, da.y, 2, tinta::MATITA_ROSSA);
    }
    // i nomi delle città, dalle più grandi; tanti quanti ne stanno
    std::vector<const Luogo*> citta;
    for (const Luogo& l : volo_->luoghi().tutti())
        if (l.tipo == Luogo::Tipo::citta && Luoghi::si_vede(l, v.scala())) citta.push_back(&l);
    std::stable_sort(citta.begin(), citta.end(), [](const Luogo* a, const Luogo* b) { return a->rango < b->rango; });
    for (const Luogo* l : citta) {
        Posto q{};
        v.schermo(l->x, l->y, q.x, q.y);
        const int w = b7_.misura(l->nome);
        if (q.x < r.x + 4 || q.y < r.y + 8 || q.x + 8 + w > r.x + r.w - 2 || q.y > r.y + r.h - 24 || !nomi.libero(q.x - 3, q.y - 6, w + 13, 11)) continue;
        disegna_simbolo(t, *l, q.x, q.y, tinta::S_NERO, tinta::FOGLIO + 14);
        alone(b7_, q.x + 7, q.y - 4, l->nome, tinta::S_NERO);
    }
    // la scala, in basso a destra
    const double km = v.scala() > 400.0 ? 50.0 : v.scala() > 200.0 ? 20.0 : v.scala() > 100.0 ? 10.0 : v.scala() > 50.0 ? 5.0 : 2.0;
    const int l = static_cast<int>(km * 1000.0 / v.scala()), bx = r.x + r.w - l - 8, by = r.y + r.h - 9;
    t.rettangolo_pieno(bx - 4, by - 10, l + 8, 15, tinta8(tinta::FOGLIO + 14));
    t.rettangolo_pieno(bx, by, l / 2, 2, tinta::S_NERO);
    t.cornice(bx, by, l, 2, tinta::S_NERO);
    b7_.disegna(t, bx + l, by - 9, numero(km, 0) + " KM", tinta::S_NERO, Allinea::destra);
    t.togli_ritaglio();
    t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, tinta::S_NERO);
    t.cornice(r.x - 3, r.y - 3, r.w + 6, r.h + 6, tinta::S_NERO);
}

// La fascia della luce: le 24 ore di quel giorno alla Sosna, col colore del cielo, il Sole e la Luna nella loro strada, e l'ora del decollo
void ScenaMissione::disegna_fascia_luce(Tela& t, const Rettangolo& r, int giorno, double ora, bool scritte) {
    constexpr int NOTTE = 203, GIORNO = 224, FUOCO = 208;
    const int oriz = r.y + r.h * 11 / 16;   // l'orizzonte
    const auto alto = [&](double el) { return oriz - static_cast<int>(std::lround(el * (oriz - r.y - 3) / 63.0)); };
    std::vector<double> sole(static_cast<std::size_t>(r.w)), luna(static_cast<std::size_t>(r.w));
    double fase = 0.0;
    for (int x = 0; x < r.w; ++x) {
        const double h = 24.0 * (x + 0.5) / r.w;
        sole[static_cast<std::size_t>(x)] = posizione_sole(giorno, h, BASE_LAT, BASE_LON).el_gradi;
        const PosizioneLuna l = posizione_luna(giorno, h, BASE_LAT, BASE_LON);
        luna[static_cast<std::size_t>(x)] = l.el_gradi, fase = l.fase_gradi;
    }
    for (int x = 0; x < r.w; ++x) {
        const double el = sole[static_cast<std::size_t>(x)];
        for (int y = r.y; y < r.y + r.h; ++y) {
            const int px = r.x + x;
            const double giu = static_cast<double>(y - r.y) / std::max(oriz - r.y, 1);   // 0 in alto, 1 all'orizzonte
            std::uint8_t c;
            if (y >= oriz) {
                const double onda = 1.5 * std::sin(x * 0.11) + 1.2 * std::sin(x * 0.043 + 2.0);
                const double terra = (el > 0.0 ? 5.0 : el > -8.0 ? 3.0 : 1.6) - 1.8 * (y - oriz) / std::max(r.h - (oriz - r.y), 1) + 0.25 * onda;
                c = fogli::sfuma(px, y, tinta::LEGNO, terra, 0, 6);
            } else if (el <= -18.0) {
                c = fogli::sfuma(px, y, NOTTE, giu * 0.7, 0, 1);
                if (rumore(static_cast<std::uint64_t>(x), static_cast<std::uint64_t>(y), 77) < 0.012) c = tinta8(fogli::ACCIAIO + 5);
            } else if (el < -4.0) {
                c = fogli::sfuma(px, y, NOTTE, (el + 18.0) / 14.0 * 3.6 + giu * 1.1, 0, 4);
            } else if (el < 6.0) {
                const double f = (el + 4.0) / 10.0;   // l'alba e il tramonto: il fuoco sta basso
                if (giu > 0.95 - 0.45 * (1.0 - std::abs(el) / 7.0) + (BAYER4[y & 3][px & 3] - 7.5) / 60.0) c = fogli::sfuma(px, y, FUOCO, 5.6 - 3.0 * f - 2.0 * (giu - 0.6), 2, 6);
                else c = fogli::sfuma(px, y, GIORNO, f * 6.0 + giu * 4.0, 0, 15);
            } else {
                c = fogli::sfuma(px, y, GIORNO, 4.0 + std::min(el, 40.0) / 12.0 + giu * 7.0, 0, 15);
            }
            t.pixel(px, y, c);
        }
    }
    t.imposta_ritaglio({r.x, r.y, r.w, oriz - r.y});
    for (int x = 0; x < r.w; x += 3) {
        const double s = sole[static_cast<std::size_t>(x)], l = luna[static_cast<std::size_t>(x)];
        if (l > 0.0) t.pixel(r.x + x, alto(l), tinta8(fogli::ACCIAIO + 6));
        if (s > 0.0) t.pixel(r.x + x, alto(s), tinta8(FUOCO + 1));
    }
    const int xo = std::clamp(static_cast<int>(ora / 24.0 * r.w), 1, r.w - 2);
    const double so = posizione_sole(giorno, ora, BASE_LAT, BASE_LON).el_gradi, lo = posizione_luna(giorno, ora, BASE_LAT, BASE_LON).el_gradi;
    const auto disco = [&](double el, int raggio, int base, double luce, double ombra) {
        const int cy = alto(el);
        for (int y = -raggio; y <= raggio; ++y)
            for (int x = -raggio; x <= raggio; ++x) {
                if (x * x + y * y > raggio * raggio + 1) continue;
                const bool scura = ombra > 0.0 && x > raggio - 2.0 * raggio * ombra;   // la parte senza Sole della Luna
                t.pixel(r.x + xo + x, cy + y, scura ? tinta8(NOTTE + 3) : tinta8(base + static_cast<int>(luce)));
            }
    };
    if (lo > 0.0) disco(lo, 4, fogli::ACCIAIO, 7.0, std::clamp(fase / 180.0, 0.0, 1.0));
    if (so > 0.0) disco(so, 5, FUOCO, 1.0, 0.0);
    t.togli_ritaglio();
    // le tacche ogni 6 ore e il segno del decollo, a matita rossa
    for (int h = 0; h <= 24; h += 3) t.linea_verticale(r.x + std::min(h * r.w / 24, r.w - 1), r.y + r.h - (h % 6 ? 2 : 4), r.y + r.h - 1, tinta8(tinta::FOGLIO + 13));
    for (int y = r.y; y < r.y + r.h; y += 1)
        if (y % 3 != 2) t.pixel(r.x + xo, y, tinta8(tinta::MATITA_ROSSA + 2));
    t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, tinta::S_NERO);
    for (int k = 0; k < 4; ++k) t.linea_orizzontale(r.x + xo - k, r.x + xo + k, r.y - 2 - k, tinta::MATITA_ROSSA);
    if (!scritte) return;
    for (int h = 0; h <= 24; h += 6) {
        const int x = r.x + h * r.w / 24;
        b7_.disegna(t, h == 0 ? r.x : h == 24 ? r.x + r.w : x, r.y + r.h + 4, std::to_string(h), tinta::GRAFITE, h == 0 ? Allinea::sinistra : h == 24 ? Allinea::destra : Allinea::centro);
    }
}

std::string ScenaMissione::luce_in_parole(int giorno, double ora) {
    const double s = posizione_sole(giorno, ora, BASE_LAT, BASE_LON).el_gradi;
    const PosizioneLuna l = posizione_luna(giorno, ora, BASE_LAT, BASE_LON);
    const std::string sole = s >= 0.0 ? "SOLE A " + numero(s, 0) + "°" : s > -6.0 ? "CREPUSCOLO" : s > -18.0 ? "ULTIMO CHIARORE" : "NOTTE";
    const double i = l.fase_gradi;
    const std::string luna = l.el_gradi <= 0.0 ? std::string("SENZA LUNA") : std::string(i < 30.0 ? "LUNA PIENA" : i < 75.0 ? "LUNA GIBBOSA" : i < 105.0 ? "QUARTO DI LUNA" : "FALCE DI LUNA") + " A " + numero(l.el_gradi, 0) + "°";
    return s >= 6.0 ? sole : sole + ", " + luna;
}

void ScenaMissione::disegna_anteprima_ordine(Tela& t) {
    const Rettangolo& fo = ordini::ANTEPRIMA;
    fogli::foglio(t, fo, 12.6, fogli::Carta::macchina, 21);
    if (ordini_.empty()) return;
    const VoceOrdine& o = ordini_[static_cast<std::size_t>(ordine_scelto_)];
    const int x0 = fo.x + 16, x1 = destra(fo) - 16;
    fogli::graffetta(t, x1 - 26, fo.y - 7);
    b10_.disegna(t, x0, fo.y + 10, "№ " + std::to_string(o.ordine), tinta::PENNA + 1);
    a14_.disegna(t, x0, fo.y + 24, fogli::entro(a14_, o.nome, x1 - x0), tinta::S_NERO);
    b7_.disegna(t, x1 - 34, fo.y + 12, fogli::entro(b7_, o.difficolta, 250), tinta::MATITA_ROSSA, Allinea::destra);
    if (!o.foglio) return;
    DatiMissione d = *o.foglio;
    if (stato_.sortite > 0) d.quando(stato_.orologio_h());
    const bool offerto = ordine_offerto(ordine_scelto_);
    const Gradino g = offerto ? situazione_ : d.conflitto.di_serie;
    // la rotta com'è sul foglio. Una batteria spostata si porta dietro il punto B, come nel briefing; dove sarà una colonna in marcia si sa solo lì
    std::vector<VoloProva::Punto> rotta;
    int id = 0;
    for (const auto& p : d.rotta) rotta.push_back({p.nome, p.x, p.y, p.tempo_s, ++id});
    if (d.colonna.empty() && d.luogo.empty() && d.punto_raggio_m <= 0.0)
        if (const auto* q = stato_.spostamento(d.posto.empty() ? std::string("missione") : d.posto))
            for (auto& p : rotta)
                if (p.nome == "B") p.x += q->dx, p.y += q->dy;
    const bool base = d.decollo && !opzioni_.regole.partenza_in_volo;
    std::array<double, 2> da{};
    if (base) volo_->terreno().metri(BASE_LAT, BASE_LON, da[0], da[1]);
    else volo_->terreno().metri(d.partenza[0], d.partenza[1], da[0], da[1]);
    disegna_cartina(t, cartina_ordini_, ordini::CARTINA, rotta, da, base);
    int y = fondo(ordini::CARTINA) + 9;
    // il compito e le armi, a macchina, come sull'ordine
    const std::vector<std::string> righe = d.righe_al_gradino(g);
    int n = 0;
    for (const char* punto : {"Compito", "Armi"})
        for (const std::string& r : punto_dell_ordine(righe, punto)) {
            if (y > fo.y + 326) break;
            scrivi(t, x0, y, r, 300 + static_cast<std::uint64_t>(n++));
            y += 13;
        }
    if (n == 0) b10i_.disegna(t, x0, y, fogli::entro(b10i_, o.sommario, x1 - x0), tinta::GRAFITE), y += 13;
    // la luce: sempre allo stesso posto
    const bool ricognizione = d.ricognizione.attivo && d.giorno_foglio > 0;
    const int giorno = d.giorno_del_volo(ricognizione);
    const double ora = d.ora[0] + d.ora[1] / 60.0;
    int yl = fo.y + 346;
    char oo[8];
    std::snprintf(oo, sizeof oo, "%02d:%02d", d.ora[0], d.ora[1]);
    b10_.disegna(t, x0, yl, "ORE " + std::string(oo), tinta::S_NERO);
    b7_.disegna(t, x1, yl + 2, luce_in_parole(giorno, ora), tinta::S_NERO, Allinea::destra);
    b7_.disegna(t, x0 + 72, yl + 2, maiuscole(d.data.substr(0, d.data.rfind(' '))), tinta::GRAFITE);
    disegna_fascia_luce(t, {x0, yl + 20, x1 - x0, 32}, giorno, ora);
    // il resto: carico, tempo, situazione, che cosa c'è attorno
    int yr = yl + 72;
    const auto riga = [&](const char* nome, const std::string& valore, int colore = tinta::S_NERO) {
        b7_.disegna(t, x0, yr, nome, tinta::MATITA_ROSSA);
        for (const std::string& q : fogli::a_capo_punti(b7_, valore, x1 - x0 - 84)) b7_.disegna(t, x0 + 84, yr, q, tinta8(colore)), yr += 11;
        yr += 1;
    };
    riga("CARICO", carico_in_parole(carico_consigliato_per(d, g)));
    riga("TEMPO", d.regime.empty() ? "QUELLO DEL GIORNO: NEL BRIEFING" : nome_regime(d.regime));
    riga("SITUAZIONE", maiuscole(nome_gradino(g)) + (offerto ? "" : ", QUELLA DEL FOGLIO"));
    riga("AVVERSARIO", maiuscole(nome_qualita(avversario_)) + (d.conflitto.qualita_patto == Qualita::di_linea ? "" : "; IL PATTO " + maiuscole(nome_qualita(d.conflitto.qualita_patto))));
    if (!offerto) riga("OGGI NO", o.conflitto.perche_no(situazione_), tinta::MATITA_ROSSA);
    else if (o.gia_fuori_uso) riga("OBIETTIVO", o.riparato_fra_h < 0.0 ? "FUORI USO: NON LO RIPARANO, SENZA SQUADRE O RICAMBI" : "FUORI USO: LO RIPARANO FRA " + std::to_string(static_cast<int>(std::ceil(o.riparato_fra_h))) + " ORE", tinta::MATITA_ROSSA);
    else riga("REGOLE", std::string(situazione_ == Gradino::guerra_convenzionale ? "GUERRA APERTA" : situazione_ == Gradino::guerra_limitata ? "LA GUERRA NON VA ALLARGATA" : situazione_ == Gradino::crisi ? "CRISI: DA NEGARE" : "IN PACE: DA NEGARE") + (o.altri_siti ? "; TUTTO IL TEATRO ACCESO" : "; SOLO LA DIFESA DELLA MISSIONE"));
}

void ScenaMissione::disegna_scelta(Tela& t) {
    const Rettangolo& fo = ordini::ELENCO;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    // il foglio di sotto, appena girato: il registro ha più pagine
    if (pagine_ordini() > 1) fogli::foglio(t, {fo.x + 4, fo.y + 4, fo.w, fo.h}, 11.0, fogli::Carta::macchina, 3);
    fogli::foglio(t, fo, 13.0, fogli::Carta::macchina, 11);
    a14_.disegna(t, fo.x + 16, fo.y + 12, "ORDINI", tinta::S_NERO);
    b7_.disegna(t, fo.x + 16, fo.y + 34, "REGISTRO DEL REPARTO, T-6S", tinta::GRAFITE);
    // 1.16.1: da che versione continua la guerra, o dov'è quella che non si è letta
    if (!avviso_campagna_.empty()) b7_.disegna(t, fo.x + 16, fo.y + 47, fogli::entro(b7_, avviso_campagna_, fo.w - 32), avviso_rosso_ ? tinta::MATITA_ROSSA : tinta::S_NERO);
    if (dm_.timbro != "PER SERVIZIO") fogli::timbro(t, stampino_, destra(fo) - 16, fo.y + 12, dm_.timbro.empty() ? "SEGЯETISSIMO" : dm_.timbro);
    else fogli::timbro(t, stampino_, destra(fo) - 16, fo.y + 12, "SEGЯETISSIMO");
    {
        // 0.85: la situazione, battuta a macchina in testa al foglio. Si cambia con le frecce o con un clic a sinistra o a destra; sotto lo stato del
        // mondo non si scende, e quando il mondo non lascia scelta la riga lo mostra soltanto
        const Rettangolo& r = RIGA_SITUAZIONE;
        const int minimo = static_cast<int>(situazione_minima()), qui = static_cast<int>(situazione_);
        int offerti = 0;
        for (int i = 0; i < static_cast<int>(ordini_.size()); ++i) offerti += ordine_offerto(i);
        scrivi(t, r.x + 22, r.y, "SITUAZIONE: " + maiuscole(nome_gradino(situazione_)), 85);
        // 0.92: le frecce rosse sono sulla riga che le frecce della tastiera cambiano (su e giù scelgono la riga); sull'altra a matita
        const std::uint8_t freccia_s = riga_testa_ == 0 ? tinta::MATITA_ROSSA : tinta::GRAFITE;
        if (qui > minimo) b10_.disegna(t, r.x + 6, r.y + 2, "<", freccia_s);
        if (qui < N_GRADINI - 1) b10_.disegna(t, r.x + r.w - 6, r.y + 2, ">", freccia_s, Allinea::destra);
        b7_.disegna(t, r.x + r.w - 20, r.y + 4, (minimo == N_GRADINI - 1 ? std::string("È LO STATO DEL MONDO · ") : minimo > 0 ? std::string("NON SOTTO LA CRISI · ") : std::string()) + "ORDINI " + std::to_string(offerti) + " DI " + std::to_string(ordini_.size()),
                    offerti > 0 ? tinta::GRAFITE : tinta::MATITA_ROSSA, Allinea::destra);
    }
    {
        // 0.92 (docs/10 §3.9): l'avversario, battuto a macchina sotto la situazione. Quanto bene lavora la NATO stanotte; il Patto lo dice il foglio
        const Rettangolo& r = RIGA_AVVERSARIO;
        scrivi(t, r.x + 22, r.y, "AVVERSARIO: " + maiuscole(nome_qualita(avversario_)), 92);
        const std::uint8_t freccia = riga_testa_ == 1 ? tinta::MATITA_ROSSA : tinta::GRAFITE;
        if (avversario_ != Qualita::in_addestramento) b10_.disegna(t, r.x + 6, r.y + 2, "<", freccia);
        if (avversario_ != Qualita::scelto) b10_.disegna(t, r.x + r.w - 6, r.y + 2, ">", freccia, Allinea::destra);
        b7_.disegna(t, r.x + r.w - 20, r.y + 4, "COEFFICIENTE DELLA SORTITA " + testo_coefficiente(volo_->dati_qualita().coefficiente_di(avversario_)), tinta::GRAFITE, Allinea::destra);
    }
    // le righe del registro: il filo rosso del margine, i fili grigi fra una e l'altra
    const Rettangolo prima_riga = ordini::riga(0), ultima = ordini::riga(RIGHE_PAGINA_ORDINI - 1);
    for (int k = 0; k <= RIGHE_PAGINA_ORDINI; ++k)
        for (int x = prima_riga.x; x < destra(prima_riga); ++x)
            if (((x + k) & 1) == 0) t.pixel(x, prima_riga.y - 1 + k * ordini::PASSO_RIGA, tinta8(tinta::FOGLIO + 8));
    t.linea_orizzontale(prima_riga.x, destra(prima_riga) - 1, prima_riga.y - 2, tinta::GRAFITE);
    // 0.89.1: si vede una pagina, quella della riga scelta; i tasti 1–8 sono le sue righe
    const int prima = pagina_ordini() * RIGHE_PAGINA_ORDINI, dopo = std::min(prima + RIGHE_PAGINA_ORDINI, static_cast<int>(ordini_.size()));
    for (int i = prima; i < dopo; ++i) {
        const VoceOrdine& o = ordini_[static_cast<std::size_t>(i)];
        const Rettangolo q = riga_ordine(i);
        if (i == ordine_scelto_) fogli::riga_scelta(t, q);
        // la prima missione dell'editor ha sopra un tratto a matita: da lì in giù non sono ordini del gioco
        if (o.dell_editor && (i == 0 || !ordini_[static_cast<std::size_t>(i - 1)].dell_editor))
            for (int xx = q.x + 4; xx < q.x + q.w - 4; xx += 6) t.linea(xx, q.y - 1, std::min(xx + 3, q.x + q.w - 5), q.y - 1, tinta::GRAFITE);
        // 0.85: a questa situazione l'ordine non c'è, e la riga dice perché al posto del sommario; il nome resta, a matita
        const std::string perche_no = o.conflitto.perche_no(situazione_);
        const bool c_e = perche_no.empty();
        b10_.disegna(t, q.x + 6, q.y + 6, testo_riga_ordine(i), c_e ? tinta8(tinta::S_NERO) : tinta8(tinta::GRAFITE + 1));
        b7_.disegna(t, q.x + q.w - 6, q.y + 8, etichetta_ordine(i), c_e ? tinta8(tinta::MATITA_ROSSA) : tinta8(tinta::GRAFITE + 1), Allinea::destra);
        if (!c_e) b7_.disegna(t, q.x + 6, q.y + 24, perche_no, tinta::MATITA_ROSSA);
        else if (o.gia_fuori_uso) b7_.disegna(t, q.x + 6, q.y + 24, o.riparato_fra_h < 0.0 ? "OBIETTIVO FUORI USO: NON LO RIPARANO" : "OBIETTIVO FUORI USO: LO RIPARANO FRA " + std::to_string(static_cast<int>(std::ceil(o.riparato_fra_h))) + " ORE", tinta::MATITA_ROSSA);
        else b10i_.disegna(t, q.x + 6, q.y + 21, sommario_ordine(i), tinta::GRAFITE);
    }
    if (pagine_ordini() > 1) {
        // 0.89.1: la riga della pagina, sotto l'ultima riga. PagSu e PagGiù, o un clic a sinistra o a destra; le frecce rosse dicono dove si può andare
        const Rettangolo& r = RIGA_PAGINA_ORDINI;
        const int p = pagina_ordini(), n = pagine_ordini();
        if (p > 0) b10_.disegna(t, r.x + 6, r.y + 1, "<", tinta::MATITA_ROSSA);
        if (p < n - 1) b10_.disegna(t, r.x + r.w - 6, r.y + 1, ">", tinta::MATITA_ROSSA, Allinea::destra);
        b7_.disegna(t, r.x + r.w / 2, r.y + 3, "PAGINA " + std::to_string(p + 1) + " DI " + std::to_string(n) + " · PAG SU E PAG GIÙ, O CLIC A SINISTRA E A DESTRA", tinta::S_NERO, Allinea::centro);
    }
    // lo stato della guerra: due righe sotto il registro
    int y = fondo(ultima) + 22;
    if (stato_.tensione > 0.0 || stato_.guerra_aperta) {
        const std::string tensione = maiuscole(stato_.guerra_aperta ? std::string("guerra aperta") : std::string("tensione: ") + nome_tensione(stato_.tensione));
        b7_.disegna(t, fo.x + 18, y, tensione, stato_.guerra_aperta || stato_.tensione >= 2.0 ? tinta::MATITA_ROSSA : tinta::S_NERO);
    }
    if (!stato_.vuoto()) {
        DatiMissione adesso;
        adesso.quando(stato_.orologio_h());
        char ora[16];
        std::snprintf(ora, sizeof ora, "%02d:%02d", adesso.ora[0], adesso.ora[1]);
        b7_.disegna(t, destra(fo) - 18, y, maiuscole(adesso.data.substr(0, adesso.data.rfind(' '))) + ", ORE " + ora + " · SORTITE " + std::to_string(stato_.sortite) + " · PRIZRAK " + std::to_string(stato_.macchine_rimaste()) + " DI " + std::to_string(stato_.flotta.size()) + " · PEZZI FUORI USO " + std::to_string(stato_.perdite.size()),
                    stato_.senza_macchine() ? tinta::MATITA_ROSSA : tinta::S_NERO, Allinea::destra);
        b7_.disegna(t, mezzo_x(fo), y + 11, chiede_nuova_guerra_ ? "R ANCORA UNA VOLTA: IL TEATRO TORNA INTATTO" : stato_.senza_macchine() ? "NON RESTA NESSUN PRIZRAK. R: DA CAPO" : "R: LA GUERRA DA CAPO", chiede_nuova_guerra_ ? tinta::MATITA_ROSSA : tinta::GRAFITE, Allinea::centro);
    } else if (ed_messaggio_.empty()) {
        b7_.disegna(t, mezzo_x(fo), y + 6, "NESSUNA SORTITA: IL TEATRO È INTATTO", tinta::GRAFITE, Allinea::centro);
    }
    if (!ed_messaggio_.empty()) b7_.disegna(t, mezzo_x(fo), y + (stato_.vuoto() ? 6 : -10), fogli::entro(b7_, ed_messaggio_, fo.w - 36), tinta::MATITA_ROSSA, Allinea::centro);
    b7_.disegna(t, mezzo_x(fo), fo.y + 488, "FRECCE: SITUAZIONE E AVVERSARIO · NUMERI: ORDINE · INVIO: BRIEFING · ESC: ESCE", tinta::S_NERO, Allinea::centro);
    fogli::bottone(t, b7_, ordini::LIBRETTO, "LIBRETTO: CLIC QUI O TASTO L", tinta::MATITA_ROSSA);   // 1.14.0
    fogli::bottone(t, b7_, RIGA_OPZIONI, "OPZIONI: CLIC QUI O TASTO O", tinta::MATITA_ROSSA);
    fogli::bottone(t, b7_, BOTTONE_VELOCE, "PARTITA VELOCE: 9", tinta::MATITA_ROSSA);
    fogli::bottone(t, b7_, BOTTONE_ADDESTRAMENTO, "ADDESTRAMENTO: A", tinta::MATITA_ROSSA);
    fogli::bottone(t, b7_, BOTTONE_EDITOR, "EDITOR DELL'ORDINE: 0", tinta::MATITA_ROSSA);
    disegna_anteprima_ordine(t);
}

}  // namespace prizrak
