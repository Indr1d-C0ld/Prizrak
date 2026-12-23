// Il debriefing a pagine (0.54): non tutto su un foglio solo. Sommario, eventi con le figurine, profilo di volo, telemetria, radar, prove; sotto, per tutte, la linea del tempo a tacche.
// L'idea delle tacche per gravità e delle figurine viene dal progetto 688; le strisce dei radar sono nostre. Fuori dalla simulazione: si guarda quel che è successo, una volta finito.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "scena_missione.hpp"
#include "tavolo.hpp"
#include "testo.hpp"

namespace prizrak {

namespace {

using foglio_debriefing::TEMPO, foglio_debriefing::X_TEMPO, foglio_debriefing::W_TEMPO;   // dove stanno le cose: disposizioni.hpp
constexpr int FIG_W = 304, FIG_H = 168;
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

std::string due_cifre(double v, int decimali = 0) { return numero(v, decimali); }
// 0.96: il luogo d'un incidente si dice rispetto a una città che tutti conoscono (la base è segreta, e nessuna delle parti la nomina)
constexpr double ERFURT_LAT = 50.978, ERFURT_LON = 11.029;

}  // namespace

void ScenaMissione::debriefing_prepara() {
    pagina_d_ = evento_d_ = prima_riga_d_ = dir_x_d_ = dir_y_d_ = verbale_riga_d_ = pagina_sommario_d_ = foto_d_ = rullo_d_ = valore_riga_ = 0;
    eventi_d_.clear();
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
        const int n = static_cast<int>(pagine_sommario().size());
        if (c.bersaglio != 0) pagina_sommario_d_ = std::clamp(pagina_sommario_d_ + c.bersaglio, 0, std::max(n - 1, 0));
        const Rettangolo& r = RIGA_PAGINA_SOMMARIO;
        if (n > 1 && c.clic.tipo == ClicSchermo::Tipo::sinistro && contiene(r, c.clic.x, c.clic.y)) {
            pagina_sommario_d_ = std::clamp(pagina_sommario_d_ + (c.clic.x < r.x + r.w / 2 ? -1 : 1), 0, n - 1);
            return;
        }
    }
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
        foto_d_ = std::max(foto_d_ + (c.clic.x - foglio_debriefing::MINIATURE.x) / foglio_debriefing::PASSO_PELLICOLA - 2, 0);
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
    t.rettangolo_pieno(TEMPO.x, TEMPO.y, TEMPO.w, TEMPO.h, blocco::NERI + 1);
    t.cornice(TEMPO.x, TEMPO.y, TEMPO.w, TEMPO.h, tinta::GRAFITE);
    const double durata = std::max(missione_->tempo(), 1.0);
    b7_.disegna(t, TEMPO.x + 4, TEMPO.y + 3, dm_.orologio(0.0).substr(0, 5), blocco::NERI + 6);
    b7_.disegna(t, destra(TEMPO) - 4, TEMPO.y + 3, dm_.orologio(durata).substr(0, 5), blocco::NERI + 6, Allinea::destra);
    // sotto la linea: quando ti avevano. La nostra individuazione, secondo per secondo
    const int y_strisce = fondo(TEMPO) - 6;
    for (const CampioneVolo& q : missione_->telemetria()) {
        if (q.tracce == 0 && q.illuminato == 0) continue;
        const int x = X_TEMPO + static_cast<int>(q.t / durata * (W_TEMPO - 1));
        t.linea_verticale(x, y_strisce, y_strisce + 3, q.illuminato > 0 ? blocco::SPIE + 2 : blocco::AMBRA + 5);
    }
    // i minuti
    for (double s = 60.0; s < durata; s += 60.0) t.pixel(X_TEMPO + static_cast<int>(s / durata * (W_TEMPO - 1)), TEMPO.y + 1, blocco::NERI + 4);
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
        t.rettangolo_pieno(r.x, r.y, r.w, r.h, scelta ? tinta::FOGLIO + 13 : tinta::LEGNO + 3);
        b7_.disegna(t, r.x - 2 + foglio_debriefing::PASSO_LINGUETTA / 2, r.y + 4, NOMI_PAGINE[i], scelta ? tinta::S_NERO : tinta::FOGLIO + 12, Allinea::centro);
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
        default: pagina_sommario(t); break;
    }
    disegna_linea_tempo(t);
    // chi ha cambiato le regole lo vede scritto: il voto non vale come gli altri
    std::string piede = std::string("SINISTRA E DESTRA: PAGINA · SU E GIÙ: EVENTO · CLIC SULLA LINEA · INVIO: ") + (da_addestramento_ ? "AGLI ESERCIZI" : "NUOVA MISSIONE") + " · R: RIVEDI IL VOLO";
    const std::string q = volo_->regole().avviso();
    if (!q.empty()) piede = q.size() > 100 ? q.substr(0, 99) + "." : q;
    b7_.disegna(t, foglio_debriefing::PAGINA.x + 2, foglio_debriefing::Y_PIEDE, piede, q.empty() ? tinta::FOGLIO + 12 : tinta::MATITA_ROSSA);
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
    const int ax = foglio_debriefing::DESTRA.x, x = ax + 6, largo = ax + 288 - x, vx = ax + 262, stretto = vx - 19 - 5 - x;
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
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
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
    b7_.disegna(t, destra(fo) - 18, fo.y + 2, "ANALISI DEL VOLO DEL " + dm_.data.substr(0, dm_.data.find(' ')) + ("." + std::string(dm_.mese_del_volo(data_del_foglio_) < 10 ? "0" : "") + std::to_string(dm_.mese_del_volo(data_del_foglio_)) + ".86"), tinta::S_NERO, Allinea::destra);
    b10i_.disegna(t, fo.x + 14, fo.y + 246, "prevista", tinta::MATITA_ROSSA + 1);
    b10i_.disegna(t, fo.x + 104, fo.y + 246, "volata", tinta::PENNA);
    b10i_.disegna(t, fo.x + 184, fo.y + 246, "scoperto", tinta::MATITA_BLU + 1);
    for (int k = 0; k < 18; k += 6) t.linea(fo.x + 78 + k, fo.y + 253, fo.x + 81 + k, fo.y + 253, tinta::MATITA_ROSSA + 1);
    t.linea(fo.x + 152, fo.y + 253, fo.x + 174, fo.y + 253, tinta::PENNA);
    cerchio(t, fo.x + 254, fo.y + 252, 3, tinta::MATITA_BLU + 1);
    // il registratore: l'ultima immagine della torretta con una bomba in volo
    const Rettangolo rt = foglio_debriefing::REGISTRATORE;
    ombra_e_foglio(t, foglio_debriefing::FOGLIO_REGISTRATORE, tinta::GRAFITE);
    const auto& reg = volo_->registrazione();
    if (reg.w > 0) {
        for (int yy = 0; yy < rt.h; ++yy) {
            std::uint8_t* riga = t.riga(rt.y + yy);
            const int sy = std::min(reg.h - 1, yy * reg.h / rt.h);
            for (int xx = 0; xx < rt.w; ++xx) riga[rt.x + xx] = reg.pixel[static_cast<std::size_t>(sy) * reg.w + std::min(reg.w - 1, xx * reg.w / rt.w)];
        }
        b7_.disegna(t, rt.x + rt.w / 2, rt.y + rt.h - 12, "REG. TV · " + dm_.orologio(reg.t), blocco::AMBRA + 7, Allinea::centro, blocco::AMBRA);
    } else {
        t.rettangolo_pieno(rt.x, rt.y, rt.w, rt.h, blocco::AMBRA);
        b7_.disegna(t, rt.x + rt.w / 2, rt.y + rt.h / 2 - 4, "NESSUNA REGISTRAZIONE", blocco::AMBRA + 5, Allinea::centro);
    }
    // i numeri del volo, battuti a macchina
    const int ax = foglio_debriefing::DESTRA.x, ay = foglio_debriefing::DESTRA.y;
    ombra_e_foglio(t, foglio_debriefing::DESTRA, tinta::FOGLIO + 12);
    scrivi(t, ax + 6, ay + 6, "ANALISI DEL VOLO", 1);
    const bool addestra = m.addestramento();
    if (conflitto_acceso()) {
        // 0.85: il gradino con cui si è volato, accanto al titolo
        std::string g = nome_gradino(gradino_del_volo());
        for (auto& ch : g) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
        // 0.92 (regola qualita_092): sotto, la qualità della NATO con cui si è volato; le due righe salgono di quattro punti. A regola spenta come prima
        const bool q92 = volo_->regole().qualita_092 && !addestra;
        b7_.disegna(t, ax + 288, ay + (q92 ? 5 : 9), "IN " + g, tinta::S_NERO, Allinea::destra);   // «ANALISI DEL VOLO … IN GUERRA LIMITATA»: con «SITUAZIONE:» toccava il titolo
        if (q92) {
            std::string a = nome_qualita(volo_->qualita_nato());
            for (auto& ch : a) ch = static_cast<char>(ch >= 'a' && ch <= 'z' ? ch - 32 : ch);
            b7_.disegna(t, ax + 288, ay + 14, "AVVERSARIO " + a, tinta::S_NERO, Allinea::destra);
        }
    }
    scrivi(t, ax + 6, ay + 22, !addestra ? titolo_sommario(dm_.nome, dm_.ordine, volo_->regole().correzione_0891) : m.esercizio().libero() ? std::string("volo libero") : "№ " + std::to_string(dm_.ordine) + ", «" + dm_.nome + "»", 2);
    double km = 0.0, somma_agl = 0.0, min_agl = 1e9, v_max = 0.0, mach_max = 0.0, g_max = 0.0, g_min = 9.0, sotto300 = 0.0, sotto150 = 0.0, in_traccia = 0.0;
    const auto& tel = m.telemetria();
    for (std::size_t i = 0; i < tel.size(); ++i) {
        const CampioneVolo& q = tel[i];
        if (i > 0) km += std::hypot(q.x - tel[i - 1].x, q.y - tel[i - 1].y) / 1000.0;
        const double agl = q.z - q.suolo;
        somma_agl += agl, min_agl = std::min(min_agl, agl);
        v_max = std::max(v_max, static_cast<double>(q.ias)), mach_max = std::max(mach_max, static_cast<double>(q.mach));
        g_max = std::max(g_max, static_cast<double>(q.nz)), g_min = std::min(g_min, static_cast<double>(q.nz));
        sotto300 += agl < 300.0, sotto150 += agl < 150.0;
        in_traccia += q.tracce > 0;
    }
    // 0.91.1: l'impaginazione del foglio, e la pagina che si vede. Con le fasi a pagine i numeri del volo stanno sulla prima
    const Sommario so = impagina_sommario();
    pagina_sommario_d_ = std::clamp(pagina_sommario_d_, 0, std::max(static_cast<int>(so.penna.size()) - 1, 0));
    const int pag = pagina_sommario_d_;
    const bool numeri_qui = !so.fasi.a_pagine || pag == 0;
    int y = ay + 42;
    const auto voce = [&](const std::string& a, const std::string& b, std::uint64_t seme) {
        if (numeri_qui) {
            scrivi(t, ax + 6, y, a, seme);
            b7_.disegna(t, ax + 288, y + 2, b, tinta::S_NERO, Allinea::destra);
        }
        y += 13;
    };
    const double n = std::max(static_cast<double>(tel.size()), 1.0);
    voce("Durata", minuti_secondi(m.tempo()), 20);
    voce("Percorsi", numero(km, 0) + " KM", 21);
    voce("Sul suolo: media", numero(somma_agl / n, 0) + " M", 22);
    voce("Sul suolo: minima", numero(tel.empty() ? 0.0 : min_agl, 0) + " M", 23);
    if (!addestra) voce("Sotto 300 e 150 m", minuti_secondi(sotto300) + "  " + minuti_secondi(sotto150), 24);
    voce("Velocità massima", numero(v_max * 3.6, 0) + " KM/H  M " + numero(mach_max, 2), 25);
    voce("Fattore di carico", numero(g_min, 1) + " / " + numero(g_max, 1) + " G", 26);
    if (!addestra) voce("In traccia", minuti_secondi(in_traccia), 27);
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
            scrivi(t, ax + 6, yf, std::to_string(k + 1) + ". " + e.dati().fasi[k].nome, 310 + k);
            b7_.disegna(t, ax + 288, yf + 2, r.fatta() ? std::to_string(r.voto()) : "—", r.fatta() && r.voto() > 2 ? tinta::S_NERO : tinta::MATITA_ROSSA, Allinea::destra);
            yf += 12;
            if (r.fatta())
                for (const std::string& riga : a_capo(e.riga_misure(static_cast<int>(k)), 56, 0)) b7_.disegna(t, ax + 18, yf, riga, tinta::GRAFITE), yf += 10;
        }
        disegna_penna_sommario(t, so);   // 0.89.1: a capo sulla larghezza vera, e a pagine se non ci stanno
        if (so.fasi.a_pagine && so.fasi.pagina_voto != pag) return;
        scrivi(t, ax + 6, so.fasi.y_voto + 2, std::string("Esito: ") + nome_esito(m.esito()) + ".", 303);
        // 0.91: l'esercizio annullato dal comando e obbedito non si giudica
        scrivi(t, ax + 6, so.py, e.libero() ? std::string("Voto: nessuno.") : m.esercizio_annullato() ? std::string("Non giudicato: annullato dal comando.") : std::string("Voto: ") + m.giudizio() + ".", 0, true);
        if (e.libero() || m.esercizio_annullato()) return;
        const int vx = ax + 262, vy = so.vy;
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
        scrivi(t, ax + 6, y, "Radar che hanno visto: " + std::to_string(radar_visto) + ".", 300);
        scrivi(t, ax + 6, y + 14, riga_tratti(), 301);
    } else {
    scrivi(t, ax + 6, y, riga_bombe(), 300);
    if (m.ricognizione() && m.giudizio_ricognizione()) {
        // 1.5.0: una ricognizione non ha bersagli fuori uso: la traccia tenuta e la parte del valore pieno
        const GiudizioRicognizione& g = *m.giudizio_ricognizione();
        scrivi(t, ax + 6, y + 14, "Traccia tenuta " + std::to_string(static_cast<int>(g.traccia_s + 0.5)) + " s; valore il " + std::to_string(static_cast<int>(g.parte * 100.0 + 0.5)) + " %.", 301);
    } else {
        scrivi(t, ax + 6, y + 14, dm_.nome_primari + " fuori uso " + std::to_string(m.primari_distrutti()) + " su " + std::to_string(m.primari_totali()) + "; radar " + std::to_string(m.secondari_distrutti()) + ".", 301);
    }
    }
    scrivi(t, ax + 6, y + 28, std::string("Esito: ") + nome_esito(m.esito()) + ".", 303);
    // 0.86: il coefficiente della sortita (U6): 1 con l'avversario di linea, 0 con regole di volo non standard. Oggi si mostra soltanto
    // 0.92 (regola qualita_092): il coefficiente viene dalla qualità della NATO (detta in testa, sotto il gradino). A regola spenta 1 o 0
    if (const auto& q = m.giudizio_del_gradino())
        b7_.disegna(t, ax + 288, y + 30, "COEFFICIENTE DELLA SORTITA " + (volo_->regole().qualita_092 ? testo_coefficiente(q->coefficiente) : std::string(q->coefficiente > 0.0 ? "1" : "0")),
                    q->coefficiente > 0.0 ? tinta::S_NERO : tinta::MATITA_ROSSA, Allinea::destra);
    // il giudizio a penna e il voto cerchiato; sotto le osservazioni. 0.89.1 (D53): a capo sulla larghezza vera del corsivo, più corte accanto
    // al voto cerchiato, e a pagine quando non ci stanno fino al fondo del foglio (PagSu e PagGiù). Dalla 0.86 alla 0.89.0 andavano a capo a 32 e
    // 38 lettere, prima a 42, e quel che passava il fondo si perdeva
    scrivi(t, ax + 6, so.py, std::string("Voto: ") + m.giudizio() + ".", 0, true);   // y + 48, e il voto cerchiato a y + 54
    disegna_penna_sommario(t, so);
    const int vx = ax + 262, vy = so.vy;
    for (int k = 0; k < 24; ++k) {
        const double a = 2.0 * std::numbers::pi * k / 24;
        t.pixel(vx + static_cast<int>(std::lround(19 * std::cos(a))), vy + static_cast<int>(std::lround(15 * std::sin(a))), tinta::MATITA_ROSSA);
    }
    a14_.disegna(t, vx, vy - 7, std::to_string(m.voto()), tinta::MATITA_ROSSA, Allinea::centro);
}

void ScenaMissione::pagina_eventi(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::FOGLIO_EVENTO;
    const int n = static_cast<int>(eventi_d_.size());
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    // la figurina: la scena, se si vede qualcosa; se no l'icona
    t.cornice(fo.x + 7, fo.y + 7, FIG_W + 2, FIG_H + 2, tinta::GRAFITE);
    disegna_figurina(t, fo.x + 8, fo.y + 8, evento_d_);
    if (n > 0) {
        const EventoAnalisi& e = eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, n - 1))];
        int y = fo.y + 182;
        scrivi(t, fo.x + 8, y, std::to_string(evento_d_ + 1) + " di " + std::to_string(n) + "   " + dm_.orologio(e.t), 7);
        y += 15;
        for (const std::string& riga : a_capo(e.testo, 36, 1)) {
            if (y < fo.y + 240) scrivi(t, fo.x + 8, y, riga, 8 + static_cast<std::uint64_t>(y - TAVOLA.y));
            y += 13;
        }
        // quanto è grave
        y = fo.y + 246;
        b7_.disegna(t, fo.x + 8, y, nome_genere(e.classe.genere), tinta::S_NERO);
        t.cornice(fo.x + 78, y, 234, 7, tinta::GRAFITE);
        t.rettangolo_pieno(fo.x + 79, y + 1, static_cast<int>(232.0 * e.classe.gravita / 100.0), 5, e.classe.gravita >= 70 ? tinta::MATITA_ROSSA + 1 : e.classe.gravita >= 50 ? tinta::MATITA_BLU + 1 : tinta::GRAFITE + 1);
        // l'aereo in quel momento
        const CampioneVolo q = missione_->telemetria_a(e.t);
        y = fo.y + 262;
        const auto dato = [&](int x, const std::string& nome, const std::string& valore) {
            b7_.disegna(t, x, y, nome, tinta::S_GRIGIO);
            b7_.disegna(t, x + 50, y, valore, tinta::S_NERO);
        };
        dato(fo.x + 8, "QUOTA", numero(q.z, 0) + " M");
        dato(fo.x + 158, "S/SUOLO", numero(q.z - q.suolo, 0) + " M");
        y += 11;
        dato(fo.x + 8, "VI", numero(q.ias * 3.6, 0) + " KM/H");
        dato(fo.x + 158, "MACH", numero(q.mach, 2));
        y += 11;
        dato(fo.x + 8, "PRUA", numero(q.prua, 0) + "°");
        dato(fo.x + 158, "ROLLIO", numero(q.rollio, 0) + "°");
        y += 11;
        dato(fo.x + 8, "CARICO", numero(q.nz, 1) + " G");
        dato(fo.x + 158, "CARB.", numero(q.carb, 0) + " KG");
        y += 11;
        dato(fo.x + 8, "RADAR", std::to_string(q.tracce) + " IN TRACCIA");
        dato(fo.x + 158, "ILLUMIN.", std::to_string(q.illuminato));
        y += 11;
        dato(fo.x + 8, "BERYOZA", std::to_string(q.minacce) + " CONTATTI");
    }
    // tutti gli eventi: la riga col colore della sua tacca, e il tratto lungo quanto è grave
    const Rettangolo& fe = foglio_debriefing::DESTRA;
    ombra_e_foglio(t, fe, tinta::FOGLIO + 12);
    scrivi(t, fe.x + 6, fe.y + 6, "CRONOLOGIA: " + std::to_string(n) + " eventi", 3);
    constexpr int RIGHE = foglio_debriefing::RIGHE_ELENCO;
    if (evento_d_ < prima_riga_d_) prima_riga_d_ = evento_d_;
    if (evento_d_ >= prima_riga_d_ + RIGHE) prima_riga_d_ = evento_d_ - RIGHE + 1;
    int y = foglio_debriefing::ELENCO.y;
    for (int i = prima_riga_d_; i < n && i < prima_riga_d_ + RIGHE; ++i, y += foglio_debriefing::PASSO_ELENCO) {
        const EventoAnalisi& e = eventi_d_[static_cast<std::size_t>(i)];
        if (i == evento_d_) t.rettangolo_pieno(fe.x + 4, y - 1, fe.w - 8, 11, tinta::FOGLIO + 8);
        const int alta = std::max(mezza_tacca(e.classe.gravita, 4), 0);
        t.rettangolo_pieno(fe.x + 6, y + 4 - alta, 3, 2 * alta + 1, blocco::NERI);
        t.linea_verticale(fe.x + 7, y + 4 - alta, y + 4 + alta, colore_genere(e.classe.genere));
        b7_.disegna(t, fe.x + 14, y, dm_.orologio(e.t).substr(3), tinta::S_NERO);
        std::string testo = maiuscolo_it(e.testo);
        while (b7_.misura(testo) > 240 && testo.size() > 4) testo.pop_back();
        b7_.disegna(t, fe.x + 52, y, testo, tinta::S_NERO);
    }
}

void ScenaMissione::pagina_profilo(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const Missione& m = *missione_;
    const auto& tel = m.telemetria();
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    scrivi(t, fo.x + 6, fo.y + 4, "PROFILO DI VOLO", 4);
    if (tel.empty()) return;
    const double durata = std::max(m.tempo(), 1.0);
    const int gx = fo.x + 48, gw = 572;
    const auto x_di = [&](double s) { return gx + static_cast<int>(s / durata * (gw - 1)); };
    // --- quota e suolo ---
    const int y1 = fo.y + 40, h1 = 170;
    double z_max = 500.0;
    for (const CampioneVolo& q : tel) z_max = std::max(z_max, static_cast<double>(q.z));
    z_max = std::ceil(z_max / 500.0) * 500.0;
    const auto y_z = [&](double z) { return y1 + h1 - static_cast<int>(std::clamp(z / z_max, 0.0, 1.0) * h1); };
    for (double z = 0.0; z <= z_max; z += z_max > 3000.0 ? 1000.0 : 500.0) {
        t.linea_orizzontale(gx, gx + gw - 1, y_z(z), tinta::FOGLIO + 9);
        b7_.disegna(t, gx - 4, y_z(z) - 3, numero(z, 0), tinta::S_NERO, Allinea::destra);
    }
    b7_.disegna(t, fo.x + 6, y1 - 12, "QUOTA E SUOLO, METRI", tinta::S_GRIGIO);
    for (const CampioneVolo& q : tel) t.linea_verticale(x_di(q.t), y_z(q.suolo), y1 + h1, tinta::T_PRATO_OMBRA);
    for (std::size_t i = 1; i < tel.size(); ++i) t.linea(x_di(tel[i - 1].t), y_z(tel[i - 1].z), x_di(tel[i].t), y_z(tel[i].z), tinta::PENNA);
    // i punti della rotta, come passati davvero
    const auto& passaggi = m.passaggi();
    for (std::size_t i = 0; i < passaggi.size() && i < dm_.rotta.size(); ++i) {
        if (passaggi[i] < 0.0) continue;
        const int x = x_di(passaggi[i]);
        for (int yy = y1; yy < y1 + h1; yy += 3) t.pixel(x, yy, tinta::MATITA_BLU + 1);
        b7_.disegna(t, x, y1 - 12, maiuscolo_it(dm_.rotta[i].nome), tinta::MATITA_BLU + 1, Allinea::centro);
    }
    // --- quando ti avevano ---
    const int y_r = y1 + h1 + 4;
    b7_.disegna(t, fo.x + 6, y_r, "RADAR", tinta::S_GRIGIO);
    for (const CampioneVolo& q : tel) {
        if (q.tracce == 0 && q.illuminato == 0) continue;
        t.linea_verticale(x_di(q.t), y_r, y_r + 6, q.illuminato > 0 ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1);
    }
    t.cornice(gx, y_r, gw, 7, tinta::GRAFITE);
    // --- quanto eri basso ---
    const int y2 = y_r + 26, h2 = 72;
    constexpr double AGL_MAX = 1500.0;
    const auto y_a = [&](double a) { return y2 + h2 - static_cast<int>(std::clamp(a / AGL_MAX, 0.0, 1.0) * h2); };
    b7_.disegna(t, fo.x + 6, y2 - 12, "SUL SUOLO, METRI", tinta::S_GRIGIO);
    for (const double a : {0.0, 150.0, 300.0, 1000.0, 1500.0}) {
        t.linea_orizzontale(gx, gx + gw - 1, y_a(a), a == 150.0 || a == 300.0 ? tinta::MATITA_ROSSA : tinta::FOGLIO + 9);
        b7_.disegna(t, gx - 4, y_a(a) - 3, numero(a, 0), tinta::S_NERO, Allinea::destra);
    }
    for (std::size_t i = 1; i < tel.size(); ++i) t.linea(x_di(tel[i - 1].t), y_a(tel[i - 1].z - tel[i - 1].suolo), x_di(tel[i].t), y_a(tel[i].z - tel[i].suolo), tinta::PENNA);
    // --- velocità ---
    const int y3 = y2 + h2 + 22, h3 = 60;
    double v_max = 200.0;
    for (const CampioneVolo& q : tel) v_max = std::max(v_max, q.ias * 3.6);
    v_max = std::ceil(v_max / 200.0) * 200.0;
    const auto y_v = [&](double v) { return y3 + h3 - static_cast<int>(std::clamp(v / v_max, 0.0, 1.0) * h3); };
    b7_.disegna(t, fo.x + 6, y3 - 12, "VELOCITÀ INDICATA, KM/H", tinta::S_GRIGIO);
    for (double v = 0.0; v <= v_max; v += 200.0) {
        t.linea_orizzontale(gx, gx + gw - 1, y_v(v), tinta::FOGLIO + 9);
        b7_.disegna(t, gx - 4, y_v(v) - 3, numero(v, 0), tinta::S_NERO, Allinea::destra);
    }
    for (std::size_t i = 1; i < tel.size(); ++i) t.linea(x_di(tel[i - 1].t), y_v(tel[i - 1].ias * 3.6), x_di(tel[i].t), y_v(tel[i].ias * 3.6), tinta::PENNA);
    // l'evento scelto, su tutti i grafici
    if (!eventi_d_.empty()) {
        const int x = x_di(eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t);
        t.linea_verticale(x, y1, y3 + h3, tinta::MATITA_ROSSA + 1);
    }
}

void ScenaMissione::pagina_telemetria(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const auto& tel = missione_->telemetria();
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    scrivi(t, fo.x + 6, fo.y + 4, "TELEMETRIA", 5);
    if (tel.empty()) return;
    const double durata = std::max(missione_->tempo(), 1.0);
    struct Serie {
        const char* nome;
        double (*valore)(const CampioneVolo&);
        double zero;
        int decimali;
    };
    static const Serie SERIE[8] = {
        {"CARICO, G", [](const CampioneVolo& q) { return static_cast<double>(q.nz); }, 1.0, 1},
        {"INCIDENZA, GRADI", [](const CampioneVolo& q) { return static_cast<double>(q.alfa); }, 0.0, 1},
        {"ROLLIO, GRADI", [](const CampioneVolo& q) { return static_cast<double>(q.rollio); }, 0.0, 0},
        {"BECCHEGGIO, GRADI", [](const CampioneVolo& q) { return static_cast<double>(q.becc); }, 0.0, 0},
        {"VARIOMETRO, M/S", [](const CampioneVolo& q) { return static_cast<double>(q.vz); }, 0.0, 0},
        {"MACH", [](const CampioneVolo& q) { return static_cast<double>(q.mach); }, 0.0, 2},
        {"GIRI E POSTBRUCIATORE", [](const CampioneVolo& q) { return static_cast<double>(q.giri + q.pb); }, 0.0, 2},
        {"CARBURANTE, KG", [](const CampioneVolo& q) { return static_cast<double>(q.carb); }, 0.0, 0},
    };
    const int larga = 292, alta = 66;
    for (int i = 0; i < 8; ++i) {
        const Serie& s = SERIE[i];
        const int x = fo.x + 30 + (i % 2) * (larga + 12), y = fo.y + 36 + (i / 2) * (alta + 26);
        double lo = 1e18, hi = -1e18;
        for (const CampioneVolo& q : tel) lo = std::min(lo, s.valore(q)), hi = std::max(hi, s.valore(q));
        double a = std::min(lo, s.zero), b = std::max(hi, s.zero);
        if (b - a < 1e-6) b = a + 1.0;
        const auto y_di = [&](double v) { return y + alta - static_cast<int>((v - a) / (b - a) * alta); };
        b7_.disegna(t, x, y - 12, s.nome, tinta::S_GRIGIO);
        b7_.disegna(t, x + larga, y - 12, numero(lo, s.decimali) + " / " + numero(hi, s.decimali), tinta::S_NERO, Allinea::destra);
        t.cornice(x, y, larga, alta + 1, tinta::FOGLIO + 9);
        t.linea_orizzontale(x, x + larga - 1, y_di(s.zero), tinta::FOGLIO + 9);
        const auto x_di = [&](double u) { return x + static_cast<int>(u / durata * (larga - 1)); };
        for (std::size_t k = 1; k < tel.size(); ++k) t.linea(x_di(tel[k - 1].t), y_di(s.valore(tel[k - 1])), x_di(tel[k].t), y_di(s.valore(tel[k])), tinta::PENNA);
        if (!eventi_d_.empty()) {
            const int xe = x_di(eventi_d_[static_cast<std::size_t>(std::clamp(evento_d_, 0, static_cast<int>(eventi_d_.size()) - 1))].t);
            for (int yy = y; yy <= y + alta; yy += 2) t.pixel(xe, yy, tinta::MATITA_ROSSA + 1);
        }
    }
}

// 0.87 (regola compiti_087): la tabella delle distanze di scoperta. Per ogni tratto, quale radar ha visto, a che distanza, con che
// configurazione. Viene dalle battute dei radar che il volo ha già (Missione::distanze): i numeri sono quelli del modello
void ScenaMissione::pagina_distanze(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    scrivi(t, fo.x + 6, fo.y + 4, "DISTANZE DI SCOPERTA", 6);
    const Missione& m = *missione_;
    const auto& tratti = m.dati().compiti.tratti;
    b7_.disegna(t, destra(fo) - 8, fo.y + 8, "DISTANZE OBLIQUE DEL MODELLO, IN KM · «T» LA TRACCIA · IN ROSSO CHI NON È DEI NOSTRI", tinta::S_GRIGIO, Allinea::destra);
    b7_.disegna(t, fo.x + 6, fo.y + 22, "RADAR", tinta::S_GRIGIO);
    const int X_COM_ERA = fo.x + 374;   // 0.88: la colonna comincia poco dopo quella della traccia, e la riga più lunga finisce dentro il foglio (prova)
    b7_.disegna(t, fo.x + 184, fo.y + 22, "VISTO   PRIMA  LONTANO  ULTIMA    T", tinta::S_GRIGIO);
    b7_.disegna(t, X_COM_ERA, fo.y + 22, "COM'ERA L'AEREO ALLA PRIMA BATTUTA", tinta::S_GRIGIO);
    const auto km = [](double metri) {
        char b[16];
        if (metri < 0.0) return std::string("    —");
        std::snprintf(b, sizeof b, "%5.0f", metri / 1000.0);
        return std::string(b);
    };
    int y = fo.y + 34, numero = 0;
    for (std::size_t k = 0; k < tratti.size(); ++k) {
        if (!tratti[k].conta()) continue;
        ++numero;
        if (y > fo.y + 396) break;
        const auto& ris = m.compiti().risultati()[k];
        const bool valido = ris.valida();
        std::string testa = "TRATTO " + std::to_string(numero) + " · " + maiuscolo_it(tratti[k].nome);
        if (!tratti[k].configurazione.empty()) testa += " · CHIESTO: " + maiuscolo_it(tratti[k].configurazione);
        testa += !ris.fatta() ? " · NON VOLATO" : valido ? " · VALIDO" : ris.scaduta ? " · SCADUTO" : " · FUORI TOLLERANZA";
        b7_.disegna(t, fo.x + 6, y, testa, !ris.fatta() || !valido ? tinta::MATITA_ROSSA : tinta::S_NERO);
        y += 10;
        // le righe del tratto: prima il radar nominato dal foglio, poi chi ha visto, dal più lontano; chi non ha visto non si elenca
        std::vector<const RigaDistanze*> righe;
        const RigaDistanze* suo = m.distanza_del_tratto(static_cast<int>(k));
        for (const RigaDistanze& r : m.distanze())
            if (r.tratto == static_cast<int>(k) && &r != suo && r.visto()) righe.push_back(&r);
        std::stable_sort(righe.begin(), righe.end(), [](const RigaDistanze* a, const RigaDistanze* b) { return a->massima_m > b->massima_m; });
        if (suo) righe.insert(righe.begin(), suo);
        constexpr std::size_t RIGHE_PER_TRATTO = 6;
        for (std::size_t i = 0; i < righe.size() && i < RIGHE_PER_TRATTO && y <= fo.y + 402; ++i) {
            const RigaDistanze& r = *righe[i];
            std::string nome = maiuscolo_it(r.radar);
            while (b7_.misura(nome) > 172 && nome.size() > 4) nome.pop_back();
            b7_.disegna(t, fo.x + 12, y, nome, r.est ? tinta::S_NERO : tinta::MATITA_ROSSA);
            char q[96];
            if (r.inseguimento) std::snprintf(q, sizeof q, "%4.0f S", r.tenuto_s);
            else std::snprintf(q, sizeof q, "%2d/%-2d", std::min(r.battute, 99), std::min(r.passaggi, 99));
            std::string riga = std::string(q) + "  " + km(r.prima_m) + "    " + km(r.massima_m) + "   " + km(r.ultima_m) + " " + km(r.traccia_m);
            b7_.disegna(t, fo.x + 184, y, riga, tinta::S_NERO);
            if (r.visto()) {
                // 0.88 (correzione D68): nella colonna la frase intera non ci sta, e alla 0.87 la più lunga usciva dal foglio tagliata («COL VENTR»).
                // Le stesse cose in parole più corte (RigaDistanze::configurazione_corta, al più 46 lettere): ci sta sempre
                b7_.disegna(t, X_COM_ERA, y, maiuscolo_it(r.configurazione_corta()), tinta::GRAFITE);
            } else b7_.disegna(t, X_COM_ERA, y, "NON HA VISTO", tinta::S_GRIGIO);
            y += 10;
        }
        if (righe.size() > RIGHE_PER_TRATTO && y <= fo.y + 402) b7_.disegna(t, fo.x + 12, y, "E ALTRI " + std::to_string(righe.size() - RIGHE_PER_TRATTO) + " RADAR HANNO VISTO", tinta::S_GRIGIO), y += 10;
        if (righe.empty() && y <= fo.y + 402) b7_.disegna(t, fo.x + 12, y, "NESSUN RADAR HA VISTO", tinta::S_GRIGIO), y += 10;
        y += 4;
    }
}

void ScenaMissione::pagina_radar(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    if (missione_->ha_compiti()) {
        pagina_distanze(t);
        return;
    }
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    scrivi(t, fo.x + 6, fo.y + 4, "CHI TI HA VISTO", 6);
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
    constexpr int X_STRISCIA = foglio_debriefing::PAGINA.x + 106, W_STRISCIA = 322;
    b7_.disegna(t, fo.x + 6, fo.y + 22, "RADAR", tinta::S_GRIGIO);
    b7_.disegna(t, X_STRISCIA, fo.y + 22, "PROBABILITÀ DI SCOPERTA: IN ROSSO, SCOPERTO", tinta::S_GRIGIO);
    b7_.disegna(t, fo.x + 436, fo.y + 22, "TRACCIA  PASS  SCOP  VICINO", tinta::S_GRIGIO);
    int y = fo.y + 34;
    for (const std::size_t i : quali) {
        if (y > fo.y + 308) break;
        const Radar& r = *d->radar()[i];
        std::string nome = i < es.size() ? es[i].radar : r.dati().nome;
        while (b7_.misura(nome) > 96 && nome.size() > 4) nome.pop_back();
        b7_.disegna(t, fo.x + 6, y, maiuscolo_it(nome), tinta::S_NERO);
        t.rettangolo_pieno(X_STRISCIA, y, W_STRISCIA, 8, blocco::NERI + 1);
        int scoperte = 0;
        double vicino = 1e18;
        for (const auto& p : r.storia(1)) {
            const int x = X_STRISCIA + std::clamp(static_cast<int>(p.t / durata * W_STRISCIA), 0, W_STRISCIA - 1);
            const std::uint8_t c = p.scoperto ? blocco::SPIE + 2 : p.pd >= 0.5 ? blocco::AMBRA + 6 : p.pd >= 0.05 ? blocco::AMBRA + 3 : blocco::NERI + 3;
            t.linea_verticale(x, y, y + 7, c);
            scoperte += p.scoperto;
            vicino = std::min(vicino, p.distanza);
        }
        char q[64];
        std::snprintf(q, sizeof q, "%5.0f S %5d %5d %5.0f KM", secondi(i), static_cast<int>(r.storia(1).size()), scoperte, vicino / 1000.0);
        b7_.disegna(t, fo.x + 436, y, q, tinta::S_NERO);
        y += 11;
    }
    if (quali.empty()) scrivi(t, fo.x + 6, fo.y + 38, "Nessun radar ha avuto una possibilità.", 9);
    // I quadri: chi aveva una traccia e non sapeva di chi
    y = std::max(y + 8, fo.y + 318);
    t.linea_orizzontale(fo.x + 6, fo.x + 620, y, tinta::FOGLIO + 8);
    y += 4;
    b7_.disegna(t, fo.x + 6, y, "SUI QUADRI DEI CENTRI", tinta::S_GRIGIO);
    y += 11;
    for (int i = 0; i < volo_->quanti_centri() && y < fo.y + 406; ++i) {
        const QuadroRadar& q = volo_->quadro_del_centro(i);
        const std::string riga = maiuscolo_it(q.nome()) + (q.prizrak_visto() ? ": TI HA AVUTO; COME TRACCIA IGNOTA PER " + numero(q.prizrak_sconosciuto_s(), 0) + " S" : ": NON TI HA MAI AVUTO");
        b7_.disegna(t, fo.x + 6, y, riga, q.prizrak_visto() ? tinta::S_NERO : tinta::S_GRIGIO);
        y += 10;
    }
    double beryoza = 0.0;
    for (const CampioneVolo& q : missione_->telemetria()) beryoza += q.minacce > 0;
    b7_.disegna(t, destra(fo) - 8, fo.y + 322, "BERYOZA: " + minuti_secondi(beryoza) + " CON QUALCOSA IN CUFFIA", tinta::S_NERO, Allinea::destra);
}

void ScenaMissione::pagina_prove(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    const EsitoProve e = volo_->esito_prove();
    if (voto_acceso() && dm_.guerra) {
        // 0.86: a guerra iniziata le prove si raccolgono lo stesso, ma sul voto pesano solo quelle sull'aereo (dal grado 6 in guerra limitata, rottami e uomo in guerra convenzionale)
        const bool limitata = gradino_del_volo() == Gradino::guerra_limitata;
        const Negabilita n = prove_del_gradino(volo_->prove(), gradino_del_volo()).giudica(volo_->contesto_prove()).negabilita;
        scrivi(t, fo.x + 6, fo.y + 4, std::string(limitata ? "LE PROVE: contano quelle sull'aereo, dal grado 6. " : "LE PROVE: contano solo rottami e uomo. ") + (n == Negabilita::piena ? std::string("Nessuna.") : "Sul voto: " + std::string(nome_negabilita(n)) + "."), 10);
    } else
    scrivi(t, fo.x + 6, fo.y + 4, dm_.guerra ? (conflitto_acceso() && gradino_del_volo() == Gradino::guerra_limitata ? "LE PROVE: a guerra iniziata nessuno chiede conto di una traccia" : "LE PROVE: in guerra aperta nessuno chiede conto") : "LE PROVE: " + std::string(nome_negabilita(e.negabilita)), 10);
    const auto barre = [&](int y, const char* nome, const QuattroValori& q) {
        scrivi(t, fo.x + 6, y, nome, 11);
        static constexpr const char* QUALI[4] = {"RILEVATO", "CORRELATO", "ATTRIBUITO", "INTENZIONE"};
        const double v[4] = {q.rilevato, q.correlato, q.attribuito, q.intenzione};
        for (int k = 0; k < 4; ++k) {
            const int x = fo.x + 64 + k * 140;
            b7_.disegna(t, x, y, QUALI[k], tinta::S_NERO);
            t.cornice(x + 62, y, 62, 8, tinta::GRAFITE);
            t.rettangolo_pieno(x + 63, y + 1, static_cast<int>(60.0 * v[k]), 6, k >= 2 ? tinta::MATITA_ROSSA + 1 : tinta::MATITA_BLU + 1);
        }
    };
    barre(fo.y + 24, "NATO", e.nato);
    barre(fo.y + 38, "PATTO", e.patto);
    t.linea_orizzontale(fo.x + 6, fo.x + 620, fo.y + 52, tinta::FOGLIO + 8);
    // chi ha che cosa
    const RegistroProve prove = volo_->prove();
    int y = fo.y + 58;
    b7_.disegna(t, fo.x + 6, y, "CHI HA CHE COSA, DAL PIÙ DEBOLE AL PIÙ FORTE (SCALA DA 1 A 9)", tinta::S_GRIGIO);
    y += 12;
    std::vector<Indizio> ordinati = prove.indizi();
    std::stable_sort(ordinati.begin(), ordinati.end(), [](const Indizio& a, const Indizio& b) { return a.grado < b.grado; });
    if (ordinati.empty()) {
        scrivi(t, fo.x + 6, y, "Nessuno ha niente in mano.", 12);
        y += 14;
    }
    for (const Indizio& i : ordinati) {
        if (y > fo.y + 226) break;
        const char* chi = i.chi == ParteProva::nato ? "NATO" : i.chi == ParteProva::patto ? "PATTO" : "CIVILI";
        b7_.disegna(t, fo.x + 6, y, std::to_string(i.grado), i.grado >= 6 ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        b7_.disegna(t, fo.x + 20, y, chi, tinta::S_GRIGIO);
        b7_.disegna(t, fo.x + 60, y, dm_.orologio(i.t).substr(0, 5), tinta::S_GRIGIO);
        std::string testo = maiuscolo_it(i.testo);
        while (b7_.misura(testo) > 520 && testo.size() > 4) testo.pop_back();
        b7_.disegna(t, fo.x + 98, y, testo, tinta::S_NERO);
        y += 10;
    }
    y = std::max(y + 4, fo.y + 234);
    t.linea_orizzontale(fo.x + 6, fo.x + 620, y, tinta::FOGLIO + 8);
    y += 5;
    b7_.disegna(t, fo.x + 6, y, dm_.guerra ? "IN PACE, NEI GIORNI DOPO, SAREBBE ANDATA COSÌ" : "NEI GIORNI DOPO", tinta::S_GRIGIO);
    y += 12;
    for (const Conseguenza& q : e.dopo) {
        if (y > fo.y + 402) break;
        const std::string testo = maiuscolo_it(q.chi.empty() ? q.testo : q.chi + ": " + q.testo);
        if (!volo_->regole().fascicolo_096) {
            // com'era fino alla 0.95: la riga tagliata a 580 punti (D81: due righe uscivano lo stesso dal margine)
            std::string corta = testo;
            while (b7_.misura(corta) > 580 && corta.size() > 4) corta.pop_back();
            b7_.disegna(t, fo.x + 6, y, "G+" + std::to_string(static_cast<int>(std::ceil(q.giorno))), tinta::S_GRIGIO);
            b7_.disegna(t, fo.x + 34, y, corta, tinta::S_NERO);
            y += 11;
            continue;
        }
        // 0.96 (D81): a capo dentro il foglio, la continuazione rientrata; se non ci sta tutta, si ferma prima della linea del tempo
        const std::vector<std::string> righe = a_capo_px(b7_, testo, fo.w - 48, 12);
        if (y + 10 * (static_cast<int>(righe.size()) - 1) > fo.y + 402) break;
        b7_.disegna(t, fo.x + 6, y, "G+" + std::to_string(static_cast<int>(std::ceil(q.giorno))), tinta::S_GRIGIO);
        for (std::size_t k = 0; k < righe.size(); ++k) b7_.disegna(t, fo.x + (k ? 46 : 34), y + 10 * static_cast<int>(k), righe[k], tinta::S_NERO);
        y += 11 + 10 * (static_cast<int>(righe.size()) - 1);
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
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    if (!volo_->regole().fascicolo_096) {
        scrivi(t, fo.x + 6, fo.y + 4, "IL FASCICOLO: non c'è in questa versione del volo", 10);
        return;
    }
    const std::vector<RigaFascicolo> righe = fascicolo();
    scrivi(t, fo.x + 6, fo.y + 4, dm_.guerra ? "IL FASCICOLO: in pace, nei giorni dopo, sarebbe andata così" : "IL FASCICOLO: i giorni dopo, per versioni", 10);
    b7_.disegna(t, fo.x + 6, fo.y + 22, "OGNI RIGA DICE DA CHE COSA NASCE. NOMI E PERSONE INVENTATI", tinta::S_GRIGIO);
    t.linea_orizzontale(fo.x + 6, fo.x + 620, fo.y + 32, tinta::FOGLIO + 8);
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
        const std::vector<std::string> a = a_capo_px(b7_, maiuscolo_it(g + (r.chi.empty() ? r.testo : r.chi + ": " + r.testo)), fo.w - 22, 12);
        for (std::size_t k = 0; k < a.size(); ++k) v.push_back({fo.x + (k ? 26 : 14), a[k], tinta::S_NERO, 10});
        const std::vector<std::string> b = a_capo_px(b7_, "DA: " + maiuscolo_it(r.fonte), fo.w - 34, 12);
        for (std::size_t k = 0; k < b.size(); ++k) v.push_back({fo.x + (k ? 38 : 26), b[k], tinta::S_GRIGIO, k + 1 == b.size() ? 13 : 10});
    }
    const int n = static_cast<int>(v.size());
    fascicolo_riga_d_ = std::clamp(fascicolo_riga_d_, 0, std::max(n - 1, 0));
    int y = fo.y + 38, i = fascicolo_riga_d_;
    for (; i < n && y + 8 <= fo.y + 398; ++i) {
        b7_.disegna(t, v[static_cast<std::size_t>(i)].x, y, v[static_cast<std::size_t>(i)].testo, v[static_cast<std::size_t>(i)].colore);
        y += v[static_cast<std::size_t>(i)].dopo;
    }
    if (fascicolo_riga_d_ > 0 || i < n) b7_.disegna(t, fo.x + 6, fo.y + 402, "SU E GIÙ: LE ALTRE RIGHE (" + std::to_string(fascicolo_riga_d_ + 1) + "-" + std::to_string(i) + " DI " + std::to_string(n) + ")", tinta::S_GRIGIO);
}

// 0.84.1 (dossier 37 §8, S10): il verbale dell'intercettazione. Una riga per passo, con l'ora: il gesto fatto, se è stato visto, come è stato
// letto, che cosa è stato riferito a terra e che cosa ha deciso la terra. In rosso ciò che non è stato visto o capito, col perché
void ScenaMissione::pagina_verbale(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    const std::vector<RigaVerbale> v = volo_->verbale_segnali();
    scrivi(t, fo.x + 6, fo.y + 4, v.empty() ? "IL VERBALE: nessuna intercettazione in questo volo" : "IL VERBALE DELL'INTERCETTAZIONE: " + std::to_string(v.size()) + (v.size() == 1 ? " riga" : " righe"), 10);
    b7_.disegna(t, fo.x + 6, fo.y + 22, "IL GESTO, SE È STATO VISTO, COME È STATO LETTO, CHE COSA SI È RIFERITO E DECISO. IN ROSSO CIÒ CHE NON È PASSATO, E PERCHÉ", tinta::S_GRIGIO);
    t.linea_orizzontale(fo.x + 6, fo.x + 620, fo.y + 32, tinta::FOGLIO + 8);
    const int n = static_cast<int>(v.size());
    verbale_riga_d_ = std::clamp(verbale_riga_d_, 0, std::max(n - 1, 0));
    int y = fo.y + 38, i = verbale_riga_d_;
    for (; i < n; ++i) {
        const RigaVerbale& r = v[static_cast<std::size_t>(i)];
        const std::vector<std::string> righe = a_capo(maiuscolo_it(r.testo()), 108, 0);
        if (y + static_cast<int>(righe.size()) * 10 > fo.y + 398) break;
        const bool perso = !r.nota && (!r.visto || !r.capito);
        b7_.disegna(t, fo.x + 6, y, dm_.orologio(r.t), tinta::S_GRIGIO);
        for (const std::string& riga : righe) b7_.disegna(t, fo.x + 60, y, riga, perso ? tinta::MATITA_ROSSA + 1 : r.nota ? tinta::S_GRIGIO : tinta::S_NERO), y += 10;
        y += 3;
    }
    if (verbale_riga_d_ > 0 || i < n) b7_.disegna(t, fo.x + 6, fo.y + 402, "SU E GIÙ: LE ALTRE RIGHE (" + std::to_string(verbale_riga_d_ + 1) + "-" + std::to_string(i) + " DI " + std::to_string(n) + ")", tinta::S_GRIGIO);
}

// 1.1.0 (regola fkp_105): la pagina FOTO. I fotogrammi del ФКП in fila su una striscia di pellicola, il fotogramma scelto con i suoi numeri e,
// per gli oggetti dentro, che cosa se ne poteva leggere accanto alla verità. È il primo assaggio del tavolo luminoso, che arriva più avanti:
// niente lenti né marcature, la stampa è a grandezza vera (un punto dello schermo, un punto della stampa). In volo il pilota non lo sa (C8)
void ScenaMissione::pagina_foto(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const Rettangolo& pe = foglio_debriefing::PELLICOLA;
    ombra_e_foglio(t, fo, tinta::FOGLIO + 13);
    const auto& foto = volo_->fotogrammi_fkp();
    const DatiFkp& dati = volo_->dati_fkp();
    const int n = static_cast<int>(foto.size());
    static constexpr const char* CANALI[3] = {"TV", "BL", "IR"};
    static constexpr const char* CAMPI[3] = {"×1", "×3,5", "×16"};
    const auto km = [](double m) { return numero(m / 1000.0, m < 10000.0 ? 1 : 0); };
    const auto metri = [](double m) { return !std::isfinite(m) ? std::string("—") : m >= 10.0 ? numero(m, 0) : numero(m, m >= 1.0 ? 1 : 2); };
    // la stampa: 16 grigi sulla rampa delle foto. `passo` 2: un punto su quattro, per le miniature
    const auto stampa = [&](const FotogrammaFkp& f, int x, int y, int passo) {
        if (f.grigi.empty()) {
            t.rettangolo_pieno(x, y, f.w / passo, f.h / passo, tinta::FOTO);
            return;
        }
        for (int yy = 0; yy < f.h / passo; ++yy) {
            std::uint8_t* riga = t.riga(y + yy) + x;
            for (int xx = 0; xx < f.w / passo; ++xx) {
                int somma = 0;
                for (int a = 0; a < passo; ++a)
                    for (int b = 0; b < passo; ++b) somma += f.grigi[static_cast<std::size_t>(yy * passo + a) * static_cast<std::size_t>(f.w) + static_cast<std::size_t>(xx * passo + b)];
                riga[xx] = static_cast<std::uint8_t>(tinta::FOTO + std::min(somma / (passo * passo), 15));
            }
        }
    };
    if (!volo_->regole().fkp_105) {
        scrivi(t, fo.x + 6, fo.y + 4, "LE FOTO: in questo volo il fotoregistratore della torretta non c'era (nastro di prima della 1.1.0).", 10);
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
        b7_.disegna(t, fo.x + 6, fo.y + 4, "LE FOTO: " + std::to_string(n) + " SU " + std::to_string(dati.fotogrammi) + " (" + std::to_string(mano) + " A MANO, " +
                                   std::to_string(raffiche) + " IN RAFFICA, " + std::to_string(automatici) + " AUTOMATICHE)", tinta::S_NERO);
    }
    if (n == 0) {
        scrivi(t, fo.x + 6, fo.y + 22, "Nessun fotogramma: K o il * del tastierino scattano, l'automatico vuole la torretta asservita o agganciata.", 11);
        return;
    }
    foto_d_ = std::clamp(foto_d_, 0, n - 1);
    // la striscia: cinque fotogrammi, quello scelto in mezzo, con le perforazioni e i punti del modo sul bordo (R4: due la raffica, uno gli altri)
    t.rettangolo_pieno(pe.x, pe.y, pe.w, pe.h, blocco::NERI + 1);
    for (int x = pe.x + 4; x < destra(pe) - 4; x += 12) {
        t.rettangolo_pieno(x, pe.y + 2, 6, 4, tinta::FOGLIO + 12);
        t.rettangolo_pieno(x, fondo(pe) - 6, 6, 4, tinta::FOGLIO + 12);
    }
    for (int k = 0; k < 5; ++k) {
        const int i = foto_d_ - 2 + k;
        if (i < 0 || i >= n) continue;
        const FotogrammaFkp& f = foto[static_cast<std::size_t>(i)];
        const int x = foglio_debriefing::MINIATURE.x + k * foglio_debriefing::PASSO_PELLICOLA, y = pe.y + 10;
        stampa(f, x, y, 2);
        if (i == foto_d_) t.cornice(x - 2, y - 2, f.w / 2 + 4, f.h / 2 + 4, tinta::MATITA_ROSSA + 1);
        const int punti = f.modo == ModoFkp::raffica ? 2 : 1;
        for (int p = 0; p < punti; ++p) t.rettangolo_pieno(x + 104, y + 4 + p * 5, 2, 2, tinta::FOGLIO + 14);
        b7_.disegna(t, x, fo.y + 110, std::to_string(f.numero) + "  " + dm_.orologio(f.t) + "  " + CANALI[std::clamp(f.canale, 0, 2)] +
                                   (f.canale == 2 ? std::string() : std::string(" ") + CAMPI[std::clamp(f.campo, 0, 2)]), i == foto_d_ ? tinta::S_NERO : tinta::S_GRIGIO);
        b7_.disegna(t, x, fo.y + 119, (f.cielo ? std::string("CIELO") : "D " + km(f.distanza_m) + " KM") + "  GRADO " + std::to_string(f.grado), i == foto_d_ ? tinta::S_NERO : tinta::S_GRIGIO);
    }
    t.linea_orizzontale(fo.x + 6, fo.x + 620, fo.y + 130, tinta::FOGLIO + 8);
    // il fotogramma scelto, a grandezza vera, e i suoi numeri
    const FotogrammaFkp& f = foto[static_cast<std::size_t>(foto_d_)];
    t.rettangolo_pieno(fo.x + 4, fo.y + 134, f.w + 4, f.h + 4, blocco::NERI + 1);
    stampa(f, fo.x + 6, fo.y + 136, 1);
    int y = fo.y + 136;
    const auto riga = [&](const std::string& s, std::uint8_t c = tinta::S_NERO) {
        b7_.disegna(t, fo.x + 216, y, s, c);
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
        b10_.disegna(t, fo.x + 216, y, "GRADO DI LEGGIBILITÀ " + std::to_string(f.grado) + " SU 9", f.grado >= 5 ? tinta::MATITA_BLU + 1 : f.grado >= 3 ? tinta::S_NERO : tinta::MATITA_ROSSA + 1);
        y += 16;
        b7_.disegna(t, fo.x + 216, y, "SCALA TIPO NIIRS, STRUMENTO DEL GIOCO: 9 SOTTO 0,10 M, 5 FINO A 1,2 M, 1 OLTRE 9 M", tinta::S_GRIGIO);
        y += 11;
    }
    // gli oggetti dentro: che cosa se ne poteva leggere, e che cos'erano
    y = fo.y + 294;
    t.linea_orizzontale(fo.x + 6, fo.x + 620, y - 4, tinta::FOGLIO + 8);
    b7_.disegna(t, fo.x + 6, y, "DENTRO IL FOTOGRAMMA (" + std::to_string(f.oggetti_tutti) + ")", tinta::S_GRIGIO);
    b7_.disegna(t, fo.x + 184, y, "SI POTEVA LEGGERE", tinta::S_GRIGIO);
    b7_.disegna(t, fo.x + 374, y, "D KM  DETT. M", tinta::S_GRIGIO);
    b7_.disegna(t, fo.x + 464, y, "LA VERITÀ", tinta::S_GRIGIO);
    y += 11;
    if (f.oggetti.empty()) b7_.disegna(t, fo.x + 6, y, f.torretta_fuori ? "NIENTE DI NOTO DENTRO IL RIQUADRO" : "—", tinta::S_NERO);
    int scritti = 0;
    for (const OggettoFkp& o : f.oggetti) {
        if (y > fo.y + 390) break;
        ++scritti;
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
        std::string nome = maiuscolo_it(o.nome);
        while (b7_.misura(nome) > 170 && nome.size() > 4) nome.pop_back();
        while (b7_.misura(letto) > 185 && letto.size() > 4) letto.pop_back();
        b7_.disegna(t, fo.x + 6, y, nome, tinta::S_NERO);
        b7_.disegna(t, fo.x + 184, y, letto, o.lettura == LetturaFkp::niente ? tinta::S_GRIGIO : o.esca && o.lettura >= LetturaFkp::riconosciuto ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        b7_.disegna(t, fo.x + 374, y, km(o.distanza_m) + "  " + metri(o.grd_m), tinta::S_GRIGIO);
        b7_.disegna(t, fo.x + 464, y, vero, o.esca ? tinta::MATITA_ROSSA + 1 : tinta::S_GRIGIO);
        y += 10;
    }
    if (scritti < f.oggetti_tutti) b7_.disegna(t, fo.x + 6, fo.y + 402, "E ALTRI " + std::to_string(f.oggetti_tutti - scritti), tinta::S_GRIGIO);
    b7_.disegna(t, destra(fo) - 8, fo.y + 402, "SU E GIÙ: IL FOTOGRAMMA · PAGSU E PAGGIÙ: DIECI", tinta::S_GRIGIO, Allinea::destra);
}

// --- 1.2.0 (regola rakurs_106): i rulli del «Rakurs» e l'ELINT sulla pagina FOTO ---

void ScenaMissione::linguette_rullo(Tela& t) {
    static constexpr const char* NOMI[RULLI_FOTO] = {"ФКП", "PAN", "OBL", "IR", "ELINT", "ID", "VAL"};
    const int n = rulli_foto(), ll = larghezza_linguetta_rullo();
    for (int k = 0; k < n; ++k) {
        const Rettangolo r = foglio_debriefing::linguetta_rullo(k, n, ll);
        const bool scelto = k == rullo_d_;
        t.rettangolo_pieno(r.x + 1, r.y, r.w - 2, r.h, scelto ? tinta::FOGLIO + 15 : tinta::FOGLIO + 10);
        t.cornice(r.x + 1, r.y, r.w - 2, r.h, scelto ? tinta::S_NERO : tinta::S_GRIGIO);
        b7_.disegna(t, r.x + r.w / 2, r.y + 2, NOMI[k], scelto ? tinta::S_NERO : tinta::S_GRIGIO, Allinea::centro);
    }
}

void ScenaMissione::foto_rakurs(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const Rettangolo& pe = foglio_debriefing::PELLICOLA;
    const auto s = static_cast<SensoreRakurs>(rullo_d_ - 1);
    const DatiRakurs& dr = volo_->dati_rakurs();
    const DatiFkp& dati = volo_->dati_fkp();
    std::vector<const FotogrammaRakurs*> foto;
    for (const auto& f : volo_->fotogrammi_rakurs())
        if (f.sensore == s) foto.push_back(&f);
    const int n = static_cast<int>(foto.size());
    const auto km = [](double m) { return numero(m / 1000.0, m < 10000.0 ? 1 : 0); };
    const auto metri = [](double m) { return !std::isfinite(m) ? std::string("—") : m >= 10.0 ? numero(m, 0) : numero(m, m >= 1.0 ? 1 : 2); };
    const auto stampa = [&](const FotogrammaRakurs& f, int x, int y, int passo) {
        if (f.grigi.empty()) {
            t.rettangolo_pieno(x, y, f.w / passo, f.h / passo, tinta::FOTO);
            return;
        }
        for (int yy = 0; yy < f.h / passo; ++yy) {
            std::uint8_t* riga = t.riga(y + yy) + x;
            for (int xx = 0; xx < f.w / passo; ++xx) {
                int somma = 0;
                for (int a = 0; a < passo; ++a)
                    for (int b = 0; b < passo; ++b) somma += f.grigi[static_cast<std::size_t>(yy * passo + a) * static_cast<std::size_t>(f.w) + static_cast<std::size_t>(xx * passo + b)];
                riga[xx] = static_cast<std::uint8_t>(tinta::FOTO + std::min(somma / (passo * passo), 15));
            }
        }
    };
    const int carica = s == SensoreRakurs::panoramica ? dr.panoramica.fotogrammi : s == SensoreRakurs::obliqua ? dr.obliqua.fotogrammi : 0;
    {
        std::string testa = std::string(nome_sensore(s)) + ": " + std::to_string(n) + " FOTOGRAMMI";
        if (carica > 0) testa += " SU " + std::to_string(carica);
        else testa += ", " + minuti_secondi(std::min(dr.ir.pellicola_s, n * dr.ir.immagine_s)) + " DI " + minuti_secondi(dr.ir.pellicola_s);
        b7_.disegna(t, fo.x + 6, fo.y + 4, testa, tinta::S_NERO);
    }
    if (n == 0) {
        scrivi(t, fo.x + 6, fo.y + 22, volo_->strisce_rakurs().empty() && !volo_->rakurs_a_bordo() ? std::string("In questo volo il Rakurs non era nel carico.")
                                                                                       : std::string("Nessun fotogramma: sensore spento, finestrelle chiuse, o mai sopra un punto B."),
               11);
        return;
    }
    foto_d_ = std::clamp(foto_d_, 0, n - 1);
    // la striscia della pellicola: le miniature a metà, il fotogramma scelto in mezzo, coi segni ogni cinque (R12)
    const FotogrammaRakurs& sc = *foto[static_cast<std::size_t>(foto_d_)];
    const int mw = sc.w / 2, mh = sc.h / 2, passo_x = mw + 22, quanti = std::clamp(600 / passo_x, 1, 5);
    t.rettangolo_pieno(pe.x, pe.y, pe.w, 26 + mh + 12, blocco::NERI + 1);
    for (int x = pe.x + 4; x < destra(pe) - 4; x += 12) {
        t.rettangolo_pieno(x, pe.y + 2, 6, 4, tinta::FOGLIO + 12);
        t.rettangolo_pieno(x, pe.y + 26 + mh + 6, 6, 4, tinta::FOGLIO + 12);
    }
    for (int k = 0; k < quanti; ++k) {
        const int i = foto_d_ - quanti / 2 + k;
        if (i < 0 || i >= n) continue;
        const FotogrammaRakurs& f = *foto[static_cast<std::size_t>(i)];
        const int x = pe.x + 8 + k * passo_x, y = pe.y + 10;
        stampa(f, x, y, 2);
        if (i == foto_d_) t.cornice(x - 2, y - 2, f.w / 2 + 4, f.h / 2 + 4, tinta::MATITA_ROSSA + 1);
        if (f.segno_cinque()) t.rettangolo_pieno(x + f.w / 2 + 3, y, 3, f.h / 2, tinta::FOGLIO + 14);
        b7_.disegna(t, x, pe.y + 26 + mh + 14, std::to_string(f.numero) + "  " + dm_.orologio(f.t) + "  GRADO " + std::to_string(f.grado), i == foto_d_ ? tinta::S_NERO : tinta::S_GRIGIO);
    }
    const int y0 = pe.y + 26 + mh + 28;
    t.linea_orizzontale(fo.x + 6, fo.x + 620, y0 - 4, tinta::FOGLIO + 8);
    // la stampa a grandezza vera, con l'annotazione a margine sotto (R12): ora, numero, posizione, quota; il segno ogni cinque
    const FotogrammaRakurs& f = sc;
    t.rettangolo_pieno(fo.x + 4, y0, f.w + 4, f.h + 16, blocco::NERI + 1);
    stampa(f, fo.x + 6, y0 + 2, 1);
    {
        double lat = 0.0, lon = 0.0;
        volo_->terreno().gradi(f.x, f.y, lat, lon);
        const std::string margine = dm_.orologio(f.t) + " N" + std::to_string(f.numero) + " " + numero(lat, 3) + " " + numero(lon, 3) + " H" + numero(f.quota_m, 0);
        b7_.disegna(t, fo.x + 8, y0 + f.h + 4, margine, tinta::FOGLIO + 14);
        if (f.segno_cinque()) t.rettangolo_pieno(fo.x + 6 + f.w - 6, y0 + f.h + 5, 4, 6, tinta::FOGLIO + 15);
    }
    const int xr = std::max(fo.x + 6 + f.w + 12, fo.x + 274);
    int y = y0;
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
    y = std::max(y + 6, y0 + f.h + 22);
    t.linea_orizzontale(fo.x + 6, fo.x + 620, y - 4, tinta::FOGLIO + 8);
    b7_.disegna(t, fo.x + 6, y, "DENTRO IL FOTOGRAMMA (" + std::to_string(f.oggetti_tutti) + ")", tinta::S_GRIGIO);
    b7_.disegna(t, fo.x + 184, y, "SI POTEVA LEGGERE", tinta::S_GRIGIO);
    b7_.disegna(t, fo.x + 374, y, "D KM  DETT. M", tinta::S_GRIGIO);
    b7_.disegna(t, fo.x + 464, y, "LA VERITÀ", tinta::S_GRIGIO);
    y += 11;
    if (f.oggetti.empty()) b7_.disegna(t, fo.x + 6, y, "NIENTE DI NOTO DENTRO IL RIQUADRO", tinta::S_NERO);
    int scritti = 0;
    for (const OggettoFkp& o : f.oggetti) {
        if (y > fo.y + 390) break;
        ++scritti;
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
        std::string nome = maiuscolo_it(o.nome);
        while (b7_.misura(nome) > 170 && nome.size() > 4) nome.pop_back();
        while (b7_.misura(letto) > 185 && letto.size() > 4) letto.pop_back();
        b7_.disegna(t, fo.x + 6, y, nome, tinta::S_NERO);
        b7_.disegna(t, fo.x + 184, y, letto, o.lettura == LetturaFkp::niente ? tinta::S_GRIGIO : o.esca && o.lettura >= LetturaFkp::riconosciuto ? tinta::MATITA_ROSSA + 1 : tinta::S_NERO);
        b7_.disegna(t, fo.x + 374, y, km(o.distanza_m) + "  " + metri(o.grd_m), tinta::S_GRIGIO);
        b7_.disegna(t, fo.x + 464, y, vero, o.esca ? tinta::MATITA_ROSSA + 1 : tinta::S_GRIGIO);
        y += 10;
    }
    if (scritti < f.oggetti_tutti) b7_.disegna(t, fo.x + 6, fo.y + 402, "E ALTRI " + std::to_string(f.oggetti_tutti - scritti), tinta::S_GRIGIO);
    b7_.disegna(t, destra(fo) - 8, fo.y + 402, "SU E GIÙ: IL FOTOGRAMMA · PAGSU E PAGGIÙ: DIECI · / DEL TASTIERINO: IL RULLO", tinta::S_GRIGIO, Allinea::destra);
}

void ScenaMissione::foto_elint(Tela& t) {
    const Rettangolo& fo = foglio_debriefing::PAGINA;
    const DatiRakurs& dr = volo_->dati_rakurs();
    const auto& righe = volo_->righe_elint();
    const std::vector<AnalisiElint> an = analisi_elint(righe, dr, volo_->seme_sortita());
    double ore = 0.0;
    if (!righe.empty()) ore = (righe.back().t - righe.front().t) / 3600.0;
    b7_.disegna(t, fo.x + 6, fo.y + 4, "ELINT: " + std::to_string(righe.size()) + " RIGHE, " + std::to_string(an.size()) + " RADAR · A TERRA " + numero(dr.elint.analisi_h_per_h, 0) +
                               " H PER ORA (QUI " + numero(std::max(ore * dr.elint.analisi_h_per_h, 0.0), 1) + " H)", tinta::S_NERO);
    if (an.empty()) {
        scrivi(t, fo.x + 6, fo.y + 22, righe.empty() && !volo_->rakurs_a_bordo() ? std::string("In questo volo il Rakurs non era nel carico.") : std::string("L'ELINT non ha sentito niente: spento, o nessun radar fino a lui."), 11);
        return;
    }
    // la carta: la traccia del volo, le ellissi dell'analisi a matita blu, la verità a matita rossa
    const Rettangolo rc = in(fo, 10, 18, 300, 300);
    double xa = 1e18, xb = -1e18, ya = 1e18, yb = -1e18;
    for (const AnalisiElint& a : an) {
        xa = std::min({xa, a.ex - a.a_km * 1000.0, a.rx}), xb = std::max({xb, a.ex + a.a_km * 1000.0, a.rx});
        ya = std::min({ya, a.ey - a.a_km * 1000.0, a.ry}), yb = std::max({yb, a.ey + a.a_km * 1000.0, a.ry});
    }
    for (const RigaElint& r : righe) xa = std::min(xa, r.x), xb = std::max(xb, r.x), ya = std::min(ya, r.y), yb = std::max(yb, r.y);
    const Terreno& ter = volo_->terreno();
    const double lato = std::max({xb - xa, yb - ya, 20000.0}) * 1.1;
    const double xd = std::clamp((xa + xb - lato) / 2.0, ter.ovest(), std::max(ter.ovest(), ter.est() - lato));
    const double yd = std::clamp((ya + yb - lato) / 2.0, ter.sud(), std::max(ter.sud(), ter.nord() - lato));
    const VistaCarta v(xd, yd, xd + lato, yd + lato, rc);
    disegna_carta(t, v, true);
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
        v.schermo(a.rx, a.ry, vx, vy);
        b7_.disegna(t, ex + 3, ey - 4, std::to_string(k + 1), tinta::MATITA_BLU + 1);
        t.linea(vx - 3, vy - 3, vx + 3, vy + 3, tinta::MATITA_ROSSA + 1);
        t.linea(vx - 3, vy + 3, vx + 3, vy - 3, tinta::MATITA_ROSSA + 1);
    }
    t.togli_ritaglio();
    t.cornice(rc.x - 1, rc.y - 1, rc.w + 2, rc.h + 2, tinta::S_GRIGIO);
    b7_.disegna(t, rc.x, rc.y + rc.h + 6, "A MATITA BLU L'ELLISSE DELL'ANALISI, A ROSSO DOV'ERA DAVVERO", tinta::S_GRIGIO);
    // l'elenco: ciò che la pellicola dice (frequenza, ripetizione, lato), che cosa ne ricava l'analisi, e la verità
    int y = fo.y + 20;
    const int x = fo.x + 324;
    b7_.disegna(t, x, y, "N  FREQ.  RIPET.  RIGHE PASS. BASE LATI", tinta::S_GRIGIO);
    y += 11;
    for (std::size_t k = 0; k < an.size() && y < fo.y + 338; ++k) {
        const AnalisiElint& a = an[k];
        b7_.disegna(t, x, y, std::to_string(k + 1) + "  " + numero(a.f_ghz, 1) + " GHZ  " + a.regime, tinta::S_NERO);
        b7_.disegna(t, x + 150, y, std::to_string(a.righe) + "  " + std::to_string(a.passate) + "  " + numero(a.base_km, 0) + " KM  " + (a.due_lati ? "2" : "1"), tinta::S_NERO);
        y += 10;
        const double scarto = std::hypot(a.ex - a.rx, a.ey - a.ry) / 1000.0;
        b7_.disegna(t, x + 14, y, "ELLISSE " + numero(a.a_km, 1) + " × " + numero(a.b_km, 1) + " KM · SCARTO " + numero(scarto, 1) + " KM" + (a.dentro() ? "" : " · FUORI"), tinta::MATITA_BLU + 1);
        y += 10;
        std::string vero = "ERA: " + maiuscolo_it(a.nome);
        while (b7_.misura(vero) > 280 && vero.size() > 4) vero.pop_back();
        b7_.disegna(t, x + 14, y, vero, tinta::MATITA_ROSSA + 1);
        y += 13;
    }
    b7_.disegna(t, x, fo.y + 374, "IN VOLO LA PAGINA RIC DICEVA SOLO IL RADAR E IL LATO.", tinta::S_GRIGIO);
    b7_.disegna(t, x, fo.y + 384, "L'ELLISSE SI STRINGE CON PIÙ PASSATE E COI DUE LATI.", tinta::S_GRIGIO);
    b7_.disegna(t, destra(fo) - 8, fo.y + 402, "/ DEL TASTIERINO: IL RULLO", tinta::S_GRIGIO, Allinea::destra);
}

}  // namespace prizrak
