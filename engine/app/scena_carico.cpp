// La schermata del carico e dell'interfaccia al decollo (nodo 75; app/carico.hpp): un foglio sul tavolo, fra il briefing e il volo. Si
// arriva dal briefing col bottone in alto o col tasto 0; Invio decolla, Esc torna al briefing. Il mouse cambia una riga cliccando a
// sinistra (indietro) o a destra (avanti) della sua metà; le frecce su e giù scelgono la riga, a sinistra e a destra la cambiano. Il carico
// consigliato della missione è di serie; quel che alla data della missione non è in servizio non si vede
#include <algorithm>
#include <cmath>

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

void ScenaMissione::disegna_carico(Tela& t) {
    const Rettangolo& fo = foglio_carico::FOGLIO;
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    ombra_e_foglio(t, foglio_carico::FOGLIO, tinta::FOGLIO + 13);
    const VoloProva& v = *volo_;
    const DatiBaie& db = v.dati_baie();
    const Data d = data_missione();
    a14_.disegna(t, mezzo_x(fo), fo.y + 8, "CARICO E INTERFACCIA AL DECOLLO", tinta::S_NERO, Allinea::centro);
    b7_.disegna(t, mezzo_x(fo), fo.y + 28, in_maiuscolo(dm_.nome) + " · " + in_maiuscolo(dm_.data.empty() ? "17 ottobre 1986" : dm_.data) + ": LE ARMI IN SERVIZIO QUEL GIORNO, SOLO BAIE INTERNE", tinta::GRAFITE, Allinea::centro);
    const auto righe = righe_carico();
    std::string sezione;
    for (int i = 0; i < static_cast<int>(righe.size()); ++i) {
        const RigaCarico& r = righe[static_cast<std::size_t>(i)];
        const Rettangolo q = riga_scheda(i);
        if (i == riga_carico_) t.cornice(q.x, q.y, q.w, q.h, tinta::MATITA_ROSSA);
        if (r.sezione != sezione) b7_.disegna(t, q.x + 4, q.y + 4, r.sezione, tinta::MATITA_ROSSA);
        sezione = r.sezione;
        b7_.disegna(t, q.x + 150, q.y + 4, r.nome, tinta::GRAFITE);
        const std::uint8_t colore = r.attiva ? tinta::S_NERO : tinta::GRAFITE + 2;
        b7_.disegna(t, q.x + 360, q.y + 4, r.valore, colore, Allinea::centro);
        if (r.attiva) {
            b7_.disegna(t, q.x + 250, q.y + 4, "<", tinta::GRAFITE);
            b7_.disegna(t, q.x + q.w - 8, q.y + 4, ">", tinta::GRAFITE, Allinea::destra);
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
    const int yt = riga_scheda(RIGHE_CARICO).y + 6;
    b10_.disegna(t, fo.x + 14, yt, "CARICO " + numero(m.massa, 0) + " KG · AL DECOLLO " + numero(totale, 0) + " KG", tinta::S_NERO);
    b7_.disegna(t, fo.x + 14, yt + 16, "BARICENTRO " + numero(dx / a.corda * 100.0, 2, true) + "% DI C̄ (+ AVANTI) · " + numero(dy * 100.0, 1, true) + " CM (+ A DESTRA)", tinta::S_NERO);
    const std::string err = verifica(carico_, v.armeria(), db, d);
    b7_.disegna(t, fo.x + 14, yt + 28, err.empty() ? "FRECCE: RIGA E VALORE · CLIC A SINISTRA O A DESTRA DI UNA RIGA" : in_maiuscolo(err), err.empty() ? tinta::GRAFITE : tinta::MATITA_ROSSA);
    // 0.86: il carico contro le regole della notte. Si può decollare lo stesso: ne risponde il voto
    if (const std::string avviso = avviso_del_carico(); !avviso.empty()) b7_.disegna(t, mezzo_x(fo), yt + 39, avviso, tinta::MATITA_ROSSA, Allinea::centro);
    const auto bottone = [&](const Rettangolo& r, const std::string& s, std::uint8_t colore) {
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
        t.cornice(r.x, r.y, r.w, r.h, colore);
        b7_.disegna(t, r.x + r.w / 2, r.y + r.h / 2 - 3, s, colore, Allinea::centro);
    };
    bottone(BOTTONE_CONSIGLIATO, "CARICO CONSIGLIATO", tinta::S_NERO);
    bottone(BOTTONE_BRIEFING, "TORNA AL BRIEFING: ESC", tinta::S_NERO);
    bottone(BOTTONE_DECOLLA, "DECOLLO: INVIO", tinta::MATITA_ROSSA);
}

}  // namespace prizrak
