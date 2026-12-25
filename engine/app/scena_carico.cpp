// La schermata del carico e dell'interfaccia al decollo (nodo 75; app/carico.hpp): un foglio sul tavolo, fra il briefing e il volo. Si
// arriva dal briefing col bottone in alto o col tasto 0; Invio decolla, Esc torna al briefing. Il mouse cambia una riga cliccando a
// sinistra (indietro) o a destra (avanti) della sua metà; le frecce su e giù scelgono la riga, a sinistra e a destra la cambiano. Il carico
// consigliato della missione è di serie; quel che alla data della missione non è in servizio non si vede
#include <algorithm>
#include <cmath>
#include <filesystem>

#include "disegno_modello.hpp"
#include "fogli.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

bool dentro(const ClicSchermo& c, const Rettangolo& r) { return contiene(r, c.x, c.y); }

constexpr int RIGHE_CARICO = 22;   // tre per baia, colpi e nastro, sette per l'interfaccia, le sottobande del localizzatore (0.77)

std::string in_maiuscolo(std::string s) {
    for (auto& c : s)
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    return s;
}

const char* nome_nastro(const std::string& n) {
    if (n == "misto") return "MISTO: OFZ, OFZ, BR";
    if (n == "alto_esplosivo") return "ALTO ESPLOSIVO: OFZ";
    if (n == "perforante") return "PERFORANTE: BR, BT";
    if (n == "traccianti") return "CON TRACCIANTI: OFZ, OFZT, BR";
    return "?";
}

// le scelte di una baia: vuota, il serbatoio (principali), il «Rakurs» (principali, uno solo; 1.2.0, regola rakurs_106), le armi del lotto alla data
std::vector<std::string> scelte_baia(const VoloProva& v, int baia, Data quando, const CaricoMissione& c) {
    std::vector<std::string> o{""};
    if (v.dati_baie().baie[static_cast<std::size_t>(baia)].principale) o.push_back("serbatoio");
    if (v.dati_baie().baie[static_cast<std::size_t>(baia)].principale && v.regole().rakurs_106) {
        const int gia = baia_rakurs(c);
        if (gia < 0 || gia == baia) o.push_back("rakurs");
    }
    for (auto& id : armi_per_baia(v.armeria(), v.dati_baie(), baia, quando)) o.push_back(std::move(id));
    return o;
}

template <typename T>
int gira(int i, int verso, T n) { return (i + verso + static_cast<int>(n)) % static_cast<int>(n); }

}  // namespace

void ScenaMissione::carico_consigliato_di_serie() {
    const VoloProva& v = *volo_;
    const Data d = data_missione();
    carico_ = carico_consigliato(v.armeria(), v.dati_baie(), d);
    // la missione può dire il suo: sopra quello di serie, riga per riga. Se non è valido alla data, resta quello di serie
    if (!dm_.carico.empty()) {
        const CaricoMissione m = CaricoMissione::da_testo(carico_.in_testo() + dm_.carico);
        if (verifica(m, v.armeria(), v.dati_baie(), d).empty()) carico_ = m;
    }
    // 0.86 (regola voto_086, U7): ai gradini bassi il carico di serie non ha armi. Chi lo cambia è avvisato, non impedito
    if (voto_acceso()) carico_ = carico_per_gradino(carico_, gradino_del_volo());
}

std::string ScenaMissione::avviso_del_carico() const { return voto_acceso() ? avviso_carico(carico_, gradino_del_volo(), volo_->armeria()) : std::string{}; }

std::vector<ScenaMissione::RigaCarico> ScenaMissione::righe_carico() const {
    const VoloProva& v = *volo_;
    const DatiBaie& db = v.dati_baie();
    const Data quando = data_missione();
    std::vector<RigaCarico> o;
    for (std::size_t i = 0; i < 4; ++i) {
        const CaricoBaia& b = carico_.baie[i];
        const DatiBaia& baia = db.baie[i];
        const std::string sez = baia.nome + (baia.principale ? " PRINCIPALE" : " LATERALE");
        const Armeria::Voce* a = b.arma.empty() ? nullptr : v.armeria().trova(b.arma);
        const double kg = massa_baia(b, b.quante, db.carburante, v.armeria(), db);
        o.push_back({sez, baia.nome, b.serbatoio ? "SERBATOIO, " + numero(db.carburante, 0) + " KG DI CARBURANTE" : b.rakurs ? "RAKURS, CONTENITORE DA RICOGNIZIONE" : a ? a->d.nome : "VUOTA", true});
        if (b.rakurs) o.push_back({sez, "QUANTE", numero(kg, 0) + " DI " + numero(baia.massimo, 0) + " KG", false});
        else if (a) o.push_back({sez, "QUANTE", std::to_string(b.quante) + " · " + numero(kg, 0) + " DI " + numero(baia.massimo, 0) + " KG", massimo_in_baia(*a, baia, db) > 1});
        else o.push_back({sez, "QUANTE", b.serbatoio ? numero(kg, 0) + " DI " + numero(baia.massimo, 0) + " KG" : "—", false});
        if (a && a->d.guida == TipoGuida::laser) o.push_back({sez, "CODICE LASER", "K" + std::to_string(b.codice), true});
        else if (a && b.arma == "kh58") o.push_back({sez, "TESTA", "BANDA " + b.testa, true});
        // 0.81: i missili aria-aria dicono da dove partono. Il trapezio delle laterali è parte dell'aereo inventato; l'AKU-470 è vero
        else if (a && a->d.famiglia == "aria_aria") o.push_back({sez, "LANCIATORE", a->d.lanciatore == "trapezio_rotaia" ? "TRAPEZIO A ROTAIA" : "EIETTORE AKU-470", false});
        else o.push_back({sez, "SCELTA", "—", false});
    }
    const bool cannone = cannone_in_servizio(db, quando);
    o.push_back({"CANNONE GSH-301", "COLPI", cannone ? std::to_string(carico_.colpi) + " · " + numero(carico_.colpi * db.cartuccia, 0) + " KG" : "NON ANCORA IN SERVIZIO", cannone});
    o.push_back({"CANNONE GSH-301", "NASTRO", nome_nastro(carico_.nastro), cannone});
    static constexpr const char* GON[] = {"SPENTO", "RILEVAMENTO", "CON LA CORNICE"};
    o.push_back({"INTERFACCIA", "MFD SINISTRO", PAGINE_SINISTRA[static_cast<std::size_t>(interfaccia_.pagina_s)], true});
    o.push_back({"INTERFACCIA", "MFD DESTRO", PAGINE_DESTRA[static_cast<std::size_t>(interfaccia_.pagina_d)], true});
    o.push_back({"INTERFACCIA", "MFD ATTIVO", interfaccia_.mfd_attivo == 0 ? "SINISTRO" : "DESTRO", true});
    o.push_back({"INTERFACCIA", "SCALA DELLA CARTA", std::to_string(interfaccia_.carta_km) + " KM", true});
    o.push_back({"INTERFACCIA", "MINACCE SULLA CARTA", interfaccia_.minacce ? "SÌ" : "NO", true});
    o.push_back({"INTERFACCIA", "GONIOMETRO", GON[std::clamp(interfaccia_.goniometro, 0, 2)], true});
    o.push_back({"INTERFACCIA", "VISTA AL DECOLLO", in_maiuscolo(interfaccia_.vista), true});
    // le due sottobande del localizzatore, montate a terra (nodo 77): servono alla Kh-58
    const auto sb = v.sottobande_localizzatore(carico_);
    o.push_back({"LOCALIZZATORE", "SOTTOBANDE", "1: " + sb[0] + " · 2: " + sb[1], v.regole().guidate_077});
    return o;
}

void ScenaMissione::cambia_riga_carico(int riga, int verso) {
    const VoloProva& v = *volo_;
    const DatiBaie& db = v.dati_baie();
    const Data quando = data_missione();
    if (riga < 0 || riga >= RIGHE_CARICO || verso == 0 || !righe_carico()[static_cast<std::size_t>(riga)].attiva) return;
    if (riga < 12) {
        const int i = riga / 3;
        CaricoBaia& b = carico_.baie[static_cast<std::size_t>(i)];
        const DatiBaia& baia = db.baie[static_cast<std::size_t>(i)];
        if (riga % 3 == 0) {
            const auto scelte = scelte_baia(v, i, quando, carico_);
            const std::string ora = b.serbatoio ? "serbatoio" : b.rakurs ? "rakurs" : b.arma;
            const auto it = std::find(scelte.begin(), scelte.end(), ora);
            const int k = gira(it == scelte.end() ? 0 : static_cast<int>(it - scelte.begin()), verso, scelte.size());
            b = {};
            const std::string& nuova = scelte[static_cast<std::size_t>(k)];
            if (nuova == "serbatoio") b.serbatoio = true;
            else if (nuova == "rakurs") b.rakurs = true;
            else if (const Armeria::Voce* a = nuova.empty() ? nullptr : v.armeria().trova(nuova)) {
                b.arma = nuova;
                b.quante = massimo_in_baia(*a, baia, db);   // una baia si riempie: si toglie a mano
                if (nuova == "kh58" && !db.teste_kh58.empty()) b.testa = db.teste_kh58.front();
            }
        } else if (riga % 3 == 1) {
            if (const Armeria::Voce* a = v.armeria().trova(b.arma)) b.quante = std::clamp(b.quante + verso, 1, massimo_in_baia(*a, baia, db));
        } else if (b.arma == "kh58") {
            const auto& t = db.teste_kh58;
            const auto it = std::find(t.begin(), t.end(), b.testa);
            b.testa = t[static_cast<std::size_t>(gira(it == t.end() ? 0 : static_cast<int>(it - t.begin()), verso, t.size()))];
        } else {
            b.codice = gira(b.codice - 1, verso, db.codici_laser) + 1;
        }
        return;
    }
    switch (riga) {
        case 12: {
            const auto it = std::find(db.colpi.begin(), db.colpi.end(), carico_.colpi);
            carico_.colpi = db.colpi[static_cast<std::size_t>(gira(it == db.colpi.end() ? 0 : static_cast<int>(it - db.colpi.begin()), verso, db.colpi.size()))];
            break;
        }
        case 13: {
            const auto it = std::find(db.nastri.begin(), db.nastri.end(), carico_.nastro);
            carico_.nastro = db.nastri[static_cast<std::size_t>(gira(it == db.nastri.end() ? 0 : static_cast<int>(it - db.nastri.begin()), verso, db.nastri.size()))];
            break;
        }
        case 14: interfaccia_.pagina_s = gira(interfaccia_.pagina_s, verso, PAGINE_SINISTRA.size()); break;
        case 15: interfaccia_.pagina_d = gira(interfaccia_.pagina_d, verso, PAGINE_DESTRA.size()); break;
        case 16: interfaccia_.mfd_attivo = 1 - interfaccia_.mfd_attivo; break;
        case 17: {
            static constexpr int SCALE[] = {10, 20, 40, 80};
            const auto it = std::find(std::begin(SCALE), std::end(SCALE), interfaccia_.carta_km);
            interfaccia_.carta_km = SCALE[gira(it == std::end(SCALE) ? 2 : static_cast<int>(it - std::begin(SCALE)), verso, 4)];
            break;
        }
        case 18: interfaccia_.minacce = !interfaccia_.minacce; break;
        case 19: interfaccia_.goniometro = gira(interfaccia_.goniometro, verso, 3); break;
        case 21: {
            // le coppie ordinate di sottobande diverse, in giro
            std::vector<std::string> coppie;
            for (const auto& a : db.teste_kh58)
                for (const auto& b : db.teste_kh58)
                    if (a != b) coppie.push_back(a + "," + b);
            const auto sb = v.sottobande_localizzatore(carico_);
            const auto it = std::find(coppie.begin(), coppie.end(), sb[0] + "," + sb[1]);
            if (!coppie.empty()) carico_.localizzatore = coppie[static_cast<std::size_t>(gira(it == coppie.end() ? 0 : static_cast<int>(it - coppie.begin()), verso, coppie.size()))];
            break;
        }
        default: {
            const auto it = std::find_if(VISTE_DECOLLO.begin(), VISTE_DECOLLO.end(), [this](const char* q) { return interfaccia_.vista == q; });
            interfaccia_.vista = VISTE_DECOLLO[static_cast<std::size_t>(gira(it == VISTE_DECOLLO.end() ? 0 : static_cast<int>(it - VISTE_DECOLLO.begin()), verso, VISTE_DECOLLO.size()))];
            break;
        }
    }
}

void ScenaMissione::passo_carico(const ComandiBanco& c) {
    if (c.indietro) {
        fase_ = Fase::briefing;
        return;
    }
    if (c.conferma) {
        nuova();
        fase_ = Fase::volo;
        return;
    }
    // le frecce: un passo a ogni pressione, non a ogni fotogramma
    const int dir = c.volo.dir_x * 3 + c.volo.dir_y;
    if (dir != dir_carico_) {
        if (c.volo.dir_y != 0) riga_carico_ = gira(riga_carico_, c.volo.dir_y, RIGHE_CARICO);   // freccia su: la cloche avanti, dir_y −1, la riga sopra
        if (c.volo.dir_x != 0) cambia_riga_carico(riga_carico_, c.volo.dir_x);
    }
    dir_carico_ = dir;
    if (c.clic.tipo != ClicSchermo::Tipo::sinistro) return;
    if (dentro(c.clic, BOTTONE_BRIEFING)) {
        fase_ = Fase::briefing;
        return;
    }
    if (dentro(c.clic, BOTTONE_DECOLLA)) {
        nuova();
        fase_ = Fase::volo;
        return;
    }
    if (dentro(c.clic, BOTTONE_CONSIGLIATO)) {
        carico_consigliato_di_serie();
        interfaccia_ = {};
        return;
    }
    for (int i = 0; i < RIGHE_CARICO; ++i) {
        const Rettangolo r = riga_scheda(i);
        if (!dentro(c.clic, r)) continue;
        riga_carico_ = i;
        cambia_riga_carico(i, c.clic.x < r.x + r.w / 2 ? -1 : 1);
    }
}

namespace {

// il modello 3D d'un'arma dal suo nome nei dati: gli stessi nomi senza trattini bassi; le varianti d'aggancio (ШЛ, ШН) hanno il corpo in comune
std::string modello_dell_arma(const std::string& cartella, const std::string& id) {
    static const std::vector<std::pair<std::string, std::string>> STESSO{{"fab500shl", "fab500sh"}, {"fab500shn", "fab500sh"}, {"ofab250shl", "ofab250sh"}, {"ofab250shn", "ofab250sh"}, {"fab500t", "fab500_m62"},
                                                                         {"zb500gd", "zb500"}, {"zb500sh", "zb500"}, {"zb500shm", "zb500"}};
    for (const auto& [a, m] : STESSO)
        if (a == id) return cartella + "/" + m + ".toml";
    std::vector<std::string> prove{id};
    // «fab500m62» è «fab500_m62», «ofab100120» è «ofab100_120»
    for (std::size_t k = 3; k + 1 < id.size(); ++k) prove.push_back(id.substr(0, k) + "_" + id.substr(k));
    for (const auto& p : prove)
        if (std::filesystem::exists(cartella + "/" + p + ".toml")) return cartella + "/" + p + ".toml";
    return {};
}

}  // namespace

const DisegnoModello& ScenaMissione::disegno_dell_arma(const std::string& id, bool pianta, double punti_m) {
    DisegnoModello& d = disegni_carico_[id + (pianta ? "|p" : "|f") + std::to_string(static_cast<int>(std::lround(punti_m * 100.0)))];
    if (!d.vuoto()) return d;
    const std::string cartella = dati_ + "/modelli";
    std::string f;
    double lungo = 4.0, diametro = 0.62, apertura = 0.62;   // il «Rakurs» non ha un modello: un contenitore liscio che sta nella baia
    if (id == "serbatoio") f = cartella + "/serbatoio_baia.toml";
    else if (const Armeria::Voce* a = volo_->armeria().trova(id)) f = modello_dell_arma(cartella, id), lungo = a->d.lunghezza, diametro = a->d.diametro, apertura = std::max(a->d.apertura, a->d.diametro);
    else if (id != "rakurs") f = cartella + "/" + id + ".toml";
    if (!f.empty() && std::filesystem::exists(f)) {
        d = DisegnoModello::di(Modello::carica(f), pianta ? DisegnoModello::Vista::alto_muso_su : DisegnoModello::Vista::fianco, punti_m);
    } else {
        if (id == "rakurs") apertura = diametro;
        d = DisegnoModello::di_misure(lungo, diametro, apertura, punti_m);
        if (pianta) d = d.in_piedi();
    }
    return d;
}

// La pianta: il velivolo dal suo modello, aperto dove sono le baie, e in ognuna quel che è appeso davvero, alla stessa scala. Ai lati il fianco di ogni
// arma, il peso e quanto manca al limite della baia
void ScenaMissione::disegna_pianta_carico(Tela& t, double dx, double dy) {
    namespace fc = foglio_carico;
    const Rettangolo& p = fc::PIANTA;
    const VoloProva& v = *volo_;
    const DatiBaie& db = v.dati_baie();
    const DisegnoModello& a = disegno_dell_arma("prizrak", true, 14.0);
    if (a.vuoto()) return;
    const int cx = mezzo_x(p), x0 = cx - a.w / 2, y0 = p.y + (p.h - a.h) / 2 + 4;
    const double k = 14.0;
    // l'asse e le corde, a tratto e punto
    for (int y = p.y + 4; y < fondo(p); ++y)
        if (y % 14 < 9 || y % 14 == 11) t.pixel(cx, y, tinta::GRAFITE + 1);
    fogli::stendi(t, a, x0, y0, tinta::FOGLIO, 5.0, 14.6, 5, 15, tinta::GRAFITE + 1, tinta::S_NERO);
    // le quote: l'apertura e la lunghezza, come su un disegno d'officina
    const auto freccia = [&](int xa, int ya, int xb, int yb, const std::string& s) {
        t.linea(xa, ya, xb, yb, tinta::GRAFITE);
        const int ux = (xb > xa) - (xb < xa), uy = (yb > ya) - (yb < ya);
        for (int q = 1; q <= 4; ++q)
            for (int r = -q / 2; r <= q / 2; ++r) t.pixel(xa + ux * q + uy * r, ya + uy * q + ux * r, tinta::GRAFITE), t.pixel(xb - ux * q + uy * r, yb - uy * q + ux * r, tinta::GRAFITE);
        const int w = b7_.misura(s), mx = (xa + xb) / 2, my = (ya + yb) / 2;
        t.rettangolo_pieno(mx - w / 2 - 2, my - 5, w + 4, 10, fogli::tinta8(tinta::FOGLIO + 13));
        b7_.disegna(t, mx, my - 3, s, tinta::GRAFITE, Allinea::centro);
    };
    freccia(x0, fondo(p) - 6, x0 + a.w - 1, fondo(p) - 6, numero(a.w / k, 1) + " M");
    // le baie e, dentro, le armi
    struct Vano {
        Rettangolo r;
        int riga;
    };
    std::array<Vano, 4> vani{};
    for (std::size_t i = 0; i < 4; ++i) {
        const DatiBaia& b = db.baie[i];
        const CaricoBaia& c = carico_.baie[i];
        const int w = static_cast<int>(std::lround(b.misure[1] * k)), h = static_cast<int>(std::lround(b.misure[0] * k));
        const Rettangolo r{cx + static_cast<int>(std::lround(b.y * k)) - w / 2, y0 + static_cast<int>(std::lround(b.x * k)) - h / 2, w, h};
        vani[i] = {r, static_cast<int>(i) * 3};
        for (int y = r.y; y < fondo(r); ++y)
            for (int x = r.x; x < destra(r); ++x) t.pixel(x, y, fogli::sfuma(x, y, blocco::NERI, 1.0 + 1.6 * (x - r.x) / r.w + 0.6 * (y - r.y) / r.h, 1, 3));
        // le ordinate del vano
        for (int y = r.y + 10; y < fondo(r) - 4; y += 14) t.linea_orizzontale(r.x + 1, destra(r) - 2, y, blocco::NERI + 4);
        const std::string id = c.serbatoio ? "serbatoio" : c.rakurs ? "rakurs" : c.arma;
        if (!id.empty()) {
            const DisegnoModello& q = disegno_dell_arma(id, true, k);
            const int n = c.serbatoio || c.rakurs ? 1 : c.quante;
            // quante stanno di fianco, quante in fila, e quante sotto: dalle misure vere
            const int fila = std::max(1, (r.h - 2) / std::max(q.h + 1, 1)), lato = std::max(1, std::min(n, std::max(1, (r.w + q.w / 3) / std::max(q.w, 1))));
            const int posti = std::max(lato * fila, 1);
            t.imposta_ritaglio({r.x + 1, r.y + 1, r.w - 2, r.h - 2});
            for (int j = std::min(n, 3 * posti) - 1; j >= 0; --j) {
                const int strato = j / posti, dentro_strato = std::min(n - strato * posti, posti), col = (j % posti) % lato, rig = (j % posti) / lato;
                const int colonne = std::min(lato, dentro_strato), righe = (dentro_strato + colonne - 1) / colonne;
                const int xc = r.x + r.w * (2 * col + 1) / (2 * colonne) + strato * 3, yc = r.y + r.h * (2 * rig + 1) / (2 * righe) + strato * 3;
                fogli::stendi(t, q, xc - q.w / 2, yc - q.h / 2, fogli::ACCIAIO, strato ? 0.0 : 1.4, strato ? 4.0 : 7.6, 0, 7, fogli::ACCIAIO + (strato ? 1 : 2), blocco::NERI);
            }
            t.togli_ritaglio();
        }
        const bool scelta = riga_carico_ < 12 && riga_carico_ / 3 == static_cast<int>(i);
        t.cornice(r.x, r.y, r.w, r.h, scelta ? tinta::MATITA_ROSSA : tinta::S_NERO);
        if (scelta) t.cornice(r.x - 1, r.y - 1, r.w + 2, r.h + 2, tinta::MATITA_ROSSA);
    }
    // il cannone, sulla spalla sinistra
    const DisegnoModello& g = disegno_dell_arma("gsh301", true, k);
    const int gx = cx + static_cast<int>(std::lround(db.cassetta[1] * k)), gy = y0 + static_cast<int>(std::lround(db.cassetta[0] * k)) - g.h - 6;   // la culatta davanti alla cassetta
    const bool cannone = cannone_in_servizio(db, data_missione()), sul_cannone = riga_carico_ == 12 || riga_carico_ == 13;
    t.rettangolo_pieno(gx - 4, gy - 2, 9, g.h + 16, blocco::NERI + 1);
    fogli::stendi(t, g, gx - g.w / 2, gy, fogli::ACCIAIO, 1.4, 7.0, 0, 7, fogli::ACCIAIO + 2, blocco::NERI);
    if (carico_.colpi > 0 && cannone) {   // la cassetta: tante cartucce d'ottone quante ne porta
        const int n = 1 + carico_.colpi * 5 / 150;
        for (int j = 0; j < n; ++j) t.linea_orizzontale(gx - 3, gx + 3, gy + g.h + 1 + 2 * j, fogli::tinta8(fogli::OTTONE + 5)), t.pixel(gx - 3, gy + g.h + 1 + 2 * j, fogli::tinta8(fogli::RAME + 4));
    }
    t.cornice(gx - 5, gy - 3, 11, g.h + 18, sul_cannone ? tinta::MATITA_ROSSA : tinta::S_NERO);
    // il baricentro: il cerchio a quarti dei disegni, nel punto delle tabelle più quel che sposta il carico
    const int bx = cx + static_cast<int>(std::lround(dy * k)), by = y0 + static_cast<int>(std::lround((db.baricentro_x - dx) * k));
    for (int y = -6; y <= 6; ++y)
        for (int x = -6; x <= 6; ++x) {
            const int q = x * x + y * y;
            if (q <= 40) t.pixel(bx + x, by + y, q > 28 ? tinta::S_NERO : (x < 0) == (y < 0) ? fogli::tinta8(tinta::S_NERO) : fogli::tinta8(tinta::FOGLIO + 15));
        }
    // le schede ai lati: B1 e L1 a sinistra, B2 e L2 a destra, com'è il velivolo visto dall'alto
    const auto scheda = [&](const Rettangolo& r, const Rettangolo& vano, const std::string& titolo, const std::string& nome, const std::string& id, const std::string& quanto, double kg, double massimo, const std::string& nota, bool scelta) {
        const bool a_sinistra = r.x < cx;
        const int colore = scelta ? tinta::MATITA_ROSSA : tinta::GRAFITE;
        // il filo dal vano alla scheda
        const int xs = a_sinistra ? destra(r) + 1 : r.x - 2, ys = r.y + 4, xv = a_sinistra ? vano.x : destra(vano) - 1, yv = std::clamp(ys, vano.y + 4, fondo(vano) - 5);
        const int xg = a_sinistra ? xs + 6 : xs - 6;
        t.linea(xs, ys, xg, ys, fogli::tinta8(colore)), t.linea(xg, ys, xv, yv, fogli::tinta8(colore));
        t.rettangolo_pieno(xv - 1, yv - 1, 3, 3, fogli::tinta8(colore));
        b7_.disegna(t, r.x, r.y, titolo, tinta::MATITA_ROSSA);
        int y = r.y + 12;
        for (const std::string& q : fogli::a_capo_punti(b7_, nome, r.w)) b7_.disegna(t, r.x, y, q, tinta::S_NERO), y += 10;
        y = std::max(y, r.y + 22) + 2;
        if (!id.empty()) {
            const Armeria::Voce* w = v.armeria().trova(id);
            const double lungo = id == "serbatoio" ? 3.6 : id == "rakurs" ? 4.0 : id == "gsh301" ? 1.98 : w ? std::max(w->d.lunghezza, 1.0) : 3.0;
            const DisegnoModello& q = disegno_dell_arma(id, false, std::min((r.w - 2) / lungo, 40.0));
            fogli::stendi(t, q, r.x + (r.w - q.w) / 2, y + std::max(0, (24 - q.h) / 2), fogli::ACCIAIO, 1.6, 7.8, 0, 7, fogli::ACCIAIO + 2, tinta::S_NERO);
            y += std::max(26, q.h + 2);
        }
        if (massimo > 0.0) {
            b7_.disegna(t, r.x, y, quanto, tinta::S_NERO);
            y += 10;
            t.cornice(r.x, y, r.w, 7, tinta::S_NERO);
            const int pieno = std::clamp(static_cast<int>(std::lround((r.w - 2) * kg / massimo)), 0, r.w - 2);
            for (int yy = y + 1; yy < y + 6; ++yy)
                for (int x = 0; x < pieno; ++x) t.pixel(r.x + 1 + x, yy, fogli::sfuma(r.x + 1 + x, yy, tinta::PENNA, 1.8 - 0.25 * (yy - y), 0, 3));
            for (int q = 1; q < 4; ++q) t.linea_verticale(r.x + r.w * q / 4, y + 5, y + 6, tinta::S_NERO);
            y += 10;
        }
        if (!nota.empty())
            for (const std::string& q : fogli::a_capo_punti(b7_, nota, r.w)) b7_.disegna(t, r.x, y, q, tinta::GRAFITE), y += 10;
    };
    static constexpr int LARGA = 104;
    const std::array<Rettangolo, 4> dove{Rettangolo{p.x + 2, p.y + 214, LARGA, 110}, Rettangolo{destra(p) - LARGA - 2, p.y + 214, LARGA, 110}, Rettangolo{p.x + 2, p.y + 6, LARGA, 90}, Rettangolo{destra(p) - LARGA - 2, p.y + 6, LARGA, 90}};
    for (std::size_t i = 0; i < 4; ++i) {
        const CaricoBaia& c = carico_.baie[i];
        const DatiBaia& b = db.baie[i];
        const Armeria::Voce* w = c.arma.empty() ? nullptr : v.armeria().trova(c.arma);
        const double kg = massa_baia(c, c.quante, db.carburante, v.armeria(), db);
        const std::string nome = c.serbatoio ? "SERBATOIO" : c.rakurs ? "RAKURS" : w ? std::to_string(c.quante) + " " + in_maiuscolo(w->d.nome) : "VUOTA";
        const std::string nota = w && w->d.guida == TipoGuida::laser ? "CODICE K" + std::to_string(c.codice) : c.arma == "kh58" ? "BANDA " + c.testa : w ? "NE STANNO " + std::to_string(massimo_in_baia(*w, b, db)) : "";
        scheda(dove[i], vani[i].r, b.nome + (b.principale ? " PRINCIPALE" : " LATERALE"), nome, c.serbatoio ? "serbatoio" : c.rakurs ? "rakurs" : c.arma, numero(kg, 0) + " DI " + numero(b.massimo, 0) + " KG", kg, b.massimo, nota,
               riga_carico_ < 12 && riga_carico_ / 3 == static_cast<int>(i));
    }
    scheda({p.x + 2, p.y + 112, LARGA - 14, 80}, {gx - 5, gy - 3, 11, g.h + 18}, "CANNONE", cannone ? std::to_string(carico_.colpi) + " COLPI" : "NON IN SERVIZIO", "gsh301", numero(carico_.colpi * db.cartuccia, 0) + " KG", carico_.colpi, db.colpi.empty() ? 150.0 : db.colpi.back(), {}, sul_cannone);
}

void ScenaMissione::disegna_carico(Tela& t) {
    namespace fc = foglio_carico;
    const Rettangolo& fo = fc::FOGLIO;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    fogli::foglio(t, fo, 13.4, fogli::Carta::liscia, 52);
    const VoloProva& v = *volo_;
    const DatiBaie& db = v.dati_baie();
    const Data d = data_missione();
    // la metà del disegno è su carta millimetrata, incollata sul foglio del modulo
    const Rettangolo mm{fc::PIANTA.x - 8, fo.y + 12, fc::PIANTA.w + 16, fondo(fc::PIANTA) - fo.y - 8};
    fogli::foglio(t, mm, 14.0, fogli::Carta::millimetrata, 53, true);
    a14_.disegna(t, fo.x + 16, fo.y + 8, "CARICO E INTERFACCIA AL DECOLLO", tinta::S_NERO);
    const std::string quando = in_maiuscolo(dm_.data.empty() ? "17 ottobre 1986" : dm_.data);
    b7_.disegna(t, fo.x + 16, fo.y + 26, fogli::entro(b7_, fogli::maiuscole(dm_.nome) + " · LE ARMI IN SERVIZIO IL " + quando, 448), tinta::GRAFITE);
    b7_.disegna(t, mm.x + 8, mm.y + 8, "T-6S, PIANTA DEL CARICO", tinta::S_NERO);
    b7_.disegna(t, destra(mm) - 8, mm.y + 8, "SOLO BAIE INTERNE", tinta::GRAFITE, Allinea::destra);
    t.linea_orizzontale(mm.x + 8, destra(mm) - 9, mm.y + 18, tinta::GRAFITE);
    const auto righe = righe_carico();
    std::string sezione;
    for (int i = 0; i < static_cast<int>(righe.size()); ++i) {
        const RigaCarico& r = righe[static_cast<std::size_t>(i)];
        const Rettangolo q = riga_scheda(i);
        if (r.sezione != sezione && i) t.linea_orizzontale(q.x, destra(q) - 1, q.y - 1, tinta::GRAFITE + 1);
        if (i == riga_carico_) fogli::riga_scelta(t, q);
        if (r.sezione != sezione) b7_.disegna(t, q.x + 6, q.y + 6, r.sezione, tinta::MATITA_ROSSA);
        sezione = r.sezione;
        b7_.disegna(t, q.x + 106, q.y + 6, r.sezione.starts_with(r.nome + " ") ? std::string("DENTRO") : r.nome, tinta::GRAFITE);
        b7_.disegna(t, q.x + 334, q.y + 6, fogli::entro(b7_, r.valore, 212), fogli::tinta8(r.attiva ? tinta::S_NERO : tinta::GRAFITE + 1), Allinea::centro);
        if (r.attiva) {
            b7_.disegna(t, q.x + 217, q.y + 6, "<", tinta::MATITA_ROSSA + 1);
            b7_.disegna(t, q.x + q.w - 4, q.y + 6, ">", tinta::MATITA_ROSSA + 1, Allinea::destra);
        }
    }
    // i totali: massa al decollo, quel che pesa il carico, dove va il baricentro rispetto al carico di riferimento delle tabelle
    std::array<int, 4> vive{};
    std::array<double, 4> serbatoi{};
    for (std::size_t i = 0; i < 4; ++i) vive[i] = carico_.baie[i].quante, serbatoi[i] = carico_.baie[i].serbatoio ? db.carburante : 0.0;
    const MasseCarico m = masse_carico(carico_, vive, serbatoi, carico_.colpi, v.armeria(), db);
    const DatiAereo& a = v.aereo().dati();
    const double totale = a.vuoto + a.pilota + m.massa + carburante_al_decollo();
    const MasseCarico& rif = v.carico_riferimento();
    const double dx = (m.sx - rif.sx) / totale, dy = (m.sy - rif.sy) / totale;
    disegna_pianta_carico(t, dx, dy);
    // il cartiglio, a doppio filo come sui disegni d'officina
    const Rettangolo& c = fc::CARTIGLIO;
    t.cornice(c.x, c.y, c.w, c.h, tinta::S_NERO), t.cornice(c.x + 2, c.y + 2, c.w - 4, c.h - 4, tinta::S_NERO);
    const std::array<std::array<std::string, 2>, 4> celle{{{"CARICO", numero(m.massa, 0) + " KG"}, {"CARBURANTE", numero(carburante_al_decollo(), 0) + " KG"}, {"AL DECOLLO", numero(totale, 0) + " KG"},
                                                           {"BARICENTRO", numero(dx / a.corda * 100.0, 2, true) + "% · " + numero(dy * 100.0, 1, true) + " CM"}}};
    static constexpr std::array<int, 5> COLONNE{2, 92, 190, 288, 430};
    for (std::size_t i = 0; i < 4; ++i) {
        const int x = c.x + COLONNE[i];
        if (i) t.linea_verticale(x, c.y + 3, c.y + 35, tinta::S_NERO);
        b7_.disegna(t, x + 6, c.y + 8, celle[i][0], tinta::MATITA_ROSSA);
        b10_.disegna(t, x + 6, c.y + 20, celle[i][1], tinta::S_NERO);
    }
    t.linea_orizzontale(c.x + 3, destra(c) - 4, c.y + 35, tinta::S_NERO);
    const std::string err = verifica(carico_, v.armeria(), db, d), avviso = avviso_del_carico();
    int y = c.y + 42;
    // 0.86: il carico contro le regole della notte. Si può decollare lo stesso: ne risponde il voto
    const std::string nota = !err.empty() ? in_maiuscolo(err) : !avviso.empty() ? avviso : "BARICENTRO DAL CARICO DI RIFERIMENTO: IN AVANTI, IN % DELLA CORDA MEDIA; A DESTRA, IN CENTIMETRI. LE ARMI NELLE BAIE SONO ALLA SCALA DEL VELIVOLO.";
    for (const std::string& r : fogli::a_capo_punti(b7_, nota, c.w - 20)) b7_.disegna(t, c.x + 8, y, r, err.empty() && avviso.empty() ? tinta::GRAFITE : tinta::MATITA_ROSSA), y += 11;
    fogli::bottone(t, b7_, BOTTONE_CONSIGLIATO, "CARICO CONSIGLIATO");
    fogli::bottone(t, b7_, BOTTONE_BRIEFING, "TORNA AL BRIEFING: ESC");
    fogli::bottone(t, b7_, BOTTONE_DECOLLA, "DECOLLO: INVIO", tinta::MATITA_ROSSA);
    b7_.disegna(t, (destra(BOTTONE_BRIEFING) + BOTTONE_DECOLLA.x) / 2, BOTTONE_DECOLLA.y + 1, "FRECCE: RIGA E VALORE", tinta::GRAFITE, Allinea::centro);
    b7_.disegna(t, (destra(BOTTONE_BRIEFING) + BOTTONE_DECOLLA.x) / 2, BOTTONE_DECOLLA.y + 12, "CLIC: METÀ SINISTRA O DESTRA", tinta::GRAFITE, Allinea::centro);
}

}  // namespace prizrak
