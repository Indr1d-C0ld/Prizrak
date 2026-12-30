// Il debriefing a pagine (0.54): non tutto su un foglio solo. Sommario, eventi con le figurine, profilo di volo, telemetria, radar, prove; sotto, per tutte, la linea del tempo a tacche.
// L'idea delle tacche per gravità e delle figurine viene dal progetto 688; le strisce dei radar sono nostre. Fuori dalla simulazione: si guarda quel che è successo, una volta finito.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "fogli.hpp"
#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

using foglio_debriefing::TEMPO, foglio_debriefing::X_TEMPO, foglio_debriefing::W_TEMPO;   // dove stanno le cose: disposizioni.hpp
constexpr int FIG_W = 304, FIG_H = 168;
constexpr int X_VOTO = foglio_debriefing::DESTRA.w - 32;   // il centro del voto cerchiato
constexpr const char* NOMI_PAGINE[ScenaMissione::PAGINE_DEBRIEFING] = {"SOMMARIO", "EVENTI", "PROFILO", "TELEMETRIA", "RADAR", "PROVE", "FOTO", "FASCICOLO", "VERBALE"};

// 0.96 (D81): a capo sulla larghezza vera del carattere, a parole intere, invece di tagliare la riga byte per byte (che usciva dal foglio, e
// poteva spezzare una lettera accentata). Le continuazioni rientrano di `rientro` pixel: chi disegna le mette più a destra
std::vector<std::string> a_capo_px(const Carattere& f, const std::string& testo, int larghezza, int rientro = 0) {
    std::vector<std::string> out;
    std::string riga;
    std::size_t p = 0;
    while (p <= testo.size()) {
        const std::size_t q = std::min(testo.find(' ', p), testo.size());
        const std::string parola = testo.substr(p, q - p);
        const std::string prova = riga.empty() ? parola : riga + " " + parola;
        const int w = out.empty() ? larghezza : larghezza - rientro;
        if (!riga.empty() && f.misura(prova) > w) {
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

std::string maiuscolo_it(std::string s) {
    for (std::size_t i = 0; i < s.size(); ++i) {
        const auto c = static_cast<unsigned char>(s[i]);
        if (c >= 'a' && c <= 'z') s[i] = static_cast<char>(c - 32);
        else if (c == 0xC3 && i + 1 < s.size() && static_cast<unsigned char>(s[i + 1]) >= 0xA0) s[i + 1] = static_cast<char>(static_cast<unsigned char>(s[i + 1]) - 0x20);
    }
    return s;
}

// i colori dei generi: quelli delle tacche, sul fondo scuro e sul foglio
std::uint8_t colore_genere(GenereEvento g) {
    switch (g) {
        case GenereEvento::rotta: return blocco::NERI + 7;
        case GenereEvento::scoperta: return blocco::AMBRA + 6;
        case GenereEvento::arma: return blocco::HUD + 6;
        case GenereEvento::minaccia: return blocco::SPIE + 2;
        case GenereEvento::danno: return blocco::SPIE + 6;
        case GenereEvento::caccia: return blocco::TURCHESE + 6;
        case GenereEvento::radio: return blocco::TURCHESE + 4;
    }
    return blocco::NERI + 7;
}
const char* nome_genere(GenereEvento g) {
    switch (g) {
        case GenereEvento::rotta: return "ROTTA";
        case GenereEvento::scoperta: return "SCOPERTA";
        case GenereEvento::arma: return "ARMI";
        case GenereEvento::minaccia: return "PERICOLO";
        case GenereEvento::danno: return "DANNI";
        case GenereEvento::caccia: return "CACCIA";
        case GenereEvento::radio: return "RADIO";
    }
    return "";
}

// la stampa d'un fotogramma: 16 grigi sulla rampa delle foto, un punto ogni `riduci` (la media) o ingrandito `volte` a punti interi
void stampa_grigi(Tela& t, const std::vector<std::uint8_t>& grigi, int w, int h, int x, int y, int riduci, int volte = 1) {
    if (grigi.empty()) {
        t.rettangolo_pieno(x, y, w / riduci * volte, h / riduci * volte, tinta::FOTO);
        return;
    }
    for (int yy = 0; yy < h / riduci * volte; ++yy) {
        std::uint8_t* riga = t.riga(y + yy) + x;
        for (int xx = 0; xx < w / riduci * volte; ++xx) {
            int somma = 0;
            for (int a = 0; a < riduci; ++a)
                for (int b = 0; b < riduci; ++b) somma += grigi[static_cast<std::size_t>(yy / volte * riduci + a) * static_cast<std::size_t>(w) + static_cast<std::size_t>(xx / volte * riduci + b)];
            riga[xx] = static_cast<std::uint8_t>(tinta::FOTO + std::min(somma / (riduci * riduci), 15));
        }
    }
}

// la pellicola: il supporto scuro coi bordi appena più chiari, e le perforazioni sopra e sotto
void striscia_pellicola(Tela& t, const Rettangolo& r) {
    fogli::ombra(t, r, 2, tinta::FOGLIO + 6);
    if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
    for (int y = r.y; y < fondo(r); ++y)
        for (int x = r.x; x < destra(r); ++x) t.pixel(x, y, fogli::sfuma(x, y, blocco::NERI, y < r.y + 5 || y >= fondo(r) - 5 ? 1.5 : 0.8, 0, 2));
    for (int x = r.x + 4; x < destra(r) - 6; x += 12) {
        t.rettangolo_pieno(x, r.y + 1, 6, 3, tinta::FOGLIO + 12);
        t.rettangolo_pieno(x, fondo(r) - 4, 6, 3, tinta::FOGLIO + 12);
    }
}

// 0.96: il luogo d'un incidente si dice rispetto a una città che tutti conoscono (la base è segreta, e nessuna delle parti la nomina)
constexpr double ERFURT_LAT = 50.978, ERFURT_LON = 11.029;

}  // namespace

void ScenaMissione::debriefing_prepara() {
    pagina_d_ = evento_d_ = prima_riga_d_ = dir_x_d_ = dir_y_d_ = verbale_riga_d_ = pagina_sommario_d_ = foto_d_ = rullo_d_ = valore_riga_ = 0;
    eventi_d_.clear();
    serie_d_.reset(), finestra_d_ = {0, 1 << 30};
    for (const auto& e : missione_->cronologia(*volo_)) eventi_d_.push_back({e.t, e.testo, classifica_evento(e.testo)});
    // si comincia dall'evento più grave: è quello di cui si vuole sapere
    int gravita = -1;
    for (int i = 0; i < static_cast<int>(eventi_d_.size()); ++i)
        if (eventi_d_[static_cast<std::size_t>(i)].classe.gravita > gravita) gravita = eventi_d_[static_cast<std::size_t>(i)].classe.gravita, evento_d_ = i;
}

void ScenaMissione::debriefing_comandi(const ComandiBanco& c) {
    const int n = static_cast<int>(eventi_d_.size());
    // Sinistra e destra: la pagina. Su e giù: l'evento
    if (c.volo.dir_x != dir_x_d_ && c.volo.dir_x != 0) pagina_d_ = (pagina_d_ + PAGINE_DEBRIEFING + c.volo.dir_x) % PAGINE_DEBRIEFING;
    // 0.84.1: sulla pagina del verbale su e giù scorrono le righe
    if (pagina_d_ == PAGINA_VERBALE && c.volo.dir_y != dir_y_d_ && c.volo.dir_y != 0) verbale_riga_d_ = std::max(verbale_riga_d_ + (c.volo.dir_y > 0 ? -3 : 3), 0);
    // 0.96: sul fascicolo, su e giù scorrono le righe
    if (pagina_d_ == PAGINA_FASCICOLO && c.volo.dir_y != dir_y_d_ && c.volo.dir_y != 0) fascicolo_riga_d_ = std::max(fascicolo_riga_d_ + (c.volo.dir_y > 0 ? -4 : 4), 0);
    // 1.1.0: sulle foto, su e giù il fotogramma, PagSu e PagGiù dieci alla volta
    else if (pagina_d_ == PAGINA_FOTO && rullo_d_ == RULLO_VALORE && c.volo.dir_y != dir_y_d_ && c.volo.dir_y != 0) valore_riga_ = std::max(valore_riga_ + (c.volo.dir_y > 0 ? -3 : 3), 0);   // 1.4.0
    else if (pagina_d_ == PAGINA_FOTO && c.volo.dir_y != dir_y_d_ && c.volo.dir_y != 0) foto_d_ = std::max(foto_d_ + (c.volo.dir_y > 0 ? -1 : 1), 0);
    else if (c.volo.dir_y != dir_y_d_ && c.volo.dir_y != 0 && n > 0) evento_d_ = std::clamp(evento_d_ + (c.volo.dir_y > 0 ? -1 : 1), 0, n - 1);
    dir_x_d_ = c.volo.dir_x, dir_y_d_ = c.volo.dir_y;
    // 0.89.1: sul sommario, PagSu e PagGiù (bersaglio_prima e bersaglio_dopo, che qui non facevano niente) voltano le righe a penna sotto il voto,
    // quando non ci stanno; o un clic a sinistra o a destra della loro riga in fondo al foglio. Su e giù restano l'evento
    if (pagina_d_ == 0 && missione_) {
        const int pagine = static_cast<int>(pagine_sommario().size());
        if (c.bersaglio != 0) pagina_sommario_d_ = std::clamp(pagina_sommario_d_ + c.bersaglio, 0, std::max(pagine - 1, 0));
        const Rettangolo& r = RIGA_PAGINA_SOMMARIO;
        if (pagine > 1 && c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(r, c.clic.x, c.clic.y)) {
            pagina_sommario_d_ = std::clamp(pagina_sommario_d_ + (c.clic.x < r.x + r.w / 2 ? -1 : 1), 0, pagine - 1);
            return;
        }
    }
    if (pagina_d_ == PAGINA_TELEMETRIA) telemetria_comandi(c);   // 1.15.0
    if (pagina_d_ == PAGINA_FOTO && c.bersaglio != 0) foto_d_ = std::max(foto_d_ + 10 * c.bersaglio, 0);
    // 1.2.0: il tasto del canale (il / del tastierino) gira il rullo: il ФКП, poi i tre del «Rakurs», poi l'ELINT
    if (pagina_d_ == PAGINA_FOTO && c.canale && volo_->regole().rakurs_106) rullo_d_ = (rullo_d_ + 1) % rulli_foto(), foto_d_ = 0;   // 1.3.0: e il rullo ID
    // 1.4.0 (regola tavolo_108): sul rullo VAL il tasto 0, o il bottone, riporta al tavolo luminoso
    if (pagina_d_ == PAGINA_FOTO && rullo_d_ == RULLO_VALORE && volo_->regole().tavolo_108 && materiale_del_volo() &&
        (c.mfd_tasto == 9 || (c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(foglio_debriefing::AL_TAVOLO, c.clic.x, c.clic.y)))) {
        apri_rientro(Rientro::tavolo);
        return;
    }
    if (c.clic.tipo != ClicSchermo::Tipo::sinistro) return;
    // 1.2.0: un clic su una linguetta del rullo
    const int ll = larghezza_linguetta_rullo();   // 1.4.0: con sette rulli più strette
    const Rettangolo rulli = in(foglio_debriefing::linguetta_rullo(0, rulli_foto(), ll), 0, 0, ll * rulli_foto(), foglio_debriefing::linguetta_rullo(0, rulli_foto(), ll).h);
    if (pagina_d_ == PAGINA_FOTO && volo_->regole().rakurs_106 && contiene(rulli, c.clic.x, c.clic.y)) {
        const int k = (c.clic.x - rulli.x) / ll;
        if (k != rullo_d_) rullo_d_ = std::clamp(k, 0, rulli_foto() - 1), foto_d_ = 0;
        return;
    }
    // 1.3.0 (regola fascicolo_107): sul rullo ID un clic su una dichiarazione porta al suo fotogramma del ФКП
    if (pagina_d_ == PAGINA_FOTO && rullo_d_ == RULLO_ID && contiene(foglio_debriefing::DICHIARAZIONI, c.clic.x, c.clic.y)) {
        const std::size_t i = static_cast<std::size_t>((c.clic.y - foglio_debriefing::DICHIARAZIONI.y) / foglio_debriefing::PASSO_DICHIARAZIONE);
        if (i < volo_->dichiarazioni().size())
            if (const int k = fotogramma_vicino(volo_->fotogrammi_fkp(), volo_->dichiarazioni()[i].t); k >= 0) rullo_d_ = 0, foto_d_ = k;
        return;
    }
    // 1.1.0: un clic su un fotogramma della striscia lo sceglie
    if (pagina_d_ == PAGINA_FOTO && contiene(foglio_debriefing::MINIATURE, c.clic.x, c.clic.y)) {
        foto_d_ = std::max(foto_d_ + (c.clic.x - foglio_debriefing::MINIATURE.x) / passo_pellicola() - viste_pellicola() / 2, 0);
        return;
    }
    // le linguette
    if (contiene(foglio_debriefing::LINGUETTE, c.clic.x, c.clic.y)) {
        const int k = (c.clic.x - foglio_debriefing::LINGUETTE.x) / foglio_debriefing::PASSO_LINGUETTA;
        if (k >= 0 && k < PAGINE_DEBRIEFING) pagina_d_ = k;
        return;
    }
    // la linea del tempo: l'evento più vicino
    if (c.clic.y >= TEMPO.y && c.clic.y < fondo(TEMPO) && n > 0) {
        const double s = std::clamp(static_cast<double>(c.clic.x - X_TEMPO) / W_TEMPO, 0.0, 1.0) * std::max(missione_->tempo(), 1.0);
        int meglio = 0;
        for (int i = 1; i < n; ++i)
            if (std::abs(eventi_d_[static_cast<std::size_t>(i)].t - s) < std::abs(eventi_d_[static_cast<std::size_t>(meglio)].t - s)) meglio = i;
        evento_d_ = meglio;
        return;
    }
    // l'elenco della pagina degli eventi
    if (pagina_d_ == 1 && contiene(foglio_debriefing::ELENCO, c.clic.x, c.clic.y)) {
        const int r = prima_riga_d_ + (c.clic.y - foglio_debriefing::ELENCO.y) / foglio_debriefing::PASSO_ELENCO;
        if (r >= 0 && r < n) evento_d_ = r;
    }
}

void ScenaMissione::figurine_del_volo() {
    constexpr std::size_t MASSIMO = 400;   // un volo qualsiasi ne ha qualche decina: 50 kB l'una
    const auto guarda = [this](double t, const std::string& testo) {
        const IconaEvento icona = classifica_evento(testo).icona;
        const bool impatto = testo.rfind("IMPATTO", 0) == 0;
        if ((icona == IconaEvento::scena_aereo || icona == IconaEvento::scena_terra) && figurine_.size() + scatti_attesi_.size() < MASSIMO)
            scatti_attesi_.push_back({t, testo, icona, impatti_visti_});
        if (impatto) ++impatti_visti_;
    };
    const auto& ev = missione_->eventi();
    for (; visti_missione_ < ev.size(); ++visti_missione_) guarda(ev[visti_missione_].t, ev[visti_missione_].testo);
    const auto& re = volo_->registro();
    for (; visti_registro_ < re.size(); ++visti_registro_) guarda(re[visti_registro_].t, re[visti_registro_].testo);
    if (scatti_attesi_.empty()) return;
    const ScattoAtteso s = std::move(scatti_attesi_.front());
    scatti_attesi_.pop_front();
    figurine_.try_emplace({s.t, s.testo}, scatta_figurina(s, true));
}

std::vector<std::uint8_t> ScenaMissione::scatta_figurina(const ScattoAtteso& s, bool dal_vivo) {
    Tela foto;
    const int w = FIG_W, h = FIG_H;
    const Rettangolo r{0, 0, w, h};
    const CampioneVolo q = missione_->telemetria_a(s.t);
    const auto& st = volo_->aereo().stato();
    const double ax = dal_vivo ? st.x : q.x, ay = dal_vivo ? st.y : q.y, az = dal_vivo ? st.z : q.z;
    if (s.icona == IconaEvento::scena_terra) {
        // dove è caduta la bomba, o il pezzo del sito col suo nome. Se no, il suolo sotto l'aereo
        const std::string testo = maiuscolo_it(s.testo);
        double cx = ax, cy = ay, cz = q.suolo;
        if (testo.rfind("IMPATTO", 0) == 0 && s.impatto < static_cast<int>(volo_->impatti().size())) {
            const auto& p = volo_->impatti()[static_cast<std::size_t>(s.impatto)];
            cx = p[0], cy = p[1], cz = p[2];
        } else if (const DifesaAerea* d = volo_->difesa()) {
            for (const auto& el : d->elementi())
                if (testo.find(maiuscolo_it(el.nome)) != std::string::npos) {
                    const Istanza& ist = d->istanze()[el.istanza];
                    cx = ist.x, cy = ist.y, cz = ist.z;
                    break;
                }
        }
        volo_->fotografia(foto, r, {cx - 180.0, cy - 220.0, cz + 260.0}, {cx, cy, cz}, 30.0);
    } else if (dal_vivo) {
        volo_->fotografia_aereo(foto, r, ax, ay, az, volo_->aereo().prua(), volo_->aereo().beccheggio(), volo_->aereo().rollio());
    } else {
        volo_->fotografia_aereo(foto, r, ax, ay, az, q.prua, q.becc, q.rollio);
    }
    // stampata a retino, come le foto del briefing
    const Palette& pal = volo_->palette_giorno();
    std::vector<std::uint8_t> pixel(static_cast<std::size_t>(w) * h);
    for (int yy = 0; yy < h; ++yy)
        for (int xx = 0; xx < w; ++xx) {
            const auto c = pal.rgb(foto.at(xx, yy));
            const double l = std::clamp(((0.299 * c[0] + 0.587 * c[1] + 0.114 * c[2]) / 255.0 - 0.05) / 0.8, 0.0, 1.0) * 14.0;
            const int k = static_cast<int>(l);
            pixel[static_cast<std::size_t>(yy) * w + xx] = static_cast<std::uint8_t>(tinta::FOTO + k + ((l - k) * 16.0 > BAYER4[yy & 3][xx & 3] ? 1 : 0));
        }
    return pixel;
}

void ScenaMissione::disegna_figurina(Tela& t, int x, int y, int evento) {
    const int w = FIG_W, h = FIG_H;
    if (evento < 0 || evento >= static_cast<int>(eventi_d_.size())) {
        t.rettangolo_pieno(x, y, w, h, tinta::FOTO + 2);
        return;
    }
    const EventoAnalisi& e = eventi_d_[static_cast<std::size_t>(evento)];
    const IconaEvento icona = e.classe.icona;
    if (icona != IconaEvento::scena_aereo && icona != IconaEvento::scena_terra) {
        disegna_icona(t, x, y, w, h, icona, tinta::FOTO + 2, tinta::FOTO + 14);
        return;
    }
    // Di norma è già scattata in volo. Oltre il massimo, resta il mondo di adesso con l'aereo dov'era
    auto trovata = figurine_.find({e.t, e.testo});
    if (trovata == figurine_.end()) {
        int impatto = 0;
        for (int i = 0; i < evento; ++i) impatto += eventi_d_[static_cast<std::size_t>(i)].testo.rfind("IMPATTO", 0) == 0;
        trovata = figurine_.try_emplace({e.t, e.testo}, scatta_figurina({e.t, e.testo, icona, impatto}, false)).first;
    }
    for (int yy = 0; yy < h; ++yy) std::copy_n(trovata->second.data() + static_cast<std::size_t>(yy) * w, w, t.riga(y + yy) + x);
}

void ScenaMissione::disegna_linea_tempo(Tela& t) {
    fogli::ombra(t, TEMPO, 3);
    if (spia_scritte) spia_scritte->posa(TEMPO.x, TEMPO.y, TEMPO.w, TEMPO.h);
    t.rettangolo_pieno(TEMPO.x, TEMPO.y, TEMPO.w, TEMPO.h, blocco::NERI + 1);
    t.cornice(TEMPO.x, TEMPO.y, TEMPO.w, TEMPO.h, tinta::GRAFITE);
    const double durata = std::max(missione_->tempo(), 1.0);
    b7_.disegna(t, TEMPO.x + 4, TEMPO.y + 3, dm_.orologio(0.0).substr(0, 5), blocco::NERI + 6);
    b7_.disegna(t, destra(TEMPO) - 4, TEMPO.y + 3, dm_.orologio(durata).substr(0, 5), blocco::NERI + 6, Allinea::destra);
    // in fondo, scuro: il suolo passato sotto e la quota, dalla telemetria. Per ritrovarsi nel volo da qualunque pagina
    if (const auto& tel = missione_->telemetria(); !tel.empty()) {
        double z_max = 500.0;
        for (const CampioneVolo& q : tel) z_max = std::max(z_max, static_cast<double>(q.z));
        const int base = fondo(TEMPO) - 8, h = TEMPO.h - 14;
        int prima = -1;
        for (int x = X_TEMPO; x < X_TEMPO + W_TEMPO; ++x) {
            const CampioneVolo q = missione_->telemetria_a((x - X_TEMPO) * durata / (W_TEMPO - 1));
            const int ys = base - static_cast<int>(q.suolo / z_max * h), yq = base - static_cast<int>(q.z / z_max * h);
            for (int y = ys; y <= base; ++y) t.pixel(x, y, y == ys ? blocco::NERI + 3 : blocco::NERI + (BAYER4[y & 3][x & 3] < 9 ? 2 : 1));
            t.linea_verticale(x, std::min(yq, prima < 0 ? yq : prima), std::max(yq, prima < 0 ? yq : prima), blocco::TURCHESE + 2);
            prima = yq;
        }
    }
    // sotto la linea: quando ti avevano. La nostra individuazione, secondo per secondo
    const int y_strisce = fondo(TEMPO) - 6;
    for (const CampioneVolo& q : missione_->telemetria()) {
        if (q.tracce == 0 && q.illuminato == 0) continue;
        const int x = X_TEMPO + static_cast<int>(q.t / durata * (W_TEMPO - 1));
        t.linea_verticale(x, y_strisce, y_strisce + 3, q.illuminato > 0 ? blocco::SPIE + 2 : blocco::AMBRA + 5);
    }
    // i minuti
    for (int m = 1; m * 60.0 < durata; ++m) t.linea_verticale(X_TEMPO + static_cast<int>(m * 60.0 / durata * (W_TEMPO - 1)), TEMPO.y + 1, TEMPO.y + (m % 5 ? 2 : 5), blocco::NERI + (m % 5 ? 4 : 6));
    std::vector<TaccaTempo> tacche;
    for (const EventoAnalisi& e : eventi_d_) tacche.push_back({e.t / durata, colore_genere(e.classe.genere), e.classe.gravita});
    const double ora = eventi_d_.empty() ? -1.0 : eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t / durata;
    disegna_tacche(t, X_TEMPO, TEMPO.y + 2, W_TEMPO, TEMPO.h - 9, tacche, ora, blocco::NERI + 3, blocco::NERI + 5, blocco::NERI + 7);
}

void ScenaMissione::disegna_debriefing(Tela& t) {
    std::copy(legno_.begin(), legno_.end(), t.riga(0));
    if (eventi_d_.empty() && !missione_->eventi().empty()) debriefing_prepara();
    // le linguette, in cima
    for (int i = 0; i < PAGINE_DEBRIEFING; ++i) {
        const bool scelta = i == pagina_d_;
        const Rettangolo r = foglio_debriefing::linguetta(i);
        // le linguette di cartoncino della cartella: la scelta davanti, della carta del foglio; le altre dietro, in ombra
        if (spia_scritte) spia_scritte->posa(r.x, r.y, r.w, r.h);
        const int cima = scelta ? r.y : r.y + 4;
        for (int y = cima; y < fondo(r); ++y) {
            const int taglio = std::max(4 - (y - cima), 0);   // gli angoli smussati
            for (int x = r.x + taglio; x < destra(r) - taglio; ++x) t.pixel(x, y, fogli::sfuma(x, y, tinta::FOGLIO, (scelta ? 13.6 : 9.4) - (scelta ? 0.0 : (y - cima) * 0.10), 6, 15));
        }
        t.linea_orizzontale(r.x + 4, destra(r) - 5, cima, scelta ? tinta::FOGLIO + 15 : tinta::FOGLIO + 12);
        t.linea_verticale(destra(r) - 1, cima + 4, fondo(r) - 1, tinta::FOGLIO + (scelta ? 9 : 5));
        t.linea_verticale(r.x, cima + 4, fondo(r) - 1, tinta::FOGLIO + (scelta ? 15 : 11));
        b7_.disegna(t, mezzo_x(r), cima + 8, NOMI_PAGINE[i], scelta ? tinta::S_NERO : tinta::FOGLIO + 1, Allinea::centro);
    }
    switch (pagina_d_) {
        case 1: pagina_eventi(t); break;
        case 2: pagina_profilo(t); break;
        case 3: pagina_telemetria(t); break;
        case 4: pagina_radar(t); break;
        case 5: pagina_prove(t); break;
        case PAGINA_FOTO: pagina_foto(t); break;
        case PAGINA_FASCICOLO: pagina_fascicolo(t); break;
        case PAGINA_VERBALE: pagina_verbale(t); break;
        default:
            pagina_sommario(t);
            disegna_cartoncini(t);   // 1.14.0: nel posto lasciato libero
            break;
    }
    disegna_linea_tempo(t);
    // chi ha cambiato le regole lo vede scritto: il voto non vale come gli altri
    std::string piede = std::string("SINISTRA E DESTRA: PAGINA · SU E GIÙ: EVENTO · CLIC SULLA LINEA · INVIO: ") + (da_addestramento_ ? "AGLI ESERCIZI" : "NUOVA MISSIONE") + " · R: RIVEDI IL VOLO";
    const std::string libretto = richiamo_libretto();   // 1.14.0: nel gioco in finestra
    if (!libretto.empty()) piede = "FRECCE: PAGINA, EVENTO · INVIO: " + std::string(da_addestramento_ ? "AGLI ESERCIZI" : "NUOVA MISSIONE") + " · R: RIVEDI IL VOLO";
    const std::string q = volo_->regole().avviso();
    if (!q.empty()) piede = q;
    const Rettangolo cartellino{foglio_debriefing::PAGINA.x, foglio_debriefing::Y_PIEDE, foglio_debriefing::PAGINA.w, 14};
    fogli::foglio(t, cartellino, 11.4, fogli::Carta::cartoncino, 40);
    b7_.disegna(t, cartellino.x + 6, cartellino.y + 4, fogli::entro(b7_, piede, cartellino.w - 12 - (libretto.empty() ? 0 : b7_.misura(libretto) + 16)), q.empty() ? tinta::S_NERO : tinta::MATITA_ROSSA);
    if (!libretto.empty()) b7_.disegna(t, destra(cartellino) - 6, cartellino.y + 4, libretto, tinta::S_NERO, Allinea::destra);
}

// 0.89.1 (regola correzione_0891): il richiamo eseguito vale come missione eseguita, e la riga dei tratti dice perché non sono tutti validi:
// «Tratti validi 0 su 1 (richiamata).» A regola spenta, per i nastri di prima, la riga di allora
std::string ScenaMissione::riga_tratti() const {
    const Missione& m = *missione_;
    const std::string r = m.riga_compiti(), perche = m.non_giudicata();
    if (!volo_->regole().correzione_0891 || perche.empty() || m.tratti_validi() >= m.tratti_chiesti()) return r;
    return r.substr(0, r.size() - 1) + " (" + perche + ").";
}

// lo stesso per una missione con le bombe, sulla riga delle bombe, se ci sta: 35 lettere a macchina, da 342 a 622
std::string ScenaMissione::riga_bombe() const {
    const Missione& m = *missione_;
    const auto sc = m.scarti_impatti(*volo_);
    std::string prec = "Bombe: " + std::to_string(volo_->impatti().size());
    for (std::size_t i = 0; i < sc.size(); ++i) prec += (i ? ", " : " a ") + numero(sc[i], 0) + (i + 1 == sc.size() ? " m" : "");
    const std::string perche = m.non_giudicata();
    if (volo_->regole().correzione_0891 && !perche.empty() && m.primari_distrutti() < m.primari_totali() && decodifica_utf8(prec).size() + perche.size() + 4 <= 35)
        prec += " (" + perche + ")";
    return prec + ".";
}

// 0.89.1 (regola correzione_0891): il titolo a macchina sta in 35 lettere (da 342 a 622). «missione «Bersaglio di controllo», № 17» ne ha 39 e
// il numero usciva dal foglio: senza «missione », e se non basta il nome tagliato coi puntini. A regola spenta il titolo di prima
std::string ScenaMissione::titolo_sommario(const std::string& nome, int ordine, bool regola) {
    const std::string n = std::to_string(ordine), pieno = "missione «" + nome + "», № " + n;
    const auto lettere = [](const std::string& x) { return static_cast<int>(decodifica_utf8(x).size()); };
    if (!regola || lettere(pieno) <= 35) return pieno;
    const std::string corto = "«" + nome + "», № " + n;
    if (lettere(corto) <= 35) return corto;
    // le prime k lettere del nome, a caratteri interi
    const int k = 35 - lettere("«...», № " + n);
    std::size_t b = 0;
    for (int c = 0; c < k && b < nome.size(); ++c) {
        ++b;
        while (b < nome.size() && (static_cast<unsigned char>(nome[b]) & 0xC0) == 0x80) ++b;
    }
    return "«" + nome.substr(0, b) + "...», № " + n;
}

// 0.91.1: l'altezza di ogni fase nel sommario, gli stessi conti del disegno: la riga del nome (12), le righe delle misure (10 l'una) e 1
std::vector<int> ScenaMissione::alte_fasi() const {
    std::vector<int> alte;
    const Missione& m = *missione_;
    if (!m.addestramento()) return alte;
    const Esercizio& e = m.esercizio();
    for (std::size_t k = 0; k < e.dati().fasi.size(); ++k) {
        int h = 12;
        if (e.risultati()[k].fatta()) h += 10 * static_cast<int>(a_capo(e.riga_misure(static_cast<int>(k)), 56, 0).size()) + 1;
        alte.push_back(h);
    }
    return alte;
}

// 0.91.1 (D77): le fasi di seguito dalla riga y0; a pagine, una fase che passerebbe FONDO_FASI (2 punti sopra la riga della pagina) va in cima
// alla pagina dopo, e così il voto (esito, voto e voto cerchiato: ALTO_VOTO punti) se non ci sta sotto l'ultima
ScenaMissione::ImpaginaFasi ScenaMissione::impagina_fasi(const std::vector<int>& alte, int y0, bool a_pagine) {
    ImpaginaFasi f;
    f.a_pagine = a_pagine;
    int pagina = 0, y = y0;
    for (const int h : alte) {
        if (a_pagine && y + h > FONDO_FASI && y > (pagina == 0 ? y0 : CIMA_SOMMARIO)) ++pagina, y = CIMA_SOMMARIO;
        f.pagina.push_back(pagina), f.y.push_back(y);
        y += h;
    }
    if (a_pagine && y + ALTO_VOTO > FONDO_FASI && y > (pagina == 0 ? y0 : CIMA_SOMMARIO)) ++pagina, y = CIMA_SOMMARIO;
    f.pagina_voto = pagina, f.y_voto = y;
    return f;
}

// 0.89.1 (D53): le osservazioni a penna sotto il voto. Fino alla 0.89.0 andavano a capo a 32, 38 o 42 lettere e quel che passava il fondo del
// foglio si perdeva (e l'ultima riga scritta toccava la linea del tempo). Ora vanno a capo sulla larghezza vera del corsivo: 282 punti, o 232
// accanto al voto cerchiato; se non ci stanno tutte fino al fondo, si fanno pagine, ognuna con le righe fino a 14 punti sopra la riga della pagina.
// 0.91.1 (D77): anche le fasi di un esercizio vanno a pagine, quando con le misure e il voto non stanno sopra la riga della pagina
// (impagina_fasi). Fino alla 0.91.0 il conto delle pagine guardava solo le righe a penna: le fasi di es17 passavano sotto la riga della pagina,
// e il voto fuori dal foglio
ScenaMissione::Sommario ScenaMissione::impagina_sommario() const {
    const Missione& m = *missione_;
    const int ax = foglio_debriefing::DESTRA.x, x = ax + 8, largo = destra(foglio_debriefing::DESTRA) - 8 - x, vx = ax + X_VOTO, stretto = vx - 19 - 5 - x;
    const std::vector<std::string> oss = m.osservazioni();
    const bool addestra = m.addestramento();
    const bool cerchio = !addestra || !m.esercizio().libero();
    const int y_fasi = foglio_debriefing::CIMA_SOMMARIO + 13 * (addestra ? 7 : 9) + 3;   // sotto i numeri del volo battuti a macchina: nove, sette in un esercizio
    const std::vector<int> alte = alte_fasi();
    // le righe a penna dalla pagina del voto: sotto il voto; sulle pagine dopo, dalla stessa riga (com'era: fasi e voto si ripetono) o dalla
    // cima del foglio (fasi a pagine)
    const auto impagina = [&](const ImpaginaFasi& f, int py, int vy, int y_ultima) {
        std::vector<std::vector<RigaPenna>> pagine(static_cast<std::size_t>(f.pagina_voto) + 1);
        const int y0 = py + 14, y_seguito = f.a_pagine ? CIMA_SOMMARIO + 4 : y0;
        int y_riga = y0;
        bool col_voto = true;   // la pagina col voto cerchiato
        const auto nuova_riga = [&](RigaPenna& r) {
            if (y_riga > y_ultima && (!pagine.back().empty() || f.a_pagine)) pagine.emplace_back(), y_riga = y_seguito, col_voto = !f.a_pagine;
            r.x = x, r.y = y_riga;
            // la riga che sta all'altezza del voto cerchiato si ferma prima: fra la sua cima e i suoi discendenti, e l'ovale di 15 punti di raggio
            r.larghezza = cerchio && col_voto && y_riga + 12 >= vy - 16 && y_riga - 3 <= vy + 16 ? stretto : largo;
            y_riga += 14;
        };
        for (const std::string& o : oss) {
            RigaPenna r;
            nuova_riga(r);
            std::size_t p = 0;
            bool vuota = true;
            while (p <= o.size()) {
                const std::size_t q = std::min(o.find(' ', p), o.size());
                const std::string parola = o.substr(p, q - p);
                p = q + 1;
                if (parola.empty()) continue;
                const std::string prova = vuota ? r.testo + parola : r.testo + " " + parola;
                if (!vuota && b10i_.misura(prova) + 2 > r.larghezza) {
                    pagine.back().push_back(r);
                    r = RigaPenna{};
                    nuova_riga(r);
                    r.testo = " " + parola;   // la continuazione rientra d'uno spazio, come prima
                } else {
                    r.testo = prova;
                }
                vuota = false;
            }
            pagine.back().push_back(r);
        }
        return pagine;
    };
    const auto componi = [&](const ImpaginaFasi& f) {
        Sommario s;
        s.fasi = f;
        s.cerchio = cerchio;
        s.py = addestra ? f.y_voto + 20 : y_fasi + 48;
        s.vy = addestra ? f.y_voto + 26 : y_fasi + 54;
        // tutte fino in fondo al foglio (la cima dell'ultima a 418, i discendenti a 430: il foglio finisce a 434), se ci stanno; se no, a pagine,
        // con l'ultima riga a 404 e sotto la riga della pagina. Con le fasi a pagine le pagine sono almeno quelle delle fasi e del voto
        s.penna = impagina(f, s.py, s.vy, fondo(foglio_debriefing::DESTRA) - 16);
        if (s.penna.size() > 1 || f.pagina_voto > 0) s.penna = impagina(f, s.py, s.vy, RIGA_PAGINA_SOMMARIO_Y - 18);
        return s;
    };
    // com'era dalla 0.89.1: fasi e voto di seguito sulla prima pagina. Resta così se tutto sta nel foglio con una pagina sola, o se con più
    // pagine fasi, voto e la prima riga a penna stanno sopra la riga della pagina
    Sommario s = componi(impagina_fasi(alte, y_fasi, false));
    if (!addestra) return s;
    const int fondo_voto = s.vy + 16;   // il voto cerchiato, 15 punti di raggio
    const bool una = s.penna.size() <= 1 && fondo_voto < fondo(foglio_debriefing::DESTRA) && (s.penna.empty() || s.penna[0].empty() || s.penna[0].back().y <= fondo(foglio_debriefing::DESTRA) - 16);
    const bool sopra = s.penna.size() > 1 && fondo_voto <= FONDO_FASI && !s.penna[0].empty() && s.penna[0].front().y <= RIGA_PAGINA_SOMMARIO_Y - 18;
    if (una || sopra) return s;
    return componi(impagina_fasi(alte, y_fasi, true));
}

std::vector<std::vector<ScenaMissione::RigaPenna>> ScenaMissione::pagine_sommario() const { return impagina_sommario().penna; }

void ScenaMissione::disegna_penna_sommario(Tela& t, const Sommario& so) {
    const auto& pagine = so.penna;
    const int n = static_cast<int>(pagine.size());
    pagina_sommario_d_ = std::clamp(pagina_sommario_d_, 0, std::max(n - 1, 0));
    if (n == 0) return;
    for (const RigaPenna& r : pagine[static_cast<std::size_t>(pagina_sommario_d_)]) scrivi(t, r.x, r.y, r.testo, 0, true);
    if (n > 1) {
        const Rettangolo& r = RIGA_PAGINA_SOMMARIO;
        const int p = pagina_sommario_d_;
        if (p > 0) b10_.disegna(t, r.x + 6, r.y, "<", tinta::MATITA_ROSSA);
        if (p < n - 1) b10_.disegna(t, r.x + r.w - 8, r.y, ">", tinta::MATITA_ROSSA, Allinea::destra);
        b7_.disegna(t, r.x + r.w / 2, r.y + 2, "PAG SU E GIÙ: LE ALTRE RIGHE (" + std::to_string(p + 1) + " DI " + std::to_string(n) + ")", tinta::S_GRIGIO, Allinea::centro);
    }
}

void ScenaMissione::pagina_sommario(Tela& t) {
    const Missione& m = *missione_;
    // la carta col volo previsto e volato
    const Rettangolo& fo = foglio_debriefing::FOGLIO_CARTA;
    const Rettangolo rc = foglio_debriefing::CARTA;
    fogli::foglio(t, fo, 13.4, fogli::Carta::liscia, 41);
    const Terreno& ter = volo_->terreno();
    double xa = bx0_, xb = bx1_, ya = by0_, yb = by1_;
    for (const auto& q : m.traccia()) xa = std::min(xa, q[0]), xb = std::max(xb, q[0]), ya = std::min(ya, q[1]), yb = std::max(yb, q[1]);
    const double sd = std::max((xb - xa) / rc.w, (yb - ya) / rc.h), ld = rc.w * sd, ad = rc.h * sd;
    const double xd = std::clamp((xa + xb - ld) / 2.0, ter.ovest(), std::max(ter.ovest(), ter.est() - ld));
    const double yd = std::clamp((ya + yb - ad) / 2.0, ter.sud(), std::max(ter.sud(), ter.nord() - ad));
    disegna_carta(t, VistaCarta(xd, yd, xd + ld, yd + ad, rc), true);
    // 1.2.0 (regola rakurs_106): le strisce del «Rakurs» sulla carta del volo
    if (!volo_->strisce_rakurs().empty()) {
        const VistaCarta v(xd, yd, xd + ld, yd + ad, rc);
        t.imposta_ritaglio(rc);
        volo_->disegna_strisce_rakurs(t, [&v](double x, double y, int& px, int& py) { v.schermo(x, y, px, py); }, tinta::MATITA_BLU + 3, tinta::MATITA_BLU + 1);
        t.togli_ritaglio();
    }
    // dov'era l'aereo all'evento scelto sulla cronologia: un cerchio a matita rossa col suo filo di mira
    if (!eventi_d_.empty() && !m.telemetria().empty()) {
        const double te = eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t;
        const CampioneVolo q = m.telemetria_a(te);
        int px, py;
        VistaCarta(xd, yd, xd + ld, yd + ad, rc).schermo(q.x, q.y, px, py);
        t.imposta_ritaglio(rc);
        for (const int r : {8, 7, 6}) cerchio(t, px, py, r, r == 7 ? tinta::MATITA_ROSSA : tinta::FOGLIO + 15);
        for (const int v : {-1, 1}) t.linea(px + v * 7, py, px + v * 12, py, tinta::MATITA_ROSSA), t.linea(px, py + v * 7, px, py + v * 12, tinta::MATITA_ROSSA);
        t.togli_ritaglio();
        // l'ora sta nella legenda: sulla carta coprirebbe i nomi
        cerchio(t, fo.x + 424, fo.y + 290, 4, tinta::MATITA_ROSSA);
        b10i_.disegna(t, fo.x + 434, fo.y + 284, "evento, " + dm_.orologio(te), tinta::MATITA_ROSSA);
    }
    b7_.disegna(t, destra(fo) - 12, fo.y + 7, "ANALISI DEL VOLO DEL " + dm_.data.substr(0, dm_.data.find(' ')) + ("." + std::string(dm_.mese_del_volo(data_del_foglio_) < 10 ? "0" : "") + std::to_string(dm_.mese_del_volo(data_del_foglio_)) + "." + std::to_string(dm_.anno_del_volo(data_del_foglio_) % 100)), tinta::S_NERO, Allinea::destra);
    b10i_.disegna(t, fo.x + 14, fo.y + 284, "prevista", tinta::MATITA_ROSSA + 1);
    b10i_.disegna(t, fo.x + 124, fo.y + 284, "volata", tinta::PENNA);
    b10i_.disegna(t, fo.x + 224, fo.y + 284, "scoperto", tinta::MATITA_BLU + 1);
    for (int k = 0; k < 24; k += 8) t.linea(fo.x + 80 + k, fo.y + 291, fo.x + 84 + k, fo.y + 291, tinta::MATITA_ROSSA + 1);
    t.linea(fo.x + 174, fo.y + 291, fo.x + 200, fo.y + 291, tinta::PENNA);
    cerchio(t, fo.x + 300, fo.y + 290, 3, tinta::MATITA_BLU + 1);
    if (!volo_->impatti().empty()) t.rettangolo_pieno(fo.x + 390, fo.y + 289, 3, 3, tinta::S_NERO), b10i_.disegna(t, fo.x + 340, fo.y + 284, "impatti", tinta::S_NERO);
    // il registratore: l'ultima immagine della torretta con una bomba in volo, nel monitor dell'aula
    const Rettangolo rt = foglio_debriefing::REGISTRATORE, &mo = foglio_debriefing::FOGLIO_REGISTRATORE;
    fogli::ombra(t, mo);
    if (spia_scritte) spia_scritte->posa(mo.x, mo.y, mo.w, mo.h);
    for (int yy = mo.y; yy < fondo(mo); ++yy)
        for (int xx = mo.x; xx < destra(mo); ++xx) {
            const int b = std::min(std::min(xx - mo.x, yy - mo.y), std::min(destra(mo) - 1 - xx, fondo(mo) - 1 - yy));
            t.pixel(xx, yy, fogli::sfuma(xx, yy, fogli::ACCIAIO, (xx - mo.x + yy - mo.y < (mo.w + mo.h) / 2 ? 3.8 : 2.2) - (b < 1 || b > 5 ? 1.6 : 0.0), 0, 6));
        }
    const auto& reg = volo_->registrazione();
    if (reg.w > 0) {
        for (int yy = 0; yy < rt.h; ++yy) {
            std::uint8_t* riga = t.riga(rt.y + yy);
            const int sy = std::min(reg.h - 1, yy * reg.h / rt.h);
            for (int xx = 0; xx < rt.w; ++xx) riga[rt.x + xx] = reg.pixel[static_cast<std::size_t>(sy) * reg.w + std::min(reg.w - 1, xx * reg.w / rt.w)];
        }
        const std::string q = "REG. TV · " + dm_.orologio(reg.t);
        t.rettangolo_pieno(rt.x, fondo(rt) - 12, rt.w, 12, blocco::AMBRA);
        b7_.disegna(t, rt.x + rt.w / 2, fondo(rt) - 9, q, blocco::AMBRA + 7, Allinea::centro);
    } else {
        for (int yy = 0; yy < rt.h; ++yy) t.linea_orizzontale(rt.x, destra(rt) - 1, rt.y + yy, blocco::AMBRA + (yy % 3 == 0 ? 1 : 0));   // le righe del monitor acceso senza segnale
        t.rettangolo_pieno(rt.x + 30, mezzo_y(rt) - 8, rt.w - 60, 15, blocco::AMBRA);
        b7_.disegna(t, rt.x + rt.w / 2, mezzo_y(rt) - 4, "NESSUNA REGISTRAZIONE", blocco::AMBRA + 5, Allinea::centro);
    }
    // quanto tempo a ogni altezza sul suolo: la telemetria ha un campione al secondo
    {
        const Rettangolo& fq = foglio_debriefing::FOGLIO_QUOTE;
        fogli::foglio(t, fq, 14.0, fogli::Carta::quadretti, 46);
        fogli::sezione(t, b7_, fq.x + 8, fq.y + 6, destra(fq) - 8, "TEMPO PER ALTEZZA SUL SUOLO");
        static constexpr double FASCE[8] = {-1e9, 50.0, 100.0, 150.0, 300.0, 600.0, 1500.0, 1e9};
        static constexpr const char* NOMI[7] = {"SOTTO 50 M", "50–100", "100–150", "150–300", "300–600", "600–1500", "OLTRE 1500"};
        std::array<int, 7> conta{};
        for (const CampioneVolo& q : m.telemetria())
            for (std::size_t k = 0; k < 7; ++k)
                if (q.z - q.suolo >= FASCE[k] && q.z - q.suolo < FASCE[k + 1]) ++conta[k];
        const int massimo = std::max(*std::max_element(conta.begin(), conta.end()), 1);
        for (int k = 6; k >= 0; --k) {   // in alto le quote alte
            const int yq = fq.y + 21 + (6 - k) * 14, x_barra = fq.x + 72, wb = 104, l = conta[static_cast<std::size_t>(k)] * wb / massimo;
            b7_.disegna(t, x_barra - 4, yq, NOMI[k], tinta::S_GRIGIO, Allinea::destra);
            for (int yy = yq - 1; yy < yq + 9; ++yy)
                for (int xx = x_barra; xx < x_barra + l; ++xx) t.pixel(xx, yy, fogli::sfuma(xx, yy, k <= 3 ? tinta::MATITA_BLU : tinta::GRAFITE, 1.9 - (yy - yq) * 0.10, 0, 3));
            t.linea_verticale(x_barra, yq - 2, yq + 10, tinta::S_NERO);
            b7_.disegna(t, destra(fq) - 8, yq, minuti_secondi(conta[static_cast<std::size_t>(k)]), conta[static_cast<std::size_t>(k)] ? tinta::S_NERO : tinta::S_GRIGIO, Allinea::destra);
        }
    }
    // i numeri del volo, battuti a macchina
    const int ax = foglio_debriefing::DESTRA.x, ay = foglio_debriefing::DESTRA.y;
    const int x1 = destra(foglio_debriefing::DESTRA) - 8;
    fogli::foglio(t, foglio_debriefing::DESTRA, 12.8, fogli::Carta::macchina, 42);
    scrivi(t, ax + 8, ay + 6, "ANALISI DEL VOLO", 1);
    const bool addestra = m.addestramento();
    if (conflitto_acceso()) {
        // 0.85: il gradino con cui si è volato, accanto al titolo
        std::string g = nome_gradino(gradino_del_volo());
        for (auto& ch : g) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        // 0.92 (regola qualita_092): sotto, la qualità della NATO con cui si è volato; le due righe salgono di quattro punti. A regola spenta come prima
        const bool q92 = volo_->regole().qualita_092 && !addestra;
        b7_.disegna(t, x1, ay + (q92 ? 5 : 9), "IN " + g, tinta::S_NERO, Allinea::destra);   // «ANALISI DEL VOLO … IN GUERRA LIMITATA»: con «SITUAZIONE:» toccava il titolo
        if (q92) {
            std::string a = nome_qualita(volo_->qualita_nato());
            for (auto& ch : a) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
            b7_.disegna(t, x1, ay + 14, "AVVERSARIO " + a, tinta::S_NERO, Allinea::destra);
        }
    }
    scrivi(t, ax + 8, ay + 22, !addestra ? titolo_sommario(dm_.nome, dm_.ordine, volo_->regole().correzione_0891) : m.esercizio().libero() ? std::string("volo libero") : "№ " + std::to_string(dm_.ordine) + ", «" + dm_.nome + "»", 2);
    // 1.9.0 (nodo 117): gli stessi numeri del libretto (fatti_sortita.cpp)
    const auto& tel = m.telemetria();
    const NumeriTraccia nt = numeri_traccia(tel);
    // 0.91.1: l'impaginazione del foglio, e la pagina che si vede. Con le fasi a pagine i numeri del volo stanno sulla prima
    const Sommario so = impagina_sommario();
    pagina_sommario_d_ = std::clamp(pagina_sommario_d_, 0, std::max(static_cast<int>(so.penna.size()) - 1, 0));
    const int pag = pagina_sommario_d_;
    const bool numeri_qui = !so.fasi.a_pagine || pag == 0;
    int y = ay + 42;
    const auto voce = [&](const std::string& a, const std::string& b, std::uint64_t seme) {
        if (numeri_qui) {
            scrivi(t, ax + 8, y, a, seme);
            b7_.disegna(t, x1, y + 2, b, tinta::S_NERO, Allinea::destra);
            for (int x = ax + 14 + 8 * static_cast<int>(decodifica_utf8(a).size()); x < x1 - b7_.misura(b) - 4; x += 4) t.pixel(x, y + 8, tinta::GRAFITE + 1);   // i puntini della macchina
        }
        y += 13;
    };
    const double n = std::max(static_cast<double>(tel.size()), 1.0);
    voce("Durata", minuti_secondi(m.tempo()), 20);
    voce("Percorsi", numero(nt.km, 0) + " KM", 21);
    voce("Sul suolo: media", numero(nt.somma_agl / n, 0) + " M", 22);
    voce("Sul suolo: minima", numero(tel.empty() ? 0.0 : nt.min_agl, 0) + " M", 23);
    if (!addestra) voce("Sotto 300 e 150 m", minuti_secondi(nt.sotto300) + "  " + minuti_secondi(nt.sotto150), 24);
    voce("Velocità massima", numero(nt.v_max * 3.6, 0) + " KM/H  M " + numero(nt.mach_max, 2), 25);
    voce("Fattore di carico", numero(nt.g_min, 1) + " / " + numero(nt.g_max, 1) + " G", 26);
    if (!addestra) voce("In traccia", minuti_secondi(nt.in_traccia), 27);
    voce("Carb. al rientro", numero(m.carburante_finale(), 0) + " KG", 28);
    y += 3;
    if (addestra) {
        // la scheda dell'esercizio: ogni fase col suo voto, e sotto lo scarto peggiore di ogni misura. 0.91.1: ognuna al suo posto e sulla sua
        // pagina (impagina_sommario), e così l'esito e il voto
        const Esercizio& e = m.esercizio();
        for (std::size_t k = 0; k < e.dati().fasi.size(); ++k) {
            if (so.fasi.a_pagine && so.fasi.pagina[k] != pag) continue;
            int yf = so.fasi.y[k];
            const auto& r = e.risultati()[k];
            scrivi(t, ax + 8, yf, std::to_string(k + 1) + ". " + e.dati().fasi[k].nome, 310 + k);
            b7_.disegna(t, x1, yf + 2, r.fatta() ? std::to_string(r.voto()) : "—", r.fatta() && r.voto() > 2 ? tinta::S_NERO : tinta::MATITA_ROSSA, Allinea::destra);
            yf += 12;
            if (r.fatta())
                for (const std::string& riga : a_capo(e.riga_misure(static_cast<int>(k)), 56, 0)) b7_.disegna(t, ax + 20, yf, riga, tinta::GRAFITE), yf += 10;
        }
        disegna_penna_sommario(t, so);   // 0.89.1: a capo sulla larghezza vera, e a pagine se non ci stanno
        if (so.fasi.a_pagine && so.fasi.pagina_voto != pag) return;
        scrivi(t, ax + 8, so.fasi.y_voto + 2, std::string("Esito: ") + nome_esito(m.esito()) + ".", 303);
        // 0.91: l'esercizio annullato dal comando e obbedito non si giudica
        scrivi(t, ax + 8, so.py, e.libero() ? std::string("Voto: nessuno.") : m.esercizio_annullato() ? std::string("Non giudicato: annullato dal comando.") : std::string("Voto: ") + m.giudizio() + ".", 0, true);
        if (e.libero() || m.esercizio_annullato()) return;
        const int vx = ax + X_VOTO, vy = so.vy;
        for (int k = 0; k < 24; ++k) {
            const double a = 2.0 * std::numbers::pi * k / 24;
            t.pixel(vx + static_cast<int>(std::lround(19 * std::cos(a))), vy + static_cast<int>(std::lround(15 * std::sin(a))), tinta::MATITA_ROSSA);
        }
        a14_.disegna(t, vx, vy - 7, std::to_string(m.voto()), tinta::MATITA_ROSSA, Allinea::centro);
        return;
    }
    if (m.ha_compiti()) {
        // 0.87: un compito senza bombe. I tratti al posto dei bersagli, e quanti radar hanno visto: la tabella sta alla pagina RADAR
        int radar_visto = 0;
        std::vector<std::string> visti;
        for (const RigaDistanze& r : m.distanze())
            if (r.visto() && std::find(visti.begin(), visti.end(), r.radar) == visti.end()) visti.push_back(r.radar), ++radar_visto;
        scrivi(t, ax + 8, y, "Radar che hanno visto: " + std::to_string(radar_visto) + ".", 300);
        scrivi(t, ax + 8, y + 14, riga_tratti(), 301);
    } else {
    scrivi(t, ax + 8, y, riga_bombe(), 300);
    if (m.ricognizione() && m.giudizio_ricognizione()) {
        // 1.5.0: una ricognizione non ha bersagli fuori uso: la traccia tenuta e la parte del valore pieno
        const GiudizioRicognizione& g = *m.giudizio_ricognizione();
        scrivi(t, ax + 8, y + 14, "Traccia tenuta " + std::to_string(static_cast<int>(g.traccia_s + 0.5)) + " s; valore il " + std::to_string(static_cast<int>(g.parte * 100.0 + 0.5)) + " %.", 301);
    } else {
        scrivi(t, ax + 8, y + 14, dm_.nome_primari + " fuori uso " + std::to_string(m.primari_distrutti()) + " su " + std::to_string(m.primari_totali()) + "; radar " + std::to_string(m.secondari_distrutti()) + ".", 301);
    }
    }
    scrivi(t, ax + 8, y + 28, std::string("Esito: ") + nome_esito(m.esito()) + ".", 303);
    // 0.86: il coefficiente della sortita (U6): 1 con l'avversario di linea, 0 con regole di volo non standard. Oggi si mostra soltanto
    // 0.92 (regola qualita_092): il coefficiente viene dalla qualità della NATO (detta in testa, sotto il gradino). A regola spenta 1 o 0
    if (const auto& q = m.giudizio_del_gradino())
        b7_.disegna(t, x1, y + 30, "COEFFICIENTE DELLA SORTITA " + (volo_->regole().qualita_092 ? testo_coefficiente(q->coefficiente) : std::string(q->coefficiente > 0.0 ? "1" : "0")),
                    q->coefficiente > 0.0 ? tinta::S_NERO : tinta::MATITA_ROSSA, Allinea::destra);
    // il giudizio a penna e il voto cerchiato; sotto le osservazioni. 0.89.1 (D53): a capo sulla larghezza vera del corsivo, più corte accanto
    // al voto cerchiato, e a pagine quando non ci stanno fino al fondo del foglio (PagSu e PagGiù). Dalla 0.86 alla 0.89.0 andavano a capo a 32 e
    // 38 lettere, prima a 42, e quel che passava il fondo si perdeva
    scrivi(t, ax + 8, so.py, std::string("Voto: ") + m.giudizio() + ".", 0, true);   // y + 48, e il voto cerchiato a y + 54
    disegna_penna_sommario(t, so);
    const int vx = ax + X_VOTO, vy = so.vy;
    for (int k = 0; k < 24; ++k) {
        const double a = 2.0 * std::numbers::pi * k / 24;
        t.pixel(vx + static_cast<int>(std::lround(19 * std::cos(a))), vy + static_cast<int>(std::lround(15 * std::sin(a))), tinta::MATITA_ROSSA);
    }
    a14_.disegna(t, vx, vy - 7, std::to_string(m.voto()), tinta::MATITA_ROSSA, Allinea::centro);
}

void ScenaMissione::pagina_eventi(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::FOGLIO_EVENTO;
    const int n = static_cast<int>(eventi_d_.size());
    fogli::foglio(t, fo, 13.2, fogli::Carta::liscia, 43);
    // la figurina: la scena, se si vede qualcosa; se no l'icona
    t.cornice(fo.x + 7, fo.y + 7, FIG_W + 2, FIG_H + 2, tinta::GRAFITE);
    disegna_figurina(t, fo.x + 8, fo.y + 8, evento_d_);
    fogli::graffetta(t, fo.x + 24, fo.y + 1);
    const auto& tel = missione_->telemetria();
    if (n > 0) {
        const EventoAnalisi& e = eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, n - 1))];
        // l'aereo in quel momento, accanto alla figurina
        const CampioneVolo q = missione_->telemetria_a(e.t);
        int y = fo.y + 10;
        const int xd = fo.x + FIG_W + 22, x1 = destra(fo) - 12;
        fogli::sezione(t, b7_, xd, y, x1, "IN QUEL MOMENTO");
        y += 16;
        const auto dato = [&](const std::string& nome, const std::string& valore) {
            b7_.disegna(t, xd, y, nome, tinta::S_GRIGIO);
            b7_.disegna(t, x1, y, valore, tinta::S_NERO, Allinea::destra);
            for (int x = xd; x < x1; x += 3) t.pixel(x, y + 9, tinta::FOGLIO + 9);
            y += 13;
        };
        dato("QUOTA", numero(q.z, 0) + " M");
        dato("S/SUOLO", numero(q.z - q.suolo, 0) + " M");
        dato("VI", numero(q.ias * 3.6, 0) + " KM/H");
        dato("MACH", numero(q.mach, 2));
        dato("PRUA", numero(q.prua, 0) + "°");
        dato("ROLLIO", numero(q.rollio, 0) + "°");
        dato("CARICO", numero(q.nz, 1) + " G");
        dato("CARB.", numero(q.carb, 0) + " KG");
        dato("RADAR", std::to_string(q.tracce) + " IN TRACCIA");
        dato("ILLUMIN.", std::to_string(q.illuminato));
        dato("BERYOZA", std::to_string(q.minacce) + " CONTATTI");
        y = fo.y + 184;
        scrivi(t, fo.x + 8, y, std::to_string(evento_d_ + 1) + " di " + std::to_string(n) + "   " + dm_.orologio(e.t), 7);
        y += 16;
        for (const std::string& riga : a_capo(e.testo, 58, 1)) {
            if (y < fo.y + 240) scrivi(t, fo.x + 8, y, riga, 8 + static_cast<std::uint64_t>(y - fo.y));
            y += 13;
        }
        // quanto è grave
        y = fo.y + 244;
        b7_.disegna(t, fo.x + 8, y, nome_genere(e.classe.genere), tinta::S_NERO);
        t.cornice(fo.x + 78, y, fo.w - 90, 7, tinta::GRAFITE);
        t.rettangolo_pieno(fo.x + 79, y + 1, static_cast<int>((fo.w - 92) * e.classe.gravita / 100.0), 5, e.classe.gravita >= 70 ? tinta::MATITA_ROSSA + 1 : e.classe.gravita >= 50 ? tinta::MATITA_BLU + 1 : tinta::GRAFITE + 1);
        // il minuto prima e il minuto dopo: tre grandezze sullo stesso asse, e sotto le tacche degli altri eventi
        const Rettangolo g = in(fo, 44, 276, fo.w - 56, 130);
        fogli::sezione(t, b7_, fo.x + 8, fo.y + 260, destra(fo) - 12, "IL MINUTO PRIMA E IL MINUTO DOPO");
        const double t0 = e.t - 60.0, t1 = e.t + 60.0;
        const auto x_di = [&](double s) { return g.x + static_cast<int>(std::lround((s - t0) / (t1 - t0) * (g.w - 1))); };
        std::vector<CampioneVolo> qui;
        for (const CampioneVolo& c : tel)
            if (c.t >= t0 && c.t <= t1) qui.push_back(c);
        struct Quale {
            const char* nome;
            double (*valore)(const CampioneVolo&);
            double passo;
            int decimali;
        };
        static const Quale QUALI[3] = {{"QUOTA", [](const CampioneVolo& c) { return static_cast<double>(c.z); }, 100.0, 0},
                                       {"KM/H", [](const CampioneVolo& c) { return c.ias * 3.6; }, 100.0, 0},
                                       {"G", [](const CampioneVolo& c) { return static_cast<double>(c.nz); }, 1.0, 1}};
        for (int k = 0; k < 3; ++k) {
            const int ya = g.y + k * 44, h = 38;
            double lo = 1e18, hi = -1e18;
            for (const CampioneVolo& c : qui) {
                lo = std::min(lo, QUALI[k].valore(c)), hi = std::max(hi, QUALI[k].valore(c));
                if (k == 0) lo = std::min(lo, static_cast<double>(c.suolo));
            }
            if (qui.empty()) lo = 0.0, hi = 1.0;
            lo = std::floor(lo / QUALI[k].passo) * QUALI[k].passo, hi = std::ceil(hi / QUALI[k].passo) * QUALI[k].passo;
            if (hi - lo < QUALI[k].passo) hi = lo + QUALI[k].passo;
            const auto y_di = [&](double v) { return ya + h - static_cast<int>(std::lround((v - lo) / (hi - lo) * h)); };
            t.rettangolo_pieno(g.x, ya, g.w, h + 1, tinta::FOGLIO + 15);
            for (int s = -45; s <= 45; s += 15)
                for (int yy = ya; yy <= ya + h; yy += 2) t.pixel(x_di(e.t + s), yy, tinta::FOGLIO + 11);
            if (k == 0)
                for (int x = g.x; x < destra(g); ++x) {
                    const double s = t0 + (t1 - t0) * (x - g.x) / (g.w - 1);
                    if (s < 0.0 || s > missione_->tempo()) continue;
                    for (int yy = y_di(missione_->telemetria_a(s).suolo); yy <= ya + h; ++yy) t.pixel(x, yy, fogli::sfuma(x, yy, tinta::LEGNO, 12.6 - (yy - ya) * 0.10, 8, 13));
                }
            t.cornice(g.x, ya, g.w, h + 1, tinta::FOGLIO + 8);
            for (std::size_t i = 1; i < qui.size(); ++i) t.linea(x_di(qui[i - 1].t), y_di(QUALI[k].valore(qui[i - 1])), x_di(qui[i].t), y_di(QUALI[k].valore(qui[i])), tinta::PENNA);
            b7_.disegna(t, g.x - 4, ya, numero(hi, 0), tinta::S_GRIGIO, Allinea::destra);
            b7_.disegna(t, g.x - 4, ya + h / 2 - 4, QUALI[k].nome, tinta::S_NERO, Allinea::destra);
            b7_.disegna(t, g.x - 4, ya + h - 7, numero(lo, 0), tinta::S_GRIGIO, Allinea::destra);
            t.linea_verticale(x_di(e.t), ya, ya + h, tinta::MATITA_ROSSA + 1);
        }
        const int yt = g.y + 138;
        t.linea_orizzontale(g.x, destra(g) - 1, yt, tinta::GRAFITE);
        for (const EventoAnalisi& o : eventi_d_)
            if (o.t >= t0 && o.t <= t1) {
                const int a = std::max(mezza_tacca(o.classe.gravita, 5), 0);
                t.linea_verticale(x_di(o.t) - 1, yt - a, yt + a, blocco::NERI), t.linea_verticale(x_di(o.t) + 1, yt - a, yt + a, blocco::NERI), t.linea_verticale(x_di(o.t), yt - a, yt + a, colore_genere(o.classe.genere));
            }
        b7_.disegna(t, g.x, yt + 8, "−60 S", tinta::S_GRIGIO), b7_.disegna(t, mezzo_x(g), yt + 8, dm_.orologio(e.t), tinta::MATITA_ROSSA + 1, Allinea::centro), b7_.disegna(t, destra(g), yt + 8, "+60 S", tinta::S_GRIGIO, Allinea::destra);
    }
    // tutti gli eventi: la riga col colore della sua tacca, e il tratto lungo quanto è grave
    const Rettangolo& fe = foglio_debriefing::FOGLIO_ELENCO;
    fogli::foglio(t, fe, 12.6, fogli::Carta::macchina, 44);
    scrivi(t, fe.x + 6, fe.y + 8, "CRONOLOGIA: " + std::to_string(n) + " eventi", 3);
    constexpr int RIGHE = foglio_debriefing::RIGHE_ELENCO;
    if (evento_d_ < prima_riga_d_) prima_riga_d_ = evento_d_;
    if (evento_d_ >= prima_riga_d_ + RIGHE) prima_riga_d_ = evento_d_ - RIGHE + 1;
    int y = foglio_debriefing::ELENCO.y;
    for (int i = prima_riga_d_; i < n && i < prima_riga_d_ + RIGHE; ++i, y += foglio_debriefing::PASSO_ELENCO) {
        const EventoAnalisi& e = eventi_d_[static_cast<std::size_t>(i)];
        if (i == evento_d_) fogli::riga_scelta(t, {fe.x + 3, y - 2, fe.w - 14, 12});
        const int alta = std::max(mezza_tacca(e.classe.gravita, 4), 0);
        t.rettangolo_pieno(fe.x + 6, y + 4 - alta, 3, 2 * alta + 1, blocco::NERI);
        t.linea_verticale(fe.x + 7, y + 4 - alta, y + 4 + alta, colore_genere(e.classe.genere));
        b7_.disegna(t, fe.x + 14, y, dm_.orologio(e.t).substr(3), tinta::S_NERO);
        b7_.disegna(t, fe.x + 52, y, fogli::entro(b7_, maiuscolo_it(e.testo), fe.w - 70), tinta::S_NERO);
    }
    if (n > RIGHE) {   // dove si è nell'elenco
        const Rettangolo b{destra(fe) - 8, foglio_debriefing::ELENCO.y, 4, foglio_debriefing::ELENCO.h};
        t.rettangolo_pieno(b.x, b.y, b.w, b.h, tinta::FOGLIO + 10);
        t.rettangolo_pieno(b.x, b.y + b.h * prima_riga_d_ / n, b.w, std::max(b.h * RIGHE / n, 6), tinta::GRAFITE + 1);
    }
}

// Lo stesso asse del tempo per tutti i grafici: l'evento scelto in rosso, e in blu il momento sotto il puntatore (solo disegno)
double ScenaMissione::tempo_al_puntatore() const {
    const Rettangolo& g = foglio_debriefing::GRAFICI;
    if (!contiene(g, punto_d_.x, punto_d_.y)) return -1.0;
    return static_cast<double>(punto_d_.x - g.x) / (g.w - 1) * std::max(missione_->tempo(), 1.0);
}

void ScenaMissione::disegna_cursori(Tela& t, int y0, int y1) {
    const Rettangolo& g = foglio_debriefing::GRAFICI;
    const double durata = std::max(missione_->tempo(), 1.0);
    const auto x_di = [&](double s) { return g.x + static_cast<int>(s / durata * (g.w - 1)); };
    const int xv = destra(g) + 8, x1 = destra(foglio_debriefing::PAGINA) - 8;
    if (!eventi_d_.empty()) {
        const double s = eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t;
        t.linea_verticale(x_di(s), y0, y1, tinta::MATITA_ROSSA + 1);
        b7_.disegna(t, xv, g.y - 18, "EVENTO", tinta::MATITA_ROSSA + 1), b7_.disegna(t, x1, g.y - 18, dm_.orologio(s), tinta::MATITA_ROSSA + 1, Allinea::destra);
    }
    const double s = tempo_al_puntatore();
    if (s >= 0.0)
        for (int y = y0; y <= y1; ++y)
            if (y % 3) t.pixel(x_di(s), y, tinta::MATITA_BLU + 1);
    b7_.disegna(t, xv, g.y - 8, "MOUSE", s >= 0.0 ? tinta::MATITA_BLU + 1 : tinta::S_GRIGIO), b7_.disegna(t, x1, g.y - 8, s >= 0.0 ? dm_.orologio(s) : std::string("—"), s >= 0.0 ? tinta::MATITA_BLU + 1 : tinta::S_GRIGIO, Allinea::destra);
}

// a destra d'un grafico: il valore all'evento scelto, e sotto quello al puntatore
void ScenaMissione::valori_ai_cursori(Tela& t, int y, const std::function<std::string(const CampioneVolo&)>& valore) {
    const int x1 = destra(foglio_debriefing::PAGINA) - 8;
    if (!eventi_d_.empty())
        b7_.disegna(t, x1, y, valore(missione_->telemetria_a(eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t)), tinta::MATITA_ROSSA + 1, Allinea::destra);
    if (const double s = tempo_al_puntatore(); s >= 0.0) b7_.disegna(t, x1, y + 11, valore(missione_->telemetria_a(s)), tinta::MATITA_BLU + 1, Allinea::destra);
}

void ScenaMissione::pagina_profilo(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const Missione& m = *missione_;
    const auto& tel = m.telemetria();
    fogli::foglio(t, fo, 13.6, fogli::Carta::millimetrata, 45);
    scrivi(t, fo.x + 8, fo.y + 6, "PROFILO DI VOLO", 4);
    if (tel.empty()) return;
    const double durata = std::max(m.tempo(), 1.0);
    const int gx = foglio_debriefing::GRAFICI.x, gw = foglio_debriefing::GRAFICI.w;
    const auto x_di = [&](double s) { return gx + static_cast<int>(s / durata * (gw - 1)); };
    const auto minuti = [&](int ya, int yb) {   // una riga ogni minuto
        for (double s = 60.0; s < durata; s += 60.0)
            for (int yy = ya; yy < yb; yy += 4) t.pixel(x_di(s), yy, tinta::FOGLIO + 8);
    };
    // --- quota e suolo ---
    const int y1 = fo.y + 28, h1 = 184;
    double z_max = 500.0;
    for (const CampioneVolo& q : tel) z_max = std::max(z_max, static_cast<double>(q.z));
    z_max = std::ceil(z_max / 500.0) * 500.0;
    const auto y_z = [&](double z) { return y1 + h1 - static_cast<int>(std::clamp(z / z_max, 0.0, 1.0) * h1); };
    for (double z = 0.0; z <= z_max; z += z_max > 6000.0 ? 2000.0 : z_max > 3000.0 ? 1000.0 : 500.0) {
        t.linea_orizzontale(gx, gx + gw - 1, y_z(z), tinta::FOGLIO + 8);
        b7_.disegna(t, gx - 4, y_z(z) - 3, numero(z, 0), tinta::S_NERO, Allinea::destra);
    }
    minuti(y1, y1 + h1);
    b7_.disegna(t, fo.x + 8, y1 + 12, "QUOTA E SUOLO,", tinta::S_GRIGIO), b7_.disegna(t, fo.x + 8, y1 + 23, "METRI", tinta::S_GRIGIO);
    // il suolo passato sotto, a tempera: più scuro verso il fondo, col filo d'erba in cima
    for (int x = gx; x < gx + gw; ++x) {
        const double s = (x - gx) * durata / (gw - 1);
        const int ys = y_z(m.telemetria_a(s).suolo);
        for (int yy = ys; yy <= y1 + h1; ++yy) t.pixel(x, yy, yy < ys + 2 ? static_cast<std::uint8_t>(tinta::T_BOSCO_SCURO) : fogli::sfuma(x, yy, tinta::LEGNO, 12.8 - 5.5 * (yy - ys) / std::max(y1 + h1 - ys, 24), 6, 13));
    }
    for (std::size_t i = 1; i < tel.size(); ++i) t.linea(x_di(tel[i - 1].t), y_z(tel[i - 1].z), x_di(tel[i].t), y_z(tel[i].z), tinta::PENNA);
    // i punti della rotta, come passati davvero
    const auto& passaggi = m.passaggi();
    int fine_nome = -100;
    for (std::size_t i = 0; i < passaggi.size() && i < dm_.rotta.size(); ++i) {
        if (passaggi[i] < 0.0) continue;
        const int x = x_di(passaggi[i]);
        for (int yy = y1; yy < y1 + h1; yy += 3) t.pixel(x, yy, tinta::MATITA_BLU + 1);
        const std::string nome = maiuscolo_it(dm_.rotta[i].nome);
        const int w = b7_.misura(nome);
        const bool su = x - w / 2 < fine_nome + 3;   // due punti vicini: il secondo nome un gradino più su
        b7_.disegna(t, x, y1 - (su ? 19 : 10), nome, tinta::MATITA_BLU + 1, Allinea::centro);
        if (!su) fine_nome = x + w / 2;
    }
    // --- quando ti avevano ---
    const int y_r = y1 + h1 + 6;
    b7_.disegna(t, fo.x + 8, y_r, "RADAR", tinta::S_GRIGIO);
    t.rettangolo_pieno(gx, y_r, gw, 9, tinta::FOGLIO + 15);
    for (const CampioneVolo& q : tel) {
        if (q.tracce == 0 && q.illuminato == 0) continue;
        t.linea_verticale(x_di(q.t), y_r, y_r + 8, q.illuminato > 0 ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1);
    }
    t.cornice(gx, y_r, gw, 9, tinta::GRAFITE);
    b7_.disegna(t, fo.x + 8, y_r + 11, "BLU TRACCIA,", tinta::S_GRIGIO), b7_.disegna(t, fo.x + 8, y_r + 20, "ROSSO TIRO", tinta::S_GRIGIO);
    // --- quanto eri basso ---
    const int y2 = y_r + 20, h2 = 92;
    constexpr double AGL_MAX = 1500.0;
    const auto y_a = [&](double a) { return y2 + h2 - static_cast<int>(std::clamp(a / AGL_MAX, 0.0, 1.0) * h2); };
    b7_.disegna(t, fo.x + 8, y2 + 12, "SUL SUOLO, METRI", tinta::S_GRIGIO);
    for (const double a : {0.0, 150.0, 300.0, 1000.0, 1500.0}) {
        t.linea_orizzontale(gx, gx + gw - 1, y_a(a), a == 150.0 || a == 300.0 ? tinta::MATITA_ROSSA : tinta::FOGLIO + 8);
        b7_.disegna(t, gx - 4, y_a(a) - 3, numero(a, 0), tinta::S_NERO, Allinea::destra);
    }
    minuti(y2, y2 + h2);
    for (std::size_t i = 1; i < tel.size(); ++i) t.linea(x_di(tel[i - 1].t), y_a(tel[i - 1].z - tel[i - 1].suolo), x_di(tel[i].t), y_a(tel[i].z - tel[i].suolo), tinta::PENNA);
    // --- velocità ---
    const int y3 = y2 + h2 + 14, h3 = 72;
    double v_max = 200.0;
    for (const CampioneVolo& q : tel) v_max = std::max(v_max, q.ias * 3.6);
    v_max = std::ceil(v_max / 200.0) * 200.0;
    const auto y_v = [&](double v) { return y3 + h3 - static_cast<int>(std::clamp(v / v_max, 0.0, 1.0) * h3); };
    b7_.disegna(t, fo.x + 8, y3 + 12, "VELOCITÀ INDICATA,", tinta::S_GRIGIO), b7_.disegna(t, fo.x + 8, y3 + 23, "KM/H", tinta::S_GRIGIO);
    for (double v = 0.0; v <= v_max; v += v_max > 1200.0 ? 400.0 : 200.0) {
        t.linea_orizzontale(gx, gx + gw - 1, y_v(v), tinta::FOGLIO + 8);
        b7_.disegna(t, gx - 4, y_v(v) - 3, numero(v, 0), tinta::S_NERO, Allinea::destra);
    }
    minuti(y3, y3 + h3);
    for (std::size_t i = 1; i < tel.size(); ++i) t.linea(x_di(tel[i - 1].t), y_v(tel[i - 1].ias * 3.6), x_di(tel[i].t), y_v(tel[i].ias * 3.6), tinta::PENNA);
    // l'evento scelto e il puntatore, su tutti i grafici, coi loro valori
    disegna_cursori(t, y1, y3 + h3);
    const int xv = destra(foglio_debriefing::GRAFICI) + 8;
    b7_.disegna(t, xv, y1 + 12, "QUOTA", tinta::S_GRIGIO);
    valori_ai_cursori(t, y1 + 12, [](const CampioneVolo& q) { return numero(q.z, 0) + " M"; });
    b7_.disegna(t, xv, y1 + 48, "SUOLO", tinta::S_GRIGIO);
    valori_ai_cursori(t, y1 + 48, [](const CampioneVolo& q) { return numero(q.suolo, 0) + " M"; });
    b7_.disegna(t, xv, y1 + 84, "TRACCE", tinta::S_GRIGIO);
    valori_ai_cursori(t, y1 + 84, [](const CampioneVolo& q) { return std::to_string(q.tracce); });
    b7_.disegna(t, xv, y2 + 12, "S/SUOLO", tinta::S_GRIGIO);
    valori_ai_cursori(t, y2 + 12, [](const CampioneVolo& q) { return numero(q.z - q.suolo, 0) + " M"; });
    b7_.disegna(t, xv, y3 + 12, "VI", tinta::S_GRIGIO);
    valori_ai_cursori(t, y3 + 12, [](const CampioneVolo& q) { return numero(q.ias * 3.6, 0) + " KM/H"; });
    b7_.disegna(t, xv, y3 + 44, "MACH", tinta::S_GRIGIO);
    valori_ai_cursori(t, y3 + 44, [](const CampioneVolo& q) { return numero(q.mach, 2); });
}

// 1.15.0 (nodo 121): i numeri sono quelli del `.tel` e il disegno quello del quaderno (grafici.hpp). Alla fine del volo si preparano una volta
const SerieTel* ScenaMissione::serie_del_volo() {
    if (!serie_d_) serie_d_ = std::make_shared<const SerieTel>(std::make_shared<const TelemetriaVolo>(telemetria_adesso()));
    return serie_d_->campioni() > 0 ? serie_d_.get() : nullptr;
}

grafici::Asse ScenaMissione::asse_telemetria() const {
    const Rettangolo& g = foglio_debriefing::GRAFICI;
    return {g.x, g.w, static_cast<double>(finestra_d_.da), static_cast<double>(std::max(finestra_d_.a(), finestra_d_.da + 1))};
}

void ScenaMissione::telemetria_comandi(const ComandiBanco& c) {
    const SerieTel* s = serie_del_volo();
    if (!s) return;
    const int ultimo = s->campioni() - 1;
    const Rettangolo& g = foglio_debriefing::GRAFICI;
    finestra_d_ = grafici::finestra(finestra_d_.da, finestra_d_.quanti, 0, ultimo);
    // da fermo si ingrandisce attorno all'evento scelto; con la rotella, attorno al puntatore
    const int evento = eventi_d_.empty() ? (finestra_d_.da + finestra_d_.a()) / 2 : static_cast<int>(std::lround(eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t));
    const int zoom = c.campo_stretto ? 1 : c.campo_largo ? -1 : c.volo.manetta_dir, lato = c.volo.pedale;
    if (zoom != 0 && (zoom_d_++ % 20 == 0)) finestra_d_ = grafici::ingrandita(finestra_d_, 0, ultimo, zoom, evento);
    if (zoom == 0) zoom_d_ = 0;
    if (lato != 0 && (scorre_d_ == 0 || scorre_d_ > 24)) finestra_d_ = grafici::finestra(finestra_d_.da + lato * std::max(finestra_d_.quanti / (scorre_d_ == 0 ? 8 : 60), 1), finestra_d_.quanti, 0, ultimo);
    scorre_d_ = lato == 0 ? 0 : scorre_d_ + 1;
    if (c.ingrandisci) finestra_d_ = grafici::finestra(0, ultimo + 1, 0, ultimo);
    if ((c.clic.tipo == ClicSchermo::Tipo::ingrandisci || c.clic.tipo == ClicSchermo::Tipo::riduci) && contiene(g, c.clic.x, c.clic.y))
        finestra_d_ = grafici::ingrandita(finestra_d_, 0, ultimo, c.clic.tipo == ClicSchermo::Tipo::ingrandisci ? 1 : -1, static_cast<int>(std::lround(asse_telemetria().u_di(c.clic.x))));
    // l'evento scelto resta in vista
    if (c.volo.dir_y != 0 && !eventi_d_.empty() && (evento < finestra_d_.da || evento > finestra_d_.a())) finestra_d_ = grafici::finestra(evento - finestra_d_.quanti / 2, finestra_d_.quanti, 0, ultimo);
}

void ScenaMissione::pagina_telemetria(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    fogli::foglio(t, fo, 13.6, fogli::Carta::millimetrata, 45);
    scrivi(t, fo.x + 8, fo.y + 6, "TELEMETRIA", 5);
    const SerieTel* s = serie_del_volo();
    if (!s) return;
    finestra_d_ = grafici::finestra(finestra_d_.da, finestra_d_.quanti, 0, s->campioni() - 1);
    using G = Grandezza;
    struct Riga {
        const char* nome;
        G quale;
        int decimali;
        bool fascia;        // dallo zero alla curva, a retino: si vede da che parte sta
    };
    // la quota e l'altezza sul suolo in testa (1.13.0): le altre si leggono contro di loro. La velocità indicata è della 1.15.0
    static constexpr Riga RIGHE[11] = {{"QUOTA, M", G::quota, 0, false}, {"SUL SUOLO, M", G::sul_suolo, 0, true}, {"VELOCITÀ IND., KM/H", G::vi, 0, false}, {"CARICO, G", G::carico, 1, false}, {"INCIDENZA, GRADI", G::incidenza, 1, true},
                                       {"ROLLIO, GRADI", G::rollio, 0, true}, {"BECCHEGGIO, GRADI", G::beccheggio, 0, true}, {"VARIOMETRO, M/S", G::vario, 0, true}, {"MACH", G::mach, 2, false}, {"GIRI E POSTBRUC., %", G::giri, 0, false},
                                       {"CARBURANTE, KG", G::carburante, 0, false}};
    const Rettangolo& g = foglio_debriefing::GRAFICI;
    const grafici::Asse a = asse_telemetria();
    const int posto = g.h / 11, tacca = grafici::passo_del_tempo(a, b7_, 0.0), destra_numeri = destra(fo) - 8;
    // i giri e il postbruciatore insieme, come sulla leva: oltre il 100 % è postbruciatore
    std::vector<double> leva = s->di(G::giri);
    for (std::size_t i = 0; i < leva.size(); ++i) leva[i] += s->di(G::pb)[i];
    const int ev = eventi_d_.empty() ? -1 : s->t->campione_a(static_cast<std::uint32_t>(std::lround(eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t * 60.0)));
    const int pu = contiene(g, punto_d_.x, punto_d_.y) ? std::clamp(static_cast<int>(std::lround(a.u_di(punto_d_.x))), 0, s->campioni() - 1) : -1;
    const auto al = [](const std::vector<double>& v, int i, int decimali) { return std::isfinite(v[static_cast<std::size_t>(i)]) ? numero_tel(v[static_cast<std::size_t>(i)], decimali) : std::string("—"); };
    for (int i = 0; i < 11; ++i) {
        const Riga& q = RIGHE[i];
        const std::vector<double>& v = q.quale == G::giri ? leva : s->di(q.quale);
        const GrandezzaTel& d = dati_grandezza(q.quale);
        const Rettangolo r{g.x, g.y + i * posto, g.w, posto - 5};
        grafici::Estremi e = grafici::estremi(v, a.u0, a.u1);
        const grafici::Estremi veri = e;
        if (q.quale == G::quota) e.unisci(grafici::estremi(s->suolo, a.u0, a.u1));
        if (q.fascia && !e.vuoti) e.metti(0.0);
        const grafici::Scala sc = grafici::scala_tonda(e, 3, d.minimo);
        grafici::riquadro(t, b7_, r, a, sc, q.decimali, 0.0, tacca, false);
        if (q.quale == G::quota) grafici::suolo(t, r, a, sc, s->suolo);
        if (q.fascia) grafici::fascia(t, r, a, sc, v, 0, 0.0, tinta::MATITA_BLU + 3);
        grafici::curva(t, r, a, sc, {&v, 0, tinta::PENNA, false, d.giro});
        b7_.disegna(t, fo.x + 8, r.y + 4, q.nome, tinta::S_NERO);
        if (!veri.vuoti) b7_.disegna(t, fo.x + 8, r.y + 17, numero_tel(veri.lo, q.decimali) + " / " + numero_tel(veri.hi, q.decimali), tinta::S_GRIGIO);
        if (ev >= 0) b7_.disegna(t, destra_numeri, r.y + 6, al(v, ev, q.decimali), tinta::MATITA_ROSSA + 1, Allinea::destra);
        if (pu >= 0) b7_.disegna(t, destra_numeri, r.y + 17, al(v, pu, q.decimali), tinta::MATITA_BLU + 1, Allinea::destra);
    }
    // i cursori: l'evento scelto in rosso, il puntatore in blu
    const int y0 = g.y, y1 = g.y + 11 * posto - 6, xv = destra(g) + 8;
    if (ev >= 0) {
        if (ev >= finestra_d_.da && ev <= finestra_d_.a()) t.linea_verticale(a.x_di(ev), y0, y1, tinta::MATITA_ROSSA + 1);
        b7_.disegna(t, xv, g.y - 18, "EVENTO", tinta::MATITA_ROSSA + 1), b7_.disegna(t, destra_numeri, g.y - 18, dm_.orologio(eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t), tinta::MATITA_ROSSA + 1, Allinea::destra);
    }
    if (pu >= 0) grafici::cursore(t, a.x_di(pu), y0, y1, tinta::MATITA_BLU + 1);
    b7_.disegna(t, xv, g.y - 8, "MOUSE", pu >= 0 ? tinta::MATITA_BLU + 1 : tinta::S_GRIGIO), b7_.disegna(t, destra_numeri, g.y - 8, pu >= 0 ? dm_.orologio(s->t->tempo(pu)) : std::string("—"), pu >= 0 ? tinta::MATITA_BLU + 1 : tinta::S_GRIGIO, Allinea::destra);
    const std::string tratto = finestra_d_.quanti >= s->campioni() ? "TUTTO IL VOLO" : "DA " + dm_.orologio(s->t->tempo(finestra_d_.da)) + " A " + dm_.orologio(s->t->tempo(finestra_d_.a()));
    b7_.disegna(t, g.x, g.y - 12, tratto + " · ROTELLA, + E −: INGRANDISCE · , E .: SCORRE · G: TUTTO", tinta::S_GRIGIO);
}

// 0.87 (regola compiti_087): la tabella delle distanze di scoperta. Per ogni tratto, quale radar ha visto, a che distanza, con che
// configurazione. Viene dalle battute dei radar che il volo ha già (Missione::distanze): i numeri sono quelli del modello
void ScenaMissione::pagina_distanze(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    fogli::foglio(t, fo, 13.4, fogli::Carta::macchina, 47);
    scrivi(t, fo.x + 8, fo.y + 6, "DISTANZE DI SCOPERTA", 6);
    const Missione& m = *missione_;
    const auto& tratti = m.dati().compiti.tratti;
    const int X_NUMERI = fo.x + 244, X_COM_ERA = fo.x + 438, X_BARRE = fo.x + 736, W_BARRE = 192;
    b7_.disegna(t, destra(fo) - 12, fo.y + 9, "DISTANZE OBLIQUE DEL MODELLO, IN KM · «T» LA TRACCIA · IN ROSSO CHI NON È DEI NOSTRI", tinta::S_GRIGIO, Allinea::destra);
    b7_.disegna(t, fo.x + 8, fo.y + 24, "RADAR", tinta::S_GRIGIO);
    b7_.disegna(t, X_NUMERI, fo.y + 24, "VISTO   PRIMA  LONTANO  ULTIMA    T", tinta::S_GRIGIO);
    b7_.disegna(t, X_COM_ERA, fo.y + 24, "COM'ERA L'AEREO ALLA PRIMA BATTUTA", tinta::S_GRIGIO);
    // a destra le stesse distanze sul righello: fin dove ha visto, e dove ha aperto la traccia
    double lontano = 10000.0;
    for (const RigaDistanze& r : m.distanze()) lontano = std::max(lontano, r.massima_m);
    const double passo_km = lontano > 200000.0 ? 100.0 : lontano > 80000.0 ? 50.0 : lontano > 30000.0 ? 20.0 : 5.0, fondo_km = std::ceil(lontano / 1000.0 / passo_km) * passo_km;
    const auto x_km = [&](double metri) { return X_BARRE + static_cast<int>(metri / 1000.0 / fondo_km * W_BARRE); };
    t.linea_orizzontale(X_BARRE, X_BARRE + W_BARRE, fo.y + 34, tinta::S_GRIGIO);
    for (double k = 0.0; k <= fondo_km + 0.1; k += passo_km) {
        t.linea_verticale(x_km(k * 1000.0), fo.y + 32, fo.y + 36, tinta::S_GRIGIO);
        b7_.disegna(t, x_km(k * 1000.0), fo.y + 22, numero(k, 0), tinta::S_GRIGIO, Allinea::centro);
    }
    const auto km = [](double metri) {
        char b[16];
        if (metri < 0.0) return std::string("    —");
        std::snprintf(b, sizeof b, "%5.0f", metri / 1000.0);
        return std::string(b);
    };
    int y = fo.y + 40, numero_tratto = 0;
    const int fine = fo.y + 420;
    for (std::size_t k = 0; k < tratti.size(); ++k) {
        if (!tratti[k].conta()) continue;
        ++numero_tratto;
        if (y > fine - 6) break;
        const auto& ris = m.compiti().risultati()[k];
        const bool valido = ris.valida();
        std::string testa = "TRATTO " + std::to_string(numero_tratto) + " · " + maiuscolo_it(tratti[k].nome);
        if (!tratti[k].configurazione.empty()) testa += " · CHIESTO: " + maiuscolo_it(tratti[k].configurazione);
        testa += !ris.fatta() ? " · NON VOLATO" : valido ? " · VALIDO" : ris.scaduta ? " · SCADUTO" : " · FUORI TOLLERANZA";
        b7_.disegna(t, fo.x + 8, y, testa, !ris.fatta() || !valido ? tinta::MATITA_ROSSA : tinta::S_NERO);
        y += 10;
        // le righe del tratto: prima il radar nominato dal foglio, poi chi ha visto, dal più lontano; chi non ha visto non si elenca
        std::vector<const RigaDistanze*> righe;
        const RigaDistanze* suo = m.distanza_del_tratto(static_cast<int>(k));
        for (const RigaDistanze& r : m.distanze())
            if (r.tratto == static_cast<int>(k) && &r != suo && r.visto()) righe.push_back(&r);
        std::stable_sort(righe.begin(), righe.end(), [](const RigaDistanze* a, const RigaDistanze* b) { return a->massima_m > b->massima_m; });
        if (suo) righe.insert(righe.begin(), suo);
        constexpr std::size_t RIGHE_PER_TRATTO = 6;
        for (std::size_t i = 0; i < righe.size() && i < RIGHE_PER_TRATTO && y <= fine; ++i) {
            const RigaDistanze& r = *righe[i];
            b7_.disegna(t, fo.x + 16, y, fogli::entro(b7_, maiuscolo_it(r.radar), X_NUMERI - fo.x - 24), r.est ? tinta::S_NERO : tinta::MATITA_ROSSA);
            char q[96];
            if (r.inseguimento) std::snprintf(q, sizeof q, "%4.0f S", r.tenuto_s);
            else std::snprintf(q, sizeof q, "%2d/%-2d", std::min(r.battute, 99), std::min(r.passaggi, 99));
            std::string riga = std::string(q) + "  " + km(r.prima_m) + "    " + km(r.massima_m) + "   " + km(r.ultima_m) + " " + km(r.traccia_m);
            b7_.disegna(t, X_NUMERI, y, riga, tinta::S_NERO);
            if (r.visto()) {
                // 0.88 (correzione D68): nella colonna la frase intera non ci sta. Le stesse cose in parole più corte
                // (RigaDistanze::configurazione_corta, al più 46 lettere): ci sta sempre
                b7_.disegna(t, X_COM_ERA, y, maiuscolo_it(r.configurazione_corta()), tinta::GRAFITE);
                const int xa = x_km(std::max(std::min(r.prima_m, r.ultima_m), 0.0)), xb = x_km(std::max(r.massima_m, 0.0));
                for (int x = X_BARRE; x <= X_BARRE + W_BARRE; x += 3) t.pixel(x, y + 4, tinta::FOGLIO + 9);
                t.rettangolo_pieno(xa, y + 2, std::max(xb - xa, 1), 4, r.est ? tinta::MATITA_BLU + 2 : tinta::MATITA_ROSSA + 2);
                t.linea_verticale(xb, y, y + 7, r.est ? tinta::MATITA_BLU : tinta::MATITA_ROSSA);
                if (r.traccia_m >= 0.0) t.rettangolo_pieno(x_km(r.traccia_m) - 1, y + 1, 3, 6, tinta::S_NERO);
            } else b7_.disegna(t, X_COM_ERA, y, "NON HA VISTO", tinta::S_GRIGIO);
            y += 10;
        }
        if (righe.size() > RIGHE_PER_TRATTO && y <= fine) b7_.disegna(t, fo.x + 16, y, "E ALTRI " + std::to_string(righe.size() - RIGHE_PER_TRATTO) + " RADAR HANNO VISTO", tinta::S_GRIGIO), y += 10;
        if (righe.empty() && y <= fine) b7_.disegna(t, fo.x + 16, y, "NESSUN RADAR HA VISTO", tinta::S_GRIGIO), y += 10;
        y += 4;
    }
}

void ScenaMissione::pagina_radar(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    if (missione_->ha_compiti()) {
        pagina_distanze(t);
        return;
    }
    fogli::foglio(t, fo, 13.4, fogli::Carta::macchina, 47);
    scrivi(t, fo.x + 8, fo.y + 6, "CHI TI HA VISTO", 6);
    const DifesaAerea* d = volo_->difesa();
    if (!d) return;
    const double durata = std::max(missione_->tempo(), 1.0);
    const auto& es = missione_->esposizione();
    // solo chi ha avuto una possibilità, dal più a lungo
    std::vector<std::size_t> quali;
    for (std::size_t i = 0; i < d->radar().size(); ++i)
        if (!d->radar()[i]->storia(1).empty()) quali.push_back(i);
    const auto secondi = [&](std::size_t i) { return i < es.size() ? es[i].secondi : 0.0; };
    std::stable_sort(quali.begin(), quali.end(), [&](std::size_t a, std::size_t b) { return secondi(a) > secondi(b); });
    const int X_STRISCIA = fo.x + 184, W_STRISCIA = 560, X_NUMERI = fo.x + 764;
    const auto x_di = [&](double s) { return X_STRISCIA + std::clamp(static_cast<int>(s / durata * W_STRISCIA), 0, W_STRISCIA - 1); };
    b7_.disegna(t, fo.x + 8, fo.y + 24, "RADAR", tinta::S_GRIGIO);
    b7_.disegna(t, X_STRISCIA, fo.y + 24, "PROBABILITÀ DI SCOPERTA: IN ROSSO, SCOPERTO", tinta::S_GRIGIO);
    b7_.disegna(t, X_NUMERI, fo.y + 24, "TRACCIA  PASS  SCOP  VICINO", tinta::S_GRIGIO);
    // le righe più alte quando i radar sono pochi: da 11 a 68 punti. Se c'è posto la probabilità diventa anche altezza, e sopra c'è la distanza
    const int y0 = fo.y + 36, posto = 284, passo = std::clamp(posto / std::max(static_cast<int>(quali.size()), 1), 11, 68), alta = passo - (passo > 20 ? 5 : 3);
    const bool grafico = alta >= 24;
    if (grafico) b7_.disegna(t, X_STRISCIA + W_STRISCIA, fo.y + 24, "PIÙ ALTA, PIÙ PROBABILE · IN CHIARO LA DISTANZA, IN BASSO ZERO", tinta::S_GRIGIO, Allinea::destra);
    int y = y0;
    std::size_t scritti = 0;
    for (const std::size_t i : quali) {
        if (y + passo > y0 + posto) break;
        ++scritti;
        const Radar& r = *d->radar()[i];
        b7_.disegna(t, fo.x + 8, y + (alta - 8) / 2, fogli::entro(b7_, maiuscolo_it(i < es.size() ? es[i].radar : r.dati().nome), X_STRISCIA - fo.x - 16), tinta::S_NERO);
        t.rettangolo_pieno(X_STRISCIA, y, W_STRISCIA, alta, blocco::NERI + 1);
        int scoperte = 0;
        double vicino = 1e18, lontano = 1.0;
        for (const auto& p : r.storia(1)) lontano = std::max(lontano, p.distanza);
        if (grafico)
            for (int x = X_STRISCIA; x < X_STRISCIA + W_STRISCIA; x += 4) t.pixel(x, y + alta / 2, blocco::NERI + 4);   // il mezzo: una su due
        for (const auto& p : r.storia(1)) {
            const std::uint8_t c = p.scoperto ? blocco::SPIE + 2 : p.pd >= 0.5 ? blocco::AMBRA + 6 : p.pd >= 0.05 ? blocco::AMBRA + 3 : blocco::NERI + 3;
            t.linea_verticale(x_di(p.t), grafico ? y + alta - 1 - static_cast<int>(std::clamp(p.pd, p.scoperto ? 0.12 : 0.04, 1.0) * (alta - 2)) : y, y + alta - 1, c);
            scoperte += p.scoperto;
            vicino = std::min(vicino, p.distanza);
        }
        if (grafico) {
            int ax = -1, ay = 0;
            double t_prima = -1e9;
            for (const auto& p : r.storia(1)) {
                const int bx = x_di(p.t), by = y + alta - 2 - static_cast<int>(p.distanza / lontano * (alta - 4));
                if (ax >= 0 && p.t - t_prima < 40.0) t.linea(ax, ay, bx, by, blocco::TURCHESE + 5);
                ax = bx, ay = by, t_prima = p.t;
            }
            b7_.disegna(t, fo.x + 8, y + (alta - 8) / 2 + 11, "FINO A " + numero(lontano / 1000.0, 0) + " KM", tinta::S_GRIGIO);
        }
        char q[64];
        std::snprintf(q, sizeof q, "%5.0f S %5d %5d %5.0f KM", secondi(i), static_cast<int>(r.storia(1).size()), scoperte, vicino / 1000.0);
        b7_.disegna(t, X_NUMERI, y + (alta - 8) / 2, q, tinta::S_NERO);
        y += passo;
    }
    if (quali.empty()) scrivi(t, fo.x + 8, fo.y + 40, "Nessun radar ha avuto una possibilità.", 9);
    if (scritti < quali.size()) b7_.disegna(t, X_NUMERI, y0 + posto, "E ALTRI " + std::to_string(quali.size() - scritti), tinta::S_GRIGIO);
    if (scritti > 0) {
        for (int k = 1; k * 60.0 < durata; ++k) t.linea_verticale(x_di(k * 60.0), y, y + (k % 5 ? 1 : 4), tinta::GRAFITE);   // i minuti
        if (!eventi_d_.empty()) t.linea_verticale(x_di(eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t), y0 - 2, y + 4, tinta::MATITA_BLU + 1);
    }
    // I quadri: chi aveva una traccia e non sapeva di chi
    const int yq = fo.y + 336;
    fogli::sezione(t, b7_, fo.x + 8, yq, fo.x + 460, "SUI QUADRI DEI CENTRI", tinta::S_GRIGIO);
    y = yq + 13;
    for (int i = 0; i < volo_->quanti_centri() && y < fo.y + 420; ++i) {
        const QuadroRadar& q = volo_->quadro_del_centro(i);
        const std::string riga = maiuscolo_it(q.nome()) + (q.prizrak_visto() ? ": TI HA AVUTO; COME TRACCIA IGNOTA PER " + numero(q.prizrak_sconosciuto_s(), 0) + " S" : ": NON TI HA MAI AVUTO");
        b7_.disegna(t, fo.x + 8, y, fogli::entro(b7_, riga, 452), q.prizrak_visto() ? tinta::S_NERO : tinta::S_GRIGIO);
        y += 11;
    }
    // quanti radar insieme, dalla telemetria: la traccia in blu, il tiro in rosso
    const auto& tel = missione_->telemetria();
    double beryoza = 0.0;
    int massimo = 1, seguito = 0;
    for (const CampioneVolo& q : tel) beryoza += q.minacce > 0, massimo = std::max<int>(massimo, q.tracce), seguito += q.tracce > 0;
    const Rettangolo g = in(fo, 508, 352, 420, 48);
    fogli::sezione(t, b7_, g.x, yq, destra(g), "QUANTI TI TENEVANO INSIEME", tinta::S_GRIGIO);
    t.rettangolo_pieno(g.x, g.y, g.w, g.h, tinta::FOGLIO + 15);
    for (int x = g.x; x < destra(g) && !tel.empty(); ++x) {
        const CampioneVolo q = missione_->telemetria_a((x - g.x) * durata / (g.w - 1));
        const int h = q.tracce * (g.h - 4) / massimo;
        for (int yy = fondo(g) - h; yy < fondo(g); ++yy) t.pixel(x, yy, q.illuminato > 0 ? tinta::MATITA_ROSSA + 1 : fogli::sfuma(x, yy, tinta::MATITA_BLU, 2.4 - (yy - g.y) * 0.03, 0, 3));
    }
    t.cornice(g.x, g.y, g.w, g.h, tinta::GRAFITE);
    b7_.disegna(t, g.x - 4, g.y, std::to_string(massimo), tinta::S_GRIGIO, Allinea::destra), b7_.disegna(t, g.x - 4, fondo(g) - 7, "0", tinta::S_GRIGIO, Allinea::destra);
    b7_.disegna(t, g.x, fondo(g) + 6, "SOTTO TRACCIA " + minuti_secondi(seguito) + " SU " + minuti_secondi(durata), tinta::S_NERO);
    b7_.disegna(t, destra(g), fondo(g) + 6, "BERYOZA: " + minuti_secondi(beryoza) + " CON QUALCOSA IN CUFFIA", tinta::S_NERO, Allinea::destra);
}

void ScenaMissione::pagina_prove(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    fogli::foglio(t, fo, 13.2, fogli::Carta::macchina, 48);
    const EsitoProve e = volo_->esito_prove();
    if (voto_acceso() && dm_.guerra) {
        // 0.86: a guerra iniziata le prove si raccolgono lo stesso, ma sul voto pesano solo quelle sull'aereo (dal grado 6 in guerra limitata, rottami e uomo in guerra convenzionale)
        const bool limitata = gradino_del_volo() == Gradino::guerra_limitata;
        const Negabilita n = prove_del_gradino(volo_->prove(), gradino_del_volo()).giudica(volo_->contesto_prove()).negabilita;
        scrivi(t, fo.x + 8, fo.y + 6, std::string(limitata ? "LE PROVE: contano quelle sull'aereo, dal grado 6. " : "LE PROVE: contano solo rottami e uomo. ") + (n == Negabilita::piena ? std::string("Nessuna.") : "Sul voto: " + std::string(nome_negabilita(n)) + "."), 10);
    } else
    scrivi(t, fo.x + 8, fo.y + 6, dm_.guerra ? (conflitto_acceso() && gradino_del_volo() == Gradino::guerra_limitata ? "LE PROVE: a guerra iniziata nessuno chiede conto di una traccia" : "LE PROVE: in guerra aperta nessuno chiede conto") : "LE PROVE: " + std::string(nome_negabilita(e.negabilita)), 10);
    const auto barre = [&](int y, const char* nome, const QuattroValori& q) {
        scrivi(t, fo.x + 8, y, nome, 11);
        static constexpr const char* QUALI[4] = {"RILEVATO", "CORRELATO", "ATTRIBUITO", "INTENZIONE"};
        const double v[4] = {q.rilevato, q.correlato, q.attribuito, q.intenzione};
        for (int k = 0; k < 4; ++k) {
            const int x = fo.x + 72 + k * 216, xb = x + 64, wb = 136;
            b7_.disegna(t, x, y + 2, QUALI[k], tinta::S_NERO);
            for (int yy = y + 1; yy < y + 11; ++yy)
                for (int xx = xb + 1; xx < xb + 1 + static_cast<int>((wb - 2) * v[k]); ++xx) t.pixel(xx, yy, fogli::sfuma(xx, yy, k >= 2 ? tinta::MATITA_ROSSA : tinta::MATITA_BLU, 2.2 - (yy - y) * 0.14, 0, 3));
            t.cornice(xb, y, wb, 12, tinta::GRAFITE);
            for (int d = 1; d < 4; ++d) t.linea_verticale(xb + wb * d / 4, y + 9, y + 11, tinta::GRAFITE);
        }
    };
    barre(fo.y + 28, "NATO", e.nato);
    barre(fo.y + 46, "PATTO", e.patto);
    fogli::piega_verticale(t, {fo.x, fo.y + 68, fo.w, fo.h - 68}, fo.x + fo.w / 2);
    // a sinistra chi ha che cosa, a destra i giorni dopo: ogni voce intera, a capo nella sua colonna
    const int x1 = fo.x + 8, x2 = fo.x + fo.w / 2 + 12, largo = fo.w / 2 - 24, fine = fo.y + 412;
    const RegistroProve prove = volo_->prove();
    int y = fo.y + 72;
    b7_.disegna(t, x1, y, "CHI HA CHE COSA, DAL PIÙ DEBOLE AL PIÙ FORTE (SCALA DA 1 A 9)", tinta::S_GRIGIO);
    t.linea_orizzontale(x1, x1 + largo, y + 10, tinta::FOGLIO + 8);
    y += 15;
    std::vector<Indizio> ordinati = prove.indizi();
    std::stable_sort(ordinati.begin(), ordinati.end(), [](const Indizio& a, const Indizio& b) { return a.grado < b.grado; });
    if (ordinati.empty()) scrivi(t, x1, y, "Nessuno ha niente in mano.", 12);
    std::size_t scritti = 0;
    for (const Indizio& i : ordinati) {
        const std::vector<std::string> righe = a_capo_px(b7_, maiuscolo_it(i.testo), largo - 118);
        if (y + 10 * static_cast<int>(righe.size()) > fine) break;
        ++scritti;
        const char* chi = i.chi == ParteProva::nato ? "NATO" : i.chi == ParteProva::patto ? "PATTO" : "CIVILI";
        b7_.disegna(t, x1, y, std::to_string(i.grado), i.grado >= 6 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        for (int k = 0; k < 9; ++k) t.linea_verticale(x1 + 10 + k * 2, k < i.grado ? y + 1 : y + 5, y + 6, k < i.grado ? (i.grado >= 6 ? tinta::MATITA_ROSSA + 1 : tinta::GRAFITE) : tinta::FOGLIO + 9);
        b7_.disegna(t, x1 + 34, y, chi, tinta::S_GRIGIO);
        b7_.disegna(t, x1 + 76, y, dm_.orologio(i.t).substr(0, 5), tinta::S_GRIGIO);
        for (const std::string& riga : righe) b7_.disegna(t, x1 + 116, y, riga, tinta::S_NERO), y += 10;
        y += 3;
    }
    if (scritti < ordinati.size()) b7_.disegna(t, x1, fo.y + 418, "E ALTRE " + std::to_string(ordinati.size() - scritti), tinta::S_GRIGIO);
    const int y_prove = y;
    y = fo.y + 72;
    b7_.disegna(t, x2, y, dm_.guerra ? "IN PACE, NEI GIORNI DOPO, SAREBBE ANDATA COSÌ" : "NEI GIORNI DOPO", tinta::S_GRIGIO);
    t.linea_orizzontale(x2, x2 + largo, y + 10, tinta::FOGLIO + 8);
    y += 15;
    scritti = 0;
    for (const Conseguenza& q : e.dopo) {
        // 0.96 (D81): a capo dentro il foglio; 1.13.0: anche i nastri di prima, che tagliavano la riga
        const std::vector<std::string> righe = a_capo_px(b7_, maiuscolo_it(q.chi.empty() ? q.testo : q.chi + ": " + q.testo), largo - 34);
        if (y + 10 * static_cast<int>(righe.size()) > fine) break;
        ++scritti;
        b7_.disegna(t, x2, y, "G+" + std::to_string(static_cast<int>(std::ceil(q.giorno))), tinta::S_GRIGIO);
        for (const std::string& riga : righe) b7_.disegna(t, x2 + 32, y, riga, tinta::S_NERO), y += 10;
        y += 3;
    }
    if (scritti < e.dopo.size()) b7_.disegna(t, x2, fo.y + 418, "E ALTRE " + std::to_string(e.dopo.size() - scritti), tinta::S_GRIGIO);
    // in fondo, se resta posto, come si legge la pagina: la scala dei gradi (prove.hpp, dossier 23 §4.8) e i quattro valori
    const int yl = fo.y + 300;
    if (y_prove < yl - 8) {
        fogli::sezione(t, b7_, x1, yl, x1 + largo, "LA SCALA DELLE PROVE", tinta::S_GRIGIO);
        static constexpr const char* GRADI[9] = {"RUMORE", "TRACCIA", "TRACCIA REGISTRATA", "RADIO O EMISSIONE", "TESTIMONI TERZI", "FOTO", "SAGOMA E FRAMMENTI", "ROTTAMI", "UN UOMO"};
        for (int g = 1; g <= 9; ++g) {
            const int yy = yl + 3 + g * 11;
            const std::uint8_t c = g >= 6 ? tinta::MATITA_ROSSA + 1 : tinta::GRAFITE;
            b7_.disegna(t, x1, yy, std::to_string(g), g >= 6 ? c : tinta::S_NERO);
            for (int k = 0; k < 9; ++k) t.linea_verticale(x1 + 10 + k * 2, k < g ? yy + 1 : yy + 5, yy + 6, k < g ? c : tinta::FOGLIO + 9);
            b7_.disegna(t, x1 + 34, yy, GRADI[g - 1], tinta::S_NERO);
        }
    }
    if (y < yl - 8) {
        fogli::sezione(t, b7_, x2, yl, x2 + largo, "I QUATTRO VALORI", tinta::S_GRIGIO);
        static constexpr const char* VALORI[4][2] = {{"RILEVATO", "QUALCUNO HA VISTO QUALCOSA"}, {"CORRELATO", "È UN AEREO, E STAVA LÌ"}, {"ATTRIBUITO", "È DI QUEL PAESE"}, {"INTENZIONE", "L'HA VOLUTO"}};
        for (int k = 0; k < 4; ++k) b7_.disegna(t, x2, yl + 14 + k * 14, VALORI[k][0], tinta::S_NERO), b7_.disegna(t, x2 + 88, yl + 14 + k * 14, VALORI[k][1], tinta::S_GRIGIO);
    }
}

// 0.96 (regola fascicolo_096; app/fascicolo.hpp, T12, P3): i fatti del volo per il fascicolo. Letture: niente torna nel volo
FattiFascicolo ScenaMissione::fatti_fascicolo() const {
    FattiFascicolo f;
    if (!volo_ || !missione_) return f;
    f.seme = (volo_->difesa() ? volo_->difesa()->seme() : 1986) ^ seme_da_nome(dm_.nome);
    f.guerra = dm_.guerra;
    f.esito = volo_->esito_prove();
    f.indizi = volo_->prove().indizi();
    f.orologio = [this](double t) { return dm_.orologio(t); };
    const VoloProva::Incidente& inc = volo_->incidente();
    if (inc.c_e) {
        f.incidente = true, f.incidente_del_foglio = inc.del_foglio, f.incidente_chi = inc.chi, f.incidente_patto = inc.patto, f.incidente_t = inc.t;
        f.incidente_distanza_m = inc.distanza_m;
        f.accanto = volo_->accanto();
        // dove, rispetto a una città: «a 23 km a nord-est di Erfurt»
        double bx = 0.0, by = 0.0;
        volo_->terreno().metri(ERFURT_LAT, ERFURT_LON, bx, by);
        static constexpr const char* VERSI[8] = {"nord", "nord-est", "est", "sud-est", "sud", "sud-ovest", "ovest", "nord-ovest"};
        const double az = std::atan2(inc.x - bx, inc.y - by) * 180.0 / 3.141592653589793;
        const int k = (static_cast<int>(std::lround((az < 0.0 ? az + 360.0 : az) / 45.0)) % 8 + 8) % 8;
        f.incidente_luogo = "a " + numero(std::hypot(inc.x - bx, inc.y - by) / 1000.0, 0) + " km a " + VERSI[k] + " di Erfurt";
    }
    const VoloProva::Scorta& sc = volo_->scorta();
    if (sc.c_e) {
        f.scorta = true, f.scorta_chi = sc.chi, f.seguito_s = sc.seguito_s, f.t_cella = sc.t_cella, f.cella_chi = sc.cella_chi, f.t_minaccia = sc.t_minaccia, f.minaccia_chi = sc.minaccia_chi;
        f.avvicinati = sc.avvicinati;
        for (const FaseEsercizio& q : dm_.compiti.tratti)
            if (q.fine == FaseEsercizio::Fine::segui) f.chiesto_s += q.valore;
    }
    const double partenza_s = dm_.ora[0] * 3600.0 + dm_.ora[1] * 60.0 + dm_.ora[2];
    if (eventi_096_.tempelhof) f.tempelhof = true, f.tempelhof_t = eventi_096_.tempelhof_ora_s - partenza_s;
    f.rapporti_isolati = volo_->coincidenze().isolati();
    if (const auto& q = missione_->giudizio_del_gradino()) f.sorvolo = q->giudizio_differito;
    return f;
}

std::vector<RigaFascicolo> ScenaMissione::fascicolo() const {
    if (!volo_ || !missione_ || !volo_->regole().fascicolo_096) return {};
    return componi_fascicolo(fatti_fascicolo());
}

// 0.96 (T12): il fascicolo, i giorni dopo per versioni. Ogni riga dice da che cosa nasce, in grigio sotto. Su e giù scorrono le righe
void ScenaMissione::pagina_fascicolo(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    fogli::foglio(t, fo, 12.8, fogli::Carta::macchina, 49);
    // due colonne come una cartella aperta: la seconda continua la prima
    const int colonna = fo.w / 2 - 24, x2 = fo.w / 2 + 6;
    if (!volo_->regole().fascicolo_096) {
        scrivi(t, fo.x + 8, fo.y + 6, "IL FASCICOLO: non c'è in questa versione del volo", 10);
        return;
    }
    const std::vector<RigaFascicolo> righe = fascicolo();
    scrivi(t, fo.x + 8, fo.y + 6, dm_.guerra ? "IL FASCICOLO: in pace, nei giorni dopo, sarebbe andata così" : "IL FASCICOLO: i giorni dopo, per versioni", 10);
    b7_.disegna(t, fo.x + 8, fo.y + 24, "OGNI RIGA DICE DA CHE COSA NASCE. NOMI E PERSONE INVENTATI", tinta::S_GRIGIO);
    t.linea_orizzontale(fo.x + 8, destra(fo) - 8, fo.y + 34, tinta::FOGLIO + 8);
    fogli::piega_verticale(t, {fo.x, fo.y + 38, fo.w, fo.h - 38}, fo.x + fo.w / 2);
    // le righe come si disegnano: l'intestazione d'una versione, poi per ogni voce il testo e la fonte, a capo dentro il foglio
    struct Riga {
        int x;
        std::string testo;
        std::uint8_t colore;
        int dopo;   // quanto spazio sotto
    };
    std::vector<Riga> v;
    // Lettura del registro già chiuso. Un evento non prova la causa di quello successivo.
    v.push_back({fo.x + 6, "DURANTE IL VOLO  /  REGISTRO EVENTI", tinta::S_GRIGIO, 11});
    for (const auto genere : {GenereEvento::danno, GenereEvento::radio}) {
        int n = 0;
        std::string prima, ultima;
        for (const auto& evento : eventi_d_) {
            if (evento.classe.genere != genere) continue;
            ultima = dm_.orologio(evento.t);
            if (++n == 1) prima = ultima;
        }
        std::string voce = genere == GenereEvento::danno ? "SEGNALAZIONI DI DANNO" : "VOCI RADIO";
        if (!n) voce += "  /  NESSUNA NEL REGISTRO";
        else if (n == 1) voce += "  /  UNA ALLE " + prima;
        else voce += "  /  " + std::to_string(n) + "     PRIMA " + prima + "     ULTIMA " + ultima;
        v.push_back({fo.x + 14, voce, tinta::S_NERO, 10});
    }
    v.push_back({fo.x + 6, dm_.guerra ? "DOPO IL VOLO  /  IPOTESI IN TEMPO DI PACE" : "DOPO IL VOLO  /  RICOSTRUZIONE", tinta::S_GRIGIO, 11});
    const std::string bilancio = "ATTRIBUZIONE DEL VOLO  /  " + maiuscolo_it(nome_negabilita(volo_->esito_prove().negabilita));
    v.push_back({fo.x + 14, bilancio, tinta::S_NERO, 15});
    int parte = -1;
    for (const RigaFascicolo& r : righe) {
        if (static_cast<int>(r.parte) != parte) {
            parte = static_cast<int>(r.parte);
            v.push_back({fo.x + 6, nome_parte_fascicolo(r.parte), tinta::S_GRIGIO, 11});
        }
        const std::string g = r.parte == RigaFascicolo::Parte::comando ? std::string() : "G+" + std::to_string(static_cast<int>(std::ceil(r.giorno))) + " ";
        const std::vector<std::string> a = a_capo_px(b7_, maiuscolo_it(g + (r.chi.empty() ? r.testo : r.chi + ": " + r.testo)), colonna - 8, 12);
        for (std::size_t k = 0; k < a.size(); ++k) v.push_back({fo.x + (k ? 26 : 14), a[k], tinta::S_NERO, 10});
        const std::vector<std::string> b = a_capo_px(b7_, "DA: " + maiuscolo_it(r.fonte), colonna - 20, 12);
        for (std::size_t k = 0; k < b.size(); ++k) v.push_back({fo.x + (k ? 38 : 26), b[k], tinta::S_GRIGIO, k + 1 == b.size() ? 13 : 10});
    }
    const int n = static_cast<int>(v.size());
    fascicolo_riga_d_ = std::clamp(fascicolo_riga_d_, 0, std::max(n - 1, 0));
    int i = fascicolo_riga_d_;
    // se tutto starebbe in una colonna sola, la seconda comincia a metà, da una voce intera o da una versione
    int tutto = 0, spezza = n;
    for (const Riga& r : v) tutto += r.dopo;
    if (i == 0 && tutto <= 370)
        for (int k = 1, h = v[0].dopo; k < n; h += v[static_cast<std::size_t>(k)].dopo, ++k)
            if ((v[static_cast<std::size_t>(k)].x == fo.x + 6 || v[static_cast<std::size_t>(k) - 1].dopo == 13) && h * 100 >= tutto * 48) {
                spezza = k;
                break;
            }
    for (int c = 0; c < 2; ++c)
        for (int y = fo.y + 44; i < (c ? n : spezza) && y + 8 <= fo.y + 414; ++i) {
            const Riga& r = v[static_cast<std::size_t>(i)];
            b7_.disegna(t, r.x + (c ? x2 : 2), y, r.testo, r.colore);
            y += r.dopo;
        }
    if (fascicolo_riga_d_ > 0 || i < n) b7_.disegna(t, fo.x + 8, fo.y + 418, "SU E GIÙ: LE ALTRE RIGHE (" + std::to_string(fascicolo_riga_d_ + 1) + "-" + std::to_string(i) + " DI " + std::to_string(n) + ")", tinta::S_GRIGIO);
}

// 0.84.1 (dossier 37 §8, S10): il verbale dell'intercettazione. Una riga per passo, con l'ora: il gesto fatto, se è stato visto, come è stato
// letto, che cosa è stato riferito a terra e che cosa ha deciso la terra. In rosso ciò che non è stato visto o capito, col perché
void ScenaMissione::pagina_verbale(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    fogli::foglio(t, fo, 13.4, fogli::Carta::quadretti, 50);
    const std::vector<RigaVerbale> v = volo_->verbale_segnali();
    scrivi(t, fo.x + 8, fo.y + 6, v.empty() ? "IL VERBALE: nessuna intercettazione in questo volo" : "IL VERBALE DELL'INTERCETTAZIONE: " + std::to_string(v.size()) + (v.size() == 1 ? " riga" : " righe"), 10);
    b7_.disegna(t, fo.x + 8, fo.y + 24, "IL GESTO, SE È STATO VISTO, COME È STATO LETTO, CHE COSA SI È RIFERITO E DECISO. IN ROSSO CIÒ CHE NON È PASSATO, E PERCHÉ", tinta::S_GRIGIO);
    t.linea_orizzontale(fo.x + 8, destra(fo) - 8, fo.y + 34, tinta::FOGLIO + 8);
    fogli::piega_verticale(t, {fo.x, fo.y + 38, fo.w, fo.h - 38}, fo.x + fo.w / 2);
    const int n = static_cast<int>(v.size());
    verbale_riga_d_ = std::clamp(verbale_riga_d_, 0, std::max(n - 1, 0));
    int i = verbale_riga_d_;
    for (int c = 0; c < 2; ++c) {
        const int x = fo.x + 8 + c * (fo.w / 2 + 4);
        for (int y = fo.y + 44; i < n; ++i) {
            const RigaVerbale& r = v[static_cast<std::size_t>(i)];
            const std::vector<std::string> righe = a_capo_px(b7_, maiuscolo_it(r.testo()), fo.w / 2 - 24 - 56);
            if (y + static_cast<int>(righe.size()) * 10 > fo.y + 414) break;
            const bool perso = !r.nota && (!r.visto || !r.capito);
            b7_.disegna(t, x, y, dm_.orologio(r.t), tinta::S_GRIGIO);
            for (const std::string& riga : righe) b7_.disegna(t, x + 56, y, riga, perso ? tinta::MATITA_ROSSA + 1 : r.nota ? tinta::S_GRIGIO : tinta::S_NERO), y += 10;
            y += 3;
        }
    }
    // senza intercettazione il foglio resta quello dei segnali: la tavola dell'ICAO del 1986, com'è nell'appendice C del manuale (segnali.hpp)
    if (v.empty()) {
        struct SegnaleIcao {
            const char *chi, *gesto, *vuole;
        };
        static constexpr SegnaleIcao LUI[] = {{"1", "Davanti a sinistra, dondola le ali; di notte anche le luci. Poi vira piano", "SEGUIMI"},
                                        {"2", "Si stacca di colpo, in salita", "PUOI PROSEGUIRE"},
                                        {"3", "Abbassa il carrello sopra una pista; di notte a fari accesi", "ATTERRA QUI"},
                                        {"–", "Una raffica davanti al muso, da un caccia del Patto", "L'ULTIMO AVVISO"}};
        static constexpr SegnaleIcao VOI[] = {{"–", "Dondolare le ali, e poi seguirlo", "CAPITO, ESEGUO"},
                                        {"4", "Carrello su, passando sopra la pista", "CAMPO INADATTO"},
                                        {"5", "Luci accese e spente a ritmo regolare", "NON POSSO ESEGUIRE"},
                                        {"6", "Luci accese e spente a ritmo irregolare", "EMERGENZA"}};
        // un aereo visto da davanti: «inclina» alza la punta dell'ala destra; col carrello, due gambe con la ruota
        const auto davanti = [&](int x, int y, int inclina, bool carrello, std::uint8_t c) {
            t.linea(x - 14, y + inclina, x + 14, y - inclina, c), t.linea(x - 9, y + 1 + inclina * 9 / 14, x + 9, y + 1 - inclina * 9 / 14, c);
            for (int d = -2; d <= 2; ++d) t.linea_orizzontale(x - (d == 0 ? 3 : 2), x + (d == 0 ? 3 : 2), y + d, c);
            const int coda = inclina / 3;
            t.linea(x, y, x - coda, y - 9, c), t.linea(x - 5, y - 4 + coda, x + 5, y - 4 - coda, c);
            if (!carrello) return;
            for (const int d : {-6, 6}) t.linea_verticale(x + d, y + 1, y + 7, c), t.rettangolo_pieno(x + d - 1, y + 6, 3, 3, c);
        };
        const auto pista = [&](const Rettangolo& r) {
            const int xm = mezzo_x(r);
            t.linea(xm - 6, r.y + 32, xm - 26, fondo(r) - 4, tinta::GRAFITE), t.linea(xm + 6, r.y + 32, xm + 26, fondo(r) - 4, tinta::GRAFITE);
            t.linea_orizzontale(r.x + 4, destra(r) - 5, r.y + 32, tinta::FOGLIO + 6);
            for (int y = r.y + 36; y < fondo(r) - 5; y += 7) t.linea_verticale(xm, y, y + 3, tinta::GRAFITE);
        };
        // i lampi: quattro volte accese e spente. A ritmo regolare tutti gli intervalli uguali; irregolare, uno breve e uno lungo
        const auto lampi = [&](const Rettangolo& r, bool regolari) {
            davanti(mezzo_x(r), r.y + 18, 0, false, tinta::PENNA);
            for (const int d : {-14, 14}) cerchio(t, mezzo_x(r) + d, r.y + 18, 4, tinta::MATITA_ROSSA + 1);
            int x = r.x + 8;
            for (int k = 0; k < 4; ++k) {
                const int acceso = regolari ? 8 : 4, spento = regolari ? 8 : 12;
                t.rettangolo_pieno(x, r.y + 40, acceso, 9, tinta::MATITA_ROSSA + 1);
                t.linea_orizzontale(x + acceso, x + acceso + spento - 1, r.y + 48, tinta::GRAFITE);
                x += acceso + spento;
            }
        };
        const auto vignetta = [&](const Rettangolo& r, bool nostra, int k) {
            t.rettangolo_pieno(r.x, r.y, r.w, r.h, tinta::FOGLIO + 15);
            t.cornice(r.x, r.y, r.w, r.h, tinta::GRAFITE);
            const int xm = mezzo_x(r);
            if (k == 0) {   // il dondolio: a sinistra, a destra, a sinistra
                davanti(xm, r.y + 26, 9, false, tinta::FOGLIO + 5), davanti(xm, r.y + 26, -9, false, tinta::PENNA);
                for (const int d : {-1, 1}) {
                    t.linea(xm + d * 24, r.y + 18, xm + d * 26, r.y + 26, tinta::MATITA_ROSSA + 1), t.linea(xm + d * 26, r.y + 26, xm + d * 24, r.y + 34, tinta::MATITA_ROSSA + 1);
                    t.linea(xm + d * 24, r.y + 34, xm + d * 21, r.y + 32, tinta::MATITA_ROSSA + 1), t.linea(xm + d * 24, r.y + 18, xm + d * 21, r.y + 20, tinta::MATITA_ROSSA + 1);
                }
            } else if (!nostra && k == 1) {   // lo stacco: la strada in salita, virando via
                int xa = r.x + 6, ya = fondo(r) - 8;
                for (int q = 1; q <= 12; ++q) {
                    const int xb = r.x + 6 + q * 4, yb = fondo(r) - 8 - q * q / 5;
                    if (q % 3) t.linea(xa, ya, xb, yb, tinta::MATITA_ROSSA + 1);
                    xa = xb, ya = yb;
                }
                davanti(r.x + 56, r.y + 17, 11, false, tinta::PENNA);
            } else if (!nostra && k == 2) {
                pista(r), davanti(xm, r.y + 15, 0, true, tinta::PENNA);
            } else if (!nostra) {   // la raffica: i traccianti gli passano davanti
                davanti(r.x + 20, r.y + 18, 0, false, tinta::PENNA);
                for (int q = 0; q < 5; ++q) t.linea(r.x + 26 + q * 9, r.y + 24 + q * 5, r.x + 30 + q * 9, r.y + 26 + q * 5, tinta::MATITA_ROSSA + 1);
            } else if (k == 1) {   // il carrello su: la freccia verso l'alto
                pista(r), davanti(xm, r.y + 15, 0, false, tinta::PENNA);
                t.linea_verticale(xm + 24, r.y + 10, r.y + 24, tinta::MATITA_ROSSA + 1), t.linea(xm + 24, r.y + 10, xm + 21, r.y + 14, tinta::MATITA_ROSSA + 1), t.linea(xm + 24, r.y + 10, xm + 27, r.y + 14, tinta::MATITA_ROSSA + 1);
            } else
                lampi(r, k == 2);
        };
        const auto tavola = [&](int x, const char* titolo, const SegnaleIcao* q, bool nostra) {
            fogli::sezione(t, b7_, x, fo.y + 48, x + fo.w / 2 - 28, titolo);
            int y = fo.y + 72;
            for (int k = 0; k < 4; ++k, y += 84) {
                vignetta({x, y, 80, 64}, nostra, k);
                cerchio(t, x + 104, y + 22, 9, tinta::GRAFITE);
                b10_.disegna(t, x + 105, y + 17, q[k].chi, tinta::S_NERO, Allinea::centro);
                b10_.disegna(t, x + 124, y + 14, q[k].vuole, tinta::S_NERO);
                int yy = y + 32;
                for (const std::string& riga : a_capo_px(b7_, maiuscolo_it(q[k].gesto), fo.w / 2 - 164)) b7_.disegna(t, x + 124, yy, riga, tinta::S_GRIGIO), yy += 11;
            }
        };
        tavola(fo.x + 12, "LUI A VOI", LUI, false);
        tavola(fo.x + fo.w / 2 + 16, "VOI A LUI", VOI, true);
        b7_.disegna(t, fo.x + 12, fo.y + 418, "I SEGNALI D'INTERCETTAZIONE, TAVOLA ICAO DEL 1986. I NUMERI SONO LE SERIE", tinta::S_GRIGIO);
    }
    if (verbale_riga_d_ > 0 || i < n) b7_.disegna(t, fo.x + 8, fo.y + 418, "SU E GIÙ: LE ALTRE RIGHE (" + std::to_string(verbale_riga_d_ + 1) + "-" + std::to_string(i) + " DI " + std::to_string(n) + ")", tinta::S_GRIGIO);
}

// 1.1.0 (regola fkp_105): la pagina FOTO. I fotogrammi del ФКП in fila su una striscia di pellicola, il fotogramma scelto con i suoi numeri e,
// per gli oggetti dentro, che cosa se ne poteva leggere accanto alla verità. È il primo assaggio del tavolo luminoso, che arriva più avanti:
// niente lenti né marcature, la stampa è a punti interi (1.13.0: due punti dello schermo per punto della stampa). In volo il pilota non lo sa (C8)
// gli oggetti d'un fotogramma: che cosa se ne poteva leggere, e che cos'erano. Una riga per oggetto; con meno di 620 punti
// colonne più strette, e va a capo solo il nome o la verità che non ci sta
void ScenaMissione::tabella_oggetti(Tela& t, const std::vector<OggettoFkp>& oggetti, int tutti, const std::string& nessuno, const Rettangolo& r) {
    const DatiFkp& dati = volo_->dati_fkp();
    const auto km = [](double m) { return numero(m / 1000.0, m < 10000.0 ? 1 : 0); };
    const auto metri = [](double m) { return !std::isfinite(m) ? std::string("—") : m >= 10.0 ? numero(m, 0) : numero(m, m >= 1.0 ? 1 : 2); };
    const bool larga = r.w >= 620;
    // larga: nome, lettura, distanza, verità. Stretta: nome, lettura, verità, e la distanza in fondo
    const int xl = larga ? r.x + r.w * 28 / 100 : r.x + r.w * 33 / 100, xd = larga ? r.x + r.w * 60 / 100 : destra(r) - 66, xv = larga ? r.x + r.w * 75 / 100 : r.x + r.w * 66 / 100;
    const int fine_nome = xl - 6, fine_letto = (larga ? xd : xv) - 6, fine_vero = larga ? destra(r) : xd - 4;
    int y = r.y;
    b7_.disegna(t, r.x, y, "DENTRO IL FOTOGRAMMA (" + std::to_string(tutti) + ")", tinta::S_GRIGIO);
    b7_.disegna(t, xv, y, "LA VERITÀ", tinta::S_GRIGIO);
    b7_.disegna(t, xl, y, "SI POTEVA LEGGERE", tinta::S_GRIGIO);
    b7_.disegna(t, xd, y, "D KM  DETT. M", tinta::S_GRIGIO);
    t.linea_orizzontale(r.x, destra(r), y + 10, tinta::FOGLIO + 8);
    y += 14;
    if (oggetti.empty()) b7_.disegna(t, r.x, y, nessuno, tinta::S_NERO);
    int scritti = 0;
    for (const OggettoFkp& o : oggetti) {
        const ClasseFkp& cl = [&]() -> const ClasseFkp& {
            for (const ClasseFkp& c : dati.classi)
                if (c.nome == o.classe) return c;
            return dati.classi.back();
        }();
        std::string letto;
        switch (o.lettura) {
            case LetturaFkp::identificato: letto = "IDENTIFICATO: " + maiuscolo_it(o.nome); break;
            case LetturaFkp::riconosciuto: letto = "RICONOSCIUTO: " + cl.titolo; break;
            case LetturaFkp::rilevato: letto = "RILEVATO: UN OGGETTO"; break;
            default: letto = "NIENTE"; break;
        }
        std::string vero = o.esca ? "UN'ESCA" : o.relitto ? "UN RELITTO" : cl.titolo;
        if (o.mimetizzato) vero += ", MIMETIZZATO";
        const auto nomi = a_capo_px(b7_, maiuscolo_it(o.nome), fine_nome - r.x), veri = a_capo_px(b7_, vero, fine_vero - xv);
        const int righe = static_cast<int>(std::max<std::size_t>({nomi.size(), veri.size(), 1}));
        if (y + righe * 10 + 1 > fondo(r) - 10) break;
        ++scritti;
        for (std::size_t k = 0; k < nomi.size(); ++k) b7_.disegna(t, r.x, y + static_cast<int>(k) * 10, fogli::entro(b7_, nomi[k], fine_nome - r.x), tinta::S_NERO);
        b7_.disegna(t, xl, y, fogli::entro(b7_, letto, fine_letto - xl), o.lettura == LetturaFkp::niente ? tinta::S_GRIGIO : o.esca && o.lettura >= LetturaFkp::riconosciuto ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        b7_.disegna(t, xd, y, km(o.distanza_m) + "  " + metri(o.grd_m), tinta::S_GRIGIO);
        for (std::size_t k = 0; k < veri.size(); ++k) b7_.disegna(t, xv, y + static_cast<int>(k) * 10, fogli::entro(b7_, veri[k], fine_vero - xv), o.esca ? tinta::MATITA_ROSSA + 1 : tinta::S_GRIGIO);
        y += righe * 10 + 1;
    }
    if (scritti < tutti) b7_.disegna(t, r.x, fondo(r) - 8, "E ALTRI " + std::to_string(tutti - scritti), tinta::S_GRIGIO);
}

void ScenaMissione::pagina_foto(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const Rettangolo& pe = foglio_debriefing::PELLICOLA;
    fogli::foglio(t, fo, 13.2, fogli::Carta::cartoncino, 51);
    const auto& foto = volo_->fotogrammi_fkp();
    const DatiFkp& dati = volo_->dati_fkp();
    const int n = static_cast<int>(foto.size());
    static constexpr const char* CANALI[3] = {"TV", "BL", "IR"};
    static constexpr const char* CAMPI[3] = {"×1", "×3,5", "×16"};
    const auto km = [](double m) { return numero(m / 1000.0, m < 10000.0 ? 1 : 0); };
    const auto metri = [](double m) { return !std::isfinite(m) ? std::string("—") : m >= 10.0 ? numero(m, 0) : numero(m, m >= 1.0 ? 1 : 2); };
    if (!volo_->regole().fkp_105) {
        scrivi(t, fo.x + 8, fo.y + 4, "LE FOTO: in questo volo il fotoregistratore della torretta non c'era (nastro di prima della 1.1.0).", 10);
        return;
    }
    // 1.2.0 (regola rakurs_106): le linguette del rullo; i tre sensori del «Rakurs» e l'ELINT hanno la loro pagina
    if (volo_->regole().rakurs_106) {
        linguette_rullo(t);
        if (rullo_d_ >= 1 && rullo_d_ <= 3) {
            foto_rakurs(t);
            return;
        }
        if (rullo_d_ == 4) {
            foto_elint(t);
            return;
        }
        if (rullo_d_ == RULLO_ID) {   // 1.3.0
            foto_identificazione(t);
            return;
        }
        if (rullo_d_ == RULLO_VALORE) {   // 1.4.0
            foto_valore(t);
            return;
        }
    }
    {
        int raffiche = 0, mano = 0, automatici = 0;
        for (const auto& f : foto) (f.modo == ModoFkp::raffica ? raffiche : f.modo == ModoFkp::automatico ? automatici : mano) += 1;
        b7_.disegna(t, fo.x + 8, fo.y + 4, "LE FOTO: " + std::to_string(n) + " SU " + std::to_string(dati.fotogrammi) + " (" + std::to_string(mano) + " A MANO, " +
                                   std::to_string(raffiche) + " IN RAFFICA, " + std::to_string(automatici) + " AUTOMATICHE)", tinta::S_NERO);
    }
    if (n == 0) {
        scrivi(t, fo.x + 8, fo.y + 22, "Nessun fotogramma: K o il * del tastierino scattano, l'automatico vuole la torretta asservita o agganciata.", 11);
        striscia_pellicola(t, in(fo, 4, 48, 936, 88));   // la pellicola c'era: non è impressionata
        return;
    }
    foto_d_ = std::clamp(foto_d_, 0, n - 1);
    // la striscia: sette fotogrammi, quello scelto in mezzo, con le perforazioni e i punti del modo sul bordo (R4: due la raffica, uno gli altri)
    striscia_pellicola(t, pe);
    for (int k = 0; k < foglio_debriefing::MINIATURE_VISTE; ++k) {
        const int i = foto_d_ - foglio_debriefing::MINIATURE_VISTE / 2 + k;
        if (i < 0 || i >= n) continue;
        const FotogrammaFkp& f = foto[static_cast<std::size_t>(i)];
        const int x = foglio_debriefing::MINIATURE.x + k * foglio_debriefing::PASSO_PELLICOLA, y = pe.y + 6;
        stampa_grigi(t, f.grigi, f.w, f.h, x, y, 2);
        if (i == foto_d_) t.cornice(x - 1, y - 1, f.w / 2 + 2, f.h / 2 + 2, tinta::MATITA_ROSSA + 2), t.cornice(x - 2, y - 2, f.w / 2 + 4, f.h / 2 + 4, tinta::MATITA_ROSSA + 1);
        const int punti = f.modo == ModoFkp::raffica ? 2 : 1;
        for (int p = 0; p < punti; ++p) t.rettangolo_pieno(x + 104, y + 4 + p * 5, 2, 2, tinta::FOGLIO + 14);
        b7_.disegna(t, x, fondo(pe) + 3, std::to_string(f.numero) + "  " + dm_.orologio(f.t) + "  " + CANALI[std::clamp(f.canale, 0, 2)] +
                                   (f.canale == 2 ? std::string() : std::string(" ") + CAMPI[std::clamp(f.campo, 0, 2)]), i == foto_d_ ? tinta::S_NERO : tinta::S_GRIGIO);
        b7_.disegna(t, x, fondo(pe) + 12, (f.cielo ? std::string("CIELO") : "D " + km(f.distanza_m) + " KM") + "  GRADO " + std::to_string(f.grado), i == foto_d_ ? tinta::S_NERO : tinta::S_GRIGIO);
    }
    // il fotogramma scelto, due punti per punto, e i suoi numeri
    const FotogrammaFkp& f = foto[static_cast<std::size_t>(foto_d_)];
    const int yf = fondo(pe) + 22, xr = fo.x + 8 + 2 * f.w + 16;
    fogli::ombra(t, {fo.x + 6, yf - 2, 2 * f.w + 4, 2 * f.h + 4}, 2, tinta::FOGLIO + 6);
    t.rettangolo_pieno(fo.x + 6, yf - 2, 2 * f.w + 4, 2 * f.h + 4, blocco::NERI + 1);
    stampa_grigi(t, f.grigi, f.w, f.h, fo.x + 8, yf, 1, 2);
    int y = yf;
    const auto riga = [&](const std::string& s, std::uint8_t c = tinta::S_NERO) {
        b7_.disegna(t, xr, y, s, c);
        y += 11;
    };
    riga("FOTOGRAMMA " + std::to_string(f.numero) + " · " + dm_.orologio(f.t) + " · " + nome_modo(f.modo) + (f.nastro_s >= 0.0 ? " · SEGNO SUL NASTRO A " + numero(f.nastro_s, 0) + " S" : " · NASTRO FERMO"));
    riga(std::string("CANALE ") + (f.canale == 2 ? "TERMICO" : f.canale == 1 ? "BASSA LUMINOSITÀ" : "TV") + " · CAMPO " + numero(f.campo_gradi, f.campo_gradi < 2.0 ? 2 : 1) + "°" +
         (f.canale == 2 ? std::string() : std::string(" (") + CAMPI[std::clamp(f.campo, 0, 2)] + ")"));
    if (!f.torretta_fuori) {
        riga("LA TORRETTA ERA DENTRO: SULLO SCHERMO NON C'ERA IL MONDO", tinta::MATITA_ROSSA + 1);
    } else if (f.cielo) {
        riga("LA LINEA DI MIRA NON TOCCAVA IL TERRENO", tinta::MATITA_ROSSA + 1);
    } else {
        riga("DISTANZA " + km(f.distanza_m) + " KM · DEPRESSIONE " + numero(f.depressione_gradi, 1) + "° · LUCE " + (f.lux >= 10.0 ? numero(f.lux, 0) : numero(f.lux, 3)) + " LUX");
        riga("UNA COPPIA DI RIGHE: " + metri(f.grd_perp_m) + " M LUNGO LA VISTA, " + metri(f.grd_suolo_m) + " M SUL TERRENO");
        riga("MOSSO NELLA POSA DI 1/" + numero(1.0 / dati.posa_s, 0) + " S: " + metri(f.mosso_m) + " M · CONTRASTO " + numero(f.contrasto, 2));
        riga("DETTAGLIO CHE RESTA: " + metri(f.grd_m) + " M", tinta::S_NERO);
        y += 3;
        b10_.disegna(t, xr, y, "GRADO DI LEGGIBILITÀ " + std::to_string(f.grado) + " SU 9", f.grado >= 5 ? tinta::MATITA_BLU + 1 : f.grado >= 3 ? tinta::S_NERO : tinta::MATITA_ROSSA + 1);
        y += 16;
        b7_.disegna(t, xr, y, "SCALA TIPO NIIRS, STRUMENTO DEL GIOCO: 9 SOTTO 0,10 M, 5 FINO A 1,2 M, 1 OLTRE 9 M", tinta::S_GRIGIO);
        y += 11;
    }
    // gli oggetti dentro: che cosa se ne poteva leggere, e che cos'erano
    const int yo = yf + 118;
    tabella_oggetti(t, f.oggetti, f.oggetti_tutti, f.torretta_fuori ? "NIENTE DI NOTO DENTRO IL RIQUADRO" : "—", {xr, yo, destra(fo) - 12 - xr, fo.y + 416 - yo});
    b7_.disegna(t, destra(fo) - 12, fo.y + 420, "SU E GIÙ: IL FOTOGRAMMA · PAGSU E PAGGIÙ: DIECI", tinta::S_GRIGIO, Allinea::destra);
}

// --- 1.2.0 (regola rakurs_106): i rulli del «Rakurs» e l'ELINT sulla pagina FOTO ---

void ScenaMissione::linguette_rullo(Tela& t) {
    static constexpr const char* NOMI[RULLI_FOTO] = {"ФКП", "PAN", "OBL", "IR", "ELINT", "ID", "VAL"};
    const int n = rulli_foto(), ll = larghezza_linguetta_rullo();
    for (int k = 0; k < n; ++k) {
        const Rettangolo r = foglio_debriefing::linguetta_rullo(k, n, ll);
        const bool scelto = k == rullo_d_;
        for (int y = r.y; y < fondo(r); ++y)
            for (int x = r.x + 1; x < destra(r) - 1; ++x) t.pixel(x, y, fogli::sfuma(x, y, tinta::FOGLIO, scelto ? 15.0 : 11.4 - (y - r.y) * 0.12, 8, 15));
        t.cornice(r.x + 1, r.y, r.w - 2, r.h, scelto ? tinta::S_NERO : tinta::S_GRIGIO);
        b7_.disegna(t, r.x + r.w / 2, r.y + 3, NOMI[k], scelto ? tinta::S_NERO : tinta::S_GRIGIO, Allinea::centro);
    }
}

// 1.13.0: un rullo senza fotogrammi non è un foglio bianco. A sinistra la scheda del sensore (rakurs.toml) e che cosa abbraccia; a destra il volo fatto:
// la quota sul suolo contro il campo di quote del sensore, o per l'ELINT i contatti della Beryoza. Tutto dai dati e dalla telemetria
void ScenaMissione::rullo_vuoto(Tela& t, SensoreRakurs s, int y0) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const DatiRakurs& dr = volo_->dati_rakurs();
    const bool elint = s == SensoreRakurs::elint, ir = s == SensoreRakurs::ir, obl = s == SensoreRakurs::obliqua;
    const auto& p = obl ? dr.obliqua : dr.panoramica;
    const double q_min = ir ? dr.ir.quota_min : p.quota_min, q_max = ir ? dr.ir.quota_max : p.quota_max, utile = ir ? dr.ir.utile_deg : p.utile_deg;
    const double RAD = std::numbers::pi / 180.0;
    const int x0 = fo.x + 12, x1 = x0 + 360;
    // --- la scheda ---
    fogli::sezione(t, b7_, x0, y0, x1, std::string("IL SENSORE: ") + nome_sensore(s));
    int y = y0 + 16;
    const auto riga = [&](const std::string& a, const std::string& b) {
        b7_.disegna(t, x0, y, a, tinta::S_GRIGIO);
        b7_.disegna(t, x1, y, b, tinta::S_NERO, Allinea::destra);
        for (int x = x0 + b7_.misura(a) + 4; x < x1 - b7_.misura(b) - 4; x += 4) t.pixel(x, y + 6, tinta::GRAFITE + 1);
        y += 12;
    };
    if (elint) {
        riga("BANDA", numero(dr.elint.f_min_ghz, 0) + "–" + numero(dr.elint.f_max_ghz, 0) + " GHZ");
        riga("SETTORI, UNO PER LATO", numero(dr.elint.settore_deg, 1) + "°");
        riga("IN ELEVAZIONE", "±" + numero(dr.elint.el_deg, 0) + "°");
        riga("NASTRO", numero(dr.elint.nastro_h, 1) + " ORE");
        riga("ANALISI A TERRA", numero(dr.elint.analisi_h_per_h, 0) + " ORE PER ORA DI NASTRO");
    } else {
        riga("CAMPO DI QUOTE SUL SUOLO", numero(q_min, 0) + "–" + numero(q_max, 0) + " M");
        if (ir) {
            riga("RISOLUZIONE ANGOLARE", numero(dr.ir.ifov_mrad, 1) + " MRAD");
            riga("PELLICOLA", minuti_secondi(dr.ir.pellicola_s));
            riga("LUCE", "NON SERVE: VEDE IL CALORE");
        } else {
            riga("OBIETTIVO", numero(p.focale_mm, p.focale_mm < 100.0 ? 1 : 0) + " MM, F/" + numero(p.diaframma, 1));
            riga("PELLICOLA", std::to_string(p.fotogrammi) + " FOTOGRAMMI");
            riga("LUCE MINIMA", numero(p.lux_min, 0) + " LUX, SOLE A " + numero(p.sole_min_deg, 0) + "°");
        }
        const auto largo = [&](double h) {
            const auto a = traverso_obliqua(h, p.depressione_deg, p.campo_deg);
            return obl ? std::abs(a[1] - a[0]) : 2.0 * h * std::tan(utile * RAD);
        };
        riga("STRISCIA A TERRA, ALLE DUE QUOTE", numero(largo(q_min) / 1000.0, 1) + " E " + numero(largo(q_max) / 1000.0, 1) + " KM");
    }
    // --- che cosa abbraccia: visto da dietro, o dall'alto per l'ELINT ---
    y += 8;
    fogli::sezione(t, b7_, x0, y, x1, elint ? "CHE COSA ASCOLTA, DALL'ALTO" : "CHE COSA ABBRACCIA, DA DIETRO", tinta::S_GRIGIO);
    const Rettangolo rd{x0, y + 14, x1 - x0, fo.y + 412 - y - 14};
    // l'obliqua guarda da un lato, quasi all'orizzonte: l'aereo sta a sinistra e il suolo vicino, così si vede dove il fascio lo tocca
    const int cx = obl ? rd.x + 14 : mezzo_x(rd), ay = elint ? mezzo_y(rd) : rd.y + 12, terra = obl ? ay + 36 : fondo(rd) - 16;
    const double g1 = obl ? p.depressione_deg - p.campo_deg / 2.0 : 0.0, g2 = obl ? p.depressione_deg + p.campo_deg / 2.0 : 0.0;
    for (int yy = rd.y; yy < (elint ? fondo(rd) : terra); ++yy)
        for (int xx = rd.x; xx < destra(rd); ++xx) {
            const double dx = xx - cx, dy = yy - ay;
            const double sotto = std::atan2(dy, std::abs(dx)) / RAD;   // gradi sotto l'orizzonte
            const bool dentro = elint ? std::abs(sotto) <= dr.elint.settore_deg / 2.0 : obl ? dx > 0 && sotto >= g1 && sotto <= g2 : dy > 0 && 90.0 - sotto <= utile;
            if (dentro && BAYER4[yy & 3][xx & 3] < 4) t.pixel(xx, yy, tinta::MATITA_BLU + 2);
        }
    if (!elint) {
        for (int xx = rd.x; xx < destra(rd); ++xx)
            for (int yy = terra; yy < terra + 5; ++yy) t.pixel(xx, yy, fogli::sfuma(xx, yy, tinta::LEGNO, 12.0 - (yy - terra), 6, 13));
        t.linea(cx - 9, ay, cx + 9, ay, tinta::S_NERO), t.linea(cx - 5, ay - 4, cx - 3, ay, tinta::S_NERO), t.linea(cx + 5, ay - 4, cx + 3, ay, tinta::S_NERO);
        t.rettangolo_pieno(cx - 2, ay - 1, 5, 3, tinta::S_NERO);
        b7_.disegna(t, mezzo_x(rd), terra + 8, obl ? "DA UN LATO PER VOLTA, DA " + numero(g1, 1) + "° A " + numero(g2, 1) + "° SOTTO L'ORIZZONTE" : "±" + numero(utile, 0) + "° DI TRAVERSO", tinta::S_GRIGIO, Allinea::centro);
    } else {
        t.linea(cx, ay - 12, cx, ay + 10, tinta::S_NERO), t.linea(cx, ay - 4, cx - 10, ay + 6, tinta::S_NERO), t.linea(cx, ay - 4, cx + 10, ay + 6, tinta::S_NERO);
        t.linea(cx - 10, ay + 6, cx + 10, ay + 6, tinta::S_NERO);
        b7_.disegna(t, rd.x, fondo(rd) - 10, "IN VOLO DICE SOLO IL LATO", tinta::S_GRIGIO);
    }
    // --- il volo fatto ---
    const auto& tel = missione_->telemetria();
    const int gx = fo.x + 444, gx1 = destra(fo) - 16, gw = gx1 - gx, gy = y0 + 18, gh = fo.y + 376 - gy;
    fogli::sezione(t, b7_, gx - 44, y0, gx1, elint ? "IN QUESTO VOLO: I CONTATTI SULLA BERYOZA" : "IN QUESTO VOLO: LA QUOTA SUL SUOLO E IL CAMPO DEL SENSORE");
    if (tel.empty()) return;
    const double durata = std::max(missione_->tempo(), 1.0);
    const auto x_di = [&](double q) { return gx + std::clamp(static_cast<int>(q / durata * (gw - 1)), 0, gw - 1); };
    const auto valore = [&](const CampioneVolo& q) { return elint ? static_cast<double>(q.minacce) : static_cast<double>(q.z - q.suolo); };
    double v_max = elint ? 4.0 : q_min * 1.5;
    for (const CampioneVolo& q : tel) v_max = std::max(v_max, valore(q));
    const double passo = elint ? (v_max > 10.0 ? 5.0 : 1.0) : v_max > 6000.0 ? 2000.0 : v_max > 3000.0 ? 1000.0 : v_max > 1200.0 ? 500.0 : 200.0;
    v_max = std::ceil(v_max / passo) * passo;
    const auto y_di = [&](double v) { return gy + gh - static_cast<int>(std::clamp(v / v_max, 0.0, 1.0) * gh); };
    if (!elint) {
        for (int yy = y_di(q_max); yy <= y_di(q_min); ++yy)
            for (int xx = gx; xx < gx1; ++xx)
                if (BAYER4[yy & 3][xx & 3] < 2) t.pixel(xx, yy, tinta::MATITA_BLU + 2);
        t.linea_orizzontale(gx, gx1 - 1, y_di(q_min), tinta::MATITA_BLU + 1);
        if (q_max <= v_max) t.linea_orizzontale(gx, gx1 - 1, y_di(q_max), tinta::MATITA_BLU + 1);
    }
    for (double v = 0.0; v <= v_max; v += passo) {
        t.linea_orizzontale(gx, gx1 - 1, y_di(v), tinta::FOGLIO + 8);
        b7_.disegna(t, gx - 4, y_di(v) - 3, numero(v, 0), tinta::S_NERO, Allinea::destra);
    }
    const int ogni = durata > 3600.0 ? 10 : durata > 900.0 ? 5 : 1;
    for (int k = 0; k * 60.0 < durata; k += ogni) {
        t.linea_verticale(x_di(k * 60.0), gy + gh, gy + gh + 3, tinta::GRAFITE);
        if (x_di(k * 60.0) < gx1 - 30) b7_.disegna(t, x_di(k * 60.0), gy + gh + 6, dm_.orologio(k * 60.0).substr(0, 5), tinta::S_GRIGIO);
    }
    int buoni = 0;   // la telemetria ha un campione al secondo
    for (const CampioneVolo& q : tel) buoni += elint ? q.minacce > 0 : q.z - q.suolo >= q_min && q.z - q.suolo <= q_max;
    for (std::size_t i = 1; i < tel.size(); ++i) t.linea(x_di(tel[i - 1].t), y_di(valore(tel[i - 1])), x_di(tel[i].t), y_di(valore(tel[i])), tinta::PENNA);
    b10_.disegna(t, gx - 44, fo.y + 398, (elint ? "CON ALMENO UN CONTATTO: " : "DENTRO IL CAMPO DI QUOTE: ") + minuti_secondi(buoni) + " SU " + minuti_secondi(static_cast<double>(tel.size())), tinta::S_NERO);
    b7_.disegna(t, gx - 44, fo.y + 414, elint ? "LA BERYOZA È L'AVVISATORE DI BORDO: NON È L'ELINT, E SENTE CON LE SUE BANDE" : "LA QUOTA NON BASTA: CONTANO ANCHE LUCE, VELOCITÀ, FOSCHIA E NUBI", tinta::S_GRIGIO);
}

void ScenaMissione::foto_rakurs(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const Rettangolo& pe = foglio_debriefing::PELLICOLA;
    const auto s = static_cast<SensoreRakurs>(rullo_d_ - 1);
    const DatiRakurs& dr = volo_->dati_rakurs();
    std::vector<const FotogrammaRakurs*> foto;
    for (const auto& f : volo_->fotogrammi_rakurs())
        if (f.sensore == s) foto.push_back(&f);
    const int n = static_cast<int>(foto.size());
    const auto km = [](double m) { return numero(m / 1000.0, m < 10000.0 ? 1 : 0); };
    const auto metri = [](double m) { return !std::isfinite(m) ? std::string("—") : m >= 10.0 ? numero(m, 0) : numero(m, m >= 1.0 ? 1 : 2); };
    const int carica = s == SensoreRakurs::panoramica ? dr.panoramica.fotogrammi : s == SensoreRakurs::obliqua ? dr.obliqua.fotogrammi : 0;
    {
        std::string testa = std::string(nome_sensore(s)) + ": " + std::to_string(n) + " FOTOGRAMMI";
        if (carica > 0) testa += " SU " + std::to_string(carica);
        else testa += ", " + minuti_secondi(std::min(dr.ir.pellicola_s, n * dr.ir.immagine_s)) + " DI " + minuti_secondi(dr.ir.pellicola_s);
        b7_.disegna(t, fo.x + 8, fo.y + 4, testa, tinta::S_NERO);
    }
    if (n == 0) {
        scrivi(t, fo.x + 8, fo.y + 22, volo_->strisce_rakurs().empty() && !volo_->rakurs_a_bordo() ? std::string("In questo volo il Rakurs non era nel carico.")
                                                                                       : std::string("Nessun fotogramma: sensore spento, finestrelle chiuse, o mai sopra un punto B."),
               11);
        if (volo_->rakurs_a_bordo()) striscia_pellicola(t, in(fo, 4, 48, 936, 56));
        rullo_vuoto(t, s, fo.y + (volo_->rakurs_a_bordo() ? 120 : 52));
        return;
    }
    foto_d_ = std::clamp(foto_d_, 0, n - 1);
    // la striscia della pellicola: le miniature a metà, il fotogramma scelto in mezzo, coi segni ogni cinque (R12)
    const FotogrammaRakurs& sc = *foto[static_cast<std::size_t>(foto_d_)];
    const int mw = sc.w / 2, mh = sc.h / 2, passo_x = passo_pellicola(), quanti = viste_pellicola();
    const Rettangolo str{pe.x, pe.y, pe.w, mh + 12};
    striscia_pellicola(t, str);
    for (int k = 0; k < quanti; ++k) {
        const int i = foto_d_ - quanti / 2 + k;
        if (i < 0 || i >= n) continue;
        const FotogrammaRakurs& f = *foto[static_cast<std::size_t>(i)];
        const int x = foglio_debriefing::MINIATURE.x + k * passo_x, y = str.y + 6;
        stampa_grigi(t, f.grigi, f.w, f.h, x, y, 2);
        if (i == foto_d_) t.cornice(x - 1, y - 1, mw + 2, mh + 2, tinta::MATITA_ROSSA + 2), t.cornice(x - 2, y - 2, mw + 4, mh + 4, tinta::MATITA_ROSSA + 1);
        if (f.segno_cinque()) t.rettangolo_pieno(x + mw + 3, y, 3, mh, tinta::FOGLIO + 14);
        b7_.disegna(t, x, fondo(str) + 3, std::to_string(f.numero) + "  " + dm_.orologio(f.t) + "  GRADO " + std::to_string(f.grado), i == foto_d_ ? tinta::S_NERO : tinta::S_GRIGIO);
    }
    // la stampa ingrandita a punti interi, con l'annotazione a margine sotto (R12): ora, numero, posizione, quota; il segno ogni cinque
    const FotogrammaRakurs& f = sc;
    const int y0 = fondo(str) + 16, volte = std::max(std::min(776 / f.w, 280 / f.h), 1), fw = f.w * volte, fh = f.h * volte;
    const bool bassa = fw > 500;   // le strisce della panoramica e dell'IR: i numeri e gli oggetti sotto, accanto la carta
    fogli::ombra(t, {fo.x + 6, y0, fw + 4, fh + 16}, 2, tinta::FOGLIO + 6);
    if (spia_scritte) spia_scritte->posa(fo.x + 6, y0, fw + 4, fh + 16);
    t.rettangolo_pieno(fo.x + 6, y0, fw + 4, fh + 16, blocco::NERI + 1);
    stampa_grigi(t, f.grigi, f.w, f.h, fo.x + 8, y0 + 2, 1, volte);
    {
        double lat = 0.0, lon = 0.0;
        volo_->terreno().gradi(f.x, f.y, lat, lon);
        const std::string margine = dm_.orologio(f.t) + " N" + std::to_string(f.numero) + " " + numero(lat, 3) + " " + numero(lon, 3) + " H" + numero(f.quota_m, 0);
        b7_.disegna(t, fo.x + 10, y0 + fh + 5, margine, tinta::FOGLIO + 14);
        if (f.segno_cinque()) t.rettangolo_pieno(fo.x + 8 + fw - 6, y0 + fh + 6, 4, 6, tinta::FOGLIO + 15);
    }
    // dov'era: un pezzo di carta attorno alla posizione scritta sul margine
    {
        const Rettangolo rc = bassa ? Rettangolo{fo.x + 8 + fw + 12, y0 + 2, destra(fo) - 12 - (fo.x + 8 + fw + 12), fh - 2} : Rettangolo{destra(fo) - 12 - 148, y0 + 2, 148, 148};
        const Terreno& ter = volo_->terreno();
        const double mx = 18000.0, my = mx * rc.h / rc.w;
        const double cx = std::clamp(f.x, ter.ovest() + mx, ter.est() - mx), cy = std::clamp(f.y, ter.sud() + my, ter.nord() - my);
        const VistaCarta v(cx - mx, cy - my, cx + mx, cy + my, rc);
        disegna_carta_muta(t, v);
        t.imposta_ritaglio(rc);
        int px = 0, py = 0, ax = 0, ay = 0;
        for (const FotogrammaRakurs* g : foto) {   // la strisciata intera, e in rosso questo fotogramma
            v.schermo(g->x, g->y, px, py);
            t.rettangolo_pieno(px, py, 2, 2, tinta::PENNA);
        }
        v.schermo(f.x, f.y, ax, ay);
        cerchio(t, ax, ay, 6, tinta::MATITA_ROSSA + 1, 2);
        t.togli_ritaglio();
        t.cornice(rc.x - 1, rc.y - 1, rc.w + 2, rc.h + 2, tinta::S_GRIGIO);
        b7_.disegna(t, rc.x, fondo(rc) + 5, bassa ? "DOV'ERA · 36 KM" : "DOV'ERA · 36 KM DI CARTA", tinta::S_GRIGIO);
    }
    const int xr = bassa ? fo.x + 8 : fo.x + 8 + fw + 16;
    int y = bassa ? y0 + fh + 28 : y0 + 2;
    const auto riga = [&](const std::string& q, std::uint8_t c = tinta::S_NERO) {
        b7_.disegna(t, xr, y, q, c);
        y += 11;
    };
    riga("FOTOGRAMMA " + std::to_string(f.numero) + " · " + dm_.orologio(f.t) + " · QUOTA " + numero(f.quota_m, 0) + " M, " + numero(f.quota_suolo_m, 0) + " SUL SUOLO" +
         (s == SensoreRakurs::obliqua ? (f.lato > 0 ? " · A DESTRA" : " · A SINISTRA") : ""));
    if (f.cielo) {
        riga("L'ASSE NON TOCCAVA IL TERRENO", tinta::MATITA_ROSSA + 1);
    } else {
        riga("DISTANZA " + km(f.distanza_m) + " KM · DEPRESSIONE " + numero(f.depressione_gradi, 1) + "° · LUCE " + (f.lux >= 10.0 ? numero(f.lux, 0) : numero(f.lux, 3)) + " LUX");
        riga("UNA COPPIA DI LINEE: " + metri(f.grd_perp_m) + " M LUNGO LA VISTA, " + metri(f.grd_suolo_m) + " M SUL TERRENO");
        riga("V/H " + numero(f.vh, 2) + " RAD/S · RATEO " + numero(f.rateo_deg_s, 2) + "°/S · MOSSO " + metri(f.mosso_m) + " M · CONTRASTO " + numero(f.contrasto, 2));
        riga("DETTAGLIO CHE RESTA: " + metri(f.grd_m) + " M" + (f.difetti ? " · RIPRESA ROVINATA: " + difetti_testo(f.difetti) : std::string()), f.difetti ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        y += 3;
        b10_.disegna(t, xr, y, "GRADO DI LEGGIBILITÀ " + std::to_string(f.grado) + " SU 9", f.grado >= 5 ? tinta::MATITA_BLU + 1 : f.grado >= 3 ? tinta::S_NERO : tinta::MATITA_ROSSA + 1);
        y += 16;
    }
    // gli oggetti dentro, con la lettura accanto alla verità
    const int xo = bassa ? fo.x + 452 : xr, yo = bassa ? y0 + fh + 28 : y0 + 176;
    tabella_oggetti(t, f.oggetti, f.oggetti_tutti, "NIENTE DI NOTO DENTRO IL RIQUADRO", {xo, yo, destra(fo) - 12 - xo, fo.y + 416 - yo});
    b7_.disegna(t, destra(fo) - 12, fo.y + 420, "SU E GIÙ: IL FOTOGRAMMA · PAGSU E PAGGIÙ: DIECI · / DEL TASTIERINO: IL RULLO", tinta::S_GRIGIO, Allinea::destra);
}

// le miniature sulla pellicola: quanto è lungo il passo e quante se ne vedono. Le usano il disegno e il clic
int ScenaMissione::passo_pellicola() const {
    if (rullo_d_ < 1 || rullo_d_ > 3) return foglio_debriefing::PASSO_PELLICOLA;
    for (const auto& f : volo_->fotogrammi_rakurs())
        if (f.sensore == static_cast<SensoreRakurs>(rullo_d_ - 1)) return f.w / 2 + 22;
    return foglio_debriefing::PASSO_PELLICOLA;
}
int ScenaMissione::viste_pellicola() const { return (std::clamp(foglio_debriefing::MINIATURE.w / passo_pellicola(), 1, foglio_debriefing::MINIATURE_VISTE) - 1) | 1; }

void ScenaMissione::foto_elint(Tela& t) {
    // al tavolo luminoso la verità non si dice (C8): né chi era, né dov'era, né lo scarto. Fino alla 1.12.0 il foglio era lo stesso del debriefing
    const bool al_tavolo = rientro_ == Rientro::tavolo;
    const Rettangolo fo = al_tavolo ? in(TELA, 8, 20, 944, 512) : foglio_debriefing::PAGINA;
    const DatiRakurs& dr = volo_->dati_rakurs();
    const auto& righe = volo_->righe_elint();
    const std::vector<AnalisiElint> an = analisi_elint(righe, dr, volo_->seme_sortita());
    double ore = 0.0;
    if (!righe.empty()) ore = (righe.back().t - righe.front().t) / 3600.0;
    b7_.disegna(t, fo.x + 8, fo.y + 4, "ELINT: " + std::to_string(righe.size()) + " RIGHE, " + std::to_string(an.size()) + " RADAR · A TERRA " + numero(dr.elint.analisi_h_per_h, 0) +
                               " H PER ORA (QUI " + numero(std::max(ore * dr.elint.analisi_h_per_h, 0.0), 1) + " H)", tinta::S_NERO);
    if (an.empty()) {
        scrivi(t, fo.x + 8, fo.y + 22, righe.empty() && !volo_->rakurs_a_bordo() ? std::string("In questo volo il Rakurs non era nel carico.") : std::string("L'ELINT non ha sentito niente: spento, o nessun radar fino a lui."), 11);
        if (!al_tavolo) rullo_vuoto(t, SensoreRakurs::elint, fo.y + 52);
        return;
    }
    // la carta: la traccia del volo, le ellissi dell'analisi a matita blu, la verità a matita rossa
    const Rettangolo rc = in(fo, 12, 20, al_tavolo ? 444 : 360, al_tavolo ? 456 : 376);
    double xa = 1e18, xb = -1e18, ya = 1e18, yb = -1e18;
    for (const AnalisiElint& a : an) {
        xa = std::min(xa, a.ex - a.a_km * 1000.0), xb = std::max(xb, a.ex + a.a_km * 1000.0);
        ya = std::min(ya, a.ey - a.a_km * 1000.0), yb = std::max(yb, a.ey + a.a_km * 1000.0);
        if (!al_tavolo) xa = std::min(xa, a.rx), xb = std::max(xb, a.rx), ya = std::min(ya, a.ry), yb = std::max(yb, a.ry);
    }
    for (const RigaElint& r : righe) xa = std::min(xa, r.x), xb = std::max(xb, r.x), ya = std::min(ya, r.y), yb = std::max(yb, r.y);
    const Terreno& ter = volo_->terreno();
    const double lato = std::max({xb - xa, yb - ya, 20000.0}) * 1.1, alto = std::min(lato * rc.h / rc.w, ter.nord() - ter.sud());
    const double xd = std::clamp((xa + xb - lato) / 2.0, ter.ovest(), std::max(ter.ovest(), ter.est() - lato));
    const double yd = std::clamp((ya + yb - alto) / 2.0, ter.sud(), std::max(ter.sud(), ter.nord() - alto));
    const VistaCarta v(xd, yd, xd + lato, yd + alto, rc);
    disegna_carta(t, v, !al_tavolo);
    t.imposta_ritaglio(rc);
    for (std::size_t i = 1; i < righe.size(); ++i) {
        if (righe[i].t - righe[i - 1].t > 5.0) continue;
        int ax, ay, bx, by;
        v.schermo(righe[i - 1].x, righe[i - 1].y, ax, ay);
        v.schermo(righe[i].x, righe[i].y, bx, by);
        t.linea(ax, ay, bx, by, tinta::PENNA);
    }
    for (std::size_t k = 0; k < an.size(); ++k) {
        const AnalisiElint& a = an[k];
        const double s = std::sin(a.asse_gradi * std::numbers::pi / 180.0), c = std::cos(a.asse_gradi * std::numbers::pi / 180.0);
        int px0 = 0, py0 = 0;
        for (int j = 0; j <= 72; ++j) {
            const double th = 2.0 * std::numbers::pi * j / 72.0, u = std::cos(th) * a.a_km * 1000.0, w = std::sin(th) * a.b_km * 1000.0;
            int px, py;
            v.schermo(a.ex + u * s + w * c, a.ey + u * c - w * s, px, py);
            if (j > 0) t.linea(px0, py0, px, py, tinta::MATITA_BLU + 1);
            px0 = px, py0 = py;
        }
        int ex, ey, vx, vy;
        v.schermo(a.ex, a.ey, ex, ey);
        b7_.disegna(t, ex + 3, ey - 4, std::to_string(k + 1), tinta::MATITA_BLU + 1);
        if (al_tavolo) continue;
        v.schermo(a.rx, a.ry, vx, vy);
        t.linea(vx - 3, vy - 3, vx + 3, vy + 3, tinta::MATITA_ROSSA + 1);
        t.linea(vx - 3, vy + 3, vx + 3, vy - 3, tinta::MATITA_ROSSA + 1);
    }
    t.togli_ritaglio();
    t.cornice(rc.x - 1, rc.y - 1, rc.w + 2, rc.h + 2, tinta::S_GRIGIO);
    b7_.disegna(t, rc.x, rc.y + rc.h + 6, al_tavolo ? "A MATITA BLU L'ELLISSE DELL'ANALISI: IL RADAR DOVREBBE ESSERE LÌ DENTRO" : "A MATITA BLU L'ELLISSE DELL'ANALISI, A ROSSO DOV'ERA DAVVERO", tinta::S_GRIGIO);
    // l'elenco, su due colonne: ciò che la pellicola dice (frequenza, ripetizione, lato), che cosa ne ricava l'analisi, e la verità
    const int W_COLONNA = al_tavolo ? 232 : 276, X_ELENCO = destra(rc) + 12, voce = al_tavolo ? 24 : 34;
    int x = X_ELENCO, y = fo.y + 20;
    std::size_t scritti = 0;
    const auto teste = [&] { b7_.disegna(t, x, y, "N  FREQ.  RIPET.  RIGHE PASS. BASE LATI", tinta::S_GRIGIO), t.linea_orizzontale(x, x + W_COLONNA - 8, y + 10, tinta::FOGLIO + 8), y += 14; };
    teste();
    for (std::size_t k = 0; k < an.size(); ++k) {
        if (y + voce - 4 > fondo(rc)) {
            if (x > X_ELENCO) break;
            x += W_COLONNA + 4, y = fo.y + 20;
            teste();
        }
        ++scritti;
        const AnalisiElint& a = an[k];
        b7_.disegna(t, x, y, std::to_string(k + 1) + "  " + numero(a.f_ghz, 1) + " GHZ  " + a.regime, tinta::S_NERO);
        b7_.disegna(t, x + 150, y, std::to_string(a.righe) + "  " + std::to_string(a.passate) + "  " + numero(a.base_km, 0) + " KM  " + (a.due_lati ? "2" : "1"), tinta::S_NERO);
        y += 10;
        const double scarto = std::hypot(a.ex - a.rx, a.ey - a.ry) / 1000.0;
        b7_.disegna(t, x + 14, y, "ELLISSE " + numero(a.a_km, 1) + " × " + numero(a.b_km, 1) + " KM" + (al_tavolo ? std::string{} : " · SCARTO " + numero(scarto, 1) + " KM" + (a.dentro() ? "" : " · FUORI")), tinta::MATITA_BLU + 1);
        if (!al_tavolo) b7_.disegna(t, x + 14, y + 10, fogli::entro(b7_, "ERA: " + maiuscolo_it(a.nome), W_COLONNA - 22), tinta::MATITA_ROSSA + 1);
        y += voce - 10;
    }
    // sotto l'elenco, se ci sta: quando si sentiva ognuno, e da che lato. È il nastro ELINT, riga per riga
    const double durata = std::max(missione_->tempo(), 1.0);
    const int alta = std::min((fondo(rc) - 24 - y - 34) / std::max(static_cast<int>(an.size()), 1), 48);
    if (x == X_ELENCO && scritti == an.size() && alta >= 14) {
        const int x1 = destra(fo) - 12, y1 = fondo(rc) - 14, y0 = y1 - alta * static_cast<int>(an.size()), gx = x + 20, gw = x1 - gx;
        const auto x_di = [&](double s) { return gx + std::clamp(static_cast<int>(s / durata * (gw - 1)), 0, gw - 1); };
        fogli::sezione(t, b7_, x, y0 - 16, x1, "QUANDO SI SENTIVA: SOPRA LA LINEA DA DESTRA, SOTTO DA SINISTRA", tinta::S_GRIGIO);
        for (std::size_t k = 0; k < an.size(); ++k) {
            const int ym = y0 + alta * static_cast<int>(k) + alta / 2, h = alta / 2 - 2;
            b7_.disegna(t, x, ym - 4, std::to_string(k + 1), tinta::MATITA_BLU + 1);
            t.rettangolo_pieno(gx, ym - h, gw, 2 * h + 1, tinta::FOGLIO + 15);
            for (const RigaElint& r : righe) {
                const AnalisiElint& a = an[k];
                if (r.radar != a.radar || (r.radar < 0 && (r.nome != a.nome || std::hypot(r.rx - a.rx, r.ry - a.ry) > 4000.0))) continue;
                const int hh = std::clamp(static_cast<int>(r.livello_db / 30.0 * h), 2, h);
                t.linea_verticale(x_di(r.t), r.lato > 0 ? ym - hh : ym, r.lato > 0 ? ym : ym + hh, tinta::MATITA_BLU + 1);
            }
            t.linea_orizzontale(gx, x1 - 1, ym, tinta::GRAFITE);
        }
        for (int m = 0; m * 60.0 < durata; ++m) {
            t.linea_verticale(x_di(m * 60.0), y1, y1 + 3, tinta::GRAFITE);
            if (m % (durata > 900.0 ? 5 : 1) == 0 && x_di(m * 60.0) < x1 - 30) b7_.disegna(t, x_di(m * 60.0), y1 + 6, dm_.orologio(m * 60.0).substr(0, 5), tinta::S_GRIGIO);
        }
    }
    if (scritti < an.size()) b7_.disegna(t, destra(fo) - 12, fondo(rc) + 4, "E ALTRI " + std::to_string(an.size() - scritti), tinta::S_GRIGIO, Allinea::destra);
    b7_.disegna(t, X_ELENCO, fondo(rc) + 6, "IN VOLO LA PAGINA RIC DICEVA SOLO IL RADAR E IL LATO.", tinta::S_GRIGIO);
    b7_.disegna(t, X_ELENCO, fondo(rc) + 16, "L'ELLISSE SI STRINGE CON PIÙ PASSATE E COI DUE LATI.", tinta::S_GRIGIO);
    if (!al_tavolo) b7_.disegna(t, destra(fo) - 12, fo.y + 420, "/ DEL TASTIERINO: IL RULLO", tinta::S_GRIGIO, Allinea::destra);
}

}  // namespace prizrak
